#include "engine/KomitesListenHub.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <thread>

namespace kantus::komites {

namespace {

constexpr std::uint64_t nextPowerOfTwo (std::uint64_t value) noexcept
{
    std::uint64_t result = 1;

    while (result < value)
        result <<= 1;

    return result;
}

constexpr std::uint32_t kRunMask = (std::uint32_t) KomitesListenHub::kRunsPerSource - 1u;
static_assert ((KomitesListenHub::kRunsPerSource & kRunMask) == 0,
               "kRunsPerSource must be a power of two");

} // namespace

struct KomitesListenHub::Impl
{
    struct Run
    {
        std::atomic<std::int64_t> start { 0 };
        std::atomic<std::int64_t> end { 0 };
    };

    struct Source
    {
        juce::String trackId;
        std::vector<float> audio; // interleaved stereo, power-of-two sample count
        std::uint32_t mask = 0;
        std::atomic<bool> live { false };
        std::atomic<bool> retired { false };
        std::uint32_t retiredAtMs = 0; // message thread only
        std::atomic<std::int64_t> newestEnd { -1 };
        std::atomic<std::uint64_t> runsWritten { 0 };
        std::atomic<float> peak { 0.0f };
        std::array<Run, kRunsPerSource> runs {};
        std::vector<float> inputLeft;  // kInputCapacity frames, allocated with the slot
        std::vector<float> inputRight;
        std::atomic<std::int64_t> inputKey { std::numeric_limits<std::int64_t>::min() };
        std::atomic<int> inputLength { 0 };
        std::atomic<bool> inputFeedOn { false };
        std::atomic<int> delay { 0 };
        std::atomic<std::uint32_t> inputPushMs { 0 };
    };

    struct ClockState
    {
        std::int64_t key = 0;
        std::int64_t timelineStart = 0;
        std::int64_t stream = 0;
        std::int64_t endStream = 0;
        std::int64_t prevEnd = 0;
        std::uint32_t epoch = 0;
        std::uint32_t lap = 0;
        bool reset = false;
        bool wrapped = false;
        bool stopped = true;
        bool hasHistory = false;
        bool keyValid = false;
        bool jam = false;
        std::uint32_t jamGeneration = 0;
        std::uint64_t resetGen = 0;
    };

    std::atomic<double> sampleRate { 48000.0 };

    std::atomic<bool> jamEnabled { false };
    std::atomic<std::uint32_t> jamGeneration { 0 };

    std::array<std::unique_ptr<Source>, kMaxSources> owned;
    std::array<std::atomic<Source*>, kMaxSources> lookup {};
    /** Old source objects replaced by a rate change: freed only with the hub, never while an
        audio thread may still hold a pointer. */
    std::vector<std::unique_ptr<Source>> retiredSources;

    std::atomic<bool> loopEnabled { false };
    std::atomic<std::int64_t> loopStart { 0 };
    std::atomic<std::int64_t> loopEnd { 0 };

    std::atomic<std::uint64_t> clockSeq { 0 };
    std::atomic<std::uint64_t> resetGeneration { 0 };
    ClockState clock;

    static void prepareSource (Source& source, double rate)
    {
        const auto wanted = (std::uint64_t) std::ceil (std::max (0.0, kRingSeconds * rate));
        const auto samples = nextPowerOfTwo (std::max<std::uint64_t> (64u, wanted));

        source.audio.assign ((std::size_t) samples * 2u, 0.0f);
        source.mask = (std::uint32_t) (samples - 1u);
        source.newestEnd.store (-1, std::memory_order_relaxed);
        source.runsWritten.store (0, std::memory_order_relaxed);
        source.peak.store (0.0f, std::memory_order_relaxed);
        source.inputLeft.assign ((std::size_t) KomitesListenHub::kInputCapacity, 0.0f);
        source.inputRight.assign ((std::size_t) KomitesListenHub::kInputCapacity, 0.0f);
        source.inputKey.store (std::numeric_limits<std::int64_t>::min(), std::memory_order_relaxed);
        source.inputLength.store (0, std::memory_order_relaxed);
        source.inputFeedOn.store (false, std::memory_order_relaxed);
        source.delay.store (0, std::memory_order_relaxed);
        source.inputPushMs.store (0, std::memory_order_relaxed);
    }

    void resetClock() noexcept
    {
        resetGeneration.fetch_add (1u, std::memory_order_release);
    }

    KomitesListenHub::Stamp makeStamp (const ClockState& state) const noexcept
    {
        KomitesListenHub::Stamp result;
        result.stream = state.stream;
        result.timelineSample = state.timelineStart;
        result.epoch = state.epoch;
        result.lap = state.lap;
        result.reset = state.reset;
        result.wrapped = state.wrapped;
        return result;
    }
};

KomitesListenHub::KomitesListenHub() : impl (std::make_unique<Impl>()) {}
KomitesListenHub::~KomitesListenHub() = default;

void KomitesListenHub::setSampleRate (double deviceRate)
{
    if (deviceRate <= 0.0)
        return;

    // Re-preparing reallocates every ring; never do it for a report that changed nothing.
    if (std::abs (deviceRate - impl->sampleRate) < 1.0e-6)
        return;

    impl->sampleRate = deviceRate;

    // Never reallocate a ring in place: an audio thread may be inside write/readAdd using the
    // old vector. Build a fresh source for each slot, publish it atomically, and retire the old
    // object (kept alive until the hub is destroyed) the way removeSource does.
    for (int i = 0; i < kMaxSources; ++i)
    {
        auto& current = impl->owned[(std::size_t) i];

        if (current == nullptr)
            continue;

        auto fresh = std::make_unique<Impl::Source>();
        fresh->trackId = current->trackId;
        fresh->live.store (current->live.load (std::memory_order_relaxed),
                           std::memory_order_relaxed);
        fresh->retired.store (current->retired.load (std::memory_order_relaxed),
                              std::memory_order_relaxed);
        fresh->retiredAtMs = current->retiredAtMs;
        Impl::prepareSource (*fresh, deviceRate);

        auto* raw = fresh.get();
        impl->retiredSources.push_back (std::move (current));
        current = std::move (fresh);
        impl->lookup[(std::size_t) i].store (raw, std::memory_order_release);
    }

    impl->resetClock();
}

double KomitesListenHub::getSampleRate() const noexcept
{
    return impl->sampleRate;
}

void KomitesListenHub::setLoop (LoopRange loop) noexcept
{
    impl->loopStart.store (loop.start, std::memory_order_relaxed);
    impl->loopEnd.store (loop.end, std::memory_order_relaxed);
    impl->loopEnabled.store (loop.looping, std::memory_order_release);
}

KomitesListenHub::LoopRange KomitesListenHub::getLoop() const noexcept
{
    LoopRange result;
    result.looping = impl->loopEnabled.load (std::memory_order_acquire);
    result.start = impl->loopStart.load (std::memory_order_relaxed);
    result.end = impl->loopEnd.load (std::memory_order_relaxed);
    return result;
}

void KomitesListenHub::setJam (bool on) noexcept
{
    if (impl->jamEnabled.load (std::memory_order_acquire) == on)
        return;

    // Bump the generation before the flag changes, so a first block that sees Jam on also sees
    // the new generation and starts its epoch. Every toggle is a fresh jam epoch, even if the
    // next block carries a key the clock has seen before.
    impl->jamGeneration.fetch_add (1u, std::memory_order_acq_rel);
    impl->jamEnabled.store (on, std::memory_order_release);
}

bool KomitesListenHub::isJam() const noexcept
{
    return impl->jamEnabled.load (std::memory_order_acquire);
}

KomitesListenHub::SourceId KomitesListenHub::addSource (const juce::String& trackId, bool live)
{
    // The same track keeps its slot: its tap is the only writer, and the stream only moves
    // forward, so old runs in the ring never overlap new reads.
    for (int i = 0; i < kMaxSources; ++i)
    {
        auto* source = impl->lookup[(std::size_t) i].load (std::memory_order_acquire);

        if (source != nullptr && source->trackId == trackId)
        {
            source->live.store (live, std::memory_order_relaxed);
            source->retired.store (false, std::memory_order_release);
            return i;
        }
    }

    // A slot retired long ago: its tap was removed with it, so nothing writes to it any more.
    const auto now = juce::Time::getMillisecondCounter();

    for (int i = 0; i < kMaxSources; ++i)
    {
        auto* source = impl->lookup[(std::size_t) i].load (std::memory_order_acquire);

        if (source == nullptr || ! source->retired.load (std::memory_order_acquire)
             || now - source->retiredAtMs < kReuseAfterMs)
            continue;

        bool freeSlotExists = false;

        for (int j = 0; j < kMaxSources && ! freeSlotExists; ++j)
            freeSlotExists = impl->lookup[(std::size_t) j].load (std::memory_order_acquire) == nullptr;

        if (freeSlotExists)
            break; // prefer a never-used slot

        source->trackId = trackId;
        source->live.store (live, std::memory_order_relaxed);
        source->runsWritten.store (0, std::memory_order_relaxed);
        source->newestEnd.store (-1, std::memory_order_relaxed);
        source->peak.store (0.0f, std::memory_order_relaxed);
        source->inputFeedOn.store (false, std::memory_order_relaxed);
        source->inputKey.store (std::numeric_limits<std::int64_t>::min(),
                                std::memory_order_relaxed);
        source->inputLength.store (0, std::memory_order_relaxed);
        source->inputPushMs.store (0, std::memory_order_relaxed);
        source->retired.store (false, std::memory_order_release);
        return i;
    }

    for (int i = 0; i < kMaxSources; ++i)
    {
        if (impl->lookup[(std::size_t) i].load (std::memory_order_acquire) != nullptr)
            continue;

        auto source = std::make_unique<Impl::Source>();
        source->trackId = trackId;
        source->live.store (live, std::memory_order_relaxed);
        Impl::prepareSource (*source, impl->sampleRate);

        auto* raw = source.get();
        impl->owned[(std::size_t) i] = std::move (source);
        impl->lookup[(std::size_t) i].store (raw, std::memory_order_release);
        return i;
    }

    return -1;
}

void KomitesListenHub::removeSource (SourceId id)
{
    if (id < 0 || id >= kMaxSources)
        return;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source != nullptr)
    {
        source->retiredAtMs = juce::Time::getMillisecondCounter();
        source->retired.store (true, std::memory_order_release);
    }
}

void KomitesListenHub::setSourceLive (SourceId id, bool live) noexcept
{
    if (id < 0 || id >= kMaxSources)
        return;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source != nullptr)
        source->live.store (live, std::memory_order_release);
}

bool KomitesListenHub::isSourceLive (SourceId id) const noexcept
{
    if (id < 0 || id >= kMaxSources)
        return false;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);
    return source != nullptr && source->live.load (std::memory_order_acquire);
}

void KomitesListenHub::setInputFeed (SourceId id, bool on) noexcept
{
    if (id < 0 || id >= kMaxSources)
        return;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source != nullptr)
        source->inputFeedOn.store (on, std::memory_order_release);
}

bool KomitesListenHub::isInputFeedOn (SourceId id) const noexcept
{
    if (id < 0 || id >= kMaxSources)
        return false;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);
    return source != nullptr && source->inputFeedOn.load (std::memory_order_acquire);
}

void KomitesListenHub::pushInput (SourceId id, std::int64_t callbackKey,
                                  const float* const* channels, int numChannels,
                                  int numSamples) noexcept
{
    if (id < 0 || id >= kMaxSources || channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source == nullptr || source->inputLeft.size() < (std::size_t) kInputCapacity
        || source->inputRight.size() < (std::size_t) kInputCapacity)
        return;

    const float* left = channels[0];
    const float* right = numChannels > 1 ? channels[1] : left;

    if (left == nullptr)
        return;

    if (right == nullptr)
        right = left;

    const int frames = std::min (numSamples, kInputCapacity);
    auto* destinationLeft = source->inputLeft.data();
    auto* destinationRight = source->inputRight.data();

    for (int i = 0; i < frames; ++i)
    {
        destinationLeft[i] = left[i];
        destinationRight[i] = right[i];
    }

    source->inputLength.store (frames, std::memory_order_relaxed);
    source->inputKey.store (callbackKey, std::memory_order_release);
    source->inputPushMs.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
}

std::uint32_t KomitesListenHub::lastInputPushMs (SourceId id) const noexcept
{
    if (id < 0 || id >= kMaxSources)
        return 0;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);
    return source != nullptr ? source->inputPushMs.load (std::memory_order_relaxed) : 0u;
}

int KomitesListenHub::readInputAdd (SourceId id, std::int64_t callbackKey, int offset,
                                    int numSamples, float* left, float* right) const noexcept
{
    if (id < 0 || id >= kMaxSources || numSamples <= 0 || left == nullptr || right == nullptr)
        return 0;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source == nullptr || source->inputLeft.size() < (std::size_t) kInputCapacity
        || source->inputRight.size() < (std::size_t) kInputCapacity)
        return 0;

    if (! source->inputFeedOn.load (std::memory_order_acquire))
        return 0;

    if (source->inputKey.load (std::memory_order_acquire) != callbackKey)
        return 0;

    const auto length = source->inputLength.load (std::memory_order_relaxed);

    if (offset < 0 || offset >= length)
        return 0;

    const auto end = std::min<std::int64_t> ((std::int64_t) offset + (std::int64_t) numSamples,
                                             (std::int64_t) length);
    const int count = (int) (end - (std::int64_t) offset);
    const auto* inputLeft = source->inputLeft.data();
    const auto* inputRight = source->inputRight.data();

    for (int i = 0; i < count; ++i)
    {
        left[i] += inputLeft[(std::size_t) (offset + i)];
        right[i] += inputRight[(std::size_t) (offset + i)];
    }

    return count;
}

KomitesListenHub::SourceId KomitesListenHub::findSource (const juce::String& trackId) const
{
    for (int i = 0; i < kMaxSources; ++i)
    {
        auto* source = impl->lookup[(std::size_t) i].load (std::memory_order_acquire);

        if (source != nullptr && ! source->retired.load (std::memory_order_acquire)
             && source->trackId == trackId)
            return i;
    }

    return -1;
}

juce::StringArray KomitesListenHub::getSourceTrackIds() const
{
    juce::StringArray ids;

    for (const auto& source : impl->owned)
        if (source != nullptr && ! source->retired.load (std::memory_order_acquire))
            ids.add (source->trackId);

    return ids;
}

KomitesListenHub::Stamp KomitesListenHub::stamp (std::int64_t timelineStart, int numSamples,
                                                bool playing, std::int64_t blockKey) noexcept
{
    const int samples = std::max (0, numSamples);
    auto& clock = impl->clock;

    const bool jam = ! playing && blockKey >= 0
                     && impl->jamEnabled.load (std::memory_order_acquire);
    const auto key = jam ? blockKey : timelineStart;
    const auto jamGeneration = jam ? impl->jamGeneration.load (std::memory_order_acquire) : 0u;

    for (;;)
    {
        const auto resetGen = impl->resetGeneration.load (std::memory_order_acquire);
        const auto seq = impl->clockSeq.load (std::memory_order_acquire);

        if ((seq & 1u) != 0u)
        {
            continue;
        }

        if (clock.resetGen == resetGen && clock.keyValid && clock.key == key && clock.jam == jam
            && (! jam || clock.jamGeneration == jamGeneration)
            && ! (clock.stopped && playing))
        {
            const auto result = impl->makeStamp (clock);

            if (impl->clockSeq.load (std::memory_order_acquire) == seq)
                return result;

            continue;
        }

        auto expected = seq;

        if (! impl->clockSeq.compare_exchange_strong (expected, seq + 1,
                                                     std::memory_order_acq_rel,
                                                     std::memory_order_acquire))
            continue;

        const Impl::ClockState base = (clock.resetGen == resetGen) ? clock : Impl::ClockState {};
        Impl::ClockState next = base;
        next.resetGen = resetGen;
        next.key = key;
        next.keyValid = true;
        next.jam = jam;
        next.jamGeneration = jam ? jamGeneration : base.jamGeneration;
        next.timelineStart = jam ? kNoTimeline : timelineStart;

        const auto loopStart = impl->loopStart.load (std::memory_order_relaxed);
        const auto loopEnd = impl->loopEnd.load (std::memory_order_relaxed);
        const bool looping = impl->loopEnabled.load (std::memory_order_acquire);

        if (jam)
        {
            // While stopped with Jam on the stream advances contiguously, keyed by the device
            // stream position. The transport stays stopped, so a later playing block starts
            // its own epoch through the play-from-stop path below.
            next.stream = base.endStream;
            next.endStream = base.endStream + samples;
            next.prevEnd = blockKey + samples;
            next.wrapped = false;
            next.stopped = true;

            if (base.jam && base.jamGeneration == jamGeneration)
            {
                next.reset = false;
            }
            else
            {
                next.epoch = base.epoch + 1u;
                next.lap = 0;
                next.reset = true;
            }
        }
        else if (! playing)
        {
            next.stream = base.endStream;
            next.endStream = base.endStream;
            next.prevEnd = timelineStart + samples;
            next.reset = false;
            next.wrapped = false;
            next.stopped = true;
        }
        else if (base.stopped)
        {
            next.stream = base.endStream;
            next.endStream = base.endStream + samples;
            next.prevEnd = timelineStart + samples;
            next.epoch = base.epoch + 1u;
            next.lap = 0;
            next.reset = true;
            next.wrapped = false;
            next.stopped = false;
        }
        else if (base.hasHistory && timelineStart == base.prevEnd)
        {
            next.stream = base.endStream;
            next.endStream = base.endStream + samples;
            next.prevEnd = timelineStart + samples;
            next.reset = false;
            next.wrapped = false;
        }
        else if (base.hasHistory && looping
                 && std::abs (base.prevEnd - loopEnd) <= 1
                 && std::abs (timelineStart - loopStart) <= 1)
        {
            next.stream = base.endStream;
            next.endStream = base.endStream + samples;
            next.prevEnd = timelineStart + samples;
            next.lap = base.lap + 1u;
            next.reset = false;
            next.wrapped = true;
        }
        else
        {
            next.stream = base.endStream;
            next.endStream = base.endStream + samples;
            next.prevEnd = timelineStart + samples;
            next.epoch = base.epoch + 1u;
            next.lap = 0;
            next.reset = true;
            next.wrapped = false;
            next.stopped = false;
        }

        next.hasHistory = true;
        clock = next;
        impl->clockSeq.store (seq + 2, std::memory_order_release);
        return impl->makeStamp (next);
    }
}

void KomitesListenHub::write (SourceId id, std::int64_t stream, const float* const* channels,
                              int numChannels, int numSamples) noexcept
{
    if (id < 0 || id >= kMaxSources || channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source == nullptr || source->audio.empty())
        return;

    const float* left = channels[0];
    const float* right = numChannels > 1 ? channels[1] : left;

    if (left == nullptr)
        return;

    if (right == nullptr)
        right = left;

    const auto mask = source->mask;
    auto* destination = source->audio.data();

    float peak = 0.0f;

    if (right == left)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float l = left[i];
            const auto slot = ((std::uint64_t) (stream + i) & mask) * 2u;
            destination[slot] = l;
            destination[slot + 1u] = l;
            peak = std::max (peak, std::abs (l));
        }
    }
    else
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float l = left[i];
            const float r = right[i];
            const auto slot = ((std::uint64_t) (stream + i) & mask) * 2u;
            destination[slot] = l;
            destination[slot + 1u] = r;
            peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        }
    }

    source->peak.store (peak, std::memory_order_relaxed);

    const auto previousEnd = source->newestEnd.load (std::memory_order_relaxed);
    const auto runsWritten = source->runsWritten.load (std::memory_order_relaxed);

    if (previousEnd >= 0 && stream == previousEnd && runsWritten > 0)
    {
        source->runs[(std::size_t) ((runsWritten - 1u) & kRunMask)]
            .end.store (stream + numSamples, std::memory_order_relaxed);
    }
    else
    {
        auto& run = source->runs[(std::size_t) (runsWritten & kRunMask)];
        run.start.store (stream, std::memory_order_relaxed);
        run.end.store (stream + numSamples, std::memory_order_relaxed);
        source->runsWritten.store (runsWritten + 1u, std::memory_order_release);
    }

    source->newestEnd.store (stream + numSamples, std::memory_order_release);
}

int KomitesListenHub::readAdd (SourceId id, std::int64_t stream, int numSamples, float gain,
                               float* left, float* right) const noexcept
{
    if (id < 0 || id >= kMaxSources || numSamples <= 0 || left == nullptr || right == nullptr)
        return 0;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);

    if (source == nullptr || source->audio.empty())
        return 0;

    const auto newest = source->newestEnd.load (std::memory_order_acquire);

    if (newest < 0)
        return 0;

    const auto ringSamples = (std::int64_t) (source->audio.size() / 2u);
    const auto oldest = newest - ringSamples;

    auto requestStart = std::max (stream, oldest);
    const auto requestEnd = std::min (stream + numSamples, newest);

    if (requestStart >= requestEnd)
        return 0;

    const auto mask = source->mask;
    const auto* audio = source->audio.data();
    const auto runsWritten = source->runsWritten.load (std::memory_order_acquire);
    const auto runCount = std::min<std::uint64_t> (runsWritten, (std::uint64_t) kRunsPerSource);

    const int needed = (int) (requestEnd - requestStart);
    int covered = 0;

    for (std::uint64_t i = 0; i < runCount; ++i)
    {
        const auto& run = source->runs[(std::size_t) ((runsWritten - 1u - i) & kRunMask)];
        const auto runStart = run.start.load (std::memory_order_relaxed);
        const auto runEnd = run.end.load (std::memory_order_relaxed);

        if (runEnd <= requestStart)
            break;

        const auto from = std::max (requestStart, runStart);
        const auto to = std::min (requestEnd, runEnd);

        if (from >= to)
            continue;

        auto offset = (int) (from - stream);

        for (std::int64_t position = from; position < to; ++position)
        {
            const auto slot = ((std::uint64_t) position & mask) * 2u;
            left[offset] += audio[slot] * gain;
            right[offset] += audio[slot + 1u] * gain;
            ++offset;
        }

        covered += (int) (to - from);

        if (covered >= needed)
            break;
    }

    return covered;
}

std::int64_t KomitesListenHub::writtenUpTo (SourceId id) const noexcept
{
    if (id < 0 || id >= kMaxSources)
        return -1;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);
    return source != nullptr ? source->newestEnd.load (std::memory_order_acquire) : -1;
}

void KomitesListenHub::setSourceDelay (SourceId id, int samples) noexcept
{
    if (id < 0 || id >= kMaxSources)
        return;

    if (auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire))
        source->delay.store (std::clamp (samples, 0, (int) (kMaxSourceDelaySeconds * impl->sampleRate)),
                             std::memory_order_relaxed);
}

int KomitesListenHub::getSourceDelay (SourceId id) const noexcept
{
    if (id < 0 || id >= kMaxSources)
        return 0;

    const auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);
    return source != nullptr ? source->delay.load (std::memory_order_relaxed) : 0;
}

float KomitesListenHub::getPeak (SourceId id) const noexcept
{
    if (id < 0 || id >= kMaxSources)
        return 0.0f;

    auto* source = impl->lookup[(std::size_t) id].load (std::memory_order_acquire);
    return source != nullptr ? source->peak.load (std::memory_order_relaxed) : 0.0f;
}

KomitesListenHub::Stamp KomitesListenHub::lastStampForTesting() const noexcept
{
    for (;;)
    {
        const auto resetGen = impl->resetGeneration.load (std::memory_order_acquire);
        const auto seq = impl->clockSeq.load (std::memory_order_acquire);

        if ((seq & 1u) != 0u)
        {
            continue;
        }

        if (impl->clock.resetGen != resetGen || ! impl->clock.keyValid)
            return {};

        const auto result = impl->makeStamp (impl->clock);

        if (impl->clockSeq.load (std::memory_order_acquire) == seq)
            return result;
    }
}

void KomitesAutoLeveller::prepare (double rate) noexcept
{
    sampleRate = std::max (1.0, rate);
    coeff = 1.0 - std::exp (-1.0 / (3.0 * sampleRate));
    gainSmoothCoeff = 1.0 - std::exp (-1.0 / (0.05 * sampleRate));
    reset();
}

void KomitesAutoLeveller::reset() noexcept
{
    meanSquare = 0.0;
    gainDb = 0.0f;
    gainLinear = 1.0f;
}

void KomitesAutoLeveller::process (float* left, float* right, int numSamples) noexcept
{
    if (left == nullptr || right == nullptr || numSamples <= 0)
        return;

    constexpr double silenceMeanSquare = 1.0e-8;
    constexpr double targetDb = -18.0;

    // Measure across the block (cheap multiply-adds only), then update the gain once per block
    // and ramp it linearly over the samples: no log10 or pow per sample on the audio thread.
    for (int i = 0; i < numSamples; ++i)
    {
        const auto sample = 0.5 * ((double) left[i] * left[i] + (double) right[i] * right[i]);
        meanSquare += coeff * (sample - meanSquare);
    }

    const float startGain = gainLinear;
    float endGain = startGain;

    if (meanSquare > silenceMeanSquare)
    {
        const auto measuredDb = 10.0 * std::log10 (meanSquare);
        const auto desiredDb = std::clamp (targetDb - measuredDb, -12.0, 12.0);
        const auto blockCoeff = 1.0 - std::exp (-(double) numSamples / (0.05 * sampleRate));
        const auto smoothed = (double) gainDb + blockCoeff * (desiredDb - (double) gainDb);
        gainDb = (float) smoothed;
        endGain = (float) std::pow (10.0, (double) gainDb / 20.0);
    }

    if (numSamples == 1)
    {
        left[0] *= endGain;
        right[0] *= endGain;
    }
    else
    {
        const auto step = (endGain - startGain) / (float) (numSamples - 1);
        auto gain = startGain;

        for (int i = 0; i < numSamples; ++i)
        {
            left[i] *= gain;
            right[i] *= gain;
            gain += step;
        }
    }

    gainLinear = endGain;
}

float KomitesAutoLeveller::currentGainDb() const noexcept
{
    return gainDb;
}

} // namespace kantus::komites
