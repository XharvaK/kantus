#include "dsp/ChannelDynamicsProcessor.h"

#include "engine/Profiling.h"
#include "tests/RtAllocationProbe.h"
#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr float kMinGateThreshDb = -80.0f;
constexpr float kMaxGateThreshDb = 0.0f;
constexpr float kMinCompThreshDb = -60.0f;
constexpr float kMaxCompThreshDb = 0.0f;
constexpr float kMinRatio = 1.0f;
constexpr float kMaxRatio = 20.0f;
constexpr float kMinAttackMs = 0.1f;
constexpr float kMaxAttackMs = 200.0f;
constexpr float kMinReleaseMs = 10.0f;
constexpr float kMaxReleaseMs = 1000.0f;
constexpr float kMinMakeupDb = -12.0f;
constexpr float kMaxMakeupDb = 24.0f;
constexpr float kMinCeilingDb = -12.0f;
constexpr float kMaxCeilingDb = 0.0f;

constexpr float kDbToNaturalLog = 0.1151292546497022842f; // ln(10) / 20
constexpr float kSoftKneeWidthDb = 6.0f;
constexpr float kHalfKneeDb = kSoftKneeWidthDb * 0.5f;
constexpr float kGateHysteresisDb = 3.0f;

const juce::Identifier kGateEnabledId("gateEnabled");
const juce::Identifier kGateThresholdDbId("gateThresholdDb");
const juce::Identifier kCompEnabledId("compEnabled");
const juce::Identifier kThresholdDbId("thresholdDb");
const juce::Identifier kRatioId("ratio");
const juce::Identifier kAttackMsId("attackMs");
const juce::Identifier kReleaseMsId("releaseMs");
const juce::Identifier kMakeupDbId("makeupDb");
const juce::Identifier kLimiterEnabledId("limiterEnabled");
const juce::Identifier kCeilingDbId("ceilingDb");

bool canMutateValueTreeSafely() noexcept
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    return mm == nullptr || mm->isThisTheMessageThread();
}

float sanitizeFloat(float v, float fallback, float lo, float hi) noexcept
{
    return std::clamp(std::isfinite(v) ? v : fallback, lo, hi);
}

inline float fastDbToGain(float db) noexcept
{
    return std::exp(db * kDbToNaturalLog);
}

inline float timeMsToCoeff(float ms, double sr) noexcept
{
    const double samples = std::max(1.0, (static_cast<double>(ms) * 0.001) * sr);
    return static_cast<float>(std::exp(-1.0 / samples));
}

} // namespace

const char* ChannelDynamicsPlugin::xmlTypeName = "kantusChannelDynamics";

ChannelDynamicsPlugin::ChannelDynamicsPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    loadFromValueTree(state);

    if (info.isNewPlugin && canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);
}

ChannelDynamicsPlugin::~ChannelDynamicsPlugin()
{
    notifyListenersOfDeletion();
}

void ChannelDynamicsPlugin::getChannelNames(juce::StringArray* ins, juce::StringArray* outs)
{
    te::Plugin::getChannelNames(ins, outs);

    // Channels 2 and 3 are the stereo key from the sidechain source. The engine fills them
    // when a sidechain source is wired; with no source the plugin is fed two channels only.
    if (ins != nullptr) {
        ins->add("Key Left");
        ins->add("Key Right");
    }
}

void ChannelDynamicsPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    reset();
}

void ChannelDynamicsPlugin::deinitialise()
{
    reset();
}

void ChannelDynamicsPlugin::reset()
{
    gateGain = 1.0f;
    gateIsOpen = false;
    gateHoldCounter = 0;
    compGrDb = 0.0f;
    compHoldGrDb = 0.0f;
    limiterEnv = 0.0f;
    gainReductionDb.store(0.0f, std::memory_order_relaxed);
}

void ChannelDynamicsPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Channel Dynamics applyToBuffer");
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

    const bool gateOn = gateEnabled.load(std::memory_order_relaxed);
    const float gateOpenThreshDb = gateThresholdDb.load(std::memory_order_relaxed);
    const float gateCloseThreshDb = gateOpenThreshDb - kGateHysteresisDb;

    const bool compOn = compEnabled.load(std::memory_order_relaxed);
    const float compThresh = thresholdDb.load(std::memory_order_relaxed);
    const float compRatio = std::max(1.0f, ratio.load(std::memory_order_relaxed));
    const float compSlope = 1.0f - (1.0f / compRatio);
    const float compAttackCoeff = timeMsToCoeff(attackMs.load(std::memory_order_relaxed), audioSampleRate);
    const float compReleaseCoeff = timeMsToCoeff(releaseMs.load(std::memory_order_relaxed), audioSampleRate);
    const float makeupLinear = fastDbToGain(makeupDb.load(std::memory_order_relaxed));

    const bool limOn = limiterEnabled.load(std::memory_order_relaxed);
    const float limCeilingLin = fastDbToGain(ceilingDb.load(std::memory_order_relaxed));
    const float limReleaseCoeff = timeMsToCoeff(50.0f, audioSampleRate);
    // The limiter attacks over the preset's attack time (at least 0.1 ms), not in one sample.
    const float limAttackCoeff = timeMsToCoeff(std::max(attackMs.load(std::memory_order_relaxed), kMinAttackMs),
                                               audioSampleRate);

    const bool legacyPath = legacyMeteringPathForTest.load(std::memory_order_relaxed);
    const float gateOpenLinear = fastDbToGain(gateOpenThreshDb);
    const float gateCloseLinear = fastDbToGain(gateCloseThreshDb);
    const float compKneeStartLinear = fastDbToGain(compThresh - kHalfKneeDb);

    const float gateAttackCoeff = timeMsToCoeff(1.5f, audioSampleRate);
    const float gateReleaseCoeff = timeMsToCoeff(80.0f, audioSampleRate);
    const int gateHoldSamples = std::max(1, static_cast<int>(0.040 * audioSampleRate));

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    // A sidechain source adds a stereo key in channels 2 and 3. With no source the buffer is
    // two channels wide and every detector below keeps its original program-signal path.
    const float* key0 = buffer.getNumChannels() >= 4 ? buffer.getReadPointer(2, startSample) : nullptr;
    const float* key1 = buffer.getNumChannels() >= 4 ? buffer.getReadPointer(3, startSample) : nullptr;

    // The meter needs the block's smallest total gain; one log10 per block gives the same dB
    // as a per-sample log of the loudest reduction (plan 22 item 2H-B10).
    float blockMinGain = 1.0f;

    for (int i = 0; i < numSamples; ++i) {
        float s0 = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
        float s1 = (ch1 != nullptr && std::isfinite(ch1[i])) ? ch1[i] : 0.0f;

        // 1. Noise Gate (hysteresis + hold + smooth attack/release)
        if (gateOn) {
            const float keyPeak = key0 != nullptr
                                      ? std::max(std::isfinite(key0[i]) ? std::abs(key0[i]) : 0.0f,
                                                 (key1 != nullptr && std::isfinite(key1[i]))
                                                     ? std::abs(key1[i])
                                                     : 0.0f)
                                      : 0.0f;
            const float peakIn = key0 != nullptr
                                     ? keyPeak
                                     : (ch1 != nullptr ? std::max(std::abs(s0), std::abs(s1))
                                                       : std::abs(s0));

            // P08: compare the linear peak against the precomputed linear
            // thresholds instead of taking a log10 for every sample. The legacy
            // branch keeps the exact pre-P08 expression for the tolerance test.
            bool belowClose = false;
            bool atOrAboveOpen = false;

            if (legacyPath) {
                tests::countLog10Call();
                const float inDb = (peakIn > 1e-7f) ? (20.0f * std::log10(peakIn)) : -140.0f;
                belowClose = inDb < gateCloseThreshDb;
                atOrAboveOpen = inDb >= gateOpenThreshDb;
            } else {
                belowClose = peakIn < gateCloseLinear;
                atOrAboveOpen = peakIn >= gateOpenLinear;
            }

            if (gateIsOpen) {
                if (belowClose) {
                    if (gateHoldCounter > 0) {
                        --gateHoldCounter;
                    } else {
                        gateIsOpen = false;
                    }
                } else {
                    gateHoldCounter = gateHoldSamples;
                }
            } else {
                if (atOrAboveOpen) {
                    gateIsOpen = true;
                    gateHoldCounter = gateHoldSamples;
                }
            }

            const float targetGate = gateIsOpen ? 1.0f : 0.0f;
            const float gCoeff = targetGate > gateGain ? gateAttackCoeff : gateReleaseCoeff;
            gateGain = targetGate + gCoeff * (gateGain - targetGate);
            if (gateGain < 1e-5f)
                gateGain = 0.0f;

            s0 *= gateGain;
            if (ch1 != nullptr)
                s1 *= gateGain;
        } else {
            gateGain = 1.0f;
            gateIsOpen = false;
            gateHoldCounter = 0;
        }

        // 2. Soft-Knee Stereo-Linked Compressor
        float sampleGain = 1.0f;
        if (compOn) {
            const float keyPeak = key0 != nullptr
                                      ? std::max(std::isfinite(key0[i]) ? std::abs(key0[i]) : 0.0f,
                                                 (key1 != nullptr && std::isfinite(key1[i]))
                                                     ? std::abs(key1[i])
                                                     : 0.0f)
                                      : 0.0f;
            const float compPeak = key0 != nullptr
                                       ? keyPeak
                                       : (ch1 != nullptr ? std::max(std::abs(s0), std::abs(s1))
                                                         : std::abs(s0));

            float targetGrDb = 0.0f;

            if (legacyPath) {
                tests::countLog10Call();
                const float compDb = (compPeak > 1e-7f) ? (20.0f * std::log10(compPeak)) : -140.0f;
                const float overDb = compDb - compThresh;

                if (overDb > kHalfKneeDb) {
                    targetGrDb = overDb * compSlope;
                } else if (overDb > -kHalfKneeDb) {
                    const float x = overDb + kHalfKneeDb;
                    targetGrDb = compSlope * (x * x) / (2.0f * kSoftKneeWidthDb);
                }
            } else if (compPeak > compKneeStartLinear) {
                // P08: below the linear knee start the gain reduction is exactly
                // zero, so the log10 is skipped for every quiet sample.
                tests::countLog10Call();
                const float compDb = 20.0f * std::log10(compPeak);
                const float overDb = compDb - compThresh;

                if (overDb > kHalfKneeDb) {
                    targetGrDb = overDb * compSlope;
                } else if (overDb > -kHalfKneeDb) {
                    const float x = overDb + kHalfKneeDb;
                    targetGrDb = compSlope * (x * x) / (2.0f * kSoftKneeWidthDb);
                }
            }

            // Smooth decoupled peak detector (Giannoulis, Massberg and Reiss, JAES 2012): the reduction is
            // held at its peak and released at the release time, then smoothed at the attack time. Smoothing
            // the raw per-sample reduction instead let it sag between a sine's peaks, about 3 % short of the
            // static curve at every level (T4, 2026-12-08).
            compHoldGrDb = std::max(targetGrDb, targetGrDb + compReleaseCoeff * (compHoldGrDb - targetGrDb));
            compGrDb = compHoldGrDb + compAttackCoeff * (compGrDb - compHoldGrDb);
            if (compHoldGrDb < 1e-4f || !std::isfinite(compHoldGrDb))
                compHoldGrDb = 0.0f;
            if (compGrDb < 1e-4f || !std::isfinite(compGrDb))
                compGrDb = 0.0f;

            // A zero reduction leaves the gain at unity; the exp inside fastDbToGain is
            // skipped for every quiet sample (plan 22 item 2H-B10).
            if (compGrDb != 0.0f) {
                sampleGain = fastDbToGain(-compGrDb);
                const float compGain = sampleGain * makeupLinear;
                s0 *= compGain;
                if (ch1 != nullptr)
                    s1 *= compGain;
            } else {
                s0 *= makeupLinear;
                if (ch1 != nullptr)
                    s1 *= makeupLinear;
            }
        } else {
            compGrDb = 0.0f;
            compHoldGrDb = 0.0f;
        }

        // 3. Zero-Latency Safety Limiter
        if (limOn) {
            const float limPeak = ch1 != nullptr ? std::max(std::abs(s0), std::abs(s1)) : std::abs(s0);
            if (limPeak > limiterEnv)
                limiterEnv = limPeak + limAttackCoeff * (limiterEnv - limPeak);
            else
                limiterEnv = limPeak + limReleaseCoeff * (limiterEnv - limPeak);

            if (limiterEnv < 1e-7f || !std::isfinite(limiterEnv))
                limiterEnv = 0.0f;

            if (limiterEnv > limCeilingLin && limCeilingLin > 1e-6f) {
                const float limGain = limCeilingLin / limiterEnv;
                s0 *= limGain;
                if (ch1 != nullptr)
                    s1 *= limGain;

                sampleGain *= limGain;
            }

            // Hard safety brickwall clamp against overshoots
            s0 = std::clamp(s0, -limCeilingLin, limCeilingLin);
            if (ch1 != nullptr)
                s1 = std::clamp(s1, -limCeilingLin, limCeilingLin);
        } else {
            limiterEnv = 0.0f;
        }

        if (sampleGain < blockMinGain)
            blockMinGain = sampleGain;

        // Avoid negative zero and guarantee finite output
        ch0[i] = (std::isfinite(s0) && s0 != 0.0f) ? s0 : 0.0f;
        if (ch1 != nullptr)
            ch1[i] = (std::isfinite(s1) && s1 != 0.0f) ? s1 : 0.0f;
    }

    float blockMaxGrDb = 0.0f;
    if (blockMinGain < 1.0f) {
        tests::countLog10Call();
        const float grDb = -20.0f * std::log10(blockMinGain);
        if (std::isfinite(grDb) && grDb > 0.0f)
            blockMaxGrDb = grDb;
    }

    gainReductionDb.store(std::clamp(blockMaxGrDb, 0.0f, 60.0f), std::memory_order_relaxed);
}

ChannelDynamicsPlugin::Params ChannelDynamicsPlugin::getParams() const noexcept
{
    Params p;
    p.gateEnabled = gateEnabled.load(std::memory_order_relaxed);
    p.gateThresholdDb = gateThresholdDb.load(std::memory_order_relaxed);
    p.compEnabled = compEnabled.load(std::memory_order_relaxed);
    p.thresholdDb = thresholdDb.load(std::memory_order_relaxed);
    p.ratio = ratio.load(std::memory_order_relaxed);
    p.attackMs = attackMs.load(std::memory_order_relaxed);
    p.releaseMs = releaseMs.load(std::memory_order_relaxed);
    p.makeupDb = makeupDb.load(std::memory_order_relaxed);
    p.limiterEnabled = limiterEnabled.load(std::memory_order_relaxed);
    p.ceilingDb = ceilingDb.load(std::memory_order_relaxed);
    return p;
}

void ChannelDynamicsPlugin::setParams(const Params& params)
{
    gateEnabled.store(params.gateEnabled, std::memory_order_relaxed);
    gateThresholdDb.store(sanitizeFloat(params.gateThresholdDb, -48.0f, kMinGateThreshDb, kMaxGateThreshDb), std::memory_order_relaxed);
    compEnabled.store(params.compEnabled, std::memory_order_relaxed);
    thresholdDb.store(sanitizeFloat(params.thresholdDb, -18.0f, kMinCompThreshDb, kMaxCompThreshDb), std::memory_order_relaxed);
    ratio.store(sanitizeFloat(params.ratio, 3.0f, kMinRatio, kMaxRatio), std::memory_order_relaxed);
    attackMs.store(sanitizeFloat(params.attackMs, 10.0f, kMinAttackMs, kMaxAttackMs), std::memory_order_relaxed);
    releaseMs.store(sanitizeFloat(params.releaseMs, 120.0f, kMinReleaseMs, kMaxReleaseMs), std::memory_order_relaxed);
    makeupDb.store(sanitizeFloat(params.makeupDb, 0.0f, kMinMakeupDb, kMaxMakeupDb), std::memory_order_relaxed);
    limiterEnabled.store(params.limiterEnabled, std::memory_order_relaxed);
    ceilingDb.store(sanitizeFloat(params.ceilingDb, -1.0f, kMinCeilingDb, kMaxCeilingDb), std::memory_order_relaxed);

    if (canMutateValueTreeSafely())
        writeAllToValueTree(getUndoManager());
}

void ChannelDynamicsPlugin::setGateEnabled(bool shouldEnable)
{
    gateEnabled.store(shouldEnable, std::memory_order_relaxed);
    setPropertySafely(kGateEnabledId, shouldEnable, getUndoManager());
}

void ChannelDynamicsPlugin::setGateThresholdDb(float db)
{
    const float v = sanitizeFloat(db, -48.0f, kMinGateThreshDb, kMaxGateThreshDb);
    gateThresholdDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kGateThresholdDbId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setCompEnabled(bool shouldEnable)
{
    compEnabled.store(shouldEnable, std::memory_order_relaxed);
    setPropertySafely(kCompEnabledId, shouldEnable, getUndoManager());
}

void ChannelDynamicsPlugin::setThresholdDb(float db)
{
    const float v = sanitizeFloat(db, -18.0f, kMinCompThreshDb, kMaxCompThreshDb);
    thresholdDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kThresholdDbId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setRatio(float r)
{
    const float v = sanitizeFloat(r, 3.0f, kMinRatio, kMaxRatio);
    ratio.store(v, std::memory_order_relaxed);
    setPropertySafely(kRatioId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setAttackMs(float ms)
{
    const float v = sanitizeFloat(ms, 10.0f, kMinAttackMs, kMaxAttackMs);
    attackMs.store(v, std::memory_order_relaxed);
    setPropertySafely(kAttackMsId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setReleaseMs(float ms)
{
    const float v = sanitizeFloat(ms, 120.0f, kMinReleaseMs, kMaxReleaseMs);
    releaseMs.store(v, std::memory_order_relaxed);
    setPropertySafely(kReleaseMsId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setMakeupDb(float db)
{
    const float v = sanitizeFloat(db, 0.0f, kMinMakeupDb, kMaxMakeupDb);
    makeupDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kMakeupDbId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setLimiterEnabled(bool shouldEnable)
{
    limiterEnabled.store(shouldEnable, std::memory_order_relaxed);
    setPropertySafely(kLimiterEnabledId, shouldEnable, getUndoManager());
}

void ChannelDynamicsPlugin::setCeilingDb(float db)
{
    const float v = sanitizeFloat(db, -1.0f, kMinCeilingDb, kMaxCeilingDb);
    ceilingDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kCeilingDbId, v, getUndoManager());
}

void ChannelDynamicsPlugin::flushPluginStateToValueTree()
{
    if (canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    te::Plugin::flushPluginStateToValueTree();
}

void ChannelDynamicsPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    loadFromValueTree(v);

    if (canMutateValueTreeSafely())
        writeAllToValueTree(getUndoManager());
}

void ChannelDynamicsPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop)
{
    if (!updatingValueTree && tree == state) {
        if (prop == kGateEnabledId)
            gateEnabled.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kGateThresholdDbId)
            gateThresholdDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), -48.0f, kMinGateThreshDb, kMaxGateThreshDb), std::memory_order_relaxed);
        else if (prop == kCompEnabledId)
            compEnabled.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kThresholdDbId)
            thresholdDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), -18.0f, kMinCompThreshDb, kMaxCompThreshDb), std::memory_order_relaxed);
        else if (prop == kRatioId)
            ratio.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 3.0f, kMinRatio, kMaxRatio), std::memory_order_relaxed);
        else if (prop == kAttackMsId)
            attackMs.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 10.0f, kMinAttackMs, kMaxAttackMs), std::memory_order_relaxed);
        else if (prop == kReleaseMsId)
            releaseMs.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 120.0f, kMinReleaseMs, kMaxReleaseMs), std::memory_order_relaxed);
        else if (prop == kMakeupDbId)
            makeupDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 0.0f, kMinMakeupDb, kMaxMakeupDb), std::memory_order_relaxed);
        else if (prop == kLimiterEnabledId)
            limiterEnabled.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kCeilingDbId)
            ceilingDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), -1.0f, kMinCeilingDb, kMaxCeilingDb), std::memory_order_relaxed);
    }

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

void ChannelDynamicsPlugin::writeAllToValueTree(juce::UndoManager* um)
{
    updatingValueTree = true;
    state.setProperty(kGateEnabledId, gateEnabled.load(std::memory_order_relaxed), um);
    state.setProperty(kGateThresholdDbId, gateThresholdDb.load(std::memory_order_relaxed), um);
    state.setProperty(kCompEnabledId, compEnabled.load(std::memory_order_relaxed), um);
    state.setProperty(kThresholdDbId, thresholdDb.load(std::memory_order_relaxed), um);
    state.setProperty(kRatioId, ratio.load(std::memory_order_relaxed), um);
    state.setProperty(kAttackMsId, attackMs.load(std::memory_order_relaxed), um);
    state.setProperty(kReleaseMsId, releaseMs.load(std::memory_order_relaxed), um);
    state.setProperty(kMakeupDbId, makeupDb.load(std::memory_order_relaxed), um);
    state.setProperty(kLimiterEnabledId, limiterEnabled.load(std::memory_order_relaxed), um);
    state.setProperty(kCeilingDbId, ceilingDb.load(std::memory_order_relaxed), um);
    updatingValueTree = false;
}

void ChannelDynamicsPlugin::loadFromValueTree(const juce::ValueTree& sourceTree)
{
    if (!sourceTree.isValid())
        return;

    if (sourceTree.hasProperty(kGateEnabledId))
        gateEnabled.store(static_cast<bool>(sourceTree.getProperty(kGateEnabledId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kGateThresholdDbId))
        gateThresholdDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kGateThresholdDbId)), -48.0f, kMinGateThreshDb, kMaxGateThreshDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kCompEnabledId))
        compEnabled.store(static_cast<bool>(sourceTree.getProperty(kCompEnabledId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kThresholdDbId))
        thresholdDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kThresholdDbId)), -18.0f, kMinCompThreshDb, kMaxCompThreshDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kRatioId))
        ratio.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kRatioId)), 3.0f, kMinRatio, kMaxRatio), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kAttackMsId))
        attackMs.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kAttackMsId)), 10.0f, kMinAttackMs, kMaxAttackMs), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kReleaseMsId))
        releaseMs.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kReleaseMsId)), 120.0f, kMinReleaseMs, kMaxReleaseMs), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kMakeupDbId))
        makeupDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kMakeupDbId)), 0.0f, kMinMakeupDb, kMaxMakeupDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kLimiterEnabledId))
        limiterEnabled.store(static_cast<bool>(sourceTree.getProperty(kLimiterEnabledId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kCeilingDbId))
        ceilingDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kCeilingDbId)), -1.0f, kMinCeilingDb, kMaxCeilingDb), std::memory_order_relaxed);
}

void ChannelDynamicsPlugin::setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um)
{
    if (!canMutateValueTreeSafely())
        return;

    updatingValueTree = true;
    state.setProperty(id, value, um);
    updatingValueTree = false;
}

} // namespace kantus
