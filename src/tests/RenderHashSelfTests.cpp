#include "tests/RenderHashSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/KitPadSourcePlugin.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "engine/AudioSession.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr int kSampleRates[] = { 44100, 48000, 96000 };
constexpr int kBlockSizes[] = { 64, 128, 512 };
constexpr int kBlocksPerRender = 2;

struct GoldenEntry {
    const char* id;
    std::uint64_t hash;
};

struct RenderCase {
    std::string id;
    std::uint64_t hash;
};

const GoldenEntry kRenderHashGoldens[] = {
#include "tests/RenderHashGolden.inc"
};

std::uint64_t fnv1a64(const void* data, std::size_t numBytes, std::uint64_t seed = 14695981039346656037ULL)
{
    const auto* bytes = static_cast<const unsigned char*>(data);
    auto h = seed;

    for (std::size_t i = 0; i < numBytes; ++i) {
        h ^= static_cast<std::uint64_t>(bytes[i]);
        h *= 1099511628211ULL;
    }

    return h;
}

std::uint64_t hashBuffer(const juce::AudioBuffer<float>& buffer)
{
    auto h = 14695981039346656037ULL;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        h = fnv1a64(buffer.getReadPointer(channel), sizeof(float) * static_cast<std::size_t>(buffer.getNumSamples()), h);

    return h;
}

float inputSample(std::int64_t absoluteSample, int channel)
{
    const double t = static_cast<double>(absoluteSample) / 48000.0;
    const double left = 0.32 * std::sin(2.0 * juce::MathConstants<double>::pi * 220.0 * t)
                        + 0.18 * std::sin(2.0 * juce::MathConstants<double>::pi * 1000.0 * t);
    const double right = 0.30 * std::sin(2.0 * juce::MathConstants<double>::pi * 330.0 * t)
                         + 0.16 * std::sin(2.0 * juce::MathConstants<double>::pi * 1500.0 * t);
    return static_cast<float>(channel == 0 ? left : right);
}

void fillInput(juce::AudioBuffer<float>& buffer, std::int64_t firstSample)
{
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, i, inputSample(firstSample + i, channel));
}

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* xmlTypeName)
{
    return edit.getPluginCache().createNewPlugin(xmlTypeName, {});
}

void setParameter(te::Plugin& plugin, const char* parameterID, float value)
{
    if (auto parameter = plugin.getAutomatableParameterByID(parameterID))
        parameter->setParameter(value, juce::sendNotificationSync);
}

enum class RenderKind {
    instrument,
    effect,
    kitPad
};

/** Renders one plugin over two blocks: block 0 with the start settings, block 1
    after the block-boundary parameter change. The hash covers both blocks. */
std::uint64_t renderPlugin(te::Edit& edit, const char* xmlTypeName, RenderKind kind,
                           int preset, int midiNote, const juce::File& sfzFile,
                           int sampleRate, int blockSize)
{
    auto plugin = createPlugin(edit, xmlTypeName);

    if (plugin == nullptr)
        return 0;

    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter != nullptr) {
        if (preset >= 0)
            starter->setPreset(preset);
        if (sfzFile != juce::File() && !starter->loadSfzFile(sfzFile))
            return 0;
    }

    if (kind == RenderKind::effect) {
        if (juce::String(xmlTypeName) == juce::String(StudioFilterPlugin::xmlTypeName)) {
            setParameter(*plugin, "cutoffHz", 2400.0f);
            setParameter(*plugin, "resonance", 30.0f);
            setParameter(*plugin, "drive", 10.0f);
        } else if (juce::String(xmlTypeName) == juce::String(StudioDrivePlugin::xmlTypeName)) {
            setParameter(*plugin, "drive", 28.0f);
            setParameter(*plugin, "toneHz", 10000.0f);
        } else if (juce::String(xmlTypeName) == juce::String(ChannelDynamicsPlugin::xmlTypeName)) {
            if (auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get())) {
                if (preset == 0) {
                    dynamics->setGateEnabled(true);
                    dynamics->setGateThresholdDb(-36.0f);
                    dynamics->setCompEnabled(false);
                    dynamics->setLimiterEnabled(false);
                } else {
                    dynamics->setGateEnabled(false);
                    dynamics->setCompEnabled(true);
                    dynamics->setThresholdDb(-24.0f);
                    dynamics->setRatio(4.0f);
                    dynamics->setAttackMs(10.0f);
                    dynamics->setReleaseMs(120.0f);
                    dynamics->setMakeupDb(3.0f);
                    dynamics->setLimiterEnabled(false);
                }
            }
        } else if (juce::String(xmlTypeName) == juce::String(MasterLimiterPlugin::xmlTypeName)) {
            if (auto* limiter = dynamic_cast<MasterLimiterPlugin*>(plugin.get())) {
                limiter->setCeilingDb(-6.0f);
                limiter->setLookaheadMs(2.0f);
                limiter->setReleaseMs(80.0f);
            }
        } else if (juce::String(xmlTypeName) == juce::String(ChannelEqPlugin::xmlTypeName)) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(plugin.get())) {
                auto band = eq->getBand(0);
                band.enabled = true;
                band.type = 0;
                band.freqHz = 1200.0f;
                band.gainDb = 6.0f;
                band.q = 0.9f;
                eq->setBand(0, band);
            }
        }
    }

    const te::PluginInitialisationInfo initInfo {
        te::TimePosition::fromSeconds(0.0), static_cast<double>(sampleRate), blockSize
    };
    plugin->baseClassInitialise(initInfo);

    juce::AudioBuffer<float> buffer(2, blockSize);
    auto h = 14695981039346656037ULL;
    std::int64_t absoluteSample = 0;

    for (int block = 0; block < kBlocksPerRender; ++block) {
        buffer.clear();

        if (kind == RenderKind::effect)
            fillInput(buffer, absoluteSample);
        else if (kind == RenderKind::kitPad)
            buffer.clear();

        te::MidiMessageArray midi;

        if (kind == RenderKind::instrument) {
            if (block == 0)
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, midiNote, static_cast<juce::uint8>(100)), 0.0, {});
            else
                midi.addMidiMessage(juce::MidiMessage::noteOff(1, midiNote), 0.0, {});
        }

        const auto startSeconds = static_cast<double>(block * blockSize) / static_cast<double>(sampleRate);
        const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                                  te::TimePosition::fromSeconds(startSeconds
                                                                + static_cast<double>(blockSize)
                                                                      / static_cast<double>(sampleRate)));
        te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0, range, true, false, false, false);

        if (kind == RenderKind::effect) {
            if (juce::String(xmlTypeName) == juce::String(StudioFilterPlugin::xmlTypeName)) {
                setParameter(*plugin, "cutoffHz", block == 0 ? 2400.0f : 800.0f);
            } else if (juce::String(xmlTypeName) == juce::String(StudioDrivePlugin::xmlTypeName)) {
                setParameter(*plugin, "drive", block == 0 ? 28.0f : 70.0f);
            } else if (juce::String(xmlTypeName) == juce::String(ChannelDynamicsPlugin::xmlTypeName)) {
                if (auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get())) {
                    if (preset == 0)
                        dynamics->setGateThresholdDb(block == 0 ? -36.0f : -30.0f);
                    else
                        dynamics->setThresholdDb(block == 0 ? -24.0f : -18.0f);
                }
            } else if (juce::String(xmlTypeName) == juce::String(MasterLimiterPlugin::xmlTypeName)) {
                if (auto* limiter = dynamic_cast<MasterLimiterPlugin*>(plugin.get()))
                    limiter->setCeilingDb(block == 0 ? -6.0f : -3.0f);
            } else if (juce::String(xmlTypeName) == juce::String(ChannelEqPlugin::xmlTypeName)) {
                if (auto* eq = dynamic_cast<ChannelEqPlugin*>(plugin.get())) {
                    auto band = eq->getBand(0);
                    band.gainDb = block == 0 ? 6.0f : -6.0f;
                    eq->setBand(0, band);
                }
            }
        }

        plugin->applyToBuffer(context);

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            h = fnv1a64(buffer.getReadPointer(channel),
                        sizeof(float) * static_cast<std::size_t>(blockSize), h);
        absoluteSample += blockSize;
    }

    plugin->baseClassDeinitialise();
    return h;
}

/** A tiny one-region SFZ and its mono tone, used to include the sample path in the
    render matrix without the Owner's content folder. */
juce::File writeTestSfz(const juce::File& folder)
{
    folder.createDirectory();

    const auto wav = folder.getChildFile("tone.wav");
    wav.deleteFile();
    auto output = wav.createOutputStream();

    if (output == nullptr || !output->openedOk())
        return {};

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wavFormat;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(44100.0)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wavFormat.createWriterFor(stream, options);

    if (writer == nullptr)
        return {};

    juce::AudioBuffer<float> tone(1, 44100);

    for (int i = 0; i < tone.getNumSamples(); ++i)
        tone.setSample(0, i, static_cast<float>(0.4 * std::sin(2.0 * juce::MathConstants<double>::pi * 440.0
                                                               * static_cast<double>(i) / 44100.0)));

    if (!writer->writeFromAudioSampleBuffer(tone, 0, tone.getNumSamples()))
        return {};

    writer.reset();

    const auto sfz = folder.getChildFile("tone.sfz");
    sfz.replaceWithText("<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127\n");
    return sfz;
}

std::string caseId(const char* pluginId, int variant, int sampleRate, int blockSize)
{
    return std::string(pluginId) + "." + std::to_string(variant) + "."
           + std::to_string(sampleRate) + "." + std::to_string(blockSize);
}

std::vector<RenderCase> runRenderMatrix(te::Edit& edit, const juce::File& sfzFile)
{
    std::vector<RenderCase> cases;
    cases.reserve(200);

    for (const int sampleRate : kSampleRates) {
        for (const int blockSize : kBlockSizes) {
            for (int preset = 0; preset < StarterInstrumentPlugin::kNumBuiltInPresets; ++preset) {
                const int note = preset == 3 ? 36 : 60;
                cases.push_back({ caseId("synth", preset, sampleRate, blockSize),
                                  renderPlugin(edit, StarterInstrumentPlugin::xmlTypeName,
                                               RenderKind::instrument, preset, note, {},
                                               sampleRate, blockSize) });
            }

            if (sfzFile != juce::File())
                cases.push_back({ caseId("synth.sfz", 0, sampleRate, blockSize),
                                  renderPlugin(edit, StarterInstrumentPlugin::xmlTypeName,
                                               RenderKind::instrument, -1, 60, sfzFile,
                                               sampleRate, blockSize) });

            const struct EffectCase {
                const char* id;
                const char* typeName;
                int variant;
            } effects[] = {
                { "filter", StudioFilterPlugin::xmlTypeName, 0 },
                { "drive", StudioDrivePlugin::xmlTypeName, 0 },
                { "dynamics.gate", ChannelDynamicsPlugin::xmlTypeName, 0 },
                { "dynamics.comp", ChannelDynamicsPlugin::xmlTypeName, 1 },
                { "limiter", MasterLimiterPlugin::xmlTypeName, 0 },
                { "eq", ChannelEqPlugin::xmlTypeName, 0 }
            };

            for (const auto& effect : effects)
                cases.push_back({ caseId(effect.id, effect.variant, sampleRate, blockSize),
                                  renderPlugin(edit, effect.typeName, RenderKind::effect,
                                               effect.variant, 60, {}, sampleRate, blockSize) });

            cases.push_back({ caseId("kitpad", 0, sampleRate, blockSize),
                              renderPlugin(edit, KitPadSourcePlugin::xmlTypeName,
                                           RenderKind::kitPad, 0, 60, {}, sampleRate, blockSize) });
        }
    }

    return cases;
}

bool goldenWriteMode()
{
    return std::getenv("KANTUS_WRITE_RENDER_GOLDEN") != nullptr;
}

} // namespace

void runRenderHashSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusRenderHash_" + juce::String(juce::Time::currentTimeMillis()));
    folder.createDirectory();
    const auto sfzFile = writeTestSfz(folder);

    const auto cases = runRenderMatrix(edit, sfzFile);
    const auto expected = static_cast<std::size_t>(std::size(kRenderHashGoldens));

    if (goldenWriteMode()) {
        for (const auto& item : cases)
            std::cout << "    { \"" << item.id << "\", 0x" << std::hex << item.hash << std::dec << "ULL },\n";
        std::cout.flush();
        check("RenderHash golden table written", cases.size() == expected || expected == 1);
        folder.deleteRecursively();
        return;
    }

    check("RenderHash golden table covers every render case",
          cases.size() == expected);

    std::size_t mismatches = 0;

    for (std::size_t i = 0; i < cases.size() && i < expected; ++i) {
        const GoldenEntry& golden = kRenderHashGoldens[i];
        const bool sameId = cases[i].id == golden.id;
        const bool sameHash = cases[i].hash == golden.hash;

        if (! sameId || ! sameHash) {
            ++mismatches;
            std::cout << "RenderHash mismatch [" << i << "]: case " << cases[i].id
                      << " hash " << std::hex << cases[i].hash << std::dec
                      << ", golden " << golden.id << " hash " << std::hex << golden.hash
                      << std::dec << "\n";
        }
    }

    std::cout.flush();
    check("RenderHash every plugin render matches its golden hash", mismatches == 0 && cases.size() == expected);

    folder.deleteRecursively();
}

} // namespace kantus::tests
