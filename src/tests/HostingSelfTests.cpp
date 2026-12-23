#include "tests/HostingSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "engine/AudioAnalysis.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/MultiOutRouting.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SessionStateSerializer.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "tests/RtAllocationProbe.h"
#include "ui/PluginManagerWindow.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/KantusSynthEditorView.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_graphics/juce_graphics.h>
#include <cmath>
#include <iostream>
#include <limits>
#include <optional>
#include <vector>

namespace kantus::tests {

namespace {

juce::var makePluginObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::File makeHostingTestDirectory(const juce::String& label)
{
    const auto directory = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile("KantusHostingSelfTest_" + label + "_"
                                             + juce::String(juce::Time::currentTimeMillis()));
    directory.createDirectory();
    return directory;
}

bool containsFile(const std::vector<PluginHostManager::ManagedPlugin>& entries,
                  const juce::String& path)
{
    for (const auto& entry : entries)
        if (entry.fileOrIdentifier == path)
            return true;

    return false;
}

// G-03: a blacklisted plugin is listed as disabled with the reason it was refused.
void testPluginManagerList(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    PluginHostManager host(session.getEngine(),
                           directory.getChildFile("pm-cache.xml"),
                           directory.getChildFile("pm-settings.xml"));

    const auto broken = directory.getChildFile("Broken Plugin.vst3");
    broken.replaceWithText("not a plugin");
    host.blacklistPluginFile(broken);

    const auto entries = host.getManagedPlugins(true);
    bool found = false;
    PluginHostManager::ManagedPlugin entry;

    for (const auto& candidate : entries) {
        if (candidate.fileOrIdentifier == broken.getFullPathName()) {
            found = true;
            entry = candidate;
            break;
        }
    }

    check("G03 a blacklisted plugin appears disabled with a reason (found: "
              + juce::String(found ? "yes" : "no") + ", enabled: "
              + juce::String(entry.enabled ? "yes" : "no") + ", reason: '"
              + entry.disabledReason + "')",
          found && ! entry.enabled && entry.disabledReason.isNotEmpty());

    host.setManagedPluginHidden(broken.getFullPathName(), true);
    const auto visibleEntries = host.getManagedPlugins(false);
    const auto allEntries = host.getManagedPlugins(true);

    check("G03 hiding a plugin removes it from the visible list and keeps it in the full list",
          ! containsFile(visibleEntries, broken.getFullPathName())
              && containsFile(allEntries, broken.getFullPathName()));

    host.setManagedPluginEnabled(broken.getFullPathName(), nullptr);
    check("G03 re-enabling a plugin clears its blacklist entry and hidden state",
          ! containsFile(host.getManagedPlugins(true), broken.getFullPathName()));

    bool hasList = false;
    bool hasEnable = false;
    bool hasRescan = false;

    for (const auto& spec : CommandService::specs()) {
        hasList = hasList || spec.id == "plugin.list";
        hasEnable = hasEnable || spec.id == "plugin.enable";
        hasRescan = hasRescan || spec.id == "plugin.rescan";
    }

    check("G03 plugin.list, plugin.enable and plugin.rescan are registered",
          hasList && hasEnable && hasRescan);
}

std::vector<PluginHostManager::ManagedPlugin> makePluginManagerFixture()
{
    using ManagedPlugin = PluginHostManager::ManagedPlugin;

    std::vector<ManagedPlugin> entries;
    entries.push_back({ "a", "Studio Grand", "Kantus Tests", "Instrument",
                        "/fixture/Studio Grand.vst3", "VST3", true, true, false, {}, 64 });
    entries.push_back({ "b", "Channel EQ", "Kantus Tests", "EQ",
                        "/fixture/Channel EQ.vst3", "VST3", false, true, false, {}, 0 });
    entries.push_back({ "c", "Analog Pad", "Kantus Tests", "Instrument",
                        "/fixture/Analog Pad.vst3", "VST3", true, false, false,
                        "Crashed while scanning", 32 });
    entries.push_back({ "d", "Room Reverb", "Kantus Tests", "Reverb",
                        "/fixture/Room Reverb.vst3", "VST3", false, true, true, {},
                        PluginHostManager::kLatencyNotMeasured });
    entries.push_back({ "e", "Tape Delay", "Kantus Tests", "Delay",
                        "/fixture/Tape Delay.vst3", "VST3", false, false, false,
                        "Timed out while scanning", 128 });
    return entries;
}

void writeSnapshotIfRequested(const juce::Image& image, const juce::String& suffix)
{
    const auto base = juce::SystemStats::getEnvironmentVariable("KANTUS_HOSTING_UI_SNAPSHOT", {});

    if (base.isEmpty() || ! image.isValid())
        return;

    auto file = juce::File(base);

    if (suffix.isNotEmpty())
        file = file.getSiblingFile(file.getFileNameWithoutExtension() + suffix
                                   + file.getFileExtension());

    file.getParentDirectory().createDirectory();
    file.deleteFile();

    juce::FileOutputStream stream(file);

    if (stream.openedOk()) {
        juce::PNGImageFormat png;
        png.writeImageToStream(image, stream);
    }
}

void testPluginManagerWindow(const CheckFn& check, AudioSession& session, const juce::File& directory){
    PluginHostManager host(session.getEngine(),
                           directory.getChildFile("pm-window-cache.xml"),
                           directory.getChildFile("pm-window-settings.xml"));
    const auto entries = makePluginManagerFixture();

    NormaLookAndFeel darkLaf;
    PluginManagerWindow darkWindow(host, darkLaf);
    darkWindow.setEntriesForTest(entries);
    darkWindow.setSize(960, 600);
    const auto darkImage = darkWindow.renderPreview(960, 600);

    check("G03 the plugin manager draws five rows and their columns (rows "
              + juce::String(darkWindow.getRowCount()) + ", image "
              + juce::String(darkImage.getWidth()) + "x" + juce::String(darkImage.getHeight()) + ")",
          darkWindow.getRowCount() == 5 && darkImage.isValid()
              && darkImage.getWidth() == 960 && darkImage.getHeight() == 600
              && darkWindow.getRowText(2).contains("Crashed while scanning"));
    writeSnapshotIfRequested(darkImage, {});

    NormaLookAndFeel lightLaf;
    lightLaf.setAppearance(Appearance::light);
    PluginManagerWindow lightWindow(host, lightLaf);
    lightWindow.setEntriesForTest(entries);
    lightWindow.setSize(960, 600);
    const auto lightImage = lightWindow.renderPreview(960, 600);
    check("G03 the plugin manager paints in the light appearance", lightImage.isValid());
    writeSnapshotIfRequested(lightImage, "-light");

    NormaLookAndFeel highLaf;
    highLaf.setAppearance(Appearance::dark_high);
    PluginManagerWindow highWindow(host, highLaf);
    highWindow.setEntriesForTest(entries);
    highWindow.setSize(960, 600);
    const auto highImage = highWindow.renderPreview(960, 600);
    check("G03 the plugin manager paints in the high contrast appearance", highImage.isValid());
    writeSnapshotIfRequested(highImage, "-high");
}

//==============================================================================
// G-05: sidechain key for Channel Dynamics.

constexpr double kSidechainSampleRate = 48000.0;
constexpr double kSidechainRenderSeconds = 1.05;
// The kick runs from 0.20 s to 0.32 s and fades out over its last 20 ms, so the duck window
// stays fully inside the sustain and the baseline window sits before the first kick.
constexpr double kSidechainBaselineStart = 0.05;
constexpr double kSidechainBaselineEnd = 0.15;
constexpr double kSidechainDuckStart = 0.23;
constexpr double kSidechainDuckEnd = 0.29;

/** Writes the mono test audio: a 60 Hz kick at 0.20 s, or a sustained 1 kHz tone. */
bool writeSidechainTestAudio(const juce::File& file, bool kick)
{
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(kSidechainSampleRate)
                                .withNumChannels(1)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(kSidechainRenderSeconds * kSidechainSampleRate));
    juce::AudioBuffer<float> buffer(1, samples);

    for (int i = 0; i < samples; ++i) {
        const double t = static_cast<double>(i) / kSidechainSampleRate;
        double value = 0.0;

        if (kick) {
            if (t >= 0.20 && t < 0.32) {
                const double local = t - 0.20;
                const double fadeIn = std::min(1.0, local / 0.004);
                const double fadeOut = std::min(1.0, (0.32 - t) / 0.020);
                value = 0.9 * std::sin(juce::MathConstants<double>::twoPi * 60.0 * local)
                        * std::min(fadeIn, fadeOut);
            }
        } else if (t >= 0.02 && t < 1.0) {
            const double fadeIn = std::min(1.0, (t - 0.02) / 0.010);
            const double fadeOut = std::min(1.0, (1.0 - t) / 0.010);
            value = 0.2 * std::sin(juce::MathConstants<double>::twoPi * 1000.0 * t)
                    * std::min(fadeIn, fadeOut);
        }

        buffer.setSample(0, i, static_cast<float>(value));
    }

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

bool readSidechainRender(const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int count = static_cast<int>(reader->lengthInSamples);
    buffer.setSize(juce::jmax(1, static_cast<int>(reader->numChannels)), count);

    if (! reader->read(&buffer, 0, count, 0, true, true))
        return false;

    sampleRate = reader->sampleRate;
    return true;
}

/** RMS over every channel between two times, in dBFS. */
double sidechainRmsDb(const juce::AudioBuffer<float>& buffer, double sampleRate,
                      double startSeconds, double endSeconds)
{
    const int start = juce::jlimit(0, buffer.getNumSamples(),
                                   static_cast<int>(std::lround(startSeconds * sampleRate)));
    const int end = juce::jlimit(start, buffer.getNumSamples(),
                                 static_cast<int>(std::lround(endSeconds * sampleRate)));
    double sum = 0.0;
    long long count = 0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
        const auto* samples = buffer.getReadPointer(channel);

        for (int i = start; i < end; ++i) {
            sum += static_cast<double>(samples[i]) * static_cast<double>(samples[i]);
            ++count;
        }
    }

    if (count == 0 || sum <= 0.0)
        return -200.0;

    return 10.0 * std::log10(sum / static_cast<double>(count));
}

// G-05: a kick on track A ducks a sustained tone on track B by at least 6 dB through
// Channel Dynamics. The compressor runs at threshold -24 dBFS and ratio 20:1; a 0.9 peak
// key against a 0.2 amplitude tone gives about 12 dB of ducking. The 6 dB pass line is the
// documented acceptance threshold, and the render is offline at 48 kHz with 512 sample blocks.
void testChannelDynamicsSidechainDucking(const CheckFn& check, AudioSession& session,
                                         const juce::File& directory)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);

    auto* keyTrack = projects.addAudioTrack("G05 Key");
    auto* toneTrack = projects.addAudioTrack("G05 Tone");
    const auto kickFile = directory.getChildFile("g05-kick.wav");
    const auto toneFile = directory.getChildFile("g05-tone.wav");

    const bool built = keyTrack != nullptr && toneTrack != nullptr
                       && writeSidechainTestAudio(kickFile, true)
                       && writeSidechainTestAudio(toneFile, false);

    te::Plugin::Ptr plugin;
    ChannelDynamicsPlugin* dynamics = nullptr;
    bool clipsOk = false;
    bool reportsKey = false;

    if (built) {
        const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        const auto kickClip = keyTrack->insertWaveClip("G05 Kick", kickFile,
                                                       te::ClipPosition { clipRange, {} }, false);
        const auto toneClip = toneTrack->insertWaveClip("G05 Tone", toneFile,
                                                        te::ClipPosition { clipRange, {} }, false);
        clipsOk = kickClip != nullptr && toneClip != nullptr;

        plugin = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
        dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

        if (dynamics != nullptr) {
            dynamics->setGateEnabled(false);
            dynamics->setCompEnabled(true);
            dynamics->setThresholdDb(-24.0f);
            dynamics->setRatio(20.0f);
            dynamics->setAttackMs(5.0f);
            dynamics->setReleaseMs(120.0f);
            dynamics->setMakeupDb(0.0f);
            dynamics->setLimiterEnabled(false);
            toneTrack->pluginList.insertPlugin(plugin, 0, nullptr);

            // The key input only exists when the plugin declares it.
            reportsKey = plugin->getInputChannelNames().size() >= 4;

            juce::String keyError;

            if (! PluginHostManager::setPluginSidechainSource(*edit, *plugin,
                                                             keyTrack->itemID.toString(), false,
                                                             &keyError)) {
                clipsOk = false;
                check("G05 Channel Dynamics key wiring failed: " + keyError, false);
            }
        }

        // The key track is muted so the render holds only the ducked tone; a sidechain
        // source keeps processing while muted, which is what feeds the key input.
        keyTrack->setMute(true);
    }

    const te::TimeRange renderRange(te::TimePosition::fromSeconds(0.0),
                                    te::TimePosition::fromSeconds(kSidechainRenderSeconds));
    const auto renderFile = directory.getChildFile("g05-ducking.wav");
    const bool rendered = built && clipsOk && dynamics != nullptr
                          && analysis::renderRangeToWav(*edit, { keyTrack, toneTrack }, false,
                                                        renderRange, renderFile);

    juce::AudioBuffer<float> audio;
    double rate = kSidechainSampleRate;
    const bool read = rendered && readSidechainRender(renderFile, audio, rate);

    const double baselineDb = read ? sidechainRmsDb(audio, rate, kSidechainBaselineStart, kSidechainBaselineEnd) : -200.0;
    const double duckedDb = read ? sidechainRmsDb(audio, rate, kSidechainDuckStart, kSidechainDuckEnd) : -200.0;
    const double duckDb = baselineDb - duckedDb;

    check("G05 Channel Dynamics reports a key input (input channels "
              + juce::String(plugin != nullptr ? plugin->getInputChannelNames().size() : 0)
              + ", want 4)",
          reportsKey);

    check("G05 a kick on track A ducks a sustained tone on track B by at least 6 dB (measured "
              + juce::String(duckDb, 2) + " dB, baseline " + juce::String(baselineDb, 2)
              + " dBFS, ducked " + juce::String(duckedDb, 2)
              + " dBFS, threshold -24 dBFS, ratio 20:1)",
          read && duckDb >= 6.0);
}

// G-05: the pre-fader tap takes the key before the source fader, and its key bus stays out
// of the mix. The source fader is pulled to -60 dB, so a post-fader tap would not duck at all.
void testPreFaderSidechainTap(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);
    auto* keyTrack = projects.addAudioTrack("G05 Pre Key");
    auto* toneTrack = projects.addAudioTrack("G05 Pre Tone");
    const auto kickFile = directory.getChildFile("g05-pre-kick.wav");
    const auto toneFile = directory.getChildFile("g05-pre-tone.wav");

    bool built = keyTrack != nullptr && toneTrack != nullptr
                 && writeSidechainTestAudio(kickFile, true)
                 && writeSidechainTestAudio(toneFile, false);

    te::Plugin::Ptr plugin;
    ChannelDynamicsPlugin* dynamics = nullptr;
    bool wired = false;
    juce::String wireError;

    if (built) {
        const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        built = keyTrack->insertWaveClip("G05 Pre Kick", kickFile, te::ClipPosition { clipRange, {} }, false) != nullptr
                && toneTrack->insertWaveClip("G05 Pre Tone", toneFile, te::ClipPosition { clipRange, {} }, false) != nullptr;

        if (auto* volume = keyTrack->getVolumePlugin())
            volume->setVolumeDb(-60.0f);

        plugin = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
        dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

        if (dynamics != nullptr) {
            dynamics->setGateEnabled(false);
            dynamics->setCompEnabled(true);
            dynamics->setThresholdDb(-24.0f);
            dynamics->setRatio(20.0f);
            dynamics->setAttackMs(5.0f);
            dynamics->setReleaseMs(120.0f);
            dynamics->setMakeupDb(0.0f);
            dynamics->setLimiterEnabled(false);
            toneTrack->pluginList.insertPlugin(plugin, 0, nullptr);

            wired = PluginHostManager::setPluginSidechainSource(*edit, *plugin,
                                                               keyTrack->itemID.toString(), true,
                                                               &wireError);
        }
    }

    te::AudioTrack* keyBus = nullptr;
    int auxBusCount = 0;

    for (auto* track : te::getAudioTracks(*edit))
        if (track != nullptr && ProjectController::isAuxBusTrack(*track)) {
            keyBus = track;
            ++auxBusCount;
        }

    const bool busMuted = keyBus != nullptr && keyBus->isMuted(false);

    bool sendOk = false;
    int keyBusNumber = -1;

    if (keyBus != nullptr)
        for (auto* auxReturn : keyBus->pluginList.getPluginsOfType<te::AuxReturnPlugin>())
            keyBusNumber = auxReturn->busNumber.get();

    if (keyTrack != nullptr && keyBusNumber >= 0)
        for (auto* send : keyTrack->pluginList.getPluginsOfType<te::AuxSendPlugin>())
            if (send->getBusNumber() == keyBusNumber && std::abs(send->getGainDb()) < 0.1f)
                sendOk = true;

    const te::TimeRange renderRange(te::TimePosition::fromSeconds(0.0),
                                    te::TimePosition::fromSeconds(kSidechainRenderSeconds));
    const auto renderFile = directory.getChildFile("g05-pre-fader.wav");
    juce::Array<te::Track*> renderTracks;
    renderTracks.add(keyTrack);
    renderTracks.add(toneTrack);

    if (keyBus != nullptr && keyBus != keyTrack && keyBus != toneTrack)
        renderTracks.add(keyBus);

    const bool rendered = built && wired && dynamics != nullptr
                          && analysis::renderRangeToWav(*edit, renderTracks, false,
                                                        renderRange, renderFile);

    juce::AudioBuffer<float> audio;
    double rate = kSidechainSampleRate;
    const bool read = rendered && readSidechainRender(renderFile, audio, rate);

    const double baselineDb = read ? sidechainRmsDb(audio, rate, kSidechainBaselineStart, kSidechainBaselineEnd) : -200.0;
    const double duckedDb = read ? sidechainRmsDb(audio, rate, kSidechainDuckStart, kSidechainDuckEnd) : -200.0;
    const double duckDb = baselineDb - duckedDb;

    check("G05 the pre-fader tap ducks by at least 6 dB with the source fader at -60 dB (measured "
              + juce::String(duckDb, 2) + " dB, baseline " + juce::String(baselineDb, 2)
              + ", ducked " + juce::String(duckedDb, 2) + ", rendered "
              + juce::String(rendered ? "yes" : "no") + ", read " + juce::String(read ? "yes" : "no")
              + ", wire '" + (wired ? juce::String("ok") : wireError) + "')",
          read && duckDb >= 6.0);

    check("G05 the pre-fader key bus is one muted control bus with a unity send (buses "
              + juce::String(auxBusCount) + ", muted " + juce::String(busMuted ? "yes" : "no")
              + ", send " + juce::String(sendOk ? "ok" : "missing") + ")",
          wired && auxBusCount == 1 && busMuted && sendOk);
}

// G-05: the key input drives the detector with no graph around the plugin, and the keyed
// path allocates nothing on the audio thread.
void testChannelDynamicsKeyInput(const CheckFn& check, AudioSession& session)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    auto plugin = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
    auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

    bool ok = dynamics != nullptr;

    if (ok) {
        dynamics->setGateEnabled(false);
        dynamics->setCompEnabled(true);
        dynamics->setThresholdDb(-24.0f);
        dynamics->setRatio(20.0f);
        dynamics->setAttackMs(5.0f);
        dynamics->setReleaseMs(120.0f);
        dynamics->setMakeupDb(0.0f);
        dynamics->setLimiterEnabled(false);

        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        plugin->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), sampleRate, blockSize });

        juce::AudioBuffer<float> audio(4, blockSize);
        te::MidiMessageArray midi;
        const te::TimeRange blockRange(te::TimePosition::fromSeconds(0.0),
                                       te::TimePosition::fromSeconds(static_cast<double>(blockSize) / sampleRate));
        te::PluginRenderContext context(&audio, 0, blockSize, &midi, 0.0, blockRange, true, false, false, false);

        std::int64_t absoluteSample = 0;

        auto renderBlock = [&](float keyPeak) {
            for (int i = 0; i < blockSize; ++i) {
                const double t = static_cast<double>(absoluteSample + i) / sampleRate;
                const auto tone = static_cast<float>(0.2 * std::sin(juce::MathConstants<double>::twoPi * 1000.0 * t));
                audio.setSample(0, i, tone);
                audio.setSample(1, i, tone);
                audio.setSample(2, i, keyPeak);
                audio.setSample(3, i, -keyPeak);
            }

            plugin->applyToBuffer(context);
            absoluteSample += blockSize;

            double sum = 0.0;

            for (int channel = 0; channel < 2; ++channel)
                for (int i = 0; i < blockSize; ++i) {
                    const double sample = static_cast<double>(audio.getSample(channel, i));
                    sum += sample * sample;
                }

            return sum > 0.0 ? 10.0 * std::log10(sum / (2.0 * blockSize)) : -200.0;
        };

        double quietDb = -200.0;
        double keyedDb = -200.0;

        for (int block = 0; block < 6; ++block)
            quietDb = renderBlock(0.0f);

        for (int block = 0; block < 6; ++block)
            keyedDb = renderBlock(0.9f);

        const double duckDb = quietDb - keyedDb;

        std::uint64_t allocations = 0;
        {
            ScopedAllocationCounter counter;
            renderBlock(0.9f);
            allocations = counter.getCount();
        }

        std::cout << "G05 key input: quiet " << quietDb << " dBFS, keyed " << keyedDb
                  << " dBFS, ducking " << duckDb << " dB, allocations " << allocations << "\n";
        std::cout.flush();

        check("G05 the key input ducks the detector by at least 6 dB with no graph (measured "
                  + juce::String(duckDb, 2) + " dB)",
              duckDb >= 6.0);
        check("G05 the keyed render block allocates nothing on the audio thread (measured "
                  + juce::String(static_cast<int>(allocations)) + " allocations)",
              allocations == 0);

        plugin->baseClassDeinitialise();
    } else {
        check("G05 the key input ducks the detector by at least 6 dB with no graph (no plugin)", false);
        check("G05 the keyed render block allocates nothing on the audio thread (no plugin)", false);
    }
}

// G-05: the commands wire and clear the key with one readable undo label each.
void testSidechainCommands(const CheckFn& check, AudioSession& session)
{
    auto& edit = session.getEdit();
    ChannelDynamicsPlugin* dynamics = nullptr;
    te::AudioTrack* owner = nullptr;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || owner != nullptr)
            continue;

        if (auto* candidate = track->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>()) {
            dynamics = candidate;
            owner = track;
        }
    }

    te::AudioTrack* source = nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track != owner) {
            source = track;
            break;
        }

    bool hasSet = false;
    bool hasClear = false;

    for (const auto& spec : CommandService::specs()) {
        hasSet = hasSet || spec.id == "plugin.sidechain.set";
        hasClear = hasClear || spec.id == "plugin.sidechain.clear";
    }

    check("G05 plugin.sidechain.set and plugin.sidechain.clear are registered", hasSet && hasClear);

    if (dynamics == nullptr || source == nullptr) {
        check("G05 plugin.sidechain.set wires the key as one undo step (no starter Channel Dynamics)", false);
        check("G05 plugin.sidechain.clear removes the key as one undo step (no starter Channel Dynamics)", false);
        return;
    }

    CommandService service(session);
    auto& undoManager = edit.getUndoManager();
    const int undoBefore = undoManager.getUndoDescriptions().size();

    auto setArgs = makePluginObject();
    setProp(setArgs, "pluginId", dynamics->itemID.toString());
    setProp(setArgs, "source", source->itemID.toString());
    const auto setResult = service.execute("plugin.sidechain.set", setArgs);

    const bool setApplied = setResult.status.startsWith("applied");
    const bool setWired = PluginHostManager::getPluginSidechainSourceName(*dynamics) == source->getName()
                          && dynamics->getSidechainSourceID() == source->itemID
                          && dynamics->getNumWires() > 0;
    const bool setOneStep = undoManager.getUndoDescriptions().size() == undoBefore + 1
                            && undoManager.getUndoDescription() == "Set Sidechain";

    check("G05 plugin.sidechain.set wires the key as one undo step (status '"
              + setResult.status + "', label '" + undoManager.getUndoDescription()
              + "', steps " + juce::String(undoManager.getUndoDescriptions().size() - undoBefore) + ")",
          setApplied && setWired && setOneStep);

    undoManager.undo();
    const bool undone = PluginHostManager::getPluginSidechainSourceName(*dynamics).isEmpty();
    undoManager.redo();
    const bool redone = PluginHostManager::getPluginSidechainSourceName(*dynamics) == source->getName();
    check("G05 undo and redo move the key with the one labelled step", undone && redone);

    // 2M-05: agent state reports the key source without reading the Edit XML.
    auto sidechainSummary = [&](const juce::var& tracksState) -> juce::DynamicObject* {
        auto* byId = tracksState.getProperty(juce::Identifier("byId"), {}).getDynamicObject();

        if (byId == nullptr)
            return nullptr;

        auto* ownerState = byId->getProperty(juce::Identifier(owner->itemID.toString()))
                               .getDynamicObject();

        if (ownerState == nullptr)
            return nullptr;

        auto* plugins = ownerState->getProperty(juce::Identifier("plugins")).getDynamicObject();

        if (plugins == nullptr)
            return nullptr;

        return plugins->getProperty(juce::Identifier(dynamics->itemID.toString())).getDynamicObject();
    };

    const auto stateAfterSet = SessionStateSerializer::serializeTracks(
        edit, session.getProjectController());
    auto* setSummary = sidechainSummary(stateAfterSet);
    const bool stateExposesSidechain =
        setSummary != nullptr
        && setSummary->getProperty(juce::Identifier("sidechainSourceId")).toString()
               == source->itemID.toString()
        && ! static_cast<bool>(setSummary->getProperty(juce::Identifier("sidechainPreFader")));

    check("2M-05 state exposes the sidechain source and fader tap", stateExposesSidechain);

    const int undoBeforeClear = undoManager.getUndoDescriptions().size();
    auto clearArgs = makePluginObject();
    setProp(clearArgs, "pluginId", dynamics->itemID.toString());
    const auto clearResult = service.execute("plugin.sidechain.clear", clearArgs);

    const bool clearApplied = clearResult.status.startsWith("applied");
    const bool cleared = PluginHostManager::getPluginSidechainSourceName(*dynamics).isEmpty()
                         && ! dynamics->getSidechainSourceID().isValid();
    const bool clearOneStep = undoManager.getUndoDescriptions().size() == undoBeforeClear + 1
                              && undoManager.getUndoDescription() == "Clear Sidechain";

    const auto stateAfterClear = SessionStateSerializer::serializeTracks(
        edit, session.getProjectController());
    auto* clearSummary = sidechainSummary(stateAfterClear);
    const bool stateDropsSidechain =
        clearSummary != nullptr
        && ! clearSummary->hasProperty(juce::Identifier("sidechainSourceId"));

    check("2M-05 state drops the sidechain source after clear", stateDropsSidechain);

    check("G05 plugin.sidechain.clear removes the key as one undo step (status '"
              + clearResult.status + "', label '" + undoManager.getUndoDescription()
              + "', steps " + juce::String(undoManager.getUndoDescriptions().size() - undoBeforeClear) + ")",
          clearApplied && cleared && clearOneStep);

    const int stepsNow = undoManager.getUndoDescriptions().size();
    const auto again = service.execute("plugin.sidechain.clear", clearArgs);
    auto faderArgs = makePluginObject();
    auto* fader = source->getVolumePlugin();
    setProp(faderArgs, "pluginId", fader != nullptr ? fader->itemID.toString() : juce::String());
    const auto withoutFader = service.execute("plugin.remove", faderArgs, {}, std::nullopt, false, true);
    check("Nothing to clear and a track's own fader leave the song and its history alone (" + again.errorCode + ", " + withoutFader.errorCode + ")",
          again.errorCode == "rejected.no_op" && withoutFader.errorCode == "rejected.unsafe" && source->getVolumePlugin() == fader
              && undoManager.getUndoDescriptions().size() == stepsNow);
}

// G-05: the strip shows a Norma key row only for a Channel Dynamics strip, and the row, the
// source label and the pre-fader tap follow the model.
void testSidechainStrip(const CheckFn& check, AudioSession& session)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController controller(session.getEngine(), *edit);
    const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusSidechainStrip_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    temp.createDirectory();
    PluginHostManager host(session.getEngine(),
                           temp.getChildFile("strip-cache.xml"),
                           temp.getChildFile("strip-settings.xml"));
    NormaLookAndFeel laf;

    auto* toneTrack = controller.addAudioTrack("G05 Strip Tone");
    auto* keyTrack = controller.addAudioTrack("G05 Strip Key");
    auto* plainTrack = controller.addAudioTrack("G05 Strip Plain");
    bool ok = toneTrack != nullptr && keyTrack != nullptr && plainTrack != nullptr
              && host.insertBuiltInOnTrack(*toneTrack, ChannelDynamicsPlugin::xmlTypeName) != nullptr;
    auto* plugin = ok ? toneTrack->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>() : nullptr;
    ok = ok && plugin != nullptr;

    if (! ok) {
        check("G05 the strip draws a key row for Channel Dynamics (setup failed)", false);
        return;
    }

    ChannelStripComponent strip(*edit, host, controller, laf, false);
    strip.setTrack(toneTrack);
    strip.setBounds(0, 0, 180, 780);
    strip.resized();

    const auto rowBounds = strip.getSidechainBoundsForTest();
    const bool rowHidden = ! strip.hasSidechainRowForTest() && rowBounds.isEmpty();
    const bool noneLabel = strip.getSidechainLabelForTest() == "Key: None";

    check("G05 the strip hides the key row until a source is assigned (row "
              + rowBounds.toString() + ", label '" + strip.getSidechainLabelForTest() + "')",
          rowHidden && noneLabel);

    ChannelStripComponent plain(*edit, host, controller, laf, false);
    plain.setTrack(plainTrack);
    plain.setBounds(0, 0, 180, 780);
    plain.resized();
    check("G05 a strip without a key input keeps the row hidden",
          ! plain.hasSidechainRowForTest() && plain.getSidechainBoundsForTest().isEmpty());

    const auto sources = PluginHostManager::getSidechainSources(*edit, *plugin);

    bool listsKey = false;

    for (const auto& entry : sources)
        listsKey = listsKey || entry.name == "G05 Strip Key";

    check("G05 the key source list holds every other track", listsKey && sources.size() >= 2);

    strip.selectSidechainSourceForTest(keyTrack->itemID.toString(), false);
    const bool postLabel = strip.getSidechainLabelForTest() == "Key: G05 Strip Key";
    const bool postWired = PluginHostManager::getPluginSidechainSourceName(*plugin) == "G05 Strip Key";
    const bool postRowShown = strip.hasSidechainRowForTest()
                              && ! strip.getSidechainBoundsForTest().isEmpty();
    check("G05 picking a source updates the strip label and the engine source",
          postLabel && postWired && postRowShown);

    strip.selectSidechainSourceForTest(keyTrack->itemID.toString(), true);
    int auxBusCount = 0;

    for (auto* track : te::getAudioTracks(*edit))
        if (track != nullptr && ProjectController::isAuxBusTrack(*track))
            ++auxBusCount;

    const bool preLabel = strip.getSidechainLabelForTest() == "Key: G05 Strip Key (pre)";
    const bool preWired = PluginHostManager::isPluginSidechainPreFader(*plugin);
    check("G05 the pre-fader tap adds a key bus and shows (pre) (buses " + juce::String(auxBusCount) + ")",
          preLabel && preWired && auxBusCount == 1);

    const auto image = strip.createComponentSnapshot(strip.getLocalBounds(), false, 1.0f);
    writeSnapshotIfRequested(image, "-sidechain");
    check("G05 the key row paints", image.isValid() && image.getWidth() == 180
                                        && image.getHeight() == 780);

    strip.clearSidechainSourceForTest();
    int busesAfterClear = 0;

    for (auto* track : te::getAudioTracks(*edit))
        if (track != nullptr && ProjectController::isAuxBusTrack(*track))
            ++busesAfterClear;

    check("G05 clearing the key removes the label and the pre-fader bus",
          strip.getSidechainLabelForTest() == "Key: None"
              && PluginHostManager::getPluginSidechainSourceName(*plugin).isEmpty()
              && busesAfterClear == 0);

    temp.deleteRecursively();
}

//==============================================================================
// G-06: a hosted plugin with a second stereo input bus, standing in for a VST3 that
// reports a sidechain input bus (CapabilityExporter::hasSidechain is numInputBuses > 1).
class SidechainHostTestPlugin final : public juce::AudioPluginInstance
{
public:
    SidechainHostTestPlugin()
        : juce::AudioPluginInstance(BusesProperties()
                                        .withInput("Input", juce::AudioChannelSet::stereo(), true)
                                        .withInput("Sidechain", juce::AudioChannelSet::stereo(), true)
                                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    {
    }

    void fillInPluginDescription(juce::PluginDescription& d) const override
    {
        d.name = "G06 Sidechain Test";
        d.pluginFormatName = "VST3";
        d.fileOrIdentifier = "G06SidechainTest.vst3";
        d.descriptiveName = "G06 sidechain test";
        d.numInputChannels = getTotalNumInputChannels();
        d.numOutputChannels = getTotalNumOutputChannels();
        d.isInstrument = false;
        d.uniqueId = 0x47303653;
    }

    const juce::String getName() const override { return "G06 Sidechain Test"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    using juce::AudioProcessor::processBlock;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        ++blocksSeen;
        numInputChannelsSeen = std::max(numInputChannelsSeen, buffer.getNumChannels());

        float keyPeak = 0.0f;

        if (buffer.getNumChannels() >= 4)
            keyPeak = std::max(buffer.getMagnitude(2, 0, buffer.getNumSamples()),
                               buffer.getMagnitude(3, 0, buffer.getNumSamples()));

        maxKeyPeak = std::max(maxKeyPeak, keyPeak);

        // A hard -20 dB duck while the key is hot, so a render shows whether the key arrived.
        const float gain = keyPeak > 0.5f ? 0.1f : 1.0f;

        for (int channel = 0; channel < juce::jmin(2, buffer.getNumChannels()); ++channel)
            buffer.applyGain(channel, 0, buffer.getNumSamples(), gain);
    }

    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    int numInputChannelsSeen = 0;
    int blocksSeen = 0;
    float maxKeyPeak = 0.0f;
};

// G-06: host a plugin whose second input bus is its key, wire the key from track A and check
// that the audio reaches the plugin's key channels and ducks the program on track B.
void testHostedSidechainBus(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto& engine = session.getEngine();
    auto& pluginManager = engine.getPluginManager();
    const auto previousFactory = pluginManager.createPluginInstance;

    SidechainHostTestPlugin descriptionSource;
    auto description = descriptionSource.getPluginDescription();
    SidechainHostTestPlugin* created = nullptr;

    pluginManager.createPluginInstance =
        [&created](const juce::PluginDescription& d, double, int, juce::String&)
        -> std::unique_ptr<juce::AudioPluginInstance> {
        if (d.name != "G06 Sidechain Test")
            return nullptr;

        auto instance = std::make_unique<SidechainHostTestPlugin>();
        created = instance.get();
        return instance;
    };
    pluginManager.knownPluginList.addType(description);

    const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusHostedSidechain_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    temp.createDirectory();
    PluginHostManager host(engine, temp.getChildFile("g06-cache.xml"),
                           temp.getChildFile("g06-settings.xml"));

    auto edit = te::Edit::createSingleTrackEdit(engine);
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(engine, *edit);
    auto* keyTrack = projects.addAudioTrack("G06 Key");
    auto* toneTrack = projects.addAudioTrack("G06 Tone");
    const auto kickFile = temp.getChildFile("g06-kick.wav");
    const auto toneFile = temp.getChildFile("g06-tone.wav");

    bool built = keyTrack != nullptr && toneTrack != nullptr
                 && writeSidechainTestAudio(kickFile, true)
                 && writeSidechainTestAudio(toneFile, false);

    te::Plugin::Ptr plugin;
    te::ExternalPlugin* external = nullptr;
    bool wired = false;
    bool reportsKeyBus = false;
    juce::String wireError;

    if (built) {
        const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        built = keyTrack->insertWaveClip("G06 Kick", kickFile, te::ClipPosition { clipRange, {} }, false) != nullptr
                && toneTrack->insertWaveClip("G06 Tone", toneFile, te::ClipPosition { clipRange, {} }, false) != nullptr;

        plugin = edit->getPluginCache().createNewPlugin(te::ExternalPlugin::create(engine, description));
        external = dynamic_cast<te::ExternalPlugin*>(plugin.get());
        built = built && external != nullptr;

        if (external != nullptr) {
            external->initialiseFully();
            reportsKeyBus = external->canSidechain() && external->getInputChannelNames().size() == 4;
            toneTrack->pluginList.insertPlugin(plugin, 0, nullptr);
            wired = PluginHostManager::setPluginSidechainSource(*edit, *plugin,
                                                               keyTrack->itemID.toString(), false,
                                                               &wireError);
        }

        keyTrack->setMute(true);
    }

    NormaLookAndFeel laf;
    ChannelStripComponent strip(*edit, host, projects, laf, false);
    bool stripRow = false;

    if (toneTrack != nullptr) {
        strip.setTrack(toneTrack);
        strip.setBounds(0, 0, 180, 780);
        strip.resized();
        stripRow = strip.hasSidechainRowForTest()
                   && ! strip.getSidechainBoundsForTest().isEmpty()
                   && strip.getSidechainLabelForTest().startsWith("Key:");
    }

    const te::TimeRange renderRange(te::TimePosition::fromSeconds(0.0),
                                    te::TimePosition::fromSeconds(kSidechainRenderSeconds));
    const auto renderFile = temp.getChildFile("g06-ducking.wav");
    const bool rendered = built && wired && external != nullptr
                          && analysis::renderRangeToWav(*edit, { keyTrack, toneTrack }, false,
                                                        renderRange, renderFile);

    juce::AudioBuffer<float> audio;
    double rate = kSidechainSampleRate;
    const bool read = rendered && readSidechainRender(renderFile, audio, rate);

    const double baselineDb = read ? sidechainRmsDb(audio, rate, kSidechainBaselineStart, kSidechainBaselineEnd) : -200.0;
    const double duckedDb = read ? sidechainRmsDb(audio, rate, kSidechainDuckStart, kSidechainDuckEnd) : -200.0;
    const double duckDb = baselineDb - duckedDb;

    check("G06 a hosted plugin with a second input bus reports its key channels (inputs "
              + juce::String(external != nullptr ? external->getInputChannelNames().size() : 0)
              + ", want 4)",
          reportsKeyBus);

    check("G06 the key reaches the hosted plugin's second input bus (channels seen "
              + juce::String(created != nullptr ? created->numInputChannelsSeen : 0) + ", key peak "
              + juce::String(created != nullptr ? created->maxKeyPeak : 0.0f, 3) + ")",
          wired && created != nullptr && created->numInputChannelsSeen == 4
              && created->maxKeyPeak > 0.1f);

    check("G06 a key on track A ducks the hosted plugin's program by at least 6 dB (measured "
              + juce::String(duckDb, 2) + " dB, wire '"
              + (wired ? juce::String("ok") : wireError) + "')",
          read && duckDb >= 6.0);

    check("G06 the strip shows a key row for a hosted plugin with a second input bus (row "
              + juce::String(stripRow ? "shown" : "hidden") + ")",
          stripRow);

    pluginManager.knownPluginList.removeType(description);
    pluginManager.createPluginInstance = previousFactory;
    temp.deleteRecursively();
}

// G-04: built-in plugin types are registered once per engine.
void testBuiltInRegistrationCount(const CheckFn& check, AudioSession& session)
{
    const int count = session.getBuiltInRegistrationCountAtStartupForTest();
    check("G04 registerBuiltInPluginTypes runs once per engine (measured " + juce::String(count)
              + ", want 1)",
          count == 1);
}

} // namespace

//==============================================================================
// G-02: multi-output instrument hosting. The test instrument and its render helpers sit
// in their own anonymous namespace so the older suites keep their own helpers.
namespace {

namespace te = tracktion;

// A built-in, in-process instrument with a main stereo bus and one extra stereo bus.
// Bus 1 plays 440 Hz at 0.2 and bus 2 plays 880 Hz at 0.6, so a peak reading tells the
// two buses apart without a spectrum.
class MultiOutTestInstrument final : public te::Plugin
{
public:
    static const char* xmlTypeName;

    explicit MultiOutTestInstrument(te::PluginCreationInfo info)
        : te::Plugin(info)
    {
    }

    ~MultiOutTestInstrument() override
    {
        notifyListenersOfDeletion();
    }

    juce::String getName() const override { return "Multi Out Test Instrument"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "MultiOutTest"; }
    juce::String getVendor() override { return "Kantus Tests"; }
    juce::String getSelectableDescription() override { return "Kantus multi-out test instrument"; }

    bool isSynth() override { return true; }
    bool takesMidiInput() override { return true; }
    bool takesAudioInput() override { return false; }
    bool producesAudioWhenNoAudioInput() override { return true; }
    int getNumOutputChannelsGivenInputs(int) override { return 2; }

    BusLayout getBusses() const override
    {
        BusLayout layout;
        layout.outputs.push_back(te::ChannelConfiguration::stereo());
        layout.outputs.push_back(te::ChannelConfiguration::stereo());
        return layout;
    }

    void getChannelNames(juce::StringArray* ins, juce::StringArray* outs) override
    {
        if (ins != nullptr)
            ins->clear();

        if (outs != nullptr) {
            outs->clear();
            outs->add("Main Left");
            outs->add("Main Right");
            outs->add("Bus 2 Left");
            outs->add("Bus 2 Right");
        }
    }

    void initialise(const te::PluginInitialisationInfo& info) override
    {
        sampleRate = info.sampleRate >= 8000.0 ? info.sampleRate : 48000.0;
        reset();
    }

    void deinitialise() override { reset(); }
    void reset() override { phaseMain = 0.0; phaseBus2 = 0.0; }

    void applyToBuffer(const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
            return;

        auto& buffer = *fc.destBuffer;

        // Outside a rack the engine caps the buffer to the main bus; the extra bus only
        // exists once the instrument is wrapped.
        if (buffer.getNumChannels() < 4)
            return;

        const int start = fc.bufferStartSample;
        const int numSamples = fc.bufferNumSamples;
        const double twoPi = juce::MathConstants<double>::twoPi;
        const double incMain = twoPi * 440.0 / sampleRate;
        const double incBus2 = twoPi * 880.0 / sampleRate;

        for (int i = 0; i < numSamples; ++i) {
            const auto main = static_cast<float>(0.2 * std::sin(phaseMain));
            const auto bus2 = static_cast<float>(0.6 * std::sin(phaseBus2));
            buffer.setSample(0, start + i, main);
            buffer.setSample(1, start + i, main);
            buffer.setSample(2, start + i, bus2);
            buffer.setSample(3, start + i, bus2);
            phaseMain += incMain;
            phaseBus2 += incBus2;

            if (phaseMain >= twoPi)
                phaseMain -= twoPi;
            if (phaseBus2 >= twoPi)
                phaseBus2 -= twoPi;
        }
    }

private:
    double sampleRate = 48000.0;
    double phaseMain = 0.0;
    double phaseBus2 = 0.0;
};

const char* MultiOutTestInstrument::xmlTypeName = "kantusMultiOutTest";

void pumpMessages()
{
    for (int i = 0; i < 3; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
}

std::optional<juce::File> renderEdit(te::Edit& edit, double seconds,
                                     const juce::File& directory, const juce::String& name)
{
    ExportController exporter(edit);
    ExportSettings settings;
    settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                   te::TimePosition::fromSeconds(seconds));

    const auto file = directory.getChildFile(name);
    file.deleteFile();
    const auto outcome = exporter.exportTo(file, settings);

    if (! outcome.success || ! file.existsAsFile())
        return std::nullopt;

    return file;
}

double peakOf(const std::optional<juce::File>& file)
{
    if (! file.has_value())
        return -1.0;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(*file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return -1.0;

    const int numChannels = juce::jmax(1, static_cast<int>(reader->numChannels));
    constexpr int blockSize = 4096;
    juce::AudioBuffer<float> buffer(numChannels, blockSize);
    double peak = 0.0;
    juce::int64 position = 0;

    while (position < reader->lengthInSamples) {
        const auto remaining = reader->lengthInSamples - position;
        const int count = static_cast<int>(std::min<juce::int64>(blockSize, remaining));
        reader->read(&buffer, 0, count, position, true, true);

        for (int channel = 0; channel < numChannels; ++channel)
            peak = juce::jmax(peak, static_cast<double>(buffer.getMagnitude(channel, 0, count)));

        position += count;
    }

    return peak;
}

juce::String peakText(double peak)
{
    return peak < 0.0 ? juce::String("no render") : juce::String(peak, 3);
}

int countRackInstances(const te::AudioTrack& track)
{
    int count = 0;

    for (auto* plugin : track.pluginList)
        if (dynamic_cast<te::RackInstance*>(plugin) != nullptr)
            ++count;

    return count;
}

int countReturnTracks(const te::Edit& edit, const juce::String& sourceId)
{
    int count = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track != nullptr && track->state.getProperty("kantusMultiOutSource").toString() == sourceId
            && track->state.hasProperty("kantusMultiOutBus")) {
            ++count;
        }
    }

    return count;
}

te::AudioTrack* findReturnTrack(const te::Edit& edit, const juce::String& sourceId)
{
    for (auto* track : te::getAudioTracks(edit)) {
        if (track != nullptr && track->state.getProperty("kantusMultiOutSource").toString() == sourceId
            && track->state.hasProperty("kantusMultiOutBus")) {
            return track;
        }
    }

    return nullptr;
}

// G-02: add and remove instrument outputs.
void testAddInstrumentOutputs(const CheckFn& check, const juce::File& directory)
{
    AudioSession hostSession(false);
    hostSession.getEngine().getPluginManager().createBuiltInType<MultiOutTestInstrument>();

    auto& edit = hostSession.getEdit();
    auto& projects = hostSession.getProjectController();
    auto* track = projects.addMidiTrack("G02 Instrument");
    check("G02 the test instrument track is built", track != nullptr);

    if (track == nullptr)
        return;

    auto plugin = hostSession.getPluginHostManager().insertBuiltInOnTrack(
        *track, MultiOutTestInstrument::xmlTypeName);
    check("G02 the two-bus test instrument is inserted", plugin != nullptr);

    if (plugin == nullptr)
        return;

    plugin->initialiseFully();
    const auto pluginId = plugin->itemID.toString();
    pumpMessages();

    // The session template already holds tracks, so the routing check counts against the
    // track count the add started from.
    const int trackCountBefore = te::getAudioTracks(edit).size();

    CommandService service(hostSession);
    auto addArgs = commands::makeObject();
    commands::setProp(addArgs, "pluginId", pluginId);
    const auto added = service.execute("plugin.outputs.add", addArgs);
    const bool addOk = added.status == "applied" || added.status == "applied_verified";
    check("G02 kantus.plugin.outputs.add wraps the instrument and adds a return (status "
              + added.status
              + (added.errorMessage.isNotEmpty() ? ": " + added.errorMessage : juce::String())
              + ")",
          addOk);

    if (! addOk)
        return;

    check("G02 the instrument is inside a rack and one return track exists (rack instances "
              + juce::String(countRackInstances(*track)) + ", returns "
              + juce::String(countReturnTracks(edit, pluginId)) + ")",
          countRackInstances(*track) == 1 && countReturnTracks(edit, pluginId) == 1);

    const auto undoLabel = edit.getUndoManager().getUndoDescription();
    check("G02 the whole add is one undo step labelled Add Instrument Output Tracks (label: "
              + undoLabel + ")",
          undoLabel == "Add Instrument Output Tracks");

    // Mute one side at a time: the main render must carry bus 1 only and the return
    // render bus 2 only. The session template's music tracks are muted so each render
    // holds only the rack bus under test.
    auto setTemplateMuted = [&edit] (bool mute) {
        for (auto* t : te::getAudioTracks(edit))
            if (t != nullptr && (t->getName() == "Vocals"
                                 || t->getName() == "Electric Piano"))
                t->setMute(mute);
    };

    auto* firstReturnTrack = findReturnTrack(edit, pluginId);
    check("G02 the add creates the return track", firstReturnTrack != nullptr);

    if (firstReturnTrack != nullptr) {
        setTemplateMuted(true);

        track->setMute(false);
        firstReturnTrack->setMute(true);
        pumpMessages();
        const auto mainRender = renderEdit(edit, 0.4, directory, "G02_MainOnly.wav");
        const double mainPeak = peakOf(mainRender);
        check("G02 bus 1 stays on the instrument track (peak " + peakText(mainPeak)
                  + ", want 0.05 to 0.35)",
              mainPeak > 0.05 && mainPeak < 0.35);

        track->setMute(true);
        firstReturnTrack->setMute(false);
        pumpMessages();
        const auto returnOnlyRender = renderEdit(edit, 0.4, directory, "G02_ReturnOnly.wav");
        const double returnOnlyPeak = peakOf(returnOnlyRender);
        check("G02 bus 2 audio appears only on the return track (peak "
                  + peakText(returnOnlyPeak) + ", want 0.35 to 0.95)",
              returnOnlyPeak > 0.35 && returnOnlyPeak < 0.95);

        track->setMute(false);
        firstReturnTrack->setMute(false);
        setTemplateMuted(false);
    }

    edit.getUndoManager().undo();
    pumpMessages();

    auto restored = te::findPluginForID(edit, te::EditItemID::fromString(pluginId));
    const bool rackGone = countRackInstances(*track) == 0;
    const int tracksAfterUndo = te::getAudioTracks(edit).size();
    check("G02 one undo restores the original routing (plugin back: "
              + juce::String(restored != nullptr ? "yes" : "no") + ", rack gone: " + juce::String(rackGone ? "yes" : "no")
              + ", tracks: " + juce::String(tracksAfterUndo) + ")",
          restored != nullptr && restored->getPluginType() == MultiOutTestInstrument::xmlTypeName
              && rackGone && tracksAfterUndo == trackCountBefore && countReturnTracks(edit, pluginId) == 0);

    edit.getUndoManager().redo();
    pumpMessages();

    auto* returnTrack = findReturnTrack(edit, pluginId);
    check("G02 redo brings the rack and the return track back",
          countRackInstances(*track) == 1 && returnTrack != nullptr);

    if (returnTrack == nullptr)
        return;

    // Mute one side at a time: the main render must carry bus 1 only and the return
    // render bus 2 only.
    juce::String routingText;
    bool mainMapsMainBus = false;
    bool returnMapsExtraBus = false;

    for (auto* candidate : te::getAudioTracks(edit))
        if (candidate != nullptr)
            for (auto* candidatePlugin : candidate->pluginList)
                if (auto* rackInstance = dynamic_cast<te::RackInstance*>(candidatePlugin)) {
                    routingText << candidate->getName() << " out "
                                << rackInstance->getNumOutputChannels() << " maps ";

                    for (int i = 0; i < rackInstance->getNumChannelMappings(); ++i)
                        routingText << rackInstance->getOutputMapping(i) << " ";

                    routingText << "; ";

                    const bool mapsMain = rackInstance->getOutputMapping(0) == 1
                                          && rackInstance->getOutputMapping(1) == 2;
                    const bool mapsExtra = rackInstance->getOutputMapping(0) == 3
                                           && rackInstance->getOutputMapping(1) == 4;

                    if (candidate == track && mapsMain)
                        mainMapsMainBus = true;

                    if (candidate == returnTrack && mapsExtra)
                        returnMapsExtraBus = true;
                }

    check("G02 the source instance returns the main bus and the return instance the extra bus ("
              + routingText + ")",
          mainMapsMainBus && returnMapsExtraBus);

    // Verify per-bus audio isolation after redo: main only carries 0.2 and return only 0.6.
    setTemplateMuted(true);

    track->setMute(false);
    returnTrack->setMute(true);
    pumpMessages();
    const auto redoMainRender = renderEdit(edit, 0.4, directory, "G02_RedoMainOnly.wav");
    const double redoMainPeak = peakOf(redoMainRender);
    check("G02 post-redo bus 1 stays on the instrument track (peak " + peakText(redoMainPeak)
              + ", want 0.05 to 0.35)",
          redoMainPeak > 0.05 && redoMainPeak < 0.35);

    track->setMute(true);
    returnTrack->setMute(false);
    pumpMessages();
    const auto redoReturnRender = renderEdit(edit, 0.4, directory, "G02_RedoReturnOnly.wav");
    const double redoReturnPeak = peakOf(redoReturnRender);
    check("G02 post-redo bus 2 appears only on the return track (peak " + peakText(redoReturnPeak)
              + ", want 0.35 to 0.95)",
          redoReturnPeak > 0.35 && redoReturnPeak < 0.95);

    track->setMute(false);
    returnTrack->setMute(false);
    setTemplateMuted(false);

    auto removeArgs = commands::makeObject();
    commands::setProp(removeArgs, "pluginId", pluginId);
    const auto removed = service.execute("plugin.outputs.remove", removeArgs);
    const bool removeOk = removed.status == "applied" || removed.status == "applied_verified";
    check("G02 kantus.plugin.outputs.remove unwraps the instrument (status " + removed.status + ")",
          removeOk);

    if (! removeOk)
        return;

    auto restoredAfterRemove = te::findPluginForID(edit, te::EditItemID::fromString(pluginId));
    check("G02 remove restores the plugin and deletes the return track",
          countRackInstances(*track) == 0 && te::getAudioTracks(edit).size() == trackCountBefore
              && restoredAfterRemove != nullptr
              && restoredAfterRemove->getPluginType() == MultiOutTestInstrument::xmlTypeName);

    edit.getUndoManager().undo();
    pumpMessages();
    check("G02 undo of remove brings the rack and the return track back",
          countRackInstances(*track) == 1 && countReturnTracks(edit, pluginId) == 1);
}

// 2H-C04: the plugin commands accept the ids plugin.list returns.
void testManagedPluginCommandsById(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    // The commands drive the session's host, so this test inspects the same instance.
    auto& host = session.getPluginHostManager();

    const auto broken = directory.getChildFile("C04 Broken.vst3");
    broken.replaceWithText("not a plugin");
    host.blacklistPluginFile(broken);

    struct HostCleanup {
        PluginHostManager& target;
        juce::File file;

        ~HostCleanup()
        {
            target.setManagedPluginHidden(file.getFullPathName(), false);
            target.setManagedPluginEnabled(file.getFullPathName(), nullptr);
        }
    } cleanup { host, broken };

    juce::String listedId;

    for (const auto& entry : host.getManagedPlugins(true))
        if (entry.fileOrIdentifier == broken.getFullPathName())
            listedId = entry.id;

    check("C04 a blacklisted plugin is listed with a resolvable id (id '" + listedId + "')",
          listedId.isNotEmpty() && listedId.startsWith("file:"));

    CommandService service(session);

    auto enableArgs = commands::makeObject();
    commands::setProp(enableArgs, "id", listedId);
    const auto enabled = service.execute("plugin.enable", enableArgs);
    const bool enableOk = enabled.status == "applied" || enabled.status == "applied_verified";
    check("C04 plugin.enable accepts the id plugin.list returned (status '" + enabled.status
              + "', error '" + enabled.errorMessage + "')",
          listedId.isNotEmpty() && enableOk);

    // Put the blacklist row back so plugin.hide has something to hide.
    host.blacklistPluginFile(broken);

    auto hideArgs = commands::makeObject();
    commands::setProp(hideArgs, "id", listedId);
    commands::setProp(hideArgs, "hidden", true);
    const auto hidden = service.execute("plugin.hide", hideArgs);

    bool stillListed = false;

    for (const auto& entry : host.getManagedPlugins(false))
        stillListed = stillListed || entry.fileOrIdentifier == broken.getFullPathName();

    check("C04 plugin.hide with the listed id hides that plugin (status '" + hidden.status
              + "', visible " + juce::String(stillListed ? "yes" : "no") + ")",
          listedId.isNotEmpty()
              && (hidden.status == "applied" || hidden.status == "applied_verified")
              && ! stillListed);

    auto rescanArgs = commands::makeObject();
    commands::setProp(rescanArgs, "id", "file:" + broken.getFullPathName());
    const auto rescanned = service.execute("plugin.rescan", rescanArgs);
    check("C04 plugin.rescan accepts a file: id (status '" + rescanned.status + "')",
          rescanned.status == "applied" || rescanned.status == "applied_verified"
              || rescanned.status == "rejected.plugin_rescan");

    // The rescan is asynchronous now; let it finish before the next test starts one.
    for (int i = 0; i < 400 && host.isRescanning(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(25);
}

// 2H-C03: a stem of the ducked track keeps its sidechain source alive.
void testStemExportKeepsSidechain(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);
    auto* keyTrack = projects.addAudioTrack("C03 Key");
    auto* toneTrack = projects.addAudioTrack("C03 Tone");
    const auto kickFile = directory.getChildFile("c03-kick.wav");
    const auto toneFile = directory.getChildFile("c03-tone.wav");

    bool built = keyTrack != nullptr && toneTrack != nullptr
                 && writeSidechainTestAudio(kickFile, true)
                 && writeSidechainTestAudio(toneFile, false);

    te::Plugin::Ptr plugin;
    ChannelDynamicsPlugin* dynamics = nullptr;
    bool wired = false;

    if (built) {
        const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        built = keyTrack->insertWaveClip("C03 Kick", kickFile, te::ClipPosition { clipRange, {} }, false) != nullptr
                && toneTrack->insertWaveClip("C03 Tone", toneFile, te::ClipPosition { clipRange, {} }, false) != nullptr;

        plugin = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
        dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

        if (dynamics != nullptr) {
            dynamics->setGateEnabled(false);
            dynamics->setCompEnabled(true);
            dynamics->setThresholdDb(-24.0f);
            dynamics->setRatio(20.0f);
            dynamics->setAttackMs(5.0f);
            dynamics->setReleaseMs(120.0f);
            dynamics->setMakeupDb(0.0f);
            dynamics->setLimiterEnabled(false);
            toneTrack->pluginList.insertPlugin(plugin, 0, nullptr);
            wired = PluginHostManager::setPluginSidechainSource(*edit, *plugin,
                                                               keyTrack->itemID.toString(), false,
                                                               nullptr);
        }

        // The key track is muted so the tone stem holds only the ducked tone.
        keyTrack->setMute(true);
    }

    const auto folder = directory.getChildFile("C03_stems");
    folder.createDirectory();

    ExportController exporter(*edit);
    ExportSettings settings;
    settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                   te::TimePosition::fromSeconds(kSidechainRenderSeconds));
    settings.format = ExportSettings::Format::wav;
    const auto outcome = exporter.exportStems(folder, settings);

    juce::File toneStem;

    for (const auto& file : outcome.files)
        if (file.getFileNameWithoutExtension().contains("C03 Tone"))
            toneStem = file;

    juce::AudioBuffer<float> audio;
    double rate = kSidechainSampleRate;
    const bool read = outcome.success && toneStem.existsAsFile()
                      && readSidechainRender(toneStem, audio, rate);
    const double baselineDb = read ? sidechainRmsDb(audio, rate, kSidechainBaselineStart, kSidechainBaselineEnd) : -200.0;
    const double duckedDb = read ? sidechainRmsDb(audio, rate, kSidechainDuckStart, kSidechainDuckEnd) : -200.0;
    const double duckDb = baselineDb - duckedDb;

    check("C03 a stem of the ducked track alone keeps its sidechain (measured "
              + juce::String(duckDb, 2) + " dB, files " + juce::String(outcome.files.size())
              + ", error '" + outcome.error + "')",
          built && wired && dynamics != nullptr && read && duckDb >= 6.0);
}

// 2H-C02: sidechain key buses are internal, cycles are rejected and the key follows edits.
void testSidechainHardening(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController projects(session.getEngine(), *edit);
    auto* keyTrack = projects.addAudioTrack("C02 Key");
    auto* toneTrack = projects.addAudioTrack("C02 Tone");
    const auto kickFile = directory.getChildFile("c02-kick.wav");
    const auto toneFile = directory.getChildFile("c02-tone.wav");

    bool built = keyTrack != nullptr && toneTrack != nullptr
                 && writeSidechainTestAudio(kickFile, true)
                 && writeSidechainTestAudio(toneFile, false);

    te::Plugin::Ptr plugin;
    ChannelDynamicsPlugin* dynamics = nullptr;
    bool wired = false;
    juce::String wireError;

    if (built) {
        const te::TimeRange clipRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        built = keyTrack->insertWaveClip("C02 Kick", kickFile, te::ClipPosition { clipRange, {} }, false) != nullptr
                && toneTrack->insertWaveClip("C02 Tone", toneFile, te::ClipPosition { clipRange, {} }, false) != nullptr;

        plugin = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
        dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

        if (dynamics != nullptr) {
            dynamics->setGateEnabled(false);
            dynamics->setCompEnabled(true);
            dynamics->setThresholdDb(-24.0f);
            dynamics->setRatio(20.0f);
            dynamics->setAttackMs(5.0f);
            dynamics->setReleaseMs(120.0f);
            dynamics->setMakeupDb(0.0f);
            dynamics->setLimiterEnabled(false);
            toneTrack->pluginList.insertPlugin(plugin, 0, nullptr);
            wired = PluginHostManager::setPluginSidechainSource(*edit, *plugin,
                                                               keyTrack->itemID.toString(), true,
                                                               &wireError);
        }
    }

    auto countKeyBuses = [&edit] {
        int count = 0;

        for (auto* track : te::getAudioTracks(*edit))
            if (track != nullptr
                && track->state.getProperty("kantusTrackKind").toString() == "sidechainKey")
                ++count;

        return count;
    };

    te::AudioTrack* keyBus = nullptr;

    for (auto* track : te::getAudioTracks(*edit))
        if (track != nullptr
            && track->state.getProperty("kantusTrackKind").toString() == "sidechainKey")
            keyBus = track;

    bool listedAsSource = false;

    if (plugin != nullptr && keyBus != nullptr)
        for (const auto& source : PluginHostManager::getSidechainSources(*edit, *plugin))
            listedAsSource = listedAsSource || source.trackId == keyBus->itemID.toString();

    check("C02 a pre-fader key bus is tagged sidechainKey and stays out of the key list (buses "
              + juce::String(countKeyBuses()) + ", listed "
              + juce::String(listedAsSource ? "yes" : "no") + ")",
          wired && countKeyBuses() == 1 && ! listedAsSource);

    // A muted key track feeding a soloed destination must still duck. This runs before the
    // undo/redo round trip so it measures the wiring the command created.
    if (built && keyTrack != nullptr && toneTrack != nullptr) {
        keyTrack->setMute(true);
        toneTrack->setSolo(true);

        const te::TimeRange renderRange(te::TimePosition::fromSeconds(0.0),
                                        te::TimePosition::fromSeconds(kSidechainRenderSeconds));
        const auto renderFile = directory.getChildFile("c02-mute-solo.wav");
        juce::Array<te::Track*> renderTracks;
        renderTracks.add(keyTrack);
        renderTracks.add(toneTrack);

        if (keyBus != nullptr && keyBus != keyTrack && keyBus != toneTrack)
            renderTracks.add(keyBus);

        const bool rendered = wired && dynamics != nullptr
                              && analysis::renderRangeToWav(*edit, renderTracks, false,
                                                            renderRange, renderFile);
        juce::AudioBuffer<float> audio;
        double rate = kSidechainSampleRate;
        const bool read = rendered && readSidechainRender(renderFile, audio, rate);
        const double baselineDb = read ? sidechainRmsDb(audio, rate, kSidechainBaselineStart, kSidechainBaselineEnd) : -200.0;
        const double duckedDb = read ? sidechainRmsDb(audio, rate, kSidechainDuckStart, kSidechainDuckEnd) : -200.0;
        const double duckDb = baselineDb - duckedDb;

        check("C02 a muted key track still ducks a soloed destination (measured "
                  + juce::String(duckDb, 2) + " dB, baseline " + juce::String(baselineDb, 2)
                  + ", ducked " + juce::String(duckedDb, 2) + ", wire '"
                  + (wired ? juce::String("ok") : wireError) + "')",
              read && duckDb >= 6.0);

        keyTrack->setMute(false);
        toneTrack->setSolo(false);
    }

    auto& um = edit->getUndoManager();
    const auto sourceBefore = plugin != nullptr ? PluginHostManager::getPluginSidechainSourceId(*plugin)
                                                : juce::String();
    const auto labelBefore = um.getUndoDescription();
    um.undo();
    const bool undone = countKeyBuses() == 0
                        && (plugin == nullptr || PluginHostManager::getPluginSidechainSourceId(*plugin).isEmpty());
    um.redo();
    const bool redone = countKeyBuses() == 1
                        && plugin != nullptr
                        && PluginHostManager::getPluginSidechainSourceId(*plugin) == sourceBefore;
    check("C02 a pre-fader key undoes and redoes as one step (label '" + labelBefore + "')",
          wired && undone && redone);

    // An indirect loop (key track keyed from the destination) is rejected.
    te::Plugin::Ptr second;
    bool cycleAccepted = false;
    juce::String cycleError;

    if (built && keyTrack != nullptr && toneTrack != nullptr) {
        second = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});

        if (second != nullptr) {
            keyTrack->pluginList.insertPlugin(second, 0, nullptr);
            cycleAccepted = PluginHostManager::setPluginSidechainSource(*edit, *second,
                                                                       toneTrack->itemID.toString(),
                                                                       false, &cycleError);
        }
    }

    check("C02 an indirect sidechain cycle is rejected ("
              + (cycleError.isNotEmpty() ? cycleError : juce::String("accepted")) + ")",
          built && second != nullptr && ! cycleAccepted && cycleError.isNotEmpty());

    // The deletion helpers prune a dangling key and release its key bus.
    if (plugin != nullptr && keyTrack != nullptr && built) {
        PluginHostManager::cleanupSidechainForDeletedTrack(*edit, keyTrack->itemID);
        const bool pruned = PluginHostManager::getPluginSidechainSourceId(*plugin).isEmpty()
                            && ! plugin->getSidechainSourceID().isValid();
        PluginHostManager::cleanupSidechainForDeletedPlugin(*edit, *plugin);
        const bool busGone = countKeyBuses() == 0;
        check("C02 deleting a key source or a plugin prunes the key and its bus (pruned "
                  + juce::String(pruned ? "yes" : "no") + ", buses " + juce::String(countKeyBuses()) + ")",
              pruned && busGone);
    }
}

// 2H-M02: production delete paths clear sidechain routing inside the same undo step.
void testM02DeletionHooks(const CheckFn& check, AudioSession& session)
{
    auto& edit = session.getEdit();
    auto& projects = session.getProjectController();
    auto& um = edit.getUndoManager();
    um.clearUndoHistory();

    auto countKeyBuses = [&edit] {
        int count = 0;
        for (auto* track : te::getAudioTracks(edit))
            if (track != nullptr && PluginHostManager::isSidechainKeyBus(*track))
                ++count;
        return count;
    };

    auto findTrackNamed = [&edit] (const juce::String& name) -> te::AudioTrack* {
        for (auto* track : te::getAudioTracks(edit))
            if (track != nullptr && track->getName() == name)
                return track;
        return nullptr;
    };

    auto* keyTrack = projects.addAudioTrack("M02 Key");
    auto* destTrack = projects.addAudioTrack("M02 Dest");
    auto plugin = edit.getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {});
    bool wired = false;
    juce::String wireError;
    const auto pluginId = plugin != nullptr ? plugin->itemID : te::EditItemID();

    if (keyTrack != nullptr && destTrack != nullptr && plugin != nullptr) {
        destTrack->pluginList.insertPlugin(plugin, 0, nullptr);
        wired = PluginHostManager::setPluginSidechainSource(edit, *plugin,
                                                            keyTrack->itemID.toString(), true,
                                                            &wireError);
    }

    te::AudioTrack* keyBus = nullptr;
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && PluginHostManager::isSidechainKeyBus(*track))
            keyBus = track;

    check("M02 the key bus exists and is an aux bus for routing (buses "
              + juce::String(countKeyBuses()) + ", wire '" + (wired ? "ok" : wireError) + "')",
          wired && countKeyBuses() == 1 && keyBus != nullptr
              && ProjectController::isAuxBusTrack(*keyBus));

    CommandService service(session);
    auto removeArgs = commands::makeObject();
    commands::setProp(removeArgs, "pluginId", pluginId.toString());
    const auto removed = service.execute("plugin.remove", removeArgs, {}, std::nullopt, false, true);
    const bool gone = removed.status == "applied_verified"
                      && te::findPluginForID(edit, pluginId) == nullptr
                      && countKeyBuses() == 0;
    check("M02 plugin.remove clears its key bus in the same step (status '"
              + removed.status + "')", gone);

    um.undo();
    auto restored = te::findPluginForID(edit, pluginId);
    const bool undoRemoveOk = restored != nullptr && countKeyBuses() == 1
                              && PluginHostManager::getPluginSidechainSourceId(*restored)
                                     == keyTrack->itemID.toString();
    check("M02 undo restores the plugin and its key bus (source '"
              + (restored != nullptr ? PluginHostManager::getPluginSidechainSourceId(*restored)
                                     : juce::String()) + "')",
          undoRemoveOk);

    if (undoRemoveOk) {
        const bool deleted = projects.deleteTrack(*keyTrack);
        auto current = te::findPluginForID(edit, pluginId);
        const bool pruned = deleted && current != nullptr
                            && PluginHostManager::getPluginSidechainSourceId(*current).isEmpty()
                            && countKeyBuses() == 0;
        check("M02 deleteTrack prunes the keyed plugin and its bus", pruned);

        um.undo();
        auto back = te::findPluginForID(edit, pluginId);
        auto* restoredKey = findTrackNamed("M02 Key");
        const bool undoDeleteOk = restoredKey != nullptr && back != nullptr
                                  && PluginHostManager::getPluginSidechainSourceId(*back)
                                         == restoredKey->itemID.toString()
                                  && countKeyBuses() == 1;
        check("M02 undo of deleteTrack restores the key and its bus", undoDeleteOk);
    }

    // Deleting while walking the live track list invalidates it, so collect first.
    std::vector<te::AudioTrack*> toRemove;
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->getName().startsWith("M02 "))
            toRemove.push_back(track);

    for (auto* track : toRemove)
        if (te::containsTrack(edit, *track))
            projects.deleteTrack(*track);

    um.clearUndoHistory();
}

// 2H-C10: the synth browser selects the Wurlitzer preset and resolves alias-mapped SFZ.
void testKantusSynthPatchSelection(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto plugin = session.getEdit().getPluginCache().createNewPlugin(StarterInstrumentPlugin::create());
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
    check("C10 the starter instrument is created", starter != nullptr);

    if (starter == nullptr)
        return;

    const auto root = directory.getChildFile("C10_content");
    root.createDirectory();

    const auto legacy = root.getChildFile("Pianos/SalamanderGrandPiano/Salamander Grand Piano V3.sfz");
    legacy.getParentDirectory().createDirectory();
    legacy.replaceWithText("// alias mapped content");

    struct ContentRootGuard {
        explicit ContentRootGuard(const juce::File& contentRoot)
        {
            PatchLibrary::setContentRootForTests(contentRoot);
        }

        ~ContentRootGuard()
        {
            PatchLibrary::setContentRootForTests({});
        }
    } guard(root);

    NormaLookAndFeel laf;
    KantusSynthEditorView view(*starter, laf);

    const int wurlitzerIndex = view.getNativeIndexForPatchIdForTest("ep.warm_wurlitzer_200a");
    const auto resolved = view.getBankFileForPatchIdForTest("ap.studio_grand");

    check("C10 the Wurlitzer patch selects native preset 5 (index " + juce::String(wurlitzerIndex) + ")",
          wurlitzerIndex == 5);
    check("C10 an alias-mapped SFZ resolves in the synth browser (path '"
              + resolved.getFullPathName() + "')",
          resolved.existsAsFile() && resolved == legacy);
}

// 2H-C07: native Norma panels for Tracktion Chorus, Phaser and Impulse Response.
int countSlidersIn(juce::Component& root)
{
    int count = 0;

    for (int i = 0; i < root.getNumChildComponents(); ++i) {
        auto* child = root.getChildComponent(i);

        if (child == nullptr)
            continue;

        if (dynamic_cast<juce::Slider*>(child) != nullptr)
            ++count;

        count += countSlidersIn(*child);
    }

    return count;
}

bool writePanelSnapshot(juce::Component* view, const juce::String& name)
{
    if (view == nullptr)
        return false;

    view->setSize(520, 340);
    const auto image = view->createComponentSnapshot(view->getLocalBounds(), false, 1.0f);

    if (! image.isValid())
        return false;

    const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("kantus-" + name + ".png");
    file.deleteFile();
    juce::FileOutputStream stream(file);

    if (! stream.openedOk())
        return false;

    juce::PNGImageFormat png;
    return png.writeImageToStream(image, stream);
}

bool writeImpulseForTest(const juce::File& file)
{
    file.deleteFile();
    auto stream = std::make_unique<juce::FileOutputStream>(file);

    if (! stream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> output(std::move(stream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(output,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(48000.0)
                                .withNumChannels(2)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    juce::AudioBuffer<float> buffer(2, 256);
    buffer.clear();
    buffer.setSample(0, 0, 0.5f);
    buffer.setSample(1, 0, 0.5f);
    buffer.applyGainRamp(0, 256, 0.5f, 0.0f);
    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

void testTracktionFxPanels(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto& edit = session.getEdit();
    NormaLookAndFeel laf;

    auto chorus = edit.getPluginCache().createNewPlugin(te::ChorusPlugin::xmlTypeName, {});
    auto chorusView = chorus != nullptr ? createBuiltInEditorComponent(*chorus, laf) : nullptr;
    const int chorusControls = chorusView != nullptr ? countSlidersIn(*chorusView) : 0;
    check("C07 the Tracktion Chorus panel has parameter controls (sliders "
              + juce::String(chorusControls) + ")",
          chorusView != nullptr && chorusControls >= 4);
    check("C07 the Tracktion Chorus panel renders a Norma snapshot",
          writePanelSnapshot(chorusView.get(), "c07-chorus"));

    auto phaser = edit.getPluginCache().createNewPlugin(te::PhaserPlugin::xmlTypeName, {});
    auto phaserView = phaser != nullptr ? createBuiltInEditorComponent(*phaser, laf) : nullptr;
    const int phaserControls = phaserView != nullptr ? countSlidersIn(*phaserView) : 0;
    check("C07 the Tracktion Phaser panel has parameter controls (sliders "
              + juce::String(phaserControls) + ")",
          phaserView != nullptr && phaserControls >= 3);
    check("C07 the Tracktion Phaser panel renders a Norma snapshot",
          writePanelSnapshot(phaserView.get(), "c07-phaser"));

    auto* track = session.getProjectController().addAudioTrack("C07 IR");
    auto ir = edit.getPluginCache().createNewPlugin(te::ImpulseResponsePlugin::xmlTypeName, {});
    check("C07 the impulse response plugin is created", ir != nullptr && track != nullptr);

    if (ir == nullptr || track == nullptr)
        return;

    track->pluginList.insertPlugin(ir, 0, nullptr);

    auto irView = createBuiltInEditorComponent(*ir, laf);
    const int irControls = irView != nullptr ? countSlidersIn(*irView) : 0;
    check("C07 the Tracktion Impulse Response panel has parameter controls (sliders "
              + juce::String(irControls) + ")",
          irView != nullptr && irControls >= 5);
    check("C07 the Tracktion Impulse Response panel renders a Norma snapshot",
          writePanelSnapshot(irView.get(), "c07-impulse"));

    const auto impulse = directory.getChildFile("c07-impulse.wav");
    const bool wrote = writeImpulseForTest(impulse);

    CommandService service(session);
    auto args = commands::makeObject();
    commands::setProp(args, "pluginId", ir->itemID.toString());
    commands::setProp(args, "filePath", impulse.getFullPathName());
    const auto loaded = service.execute("kantus.plugin.ir.load", args);
    const bool applied = loaded.status == "applied" || loaded.status == "applied_verified";
    const bool stored = ir->state.getProperty(te::IDs::irFileData).getBinaryData() != nullptr;
    check("C07 kantus.plugin.ir.load loads a WAV impulse into the plugin state (status '"
              + loaded.status + "', stored " + juce::String(stored ? "yes" : "no")
              + (loaded.errorMessage.isNotEmpty() ? ", error: " + loaded.errorMessage : juce::String()) + ")",
          wrote && applied && stored);

    edit.getUndoManager().undo();
    const bool undone = ir->state.getProperty(te::IDs::irFileData).getBinaryData() == nullptr;
    check("C07 undo of an impulse load removes the stored impulse", undone);
}

// 2H-C04 async rescan and the in-memory capability cache.
void testAsyncManagedPluginRescan(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    auto& host = session.getPluginHostManager();
    const auto file = directory.getChildFile("C04 Async.vst3");
    file.replaceWithText("not a plugin");

    struct Cleanup {
        PluginHostManager& target;
        juce::File file;

        ~Cleanup()
        {
            target.setManagedPluginHidden(file.getFullPathName(), false);
            target.setManagedPluginEnabled(file.getFullPathName(), nullptr);
        }
    } cleanup { host, file };

    // A previous test may still be waiting for its rescan; the manager runs one at a time.
    for (int i = 0; i < 400 && host.isRescanning(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(25);

    (void) host.getManagedPlugins(true);
    const int readsAfterFirst = host.getCapabilityCacheReadCountForTest();
    (void) host.getManagedPlugins(true);
    const int readsAfterSecond = host.getCapabilityCacheReadCountForTest();
    check("C04 the capability cache is read once per process (reads "
              + juce::String(readsAfterFirst) + " then " + juce::String(readsAfterSecond) + ")",
          readsAfterFirst >= 1 && readsAfterSecond == readsAfterFirst);

    const int completedBefore = host.getCompletedRescanCountForTest();

    CommandService service(session);
    auto args = commands::makeObject();
    commands::setProp(args, "id", "file:" + file.getFullPathName());
    const auto startMs = juce::Time::getMillisecondCounterHiRes();
    const auto result = service.execute("plugin.rescan", args);
    const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;
    const bool applied = result.status == "applied" || result.status == "applied_verified";
    const bool startedAsync = static_cast<bool>(result.readback.getProperty("async", false));
    const bool completedImmediately = host.getCompletedRescanCountForTest() != completedBefore;
    check("C04 plugin.rescan returns before the worker finishes (status '" + result.status
              + "', async " + juce::String(startedAsync ? "yes" : "no")
              + ", completed immediately " + juce::String(completedImmediately ? "yes" : "no")
              + ", " + juce::String(elapsedMs, 1) + " ms)",
          applied && startedAsync && ! completedImmediately && elapsedMs < 100.0);

    for (int i = 0; i < 400 && host.getCompletedRescanCountForTest() == completedBefore; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(25);

    const bool completedLater = host.getCompletedRescanCountForTest() == completedBefore + 1;
    const auto rescanResult = host.getLastRescanResultForTest();
    check("C04 the async rescan result is applied on the message thread (completed later "
              + juce::String(completedLater ? "yes" : "no") + ", result '" + rescanResult + "')",
          completedLater && rescanResult.isNotEmpty());
}

void testWaveS1PatchLibrary(const CheckFn& check, AudioSession& session, const juce::File& tempDir)
{
    struct ScopedPatchRoot {
        explicit ScopedPatchRoot(const juce::File& root)
        {
            root.createDirectory();
            PatchLibrary::setUserPatchesRootForTests(root);
        }
        ~ScopedPatchRoot() { PatchLibrary::setUserPatchesRootForTests({}); }
        ScopedPatchRoot(const ScopedPatchRoot&) = delete;
        ScopedPatchRoot& operator=(const ScopedPatchRoot&) = delete;
    };

    const auto patchRoot = tempDir.getChildFile("S1UserPatches");
    ScopedPatchRoot guard(patchRoot);

    auto& edit = session.getEdit();
    auto& ctrl = session.getProjectController();
    auto& host = session.getPluginHostManager();

    auto* src = ctrl.addMidiTrack("S1 Patch Source");
    te::Plugin::Ptr arp, starter, eq, filter;
    if (src != nullptr) {
        arp = host.insertBuiltInOnTrack(*src, KantusArpeggiatorPlugin::xmlTypeName);
        starter = host.insertBuiltInOnTrack(*src, StarterInstrumentPlugin::xmlTypeName);
        eq = host.insertBuiltInOnTrack(*src, ChannelEqPlugin::xmlTypeName);
        filter = host.insertBuiltInOnTrack(*src, StudioFilterPlugin::xmlTypeName);
    }

    if (auto* ceq = dynamic_cast<ChannelEqPlugin*>(eq.get())) {
        auto band = ceq->getBand(2);
        band.enabled = true;
        band.freqHz = 2400.0f;
        band.gainDb = 5.5f;
        band.q = 2.2f;
        ceq->setBand(2, band);
    }

    PatchLibrary library;
    juce::String saveErr;
    SavePatchOptions opts1;
    opts1.name = "S1 Eq Patch";
    opts1.category = "Synths";
    opts1.includeInstrument = true;
    const auto savedRes1 = src != nullptr
                               ? library.savePatchFromTrack(edit, *src, opts1, &saveErr)
                               : SavedPatch{};
    const bool savedPatch = savedRes1.patchId.isNotEmpty() && savedRes1.file.existsAsFile();
    library.reload();
    const auto* loadedDef = savedPatch ? library.findPatch(savedRes1.patchId) : nullptr;

    auto* dstA = ctrl.addMidiTrack("S1 Patch Dest A");
    auto* dstB = ctrl.addMidiTrack("S1 Patch Dest B");
    juce::String loadErr;
    const bool okA = dstA != nullptr && loadedDef != nullptr && library.loadPatchInto(edit, *dstA, *loadedDef, &loadErr);
    const bool okB = dstB != nullptr && loadedDef != nullptr && library.loadPatchInto(edit, *dstB, *loadedDef, &loadErr);

    auto* eqA = dstA != nullptr ? dstA->pluginList.findFirstPluginOfType<ChannelEqPlugin>() : nullptr;
    auto* eqB = dstB != nullptr ? dstB->pluginList.findFirstPluginOfType<ChannelEqPlugin>() : nullptr;
    const bool eqRoundTrip = eqA != nullptr
                             && std::abs(eqA->getBand(2).freqHz - 2400.0f) < 1.0f
                             && std::abs(eqA->getBand(2).gainDb - 5.5f) < 0.05f
                             && std::abs(eqA->getBand(2).q - 2.2f) < 0.05f;
    const bool uniqueIds = eqA != nullptr && eqB != nullptr && eqA->itemID != eqB->itemID;

    check("S1 PatchLibrary round-trips ChannelEq custom state and mints unique EditItemIDs across tracks",
          savedPatch && okA && okB && eqRoundTrip && uniqueIds);

    // Channel strip keeps target synth between midiFx and audioFx.
    SavePatchOptions optsStrip;
    optsStrip.name = "S1 Channel Strip";
    optsStrip.category = "Strips";
    optsStrip.includeInstrument = false;
    const auto savedResStrip = src != nullptr
                                   ? library.savePatchFromTrack(edit, *src, optsStrip, &saveErr)
                                   : SavedPatch{};
    const bool savedStrip = savedResStrip.patchId.isNotEmpty() && savedResStrip.file.existsAsFile();
    library.reload();
    const auto* stripDef = savedStrip ? library.findPatch(savedResStrip.patchId) : nullptr;

    auto* stripDst = ctrl.addMidiTrack("S1 Strip Dest");
    auto keptSynth = stripDst != nullptr
                         ? host.insertBuiltInOnTrack(*stripDst, StarterInstrumentPlugin::xmlTypeName)
                         : te::Plugin::Ptr{};
    if (auto* ks = dynamic_cast<StarterInstrumentPlugin*>(keptSynth.get()))
        ks->setPreset(4);
    const bool loadedStrip = stripDst != nullptr && stripDef != nullptr
                             && library.loadPatchInto(edit, *stripDst, *stripDef, &loadErr);

    std::vector<juce::String> order;
    if (stripDst != nullptr) {
        for (auto* p : stripDst->pluginList) {
            if (p == nullptr)
                continue;
            const auto t = p->getPluginType();
            if (t == KantusArpeggiatorPlugin::xmlTypeName
                || t == StarterInstrumentPlugin::xmlTypeName
                || t == ChannelEqPlugin::xmlTypeName
                || t == StudioFilterPlugin::xmlTypeName)
                order.push_back(t);
        }
    }
    auto* keptAfter = stripDst != nullptr ? stripDst->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() : nullptr;
    const bool stripOrderOk = loadedStrip && order.size() == 4
                              && order[0] == KantusArpeggiatorPlugin::xmlTypeName
                              && order[1] == StarterInstrumentPlugin::xmlTypeName
                              && order[2] == ChannelEqPlugin::xmlTypeName
                              && order[3] == StudioFilterPlugin::xmlTypeName
                              && keptAfter != nullptr && keptAfter->getPreset() == 4;
    check("S1 PatchLibrary channel strip inserts midiFx before kept synth and audioFx after",
          savedStrip && stripOrderOk);

    // Path traversal category sanitization.
    SavePatchOptions optsTrav;
    optsTrav.name = "Trav Patch";
    optsTrav.category = "../../OutsideCategory";
    optsTrav.includeInstrument = true;
    const auto savedResTrav = src != nullptr
                                  ? library.savePatchFromTrack(edit, *src, optsTrav, &saveErr)
                                  : SavedPatch{};
    const bool savedTrav = savedResTrav.patchId.isNotEmpty();
    const auto travFile = savedResTrav.file;
    check("S1 PatchLibrary sanitizes category traversal inside userPatchesRoot",
          savedTrav && travFile.existsAsFile() && travFile.isAChildOf(patchRoot));
}

// P1 X1-02 / X1-10: non-Kantus plugins emitting Inf or NaN are sanitized to 0.0f by PluginNode,
// while Kantus built-ins and VolumeAndPan/LevelMeter report shouldSanitiseOutput() == false.
class NonFiniteTestPlugin final : public te::Plugin
{
public:
    static const char* xmlTypeName;

    explicit NonFiniteTestPlugin(te::PluginCreationInfo info)
        : te::Plugin(info)
    {
    }

    ~NonFiniteTestPlugin() override { notifyListenersOfDeletion(); }

    juce::String getName() const override { return "NonFinite Test"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "NonFin"; }
    juce::String getVendor() override { return "Kantus Tests"; }
    juce::String getSelectableDescription() override { return "NonFinite test plugin"; }

    bool producesAudioWhenNoAudioInput() override { return true; }
    int getNumOutputChannelsGivenInputs(int n) override { return juce::jmax(2, n); }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }

    void initialise(const te::PluginInitialisationInfo&) override {}
    void deinitialise() override {}
    void reset() override {}

    void applyToBuffer(const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
            return;
        auto& buf = *fc.destBuffer;
        const int start = fc.bufferStartSample;
        const int n = fc.bufferNumSamples;
        if (buf.getNumChannels() > 0)
            for (int i = 0; i < n; ++i)
                buf.setSample(0, start + i, std::numeric_limits<float>::infinity());
        if (buf.getNumChannels() > 1)
            for (int i = 0; i < n; ++i)
                buf.setSample(1, start + i, std::numeric_limits<float>::quiet_NaN());
    }
};

const char* NonFiniteTestPlugin::xmlTypeName = "kantusNonFiniteTest";

void testPluginOutputSanitisation(const CheckFn& check)
{
    AudioSession s(false);
    auto& engine = s.getEngine();
    engine.getPluginManager().createBuiltInType<NonFiniteTestPlugin>();
    auto& edit = s.getEdit();

    auto eq = edit.getPluginCache().createNewPlugin(ChannelEqPlugin::xmlTypeName, {});
    auto synth = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
    auto lim = edit.getPluginCache().createNewPlugin(MasterLimiterPlugin::xmlTypeName, {});
    auto rev = edit.getPluginCache().createNewPlugin(StudioReverbPlugin::xmlTypeName, {});
    auto vol = edit.getPluginCache().createNewPlugin(te::VolumeAndPanPlugin::xmlTypeName, {});
    auto meter = edit.getPluginCache().createNewPlugin(te::LevelMeterPlugin::xmlTypeName, {});
    auto bad = edit.getPluginCache().createNewPlugin(NonFiniteTestPlugin::xmlTypeName, {});

    const bool flagsOk = eq != nullptr && ! eq->shouldSanitiseOutput()
                         && synth != nullptr && ! synth->shouldSanitiseOutput()
                         && lim != nullptr && ! lim->shouldSanitiseOutput()
                         && rev != nullptr && ! rev->shouldSanitiseOutput()
                         && vol != nullptr && ! vol->shouldSanitiseOutput()
                         && meter != nullptr && ! meter->shouldSanitiseOutput()
                         && bad != nullptr && bad->shouldSanitiseOutput();
    check("P1 X1-02/X1-10 shouldSanitiseOutput flags match contract", flagsOk);

    for (auto* t : te::getAudioTracks(edit))
        if (t != nullptr)
            t->setMute(true);

    auto* track = s.getProjectController().addAudioTrack("X1-10 NonFinite Track");
    if (track != nullptr && bad != nullptr)
        track->pluginList.insertPlugin(bad, 0, nullptr);

    pumpMessages();
    edit.dispatchPendingUpdatesSynchronously();

    bool allFiniteZero = true;
    if (s.startHostedAudio(48000.0, 128)) {
        edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
        edit.getTransport().play(false);
        juce::AudioBuffer<float> buf(2, 128);
        juce::MidiBuffer midi;
        for (int b = 0; b < 8; ++b) {
            buf.clear();
            midi.clear();
            s.processHostedBlock(buf, midi);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
                for (int i = 0; i < buf.getNumSamples(); ++i) {
                    const float v = buf.getSample(ch, i);
                    if (! std::isfinite(v) || v != 0.0f)
                        allFiniteZero = false;
                }
            }
        }
        s.stopHostedAudio();
    } else {
        allFiniteZero = false;
    }

    check("P1 X1-10 PluginNode sanitises +Inf and NaN outputs from unknown plugins to 0.0f", allFiniteZero);
}

// P1 X1-01: Hosted-device bit-for-bit null tests for EditPlaybackContext::enableNodeMemorySharing
// across 6 graph topologies and both single-thread and multi-core graph modes.
void testNodeMemorySharingHostedNull(const CheckFn& check)
{
    struct SharingGuard {
        SharingGuard() { te::EditPlaybackContext::enableNodeMemorySharing(true); }
        ~SharingGuard() { te::EditPlaybackContext::enableNodeMemorySharing(true); }
    } guard;

    auto addSustainedNote = [](te::Edit& edit, te::AudioTrack& track, int noteNumber) {
        auto clip = track.insertMIDIClip(
            "X1-01 Notes",
            te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(2.0)),
            nullptr);
        if (clip != nullptr) {
            clip->getSequence().addNote(noteNumber,
                                        te::BeatPosition::fromBeats(0.0),
                                        te::BeatDuration::fromBeats(4.0),
                                        100, 0, nullptr);
        }
        juce::ignoreUnused(edit);
    };

    const int allCpus = juce::jmax(1, juce::SystemStats::getNumCpus());
    const std::vector<int> threadCounts = (allCpus > 1) ? std::vector<int>{ 1, allCpus } : std::vector<int>{ 1 };

    auto runCase = [&](const juce::String& label, const std::function<void(AudioSession&)>& setup, bool useTransport, bool injectMidi) {
        for (int tc : threadCounts) {
            std::vector<float> outOff;
            std::vector<float> outOn;
            constexpr int kBlocks = 32;
            constexpr int kBlockSize = 128;

            for (int pass = 0; pass < 2; ++pass) {
                const bool sharing = (pass == 1);
                te::EditPlaybackContext::enableNodeMemorySharing(sharing);

                AudioSession session(false);
                session.getEngine().getPluginManager().createBuiltInType<MultiOutTestInstrument>();
                for (auto* t : te::getAudioTracks(session.getEdit()))
                    if (t != nullptr)
                        t->setMute(true);

                setup(session);
                pumpMessages();
                session.getEdit().dispatchPendingUpdatesSynchronously();
                const int savedThreads = session.getAudioThreadCountSetting();
                session.setAudioThreadCount(tc);

                auto& target = (pass == 0) ? outOff : outOn;
                target.resize(static_cast<std::size_t>(kBlocks * kBlockSize * 2), 0.0f);

                if (session.startHostedAudio(48000.0, kBlockSize)) {
                    if (useTransport) {
                        session.getEdit().getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
                        session.getEdit().getTransport().play(false);
                    }
                    if (injectMidi) {
                        for (auto* t : te::getAudioTracks(session.getEdit())) {
                            if (t != nullptr && ! t->isMuted(false)
                                && t->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr) {
                                t->injectLiveMidiMessage(
                                    juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), {});
                            }
                        }
                    }

                    juce::AudioBuffer<float> buf(2, kBlockSize);
                    juce::MidiBuffer midi;
                    for (int b = 0; b < kBlocks; ++b) {
                        buf.clear();
                        midi.clear();
                        session.processHostedBlock(buf, midi);
                        for (int i = 0; i < kBlockSize; ++i) {
                            const std::size_t idx = static_cast<std::size_t>((b * kBlockSize + i) * 2);
                            target[idx] = buf.getSample(0, i);
                            target[idx + 1] = buf.getSample(1, i);
                        }
                    }
                    session.stopHostedAudio();
                }
                session.setAudioThreadCount(savedThreads);
            }

            double sumSq = 0.0;
            float maxDiff = 0.0f;
            for (std::size_t i = 0; i < outOff.size(); ++i) {
                sumSq += static_cast<double>(outOff[i]) * static_cast<double>(outOff[i]);
                maxDiff = std::max(maxDiff, std::abs(outOff[i] - outOn[i]));
            }
            const double rms = std::sqrt(sumSq / static_cast<double>(std::max<std::size_t>(1, outOff.size())));
            const bool ok = rms > 1.0e-4 && maxDiff == 0.0f;
            check("P1 X1-01 hosted null [" + label + ", threads=" + juce::String(tc)
                      + "] (rms=" + juce::String(rms, 5) + ", maxDiff=" + juce::String(maxDiff, 6) + ")",
                  ok);
        }
    };

    // 1. Multi-out rack
    runCase("1:multi-out-rack", [&](AudioSession& s) {
        auto* track = s.getProjectController().addMidiTrack("T1 MultiOut");
        if (track == nullptr)
            return;
        auto plugin = s.getPluginHostManager().insertBuiltInOnTrack(*track, MultiOutTestInstrument::xmlTypeName);
        if (plugin != nullptr) {
            plugin->initialiseFully();
            juce::String err;
            MultiOutRouting::addInstrumentOutputs(s.getEdit(), *plugin, &err);
        }
    }, true, false);

    // 2. Dry/wet rack blend
    runCase("2:dry-wet-rack", [&](AudioSession& s) {
        auto* track = s.getProjectController().addMidiTrack("T2 DryWet");
        if (track == nullptr)
            return;
        addSustainedNote(s.getEdit(), *track, 60);
        auto synth = s.getPluginHostManager().insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName);
        if (auto* st = dynamic_cast<StarterInstrumentPlugin*>(synth.get()))
            st->setPreset(8); // bright poly saw
        auto eq = s.getEdit().getPluginCache().createNewPlugin(ChannelEqPlugin::xmlTypeName, {});
        if (auto* eqP = dynamic_cast<ChannelEqPlugin*>(eq.get())) {
            auto band = eqP->getBand(2);
            band.enabled = true;
            band.gainDb = 9.0f;
            band.freqHz = 1500.0f;
            eqP->setBand(2, band);
        }
        track->pluginList.insertPlugin(eq, 1, nullptr);
        te::Plugin::Array toWrap;
        toWrap.add(eq);
        if (auto rack = te::RackType::createTypeToWrapPlugins(toWrap, s.getEdit())) {
            auto instPtr = track->pluginList.insertPlugin(te::RackInstance::create(*rack), 1);
            if (auto* inst = dynamic_cast<te::RackInstance*>(instPtr.get())) {
                inst->dryValue = 0.5f;
                inst->wetValue = 0.5f;
                if (inst->dryGain != nullptr)
                    inst->dryGain->setParameter(0.5f, juce::dontSendNotification);
                if (inst->wetGain != nullptr)
                    inst->wetGain->setParameter(0.5f, juce::dontSendNotification);
            }
        }
    }, true, false);

    // 3. Pre-fader + post-fader aux sends on the same track
    runCase("3:pre-post-aux-sends", [&](AudioSession& s) {
        auto& ctrl = s.getProjectController();
        auto& host = s.getPluginHostManager();
        auto* track = ctrl.addMidiTrack("T3 Src");
        auto* bus0 = ctrl.addAuxBusTrack("T3 PreBus", 0);
        auto* bus1 = ctrl.addAuxBusTrack("T3 PostBus", 1);
        if (track == nullptr || bus0 == nullptr || bus1 == nullptr)
            return;
        addSustainedNote(s.getEdit(), *track, 64);
        host.insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName);
        host.insertBuiltInOnTrack(*bus0, ChannelEqPlugin::xmlTypeName);
        host.insertBuiltInOnTrack(*bus1, StudioDrivePlugin::xmlTypeName);

        auto prePtr = s.getEdit().getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
        auto postPtr = s.getEdit().getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
        if (auto* pre = dynamic_cast<te::AuxSendPlugin*>(prePtr.get())) {
            pre->busNumber = 0;
            pre->setGainDb(-3.0f);
        }
        if (auto* post = dynamic_cast<te::AuxSendPlugin*>(postPtr.get())) {
            post->busNumber = 1;
            post->setGainDb(-3.0f);
        }
        const int volIdx = track->getVolumePlugin() != nullptr
                               ? track->pluginList.indexOf(track->getVolumePlugin())
                               : track->pluginList.size();
        track->pluginList.insertPlugin(prePtr, std::max(0, volIdx), nullptr);
        track->pluginList.insertPlugin(postPtr, track->pluginList.size(), nullptr);
    }, true, false);

    // 4. Sidechain compression keyed from a muted source track
    runCase("4:muted-sidechain", [&](AudioSession& s) {
        auto& ctrl = s.getProjectController();
        auto& host = s.getPluginHostManager();
        auto* keyTrack = ctrl.addMidiTrack("T4 Key");
        auto* destTrack = ctrl.addMidiTrack("T4 Dest");
        if (keyTrack == nullptr || destTrack == nullptr)
            return;
        addSustainedNote(s.getEdit(), *keyTrack, 48);
        addSustainedNote(s.getEdit(), *destTrack, 60);
        host.insertBuiltInOnTrack(*keyTrack, StarterInstrumentPlugin::xmlTypeName);
        host.insertBuiltInOnTrack(*destTrack, StarterInstrumentPlugin::xmlTypeName);
        auto dynPtr = host.insertBuiltInOnTrack(*destTrack, ChannelDynamicsPlugin::xmlTypeName);
        if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(dynPtr.get())) {
            dyn->setGateEnabled(false);
            dyn->setCompEnabled(true);
            dyn->setThresholdDb(-30.0f);
            dyn->setRatio(8.0f);
            dyn->setAttackMs(1.0f);
            dyn->setReleaseMs(80.0f);
            juce::String err;
            PluginHostManager::setPluginSidechainSource(s.getEdit(), *dyn, keyTrack->itemID.toString(), true, &err);
        }
        keyTrack->setMute(true);
    }, true, false);

    // 5. Synth on a track with no clips, with LevelMeterPlugin and pre-fader send before it, driven by live MIDI
    runCase("5:live-midi-no-clips", [&](AudioSession& s) {
        auto& ctrl = s.getProjectController();
        auto* track = ctrl.addMidiTrack("T5 LiveSynth");
        auto* bus0 = ctrl.addAuxBusTrack("T5 Aux", 0);
        if (track == nullptr || bus0 == nullptr)
            return;
        auto meterPtr = s.getEdit().getPluginCache().createNewPlugin(te::LevelMeterPlugin::xmlTypeName, {});
        auto sendPtr = s.getEdit().getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
        if (auto* send = dynamic_cast<te::AuxSendPlugin*>(sendPtr.get())) {
            send->busNumber = 0;
            send->setGainDb(-6.0f);
        }
        auto synthPtr = s.getEdit().getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        track->pluginList.insertPlugin(meterPtr, 0, nullptr);
        track->pluginList.insertPlugin(sendPtr, 1, nullptr);
        track->pluginList.insertPlugin(synthPtr, 2, nullptr);
    }, false, true);

    // 6. Wide-bus (4+ channel) pass-through inside a rack feeding a stereo track
    runCase("6:wide-bus-rack", [&](AudioSession& s) {
        auto* track = s.getProjectController().addMidiTrack("T6 WideBus");
        if (track == nullptr)
            return;
        auto inst = s.getPluginHostManager().insertBuiltInOnTrack(*track, MultiOutTestInstrument::xmlTypeName);
        if (inst == nullptr)
            return;
        inst->initialiseFully();
        te::Plugin::Array toWrap;
        toWrap.add(inst);
        if (auto rack = te::RackType::createTypeToWrapPlugins(toWrap, s.getEdit())) {
            while (rack->getOutputNames().size() < 5)
                rack->addOutput(-1, "Wide " + juce::String(rack->getOutputNames().size()));
            // Mix main bus (pins 1,2 -> rack outs 1,2) + extra bus (pins 3,4 -> rack outs 1,2)
            rack->addConnection(inst->itemID, 1, {}, 1);
            rack->addConnection(inst->itemID, 2, {}, 2);
            rack->addConnection(inst->itemID, 3, {}, 1);
            rack->addConnection(inst->itemID, 4, {}, 2);

            auto riPtr = track->pluginList.insertPlugin(te::RackInstance::create(*rack), 0);
            if (auto* ri = dynamic_cast<te::RackInstance*>(riPtr.get())) {
                ri->setNumOutputChannels(2);
                ri->setOutputMapping(0, 1);
                ri->setOutputMapping(1, 2);
            }
        }
    }, true, false);
}

} // namespace

void runHostingSelfTests(AudioSession& session, const CheckFn& check)
{
    if (! check)
        return;

    const auto directory = makeHostingTestDirectory("Hosting");
    testAddInstrumentOutputs(check, directory);
    testSidechainHardening(check, session, directory);
    testM02DeletionHooks(check, session);
    testStemExportKeepsSidechain(check, session, directory);
    testManagedPluginCommandsById(check, session, directory);
    testAsyncManagedPluginRescan(check, session, directory);
    testKantusSynthPatchSelection(check, session, directory);
    testTracktionFxPanels(check, session, directory);
    testPluginManagerList(check, session, directory);
    testPluginManagerWindow(check, session, directory);
    testChannelDynamicsSidechainDucking(check, session, directory);
    testPreFaderSidechainTap(check, session, directory);
    testChannelDynamicsKeyInput(check, session);
    testSidechainCommands(check, session);
    testSidechainStrip(check, session);
    testHostedSidechainBus(check, session, directory);
    testBuiltInRegistrationCount(check, session);
    testWaveS1PatchLibrary(check, session, directory);
    testPluginOutputSanitisation(check);
    testNodeMemorySharingHostedNull(check);
    directory.deleteRecursively();
}

} // namespace kantus::tests
