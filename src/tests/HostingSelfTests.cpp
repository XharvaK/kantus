#include "tests/HostingSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "engine/AudioAnalysis.h"
#include "engine/CommandService.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "tests/RtAllocationProbe.h"
#include "ui/PluginManagerWindow.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_graphics/juce_graphics.h>

#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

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

            plugin->setSidechainSourceID(keyTrack->itemID);
            plugin->guessSidechainRouting();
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

    const double baselineDb = read ? sidechainRmsDb(audio, rate, 0.05, 0.15) : -200.0;
    const double duckedDb = read ? sidechainRmsDb(audio, rate, 0.26, 0.34) : -200.0;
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

// G-04: built-in plugin types are registered once per engine.
void testBuiltInRegistrationCount(const CheckFn& check, AudioSession& session)
{
    const int count = session.getBuiltInRegistrationCountAtStartupForTest();
    check("G04 registerBuiltInPluginTypes runs once per engine (measured " + juce::String(count)
              + ", want 1)",
          count == 1);
}

} // namespace

void runHostingSelfTests(AudioSession& session, const CheckFn& check)
{
    if (! check)
        return;

    const auto directory = makeHostingTestDirectory("Hosting");
    testPluginManagerList(check, session, directory);
    testPluginManagerWindow(check, session, directory);
    testChannelDynamicsSidechainDucking(check, session, directory);
    testBuiltInRegistrationCount(check, session);
    directory.deleteRecursively();
}

} // namespace kantus::tests
