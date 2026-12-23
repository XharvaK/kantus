#include "tests/LiveTimingSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesBeatGuide.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesShm.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "tests/FakeKomitesEngine.h"
#include "tests/RtAllocationProbe.h"

#include <algorithm>
#include <barrier>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

bool waitFor (const std::function<bool()>& predicate, int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

    for (;;)
    {
        if (predicate())
            return true;

        if (juce::Time::getMillisecondCounter() >= deadline)
            return false;

        juce::Thread::sleep (2);
    }
}

using Signal = std::function<void (std::int64_t, float*, float*, int)>;

Signal constant (float value)
{
    return [value] (std::int64_t, float* left, float* right, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            left[i] = value;
            right[i] = value;
        }
    };
}

Signal impulseAt (std::int64_t position, float value = 1.0f)
{
    return [position, value] (std::int64_t timeline, float* left, float* right, int numSamples)
    {
        const auto local = position - timeline;

        if (local >= 0 && local < numSamples)
        {
            left[local] = value;
            right[local] = value;
        }
    };
}

Signal sineAt (double rate, double frequency, float amplitude)
{
    return [rate, frequency, amplitude] (std::int64_t timeline, float* left, float* right,
                                         int numSamples)
    {
        const auto twoPi = juce::MathConstants<double>::twoPi;

        for (int i = 0; i < numSamples; ++i)
        {
            const auto value = (float) (amplitude * std::sin (twoPi * frequency
                                                              * (double) (timeline + i) / rate));
            left[i] = value;
            right[i] = value;
        }
    };
}

double rmsOf (const std::vector<float>& samples, std::size_t from, std::size_t to)
{
    if (to <= from)
        return 0.0;

    double sum = 0.0;

    for (std::size_t i = from; i < to; ++i)
        sum += (double) samples[i] * samples[i];

    return std::sqrt (sum / (double) (to - from));
}

double guideGoertzelPower (const float* samples, int count, double rate, double frequency)
{
    if (samples == nullptr || count <= 0 || rate <= 0.0)
        return 0.0;

    const double coeff = 2.0 * std::cos (juce::MathConstants<double>::twoPi * frequency / rate);
    double s1 = 0.0;
    double s2 = 0.0;

    for (int i = 0; i < count; ++i)
    {
        const double s0 = (double) samples[i] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }

    return std::max (0.0, s1 * s1 + s2 * s2 - coeff * s1 * s2);
}

double guideRatioDb (const float* samples, int count, double rate, double dominantHz,
                     double otherHz)
{
    const double dominant = guideGoertzelPower (samples, count, rate, dominantHz);
    const double other = guideGoertzelPower (samples, count, rate, otherHz);
    return 10.0 * std::log10 ((dominant + 1.0e-30) / (other + 1.0e-30));
}

ChordGuideTimeline::Segment guideToneSegment (std::int64_t start, std::int64_t end, float hz,
                                              float amp = 0.25f)
{
    ChordGuideTimeline::Segment segment;
    segment.start = start;
    segment.end = end;
    segment.numTones = 1;
    segment.hz[0] = hz;
    segment.amp = amp;
    return segment;
}

struct Rig
{
    KomitesEngineClient client { 1 };
    FakeKomitesEngine fake;
    std::unique_ptr<KomitesListenHub> hub;
    std::unique_ptr<KomitesPlayerCore> core;

    KomitesListenHub::SourceId src = -1;
    KomitesListenHub::SourceId mic = -1;
    int srcDelay = 0; ///< the effects on the recorded source's track hand its sound over this late

    double rate = 48000.0;
    int maxBlock = 512;
    int fdev = (int) kFrameSamples;

    std::vector<float> outL;
    std::vector<float> outR;
    std::int64_t recordedEnd = 0;

    std::vector<float> srcL;
    std::vector<float> srcR;
    std::vector<float> micL;
    std::vector<float> micR;
    std::vector<float> clipL;
    std::vector<float> clipR;

    bool start (const CheckFn& check, const char* label, double deviceRate, int blockSize,
                FakeKomitesEngine::Options options, bool withMic, bool live = true)
    {
        rate = deviceRate;
        fdev = (int) std::llround (rate / 25.0);
        maxBlock = blockSize;

        juce::String error;
        const bool opened = client.openChannelsOnly (error);
        check (juce::String ("live-timing: ") + label + ": the client opens its channels", opened);

        if (! opened)
            return false;

        const bool started = fake.start (client.getMappingName(), client.getEventName(),
                                          client.getPipeName(), options, error);
        check (juce::String ("live-timing: ") + label + ": the fake engine starts", started);

        if (! started)
            return false;

        const bool ready = waitFor ([this]() { return client.getStatus().state == kStateReady; },
                                    3000);
        check (juce::String ("live-timing: ") + label + ": ready within 3 s", ready);

        if (! ready)
            return false;

        hub = std::make_unique<KomitesListenHub>();
        hub->setSampleRate (rate);

        src = hub->addSource ("src", false);
        check (juce::String ("live-timing: ") + label + ": the recorded source registers",
               src >= 0);

        if (withMic)
        {
            mic = hub->addSource ("mic", true);
            check (juce::String ("live-timing: ") + label + ": the live source registers",
                   mic >= 0);
        }

        core = std::make_unique<KomitesPlayerCore> (*hub);
        core->prepare (rate, blockSize);
        core->setClient (&client, 0);
        core->setLive (live);
        core->setAutoLevel (false);
        core->setHoldPeaks (false); // two full impulses at once prove that both were heard

        KomitesPlayerCore::Selection selection;
        selection.count = withMic ? 2 : 1;
        selection.ids[0] = src;
        selection.gains[0] = 1.0f;

        if (withMic)
        {
            selection.ids[1] = mic;
            selection.gains[1] = 1.0f;
        }

        core->setSources (selection);

        srcL.assign ((std::size_t) blockSize, 0.0f);
        srcR.assign ((std::size_t) blockSize, 0.0f);
        micL.assign ((std::size_t) blockSize, 0.0f);
        micR.assign ((std::size_t) blockSize, 0.0f);
        clipL.assign ((std::size_t) blockSize, 0.0f);
        clipR.assign ((std::size_t) blockSize, 0.0f);
        return true;
    }

    void setGuideSettings (const ChordGuideTimeline& guide, bool follow, float interact,
                           bool dip)
    {
        core->setChordGuide (guide);
        core->setFollowChords (follow);
        core->setInteract (interact);
        core->setPresenceDip (dip);
    }

    void block (std::int64_t timeline, int numSamples, bool playing, bool rendering,
                const Signal& sourceSignal, const Signal& micSignal, const Signal& clipSignal,
                bool tap = true, bool coreFirst = false)
    {
        std::fill (srcL.begin(), srcL.begin() + numSamples, 0.0f);
        std::fill (srcR.begin(), srcR.begin() + numSamples, 0.0f);
        std::fill (micL.begin(), micL.begin() + numSamples, 0.0f);
        std::fill (micR.begin(), micR.begin() + numSamples, 0.0f);
        std::fill (clipL.begin(), clipL.begin() + numSamples, 0.0f);
        std::fill (clipR.begin(), clipR.begin() + numSamples, 0.0f);

        if (sourceSignal)
            sourceSignal (timeline - srcDelay, srcL.data(), srcR.data(), numSamples);

        if (micSignal)
            micSignal (timeline, micL.data(), micR.data(), numSamples);

        if (clipSignal)
            clipSignal (timeline, clipL.data(), clipR.data(), numSamples);

        float* channels[2] = { clipL.data(), clipR.data() };
        const KomitesPlayerCore::Block blockInfo { timeline, numSamples, playing, rendering };

        auto runCore = [&]() { core->process (channels, 2, blockInfo); };

        auto runTap = [&]()
        {
            const auto stamp = hub->stamp (timeline, numSamples, playing);

            if (! playing)
                return;

            float* sourceChannels[2] = { srcL.data(), srcR.data() };
            float* micChannels[2] = { micL.data(), micR.data() };

            if (src >= 0)
            {
                hub->setSourceDelay (src, srcDelay);
                hub->write (src, stamp.stream - srcDelay, sourceChannels, 2, numSamples);
            }

            if (mic >= 0)
                hub->write (mic, stamp.stream, micChannels, 2, numSamples);
        };

        if (! rendering && tap)
        {
            if (coreFirst)
            {
                runCore();
                runTap();
            }
            else
            {
                runTap();
                runCore();
            }
        }
        else
        {
            runCore();
        }

        if (playing && ! rendering)
        {
            const auto stamp = hub->lastStampForTesting();
            const auto required = stamp.stream + numSamples;

            if ((std::int64_t) outL.size() < required)
            {
                outL.resize ((std::size_t) required, 0.0f);
                outR.resize ((std::size_t) required, 0.0f);
            }

            for (int i = 0; i < numSamples; ++i)
            {
                outL[(std::size_t) (stamp.stream + i)] = clipL[(std::size_t) i];
                outR[(std::size_t) (stamp.stream + i)] = clipR[(std::size_t) i];
            }

            recordedEnd = std::max (recordedEnd, required);
        }
    }

    bool waitForEngine (int timeoutMs = 5000)
    {
        const auto pushed = core->getCounters().framesIn.load (std::memory_order_acquire);
        return waitFor ([this, pushed]()
                        {
                            return (std::uint64_t) fake.framesProcessed (0) >= pushed;
                        }, timeoutMs);
    }

    void play (std::int64_t from, std::int64_t to, int blockSize, const Signal& sourceSignal,
               const Signal& micSignal, const Signal& clipSignal, bool coreFirst = false)
    {
        for (auto timeline = from; timeline < to;)
        {
            const auto count = (int) std::min<std::int64_t> (blockSize, to - timeline);
            block (timeline, count, true, false, sourceSignal, micSignal, clipSignal, true,
                   coreFirst);
            waitForEngine();
            timeline += count;
        }
    }

    double sampleAt (std::int64_t position) const
    {
        return (std::int64_t) outL.size() > position ? (double) outL[(std::size_t) position] : 0.0;
    }
};

std::vector<float> valuesInFrame (const Rig& rig, std::int64_t frame)
{
    std::vector<float> values;
    const auto from = frame * rig.fdev;
    const auto to = from + rig.fdev;

    if (from < 0 || (std::int64_t) rig.outL.size() < to)
        return values;

    values.assign (rig.outL.begin() + (std::ptrdiff_t) from,
                   rig.outL.begin() + (std::ptrdiff_t) to);
    return values;
}

bool allNear (const std::vector<float>& values, float expected, float tolerance)
{
    for (const auto value : values)
        if (std::abs (value - expected) > tolerance)
            return false;

    return true;
}

//==================================================================================================

void testPlacement48 (const CheckFn& check)
{
    constexpr std::int64_t impulse = 48000 + 123;
    constexpr std::int64_t expected = impulse + 6 * 1920;

    {
        Rig rig;
        FakeKomitesEngine::Options options;
        const bool started = rig.start (check, "placement 48 kHz", 48000.0, 512, options, false);

        if (started)
        {
            rig.play (0, 144000, 512, impulseAt (impulse), {}, {});
            int nonZero = 0;
            std::int64_t position = -1;

            for (std::int64_t i = 0; i < (std::int64_t) rig.outL.size(); ++i)
                if (std::abs (rig.outL[(std::size_t) i]) > 1.0e-9f)
                {
                    ++nonZero;
                    position = i;
                }

            check ("live-timing: placement 48 kHz: one impulse lands at T + 6 * 1920",
                   nonZero == 1 && position == expected
                   && rig.outL[(std::size_t) expected] == 1.0f
                   && rig.outR[(std::size_t) expected] == 1.0f);
            check ("live-timing: placement 48 kHz: everything else is silent",
                   std::count_if (rig.outR.begin(), rig.outR.end(),
                                  [] (float v) { return std::abs (v) > 1.0e-9f; }) == 1
                   && rig.outR[(std::size_t) expected] == 1.0f);
            check ("live-timing: placement 48 kHz: no late frames",
                   rig.core->getCounters().lateFrames.load() == 0);
        }
    }

    {
        Rig rig;
        FakeKomitesEngine::Options options;
        const bool started = rig.start (check, "placement varying blocks", 48000.0, 1000,
                                         options, false);

        if (started)
        {
            const std::array<int, 4> sizes { 64, 480, 1000, 333 };
            int sizeIndex = 0;

            for (std::int64_t timeline = 0; timeline < 144000;)
            {
                const auto count = (int) std::min<std::int64_t> (sizes[(std::size_t) sizeIndex],
                                                                 144000 - timeline);
                rig.block (timeline, count, true, false, impulseAt (impulse), {}, {});
                rig.waitForEngine();
                timeline += count;
                sizeIndex = (sizeIndex + 1) % (int) sizes.size();
            }

            std::int64_t found = -1;
            int nonZero = 0;

            for (std::int64_t i = 0; i < (std::int64_t) rig.outL.size(); ++i)
                if (std::abs (rig.outL[(std::size_t) i]) > 1.0e-9f)
                {
                    ++nonZero;
                    found = i;
                }

            check ("live-timing: placement with 64/480/1000/333 blocks: exact too",
                   nonZero == 1 && found == expected
                   && rig.outL[(std::size_t) expected] == 1.0f);
        }
    }
}

/** Magenta sometimes plays past full scale. */
void testPeaksHeld (const CheckFn& check)
{
    for (const double rate : { 48000.0, 44100.0 })
    {
        const auto label = juce::String (rate / 1000.0, 1) + " kHz";
        Rig rig;

        if (! rig.start (check, ("peaks " + label).toRawUTF8(), rate, 128, {}, false))
            return;

        rig.core->setHoldPeaks (true);

        // Quiet, then a hit of twice full scale every quarter of a second, then quiet again.
        const auto level = [rate] (std::int64_t t)
        {
            const double seconds = (double) t / rate, since = std::fmod (seconds, 0.25);
            return seconds < 1.0 || seconds >= 2.0 ? 0.3 : 0.3 + 1.7 * std::exp (-since * 80.0);
        };
        const Signal loud = [&] (std::int64_t start, float* left, float* right, int count)
        {
            for (int i = 0; i < count; ++i)
            {
                const auto t = start + i;
                left[i] = (float) (level (t) * std::sin (juce::MathConstants<double>::twoPi * 220.0 * (double) t / rate));
                right[i] = 0.5f * left[i];
            }
        };
        rig.play (0, (std::int64_t) (3.0 * rate), 128, loud, {}, {});

        const auto delay = (std::int64_t) kOutputLeadFrames * rig.fdev;
        float highest = 0.0f;
        double furthest = 0.0, steepest = 0.0, before = 0.0;
        bool linked = true;

        for (auto t = (std::int64_t) (0.5 * rate); t < rig.recordedEnd - delay; ++t)
        {
            float in[2] {};
            loud (t, in, in + 1, 1);
            const float left = rig.outL[(std::size_t) (t + delay)], right = rig.outR[(std::size_t) (t + delay)];
            highest = std::max (highest, std::abs (left));

            if (const double seconds = (double) t / rate; seconds < 0.99 || seconds > 2.75)
                furthest = std::max (furthest, (double) std::abs (left - in[0]));

            linked = linked && std::abs (right - 0.5f * left) < 0.01f;

            const double gain = std::abs (in[0]) > 0.1f ? left / in[0] : 0.0;

            if (gain > 0.0 && before > 0.0)
                steepest = std::max (steepest, std::abs (gain - before));

            before = gain;
        }

        check ("live-timing: peaks " + label + ": what is past full scale comes out at it (" + juce::String (highest, 3) + ")",
               highest > 0.95f && highest <= 1.0f);
        check ("live-timing: peaks " + label + ": what is quieter comes out as it was (" + juce::String (furthest, 5) + ")", furthest < 0.003);
        check ("live-timing: peaks " + label + ": the gain glides, and both sides share it (" + juce::String (steepest, 3) + " at most in a step)",
               steepest < 0.02 && linked);
    }
}

void testPlacement44k (const CheckFn& check)
{
    constexpr std::int64_t impulse = 44100 + 77;
    constexpr std::int64_t fdev = 1764;
    constexpr std::int64_t expected = impulse + 6 * fdev;

    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "placement 44.1 kHz", 44100.0, 512, options, false);

    if (! started)
        return;

    rig.play (0, 132300, 512, impulseAt (impulse), {}, {});

    double totalEnergy = 0.0;
    double windowEnergy = 0.0;
    std::int64_t peak = -1;
    double peakValue = 0.0;

    for (std::int64_t i = 0; i < (std::int64_t) rig.outL.size(); ++i)
    {
        const auto value = (double) rig.outL[(std::size_t) i];
        const auto energy = value * value;
        totalEnergy += energy;

        if (std::abs (value) > peakValue)
        {
            peakValue = std::abs (value);
            peak = i;
        }

        if (std::abs (i - expected) <= 16)
            windowEnergy += energy;
    }

    check ("live-timing: placement 44.1 kHz: the peak is at T + 6 * 1764 within a sample",
           peak >= expected - 1 && peak <= expected + 1);
    check ("live-timing: placement 44.1 kHz: 90% of the energy is within 16 samples",
           totalEnergy > 0.0 && windowEnergy >= 0.9 * totalEnergy);
    check ("live-timing: placement 44.1 kHz: no late frames",
           rig.core->getCounters().lateFrames.load() == 0);
}

void testTapAfterPlayer (const CheckFn& check)
{
    constexpr std::int64_t impulse = 48000 + 321;
    constexpr std::int64_t expected = impulse + 6 * 1920;

    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "tap after the player", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.play (0, 144000, 512, impulseAt (impulse), {}, {}, true);

    int nonZero = 0;
    std::int64_t found = -1;

    for (std::int64_t i = 0; i < (std::int64_t) rig.outL.size(); ++i)
        if (std::abs (rig.outL[(std::size_t) i]) > 1.0e-9f)
        {
            ++nonZero;
            found = i;
        }

    check ("live-timing: tap after the player: placement stays exact",
           nonZero == 1 && found == expected
           && rig.outL[(std::size_t) expected] == 1.0f);
    check ("live-timing: tap after the player: no source timeouts",
           rig.core->getCounters().sourceTimeouts.load() == 0);
}

void testNoAllocation (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "no allocation", 48000.0, 512, options, false);

    if (! started)
        return;

    float* channels[2] = { rig.clipL.data(), rig.clipR.data() };
    float* sourceChannels[2] = { rig.srcL.data(), rig.srcR.data() };

    std::uint64_t liveAllocations = 0;

    for (int i = 0; i < 1000; ++i)
    {
        const auto timeline = (std::int64_t) i * 512;
        ScopedAllocationCounter counter;
        const auto stamp = rig.hub->stamp (timeline, 512, true);
        rig.hub->write (rig.src, stamp.stream, sourceChannels, 2, 512);
        rig.core->process (channels, 2, { timeline, 512, true, false });
        liveAllocations += counter.getCount();
        rig.waitForEngine();
    }

    check ("live-timing: no allocation: 1000 live blocks allocate nothing",
           liveAllocations == 0);

    rig.core->setLive (false);
    std::uint64_t idleAllocations = 0;

    for (int i = 0; i < 100; ++i)
    {
        const auto timeline = 512000 + (std::int64_t) i * 512;
        ScopedAllocationCounter counter;
        rig.core->process (channels, 2, { timeline, 512, true, false });
        idleAllocations += counter.getCount();
    }

    check ("live-timing: no allocation: 100 blocks while not live allocate nothing",
           idleAllocations == 0);

    rig.core->setLive (true);
    std::uint64_t renderAllocations = 0;

    for (int i = 0; i < 100; ++i)
    {
        const auto timeline = 563200 + (std::int64_t) i * 512;
        ScopedAllocationCounter counter;
        rig.core->process (channels, 2, { timeline, 512, true, true });
        renderAllocations += counter.getCount();
    }

    check ("live-timing: no allocation: 100 rendering blocks allocate nothing",
           renderAllocations == 0);
}

void testLateFrame (const CheckFn& check)
{
    {
        Rig rig;
        FakeKomitesEngine::Options options;
        options.skipAnswerOfFrame = 20;
        const bool started = rig.start (check, "late frame (skipped)", 48000.0, 512, options,
                                         false);

        if (started)
        {
            rig.play (0, 144000, 512, constant (0.5f), {}, {});
            check ("live-timing: late frame: exactly one frame is late",
                   rig.core->getCounters().lateFrames.load() == 1);

            const auto frame6 = valuesInFrame (rig, 6);
            const auto frame24 = valuesInFrame (rig, 24);
            const auto frame25 = valuesInFrame (rig, 25);
            const auto frame26 = valuesInFrame (rig, 26);
            const auto frame27 = valuesInFrame (rig, 27);
            const auto frame28 = valuesInFrame (rig, 28);

            bool earlyFramesOk = ! frame6.empty() && ! frame24.empty();

            for (std::int64_t f = 6; f <= 24; ++f)
                earlyFramesOk = earlyFramesOk && allNear (valuesInFrame (rig, f), 0.5f, 1.0e-6f);

            bool lateFramesOk = ! frame28.empty();

            for (std::int64_t f = 28; f < 75; ++f)
                lateFramesOk = lateFramesOk && allNear (valuesInFrame (rig, f), 0.5f, 1.0e-6f);

            check ("live-timing: late frame: frames 6..24 carry the echo", earlyFramesOk);

            std::vector<float> frame25Head (frame25.begin(), frame25.end() - 240);
            check ("live-timing: late frame: frame 25 fades out over its last 5 ms",
                   allNear (frame25Head, 0.5f, 1.0e-6f)
                   && std::abs (frame25.back()) < 0.01f
                   && frame25[(std::size_t) (frame25.size() - 240)] > 0.49f);
            check ("live-timing: late frame: frame 26 is silence",
                   allNear (frame26, 0.0f, 1.0e-9f));
            check ("live-timing: late frame: frame 27 fades in",
                   ! frame27.empty() && std::abs (frame27.front()) < 0.01f
                   && std::abs (frame27[239]) > 0.49f
                   && allNear (std::vector<float> (frame27.begin() + 240, frame27.end()),
                               0.5f, 1.0e-6f));
            check ("live-timing: late frame: frame 28 onwards carry the echo", lateFramesOk);
        }
    }

    {
        Rig rig;
        FakeKomitesEngine::Options options;
        options.lateAnswerOfFrame = 30;
        options.lateByFrames = 12;
        const bool started = rig.start (check, "late answer (after playback)", 48000.0, 512,
                                         options, false);

        if (started)
        {
            rig.play (0, 144000, 512, constant (0.5f), {}, {});
            check ("live-timing: late answer: exactly one frame is late",
                   rig.core->getCounters().lateFrames.load() == 1);

            const auto frame35 = valuesInFrame (rig, 35);
            const auto frame36 = valuesInFrame (rig, 36);
            const auto frame37 = valuesInFrame (rig, 37);

            std::vector<float> frame35Head (frame35.begin(), frame35.end() - 240);
            bool tailOk = ! frame37.empty();

            for (std::int64_t f = 38; f < 75; ++f)
                tailOk = tailOk && allNear (valuesInFrame (rig, f), 0.5f, 1.0e-6f);

            check ("live-timing: late answer: the late answer is never played",
                   allNear (frame36, 0.0f, 1.0e-9f)
                   && allNear (frame35Head, 0.5f, 1.0e-6f)
                   && ! frame37.empty() && std::abs (frame37.front()) < 0.01f
                   && tailOk);
        }
    }
}

void testSeekWhilePlaying (const CheckFn& check)
{
    constexpr std::int64_t seekTimeline = 480000;
    constexpr std::int64_t impulse = seekTimeline + 5000;
    constexpr std::int64_t expectedOffset = 5000 + 6 * 1920;

    Rig rig;
    FakeKomitesEngine::Options options;
    options.extraAnswerDelayFrames = 3;
    const bool started = rig.start (check, "seek while playing", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.play (0, 96000, 512, {}, {}, {});

    const auto hubEpochBefore = rig.hub->lastStampForTesting().epoch;
    const auto coreEpochBefore = rig.core->getEngineEpoch();
    const auto resetsBefore = rig.fake.resetsSeen (0);

    rig.block (seekTimeline, 512, true, false, {}, {}, {});
    rig.waitForEngine();
    const auto seekStamp = rig.hub->lastStampForTesting();

    check ("live-timing: seek: the hub stamp resets with a new epoch",
           seekStamp.reset && seekStamp.epoch == hubEpochBefore + 1u);
    check ("live-timing: seek: the core engine epoch goes up by one",
           rig.core->getEngineEpoch() == coreEpochBefore + 1u);

    rig.play (seekTimeline + 512, seekTimeline + 44100, 512, impulseAt (impulse), {}, {});
    rig.waitForEngine();

    check ("live-timing: seek: frame 0 of the new epoch carries kFlagReset",
           rig.fake.resetsSeen (0) == resetsBefore + 1);
    check ("live-timing: seek: answers from the old epoch are dropped",
           rig.core->getCounters().staleDropped.load() > 0);
    check ("live-timing: seek: the impulse lands exactly 6 frames after the seek",
           rig.sampleAt (seekStamp.stream + expectedOffset) == 1.0);
}

void testFreshStart (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "fresh start", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.play (0, 96000, 512, {}, {}, {});
    rig.waitForEngine();

    const auto hubEpochBefore = rig.hub->lastStampForTesting().epoch;
    const auto coreEpochBefore = rig.core->getEngineEpoch();
    const auto resetsBefore = rig.fake.resetsSeen (0);

    rig.core->requestFreshStart();
    rig.play (96000, 96000 + 48000, 512, {}, {}, {});
    rig.waitForEngine();

    check ("live-timing: fresh start: the core starts one new engine epoch",
           rig.core->getEngineEpoch() == coreEpochBefore + 1u);
    check ("live-timing: fresh start: the engine sees one reset",
           rig.fake.resetsSeen (0) == resetsBefore + 1);
    check ("live-timing: fresh start: the transport is not touched (no hub epoch)",
           rig.hub->lastStampForTesting().epoch == hubEpochBefore);

    rig.core->setLive (false);
    rig.core->requestFreshStart();
    const auto epochNotLive = rig.core->getEngineEpoch();
    rig.play (96000 + 48000, 96000 + 48000 + 512, 512, {}, {}, {}); // one block not live
    rig.core->setLive (true);
    rig.play (96000 + 48000 + 512, 96000 + 48000 + 4096, 512, {}, {}, {});
    check ("live-timing: fresh start: a request while not live is ignored",
           rig.core->getEngineEpoch() == epochNotLive + 1u); // the one epoch is from going live
}

void testCycleWrap (const CheckFn& check)
{
    constexpr std::int64_t loopStart = 48000;
    constexpr std::int64_t loopEnd = 148000;
    constexpr std::int64_t impulse = loopEnd - 1000;
    constexpr int laps = 4;

    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "cycle wrap", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.hub->setLoop ({ true, loopStart, loopEnd });

    int resetsBefore = rig.fake.resetsSeen (0);
    std::array<bool, 4> lapSeen { false, false, false, false };
    int wrapsSeen = 0;
    int lap = 0;
    std::int64_t timeline = loopStart;

    auto playPiece = [&] (std::int64_t start, int count)
    {
        rig.block (start, count, true, false, impulseAt (impulse), {}, {});
        rig.waitForEngine();

        const auto stamp = rig.hub->lastStampForTesting();

        if (stamp.lap < lapSeen.size())
            lapSeen[(std::size_t) stamp.lap] = true;

        if (stamp.wrapped)
            ++wrapsSeen;
    };

    while (lap < laps)
    {
        constexpr int requested = 512;
        const bool lastLap = lap == laps - 1;

        if (timeline + requested <= loopEnd)
        {
            playPiece (timeline, requested);
            timeline += requested;

            if (timeline == loopEnd)
            {
                timeline = loopStart;
                ++lap;
            }
        }
        else
        {
            const auto first = (int) (loopEnd - timeline);
            playPiece (timeline, first);

            if (lastLap)
            {
                ++lap;
                break;
            }

            const auto second = requested - first;
            playPiece (loopStart, second);
            timeline = loopStart + second;
            ++lap;
        }
    }

    for (std::int64_t tail = 0; tail < 12288;)
    {
        const auto count = (int) std::min<std::int64_t> (512, 12288 - tail);
        rig.block (loopStart + tail, count, true, false, impulseAt (impulse), {}, {});
        rig.waitForEngine();
        tail += count;
    }

    check ("live-timing: cycle wrap: the lap goes 0,1,2,3",
           lapSeen[0] && lapSeen[1] && lapSeen[2] && lapSeen[3]);
    check ("live-timing: cycle wrap: the three wraps are reported",
           wrapsSeen == laps - 1);
    check ("live-timing: cycle wrap: no reset is sent at a wrap",
           resetsBefore == 0 && rig.fake.resetsSeen (0) == 1);

    bool placementOk = true;
    juce::String lapErrors;

    for (int i = 0; i < laps; ++i)
    {
        const auto inputStream = (std::int64_t) i * (loopEnd - loopStart) + (impulse - loopStart);

        if (rig.sampleAt (inputStream + 6 * 1920) != 1.0)
        {
            placementOk = false;
            lapErrors << i << "=" << rig.sampleAt (inputStream + 6 * 1920) << " ";
        }
    }

    check (juce::String ("live-timing: cycle wrap: every lap's impulse lands exactly 6 frames later ")
               + lapErrors,
           placementOk);
}

void testStopThenPlay (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "stop then play", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.play (0, 48000, 512, {}, {}, {});
    const auto resetsBefore = rig.fake.resetsSeen (0);

    rig.block (48000, 512, false, false, {}, {}, {});
    check ("live-timing: stop then play: a stopped block does not move the stream",
           rig.hub->lastStampForTesting().stream == 48000);
    check ("live-timing: stop then play: the stopped block is not a reset",
           ! rig.hub->lastStampForTesting().reset);

    rig.block (48000, 512, true, false, {}, {}, {});
    const auto resumeStamp = rig.hub->lastStampForTesting();
    check ("live-timing: stop then play: resuming carries reset and a new epoch",
           resumeStamp.reset && resumeStamp.epoch == 2u);

    rig.play (48512, 96000, 512, {}, {}, {});
    rig.waitForEngine();
    check ("live-timing: stop then play: the fake sees one more reset",
           rig.fake.resetsSeen (0) == resetsBefore + 1);
}

void testRenderGuard (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "render guard", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.hub->stamp (0, 512, true);
    const auto before = rig.hub->lastStampForTesting();
    const auto fakeBefore = rig.fake.framesProcessed (0);
    const auto clipSignal = sineAt (48000.0, 220.0, 0.9f);
    std::vector<float> expectedL (512);
    std::vector<float> expectedR (512);
    bool equal = true;

    for (std::int64_t timeline = 0; timeline < 96000; timeline += 512)
    {
        std::fill (expectedL.begin(), expectedL.end(), 0.0f);
        std::fill (expectedR.begin(), expectedR.end(), 0.0f);
        clipSignal (timeline, expectedL.data(), expectedR.data(), 512);
        rig.block (timeline, 512, true, true, {}, {}, clipSignal, false);

        for (int i = 0; i < 512; ++i)
            equal = equal && rig.clipL[(std::size_t) i] == expectedL[(std::size_t) i]
                           && rig.clipR[(std::size_t) i] == expectedR[(std::size_t) i];
    }

    const auto after = rig.hub->lastStampForTesting();

    check ("live-timing: render guard: rendering passes the clip through bit for bit", equal);
    check ("live-timing: render guard: nothing is pushed while rendering",
           rig.core->getCounters().framesIn.load() == 0
           && rig.fake.framesProcessed (0) == fakeBefore);
    check ("live-timing: render guard: the hub's last stamp is unchanged",
           after.stream == before.stream && after.timelineSample == before.timelineSample
           && after.epoch == before.epoch && after.lap == before.lap
           && after.reset == before.reset && after.wrapped == before.wrapped);
}

void testLiveSource (const CheckFn& check)
{
    constexpr std::int64_t impulse = 48000 + 100;
    constexpr std::int64_t rt = 480;

    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "live source", 48000.0, 512, options, true);

    if (! started)
        return;

    rig.core->setRtSamples (rt);
    rig.play (0, 144000, 512, impulseAt (impulse), impulseAt (impulse + rt), {});

    std::int64_t found = -1;
    int nonZero = 0;

    for (std::int64_t i = 0; i < (std::int64_t) rig.outL.size(); ++i)
        if (std::abs (rig.outL[(std::size_t) i]) > 1.0e-9f)
        {
            ++nonZero;
            found = i;
        }

    check ("live-timing: live source: the mic is aligned with the stems",
           nonZero == 1 && found == impulse + 6 * 1920
           && rig.outL[(std::size_t) (impulse + 6 * 1920)] == 2.0f);
}

/** A source that lies further off than a block: a track whose effects delay it, a microphone behind
    a slow sound card. The player waits for it, hears all of it, and answers on time. */
void testSourcesFarBehind (const CheckFn& check)
{
    constexpr std::int64_t impulse = 48000 + 100;
    constexpr std::int64_t expected = impulse + 6 * 1920;

    struct Case
    {
        const char* name;
        int block;
        int delay;
        std::int64_t rt;
        bool playerFirst;
    };

    for (const auto& c : { Case { "a delay inside the block", 512, 100, 0, false },
                           Case { "a delay of many blocks", 64, 1500, 0, true },
                           Case { "the longest delay", 512, 3840, 0, true },
                           Case { "a slow sound card", 512, 0, 2600, true },
                           Case { "a slow sound card and a delay", 256, 700, 1200, true } })
    {
        const auto name = juce::String ("live-timing: far behind: ") + c.name;
        Rig rig;

        if (! rig.start (check, c.name, 48000.0, c.block, FakeKomitesEngine::Options {}, c.rt > 0))
            return;

        rig.srcDelay = c.delay;
        rig.core->setRtSamples (c.rt);

        // The microphone hums all the way, so a hole in what the player hears shows.
        const auto mic = [&] (std::int64_t at, float* left, float* right, int count)
        {
            constant (0.25f) (at, left, right, count);
            impulseAt (impulse + c.rt) (at, left, right, count);
        };

        rig.play (0, 144000, c.block, impulseAt (impulse), c.rt > 0 ? Signal (mic) : Signal {}, {},
                  c.playerFirst);

        const auto floor = c.rt > 0 ? 0.25f : 0.0f;
        int holes = 0;

        for (std::int64_t i = 48000; i < 140000; ++i)
            holes += i != expected && rig.outL[(std::size_t) i] != floor ? 1 : 0;

        check (name + ": the answer comes on time",
               rig.outL[(std::size_t) expected] == (c.rt > 0 ? 2.0f : 1.0f));
        check (name + ": the player hears it without holes (" + juce::String (holes) + ")", holes == 0);
        check (name + ": and never goes on without it",
               rig.core->getCounters().sourceTimeouts.load() == 0
                   && rig.core->getCounters().lateFrames.load() == 0);
    }

    // At 44.1 kHz the resampler reads past the frame's end. The blocks end just there.
    Rig rig;

    if (! rig.start (check, "far behind 44.1 kHz", 44100.0, 441, FakeKomitesEngine::Options {}, false))
        return;

    rig.play (0, 132300, 441, constant (0.5f), {}, {});
    float worst = 0.0f;

    for (std::size_t i = 44100; i < 130000; ++i)
        worst = std::max (worst, std::abs (rig.outL[i] - 0.5f));

    check ("live-timing: far behind: 44.1 kHz: a steady sound stays steady (off by "
               + juce::String (worst, 4) + ")",
           worst < 0.005f);
}

void testNotLive (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "not live", 48000.0, 64, options, false, false);

    if (! started)
        return;

    const auto clipSignal = constant (0.5f);
    bool exact = true;

    for (std::int64_t timeline = 0; timeline < 48000; timeline += 64)
    {
        rig.block (timeline, 64, true, false, {}, {}, clipSignal);

        for (int i = 0; i < 64; ++i)
            exact = exact && rig.clipL[(std::size_t) i] == 0.5f
                           && rig.clipR[(std::size_t) i] == 0.5f;
    }

    check ("live-timing: not live: the clip passes through bit for bit", exact);
    check ("live-timing: not live: nothing is pushed",
           rig.core->getCounters().framesIn.load() == 0);

    const auto resetsBefore = rig.fake.resetsSeen (0);

    rig.core->setLive (true);

    for (std::int64_t timeline = 48000; timeline < 96000; timeline += 64)
    {
        rig.block (timeline, 64, true, false, {}, {}, clipSignal);
        rig.waitForEngine();
    }

    check ("live-timing: not live: going live starts a new engine epoch",
           rig.fake.resetsSeen (0) == resetsBefore + 1
           && rig.core->getEngineEpoch() >= 1u);

    double maxStep = 0.0;

    for (std::size_t i = 48001; i < 49000 && i < rig.outL.size(); ++i)
        maxStep = std::max (maxStep, std::abs ((double) rig.outL[i] - (double) rig.outL[i - 1]));

    const auto allowed = 0.5 / 480.0 * 1.25 + 1.0e-6;
    check ("live-timing: not live: the switch crossfades over 10 ms without jumps",
           rig.outL.size() > 49000 && maxStep <= allowed);

    check ("live-timing: not live: after the crossfade the wet path is silence",
           std::abs (rig.outL[48000 + 480 + 128]) < 0.01);
}

void testHubOnItsOwn (const CheckFn& check)
{
    KomitesListenHub hub;
    hub.setSampleRate (48000.0);

    bool contiguous = true;
    std::int64_t expectedStream = 0;

    for (int i = 0; i < 100; ++i)
    {
        const auto stamp = hub.stamp ((std::int64_t) i * 64, 64, true);
        contiguous = contiguous && stamp.stream == expectedStream
                     && stamp.timelineSample == (std::int64_t) i * 64;
        expectedStream += 64;
    }

    check ("live-timing: hub: contiguous blocks keep the stream contiguous", contiguous);

    const auto source = hub.addSource ("hub-only", false);
    std::vector<float> left (512, 0.0f);
    std::vector<float> right (512, 0.0f);

    const auto untouched = hub.readAdd (source, 0, 512, 1.0f, left.data(), right.data());
    check ("live-timing: hub: reading a range never written covers nothing",
           untouched == 0 && allNear (left, 0.0f, 0.0f));

    hub.setSampleRate (1000.0);
    const auto slow = hub.addSource ("slow", false);
    float monoA[100];
    float monoB[100];

    for (int i = 0; i < 100; ++i)
    {
        monoA[i] = 1.0f;
        monoB[i] = 1.0f;
    }

    const float* const channels[2] = { monoA, monoB };
    hub.write (slow, 0, channels, 2, 100);
    hub.write (slow, 10000, channels, 2, 100);

    std::fill (left.begin(), left.end(), 0.0f);
    std::fill (right.begin(), right.end(), 0.0f);
    const auto oldRange = hub.readAdd (slow, 0, 100, 1.0f, left.data(), right.data());
    check ("live-timing: hub: a range older than the ring covers nothing", oldRange == 0);

    std::fill (left.begin(), left.end(), 0.0f);
    std::fill (right.begin(), right.end(), 0.0f);
    const auto freshRange = hub.readAdd (slow, 10000, 100, 1.0f, left.data(), right.data());
    check ("live-timing: hub: a fresh range is covered",
           freshRange == 100 && allNear (std::vector<float> (left.begin(), left.begin() + 100),
                                          1.0f, 1.0e-6f));

    KomitesListenHub threaded;
    threaded.setSampleRate (48000.0);
    constexpr int iterations = 10000;
    std::vector<KomitesListenHub::Stamp> first ((std::size_t) iterations);
    std::vector<KomitesListenHub::Stamp> second ((std::size_t) iterations);
    std::barrier<> sync (2);

    auto worker = [&] (std::vector<KomitesListenHub::Stamp>& destination)
    {
        for (int i = 0; i < iterations; ++i)
        {
            sync.arrive_and_wait();
            destination[(std::size_t) i] = threaded.stamp ((std::int64_t) i * 64, 64, true);
            sync.arrive_and_wait();
        }
    };

    std::thread a (worker, std::ref (first));
    std::thread b (worker, std::ref (second));
    a.join();
    b.join();

    bool identical = true;

    for (int i = 0; i < iterations && identical; ++i)
    {
        const auto& x = first[(std::size_t) i];
        const auto& y = second[(std::size_t) i];
        identical = x.stream == y.stream && x.timelineSample == y.timelineSample
                    && x.epoch == y.epoch && x.lap == y.lap && x.reset == y.reset
                    && x.wrapped == y.wrapped;
    }

    check ("live-timing: hub: two threads stamping the same block agree", identical);

    // Slots: a returning track gets its own slot back; a full hub refuses a new track until a
    // retired slot is old enough to recycle (kReuseAfterMs, not waited for here).
    KomitesListenHub slots;
    slots.setSampleRate (48000.0);
    const auto firstId = slots.addSource ("track-a", false);
    slots.removeSource (firstId);
    const auto againId = slots.addSource ("track-a", true);
    check ("live-timing: hub: a removed track gets its slot back on return",
           againId == firstId && slots.findSource ("track-a") == firstId && slots.isSourceLive (againId));
    check ("live-timing: hub: adding the same track twice returns one slot",
           slots.addSource ("track-a", true) == firstId);

    for (int i = 1; i < KomitesListenHub::kMaxSources; ++i)
        slots.addSource ("track-" + juce::String (i), false);

    const bool fullRefuses = slots.addSource ("one-too-many", false) == -1;
    slots.removeSource (slots.findSource ("track-5"));
    const bool freshRetiredRefuses = slots.addSource ("one-too-many", false) == -1;
    check ("live-timing: hub: a full hub refuses a new track, even right after a removal",
           fullRefuses && freshRetiredRefuses);
}

void testResampler (const CheckFn& check)
{
    constexpr int samples = 48000;
    constexpr double frequency = 1000.0;

    std::vector<float> inputL ((std::size_t) samples);
    std::vector<float> inputR ((std::size_t) samples);

    for (int i = 0; i < samples; ++i)
    {
        const auto value = (float) (0.5 * std::sin (juce::MathConstants<double>::twoPi * frequency
                                                   * (double) i / 48000.0));
        inputL[(std::size_t) i] = value;
        inputR[(std::size_t) i] = value;
    }

    KomitesResampler down;
    KomitesResampler up;
    down.prepare (48000.0, 44100.0, 4096);
    up.prepare (44100.0, 48000.0, 4096);

    const auto latencyDown = (int) std::llround (down.getLatencyOutputSamples());
    const auto latencyUp = (int) std::llround (up.getLatencyOutputSamples());

    constexpr int chunk = 4096;
    std::vector<float> tempL (8192);
    std::vector<float> tempR (8192);
    std::vector<float> midL;
    std::vector<float> midR;
    std::vector<float> zeros (512, 0.0f);

    auto convert = [&] (KomitesResampler& resampler, const std::vector<float>& sourceL,
                        const std::vector<float>& sourceR, std::vector<float>& destinationL,
                        std::vector<float>& destinationR)
    {
        for (std::size_t offset = 0; offset < sourceL.size(); offset += (std::size_t) chunk)
        {
            const auto count = (int) std::min<std::size_t> ((std::size_t) chunk,
                                                            sourceL.size() - offset);
            const auto produced = resampler.process (sourceL.data() + offset,
                                                     sourceR.data() + offset, count,
                                                     tempL.data(), tempR.data(),
                                                     (int) tempL.size());

            destinationL.insert (destinationL.end(), tempL.begin(),
                                 tempL.begin() + produced);
            destinationR.insert (destinationR.end(), tempR.begin(),
                                 tempR.begin() + produced);
        }

        for (int flush = 0; flush < 4; ++flush)
        {
            const auto produced = resampler.process (zeros.data(), zeros.data(),
                                                     (int) zeros.size(), tempL.data(),
                                                     tempR.data(), (int) tempL.size());
            destinationL.insert (destinationL.end(), tempL.begin(),
                                 tempL.begin() + produced);
            destinationR.insert (destinationR.end(), tempR.begin(),
                                 tempR.begin() + produced);
        }
    };

    convert (down, inputL, inputR, midL, midR);

    const auto midSamples = (std::size_t) std::llround ((double) samples * 44100.0 / 48000.0);
    check ("live-timing: resampler: the first direction produced its samples",
           midL.size() >= (std::size_t) latencyDown + midSamples);

    std::vector<float> secondL (midL.begin() + latencyDown,
                                midL.begin() + latencyDown + (std::ptrdiff_t) midSamples);
    std::vector<float> secondR (midR.begin() + latencyDown,
                                midR.begin() + latencyDown + (std::ptrdiff_t) midSamples);

    std::vector<float> roundL;
    std::vector<float> roundR;
    convert (up, secondL, secondR, roundL, roundR);

    check ("live-timing: resampler: the round trip produced its samples",
           roundL.size() >= (std::size_t) latencyUp + (std::size_t) samples);

    double error = 0.0;
    double signal = 0.0;
    int compared = 0;

    for (int i = 1000; i < samples - 1000; ++i)
    {
        const auto value = (double) roundL[(std::size_t) (latencyUp + i)];
        const auto expected = (double) inputL[(std::size_t) i];
        error += (value - expected) * (value - expected);
        signal += expected * expected;
        ++compared;
    }

    const auto errorDb = 10.0 * std::log10 ((error + 1.0e-30) / (signal + 1.0e-30));
    check ("live-timing: resampler: the round trip matches within -60 dB",
           compared > 0 && errorDb <= -60.0);
}

double noiseRmsDb (const std::vector<float>& left, const std::vector<float>& right,
                   std::size_t from)
{
    double sum = 0.0;

    for (std::size_t i = from; i < left.size(); ++i)
        sum += 0.5 * ((double) left[i] * left[i] + (double) right[i] * right[i]);

    const auto count = (double) (left.size() - from);

    if (count <= 0.0 || sum <= 0.0)
        return -200.0;

    return 10.0 * std::log10 (sum / count);
}

void testAutoLeveller (const CheckFn& check)
{
    KomitesAutoLeveller leveller;
    leveller.prepare (48000.0);

    constexpr int block = 512;
    std::vector<float> left ((std::size_t) block);
    std::vector<float> right ((std::size_t) block);
    std::vector<float> historyL;
    std::vector<float> historyR;
    std::mt19937 rng (1234567u);
    std::uniform_real_distribution<float> uniform (-1.0f, 1.0f);

    auto runNoise = [&] (double targetRmsDb, int seconds)
    {
        const auto scale = (float) (std::pow (10.0, targetRmsDb / 20.0) * std::sqrt (3.0));
        historyL.clear();
        historyR.clear();

        for (int i = 0; i < 48000 * seconds / block; ++i)
        {
            for (int j = 0; j < block; ++j)
            {
                left[(std::size_t) j] = uniform (rng) * scale;
                right[(std::size_t) j] = uniform (rng) * scale;
            }

            leveller.process (left.data(), right.data(), block);
            historyL.insert (historyL.end(), left.begin(), left.end());
            historyR.insert (historyR.end(), right.begin(), right.end());
        }
    };

    runNoise (-30.0, 15);
    const auto measured = noiseRmsDb (historyL, historyR, historyL.size() - 48000);
    check ("live-timing: auto-leveller: -30 dBFS settles within 1 dB of -18 dBFS",
           std::abs (measured - (-18.0)) <= 1.0);

    leveller.reset();
    runNoise (-50.0, 10);
    const auto limited = noiseRmsDb (historyL, historyR, historyL.size() - 48000);
    check ("live-timing: auto-leveller: -50 dBFS is limited to +12 dB",
           leveller.currentGainDb() <= 12.001f && leveller.currentGainDb() >= 11.5f
           && std::abs (limited - (-38.0)) <= 1.0);

    const auto held = leveller.currentGainDb();

    for (int i = 0; i < 48000 / block; ++i)
    {
        std::fill (left.begin(), left.end(), 0.0f);
        std::fill (right.begin(), right.end(), 0.0f);
        leveller.process (left.data(), right.data(), block);
    }

    check ("live-timing: auto-leveller: silence holds the gain",
           std::abs (leveller.currentGainDb() - held) < 1.0e-4f);
}

void testCaptureRing (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    const bool started = rig.start (check, "capture ring", 48000.0, 512, options, false);

    if (! started)
        return;

    const auto source = sineAt (48000.0, 330.0, 0.4f);
    rig.play (0, 96000, 512, source, {}, {});

    std::vector<KomitesCaptureRing::BlockInfo> blocks;
    std::vector<float> capturedL (512);
    std::vector<float> capturedR (512);
    KomitesCaptureRing::BlockInfo info;
    bool contiguous = true;
    bool metadata = true;
    bool audio = true;
    std::int64_t expectedStream = 0;

    while (rig.core->getCaptureRing().read (info, capturedL.data(), capturedR.data(), 512))
    {
        contiguous = contiguous && info.stream == expectedStream;
        metadata = metadata && info.timelineSample == (std::int64_t) info.stream
                   && info.lap == 0u && info.epoch == rig.core->getEngineEpoch();

        if (info.stream + info.numSamples <= (std::int64_t) rig.outL.size())
        {
            for (int i = 0; i < info.numSamples; ++i)
                audio = audio
                        && capturedL[(std::size_t) i] == rig.outL[(std::size_t) (info.stream + i)]
                        && capturedR[(std::size_t) i] == rig.outR[(std::size_t) (info.stream + i)];
        }
        else
        {
            audio = false;
        }

        expectedStream += info.numSamples;
        blocks.push_back (info);
    }

    check ("live-timing: capture ring: the played stream is covered contiguously",
           contiguous && expectedStream == 96000 && ! blocks.empty());
    check ("live-timing: capture ring: timeline, lap and epoch are right", metadata);
    check ("live-timing: capture ring: the captured audio matches what was played", audio);
    check ("live-timing: capture ring: nothing overran",
           rig.core->getCaptureRing().getOverruns() == 0);
}

void testMarkerAnswer (const CheckFn& check)
{
    Rig rig;
    FakeKomitesEngine::Options options;
    options.answer = FakeKomitesEngine::Answer::marker;
    options.markerValue = 0.25f;
    const bool started = rig.start (check, "marker answer", 48000.0, 512, options, false);

    if (! started)
        return;

    rig.play (0, 96000, 512, constant (0.5f), {}, constant (0.9f));

    bool replaced = true;

    for (std::int64_t i = 6 * 1920; i < (std::int64_t) rig.outL.size(); ++i)
        replaced = replaced && rig.outL[(std::size_t) i] == 0.25f
                              && rig.outR[(std::size_t) i] == 0.25f;

    check ("live-timing: marker answer: the answer replaces the clip audio", replaced);
}

void testChordGuide (const CheckFn& check)
{
    constexpr double rate = 48000.0;
    constexpr std::int64_t lead = 6 * 1920;

    // CG-1: one call against a split at three different points, bit for bit.
    {
        ChordGuideTimeline timeline;
        timeline.sampleRate = rate;
        timeline.count = 2;
        timeline.segments[0] = guideToneSegment (48000, 96000, 220.0f, 0.1f);
        timeline.segments[0].numTones = 2;
        timeline.segments[0].hz[0] = 220.0f;
        timeline.segments[0].hz[1] = 330.0f;
        timeline.segments[1] = guideToneSegment (96000, 144000, 440.0f, 0.1f);

        constexpr int total = 160000;
        std::vector<float> wholeL ((std::size_t) total, 0.0f);
        std::vector<float> wholeR ((std::size_t) total, 0.0f);
        renderChordGuide (timeline, 0, total, 0, 1.0f, wholeL.data(), wholeR.data());

        bool same = true;
        bool channelsSame = true;

        for (int i = 0; i < total; ++i)
            channelsSame = channelsSame && wholeL[(std::size_t) i] == wholeR[(std::size_t) i];

        for (const std::int64_t split : { (std::int64_t) 1, (std::int64_t) 47123,
                                          (std::int64_t) 144961 })
        {
            std::vector<float> splitL ((std::size_t) total, 0.0f);
            std::vector<float> splitR ((std::size_t) total, 0.0f);
            renderChordGuide (timeline, 0, (int) split, 0, 1.0f, splitL.data(), splitR.data());
            renderChordGuide (timeline, split, total - (int) split, 0, 1.0f,
                              splitL.data() + split, splitR.data() + split);

            for (int i = 0; i < total; ++i)
                same = same && splitL[(std::size_t) i] == wholeL[(std::size_t) i]
                       && splitR[(std::size_t) i] == wholeR[(std::size_t) i];
        }

        bool zeroOutside = true;

        for (int i = 0; i < 47040; ++i)
            zeroOutside = zeroOutside && wholeL[(std::size_t) i] == 0.0f
                          && wholeR[(std::size_t) i] == 0.0f;

        for (int i = 144960; i < total; ++i)
            zeroOutside = zeroOutside && wholeL[(std::size_t) i] == 0.0f
                          && wholeR[(std::size_t) i] == 0.0f;

        bool nonZeroInside = false;

        for (int i = 48000; i < 96000 && ! nonZeroInside; ++i)
            nonZeroInside = wholeL[(std::size_t) i] != 0.0f;

        check ("live-timing: CG-1 the guide renders the same in any split",
               same && channelsSame && zeroOutside && nonZeroInside);
    }

    // CG-2: the guide plays the next chord ahead.
    {
        const std::int64_t s = 96000;
        ChordGuideTimeline timeline;
        timeline.sampleRate = rate;
        timeline.count = 2;
        timeline.segments[0] = guideToneSegment (s - 48000, s, 220.0f);
        timeline.segments[1] = guideToneSegment (s, s + 48000, 330.0f);

        const std::int64_t t0 = s - lead - 12000;
        const int count = (int) ((s - 2400) - t0);
        std::vector<float> left ((std::size_t) count, 0.0f);
        std::vector<float> right ((std::size_t) count, 0.0f);
        renderChordGuide (timeline, t0, count, lead, 1.0f, left.data(), right.data());

        const int beforeFrom = (int) ((s - lead - 9600) - t0);
        const int beforeTo = (int) ((s - lead - 4800) - t0);
        const int windowFrom = (int) ((s - lead + 2400) - t0);
        const int windowTo = (int) ((s - 2400) - t0);
        const double beforeDb = guideRatioDb (left.data() + beforeFrom, beforeTo - beforeFrom, rate,
                                              220.0, 330.0);
        const double aheadDb = guideRatioDb (left.data() + windowFrom, windowTo - windowFrom, rate,
                                             330.0, 220.0);

        check ("live-timing: CG-2 the guide plays the next chord ahead",
               beforeDb >= 20.0 && aheadDb >= 20.0);
    }

    // CG-3: the guide looks across the cycle wrap.
    {
        const std::int64_t loopEnd = 96000;
        ChordGuideTimeline timeline;
        timeline.sampleRate = rate;
        timeline.count = 2;
        timeline.looping = true;
        timeline.loopStart = 0;
        timeline.loopEnd = loopEnd;
        timeline.segments[0] = guideToneSegment (0, 48000, 330.0f);
        timeline.segments[1] = guideToneSegment (48000, loopEnd, 220.0f);

        const std::int64_t t0 = loopEnd - lead - 12000;
        const int count = (int) ((loopEnd - 2400) - t0);
        std::vector<float> left ((std::size_t) count, 0.0f);
        std::vector<float> right ((std::size_t) count, 0.0f);
        renderChordGuide (timeline, t0, count, lead, 1.0f, left.data(), right.data());

        const int beforeFrom = (int) ((loopEnd - lead - 9600) - t0);
        const int beforeTo = (int) ((loopEnd - lead - 4800) - t0);
        const int windowFrom = (int) ((loopEnd - lead + 2400) - t0);
        const int windowTo = (int) ((loopEnd - 2400) - t0);
        const double beforeDb = guideRatioDb (left.data() + beforeFrom, beforeTo - beforeFrom, rate,
                                              220.0, 330.0);
        const double aheadDb = guideRatioDb (left.data() + windowFrom, windowTo - windowFrom, rate,
                                             330.0, 220.0);

        check ("live-timing: CG-3 the guide looks across the cycle wrap",
               beforeDb >= 20.0 && aheadDb >= 20.0);
    }

    // CG-4: the guide reaches only the player's input.
    {
        ChordGuideTimeline guide;
        guide.sampleRate = rate;
        guide.count = 1;
        guide.segments[0] = guideToneSegment (0, 96000, 330.0f);

        {
            Rig rig;
            FakeKomitesEngine::Options options;

            if (! rig.start (check, "chord guide input", rate, 512, options, false))
                return;

            rig.setGuideSettings (guide, true, 0.0f, false);
            rig.play (0, 96000, 512, {}, {}, {});

            const int from = 30000;
            const int count = 30000;
            const double ratio = guideRatioDb (rig.outL.data() + from, count, rate, 330.0, 220.0);
            const double level = guideGoertzelPower (rig.outL.data() + from, count, rate, 330.0);
            check ("live-timing: CG-4 the guide reaches only the player's input: "
                   "the echoed output carries the guide's tone",
                   ratio >= 20.0 && level > 1.0 && rig.core->renderedGuideLastBlockForTesting());
        }

        {
            Rig rig;
            FakeKomitesEngine::Options options;

            if (! rig.start (check, "chord guide follow off", rate, 512, options, false))
                return;

            rig.setGuideSettings (guide, false, 0.0f, false);
            rig.play (0, 48000, 512, {}, {}, {});

            bool allZero = true;

            for (const auto value : rig.outL)
                allZero = allZero && value == 0.0f;

            for (const auto value : rig.outR)
                allZero = allZero && value == 0.0f;

            check ("live-timing: CG-4 the guide reaches only the player's input: "
                   "follow off is all zeros",
                   allZero && ! rig.core->renderedGuideLastBlockForTesting());
        }

        {
            Rig rig;
            FakeKomitesEngine::Options options;

            if (! rig.start (check, "chord guide not live", rate, 512, options, false, false))
                return;

            rig.setGuideSettings (guide, true, 0.0f, false);

            const auto clip = [] (std::int64_t timeline, float* left, float* right, int numSamples)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const auto value = (float) (((timeline + i) % 97) - 48) * 0.01f;
                    left[i] = value;
                    right[i] = -value;
                }
            };

            rig.play (0, 48000, 512, {}, {}, clip);
            bool exact = rig.outL.size() >= 48000 && rig.outR.size() >= 48000;

            for (int i = 0; i < 48000 && exact; ++i)
            {
                const auto expected = (float) (((std::int64_t) i % 97) - 48) * 0.01f;
                exact = rig.outL[(std::size_t) i] == expected
                        && rig.outR[(std::size_t) i] == -expected;
            }

            check ("live-timing: CG-4 the guide reaches only the player's input: "
                   "a not-live core passes the track audio bit for bit",
                   exact && rig.core->getCounters().framesIn.load() == 0);
        }
    }
}

/** A beat every half second, the first of each four a bar's first. */
BeatGuideTimeline halfSecondBeats (double rate, int count)
{
    BeatGuideTimeline guide;

    for (int beat = 0; beat < count; ++beat)
        guide.beats[(std::size_t) guide.count++] = { (std::int64_t) std::llround (beat * 0.5 * rate), beatGuideKind (beat % 4, 4) };

    return guide;
}

/** The loudest sample in the tenth of a second from `from`. */
float peakFrom (const std::vector<float>& audio, std::int64_t from, int count = 4800)
{
    float top = 0.0f;

    for (auto i = std::max<std::int64_t> (0, from); i < from + count && i < (std::int64_t) audio.size(); ++i)
        top = std::max (top, std::abs (audio[(std::size_t) i]));

    return top;
}

void testBeatGuide (const CheckFn& check)
{
    using Kind = BeatGuideTimeline::Kind;
    constexpr std::int64_t beat = 24000, lead = 6 * 1920;

    // BG-1: which beats of a bar are strong.
    {
        const auto strongIn = [] (int numerator)
        {
            juce::String text;

            for (int i = 0; i < numerator; ++i)
                text << (beatGuideKind (i, numerator) == Kind::first ? "F" : beatGuideKind (i, numerator) == Kind::strong ? "S" : ".");

            return text;
        };

        check ("live-timing: BG-1 the strong beats of a bar",
               strongIn (4) == "F.S." && strongIn (3) == "F.." && strongIn (2) == "F." && strongIn (5) == "F...."
                   && strongIn (6) == "F..S.." && strongIn (8) == "F...S..." && strongIn (12) == "F..S..S..S..");
    }

    // BG-2: it follows the song's tempo and time signature changes.
    {
        AudioSession session (false);
        auto& edit = session.getEdit();
        TempoMapController map (edit);
        map.setTempoAtBeat (0.0, 120.0);
        map.setSignatureAtBeat (0.0, 4, 4);
        map.setTempoAtBeat (8.0, 60.0);
        map.setSignatureAtBeat (8.0, 3, 4);
        const auto guide = buildBeatGuideTimeline (edit, 48000.0);
        bool placed = guide.count > 100;

        for (int i = 0; i < 20 && placed; ++i)
        {
            const auto expected = i < 8 ? i * beat : 8 * beat + (i - 8) * 48000;
            placed = std::abs (guide.beats[(std::size_t) i].at - expected) <= 1
                     && guide.beats[(std::size_t) i].kind == (i < 8 ? beatGuideKind (i % 4, 4) : beatGuideKind ((i - 8) % 3, 3));
        }

        check ("live-timing: BG-2 the beat follows the song's tempo and time signature", placed);
    }

    // BG-3: with nothing to hear the player hears the beat, exactly on it, at every rate.
    for (const double rate : { 48000.0, 44100.0 })
    {
        Rig rig;

        if (! rig.start (check, "beat guide", rate, 512, {}, false))
            return;

        rig.core->setBeatGuide (halfSecondBeats (rate, 16));
        const auto step = (std::int64_t) (rate / 2.0);
        const auto late = (std::int64_t) (6.0 * rate / 25.0);
        rig.play (0, 6 * step + late, 512, {}, {}, {});
        bool onTime = true, quietBefore = true;
        BeatGuideSounds sounds;
        sounds.prepare (rate);

        for (int i = 1; i < 6; ++i)
        {
            const auto at = i * step + late;
            quietBefore = quietBefore && peakFrom (rig.outL, at - (std::int64_t) (0.2 * rate), (int) (0.195 * rate)) < 0.01f;

            if (rate == 48000.0)
                for (int k = 0; k < 480; ++k)
                    onTime = onTime && std::abs (rig.outL[(std::size_t) (at + k)] - sounds.get (beatGuideKind (i % 4, 4))[(std::size_t) k]) < 1.0e-5f;
            else
                onTime = onTime && peakFrom (rig.outL, at, 441) > 0.03f;
        }

        check ("live-timing: BG-3 with nothing to hear, the player hears the beat on time at " + juce::String (rate, 0),
               onTime && quietBefore);
    }

    // BG-4: a rhythm of its own to follow silences it, a held note does not, and it comes back.
    {
        const auto hits = [] (std::int64_t from, std::int64_t to)
        {
            return [from, to] (std::int64_t timeline, float* left, float* right, int numSamples)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const auto t = timeline + i;
                    const auto into = (t + 6000) % 12000; // off the beat, so that the two can be told apart
                    left[i] = right[i] = t >= from && t < to && into < 240 ? (into % 2 == 0 ? 0.2f : -0.2f) : 0.0f;
                }
            };
        };

        Rig rig;

        if (! rig.start (check, "beat guide and a band", 48000.0, 512, {}, false))
            return;

        rig.core->setBeatGuide (halfSecondBeats (48000.0, 32));
        rig.play (0, 18 * beat, 512, hits (0, 8 * beat), {}, {});
        bool silent = true, back = true;

        for (int i = 3; i < 12; ++i)
            silent = silent && peakFrom (rig.outL, i * beat + lead, 2400) < 0.001f;

        for (int i = 14; i < 17; ++i)
            back = back && peakFrom (rig.outL, i * beat + lead, 2400) > 0.03f;

        check ("live-timing: BG-4 a band is heard as it is, without the beat", silent);
        check ("live-timing: BG-4 the beat is back when the band has stopped", back);

        const auto held = [] (std::int64_t timeline, float* left, float* right, int numSamples)
        {
            for (int i = 0; i < numSamples; ++i)
                left[i] = right[i] = 0.1f * (float) std::sin (0.0288 * (double) (timeline + i));
        };

        Rig pad;

        if (! pad.start (check, "beat guide and a pad", 48000.0, 512, {}, false))
            return;

        pad.core->setBeatGuide (halfSecondBeats (48000.0, 32));
        pad.play (0, 8 * beat, 512, held, {}, {});
        bool overPad = true;

        for (int i = 3; i < 7; ++i)
        {
            float top = 0.0f;

            for (int k = 0; k < 480; ++k)
            {
                float pads[1], unused[1];
                held (i * beat + k, pads, unused, 1);
                top = std::max (top, std::abs (pad.outL[(std::size_t) (i * beat + lead + k)] - pads[0]));
            }

            overPad = overPad && top > 0.03f;
        }

        check ("live-timing: BG-4 a held chord gives no tempo, so the beat stays", overPad);

        // The noises of a room, and one chord a second: neither is a rhythm to follow.
        const auto everyHit = [] (std::int64_t gap, float level)
        {
            BeatGuidePlayer guide;
            guide.prepare (48000.0);
            std::vector<float> audio ((std::size_t) (6 * beat), 0.0f);

            for (std::size_t i = 0; i < audio.size(); ++i)
                if ((std::int64_t) i % gap < 240)
                    audio[i] = i % 2 == 0 ? level : -level;

            guide.listen (audio.data(), audio.data(), (int) audio.size());
            return guide.hearsRhythm();
        };

        check ("live-timing: BG-4 small noises and slow chords leave the beat on, a band does not",
               ! everyHit (12000, 0.0002f) && ! everyHit (2 * beat, 0.2f) && everyHit (12000, 0.2f) && everyHit (beat, 0.2f));
    }

    // BG-5: across the end of a cycle, and any split gives the same.
    {
        BeatGuidePlayer whole, parts;
        whole.prepare (48000.0);
        parts.prepare (48000.0);
        const auto guide = halfSecondBeats (48000.0, 8);
        std::vector<float> a (96000, 0.0f), aR (a), b (a), bR (a);
        whole.render (guide, 0, 96000, a.data(), aR.data());

        for (int at = 0, size = 1; at < 96000; at += size, size = size * 7 % 1999 + 1)
        {
            size = std::min (size, 96000 - at);
            parts.render (guide, at, size, b.data() + at, bR.data() + at);
        }

        check ("live-timing: BG-5 the beat renders the same in any split", a == b && a == aR && b == bR);
    }

    // BG-6: the band never plays it: a player that isn't live lets the track through untouched.
    {
        Rig rig;

        if (! rig.start (check, "beat guide not live", 48000.0, 512, {}, false, false))
            return;

        rig.core->setBeatGuide (halfSecondBeats (48000.0, 8));
        rig.play (0, 2 * beat, 512, {}, {}, {});
        check ("live-timing: BG-6 nobody but the player hears the beat", peakFrom (rig.outL, 0, (int) (2 * beat)) == 0.0f);
    }
}

void testDucking (const CheckFn& check)
{
    constexpr double rate = 48000.0;
    constexpr int blockSize = 512;
    constexpr std::int64_t onset = 96 * blockSize;
    constexpr std::int64_t stop = 192 * blockSize;
    constexpr std::int64_t total = 296 * blockSize;
    constexpr float marker = 0.5f;

    // DK-1: the player ducks under a live input.
    {
        Rig rig;
        FakeKomitesEngine::Options options;
        options.answer = FakeKomitesEngine::Answer::marker;
        options.markerValue = marker;

        if (! rig.start (check, "ducking", rate, blockSize, options, true))
            return;

        rig.core->setInteract (1.0f);
        rig.core->setPresenceDip (false);

        const auto micSignal = [=] (std::int64_t timeline, float* left, float* right,
                                    int numSamples)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const auto t = timeline + i;
                const float value = (t >= onset && t < stop) ? 0.1f : 0.0f;
                left[i] = value;
                right[i] = value;
            }
        };

        rig.play (0, total, blockSize, {}, micSignal, {});

        const auto rms = [&rig] (std::int64_t from, std::int64_t to)
        {
            double sum = 0.0;
            const auto end = std::min (to, (std::int64_t) rig.outL.size());

            for (std::int64_t i = from; i < end; ++i)
                sum += (double) rig.outL[(std::size_t) i] * (double) rig.outL[(std::size_t) i];

            return end > from ? std::sqrt (sum / (double) (end - from)) : 0.0;
        };

        const double duckedDb = 20.0 * std::log10 ((rms (onset + 2400, onset + 2880) + 1.0e-30)
                                                   / (double) marker);
        check ("live-timing: DK-1 the player ducks under a live input: at least 4 dB lower "
               "within 60 ms",
               duckedDb <= -4.0);

        const double recoveredDb = 20.0 * std::log10 (
            (rms (stop + 48000, stop + 48000 + 2048) + 1.0e-30) / (double) marker);
        check ("live-timing: DK-1 the player ducks under a live input: back within 0.5 dB "
               "one second after the mic stops",
               std::abs (recoveredDb) <= 0.5);

        double maxStep = 0.0;
        const auto first = (std::int64_t) 6 * 1920 + 1;

        for (std::int64_t i = first; i < (std::int64_t) rig.outL.size(); ++i)
        {
            const double previousL = (double) rig.outL[(std::size_t) (i - 1)] / (double) marker;
            const double currentL = (double) rig.outL[(std::size_t) i] / (double) marker;
            maxStep = std::max (maxStep, std::abs (currentL - previousL));

            if (i < (std::int64_t) rig.outR.size())
            {
                const double previousR = (double) rig.outR[(std::size_t) (i - 1)] / (double) marker;
                const double currentR = (double) rig.outR[(std::size_t) i] / (double) marker;
                maxStep = std::max (maxStep, std::abs (currentR - previousR));
            }
        }

        check ("live-timing: DK-1 the player ducks under a live input: no per-sample gain "
               "step exceeds 0.01",
               maxStep <= 0.01);
    }

    {
        Rig rig;
        FakeKomitesEngine::Options options;
        options.answer = FakeKomitesEngine::Answer::marker;
        options.markerValue = marker;

        if (! rig.start (check, "ducking interact zero", rate, blockSize, options, true))
            return;

        rig.core->setInteract (0.0f);
        rig.play (0, 96 * blockSize, blockSize, {}, constant (0.1f), {});

        bool identical = rig.outL.size() >= (std::size_t) (96 * blockSize)
                         && rig.outR.size() >= (std::size_t) (96 * blockSize);

        for (std::int64_t i = 6 * 1920;
             i < 96 * blockSize && identical; ++i)
            identical = rig.outL[(std::size_t) i] == marker
                        && rig.outR[(std::size_t) i] == marker;

        check ("live-timing: DK-1 the player ducks under a live input: interact 0 is "
               "bit-identical to the marker answer",
               identical);
    }

    // DK-2: captured passes are not ducked.
    {
        constexpr float captureMarker = 0.25f;
        Rig rig;
        FakeKomitesEngine::Options options;
        options.answer = FakeKomitesEngine::Answer::marker;
        options.markerValue = captureMarker;

        if (! rig.start (check, "ducking capture", rate, blockSize, options, true))
            return;

        rig.core->setInteract (1.0f);
        rig.play (0, 96000, blockSize, {}, constant (0.1f), {});

        std::vector<float> capturedL (96000, 0.0f);
        std::vector<float> capturedR (96000, 0.0f);
        std::vector<float> bufferL ((std::size_t) blockSize, 0.0f);
        std::vector<float> bufferR ((std::size_t) blockSize, 0.0f);
        KomitesCaptureRing::BlockInfo info;
        bool any = false;

        while (rig.core->getCaptureRing().read (info, bufferL.data(), bufferR.data(), blockSize))
        {
            any = true;

            for (int i = 0; i < info.numSamples; ++i)
            {
                const auto position = info.stream + i;

                if (position >= 0 && position < 96000)
                {
                    capturedL[(std::size_t) position] = bufferL[(std::size_t) i];
                    capturedR[(std::size_t) position] = bufferR[(std::size_t) i];
                }
            }
        }

        bool raw = any;

        for (std::int64_t i = 6 * 1920; i < 96000 && raw; ++i)
            raw = capturedL[(std::size_t) i] == captureMarker
                  && capturedR[(std::size_t) i] == captureMarker;

        double sum = 0.0;

        for (std::int64_t i = 72000; i < 91200; ++i)
            sum += (double) rig.outL[(std::size_t) i] * (double) rig.outL[(std::size_t) i];

        const double outputDb = 20.0 * std::log10 (
            (std::sqrt (sum / 19200.0) + 1.0e-30) / (double) captureMarker);

        check ("live-timing: DK-2 captured passes are not ducked", raw && outputDb <= -4.0);
    }

    // DK-3: the presence dip cuts only around 2.5 kHz.
    {
        const auto tones = [rate] (std::int64_t timeline, float* left, float* right, int numSamples)
        {
            constexpr double twoPi = juce::MathConstants<double>::twoPi;

            for (int i = 0; i < numSamples; ++i)
            {
                const auto t = (double) (timeline + i);
                const auto value = (float) (0.3 * std::sin (twoPi * 2500.0 * t / rate)
                                            + 0.3 * std::sin (twoPi * 200.0 * t / rate));
                left[i] = value;
                right[i] = value;
            }
        };

        const auto measure = [] (const Rig& rig, double frequency)
        {
            return guideGoertzelPower (rig.outL.data() + 96000, 24000, rate, frequency);
        };

        Rig base;

        {
            FakeKomitesEngine::Options options;

            if (! base.start (check, "presence dip baseline", rate, blockSize, options, true))
                return;

            base.core->setInteract (1.0f);
            base.play (0, 144000, blockSize, tones, {}, {});
        }

        Rig off;

        {
            FakeKomitesEngine::Options options;

            if (! off.start (check, "presence dip off", rate, blockSize, options, true))
                return;

            off.core->setInteract (1.0f);
            off.core->setPresenceDip (false);
            off.play (0, 144000, blockSize, tones, constant (0.1f), {});
        }

        Rig on;

        {
            FakeKomitesEngine::Options options;

            if (! on.start (check, "presence dip on", rate, blockSize, options, true))
                return;

            on.core->setInteract (1.0f);
            on.core->setPresenceDip (true);
            on.play (0, 144000, blockSize, tones, constant (0.1f), {});
        }

        const double base2500 = measure (base, 2500.0);
        const double base200 = measure (base, 200.0);
        const double off2500 = measure (off, 2500.0);
        const double off200 = measure (off, 200.0);
        const double on2500 = measure (on, 2500.0);
        const double on200 = measure (on, 200.0);
        const double dropOff2500 = 10.0 * std::log10 ((base2500 + 1.0e-30) / (off2500 + 1.0e-30));
        const double dropOff200 = 10.0 * std::log10 ((base200 + 1.0e-30) / (off200 + 1.0e-30));
        const double dropOn2500 = 10.0 * std::log10 ((base2500 + 1.0e-30) / (on2500 + 1.0e-30));
        const double dropOn200 = 10.0 * std::log10 ((base200 + 1.0e-30) / (on200 + 1.0e-30));

        check ("live-timing: DK-3 the presence dip cuts only around 2.5 kHz: with the dip on "
               "2.5 kHz drops at least 2 dB more",
               dropOn2500 - dropOn200 >= 2.0);
        check ("live-timing: DK-3 the presence dip cuts only around 2.5 kHz: with the dip off "
               "both drop the same",
               std::abs (dropOff2500 - dropOff200) <= 0.3);
    }
}

} // namespace

/** L6: two players on two voices of one engine. Player A hears the stems and player B hears
    player A, so B's answer to A's answer must land exactly six frames after A's: placement is
    exact for both and a player listening to another does not drift. */
void testTwoVoices (const CheckFn& check)
{
    constexpr double rate = 48000.0;
    constexpr int blockSize = 512;
    constexpr std::int64_t impulse = 48000 + 77;
    constexpr std::int64_t expectedA = impulse + 6 * 1920;
    constexpr std::int64_t expectedB = expectedA + 6 * 1920;
    constexpr std::int64_t total = 192000;

    KomitesEngineClient client { 2 };
    FakeKomitesEngine fake;
    juce::String error;

    const bool opened = client.openChannelsOnly (error);
    const bool started = opened
                         && fake.start (client.getMappingName(), client.getEventName(),
                                        client.getPipeName(), FakeKomitesEngine::Options {}, error);
    const bool ready = started
                       && waitFor ([&client]() { return client.getStatus().state == kStateReady; },
                                   3000);
    check ("live-timing: two voices: the two-voice fake engine is ready", ready);

    if (! ready)
        return;

    KomitesListenHub hub;
    hub.setSampleRate (rate);
    const auto stems = hub.addSource ("stems", false);
    const auto playerA = hub.addSource ("playerA", false);

    KomitesPlayerCore a (hub);
    KomitesPlayerCore b (hub);
    KomitesPlayerCore* cores[2] = { &a, &b };

    for (int v = 0; v < 2; ++v)
    {
        cores[v]->prepare (rate, blockSize);
        cores[v]->setClient (&client, v);
        cores[v]->setLive (true);
        cores[v]->setAutoLevel (false);
    }

    KomitesPlayerCore::Selection hearsStems;
    hearsStems.count = 1;
    hearsStems.ids[0] = stems;
    hearsStems.gains[0] = 1.0f;
    a.setSources (hearsStems);

    KomitesPlayerCore::Selection hearsA = hearsStems;
    hearsA.ids[0] = playerA;
    b.setSources (hearsA);

    std::vector<float> stemsL ((std::size_t) blockSize), stemsR ((std::size_t) blockSize);
    std::vector<float> aL ((std::size_t) blockSize), aR ((std::size_t) blockSize);
    std::vector<float> bL ((std::size_t) blockSize), bR ((std::size_t) blockSize);
    std::vector<float> outA ((std::size_t) total, 0.0f), outB ((std::size_t) total, 0.0f);
    const auto stemSignal = impulseAt (impulse);
    bool engineKeptUp = true;

    for (std::int64_t timeline = 0; timeline < total; timeline += blockSize)
    {
        const auto n = (int) std::min<std::int64_t> (blockSize, total - timeline);
        std::fill (stemsL.begin(), stemsL.end(), 0.0f);
        std::fill (stemsR.begin(), stemsR.end(), 0.0f);
        std::fill (aL.begin(), aL.end(), 0.0f);
        std::fill (aR.begin(), aR.end(), 0.0f);
        std::fill (bL.begin(), bL.end(), 0.0f);
        std::fill (bR.begin(), bR.end(), 0.0f);
        stemSignal (timeline, stemsL.data(), stemsR.data(), n);

        // The stems' tap, player A, A's own tap (so B can hear it), then player B: the order a
        // Tracktion graph gives a player that listens to another.
        const auto stamp = hub.stamp (timeline, n, true);
        float* stemChannels[2] = { stemsL.data(), stemsR.data() };
        hub.write (stems, stamp.stream, stemChannels, 2, n);

        float* aChannels[2] = { aL.data(), aR.data() };
        a.process (aChannels, 2, KomitesPlayerCore::Block { timeline, n, true, false });
        hub.write (playerA, stamp.stream, aChannels, 2, n);

        float* bChannels[2] = { bL.data(), bR.data() };
        b.process (bChannels, 2, KomitesPlayerCore::Block { timeline, n, true, false });

        for (int i = 0; i < n; ++i)
        {
            outA[(std::size_t) (stamp.stream + i)] = aL[(std::size_t) i];
            outB[(std::size_t) (stamp.stream + i)] = bL[(std::size_t) i];
        }

        const auto pushedA = a.getCounters().framesIn.load (std::memory_order_acquire);
        const auto pushedB = b.getCounters().framesIn.load (std::memory_order_acquire);
        engineKeptUp = waitFor ([&]()
                                {
                                    return (std::uint64_t) fake.framesProcessed (0) >= pushedA
                                           && (std::uint64_t) fake.framesProcessed (1) >= pushedB;
                                }, 5000)
                       && engineKeptUp;
    }

    auto onlyAt = [] (const std::vector<float>& out, std::int64_t at)
    {
        for (std::int64_t i = 0; i < (std::int64_t) out.size(); ++i)
            if ((std::abs (out[(std::size_t) i]) > 1.0e-9f) != (i == at))
                return false;

        return out[(std::size_t) at] == 1.0f;
    };

    check ("live-timing: two voices: the fake answered both voices for every frame", engineKeptUp);
    check ("live-timing: two voices: player A's impulse lands at T + 6 * 1920",
           onlyAt (outA, expectedA));
    check ("live-timing: two voices: player B, hearing A, lands at T + 12 * 1920 (no drift)",
           onlyAt (outB, expectedB));
    check ("live-timing: two voices: no late frames on either player",
           a.getCounters().lateFrames.load() == 0 && b.getCounters().lateFrames.load() == 0);
}

//==================================================================================================
// L4: section styles, lap styles and Tacet

namespace {

namespace te = tracktion;

bool pumpUntil (const std::function<bool()>& predicate, int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

    for (;;)
    {
        if (predicate())
            return true;

        if (juce::Time::getMillisecondCounter() >= deadline)
            return false;

        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
            mm->runDispatchLoopUntil (2);
        else
            juce::Thread::sleep (2);
    }
}

bool waitForEnginePackets (const KomitesPlayerCore& core, const FakeKomitesEngine& fake,
                           int timeoutMs = 5000)
{
    const auto pushed = core.getCounters().framesIn.load (std::memory_order_acquire);
    return pumpUntil ([&]
                      {
                          return (std::uint64_t) fake.framesProcessed (0) >= pushed;
                      }, timeoutMs);
}

void serviceTick (AudioSession& session)
{
    if (auto* service = session.getKomitesService())
        service->tickForTesting();
}

juce::Array<int> tokenSet (int base)
{
    juce::Array<int> tokens;

    for (int i = 0; i < 12; ++i)
        tokens.add (base + i);

    return tokens;
}

te::AudioTrack* findTrackById (te::Edit& edit, const juce::String& trackId)
{
    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && track->itemID.toString() == trackId)
            return track;

    return nullptr;
}

struct AppliedSectionSet
{
    int at = 0;
    int epoch = 0;
    juce::Array<int> tokens;
    bool tacet = false;
    double temperature = 0.0;
};

std::vector<AppliedSectionSet> scheduledSets (const FakeKomitesEngine& fake, int voice = 0)
{
    std::vector<AppliedSectionSet> result;

    for (const auto& message : fake.controlsApplied (voice))
    {
        auto* object = message.getDynamicObject();

        if (object == nullptr || ! object->hasProperty ("tokens"))
            continue;

        auto* tokens = object->getProperty ("tokens").getArray();

        if (tokens == nullptr)
            continue;

        AppliedSectionSet set;
        set.at = (int) object->getProperty ("appliedBeforeFrame");
        set.epoch = (int) object->getProperty ("epoch");
        set.tacet = (bool) object->getProperty ("tacet");
        set.temperature = object->hasProperty ("temperature")
                              ? (double) object->getProperty ("temperature")
                              : 0.0;

        for (const auto& token : *tokens)
            set.tokens.add ((int) token);

        result.push_back (std::move (set));
    }

    return result;
}

struct SectionsRig
{
    SectionsRig (AudioSession& s, FakeKomitesEngine& f)
        : session (s),
          service (*s.getKomitesService()),
          controller (*s.getKomitesController()),
          project (s.getProjectController()),
          edit (s.getEdit()),
          fake (f)
    {
    }

    AudioSession& session;
    KomitesEngineService& service;
    KomitesController& controller;
    ProjectController& project;
    te::Edit& edit;
    FakeKomitesEngine& fake;
    te::AudioTrack* player = nullptr;
    juce::String playerId;

    std::shared_ptr<KomitesPlayerCore> core;
    KomitesListenHub::SourceId source = -1;
    juce::String sourceTrackId;

    int blockSize = 512;
    std::int64_t fdev = (std::int64_t) kFrameSamples;

    std::vector<float> srcL, srcR, clipL, clipR;
    std::vector<float> outL, outR;

    bool startEngine (const CheckFn& check)
    {
        service.setDeviceFormat (48000.0, blockSize);

        juce::String error;
        const bool opened = service.startWithChannelsOnlyForTesting (error);
        check ("live-sections: rig: the channels open", opened);

        auto* client = service.getClient();

        if (! opened || client == nullptr)
            return false;

        FakeKomitesEngine::Options options;
        options.frameDelayMs = 0.0f;
        const bool started = fake.start (client->getMappingName(), client->getEventName(),
                                          client->getPipeName(), options, error);
        check ("live-sections: rig: the fake engine starts", started);

        if (! started)
            return false;

        const bool ready = pumpUntil ([this]
        {
            service.tickForTesting();
            return service.getStatus().state == KomitesEngineService::State::ready;
        }, 3000);
        check ("live-sections: rig: ready within 3 s", ready);
        return ready;
    }

    bool bindPlayer (te::AudioTrack& p, const CheckFn& check)
    {
        player = &p;
        playerId = p.itemID.toString();
        core = service.coreForTrack (playerId);

        if (core == nullptr)
        {
            check ("live-sections: rig: the player has a core", false);
            return false;
        }

        auto* sourceTrack = project.addAudioTrack ("LS Source");

        if (sourceTrack == nullptr)
        {
            check ("live-sections: rig: the source track is created", false);
            return false;
        }

        sourceTrackId = sourceTrack->itemID.toString();
        project.setTrackArmed (p, true);
        service.tickForTesting();

        source = service.getHub()->findSource (sourceTrackId);

        if (source < 0)
            source = service.sourceForTrack (sourceTrackId);

        check ("live-sections: rig: the source registers in the hub", source >= 0);

        const bool live = pumpUntil ([this]
        {
            service.tickForTesting();
            return service.getLiveState (playerId) == KomitesEngineService::PlayerLiveState::live;
        }, 3000);
        check ("live-sections: rig: the player is live", live);

        srcL.assign ((std::size_t) blockSize, 0.0f);
        srcR.assign ((std::size_t) blockSize, 0.0f);
        clipL.assign ((std::size_t) blockSize, 0.0f);
        clipR.assign ((std::size_t) blockSize, 0.0f);
        return live;
    }

    void block (std::int64_t timeline, int numSamples, float value)
    {
        std::fill (srcL.begin(), srcL.begin() + numSamples, value);
        std::fill (srcR.begin(), srcR.begin() + numSamples, value);
        std::fill (clipL.begin(), clipL.begin() + numSamples, 0.0f);
        std::fill (clipR.begin(), clipR.begin() + numSamples, 0.0f);

        const auto stamp = service.getHub()->stamp (timeline, numSamples, true);

        if (source >= 0)
        {
            float* sourceChannels[2] = { srcL.data(), srcR.data() };
            service.getHub()->write (source, stamp.stream, sourceChannels, 2, numSamples);
        }

        float* channels[2] = { clipL.data(), clipR.data() };
        core->process (channels, 2, KomitesPlayerCore::Block { timeline, numSamples, true, false });

        const auto required = stamp.stream + numSamples;

        if ((std::int64_t) outL.size() < required)
        {
            outL.resize ((std::size_t) required, 0.0f);
            outR.resize ((std::size_t) required, 0.0f);
        }

        for (int i = 0; i < numSamples; ++i)
        {
            outL[(std::size_t) (stamp.stream + i)] = clipL[(std::size_t) i];
            outR[(std::size_t) (stamp.stream + i)] = clipR[(std::size_t) i];
        }
    }

    void play (std::int64_t from, std::int64_t to, float value)
    {
        for (auto timeline = from; timeline < to;)
        {
            const auto count = (int) std::min<std::int64_t> (blockSize, to - timeline);
            block (timeline, count, value);

            if (! waitForEnginePackets (*core, fake, 2000))
                return;

            service.tickForTesting();
            timeline += count;
        }
    }

    /** A fresh epoch whose origin is bar 1, so the tests' frame numbers start there. Two seeks:
        the first lands away from any loop boundary, so a player that stopped exactly at a loop
        end does not turn the second block into a cycle wrap. */
    void resetOrigin (float value = 0.25f)
    {
        block (3 * 96000, blockSize, value);
        waitForEnginePackets (*core, fake, 2000);
        service.tickForTesting();
        block (0, blockSize, value);
        waitForEnginePackets (*core, fake, 2000);
        service.tickForTesting();
    }

    double sampleAt (std::int64_t position) const
    {
        return (std::int64_t) outL.size() > position ? (double) outL[(std::size_t) position] : 0.0;
    }
};

int addMarker (te::Edit& edit, const juce::String& name, double startBeat, double lengthBeats)
{
    const auto result = MarkerController::add (edit, name, startBeat, lengthBeats);
    return result.ok ? result.markerId : 0;
}

int findMarker (te::Edit& edit, const juce::String& name, double startBeat)
{
    for (const auto& marker : MarkerController::getMarkers (edit))
        if (marker.name == name && std::abs (marker.startBeat - startBeat) < 1.0e-6)
            return marker.markerId;

    return 0;
}

bool waitForEmbeds (KomitesController& controller, te::AudioTrack& player)
{
    return pumpUntil ([&]
    {
        auto state = controller.getState (player);

        if (! state.has_value() || state->styleTokens.size() != 12)
            return false;

        for (const auto& section : state->sections)
            if (section.styleText.isNotEmpty() && section.styleTokens.size() != 12)
                return false;

        for (const auto& lapStyle : state->lapStyles)
            if (lapStyle.styleText.isNotEmpty() && lapStyle.styleTokens.size() != 12)
                return false;

        return true;
    }, 5000);
}

juce::var makeArgs (std::initializer_list<std::pair<const char*, juce::var>> properties)
{
    auto* object = new juce::DynamicObject();

    for (const auto& [name, value] : properties)
        object->setProperty (name, value);

    return juce::var (object);
}

void testEffectiveStyle (const CheckFn& check)
{
    KomitesController::PlayerState state;
    state.styleTokens = tokenSet (100);

    KomitesController::SectionStyle section;
    section.markerId = 71;
    section.styleText = "section style";
    section.styleTokens = tokenSet (300);

    MarkerController::MarkerInfo marker;
    marker.markerId = 71;
    marker.name = "Verse";
    marker.startBeat = 16.0;
    marker.lengthBeats = 16.0;
    const std::vector<MarkerController::MarkerInfo> markers { marker };

    const auto outside = KomitesController::effectiveStyleAt (state, markers, 4.0, false, 0);
    check ("live-sections: effective style: the player's own outside sections",
           outside.from == KomitesController::EffectiveStyle::From::player
               && outside.tokens == state.styleTokens && ! outside.tacet);

    state.sections.add (section);

    const auto inside = KomitesController::effectiveStyleAt (state, markers, 20.0, false, 0);
    check ("live-sections: effective style: the section's inside it",
           inside.from == KomitesController::EffectiveStyle::From::section
               && inside.markerId == 71 && inside.tokens == section.styleTokens
               && ! inside.tacet);

    section.styleText.clear();
    section.styleTokens.clear();
    section.tacet = true;
    state.sections.clear();
    state.sections.add (section);

    const auto silenced = KomitesController::effectiveStyleAt (state, markers, 20.0, false, 0);
    check ("live-sections: effective style: a tacet section without a style is the player's, silent",
           silenced.from == KomitesController::EffectiveStyle::From::section
               && silenced.tokens == state.styleTokens && silenced.tacet);

    state.sections.clear();
    state.sections.add (KomitesController::SectionStyle { 71, "section style", tokenSet (300), false });
    state.lapStyles.add ({ "lap A", tokenSet (500) });
    state.lapStyles.add ({ "lap B", tokenSet (700) });

    const auto lap0 = KomitesController::effectiveStyleAt (state, markers, 4.0, true, 0);
    const auto lap1 = KomitesController::effectiveStyleAt (state, markers, 4.0, true, 1);
    const auto lap2 = KomitesController::effectiveStyleAt (state, markers, 4.0, true, 2);

    check ("live-sections: effective style: lap styles play in turn while cycling",
           lap0.from == KomitesController::EffectiveStyle::From::lap && lap0.lapIndex == 0
               && lap0.tokens == tokenSet (500)
               && lap1.from == KomitesController::EffectiveStyle::From::lap && lap1.lapIndex == 1
               && lap1.tokens == tokenSet (700)
               && lap2.from == KomitesController::EffectiveStyle::From::lap && lap2.lapIndex == 0
               && lap2.tokens == tokenSet (500));

    check ("live-sections: effective style: a lap style wins over a section",
           KomitesController::effectiveStyleAt (state, markers, 20.0, true, 1).tokens
               == tokenSet (700));

    check ("live-sections: effective style: no lap styles when not cycling",
           KomitesController::effectiveStyleAt (state, markers, 20.0, false, 1).tokens
               == tokenSet (300));

    // The player's own Tacet holds: a section style or a lap never makes it play.
    state.tacet = true;
    check ("live-sections: effective style: the player's Tacet holds over a section style",
           KomitesController::effectiveStyleAt (state, markers, 20.0, false, 0).tacet);
    check ("live-sections: effective style: and over a lap style",
           KomitesController::effectiveStyleAt (state, markers, 4.0, true, 0).tacet);
}

void testSectionBoundaries (SectionsRig& rig, const CheckFn& check)
{
    auto& edit = rig.edit;
    auto& controller = rig.controller;
    auto& fake = rig.fake;
    auto& player = *rig.player;

    const auto markerId = addMarker (edit, "Verse", 16.0, 16.0);
    check ("live-sections: boundaries: the section marker exists", markerId != 0);

    auto state = controller.getState (player);
    check ("live-sections: boundaries: the player's state loads", state.has_value());

    if (! state.has_value())
        return;

    state->sections.clear();
    state->sections.add ({ markerId, "verse style", {}, false });
    controller.setState (player, *state);

    check ("live-sections: boundaries: both styles embed", waitForEmbeds (controller, player));

    state = controller.getState (player);
    const auto playerTokens = state->styleTokens;
    const auto sectionTokens = state->sections[0].styleTokens;

    rig.resetOrigin();
    rig.play (rig.blockSize, 6 * 96000, 0.25f);

    {
        const auto status = controller.applyCommand ("live.status", juce::var());
        juce::String sectionName;

        if (auto* array = status.getDynamicObject() != nullptr
                              ? status.getDynamicObject()->getProperty ("players").getArray()
                              : nullptr)
            for (const auto& entry : *array)
                if (auto* object = entry.getDynamicObject())
                    if (object->getProperty ("trackId").toString() == player.itemID.toString())
                        sectionName = object->getProperty ("section").toString();

        check ("live-sections: boundaries: live.status names the current section",
               sectionName == "Verse");
    }

    // A knob turned inside the section sends the section's style, not the player's own, so it
    // doesn't undo the section until the next boundary.
    {
        auto turned = controller.getState (player);
        turned->follow = 0.9f;
        controller.setState (player, *turned);
        rig.play (6 * 96000, 6 * 96000 + 4 * 1920, 0.25f);

        juce::Array<int> lastStyle;
        bool lastTacet = true;

        for (const auto& message : fake.controlsApplied (0))
            if (auto* object = message.getDynamicObject())
                if (auto* style = object->getProperty ("style").getDynamicObject())
                    if (auto* tokens = style->getProperty ("tokens").getArray())
                    {
                        lastStyle.clear();

                        for (const auto& token : *tokens)
                            lastStyle.add ((int) token);

                        lastTacet = (bool) object->getProperty ("tacet");
                    }

        check ("live-sections: boundaries: a knob turned inside the section keeps its style",
               lastStyle == sectionTokens && ! lastTacet);
    }

    rig.play (6 * 96000 + 4 * 1920, 10 * 96000, 0.25f);

    const auto sets = scheduledSets (fake);
    const auto epoch = (int) rig.core->getFrameClock().epoch;
    int sectionAt = -1;
    int playerAt = -1;

    for (const auto& set : sets)
    {
        if (set.epoch != epoch)
            continue;

        if (set.tokens == sectionTokens)
            sectionAt = set.at;

        if (set.tokens == playerTokens && set.at > 0)
            playerAt = set.at;
    }

    check ("live-sections: boundaries: the section style applies at frame(bar 5) - 7 = 193",
           sectionAt == 193);
    check ("live-sections: boundaries: the player's style returns at frame(bar 9) - 7 = 393",
           playerAt == 393);
}

void testTacetBoundaries (SectionsRig& rig, const CheckFn& check)
{
    auto& edit = rig.edit;
    auto& controller = rig.controller;
    auto& fake = rig.fake;
    auto& player = *rig.player;

    // A section lasts until the next one, so one bar of silence needs a section after it.
    const auto markerId = addMarker (edit, "Tacet Section", 8.0, 4.0);
    const auto afterId = addMarker (edit, "After the Tacet", 12.0, 4.0);
    check ("live-sections: tacet: the section marker exists", markerId != 0 && afterId != 0);

    auto state = controller.getState (player);
    check ("live-sections: tacet: the player's state loads", state.has_value());

    if (! state.has_value())
        return;

    state->sections.clear();
    state->sections.add ({ markerId, {}, {}, true });
    controller.setState (player, *state);

    check ("live-sections: tacet: the player's style embeds", waitForEmbeds (controller, player));

    rig.resetOrigin();
    rig.play (rig.blockSize, 6 * 96000, 0.25f);

    const auto sets = scheduledSets (fake);
    const auto epoch = (int) rig.core->getFrameClock().epoch;
    int tacetAt = -1;
    int resumeAt = -1;

    for (const auto& set : sets)
    {
        if (set.epoch != epoch)
            continue;

        if (set.tacet)
            tacetAt = set.at;
        else if (set.at > 0)
            resumeAt = set.at;
    }

    check ("live-sections: tacet: Tacet arrives at frame(bar 3) - 7 = 93", tacetAt == 93);
    check ("live-sections: tacet: it leaves at frame(bar 4) - 7 = 143", resumeAt == 143);

    const auto clock = rig.core->getFrameClock();
    bool silent = true;
    bool neighboursSound = true;

    for (std::int64_t frame = 100; frame < 150; ++frame)
        for (std::int64_t i = 0; i < rig.fdev; ++i)
            if (std::abs (rig.sampleAt (clock.origin + frame * rig.fdev + i)) > 1.0e-9)
                silent = false;

    for (std::int64_t frame = 99; frame <= 150; ++frame)
    {
        if (frame >= 100 && frame < 150)
            continue;

        bool any = false;

        for (std::int64_t i = 0; i < rig.fdev; ++i)
            if (std::abs (rig.sampleAt (clock.origin + frame * rig.fdev + i)) > 1.0e-9)
                any = true;

        if (! any)
            neighboursSound = false;
    }

    check ("live-sections: tacet: the output is silent for frames 100-149 only",
           silent && neighboursSound);
}

void testLapStyles (SectionsRig& rig, const CheckFn& check)
{
    auto& edit = rig.edit;
    auto& controller = rig.controller;
    auto& fake = rig.fake;
    auto& player = *rig.player;

    auto state = controller.getState (player);
    check ("live-sections: laps: the player's state loads", state.has_value());

    if (! state.has_value())
        return;

    state->sections.clear();
    state->lapStyles.clear();
    state->lapStyles.add ({ "lap A", {} });
    state->lapStyles.add ({ "lap B", {} });
    controller.setState (player, *state);

    check ("live-sections: laps: both lap styles embed", waitForEmbeds (controller, player));

    state = controller.getState (player);
    const auto tokensA = state->lapStyles[0].styleTokens;
    const auto tokensB = state->lapStyles[1].styleTokens;

    auto& transport = edit.getTransport();
    transport.setLoopRange (te::TimeRange (te::TimePosition::fromSeconds (0.0),
                                           te::TimePosition::fromSeconds (8.0)));
    transport.looping = true;
    serviceTick (rig.session);
    rig.resetOrigin();

    const std::int64_t loopEnd = 4 * 96000;

    for (int lap = 0; lap < 3; ++lap)
    {
        auto timeline = lap == 0 ? (std::int64_t) rig.blockSize : 0;

        while (timeline < loopEnd)
        {
            const auto count = (int) std::min<std::int64_t> (rig.blockSize, loopEnd - timeline);
            rig.block (timeline, count, 0.25f);
            waitForEnginePackets (*rig.core, fake);
            serviceTick (rig.session);
            timeline += count;
        }
    }

    transport.looping = false;

    const auto sets = scheduledSets (fake);
    const auto epoch = (int) rig.core->getFrameClock().epoch;
    std::vector<AppliedSectionSet> lapSets;

    for (const auto& set : sets)
        if (set.epoch == epoch && (set.tokens == tokensA || set.tokens == tokensB))
            lapSets.push_back (set);

    check ("live-sections: laps: lap 0 plays A, lap 1 B, lap 2 A",
           lapSets.size() >= 3
               && lapSets[0].tokens == tokensA
               && lapSets[1].tokens == tokensB
               && lapSets[2].tokens == tokensA);
    check ("live-sections: laps: each set goes out 7 frames before its lap",
           lapSets.size() >= 3 && lapSets[0].at == 0 && lapSets[1].at == 193
               && lapSets[2].at == 393);
}

void testSeekDropsTimedSets (SectionsRig& rig, const CheckFn& check)
{
    auto& edit = rig.edit;
    auto& controller = rig.controller;
    auto& fake = rig.fake;
    auto& player = *rig.player;

    const auto markerId = findMarker (edit, "Verse", 16.0);
    check ("live-sections: seek: the section marker exists", markerId != 0);

    auto state = controller.getState (player);
    check ("live-sections: seek: the player's state loads", state.has_value());

    if (! state.has_value())
        return;

    state->sections.clear();
    state->sections.add ({ markerId, "verse style", {}, false });
    controller.setState (player, *state);

    check ("live-sections: seek: the section style embeds", waitForEmbeds (controller, player));

    state = controller.getState (player);
    const auto sectionTokens = state->sections[0].styleTokens;
    const auto droppedBefore = fake.droppedTimedSets (0);

    rig.resetOrigin();
    rig.play (rig.blockSize, 260000, 0.25f);

    const auto oldEpoch = rig.core->getFrameClock().epoch;

    // Mid bar 6: 5.5 bars at 120 BPM 4/4.
    rig.block (528000, rig.blockSize, 0.25f);
    waitForEnginePackets (*rig.core, fake);
    serviceTick (rig.session);

    for (int i = 0; i < 8; ++i)
    {
        rig.block (528000 + (i + 1) * rig.blockSize, rig.blockSize, 0.25f);
        waitForEnginePackets (*rig.core, fake);
        serviceTick (rig.session);
    }

    const auto newEpoch = rig.core->getFrameClock().epoch;

    check ("live-sections: seek: the seek starts a new epoch", newEpoch > oldEpoch);
    check ("live-sections: seek: the old epoch's timed set is dropped, never applied",
           fake.droppedTimedSets (0) > droppedBefore);

    bool newEpochSet = false;

    for (const auto& set : scheduledSets (fake))
        if (set.epoch == (int) newEpoch && set.tokens == sectionTokens && set.at <= 1)
            newEpochSet = true;

    check ("live-sections: seek: the new epoch gets its own section set", newEpochSet);
}

void testLateSectionChange (SectionsRig& rig, const CheckFn& check)
{
    auto& edit = rig.edit;
    auto& controller = rig.controller;
    auto& fake = rig.fake;
    auto& player = *rig.player;

    auto state = controller.getState (player);
    check ("live-sections: late: the player's state loads", state.has_value());

    if (! state.has_value())
        return;

    state->sections.clear();
    controller.setState (player, *state);

    const auto markerId = addMarker (edit, "Late Section", 4.0, 4.0);
    check ("live-sections: late: the section marker exists", markerId != 0);

    rig.resetOrigin();
    rig.play (rig.blockSize, 46 * 1920, 0.25f);

    const auto lateBefore = rig.core->getCounters().lateSectionChanges.load();

    state = controller.getState (player);
    state->sections.add ({ markerId, "late style", {}, false });
    controller.setState (player, *state);

    check ("live-sections: late: the style embeds", waitForEmbeds (controller, player));

    const auto sectionTokens = controller.getState (player)->sections[0].styleTokens;
    const auto epoch = rig.core->getFrameClock().epoch;

    serviceTick (rig.session);

    const auto lateAfter = rig.core->getCounters().lateSectionChanges.load();

    check ("live-sections: late: a change less than 7 frames ahead counts as late",
           lateAfter == lateBefore + 1);

    rig.play (46 * 1920, 46 * 1920 + 5 * 512, 0.25f);

    int appliedAt = -1;

    for (const auto& set : scheduledSets (fake))
        if (set.epoch == (int) epoch && set.tokens == sectionTokens && appliedAt < 0)
            appliedAt = set.at;

    check ("live-sections: late: it went out at -1, before the next frame",
           appliedAt == 45 || appliedAt == 46);
}

void testSaveAndLoad (const CheckFn& check)
{
    KomitesController::PlayerState state;
    state.styleText = "main style";
    state.styleTokens = tokenSet (100);
    state.sections.add ({ 11, "intro style", tokenSet (200), false });
    state.sections.add ({ 12, {}, tokenSet (300), true });
    state.lapStyles.add ({ "lap A", tokenSet (400) });
    state.lapStyles.add ({ "lap B", tokenSet (500) });

    const auto tree = state.toValueTree();
    const auto loaded = KomitesController::PlayerState::fromValueTree (tree);

    check ("live-sections: save: sections round-trip through the player's ValueTree",
           loaded.sections.size() == 2
               && loaded.sections[0].markerId == 11
               && loaded.sections[0].styleText == "intro style"
               && loaded.sections[0].styleTokens == tokenSet (200)
               && loaded.sections[1].markerId == 12
               && loaded.sections[1].styleTokens == tokenSet (300)
               && loaded.sections[1].tacet);

    check ("live-sections: save: lap styles round-trip too",
           loaded.lapStyles.size() == 2
               && loaded.lapStyles[0].styleText == "lap A"
               && loaded.lapStyles[0].styleTokens == tokenSet (400)
               && loaded.lapStyles[1].styleText == "lap B"
               && loaded.lapStyles[1].styleTokens == tokenSet (500));

    juce::ValueTree bare (KomitesController::kStateNode);
    const auto empty = KomitesController::PlayerState::fromValueTree (bare);
    check ("live-sections: save: an old project without them loads both empty",
           empty.sections.isEmpty() && empty.lapStyles.isEmpty());
}

void testSectionCommands (AudioSession& session, KomitesController& controller,
                          const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();

    auto* player = controller.createPlayer ("bass_slap");
    check ("live-sections: commands: a player exists", player != nullptr);

    if (player == nullptr)
        return;

    const auto playerId = player->itemID.toString();
    const auto markerId = addMarker (edit, "Command Section", 40.0, 8.0);
    check ("live-sections: commands: the section marker exists", markerId != 0);

    {
        const auto reply = controller.applyCommand ("live.sectionStyle",
                                                    makeArgs ({ { "trackId", playerId },
                                                                { "section", "command section" },
                                                                { "style", "command style" } }));
        auto* object = reply.getDynamicObject();
        check ("live-sections: commands: live.sectionStyle by name applies",
               object != nullptr && (bool) object->getProperty ("ok")
                   && object->getProperty ("style").toString() == "command style");

        auto state = controller.getState (*player);
        check ("live-sections: commands: the section is saved on the track",
               state.has_value() && state->sections.size() == 1
                   && state->sections[0].markerId == markerId
                   && state->sections[0].styleText == "command style");

        check ("live-sections: commands: one undo step named Komites Section Style",
               undoManager.getUndoDescription() == "Section Style");

        check ("live-sections: commands: undo removes the section entry", undoManager.undo());
        state = controller.getState (*player);
        check ("live-sections: commands: the section entry is gone",
               state.has_value() && state->sections.isEmpty());
        check ("live-sections: commands: redo brings it back", undoManager.redo());
    }

    {
        const auto markers = MarkerController::getMarkers (edit);
        int number = 0;

        for (int i = 0; i < (int) markers.size(); ++i)
            if (markers[(std::size_t) i].markerId == markerId)
                number = i + 1;

        const auto reply = controller.applyCommand ("live.sectionStyle",
                                                    makeArgs ({ { "trackId", playerId },
                                                                { "section", number },
                                                                { "tacet", true } }));
        auto* object = reply.getDynamicObject();
        auto state = controller.getState (*player);
        check ("live-sections: commands: live.sectionStyle by number applies",
               object != nullptr && (bool) object->getProperty ("ok")
                   && state.has_value() && state->sections.size() == 1
                   && state->sections[0].tacet);
    }

    {
        const auto reply = controller.applyCommand ("live.sectionStyle",
                                                    makeArgs ({ { "trackId", playerId },
                                                                { "section", "No Such Section" } }));
        auto* object = reply.getDynamicObject();
        check ("live-sections: commands: an unknown section is no_such_section",
               object != nullptr && ! (bool) object->getProperty ("ok")
                   && object->getProperty ("error").toString() == "no_such_section");
    }

    {
        const auto reply = controller.applyCommand ("live.sectionStyle",
                                                    makeArgs ({ { "trackId", "no-such-track" },
                                                                { "section", "Command Section" } }));
        auto* object = reply.getDynamicObject();
        check ("live-sections: commands: a non-player is not_a_player",
               object != nullptr && ! (bool) object->getProperty ("ok")
                   && object->getProperty ("error").toString() == "not_a_player");
    }

    {
        juce::Array<juce::var> laps;
        laps.add ("one");
        laps.add ("two");
        const auto reply = controller.applyCommand ("live.set",
                                                    makeArgs ({ { "trackId", playerId },
                                                                { "lapStyles", juce::var (laps) } }));
        auto* object = reply.getDynamicObject();
        auto state = controller.getState (*player);
        check ("live-sections: commands: live.set lapStyles applies",
               object != nullptr && (bool) object->getProperty ("ok")
                   && state.has_value() && state->lapStyles.size() == 2
                   && state->lapStyles[0].styleText == "one"
                   && state->lapStyles[1].styleText == "two");

        controller.applyCommand ("live.set",
                                 makeArgs ({ { "trackId", playerId },
                                             { "lapStyles", juce::var (juce::Array<juce::var>()) } }));
        state = controller.getState (*player);
        check ("live-sections: commands: an empty lapStyles clears them",
               state.has_value() && state->lapStyles.isEmpty());
    }

    {
        juce::Array<juce::var> sections;
        auto* entry = new juce::DynamicObject();
        entry->setProperty ("section", "Command Section");
        entry->setProperty ("style", "created with the player");
        entry->setProperty ("tacet", false);
        sections.add (juce::var (entry));

        const auto before = te::getAudioTracks (edit).size();
        const auto reply = controller.applyCommand ("live.create",
                                                    makeArgs ({ { "preset", "bass_slap" },
                                                                { "sections", juce::var (sections) } }));
        auto* object = reply.getDynamicObject();
        const auto createdId = object != nullptr ? object->getProperty ("trackId").toString()
                                                 : juce::String();
        auto* created = findTrackById (edit, createdId);
        auto state = created != nullptr ? controller.getState (*created) : std::nullopt;

        check ("live-sections: commands: live.create applies its sections",
               object != nullptr && (bool) object->getProperty ("ok")
                   && created != nullptr && te::getAudioTracks (edit).size() == before + 1
                   && state.has_value() && state->sections.size() == 1
                   && state->sections[0].markerId == markerId
                   && state->sections[0].styleText == "created with the player");

        check ("live-sections: commands: live.create sections is one undo step",
               undoManager.getUndoDescription() == "New Magenta Player");

        check ("live-sections: commands: undo removes the created player", undoManager.undo());
        check ("live-sections: commands: the created track is gone",
               findTrackById (edit, createdId) == nullptr);
    }
}

bool waitForEnergyTokens (KomitesController& controller, te::AudioTrack& player)
{
    return pumpUntil ([&]
    {
        auto state = controller.getState (player);
        return state.has_value() && state->styleTokens.size() == 12
               && state->lowTokens.size() == 12 && state->highTokens.size() == 12
               && state->energyBaseText == state->styleText;
    }, 5000);
}

void testEnergyNames (const CheckFn& check)
{
    const bool names = KomitesController::autoEnergyForSectionName ("Intro") == 0
                       && KomitesController::autoEnergyForSectionName ("Pre-Chorus") == 1
                       && KomitesController::autoEnergyForSectionName ("PRE CHORUS") == 1
                       && KomitesController::autoEnergyForSectionName ("prechorus") == 1
                       && KomitesController::autoEnergyForSectionName ("Chorus 2") == 2
                       && KomitesController::autoEnergyForSectionName ("Verse") == 1
                       && KomitesController::autoEnergyForSectionName ("Outro") == 0
                       && KomitesController::autoEnergyForSectionName ("Big Drop") == 2;
    check ("live-sections: EN-1 energy comes from the section name", names);

    KomitesController::PlayerState state;
    KomitesController::SectionStyle section;
    section.markerId = 77;
    section.energy = 0;
    state.sections.add (section);

    MarkerController::MarkerInfo marker;
    marker.markerId = 77;
    marker.name = "Chorus";
    marker.startBeat = 16.0;
    marker.lengthBeats = 16.0;
    check ("live-sections: EN-1 an explicit energy wins over the name",
           KomitesController::energyAt (state, marker) == 0);
}

void testEnergyTokens (const CheckFn& check)
{
    KomitesController::PlayerState state;
    state.styleText = "slap bass";
    state.energyBaseText = state.styleText;
    state.styleTokens = tokenSet (100);
    state.lowTokens = tokenSet (200);
    state.highTokens = tokenSet (300);

    MarkerController::MarkerInfo chorus;
    chorus.markerId = 1;
    chorus.name = "Chorus";
    chorus.startBeat = 0.0;
    chorus.lengthBeats = 4.0;
    MarkerController::MarkerInfo intro;
    intro.markerId = 2;
    intro.name = "Intro";
    intro.startBeat = 4.0;
    intro.lengthBeats = 4.0;
    const std::vector<MarkerController::MarkerInfo> markers { chorus, intro };

    const auto highStyle = KomitesController::effectiveStyleAt (state, markers, 2.0, false, 0);
    check ("live-sections: EN-2 energy picks the energy tokens: Chorus gives high tokens",
           highStyle.energy == 2 && highStyle.tokens == tokenSet (300)
               && highStyle.from == KomitesController::EffectiveStyle::From::player);

    const auto lowStyle = KomitesController::effectiveStyleAt (state, markers, 5.0, false, 0);
    check ("live-sections: EN-2 energy picks the energy tokens: Intro gives low tokens",
           lowStyle.energy == 0 && lowStyle.tokens == tokenSet (200));

    KomitesController::SectionStyle own;
    own.markerId = 1;
    own.styleText = "own chorus style";
    own.styleTokens = tokenSet (400);
    state.sections.add (own);

    const auto ownStyle = KomitesController::effectiveStyleAt (state, markers, 2.0, false, 0);
    check ("live-sections: EN-2 energy picks the energy tokens: a section's own style keeps its tokens",
           ownStyle.energy == 2 && ownStyle.tokens == tokenSet (400)
               && ownStyle.from == KomitesController::EffectiveStyle::From::section);

    state.sections.clear();
    KomitesController::SectionStyle energyOnly;
    energyOnly.markerId = 2;
    energyOnly.energy = 2;
    state.sections.add (energyOnly);

    const auto explicitHigh = KomitesController::effectiveStyleAt (state, markers, 5.0, false, 0);
    check ("live-sections: EN-2 energy picks the energy tokens: an energy-only section applies its energy",
           explicitHigh.energy == 2 && explicitHigh.tokens == tokenSet (300)
               && explicitHigh.from == KomitesController::EffectiveStyle::From::section);

    state.sections.clear();
    state.lowTokens.clear();
    state.highTokens.clear();

    const auto lowFallback = KomitesController::effectiveStyleAt (state, markers, 5.0, false, 0);
    const auto highFallback = KomitesController::effectiveStyleAt (state, markers, 2.0, false, 0);
    check ("live-sections: EN-2 energy picks the energy tokens: without energy tokens the player's tokens stay",
           lowFallback.energy == 0 && lowFallback.tokens == state.styleTokens
               && highFallback.energy == 2 && highFallback.tokens == state.styleTokens);
}

void testEnergyTemperature (SectionsRig& rig, const CheckFn& check)
{
    auto& edit = rig.edit;
    auto& controller = rig.controller;
    auto& fake = rig.fake;
    auto& player = *rig.player;

    const auto oldMarkers = MarkerController::getMarkers (edit);

    for (const auto& marker : oldMarkers)
        MarkerController::remove (edit, marker.markerId);

    auto state = controller.getState (player);

    if (! state.has_value())
    {
        check ("live-sections: EN-3 the player's state loads", false);
        return;
    }

    state->sections.clear();
    state->lapStyles.clear();
    controller.setState (player, *state);

    const auto introId = addMarker (edit, "Intro", 0.0, 16.0);
    const auto verseId = addMarker (edit, "Verse", 16.0, 16.0);
    const auto chorusId = addMarker (edit, "Chorus", 32.0, 16.0);
    check ("live-sections: EN-3 the section markers exist",
           introId != 0 && verseId != 0 && chorusId != 0);
    check ("live-sections: EN-3 the player's energy tokens embed",
           waitForEnergyTokens (controller, player));

    state = controller.getState (player);
    const double variation = state.has_value() ? (double) state->variation : 1.0;

    rig.resetOrigin();
    rig.play (rig.blockSize, 17 * 48000, 0.25f);

    const auto epoch = (int) rig.core->getFrameClock().epoch;
    const auto sets = scheduledSets (fake);
    bool any = false;
    bool lowOk = false;
    bool medOk = false;
    bool highOk = false;

    for (const auto& set : sets)
    {
        if (set.epoch != epoch)
            continue;

        any = true;

        if (set.at <= 0 && std::abs (set.temperature - variation * 0.92) < 1.0e-4)
            lowOk = true;

        if (set.at == 193 && std::abs (set.temperature - variation) < 1.0e-4)
            medOk = true;

        if (set.at == 393 && std::abs (set.temperature - variation * 1.08) < 1.0e-4)
            highOk = true;
    }

    check ("live-sections: EN-3 sets carry the energy's temperature: Intro is 0.92x", lowOk);
    check ("live-sections: EN-3 sets carry the energy's temperature: Verse is 1.0x", medOk);
    check ("live-sections: EN-3 sets carry the energy's temperature: Chorus is 1.08x", highOk);
    check ("live-sections: EN-3 a player with no section styles is still scheduled", any);
}

void testEnergyTrim (const CheckFn& check)
{
    constexpr double rate = 48000.0;
    constexpr int blockSize = 512;
    constexpr float marker = 0.5f;
    constexpr std::int64_t lowEnd = 96000;
    constexpr std::int64_t highEnd = 192000;
    constexpr std::int64_t playEnd = 144000;

    SectionTrimTimeline trim;
    trim.count = 2;
    trim.segments[0] = { 0, lowEnd, -3.0f };
    trim.segments[1] = { lowEnd, highEnd, 1.5f };

    {
        Rig rig;
        FakeKomitesEngine::Options options;
        options.answer = FakeKomitesEngine::Answer::marker;
        options.markerValue = marker;

        if (! rig.start (check, "section trim", rate, blockSize, options, false))
            return;

        rig.core->setSectionTrim (trim);
        rig.play (0, playEnd, blockSize, constant (0.25f), {}, constant (0.0f));

        const auto gainDbAt = [&rig] (std::int64_t position)
        {
            const auto value = std::abs ((double) rig.outL[(std::size_t) position]);
            return 20.0 * std::log10 (std::max (1.0e-9, value) / (double) marker);
        };

        const double lowDb = gainDbAt (48000);
        const double highDb = gainDbAt (120000);
        check ("live-sections: EN-4 the trim follows the sections: Low is -3 dB",
               std::abs (lowDb + 3.0) <= 0.1);
        check ("live-sections: EN-4 the trim follows the sections: High is +1.5 dB",
               std::abs (highDb - 1.5) <= 0.1);

        double maxStep = 0.0;
        int transitionSamples = 0;

        for (std::int64_t i = lowEnd - 4000; i < lowEnd + 4000; ++i)
        {
            const auto db = gainDbAt (i);
            maxStep = std::max (maxStep, std::abs (db - gainDbAt (i - 1)));

            if (db > -3.0 + 1.0e-3 && db < 1.5 - 1.0e-3)
                ++transitionSamples;
        }

        check ("live-sections: EN-4 the ramps take 50 ms with no step above 0.05 dB per sample",
               maxStep <= 0.05 && std::abs (transitionSamples - 2400) <= 4);

        check ("live-sections: EN-4 the last applied block's end gain is the seam",
               std::abs (rig.core->getSectionTrimDbForTesting() - 1.5f) <= 0.01f);

        std::vector<float> capturedL ((std::size_t) playEnd, 0.0f);
        std::vector<float> capturedR ((std::size_t) playEnd, 0.0f);
        std::vector<float> bufferL ((std::size_t) blockSize, 0.0f);
        std::vector<float> bufferR ((std::size_t) blockSize, 0.0f);
        KomitesCaptureRing::BlockInfo info;
        bool any = false;

        while (rig.core->getCaptureRing().read (info, bufferL.data(), bufferR.data(), blockSize))
        {
            any = true;

            for (int i = 0; i < info.numSamples; ++i)
            {
                const auto position = info.stream + i;

                if (position >= 0 && position < playEnd)
                {
                    capturedL[(std::size_t) position] = bufferL[(std::size_t) i];
                    capturedR[(std::size_t) position] = bufferR[(std::size_t) i];
                }
            }
        }

        const double capturedLowDb = 20.0 * std::log10 (
            (std::abs ((double) capturedL[48000]) + 1.0e-30) / (double) marker);
        const double capturedHighDb = 20.0 * std::log10 (
            (std::abs ((double) capturedL[120000]) + 1.0e-30) / (double) marker);
        check ("live-sections: EN-4 the capture ring holds the trimmed output",
               any && std::abs (capturedLowDb + 3.0) <= 0.1
                   && std::abs (capturedHighDb - 1.5) <= 0.1
                   && std::abs (capturedL[48000] - rig.outL[48000]) < 1.0e-6f);
    }

    {
        Rig withEmpty;
        Rig withNone;
        FakeKomitesEngine::Options options;
        options.answer = FakeKomitesEngine::Answer::marker;
        options.markerValue = marker;

        if (! withEmpty.start (check, "empty trim", rate, blockSize, options, false)
            || ! withNone.start (check, "no trim", rate, blockSize, options, false))
            return;

        withEmpty.core->setSectionTrim (SectionTrimTimeline {});
        withEmpty.play (0, 48000, blockSize, constant (0.25f), {}, constant (0.0f));
        withNone.play (0, 48000, blockSize, constant (0.25f), {}, constant (0.0f));

        bool identical = withEmpty.outL.size() == withNone.outL.size()
                         && withEmpty.outR.size() == withNone.outR.size();

        for (std::size_t i = 0; i < withEmpty.outL.size() && identical; ++i)
            identical = withEmpty.outL[i] == withNone.outL[i]
                        && withEmpty.outR[i] == withNone.outR[i];

        check ("live-sections: EN-4 an empty timeline is bit-identical to no trim",
               identical && withEmpty.core->getSectionTrimDbForTesting() == 0.0f);
    }
}

} // namespace

void runLiveSectionsSelfTests (const CheckFn& check)
{
    testEffectiveStyle (check);
    testSaveAndLoad (check);
    testEnergyNames (check);
    testEnergyTokens (check);

    AudioSession session (false);
    session.setBpm (120.0);

    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();

    check ("live-sections: setup: the session has a service and a controller",
           service != nullptr && controller != nullptr);

    if (service == nullptr || controller == nullptr)
        return;

    session.getEdit().getTransport().looping = false;

    FakeKomitesEngine fake;
    SectionsRig rig (session, fake);

    if (! rig.startEngine (check))
        return;

    auto* player = controller->createPlayer ("bass_slap");
    check ("live-sections: setup: the player exists", player != nullptr);

    if (player == nullptr || ! rig.bindPlayer (*player, check))
        return;

    check ("live-sections: setup: the player's own style embeds", waitForEmbeds (*controller, *player));

    testSectionBoundaries (rig, check);
    testTacetBoundaries (rig, check);
    testLapStyles (rig, check);
    testSeekDropsTimedSets (rig, check);
    testLateSectionChange (rig, check);
    testEnergyTemperature (rig, check);
    testEnergyTrim (check);
    testSectionCommands (session, *controller, check);
}

void runLiveTimingSelfTests (const CheckFn& check)
{
    using namespace kantus::komites;
    KomitesListenHub hub;
    KomitesPlayerCore core (hub);
    check ("live-timing: contract builds (core starts not live)", ! core.isLive());

    testPlacement48 (check);
    testPlacement44k (check);
    testPeaksHeld (check);
    testTapAfterPlayer (check);
    testNoAllocation (check);
    testLateFrame (check);
    testSeekWhilePlaying (check);
    testFreshStart (check);
    testCycleWrap (check);
    testStopThenPlay (check);
    testRenderGuard (check);
    testLiveSource (check);
    testSourcesFarBehind (check);
    testNotLive (check);
    testHubOnItsOwn (check);
    testResampler (check);
    testAutoLeveller (check);
    testCaptureRing (check);
    testMarkerAnswer (check);
    testChordGuide (check);
    testBeatGuide (check);
    testDucking (check);
    testTwoVoices (check);
}

} // namespace kantus::tests
