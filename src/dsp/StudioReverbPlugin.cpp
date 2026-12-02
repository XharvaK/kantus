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

//==============================================================================
void StudioReverbPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    preparedBlockSize = juce::jmax(32, info.blockSizeSamples);

    prepareBuffers();
    resetState();

    if (getCurrentMode() == kIrStudioMode)
        loadBundledImpulseResponse();
}

void StudioReverbPlugin::deinitialise()
{
    resetState();
}

void StudioReverbPlugin::prepareBuffers()
{
    const int lineSize = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxLineSeconds * audioSampleRate)) + 8);

    for (auto& line : lines) {
        line.buffer.assign(static_cast<std::size_t>(lineSize), 0.0f);
        line.mask = lineSize - 1;
        line.writePos = 0;
        line.length = 100.0f;
        line.targetLength = 100.0f;
        line.lfoPhase = 0.0f;
        line.dampState = 0.0f;
        line.dcState = 0.0f;
        line.highCutState = 0.0f;
    }

    const int diffuserMax = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxDiffuserSeconds * audioSampleRate)) + 8);

    for (int d = 0; d < kNumDiffusers; ++d) {
        for (auto* set : { &diffusersLeft, &diffusersRight }) {
            auto& diffuser = (*set)[static_cast<std::size_t>(d)];
            diffuser.buffer.assign(static_cast<std::size_t>(diffuserMax), 0.0f);
            diffuser.mask = diffuserMax - 1;
            diffuser.writePos = 0;
            diffuser.length = 1;
            diffuser.gain = 0.6f;
        }
    }

    const int preDelaySize = nextPowerOfTwo(static_cast<int>(std::ceil(kMaxPreDelaySeconds * audioSampleRate)) + 8);
    preDelay.left.assign(static_cast<std::size_t>(preDelaySize), 0.0f);
    preDelay.right.assign(static_cast<std::size_t>(preDelaySize), 0.0f);
    preDelay.mask = preDelaySize - 1;
    preDelay.writePos = 0;

    const int grainSize = juce::jmax(64, static_cast<int>(std::ceil(0.03 * audioSampleRate)));
    const int octaverSize = nextPowerOfTwo(grainSize * 2 + 8);
    octaver.buffer.assign(static_cast<std::size_t>(octaverSize), 0.0f);
    octaver.mask = octaverSize - 1;
    octaver.writePos = 0;
    octaver.phase = 0.0f;
    octaver.grainSamples = static_cast<float>(grainSize);

    wetBufferSize = juce::jmax(2048, preparedBlockSize * 2);

    for (auto& channel : wetBuffer)
        channel.assign(static_cast<std::size_t>(wetBufferSize), 0.0f);

    convolutionScratchSize = juce::jmax(512, preparedBlockSize);
    for (auto& channel : convolutionScratch)
        channel.assign(static_cast<std::size_t>(convolutionScratchSize), 0.0f);

    lineLengthsPrimed = false;
    prepareConvolution();
}

void StudioReverbPlugin::releaseBuffers()
{
    for (auto& line : lines) {
        line.buffer.clear();
        line.buffer.shrink_to_fit();
    }

    for (auto* set : { &diffusersLeft, &diffusersRight })
        for (auto& diffuser : *set) {
            diffuser.buffer.clear();
            diffuser.buffer.shrink_to_fit();
        }

    preDelay.left.clear();
    preDelay.right.clear();
    octaver.buffer.clear();

    for (auto& channel : wetBuffer)
        channel.clear();

    for (auto& channel : convolutionScratch)
        channel.clear();
}

void StudioReverbPlugin::resetState() noexcept
{
    for (auto& line : lines) {
        std::fill(line.buffer.begin(), line.buffer.end(), 0.0f);
        line.writePos = 0;
        line.dampState = 0.0f;
        line.dcState = 0.0f;
        line.highCutState = 0.0f;
        line.lfoPhase = 0.0f;
    }

    for (auto* set : { &diffusersLeft, &diffusersRight })
        for (auto& diffuser : *set) {
            std::fill(diffuser.buffer.begin(), diffuser.buffer.end(), 0.0f);
            diffuser.writePos = 0;
        }

    std::fill(preDelay.left.begin(), preDelay.left.end(), 0.0f);
    std::fill(preDelay.right.begin(), preDelay.right.end(), 0.0f);
    preDelay.writePos = 0;

    std::fill(octaver.buffer.begin(), octaver.buffer.end(), 0.0f);
    octaver.writePos = 0;
    octaver.phase = 0.0f;

    for (auto& scratch : convolutionScratch)
        std::fill(scratch.begin(), scratch.end(), 0.0f);

    lineLengthsPrimed = false;
    convolution.reset();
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
    if (impulseReady)
        convolution.reset();

    if (! lines[0].buffer.empty())
        resetState();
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

bool StudioReverbPlugin::loadImpulseFile(const juce::File& file)
{
    if (! convolutionPrepared || ! file.existsAsFile())
        return false;

    convolution.loadImpulseResponse(file,
                                    juce::dsp::Convolution::Stereo::yes,
                                    juce::dsp::Convolution::Trim::yes,
                                    0,
                                    juce::dsp::Convolution::Normalise::yes);

    impulseReady = true;
    return true;
}

bool StudioReverbPlugin::loadBundledImpulseResponse()
{
    if (impulseReady)
        return true;

    if (impulseLoadAttempted)
        return false;

    impulseLoadAttempted = true;
    return loadImpulseFile(findBundledImpulseFile());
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

    params.mode = juce::jlimit(0, kNumModes - 1, juce::roundToInt(value(modeParam, 0.0f)));
    // IR Studio convolves when the impulse response is ready; until then it
    // behaves exactly like the Studio Room algorithm.
    params.algorithmicMode = params.mode == kIrStudioMode ? kStudioRoomMode : params.mode;

    params.shimmer = params.algorithmicMode == kShimmerMode;
    params.preDelaySamples = juce::jlimit(0.0f, static_cast<float>(preDelay.mask - 2),
                                          value(preDelayParam, 12.0f) * static_cast<float>(audioSampleRate) / 1000.0f);
    params.decaySeconds = juce::jlimit(0.20f, 16.0f, value(decayParam, 2.4f));
    params.sizeNorm = juce::jlimit(0.0f, 1.0f, value(sizeParam, 55.0f) / 100.0f);
    params.dampingCoeff = coefficientForCutoff(value(dampingParam, 9000.0f), audioSampleRate);
    params.lowCutCoeff = coefficientForCutoff(value(lowCutParam, 30.0f), audioSampleRate);
    params.highCutCoeff = coefficientForCutoff(value(highCutParam, 18000.0f), audioSampleRate);
    params.modDepthSamples = juce::jlimit(0.0f, 100.0f, value(modDepthParam, 25.0f))
                             * 0.12f * static_cast<float>(audioSampleRate / 48000.0);
    params.width = juce::jlimit(0.0f, 1.5f, value(widthParam, 100.0f) / 100.0f);
    params.dryGain = juce::jlimit(0.0f, 1.0f, value(dryParam, 100.0f) / 100.0f);
    params.wetGain = juce::jlimit(0.0f, 1.0f, value(wetParam, 20.0f) / 100.0f);
}

void StudioReverbPlugin::updateLineTargets(const RuntimeParams& params) noexcept
{
    const int mode = juce::jlimit(0, kNumModes - 1, params.algorithmicMode);
    const bool wideSpace = mode == 2 || mode == kShimmerMode;
    const float sizeScale = wideSpace ? (0.55f + 0.45f * params.sizeNorm)
                                      : (0.45f + 0.55f * params.sizeNorm);
    const float sampleRateScale = static_cast<float>(audioSampleRate / 1000.0);

    for (int i = 0; i < kNumLines; ++i) {
        auto& line = lines[static_cast<std::size_t>(i)];
        const float target = kBaseLineMs[mode][i] * sizeScale * sampleRateScale;

        line.targetLength = juce::jlimit(4.0f, static_cast<float>(line.mask - 4), target);

        // Snap on the first block after prepare/reset so a fresh instance starts
        // at the right lengths; afterwards the glide keeps mode changes click free.
        line.length = lineLengthsPrimed
                          ? line.length + 0.2f * (line.targetLength - line.length)
                          : line.targetLength;

        const float lfoRateHz = 0.23f + 0.037f * static_cast<float>(i);
        line.lfoIncrement = kTwoPi * lfoRateHz / static_cast<float>(audioSampleRate);
    }

    for (int d = 0; d < kNumDiffusers; ++d) {
        const int leftLength = juce::jlimit(4, diffusersLeft[static_cast<std::size_t>(d)].mask - 2,
                                            juce::roundToInt(kDiffuserMs[mode][d] * sampleRateScale));
        const int rightLength = juce::jlimit(4, diffusersRight[static_cast<std::size_t>(d)].mask - 2,
                                             leftLength + static_cast<int>(audioSampleRate / 44100.0) + 1);

        diffusersLeft[static_cast<std::size_t>(d)].length = leftLength;
        diffusersRight[static_cast<std::size_t>(d)].length = rightLength;
        diffusersLeft[static_cast<std::size_t>(d)].gain = kDiffuserGain[mode];
        diffusersRight[static_cast<std::size_t>(d)].gain = kDiffuserGain[mode];
    }

    lineLengthsPrimed = true;
}

//==============================================================================
float StudioReverbPlugin::readInterpolated(const Line& line, float delaySamples) noexcept
{
    if (line.buffer.empty())
        return 0.0f;

    const int size = line.mask + 1;
    float readPos = static_cast<float>(line.writePos) - juce::jlimit(1.0f, static_cast<float>(line.mask - 2),
                                                                    delaySamples);

    while (readPos < 0.0f)
        readPos += static_cast<float>(size);

    while (readPos >= static_cast<float>(size))
        readPos -= static_cast<float>(size);

    const int index = static_cast<int>(readPos);
    const float fraction = readPos - static_cast<float>(index);
    const float first = line.buffer[static_cast<std::size_t>(index)];
    const float second = line.buffer[static_cast<std::size_t>((index + 1) & line.mask)];

    return first + fraction * (second - first);
}

void StudioReverbPlugin::writeLine(Line& line, float value) noexcept
{
    if (line.buffer.empty())
        return;

    line.buffer[static_cast<std::size_t>(line.writePos)] = value;
    line.writePos = (line.writePos + 1) & line.mask;
}

float StudioReverbPlugin::processAllpass(Diffuser& diffuser, float input) noexcept
{
    if (diffuser.buffer.empty())
        return input;

    const int readPos = (diffuser.writePos - diffuser.length) & diffuser.mask;
    const float delayed = diffuser.buffer[static_cast<std::size_t>(readPos)];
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

float StudioReverbPlugin::readPreDelay(const std::vector<float>& buffer, float delaySamples) const noexcept
{
    if (buffer.empty())
        return 0.0f;

    const int size = preDelay.mask + 1;
    float readPos = static_cast<float>(preDelay.writePos) - juce::jlimit(0.0f, static_cast<float>(preDelay.mask - 2),
                                                                        delaySamples);

    while (readPos < 0.0f)
        readPos += static_cast<float>(size);

    const int index = static_cast<int>(readPos);
    const float fraction = readPos - static_cast<float>(index);
    const float first = buffer[static_cast<std::size_t>(index)];
    const float second = buffer[static_cast<std::size_t>((index + 1) & preDelay.mask)];

    return first + fraction * (second - first);
}

float StudioReverbPlugin::processOctaver(float input) noexcept
{
    if (octaver.buffer.empty())
        return input;

    octaver.buffer[static_cast<std::size_t>(octaver.writePos)] = input;
    octaver.writePos = (octaver.writePos + 1) & octaver.mask;

    const float increment = 1.0f / juce::jmax(16.0f, octaver.grainSamples);
    octaver.phase += increment;

    if (octaver.phase >= 1.0f)
        octaver.phase -= 1.0f;

    const int size = octaver.mask + 1;
    float output = 0.0f;

    for (int grain = 0; grain < 2; ++grain) {
        float phase = octaver.phase + 0.5f * static_cast<float>(grain);

        if (phase >= 1.0f)
            phase -= 1.0f;

        // sin^2 windows offset by half a grain sum to one, so the read heads
        // crossfade without amplitude ripple.
        const float window = 0.5f - 0.5f * std::cos(kTwoPi * phase);
        const float lag = phase * octaver.grainSamples;

        float readPos = static_cast<float>(octaver.writePos) - lag;

        while (readPos < 0.0f)
            readPos += static_cast<float>(size);

        const int index = static_cast<int>(readPos);
        const float fraction = readPos - static_cast<float>(index);
        const float first = octaver.buffer[static_cast<std::size_t>(index)];
        const float second = octaver.buffer[static_cast<std::size_t>((index + 1) & octaver.mask)];

        output += window * (first + fraction * (second - first));
    }

    return output;
}

//==============================================================================
void StudioReverbPlugin::processAlgorithmic(float* left, float* right, int numSamples,
                                            const RuntimeParams& params) noexcept
{
    const float feedbackScale = 1.0f / std::sqrt(static_cast<float>(kNumLines));

    std::array<float, kNumLines> gains {};

    for (int i = 0; i < kNumLines; ++i) {
        const auto& line = lines[static_cast<std::size_t>(i)];
        const float lengthSamples = juce::jmax(1.0f, line.length);
        const float decaySamples = juce::jmax(1.0f, params.decaySeconds * static_cast<float>(audioSampleRate));

        gains[static_cast<std::size_t>(i)] = std::pow(10.0f, -3.0f * lengthSamples / decaySamples);
    }

    const float shimmerFeedback = params.shimmer ? 0.30f : 0.0f;

    for (int n = 0; n < numSamples; ++n) {
        const float inputL = left[n];
        const float inputR = right[n];

        preDelay.left[static_cast<std::size_t>(preDelay.writePos)] = inputL;
        preDelay.right[static_cast<std::size_t>(preDelay.writePos)] = inputR;

        float diffusedL = readPreDelay(preDelay.left, params.preDelaySamples);
        float diffusedR = readPreDelay(preDelay.right, params.preDelaySamples);
        preDelay.writePos = (preDelay.writePos + 1) & preDelay.mask;

        for (int d = 0; d < kNumDiffusers; ++d) {
            diffusedL = processAllpass(diffusersLeft[static_cast<std::size_t>(d)], diffusedL);
            diffusedR = processAllpass(diffusersRight[static_cast<std::size_t>(d)], diffusedR);
        }

        std::array<float, kNumLines> reads {};
        const bool hasMod = params.modDepthSamples > 1.0e-6f;

        for (int i = 0; i < kNumLines; ++i) {
            auto& line = lines[static_cast<std::size_t>(i)];
            float lfo = 0.0f;
            if (hasMod) {
                lfo = params.modDepthSamples * fastSin(line.lfoPhase);
                line.lfoPhase += line.lfoIncrement;
                if (line.lfoPhase > kTwoPi)
                    line.lfoPhase -= kTwoPi;
            }

            float value = readInterpolated(line, line.length + lfo);

            line.dampState += params.dampingCoeff * (value - line.dampState);
            value = line.dampState;

            line.highCutState += params.highCutCoeff * (value - line.highCutState);
            value = line.highCutState;

            line.dcState += params.lowCutCoeff * (value - line.dcState);
            value -= line.dcState;

            reads[static_cast<std::size_t>(i)] = value;
            hadamardScratch[static_cast<std::size_t>(i)] = value * gains[static_cast<std::size_t>(i)];
        }

        // Fast Walsh-Hadamard mixing matrix (orthonormal after the 1/sqrt(8) scale).
        {
            auto& s = hadamardScratch;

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
            shimmer = processOctaver(0.5f * (wetL + wetR)) * shimmerFeedback;

        const float driveL = diffusedL * 0.85f;
        const float driveR = diffusedR * 0.85f;

        for (int i = 0; i < kNumLines; ++i) {
            const float feed = (i & 1) == 0 ? driveL : driveR;
            writeLine(lines[static_cast<std::size_t>(i)],
                      softLimit(feed + shimmer + hadamardScratch[static_cast<std::size_t>(i)]));
        }

        const float mid = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * params.width;
        const float outL = mid + side;
        const float outR = mid - side;

        left[n] = inputL * params.dryGain + outL * params.wetGain;
        right[n] = inputR * params.dryGain + outR * params.wetGain;
    }
}

void StudioReverbPlugin::processConvolution(float* left, float* right, int numSamples) noexcept
{
    if (! impulseReady || convolutionScratchSize <= 0)
        return;

    int offset = 0;

    while (offset < numSamples) {
        const int chunk = juce::jmin(convolutionScratchSize, numSamples - offset);
        auto& scratchL = convolutionScratch[0];
        auto& scratchR = convolutionScratch[1];

        std::copy(left + offset, left + offset + chunk, scratchL.begin());
        std::copy(right + offset, right + offset + chunk, scratchR.begin());

        float* channels[] = { scratchL.data(), scratchR.data() };
        juce::dsp::AudioBlock<float> block(channels, 2, static_cast<std::size_t>(chunk));
        juce::dsp::ProcessContextReplacing<float> context(block);
        convolution.process(context);

        std::copy(scratchL.begin(), scratchL.begin() + chunk, left + offset);
        std::copy(scratchR.begin(), scratchR.begin() + chunk, right + offset);

        offset += chunk;
    }
}

//==============================================================================
void StudioReverbPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    if (! isEnabled())
        return;

    juce::ScopedNoDenormals noDenormals;

    if (wetBufferSize <= 0 || lines[0].buffer.empty())
        return;

    auto& buffer = *fc.destBuffer;
    const int numChannels = juce::jmin(2, buffer.getNumChannels());
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    RuntimeParams params;
    fillRuntimeParams(params);
    updateLineTargets(params);

    const bool useConvolution = params.mode == kIrStudioMode && impulseReady;
    const bool useAlgorithmic = ! useConvolution;

    float* left = buffer.getWritePointer(0, startSample);
    float* right = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    if (! useAlgorithmic) {
        // Copy the dry signal into the wet scratch, convolve it, then mix.
        for (int offset = 0; offset < numSamples; offset += wetBufferSize) {
            const int chunk = juce::jmin(wetBufferSize, numSamples - offset);
            auto& wetL = wetBuffer[0];
            auto& wetR = wetBuffer[1];

            std::copy(left + offset, left + offset + chunk, wetL.begin());
            std::copy(right != nullptr ? right + offset : left + offset,
                      right != nullptr ? right + offset + chunk : left + offset + chunk, wetR.begin());

            processConvolution(wetL.data(), wetR.data(), chunk);

            for (int n = 0; n < chunk; ++n) {
                const float dryL = left[offset + n];
                const float dryR = right != nullptr ? right[offset + n] : dryL;
                const float mid = 0.5f * (wetL[static_cast<std::size_t>(n)] + wetR[static_cast<std::size_t>(n)]);
                const float side = 0.5f * (wetL[static_cast<std::size_t>(n)] - wetR[static_cast<std::size_t>(n)])
                                   * params.width;

                left[offset + n] = dryL * params.dryGain + (mid + side) * params.wetGain;

                if (right != nullptr)
                    right[offset + n] = dryR * params.dryGain + (mid - side) * params.wetGain;
            }
        }

        return;
    }

    for (int offset = 0; offset < numSamples; offset += wetBufferSize) {
        const int chunk = juce::jmin(wetBufferSize, numSamples - offset);
        auto& wetL = wetBuffer[0];
        auto& wetR = wetBuffer[1];

        for (int n = 0; n < chunk; ++n) {
            wetL[static_cast<std::size_t>(n)] = left[offset + n];
            wetR[static_cast<std::size_t>(n)] = right != nullptr ? right[offset + n] : left[offset + n];
        }

        processAlgorithmic(wetL.data(), wetR.data(), chunk, params);

        for (int n = 0; n < chunk; ++n)
            left[offset + n] = wetL[static_cast<std::size_t>(n)];

        if (right != nullptr)
            for (int n = 0; n < chunk; ++n)
                right[offset + n] = wetR[static_cast<std::size_t>(n)];
    }
}

} // namespace kantus
