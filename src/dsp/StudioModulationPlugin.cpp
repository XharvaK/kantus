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
    resetState();
}

void StudioModulationPlugin::deinitialise()
{
    resetState();
}

void StudioModulationPlugin::prepareBuffers()
{
    const int size = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxModDelaySeconds * audioSampleRate)) + 8);

    for (auto& line : modLine)
        line.assign(static_cast<std::size_t>(size), 0.0f);

    modMask = size - 1;
    modWritePos = 0;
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
}

void StudioModulationPlugin::reset()
{
    if (! modLine[0].empty())
        resetState();
}

//==============================================================================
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
                                           float rateHz, float depthNorm, float feedbackNorm,
                                           float stereoPhaseDeg, float mix,
                                           float warmthCoeff) noexcept
{
    const bool ensemble = mode == 1;
    const int tapCount = ensemble ? 3 : 2;
    const float baseDelay = (ensemble ? 0.014f : 0.009f) * static_cast<float>(audioSampleRate);
    const float depthSamples = depthNorm * (ensemble ? 0.008f : 0.004f) * static_cast<float>(audioSampleRate);
    const float lfoIncrement = kTwoPi * rateHz / static_cast<float>(audioSampleRate);
    const float channelOffset = stereoPhaseDeg * kPi / 180.0f;
    const float feedback = feedbackNorm * 0.9f;
    const float dryGain = 1.0f - mix;

    std::array<float, 3> tapGains {};

    if (ensemble) {
        tapGains = { 0.50f, 0.30f, 0.20f };
    } else {
        tapGains = { 0.65f, 0.35f, 0.0f };
    }

    for (int n = 0; n < numSamples; ++n) {
        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;
        const std::array<float, 2> inputs { inputL, inputR };
        std::array<float, 2> outputs {};

        for (int channel = 0; channel < 2; ++channel) {
            auto& phase = lfoPhase[static_cast<std::size_t>(channel)];
            phase += lfoIncrement;

            if (phase > kTwoPi)
                phase -= kTwoPi;

            const float channelPhase = phase + channelOffset * static_cast<float>(channel);
            float wet = 0.0f;

            for (int tap = 0; tap < tapCount; ++tap) {
                const float tapPhase = channelPhase + kTwoPi * static_cast<float>(tap) / static_cast<float>(tapCount);
                const float delay = baseDelay + depthSamples * std::sin(tapPhase);
                wet += readModLine(channel, delay) * tapGains[static_cast<std::size_t>(tap)];
            }

            // Warmth: one pole low pass on the wet path.
            auto& toneState = warmthState[static_cast<std::size_t>(channel)];
            toneState += warmthCoeff * (wet - toneState);
            wet = toneState;

            feedbackState[static_cast<std::size_t>(channel)] = wet;

            const float writeValue = inputs[static_cast<std::size_t>(channel)]
                                     + feedback * feedbackState[static_cast<std::size_t>(channel)];
            writeModLine(channel, juce::jlimit(-4.0f, 4.0f, writeValue));

            outputs[static_cast<std::size_t>(channel)] = wet;
        }

        modWritePos = (modWritePos + 1) & modMask;

        left[n] = inputL * dryGain + outputs[0] * mix;

        if (right != nullptr)
            right[n] = inputR * dryGain + outputs[1] * mix;
    }
}

void StudioModulationPlugin::processPhaser(float* left, float* right, int numSamples, float rateHz,
                                           float depthNorm, float feedbackNorm, float stereoPhaseDeg,
                                           float mix, float warmthCoeff) noexcept
{
    const float lfoIncrement = kTwoPi * rateHz / static_cast<float>(audioSampleRate);
    const float channelOffset = stereoPhaseDeg * kPi / 180.0f;
    const float sweepOctaves = 0.5f + depthNorm * 3.0f;
    const float feedback = feedbackNorm * 0.9f;
    const float dryGain = 1.0f - mix;
    const float sampleRateHz = static_cast<float>(audioSampleRate);

    for (int n = 0; n < numSamples; ++n) {
        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;
        const std::array<float, 2> inputs { inputL, inputR };
        std::array<float, 2> outputs {};

        for (int channel = 0; channel < 2; ++channel) {
            auto& phase = lfoPhase[static_cast<std::size_t>(channel)];
            phase += lfoIncrement;

            if (phase > kTwoPi)
                phase -= kTwoPi;

            const float lfo = 0.5f + 0.5f * std::sin(phase + channelOffset * static_cast<float>(channel));
            const float centre = 420.0f * std::pow(2.0f, lfo * sweepOctaves);
            const float clamped = juce::jlimit(40.0f, sampleRateHz * 0.45f, centre);
            const float tangent = std::tan(kPi * clamped / sampleRateHz);
            const float coefficient = (tangent - 1.0f) / (tangent + 1.0f);

            float value = inputs[static_cast<std::size_t>(channel)]
                          + phaserFeedback[static_cast<std::size_t>(channel)] * feedback;
            auto& stages = phaserState[static_cast<std::size_t>(channel)];

            for (int stage = 0; stage < kNumPhaserStages; ++stage) {
                auto& stageState = stages[static_cast<std::size_t>(stage)];
                const float output = coefficient * value + stageState;
                stageState = value - coefficient * output;
                value = output;
            }

            auto& toneState = warmthState[static_cast<std::size_t>(channel)];
            toneState += warmthCoeff * (value - toneState);
            value = toneState;

            phaserFeedback[static_cast<std::size_t>(channel)] = value;
            outputs[static_cast<std::size_t>(channel)] = value;
        }

        left[n] = inputL * dryGain + outputs[0] * mix;

        if (right != nullptr)
            right[n] = inputR * dryGain + outputs[1] * mix;
    }
}

void StudioModulationPlugin::processTremolo(float* left, float* right, int numSamples, float rateHz,
                                            float depthNorm, float stereoPhaseDeg, float mix,
                                            float warmthCoeff) noexcept
{
    const float lfoIncrement = kTwoPi * rateHz / static_cast<float>(audioSampleRate);
    const float channelOffset = stereoPhaseDeg * kPi / 180.0f;
    const float dryGain = 1.0f - mix;

    for (int n = 0; n < numSamples; ++n) {
        tremoloPhase += lfoIncrement;

        if (tremoloPhase > kTwoPi)
            tremoloPhase -= kTwoPi;

        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;
        const std::array<float, 2> inputs { inputL, inputR };
        std::array<float, 2> outputs {};

        for (int channel = 0; channel < 2; ++channel) {
            const float theta = tremoloPhase + channelOffset * static_cast<float>(channel);

            // Optical sine blended with its third harmonic: the harmonic mode of
            // a vintage amp tremolo.
            const float shape = 0.72f * std::sin(theta) + 0.28f * std::sin(3.0f * theta);
            const float modulation = 0.5f + 0.5f * shape;
            const float gain = 1.0f - depthNorm * (1.0f - modulation);

            auto& toneState = warmthState[static_cast<std::size_t>(channel)];
            toneState += warmthCoeff * (inputs[static_cast<std::size_t>(channel)] - toneState);
            outputs[static_cast<std::size_t>(channel)] = toneState * gain;
        }

        left[n] = inputL * dryGain + outputs[0] * mix;

        if (right != nullptr)
            right[n] = inputR * dryGain + outputs[1] * mix;
    }
}

//==============================================================================
void StudioModulationPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    if (! isEnabled())
        return;

    juce::ScopedNoDenormals noDenormals;

    if (modLine[0].empty())
        return;

    auto& buffer = *fc.destBuffer;
    const int numChannels = juce::jmin(2, buffer.getNumChannels());
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    const auto value = [](const te::AutomatableParameter::Ptr& parameter, float fallback) {
        return parameter != nullptr ? parameter->getCurrentValue() : fallback;
    };

    const int mode = juce::jlimit(0, kNumModes - 1, juce::roundToInt(value(modeParam, 0.0f)));
    // A synced modulation rate follows the edit tempo read at the block start, before computing rateHz.
    if (value(syncParam, 0.0f) >= 0.5f)
        setTempoBpm(edit.tempoSequence.getInternalSequence().getBpmAt(fc.editTime.getStart()));

    const float rateHz = effectiveRateHz(value(rateParam, 0.8f), value(syncParam, 0.0f),
                                         value(syncDivisionParam, 0.0f));
    const float depth = juce::jlimit(0.0f, 1.0f, value(depthParam, 45.0f) / 100.0f);
    const float feedback = juce::jlimit(0.0f, 0.9f, value(feedbackParam, 15.0f) / 100.0f);
    const float warmth = juce::jlimit(0.0f, 1.0f, value(warmthParam, 35.0f) / 100.0f);
    const float stereoPhase = juce::jlimit(0.0f, 180.0f, value(stereoPhaseParam, 90.0f));
    const float mix = juce::jlimit(0.0f, 1.0f, value(mixParam, 50.0f) / 100.0f);

    processedBlocks.fetch_add(1, std::memory_order_relaxed);

    // Warmth closes the tone filter; 0 % is open, 100 % is dark.
    const float warmthCutoff = 18000.0f * std::pow(0.08f, warmth);
    const float warmthCoeff = coefficientForCutoff(warmthCutoff, audioSampleRate);

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    switch (mode) {
        case 2:
            processPhaser(left, right, numSamples, rateHz, depth, feedback, stereoPhase, mix, warmthCoeff);
            break;
        case 3:
            processTremolo(left, right, numSamples, rateHz, depth, stereoPhase, mix, warmthCoeff);
            break;
        case 1:
            processChorus(left, right, numSamples, 1, rateHz, depth, feedback, stereoPhase, mix,
                          warmthCoeff);
            break;
        case 0:
        default:
            processChorus(left, right, numSamples, 0, rateHz, depth, feedback, stereoPhase, mix,
                          warmthCoeff);
            break;
    }
}

} // namespace kantus
