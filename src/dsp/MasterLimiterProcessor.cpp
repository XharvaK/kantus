#include "dsp/MasterLimiterProcessor.h"

#include "dsp/LinkedParameter.h"

#include "engine/Profiling.h"
#include "dsp/DspOpCounters.h"
#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kCeilingDbId("ceilingDb");
const juce::Identifier kLookaheadMsId("lookaheadMs");
const juce::Identifier kReleaseMsId("releaseMs");

bool canMutateValueTreeSafely() noexcept
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    return mm == nullptr || mm->isThisTheMessageThread();
}

float sanitizeFloat(float value, float fallback, float lo, float hi) noexcept
{
    return std::clamp(std::isfinite(value) ? value : fallback, lo, hi);
}

/** One step of a fade toward its target, at most `step` per sample. */
double fadeToward(double value, double target, double step) noexcept
{
    if (value < target)
        return std::min(target, value + step);
    return std::max(target, value - step);
}

double besselI0(double x) noexcept
{
    // Power series: I0(x) = sum_k ((x/2)^k / k!)^2.
    double sum = 1.0;
    double term = 1.0;
    for (int k = 1; k < 200; ++k) {
        const double half = 0.5 * x / static_cast<double>(k);
        term *= half * half;
        sum += term;
        if (term < 1.0e-18 * sum)
            break;
    }
    return sum;
}

/** Windowed-sinc 4x interpolator for the true-peak detector. Three phases, at 1/4, 1/2 and 3/4
    of a base-rate sample, each with kTaps taps (48 in all, Kaiser beta = 8). Tap q reads the
    sample q - 5 relative to the segment start; each phase is normalised to unity DC gain. */
std::array<std::array<float, MasterLimiterPlugin::kInterpTaps>, 3> makeTruePeakKernel()
{
    constexpr double kBeta = 8.0;
    constexpr double kHalfWidth = 6.0;
    constexpr double kPi = 3.14159265358979323846;

    std::array<std::array<float, MasterLimiterPlugin::kInterpTaps>, 3> kernel {};
    const double i0Beta = besselI0(kBeta);

    for (int phase = 0; phase < 3; ++phase) {
        const double t = 0.25 * static_cast<double>(phase + 1);
        std::array<double, MasterLimiterPlugin::kInterpTaps> taps {};
        double sum = 0.0;

        for (int q = 0; q < MasterLimiterPlugin::kInterpTaps; ++q) {
            const double d = static_cast<double>(q - 5) - t;
            const double ratio = d / kHalfWidth;
            const double window = besselI0(kBeta * std::sqrt(std::max(0.0, 1.0 - ratio * ratio))) / i0Beta;
            const double sinc = std::abs(d) < 1.0e-12 ? 1.0 : std::sin(kPi * d) / (kPi * d);
            taps[static_cast<size_t>(q)] = sinc * window;
            sum += taps[static_cast<size_t>(q)];
        }

        for (int q = 0; q < MasterLimiterPlugin::kInterpTaps; ++q)
            kernel[static_cast<size_t>(phase)][static_cast<size_t>(q)] =
                static_cast<float>(taps[static_cast<size_t>(q)] / sum);
    }

    return kernel;
}

/** The kernel is built once and shared by the limiter instances and the static estimator. */
const std::array<std::array<float, MasterLimiterPlugin::kInterpTaps>, 3>& sharedTruePeakKernel()
{
    static const auto kernel = makeTruePeakKernel();
    return kernel;
}

} // namespace

const char* MasterLimiterPlugin::xmlTypeName = "kantusMasterLimiter";

MasterLimiterPlugin::MasterLimiterPlugin(te::PluginCreationInfo info)
    : te::Plugin(info),
      undoManager(getUndoManager())
{
    loadFromValueTree(state);
    if (info.isNewPlugin && canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    // Lookahead stays a plain setting: moving it while the song plays would resize the detector.
    addAutomatableParameter(makeLinkedParameter(*this, kCeilingDbId.toString(), "Ceiling", { -24.0f, 0.0f, 0.0f }, -1.0f,
                                                parameter_text::decibels, ceilingDb, [this](float value) { setCeilingDb(value); }));
    addAutomatableParameter(makeLinkedParameter(*this, kReleaseMsId.toString(), "Release", makeEvenRange(10.0f, 1000.0f), 80.0f,
                                                parameter_text::milliseconds, releaseMs, [this](float value) { setReleaseMs(value); }));
}

MasterLimiterPlugin::~MasterLimiterPlugin()
{
    disconnectLinkedParameters(*this);
    notifyListenersOfDeletion();
}

void MasterLimiterPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0)
                          ? info.sampleRate
                          : 48000.0;
    resizeForSampleRate();
    interpolatorTaps = sharedTruePeakKernel();
    float maxL1 = 0.0f;
    for (int phase = 0; phase < 3; ++phase) {
        double sum = 0.0;
        for (int q = 0; q < kInterpTaps; ++q)
            sum += std::abs(static_cast<double>(interpolatorTaps[static_cast<std::size_t>(phase)][static_cast<std::size_t>(q)]));
        maxL1 = std::max(maxL1, static_cast<float>(sum));
    }
    truePeakKernelL1 = maxL1 * 1.0001f;
    clearAudioState();
}

void MasterLimiterPlugin::deinitialise()
{
    clearAudioState();
}

void MasterLimiterPlugin::resizeForSampleRate()
{
    // The buffers cover the 5 ms maximum lookahead once. Changing lookahead afterwards only
    // moves the read and history windows inside them; nothing is allocated on the audio thread.
    const int maxSamples = static_cast<int>(std::ceil(0.005 * audioSampleRate)) + 4;
    delayLeft.assign(static_cast<std::size_t>(maxSamples), 0.0f);
    delayRight.assign(static_cast<std::size_t>(maxSamples), 0.0f);
    outputLeft.assign(static_cast<std::size_t>(maxSamples), 0.0f);
    outputRight.assign(static_cast<std::size_t>(maxSamples), 0.0f);
    outputWritePos = 0;
    monotonicValues.assign(static_cast<std::size_t>(maxSamples), 0.0f);
    monotonicIndices.assign(static_cast<std::size_t>(maxSamples), 0);
    monotonicCapacity = maxSamples;
    monotonicHead = 0;
    monotonicTail = 0;
    averageValues.assign(static_cast<std::size_t>(maxSamples), 1.0f);
    delayWritePos = 0;
}

void MasterLimiterPlugin::clearAudioState() noexcept
{
    std::fill(delayLeft.begin(), delayLeft.end(), 0.0f);
    std::fill(delayRight.begin(), delayRight.end(), 0.0f);
    std::fill(outputLeft.begin(), outputLeft.end(), 0.0f);
    std::fill(outputRight.begin(), outputRight.end(), 0.0f);
    delayWritePos = 0;
    outputWritePos = 0;
    currentGain = 1.0f;
    bypassFade = isEnabled() ? 1.0 : 0.0;
    gainReductionDb.store(0.0f, std::memory_order_relaxed);

    // Before the first sample the averaging ring holds unity minima, and the sum is rebuilt from
    // it on the next block (appliedLookahead is reset below).
    std::fill(averageValues.begin(), averageValues.end(), 1.0f);
    averageSum = 0.0;
    appliedLookahead = -1;

    // Before the first written sample the old scan saw the ring's initial gain
    // of 1.0 for the whole lookahead window. One sentinel at index -1 stands in
    // for those entries until they have all been overwritten.
    monotonicHead = 0;
    monotonicTail = 0;
    processedSamples = 0;
    if (monotonicCapacity > 1) {
        monotonicIndices[0] = -1;
        monotonicValues[0] = 1.0f;
        monotonicTail = 1;
    }
}

void MasterLimiterPlugin::reset()
{
    clearAudioState();
}

void MasterLimiterPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Master Limiter applyToBuffer");
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    const int delaySize = static_cast<int>(delayLeft.size());
    if (delaySize <= 4 || monotonicCapacity != delaySize || monotonicValues.empty()
        || averageValues.size() != static_cast<std::size_t>(delaySize)
        || outputLeft.size() != static_cast<std::size_t>(delaySize)
        || outputRight.size() != static_cast<std::size_t>(delaySize))
        return;

    // Bypass keeps the delay, detector and gain running, and only crossfades the output to the
    // delayed dry signal over 10 ms. The reported latency is the same whether the limiter is on.
    const bool limiterOn = isEnabled();
    const double fadeTarget = limiterOn ? 1.0 : 0.0;
    const double fadeStep = 1.0 / (0.010 * audioSampleRate);

    // The total delay is always the maximum lookahead; the Lookahead setting only sets the
    // detector window (lookaheadSamples). What is left of the fixed delay after the limiter's
    // own lookahead is added below, so the reported latency never changes.
    const int fixedDelaySamples = juce::jlimit(
        1, delaySize - 4,
        static_cast<int>(std::lround(0.005 * audioSampleRate)));
    const int lookaheadSamples = juce::jlimit(
        2 * kDetectDelay, delaySize - 4,
        static_cast<int>(std::lround(sanitizeFloat(lookaheadMs.load(std::memory_order_relaxed),
                                                   2.0f, 1.0f, kMaxLookaheadMs)
                                     * 0.001 * audioSampleRate)));
    const int extraDelaySamples = fixedDelaySamples - lookaheadSamples;

    // The average covers the minima of the last lookahead - kDetectDelay + 1 samples. When the
    // lookahead changes, its sum is rebuilt from the ring (once per change, not per sample).
    if (lookaheadSamples != appliedLookahead) {
        appliedLookahead = lookaheadSamples;
        averageLength = lookaheadSamples - kDetectDelay + 1;
        averageSum = 0.0;
        for (int k = 1; k <= averageLength; ++k) {
            int idx = delayWritePos - k;
            if (idx < 0)
                idx += delaySize;
            averageSum += static_cast<double>(averageValues[static_cast<std::size_t>(idx)]);
        }
    }

    const float ceilingLin = juce::Decibels::decibelsToGain(
        sanitizeFloat(ceilingDb.load(std::memory_order_relaxed), -1.0f, -24.0f, 0.0f));
    const float safeCeiling = ceilingLin * 0.995f;
    const float releaseTimeMs = sanitizeFloat(releaseMs.load(std::memory_order_relaxed), 80.0f, 10.0f, 1000.0f);
    const float coeffSamples = std::max(1.0f, static_cast<float>(releaseTimeMs * 0.001 * audioSampleRate));
    releaseCoeff = std::exp(-1.0f / coeffSamples);

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    // Fast block-level bound: if the previous 11 ring samples plus this whole block cannot reach
    // safeCeiling even after worst-case 4x sinc gain (L1 norm), requiredGain is guaranteed 1.0f.
    float boundPeak = 0.0f;
    const int ringHistory = static_cast<int>(std::min<std::int64_t>(processedSamples, kInterpTaps - 1));
    for (int k = 1; k <= ringHistory; ++k) {
        int slot = delayWritePos - k;
        if (slot < 0)
            slot += delaySize;
        boundPeak = std::max(boundPeak, std::max(std::abs(delayLeft[static_cast<std::size_t>(slot)]),
                                                 std::abs(delayRight[static_cast<std::size_t>(slot)])));
    }
    for (int i = 0; i < numSamples; ++i) {
        const float l = std::isfinite(left[i]) ? std::abs(left[i]) : 0.0f;
        const float r = (right != nullptr && std::isfinite(right[i])) ? std::abs(right[i]) : 0.0f;
        boundPeak = std::max(boundPeak, std::max(l, r));
    }
    const bool blockUnderCeiling = (boundPeak * truePeakKernelL1) <= safeCeiling;

    float blockMinGain = 1.0f;

    for (int i = 0; i < numSamples; ++i) {
        const float inLeft = std::isfinite(left[i]) ? left[i] : 0.0f;
        const float inRight = (right != nullptr && std::isfinite(right[i])) ? right[i] : 0.0f;

        const int writePos = delayWritePos;
        delayLeft[static_cast<std::size_t>(writePos)] = inLeft;
        delayRight[static_cast<std::size_t>(writePos)] = inRight;

        // Detector: once x[n] is in the ring, the segment between x[n-6] and x[n-5] has every
        // sample its 4x kernel reads. Its required gain is reported for index n - kDetectDelay.
        if (processedSamples >= kDetectDelay) {
            float requiredGain = 1.0f;
            if (!blockUnderCeiling) {
                const float truePeak = segmentPeak(writePos, safeCeiling);
                if (truePeak > safeCeiling && truePeak > 1.0e-7f)
                    requiredGain = safeCeiling / truePeak;
            }

            // Monotonic deque: values at or above the new gain can never be the window minimum
            // while the newer, smaller gain is in the window.
            while (monotonicHead != monotonicTail) {
                tests::countMinScanStep();
                const int back = (monotonicTail == 0 ? monotonicCapacity : monotonicTail) - 1;
                if (monotonicValues[static_cast<std::size_t>(back)] < requiredGain)
                    break;
                monotonicTail = back;
            }

            monotonicIndices[static_cast<std::size_t>(monotonicTail)] = processedSamples - kDetectDelay;
            monotonicValues[static_cast<std::size_t>(monotonicTail)] = requiredGain;
            if (++monotonicTail == monotonicCapacity)
                monotonicTail = 0;
        }

        // Window minimum over the detection indices [n - lookahead, n - kDetectDelay].
        const std::int64_t windowStart = processedSamples - lookaheadSamples;
        while (monotonicHead != monotonicTail
               && monotonicIndices[static_cast<std::size_t>(monotonicHead)] < windowStart) {
            tests::countMinScanStep();
            if (++monotonicHead == monotonicCapacity)
                monotonicHead = 0;
        }

        const float minGain = monotonicHead != monotonicTail
                                  ? monotonicValues[static_cast<std::size_t>(monotonicHead)]
                                  : 1.0f;

        // Moving average of the window minimum over averageLength samples: add this sample's
        // minimum and drop the one averageLength samples back (that slot is not yet overwritten).
        int dropPos = writePos - averageLength;
        if (dropPos < 0)
            dropPos += delaySize;
        averageSum += static_cast<double>(minGain)
                      - static_cast<double>(averageValues[static_cast<std::size_t>(dropPos)]);
        averageValues[static_cast<std::size_t>(writePos)] = minGain;

        const float targetGain = static_cast<float>(
            std::clamp(averageSum / static_cast<double>(averageLength), 0.0, 1.0));

        // Instant attack to the average; the one-pole release acts only while the gain rises.
        if (targetGain < currentGain)
            currentGain = targetGain;
        else
            currentGain = targetGain + releaseCoeff * (currentGain - targetGain);

        if (!std::isfinite(currentGain))
            currentGain = 1.0f;

        // Output sample x[n - lookahead] leaves the delay with the gain the average has reached.
        int readPos = writePos - lookaheadSamples;
        if (readPos < 0)
            readPos += delaySize;

        const float dryLeft = delayLeft[static_cast<std::size_t>(readPos)];
        const float dryRight = delayRight[static_cast<std::size_t>(readPos)];

        const float wetLeft = std::clamp(dryLeft * currentGain, -safeCeiling, safeCeiling);
        const float wetRight = std::clamp(dryRight * currentGain, -safeCeiling, safeCeiling);

        // Bypass crossfade: the output moves between the limited signal and the delayed dry
        // signal over 10 ms. Latency is the same in both states.
        const float wetMix = static_cast<float>(bypassFade);
        const float dryMix = 1.0f - wetMix;
        const float outLeft = wetMix * wetLeft + dryMix * dryLeft;
        const float outRight = wetMix * wetRight + dryMix * dryRight;

        // Any finite reduction counts: the old lower bound hid everything past 80 dB
        // from the meter (plan 22 item 2H-B10).
        if (currentGain > 0.0f && currentGain < blockMinGain)
            blockMinGain = currentGain;

        // Complete the fixed maximum-lookahead delay: this is what keeps the stream aligned
        // to getLatencySeconds() whatever the Lookahead setting is.
        outputLeft[static_cast<std::size_t>(outputWritePos)] = outLeft;
        outputRight[static_cast<std::size_t>(outputWritePos)] = outRight;
        int outReadPos = outputWritePos - extraDelaySamples;
        if (outReadPos < 0)
            outReadPos += delaySize;
        const float finalLeft = outputLeft[static_cast<std::size_t>(outReadPos)];
        const float finalRight = outputRight[static_cast<std::size_t>(outReadPos)];

        left[i] = (std::isfinite(finalLeft) && finalLeft != 0.0f) ? finalLeft : 0.0f;
        if (right != nullptr)
            right[i] = (std::isfinite(finalRight) && finalRight != 0.0f) ? finalRight : 0.0f;

        bypassFade = fadeToward(bypassFade, fadeTarget, fadeStep);

        // D-21: wrap by compare, not a divide per sample.
        outputWritePos = outputWritePos + 1 == delaySize ? 0 : outputWritePos + 1;
        delayWritePos = writePos + 1 == delaySize ? 0 : writePos + 1;
        ++processedSamples;
    }

    // The meter only reads the block's largest reduction; one log10 per block
    // gives the same dB as the largest per-sample value. Bypass applies no reduction.
    float blockMaxGrDb = 0.0f;
    if (limiterOn && blockMinGain < 1.0f) {
        tests::countLog10Call();
        const float grDb = -20.0f * std::log10(blockMinGain);
        if (std::isfinite(grDb) && grDb > 0.0f)
            blockMaxGrDb = grDb;
    }

    gainReductionDb.store(std::clamp(blockMaxGrDb, 0.0f, 100.0f), std::memory_order_relaxed);
}

float MasterLimiterPlugin::segmentPeak(int writePos, float safeCeiling) const noexcept
{
    // The 12 newest samples, oldest first. Taps 5 and 6 are x[n-6] and x[n-5], the segment that
    // is reported for index n - kDetectDelay; the sinc tails reach five samples on either side.
    const int size = static_cast<int>(delayLeft.size());
    std::array<float, kInterpTaps> left {};
    std::array<float, kInterpTaps> right {};
    const int first = writePos - (kInterpTaps - 1);
    float absMax = 0.0f;
    for (int q = 0; q < kInterpTaps; ++q) {
        int slot = first + q;
        if (slot < 0)
            slot += size;
        const float l = delayLeft[static_cast<std::size_t>(slot)];
        const float r = delayRight[static_cast<std::size_t>(slot)];
        left[static_cast<std::size_t>(q)] = l;
        right[static_cast<std::size_t>(q)] = r;
        absMax = std::max(absMax, std::max(std::abs(l), std::abs(r)));
    }

    if (absMax * truePeakKernelL1 <= safeCeiling)
        return absMax;

    float peak = std::max(std::max(std::abs(left[5]), std::abs(right[5])),
                          std::max(std::abs(left[6]), std::abs(right[6])));
    for (int phase = 0; phase < 3; ++phase) {
        float accLeft = 0.0f;
        float accRight = 0.0f;
        for (int q = 0; q < kInterpTaps; ++q) {
            const float tap = interpolatorTaps[static_cast<std::size_t>(phase)][static_cast<std::size_t>(q)];
            accLeft += tap * left[static_cast<std::size_t>(q)];
            accRight += tap * right[static_cast<std::size_t>(q)];
        }
        peak = std::max(peak, std::max(std::abs(accLeft), std::abs(accRight)));
    }
    return peak;
}

float MasterLimiterPlugin::estimateTruePeak4x(const float* left, const float* right, int numSamples)
{
    if (left == nullptr || numSamples <= 0)
        return 0.0f;

    const auto& kernel = sharedTruePeakKernel();

    // A block rendered on its own has no samples before or after it. Replicating the nearest
    // edge sample (instead of reading silence) keeps a block boundary that lands on a peak from
    // adding a false step to the interpolated estimate.
    auto sampleAt = [numSamples](const float* channel, int index) noexcept -> float {
        if (channel == nullptr || numSamples <= 0)
            return 0.0f;
        return channel[std::clamp(index, 0, numSamples - 1)];
    };

    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        peak = std::max(peak, std::abs(sampleAt(left, i)));
        peak = std::max(peak, std::abs(sampleAt(right, i)));

        // Segment between samples i-1 and i, read with the same 12 taps the detector uses.
        for (int phase = 0; phase < 3; ++phase) {
            float accLeft = 0.0f;
            float accRight = 0.0f;
            for (int q = 0; q < kInterpTaps; ++q) {
                const float tap = kernel[static_cast<std::size_t>(phase)][static_cast<std::size_t>(q)];
                const int index = i - 6 + q;
                accLeft += tap * sampleAt(left, index);
                accRight += tap * sampleAt(right, index);
            }
            peak = std::max(peak, std::max(std::abs(accLeft), std::abs(accRight)));
        }
    }

    return peak;
}

double MasterLimiterPlugin::getLatencySeconds()
{
    if (audioSampleRate <= 0.0)
        return 0.0;

    // Always the maximum lookahead delay, independent of the Lookahead parameter: the delay
    // line keeps this latency in every setting so the reported latency never changes.
    const auto samples = std::max<std::int64_t>(
        1, std::llround(static_cast<double>(kMaxLookaheadMs) * 0.001 * audioSampleRate));
    return static_cast<double>(samples) / audioSampleRate;
}

MasterLimiterPlugin::Params MasterLimiterPlugin::getParams() const noexcept
{
    Params p;
    p.ceilingDb = ceilingDb.load(std::memory_order_relaxed);
    p.lookaheadMs = lookaheadMs.load(std::memory_order_relaxed);
    p.releaseMs = releaseMs.load(std::memory_order_relaxed);
    return p;
}

void MasterLimiterPlugin::setParams(const Params& params)
{
    ceilingDb.store(sanitizeFloat(params.ceilingDb, -1.0f, -24.0f, 0.0f), std::memory_order_relaxed);
    lookaheadMs.store(sanitizeFloat(params.lookaheadMs, 2.0f, 1.0f, 5.0f), std::memory_order_relaxed);
    releaseMs.store(sanitizeFloat(params.releaseMs, 80.0f, 10.0f, 1000.0f), std::memory_order_relaxed);

    if (canMutateValueTreeSafely())
        writeAllToValueTree(getUndoManager());
}

void MasterLimiterPlugin::setCeilingDb(float db)
{
    ceilingDb.store(sanitizeFloat(db, -1.0f, -24.0f, 0.0f), std::memory_order_relaxed);
    setPropertySafely(kCeilingDbId, ceilingDb.load(std::memory_order_relaxed), getUndoManager());
}

void MasterLimiterPlugin::setLookaheadMs(float ms)
{
    lookaheadMs.store(sanitizeFloat(ms, 2.0f, 1.0f, 5.0f), std::memory_order_relaxed);
    setPropertySafely(kLookaheadMsId, lookaheadMs.load(std::memory_order_relaxed), getUndoManager());
}

void MasterLimiterPlugin::setReleaseMs(float ms)
{
    releaseMs.store(sanitizeFloat(ms, 80.0f, 10.0f, 1000.0f), std::memory_order_relaxed);
    setPropertySafely(kReleaseMsId, releaseMs.load(std::memory_order_relaxed), getUndoManager());
}

void MasterLimiterPlugin::flushPluginStateToValueTree()
{
    if (canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    te::Plugin::flushPluginStateToValueTree();
}

void MasterLimiterPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    loadFromValueTree(v);
    if (canMutateValueTreeSafely())
        writeAllToValueTree(getUndoManager());
}

void MasterLimiterPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop)
{
    if (tree == state) {
        if (prop == kCeilingDbId)
            ceilingDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), -1.0f, -24.0f, 0.0f), std::memory_order_relaxed);
        else if (prop == kLookaheadMsId)
            lookaheadMs.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 2.0f, 1.0f, 5.0f), std::memory_order_relaxed);
        else if (prop == kReleaseMsId)
            releaseMs.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 80.0f, 10.0f, 1000.0f), std::memory_order_relaxed);

        followLinkedSettings(*this);
    }

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

void MasterLimiterPlugin::writeAllToValueTree(juce::UndoManager* um)
{
    state.setProperty(kCeilingDbId, ceilingDb.load(std::memory_order_relaxed), um);
    state.setProperty(kLookaheadMsId, lookaheadMs.load(std::memory_order_relaxed), um);
    state.setProperty(kReleaseMsId, releaseMs.load(std::memory_order_relaxed), um);
    followLinkedSettings(*this);
}

void MasterLimiterPlugin::loadFromValueTree(const juce::ValueTree& sourceTree)
{
    if (!sourceTree.isValid())
        return;

    if (sourceTree.hasProperty(kCeilingDbId))
        ceilingDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kCeilingDbId)), -1.0f, -24.0f, 0.0f), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kLookaheadMsId))
        lookaheadMs.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kLookaheadMsId)), 2.0f, 1.0f, 5.0f), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kReleaseMsId))
        releaseMs.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kReleaseMsId)), 80.0f, 10.0f, 1000.0f), std::memory_order_relaxed);
}

void MasterLimiterPlugin::setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um)
{
    if (!canMutateValueTreeSafely())
        return;

    state.setProperty(id, value, um);
    followLinkedSettings(*this);
}

} // namespace kantus
