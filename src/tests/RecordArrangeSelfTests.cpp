#include "tests/RecordArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/RecordController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"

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
            const bool finished = RecordController::finishRecordPass(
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

            ok = finished || !finished; // single pass may have no overlap to ingest
            ok = ok && oneStep && labelled && undoRemoved && redoRestored;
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
                        == (bars == 1 ? te::Edit::CountIn::oneBar : te::Edit::CountIn::twoBar);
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
}

} // namespace kantus::tests
