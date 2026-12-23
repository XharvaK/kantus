#include "engine/KomitesPlayerCore.h"

#include "dsp/PeakCeiling.h"
#include "engine/KomitesEngineClient.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstring>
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

} // namespace

//==================================================================================================
// Resampler

struct KomitesResampler::Impl
{
    double inputRate = 0.0;
    double outputRate = 0.0;
    bool passThrough = true;
    int maxInputBlock = 0;

    static constexpr int kPhases = 128;

    int taps = 33;
    int half = 16;
    int latencyOutput = 0;
    double delayInput = 0.0;
    double cutoff = 1.0;

    std::vector<float> window;
    std::vector<float> table;        ///< (kPhases + 1) rows of taps windowed-sinc weights
    std::vector<float> invWeightSum; ///< 1 / weightSum per phase, precomputed
    std::vector<float> historyL;
    std::vector<float> historyR;
    std::uint32_t historyMask = 0;
    std::int64_t inputReceived = 0;
    std::int64_t nextOutput = 0;
    float lastSampleL = 0.0f;
    float lastSampleR = 0.0f;

    void buildWindow()
    {
        window.resize ((std::size_t) taps);

        const double denominator = (double) (taps - 1);

        for (int k = 0; k < taps; ++k)
        {
            const double x = 2.0 * juce::MathConstants<double>::pi * (double) k / denominator;
            window[(std::size_t) k] = (float) (0.42 - 0.5 * std::cos (x) + 0.08 * std::cos (2.0 * x));
        }
    }

    /** Precomputes the windowed-sinc weights for kPhases fractional delays (plus the next point
        for linear interpolation). Message thread only; process() then does multiply-adds only. */
    void buildTable()
    {
        table.assign ((std::size_t) (kPhases + 1) * (std::size_t) taps, 0.0f);
        invWeightSum.assign ((std::size_t) (kPhases + 1), 0.0f);
        const double pi = juce::MathConstants<double>::pi;

        for (int p = 0; p <= kPhases; ++p)
        {
            const double frac = (double) p / (double) kPhases;
            double weightSum = 0.0;

            for (int k = 0; k < taps; ++k)
            {
                const double distance = frac + (double) half - (double) k;
                const double scaled = cutoff * distance;
                double sincValue = 1.0;

                if (std::abs (scaled) > 1.0e-12)
                    sincValue = std::sin (pi * scaled) / (pi * scaled);

                const double weight = (double) window[(std::size_t) k] * cutoff * sincValue;
                table[(std::size_t) p * (std::size_t) taps + (std::size_t) k] = (float) weight;
                weightSum += weight;
            }

            invWeightSum[(std::size_t) p] = std::abs (weightSum) > 1.0e-12
                                                ? (float) (1.0 / weightSum)
                                                : 0.0f;
        }
    }
};

KomitesResampler::KomitesResampler() : impl (std::make_unique<Impl>()) {}
KomitesResampler::~KomitesResampler() = default;

void KomitesResampler::prepare (double inputRate, double outputRate, int maxInputBlock)
{
    impl->inputRate = inputRate;
    impl->outputRate = outputRate;
    impl->maxInputBlock = std::max (1, maxInputBlock);
    impl->passThrough = inputRate <= 0.0 || outputRate <= 0.0
                        || std::abs (inputRate - outputRate) < 1.0e-9;

    if (impl->passThrough)
    {
        impl->latencyOutput = 0;
        impl->delayInput = 0.0;
        impl->inputReceived = 0;
        impl->nextOutput = 0;
        return;
    }

    impl->taps = 33;
    impl->half = (impl->taps - 1) / 2;
    impl->latencyOutput = std::max (1, (int) std::ceil ((double) impl->half * outputRate / inputRate));
    impl->delayInput = (double) impl->latencyOutput * inputRate / outputRate;
    impl->cutoff = outputRate < inputRate ? outputRate / inputRate : 1.0;
    impl->buildWindow();
    impl->buildTable();

    const auto historySize = nextPowerOfTwo ((std::uint64_t) (impl->maxInputBlock + 2 * impl->half + 16));
    impl->historyL.assign ((std::size_t) historySize, 0.0f);
    impl->historyR.assign ((std::size_t) historySize, 0.0f);
    impl->historyMask = (std::uint32_t) (historySize - 1u);

    reset();
}

void KomitesResampler::reset() noexcept
{
    impl->inputReceived = 0;
    impl->nextOutput = 0;
    impl->lastSampleL = 0.0f;
    impl->lastSampleR = 0.0f;
}

bool KomitesResampler::isPassThrough() const noexcept
{
    return impl->passThrough;
}

double KomitesResampler::getLatencyOutputSamples() const noexcept
{
    return (double) impl->latencyOutput;
}

int KomitesResampler::process (const float* inL, const float* inR, int numInput, float* outL,
                               float* outR, int maxOutput) noexcept
{
    if (inL == nullptr || inR == nullptr || outL == nullptr || outR == nullptr
         || numInput <= 0 || maxOutput <= 0)
        return 0;

    if (impl->passThrough)
    {
        const auto count = std::min (numInput, maxOutput);

        for (int i = 0; i < count; ++i)
        {
            outL[i] = inL[i];
            outR[i] = inR[i];
        }

        return count;
    }

    const auto mask = impl->historyMask;
    auto* historyL = impl->historyL.data();
    auto* historyR = impl->historyR.data();

    for (int i = 0; i < numInput; ++i)
    {
        const auto slot = (std::uint64_t) (impl->inputReceived + i) & mask;
        historyL[slot] = inL[i];
        historyR[slot] = inR[i];
    }

    impl->inputReceived += numInput;

    const auto ratio = impl->inputRate / impl->outputRate;
    int produced = 0;
    const int taps = impl->taps;
    const int half = impl->half;
    const float* tableData = impl->table.data();
    const float* inverseSums = impl->invWeightSum.data();

    while (produced < maxOutput)
    {
        const auto idealInputTime = (double) impl->nextOutput * ratio;
        const auto center = idealInputTime - impl->delayInput;
        const auto base = (std::int64_t) std::floor (center);

        if (base + half >= impl->inputReceived)
            break;

        const auto phasePosition = (center - (double) base) * (double) Impl::kPhases;
        auto phase = (int) phasePosition;

        if (phase >= Impl::kPhases)
            phase = Impl::kPhases - 1;

        if (phase < 0)
            phase = 0;

        const auto alpha = (float) (phasePosition - (double) phase);
        const float* row0 = tableData + (std::size_t) phase * (std::size_t) taps;
        const float* row1 = row0 + taps;
        const auto inverseSum = inverseSums[phase] + alpha * (inverseSums[phase + 1] - inverseSums[phase]);
        double accumulatedL = 0.0;
        double accumulatedR = 0.0;

        for (int k = 0; k < taps; ++k)
        {
            const auto index = base - half + k;

            if (index < 0 || index >= impl->inputReceived)
                continue;

            const auto weight = (double) (row0[k] + alpha * (row1[k] - row0[k]));
            const auto slot = (std::uint64_t) index & mask;
            accumulatedL += weight * (double) historyL[slot];
            accumulatedR += weight * (double) historyR[slot];
        }

        if (std::abs (inverseSum) > 1.0e-12f)
        {
            outL[produced] = (float) (accumulatedL * (double) inverseSum);
            outR[produced] = (float) (accumulatedR * (double) inverseSum);
        }
        else
        {
            outL[produced] = 0.0f;
            outR[produced] = 0.0f;
        }

        ++produced;
        ++impl->nextOutput;
    }

    return produced;
}

int KomitesResampler::processExtended (const float* inL, const float* inR, int numInput,
                                       int numOutputs, float* outL, float* outR,
                                       int maxOutput) noexcept
{
    if (outL == nullptr || outR == nullptr || numInput < 0 || numOutputs <= 0 || maxOutput <= 0)
        return 0;

    if (impl->passThrough)
    {
        if (numInput <= 0 || inL == nullptr || inR == nullptr)
            return 0;

        const auto count = std::min ({ numInput, numOutputs, maxOutput });

        for (int i = 0; i < count; ++i)
        {
            outL[i] = inL[i];
            outR[i] = inR[i];
        }

        return count;
    }

    if (numInput > 0)
    {
        if (inL == nullptr || inR == nullptr)
            return 0;

        const auto mask = impl->historyMask;
        auto* historyL = impl->historyL.data();
        auto* historyR = impl->historyR.data();

        for (int i = 0; i < numInput; ++i)
        {
            const auto slot = (std::uint64_t) (impl->inputReceived + i) & mask;
            historyL[slot] = inL[i];
            historyR[slot] = inR[i];
        }

        impl->inputReceived += numInput;
        impl->lastSampleL = inL[numInput - 1];
        impl->lastSampleR = inR[numInput - 1];
    }

    const auto mask = impl->historyMask;
    const auto* historyL = impl->historyL.data();
    const auto* historyR = impl->historyR.data();
    const auto ratio = impl->inputRate / impl->outputRate;
    const auto limit = std::min (numOutputs, maxOutput);
    const int taps = impl->taps;
    const int half = impl->half;
    const float* tableData = impl->table.data();
    const float* inverseSums = impl->invWeightSum.data();
    int produced = 0;

    while (produced < limit)
    {
        const auto center = (double) impl->nextOutput * ratio - impl->delayInput;
        const auto base = (std::int64_t) std::floor (center);
        const auto phasePosition = (center - (double) base) * (double) Impl::kPhases;
        auto phase = (int) phasePosition;

        if (phase >= Impl::kPhases)
            phase = Impl::kPhases - 1;

        if (phase < 0)
            phase = 0;

        const auto alpha = (float) (phasePosition - (double) phase);
        const float* row0 = tableData + (std::size_t) phase * (std::size_t) taps;
        const float* row1 = row0 + taps;
        const auto inverseSum = inverseSums[phase] + alpha * (inverseSums[phase + 1] - inverseSums[phase]);
        double accumulatedL = 0.0;
        double accumulatedR = 0.0;

        for (int k = 0; k < taps; ++k)
        {
            const auto index = base - half + k;

            if (index < 0)
                continue;

            const auto weight = (double) (row0[k] + alpha * (row1[k] - row0[k]));
            double sampleL = 0.0;
            double sampleR = 0.0;

            if (index < impl->inputReceived)
            {
                const auto slot = (std::uint64_t) index & mask;
                sampleL = (double) historyL[slot];
                sampleR = (double) historyR[slot];
            }
            else
            {
                sampleL = (double) impl->lastSampleL;
                sampleR = (double) impl->lastSampleR;
            }

            accumulatedL += weight * sampleL;
            accumulatedR += weight * sampleR;
        }

        if (std::abs (inverseSum) > 1.0e-12f)
        {
            outL[produced] = (float) (accumulatedL * (double) inverseSum);
            outR[produced] = (float) (accumulatedR * (double) inverseSum);
        }
        else
        {
            outL[produced] = 0.0f;
            outR[produced] = 0.0f;
        }

        ++produced;
        ++impl->nextOutput;
    }

    return produced;
}

//==================================================================================================
// Capture ring

struct KomitesCaptureRing::Impl
{
    std::vector<float> left;
    std::vector<float> right;
    std::uint32_t audioMask = 0;
    std::uint32_t infoMask = 0;
    std::vector<BlockInfo> info;
    std::atomic<std::uint64_t> writeCount { 0 };
    std::atomic<std::uint64_t> readCount { 0 };
    std::atomic<int> overruns { 0 };
    std::int64_t ringSamples = 0;
    int maxBlock = 0;
};

KomitesCaptureRing::KomitesCaptureRing() : impl (std::make_unique<Impl>()) {}
KomitesCaptureRing::~KomitesCaptureRing() = default;

void KomitesCaptureRing::prepare (double deviceRate, int maxBlock)
{
    const auto rate = std::max (1.0, deviceRate);
    const auto wantedSamples = (std::uint64_t) std::ceil (kSeconds * rate);
    const auto samples = nextPowerOfTwo (std::max<std::uint64_t> (1024u, wantedSamples));
    const auto infoCount = nextPowerOfTwo (8192u);

    impl->left.assign ((std::size_t) samples, 0.0f);
    impl->right.assign ((std::size_t) samples, 0.0f);
    impl->audioMask = (std::uint32_t) (samples - 1u);
    impl->info.assign ((std::size_t) infoCount, BlockInfo {});
    impl->infoMask = (std::uint32_t) (infoCount - 1u);
    impl->ringSamples = (std::int64_t) samples;
    impl->maxBlock = std::max (1, maxBlock);
    impl->writeCount.store (0, std::memory_order_relaxed);
    impl->readCount.store (0, std::memory_order_relaxed);
    impl->overruns.store (0, std::memory_order_relaxed);
}

bool KomitesCaptureRing::write (const BlockInfo& info, const float* left, const float* right) noexcept
{
    if (left == nullptr || info.numSamples <= 0 || impl->left.empty())
        return false;

    const auto write = impl->writeCount.load (std::memory_order_relaxed);
    const auto read = impl->readCount.load (std::memory_order_acquire);

    if (write - read >= (std::uint64_t) impl->info.size())
    {
        impl->overruns.fetch_add (1, std::memory_order_relaxed);
        return false;
    }

    if (write > read)
    {
        const auto& oldest = impl->info[(std::size_t) (read & impl->infoMask)];

        if (info.stream + info.numSamples > oldest.stream + impl->ringSamples)
        {
            impl->overruns.fetch_add (1, std::memory_order_relaxed);
            return false;
        }
    }

    auto* destinationL = impl->left.data();
    auto* destinationR = impl->right.data();

    for (int i = 0; i < info.numSamples; ++i)
    {
        const auto slot = (std::uint64_t) (info.stream + i) & impl->audioMask;
        destinationL[slot] = left[i];
        destinationR[slot] = right != nullptr ? right[i] : left[i];
    }

    impl->info[(std::size_t) (write & impl->infoMask)] = info;
    impl->writeCount.store (write + 1u, std::memory_order_release);
    return true;
}

bool KomitesCaptureRing::read (BlockInfo& info, float* left, float* right, int capacity) noexcept
{
    if (left == nullptr || impl->left.empty())
        return false;

    const auto write = impl->writeCount.load (std::memory_order_acquire);
    const auto read = impl->readCount.load (std::memory_order_relaxed);

    if (read >= write)
        return false;

    info = impl->info[(std::size_t) (read & impl->infoMask)];

    if (info.numSamples > capacity)
        return false;

    auto* sourceL = impl->left.data();
    auto* sourceR = impl->right.data();

    for (int i = 0; i < info.numSamples; ++i)
    {
        const auto slot = (std::uint64_t) (info.stream + i) & impl->audioMask;
        left[i] = sourceL[slot];
        right[i] = right != nullptr ? sourceR[slot] : sourceL[slot];
    }

    impl->readCount.store (read + 1u, std::memory_order_release);
    return true;
}

int KomitesCaptureRing::getOverruns() const noexcept
{
    return impl->overruns.load (std::memory_order_relaxed);
}

void KomitesCaptureRing::clear() noexcept
{
    impl->readCount.store (impl->writeCount.load (std::memory_order_acquire),
                            std::memory_order_release);
}

//==================================================================================================
// Player core

float sectionTrimGainDbAt (const SectionTrimTimeline& trim, std::int64_t timeline, int rampSamples) noexcept
{
    if (trim.count <= 0)
        return 0.0f;

    const int count = std::min (trim.count, SectionTrimTimeline::kMaxSegments);
    const double ramp = (double) std::max (1, rampSamples);
    const double half = 0.5 * ramp;
    bool foundTransition = false;
    double bestDistance = 0.0;
    double transitionDb = 0.0;
    float targetDb = 0.0f;

    // Segments are sorted and do not overlap (setSectionTrim), so only the one or two
    // around the position can matter: find the first that ends at or after it, less a ramp.
    int first = 0;

    for (int high = count; first < high;)
    {
        const int mid = first + (high - first) / 2;

        if ((double) trim.segments[(std::size_t) mid].end + half < (double) timeline)
            first = mid + 1;
        else
            high = mid;
    }

    for (int i = std::max (0, first - 1); i < count; ++i)
    {
        const auto& segment = trim.segments[(std::size_t) i];

        if ((double) segment.start - half > (double) timeline)
            break;

        if (timeline >= segment.start && timeline < segment.end)
            targetDb = segment.gainDb;

        const auto consider = [&] (std::int64_t boundary, float before, float after)
        {
            if (before == after)
                return;

            const double distance = std::abs ((double) timeline - (double) boundary);

            if (distance > half)
                return;

            if (foundTransition && distance >= bestDistance)
                return;

            const double start = (double) boundary - half;
            double fraction = ((double) timeline - start) / ramp;
            fraction = std::clamp (fraction, 0.0, 1.0);
            transitionDb = (double) before + ((double) after - (double) before) * fraction;
            bestDistance = distance;
            foundTransition = true;
        };

        const float beforeStart = (i > 0
                                   && trim.segments[(std::size_t) (i - 1)].end == segment.start)
                                      ? trim.segments[(std::size_t) (i - 1)].gainDb
                                      : 0.0f;
        consider (segment.start, beforeStart, segment.gainDb);

        const float afterEnd = (i + 1 < count
                                && trim.segments[(std::size_t) (i + 1)].start == segment.end)
                                   ? trim.segments[(std::size_t) (i + 1)].gainDb
                                   : 0.0f;
        consider (segment.end, segment.gainDb, afterEnd);
    }

    return foundTransition ? (float) transitionDb : targetDb;
}

struct KomitesPlayerCore::Impl
{
    explicit Impl (KomitesListenHub& h) : hub (h) {}

    KomitesListenHub& hub;
    Counters counters;
    KomitesCaptureRing capture;
    KomitesCaptureRing inputCapture;

    std::atomic<bool> live { false };
    std::atomic<int> voice { -1 };
    std::atomic<KomitesEngineClient*> client { nullptr };
    std::atomic<bool> detachPending { false };
    std::atomic<bool> inProcess { false };
    std::atomic<std::int64_t> rtSamples { 0 };
    std::atomic<bool> autoLevelOn { false };
    std::atomic<bool> holdsPeaks { true };
    std::atomic<std::uint32_t> engineEpoch { 0 };
    std::atomic<bool> freshStartPending { false };
    std::atomic<std::int64_t> timingOffsetSamples { 0 };
    std::atomic<bool> followChords { false };
    std::atomic<float> interact { 0.0f };
    std::atomic<bool> presenceDip { false };
    std::atomic<int> guideSegmentCount { 0 };
    std::atomic<float> lastDuckDb { 0.0f };
    std::atomic<bool> renderedGuideLastBlock { false };

    std::atomic<std::uint32_t> clockSeq { 0 };
    FrameClock clockData;

    // Selection hand-off: the message thread only writes a slot that is neither the active
    // published slot nor the audio thread's claimed reader slot; the audio thread claims the
    // active slot with a seq_cst store-load handshake before reading it.
    std::array<Selection, 3> selections;
    std::atomic<int> activeSelection { 0 };
    std::atomic<int> readerSelection { -1 };
    int lastWrittenSelection = 0;

    std::array<ChordGuideTimeline, 3> guides;
    std::atomic<int> activeGuide { 0 };
    std::atomic<int> readerGuide { -1 };
    int lastWrittenGuide = 0;

    std::array<BeatGuideTimeline, 3> beatGuides;
    std::atomic<int> activeBeatGuide { 0 };
    std::atomic<int> readerBeatGuide { -1 };
    int lastWrittenBeatGuide = 0;
    BeatGuidePlayer beatPlayer;

    std::array<SectionTrimTimeline, 3> trims;
    std::atomic<int> activeTrim { 0 };
    std::atomic<int> readerTrim { -1 };
    int lastWrittenTrim = 0;
    std::atomic<float> lastSectionTrimDb { 0.0f };

    std::array<OwnPartsTimeline, 3> ownParts;
    std::atomic<int> activeOwnParts { 0 };
    std::atomic<int> readerOwnParts { -1 };
    int lastWrittenOwnParts = 0;
    std::atomic<bool> playsOverOwnParts { false };
    std::atomic<bool> ownPartHeard { false };

    /** Set at each epoch reset; the first late section-change note shortly after the reset is
        the current-position set of a section the playhead landed in (for example a seek into a
        section), not a boundary it missed. */
    std::atomic<bool> skipInitialSectionLate { false };

    double deviceRate = (double) kSampleRate;
    int maxBlock = 0;
    int fdev = (int) kFrameSamples;
    int fadeSamples = 0;
    int crossfadeSamples = 0;
    int sectionTrimRampSamples = 0;
    std::vector<float> trimGains;

    bool liveArmed = false;
    bool hasPlayed = false;
    double liveMix = 1.0;
    double duckDb = 0.0;
    float dipK = 0.0f;
    double svfA1 = 0.0;
    double svfA2 = 0.0;
    double svfA3 = 0.0;
    double svfS1L = 0.0;
    double svfS2L = 0.0;
    double svfS1R = 0.0;
    double svfS2R = 0.0;
    std::uint32_t audioEpoch = 0;
    std::int64_t origin = 0;
    std::int64_t originTimeline = 0;
    std::int64_t nextInputFrame = 0;
    std::int64_t fedInputFrame = 0;
    int fedSamplesInFrame = 0;
    int feedLookahead = 0;
    int inputWarmupRemaining = 0;
    std::int64_t lastLateFrame = -1;
    std::int64_t fadeInFrame = -1;
    bool gapActive = false;
    std::int64_t playedUpTo = 0;

    struct WrapInfo
    {
        std::int64_t stream = 0;
        std::int64_t timeline = 0;
        std::uint32_t lap = 0;
    };

    std::array<WrapInfo, 8> wraps;
    int wrapCount = 0;

    std::vector<float> frameL;
    std::vector<float> frameR;
    std::vector<float> feedL;
    std::vector<float> feedR;
    std::vector<float> pushInterleaved;
    std::vector<float> popInterleaved;
    std::vector<float> answerL;
    std::vector<float> answerR;
    std::vector<float> resampledL;
    std::vector<float> resampledR;
    std::vector<float> outputL;
    std::vector<float> outputR;
    std::vector<float> dryL;
    std::vector<float> dryR;
    std::int64_t jamInputUpTo = 0; ///< the jam's input is captured up to here
    std::vector<float> jamInputL;
    std::vector<float> jamInputR;
    std::vector<float> lastWetL;
    std::vector<float> lastWetR;
    int lastWetCount = 0;
    std::vector<float> seekFadeL;
    std::vector<float> seekFadeR;
    int seekFadeCount = 0;
    int seekFadeRemaining = 0;

    std::vector<float> carryL;
    std::vector<float> carryR;
    std::uint32_t carryMask = 0;
    std::int64_t carryRead = 0;
    std::int64_t carryWrite = 0;

    std::vector<float> outputAudio;
    PeakCeiling ceiling;
    std::int64_t ceilingNext = -1; ///< the stream position it is ready for
    std::uint32_t ceilingEpoch = 0;
    std::vector<std::atomic<std::uint32_t>> slotSeq;
    std::vector<std::atomic<std::uint32_t>> slotEpoch;
    std::vector<std::atomic<std::uint32_t>> slotFrame;
    std::uint32_t slotMask = 0;
    int slotCount = 0;

    KomitesResampler inputResampler;
    KomitesResampler outputResampler;
    KomitesAutoLeveller leveller;
    std::vector<float> zeros;
    int outputWarmupRemaining = 0;

    std::int64_t carryCount() const noexcept { return carryWrite - carryRead; }

    void appendCarry (const float* left, const float* right, int count)
    {
        auto warmup = std::min (inputWarmupRemaining, count);
        inputWarmupRemaining -= warmup;

        for (int i = 0; i < count; ++i)
        {
            if (i < warmup)
                continue;

            const auto slot = (std::uint64_t) carryWrite & carryMask;
            carryL[(std::size_t) slot] = left[i];
            carryR[(std::size_t) slot] = right[i];
            ++carryWrite;
        }
    }

    void takeCarry (float* left, float* right, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            const auto slot = (std::uint64_t) carryRead & carryMask;
            left[i] = carryL[(std::size_t) slot];
            right[i] = carryR[(std::size_t) slot];
            ++carryRead;
        }
    }

    void resetEpoch (std::int64_t stream, std::int64_t timeline, bool seekFade)
    {
        ++audioEpoch;
        engineEpoch.store (audioEpoch, std::memory_order_release);

        seekFadeCount = 0;
        seekFadeRemaining = 0;

        if (seekFade && hasPlayed && seekFadeL.size() > 0)
        {
            seekFadeCount = std::min (lastWetCount, (int) seekFadeL.size());
            seekFadeRemaining = seekFadeCount;
            const auto tailStart = lastWetCount - seekFadeCount;

            for (int i = 0; i < seekFadeCount; ++i)
            {
                seekFadeL[(std::size_t) i] = lastWetL[(std::size_t) (tailStart + i)];
                seekFadeR[(std::size_t) i] = lastWetR[(std::size_t) (tailStart + i)];
            }
        }

        origin = stream;
        originTimeline = timeline;
        nextInputFrame = 0;
        fedInputFrame = 0;
        fedSamplesInFrame = 0;
        inputWarmupRemaining = (int) std::ceil (inputResampler.getLatencyOutputSamples());
        carryRead = 0;
        carryWrite = 0;
        inputResampler.reset();
        outputResampler.reset();
        beatPlayer.reset();
        outputWarmupRemaining = (int) std::ceil (outputResampler.getLatencyOutputSamples());
        skipInitialSectionLate.store (true, std::memory_order_release);
        lastLateFrame = -1;
        fadeInFrame = -1;
        gapActive = false;
        playedUpTo = stream;
        jamInputUpTo = stream;
        wrapCount = 0;
        hasPlayed = false;
        duckDb = 0.0;
        dipK = 0.0f;
        svfS1L = 0.0;
        svfS2L = 0.0;
        svfS1R = 0.0;
        svfS2R = 0.0;
        lastDuckDb.store (0.0f, std::memory_order_release);
    }

    void recordWrap (const KomitesListenHub::Stamp& stamp)
    {
        if (wrapCount >= (int) wraps.size())
        {
            for (std::size_t i = 1; i < wraps.size(); ++i)
                wraps[i - 1] = wraps[i];

            --wrapCount;
        }

        wraps[(std::size_t) wrapCount] = WrapInfo { stamp.stream, stamp.timelineSample, stamp.lap };
        ++wrapCount;
    }

    FrameClock makeClock (const KomitesListenHub::Stamp& stamp, bool playing) const
    {
        FrameClock clock;
        clock.epoch = audioEpoch;
        clock.origin = origin;
        clock.blockStream = stamp.stream;
        clock.blockTimeline = stamp.timelineSample;
        clock.lap = stamp.lap;
        clock.newestFrame = nextInputFrame - 1;
        clock.playing = playing;
        clock.deviceRate = deviceRate;
        return clock;
    }

    void writeClock (const FrameClock& clock) noexcept
    {
        const auto seq = clockSeq.load (std::memory_order_relaxed);
        clockSeq.store (seq + 1u, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        clockData = clock;
        clockSeq.store (seq + 2u, std::memory_order_release);
    }

    FrameClock readClock() const noexcept
    {
        for (;;)
        {
            const auto seq = clockSeq.load (std::memory_order_acquire);

            if ((seq & 1u) != 0u)
            {
                std::this_thread::yield();
                continue;
            }

            const auto copy = clockData;
            std::atomic_thread_fence (std::memory_order_acquire);

            if (clockSeq.load (std::memory_order_relaxed) == seq)
                return copy;
        }
    }

    void mapFrame (std::int64_t frameStart, std::int64_t& timeline, std::uint32_t& lap) const
    {
        if (originTimeline == KomitesListenHub::kNoTimeline)
        {
            timeline = KomitesListenHub::kNoTimeline;
            lap = 0;
            return;
        }

        for (int i = wrapCount - 1; i >= 0; --i)
        {
            if (wraps[(std::size_t) i].stream <= frameStart)
            {
                timeline = wraps[(std::size_t) i].timeline + (frameStart - wraps[(std::size_t) i].stream);
                lap = wraps[(std::size_t) i].lap;
                return;
            }
        }

        timeline = originTimeline + (frameStart - origin);
        lap = 0;
    }

    /** The index of the first part ending after a timeline position; count when there is none. */
    static int firstPartEndingAfter (const OwnPartsTimeline& own, std::int64_t timeline) noexcept
    {
        int first = 0;

        for (int high = std::min (own.count, OwnPartsTimeline::kMaxParts); first < high;)
        {
            const int mid = first + (high - first) / 2;

            if (own.parts[(std::size_t) mid].end <= timeline)
                first = mid + 1;
            else
                high = mid;
        }

        return first;
    }

    void applySectionTrim (float* left, float* right, bool stereo, int numSamples,
                           std::int64_t streamStart, const SectionTrimTimeline& trim) noexcept
    {
        if (numSamples <= 0)
            return;

        if (trim.count <= 0 || originTimeline == KomitesListenHub::kNoTimeline)
        {
            lastSectionTrimDb.store (0.0f, std::memory_order_release);
            return;
        }

        const int count = std::min (trim.count, SectionTrimTimeline::kMaxSegments);
        const double ramp = (double) std::max (1, sectionTrimRampSamples);
        const double half = 0.5 * ramp;
        const bool writeRight = stereo && right != nullptr;
        const auto streamEnd = streamStart + (std::int64_t) numSamples;
        auto position = streamStart;
        float lastDb = 0.0f;

        while (position < streamEnd)
        {
            auto split = streamEnd;

            for (int i = 0; i < wrapCount; ++i)
                if (wraps[(std::size_t) i].stream > position
                    && wraps[(std::size_t) i].stream < split)
                    split = wraps[(std::size_t) i].stream;

            std::int64_t tStart = 0;
            std::uint32_t lap = 0;
            mapFrame (position, tStart, lap);

            const auto runOffset = (int) (position - streamStart);
            const auto runLen = (int) (split - position);
            position = split;

            if (tStart == KomitesListenHub::kNoTimeline || runLen <= 0)
            {
                lastDb = 0.0f;
                continue;
            }

            const auto tEnd = tStart + (std::int64_t) (runLen - 1);
            int first = 0;

            for (int high = count; first < high;)
            {
                const int mid = first + (high - first) / 2;

                if ((double) trim.segments[(std::size_t) mid].end + half < (double) tStart)
                    first = mid + 1;
                else
                    high = mid;
            }

            float flatDb = 0.0f;
            int transitionCount = 0;
            std::int64_t trBoundary = 0;
            float trBefore = 0.0f;
            float trAfter = 0.0f;

            for (int i = std::max (0, first - 1); i < count; ++i)
            {
                const auto& segment = trim.segments[(std::size_t) i];

                if ((double) segment.start - half > (double) tEnd)
                    break;

                if (tStart >= segment.start && tStart < segment.end)
                    flatDb = segment.gainDb;

                const auto checkBoundary = [&] (std::int64_t boundary, float before, float after)
                {
                    if (before == after)
                        return;

                    if ((double) boundary + half >= (double) tStart
                        && (double) boundary - half <= (double) tEnd)
                    {
                        ++transitionCount;
                        trBoundary = boundary;
                        trBefore = before;
                        trAfter = after;
                    }
                };

                const float beforeStart = (i > 0
                                           && trim.segments[(std::size_t) (i - 1)].end == segment.start)
                                              ? trim.segments[(std::size_t) (i - 1)].gainDb
                                              : 0.0f;
                checkBoundary (segment.start, beforeStart, segment.gainDb);

                const float afterEnd = (i + 1 < count
                                        && trim.segments[(std::size_t) (i + 1)].start == segment.end)
                                           ? trim.segments[(std::size_t) (i + 1)].gainDb
                                           : 0.0f;
                checkBoundary (segment.end, segment.gainDb, afterEnd);
            }

            if (transitionCount == 0)
            {
                lastDb = flatDb;

                if (flatDb != 0.0f)
                {
                    const float gain = (float) std::pow (10.0, (double) flatDb / 20.0);

                    for (int k = 0; k < runLen; ++k)
                    {
                        const int idx = runOffset + k;
                        left[idx] *= gain;

                        if (writeRight)
                            right[idx] *= gain;
                    }
                }
            }
            else if (transitionCount == 1)
            {
                const double rStart = (double) trBoundary - half;
                const double rEnd = (double) trBoundary + half;
                const double slopeDbPerSample = ((double) trAfter - (double) trBefore) / ramp;
                const double stepFactor = std::pow (10.0, slopeDbPerSample / 20.0);
                const float gainBefore = trBefore == 0.0f
                                             ? 1.0f
                                             : (float) std::pow (10.0, (double) trBefore / 20.0);
                const float gainAfter = trAfter == 0.0f
                                            ? 1.0f
                                            : (float) std::pow (10.0, (double) trAfter / 20.0);
                bool rampStarted = false;
                double rampGain = 1.0;

                for (int k = 0; k < runLen; ++k)
                {
                    const double t = (double) (tStart + (std::int64_t) k);
                    float gain = 1.0f;

                    if (t < rStart)
                    {
                        lastDb = trBefore;
                        gain = gainBefore;
                    }
                    else if (t > rEnd)
                    {
                        lastDb = trAfter;
                        gain = gainAfter;
                    }
                    else
                    {
                        const double fraction = std::clamp ((t - rStart) / ramp, 0.0, 1.0);
                        lastDb = (float) ((double) trBefore
                                          + ((double) trAfter - (double) trBefore) * fraction);

                        if (! rampStarted)
                        {
                            rampGain = std::pow (10.0, (double) lastDb / 20.0);
                            rampStarted = true;
                        }
                        else
                        {
                            rampGain *= stepFactor;
                        }

                        gain = (float) rampGain;
                    }

                    if (gain != 1.0f)
                    {
                        const int idx = runOffset + k;
                        left[idx] *= gain;

                        if (writeRight)
                            right[idx] *= gain;
                    }
                }
            }
            else
            {
                float cachedDb = 0.0f;
                float gain = 1.0f;

                for (int k = 0; k < runLen; ++k)
                {
                    const float db = sectionTrimGainDbAt (trim, tStart + (std::int64_t) k, sectionTrimRampSamples);
                    lastDb = db;

                    if (db == 0.0f)
                        continue;

                    if (db != cachedDb)
                    {
                        cachedDb = db;
                        gain = (float) std::pow (10.0, (double) db / 20.0);
                    }

                    const int idx = runOffset + k;
                    left[idx] *= gain;

                    if (writeRight)
                        right[idx] *= gain;
                }
            }
        }

        lastSectionTrimDb.store (lastDb, std::memory_order_release);
    }

    void addGuideForStreamRange (const ChordGuideTimeline& guide, std::int64_t start, int count,
                                 float* left, float* right) noexcept
    {
        if (count <= 0 || guide.count <= 0 || guide.sampleRate <= 0.0
            || originTimeline == KomitesListenHub::kNoTimeline)
            return;

        const auto end = start + (std::int64_t) count;
        auto position = start;

        while (position < end)
        {
            const auto split = endOfLap (position, end);
            std::int64_t timeline = 0;
            std::uint32_t lap = 0;
            mapFrame (position, timeline, lap);

            if (timeline != KomitesListenHub::kNoTimeline)
            {
                const auto offset = (int) (position - start);
                renderChordGuide (guide, timeline, (int) (split - position),
                                  (std::int64_t) kOutputLeadFrames * (std::int64_t) fdev,
                                  1.0f, left + offset, right + offset);
            }

            position = split;
        }
    }

    /** Adds the beat to a stretch of what the player hears. Every stretch passes here once, in
        order, as the beat is left out while that has a rhythm of its own. */
    void addBeatForStreamRange (const BeatGuideTimeline& guide, std::int64_t start, int count,
                                float* left, float* right) noexcept
    {
        beatPlayer.listen (left, right, count);
        const auto end = start + (std::int64_t) count;

        for (auto position = start; position < end;)
        {
            const auto split = endOfLap (position, end);
            std::int64_t timeline = 0;
            std::uint32_t lap = 0;
            mapFrame (position, timeline, lap);

            if (timeline != KomitesListenHub::kNoTimeline)
            {
                const auto offset = (int) (position - start);
                beatPlayer.render (guide, timeline, (int) (split - position), left + offset, right + offset);
            }

            position = split;
        }
    }

    /** Where the cycle starts over next in the stream after `position`, or `end` when it doesn't. */
    std::int64_t endOfLap (std::int64_t position, std::int64_t end) const noexcept
    {
        for (int i = 0; i < wrapCount; ++i)
            if (wraps[(std::size_t) i].stream > position && wraps[(std::size_t) i].stream < end)
                end = wraps[(std::size_t) i].stream;

        return end;
    }

    double processBandpass (double input, double& s1, double& s2) const noexcept
    {
        const double v3 = input - s2;
        const double v1 = svfA1 * s1 + svfA2 * v3;
        const double v2 = s2 + svfA2 * s1 + svfA3 * v3;
        s1 = 2.0 * v1 - s1;
        s2 = 2.0 * v2 - s2;

        if (std::abs (s1) < 1.0e-30)
            s1 = 0.0;

        if (std::abs (s2) < 1.0e-30)
            s2 = 0.0;

        return v1;
    }

    void applyDucking (float* left, float* right, bool stereo, int numSamples,
                       const Selection& selection, std::int64_t blockStart) noexcept
    {
        float key = 0.0f;
        const auto oneSecond = (std::int64_t) std::llround (deviceRate);

        for (int i = 0; i < selection.count; ++i)
        {
            const auto id = selection.ids[(std::size_t) i];

            if (! hub.isSourceLive (id))
                continue;

            if (hub.writtenUpTo (id) < blockStart - oneSecond)
                continue;

            key = std::max (key, hub.getPeak (id));
        }

        const double keyDb = 20.0 * std::log10 ((double) key + 1.0e-9);
        const double amount = std::clamp ((keyDb + 45.0) / 15.0, 0.0, 1.0);
        const double interactValue = (double) interact.load (std::memory_order_acquire);
        const double targetDb = -5.0 * interactValue * amount;
        const double tau = std::max (1.0e-4, targetDb < duckDb ? 0.020 : 0.250);
        const double coeff = std::exp (-(double) numSamples / (tau * deviceRate));
        double newDuckDb = coeff * duckDb + (1.0 - coeff) * targetDb;

        // The release is exponential and never reaches 0 dB by itself: snap once it is inaudible,
        // so the stage switches off and the output is bit-identical again.
        if (targetDb == 0.0 && std::abs (newDuckDb) < 1.0e-3)
            newDuckDb = 0.0;

        const float startGain = (float) std::pow (10.0, duckDb / 20.0);
        const float endGain = (float) std::pow (10.0, newDuckDb / 20.0);
        duckDb = newDuckDb;
        lastDuckDb.store ((float) duckDb, std::memory_order_release);

        const bool dipOn = presenceDip.load (std::memory_order_acquire);
        float targetK = dipOn
                            ? (float) std::clamp (0.35 * (duckDb / -5.0), 0.0, 0.35)
                            : 0.0f;

        if (targetK < 1.0e-4f)
            targetK = 0.0f;
        const float startK = dipK;
        const float endK = targetK;

        // A dip that has just ended leaves no state behind for the next one.
        if (startK == 0.0f && endK == 0.0f)
        {
            svfS1L = svfS2L = svfS1R = svfS2R = 0.0;
        }
        dipK = endK;

        if (startGain == 1.0f && endGain == 1.0f && startK == 0.0f && endK == 0.0f)
            return;

        const bool runFilter = startK != 0.0f || endK != 0.0f;
        const float gainStep = numSamples > 1
                                   ? (endGain - startGain) / (float) (numSamples - 1)
                                   : 0.0f;
        const float kStep = numSamples > 1
                                ? (endK - startK) / (float) (numSamples - 1)
                                : 0.0f;
        float gain = startGain;
        float k = startK;

        for (int i = 0; i < numSamples; ++i)
        {
            const float sampleGain = numSamples == 1 ? endGain : gain;
            const float sampleK = numSamples == 1 ? endK : k;
            double l = (double) left[i] * (double) sampleGain;

            if (runFilter)
                l -= (double) sampleK * processBandpass (l, svfS1L, svfS2L);

            left[i] = (float) l;

            if (stereo)
            {
                double r = (double) right[i] * (double) sampleGain;

                if (runFilter)
                    r -= (double) sampleK * processBandpass (r, svfS1R, svfS2R);

                right[i] = (float) r;
            }

            gain += gainStep;
            k += kStep;
        }
    }

    /** Magenta sometimes plays past full scale. What sounds next is in the ring already, so its
        peaks can be held there without a delay. Everything else comes out as it was. */
    void holdPeaks (float* const* channels, bool stereo, int count, std::int64_t start,
                    std::int64_t outputOrigin) noexcept
    {
        std::int64_t frameStart = 0, frameEnd = 0;
        std::size_t base = 0;
        bool present = false;

        const auto peakAt = [&] (std::int64_t position)
        {
            if (position < frameStart || position >= frameEnd)
            {
                const auto relative = position - outputOrigin;
                const auto frame = relative >= 0 ? relative / fdev : -1;
                frameStart = relative >= 0 ? outputOrigin + frame * fdev : position;
                frameEnd = relative >= 0 ? frameStart + fdev : outputOrigin;
                base = (std::size_t) ((std::uint32_t) frame & slotMask) * (std::size_t) fdev;
                present = frame >= kOutputLeadFrames && framePresent (frame);
            }

            if (! present)
                return 0.0f;

            const auto* sample = outputAudio.data() + (base + (std::size_t) (position - frameStart)) * 2u;
            return std::max (std::abs (sample[0]), std::abs (sample[1]));
        };

        const int ahead = ceiling.getLookahead();

        if (start != ceilingNext || audioEpoch != ceilingEpoch)
        {
            ceiling.reset();
            ceilingEpoch = audioEpoch;

            for (int i = 0; i < ahead; ++i)
                ceiling.look (peakAt (start + i));
        }

        for (int i = 0; i < count; ++i)
        {
            const float gain = ceiling.next (peakAt (start + i + ahead));
            channels[0][i] = ceiling.hold (channels[0][i], gain);

            if (stereo)
                channels[1][i] = ceiling.hold (channels[1][i], gain);
        }

        ceilingNext = start + count;
    }

    bool framePresent (std::int64_t frame) const noexcept
    {
        if (frame < 0)
            return false;

        const auto slot = (std::uint32_t) frame & slotMask;
        const auto seq = slotSeq[(std::size_t) slot].load (std::memory_order_acquire);

        if ((seq & 1u) != 0u)
            return false;

        const bool matches = slotEpoch[(std::size_t) slot].load (std::memory_order_relaxed)
                                 == audioEpoch
                             && slotFrame[(std::size_t) slot].load (std::memory_order_relaxed)
                                    == (std::uint32_t) frame;

        if (! matches || slotSeq[(std::size_t) slot].load (std::memory_order_acquire) != seq)
            return false;

        return true;
    }

    void writeOutputFrame (std::int64_t frame, const float* left, const float* right)
    {
        const auto slot = (std::uint32_t) frame & slotMask;
        const auto seq = slotSeq[(std::size_t) slot].load (std::memory_order_relaxed);
        slotSeq[(std::size_t) slot].store (seq + 1u, std::memory_order_release);

        auto* destination = outputAudio.data();

        for (int i = 0; i < fdev; ++i)
        {
            const auto index = ((std::size_t) slot * (std::size_t) fdev + (std::size_t) i) * 2u;
            destination[index] = left[i];
            destination[index + 1u] = right[i];
        }

        slotEpoch[(std::size_t) slot].store (audioEpoch, std::memory_order_relaxed);
        slotFrame[(std::size_t) slot].store ((std::uint32_t) frame, std::memory_order_relaxed);
        slotSeq[(std::size_t) slot].store (seq + 2u, std::memory_order_release);
    }

    void readOutputFrame (std::int64_t frame, float* left, float* right) const
    {
        const auto slot = (std::uint32_t) frame & slotMask;
        const auto* source = outputAudio.data();

        for (int i = 0; i < fdev; ++i)
        {
            const auto index = ((std::size_t) slot * (std::size_t) fdev + (std::size_t) i) * 2u;
            left[i] = source[index];
            right[i] = source[index + 1u];
        }
    }
};

namespace {

struct InProcessScope
{
    // seq_cst on both sides: setClient stores detachPending then loads inProcess, and process
    // stores inProcess then loads detachPending. Release/acquire would let x86 reorder each
    // store after its load, and both threads could miss the other (Dekker).
    explicit InProcessScope (std::atomic<bool>& flag) : inProcess (flag)
    {
        inProcess.store (true, std::memory_order_seq_cst);
    }

    ~InProcessScope()
    {
        inProcess.store (false, std::memory_order_seq_cst);
    }

    std::atomic<bool>& inProcess;
};

} // namespace

KomitesPlayerCore::KomitesPlayerCore (KomitesListenHub& hub) : impl (std::make_unique<Impl> (hub)) {}
KomitesPlayerCore::~KomitesPlayerCore() = default;

void KomitesPlayerCore::prepare (double deviceRate, int maxBlockSize)
{
    if (deviceRate <= 0.0 || maxBlockSize <= 0)
        return;

    impl->deviceRate = deviceRate;
    impl->maxBlock = maxBlockSize;

    const auto framesPerSecond = deviceRate / 25.0;
    jassert (std::abs (framesPerSecond - std::round (framesPerSecond)) < 1.0e-6);
    impl->fdev = std::max (1, (int) std::llround (framesPerSecond));
    impl->fadeSamples = std::max (1, (int) std::llround (deviceRate * 0.005));
    impl->crossfadeSamples = std::max (1, (int) std::llround (deviceRate * 0.010));

    const double dipCutoff = std::clamp (2500.0, 5.0, 0.49 * deviceRate);
    const double dipG = std::tan (juce::MathConstants<double>::pi * dipCutoff / deviceRate);
    const double dipDamping = 1.0 / 0.7;
    impl->svfA1 = 1.0 / (1.0 + dipG * (dipG + dipDamping));
    impl->svfA2 = dipG * impl->svfA1;
    impl->svfA3 = dipG * impl->svfA2;

    const auto frameSamples = (int) kFrameSamples;
    const auto frameCapacity = std::max<std::size_t> ((std::size_t) impl->fdev,
                                                     (std::size_t) frameSamples);
    impl->frameL.assign (frameCapacity, 0.0f);
    impl->frameR.assign (frameCapacity, 0.0f);

    impl->feedLookahead = 8;
    impl->inputResampler.prepare (deviceRate, (double) kSampleRate,
                                   impl->fdev + impl->feedLookahead + 16);
    impl->feedLookahead = (int) std::ceil (impl->inputResampler.getLatencyOutputSamples()
                                            * deviceRate / (double) kSampleRate)
                          + 4;
    impl->feedL.assign ((std::size_t) (impl->fdev + impl->feedLookahead), 0.0f);
    impl->feedR.assign ((std::size_t) (impl->fdev + impl->feedLookahead), 0.0f);

    impl->pushInterleaved.assign ((std::size_t) frameSamples * 2u, 0.0f);
    impl->popInterleaved.assign ((std::size_t) frameSamples * 2u, 0.0f);
    impl->answerL.assign ((std::size_t) frameSamples, 0.0f);
    impl->answerR.assign ((std::size_t) frameSamples, 0.0f);

    const auto resampleCapacity = (std::size_t) std::ceil ((double) frameSamples * deviceRate
                                                           / (double) kSampleRate)
                                  + 1024u
                                  + (std::size_t) std::ceil (16.0 * deviceRate / (double) kSampleRate);
    impl->resampledL.assign (resampleCapacity, 0.0f);
    impl->resampledR.assign (resampleCapacity, 0.0f);
    impl->outputL.assign ((std::size_t) impl->fdev, 0.0f);
    impl->outputR.assign ((std::size_t) impl->fdev, 0.0f);

    impl->dryL.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->dryR.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->jamInputL.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->jamInputR.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->lastWetL.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->lastWetR.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->lastWetCount = 0;
    impl->seekFadeL.assign ((std::size_t) impl->crossfadeSamples, 0.0f);
    impl->seekFadeR.assign ((std::size_t) impl->crossfadeSamples, 0.0f);
    impl->seekFadeCount = 0;
    impl->seekFadeRemaining = 0;

    impl->carryL.assign ((std::size_t) nextPowerOfTwo ((std::uint64_t) (frameSamples * 2 + 128)),
                         0.0f);
    impl->carryR.assign (impl->carryL.size(), 0.0f);
    impl->carryMask = (std::uint32_t) (impl->carryL.size() - 1u);
    impl->carryRead = 0;
    impl->carryWrite = 0;

    const auto slotCount = nextPowerOfTwo ((std::uint64_t) std::ceil (2.0 * deviceRate
                                                                     / (double) impl->fdev) + 2u);
    impl->slotCount = (int) slotCount;
    impl->slotMask = (std::uint32_t) (slotCount - 1u);
    impl->outputAudio.assign ((std::size_t) slotCount * (std::size_t) impl->fdev * 2u, 0.0f);
    impl->slotSeq = std::vector<std::atomic<std::uint32_t>> ((std::size_t) slotCount);
    impl->slotEpoch = std::vector<std::atomic<std::uint32_t>> ((std::size_t) slotCount);
    impl->slotFrame = std::vector<std::atomic<std::uint32_t>> ((std::size_t) slotCount);

    impl->ceiling.prepare (deviceRate, 1.0f);
    impl->ceilingNext = -1;

    impl->outputResampler.prepare ((double) kSampleRate, deviceRate, frameSamples + 128);
    impl->outputWarmupRemaining = (int) std::ceil (impl->outputResampler.getLatencyOutputSamples());
    impl->leveller.prepare (deviceRate);
    impl->beatPlayer.prepare (deviceRate);
    impl->capture.prepare (deviceRate, maxBlockSize);
    impl->inputCapture.prepare (deviceRate, maxBlockSize);

    impl->zeros.assign (128u, 0.0f);

    impl->liveArmed = false;
    impl->hasPlayed = false;
    impl->liveMix = 0.0;
    impl->sectionTrimRampSamples = std::max (1, (int) std::llround (deviceRate * 0.05));
    impl->trimGains.assign ((std::size_t) maxBlockSize, 0.0f);
    impl->audioEpoch = 0;
    impl->engineEpoch.store (0, std::memory_order_release);
    impl->lastLateFrame = -1;
    impl->fadeInFrame = -1;
    impl->gapActive = false;
    impl->wrapCount = 0;
    impl->inputWarmupRemaining = (int) std::ceil (impl->inputResampler.getLatencyOutputSamples());
    impl->activeSelection.store (0, std::memory_order_seq_cst);
    impl->readerSelection.store (-1, std::memory_order_seq_cst);
    impl->lastWrittenSelection = 0;
    impl->activeGuide.store (0, std::memory_order_seq_cst);
    impl->readerGuide.store (-1, std::memory_order_seq_cst);
    impl->lastWrittenGuide = 0;

    for (auto& guide : impl->guides)
        guide = ChordGuideTimeline {};

    impl->activeBeatGuide.store (0, std::memory_order_seq_cst);
    impl->readerBeatGuide.store (-1, std::memory_order_seq_cst);
    impl->lastWrittenBeatGuide = 0;

    for (auto& guide : impl->beatGuides)
        guide.count = 0;

    for (auto& trim : impl->trims)
        trim = SectionTrimTimeline {};

    impl->activeTrim.store (0, std::memory_order_seq_cst);
    impl->readerTrim.store (-1, std::memory_order_seq_cst);
    impl->lastWrittenTrim = 0;
    impl->lastSectionTrimDb.store (0.0f, std::memory_order_release);

    impl->guideSegmentCount.store (0, std::memory_order_release);
    impl->duckDb = 0.0;
    impl->dipK = 0.0f;
    impl->svfS1L = 0.0;
    impl->svfS2L = 0.0;
    impl->svfS1R = 0.0;
    impl->svfS2R = 0.0;
    impl->lastDuckDb.store (0.0f, std::memory_order_release);
    impl->renderedGuideLastBlock.store (false, std::memory_order_release);
    impl->skipInitialSectionLate.store (false, std::memory_order_release);
}

void KomitesPlayerCore::setClient (KomitesEngineClient* client, int voice)
{
    impl->detachPending.store (true, std::memory_order_seq_cst);

    const auto started = juce::Time::getMillisecondCounter();
    bool countedSlow = false;

    while (impl->inProcess.load (std::memory_order_seq_cst))
    {
        if (! countedSlow && juce::Time::getMillisecondCounter() - started >= 200u)
        {
            impl->counters.slowDetaches.fetch_add (1, std::memory_order_relaxed);
            countedSlow = true;
        }

        std::this_thread::sleep_for (std::chrono::milliseconds (1));
    }

    impl->client.store (client, std::memory_order_release);
    impl->voice.store (voice, std::memory_order_relaxed);
    impl->detachPending.store (false, std::memory_order_release);
}

void KomitesPlayerCore::setInProcessForTesting (bool held) noexcept
{
    impl->inProcess.store (held, std::memory_order_seq_cst);
}

int KomitesPlayerCore::getVoice() const noexcept
{
    return impl->voice.load (std::memory_order_relaxed);
}

void KomitesPlayerCore::setLive (bool live) noexcept
{
    impl->live.store (live, std::memory_order_release);
}

bool KomitesPlayerCore::isLive() const noexcept
{
    return impl->live.load (std::memory_order_acquire);
}

void KomitesPlayerCore::requestFreshStart() noexcept
{
    if (impl->live.load (std::memory_order_acquire))
        impl->freshStartPending.store (true, std::memory_order_release);
}

void KomitesPlayerCore::setSources (const Selection& selection) noexcept
{
    // Pick a slot that is neither the published active slot nor the audio thread's claimed
    // reader slot, write it, then publish it. seq_cst on both sides makes the check and claim
    // a store-load handshake: the writer can never overwrite the slot the reader holds.
    const auto active = impl->activeSelection.load (std::memory_order_seq_cst);
    const auto reader = impl->readerSelection.load (std::memory_order_seq_cst);
    auto next = (impl->lastWrittenSelection + 1) % 3;

    for (int tries = 0; tries < 3; ++tries)
    {
        if (next != active && next != reader)
            break;

        next = (next + 1) % 3;
    }

    impl->selections[(std::size_t) next] = selection;
    impl->lastWrittenSelection = next;
    impl->activeSelection.store (next, std::memory_order_seq_cst);
}

void KomitesPlayerCore::setTimingOffsetSamples (std::int64_t samples) noexcept
{
    impl->timingOffsetSamples.store (samples, std::memory_order_release);
}

std::int64_t KomitesPlayerCore::getTimingOffsetSamplesForTesting() const noexcept
{
    return impl->timingOffsetSamples.load (std::memory_order_acquire);
}

void KomitesPlayerCore::setChordGuide (const ChordGuideTimeline& timeline) noexcept
{
    const auto active = impl->activeGuide.load (std::memory_order_seq_cst);
    const auto reader = impl->readerGuide.load (std::memory_order_seq_cst);
    auto next = (impl->lastWrittenGuide + 1) % 3;

    for (int tries = 0; tries < 3; ++tries)
    {
        if (next != active && next != reader)
            break;

        next = (next + 1) % 3;
    }

    impl->guides[(std::size_t) next] = timeline;
    impl->lastWrittenGuide = next;
    impl->guideSegmentCount.store (timeline.count, std::memory_order_release);
    impl->activeGuide.store (next, std::memory_order_seq_cst);
}

void KomitesPlayerCore::setBeatGuide (const BeatGuideTimeline& timeline) noexcept
{
    const auto active = impl->activeBeatGuide.load (std::memory_order_seq_cst);
    const auto reader = impl->readerBeatGuide.load (std::memory_order_seq_cst);
    auto next = (impl->lastWrittenBeatGuide + 1) % 3;

    while (next == active || next == reader)
        next = (next + 1) % 3;

    impl->beatGuides[(std::size_t) next] = timeline;
    impl->lastWrittenBeatGuide = next;
    impl->activeBeatGuide.store (next, std::memory_order_seq_cst);
}

void KomitesPlayerCore::setSectionTrim (const SectionTrimTimeline& timeline) noexcept
{
    auto sorted = timeline;
    sorted.count = std::clamp (sorted.count, 0, SectionTrimTimeline::kMaxSegments);

    std::sort (sorted.segments.begin(), sorted.segments.begin() + sorted.count,
               [] (const SectionTrimTimeline::Segment& a, const SectionTrimTimeline::Segment& b)
               {
                   return a.start < b.start;
               });

    for (int i = 0; i + 1 < sorted.count; ++i)
        sorted.segments[(std::size_t) i].end = std::min (sorted.segments[(std::size_t) i].end,
                                                         sorted.segments[(std::size_t) (i + 1)].start);

    const auto active = impl->activeTrim.load (std::memory_order_seq_cst);
    const auto reader = impl->readerTrim.load (std::memory_order_seq_cst);
    auto next = (impl->lastWrittenTrim + 1) % 3;

    for (int tries = 0; tries < 3; ++tries)
    {
        if (next != active && next != reader)
            break;

        next = (next + 1) % 3;
    }

    impl->trims[(std::size_t) next] = sorted;
    impl->lastWrittenTrim = next;
    impl->activeTrim.store (next, std::memory_order_seq_cst);
}

void KomitesPlayerCore::setOwnParts (const OwnPartsTimeline& timeline) noexcept
{
    OwnPartsTimeline merged;
    auto sorted = timeline;
    sorted.count = std::clamp (sorted.count, 0, OwnPartsTimeline::kMaxParts);
    std::sort (sorted.parts.begin(), sorted.parts.begin() + sorted.count,
               [] (const OwnPartsTimeline::Part& a, const OwnPartsTimeline::Part& b)
               {
                   return a.start < b.start;
               });

    for (int i = 0; i < sorted.count; ++i)
    {
        const auto& part = sorted.parts[(std::size_t) i];

        if (part.end <= part.start)
            continue;

        if (merged.count > 0 && part.start <= merged.parts[(std::size_t) (merged.count - 1)].end)
        {
            auto& last = merged.parts[(std::size_t) (merged.count - 1)];
            last.end = std::max (last.end, part.end);
        }
        else
        {
            merged.parts[(std::size_t) merged.count++] = part;
        }
    }

    const auto active = impl->activeOwnParts.load (std::memory_order_seq_cst);
    const auto reader = impl->readerOwnParts.load (std::memory_order_seq_cst);
    auto next = (impl->lastWrittenOwnParts + 1) % 3;

    for (int tries = 0; tries < 3; ++tries)
    {
        if (next != active && next != reader)
            break;

        next = (next + 1) % 3;
    }

    impl->ownParts[(std::size_t) next] = merged;
    impl->lastWrittenOwnParts = next;
    impl->activeOwnParts.store (next, std::memory_order_seq_cst);
}

void KomitesPlayerCore::setPlaysOverOwnParts (bool on) noexcept
{
    impl->playsOverOwnParts.store (on, std::memory_order_release);
}

bool KomitesPlayerCore::isOwnPartHeard() const noexcept
{
    return impl->ownPartHeard.load (std::memory_order_acquire);
}

void KomitesPlayerCore::setFollowChords (bool on) noexcept
{
    impl->followChords.store (on, std::memory_order_release);
}

void KomitesPlayerCore::setInteract (float amount) noexcept
{
    impl->interact.store (std::clamp (amount, 0.0f, 1.0f), std::memory_order_release);
}

void KomitesPlayerCore::setPresenceDip (bool on) noexcept
{
    impl->presenceDip.store (on, std::memory_order_release);
}

float KomitesPlayerCore::getDuckDbForTesting() const noexcept
{
    return impl->lastDuckDb.load (std::memory_order_acquire);
}

float KomitesPlayerCore::getSectionTrimDbForTesting() const noexcept
{
    return impl->lastSectionTrimDb.load (std::memory_order_acquire);
}

int KomitesPlayerCore::getChordGuideSegmentCountForTesting() const noexcept
{
    return impl->guideSegmentCount.load (std::memory_order_acquire);
}

float KomitesPlayerCore::getChordGuideToneHzForTesting (int segment, int tone) const noexcept
{
    const auto slot = impl->activeGuide.load (std::memory_order_seq_cst);

    if (slot < 0 || slot >= 3)
        return 0.0f;

    const auto& guide = impl->guides[(std::size_t) slot];

    if (segment < 0 || segment >= guide.count || tone < 0
        || tone >= guide.segments[(std::size_t) segment].numTones)
        return 0.0f;

    return guide.segments[(std::size_t) segment].hz[(std::size_t) tone];
}

bool KomitesPlayerCore::renderedGuideLastBlockForTesting() const noexcept
{
    return impl->renderedGuideLastBlock.load (std::memory_order_acquire);
}

void KomitesPlayerCore::beginSelectionReadForTesting() noexcept
{
    int slot = 0;

    for (;;)
    {
        slot = impl->activeSelection.load (std::memory_order_seq_cst);
        impl->readerSelection.store (slot, std::memory_order_seq_cst);

        if (impl->activeSelection.load (std::memory_order_seq_cst) == slot)
            break;
    }
}

void KomitesPlayerCore::endSelectionReadForTesting() noexcept
{
    impl->readerSelection.store (-1, std::memory_order_seq_cst);
}

KomitesPlayerCore::Selection KomitesPlayerCore::heldSelectionForTesting() const
{
    const auto slot = impl->readerSelection.load (std::memory_order_seq_cst);
    return slot >= 0 && slot < 3 ? impl->selections[(std::size_t) slot] : Selection{};
}

void KomitesPlayerCore::setRtSamples (std::int64_t samples) noexcept
{
    impl->rtSamples.store (std::max<std::int64_t> (0, samples), std::memory_order_release);
}

std::int64_t KomitesPlayerCore::getRtSamplesForTesting() const noexcept
{
    return impl->rtSamples.load (std::memory_order_acquire);
}

void KomitesPlayerCore::setHoldPeaks (bool on) noexcept
{
    impl->holdsPeaks.store (on, std::memory_order_release);
}

void KomitesPlayerCore::setAutoLevel (bool on) noexcept
{
    impl->autoLevelOn.store (on, std::memory_order_release);
}

bool KomitesPlayerCore::isAutoLevelOn() const noexcept
{
    return impl->autoLevelOn.load (std::memory_order_acquire);
}

KomitesCaptureRing& KomitesPlayerCore::getCaptureRing() noexcept
{
    return impl->capture;
}

KomitesCaptureRing& KomitesPlayerCore::getInputCaptureRing() noexcept
{
    return impl->inputCapture;
}

const KomitesPlayerCore::Counters& KomitesPlayerCore::getCounters() const noexcept
{
    return impl->counters;
}

std::uint32_t KomitesPlayerCore::getEngineEpoch() const noexcept
{
    return impl->engineEpoch.load (std::memory_order_acquire);
}

KomitesPlayerCore::FrameClock KomitesPlayerCore::getFrameClock() const noexcept
{
    return impl->readClock();
}

void KomitesPlayerCore::noteLateSectionChange() noexcept
{
    if (impl->skipInitialSectionLate.exchange (false, std::memory_order_acq_rel))
    {
        const auto clock = impl->readClock();

        // The current-position set of a section the playhead landed in (a seek into a section)
        // goes out at -1 by design; only its boundary was skipped, so it is not late.
        if (clock.newestFrame <= 8)
            return;
    }

    impl->counters.lateSectionChanges.fetch_add (1, std::memory_order_relaxed);
}

void KomitesPlayerCore::process (float* const* channels, int numChannels, const Block& block) noexcept
{
    const InProcessScope scope (impl->inProcess);

    if (channels == nullptr || numChannels <= 0 || block.numSamples <= 0)
        return;

    juce::ScopedNoDenormals noDenormals;
    auto* client = impl->detachPending.load (std::memory_order_seq_cst)
                     ? nullptr
                     : impl->client.load (std::memory_order_acquire);
    const bool live = client != nullptr && impl->live.load (std::memory_order_acquire);

    if (block.rendering)
        return;

    impl->renderedGuideLastBlock.store (false, std::memory_order_release);

    if (! live)
    {
        impl->liveArmed = false;
        impl->ownPartHeard.store (false, std::memory_order_release);

        if (impl->liveMix > 0.0)
        {
            const auto step = 1.0 / (double) impl->crossfadeSamples;
            double mix = impl->liveMix;

            for (int i = 0; i < block.numSamples; ++i)
            {
                mix = std::max (0.0, mix - step);
                const auto wetIndex = std::min (i, std::max (0, impl->lastWetCount - 1));
                const auto wetL = impl->lastWetCount > 0 ? impl->lastWetL[(std::size_t) wetIndex] : 0.0f;
                const auto wetR = impl->lastWetCount > 0 ? impl->lastWetR[(std::size_t) wetIndex] : 0.0f;

                channels[0][i] = (float) ((double) channels[0][i] * (1.0 - mix)
                                          + (double) wetL * mix);

                if (numChannels > 1)
                    channels[1][i] = (float) ((double) channels[1][i] * (1.0 - mix)
                                              + (double) wetR * mix);
            }

            impl->liveMix = mix;
        }

        FrameClock clock;
        clock.epoch = impl->audioEpoch;
        clock.origin = impl->origin;
        clock.blockStream = impl->origin;
        clock.blockTimeline = impl->originTimeline;
        clock.newestFrame = impl->nextInputFrame - 1;
        clock.deviceRate = impl->deviceRate;
        impl->writeClock (clock);
        return;
    }

    // Jam: with the transport stopped and a device stream position at hand, the live player
    // runs exactly as while playing, on the hub's free-running jam clock.
    const bool jam = ! block.playing && block.blockKey >= 0 && impl->hub.isJam();
    const auto stamp = impl->hub.stamp (block.timelineStart, block.numSamples, block.playing,
                                        block.blockKey);

    if (! block.playing && ! jam)
    {
        impl->hasPlayed = false;
        impl->liveArmed = true;
        impl->ownPartHeard.store (false, std::memory_order_release);
        impl->writeClock (impl->makeClock (stamp, false));
        return;
    }

    const bool freshStart = impl->freshStartPending.exchange (false, std::memory_order_acq_rel);

    if (! impl->liveArmed)
    {
        impl->resetEpoch (stamp.stream, stamp.timelineSample, false);
        impl->liveMix = 0.0;
        impl->liveArmed = true;
    }
    else if (stamp.reset || freshStart)
    {
        impl->resetEpoch (stamp.stream, stamp.timelineSample, true);
    }
    else if (stamp.wrapped)
    {
        impl->recordWrap (stamp);
    }

    const bool clockPlaying = block.playing || jam;
    impl->writeClock (impl->makeClock (stamp, clockPlaying));

    const auto blockStart = stamp.stream;
    const auto blockEnd = stamp.stream + block.numSamples;
    const auto timingOffset = impl->timingOffsetSamples.load (std::memory_order_acquire);
    int selectionIndex = 0;

    for (;;)
    {
        selectionIndex = impl->activeSelection.load (std::memory_order_seq_cst);
        impl->readerSelection.store (selectionIndex, std::memory_order_seq_cst);

        if (impl->activeSelection.load (std::memory_order_seq_cst) == selectionIndex)
            break;
    }

    const auto& selection = impl->selections[(std::size_t) selectionIndex];

    int guideIndex = 0;

    for (;;)
    {
        guideIndex = impl->activeGuide.load (std::memory_order_seq_cst);
        impl->readerGuide.store (guideIndex, std::memory_order_seq_cst);

        if (impl->activeGuide.load (std::memory_order_seq_cst) == guideIndex)
            break;
    }

    const auto& chordGuide = impl->guides[(std::size_t) guideIndex];
    int beatGuideIndex = 0;

    for (;;)
    {
        beatGuideIndex = impl->activeBeatGuide.load (std::memory_order_seq_cst);
        impl->readerBeatGuide.store (beatGuideIndex, std::memory_order_seq_cst);

        if (impl->activeBeatGuide.load (std::memory_order_seq_cst) == beatGuideIndex)
            break;
    }

    const auto& beatGuide = impl->beatGuides[(std::size_t) beatGuideIndex];
    int trimIndex = 0;

    for (;;)
    {
        trimIndex = impl->activeTrim.load (std::memory_order_seq_cst);
        impl->readerTrim.store (trimIndex, std::memory_order_seq_cst);

        if (impl->activeTrim.load (std::memory_order_seq_cst) == trimIndex)
            break;
    }

    const auto& sectionTrim = impl->trims[(std::size_t) trimIndex];
    const bool renderGuide = block.playing
                             && impl->originTimeline != KomitesListenHub::kNoTimeline
                             && impl->followChords.load (std::memory_order_acquire)
                             && chordGuide.count > 0 && chordGuide.sampleRate > 0.0;
    const bool renderBeat = block.playing && beatGuide.count > 0
                            && impl->originTimeline != KomitesListenHub::kNoTimeline;
    bool guideRendered = false;

    const bool anyLive = [&selection, this]()
    {
        for (int i = 0; i < selection.count; ++i)
            if (impl->hub.isSourceLive (selection.ids[(std::size_t) i]))
                return true;

        return false;
    }();

    const auto rt = anyLive ? impl->rtSamples.load (std::memory_order_acquire) : 0;
    const bool passThroughInput = impl->inputResampler.isPassThrough();
    const bool leveled = impl->autoLevelOn.load (std::memory_order_acquire);
    const auto voice = impl->voice.load (std::memory_order_relaxed);

    const auto readSources = [&] (std::int64_t start, int count, float* left, float* right)
    {
        std::fill (left, left + count, 0.0f);
        std::fill (right, right + count, 0.0f);

        for (int i = 0; i < selection.count; ++i)
        {
            const auto id = selection.ids[(std::size_t) i];
            const auto shifted = start + (impl->hub.isSourceLive (id) ? rt : 0);
            impl->hub.readAdd (id, shifted, count, selection.gains[(std::size_t) i], left, right);
        }
    };

    if (jam)
    {
        // The jam's input: the same summed selection the frames carry, at the device rate and
        // before the resampler, keyed by the same stream positions as the output capture. It is
        // taken once every source that plays has written it: a live one is read rt ahead.
        auto written = blockEnd;

        for (int i = 0; i < selection.count; ++i)
        {
            const auto id = selection.ids[(std::size_t) i];
            const auto upTo = impl->hub.writtenUpTo (id);
            const bool plays = upTo >= blockStart - impl->hub.getSourceDelay (id);

            if (plays)
                written = std::min (written, upTo - (impl->hub.isSourceLive (id) ? rt : 0));
        }

        while (impl->jamInputUpTo < written)
        {
            const auto inputCount = (int) std::min<std::int64_t> (written - impl->jamInputUpTo, impl->maxBlock);
            readSources (impl->jamInputUpTo, inputCount, impl->jamInputL.data(), impl->jamInputR.data());

            KomitesCaptureRing::BlockInfo inputInfo;
            inputInfo.stream = impl->jamInputUpTo;
            inputInfo.timelineSample = KomitesListenHub::kNoTimeline;
            inputInfo.lap = 0;
            inputInfo.epoch = impl->audioEpoch;
            inputInfo.numSamples = inputCount;
            impl->inputCapture.write (inputInfo, impl->jamInputL.data(), impl->jamInputR.data());
            impl->jamInputUpTo += inputCount;
        }
    }

    bool pushedAny = false;

    for (;;)
    {
        const auto frameStart = impl->origin + impl->nextInputFrame * impl->fdev;
        const auto frameEnd = frameStart + impl->fdev;

        if (frameStart >= blockEnd)
            break;

        // A source that still plays has written this far once the block starts at `latest`.
        // At other rates than the engine's, the resampler reads a little past the frame's end.
        const auto readEnd = frameEnd + (passThroughInput ? 0 : impl->feedLookahead);
        bool ready = true;
        auto latest = readEnd;

        for (int i = 0; i < selection.count; ++i)
        {
            const auto id = selection.ids[(std::size_t) i];
            const auto required = readEnd + (impl->hub.isSourceLive (id) ? rt : 0);

            if (impl->hub.writtenUpTo (id) < required)
            {
                ready = false;
                latest = std::max (latest, required + impl->hub.getSourceDelay (id));
            }
        }

        if (! ready)
        {
            if (blockStart < latest + (std::int64_t) block.numSamples)
                break;

            impl->counters.sourceTimeouts.fetch_add (1, std::memory_order_relaxed);
        }

        if (passThroughInput)
        {
            if (impl->nextInputFrame < impl->fedInputFrame)
                break;

            readSources (frameStart, impl->fdev, impl->frameL.data(), impl->frameR.data());

            if (leveled)
                impl->leveller.process (impl->frameL.data(), impl->frameR.data(), impl->fdev);

            if (renderBeat)
                impl->addBeatForStreamRange (beatGuide, frameStart, impl->fdev,
                                             impl->frameL.data(), impl->frameR.data());

            if (renderGuide)
            {
                impl->addGuideForStreamRange (chordGuide, frameStart, impl->fdev,
                                              impl->frameL.data(), impl->frameR.data());
                guideRendered = true;
            }

            bool silent = true;

            for (int i = 0; i < impl->fdev && silent; ++i)
                silent = impl->frameL[(std::size_t) i] == 0.0f
                         && impl->frameR[(std::size_t) i] == 0.0f;

            for (int i = 0; i < impl->fdev; ++i)
            {
                impl->pushInterleaved[(std::size_t) (i * 2)] = impl->frameL[(std::size_t) i];
                impl->pushInterleaved[(std::size_t) (i * 2 + 1)] = impl->frameR[(std::size_t) i];
            }

            std::int64_t timeline = 0;
            std::uint32_t lap = 0;
            impl->mapFrame (frameStart, timeline, lap);

            FrameHeader header;
            header.streamFrame = impl->nextInputFrame;
            header.timelineSample = timeline;
            header.lap = lap;
            header.epoch = impl->audioEpoch;
            header.flags = (impl->nextInputFrame == 0 ? (std::uint32_t) kFlagReset : 0u)
                           | (silent ? (std::uint32_t) kFlagSilentInput : 0u);

            if (client->pushInput (voice, impl->pushInterleaved.data(), header))
            {
                impl->counters.framesIn.fetch_add (1, std::memory_order_relaxed);
                pushedAny = true;
            }
            else
                impl->counters.pushRefused.fetch_add (1, std::memory_order_relaxed);

            ++impl->nextInputFrame;
            impl->fedInputFrame = impl->nextInputFrame;
            impl->fedSamplesInFrame = 0;
            continue;
        }

        if (impl->fedInputFrame <= impl->nextInputFrame)
        {
            const auto offset = impl->fedSamplesInFrame;
            const auto remaining = impl->fdev - offset;
            const auto count = remaining + impl->feedLookahead;

            readSources (frameStart + offset, count, impl->feedL.data(), impl->feedR.data());

            if (leveled)
                impl->leveller.process (impl->feedL.data(), impl->feedR.data(), count);

            if (renderBeat)
                impl->addBeatForStreamRange (beatGuide, frameStart + offset, count,
                                             impl->feedL.data(), impl->feedR.data());

            if (renderGuide)
            {
                impl->addGuideForStreamRange (chordGuide, frameStart + offset, count,
                                              impl->feedL.data(), impl->feedR.data());
                guideRendered = true;
            }

            const auto produced = impl->inputResampler.process (impl->feedL.data(),
                                                               impl->feedR.data(), count,
                                                               impl->resampledL.data(),
                                                               impl->resampledR.data(),
                                                               (int) impl->resampledL.size());

            impl->appendCarry (impl->resampledL.data(), impl->resampledR.data(), produced);

            impl->fedInputFrame = impl->nextInputFrame + 1;
            impl->fedSamplesInFrame = impl->feedLookahead;
        }

        if (impl->carryCount() < (std::int64_t) kFrameSamples)
            break;

        impl->takeCarry (impl->frameL.data(), impl->frameR.data(), (int) kFrameSamples);

        bool silent = true;

        for (int i = 0; i < (int) kFrameSamples && silent; ++i)
            silent = impl->frameL[(std::size_t) i] == 0.0f
                     && impl->frameR[(std::size_t) i] == 0.0f;

        for (int i = 0; i < (int) kFrameSamples; ++i)
        {
            impl->pushInterleaved[(std::size_t) (i * 2)] = impl->frameL[(std::size_t) i];
            impl->pushInterleaved[(std::size_t) (i * 2 + 1)] = impl->frameR[(std::size_t) i];
        }

        std::int64_t timeline = 0;
        std::uint32_t lap = 0;
        impl->mapFrame (frameStart, timeline, lap);

        FrameHeader header;
        header.streamFrame = impl->nextInputFrame;
        header.timelineSample = timeline;
        header.lap = lap;
        header.epoch = impl->audioEpoch;
        header.flags = (impl->nextInputFrame == 0 ? (std::uint32_t) kFlagReset : 0u)
                       | (silent ? (std::uint32_t) kFlagSilentInput : 0u);

        if (client->pushInput (voice, impl->pushInterleaved.data(), header))
        {
            impl->counters.framesIn.fetch_add (1, std::memory_order_relaxed);
            pushedAny = true;
        }
        else
            impl->counters.pushRefused.fetch_add (1, std::memory_order_relaxed);

        ++impl->nextInputFrame;
        impl->fedInputFrame = std::max (impl->fedInputFrame, impl->nextInputFrame);
    }

    if (pushedAny)
        client->signalInput();

    int popped = 0;

    while (popped < (int) kRingFrames * 2)
    {
        FrameHeader header;

        if (! client->popOutput (voice, impl->popInterleaved.data(), header))
            break;

        ++popped;

        if (header.epoch != impl->audioEpoch)
        {
            impl->counters.staleDropped.fetch_add (1, std::memory_order_relaxed);
            continue;
        }

        const auto targetFrame = header.streamFrame + kOutputLeadFrames;
        const auto targetStart = impl->origin + targetFrame * impl->fdev + timingOffset;

        if (targetFrame < 0 || targetStart < impl->playedUpTo)
            continue;

        if (impl->outputResampler.isPassThrough())
        {
            for (int i = 0; i < (int) kFrameSamples; ++i)
            {
                impl->outputL[(std::size_t) i] = impl->popInterleaved[(std::size_t) (i * 2)];
                impl->outputR[(std::size_t) i] = impl->popInterleaved[(std::size_t) (i * 2 + 1)];
            }
        }
        else
        {
            for (int i = 0; i < (int) kFrameSamples; ++i)
            {
                impl->answerL[(std::size_t) i] = impl->popInterleaved[(std::size_t) (i * 2)];
                impl->answerR[(std::size_t) i] = impl->popInterleaved[(std::size_t) (i * 2 + 1)];
            }

            // Keep the output resampler's state across frames: every frame yields exactly fdev
            // device samples, with the filter warm-up discarded only once after a reset/seek.
            const int warmup = impl->outputWarmupRemaining;
            const int wanted = warmup + impl->fdev;
            const auto produced = impl->outputResampler.processExtended (
                impl->answerL.data(), impl->answerR.data(), (int) kFrameSamples, wanted,
                impl->resampledL.data(), impl->resampledR.data(), (int) impl->resampledL.size());

            if (produced >= wanted)
            {
                for (int i = 0; i < impl->fdev; ++i)
                {
                    impl->outputL[(std::size_t) i] = impl->resampledL[(std::size_t) (warmup + i)];
                    impl->outputR[(std::size_t) i] = impl->resampledR[(std::size_t) (warmup + i)];
                }

                impl->outputWarmupRemaining = 0;
            }
            else
            {
                std::fill (impl->outputL.begin(), impl->outputL.end(), 0.0f);
                std::fill (impl->outputR.begin(), impl->outputR.end(), 0.0f);
            }
        }

        impl->writeOutputFrame (targetFrame, impl->outputL.data(), impl->outputR.data());
        impl->counters.framesOut.fetch_add (1, std::memory_order_relaxed);
    }

    const bool stereo = numChannels > 1;
    int ownIndex = 0;

    for (;;)
    {
        ownIndex = impl->activeOwnParts.load (std::memory_order_seq_cst);
        impl->readerOwnParts.store (ownIndex, std::memory_order_seq_cst);

        if (impl->activeOwnParts.load (std::memory_order_seq_cst) == ownIndex)
            break;
    }

    // The change to a recorded part starts one crossfade early, so the part's first attack is whole.
    const auto& own = impl->ownParts[(std::size_t) ownIndex];
    const auto partLookahead = (std::int64_t) impl->crossfadeSamples;
    const bool partsCount = block.playing && own.count > 0
                            && stamp.timelineSample != KomitesListenHub::kNoTimeline
                            && ! impl->playsOverOwnParts.load (std::memory_order_acquire);
    int part = partsCount ? Impl::firstPartEndingAfter (own, stamp.timelineSample) : own.count;
    const bool partsInBlock = partsCount && part < own.count
                              && own.parts[(std::size_t) part].start
                                     < stamp.timelineSample + block.numSamples + partLookahead;
    const bool mixLive = impl->liveMix < 1.0 || partsInBlock;

    if (mixLive)
    {
        for (int i = 0; i < block.numSamples; ++i)
        {
            impl->dryL[(std::size_t) i] = channels[0][i];
            impl->dryR[(std::size_t) i] = stereo ? channels[1][i] : channels[0][i];
        }
    }

    std::int64_t position = blockStart;
    const auto outputOrigin = impl->origin + timingOffset;

    while (position < blockEnd)
    {
        const auto relative = position - outputOrigin;
        const auto frame = relative >= 0 ? relative / impl->fdev : -1;
        const auto frameStart = outputOrigin + frame * impl->fdev;
        const auto frameEnd = frameStart + impl->fdev;
        const auto segmentEnd = std::min (blockEnd, frameEnd);
        const auto offset = (int) (position - frameStart);

        bool present = frame >= kOutputLeadFrames && frame != impl->lastLateFrame
                       && impl->framePresent (frame);

        if (! present)
        {
            if (frame >= kOutputLeadFrames)
            {
                impl->gapActive = true;

                if (offset == 0 && frame != impl->lastLateFrame)
                {
                    impl->lastLateFrame = frame;
                    impl->counters.lateFrames.fetch_add (1, std::memory_order_relaxed);
                }
            }

            for (std::int64_t i = position; i < segmentEnd; ++i)
            {
                const auto index = (std::size_t) (i - blockStart);
                channels[0][index] = 0.0f;

                if (stereo)
                    channels[1][index] = 0.0f;
            }

            position = segmentEnd;
            continue;
        }

        if (impl->gapActive)
        {
            impl->fadeInFrame = frame;
            impl->gapActive = false;
        }

        const auto fadeRegionStart = frameEnd - impl->fadeSamples;
        const bool fadingIn = impl->fadeInFrame == frame;

        auto writeRange = [&] (std::int64_t from, std::int64_t to, bool fadeOut)
        {
            const auto slot = (std::uint32_t) frame & impl->slotMask;
            auto* source = impl->outputAudio.data();
            const auto base = (std::size_t) slot * (std::size_t) impl->fdev;

            for (std::int64_t i = from; i < to; ++i)
            {
                const auto local = (int) (i - frameStart);
                const auto sourceIndex = (base + (std::size_t) local) * 2u;
                double gain = 1.0;

                if (fadingIn)
                    gain = std::min (1.0, (double) local / (double) impl->fadeSamples);

                if (fadeOut)
                    gain *= std::clamp ((double) (frameEnd - i) / (double) impl->fadeSamples,
                                        0.0, 1.0);

                const auto index = (std::size_t) (i - blockStart);
                channels[0][index] = (float) ((double) source[sourceIndex] * gain);

                if (stereo)
                    channels[1][index] = (float) ((double) source[sourceIndex + 1u] * gain);
            }
        };

        if (offset < (int) (frameEnd - fadeRegionStart))
        {
            writeRange (position, std::min (segmentEnd, fadeRegionStart), false);
            position = std::min (segmentEnd, fadeRegionStart);
        }

        if (position < segmentEnd)
        {
            const bool nextPresent = impl->framePresent (frame + 1)
                                     && frame + 1 != impl->lastLateFrame;
            writeRange (position, segmentEnd, ! nextPresent);
            position = segmentEnd;
        }
    }

    if (impl->holdsPeaks.load (std::memory_order_acquire))
        impl->holdPeaks (channels, stereo, block.numSamples, blockStart, outputOrigin);

    if (impl->seekFadeRemaining > 0 && impl->seekFadeCount > 0)
    {
        for (int i = 0; i < block.numSamples && impl->seekFadeRemaining > 0; ++i)
        {
            const auto progress = impl->seekFadeCount - impl->seekFadeRemaining;
            const auto gain = (float) ((double) impl->seekFadeRemaining
                                       / (double) impl->seekFadeCount);

            channels[0][i] += impl->seekFadeL[(std::size_t) progress] * gain;

            if (stereo)
                channels[1][i] += impl->seekFadeR[(std::size_t) progress] * gain;

            --impl->seekFadeRemaining;
        }
    }

    impl->lastWetCount = std::min (block.numSamples, impl->maxBlock);

    impl->applySectionTrim (channels[0], stereo ? channels[1] : nullptr, stereo,
                            block.numSamples, blockStart, sectionTrim);

    for (int i = 0; i < impl->lastWetCount; ++i)
    {
        impl->lastWetL[(std::size_t) i] = channels[0][i];
        impl->lastWetR[(std::size_t) i] = stereo ? channels[1][i] : channels[0][i];
    }

    KomitesCaptureRing::BlockInfo captureInfo;
    captureInfo.stream = blockStart;
    captureInfo.timelineSample = stamp.timelineSample;
    captureInfo.lap = stamp.lap;
    captureInfo.epoch = impl->audioEpoch;
    captureInfo.numSamples = block.numSamples;
    captureInfo.covered = partsInBlock
                          && own.parts[(std::size_t) part].start <= stamp.timelineSample
                          && own.parts[(std::size_t) part].end >= stamp.timelineSample + block.numSamples;
    impl->ownPartHeard.store (captureInfo.covered, std::memory_order_release);
    impl->capture.write (captureInfo, channels[0], stereo ? channels[1] : channels[0]);

    impl->applyDucking (channels[0], stereo ? channels[1] : nullptr, stereo, block.numSamples,
                        selection, blockStart);

    // Last, so a recorded part is heard as it was recorded: no second trim, no ducking, the same
    // as in a bounce. The capture above always holds the player alone.
    if (mixLive)
    {
        const auto step = 1.0 / (double) std::max (1, impl->crossfadeSamples);
        double mix = impl->liveMix;

        for (int i = 0; i < block.numSamples; ++i)
        {
            bool inPart = false;

            if (partsInBlock)
            {
                const auto timeline = stamp.timelineSample + i;

                while (part < own.count && own.parts[(std::size_t) part].end <= timeline)
                    ++part;

                inPart = part < own.count
                         && own.parts[(std::size_t) part].start <= timeline + partLookahead;
            }

            mix = inPart ? std::max (0.0, mix - step) : std::min (1.0, mix + step);
            channels[0][i] = (float) ((double) impl->dryL[(std::size_t) i] * (1.0 - mix)
                                      + (double) channels[0][i] * mix);

            if (stereo)
                channels[1][i] = (float) ((double) impl->dryR[(std::size_t) i] * (1.0 - mix)
                                          + (double) channels[1][i] * mix);
        }

        impl->liveMix = mix;
    }

    impl->playedUpTo = std::max (impl->playedUpTo, blockEnd);
    impl->hasPlayed = true;
    impl->writeClock (impl->makeClock (stamp, clockPlaying));
    impl->renderedGuideLastBlock.store (guideRendered, std::memory_order_release);
    impl->readerGuide.store (-1, std::memory_order_seq_cst);
    impl->readerBeatGuide.store (-1, std::memory_order_seq_cst);
    impl->readerTrim.store (-1, std::memory_order_seq_cst);
    impl->readerOwnParts.store (-1, std::memory_order_seq_cst);
    impl->readerSelection.store (-1, std::memory_order_seq_cst);
}

} // namespace kantus::komites
