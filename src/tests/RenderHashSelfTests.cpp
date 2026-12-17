#include "tests/RenderHashSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/KitPadSourcePlugin.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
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
    std::uint64_t hash = 0;
    std::vector<float> samples;
};

#if defined(_MSC_VER)
const GoldenEntry kRenderHashGoldens[] = {
#include "tests/RenderHashGolden.inc"
};
#endif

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
    instrumentLayerB,
    instrumentShaped,
    effect,
    kitPad
};

/** Renders one plugin over two blocks: block 0 with the start settings, block 1
    after the block-boundary parameter change. The hash covers both blocks. */
std::uint64_t renderPlugin(te::Edit& edit, const char* xmlTypeName, RenderKind kind,
                           int preset, int midiNote, const juce::File& sfzFile,
                           int sampleRate, int blockSize,
                           std::vector<float>* samplesOut = nullptr)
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

        if (kind == RenderKind::instrumentLayerB) {
            starter->setPreset(2);
            setParameter(*plugin, "layerBMode", 1.0f); // Sine
            setParameter(*plugin, "layerBMix", 80.0f);
            setParameter(*plugin, "layerBOctave", 0.0f);
        } else if (kind == RenderKind::instrumentShaped) {
            starter->setPreset(2);
            setParameter(*plugin, "cutoffHz", 900.0f);
            setParameter(*plugin, "resonance", 35.0f);
            setParameter(*plugin, "drive", 20.0f);
            setParameter(*plugin, "filterType", 0.0f);
            setParameter(*plugin, "filterEnv", 60.0f);
            setParameter(*plugin, "lfoTarget", 0.0f);
            setParameter(*plugin, "lfoDepth", 30.0f);
        }
    }

    if (kind == RenderKind::effect) {
        if (juce::String(xmlTypeName) == juce::String(StudioFilterPlugin::xmlTypeName)) {
            setParameter(*plugin, "cutoffHz", 2400.0f);
            setParameter(*plugin, "resonance", 30.0f);
            setParameter(*plugin, "drive", 10.0f);
        } else if (juce::String(xmlTypeName) == juce::String(StudioDrivePlugin::xmlTypeName)) {
            setParameter(*plugin, "drive", 28.0f);
            setParameter(*plugin, "toneHz", 10000.0f);
            // The matrix variant selects the transfer mode: tape, console or bitcrush.
            setParameter(*plugin, "mode", static_cast<float>(preset));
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
                limiter->setCeilingDb(preset == 1 ? -3.0f : -6.0f);
                limiter->setLookaheadMs(preset == 1 ? 5.0f : 2.0f);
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

        if (kind == RenderKind::effect) {
            fillInput(buffer, absoluteSample);

            // The hot limiter variant drives the input well over its ceiling so the lookahead
            // and release are actually engaged at every rate and block size.
            if (juce::String(xmlTypeName) == juce::String(MasterLimiterPlugin::xmlTypeName)
                && preset == 1)
                buffer.applyGain(6.0f);
        } else if (kind == RenderKind::kitPad) {
            buffer.clear();
        }

        te::MidiMessageArray midi;

        const bool instrumentKind = kind == RenderKind::instrument
                                    || kind == RenderKind::instrumentLayerB
                                    || kind == RenderKind::instrumentShaped;

        if (instrumentKind) {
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

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
            const auto* ptr = buffer.getReadPointer(channel);
            h = fnv1a64(ptr, sizeof(float) * static_cast<std::size_t>(blockSize), h);
            if (samplesOut != nullptr)
                samplesOut->insert(samplesOut->end(), ptr, ptr + blockSize);
        }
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

std::uint64_t hashMidiEvents(const te::MidiMessageArray& midi, std::uint64_t h)
{
    for (const auto& message : midi) {
        const double time = message.getTimeStamp();
        h = fnv1a64(&time, sizeof(time), h);
        h = fnv1a64(message.getRawData(),
                    static_cast<std::size_t>(message.getRawDataSize()), h);
    }
    return h;
}

/** 2H-B10: a 4-channel buffer carries a stereo program and a stereo key, with the limiter on
    and the gate at its threshold edge. */
std::uint64_t renderDynamicsSidechain(te::Edit& edit, int sampleRate, int blockSize,
                                      std::vector<float>* samplesOut = nullptr)
{
    auto plugin = createPlugin(edit, ChannelDynamicsPlugin::xmlTypeName);
    auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

    if (dynamics == nullptr)
        return 0;

    dynamics->setGateEnabled(true);
    dynamics->setGateThresholdDb(-40.0f);
    dynamics->setCompEnabled(true);
    dynamics->setThresholdDb(-24.0f);
    dynamics->setRatio(6.0f);
    dynamics->setAttackMs(3.0f);
    dynamics->setReleaseMs(100.0f);
    dynamics->setMakeupDb(0.0f);
    dynamics->setLimiterEnabled(true);
    dynamics->setCeilingDb(-3.0f);

    const te::PluginInitialisationInfo initInfo {
        te::TimePosition::fromSeconds(0.0), static_cast<double>(sampleRate), blockSize
    };
    plugin->baseClassInitialise(initInfo);

    juce::AudioBuffer<float> buffer(4, blockSize);
    auto h = 14695981039346656037ULL;

    for (int block = 0; block < kBlocksPerRender; ++block) {
        for (int i = 0; i < blockSize; ++i) {
            const double t = static_cast<double>(block * blockSize + i) / static_cast<double>(sampleRate);
            const auto program = static_cast<float>(
                0.42 * std::sin(2.0 * juce::MathConstants<double>::pi * 220.0 * t));
            const auto key = static_cast<float>(
                0.9 * std::sin(2.0 * juce::MathConstants<double>::pi * 110.0 * t));
            buffer.setSample(0, i, program);
            buffer.setSample(1, i, program);
            buffer.setSample(2, i, key);
            buffer.setSample(3, i, key);
        }

        te::MidiMessageArray midi;
        const auto startSeconds = static_cast<double>(block * blockSize) / static_cast<double>(sampleRate);
        const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                                  te::TimePosition::fromSeconds(startSeconds
                                                                + static_cast<double>(blockSize)
                                                                      / static_cast<double>(sampleRate)));
        te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0, range,
                                        true, false, false, false);
        plugin->applyToBuffer(context);

        for (int channel = 0; channel < 4; ++channel) {
            const auto* ptr = buffer.getReadPointer(channel);
            h = fnv1a64(ptr, sizeof(float) * static_cast<std::size_t>(blockSize), h);
            if (samplesOut != nullptr)
                samplesOut->insert(samplesOut->end(), ptr, ptr + blockSize);
        }
    }

    plugin->baseClassDeinitialise();
    plugin->deleteFromParent();
    return h;
}

/** 2H-B10: KitPadSourcePlugin emits MIDI, so its render hash covers the emitted events. */
std::uint64_t renderKitPadMidi(te::Edit& edit, int sampleRate, int blockSize)
{
    auto conductor = edit.insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit), nullptr, true);
    auto padTrack = edit.insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit), nullptr, true);

    if (conductor == nullptr || padTrack == nullptr)
        return 0;

    auto clip = conductor->insertMIDIClip(
        "Kit Notes",
        te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(1.0)),
        nullptr);

    if (clip != nullptr) {
        for (int i = 0; i < 8; ++i) {
            const double start = 0.05 * static_cast<double>(i);
            const double beat = edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(start)).inBeats();
            clip->getSequence().addNote(36, te::BeatPosition::fromBeats(beat),
                                        te::BeatDuration::fromBeats(0.05), 90 + i, 0, nullptr);
        }
    }

    auto plugin = edit.getPluginCache().createNewPlugin(
        KitPadSourcePlugin::create(conductor->itemID, 36, {}));
    auto* kitPad = dynamic_cast<KitPadSourcePlugin*>(plugin.get());

    if (kitPad == nullptr) {
        edit.deleteTrack(conductor.get());
        edit.deleteTrack(padTrack.get());
        return 0;
    }

    padTrack->pluginList.insertPlugin(plugin, 0, nullptr);

    // Build the immutable snapshot on the message thread.
    for (int i = 0; i < 4; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);

    const te::PluginInitialisationInfo initInfo {
        te::TimePosition::fromSeconds(0.0), static_cast<double>(sampleRate), blockSize
    };
    kitPad->baseClassInitialise(initInfo);

    juce::AudioBuffer<float> buffer(2, blockSize);
    auto h = 14695981039346656037ULL;

    for (int block = 0; block < 4; ++block) {
        buffer.clear();
        te::MidiMessageArray midi;
        midi.reserve(256);

        const auto startSeconds = static_cast<double>(block * blockSize) / static_cast<double>(sampleRate);
        const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                                  te::TimePosition::fromSeconds(startSeconds
                                                                + static_cast<double>(blockSize)
                                                                      / static_cast<double>(sampleRate)));
        te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0, range,
                                        true, false, false, false);
        kitPad->applyToBuffer(context);
        h = hashMidiEvents(midi, h);
    }

    kitPad->baseClassDeinitialise();
    plugin->deleteFromParent();
    edit.deleteTrack(padTrack.get());
    edit.deleteTrack(conductor.get());
    return h;
}

std::vector<RenderCase> runRenderMatrix(te::Edit& edit, const juce::File& sfzFile, bool captureSamples)
{
    std::vector<RenderCase> cases;
    cases.reserve(200);

    auto runPlug = [&](const std::string& id, const char* xmlTypeName, RenderKind kind,
                       int preset, int midiNote, const juce::File& sfz, int sr, int bs) {
        std::vector<float> buf;
        const auto h = renderPlugin(edit, xmlTypeName, kind, preset, midiNote, sfz, sr, bs,
                                    captureSamples ? &buf : nullptr);
        cases.push_back({ id, h, std::move(buf) });
    };

    for (const int sampleRate : kSampleRates) {
        for (const int blockSize : kBlockSizes) {
            for (int preset = 0; preset < StarterInstrumentPlugin::kNumBuiltInPresets; ++preset) {
                const int note = preset == 3 ? 36 : 60;
                runPlug(caseId("synth", preset, sampleRate, blockSize),
                        StarterInstrumentPlugin::xmlTypeName, RenderKind::instrument,
                        preset, note, {}, sampleRate, blockSize);
            }

            if (sfzFile != juce::File())
                runPlug(caseId("synth.sfz", 0, sampleRate, blockSize),
                        StarterInstrumentPlugin::xmlTypeName, RenderKind::instrument,
                        -1, 60, sfzFile, sampleRate, blockSize);

            const struct EffectCase {
                const char* id;
                const char* typeName;
                int variant;
            } effects[] = {
                { "filter", StudioFilterPlugin::xmlTypeName, 0 },
                { "drive", StudioDrivePlugin::xmlTypeName, 0 },
                { "drive.tape", StudioDrivePlugin::xmlTypeName, 1 },
                { "drive.console", StudioDrivePlugin::xmlTypeName, 2 },
                { "drive.crush", StudioDrivePlugin::xmlTypeName, 3 },
                { "dynamics.gate", ChannelDynamicsPlugin::xmlTypeName, 0 },
                { "dynamics.comp", ChannelDynamicsPlugin::xmlTypeName, 1 },
                { "limiter", MasterLimiterPlugin::xmlTypeName, 0 },
                { "limiter.hot", MasterLimiterPlugin::xmlTypeName, 1 },
                { "eq", ChannelEqPlugin::xmlTypeName, 0 }
            };

            for (const auto& effect : effects)
                runPlug(caseId(effect.id, effect.variant, sampleRate, blockSize),
                        effect.typeName, RenderKind::effect,
                        effect.variant, 60, {}, sampleRate, blockSize);

            // Layer B and the post-shaping chain, which used to share one fallback hash.
            runPlug(caseId("synth.layerb", 0, sampleRate, blockSize),
                    StarterInstrumentPlugin::xmlTypeName, RenderKind::instrumentLayerB,
                    -1, 60, {}, sampleRate, blockSize);
            runPlug(caseId("synth.shaped", 0, sampleRate, blockSize),
                    StarterInstrumentPlugin::xmlTypeName, RenderKind::instrumentShaped,
                    -1, 60, {}, sampleRate, blockSize);

            // A 4-channel sidechain key with the limiter on and the gate at its edge.
            {
                std::vector<float> buf;
                const auto h = renderDynamicsSidechain(edit, sampleRate, blockSize,
                                                       captureSamples ? &buf : nullptr);
                cases.push_back({ caseId("dynamics.sidechain", 0, sampleRate, blockSize), h, std::move(buf) });
            }

            // KitPadSource emits MIDI, not audio: the hash covers the emitted events.
            cases.push_back({ caseId("kitpad.midi", 0, sampleRate, blockSize),
                              renderKitPadMidi(edit, sampleRate, blockSize), {} });

            runPlug(caseId("kitpad", 0, sampleRate, blockSize),
                    KitPadSourcePlugin::xmlTypeName, RenderKind::kitPad,
                    0, 60, {}, sampleRate, blockSize);
        }
    }

    return cases;
}

bool goldenWriteMode()
{
    return std::getenv("KANTUS_WRITE_RENDER_GOLDEN") != nullptr;
}

bool renderZ5MediumWav(const juce::File& destWav)
{
    AudioSession z5Session(false);
    auto& edit = z5Session.getEdit();
    auto& controller = z5Session.getProjectController();
    auto& host = z5Session.getPluginHostManager();

    controller.resetToEmptyProject(host);
    const auto initial = te::getAllTracks(edit);
    for (int i = initial.size(); --i >= 0;)
        if (initial[i] != nullptr && ! te::TrackList::isFixedTrack(initial[i]->state))
            controller.deleteTrack(*initial[i]);

    for (int i = 0; i < 16; ++i) {
        auto* track = controller.addMidiTrack("Z5 Track " + juce::String(i + 1));
        if (track == nullptr)
            continue;
        if (i < 4) {
            if (auto synth = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName)) {
                if (auto* st = dynamic_cast<StarterInstrumentPlugin*>(synth.get()))
                    st->setPreset(i % StarterInstrumentPlugin::kNumBuiltInPresets);
                track->pluginList.insertPlugin(synth, 0, nullptr);
            }
            if (auto eq = createPlugin(edit, ChannelEqPlugin::xmlTypeName))
                track->pluginList.insertPlugin(eq, -1, nullptr);
            if (auto dyn = createPlugin(edit, ChannelDynamicsPlugin::xmlTypeName))
                track->pluginList.insertPlugin(dyn, -1, nullptr);

            const auto start = te::TimePosition::fromSeconds(0.0);
            const auto end = te::TimePosition::fromSeconds(4.0);
            if (auto clip = track->insertMIDIClip("Z5 Notes", { start, end }, nullptr)) {
                for (int n = 0; n < 4; ++n)
                    clip->getSequence().addNote(48 + i * 4 + n * 3,
                                                te::BeatPosition::fromBeats(n * 1.5),
                                                te::BeatDuration::fromBeats(1.0),
                                                100, 0, nullptr);
            }
        }
    }

    destWav.deleteFile();
    return analysis::renderRangeToWav(edit, te::getAllTracks(edit), true,
                                      { te::TimePosition::fromSeconds(0.0),
                                        te::TimePosition::fromSeconds(4.0) },
                                      destWav);
}

bool readWavFloats(const juce::File& file, juce::AudioBuffer<float>& out)
{
    if (! file.existsAsFile())
        return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader(
        wav.createReaderFor(file.createInputStream().release(), true));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;
    out.setSize(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    return reader->read(&out, 0, out.getNumSamples(), 0, true, true);
}

} // namespace

void runRenderHashSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusRenderHash_" + juce::String(juce::Time::currentTimeMillis()));
    folder.createDirectory();
    const auto sfzFile = writeTestSfz(folder);

    const char* writeSamplesDirEnv = std::getenv("KANTUS_WRITE_RENDER_SAMPLES");
    const char* compareSamplesDirEnv = std::getenv("KANTUS_COMPARE_RENDER_SAMPLES");
    const bool captureSamples = (writeSamplesDirEnv != nullptr || compareSamplesDirEnv != nullptr);

    const auto cases = runRenderMatrix(edit, sfzFile, captureSamples);

    if (writeSamplesDirEnv != nullptr) {
        const juce::File outDir(writeSamplesDirEnv);
        outDir.createDirectory();
        bool wroteAll = true;
        for (const auto& item : cases) {
            if (item.samples.empty())
                continue;
            const auto outFile = outDir.getChildFile(juce::String(item.id) + ".f32");
            outFile.deleteFile();
            if (! outFile.replaceWithData(item.samples.data(),
                                           item.samples.size() * sizeof(float)))
                wroteAll = false;
        }
        const bool wroteZ5 = renderZ5MediumWav(outDir.getChildFile("z5-medium.wav"));
        check("RenderHash wrote raw baseline samples and z5-medium.wav", wroteAll && wroteZ5);
        folder.deleteRecursively();
        return;
    }

    if (compareSamplesDirEnv != nullptr) {
        constexpr float kToleranceLinear = 1.0e-6f; // -120 dBFS
        const juce::File baseDir(compareSamplesDirEnv);
        float worstLinear = 0.0f;
        std::string worstCase;
        int compared = 0;
        int exceeded = 0;

        for (const auto& item : cases) {
            if (item.samples.empty())
                continue;
            const auto refFile = baseDir.getChildFile(juce::String(item.id) + ".f32");
            juce::MemoryBlock refData;
            if (! refFile.loadFileAsData(refData)
                || refData.getSize() != item.samples.size() * sizeof(float)) {
                ++exceeded;
                continue;
            }
            const auto* refFloats = static_cast<const float*>(refData.getData());
            for (std::size_t s = 0; s < item.samples.size(); ++s) {
                const float diff = std::abs(item.samples[s] - refFloats[s]);
                if (diff > worstLinear) {
                    worstLinear = diff;
                    worstCase = item.id;
                }
                if (diff >= kToleranceLinear) {
                    ++exceeded;
                    break;
                }
            }
            ++compared;
        }

        const auto z5NowWav = folder.getChildFile("z5-medium-now.wav");
        juce::AudioBuffer<float> z5RefBuf, z5NowBuf;
        const bool z5Rendered = renderZ5MediumWav(z5NowWav)
                                && readWavFloats(baseDir.getChildFile("z5-medium.wav"), z5RefBuf)
                                && readWavFloats(z5NowWav, z5NowBuf)
                                && z5RefBuf.getNumChannels() == z5NowBuf.getNumChannels()
                                && z5RefBuf.getNumSamples() == z5NowBuf.getNumSamples();
        float z5Worst = 0.0f;
        if (z5Rendered) {
            for (int c = 0; c < z5RefBuf.getNumChannels(); ++c) {
                const float* a = z5RefBuf.getReadPointer(c);
                const float* b = z5NowBuf.getReadPointer(c);
                for (int s = 0; s < z5RefBuf.getNumSamples(); ++s)
                    z5Worst = std::max(z5Worst, std::abs(a[s] - b[s]));
            }
        }
        const float combinedWorst = std::max(worstLinear, z5Worst);
        const double worstDb = combinedWorst > 0.0f ? 20.0 * std::log10(combinedWorst) : -200.0;
        std::cout << "RenderHash null-diff: compared=" << compared
                  << " exceeded=" << exceeded
                  << " worstDb=" << worstDb << " (" << worstCase << ")"
                  << " z5Worst=" << z5Worst << "\n";
        std::cout.flush();
        check("RenderHash raw samples and z5-medium stay below -120 dBFS residual",
              compared > 0 && exceeded == 0 && z5Rendered && z5Worst < kToleranceLinear);
        folder.deleteRecursively();
        return;
    }

#if defined(_MSC_VER)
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
#else
    check("RenderHash rendered sample matrix non-empty (exact hashes are MSVC-only)", ! cases.empty());
#endif

    folder.deleteRecursively();
}

} // namespace kantus::tests
