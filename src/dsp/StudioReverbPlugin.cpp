#include "dsp/StudioReverbPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kModeId { "mode" };
const juce::Identifier kPreDelayId { "preDelayMs" };
const juce::Identifier kDecayId { "decaySec" };
const juce::Identifier kSizeId { "size" };
const juce::Identifier kDampingId { "dampingHz" };
const juce::Identifier kLowCutId { "lowCutHz" };
const juce::Identifier kHighCutId { "highCutHz" };
const juce::Identifier kModDepthId { "modDepth" };
const juce::Identifier kWidthId { "width" };
const juce::Identifier kDryId { "dryPct" };
const juce::Identifier kWetId { "wetPct" };

constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
/// 3 * ln(10): a line of length L samples gives gain 10^(-3 L / D) = exp(-this * L / D).
constexpr float kThreeDecadesNepers = 6.9077552790f;

float fastSin(float phase) noexcept
{
    constexpr int kLutSize = 2048;
    constexpr int kLutMask = kLutSize - 1;
    static const auto kTable = [] {
        std::array<float, kLutSize + 1> t {};
        for (int i = 0; i <= kLutSize; ++i)
            t[static_cast<std::size_t>(i)] = std::sin(kTwoPi * static_cast<float>(i) / static_cast<float>(kLutSize));
        return t;
    }();
    const float norm = phase * (static_cast<float>(kLutSize) / kTwoPi);
    const int i0 = static_cast<int>(norm) & kLutMask;
    const float frac = norm - std::floor(norm);
    return kTable[static_cast<std::size_t>(i0)]
           + frac * (kTable[static_cast<std::size_t>(i0 + 1)] - kTable[static_cast<std::size_t>(i0)]);
}

/** Studio Room, Vocal Plate, Lush Concert Hall, Wood Chamber, Shimmer, IR Studio.
    IR Studio reuses the Studio Room table while no impulse response is loaded. */
const float kBaseLineMs[StudioReverbPlugin::kNumModes][8] = {
    { 17.3f, 19.9f, 23.1f, 26.3f, 29.7f, 31.9f, 35.3f, 37.9f },
    { 11.9f, 13.7f, 16.1f, 18.7f, 20.9f, 23.3f, 25.7f, 28.1f },
    { 41.3f, 47.9f, 53.1f, 59.7f, 64.3f, 69.1f, 73.7f, 79.3f },
    { 8.9f, 10.3f, 12.1f, 13.9f, 15.7f, 17.3f, 19.1f, 21.1f },
    { 43.1f, 49.7f, 55.3f, 61.9f, 66.7f, 71.3f, 75.7f, 81.1f },
    { 17.3f, 19.9f, 23.1f, 26.3f, 29.7f, 31.9f, 35.3f, 37.9f },
};

/** Diffuser lengths in milliseconds, one set per mode. */
const float kDiffuserMs[StudioReverbPlugin::kNumModes][4] = {
    { 4.7f, 3.6f, 12.7f, 9.3f },
    { 3.1f, 2.7f, 8.3f, 6.7f },
    { 6.7f, 5.3f, 15.1f, 11.3f },
    { 2.9f, 2.3f, 6.1f, 4.9f },
    { 7.3f, 5.9f, 13.9f, 10.1f },
    { 4.7f, 3.6f, 12.7f, 9.3f },
};

constexpr float kDiffuserGain[StudioReverbPlugin::kNumModes] = { 0.62f, 0.68f, 0.58f, 0.55f, 0.66f, 0.62f };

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

} // namespace

const char* StudioReverbPlugin::xmlTypeName = "kantusStudioReverb";

juce::ValueTree StudioReverbPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioReverbPlugin::getModeNames()
{
    return { "Studio Room", "Vocal Plate", "Lush Concert Hall",
             "Wood Chamber", "Shimmer", "IR Studio" };
}

//==============================================================================
StudioReverbPlugin::StudioReverbPlugin(te::PluginCreationInfo info)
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

    modeValue.referTo(state, kModeId, um, 0.0f);
    modeParam = addParam("mode", "Mode", juce::NormalisableRange<float> { 0.0f, 5.0f, 1.0f },
                         modeToString, modeFromString);
    modeParam->attachToCurrentValue(modeValue);

    const auto formatMs = [](float value) { return juce::String(value, 1) + " ms"; };
    const auto formatSeconds = [](float value) { return juce::String(value, 2) + " s"; };
    const auto formatPercent = [](float value) { return juce::String(juce::roundToInt(value)) + " %"; };
    const auto formatHz = [](float value) {
        return value >= 1000.0f ? juce::String(value / 1000.0f, 1) + " kHz"
                                : juce::String(juce::roundToInt(value)) + " Hz";
    };

    preDelayValue.referTo(state, kPreDelayId, um, 12.0f);
    preDelayParam = addParam("preDelayMs", "Pre-Delay", juce::NormalisableRange<float> { 0.0f, 150.0f, 0.1f },
                             formatMs,
                             [](const juce::String& text) { return juce::jlimit(0.0f, 150.0f, text.getFloatValue()); });
    preDelayParam->attachToCurrentValue(preDelayValue);

    decayValue.referTo(state, kDecayId, um, 2.4f);
    decayParam = addParam("decaySec", "Decay", juce::NormalisableRange<float> { 0.20f, 16.0f, 0.01f },
                          formatSeconds,
                          [](const juce::String& text) { return juce::jlimit(0.20f, 16.0f, text.getFloatValue()); });
    decayParam->attachToCurrentValue(decayValue);

    sizeValue.referTo(state, kSizeId, um, 55.0f);
    sizeParam = addParam("size", "Size", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                         formatPercent,
                         [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    sizeParam->attachToCurrentValue(sizeValue);

    dampingValue.referTo(state, kDampingId, um, 9000.0f);
    dampingParam = addParam("dampingHz", "Damping", juce::NormalisableRange<float> { 1000.0f, 18000.0f, 1.0f },
                            formatHz,
                            [](const juce::String& text) { return juce::jlimit(1000.0f, 18000.0f, text.getFloatValue()); });
    dampingParam->attachToCurrentValue(dampingValue);

    lowCutValue.referTo(state, kLowCutId, um, 30.0f);
    lowCutParam = addParam("lowCutHz", "Low Cut", juce::NormalisableRange<float> { 20.0f, 600.0f, 1.0f },
                           formatHz,
                           [](const juce::String& text) { return juce::jlimit(20.0f, 600.0f, text.getFloatValue()); });
    lowCutParam->attachToCurrentValue(lowCutValue);

    highCutValue.referTo(state, kHighCutId, um, 18000.0f);
    highCutParam = addParam("highCutHz", "High Cut", juce::NormalisableRange<float> { 2000.0f, 20000.0f, 1.0f },
                            formatHz,
                            [](const juce::String& text) { return juce::jlimit(2000.0f, 20000.0f, text.getFloatValue()); });
    highCutParam->attachToCurrentValue(highCutValue);

    modDepthValue.referTo(state, kModDepthId, um, 25.0f);
    modDepthParam = addParam("modDepth", "Modulation", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                             formatPercent,
                             [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    modDepthParam->attachToCurrentValue(modDepthValue);

    widthValue.referTo(state, kWidthId, um, 100.0f);
    widthParam = addParam("width", "Width", juce::NormalisableRange<float> { 0.0f, 150.0f, 1.0f },
                          formatPercent,
                          [](const juce::String& text) { return juce::jlimit(0.0f, 150.0f, text.getFloatValue()); });
    widthParam->attachToCurrentValue(widthValue);

    dryValue.referTo(state, kDryId, um, 100.0f);
    dryParam = addParam("dryPct", "Dry", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                        formatPercent,
                        [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    dryParam->attachToCurrentValue(dryValue);

    wetValue.referTo(state, kWetId, um, 20.0f);
    wetParam = addParam("wetPct", "Wet", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.5f },
                        formatPercent,
                        [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    wetParam->attachToCurrentValue(wetValue);
}

StudioReverbPlugin::~StudioReverbPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

//==============================================================================
int StudioReverbPlugin::getCurrentMode() const
{
    if (modeParam == nullptr)
        return kStudioRoomMode;

    return juce::jlimit(0, kNumModes - 1, juce::roundToInt(modeParam->getCurrentValue()));
}

double StudioReverbPlugin::getTailLength() const
{
    const double decay = decayParam != nullptr ? static_cast<double>(decayParam->getCurrentValue()) : 2.4;

    return juce::jlimit(0.3, 20.0, decay + 1.0);
}

double StudioReverbPlugin::getLatencySeconds()
{
    // JUCE's default convolution is zero latency, so this is 0 and constant across modes.
    // A non-zero value would have to come with a matching delay on the dry path.
    return audioSampleRate > 0.0
               ? static_cast<double>(convolutionLatencySamples.load(std::memory_order_relaxed)) / audioSampleRate
               : 0.0;
}

//==============================================================================
void StudioReverbPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    preparedBlockSize = juce::jmax(32, info.blockSizeSamples);

    irFile = findBundledImpulseFile();
    irFileAvailable = irFile.existsAsFile();

    prepareBuffers();
    bypassCrossfade.prepare(audioSampleRate, preparedBlockSize);
    resetState();
    bypassCrossfade.reset(isEnabled());

    if (getCurrentMode() == kIrStudioMode) {
        loadBundledImpulseResponse();

        // An offline render (export, freeze, analysis) runs faster than real time, so the first
        // blocks would beat JUCE's background load and the render would depend on timing. Every
        // render path holds the Edit's render status, which frees the live playback context, and
        // initialise then runs off the audio thread: waiting here is safe.
        if (edit.isRendering())
            waitForImpulseResponse(kOfflineRenderIrWaitMs);
    }
}

void StudioReverbPlugin::deinitialise()
{
    resetState();
    bypassCrossfade.reset(isEnabled());
}

void StudioReverbPlugin::prepareBuffers()
{
    const int lineSize = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxLineSeconds * audioSampleRate)) + 8);
    const int diffuserMax = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxDiffuserSeconds * audioSampleRate)) + 8);
    const int preDelaySize = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxPreDelaySeconds * audioSampleRate)) + 8);
    const int grainSize = juce::jmax(64, static_cast<int>(std::ceil(0.03 * audioSampleRate)));
    const int octaverSize = nextPowerOfTwo(grainSize * 2 + 8);

    for (auto& tank : tanks) {
        for (auto& line : tank.lines) {
            line.buffer.assign(static_cast<std::size_t>(lineSize), 0.0f);
            line.mask = lineSize - 1;
            line.writePos = 0;
            line.length = 100.0f;
            line.targetLength = 100.0f;
            line.lfoPhase = 0.0f;
            line.lfoIncrement = 0.0f;
            line.dampState = 0.0f;
            line.dcState = 0.0f;
            line.highCutState = 0.0f;
        }

        for (auto* set : { &tank.diffusersLeft, &tank.diffusersRight }) {
            for (auto& diffuser : *set) {
                diffuser.buffer.assign(static_cast<std::size_t>(diffuserMax), 0.0f);
                diffuser.mask = diffuserMax - 1;
                diffuser.writePos = 0;
                diffuser.length = 1.0f;
                diffuser.targetLength = 1.0f;
                diffuser.gain = 0.6f;
            }
        }

        tank.preDelay.left.assign(static_cast<std::size_t>(preDelaySize), 0.0f);
        tank.preDelay.right.assign(static_cast<std::size_t>(preDelaySize), 0.0f);
        tank.preDelay.mask = preDelaySize - 1;
        tank.preDelay.writePos = 0;

        tank.octaver.buffer.assign(static_cast<std::size_t>(octaverSize), 0.0f);
        tank.octaver.mask = octaverSize - 1;
        tank.octaver.writePos = 0;
        tank.octaver.phase = 0.0f;
        tank.octaver.grainSamples = static_cast<float>(grainSize);
        tank.octaver.invGrainSamples = 1.0f / juce::jmax(16.0f, tank.octaver.grainSamples);

        tank.hadamardScratch.fill(0.0f);
        tank.mode = kStudioRoomMode;
        tank.primed = false;
    }

    wetBufferSize = juce::jmax(2048, preparedBlockSize * 2);

    for (auto& channel : fadeScratch)
        channel.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);

    gainDry.assign(static_cast<std::size_t>(wetBufferSize), 1.0f);
    gainWet.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);
    gainWidth.assign(static_cast<std::size_t>(wetBufferSize), 1.0f);
    gainDecay.assign(static_cast<std::size_t>(wetBufferSize), 2.4f);
    coeffDamping.assign(static_cast<std::size_t>(wetBufferSize), 0.5f);
    coeffLowCut.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);
    coeffHighCut.assign(static_cast<std::size_t>(wetBufferSize), 1.0f);
    gainModDepth.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);
    preDelayValues.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);
    monoRight.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);

    convolutionScratchSize = juce::jmax(512, preparedBlockSize);
    for (auto& channel : convolutionScratch)
        channel.assign(static_cast<std::size_t>(convolutionScratchSize), 0.0f);

    lengthCoefficient = 1.0f - std::exp(-1.0f / (kLengthGlideSeconds * static_cast<float>(audioSampleRate)));

    const float gainCoefficient = 1.0f - std::exp(-1.0f / (kGainSmoothSeconds * static_cast<float>(audioSampleRate)));
    const float cutoffCoefficient = 1.0f - std::exp(-1.0f / (kCutoffSmoothSeconds * static_cast<float>(audioSampleRate)));
    dryGainSmooth.coefficient = gainCoefficient;
    wetGainSmooth.coefficient = gainCoefficient;
    widthSmooth.coefficient = gainCoefficient;
    decaySmooth.coefficient = gainCoefficient;
    modDepthSmooth.coefficient = gainCoefficient;
    preDelaySmooth.coefficient = lengthCoefficient;
    dampingOctSmooth.coefficient = cutoffCoefficient;
    lowCutOctSmooth.coefficient = cutoffCoefficient;
    highCutOctSmooth.coefficient = cutoffCoefficient;
    lastDampingTargetHz = -1.0f;
    lastLowCutTargetHz = -1.0f;
    lastHighCutTargetHz = -1.0f;

    crossfadeLength = juce::jmax(1, juce::roundToInt(kCrossfadeSeconds * static_cast<float>(audioSampleRate)));

    prepareConvolution();
}

void StudioReverbPlugin::resetTank(Tank& tank) noexcept
{
    for (auto& line : tank.lines) {
        std::fill(line.buffer.begin(), line.buffer.end(), 0.0f);
        line.writePos = 0;
        line.dampState = 0.0f;
        line.dcState = 0.0f;
        line.highCutState = 0.0f;
        line.lfoPhase = 0.0f;
    }

    for (auto* set : { &tank.diffusersLeft, &tank.diffusersRight })
        for (auto& diffuser : *set) {
            std::fill(diffuser.buffer.begin(), diffuser.buffer.end(), 0.0f);
            diffuser.writePos = 0;
        }

    std::fill(tank.preDelay.left.begin(), tank.preDelay.left.end(), 0.0f);
    std::fill(tank.preDelay.right.begin(), tank.preDelay.right.end(), 0.0f);
    tank.preDelay.writePos = 0;

    std::fill(tank.octaver.buffer.begin(), tank.octaver.buffer.end(), 0.0f);
    tank.octaver.writePos = 0;
    tank.octaver.phase = 0.0f;

    tank.hadamardScratch.fill(0.0f);
    tank.primed = false;
    tank.inputFadeDone = 0;
    tank.inputFadeLength = 0;
}

void StudioReverbPlugin::resetState() noexcept
{
    for (auto& tank : tanks)
        resetTank(tank);

    hasActivePath = false;
    crossfading = false;
    crossfadeDone = 0;
    activeTank = 0;
    outgoingTank = 1;
    smoothersPrimed = false;

    for (auto& channel : fadeScratch)
        std::fill(channel.begin(), channel.end(), 0.0f);

    for (auto& scratch : convolutionScratch)
        std::fill(scratch.begin(), scratch.end(), 0.0f);
}

void StudioReverbPlugin::prepareConvolution()
{
    convolutionSpec.sampleRate = audioSampleRate;
    convolutionSpec.maximumBlockSize = static_cast<juce::uint32>(convolutionScratchSize);
    convolutionSpec.numChannels = 2;
    convolution.prepare(convolutionSpec);
    convolutionPrepared = true;
    impulseReady = false;
}

void StudioReverbPlugin::reset()
{
    if (impulseReady.load(std::memory_order_relaxed))
        convolution.reset();

    if (! tanks[0].lines[0].buffer.empty())
        resetState();

    bypassCrossfade.reset(isEnabled());
}

//==============================================================================
juce::File StudioReverbPlugin::findBundledImpulseFile()
{
    static const char* const kNames[] = {
        "resources/impulses/studio_room_ir.wav",
        "resources/impulses/studio_room.wav",
        "resources/impulses/kantus_studio_room.wav",
    };

    juce::Array<juce::File> roots;
    auto executableDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();

    for (int i = 0; i < 6; ++i) {
        if (! executableDir.isDirectory())
            break;

        roots.addIfNotAlreadyThere(executableDir);
        executableDir = executableDir.getParentDirectory();
    }

    auto workingDir = juce::File::getCurrentWorkingDirectory();

    for (int i = 0; i < 6; ++i) {
        if (! workingDir.isDirectory())
            break;

        roots.addIfNotAlreadyThere(workingDir);
        workingDir = workingDir.getParentDirectory();
    }

    for (const auto& root : roots)
        for (const auto* name : kNames) {
            const auto file = root.getChildFile(name);

            if (file.existsAsFile())
                return file;
        }

    return {};
}

bool StudioReverbPlugin::loadBundledImpulseResponse()
{
    if (irLoadIssued.load(std::memory_order_relaxed))
        return true;

    if (! convolutionPrepared || ! irFileAvailable)
        return false;

    // JUCE reads and builds the impulse response on its background thread, and installs it on
    // the next process() call. This call itself is wait-free, so the audio thread may make it.
    convolution.loadImpulseResponse(irFile,
                                    juce::dsp::Convolution::Stereo::yes,
                                    juce::dsp::Convolution::Trim::yes,
                                    0,
                                    juce::dsp::Convolution::Normalise::yes);

    irLoadIssued.store(true, std::memory_order_relaxed);
    return true;
}

bool StudioReverbPlugin::updateImpulseReadiness() noexcept
{
    if (impulseReady.load(std::memory_order_relaxed))
        return true;

    if (! irLoadIssued.load(std::memory_order_relaxed))
        return false;

    // The default engine holds a one-sample identity, so only a longer IR counts as loaded.
    if (convolution.getCurrentIRSize() <= kIdentityIrSize)
        return false;

    convolutionLatencySamples.store(convolution.getLatency(), std::memory_order_relaxed);
    impulseReady.store(true, std::memory_order_release);
    return true;
}

bool StudioReverbPlugin::waitForImpulseResponse(int timeoutMs)
{
    if (isImpulseResponseReady())
        return true;

    if (! convolutionPrepared || ! irLoadIssued.load(std::memory_order_relaxed))
        return false;

    const double deadline = juce::Time::getMillisecondCounterHiRes() + static_cast<double>(juce::jmax(0, timeoutMs));

    for (;;) {
        // prepare() first waits for queued loads, then installs the finished engine. JUCE documents
        // this as the way to make the latest impulse response active for the next process() call.
        convolution.prepare(convolutionSpec);

        if (updateImpulseReadiness())
            return true;

        if (juce::Time::getMillisecondCounterHiRes() >= deadline)
            return false;

        juce::Thread::sleep(5);
    }
}

//==============================================================================
void StudioReverbPlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioReverbPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, modeValue, preDelayValue, decayValue, sizeValue, dampingValue,
                                     lowCutValue, highCutValue, modDepthValue, widthValue, dryValue, wetValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();

    if (getCurrentMode() == kIrStudioMode)
        loadBundledImpulseResponse();
}

//==============================================================================
void StudioReverbPlugin::fillRuntimeParams(RuntimeParams& params) const noexcept
{
    const auto value = [](const te::AutomatableParameter::Ptr& parameter, float fallback) {
        return parameter != nullptr ? parameter->getCurrentValue() : fallback;
    };

    const float preDelayLimit = static_cast<float>(tanks[0].preDelay.mask - 2);

    params.mode = juce::jlimit(0, kNumModes - 1, juce::roundToInt(value(modeParam, 0.0f)));
    params.preDelaySamples = juce::jlimit(0.0f, preDelayLimit,
                                          value(preDelayParam, 12.0f) * static_cast<float>(audioSampleRate) / 1000.0f);
    params.decaySeconds = juce::jlimit(0.20f, 16.0f, value(decayParam, 2.4f));
    params.sizeNorm = juce::jlimit(0.0f, 1.0f, value(sizeParam, 55.0f) / 100.0f);
    params.dampingHz = static_cast<float>(juce::jlimit(1.0, audioSampleRate * 0.49, static_cast<double>(value(dampingParam, 9000.0f))));
    params.lowCutHz = static_cast<float>(juce::jlimit(1.0, audioSampleRate * 0.49, static_cast<double>(value(lowCutParam, 30.0f))));
    params.highCutHz = static_cast<float>(juce::jlimit(1.0, audioSampleRate * 0.49, static_cast<double>(value(highCutParam, 18000.0f))));
    params.modDepthSamples = juce::jlimit(0.0f, 100.0f, value(modDepthParam, 25.0f))
                             * 0.12f * static_cast<float>(audioSampleRate / 48000.0);
    params.width = juce::jlimit(0.0f, 1.5f, value(widthParam, 100.0f) / 100.0f);
    params.dryGain = juce::jlimit(0.0f, 1.0f, value(dryParam, 100.0f) / 100.0f);
    params.wetGain = juce::jlimit(0.0f, 1.0f, value(wetParam, 20.0f) / 100.0f);
}

void StudioReverbPlugin::setSmoothingTargets(RuntimeParams& params) noexcept
{
    dryGainSmooth.target = params.dryGain;
    wetGainSmooth.target = params.wetGain;
    widthSmooth.target = params.width;
    decaySmooth.target = params.decaySeconds;
    modDepthSmooth.target = params.modDepthSamples;
    preDelaySmooth.target = params.preDelaySamples;

    if (params.dampingHz != lastDampingTargetHz) {
        lastDampingTargetHz = params.dampingHz;
        dampingOctSmooth.target = std::log2(params.dampingHz);
        lastDampingCoeff = coefficientForCutoff(params.dampingHz, audioSampleRate);
    }
    if (params.lowCutHz != lastLowCutTargetHz) {
        lastLowCutTargetHz = params.lowCutHz;
        lowCutOctSmooth.target = std::log2(params.lowCutHz);
        lastLowCutCoeff = coefficientForCutoff(params.lowCutHz, audioSampleRate);
    }
    if (params.highCutHz != lastHighCutTargetHz) {
        lastHighCutTargetHz = params.highCutHz;
        highCutOctSmooth.target = std::log2(params.highCutHz);
        lastHighCutCoeff = coefficientForCutoff(params.highCutHz, audioSampleRate);
    }
    params.dampingCoeff = lastDampingCoeff;
    params.lowCutCoeff = lastLowCutCoeff;
    params.highCutCoeff = lastHighCutCoeff;
}

void StudioReverbPlugin::updateTankTargets(Tank& tank, const RuntimeParams& params) noexcept
{
    const int mode = juce::jlimit(0, kNumModes - 1, tank.mode);
    const bool wideSpace = mode == 2 || mode == kShimmerMode;
    const float sizeScale = wideSpace ? (0.55f + 0.45f * params.sizeNorm)
                                      : (0.45f + 0.55f * params.sizeNorm);
    const float sampleRateScale = static_cast<float>(audioSampleRate / 1000.0);

    for (int i = 0; i < kNumLines; ++i) {
        auto& line = tank.lines[static_cast<std::size_t>(i)];
        const float target = juce::jlimit(4.0f, static_cast<float>(line.mask - 4),
                                          kBaseLineMs[mode][i] * sizeScale * sampleRateScale);

        line.targetLength = target;

        // Snap on the first block after a prepare, reset or start; afterwards the per-sample glide
        // in processAlgorithmic moves the length.
        if (! tank.primed)
            line.length = target;

        const float lfoRateHz = 0.23f + 0.037f * static_cast<float>(i);
        line.lfoIncrement = kTwoPi * lfoRateHz / static_cast<float>(audioSampleRate);
    }

    for (int d = 0; d < kNumDiffusers; ++d) {
        auto& left = tank.diffusersLeft[static_cast<std::size_t>(d)];
        auto& right = tank.diffusersRight[static_cast<std::size_t>(d)];

        const float leftTarget = juce::jlimit(4.0f, static_cast<float>(left.mask - 4),
                                              static_cast<float>(juce::roundToInt(kDiffuserMs[mode][d] * sampleRateScale)));
        const float rightTarget = juce::jlimit(4.0f, static_cast<float>(right.mask - 4),
                                               leftTarget + static_cast<float>(static_cast<int>(audioSampleRate / 44100.0) + 1));

        left.targetLength = leftTarget;
        right.targetLength = rightTarget;

        if (! tank.primed) {
            left.length = leftTarget;
            right.length = rightTarget;
        }

        left.gain = kDiffuserGain[mode];
        right.gain = kDiffuserGain[mode];
    }

    tank.primed = true;
}

void StudioReverbPlugin::switchPath(Path desired, bool fade) noexcept
{
    if (fade) {
        outgoingPath = activePath;
        outgoingTank = activeTank;
    }

    activePath = desired;
    crossfading = fade;
    crossfadeDone = 0;

    if (desired.convolution) {
        // Start the convolution from silence so no old history comes out after the switch, and fade
        // its input in, as an incoming tank's.
        convolution.reset();
        convolutionInputFadeDone = 0;
        convolutionInputFadeLength = fade ? crossfadeLength : 0;
        return;
    }

    // The incoming tank takes the spare slot, so the outgoing one keeps its state until the fade ends.
    activeTank = (fade && ! outgoingPath.convolution) ? 1 - outgoingTank : 0;

    auto& tank = tanks[static_cast<std::size_t>(activeTank)];
    resetTank(tank);
    tank.mode = desired.mode;

    // The new tank's output is only line reads, so it stays silent until its shortest line fills,
    // which is after the 20 ms crossfade. Its input therefore fades in instead of starting mid-cycle
    // (2026-12-08: the abrupt start, echoed at full weight, read -56.1 dBFS on T5).
    tank.inputFadeLength = fade ? crossfadeLength : 0;
}

void StudioReverbPlugin::choosePath(const RuntimeParams& params) noexcept
{
    Path desired;

    if (params.mode == kIrStudioMode && impulseReady.load(std::memory_order_relaxed))
        desired.convolution = true;
    else
        desired.mode = params.mode == kIrStudioMode ? kStudioRoomMode : params.mode;

    if (! hasActivePath) {
        switchPath(desired, false);
        hasActivePath = true;
        return;
    }

    // A change requested during a fade waits for the next block after the fade ends.
    if (crossfading || desired == activePath)
        return;

    switchPath(desired, true);
}

void StudioReverbPlugin::fillGains(int numSamples, const RuntimeParams& params) noexcept
{
    if (! smoothersPrimed) {
        dryGainSmooth.current = dryGainSmooth.target;
        wetGainSmooth.current = wetGainSmooth.target;
        widthSmooth.current = widthSmooth.target;
        decaySmooth.current = decaySmooth.target;
        dampingOctSmooth.current = dampingOctSmooth.target;
        lowCutOctSmooth.current = lowCutOctSmooth.target;
        highCutOctSmooth.current = highCutOctSmooth.target;
        modDepthSmooth.current = modDepthSmooth.target;
        preDelaySmooth.current = preDelaySmooth.target;
        smoothersPrimed = true;
    }

    const auto step = [](Smoothed& smoothed) noexcept {
        smoothed.current += smoothed.coefficient * (smoothed.target - smoothed.current);
        if (std::abs(smoothed.target - smoothed.current) < 1.0e-6f)
            smoothed.current = smoothed.target;
        return smoothed.current;
    };

    const auto stepCutoff = [this](Smoothed& smoothed, float settledCoeff) noexcept {
        if (smoothed.current == smoothed.target)
            return settledCoeff;
        smoothed.current += smoothed.coefficient * (smoothed.target - smoothed.current);
        if (std::abs(smoothed.target - smoothed.current) < 1.0e-6f) {
            smoothed.current = smoothed.target;
            return settledCoeff;
        }
        return coefficientForCutoff(std::exp2(smoothed.current), audioSampleRate);
    };

    // Each smoother advances once per sample here, so every path in a crossfade reads the same gains.
    for (int n = 0; n < numSamples; ++n) {
        const auto index = static_cast<std::size_t>(n);
        gainDry[index] = step(dryGainSmooth);
        gainWet[index] = step(wetGainSmooth);
        gainWidth[index] = step(widthSmooth);
        gainDecay[index] = step(decaySmooth);
        gainModDepth[index] = step(modDepthSmooth);
        preDelayValues[index] = step(preDelaySmooth);
        coeffDamping[index] = stepCutoff(dampingOctSmooth, params.dampingCoeff);
        coeffLowCut[index] = stepCutoff(lowCutOctSmooth, params.lowCutCoeff);
        coeffHighCut[index] = stepCutoff(highCutOctSmooth, params.highCutCoeff);
    }
}

//==============================================================================
float StudioReverbPlugin::readHermite(const float* buffer, int mask, int writePos, float delaySamples) noexcept
{
    // The whole part of the delay picks the samples, so the read never depends on float rounding
    // of writePos - delay and no index can reach past the buffer end.
    const int whole = static_cast<int>(delaySamples);
    const float fraction = delaySamples - static_cast<float>(whole);

    if (fraction == 0.0f)
        return buffer[(writePos - whole) & mask];

    int base = writePos - whole - 1;
    const float t = 1.0f - fraction;

    const float ym1 = buffer[(base - 1) & mask];
    const float y0 = buffer[base & mask];
    const float y1 = buffer[(base + 1) & mask];
    const float y2 = buffer[(base + 2) & mask];

    // Cubic Hermite, as in DSP for Vibecoders chapter 6.
    const float c0 = y0;
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);

    return ((c3 * t + c2) * t + c1) * t + c0;
}

float StudioReverbPlugin::readLinear(const float* buffer, int mask, int writePos, float delaySamples) noexcept
{
    float readPos = static_cast<float>(writePos) - delaySamples;

    // The delay is below the buffer size, so one wrap is enough.
    if (readPos < 0.0f)
        readPos += static_cast<float>(mask + 1);

    // Masking the index matters: a position of -1e-7 wrapped to size - 1e-7 rounds to exactly size,
    // and that index is one past the end of the buffer. The mask maps it to 0, which is correct.
    const int whole = static_cast<int>(readPos);
    const float fraction = readPos - static_cast<float>(whole);
    const int index = whole & mask;
    const float first = buffer[index];
    const float second = buffer[(index + 1) & mask];

    return first + fraction * (second - first);
}

float StudioReverbPlugin::processAllpass(Diffuser& diffuser, float input, float glide) noexcept
{
    diffuser.length += glide * (diffuser.targetLength - diffuser.length);

    const float delayed = readHermite(diffuser.buffer.data(), diffuser.mask, diffuser.writePos,
                                      juce::jlimit(3.0f, static_cast<float>(diffuser.mask - 3), diffuser.length));
    const float stored = input + diffuser.gain * delayed;
    const float output = delayed - diffuser.gain * stored;

    diffuser.buffer[static_cast<std::size_t>(diffuser.writePos)] = stored;
    diffuser.writePos = (diffuser.writePos + 1) & diffuser.mask;

    return output;
}

float StudioReverbPlugin::softLimit(float value) noexcept
{
    if (! std::isfinite(value))
        return 0.0f;

    return juce::jlimit(-4.0f, 4.0f, value);
}

float StudioReverbPlugin::processOctaver(Octaver& octaver, float input) noexcept
{
    octaver.buffer[static_cast<std::size_t>(octaver.writePos)] = input;
    octaver.writePos = (octaver.writePos + 1) & octaver.mask;

    octaver.phase += octaver.invGrainSamples;

    if (octaver.phase >= 1.0f)
        octaver.phase -= 1.0f;

    // sin^2 windows offset by half a grain sum to one, so w1 = 1 - w0.
    // cos(theta) = sin(theta + pi/2), evaluated through the shared sine LUT.
    const float w0 = 0.5f - 0.5f * fastSin(kTwoPi * octaver.phase + 0.5f * juce::MathConstants<float>::pi);
    const float w1 = 1.0f - w0;
    const float lag0 = (1.0f - octaver.phase) * octaver.grainSamples;
    const float phase1 = octaver.phase >= 0.5f ? (octaver.phase - 0.5f) : (octaver.phase + 0.5f);
    const float lag1 = (1.0f - phase1) * octaver.grainSamples;

    return w0 * readLinear(octaver.buffer.data(), octaver.mask, octaver.writePos, lag0)
           + w1 * readLinear(octaver.buffer.data(), octaver.mask, octaver.writePos, lag1);
}

void StudioReverbPlugin::runOctaverForTest(const float* input, float* output, int numSamples, double sampleRate) noexcept
{
    if (input == nullptr || output == nullptr || numSamples <= 0)
        return;

    const double sr = (std::isfinite(sampleRate) && sampleRate >= 8000.0) ? sampleRate : 48000.0;
    const int grainSize = juce::jmax(64, static_cast<int>(std::ceil(0.03 * sr)));
    const int octaverSize = nextPowerOfTwo(grainSize * 2 + 8);

    Octaver octaver;
    octaver.buffer.assign(static_cast<std::size_t>(octaverSize), 0.0f);
    octaver.mask = octaverSize - 1;
    octaver.writePos = 0;
    octaver.phase = 0.0f;
    octaver.grainSamples = static_cast<float>(grainSize);
    octaver.invGrainSamples = 1.0f / juce::jmax(16.0f, octaver.grainSamples);

    for (int i = 0; i < numSamples; ++i)
        output[i] = processOctaver(octaver, input[i]);
}

//==============================================================================
void StudioReverbPlugin::processAlgorithmic(Tank& tank, float* left, float* right, int numSamples,
                                            const RuntimeParams& params) noexcept
{
    const float feedbackScale = 1.0f / std::sqrt(static_cast<float>(kNumLines));
    const float shimmerFeedback = tank.mode == kShimmerMode ? 0.30f : 0.0f;
    const float rate = static_cast<float>(audioSampleRate);
    const float glide = lengthCoefficient;
    const float* dryGains = gainDry.data();
    const float* wetGains = gainWet.data();
    const float* widthGains = gainWidth.data();
    const float* decayGains = gainDecay.data();
    const float* dampingCoeffs = coeffDamping.data();
    const float* lowCutCoeffs = coeffLowCut.data();
    const float* highCutCoeffs = coeffHighCut.data();
    const float* modDepths = gainModDepth.data();
    const float* preDelays = preDelayValues.data();

    for (int n = 0; n < numSamples; ++n) {
        const float inputL = left[n];
        const float inputR = right[n];
        const float decaySamples = juce::jmax(1.0f, decayGains[n] * rate);
        const float lengthSlope = -kThreeDecadesNepers / decaySamples;

        float inputGain = 1.0f;

        if (tank.inputFadeDone < tank.inputFadeLength) {
            const float x = static_cast<float>(tank.inputFadeDone) / static_cast<float>(tank.inputFadeLength);
            inputGain = x * x * (3.0f - 2.0f * x);
            ++tank.inputFadeDone;
        }

        tank.preDelay.left[static_cast<std::size_t>(tank.preDelay.writePos)] = inputL * inputGain;
        tank.preDelay.right[static_cast<std::size_t>(tank.preDelay.writePos)] = inputR * inputGain;

        const float preDelayNow = preDelays[n];
        float diffusedL = readLinear(tank.preDelay.left.data(), tank.preDelay.mask, tank.preDelay.writePos,
                                     preDelayNow);
        float diffusedR = readLinear(tank.preDelay.right.data(), tank.preDelay.mask, tank.preDelay.writePos,
                                     preDelayNow);
        tank.preDelay.writePos = (tank.preDelay.writePos + 1) & tank.preDelay.mask;

        for (int d = 0; d < kNumDiffusers; ++d) {
            diffusedL = processAllpass(tank.diffusersLeft[static_cast<std::size_t>(d)], diffusedL, glide);
            diffusedR = processAllpass(tank.diffusersRight[static_cast<std::size_t>(d)], diffusedR, glide);
        }

        std::array<float, kNumLines> reads {};
        const float modDepthNow = modDepths[n];
        const bool hasMod = modDepthNow > 1.0e-6f;
        const float dampCoeffNow = dampingCoeffs[n];
        const float highCutCoeffNow = highCutCoeffs[n];
        const float lowCutCoeffNow = lowCutCoeffs[n];

        for (int i = 0; i < kNumLines; ++i) {
            auto& line = tank.lines[static_cast<std::size_t>(i)];

            // The length glides per sample, and the gain follows it, so a size change moves every line smoothly.
            line.length += glide * (line.targetLength - line.length);

            // exp only when its inputs moved: once the length and decay settle, a float glide stops
            // changing, so a steady reverb costs no exp per sample. The result is bit-identical.
            if (lengthSlope != line.gainSlope || line.length != line.gainLength) {
                line.gain = std::exp(lengthSlope * line.length);
                line.gainSlope = lengthSlope;
                line.gainLength = line.length;
            }

            const float gain = line.gain;

            float lfo = 0.0f;

            if (hasMod) {
                lfo = modDepthNow * fastSin(line.lfoPhase);
                line.lfoPhase += line.lfoIncrement;

                if (line.lfoPhase > kTwoPi)
                    line.lfoPhase -= kTwoPi;
            }

            float value = readHermite(line.buffer.data(), line.mask, line.writePos,
                                      juce::jlimit(3.0f, static_cast<float>(line.mask - 3), line.length + lfo));

            line.dampState += dampCoeffNow * (value - line.dampState);
            value = line.dampState;

            line.highCutState += highCutCoeffNow * (value - line.highCutState);
            value = line.highCutState;

            line.dcState += lowCutCoeffNow * (value - line.dcState);
            value -= line.dcState;

            reads[static_cast<std::size_t>(i)] = value;
            tank.hadamardScratch[static_cast<std::size_t>(i)] = value * gain;
        }

        // Fast Walsh-Hadamard mixing matrix (orthonormal after the 1/sqrt(8) scale).
        {
            auto& s = tank.hadamardScratch;

            for (int h = 1; h < kNumLines; h <<= 1)
                for (int i = 0; i < kNumLines; i += h << 1)
                    for (int j = i; j < i + h; ++j) {
                        const float a = s[static_cast<std::size_t>(j)];
                        const float b = s[static_cast<std::size_t>(j + h)];
                        s[static_cast<std::size_t>(j)] = a + b;
                        s[static_cast<std::size_t>(j + h)] = a - b;
                    }

            for (auto& value : s)
                value *= feedbackScale;
        }

        const float wetL = 0.5f * (reads[0] - reads[2] + reads[4] - reads[6]);
        const float wetR = 0.5f * (reads[1] - reads[3] + reads[5] - reads[7]);

        float shimmer = 0.0f;

        if (shimmerFeedback > 0.0f)
            shimmer = processOctaver(tank.octaver, 0.5f * (wetL + wetR)) * shimmerFeedback;

        const float driveL = diffusedL * 0.85f;
        const float driveR = diffusedR * 0.85f;

        for (int i = 0; i < kNumLines; ++i) {
            auto& line = tank.lines[static_cast<std::size_t>(i)];
            const float feed = (i & 1) == 0 ? driveL : driveR;
            const float written = softLimit(feed + shimmer + tank.hadamardScratch[static_cast<std::size_t>(i)]);

            line.buffer[static_cast<std::size_t>(line.writePos)] = written;
            line.writePos = (line.writePos + 1) & line.mask;
        }

        const float mid = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * widthGains[n];
        const float outL = mid + side;
        const float outR = mid - side;

        left[n] = inputL * dryGains[n] + outL * wetGains[n];
        right[n] = inputR * dryGains[n] + outR * wetGains[n];
    }
}

void StudioReverbPlugin::processConvolution(float* left, float* right, int numSamples) noexcept
{
    const float* dryGains = gainDry.data();
    const float* wetGains = gainWet.data();
    const float* widthGains = gainWidth.data();

    int offset = 0;

    while (offset < numSamples) {
        const int chunk = juce::jmin(convolutionScratchSize, numSamples - offset);
        auto& scratchL = convolutionScratch[0];
        auto& scratchR = convolutionScratch[1];

        // The one scratch copy: the dry chunk goes in, the convolution runs in place, and the mix goes
        // back into the destination, which still holds the dry signal.
        std::copy(left + offset, left + offset + chunk, scratchL.begin());
        std::copy(right + offset, right + offset + chunk, scratchR.begin());

        // After a switch to IR mode the convolution starts empty: fade its input in (see switchPath).
        for (int k = 0; k < chunk && convolutionInputFadeDone < convolutionInputFadeLength; ++k) {
            const float x = static_cast<float>(convolutionInputFadeDone) / static_cast<float>(convolutionInputFadeLength);
            const float inputGain = x * x * (3.0f - 2.0f * x);
            scratchL[static_cast<std::size_t>(k)] *= inputGain;
            scratchR[static_cast<std::size_t>(k)] *= inputGain;
            ++convolutionInputFadeDone;
        }

        float* channels[] = { scratchL.data(), scratchR.data() };
        juce::dsp::AudioBlock<float> block(channels, 2, static_cast<std::size_t>(chunk));
        juce::dsp::ProcessContextReplacing<float> context(block);
        convolution.process(context);

        for (int k = 0; k < chunk; ++k) {
            const int i = offset + k;
            const float wetL = scratchL[static_cast<std::size_t>(k)];
            const float wetR = scratchR[static_cast<std::size_t>(k)];
            const float mid = 0.5f * (wetL + wetR);
            const float side = 0.5f * (wetL - wetR) * widthGains[i];

            left[i] = left[i] * dryGains[i] + (mid + side) * wetGains[i];
            right[i] = right[i] * dryGains[i] + (mid - side) * wetGains[i];
        }

        offset += chunk;
    }
}

void StudioReverbPlugin::feedConvolutionSilence(int numSamples) noexcept
{
    // JUCE installs a pending impulse response inside process(), so an IR that is still loading
    // needs the convolution run. Its output is thrown away until the IR is ready.
    int offset = 0;

    while (offset < numSamples) {
        const int chunk = juce::jmin(convolutionScratchSize, numSamples - offset);
        auto& scratchL = convolutionScratch[0];
        auto& scratchR = convolutionScratch[1];

        std::fill(scratchL.begin(), scratchL.begin() + chunk, 0.0f);
        std::fill(scratchR.begin(), scratchR.begin() + chunk, 0.0f);

        float* channels[] = { scratchL.data(), scratchR.data() };
        juce::dsp::AudioBlock<float> block(channels, 2, static_cast<std::size_t>(chunk));
        juce::dsp::ProcessContextReplacing<float> context(block);
        convolution.process(context);

        offset += chunk;
    }
}

void StudioReverbPlugin::renderPath(const Path& path, int tankIndex, float* left, float* right,
                                    int numSamples, const RuntimeParams& params) noexcept
{
    if (path.convolution)
        processConvolution(left, right, numSamples);
    else
        processAlgorithmic(tanks[static_cast<std::size_t>(tankIndex)], left, right, numSamples, params);
}

void StudioReverbPlugin::renderBlock(float* left, float* right, int numSamples, const RuntimeParams& params) noexcept
{
    int offset = 0;

    while (offset < numSamples) {
        int chunk = juce::jmin(wetBufferSize, numSamples - offset);

        // Split at the fade end, so the fade never runs past the chunk it was planned for.
        if (crossfading)
            chunk = juce::jmin(chunk, crossfadeLength - crossfadeDone);

        float* dstL = left + offset;
        float* dstR = right != nullptr ? right + offset : monoRight.data();

        if (right == nullptr)
            std::copy(dstL, dstL + chunk, dstR);

        fillGains(chunk, params);

        if (crossfading) {
            float* fadeL = fadeScratch[0].data();
            float* fadeR = fadeScratch[1].data();

            std::copy(dstL, dstL + chunk, fadeL);
            std::copy(dstR, dstR + chunk, fadeR);

            renderPath(outgoingPath, outgoingTank, fadeL, fadeR, chunk, params);
            renderPath(activePath, activeTank, dstL, dstR, chunk, params);

            for (int k = 0; k < chunk; ++k) {
                // Smoothstep weight: no slope corner at either end, and the incoming tank's onset
                // (it starts empty) enters at about 3t², not t (2026-12-08: the linear fade read
                // -56.1 dBFS on T5).
                const float x = static_cast<float>(crossfadeDone + k) / static_cast<float>(crossfadeLength);
                const float t = x * x * (3.0f - 2.0f * x);

                dstL[k] = fadeL[k] + t * (dstL[k] - fadeL[k]);
                dstR[k] = fadeR[k] + t * (dstR[k] - fadeR[k]);
            }

            crossfadeDone += chunk;

            if (crossfadeDone >= crossfadeLength)
                crossfading = false;
        } else {
            renderPath(activePath, activeTank, dstL, dstR, chunk, params);
        }

        offset += chunk;
    }
}

//==============================================================================
void StudioReverbPlugin::applyToBuffer(const te::PluginRenderContext& fc)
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

    if (wetBufferSize <= 0 || tanks[0].lines[0].buffer.empty())
        return;

    auto& buffer = *fc.destBuffer;
    const int numChannels = juce::jmin(2, buffer.getNumChannels());
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    RuntimeParams params;
    fillRuntimeParams(params);
    setSmoothingTargets(params);

    const bool wantsIr = params.mode == kIrStudioMode;

    if (wantsIr && ! irLoadIssued.load(std::memory_order_relaxed))
        loadBundledImpulseResponse();

    updateImpulseReadiness();
    choosePath(params);

    if (! activePath.convolution)
        updateTankTargets(tanks[static_cast<std::size_t>(activeTank)], params);

    if (crossfading && ! outgoingPath.convolution)
        updateTankTargets(tanks[static_cast<std::size_t>(outgoingTank)], params);

    if (wantsIr && irLoadIssued.load(std::memory_order_relaxed) && ! impulseReady.load(std::memory_order_relaxed))
        feedConvolutionSilence(numSamples);

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    renderBlock(left, right, numSamples, params);
    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

} // namespace kantus
