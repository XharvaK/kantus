#include "dsp/MasterLimiterProcessor.h"

#include "engine/Profiling.h"
#include "tests/RtAllocationProbe.h"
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

} // namespace

const char* MasterLimiterPlugin::xmlTypeName = "kantusMasterLimiter";

MasterLimiterPlugin::MasterLimiterPlugin(te::PluginCreationInfo info)
    : te::Plugin(info),
      undoManager(getUndoManager())
{
    loadFromValueTree(state);
    if (info.isNewPlugin && canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);
}

MasterLimiterPlugin::~MasterLimiterPlugin()
{
    notifyListenersOfDeletion();
}

void MasterLimiterPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0)
                          ? info.sampleRate
                          : 48000.0;
    resizeForSampleRate();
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
    requiredGainHistory.assign(static_cast<std::size_t>(maxSamples), 1.0f);
    monotonicValues.assign(static_cast<std::size_t>(maxSamples), 0.0f);
    monotonicIndices.assign(static_cast<std::size_t>(maxSamples), 0);
    monotonicCapacity = maxSamples;
    monotonicHead = 0;
    monotonicTail = 0;
    delayWritePos = 0;
    requiredGainWritePos = 0;
}

void MasterLimiterPlugin::clearAudioState() noexcept
{
    std::fill(delayLeft.begin(), delayLeft.end(), 0.0f);
    std::fill(delayRight.begin(), delayRight.end(), 0.0f);
    std::fill(requiredGainHistory.begin(), requiredGainHistory.end(), 1.0f);
    delayWritePos = 0;
    requiredGainWritePos = 0;
    previousLeft = 0.0f;
    previousRight = 0.0f;
    currentGain = 1.0f;
    gainReductionDb.store(0.0f, std::memory_order_relaxed);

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

    if (!isEnabled()) {
        gainReductionDb.store(0.0f, std::memory_order_relaxed);
        return;
    }

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    const int delaySize = static_cast<int>(delayLeft.size());
    if (delaySize <= 4 || monotonicCapacity != delaySize || monotonicValues.empty())
        return;

    const int lookaheadSamples = juce::jlimit(
        1, delaySize - 4,
        static_cast<int>(std::lround(sanitizeFloat(lookaheadMs.load(std::memory_order_relaxed),
                                                   2.0f, 1.0f, 5.0f)
                                     * 0.001 * audioSampleRate)));

    const float ceilingLin = juce::Decibels::decibelsToGain(
        sanitizeFloat(ceilingDb.load(std::memory_order_relaxed), -1.0f, -24.0f, 0.0f));
    const float safeCeiling = ceilingLin * 0.995f;
    const float releaseTimeMs = sanitizeFloat(releaseMs.load(std::memory_order_relaxed), 80.0f, 10.0f, 1000.0f);
    const float coeffSamples = std::max(1.0f, static_cast<float>(releaseTimeMs * 0.001 * audioSampleRate));
    releaseCoeff = std::exp(-1.0f / coeffSamples);

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    float blockMinGain = 1.0f;

    for (int i = 0; i < numSamples; ++i) {
        const float inLeft = std::isfinite(left[i]) ? left[i] : 0.0f;
        const float inRight = (right != nullptr && std::isfinite(right[i])) ? right[i] : 0.0f;

        // 4x inter-sample estimate: sample points plus quarter steps between the
        // previous and current frame. Conservative enough for a safety limiter.
        float truePeak = std::max(std::abs(inLeft), std::abs(inRight));
        for (int step = 1; step <= 3; ++step) {
            const float t = static_cast<float>(step) * 0.25f;
            const float midLeft = previousLeft + (inLeft - previousLeft) * t;
            const float midRight = previousRight + (inRight - previousRight) * t;
            truePeak = std::max(truePeak, std::abs(midLeft));
            truePeak = std::max(truePeak, std::abs(midRight));
        }

        const float requiredGain = (truePeak > safeCeiling && truePeak > 1.0e-7f)
                                       ? safeCeiling / truePeak
                                       : 1.0f;

        requiredGainHistory[static_cast<std::size_t>(requiredGainWritePos)] = requiredGain;

        delayLeft[static_cast<std::size_t>(delayWritePos)] = inLeft;
        delayRight[static_cast<std::size_t>(delayWritePos)] = inRight;

        // The delayed output sample can see every required gain in the lookahead
        // window, so the reduction is already in place before the peak arrives.
        // A monotonic deque keeps the window minimum: values above the new gain
        // can never be the minimum while a newer, smaller gain is in the window.
        while (monotonicHead != monotonicTail) {
            const int back = (monotonicTail + monotonicCapacity - 1) % monotonicCapacity;
            if (monotonicValues[static_cast<std::size_t>(back)] < requiredGain)
                break;
            monotonicTail = back;
        }

        monotonicIndices[static_cast<std::size_t>(monotonicTail)] = processedSamples;
        monotonicValues[static_cast<std::size_t>(monotonicTail)] = requiredGain;
        monotonicTail = (monotonicTail + 1) % monotonicCapacity;

        const std::int64_t windowStart = processedSamples - lookaheadSamples;
        while (monotonicHead != monotonicTail
               && monotonicIndices[static_cast<std::size_t>(monotonicHead)] < windowStart)
            monotonicHead = (monotonicHead + 1) % monotonicCapacity;

        const float targetGain = monotonicHead != monotonicTail
                                     ? monotonicValues[static_cast<std::size_t>(monotonicHead)]
                                     : 1.0f;

        if (targetGain < currentGain)
            currentGain = targetGain;
        else
            currentGain = targetGain + releaseCoeff * (currentGain - targetGain);

        if (!std::isfinite(currentGain))
            currentGain = 1.0f;

        int readPos = delayWritePos - lookaheadSamples;
        if (readPos < 0)
            readPos += delaySize;

        float outLeft = delayLeft[static_cast<std::size_t>(readPos)] * currentGain;
        float outRight = delayRight[static_cast<std::size_t>(readPos)] * currentGain;

        outLeft = std::clamp(outLeft, -safeCeiling, safeCeiling);
        outRight = std::clamp(outRight, -safeCeiling, safeCeiling);

        if (currentGain > 1.0e-4f && currentGain < blockMinGain)
            blockMinGain = currentGain;

        left[i] = (std::isfinite(outLeft) && outLeft != 0.0f) ? outLeft : 0.0f;
        if (right != nullptr)
            right[i] = (std::isfinite(outRight) && outRight != 0.0f) ? outRight : 0.0f;

        previousLeft = inLeft;
        previousRight = inRight;

        delayWritePos = (delayWritePos + 1) % delaySize;
        requiredGainWritePos = (requiredGainWritePos + 1) % delaySize;
        ++processedSamples;
    }

    // The meter only reads the block's largest reduction; one log10 per block
    // gives the same dB as the largest per-sample value.
    float blockMaxGrDb = 0.0f;
    if (blockMinGain < 1.0f) {
        tests::countLog10Call();
        const float grDb = -20.0f * std::log10(blockMinGain);
        if (std::isfinite(grDb) && grDb > 0.0f)
            blockMaxGrDb = grDb;
    }

    gainReductionDb.store(std::clamp(blockMaxGrDb, 0.0f, 60.0f), std::memory_order_relaxed);
}

float MasterLimiterPlugin::estimateTruePeak4x(const float* left, const float* right, int numSamples)
{
    float peak = 0.0f;
    for (int i = 1; i < numSamples; ++i) {
        const float xm1 = left[i - 1];
        const float x0 = left[i];
        for (int step = 1; step <= 3; ++step) {
            const float t = static_cast<float>(step) * 0.25f;
            const float mid = xm1 + (x0 - xm1) * t;
            peak = std::max(peak, std::abs(mid));
        }

        if (right != nullptr) {
            const float ym1 = right[i - 1];
            const float y0 = right[i];
            for (int step = 1; step <= 3; ++step) {
                const float t = static_cast<float>(step) * 0.25f;
                const float mid = ym1 + (y0 - ym1) * t;
                peak = std::max(peak, std::abs(mid));
            }
        }
    }

    if (numSamples > 0) {
        peak = std::max(peak, std::abs(left[0]));
        if (right != nullptr)
            peak = std::max(peak, std::abs(right[0]));
    }

    return peak;
}

double MasterLimiterPlugin::getLatencySeconds()
{
    if (audioSampleRate <= 0.0)
        return 0.0;

    const auto samples = std::max<std::int64_t>(
        1, std::llround(sanitizeFloat(lookaheadMs.load(std::memory_order_relaxed), 2.0f, 1.0f, 5.0f)
                        * 0.001 * audioSampleRate));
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
    }

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

void MasterLimiterPlugin::writeAllToValueTree(juce::UndoManager* um)
{
    state.setProperty(kCeilingDbId, ceilingDb.load(std::memory_order_relaxed), um);
    state.setProperty(kLookaheadMsId, lookaheadMs.load(std::memory_order_relaxed), um);
    state.setProperty(kReleaseMsId, releaseMs.load(std::memory_order_relaxed), um);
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
}

} // namespace kantus
