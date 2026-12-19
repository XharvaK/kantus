#include "dsp/TrimProcessor.h"
#include "dsp/PluginParameterDetach.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kTrimDbId { "trimDb" };

juce::String formatDb(float value)
{
    return (value > 0.05f ? "+" : "") + juce::String(value, 1) + " dB";
}

} // namespace

const char* TrimPlugin::xmlTypeName = "kantusTrim";

float TrimPlugin::sanitizeDb(float value) noexcept
{
    if (! std::isfinite(value))
        return 0.0f;
    return juce::jlimit(kMinTrimDb, kMaxTrimDb, value);
}

TrimPlugin::TrimPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();
    trimDbValue.referTo(state, kTrimDbId, um, 0.0f);

    trimParam = addParam("trimDb", "Trim",
                         juce::NormalisableRange<float> { kMinTrimDb, kMaxTrimDb, 0.1f },
                         formatDb,
                         [](const juce::String& text) {
                             return juce::jlimit(kMinTrimDb, kMaxTrimDb, text.getFloatValue());
                         });
    trimParam->attachToCurrentValue(trimDbValue);

    trimDbAtomic.store(sanitizeDb(trimDbValue.get()), std::memory_order_relaxed);
    smoothedGain = juce::Decibels::decibelsToGain(getEffectiveGainDb());
}

TrimPlugin::~TrimPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void TrimPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0)
                          ? info.sampleRate
                          : 48000.0;
    smoothAlpha = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.010 * audioSampleRate)));
    bypassCrossfade.prepare(audioSampleRate, info.blockSizeSamples);
    reset();
}

void TrimPlugin::deinitialise()
{
    reset();
}

void TrimPlugin::reset()
{
    smoothedGain = juce::Decibels::decibelsToGain(getEffectiveGainDb());
    bypassCrossfade.reset(isEnabled());
}

void TrimPlugin::applyToBuffer(const te::PluginRenderContext& fc)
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

    const float effectiveDb = getEffectiveGainDb();
    const float targetGain = effectiveDb == 0.0f ? 1.0f : juce::Decibels::decibelsToGain(effectiveDb);
    float* chPtrs[2] {
        buffer.getWritePointer(0, startSample),
        numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr
    };

    // Fast path when settled: unity is an exact no-op; constant gain scales per channel (P1 D-18).
    if (smoothedGain == targetGain) {
        if (targetGain != 1.0f) {
            for (int channel = 0; channel < numChannels; ++channel) {
                float* data = chPtrs[channel];
                for (int sample = 0; sample < numSamples; ++sample)
                    data[sample] *= targetGain;
            }
        }
        bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
        return;
    }

    // One ramp for the whole block, shared by every channel, with the
    // end-of-block gain stored back so the next block continues the ramp.
    float gain = smoothedGain;

    for (int sample = 0; sample < numSamples; ++sample) {
        gain += smoothAlpha * (targetGain - gain);

        chPtrs[0][sample] *= gain;
        if (chPtrs[1] != nullptr)
            chPtrs[1][sample] *= gain;
    }

    if (std::abs(targetGain - gain) < 1.0e-6f)
        gain = targetGain;

    smoothedGain = gain;
    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

void TrimPlugin::setTrimDb(float db, juce::UndoManager* um)
{
    const float clamped = sanitizeDb(db);
    state.setProperty(kTrimDbId, clamped, um);

    if (trimParam != nullptr)
        trimParam->updateFromAttachedValue();

    trimDbAtomic.store(clamped, std::memory_order_relaxed);
}

void TrimPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void TrimPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, trimDbValue);

    if (trimParam != nullptr)
        trimParam->updateFromAttachedValue();

    trimDbAtomic.store(sanitizeDb(trimDbValue.get()), std::memory_order_relaxed);
}

void TrimPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop)
{
    if (tree == state && prop == kTrimDbId)
        trimDbAtomic.store(sanitizeDb(static_cast<float>(tree.getProperty(prop))), std::memory_order_relaxed);

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

TrimPlugin* TrimPlugin::findOnTrack(te::Track& track)
{
    for (auto* plugin : track.pluginList) {
        if (auto* trim = dynamic_cast<TrimPlugin*>(plugin))
            return trim;
    }
    return nullptr;
}

const TrimPlugin* TrimPlugin::findOnTrack(const te::Track& track)
{
    for (auto* plugin : track.pluginList) {
        if (auto* trim = dynamic_cast<const TrimPlugin*>(plugin))
            return trim;
    }
    return nullptr;
}

} // namespace kantus
