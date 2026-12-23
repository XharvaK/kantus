#include "tests/RecordArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ControllerValue.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/RecordController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/SongRepair.h"
#include "engine/TempoMapController.h"
#include "ui/CommandRegistry.h"
#include "ui/ControlBarModel.h"
#include "ui/ListEditorModel.h"
#include "ui/MainComponent.h"
#include "ui/RightPaneHost.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <cstdio>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kBeatTol = 1.0e-4;

bool near(double a, double b, double tol = kBeatTol) noexcept
{
    return std::abs(a - b) <= tol;
}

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

class EditFixture {
public:
    explicit EditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
        , controller(engine, *edit)
    {
        edit->ensureNumberOfAudioTracks(3);
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

class ScopedTempDir {
public:
    ScopedTempDir()
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusRecordArrange_" + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    juce::File get() const { return dir; }

private:
    juce::File dir;
};

} // namespace

void runRecordArrangeSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    // 1. Record_TargetsSelectedTrack
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();

        const auto selected = RecordController::resolveRecordTarget(edit, controller, 1);
        const auto none = RecordController::resolveRecordTarget(edit, controller, -1);
        const auto bad = RecordController::resolveRecordTarget(edit, controller, 99);

        check("Record_TargetsSelectedTrack",
              selected.ok() && selected.trackIndex == 1 && selected.fromSelection
                  && !selected.fromArm
                  && !none.ok() && !bad.ok());
    }

    // 2. Record_ArmEnablesAutoMonitoring
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        const auto armedAuto = RecordController::monitorModeForArm(true, true);
        const auto armedManual = RecordController::monitorModeForArm(true, false);
        const auto disarmed = RecordController::monitorModeForArm(false, true);

        RecordController::setAutoInputMonitoringEnabled(edit, true);
        const bool defaultAuto = RecordController::isAutoInputMonitoringEnabled(edit);
        RecordController::setAutoInputMonitoringEnabled(edit, false);
        const bool toggledAuto = RecordController::isAutoInputMonitoringEnabled(edit);

        check("Record_ArmEnablesAutoMonitoring",
              armedAuto == te::InputDevice::MonitorMode::automatic
                  && armedManual == te::InputDevice::MonitorMode::on
                  && disarmed == te::InputDevice::MonitorMode::off
                  && defaultAuto && !toggledAuto);
    }

    // 3. Record_StereoInputPair
    {
        const auto mono = RecordController::channelsForInput(2, false);
        const auto stereo = RecordController::channelsForInput(2, true);
        const auto edge = RecordController::channelsForInput(-3, true);

        check("Record_StereoInputPair",
              mono.size() == 1 && mono[0] == 2
                  && stereo.size() == 2 && stereo[0] == 2 && stereo[1] == 3
                  && edge.size() == 2 && edge[0] == 0 && edge[1] == 1);
    }

    // 4. Record_InputConflictWarns
    {
        std::vector<RecordController::InputRoute> routes {
            { 0, "MOTU M2", 0, 2 },
            { 1, "MOTU M2", 1, 1 },
            { 2, "MOTU M2", 2, 1 },
            { 3, "Other Device", 1, 1 }
        };

        const auto conflicts = RecordController::findInputConflicts(routes);
        const bool oneConflict = conflicts.size() == 1
                                 && conflicts.front().deviceName == "MOTU M2"
                                 && conflicts.front().channel == 1
                                 && conflicts.front().firstTrackIndex == 0
                                 && conflicts.front().secondTrackIndex == 1;

        std::vector<RecordController::InputRoute> cleanRoutes {
            { 0, "MOTU M2", 0, 2 },
            { 1, "MOTU M2", 2, 1 },
            { 2, "Other Device", 0, 2 }
        };

        check("Record_InputConflictWarns",
              oneConflict && RecordController::findInputConflicts(cleanRoutes).empty()
                  && RecordController::describeConflicts(conflicts).containsIgnoreCase("conflict"));
    }

    // 5. Record_OnePassOneUndo
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        ScopedTempDir temp;
        const auto wav = temp.get().getChildFile("record_pass.wav");

        bool ok = writeTestWav(wav);
        auto* track = te::getAudioTracks(edit)[0];
        if (ok && track != nullptr) {
            edit.getUndoManager().clearUndoHistory();
            const int before = SessionSafety::getUndoTransactionCount(edit);

            RecordController::beginRecordPass(edit);
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
            auto clip = track->insertWaveClip("Recorded", wav, te::ClipPosition{ { start, end }, {} }, false);
            [[maybe_unused]] const bool finished = RecordController::finishRecordPass(
                edit, controller, *track, { clip.get() }, false);

            const int after = SessionSafety::getUndoTransactionCount(edit);
            const juce::String label = edit.getUndoManager().getUndoDescription();
            const bool oneStep = after == before + 1;
            const bool labelled = label.equalsIgnoreCase("Record")
                                  || label.startsWithIgnoreCase("Record ");

            edit.getUndoManager().undo();
            const bool undoRemoved = track->getClips().isEmpty();
            edit.getUndoManager().redo();
            const bool redoRestored = track->getClips().size() == 1;

            ok = oneStep && labelled && undoRemoved && redoRestored;
        } else {
            ok = false;
        }

        check("Record_OnePassOneUndo", ok);
    }

    // 6. CountIn_BarsAndBeatsModes
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        bool ok = true;
        for (int bars = 1; bars <= 6; ++bars) {
            const auto mode = RecordController::CountInMode::barCount(bars);
            RecordController::setCountInMode(edit, mode);
            const auto read = RecordController::getCountInMode(edit);
            ok = ok && read.kind == RecordController::CountInMode::Kind::bars
                 && read.bars == bars
                 && RecordController::countInBeats(edit, mode) == bars * 4
                 && RecordController::needsManualPreroll(mode) == (bars > 2)
                 && RecordController::engineCountInMode(mode)
                        == (bars == 1 ? te::Edit::CountIn::oneBar
                                      : (bars == 2 ? te::Edit::CountIn::twoBar
                                                   : te::Edit::CountIn::none));
        }

        RecordController::setCountInMode(edit, RecordController::CountInMode::beatCount(1));
        ok = ok && RecordController::getCountInMode(edit).beats == 1
             && RecordController::countInBeats(edit, RecordController::CountInMode::beatCount(1)) == 1
             && RecordController::engineCountInMode(RecordController::CountInMode::beatCount(1))
                    == te::Edit::CountIn::oneBeat;

        RecordController::setCountInMode(edit, RecordController::CountInMode::beatCount(2));
        ok = ok && RecordController::countInBeats(edit, RecordController::CountInMode::beatCount(2)) == 2
             && RecordController::engineCountInMode(RecordController::CountInMode::beatCount(2))
                    == te::Edit::CountIn::twoBeat;

        RecordController::setCountInMode(edit, RecordController::CountInMode::off());
        ok = ok && RecordController::getCountInMode(edit).isOff()
             && RecordController::engineCountInMode(RecordController::CountInMode::off())
                    == te::Edit::CountIn::none;

        RecordController::setCountInMode(edit, RecordController::CountInMode::off());
        const auto toggledOn = RecordController::toggleCountIn(edit);
        RecordController::setCountInMode(edit, toggledOn);
        const auto toggledOff = RecordController::toggleCountIn(edit);
        ok = ok && toggledOn.kind == RecordController::CountInMode::Kind::bars
             && toggledOn.bars == 1 && toggledOff.isOff();

        check("CountIn_BarsAndBeatsModes", ok);
    }

    // 7. CountIn_ShiftKToggleCommand
    {
        bool found = false;
        bool shiftK = false;
        for (const auto& spec : commands::makeCoreCommandCatalog()) {
            if (spec.id == "kantus.record.toggleCountIn") {
                found = true;
                for (const auto& shortcut : spec.shortcuts) {
                    if (shortcut.getKeyCode() == 'K'
                        && shortcut.getModifiers().isShiftDown()
                        && !shortcut.getModifiers().isCommandDown()
                        && !shortcut.getModifiers().isAltDown()) {
                        shiftK = true;
                    }
                }
            }
        }
        check("CountIn_ShiftKToggleCommand", found && shiftK);
    }

    // 8. Punch_IndependentOfCycle
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        const auto cycleStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
        const auto cycleEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
        edit.getTransport().setLoopRange({ cycleStart, cycleEnd });
        edit.getTransport().looping = true;

        PunchController::Settings punch;
        punch.enabled = true;
        punch.startBeat = 8.0;
        punch.endBeat = 12.0;

        bool gateOk = PunchController::gate(4.0, punch, false) == PunchController::GateAction::none
                      && PunchController::gate(8.0, punch, false) == PunchController::GateAction::beginRecording
                      && PunchController::gate(10.0, punch, true) == PunchController::GateAction::none
                      && PunchController::gate(12.0, punch, true) == PunchController::GateAction::stopRecording;

        punch.enabled = false;
        gateOk = gateOk && PunchController::gate(8.0, punch, false) == PunchController::GateAction::none;

        check("Punch_IndependentOfCycle",
              gateOk && near(edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getStart()).inBeats(), 0.0)
                  && near(edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getEnd()).inBeats(), 4.0));
    }

    // 9. Punch_RecordsOnlyInsideLocators
    {
        PunchController::Settings punch;
        punch.enabled = true;
        punch.startBeat = 8.0;
        punch.endBeat = 12.0;

        bool recording = false;
        bool startedAtEight = false;
        bool stoppedAtTwelve = false;
        bool startedOutside = false;

        for (double beat = 0.0; beat <= 14.0; beat += 0.5) {
            const auto action = PunchController::gate(beat, punch, recording);
            if (action == PunchController::GateAction::beginRecording) {
                if (!recording) {
                    recording = true;
                    startedAtEight = near(beat, 8.0);
                }
            } else if (action == PunchController::GateAction::stopRecording) {
                if (recording) {
                    recording = false;
                    stoppedAtTwelve = near(beat, 12.0);
                }
            }

            if (recording && (beat < 8.0 - kBeatTol || beat >= 12.0 + kBeatTol))
                startedOutside = true;
        }

        check("Punch_RecordsOnlyInsideLocators",
              startedAtEight && stoppedAtTwelve && !startedOutside && !recording);
    }

    // 10. Replace_ReplacesOverlappedPart
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        ScopedTempDir temp;
        const auto wav = temp.get().getChildFile("replace.wav");

        bool ok = writeTestWav(wav, 4.0);
        if (auto* track = te::getAudioTracks(edit)[0]; ok && track != nullptr) {
            const auto oldStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto oldEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(20.0));
            [[maybe_unused]] auto original = track->insertWaveClip("Original", wav, te::ClipPosition{ { oldStart, oldEnd }, {} }, false);

            const auto newStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
            const auto newEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(12.0));
            auto replacement = track->insertWaveClip("Replacement", wav, te::ClipPosition{ { newStart, newEnd }, {} }, false);

            edit.getUndoManager().clearUndoHistory();
            const int before = SessionSafety::getUndoTransactionCount(edit);
            RecordController::setReplaceEnabled(edit, true);

            const bool ingested = controller.ingestRecordedClips(*track, { replacement.get() }, false);
            const int after = SessionSafety::getUndoTransactionCount(edit);

            int pieces = 0;
            bool leftPiece = false;
            bool rightPiece = false;
            bool replacementKept = false;
            for (auto* clip : track->getClips()) {
                const double startBeat = edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
                const double endBeat = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();
                if (clip == replacement.get())
                    replacementKept = true;
                else {
                    ++pieces;
                    leftPiece = leftPiece || (near(startBeat, 4.0) && near(endBeat, 8.0));
                    rightPiece = rightPiece || (near(startBeat, 12.0) && near(endBeat, 20.0));
                }
            }

            const bool oneUndo = after == before + 1;
            edit.getUndoManager().undo();
            int restoredPieces = 0;
            for (auto* clip : track->getClips()) {
                juce::ignoreUnused(clip);
                ++restoredPieces;
            }
            const bool undoOk = restoredPieces == 2;

            ok = ingested && oneUndo && pieces == 2 && leftPiece && rightPiece && replacementKept && undoOk;
        } else {
            ok = false;
        }

        RecordController::setReplaceEnabled(fixture.get(), false);
        check("Replace_ReplacesOverlappedPart", ok);
    }

    // 11. Markers_CreateMoveRenameUndo
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        edit.getUndoManager().clearUndoHistory();
        const int before = SessionSafety::getUndoTransactionCount(edit);

        const auto added = MarkerController::add(edit, "Verse", 8.0);
        const bool addOk = added.ok
                           && SessionSafety::getUndoTransactionCount(edit) == before + 1
                           && edit.getUndoManager().getUndoDescription() == "New Section";
        const auto markersAfterAdd = MarkerController::getMarkers(edit);
        const bool storedOk = markersAfterAdd.size() == 1
                              && markersAfterAdd.front().name == "Verse"
                              && near(markersAfterAdd.front().startBeat, 8.0)
                              // Eight bars when nobody gives a length, as for a marker turned into a section.
                              && near(markersAfterAdd.front().lengthBeats, 32.0);

        const int id = added.markerId;
        const auto renamed = MarkerController::rename(edit, id, "Chorus");
        const bool renameOk = renamed.ok && edit.getUndoManager().getUndoDescription() == "Rename Section"
                              && MarkerController::getMarkers(edit).front().name == "Chorus";

        const auto moved = MarkerController::move(edit, id, 16.0);
        const bool moveOk = moved.ok && edit.getUndoManager().getUndoDescription() == "Move Section"
                            && near(MarkerController::getMarkers(edit).front().startBeat, 16.0);

        const auto resized = MarkerController::resize(edit, id, 8.0);
        const bool resizeOk = resized.ok && edit.getUndoManager().getUndoDescription() == "Change Section Length"
                              && near(MarkerController::getMarkers(edit).front().lengthBeats, 8.0);

        const auto removed = MarkerController::remove(edit, id);
        const bool removeOk = removed.ok && edit.getUndoManager().getUndoDescription() == "Remove Section"
                              && MarkerController::getMarkers(edit).empty();

        edit.getUndoManager().undo();
        const bool undoDelete = MarkerController::getMarkers(edit).size() == 1;
        edit.getUndoManager().undo();
        const bool undoResize = near(MarkerController::getMarkers(edit).front().lengthBeats, 32.0);
        edit.getUndoManager().undo();
        const bool undoMove = near(MarkerController::getMarkers(edit).front().startBeat, 8.0);
        edit.getUndoManager().undo();
        const bool undoRename = MarkerController::getMarkers(edit).front().name == "Verse";

        check("Markers_CreateMoveRenameUndo",
              addOk && storedOk && renameOk && moveOk && resizeOk && removeOk
                  && undoDelete && undoResize && undoMove && undoRename);
    }

    // 12. Markers_KeepBeatsAcrossTempo
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        const auto added = MarkerController::add(edit, "Bridge", 8.0);
        auto* marker = MarkerController::findMarker(edit, added.markerId);
        const bool beforeOk = marker != nullptr;

        const auto tempoResult = TempoMapController(edit).setTempoAtIndex(0, 90.0);
        const auto markers = MarkerController::getMarkers(edit);
        const bool afterOk = tempoResult.ok && markers.size() == 1
                             && near(markers.front().startBeat, 8.0);

        check("Markers_KeepBeatsAcrossTempo",
              beforeOk && afterOk && marker != nullptr
                  && marker->getSyncType() == te::Clip::syncBarsBeats);
    }

    // 13. Markers_SerializerSection
    {
        auto& edit = session.getEdit();
        edit.getUndoManager().clearUndoHistory();
        const auto existing = MarkerController::getMarkers(edit);
        for (const auto& marker : existing)
            MarkerController::remove(edit, marker.markerId);

        const auto added = MarkerController::add(edit, "Serializer Marker", 4.0);
        const auto state = SessionStateSerializer::serializeSessionState(session);
        const auto markerSection = state.getProperty("markers", juce::var());
        const bool sectionOk = added.ok && markerSection.isObject()
                               && static_cast<int>(markerSection.getProperty("count", 0)) >= 1
                               && markerSection.getProperty("markerTrackPresent", false);

        bool found = false;
        if (const auto array = markerSection.getProperty("markers", juce::var()); array.isArray()) {
            for (const auto& item : *array.getArray()) {
                found = found
                        || (item.getProperty("name", "").toString() == "Serializer Marker"
                            && near(static_cast<double>(item.getProperty("startBeat", 0.0)), 4.0));
            }
        }

        for (const auto& marker : MarkerController::getMarkers(edit))
            MarkerController::remove(edit, marker.markerId);
        edit.getUndoManager().clearUndoHistory();

        check("Markers_SerializerSection", sectionOk && found);
    }

    // 14. ControlBar_FitsAt1024
    {
        MainComponent view(session);
        view.setSize(1024, 680);
        view.setHeadlessDialogMode(true);

        const auto barBounds = view.getControlBarBounds();
        const auto layout = ControlBarModel::layout(barBounds.getWidth(), barBounds.getHeight());

        bool requiredVisible = true;
        for (const auto* id : { "rewind", "forward", "play", "record", "cycle", "countIn", "metronome" }) {
            const auto* slot = layout.find(id);
            requiredVisible = requiredVisible && slot != nullptr && slot->visible && !slot->bounds.isEmpty();
        }

        bool noOverlap = true;
        for (std::size_t i = 0; i < layout.slots.size(); ++i) {
            if (!layout.slots[i].visible)
                continue;
            for (std::size_t j = i + 1; j < layout.slots.size(); ++j) {
                if (!layout.slots[j].visible)
                    continue;
                if (layout.slots[i].bounds.intersects(layout.slots[j].bounds))
                    noOverlap = false;
            }
        }

        bool insideBar = true;
        for (const auto* id : { "library", "inspector", "mixer", "editor",
                                "rewind", "play", "stop", "record", "cycle",
                                "forward", "countIn", "metronome", "listEditors" }) {
            const auto bounds = view.getControlBarItemBounds(id);
            insideBar = insideBar && !bounds.isEmpty() && barBounds.contains(bounds);
        }

        bool lcdInside = layout.lcdBounds.isEmpty() || barBounds.contains(
            layout.lcdBounds.translated(barBounds.getX(), barBounds.getY()));

        bool wideShowsExtras = false;
        {
            const auto wide = ControlBarModel::layout(1440, barBounds.getHeight());
            const auto* master = wide.find("masterVolume");
            wideShowsExtras = master != nullptr && master->visible && wide.fits;
        }

        check("ControlBar_FitsAt1024",
              layout.fits && layout.usedWidth <= barBounds.getWidth()
                  && requiredVisible && noOverlap && insideBar && lcdInside && wideShowsExtras);
    }

    // 15. RightPane_OneAtATimeAndWidthPersists
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        const auto opened = RightPaneHost::StateStore::open(edit, RightPaneHost::Pane::lists, 360);
        const auto readBack = RightPaneHost::StateStore::read(edit);
        const auto switched = RightPaneHost::StateStore::open(edit, RightPaneHost::Pane::notes, 0);
        const auto closed = RightPaneHost::StateStore::close(edit);
        const auto reread = RightPaneHost::StateStore::read(edit);
        const auto clamped = RightPaneHost::StateStore::setWidth(edit, 5000);

        const bool oneAtATime = opened.active == RightPaneHost::Pane::lists
                                && readBack.active == RightPaneHost::Pane::lists
                                && switched.active == RightPaneHost::Pane::notes
                                && closed.active == RightPaneHost::Pane::none;
        const bool widthPersists = readBack.width == 360
                                   && switched.width == 360
                                   && reread.width == 360
                                   && clamped.width == RightPaneHost::State::kMaxWidth;

        check("RightPane_OneAtATimeAndWidthPersists", oneAtATime && widthPersists);
    }

    // 15b. List editor model: regions, notes, controllers, markers and maps.
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        auto* track = fixture.getController().addMidiTrack("List Editor");
        te::MidiClip* midi = nullptr;

        if (track != nullptr) {
            auto clip = track->insertMIDIClip(
                "Chords",
                te::TimeRange(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(8.0)),
                nullptr);

            midi = dynamic_cast<te::MidiClip*>(clip.get());

            if (midi != nullptr) {
                midi->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                            te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
                midi->getSequence().addNote(64, te::BeatPosition::fromBeats(2.0),
                                            te::BeatDuration::fromBeats(0.5), 90, 0, nullptr);
                midi->getSequence().addControllerEvent(te::BeatPosition::fromBeats(4.0),
                                                       1, 64 << 7, nullptr); // as the engine records 64
            }
        }

        ListEditorModel::Options options;
        options.tab = ListEditorModel::Tab::events;
        options.level = ListEditorModel::EventLevel::regions;

        const auto regions = ListEditorModel::build(edit, options);
        bool regionOk = false;

        for (const auto& row : regions)
            if (row.cells[1] == "Chords" && row.cells[2] == "1.1")
                regionOk = true;

        options.level = ListEditorModel::EventLevel::events;
        options.midiClip = midi;

        const auto events = ListEditorModel::build(edit, options);
        const bool eventsOk = events.size() == 3
                              && events[0].kind == ListEditorRow::Kind::note
                              && events[0].cells[1] == "Note"
                              && events[0].cells[2] == "1"
                              && events[0].cells[3] == "C3 (60)"
                              && events[0].cells[4] == "100"
                              && events[0].cells[5] == "1"
                              && events[1].cells[3] == "E3 (64)"
                              && events[2].kind == ListEditorRow::Kind::controller
                              && events[2].cells[1].containsIgnoreCase("Mod")
                              && events[2].cells[4] == "64";

        {
            // A song from before: a pedal drawn as 100 was stored as 100, which played as nothing.
            juce::ValueTree before("EDIT"), drawn("CONTROL"), recorded("CONTROL"), bend("CONTROL");
            drawn.setProperty("type", 64, nullptr).setProperty("val", 100, nullptr);
            recorded.setProperty("type", 1, nullptr).setProperty("val", 3 << 7, nullptr);
            bend.setProperty("type", te::MidiControllerEvent::pitchWheelType, nullptr).setProperty("val", 100, nullptr);
            for (const auto& child : { drawn, recorded, bend })
                before.appendChild(child, nullptr);
            const int damaged = song_repair::putRight(before);
            check("W6 controllers drawn in earlier versions play when the song opens, and nothing is called damaged",
                  damaged == 0 && static_cast<int>(drawn["val"]) == 100 << 7 && static_cast<int>(recorded["val"]) == 3 << 7
                      && static_cast<int>(bend["val"]) == 100);
            check("W6 a bend reads as a percentage", controller_value::toShown(te::MidiControllerEvent::pitchWheelType, 8192) == 0
                                                         && controller_value::toShown(te::MidiControllerEvent::pitchWheelType, 16383) == 100
                                                         && controller_value::toEngine(te::MidiControllerEvent::pitchWheelType, -100) == 0);
        }

        const bool noteNamesOk = ListEditorModel::noteName(60) == "C3"
                                 && ListEditorModel::noteName(48) == "C2"
                                 && ListEditorModel::noteName(72) == "C4";

        options.filter = ListEditorModel::EventFilter::notes;
        const auto notesOnly = ListEditorModel::build(edit, options);
        options.filter = ListEditorModel::EventFilter::controllers;
        const auto controllersOnly = ListEditorModel::build(edit, options);
        const bool filterOk = notesOnly.size() == 2 && controllersOnly.size() == 1;

        MarkerController::add(edit, "Intro", 0.0, 8.0);
        MarkerController::add(edit, "Fill", 4.0, 0.0, MarkerController::Kind::flag);

        options.tab = ListEditorModel::Tab::markers;
        const auto markers = ListEditorModel::build(edit, options);
        using Cells = std::array<juce::String, 6>;
        const bool markerOk = markers.size() == 2
                              && markers[0].cells == Cells { "Intro", "1.1", "8", "", "Section", "" }
                              && markers[1].cells == Cells { "Fill", "2.1", "", "", "Marker", "" };

        options.tab = ListEditorModel::Tab::tempo;
        const auto tempo = ListEditorModel::build(edit, options);
        const bool tempoOk = !tempo.empty()
                             && tempo[0].cells[0] == "1.1"
                             && tempo[0].cells[1].contains("120");

        options.tab = ListEditorModel::Tab::signature;
        const auto signatures = ListEditorModel::build(edit, options);
        const bool signatureOk = !signatures.empty()
                                 && signatures[0].cells[0] == "1.1"
                                 && signatures[0].cells[1] == "4/4";

        const bool titlesOk =
            ListEditorModel::columnTitles(ListEditorModel::Tab::events,
                                          ListEditorModel::EventLevel::regions).size() == 4
            && ListEditorModel::columnTitles(ListEditorModel::Tab::events,
                                             ListEditorModel::EventLevel::events).size() == 6
            && ListEditorModel::columnTitles(ListEditorModel::Tab::markers,
                                             ListEditorModel::EventLevel::regions)[0]
                   == "Name";

        const bool positionOk = ListEditorModel::formatBarBeat(edit, 0.0) == "1.1"
                                && ListEditorModel::formatBarBeat(edit, 4.0) == "2.1";

        TempoMapController(edit).setSignatureAtBeat(8.0, 3, 4);
        const bool meterPositionOk = ListEditorModel::formatBarBeat(edit, 8.0) == "3.1"
                                     && ListEditorModel::formatBarBeat(edit, 11.0) == "4.1"
                                     && ListEditorModel::formatBarBeat(edit, 12.0) == "4.2"
                                     && ListEditorModel::formatBarBeat(edit, 10.999) == "4.1";

        double parsedBeat = 0.0;
        const bool parseOk =
            ListEditorModel::parseBarBeat(edit, "1.1", parsedBeat) && near(parsedBeat, 0.0)
            && ListEditorModel::parseBarBeat(edit, "2.4", parsedBeat) && near(parsedBeat, 7.0)
            && ListEditorModel::parseBarBeat(edit, "1.4.50", parsedBeat) && near(parsedBeat, 3.5)
            && ListEditorModel::parseBarBeat(edit, " 3.2 ", parsedBeat) && near(parsedBeat, 9.0)
            && !ListEditorModel::parseBarBeat(edit, "0.1", parsedBeat)
            && !ListEditorModel::parseBarBeat(edit, "2.5", parsedBeat)
            && !ListEditorModel::parseBarBeat(edit, "abc", parsedBeat);

        const bool modelOk = midi != nullptr && regionOk && eventsOk && noteNamesOk && filterOk
                             && markerOk && tempoOk && signatureOk && titlesOk
                             && positionOk && meterPositionOk && parseOk;

        juce::String detail;

        if (!modelOk) {
            detail << " midi=" << static_cast<int>(midi != nullptr)
                   << " region=" << static_cast<int>(regionOk)
                   << " events=" << static_cast<int>(eventsOk)
                   << " (" << events.size() << ")"
                   << " filter=" << static_cast<int>(filterOk)
                   << " marker=" << static_cast<int>(markerOk)
                   << " tempo=" << static_cast<int>(tempoOk)
                   << " sig=" << static_cast<int>(signatureOk)
                   << " titles=" << static_cast<int>(titlesOk)
                   << " pos=" << static_cast<int>(positionOk)
                   << " meter=" << static_cast<int>(meterPositionOk)
                   << " parse=" << static_cast<int>(parseOk);

            if (!events.empty())
                detail << " e0=" << events[0].cells[1] << "/" << events[0].cells[3] << "/"
                       << events[0].cells[4] << "/" << events[0].cells[5];

            if (markers.size() >= 1)
                detail << " marker0=" << markers[0].cells[0] << "/" << markers[0].cells[1]
                       << "/" << markers[0].cells[2];
        }

        check("ListEditor_ModelRows" + detail, modelOk);

        check("Audit32 7.5 the Event List shows channel 1 as \"1\" and note 60 as C3",
              events.size() == 3
                  && events[0].cells[2] == "1"
                  && events[0].cells[3] == "C3 (60)"
                  && ListEditorModel::noteName(60) == "C3");
    }

    // 16. Lists_TempoEditRoundTrips
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        const auto originalPoints = TempoMapController(edit).getTempoPoints();
        const double originalBpm = originalPoints.empty() ? 120.0 : originalPoints.front().bpm;
        edit.getUndoManager().clearUndoHistory();

        auto bpmArgs = std::make_unique<juce::DynamicObject>();
        bpmArgs->setProperty("index", 0);
        bpmArgs->setProperty("bpm", 132.0);
        const auto tempoResult = TempoMapController::applyCommand(edit, "kantus.tempo.setBpm",
                                                                  juce::var(bpmArgs.release()));
        const auto afterTempo = TempoMapController(edit).getTempoPoints();
        const bool tempoOk = tempoResult.ok && !afterTempo.empty()
                             && std::abs(afterTempo.front().bpm - 132.0) < 1.0e-6
                             && edit.getUndoManager().getUndoDescription().containsIgnoreCase("tempo");

        auto sigArgs = std::make_unique<juce::DynamicObject>();
        sigArgs->setProperty("index", 0);
        sigArgs->setProperty("numerator", 3);
        sigArgs->setProperty("denominator", 4);
        const auto sigResult = TempoMapController::applyCommand(edit, "kantus.timeSignature.set",
                                                                juce::var(sigArgs.release()));
        const auto afterSig = TempoMapController(edit).getSignaturePoints();
        const bool sigOk = sigResult.ok && !afterSig.empty()
                           && afterSig.front().numerator == 3 && afterSig.front().denominator == 4;

        edit.getUndoManager().undo();
        const auto afterUndoSig = TempoMapController(edit).getSignaturePoints();
        edit.getUndoManager().undo();
        const auto afterUndoTempo = TempoMapController(edit).getTempoPoints();
        const bool undoOk = !afterUndoSig.empty() && afterUndoSig.front().numerator == 4
                            && !afterUndoTempo.empty()
                            && std::abs(afterUndoTempo.front().bpm - originalBpm) < 1.0e-6;

        check("Lists_TempoEditRoundTrips", tempoOk && sigOk && undoOk);
    }

    // 17. Serializer_RightPaneSection
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        RightPaneHost::StateStore::open(edit, RightPaneHost::Pane::lists, 320);

        const auto json = RightPaneHost::StateStore::toJson(edit);
        const bool ok = json.getProperty("active", "").toString() == "lists"
                        && static_cast<int>(json.getProperty("width", 0)) == 320;
        check("Serializer_RightPaneSection", ok);
    }

    // 18. Punch_CommandsHeadless
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        auto rangeArgs = std::make_unique<juce::DynamicObject>();
        rangeArgs->setProperty("startBeat", 4.0);
        rangeArgs->setProperty("endBeat", 8.0);
        const auto rangeResult = PunchController::applyCommand(edit, nullptr, "kantus.punch.setRange",
                                                               juce::var(rangeArgs.release()));
        const auto settings = PunchController::getSettings(edit);

        const auto toggleOn = PunchController::applyCommand(edit, nullptr, "kantus.punch.toggle", juce::var());
        const bool enabledOn = PunchController::getSettings(edit).enabled;
        const auto toggleOff = PunchController::applyCommand(edit, nullptr, "kantus.punch.toggle", juce::var());
        const bool enabledOff = PunchController::getSettings(edit).enabled;

        auto badArgs = std::make_unique<juce::DynamicObject>();
        badArgs->setProperty("startBeat", "nope");
        const auto bad = PunchController::applyCommand(edit, nullptr, "kantus.punch.setRange",
                                                       juce::var(badArgs.release()));

        check("Punch_CommandsHeadless",
              rangeResult.ok && near(settings.startBeat, 4.0) && near(settings.endBeat, 8.0)
                  && toggleOn.ok && enabledOn && toggleOff.ok && !enabledOff && !bad.ok);
    }

    // 19. Record_ReturnStopsRecordingSafely
    {
        auto& edit = session.getEdit();
        auto& transport = edit.getTransport();

        transport.stop(false, false);
        transport.record(false, true);
        const bool started = transport.isRecording();
        session.rewindToStart();
        const bool stopped = !transport.isRecording();
        const double positionBeat = edit.tempoSequence.toBeats(transport.getPosition()).inBeats();
        transport.stop(false, false);

        check("Record_ReturnStopsRecordingSafely",
              started && stopped && std::abs(positionBeat) < 1.0e-4);

        // Self-tests open no audio device, so nothing drives the playhead: after a record pass
        // it stays marked as playing, and the transport's timer starts playback again on the
        // next message-loop turn, even after a stop. Freeing the playback context gives the
        // suites that follow a transport that stays stopped (live-ui's Jam check needs one).
        transport.freePlaybackContext();
    }
}

} // namespace kantus::tests
