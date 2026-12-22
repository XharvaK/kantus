#include "dsp/UtilityTunerProcessor.h"

#include "dsp/LinkedParameter.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr float kMinGainDb = -36.0f;
constexpr float kMaxGainDb = 24.0f;
constexpr float kMinWidth = 0.0f;
constexpr float kMaxWidth = 2.0f;

const juce::Identifier kGainDbId("gainDb");
const juce::Identifier kPolarityInvertId("polarityInvert");
const juce::Identifier kWidthId("width");
const juce::Identifier kMonoSumId("monoSum");

bool canMutateValueTreeSafely() noexcept
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    return mm == nullptr || mm->isThisTheMessageThread();
}

float sanitizeFloat(float v, float fallback, float lo, float hi) noexcept
{
    return std::clamp(std::isfinite(v) ? v : fallback, lo, hi);
}

} // namespace

const char* UtilityTunerPlugin::xmlTypeName = "kantusUtilityTuner";

UtilityTunerPlugin::UtilityTunerPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    loadFromValueTree(state);

    if (info.isNewPlugin && canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    addAutomatableParameter(makeLinkedParameter(*this, kGainDbId.toString(), "Gain", { kMinGainDb, kMaxGainDb, 0.0f }, 0.0f,
                                                parameter_text::decibels, gainDb, [this](float value) { setGainDb(value); }));
    addAutomatableParameter(makeLinkedParameter(*this, kWidthId.toString(), "Stereo Width", { kMinWidth, kMaxWidth, 0.0f }, 1.0f,
                                                [](float value) { return juce::String(juce::roundToInt(value * 100.0f)) + " %"; },
                                                width, [this](float value) { setWidth(value); }));
}

UtilityTunerPlugin::~UtilityTunerPlugin()
{
    disconnectLinkedParameters(*this);
    notifyListenersOfDeletion();
}

void UtilityTunerPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    pitch.setSampleRate(audioSampleRate);
    smoothAlpha = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.005 * audioSampleRate)));
    bypassCrossfade.prepare(audioSampleRate, info.blockSizeSamples);
    reset();
}

void UtilityTunerPlugin::deinitialise()
{
    reset();
}

void UtilityTunerPlugin::reset()
{
    const float gLin = juce::Decibels::decibelsToGain(gainDb.load(std::memory_order_relaxed));
    const float sign = polarityInvert.load(std::memory_order_relaxed) ? -1.0f : 1.0f;
    smoothedGainLinear = gLin * sign;
    smoothedWidth = width.load(std::memory_order_relaxed);
    pitch.clear();
    bypassCrossfade.reset(isEnabled());
}

void UtilityTunerPlugin::applyToBuffer(const te::PluginRenderContext& fc)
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

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    const float targetGainDb = gainDb.load(std::memory_order_relaxed);
    const float targetSign = polarityInvert.load(std::memory_order_relaxed) ? -1.0f : 1.0f;
    const float targetGain = (targetGainDb == 0.0f ? 1.0f : juce::Decibels::decibelsToGain(targetGainDb)) * targetSign;
    const float targetWidth = width.load(std::memory_order_relaxed);
    const bool sumToMono = monoSum.load(std::memory_order_relaxed);
    const bool capturePitch = tunerReaders.load(std::memory_order_relaxed) > 0;

    if (! capturePitch && ! sumToMono && targetGain == 1.0f && smoothedGainLinear == 1.0f
        && targetWidth == 1.0f && smoothedWidth == 1.0f && bypassCrossfade.isSettledEnabled(enabled))
        return;

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    // The tuner hears the sound as it comes in, and only while someone looks at it.
    if (capturePitch)
        pitch.write(ch0, ch1, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        float l = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
        float r = ch1 != nullptr ? (std::isfinite(ch1[i]) ? ch1[i] : 0.0f) : l;

        const float monoIn = ch1 != nullptr ? 0.5f * (l + r) : l;

        smoothedGainLinear += smoothAlpha * (targetGain - smoothedGainLinear);
        smoothedWidth += smoothAlpha * (targetWidth - smoothedWidth);

        if (ch1 != nullptr) {
            if (sumToMono) {
                const float out = monoIn * smoothedGainLinear;
                const float clean = (std::isfinite(out) && out != 0.0f) ? out : 0.0f;
                ch0[i] = clean;
                ch1[i] = clean;
            } else {
                const float mid = 0.5f * (l + r);
                const float side = 0.5f * (l - r) * smoothedWidth;
                const float outL = (mid + side) * smoothedGainLinear;
                const float outR = (mid - side) * smoothedGainLinear;
                ch0[i] = (std::isfinite(outL) && outL != 0.0f) ? outL : 0.0f;
                ch1[i] = (std::isfinite(outR) && outR != 0.0f) ? outR : 0.0f;
            }
        } else {
            const float out = l * smoothedGainLinear;
            ch0[i] = (std::isfinite(out) && out != 0.0f) ? out : 0.0f;
        }
    }

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

void UtilityTunerPlugin::setGainDb(float db)
{
    const float v = sanitizeFloat(db, 0.0f, kMinGainDb, kMaxGainDb);
    gainDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kGainDbId, v, getUndoManager());
}

void UtilityTunerPlugin::setPolarityInvert(bool invert)
{
    polarityInvert.store(invert, std::memory_order_relaxed);
    setPropertySafely(kPolarityInvertId, invert, getUndoManager());
}

void UtilityTunerPlugin::setWidth(float stereoWidth)
{
    const float v = sanitizeFloat(stereoWidth, 1.0f, kMinWidth, kMaxWidth);
    width.store(v, std::memory_order_relaxed);
    setPropertySafely(kWidthId, v, getUndoManager());
}

void UtilityTunerPlugin::setMonoSum(bool mono)
{
    monoSum.store(mono, std::memory_order_relaxed);
    setPropertySafely(kMonoSumId, mono, getUndoManager());
}

juce::String UtilityTunerPlugin::midiNoteToName(int midiNote)
{
    const int clamped = std::clamp(midiNote, 0, 127);
    return juce::MidiMessage::getMidiNoteName(clamped, true, true, 4);
}

void UtilityTunerPlugin::flushPluginStateToValueTree()
{
    if (canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    te::Plugin::flushPluginStateToValueTree();
}

void UtilityTunerPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    loadFromValueTree(v);

    if (canMutateValueTreeSafely())
        writeAllToValueTree(getUndoManager());
}

void UtilityTunerPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop)
{
    if (!updatingValueTree && tree == state) {
        if (prop == kGainDbId)
            gainDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 0.0f, kMinGainDb, kMaxGainDb), std::memory_order_relaxed);
        else if (prop == kPolarityInvertId)
            polarityInvert.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kWidthId)
            width.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 1.0f, kMinWidth, kMaxWidth), std::memory_order_relaxed);
        else if (prop == kMonoSumId)
            monoSum.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);

        followLinkedSettings(*this);
    }

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

void UtilityTunerPlugin::writeAllToValueTree(juce::UndoManager* um)
{
    updatingValueTree = true;
    state.setProperty(kGainDbId, gainDb.load(std::memory_order_relaxed), um);
    state.setProperty(kPolarityInvertId, polarityInvert.load(std::memory_order_relaxed), um);
    state.setProperty(kWidthId, width.load(std::memory_order_relaxed), um);
    state.setProperty(kMonoSumId, monoSum.load(std::memory_order_relaxed), um);
    updatingValueTree = false;
    followLinkedSettings(*this);
}

void UtilityTunerPlugin::loadFromValueTree(const juce::ValueTree& sourceTree)
{
    if (!sourceTree.isValid())
        return;

    if (sourceTree.hasProperty(kGainDbId))
        gainDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kGainDbId)), 0.0f, kMinGainDb, kMaxGainDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kPolarityInvertId))
        polarityInvert.store(static_cast<bool>(sourceTree.getProperty(kPolarityInvertId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kWidthId))
        width.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kWidthId)), 1.0f, kMinWidth, kMaxWidth), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kMonoSumId))
        monoSum.store(static_cast<bool>(sourceTree.getProperty(kMonoSumId)), std::memory_order_relaxed);
}

void UtilityTunerPlugin::setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um)
{
    if (!canMutateValueTreeSafely())
        return;

    updatingValueTree = true;
    state.setProperty(id, value, um);
    updatingValueTree = false;
    followLinkedSettings(*this);
}

} // namespace kantus
