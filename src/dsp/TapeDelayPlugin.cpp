#include "dsp/TapeDelayPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kSyncDivisionId { "syncDivision" };
const juce::Identifier kTimeId { "timeMs" };
const juce::Identifier kFeedbackId { "feedback" };
const juce::Identifier kLowCutId { "lowCutHz" };
const juce::Identifier kHighCutId { "highCutHz" };
const juce::Identifier kPingPongId { "pingPong" };
const juce::Identifier kWowId { "wowFlutter" };
const juce::Identifier kDuckingId { "ducking" };
const juce::Identifier kSaturationId { "saturation" };
const juce::Identifier kMixId { "mix" };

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

/** Beats per division, aligned with getSyncDivisionNames(). Index 0 is Free. */
const double kDivisionBeats[] = {
    0.0,
    0.25,          // 1/16
    1.0 / 3.0,     // 1/8T
    0.5,           // 1/8
    0.75,          // 1/8D
    2.0 / 3.0,     // 1/4T
    1.0,           // 1/4
    1.5,           // 1/4D
    2.0            // 1/2
};

float coefficientForCutoff(float cutoffHz, double sampleRate) noexcept
{
    if (cutoffHz <= 0.0f || sampleRate <= 0.0)
        return 0.0f;

    const double bounded = juce::jlimit(1.0, sampleRate * 0.49, static_cast<double>(cutoffHz));
    return 1.0f - std::exp(static_cast<float>(-kTwoPi * bounded / sampleRate));
}

int nextPowerOfTwo(int value) noexcept
{
    int size = 4;

    while (size < value)
        size <<= 1;

    return size;
}

/** ln(cosh x) without overflow: |x| + ln(1 + e^(-2|x|)) - ln 2. Adapted from DSP for Vibecoders
    (github.com/georgi/dsp-for-vibecoders), MIT */
inline double lnCoshD(double x) noexcept
{
    const double ax = std::abs(x);
    // Below |x| = 0.01 the two ln 2 terms cancel and lose digits, which the ADAA quotient would
    // divide by a tiny step; the Taylor series ln cosh x = x^2/2 - x^4/12 + x^6/45 is exact there.
    if (ax < 1.0e-2) {
        const double x2 = x * x;
        return x2 * (0.5 - x2 * (1.0 / 12.0 - x2 / 45.0));
    }
    return ax + std::log1p(std::exp(-2.0 * ax)) - 0.693147180559945309417;
}

} // namespace

const char* TapeDelayPlugin::xmlTypeName = "kantusTapeDelay";

juce::ValueTree TapeDelayPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray TapeDelayPlugin::getSyncDivisionNames()
{
    return { "Free", "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" };
}

double TapeDelayPlugin::divisionSeconds(int division, double bpm) noexcept
{
    if (division <= kFreeDivision || division >= kNumDivisions || bpm <= 0.0)
        return 0.0;

    return kDivisionBeats[division] * 60.0 / bpm;
}

//==============================================================================
TapeDelayPlugin::TapeDelayPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    const auto divisionToString = [](float value) {
        return getSyncDivisionNames()[juce::jlimit(0, kNumDivisions - 1, juce::roundToInt(value))];
    };
    const auto divisionFromString = [](const juce::String& text) {
        const int index = getSyncDivisionNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };

    const auto formatMs = [](float value) { return juce::String(value, 1) + " ms"; };
    const auto formatPercent = [](float value) { return juce::String(juce::roundToInt(value)) + " %"; };
    const auto formatHz = [](float value) {
        return value >= 1000.0f ? juce::String(value / 1000.0f, 1) + " kHz"
                                : juce::String(juce::roundToInt(value)) + " Hz";
    };
    const auto formatOnOff = [](float value) { return value >= 0.5f ? juce::String("Ping-Pong")
                                                                     : juce::String("Straight"); };

    syncDivisionValue.referTo(state, kSyncDivisionId, um, 6.0f);
    syncDivisionParam = addParam("syncDivision", "Sync", juce::NormalisableRange<float> { 0.0f, 8.0f, 1.0f },
                                 divisionToString, divisionFromString);
    syncDivisionParam->attachToCurrentValue(syncDivisionValue);

    timeValue.referTo(state, kTimeId, um, 375.0f);
    timeParam = addParam("timeMs", "Time", juce::NormalisableRange<float> { 1.0f, 2000.0f, 1.0f },
                         formatMs,
                         [](const juce::String& text) { return juce::jlimit(1.0f, 2000.0f, text.getFloatValue()); });
    timeParam->attachToCurrentValue(timeValue);

    feedbackValue.referTo(state, kFeedbackId, um, 40.0f);
    feedbackParam = addParam("feedback", "Feedback", juce::NormalisableRange<float> { 0.0f, 96.0f, 0.5f },
                             formatPercent,
                             [](const juce::String& text) { return juce::jlimit(0.0f, 96.0f, text.getFloatValue()); });
    feedbackParam->attachToCurrentValue(feedbackValue);

    lowCutValue.referTo(state, kLowCutId, um, 120.0f);
    lowCutParam = addParam("lowCutHz", "Low Cut", juce::NormalisableRange<float> { 20.0f, 2000.0f, 1.0f },
                           formatHz,
                           [](const juce::String& text) { return juce::jlimit(20.0f, 2000.0f, text.getFloatValue()); });
    lowCutParam->attachToCurrentValue(lowCutValue);

    highCutValue.referTo(state, kHighCutId, um, 9000.0f);
    highCutParam = addParam("highCutHz", "High Cut", juce::NormalisableRange<float> { 1000.0f, 20000.0f, 1.0f },
                            formatHz,
                            [](const juce::String& text) { return juce::jlimit(1000.0f, 20000.0f, text.getFloatValue()); });
    highCutParam->attachToCurrentValue(highCutValue);

    pingPongValue.referTo(state, kPingPongId, um, 0.0f);
    pingPongParam = addParam("pingPong", "Routing", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                             formatOnOff,
                             [](const juce::String& text) { return text.containsIgnoreCase("ping") ? 1.0f : 0.0f; });
    pingPongParam->attachToCurrentValue(pingPongValue);

    wowValue.referTo(state, kWowId, um, 20.0f);
    wowParam = addParam("wowFlutter", "Wow & Flutter", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                        formatPercent,
                        [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    wowParam->attachToCurrentValue(wowValue);

    duckingValue.referTo(state, kDuckingId, um, 0.0f);
    duckingParam = addParam("ducking", "Ducking", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                            formatPercent,
                            [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    duckingParam->attachToCurrentValue(duckingValue);

    saturationValue.referTo(state, kSaturationId, um, 25.0f);
    saturationParam = addParam("saturation", "Saturation", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                               formatPercent,
                               [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    saturationParam->attachToCurrentValue(saturationValue);

    mixValue.referTo(state, kMixId, um, 30.0f);
    mixParam = addParam("mix", "Mix", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                        formatPercent,
                        [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    mixParam->attachToCurrentValue(mixValue);
}

TapeDelayPlugin::~TapeDelayPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

//==============================================================================
void TapeDelayPlugin::setTempoBpm(double bpm) noexcept
{
    tempoBpm.store(std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0,
                   std::memory_order_relaxed);
}

double TapeDelayPlugin::getTailLength() const
{
    return static_cast<double>(kMaxDelaySeconds) + 2.0;
}

//==============================================================================
void TapeDelayPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    preparedBlockSize = juce::jmax(32, info.blockSizeSamples);

    cutoffSmoothingCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(kCutoffSmoothingSeconds * audioSampleRate));
    delaySmoothingCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.08 * audioSampleRate));
    gainSmoothingCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(kGainSmoothingSeconds * audioSampleRate));
    envelopeAttackCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.004 * audioSampleRate));
    envelopeReleaseCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.180 * audioSampleRate));
    duckSmoothingCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.030 * audioSampleRate));
    const double wowIncrement = static_cast<double>(kTwoPi * 0.63f / static_cast<float>(audioSampleRate));
    const double flutterIncrement = static_cast<double>(kTwoPi * 6.3f / static_cast<float>(audioSampleRate));
    wowStepC = std::cos(wowIncrement);
    wowStepS = std::sin(wowIncrement);
    flutterStepC = std::cos(flutterIncrement);
    flutterStepS = std::sin(flutterIncrement);
    wowOffC = std::cos(1.9f);
    wowOffS = std::sin(1.9f);
    flutterOffC = std::cos(0.7f);
    flutterOffS = std::sin(0.7f);
    lastLowCutHz = -1.0f;
    lastHighCutHz = -1.0f;

    prepareBuffers();
    bypassCrossfade.prepare(audioSampleRate, preparedBlockSize);
    resetState();
    bypassCrossfade.reset(isEnabled());
}

void TapeDelayPlugin::deinitialise()
{
    resetState();
    bypassCrossfade.reset(isEnabled());
}

void TapeDelayPlugin::prepareBuffers()
{
    const int size = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxDelaySeconds * audioSampleRate)) + 8);

    for (auto& line : delayLine) {
        line.assign(static_cast<std::size_t>(size), 0.0f);
    }

    delayMask = size - 1;
    writePos = 0;
}

void TapeDelayPlugin::resetState() noexcept
{
    for (auto& line : delayLine)
        std::fill(line.begin(), line.end(), 0.0f);

    writePos = 0;

    for (auto& channel : channelState) {
        channel = ChannelState {};
    }

    wowC = 1.0;
    wowS = 0.0;
    flutterC = 1.0;
    flutterS = 0.0;
    oscRenormCounter = 0u;

    smoothedDelaySamples = targetDelaySamples();
    duckGain = 1.0f;
    envelopeFollower = 0.0f;
    smoothedGains = readGainTargets();

    // Cutoffs snap to their current settings, as the gains do.
    smoothedLowCutOctave = cutoffOctave(currentParamValue(lowCutParam, 120.0f));
    smoothedHighCutOctave = cutoffOctave(currentParamValue(highCutParam, 9000.0f));
    highPassCoeff = coefficientForCutoff(std::exp2(smoothedLowCutOctave), audioSampleRate);
    lowPassCoeff = coefficientForCutoff(std::exp2(smoothedHighCutOctave), audioSampleRate);
}

void TapeDelayPlugin::reset()
{
    if (! delayLine[0].empty())
        resetState();
    bypassCrossfade.reset(isEnabled());
}

//==============================================================================
float TapeDelayPlugin::targetDelaySamples() const noexcept
{
    const int division = syncDivisionParam != nullptr
                             ? juce::jlimit(0, kNumDivisions - 1, juce::roundToInt(syncDivisionParam->getCurrentValue()))
                             : kFreeDivision;

    double seconds = 0.0;

    if (division == kFreeDivision)
        seconds = (timeParam != nullptr ? timeParam->getCurrentValue() : 375.0f) / 1000.0;
    else
        seconds = divisionSeconds(division, getTempoBpm());

    const float maxSamples = juce::jmax(2.0f, kMaxDelaySeconds * static_cast<float>(audioSampleRate));
    return juce::jlimit(1.0f, maxSamples, static_cast<float>(seconds) * static_cast<float>(audioSampleRate));
}

TapeDelayPlugin::GainValues TapeDelayPlugin::readGainTargets() const noexcept
{
    GainValues targets;
    targets.feedback = juce::jlimit(0.0f, kMaxFeedback, currentParamValue(feedbackParam, 40.0f) / 100.0f);
    targets.ducking = juce::jlimit(0.0f, 1.0f, currentParamValue(duckingParam, 0.0f) / 100.0f);
    targets.saturation = juce::jlimit(0.0f, 1.0f, currentParamValue(saturationParam, 25.0f) / 100.0f);
    targets.mix = juce::jlimit(0.0f, 1.0f, currentParamValue(mixParam, 30.0f) / 100.0f);
    return targets;
}

float TapeDelayPlugin::readDelay(const std::vector<float>& buffer, float delaySamples) const noexcept
{
    if (buffer.empty())
        return 0.0f;

    const int size = delayMask + 1;
    float readPos = static_cast<float>(writePos) - juce::jlimit(1.0f, static_cast<float>(delayMask - 2), delaySamples);

    // The delay is clamped below the buffer size, so a single wrap is always enough.
    if (readPos < 0.0f)
        readPos += static_cast<float>(size);

    while (readPos >= static_cast<float>(size))
        readPos -= static_cast<float>(size);

    const int index = static_cast<int>(readPos);
    const float fraction = readPos - static_cast<float>(index);
    const float first = buffer[static_cast<std::size_t>(index)];
    const float second = buffer[static_cast<std::size_t>((index + 1) & delayMask)];

    return first + fraction * (second - first);
}

void TapeDelayPlugin::writeDelay(std::vector<float>& buffer, float value) noexcept
{
    if (! buffer.empty())
        buffer[static_cast<std::size_t>(writePos)] = value;
}

float TapeDelayPlugin::processSaturator(ChannelState& state, float value, float amount) noexcept
{
    if (amount <= 0.0f) {
        state.satPrevInput = value;
        state.satPrevValid = true;
        state.satPrevFValid = false;
        return value;
    }

    // First-order antiderivative anti-aliasing (ADAA1) on tanh: the average of tanh over the
    // segment from the previous input to this one, with the midpoint fallback for tiny steps.
    // Adapted from DSP for Vibecoders (github.com/georgi/dsp-for-vibecoders), MIT
    const double u1 = static_cast<double>(value);
    const double f1 = lnCoshD(u1);
    float saturated;
    if (!state.satPrevValid) {
        saturated = std::tanh(value);
    } else {
        const double u0 = static_cast<double>(state.satPrevInput);
        const double du = u1 - u0;
        if (std::abs(du) < 1.0e-5) {
            saturated = std::tanh(0.5f * (state.satPrevInput + value));
        } else {
            const double f0 = state.satPrevFValid ? state.satPrevF : lnCoshD(u0);
            saturated = static_cast<float>((f1 - f0) / du);
        }
    }

    state.satPrevInput = value;
    state.satPrevF = f1;
    state.satPrevValid = true;
    state.satPrevFValid = true;
    return value * (1.0f - amount) + saturated * amount;
}

void TapeDelayPlugin::runSaturatorForTest(const float* input, float* output, int numSamples, float amount) noexcept
{
    if (input == nullptr || output == nullptr || numSamples <= 0)
        return;

    ChannelState state;
    for (int i = 0; i < numSamples; ++i)
        output[i] = processSaturator(state, input[i], amount);
}

//==============================================================================
void TapeDelayPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void TapeDelayPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, syncDivisionValue, timeValue, feedbackValue, lowCutValue, highCutValue,
                                     pingPongValue, wowValue, duckingValue, saturationValue, mixValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

//==============================================================================
void TapeDelayPlugin::applyToBuffer(const te::PluginRenderContext& fc)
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

    if (delayLine[0].empty())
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

    const GainValues targets = readGainTargets();
    const bool pingPong = value(pingPongParam, 0.0f) >= 0.5f;
    const float wowAmount = juce::jlimit(0.0f, 1.0f, value(wowParam, 20.0f) / 100.0f);

    // Cutoffs glide in octaves over 20 ms. Their coefficients are recomputed in the sample loop only
    // while a cutoff is still moving.
    const float cutoffSmoothing = cutoffSmoothingCoeff;
    const float lowCutHz = value(lowCutParam, 120.0f);
    if (lowCutHz != lastLowCutHz) {
        lastLowCutHz = lowCutHz;
        cachedLowCutTargetOctave = cutoffOctave(lowCutHz);
    }
    const float highCutHz = value(highCutParam, 9000.0f);
    if (highCutHz != lastHighCutHz) {
        lastHighCutHz = highCutHz;
        cachedHighCutTargetOctave = cutoffOctave(highCutHz);
    }
    const float lowCutTargetOctave = cachedLowCutTargetOctave;
    const float highCutTargetOctave = cachedHighCutTargetOctave;

    // Tempo-synced divisions follow the edit tempo at the block start, as the LFO modifier does.
    if (syncDivisionParam != nullptr && juce::roundToInt(syncDivisionParam->getCurrentValue()) > kFreeDivision) {
        tempoPosition.set (fc.editTime.getStart());
        setTempoBpm (tempoPosition.getTempo());
    }

    const float target = targetDelaySamples();
    const float smoothingCoeff = delaySmoothingCoeff;
    const float gainSmoothing = gainSmoothingCoeff;
    const float wowDepth = wowAmount * 0.0035f * static_cast<float>(audioSampleRate);
    const float envelopeAttack = envelopeAttackCoeff;
    const float envelopeRelease = envelopeReleaseCoeff;
    const float duckSmoothing = duckSmoothingCoeff;
    const bool hasWow = wowDepth > 1.0e-6f;
    const float flutterDepth = wowDepth * 0.22f;

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    for (int n = 0; n < numSamples; ++n) {
        const float inputL = left[n];
        const float inputR = right != nullptr ? right[n] : inputL;

        // Per-sample smoothing: the delay time glides with the tape constant, and the gain-like
        // values glide over 10 ms toward this block's targets.
        smoothedDelaySamples += smoothingCoeff * (target - smoothedDelaySamples);
        smoothedGains.feedback = glideToward(smoothedGains.feedback, targets.feedback, gainSmoothing);
        smoothedGains.ducking = glideToward(smoothedGains.ducking, targets.ducking, gainSmoothing);
        smoothedGains.saturation = glideToward(smoothedGains.saturation, targets.saturation, gainSmoothing);
        smoothedGains.mix = glideToward(smoothedGains.mix, targets.mix, gainSmoothing);

        if (smoothedLowCutOctave != lowCutTargetOctave) {
            smoothedLowCutOctave = glideToward(smoothedLowCutOctave, lowCutTargetOctave, cutoffSmoothing);
            highPassCoeff = coefficientForCutoff(std::exp2(smoothedLowCutOctave), audioSampleRate);
        }

        if (smoothedHighCutOctave != highCutTargetOctave) {
            smoothedHighCutOctave = glideToward(smoothedHighCutOctave, highCutTargetOctave, cutoffSmoothing);
            lowPassCoeff = coefficientForCutoff(std::exp2(smoothedHighCutOctave), audioSampleRate);
        }

        // Wow and flutter: two low frequency oscillators per channel (skipped when wowDepth is zero).
        auto& stateL = channelState[0];
        auto& stateR = channelState[1];

        float wowL = 0.0f;
        float wowR = 0.0f;
        if (hasWow) {
            const double nwc = wowC * wowStepC - wowS * wowStepS;
            const double nws = wowS * wowStepC + wowC * wowStepS;
            wowC = nwc;
            wowS = nws;
            const double nfc = flutterC * flutterStepC - flutterS * flutterStepS;
            const double nfs = flutterS * flutterStepC + flutterC * flutterStepS;
            flutterC = nfc;
            flutterS = nfs;

            if ((++oscRenormCounter & 0xFFFFu) == 0u) {
                const double wowInv = 1.0 / std::sqrt(wowC * wowC + wowS * wowS);
                wowC *= wowInv;
                wowS *= wowInv;
                const double flutterInv = 1.0 / std::sqrt(flutterC * flutterC + flutterS * flutterS);
                flutterC *= flutterInv;
                flutterS *= flutterInv;
            }

            const float wS = static_cast<float>(nws);
            const float wC = static_cast<float>(nwc);
            const float fS = static_cast<float>(nfs);
            const float fC = static_cast<float>(nfc);
            wowL = wS * wowDepth + fS * flutterDepth;
            wowR = (wS * wowOffC + wC * wowOffS) * wowDepth
                   + (fS * flutterOffC + fC * flutterOffS) * flutterDepth;
        }

        const float wetL = readDelay(delayLine[0], smoothedDelaySamples + wowL);
        const float wetR = readDelay(delayLine[1], smoothedDelaySamples + wowR);

        // Input envelope follower ducks the repeats while new audio arrives.
        const float envelope = juce::jmax(std::abs(inputL), std::abs(inputR));
        const float envelopeCoeff = envelope > envelopeFollower ? envelopeAttack : envelopeRelease;
        envelopeFollower += envelopeCoeff * (envelope - envelopeFollower);

        const float duckTarget = 1.0f - smoothedGains.ducking * juce::jlimit(0.0f, 1.0f, envelopeFollower * 2.5f);
        duckGain += duckSmoothing * (duckTarget - duckGain);

        // 12 dB/oct band pass in the feedback path (two cascaded one poles each way).
        const auto bandPass = [&](ChannelState& channelStateRef, float signal) {
            channelStateRef.highPass1 += highPassCoeff * (signal - channelStateRef.highPass1);
            float valueHigh = signal - channelStateRef.highPass1;
            channelStateRef.highPass2 += highPassCoeff * (valueHigh - channelStateRef.highPass2);
            valueHigh -= channelStateRef.highPass2;

            channelStateRef.lowPass1 += lowPassCoeff * (valueHigh - channelStateRef.lowPass1);
            channelStateRef.lowPass2 += lowPassCoeff * (channelStateRef.lowPass1 - channelStateRef.lowPass2);
            return channelStateRef.lowPass2;
        };

        float feedbackL = processSaturator(stateL, bandPass(stateL, wetL), smoothedGains.saturation);
        float feedbackR = processSaturator(stateR, bandPass(stateR, wetR), smoothedGains.saturation);

        const float writeL = inputL + (pingPong ? feedbackR : feedbackL) * smoothedGains.feedback;
        const float writeR = inputR + (pingPong ? feedbackL : feedbackR) * smoothedGains.feedback;

        writeDelay(delayLine[0], juce::jlimit(-4.0f, 4.0f, writeL));
        writeDelay(delayLine[1], juce::jlimit(-4.0f, 4.0f, writeR));

        writePos = (writePos + 1) & delayMask;

        const float dryGain = 1.0f - smoothedGains.mix;
        const float wetGain = smoothedGains.mix * duckGain;

        left[n] = inputL * dryGain + wetL * wetGain;

        if (right != nullptr)
            right[n] = inputR * dryGain + wetR * wetGain;
    }

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

} // namespace kantus
