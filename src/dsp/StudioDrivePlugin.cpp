#include "dsp/StudioDrivePlugin.h"
#include "dsp/PluginParameterDetach.h"

#include "engine/Profiling.h"
#include "tests/RtAllocationProbe.h"
#include <algorithm>
#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kModeId { "mode" };
const juce::Identifier kDriveId { "drive" };
const juce::Identifier kToneId { "toneHz" };
const juce::Identifier kLowCutId { "lowCutHz" };
const juce::Identifier kOutputId { "outputDb" };
const juce::Identifier kMixId { "mix" };

constexpr float kTwoPi = 6.28318530717958647692f;

/** Tube-mode constants that depend only on the block's drive amount. */
struct TubeConstants {
    bool active = false;
    float gain = 1.0f;
    float bias = 0.0f;
    float biasTanh = 0.0f;
    float norm = 0.0f;
};

float transferTubeSample(const TubeConstants& tube, float x) noexcept
{
    if (x == 0.0f)
        return x;

    tests::countTanhCall();
    const float shaped = std::tanh(x * tube.gain + tube.bias) - tube.biasTanh;
    return tube.norm > 1.0e-4f ? std::clamp(shaped / tube.norm, -1.2f, 1.2f) : x;
}

juce::String formatHz(float hz)
{
    if (hz >= 1000.0f)
        return juce::String(hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String(juce::roundToInt(hz)) + " Hz";
}

} // namespace

const char* StudioDrivePlugin::xmlTypeName = "kantusStudioDrive";

juce::ValueTree StudioDrivePlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioDrivePlugin::getModeNames()
{
    return { "Tube", "Tape", "Console", "Bitcrush" };
}

StudioDrivePlugin::StudioDrivePlugin(te::PluginCreationInfo info)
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

    driveValue.referTo(state, kDriveId, um, 28.0f);
    driveParam = addParam("drive", "Drive", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                          [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                          [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    driveParam->attachToCurrentValue(driveValue);

    juce::NormalisableRange<float> toneRange { 800.0f, 18000.0f, 1.0f };
    toneRange.setSkewForCentre(4500.0f);
    toneValue.referTo(state, kToneId, um, 10000.0f);
    toneParam = addParam("toneHz", "Tone", toneRange,
                         formatHz,
                         [](const juce::String& s) { return std::clamp(s.getFloatValue(), 800.0f, 18000.0f); });
    toneParam->attachToCurrentValue(toneValue);

    juce::NormalisableRange<float> lowCutRange { 20.0f, 400.0f, 1.0f };
    lowCutRange.setSkewForCentre(90.0f);
    lowCutValue.referTo(state, kLowCutId, um, 40.0f);
    lowCutParam = addParam("lowCutHz", "Low Cut", lowCutRange,
                           formatHz,
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), 20.0f, 400.0f); });
    lowCutParam->attachToCurrentValue(lowCutValue);

    outputValue.referTo(state, kOutputId, um, 0.0f);
    outputParam = addParam("outputDb", "Output", juce::NormalisableRange<float> { -18.0f, 12.0f, 0.1f },
                           [](float v) { return (v > 0.0f ? "+" : "") + juce::String(v, 1) + " dB"; },
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), -18.0f, 12.0f); });
    outputParam->attachToCurrentValue(outputValue);

    mixValue.referTo(state, kMixId, um, 100.0f);
    mixParam = addParam("mix", "Mix", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                        [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                        [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    mixParam->attachToCurrentValue(mixValue);
}

StudioDrivePlugin::~StudioDrivePlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void StudioDrivePlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    reset();
}

void StudioDrivePlugin::deinitialise()
{
    reset();
}

void StudioDrivePlugin::reset()
{
    hpState.fill(0.0f);
    lpState.fill(0.0f);
    holdSample.fill(0.0f);
    holdCounter = 0.0f;
    dcL = 0.0f;
    dcR = 0.0f;
    activity.store(0.0f, std::memory_order_relaxed);
}

float StudioDrivePlugin::transferSample(int mode, float driveNorm, float x) noexcept
{
    // Single-sample callers (the editor curve preview) compute the level count here; the
    // audio block hoists it out of the loop (plan 22 item 2H-B10).
    return transferSample(mode, driveNorm, x,
                          std::pow(2.0f, std::max(3.0f,
                                                      16.0f - std::clamp(driveNorm, 0.0f, 1.0f) * 12.0f)));
}

float StudioDrivePlugin::transferSample(int mode, float driveNorm, float x, float crushLevels) noexcept
{
    const float d = std::clamp(driveNorm, 0.0f, 1.0f);
    if (d <= 1.0e-5f || x == 0.0f)
        return x;

    switch (mode) {
        case kModeTube: {
            // Warm asymmetric triode saturation
            const float gain = 1.0f + d * 7.5f;
            const float bias = 0.14f * d;
            tests::countTanhCall();
            const float shaped = std::tanh(x * gain + bias) - std::tanh(bias);
            tests::countTanhCall();
            const float norm = std::tanh(gain);
            return norm > 1.0e-4f ? std::clamp(shaped / norm, -1.2f, 1.2f) : x;
        }
        case kModeTape: {
            // Smooth symmetric magnetic compression
            const float gain = 1.0f + d * 4.5f;
            const float s = x * gain;
            const float soft = s / (1.0f + 0.55f * std::abs(s) + 0.25f * s * s);
            const float norm = gain / (1.0f + 0.55f * gain + 0.25f * gain * gain);
            return norm > 1.0e-4f ? std::clamp(soft / std::max(0.6f, norm), -1.1f, 1.1f) : x;
        }
        case kModeConsole: {
            // Subtle transformer punch
            const float gain = 1.0f + d * 2.4f;
            const float s = std::clamp(x * gain, -2.5f, 2.5f);
            const float cubic = s - (s * s * s) * 0.12f;
            return std::clamp(cubic / std::max(1.0f, gain * 0.72f), -1.1f, 1.1f);
        }
        case kModeBitcrush:
        default: {
            // Quantize amplitude between 24-bit and 4-bit; the level count is a per-block
            // constant, so the pow runs once per block, not once per sample
            // (plan 22 item 2H-B10).
            const float driven = std::clamp(x * (1.0f + d * 1.5f), -1.0f, 1.0f);
            return std::round(driven * crushLevels) / crushLevels;
        }
    }
}

void StudioDrivePlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Studio Drive applyToBuffer");
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    if (! isEnabled()) {
        activity.store(0.0f, std::memory_order_relaxed);
        return;
    }

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    const int mode = getCurrentMode();
    const float driveNorm = std::clamp((driveParam != nullptr ? driveParam->getCurrentValue() : 28.0f) * 0.01f, 0.0f, 1.0f);
    const float toneHz = std::clamp(toneParam != nullptr ? toneParam->getCurrentValue() : 10000.0f,
                                    800.0f, static_cast<float>(audioSampleRate * 0.45));
    const float lowCutHz = std::clamp(lowCutParam != nullptr ? lowCutParam->getCurrentValue() : 40.0f, 20.0f, 400.0f);
    const float outputGain = juce::Decibels::decibelsToGain(
        std::clamp(outputParam != nullptr ? outputParam->getCurrentValue() : 0.0f, -18.0f, 12.0f));
    const float mix = std::clamp((mixParam != nullptr ? mixParam->getCurrentValue() : 100.0f) * 0.01f, 0.0f, 1.0f);

    const float hpAlpha = 1.0f - std::exp(-kTwoPi * lowCutHz / static_cast<float>(audioSampleRate));
    const float lpAlpha = 1.0f - std::exp(-kTwoPi * toneHz / static_cast<float>(audioSampleRate));
    const float crushHoldSamples = (mode == kModeBitcrush) ? (1.0f + driveNorm * 14.0f) : 1.0f;

    // In tube mode tanh(bias) and tanh(gain) are block constants. Hoisting them
    // keeps the per-sample work to the one shaped tanh per channel.
    TubeConstants tube;
    tube.active = (mode == kModeTube) && driveNorm > 1.0e-5f;
    if (tube.active) {
        tube.gain = 1.0f + driveNorm * 7.5f;
        tube.bias = 0.14f * driveNorm;
        tests::countTanhCall();
        tube.biasTanh = std::tanh(tube.bias);
        tests::countTanhCall();
        tube.norm = std::tanh(tube.gain);
    }
    // The bitcrush level count is constant for the whole block (plan 22 item 2H-B10).
    float crushLevels = 1.0f;
    if (mode == kModeBitcrush && ! tube.active) {
        tests::countPowCall();
        crushLevels = std::pow(2.0f, std::max(3.0f, 16.0f - driveNorm * 12.0f));
    }

    auto shape = [&tube, mode, driveNorm, crushLevels](float x) noexcept {
        return tube.active ? transferTubeSample(tube, x) : transferSample(mode, driveNorm, x, crushLevels);
    };

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;
    float peakAct = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
        const float in0 = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
        const float in1 = (ch1 != nullptr && std::isfinite(ch1[i])) ? ch1[i] : in0;

        hpState[0] += hpAlpha * (in0 - hpState[0]);
        float w0 = in0 - hpState[0];
        hpState[1] += hpAlpha * (in1 - hpState[1]);
        float w1 = in1 - hpState[1];

        if (mode == kModeBitcrush && crushHoldSamples > 1.25f) {
            holdCounter += 1.0f;
            if (holdCounter >= crushHoldSamples) {
                holdCounter -= crushHoldSamples;
                holdSample[0] = shape(w0);
                holdSample[1] = shape(w1);
            }
            w0 = (w0 == 0.0f) ? 0.0f : holdSample[0];
            w1 = (w1 == 0.0f) ? 0.0f : holdSample[1];
        } else {
            w0 = shape(w0);
            w1 = shape(w1);
        }

        // Remove any tiny DC offset on exact zero silence or asymmetric tube bias.
        dcL = (w0 == 0.0f) ? 0.0f : (dcL * 0.999f + w0 * 0.001f);
        w0 -= dcL;
        lpState[0] += lpAlpha * (w0 - lpState[0]);
        w0 = lpState[0] * outputGain;

        const float out0 = in0 * (1.0f - mix) + w0 * mix;
        ch0[i] = (std::isfinite(out0) && out0 != 0.0f) ? out0 : 0.0f;
        peakAct = std::max(peakAct, std::abs(w0 - in0));

        if (ch1 != nullptr) {
            dcR = (w1 == 0.0f) ? 0.0f : (dcR * 0.999f + w1 * 0.001f);
            w1 -= dcR;
            lpState[1] += lpAlpha * (w1 - lpState[1]);
            w1 = lpState[1] * outputGain;
            const float out1 = in1 * (1.0f - mix) + w1 * mix;
            ch1[i] = (std::isfinite(out1) && out1 != 0.0f) ? out1 : 0.0f;
            peakAct = std::max(peakAct, std::abs(w1 - in1));
        }
    }

    activity.store(std::clamp(peakAct, 0.0f, 1.0f), std::memory_order_relaxed);
}

void StudioDrivePlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioDrivePlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, modeValue, driveValue, toneValue, lowCutValue, outputValue, mixValue);
    for (auto* param : getAutomatableParameters())
        if (param != nullptr)
            param->updateFromAttachedValue();
}

int StudioDrivePlugin::getCurrentMode() const noexcept
{
    const float raw = modeParam != nullptr ? modeParam->getCurrentValue() : 0.0f;
    return juce::jlimit(0, kNumModes - 1, juce::roundToInt(raw));
}

} // namespace kantus
