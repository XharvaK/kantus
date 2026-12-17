#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include <algorithm>
#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kToneEnabledId { "toneEnabled" };
const juce::Identifier kWaveformId { "waveform" };
const juce::Identifier kFrequencyId { "frequencyHz" };
const juce::Identifier kLevelId { "levelDb" };

constexpr double kTwoPi = 6.28318530717958647692;

juce::String formatHz(float hz)
{
    if (hz >= 1000.0f)
        return juce::String(hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String(hz < 100.0f ? hz : std::round(hz), hz < 100.0f ? 1 : 0) + " Hz";
}

} // namespace

const char* StudioOscillatorPlugin::xmlTypeName = "kantusStudioOscillator";

juce::ValueTree StudioOscillatorPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioOscillatorPlugin::getWaveformNames()
{
    return { "Sine", "Triangle", "Saw", "Square", "Pink Noise", "White Noise" };
}

StudioOscillatorPlugin::StudioOscillatorPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    toneEnabledValue.referTo(state, kToneEnabledId, um, 0.0f);
    toneEnabledParam = addParam("toneEnabled", "Tone Active", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                                [](float v) { return v >= 0.5f ? "On" : "Off"; },
                                [](const juce::String& s) { return s.containsIgnoreCase("on") || s.getFloatValue() >= 0.5f ? 1.0f : 0.0f; });
    toneEnabledParam->attachToCurrentValue(toneEnabledValue);

    waveformValue.referTo(state, kWaveformId, um, 0.0f);
    waveformParam = addParam("waveform", "Waveform", juce::NormalisableRange<float> { 0.0f, 5.0f, 1.0f },
                             [](float v) { return getWaveformNames()[juce::jlimit(0, 5, juce::roundToInt(v))]; },
                             [](const juce::String& s) {
                                 const int idx = getWaveformNames().indexOf(s.trim(), true);
                                 return static_cast<float>(idx >= 0 ? idx : 0);
                             });
    waveformParam->attachToCurrentValue(waveformValue);

    juce::NormalisableRange<float> freqRange { 20.0f, 20000.0f, 0.1f };
    freqRange.setSkewForCentre(1000.0f);
    frequencyValue.referTo(state, kFrequencyId, um, 1000.0f);
    frequencyParam = addParam("frequencyHz", "Frequency", freqRange,
                              formatHz,
                              [](const juce::String& s) { return std::clamp(s.getFloatValue(), 20.0f, 20000.0f); });
    frequencyParam->attachToCurrentValue(frequencyValue);

    levelValue.referTo(state, kLevelId, um, -18.0f);
    levelParam = addParam("levelDb", "Level", juce::NormalisableRange<float> { -60.0f, 0.0f, 0.1f },
                          [](float v) { return juce::String(v, 1) + " dBFS"; },
                          [](const juce::String& s) { return std::clamp(s.getFloatValue(), -60.0f, 0.0f); });
    levelParam->attachToCurrentValue(levelValue);

    preparePinkFilter();
}

StudioOscillatorPlugin::~StudioOscillatorPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void StudioOscillatorPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    preparePinkFilter();
    reset();
}

void StudioOscillatorPlugin::deinitialise()
{
    reset();
}

void StudioOscillatorPlugin::reset()
{
    phase = 0.0;
    smoothedGain = 0.0f;
    pinkB.fill(0.0f);
}

bool StudioOscillatorPlugin::isToneGenerating() const noexcept
{
    return isEnabled() && toneEnabledParam != nullptr && toneEnabledParam->getCurrentValue() >= 0.5f;
}

int StudioOscillatorPlugin::getCurrentWaveform() const noexcept
{
    const float v = waveformParam != nullptr ? waveformParam->getCurrentValue() : 0.0f;
    return juce::jlimit(0, kNumWaveforms - 1, juce::roundToInt(v));
}

float StudioOscillatorPlugin::nextWhite() noexcept
{
    rng = rng * 1664525u + 1013904223u;
    const float unit = static_cast<float>((rng >> 8) & 0x00FFFFFFu) / 16777216.0f;
    return unit * 2.0f - 1.0f;
}

void StudioOscillatorPlugin::preparePinkFilter() noexcept
{
    // Paul Kellet's refined pink noise filter coefficients are specified at 44.1 kHz. Re-derive
    // each one-pole for the current sample rate from its continuous pole (same corner frequency)
    // and keep the section's DC gain, so the pink slope is the same at every rate.
    static constexpr double kReferenceRate = 44100.0;
    static constexpr double kPolesAtReference[6] = { 0.99886, 0.99332, 0.96900, 0.86650, 0.55000, -0.7616 };
    static constexpr double kInputsAtReference[6] = { 0.0555179, 0.0750759, 0.1538520,
                                                       0.3104856, 0.5329522, -0.0168980 };

    const double rate = (std::isfinite(audioSampleRate) && audioSampleRate >= 8000.0) ? audioSampleRate : 48000.0;
    const double exponent = kReferenceRate / rate;

    // White noise per sample has a power density that falls as 1 / sampleRate; scaling its
    // amplitude by sqrt(rate / reference) keeps the pink noise level the same at every rate.
    pinkInputScale = static_cast<float>(std::sqrt(rate / kReferenceRate));

    for (int i = 0; i < 6; ++i) {
        const double oldPole = kPolesAtReference[i];
        const double newPole = (oldPole < 0.0 ? -1.0 : 1.0) * std::pow(std::abs(oldPole), exponent);
        const double dcGain = kInputsAtReference[i] / (1.0 - oldPole);
        pinkPole[static_cast<std::size_t>(i)] = static_cast<float>(newPole);
        pinkInput[static_cast<std::size_t>(i)] = static_cast<float>(dcGain * (1.0 - newPole) * pinkInputScale);
    }
}

float StudioOscillatorPlugin::nextPink() noexcept
{
    // Paul Kellet's refined pink noise filter, with the section coefficients re-derived for
    // the current sample rate in preparePinkFilter().
    const float white = nextWhite();
    for (std::size_t i = 0; i < 6; ++i)
        pinkB[i] = pinkPole[i] * pinkB[i] + white * pinkInput[i];
    const float scaledWhite = white * pinkInputScale;
    const float pink = pinkB[0] + pinkB[1] + pinkB[2] + pinkB[3] + pinkB[4] + pinkB[5] + pinkB[6] + scaledWhite * 0.5362f;
    pinkB[6] = scaledWhite * 0.115926f;
    return std::clamp(pink * 0.14f, -1.0f, 1.0f);
}

void StudioOscillatorPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    const bool active = isToneGenerating();
    if (! active && smoothedGain <= 1.0e-6f) {
        smoothedGain = 0.0f;
        return;
    }

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    const float levelDb = std::clamp(levelParam != nullptr ? levelParam->getCurrentValue() : -18.0f, -60.0f, 0.0f);
    const float targetGain = active ? juce::Decibels::decibelsToGain(levelDb) : 0.0f;
    const float alpha = 1.0f - std::exp(-1.0f / std::max(1.0f, static_cast<float>(0.010 * audioSampleRate)));

    const int wave = getCurrentWaveform();
    const float freqHz = std::clamp(frequencyParam != nullptr ? frequencyParam->getCurrentValue() : 1000.0f,
                                    20.0f, static_cast<float>(audioSampleRate * 0.45));
    const double phaseInc = static_cast<double>(freqHz) / std::max(8000.0, audioSampleRate);

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    for (int i = 0; i < numSamples; ++i) {
        smoothedGain += alpha * (targetGain - smoothedGain);
        if (! active && smoothedGain < 1.0e-6f) {
            smoothedGain = 0.0f;
            continue;
        }

        float osc = 0.0f;
        switch (wave) {
            case kWaveSine:
                osc = static_cast<float>(std::sin(phase * kTwoPi));
                break;
            case kWaveTriangle:
                osc = 1.0f - 4.0f * static_cast<float>(std::abs(std::fmod(phase + 0.75, 1.0) - 0.5));
                break;
            case kWaveSaw:
                osc = static_cast<float>(2.0 * phase - 1.0);
                break;
            case kWaveSquare:
                osc = (phase < 0.5) ? 1.0f : -1.0f;
                break;
            case kWavePink:
                osc = nextPink();
                break;
            case kWaveWhite:
                osc = nextWhite() * 0.5f;
                break;
            default:
                break;
        }

        phase += phaseInc;
        if (phase >= 1.0)
            phase -= 1.0;

        const float sig = osc * smoothedGain;
        const float out0 = (std::isfinite(ch0[i]) ? ch0[i] : 0.0f) + sig;
        ch0[i] = std::isfinite(out0) ? out0 : 0.0f;
        if (ch1 != nullptr) {
            const float out1 = (std::isfinite(ch1[i]) ? ch1[i] : 0.0f) + sig;
            ch1[i] = std::isfinite(out1) ? out1 : 0.0f;
        }
    }
}

void StudioOscillatorPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioOscillatorPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, toneEnabledValue, waveformValue, frequencyValue, levelValue);
    for (auto* param : getAutomatableParameters())
        if (param != nullptr)
            param->updateFromAttachedValue();
}

} // namespace kantus
