#include "tests/Pass1DefectSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AppPaths.h"
#include "engine/BuiltInEffects.h"
#include "engine/ExportController.h"
#include "engine/FreezeController.h"
#include "engine/MarkerController.h"
#include "engine/PluginHostManager.h"
#include "engine/PluginScanWorker.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/UserSettingsStore.h"
#include "ui/BounceDialog.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

class HeadlessTestEngineBehaviour final : public te::EngineBehaviour {
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

class EditFixture {
public:
    explicit EditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine)),
          controller(engine, *edit)
    {
        edit->ensureNumberOfAudioTracks(2);
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

bool writeTestWav(const juce::File& file, double durationSec = 1.0)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 220.0 * static_cast<double>(i) / kSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || !output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(kSampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

bool near(double a, double b, double tol = 1.0e-3) noexcept
{
    return std::abs(a - b) <= tol;
}

} // namespace

void runPass1DefectSelfTests(AudioSession& session,
                             const std::function<void(const juce::String&, bool)>& check)
{
    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusPass1DefectSelfTest_"
                                           + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 1. Count-in 6-bar menu item must not fall through to "off"
    {
        const juce::String sixBars = MainComponent::countInModeTextForMenuId(100 + RecordController::kMaxBars);
        const juce::String oneBar = MainComponent::countInModeTextForMenuId(101);
        const juce::String offItem = MainComponent::countInModeTextForMenuId(1);
        check("Pass1_CountInMenuAcceptsSixBars",
              sixBars == "6 bars" && oneBar == "1 bar" && offItem == "off");
    }

    // 2. kantus.marker.resize must be in the core catalog and bound
    {
        const auto ids = commands::coreCommandIds();
        const bool inCatalog = std::find(ids.begin(), ids.end(), "kantus.marker.resize") != ids.end();

        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        const auto& registry = view.getCommandRegistry();
        const bool bound = registry.find("kantus.marker.resize") != nullptr
                           && !registry.isPlaceholder("kantus.marker.resize");

        check("Pass1_MarkerResizeInCoreCatalogAndBound", inCatalog && bound);
    }

    // 3. kantus.track.rename must be bound and invocable (plus inline rename works on selected track)
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1280, 800);
        view.resized();

        const auto& registry = view.getCommandRegistry();
        view.clearDialogRequests();
        const bool bound = !registry.isPlaceholder("kantus.track.rename")
                           && registry.isEnabled("kantus.track.rename");
        const bool invoked = bound && registry.invoke("kantus.track.rename")
                             && view.hasDialogRequest("kantus.track.rename");

        auto* arrange = view.getArrangeViewForTest();
        const bool inlineStarted = arrange != nullptr
                                   && arrange->beginInlineRenameSelectedTrack()
                                   && arrange->isInlineRenameActive();

        check("Pass1_TrackRenameCommandBound", bound && invoked && inlineStarted);
    }

    // 4. BounceDialog::getSettings must carry Whole song vs Cycle explicitly
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto* track = te::getAudioTracks(edit)[0];
        if (track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
            track->insertMIDIClip("Song Span", te::TimeRange(start, end), nullptr);
        }

        const auto loopStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
        const auto loopEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
        edit.getTransport().setLoopRange({ loopStart, loopEnd });
        edit.getTransport().looping = true;

        NormaLookAndFeel laf;
        BounceDialog dialog(laf, true, {});
        ExportController exporter(edit);

        dialog.setRangeSelection(false);
        const auto wholeSettings = dialog.getSettings();
        const auto wholeRange = exporter.resolveRange(wholeSettings);

        dialog.setRangeSelection(true);
        const auto cycleSettings = dialog.getSettings();
        const auto cycleRange = exporter.resolveRange(cycleSettings);

        check("Pass1_BounceDialogRespectsWholeSongAndCycleRange",
              wholeSettings.rangeMode == ExportSettings::RangeMode::wholeSong
                  && near(wholeRange.getStart().inSeconds(), 0.0, 1.0e-2)
                  && wholeRange.getLength().inSeconds() >= 7.5
                  && cycleSettings.rangeMode == ExportSettings::RangeMode::cycle
                  && near(cycleRange.getStart().inSeconds(), loopStart.inSeconds(), 1.0e-2)
                  && near(cycleRange.getEnd().inSeconds(), loopEnd.inSeconds(), 1.0e-2));
    }

    // 5. .opus files must be rejected by file drag-and-drop (while .wav and .mid stay accepted)
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1280, 800);
        view.resized();

        const auto dummyOpus = tempDir.getChildFile("clip.opus");
        dummyOpus.replaceWithText("OggS");

        auto* arrange = view.getArrangeViewForTest();
        const int dropped = arrange != nullptr
                                ? arrange->handleFileDrop({ dummyOpus.getFullPathName() }, { 400, 140 })
                                : -1;

        check("Pass1_OpusRejectedByFileDrop",
              !view.isInterestedInFileDrag({ "clip.opus" })
                  && view.isInterestedInFileDrag({ "clip.wav" })
                  && view.isInterestedInFileDrag({ "clip.mid" })
                  && dropped == 0);
    }

    // 6. Native Modulation & Studio Drive must be in the curated effect picker
    {
        EditFixture fixture(session.getEngine());
        auto* track = te::getAudioTracks(fixture.get())[0];
        const auto* modInfo = findBuiltInEffect("kantusModulation");
        const auto* driveInfo = findBuiltInEffect("kantusStudioDrive");

        te::Plugin::Ptr modPlugin;
        te::Plugin::Ptr drivePlugin;
        if (track != nullptr) {
            modPlugin = session.getPluginHostManager().insertBuiltInOnTrack(*track, "kantusModulation");
            drivePlugin = session.getPluginHostManager().insertBuiltInOnTrack(*track, "kantusStudioDrive");
        }

        check("Pass1_CuratedEffectsModulationAndDrive",
              modInfo != nullptr && driveInfo != nullptr
                  && modPlugin != nullptr && drivePlugin != nullptr);
    }

    // 7. Right-clicking inside the Sections lane must classify as sectionsLane, never emptyTimeline
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        MarkerController::setGlobalTracksVisible(edit, true);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent arrange(edit, fixture.getController(), laf);
        arrange.setSize(1024, 680);
        arrange.resized();

        const auto sectionsLane = arrange.getArrangementLaneBounds();
        const auto target = arrange.classifyRightClickTarget(sectionsLane.getCentre());

        check("Pass1_SectionsLaneRightClickIsolated",
              !sectionsLane.isEmpty()
                  && target == ArrangeTimelineComponent::RightClickTarget::sectionsLane);
    }

    // 8. Plain folder stack volume slider must drive its VCAPlugin
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        auto tracks = te::getAudioTracks(edit);
        juce::Array<te::Track*> members;
        for (auto* tr : tracks)
            members.add(tr);

        auto* folder = controller.createTrackStack(members, false, "Plain Folder");
        NormaLookAndFeel laf;
        ArrangeTimelineComponent arrange(edit, controller, laf);
        arrange.setSize(1024, 680);
        arrange.resized();

        bool vcaOk = false;
        if (folder != nullptr && folder->getVCAPlugin() != nullptr) {
            const bool setOk = arrange.setTrackVolumeSliderPos(*folder, 0.35f);
            const float readArrange = arrange.getTrackVolumeSliderPos(*folder);
            const float readVca = folder->getVCAPlugin()->getSliderPos();
            vcaOk = setOk && near(readArrange, 0.35f, 1.0e-2) && near(readVca, 0.35f, 1.0e-2);
        }

        check("Pass1_PlainFolderStackVolumeTargetsVca", vcaOk);
    }

    // 9. SessionSafety persisted settings, frozen stale state in serializer, and orphan freeze cleanup
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        auto* track = te::getAudioTracks(edit)[0];

        const auto settingsFile = tempDir.getChildFile("session_safety_settings.xml");
        bool settingsRoundTrip = false;
        {
            SessionSafety writer(controller, edit);
            writer.setAutosaveIntervalSeconds(123.0);
            writer.setUndoHistoryDepth(42);
            const bool saved = writer.saveSettingsToStore(settingsFile);

            SessionSafety reader(controller, edit);
            const bool loaded = reader.loadSettingsFromStore(settingsFile);
            settingsRoundTrip = saved && loaded
                                && near(reader.getAutosaveIntervalSeconds(), 123.0, 1.0e-2)
                                && reader.getUndoHistoryDepth() == 42;
        }

        bool staleSerialized = false;
        juce::File createdFreezeFile;
        if (track != nullptr) {
            const auto wav = tempDir.getChildFile("freeze_src.wav");
            if (writeTestWav(wav, 1.0) && controller.importAudioFile(*track, wav, 0.0) != nullptr) {
                FreezeController freezer(edit);
                juce::String error;
                if (freezer.freezeTrack(*track, true, false, &error)) {
                    createdFreezeFile = FreezeController::getState(*track).file;
                    session.getPluginHostManager().insertBuiltInOnTrack(*track, te::CompressorPlugin::xmlTypeName);
                    const bool staleInEngine = freezer.isStale(*track);

                    const auto serialized = SessionStateSerializer::serializeTracks(edit, controller);
                    const auto byId = serialized.getProperty("byId", juce::var());
                    const auto trackJson = byId.getProperty(track->itemID.toString(), juce::var());
                    const auto frozenVar = trackJson.getProperty("frozen", juce::var());
                    const auto staleVar = trackJson.getProperty("freezeStale", juce::var());
                    staleSerialized = staleInEngine
                                      && frozenVar.isBool() && static_cast<bool>(frozenVar)
                                      && staleVar.isBool() && static_cast<bool>(staleVar);
                }
            }
        }

        if (createdFreezeFile.existsAsFile())
            createdFreezeFile.deleteFile();

        const auto isolatedFreezeDir = tempDir.getChildFile("FreezeCache");
        isolatedFreezeDir.createDirectory();
        const auto orphanWav = isolatedFreezeDir.getChildFile("orphan_12345.wav");
        orphanWav.replaceWithText("RIFF");
        FreezeController::cleanOrphanedFiles(edit, isolatedFreezeDir);
        const bool orphanRemoved = !orphanWav.existsAsFile();

        check("Pass1_SessionSafetyAndFreezeWiring",
              settingsRoundTrip && staleSerialized && orphanRemoved);
    }

    // 10. Blacklisted VST3 cached before crash must be filtered out and rejected on insert
    {
        auto engine = std::make_unique<te::Engine>(
            AppPaths::createPropertyStorage("KantusBlacklistTest"),
            std::make_unique<te::UIBehaviour>(),
            std::make_unique<HeadlessTestEngineBehaviour>());

        const auto cacheFile = tempDir.getChildFile("vst3-cache.xml");
        const auto settingsFile = tempDir.getChildFile("settings.xml");
        const auto pluginFile = tempDir.getChildFile("CrashSynth.vst3");
        pluginFile.replaceWithText("vst3");

        juce::PluginDescription fakeDesc;
        fakeDesc.name = "Crashy Effect";
        fakeDesc.descriptiveName = "Crashy Effect";
        fakeDesc.pluginFormatName = "VST3";
        fakeDesc.category = "Fx";
        fakeDesc.manufacturerName = "Test";
        fakeDesc.fileOrIdentifier = pluginFile.getFullPathName();
        fakeDesc.uniqueId = 123456;
        fakeDesc.isInstrument = false;

        juce::KnownPluginList seedList;
        seedList.addType(fakeDesc);
        if (auto xml = seedList.createXml())
            xml->writeTo(cacheFile);

        PluginScanWorker::Blacklist bl;
        bl.add(pluginFile);
        UserSettingsStore::updateChild(settingsFile, "vst3ScanBlacklist",
                                       [&bl](juce::XmlElement& child) {
                                           child.setAttribute("json", juce::JSON::toString(bl.toVar(), true));
                                       });

        PluginHostManager host(*engine, cacheFile, settingsFile);
        const bool listedAfterLoad = !host.getAvailableEffects().isEmpty();
        const bool recognizedBlacklisted = host.isFileBlacklisted(pluginFile);

        auto edit = te::Edit::createSingleTrackEdit(*engine);
        auto* track = te::getAudioTracks(*edit)[0];
        const auto inserted = track != nullptr ? host.insertVst3OnTrack(*track, fakeDesc) : te::Plugin::Ptr {};

        check("Pass1_BlacklistedCachedVst3StaysUninsertable",
              !listedAfterLoad && recognizedBlacklisted && inserted == nullptr);
    }

    // 11. ExportController must stream render progress (< 0.6) and cancel cooperatively
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        auto* track = te::getAudioTracks(edit)[0];
        const auto srcWav = tempDir.getChildFile("export_src.wav");
        if (track != nullptr && writeTestWav(srcWav, 4.0))
            controller.importAudioFile(*track, srcWav, 0.0);

        ExportController exporter(edit);
        ExportSettings settings;
        settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                       te::TimePosition::fromSeconds(4.0));
        settings.format = ExportSettings::Format::wav;
        settings.bitDepth = 24;

        std::vector<float> progressSteps;
        const auto outWav = tempDir.getChildFile("progress_out.wav");
        const auto outcome = exporter.exportTo(
            outWav,
            settings,
            [&progressSteps](float p) { progressSteps.push_back(p); });

        bool sawIntermediateRenderProgress = false;
        for (float p : progressSteps) {
            if (p > 0.0f && p < 0.6f) {
                sawIntermediateRenderProgress = true;
                break;
            }
        }

        const auto cancelledWav = tempDir.getChildFile("cancelled_out.wav");
        int pollCount = 0;
        const auto cancelled = exporter.exportTo(
            cancelledWav,
            settings,
            {},
            [&pollCount]() {
                ++pollCount;
                return pollCount >= 1;
            });

        check("Pass1_ExportProgressAndCooperativeCancel",
              outcome.success && sawIntermediateRenderProgress
                  && !cancelled.success
                  && cancelled.error.containsIgnoreCase("cancel")
                  && !cancelledWav.existsAsFile());
    }

    // 12. Record settings must live in one unified "kantusRecordSettings" node with legacy migration
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();

        controller.setOverlapAudioMode(ProjectController::OverlapRecordingMode::replace);
        controller.setOverlapMidiMode(ProjectController::OverlapRecordingMode::merge);
        RecordController::setCountInMode(edit, RecordController::CountInMode::barCount(2));
        RecordController::setReplaceEnabled(edit, true);

        const auto unified = edit.state.getChildWithName("kantusRecordSettings");
        const auto legacy = edit.state.getChildWithName("KANTUS_RECORD_SETTINGS");
        const bool singleUnified = unified.isValid() && !legacy.isValid()
                                   && unified.hasProperty("overlapAudio")
                                   && unified.hasProperty("overlapMidi")
                                   && unified.hasProperty("countInKind")
                                   && unified.hasProperty("replaceEnabled");

        EditFixture legacyFixture(session.getEngine());
        auto& legacyEdit = legacyFixture.get();
        auto& legacyController = legacyFixture.getController();
        juce::ValueTree oldNode("KANTUS_RECORD_SETTINGS");
        oldNode.setProperty("overlapAudio", "replace", nullptr);
        oldNode.setProperty("overlapMidi", "merge", nullptr);
        legacyEdit.state.addChild(oldNode, -1, nullptr);

        const bool readOldAudio = legacyController.getOverlapAudioMode()
                                  == ProjectController::OverlapRecordingMode::replace;
        const bool readOldMidi = legacyController.getOverlapMidiMode()
                                 == ProjectController::OverlapRecordingMode::merge;
        legacyController.setOverlapAudioMode(ProjectController::OverlapRecordingMode::newTrack);
        const bool migratedClean = !legacyEdit.state.getChildWithName("KANTUS_RECORD_SETTINGS").isValid()
                                   && legacyController.getOverlapAudioMode()
                                          == ProjectController::OverlapRecordingMode::newTrack
                                   && legacyController.getOverlapMidiMode()
                                          == ProjectController::OverlapRecordingMode::merge;

        check("Pass1_RecordSettingsUnifiedNode",
              singleUnified && readOldAudio && readOldMidi && migratedClean);
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
