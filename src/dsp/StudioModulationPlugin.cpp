#include "dsp/StudioModulationPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kModeId { "mode" };
const juce::Identifier kRateId { "rateHz" };
const juce::Identifier kDepthId { "depth" };
const juce::Identifier kFeedbackId { "feedback" };
const juce::Identifier kWarmthId { "warmth" };
const juce::Identifier kStereoPhaseId { "stereoPhase" };
const juce::Identifier kMixId { "mix" };
const juce::Identifier kSyncId { "sync" };
const juce::Identifier kSyncDivisionId { "syncDivision" };

constexpr float kPi = juce::MathConstants<float>::pi;
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

/** Gain-like values glide per sample toward each block's target with this time constant. */
constexpr double kGainSmoothingSeconds = 0.010;
/** Cutoffs glide per sample in octaves with this time constant. */
constexpr double kCutoffSmoothingSeconds = 0.020;

/** One-pole step that lands exactly on the target once the remaining gap is below 1e-6. */
float glideToward(float current, float target, float coefficient) noexcept
{
    const float next = current + coefficient * (target - current);
    return std::abs(target - next) < 1.0e-6f ? target : next;
}

/** Cutoffs are smoothed in log2 Hz, so a sweep moves through equal musical intervals. */
float cutoffOctave(float cutoffHz) noexcept
{
    return std::log2(juce::jmax(1.0f, cutoffHz));
}

float currentParamValue(const te::AutomatableParameter::Ptr& parameter, float fallback) noexcept
{
    return parameter != nullptr ? parameter->getCurrentValue() : fallback;
}

float phaserAllpassCoeff(float phaseVal, float sweepOctaves, double sampleRate) noexcept
{
    const float sampleRateHz = static_cast<float>(sampleRate);
    const float lfo = 0.5f + 0.5f * std::sin(phaseVal);
    const float centre = 420.0f * std::pow(2.0f, lfo * sweepOctaves);
    const float clamped = juce::jlimit(40.0f, sampleRateHz * 0.45f, centre);
    const float tangent = std::tan(kPi * clamped / sampleRateHz);
    return (tangent - 1.0f) / (tangent + 1.0f);
}

/** Beats per division, aligned with getSyncDivisionNames(): 1/4, 1/8, 1/8D, 1/16, 1/2. */
const double kDivisionBeats[] = { 1.0, 0.5, 0.75, 0.25, 2.0 };

int nextPowerOfTwo(int value) noexcept
{
    int size = 4;

    while (size < value)
        size <<= 1;

    return size;
}

} // namespace

const char* StudioModulationPlugin::xmlTypeName = "kantusModulation";
juce::ValueTree StudioModulationPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioModulationPlugin::getModeNames()
{
    return { "BBD Stereo Chorus", "Warm String Ensemble", "Warm 6-Stage Phaser", "Harmonic Stereo Tremolo" };
}

juce::StringArray StudioModulationPlugin::getSyncDivisionNames()
{
    return { "1/4", "1/8", "1/8D", "1/16", "1/2" };
}

double StudioModulationPlugin::syncRateHz(int division, double bpm) noexcept
{
    if (bpm <= 0.0 || division < 0 || division >= kNumSyncDivisions)
        return 0.0;

    const double seconds = kDivisionBeats[division] * 60.0 / bpm;
    return seconds > 0.0 ? 1.0 / seconds : 0.0;
}

StudioModulationPlugin::PhaserRamp StudioModulationPlugin::makePhaserRamp(float phase,
                                                                          float increment,
                                                                          float sweepOctaves,
                                                                          double sampleRate) noexcept
{
    constexpr int kControlInterval = 8;
    const float start = phaserAllpassCoeff(phase, sweepOctaves, sampleRate);
    const float end = phaserAllpassCoeff(phase + increment * static_cast<float>(kControlInterval),
                                         sweepOctaves, sampleRate);
    PhaserRamp ramp;
    ramp.start = start;
    ramp.step = (end - start) / static_cast<float>(kControlInterval);
    return ramp;
}

//==============================================================================
StudioModulationPlugin::StudioModulationPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    const auto modeToString = [](float value) {
        return getModeNames()[juce::jlimit(0, kNumModes - 1, juce::roundToInt(value))];
    };
    const auto modeFromString = [](const juce::String& text) {
        const int index = getModeNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto divisionToString = [](float value) {
        return getSyncDivisionNames()[juce::jlimit(0, kNumSyncDivisions - 1, juce::roundToInt(value))];
    };
    const auto divisionFromString = [](const juce::String& text) {
        const int index = getSyncDivisionNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };

    const auto formatPercent = [](float value) { return juce::String(juce::roundToInt(value)) + " %"; };
    const auto formatRate = [](float value) { return juce::String(value, 2) + " Hz"; };
    const auto formatDegrees = [](float value) { return juce::String(juce::roundToInt(value)) + " deg"; };
    const auto formatOnOff = [](float value) { return value >= 0.5f ? juce::String("Sync") : juce::String("Free"); };

    modeValue.referTo(state, kModeId, um, 0.0f);
    modeParam = addParam("mode", "Mode", juce::NormalisableRange<float> { 0.0f, 3.0f, 1.0f },
                         modeToString, modeFromString);
    modeParam->attachToCurrentValue(modeValue);

    rateValue.referTo(state, kRateId, um, 0.8f);
    rateParam = addParam("rateHz", "Rate", juce::NormalisableRange<float> { 0.05f, 8.0f, 0.01f },
                         formatRate,
                         [](const juce::String& text) { return juce::jlimit(0.05f, 8.0f, text.getFloatValue()); });
    rateParam->attachToCurrentValue(rateValue);

    depthValue.referTo(state, kDepthId, um, 45.0f);
    depthParam = addParam("depth", "Depth", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                          formatPercent,
                          [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    depthParam->attachToCurrentValue(depthValue);

    feedbackValue.referTo(state, kFeedbackId, um, 15.0f);
    feedbackParam = addParam("feedback", "Feedback", juce::NormalisableRange<float> { 0.0f, 90.0f, 0.5f },
                             formatPercent,
                             [](const juce::String& text) { return juce::jlimit(0.0f, 90.0f, text.getFloatValue()); });
    feedbackParam->attachToCurrentValue(feedbackValue);

    warmthValue.referTo(state, kWarmthId, um, 35.0f);
    warmthParam = addParam("warmth", "Warmth", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                           formatPercent,
                           [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    warmthParam->attachToCurrentValue(warmthValue);

    stereoPhaseValue.referTo(state, kStereoPhaseId, um, 90.0f);
    stereoPhaseParam = addParam("stereoPhase", "Stereo Phase", juce::NormalisableRange<float> { 0.0f, 180.0f, 1.0f },
                                formatDegrees,
                                [](const juce::String& text) { return juce::jlimit(0.0f, 180.0f, text.getFloatValue()); });
    stereoPhaseParam->attachToCurrentValue(stereoPhaseValue);

    mixValue.referTo(state, kMixId, um, 50.0f);
    mixParam = addParam("mix", "Mix", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                        formatPercent,
                        [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    mixParam->attachToCurrentValue(mixValue);

    syncValue.referTo(state, kSyncId, um, 0.0f);
    syncParam = addParam("sync", "Tempo Sync", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                         formatOnOff,
                         [](const juce::String& text) { return text.containsIgnoreCase("sync") ? 1.0f : 0.0f; });
    syncParam->attachToCurrentValue(syncValue);

    syncDivisionValue.referTo(state, kSyncDivisionId, um, 0.0f);
    syncDivisionParam = addParam("syncDivision", "Division", juce::NormalisableRange<float> { 0.0f, 4.0f, 1.0f },
                                 divisionToString, divisionFromString);
    syncDivisionParam->attachToCurrentValue(syncDivisionValue);
}

StudioModulationPlugin::~StudioModulationPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

//==============================================================================
void StudioModulationPlugin::setTempoBpm(double bpm) noexcept
{
    tempoBpm.store(std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0,
                   std::memory_order_relaxed);
}

void StudioModulationPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    preparedBlockSize = juce::jmax(32, info.blockSizeSamples);

    prepareBuffers();
    bypassCrossfade.prepare(audioSampleRate, preparedBlockSize);
    resetState();
    bypassCrossfade.reset(isEnabled());
}

void StudioModulationPlugin::deinitialise()
{
    resetState();
    bypassCrossfade.reset(isEnabled());
}

void StudioModulationPlugin::prepareBuffers()
{
    const int size = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxModDelaySeconds * audioSampleRate)) + 8);

    for (auto& line : modLine)
        line.assign(static_cast<std::size_t>(size), 0.0f);

    modMask = size - 1;
    modWritePos = 0;

    // One-pole coefficient for the per-sample gain smoothing, derived from the sample rate.
    gainSmoothing = 1.0f - std::exp(-1.0f / static_cast<float>(kGainSmoothingSeconds * audioSampleRate));
    cutoffSmoothing = 1.0f - std::exp(-1.0f / static_cast<float>(kCutoffSmoothingSeconds * audioSampleRate));
}

void StudioModulationPlugin::resetState() noexcept
{
    for (auto& line : modLine)
        std::fill(line.begin(), line.end(), 0.0f);

    modWritePos = 0;
    lfoPhase = { 0.0f, 0.0f };
    warmthState = { 0.0f, 0.0f };
    feedbackState = { 0.0f, 0.0f };
    phaserState = {};
    phaserFeedback = { 0.0f, 0.0f };
    tremoloPhase = 0.0f;
    lfoOscC = { 1.0, 1.0 };
    lfoOscS = { 0.0, 0.0 };
    tremoloOscC = 1.0;
    tremoloOscS = 0.0;
    oscRenormCounter = 0u;
    lastLfoRateHz = -1.0f;
    cachedStepC = 1.0;
    cachedStepS = 0.0;
    lastStereoPhaseDeg = -9999.0f;
    cachedCosOff = 1.0f;
    cachedSinOff = 0.0f;
    phaserCoeffCurrent = { 0.0f, 0.0f };
    phaserCoeffStep = { 0.0f, 0.0f };
    phaserSamplesUntilUpdate = 0;
    lastMode = -1;
    smoothedGains = readGainTargets();

    // The warmth cutoff snaps to its current setting, as the gains do.
    smoothedWarmthOctave = warmthTargetOctave();
    warmthCoefficient = coefficientForCutoff(std::exp2(smoothedWarmthOctave), audioSampleRate);
}

void StudioModulationPlugin::reset()
{
    if (! modLine[0].empty())
        resetState();
    bypassCrossfade.reset(isEnabled());
}

//==============================================================================
StudioModulationPlugin::GainValues StudioModulationPlugin::readGainTargets() const noexcept
{
    GainValues targets;
    targets.depth = juce::jlimit(0.0f, 1.0f, currentParamValue(depthParam, 45.0f) / 100.0f);
    targets.feedback = juce::jlimit(0.0f, 0.9f, currentParamValue(feedbackParam, 15.0f) / 100.0f);
    targets.mix = juce::jlimit(0.0f, 1.0f, currentParamValue(mixParam, 50.0f) / 100.0f);
    return targets;
}

StudioModulationPlugin::GainValues StudioModulationPlugin::stepGains(const GainValues& targets) noexcept
{
    smoothedGains.depth = glideToward(smoothedGains.depth, targets.depth, gainSmoothing);
    smoothedGains.feedback = glideToward(smoothedGains.feedback, targets.feedback, gainSmoothing);
    smoothedGains.mix = glideToward(smoothedGains.mix, targets.mix, gainSmoothing);
    return smoothedGains;
}

float StudioModulationPlugin::stepWarmth(float targetOctave) noexcept
{
    // The warmth cutoff glides in octaves. Its coefficient is recomputed only while it is moving.
    if (smoothedWarmthOctave != targetOctave) {
        smoothedWarmthOctave = glideToward(smoothedWarmthOctave, targetOctave, cutoffSmoothing);
        warmthCoefficient = coefficientForCutoff(std::exp2(smoothedWarmthOctave), audioSampleRate);
    }

    return warmthCoefficient;
}

float StudioModulationPlugin::warmthTargetOctave() const noexcept
{
    // Warmth closes the tone filter; 0 % is open, 100 % is dark.
    const float warmth = juce::jlimit(0.0f, 1.0f, currentParamValue(warmthParam, 35.0f) / 100.0f);
    return cutoffOctave(18000.0f * std::pow(0.08f, warmth));
}

float StudioModulationPlugin::coefficientForCutoff(float cutoffHz, double sampleRate) noexcept
{
    if (cutoffHz <= 0.0f || sampleRate <= 0.0)
        return 0.0f;

    const double bounded = juce::jlimit(1.0, sampleRate * 0.49, static_cast<double>(cutoffHz));
    return 1.0f - std::exp(static_cast<float>(-kTwoPi * bounded / sampleRate));
}

float StudioModulationPlugin::effectiveRateHz(float rateHz, float syncFlag, float divisionValue) const noexcept
{
    if (syncFlag >= 0.5f) {
        const int division = juce::jlimit(0, kNumSyncDivisions - 1, juce::roundToInt(divisionValue));
        const double synced = syncRateHz(division, getTempoBpm());

        if (synced > 0.0)
            return juce::jlimit(0.02f, 10.0f, static_cast<float>(synced));
    }

    return juce::jlimit(0.02f, 10.0f, rateHz);
}

float StudioModulationPlugin::readModLine(int channel, float delaySamples) const noexcept
{
    const auto& line = modLine[static_cast<std::size_t>(channel)];

    if (line.empty())
        return 0.0f;

    const int size = modMask + 1;
    float readPos = static_cast<float>(modWritePos) - juce::jlimit(1.0f, static_cast<float>(modMask - 2), delaySamples);

    while (readPos < 0.0f)
        readPos += static_cast<float>(size);

    while (readPos >= static_cast<float>(size))
        readPos -= static_cast<float>(size);

    const int index = static_cast<int>(readPos);
    const float fraction = readPos - static_cast<float>(index);
    const float first = line[static_cast<std::size_t>(index)];
    const float second = line[static_cast<std::size_t>((index + 1) & modMask)];

    return first + fraction * (second - first);
}

void StudioModulationPlugin::writeModLine(int channel, float value) noexcept
{
    auto& line = modLine[static_cast<std::size_t>(channel)];

    if (! line.empty())
        line[static_cast<std::size_t>(modWritePos)] = value;
}

//==============================================================================
void StudioModulationPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioModulationPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, modeValue, rateValue, depthValue, feedbackValue, warmthValue,
                                     stereoPhaseValue, mixValue, syncValue, syncDivisionValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

//==============================================================================
void StudioModulationPlugin::processChorus(float* left, float* right, int numSamples, int mode,
                                           float rateHz, const GainValues& targets,
                                           float stereoPhaseDeg, float warmthOctave) noexcept
{
    const bool ensemble = mode == 1;
    const int tapCount = ensemble ? 3 : 2;
    const float baseDelay = (ensemble ? 0.014f : 0.009f) * static_cast<float>(audioSampleRate);
    const float depthScale = (ensemble ? 0.008f : 0.004f) * static_cast<float>(audioSampleRate);
    const float lfoIncrement = kTwoPi * rateHz / static_cast<float>(audioSampleRate);
    const float channelOffset = stereoPhaseDeg * kPi / 180.0f;
    if (rateHz != lastLfoRateHz) {
        lastLfoRateHz = rateHz;
        const double dInc = static_cast<double>(lfoIncrement);
        cachedStepC = std::cos(dInc);
        cachedStepS = std::sin(dInc);
    }
    if (stereoPhaseDeg != lastStereoPhaseDeg) {
        lastStereoPhaseDeg = stereoPhaseDeg;
        cachedCosOff = std::cos(channelOffset);
        cachedSinOff = std::sin(channelOffset);
    }
    if (lastMode != mode) {
        lfoOscC = { std::cos(static_cast<double>(lfoPhase[0])),
                    std::cos(static_cast<double>(lfoPhase[1])) };
        lfoOscS = { std::sin(static_cast<double>(lfoPhase[0])),
                    std::sin(static_cast<double>(lfoPhase[1])) };
        lastMode = mode;
    }
    const double stepC = cachedStepC;
    const double stepS = cachedStepS;
    const float cosOff = cachedCosOff;
    const float sinOff = cachedSinOff;
    const bool sharedPhase = (lfoPhase[0] == lfoPhase[1]);
    constexpr float kHalfSqrt3 = 0.86602540378443864676f;

    std::array<float, 3> tapGains {};

    if (ensemble) {
        tapGains = { 0.50f, 0.30f, 0.20f };
    } else {
        tapGains = { 0.65f, 0.35f, 0.0f };
    }

    for (int n = 0; n < numSamples; ++n) {
        const GainValues gains = stepGains(targets);
        const float warmthCoeff = stepWarmth(warmthOctave);
        const float depthSamples = gains.depth * depthScale;
        const float feedback = gains.feedback * 0.9f;
        const float dryGain = 1.0f - gains.mix;

        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;
        const std::array<float, 2> inputs { inputL, inputR };
        std::array<float, 2> outputs {};

        for (int channel = 0; channel < 2; ++channel) {
            const auto ch = static_cast<std::size_t>(channel);
            auto& phase = lfoPhase[ch];
            phase += lfoIncrement;

            if (phase > kTwoPi)
                phase -= kTwoPi;

            float s;
            float c;
            if (channel == 0 || ! sharedPhase) {
                const double nc = lfoOscC[ch] * stepC - lfoOscS[ch] * stepS;
                const double ns = lfoOscS[ch] * stepC + lfoOscC[ch] * stepS;
                lfoOscC[ch] = nc;
                lfoOscS[ch] = ns;
                s = static_cast<float>(ns);
                c = static_cast<float>(nc);
            } else {
                lfoOscC[1] = lfoOscC[0];
                lfoOscS[1] = lfoOscS[0];
                s = static_cast<float>(lfoOscS[0]);
                c = static_cast<float>(lfoOscC[0]);
            }

            if (channel == 1 && channelOffset != 0.0f) {
                const float rs = s * cosOff + c * sinOff;
                const float rc = c * cosOff - s * sinOff;
                s = rs;
                c = rc;
            }

            float wet;
            if (tapCount == 2) {
                wet = readModLine(channel, baseDelay + depthSamples * s) * tapGains[0]
                      + readModLine(channel, baseDelay - depthSamples * s) * tapGains[1];
            } else {
                const float s1 = -0.5f * s + kHalfSqrt3 * c;
                const float s2 = -0.5f * s - kHalfSqrt3 * c;
                wet = readModLine(channel, baseDelay + depthSamples * s) * tapGains[0]
                      + readModLine(channel, baseDelay + depthSamples * s1) * tapGains[1]
                      + readModLine(channel, baseDelay + depthSamples * s2) * tapGains[2];
            }

            // Warmth: one pole low pass on the wet path.
            auto& toneState = warmthState[ch];
            toneState += warmthCoeff * (wet - toneState);
            wet = toneState;

            feedbackState[ch] = wet;

            const float writeValue = inputs[ch] + feedback * feedbackState[ch];
            writeModLine(channel, juce::jlimit(-4.0f, 4.0f, writeValue));

            outputs[ch] = wet;
        }

        if ((++oscRenormCounter & 0xFFFFu) == 0u) {
            for (std::size_t ch = 0; ch < 2; ++ch) {
                const double inv = 1.0 / std::sqrt(lfoOscC[ch] * lfoOscC[ch] + lfoOscS[ch] * lfoOscS[ch]);
                lfoOscC[ch] *= inv;
                lfoOscS[ch] *= inv;
            }
        }

        modWritePos = (modWritePos + 1) & modMask;

        left[n] = inputL * dryGain + outputs[0] * gains.mix;

        if (right != nullptr)
            right[n] = inputR * dryGain + outputs[1] * gains.mix;
    }
}

void StudioModulationPlugin::processPhaser(float* left, float* right, int numSamples, float rateHz,
                                           const GainValues& targets, float stereoPhaseDeg,
                                           float warmthOctave) noexcept
{
    const float lfoIncrement = kTwoPi * rateHz / static_cast<float>(audioSampleRate);
    const float channelOffset = stereoPhaseDeg * kPi / 180.0f;
    const bool shareCoeff = (channelOffset == 0.0f && lfoPhase[0] == lfoPhase[1]);
    constexpr int kControlInterval = 8;

    if (lastMode != 2) {
        phaserSamplesUntilUpdate = 0;
        lastMode = 2;
    }

    for (int n = 0; n < numSamples; ++n) {
        const GainValues gains = stepGains(targets);
        const float warmthCoeff = stepWarmth(warmthOctave);
        const float sweepOctaves = 0.5f + gains.depth * 3.0f;
        const float feedback = gains.feedback * 0.9f;
        const float dryGain = 1.0f - gains.mix;

        for (int channel = 0; channel < 2; ++channel) {
            auto& phase = lfoPhase[static_cast<std::size_t>(channel)];
            phase += lfoIncrement;

            if (phase > kTwoPi)
                phase -= kTwoPi;
        }

        if (phaserSamplesUntilUpdate <= 0) {
            for (int channel = 0; channel < 2; ++channel) {
                const auto ch = static_cast<std::size_t>(channel);
                if (channel == 1 && shareCoeff) {
                    phaserCoeffCurrent[1] = phaserCoeffCurrent[0];
                    phaserCoeffStep[1] = phaserCoeffStep[0];
                } else {
                    const float basePhase = lfoPhase[ch] + channelOffset * static_cast<float>(channel);
                    const PhaserRamp ramp = makePhaserRamp(basePhase, lfoIncrement, sweepOctaves,
                                                           audioSampleRate);
                    phaserCoeffCurrent[ch] = ramp.start;
                    phaserCoeffStep[ch] = ramp.step;
                }
            }
            phaserSamplesUntilUpdate = kControlInterval;
        }
        --phaserSamplesUntilUpdate;

        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;
        const std::array<float, 2> inputs { inputL, inputR };
        std::array<float, 2> outputs {};

        for (int channel = 0; channel < 2; ++channel) {
            const auto ch = static_cast<std::size_t>(channel);
            const float coefficient = phaserCoeffCurrent[ch];
            phaserCoeffCurrent[ch] += phaserCoeffStep[ch];

            float value = inputs[ch] + phaserFeedback[ch] * feedback;
            auto& stages = phaserState[ch];

            for (int stage = 0; stage < kNumPhaserStages; ++stage) {
                auto& stageState = stages[static_cast<std::size_t>(stage)];
                const float output = coefficient * value + stageState;
                stageState = value - coefficient * output;
                value = output;
            }

            auto& toneState = warmthState[ch];
            toneState += warmthCoeff * (value - toneState);
            value = toneState;

            phaserFeedback[ch] = value;
            outputs[ch] = value;
        }

        left[n] = inputL * dryGain + outputs[0] * gains.mix;

        if (right != nullptr)
            right[n] = inputR * dryGain + outputs[1] * gains.mix;
    }
}

void StudioModulationPlugin::processTremolo(float* left, float* right, int numSamples, float rateHz,
                                            const GainValues& targets, float stereoPhaseDeg,
                                            float warmthOctave) noexcept
{
    const float lfoIncrement = kTwoPi * rateHz / static_cast<float>(audioSampleRate);
    const float channelOffset = stereoPhaseDeg * kPi / 180.0f;
    if (rateHz != lastLfoRateHz) {
        lastLfoRateHz = rateHz;
        const double dInc = static_cast<double>(lfoIncrement);
        cachedStepC = std::cos(dInc);
        cachedStepS = std::sin(dInc);
    }
    if (stereoPhaseDeg != lastStereoPhaseDeg) {
        lastStereoPhaseDeg = stereoPhaseDeg;
        cachedCosOff = std::cos(channelOffset);
        cachedSinOff = std::sin(channelOffset);
    }
    if (lastMode != 3) {
        tremoloOscC = std::cos(static_cast<double>(tremoloPhase));
        tremoloOscS = std::sin(static_cast<double>(tremoloPhase));
        lastMode = 3;
    }
    const double stepC = cachedStepC;
    const double stepS = cachedStepS;
    const float cosOff = cachedCosOff;
    const float sinOff = cachedSinOff;

    for (int n = 0; n < numSamples; ++n) {
        const GainValues gains = stepGains(targets);
        const float warmthCoeff = stepWarmth(warmthOctave);
        const float dryGain = 1.0f - gains.mix;

        tremoloPhase += lfoIncrement;

        if (tremoloPhase > kTwoPi)
            tremoloPhase -= kTwoPi;

        const double nc = tremoloOscC * stepC - tremoloOscS * stepS;
        const double ns = tremoloOscS * stepC + tremoloOscC * stepS;
        tremoloOscC = nc;
        tremoloOscS = ns;
        if ((++oscRenormCounter & 0xFFFFu) == 0u) {
            const double inv = 1.0 / std::sqrt(tremoloOscC * tremoloOscC + tremoloOscS * tremoloOscS);
            tremoloOscC *= inv;
            tremoloOscS *= inv;
        }
        const float s0 = static_cast<float>(ns);
        const float c0 = static_cast<float>(nc);

        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;
        const std::array<float, 2> inputs { inputL, inputR };
        std::array<float, 2> outputs {};

        for (int channel = 0; channel < 2; ++channel) {
            const float s = (channel == 1 && channelOffset != 0.0f)
                                ? (s0 * cosOff + c0 * sinOff)
                                : s0;

            // Optical sine blended with its third harmonic: sin(3t) = 3 sin(t) - 4 sin^3(t).
            const float sin3 = s * (3.0f - 4.0f * s * s);
            const float shape = 0.72f * s + 0.28f * sin3;
            const float modulation = 0.5f + 0.5f * shape;
            const float gain = 1.0f - gains.depth * (1.0f - modulation);

            auto& toneState = warmthState[static_cast<std::size_t>(channel)];
            toneState += warmthCoeff * (inputs[static_cast<std::size_t>(channel)] - toneState);
            outputs[static_cast<std::size_t>(channel)] = toneState * gain;
        }

        left[n] = inputL * dryGain + outputs[0] * gains.mix;

        if (right != nullptr)
            right[n] = inputR * dryGain + outputs[1] * gains.mix;
    }
}

//==============================================================================
void StudioModulationPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    const bool enabled = isEnabled();
    if (bypassCrossfade.shouldSkip(enabled))
        return;

    // Back from a full bypass: the skipped blocks froze this effect on audio from before it, so start clean.
    if (bypassCrossfade.takeResumeAfterBypass(enabled)) {
        reset();
        bypassCrossfade.startFadeIn();
    }

    juce::ScopedNoDenormals noDenormals;

    if (modLine[0].empty())
        return;

    auto& buffer = *fc.destBuffer;
    const int numChannels = juce::jmin(2, buffer.getNumChannels());
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    const auto value = [](const te::AutomatableParameter::Ptr& parameter, float fallback) {
        return parameter != nullptr ? parameter->getCurrentValue() : fallback;
    };

    const int mode = juce::jlimit(0, kNumModes - 1, juce::roundToInt(value(modeParam, 0.0f)));

    // A synced rate follows the edit tempo at the block's start, as the LFO modifier does.
    if (value(syncParam, 0.0f) >= 0.5f) {
        tempoPosition.set (fc.editTime.getStart());
        setTempoBpm (tempoPosition.getTempo());
    }

    const float rateHz = effectiveRateHz(value(rateParam, 0.8f), value(syncParam, 0.0f),
                                         value(syncDivisionParam, 0.0f));
    const float stereoPhase = juce::jlimit(0.0f, 180.0f, value(stereoPhaseParam, 90.0f));
    const GainValues targets = readGainTargets();
    const float warmthOctave = warmthTargetOctave();

    processedBlocks.fetch_add(1, std::memory_order_relaxed);

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    switch (mode) {
        case 2:
            processPhaser(left, right, numSamples, rateHz, targets, stereoPhase, warmthOctave);
            break;
        case 3:
            processTremolo(left, right, numSamples, rateHz, targets, stereoPhase, warmthOctave);
            break;
        case 1:
            processChorus(left, right, numSamples, 1, rateHz, targets, stereoPhase, warmthOctave);
            break;
        case 0:
        default:
            processChorus(left, right, numSamples, 0, rateHz, targets, stereoPhase, warmthOctave);
            break;
    }

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

} // namespace kantus
