#include "dsp/StudioFilterPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include "engine/Profiling.h"
#include "dsp/DspOpCounters.h"
#include <algorithm>
#include <cmath>
#include <complex>

namespace kantus {
namespace {

const juce::Identifier kModeId { "mode" };
const juce::Identifier kSlopeId { "slope" };
const juce::Identifier kCutoffId { "cutoffHz" };
const juce::Identifier kResonanceId { "resonance" };
const juce::Identifier kDriveId { "drive" };
const juce::Identifier kMixId { "mix" };

constexpr float kPi = 3.14159265358979323846f;
constexpr float kMinCutoffHz = 20.0f;
constexpr float kMaxCutoffHz = 20000.0f;

// ADAA1 falls back to the midpoint value when consecutive inputs are this close.
constexpr double kAdaaEpsilon = 1.0e-5;
constexpr double kLn2 = 0.693147180559945309417;

juce::String formatHz(float hz)
{
    if (hz >= 1000.0f)
        return juce::String(hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String(juce::roundToInt(hz)) + " Hz";
}

/** ln(cosh x) without overflow: |x| + ln(1 + e^(-2|x|)) - ln 2. The antiderivative of tanh. */
inline double lncosh(double x) noexcept
{
    const double ax = std::abs(x);
    // Below |x| = 0.01 the two ln 2 terms cancel to about u^2/2 and lose their digits, which ADAA1 would
    // divide by a tiny step (Neon 67 A). The Taylor series ln cosh x = x^2/2 - x^4/12 + x^6/45 is exact there.
    if (ax < 1.0e-2) {
        const double x2 = x * x;
        return x2 * (0.5 - x2 * (1.0 / 12.0 - x2 / 45.0));
    }
    return ax + std::log1p(std::exp(-2.0 * ax)) - kLn2;
}

/** One step of a fade toward its target, at most `step` per sample. */
inline double fadeToward(double value, double target, double step) noexcept
{
    if (value < target)
        return std::min(target, value + step);
    return std::max(target, value - step);
}

} // namespace

const char* StudioFilterPlugin::xmlTypeName = "kantusStudioFilter";

juce::ValueTree StudioFilterPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioFilterPlugin::getModeNames()
{
    return { "Low Pass", "High Pass", "Band Pass", "Notch" };
}

juce::StringArray StudioFilterPlugin::getSlopeNames()
{
    return { "12 dB", "24 dB" };
}

StudioFilterPlugin::StudioFilterPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    modeValue.referTo(state, kModeId, um, 0.0f);
    modeParam = addParam("mode", "Mode", juce::NormalisableRange<float> { 0.0f, 3.0f, 1.0f },
                         [](float v) { return getModeNames()[juce::jlimit(0, 3, juce::roundToInt(v))]; },
                         [](const juce::String& s) {
                             const int idx = getModeNames().indexOf(s.trim(), true);
                             return static_cast<float>(idx >= 0 ? idx : 0);
                         });
    modeParam->attachToCurrentValue(modeValue);

    slopeValue.referTo(state, kSlopeId, um, 0.0f);
    slopeParam = addParam("slope", "Slope", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                          [](float v) { return getSlopeNames()[juce::roundToInt(v) >= 1 ? 1 : 0]; },
                          [](const juce::String& s) {
                              return s.containsIgnoreCase("24") ? 1.0f : 0.0f;
                          });
    slopeParam->attachToCurrentValue(slopeValue);

    juce::NormalisableRange<float> cutoffRange { kMinCutoffHz, kMaxCutoffHz, 0.1f };
    cutoffRange.setSkewForCentre(1000.0f);
    cutoffValue.referTo(state, kCutoffId, um, 2400.0f);
    cutoffParam = addParam("cutoffHz", "Cutoff", cutoffRange,
                           formatHz,
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), kMinCutoffHz, kMaxCutoffHz); });
    cutoffParam->attachToCurrentValue(cutoffValue);

    resonanceValue.referTo(state, kResonanceId, um, 18.0f);
    resonanceParam = addParam("resonance", "Resonance", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                              [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                              [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    resonanceParam->attachToCurrentValue(resonanceValue);

    driveValue.referTo(state, kDriveId, um, 0.0f);
    driveParam = addParam("drive", "Drive", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                          [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                          [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    driveParam->attachToCurrentValue(driveValue);

    mixValue.referTo(state, kMixId, um, 100.0f);
    mixParam = addParam("mix", "Mix", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                        [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                        [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    mixParam->attachToCurrentValue(mixValue);
}

StudioFilterPlugin::~StudioFilterPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void StudioFilterPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    smoothAlpha = 1.0f - std::exp(-1.0f / std::max(1.0f, static_cast<float>(0.008 * audioSampleRate)));
    driveGateStep = 1.0 / (0.010 * audioSampleRate);
    bypassCrossfade.prepare(audioSampleRate, info.blockSizeSamples);
    reset();
}

void StudioFilterPlugin::deinitialise()
{
    reset();
}

void StudioFilterPlugin::reset()
{
    for (auto& ch : stages)
        for (auto& stage : ch)
            stage.reset();

    smoothedCutoffHz = cutoffParam != nullptr ? cutoffParam->getCurrentValue() : 2400.0f;
    smoothedResonance = (resonanceParam != nullptr ? resonanceParam->getCurrentValue() : 18.0f) * 0.01f;
    smoothedDrive = (driveParam != nullptr ? driveParam->getCurrentValue() : 0.0f) * 0.01f;
    smoothedMix = (mixParam != nullptr ? mixParam->getCurrentValue() : 100.0f) * 0.01f;
    tanCacheValid = false;

    // The drive gate jumps to its target on reset; the ADAA history starts empty.
    driveGate = smoothedDrive > 0.0f ? 1.0 : 0.0;
    adaaValid = { false, false };
    adaaPrevU.fill(0.0);
    adaaPrevF.fill(0.0);
    bypassCrossfade.reset(isEnabled());
}

float StudioFilterPlugin::driveSample(int channel, float input, double driveGain, double driveScale) noexcept
{
    // Gate off: the drive is bypassed exactly and no ADAA history is kept.
    if (driveGate <= 0.0) {
        adaaValid[static_cast<size_t>(channel)] = false;
        return input;
    }

    // Drive law y = (1 + g^2)^(1/4) tanh(g x) / g with ADAA1 on the tanh. The antiderivative of tanh
    // does not depend on the drive, so the cached value of the previous sample stays valid.
    const auto ch = static_cast<size_t>(channel);
    const double x = static_cast<double>(input);
    const double u = driveGain * x;
    const double fu = lncosh(u);

    double y;
    if (! adaaValid[ch]) {
        tests::countTanhCall();
        y = std::tanh(u);
    } else {
        const double du = u - adaaPrevU[ch];
        if (std::abs(du) < kAdaaEpsilon) {
            tests::countTanhCall();
            y = std::tanh(0.5 * (u + adaaPrevU[ch]));
        } else {
            y = (fu - adaaPrevF[ch]) / du;
        }
    }

    adaaPrevU[ch] = u;
    adaaPrevF[ch] = fu;
    adaaValid[ch] = true;

    const double shaped = y * driveScale;
    const double out = x + driveGate * (shaped - x);
    return std::isfinite(out) ? static_cast<float>(out) : input;
}

float StudioFilterPlugin::processStage(SvfStage& stage, float input, const SvfCoeffs& coeffs, float k, int mode) noexcept
{
    const float v3 = input - stage.ic2eq;
    const float v1 = coeffs.a1 * stage.ic1eq + coeffs.a2 * v3;
    const float v2 = stage.ic2eq + coeffs.a2 * stage.ic1eq + coeffs.a3 * v3;

    stage.ic1eq = 2.0f * v1 - stage.ic1eq;
    stage.ic2eq = 2.0f * v2 - stage.ic2eq;

    if (! std::isfinite(stage.ic1eq)) stage.ic1eq = 0.0f;
    if (! std::isfinite(stage.ic2eq)) stage.ic2eq = 0.0f;

    switch (mode) {
        case kModeHighPass: return input - k * v1 - v2;
        case kModeBandPass: return v1;
        case kModeNotch:    return input - k * v1;
        case kModeLowPass:
        default:            return v2;
    }
}

void StudioFilterPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Studio Filter applyToBuffer");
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

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    const int mode = getCurrentMode();
    const bool is24Db = getCurrentSlope() == 1;
    const float targetCutoff = std::clamp(cutoffParam != nullptr ? cutoffParam->getCurrentValue() : 2400.0f,
                                          kMinCutoffHz, static_cast<float>(audioSampleRate * 0.45));
    const float targetRes = std::clamp((resonanceParam != nullptr ? resonanceParam->getCurrentValue() : 18.0f) * 0.01f, 0.0f, 1.0f);
    const float targetDrive = std::clamp((driveParam != nullptr ? driveParam->getCurrentValue() : 0.0f) * 0.01f, 0.0f, 1.0f);
    const float targetMix = std::clamp((mixParam != nullptr ? mixParam->getCurrentValue() : 100.0f) * 0.01f, 0.0f, 1.0f);

    const float alpha = smoothAlpha;
    const float sr = static_cast<float>(audioSampleRate);

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    double cachedDriveGain = -1.0;
    double cachedDriveScale = 1.0;

    for (int i = 0; i < numSamples; ++i) {
        smoothedCutoffHz += alpha * (targetCutoff - smoothedCutoffHz);
        smoothedResonance += alpha * (targetRes - smoothedResonance);
        smoothedDrive += alpha * (targetDrive - smoothedDrive);
        smoothedMix += alpha * (targetMix - smoothedMix);

        const float cutoffForTan = std::clamp(smoothedCutoffHz, kMinCutoffHz, sr * 0.45f);
        if (! tanCacheValid || cutoffForTan != cachedTanCutoffHz) {
            cachedTanCutoffHz = cutoffForTan;
            cachedTan = std::tan(kPi * cutoffForTan / sr);
            tanCacheValid = true;
            tests::countTanCall();
        }
        const float g = cachedTan;
        // k = 1/Q; map 0..100% resonance smoothly from Q=0.6 (butterworth-ish) to Q=14.
        const float q = 0.6f + smoothedResonance * smoothedResonance * 13.4f;
        const float k = 1.0f / q;
        const float k2 = k * 0.85f;
        const SvfCoeffs c0 = makeSvfCoeffs(g, k);
        const SvfCoeffs c1 = is24Db ? makeSvfCoeffs(g, k2) : SvfCoeffs {};
        // g = 4.5 d, floored so the shaper never divides by zero (dsp-spec 2).
        const double driveGain = std::max(static_cast<double>(smoothedDrive) * 4.5, 1.0e-6);
        driveGate = fadeToward(driveGate, targetDrive > 0.0f ? 1.0 : 0.0, driveGateStep);
        if (driveGate > 0.0 && driveGain != cachedDriveGain) {
            cachedDriveGain = driveGain;
            cachedDriveScale = std::sqrt(std::sqrt(1.0 + driveGain * driveGain)) / driveGain;
        }

        const float in0 = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
        float wet0 = driveSample(0, in0, driveGain, cachedDriveScale);
        wet0 = processStage(stages[0][0], wet0, c0, k, mode);
        if (is24Db)
            wet0 = processStage(stages[0][1], wet0, c1, k2, mode);
        const float out0 = in0 * (1.0f - smoothedMix) + wet0 * smoothedMix;
        ch0[i] = (std::isfinite(out0) && out0 != 0.0f) ? out0 : 0.0f;

        if (ch1 != nullptr) {
            const float in1 = std::isfinite(ch1[i]) ? ch1[i] : 0.0f;
            float wet1 = driveSample(1, in1, driveGain, cachedDriveScale);
            wet1 = processStage(stages[1][0], wet1, c0, k, mode);
            if (is24Db)
                wet1 = processStage(stages[1][1], wet1, c1, k2, mode);
            const float out1 = in1 * (1.0f - smoothedMix) + wet1 * smoothedMix;
            ch1[i] = (std::isfinite(out1) && out1 != 0.0f) ? out1 : 0.0f;
        }
    }

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

void StudioFilterPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioFilterPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, modeValue, slopeValue, cutoffValue, resonanceValue, driveValue, mixValue);
    for (auto* param : getAutomatableParameters())
        if (param != nullptr)
            param->updateFromAttachedValue();
}

int StudioFilterPlugin::getCurrentMode() const noexcept
{
    const float raw = modeParam != nullptr ? modeParam->getCurrentValue() : 0.0f;
    return juce::jlimit(0, kNumModes - 1, juce::roundToInt(raw));
}

int StudioFilterPlugin::getCurrentSlope() const noexcept
{
    const float raw = slopeParam != nullptr ? slopeParam->getCurrentValue() : 0.0f;
    return juce::roundToInt(raw) >= 1 ? 1 : 0;
}

float StudioFilterPlugin::evaluateMagnitudeDb(float freqHz) const noexcept
{
    if (! isEnabled())
        return 0.0f;

    const float cutoff = std::clamp(cutoffParam != nullptr ? cutoffParam->getCurrentValue() : 2400.0f,
                                    kMinCutoffHz, kMaxCutoffHz);
    const float res = std::clamp((resonanceParam != nullptr ? resonanceParam->getCurrentValue() : 18.0f) * 0.01f, 0.0f, 1.0f);
    const float mix = std::clamp((mixParam != nullptr ? mixParam->getCurrentValue() : 100.0f) * 0.01f, 0.0f, 1.0f);
    const float q = 0.6f + res * res * 13.4f;
    const float k = 1.0f / q;
    const int mode = getCurrentMode();
    const bool is24Db = getCurrentSlope() == 1;

    const std::complex<double> s(0.0, static_cast<double>(std::max(1.0f, freqHz)) / static_cast<double>(cutoff));
    const std::complex<double> denom = (s * s) + (static_cast<double>(k) * s) + 1.0;

    std::complex<double> h(1.0, 0.0);
    switch (mode) {
        case kModeHighPass: h = (s * s) / denom; break;
        case kModeBandPass: h = s / denom; break;
        case kModeNotch:    h = ((s * s) + 1.0) / denom; break;
        case kModeLowPass:
        default:            h = 1.0 / denom; break;
    }

    if (is24Db) {
        const std::complex<double> denom2 = (s * s) + (static_cast<double>(k * 0.85f) * s) + 1.0;
        std::complex<double> h2(1.0, 0.0);
        switch (mode) {
            case kModeHighPass: h2 = (s * s) / denom2; break;
            case kModeBandPass: h2 = s / denom2; break;
            case kModeNotch:    h2 = ((s * s) + 1.0) / denom2; break;
            case kModeLowPass:
            default:            h2 = 1.0 / denom2; break;
        }
        h *= h2;
    }

    const std::complex<double> blended = (1.0 - static_cast<double>(mix)) + static_cast<double>(mix) * h;
    const double mag = std::max(1.0e-5, std::abs(blended));
    return std::clamp(static_cast<float>(20.0 * std::log10(mag)), -36.0f, 24.0f);
}

} // namespace kantus
