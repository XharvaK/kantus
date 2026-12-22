#include "dsp/ChannelDynamicsProcessor.h"

#include "dsp/LinkedParameter.h"

#include "engine/Profiling.h"
#include "dsp/DspOpCounters.h"
#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

using Limits = ChannelDynamicsPlugin::Limits;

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

/** One step of a per-sample parameter smoother; snaps once the remaining gap is negligible. */
inline float smoothParam(float current, float target, float coeff) noexcept
{
    if (current == target)
        return target;

    const float next = current + coeff * (target - current);
    const float scale = std::max(std::abs(current), std::abs(target));
    const float tolerance = 1.0e-6f * std::max(1.0e-4f, scale);
    return std::abs(target - next) < tolerance ? target : next;
}

} // namespace

const char* ChannelDynamicsPlugin::xmlTypeName = "kantusChannelDynamics";

ChannelDynamicsPlugin::ChannelDynamicsPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    loadFromValueTree(state);

    if (info.isNewPlugin && canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    const auto add = [this](const juce::Identifier& id, const char* name, juce::NormalisableRange<float> range, float usual,
                            std::function<juce::String(float)> toText, std::atomic<float>& setting,
                            void (ChannelDynamicsPlugin::*set)(float)) {
        addAutomatableParameter(makeLinkedParameter(*this, id.toString(), name, std::move(range), usual, std::move(toText),
                                                    setting, [this, set](float value) { (this->*set)(value); }));
    };
    using L = Limits;
    add(kThresholdDbId, "Threshold", { L::minThresholdDb, L::maxThresholdDb, 0.0f }, L::defaultThresholdDb,
        parameter_text::decibels, thresholdDb, &ChannelDynamicsPlugin::setThresholdDb);
    add(kRatioId, "Ratio", makeEvenRange(L::minRatio, L::maxRatio), L::defaultRatio,
        [](float value) { return juce::String(value, 1) + " : 1"; }, ratio, &ChannelDynamicsPlugin::setRatio);
    add(kAttackMsId, "Attack", makeEvenRange(L::minAttackMs, L::maxAttackMs), L::defaultAttackMs,
        parameter_text::milliseconds, attackMs, &ChannelDynamicsPlugin::setAttackMs);
    add(kReleaseMsId, "Release", makeEvenRange(L::minReleaseMs, L::maxReleaseMs), L::defaultReleaseMs,
        parameter_text::milliseconds, releaseMs, &ChannelDynamicsPlugin::setReleaseMs);
    add(kMakeupDbId, "Makeup Gain", { L::minMakeupDb, L::maxMakeupDb, 0.0f }, L::defaultMakeupDb,
        parameter_text::decibels, makeupDb, &ChannelDynamicsPlugin::setMakeupDb);
    add(kGateThresholdDbId, "Gate Threshold", { L::minGateThresholdDb, L::maxGateThresholdDb, 0.0f }, L::defaultGateThresholdDb,
        parameter_text::decibels, gateThresholdDb, &ChannelDynamicsPlugin::setGateThresholdDb);
    add(kCeilingDbId, "Limiter Ceiling", { L::minCeilingDb, L::maxCeilingDb, 0.0f }, L::defaultCeilingDb,
        parameter_text::decibels, ceilingDb, &ChannelDynamicsPlugin::setCeilingDb);
}

ChannelDynamicsPlugin::~ChannelDynamicsPlugin()
{
    disconnectLinkedParameters(*this);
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
    cachedLimReleaseCoeff = timeMsToCoeff(50.0f, audioSampleRate);
    cachedGateAttackCoeff = timeMsToCoeff(1.5f, audioSampleRate);
    cachedGateReleaseCoeff = timeMsToCoeff(80.0f, audioSampleRate);
    cachedGateHoldSamples = std::max(1, static_cast<int>(0.040 * audioSampleRate));
    cachedSmoothCoeff = 1.0f - std::exp(-1.0f / std::max(1.0f, static_cast<float>(0.010 * audioSampleRate)));
    paramCacheValid = false;
    bypassCrossfade.prepare(audioSampleRate, info.blockSizeSamples);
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

    // Prime every smoother to the current parameter values, so a fixed setting renders exactly
    // as before and nothing glides in when playback starts.
    const float gateThresh = gateThresholdDb.load(std::memory_order_relaxed);
    const float thresh = thresholdDb.load(std::memory_order_relaxed);
    const float rat = std::max(Limits::minRatio, ratio.load(std::memory_order_relaxed));
    const float ceil = ceilingDb.load(std::memory_order_relaxed);

    compEnableMix = compEnabled.load(std::memory_order_relaxed) ? 1.0f : 0.0f;
    makeupGainSmoothed = fastDbToGain(makeupDb.load(std::memory_order_relaxed));
    compThreshDbSmoothed = thresh;
    compSlopeSmoothed = 1.0f - (1.0f / rat);
    compKneeStartLinearSmoothed = fastDbToGain(thresh - kHalfKneeDb);
    gateOpenDbSmoothed = gateThresh;
    gateCloseDbSmoothed = gateThresh - kGateHysteresisDb;
    gateOpenLinearSmoothed = fastDbToGain(gateOpenDbSmoothed);
    gateCloseLinearSmoothed = fastDbToGain(gateCloseDbSmoothed);
    limiterCeilingSmoothed = fastDbToGain(ceil);
    bypassCrossfade.reset(isEnabled());
}

void ChannelDynamicsPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Channel Dynamics applyToBuffer");
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    const bool enabled = isEnabled();
    if (bypassCrossfade.shouldSkip(enabled)) {
        gainReductionDb.store(0.0f, std::memory_order_relaxed);
        return;
    }

    // Back from a full bypass: the skipped blocks froze this effect on audio from before it, so start clean.
    if (bypassCrossfade.takeResumeAfterBypass(enabled)) {
        reset();
        bypassCrossfade.startFadeIn();
    }

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    const bool gateOn = gateEnabled.load(std::memory_order_relaxed);
    const float gateOpenThreshDb = gateThresholdDb.load(std::memory_order_relaxed);
    const float gateCloseThreshDb = gateOpenThreshDb - kGateHysteresisDb;

    const bool compOn = compEnabled.load(std::memory_order_relaxed);
    const float compThresh = thresholdDb.load(std::memory_order_relaxed);
    const float compRatio = std::max(Limits::minRatio, ratio.load(std::memory_order_relaxed));
    const float compAttackMsVal = attackMs.load(std::memory_order_relaxed);
    const float compReleaseMsVal = releaseMs.load(std::memory_order_relaxed);
    const float makeupDbVal = makeupDb.load(std::memory_order_relaxed);

    const bool limOn = limiterEnabled.load(std::memory_order_relaxed);
    const float ceilingDbVal = ceilingDb.load(std::memory_order_relaxed);

    if (! paramCacheValid || gateOpenThreshDb != lastGateThreshDb) {
        lastGateThreshDb = gateOpenThreshDb;
        cachedGateOpenLinear = fastDbToGain(gateOpenThreshDb);
        cachedGateCloseLinear = fastDbToGain(gateCloseThreshDb);
    }
    if (! paramCacheValid || compThresh != lastCompThreshDb) {
        lastCompThreshDb = compThresh;
        cachedCompKneeStartLinear = fastDbToGain(compThresh - kHalfKneeDb);
    }
    if (! paramCacheValid || compRatio != lastCompRatio) {
        lastCompRatio = compRatio;
        cachedCompSlope = 1.0f - (1.0f / compRatio);
    }
    if (! paramCacheValid || compAttackMsVal != lastCompAttackMs) {
        lastCompAttackMs = compAttackMsVal;
        cachedCompAttackCoeff = timeMsToCoeff(compAttackMsVal, audioSampleRate);
        // The limiter attacks over the preset's attack time (at least 0.1 ms), not in one sample.
        cachedLimAttackCoeff = timeMsToCoeff(std::max(compAttackMsVal, Limits::minAttackMs), audioSampleRate);
    }
    if (! paramCacheValid || compReleaseMsVal != lastCompReleaseMs) {
        lastCompReleaseMs = compReleaseMsVal;
        cachedCompReleaseCoeff = timeMsToCoeff(compReleaseMsVal, audioSampleRate);
    }
    if (! paramCacheValid || makeupDbVal != lastMakeupDb) {
        lastMakeupDb = makeupDbVal;
        cachedMakeupLinear = fastDbToGain(makeupDbVal);
    }
    if (! paramCacheValid || ceilingDbVal != lastCeilingDb) {
        lastCeilingDb = ceilingDbVal;
        cachedLimCeilingLin = fastDbToGain(ceilingDbVal);
    }
    paramCacheValid = true;

    const float compSlope = cachedCompSlope;
    const float compAttackCoeff = cachedCompAttackCoeff;
    const float compReleaseCoeff = cachedCompReleaseCoeff;
    const float makeupLinear = cachedMakeupLinear;
    const float limCeilingLin = cachedLimCeilingLin;
    const float limReleaseCoeff = cachedLimReleaseCoeff;
    const float limAttackCoeff = cachedLimAttackCoeff;
    const bool legacyPath = legacyMeteringPathForTest.load(std::memory_order_relaxed);
    const float gateOpenLinear = cachedGateOpenLinear;
    const float gateCloseLinear = cachedGateCloseLinear;
    const float compKneeStartLinear = cachedCompKneeStartLinear;
    const float gateAttackCoeff = cachedGateAttackCoeff;
    const float gateReleaseCoeff = cachedGateReleaseCoeff;
    const int gateHoldSamples = cachedGateHoldSamples;
    const float smoothCoeff = cachedSmoothCoeff;

    const bool smoothersSettled = gateOpenLinearSmoothed == gateOpenLinear
                                  && gateCloseLinearSmoothed == gateCloseLinear
                                  && compThreshDbSmoothed == compThresh
                                  && compSlopeSmoothed == compSlope
                                  && compKneeStartLinearSmoothed == compKneeStartLinear
                                  && makeupGainSmoothed == makeupLinear
                                  && limiterCeilingSmoothed == limCeilingLin
                                  && (! legacyPath || (gateOpenDbSmoothed == gateOpenThreshDb
                                                       && gateCloseDbSmoothed == gateCloseThreshDb));

    if (! gateOn && gateGain == 1.0f && ! compOn && compEnableMix == 0.0f && ! limOn
        && smoothersSettled && bypassCrossfade.isSettledEnabled(enabled)) {
        gateIsOpen = false;
        gateHoldCounter = 0;
        compGrDb = 0.0f;
        compHoldGrDb = 0.0f;
        limiterEnv = 0.0f;
        gainReductionDb.store(0.0f, std::memory_order_relaxed);
        return;
    }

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

        // Glide continuous parameters once per sample while any target is still moving.
        if (! smoothersSettled) {
            if (legacyPath) {
                gateOpenDbSmoothed = smoothParam(gateOpenDbSmoothed, gateOpenThreshDb, smoothCoeff);
                gateCloseDbSmoothed = smoothParam(gateCloseDbSmoothed, gateCloseThreshDb, smoothCoeff);
            }
            gateOpenLinearSmoothed = smoothParam(gateOpenLinearSmoothed, gateOpenLinear, smoothCoeff);
            gateCloseLinearSmoothed = smoothParam(gateCloseLinearSmoothed, gateCloseLinear, smoothCoeff);
            compThreshDbSmoothed = smoothParam(compThreshDbSmoothed, compThresh, smoothCoeff);
            compSlopeSmoothed = smoothParam(compSlopeSmoothed, compSlope, smoothCoeff);
            compKneeStartLinearSmoothed = smoothParam(compKneeStartLinearSmoothed, compKneeStartLinear, smoothCoeff);
            makeupGainSmoothed = smoothParam(makeupGainSmoothed, makeupLinear, smoothCoeff);
            limiterCeilingSmoothed = smoothParam(limiterCeilingSmoothed, limCeilingLin, smoothCoeff);
        }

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
                belowClose = inDb < gateCloseDbSmoothed;
                atOrAboveOpen = inDb >= gateOpenDbSmoothed;
            } else {
                belowClose = peakIn < gateCloseLinearSmoothed;
                atOrAboveOpen = peakIn >= gateOpenLinearSmoothed;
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
        } else {
            // Turning the gate off opens it smoothly over 10 ms instead of stepping from a
            // closed gate to full level in one sample.
            gateGain = smoothParam(gateGain, 1.0f, smoothCoeff);
            gateIsOpen = false;
            gateHoldCounter = 0;
        }

        s0 *= gateGain;
        if (ch1 != nullptr)
            s1 *= gateGain;

        // 2. Soft-Knee Stereo-Linked Compressor
        float sampleGain = 1.0f;
        if (compOn) {
            compEnableMix = smoothParam(compEnableMix, 1.0f, smoothCoeff);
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
                const float overDb = compDb - compThreshDbSmoothed;

                if (overDb > kHalfKneeDb) {
                    targetGrDb = overDb * compSlopeSmoothed;
                } else if (overDb > -kHalfKneeDb) {
                    const float x = overDb + kHalfKneeDb;
                    targetGrDb = compSlopeSmoothed * (x * x) / (2.0f * kSoftKneeWidthDb);
                }
            } else if (compPeak > compKneeStartLinearSmoothed) {
                // P08: below the linear knee start the gain reduction is exactly
                // zero, so the log10 is skipped for every quiet sample.
                tests::countLog10Call();
                const float compDb = 20.0f * std::log10(compPeak);
                const float overDb = compDb - compThreshDbSmoothed;

                if (overDb > kHalfKneeDb) {
                    targetGrDb = overDb * compSlopeSmoothed;
                } else if (overDb > -kHalfKneeDb) {
                    const float x = overDb + kHalfKneeDb;
                    targetGrDb = compSlopeSmoothed * (x * x) / (2.0f * kSoftKneeWidthDb);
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
        } else {
            // Turning the compressor off fades its processed path back to unity over 10 ms; the
            // held reduction stays until the fade ends, then is cleared.
            if (compEnableMix > 0.0f) {
                compEnableMix = smoothParam(compEnableMix, 0.0f, smoothCoeff);
                if (compEnableMix < 1.0e-5f)
                    compEnableMix = 0.0f;
            }
            if (compEnableMix <= 0.0f) {
                compGrDb = 0.0f;
                compHoldGrDb = 0.0f;
            }
        }

        // The compression gain reduction and the makeup gain are applied through the enable
        // crossfade; the meter counts only the reduction (as before), not the makeup.
        if (compEnableMix > 0.0f) {
            const float reductionGain = compGrDb > 0.0f ? fastDbToGain(-compGrDb) : 1.0f;
            const float compGain = reductionGain * makeupGainSmoothed;
            if (compEnableMix == 1.0f) {
                s0 *= compGain;
                if (ch1 != nullptr)
                    s1 *= compGain;
                sampleGain *= reductionGain;
            } else {
                const float appliedGain = 1.0f + compEnableMix * (compGain - 1.0f);
                s0 *= appliedGain;
                if (ch1 != nullptr)
                    s1 *= appliedGain;
                sampleGain *= 1.0f + compEnableMix * (reductionGain - 1.0f);
            }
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

            if (limiterEnv > limiterCeilingSmoothed && limiterCeilingSmoothed > 1e-6f) {
                const float limGain = limiterCeilingSmoothed / limiterEnv;
                s0 *= limGain;
                if (ch1 != nullptr)
                    s1 *= limGain;

                sampleGain *= limGain;
            }

            // Hard safety brickwall clamp against overshoots
            s0 = std::clamp(s0, -limiterCeilingSmoothed, limiterCeilingSmoothed);
            if (ch1 != nullptr)
                s1 = std::clamp(s1, -limiterCeilingSmoothed, limiterCeilingSmoothed);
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

    gainReductionDb.store(enabled ? std::clamp(blockMaxGrDb, 0.0f, 60.0f) : 0.0f, std::memory_order_relaxed);

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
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
    gateThresholdDb.store(sanitizeFloat(params.gateThresholdDb, Limits::defaultGateThresholdDb, Limits::minGateThresholdDb, Limits::maxGateThresholdDb), std::memory_order_relaxed);
    compEnabled.store(params.compEnabled, std::memory_order_relaxed);
    thresholdDb.store(sanitizeFloat(params.thresholdDb, Limits::defaultThresholdDb, Limits::minThresholdDb, Limits::maxThresholdDb), std::memory_order_relaxed);
    ratio.store(sanitizeFloat(params.ratio, Limits::defaultRatio, Limits::minRatio, Limits::maxRatio), std::memory_order_relaxed);
    attackMs.store(sanitizeFloat(params.attackMs, Limits::defaultAttackMs, Limits::minAttackMs, Limits::maxAttackMs), std::memory_order_relaxed);
    releaseMs.store(sanitizeFloat(params.releaseMs, Limits::defaultReleaseMs, Limits::minReleaseMs, Limits::maxReleaseMs), std::memory_order_relaxed);
    makeupDb.store(sanitizeFloat(params.makeupDb, Limits::defaultMakeupDb, Limits::minMakeupDb, Limits::maxMakeupDb), std::memory_order_relaxed);
    limiterEnabled.store(params.limiterEnabled, std::memory_order_relaxed);
    ceilingDb.store(sanitizeFloat(params.ceilingDb, Limits::defaultCeilingDb, Limits::minCeilingDb, Limits::maxCeilingDb), std::memory_order_relaxed);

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
    const float v = sanitizeFloat(db, Limits::defaultGateThresholdDb, Limits::minGateThresholdDb, Limits::maxGateThresholdDb);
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
    const float v = sanitizeFloat(db, Limits::defaultThresholdDb, Limits::minThresholdDb, Limits::maxThresholdDb);
    thresholdDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kThresholdDbId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setRatio(float r)
{
    const float v = sanitizeFloat(r, Limits::defaultRatio, Limits::minRatio, Limits::maxRatio);
    ratio.store(v, std::memory_order_relaxed);
    setPropertySafely(kRatioId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setAttackMs(float ms)
{
    const float v = sanitizeFloat(ms, Limits::defaultAttackMs, Limits::minAttackMs, Limits::maxAttackMs);
    attackMs.store(v, std::memory_order_relaxed);
    setPropertySafely(kAttackMsId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setReleaseMs(float ms)
{
    const float v = sanitizeFloat(ms, Limits::defaultReleaseMs, Limits::minReleaseMs, Limits::maxReleaseMs);
    releaseMs.store(v, std::memory_order_relaxed);
    setPropertySafely(kReleaseMsId, v, getUndoManager());
}

void ChannelDynamicsPlugin::setMakeupDb(float db)
{
    const float v = sanitizeFloat(db, Limits::defaultMakeupDb, Limits::minMakeupDb, Limits::maxMakeupDb);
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
    const float v = sanitizeFloat(db, Limits::defaultCeilingDb, Limits::minCeilingDb, Limits::maxCeilingDb);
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
            gateThresholdDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultGateThresholdDb, Limits::minGateThresholdDb, Limits::maxGateThresholdDb), std::memory_order_relaxed);
        else if (prop == kCompEnabledId)
            compEnabled.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kThresholdDbId)
            thresholdDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultThresholdDb, Limits::minThresholdDb, Limits::maxThresholdDb), std::memory_order_relaxed);
        else if (prop == kRatioId)
            ratio.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultRatio, Limits::minRatio, Limits::maxRatio), std::memory_order_relaxed);
        else if (prop == kAttackMsId)
            attackMs.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultAttackMs, Limits::minAttackMs, Limits::maxAttackMs), std::memory_order_relaxed);
        else if (prop == kReleaseMsId)
            releaseMs.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultReleaseMs, Limits::minReleaseMs, Limits::maxReleaseMs), std::memory_order_relaxed);
        else if (prop == kMakeupDbId)
            makeupDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultMakeupDb, Limits::minMakeupDb, Limits::maxMakeupDb), std::memory_order_relaxed);
        else if (prop == kLimiterEnabledId)
            limiterEnabled.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kCeilingDbId)
            ceilingDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), Limits::defaultCeilingDb, Limits::minCeilingDb, Limits::maxCeilingDb), std::memory_order_relaxed);

        followLinkedSettings(*this);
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
    followLinkedSettings(*this);
}

void ChannelDynamicsPlugin::loadFromValueTree(const juce::ValueTree& sourceTree)
{
    if (!sourceTree.isValid())
        return;

    if (sourceTree.hasProperty(kGateEnabledId))
        gateEnabled.store(static_cast<bool>(sourceTree.getProperty(kGateEnabledId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kGateThresholdDbId))
        gateThresholdDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kGateThresholdDbId)), Limits::defaultGateThresholdDb, Limits::minGateThresholdDb, Limits::maxGateThresholdDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kCompEnabledId))
        compEnabled.store(static_cast<bool>(sourceTree.getProperty(kCompEnabledId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kThresholdDbId))
        thresholdDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kThresholdDbId)), Limits::defaultThresholdDb, Limits::minThresholdDb, Limits::maxThresholdDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kRatioId))
        ratio.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kRatioId)), Limits::defaultRatio, Limits::minRatio, Limits::maxRatio), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kAttackMsId))
        attackMs.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kAttackMsId)), Limits::defaultAttackMs, Limits::minAttackMs, Limits::maxAttackMs), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kReleaseMsId))
        releaseMs.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kReleaseMsId)), Limits::defaultReleaseMs, Limits::minReleaseMs, Limits::maxReleaseMs), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kMakeupDbId))
        makeupDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kMakeupDbId)), Limits::defaultMakeupDb, Limits::minMakeupDb, Limits::maxMakeupDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kLimiterEnabledId))
        limiterEnabled.store(static_cast<bool>(sourceTree.getProperty(kLimiterEnabledId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kCeilingDbId))
        ceilingDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kCeilingDbId)), Limits::defaultCeilingDb, Limits::minCeilingDb, Limits::maxCeilingDb), std::memory_order_relaxed);
}

void ChannelDynamicsPlugin::setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um)
{
    if (!canMutateValueTreeSafely())
        return;

    updatingValueTree = true;
    state.setProperty(id, value, um);
    updatingValueTree = false;
    followLinkedSettings(*this);
}

} // namespace kantus
