#include "tests/NightExportSelfTests.h"

#include "dsp/KitPadFilterPlugin.h"
#include "dsp/KitPadSourcePlugin.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/CommentStore.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ExportController.h"
#include "engine/FreezeController.h"
#include "engine/LibraryManifest.h"
#include "engine/Mp3Encoder.h"
#include "engine/ProjectController.h"
#include "engine/ScreensetStore.h"
#include "engine/SessionSafety.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <cstring>
#include <memory>

namespace kantus::tests {
namespace {

namespace te = tracktion;

juce::File makeTempRoot(const juce::String& tag)
{
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusNightExport_" + tag + "_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    root.createDirectory();
    return root;
}

bool writeToneWav(const juce::File& file)
{
    constexpr double sampleRate = 48000.0;
    constexpr int numSamples = 24000;
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / sampleRate));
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
                             .withSampleRate(sampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

te::AudioTrack* addToneTrack(te::Engine& engine, te::Edit& edit, const juce::File& toneWav,
                             const juce::String& name)
{
    ProjectController controller(engine, edit);
    auto* track = controller.addAudioTrack(name);

    if (track != nullptr)
        controller.importAudioFile(*track, toneWav, 0.0);

    return track;
}

te::MidiClip* addNoteClip(te::AudioTrack& track, double lengthBeats)
{
    auto& edit = track.edit;
    auto clipPtr = track.insertMIDIClip(
        "Notes",
        { edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
          edit.tempoSequence.toTime(te::BeatPosition::fromBeats(lengthBeats)) },
        nullptr);
    auto* clip = clipPtr.get();

    if (clip != nullptr)
        clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                    te::BeatDuration::fromBeats(lengthBeats * 0.5), 100, 0, nullptr);

    return clip;
}

double wavSampleRate(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    return reader != nullptr ? reader->sampleRate : 0.0;
}

float peakOf(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return 0.0f;

    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true);
    return buffer.getMagnitude(0, buffer.getNumSamples());
}

bool noTempSibling(const juce::File& file)
{
    return ! file.getSiblingFile(file.getFileName() + ".tmp").exists();
}

ExportSettings shortWavSettings()
{
    ExportSettings settings;
    settings.format = ExportSettings::Format::wav;
    settings.bitDepth = 16;
    settings.sampleRate = 0.0;
    settings.useNumericRange = true;
    settings.rangeStartBeat = 0.0;
    settings.rangeEndBeat = 1.0;
    return settings;
}

} // namespace

void runNightExportSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session);
    AudioSession localSession(false);
    auto& engine = localSession.getEngine();
    const auto root = makeTempRoot("F1b");
    const auto toneWav = root.getChildFile("tone.wav");
    const bool toneOk = writeToneWav(toneWav);

    // A3-05: MIDI export does not take a render status, so playback keeps running.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        ProjectController controller(engine, *edit);
        auto* track = controller.addAudioTrack("Night Midi Playing");
        const bool clipOk = track != nullptr && addNoteClip(*track, 4.0) != nullptr;
        ExportController exporter(*edit);
        auto& transport = edit->getTransport();
        transport.stop(false, false);
        transport.play(false);
        const bool playingBefore = transport.isPlaying();
        const auto midiFile = root.getChildFile("playing.mid");
        juce::String error;
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(2.0));
        const bool exported = clipOk && exporter.exportMidi(midiFile, range, {}, &error);
        const bool stillPlaying = transport.isPlaying();
        const bool fileOk = midiFile.existsAsFile() && midiFile.getSize() > 0;
        transport.stop(false, false);
        transport.freePlaybackContext();
        check("A3-05 MIDI export while playing does not stop playback",
              clipOk && playingBefore && exported && stillPlaying && fileOk);
    }

    // A3-05: audio and stem exports refuse while recording and leave the take going.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        ProjectController controller(engine, *edit);
        auto* track = controller.addAudioTrack("Night Recording Export");
        const bool clipOk = track != nullptr && addNoteClip(*track, 4.0) != nullptr;
        ExportController exporter(*edit);
        auto& transport = edit->getTransport();
        transport.stop(false, false);
        transport.record(false, true);
        const bool recordingBefore = transport.isRecording();
        const ExportSettings settings = shortWavSettings();
        const auto outcome = exporter.exportTo(root.getChildFile("recorded.wav"), settings);
        const bool refused = ! outcome.success
                             && outcome.error == "Stop recording before you export.";
        const bool stillRecording = transport.isRecording();
        const auto stems = exporter.exportStems(root.getChildFile("RecordedStems"), settings);
        const bool stemsRefused = ! stems.success
                                  && stems.error == "Stop recording before you export."
                                  && transport.isRecording();
        transport.stop(false, false);
        transport.freePlaybackContext();
        check("A3-05 export while recording is refused and the take continues",
              clipOk && recordingBefore && refused && stillRecording && stemsRefused);
    }

    // A3-07: a stem export with sampleRate 0 uses the project rate, not a 48 kHz fallback.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        auto* track = toneOk ? addToneTrack(engine, *edit, toneWav, "Night Stem Rate") : nullptr;
        ExportController exporter(*edit);
        const ExportSettings settings = shortWavSettings();
        const auto stemsFolder = root.getChildFile("RateStems");
        const auto stems = exporter.exportStems(stemsFolder, settings);
        const auto mixFile = root.getChildFile("RateMix.wav");
        const auto mix = exporter.exportTo(mixFile, settings);
        const double deviceRate = edit->engine.getDeviceManager().getSampleRate();
        const double stemRate = stems.success && ! stems.files.empty()
                                    ? wavSampleRate(stems.files.front()) : 0.0;
        const double mixRate = mix.success ? wavSampleRate(mixFile) : 0.0;
        check("A3-07 stem export with sampleRate 0 writes at the 44.1 kHz project rate"
                  + juce::String(" (device ") + juce::String(deviceRate, 1)
                  + ", stem " + juce::String(stemRate, 1)
                  + ", mix " + juce::String(mixRate, 1) + ")",
              toneOk && track != nullptr && deviceRate > 7000.0
                  && stems.success && ! stems.files.empty()
                  && std::abs(stemRate - deviceRate) < 1.0
                  && std::abs(mixRate - deviceRate) < 1.0);
    }

    // OV-1 to OV-4: a track over 0 dB keeps its peaks in every file made from it.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        ProjectController controller(engine, *edit);
        auto* loud = controller.addAudioTrack("Loud");
        auto* quiet = controller.addAudioTrack("Quiet");
        auto* loudClip = loud != nullptr ? dynamic_cast<te::AudioClipBase*>(controller.importAudioFile(*loud, toneWav, 0.0))
                                         : nullptr;
        const bool ready = loudClip != nullptr && quiet != nullptr
                           && controller.importAudioFile(*quiet, toneWav, 0.0) != nullptr;
        if (loudClip != nullptr)
            loudClip->setGainDB(20.0f); // 0.2 becomes 2.0, which is 6 dB over

        const auto near = [](double a, double b) { return std::abs(a - b) < 0.03; };
        ExportController exporter(*edit);
        auto settings = shortWavSettings();
        settings.bitDepth = 24;
        settings.includeMaster = false;

        const auto stems = exporter.exportStems(root.getChildFile("LoudStems"), settings);
        const bool two = ready && stems.success && stems.files.size() == 2;
        const float loudPeak = two ? peakOf(stems.files[0]) : 0.0f;
        const float quietPeak = two ? peakOf(stems.files[1]) : 0.0f;
        check("OV-1 stems that would be cut off are all turned down by the same amount ("
                  + juce::String(loudPeak, 3) + ", " + juce::String(quietPeak, 4) + ", "
                  + juce::String(stems.turnedDownDb, 2) + " dB)",
              two && near(loudPeak, 0.9886) && std::abs(quietPeak - 0.09886f) < 0.003f && std::abs(stems.turnedDownDb - 6.12) < 0.1);

        settings.bitDepth = 32;
        const auto whole = exporter.exportStems(root.getChildFile("FloatStems"), settings);
        check("OV-2 32-bit float stems keep their level and their peaks",
              whole.success && whole.files.size() == 2 && near(peakOf(whole.files[0]), 2.0) && whole.turnedDownDb == 0.0);

        settings.bitDepth = 24;
        const auto mixFile = root.getChildFile("LoudMix.wav");
        const auto mix = exporter.exportTo(mixFile, settings);
        const auto quietOnly = [&] {
            auto s = settings;
            s.onlyTracks = { quiet != nullptr ? quiet->itemID : te::EditItemID() };
            return s;
        }();
        const auto quietFile = root.getChildFile("QuietMix.wav");
        const auto quietMix = exporter.exportTo(quietFile, quietOnly);
        check("OV-3 a mix that would be cut off is turned down, and a quiet one is left alone",
              mix.success && near(peakOf(mixFile), 0.9886) && mix.turnedDownDb > 6.0
                  && quietMix.success && near(peakOf(quietFile), 0.2) && quietMix.turnedDownDb == 0.0);

        FreezeController freeze(*edit);
        const bool frozen = ready && freeze.freezeTrack(*loud, true, false);
        const auto frozenFile = frozen ? FreezeController::getState(*loud).file : juce::File();
        const float frozenPeak = frozen ? peakOf(frozenFile) : 0.0f;
        if (frozen)
            freeze.unfreezeTrack(*loud);
        frozenFile.deleteFile();
        check("OV-4 a frozen track keeps its peaks over 0 dB (" + juce::String(frozenPeak, 2) + ")", near(frozenPeak, 2.0));
    }

    // A3-08: a failing MIDI export leaves an existing .mid untouched.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        ProjectController controller(engine, *edit);
        auto* track = controller.addAudioTrack("Night Midi Existing");
        const bool clipOk = track != nullptr && addNoteClip(*track, 4.0) != nullptr;
        ExportController exporter(*edit);
        const auto target = root.getChildFile("existing.mid");
        target.replaceWithText("ORIGINAL");
        // A non-empty directory where the sibling temp file must go makes the write fail.
        const auto blocker = target.getSiblingFile(target.getFileName() + ".tmp");
        blocker.createDirectory();
        blocker.getChildFile("keep").replaceWithText("blocker");
        juce::String error;
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(2.0));
        const bool exported = clipOk && exporter.exportMidi(target, range, {}, &error);
        const bool untouched = target.existsAsFile() && target.loadFileAsString() == "ORIGINAL";
        check("A3-08 a failing MIDI export leaves an existing .mid untouched",
              clipOk && ! exported && error.isNotEmpty() && untouched);

        // A successful export replaces the target and leaves no temp sibling behind.
        blocker.deleteRecursively();
        const bool replaced = exporter.exportMidi(target, range, {}, &error);
        juce::MemoryBlock bytes;
        const bool readOk = target.loadFileAsData(bytes);
        const bool midiOk = readOk && bytes.getSize() > 4
                            && std::memcmp(bytes.getData(), "MThd", 4) == 0;
        check("A3-08 a successful MIDI export replaces the target and leaves no temp file",
              clipOk && replaced && midiOk && noTempSibling(target));
    }

    // A3-09: CommentStore publishes with an atomic replace and leaves no temp file.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        const auto commentsFile = root.getChildFile("comments/comments.jsonl");
        CommentStore store(*edit, commentsFile);
        const auto firstId = store.add("First note", "Owner", {});
        const bool firstOk = firstId.isNotEmpty() && commentsFile.existsAsFile()
                             && noTempSibling(commentsFile);
        CommentStore firstReload(*edit, commentsFile);
        const auto secondId = store.add("Second note", "Owner", {});
        CommentStore secondReload(*edit, commentsFile);
        const bool secondOk = secondId.isNotEmpty() && noTempSibling(commentsFile)
                              && firstReload.find(firstId) != nullptr
                              && secondReload.find(secondId) != nullptr;
        check("A3-09 CommentStore::save replaces atomically and leaves no temp file",
              firstOk && secondOk);
    }

    // A3-09: LibraryManifest publishes with an atomic replace and leaves no temp file.
    {
        const auto manifestFile = root.getChildFile("manifest/library.json");
        LibraryManifest manifest;
        LibraryItem first;
        first.id = "night.one";
        first.name = "Night One";
        manifest.addItem(first);
        const bool firstSaved = manifest.saveToFile(manifestFile);
        LibraryManifest firstLoaded;
        const bool firstOk = firstSaved && noTempSibling(manifestFile)
                             && firstLoaded.loadFromFile(manifestFile)
                             && firstLoaded.findById("night.one") != nullptr;

        LibraryItem second;
        second.id = "night.two";
        second.name = "Night Two";
        manifest.addItem(second);
        const bool secondSaved = manifest.saveToFile(manifestFile);
        LibraryManifest secondLoaded;
        const bool secondOk = secondSaved && noTempSibling(manifestFile)
                              && secondLoaded.loadFromFile(manifestFile)
                              && secondLoaded.findById("night.two") != nullptr;
        check("A3-09 LibraryManifest::saveToFile replaces atomically and leaves no temp file",
              firstOk && secondOk);
    }

    // A3-09: the MP3 encoder publishes with an atomic replace and leaves no temp file.
    {
        juce::AudioBuffer<float> buffer(2, 4000);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float sample = 0.1f * static_cast<float>(std::sin(
                juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / 44100.0));
            buffer.setSample(0, i, sample);
            buffer.setSample(1, i, sample);
        }

        const auto mp3File = root.getChildFile("tone.mp3");
        audio::Mp3Encoder::Options options;
        juce::String error;
        const bool first = audio::Mp3Encoder::encodeBuffer(buffer, 44100.0, mp3File, options, &error);
        const bool firstOk = first && mp3File.existsAsFile() && mp3File.getSize() > 0
                             && noTempSibling(mp3File);
        const bool second = audio::Mp3Encoder::encodeBuffer(buffer, 44100.0, mp3File, options, &error);
        const bool secondOk = second && mp3File.existsAsFile() && mp3File.getSize() > 0
                              && noTempSibling(mp3File);
        check("A3-09 the MP3 encoder replaces atomically and leaves no temp file",
              firstOk && secondOk);
    }

    // A3-09: ExportController's audio writer publishes atomically and leaves no temp file.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        auto* track = toneOk ? addToneTrack(engine, *edit, toneWav, "Night Atomic Export") : nullptr;
        ExportController exporter(*edit);
        const ExportSettings settings = shortWavSettings();
        const auto outFile = root.getChildFile("atomic.wav");
        const auto first = exporter.exportTo(outFile, settings);
        const bool firstOk = first.success && outFile.existsAsFile() && outFile.getSize() > 44
                             && noTempSibling(outFile);
        const auto second = exporter.exportTo(outFile, settings);
        const bool secondOk = second.success && outFile.existsAsFile() && outFile.getSize() > 44
                              && noTempSibling(outFile) && wavSampleRate(outFile) > 7000.0;
        check("A3-09 ExportController audio export replaces atomically and leaves no temp file",
              toneOk && track != nullptr && firstOk && secondOk);
    }

    // A3-10: adding a comment whose file cannot be saved fails and rolls back.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        const auto blocker = root.getChildFile("unwritable");
        blocker.replaceWithText("not a directory");
        CommentStore store(*edit, blocker.getChildFile("comments.jsonl"));
        const auto id = store.add("Lost note", "Owner", {});
        check("A3-10 adding a comment on an unwritable path fails and rolls back",
              id.isEmpty() && store.getAll().empty());

        // The agent's comment.add reports the failure instead of an empty id.
        const auto previousOverride = CommentStore::getOverridePathForTests();
        CommentStore::setOverridePathForTests(blocker.getChildFile("comments.jsonl"));
        CommandService service(localSession);
        auto args = std::make_unique<juce::DynamicObject>();
        args->setProperty("body", "Lost agent note");
        const auto result = service.execute("comment.add", juce::var(args.release()));
        CommentStore::setOverridePathForTests(previousOverride);
        check("A3-10 comment.add on an unwritable path is rejected, not applied with an empty id",
              result.status.startsWith("rejected") && result.errorMessage.isNotEmpty());
    }

    // A3-13: automation mode changes are undoable and make the project dirty.
    {
        auto& edit = localSession.getEdit();
        auto& safety = localSession.getSessionSafety();
        auto* track = localSession.getProjectController().addAudioTrack("Night Automation Mode");
        safety.markClean();
        const bool cleanBefore = ! safety.isDirty();
        AutomationController automation(edit);
        bool trackOk = false;
        bool trackUndoOk = false;
        bool defaultOk = false;
        bool defaultUndoOk = false;

        if (track != nullptr) {
            automation.setTrackMode(*track, AutomationController::Mode::latch);
            trackOk = automation.getTrackMode(*track) == AutomationController::Mode::latch
                      && safety.isDirty();
            edit.getUndoManager().undo();
            trackUndoOk = automation.getTrackMode(*track) != AutomationController::Mode::latch;

            safety.markClean();
            automation.setMode(AutomationController::Mode::write);
            defaultOk = automation.getMode() == AutomationController::Mode::write
                        && safety.isDirty();
            edit.getUndoManager().undo();
            defaultUndoOk = automation.getMode() != AutomationController::Mode::write;
        }

        check("A3-13 an automation mode change dirties the project and undo restores it",
              cleanBefore && track != nullptr && trackOk && trackUndoOk && defaultOk && defaultUndoOk);
    }

    // A3-15: the first chord and its track are a single undo step.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);

        if (auto* existing = edit->getChordTrack())
            edit->deleteTrack(existing);

        edit->getUndoManager().clearUndoHistory();
        const bool hadNone = edit->getChordTrack() == nullptr;
        auto* chord = ChordController::addChord(*edit, "C", 0.0, 2.0);
        const bool added = chord != nullptr && ChordController::hasChordTrack(*edit)
                           && ChordController::getChords(*edit).size() == 1;
        edit->getUndoManager().undo();
        const bool undone = ChordController::getChords(*edit).empty()
                            && edit->getChordTrack() == nullptr;
        check("A3-15 adding the first chord is one undo step",
              hadNone && added && undone);
    }

    // A3-16: legacy kit migration leaves the freshly loaded edit with no undo steps.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        ProjectController controller(engine, *edit);
        auto* track = controller.addAudioTrack("Night Legacy Pad");
        bool setupOk = track != nullptr;

        if (track != nullptr) {
            auto plugin = edit->getPluginCache().createNewPlugin(
                KitPadSourcePlugin::create(track->itemID, 36, {}));
            setupOk = plugin != nullptr;

            if (plugin != nullptr)
                track->pluginList.insertPlugin(plugin, 0, nullptr);
        }

        edit->getUndoManager().clearUndoHistory();
        DrumMachineKitController::migrateLegacyKits(*edit);
        const bool migrated = track != nullptr
                              && track->pluginList.findFirstPluginOfType<KitPadFilterPlugin>() != nullptr
                              && track->pluginList.findFirstPluginOfType<KitPadSourcePlugin>() == nullptr;
        const bool undoEmpty = ! edit->getUndoManager().canUndo()
                               && edit->getUndoManager().getUndoDescriptions().isEmpty();
        check("A3-16 legacy kit migration records no undo steps",
              setupOk && migrated && undoEmpty);
    }

    // A3-18: stem file names keep Turkish letters.
    {
        auto edit = te::Edit::createSingleTrackEdit(engine);
        edit->getUndoManager().clearUndoHistory();
        const juce::String songName = juce::String::fromUTF8("\xC5\x9E" "ark\xC4\xB1");
        const juce::String lightName = juce::String::fromUTF8("I\xC5\x9F\xC4\xB1" "k");
        auto* songTrack = toneOk ? addToneTrack(engine, *edit, toneWav, songName) : nullptr;
        auto* lightTrack = toneOk ? addToneTrack(engine, *edit, toneWav, lightName) : nullptr;
        ExportController exporter(*edit);
        const auto stems = exporter.exportStems(root.getChildFile("UnicodeStems"), shortWavSettings());
        juce::String allNames;
        for (const auto& file : stems.files)
            allNames << file.getFileName() << "\n";
        check("A3-18 stem file names keep Turkish letters",
              toneOk && songTrack != nullptr && lightTrack != nullptr
                  && stems.success && stems.files.size() == 2
                  && allNames.contains(songName) && allNames.contains(lightName));
    }

    // A3-20: saving a screenset makes the project dirty and undo removes it.
    {
        auto& edit = localSession.getEdit();
        auto& safety = localSession.getSessionSafety();
        safety.markClean();
        const bool cleanBefore = ! safety.isDirty();
        Screenset screenset;
        screenset.inspectorOpen = true;
        screenset.mixerOpen = true;
        screenset.rightPane = "visible";
        screenset.zoom = 48.0;
        screenset.scrollBeats = 12.0;
        ScreensetStore::save(edit, 4, screenset);
        const bool dirtyAfter = safety.isDirty();
        const bool undoLabel = edit.getUndoManager().canUndo()
                               && edit.getUndoManager().getUndoDescription() == "Save Screen Layout";
        const auto loaded = ScreensetStore::load(edit, 4);
        const bool savedOk = loaded.has_value() && loaded->inspectorOpen && loaded->mixerOpen
                             && std::abs(loaded->zoom - 48.0) < 1.0e-6;
        edit.getUndoManager().undo();
        const bool undone = ! ScreensetStore::has(edit, 4);
        check("A3-20 saving a screenset dirties the project and undo removes it",
              cleanBefore && dirtyAfter && undoLabel && savedOk && undone);
    }

    root.deleteRecursively();
}

} // namespace kantus::tests
