#include "dsp/StudioMeterPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include <algorithm>
#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kTargetId { "targetLufs" };

float linearSqToDb(float sq, float offsetDb = 0.0f) noexcept
{
    if (sq <= 1.0e-10f || ! std::isfinite(sq))
        return -100.0f;
    return std::clamp(10.0f * std::log10(sq) + offsetDb, -100.0f, 6.0f);
}

float ampToDb(float amp) noexcept
{
    if (amp <= 1.0e-5f || ! std::isfinite(amp))
        return -100.0f;
    return std::clamp(20.0f * std::log10(amp), -100.0f, 6.0f);
}

} // namespace

const char* StudioMeterPlugin::xmlTypeName = "kantusStudioMeter";

juce::ValueTree StudioMeterPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioMeterPlugin::getTargetNames()
{
    return { "Streaming -14 LUFS", "Broadcast -16 LUFS", "Club -9 LUFS" };
}

StudioMeterPlugin::StudioMeterPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    targetValue.referTo(state, kTargetId, um, 0.0f);
    targetParam = addParam("targetLufs", "Target", juce::NormalisableRange<float> { 0.0f, 2.0f, 1.0f },
                           [](float v) { return getTargetNames()[juce::jlimit(0, 2, juce::roundToInt(v))]; },
                           [](const juce::String& s) {
                               const int idx = getTargetNames().indexOf(s.trim(), true);
                               return static_cast<float>(idx >= 0 ? idx : 0);
                           });
    targetParam->attachToCurrentValue(targetValue);
}

StudioMeterPlugin::~StudioMeterPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void StudioMeterPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    reset();
}

void StudioMeterPlugin::deinitialise()
{
    reset();
}

void StudioMeterPlugin::reset()
{
    envRmsL = 0.0f;
    envRmsR = 0.0f;
    envMomentary = 0.0f;
    envShortTerm = 0.0f;
    corrNum = 0.0f;
    corrDenL = 0.0f;
    corrDenR = 0.0f;
    peakLeftDb.store(-100.0f, std::memory_order_relaxed);
    peakRightDb.store(-100.0f, std::memory_order_relaxed);
    rmsLeftDb.store(-100.0f, std::memory_order_relaxed);
    rmsRightDb.store(-100.0f, std::memory_order_relaxed);
    momentaryLufs.store(-100.0f, std::memory_order_relaxed);
    shortTermLufs.store(-100.0f, std::memory_order_relaxed);
    correlation.store(1.0f, std::memory_order_relaxed);
    maxPeakDb.store(-100.0f, std::memory_order_relaxed);
}

void StudioMeterPlugin::resetHold() noexcept
{
    holdResetRequested.store(true, std::memory_order_relaxed);
    maxPeakDb.store(-100.0f, std::memory_order_relaxed);
}

void StudioMeterPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    if (! isEnabled())
        return;

    juce::ScopedNoDenormals noDenormals;

    if (holdResetRequested.exchange(false, std::memory_order_relaxed))
        maxPeakDb.store(-100.0f, std::memory_order_relaxed);

    const auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    const float* ch0 = buffer.getReadPointer(0, startSample);
    const float* ch1 = numChannels > 1 ? buffer.getReadPointer(1, startSample) : ch0;

    const float sr = static_cast<float>(audioSampleRate);
    const float alphaRms = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.300f * sr));
    const float alphaMom = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.400f * sr));
    const float alphaShort = 1.0f - std::exp(-1.0f / std::max(1.0f, 3.000f * sr));

    float blockPeakL = 0.0f;
    float blockPeakR = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
        const float l = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
        const float r = std::isfinite(ch1[i]) ? ch1[i] : 0.0f;

        blockPeakL = std::max(blockPeakL, std::abs(l));
        blockPeakR = std::max(blockPeakR, std::abs(r));

        const float sqL = l * l;
        const float sqR = r * r;
        const float energy = 0.5f * (sqL + sqR);

        envRmsL += alphaRms * (sqL - envRmsL);
        envRmsR += alphaRms * (sqR - envRmsR);
        envMomentary += alphaMom * (energy - envMomentary);
        envShortTerm += alphaShort * (energy - envShortTerm);

        corrNum += alphaRms * ((l * r) - corrNum);
        corrDenL += alphaRms * (sqL - corrDenL);
        corrDenR += alphaRms * (sqR - corrDenR);
    }

    const float pLDb = ampToDb(blockPeakL);
    const float pRDb = ampToDb(blockPeakR);
    peakLeftDb.store(pLDb, std::memory_order_relaxed);
    peakRightDb.store(pRDb, std::memory_order_relaxed);
    rmsLeftDb.store(linearSqToDb(envRmsL), std::memory_order_relaxed);
    rmsRightDb.store(linearSqToDb(envRmsR), std::memory_order_relaxed);

    // ITU-R BS.1770 mean-square offset (-0.691 dB for stereo summed channels).
    momentaryLufs.store(linearSqToDb(envMomentary * 2.0f, -0.691f), std::memory_order_relaxed);
    shortTermLufs.store(linearSqToDb(envShortTerm * 2.0f, -0.691f), std::memory_order_relaxed);

    const float denom = std::sqrt(std::max(0.0f, corrDenL * corrDenR));
    const float corr = denom > 1.0e-8f ? std::clamp(corrNum / denom, -1.0f, 1.0f) : 1.0f;
    correlation.store(corr, std::memory_order_relaxed);

    const float prevMax = maxPeakDb.load(std::memory_order_relaxed);
    const float blockMax = std::max(pLDb, pRDb);
    if (blockMax > prevMax)
        maxPeakDb.store(blockMax, std::memory_order_relaxed);
}

void StudioMeterPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioMeterPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, targetValue);
    if (targetParam != nullptr)
        targetParam->updateFromAttachedValue();
}

int StudioMeterPlugin::getTargetPresetIndex() const noexcept
{
    const float v = targetParam != nullptr ? targetParam->getCurrentValue() : 0.0f;
    return juce::jlimit(0, 2, juce::roundToInt(v));
}

float StudioMeterPlugin::getTargetLufsDb() const noexcept
{
    switch (getTargetPresetIndex()) {
        case 1:  return -16.0f;
        case 2:  return -9.0f;
        case 0:
        default: return -14.0f;
    }
}

StudioMeterPlugin::MeterSnapshot StudioMeterPlugin::getSnapshot() const noexcept
{
    MeterSnapshot snap;
    snap.peakLeftDb = peakLeftDb.load(std::memory_order_relaxed);
    snap.peakRightDb = peakRightDb.load(std::memory_order_relaxed);
    snap.rmsLeftDb = rmsLeftDb.load(std::memory_order_relaxed);
    snap.rmsRightDb = rmsRightDb.load(std::memory_order_relaxed);
    snap.momentaryLufs = momentaryLufs.load(std::memory_order_relaxed);
    snap.shortTermLufs = shortTermLufs.load(std::memory_order_relaxed);
    snap.correlation = correlation.load(std::memory_order_relaxed);
    snap.maxPeakDb = maxPeakDb.load(std::memory_order_relaxed);
    return snap;
}

} // namespace kantus
