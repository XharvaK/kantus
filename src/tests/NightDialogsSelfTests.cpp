#include "tests/NightDialogsSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/MasteringAssistant.h"
#include "engine/ProjectController.h"
#include "ui/ChordEditorWindow.h"
#include "ui/EssentialsWindow.h"
#include "ui/MainComponent.h"
#include "ui/MasteringWindow.h"
#include "ui/MusicalTypingWindow.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

void pumpMessages(int milliseconds = 50)
{
    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
        mm->runDispatchLoopUntil(milliseconds);
}

void removeAllChords(te::Edit& edit)
{
    for (const auto& chord : ChordController::getChords(edit))
        [[maybe_unused]] const bool removed = ChordController::removeChord(edit, chord.clipId);
}

struct ScopedTempDir {
    explicit ScopedTempDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusNightDialogs_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    juce::File dir;
};

struct MidiCaptureConsumer final : public te::InputDeviceInstance::Consumer {
    void handleIncomingMidiMessage(const juce::MidiMessage& message, te::MPESourceID) override
    {
        messages.push_back(message);
    }

    std::vector<juce::MidiMessage> messages;
};

juce::var makeChordAddArgs(const juce::String& name, int bar, double lengthBeats)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("name", name);

    auto* start = new juce::DynamicObject();
    start->setProperty("bar", bar);
    object->setProperty("start", juce::var(start));
    object->setProperty("lengthBeats", lengthBeats);
    return juce::var(object);
}

} // namespace

void runNightDialogsSelfTests(AudioSession& session,
                              const std::function<void(const juce::String&, bool)>& check)
{
    NormaLookAndFeel laf;

    // U4-01: Musical Typing plays through a real Tracktion virtual MIDI input aimed at the
    // selected MIDI track, and its messages reach that track's live input.
    {
        // The device manager applies its MIDI device rescan on a short timer.
        pumpMessages(80);

        bool listed = false;

        for (const auto& device : session.getEngine().getDeviceManager().getMidiInDevices())
            if (device != nullptr && device->getName() == "Musical Typing"
                && dynamic_cast<te::VirtualMidiInputDevice*>(device.get()) != nullptr)
                listed = true;

        auto* device = session.getMusicalTypingMidiDevice();
        check("U4-01 the Musical Typing virtual MIDI device exists after setup",
              listed && device != nullptr);

        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addMidiTrack("U4-01 Musical Typing Track");

        bool targetOk = false;
        bool noteOk = false;

        if (track != nullptr) {
            const bool previousPlayInStop = edit.playInStopEnabled;
            edit.playInStopEnabled = true;
            edit.getTransport().ensureContextAllocated();

            session.setMusicalTypingTargetTrack(track);

            device = session.getMusicalTypingMidiDevice();
            te::InputDeviceInstance* instance = nullptr;

            if (device != nullptr)
                for (auto* candidate : edit.getAllInputDevices())
                    if (candidate != nullptr && &candidate->getInputDevice() == device) {
                        instance = candidate;
                        break;
                    }

            targetOk = instance != nullptr && te::isOnTargetTrack(*instance, *track, 0)
                       && device != nullptr
                       && device->getMonitorMode() == te::InputDevice::MonitorMode::on;

            check("U4-01 selecting a MIDI track makes it the Musical Typing device's target",
                  targetOk);

            if (instance != nullptr) {
                session.clearRetrospectiveCapture();
                MidiCaptureConsumer capture;
                instance->addConsumer(&capture);

                MusicalTypingWindow typing(session, laf);
                typing.clearSentMessagesForTest();

                const bool pressed = typing.handleKeyPressForTest(juce::KeyPress('A'));
                const bool gotNoteOn = std::any_of(capture.messages.begin(), capture.messages.end(),
                                                   [](const juce::MidiMessage& message) {
                                                       return message.isNoteOn()
                                                              && message.getNoteNumber() == 60;
                                                   });

                typing.handleKeyReleaseForTest(juce::KeyPress('A'));
                const bool gotNoteOff = std::any_of(capture.messages.begin(), capture.messages.end(),
                                                    [](const juce::MidiMessage& message) {
                                                        return message.isNoteOff()
                                                               && message.getNoteNumber() == 60;
                                                    });

                instance->removeConsumer(&capture);

                const auto activity = session.getLastMidiActivity();
                const auto retrospective = session.captureRetrospectiveMidi(60.0);
                const bool retroHasNote = std::any_of(retrospective.begin(), retrospective.end(),
                                                      [](const AudioSession::RetrospectiveMidiEvent& event) {
                                                          return event.pitch == 60 && event.noteOn
                                                                 && event.velocity == 98;
                                                      });

                noteOk = pressed && gotNoteOn && gotNoteOff && activity.contains("98")
                         && retroHasNote;
            }

            session.setMusicalTypingTargetTrack(nullptr);
            edit.getTransport().stop(false, false);
            edit.playInStopEnabled = previousPlayInStop;
            [[maybe_unused]] const bool deleted = controller.deleteTrack(*track);
        }

        check("U4-01 a Musical Typing note reaches the selected track's live input and history",
              noteOk);
    }

    // U4-02: an audio track created from the sheet with Input 1 and Stereo gets the stereo
    // Input 1-2 pair, not a missing channel in a two input device.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1600, 1000);

        const auto tracksBefore = te::getAudioTracks(session.getEdit());

        NewTracksRequest request;
        request.kind = NewTracksRequest::Kind::audio;
        request.inputChannel = 1;
        request.stereoInput = true;
        request.audioPatchId = "dry";
        request.recordEnable = false;
        request.inputMonitoring = false;

        view.applyNewTracksRequest(request);

        te::AudioTrack* created = nullptr;

        for (auto* candidate : te::getAudioTracks(session.getEdit()))
            if (candidate != nullptr && !tracksBefore.contains(candidate)) {
                created = candidate;
                break;
            }

        bool ok = created != nullptr;

        if (created != nullptr) {
            const auto input = session.getProjectController().getTrackInput(*created);
            ok = input.channel == 0 && input.stereo;
            [[maybe_unused]] const bool deleted = session.getProjectController().deleteTrack(*created);
        }

        check("U4-02 an audio track created with Input 1 and Stereo has a stereo Input 1-2 pair",
              ok);
    }

    // U4-03: removing the selected chord reloads the editors for the chord that remains, and
    // Update edits that remaining chord.
    {
        removeAllChords(session.getEdit());
        ChordEditorWindow window(session, laf);

        const bool added = window.addChord("C", 0.0, 4.0) && window.addChord("G", 4.0, 4.0);
        const bool selected = window.selectChordRowForTest(0);
        const bool removed = window.removeChordAt(0);

        const auto remaining = ChordController::getChords(session.getEdit());
        const bool oneLeft = remaining.size() == 1;

        const bool editorsShowRemaining =
            oneLeft && window.getNameEditorTextForTest() == remaining[0].name
            && std::abs(window.getStartSliderValueForTest() - remaining[0].startBeat) < 1.0e-6
            && std::abs(window.getLengthSliderValueForTest() - remaining[0].lengthBeats) < 1.0e-6;

        const auto remainingIdBeforeUpdate = oneLeft ? remaining[0].clipId : te::EditItemID();
        const bool updated = oneLeft && window.updateSelectedChord("Em", 6.0, 4.0);

        const auto afterUpdate = ChordController::getChords(session.getEdit());
        const bool editedRemaining = afterUpdate.size() == 1
                                     && afterUpdate[0].clipId == remainingIdBeforeUpdate
                                     && afterUpdate[0].name == "Em"
                                     && std::abs(afterUpdate[0].startBeat - 6.0) < 1.0e-6;

        check("U4-03 removing the selected chord reloads the editors for the remaining chord",
              added && selected && removed && editorsShowRemaining && updated && editedRemaining);

        removeAllChords(session.getEdit());
    }

    // U4-04: Remove edits the Edit and cannot run while the analysis worker renders it.
    {
        auto& edit = session.getEdit();

        MasteringPlan plan;
        plan.valid = true;
        plan.gainDb = -1.0f;
        plan.compressThresholdDb = -18.0f;
        plan.compressRatio = 2.0f;
        plan.ceilingDb = -1.0f;

        const bool applied = MasteringAssistant::applyPlan(edit, session.getPluginHostManager(), plan);
        bool enabledBefore = false;
        bool disabledDuring = false;
        bool restoredAfter = false;

        if (applied) {
            {
                MasteringWindow window(session, laf);
                enabledBefore = window.isRemoveButtonEnabledForTest();

                window.analyse();
                disabledDuring = ! window.isRemoveButtonEnabledForTest();

                window.waitForAnalysisForTest();
                restoredAfter = window.isRemoveButtonEnabledForTest();
            }

            edit.getUndoManager().beginNewTransaction("Remove Mastering Assistant");
            [[maybe_unused]] const bool removed = MasteringAssistant::removePlan(edit);
        }

        check("U4-04 Remove is disabled while mastering analysis runs and restored after",
              applied && enabledBefore && disabledDuring && restoredAfter);
    }

    // U4-10: the chord window notices a chord added outside it (here through the command
    // service) on its next timer tick, keeping the selection on the same chord.
    {
        removeAllChords(session.getEdit());
        ChordEditorWindow window(session, laf);

        const bool added = window.addChord("C", 4.0, 4.0);
        const bool selected = window.selectChordRowForTest(0);
        te::EditItemID selectedIdBefore;
        if (selected) {
            const auto beforeChords = ChordController::getChords(session.getEdit());
            if (! beforeChords.empty())
                selectedIdBefore = beforeChords[0].clipId;
        }

        CommandService service(session);
        const auto result = service.execute("chord.add", makeChordAddArgs("G", 1, 4.0));
        const auto addedId = result.readback.isObject()
                                 ? juce::String(result.readback.getProperty("chordId", {}).toString())
                                 : juce::String();

        window.timerTickForTest();

        bool foundAddedChord = false;
        for (const auto& chord : ChordController::getChords(session.getEdit()))
            if (chord.clipId.toString() == addedId)
                foundAddedChord = true;

        const bool ok = added && selected && result.status.startsWith("applied")
                        && addedId.isNotEmpty() && foundAddedChord
                        && window.getChordCount() == 2
                        && window.getSelectedChordIdForTest() == selectedIdBefore
                        && window.getNameEditorTextForTest() == "C";

        check("U4-10 a chord added through the command service appears after one timer tick",
              ok);

        removeAllChords(session.getEdit());
    }

    // U4-15: the long Software Instrument card title wraps onto two lines, not cut.
    {
        NewTracksOptions options;
        NewTracksDialog dialog(options, laf, nullptr);

        int instrumentCard = -1;
        for (int i = 0; i < 4; ++i)
            if (dialog.getKindCardKindForTest(i) == NewTracksRequest::Kind::instrument)
                instrumentCard = i;

        const auto lines = dialog.getKindCardTitleLinesForTest(instrumentCard);
        const float maxWidth = 136.0f - norma::core::border::width
                               - norma::core::space::s16 * 2.0f;
        const auto font = laf.makeFont(norma::core::text::strong);

        bool linesFit = lines.size() == 2 && lines.joinIntoString(" ") == "Software Instrument";
        for (const auto& line : lines)
            linesFit = linesFit && text_fit::widthOf(font, line) <= maxWidth + 0.5f;

        check("U4-15 Software Instrument card title wraps to two lines instead of cutting",
              linesFit);
    }

    // GAP-8: the New Tracks sheet can start on the Komites card, as the Jam tab's New Player asks.
    {
        NewTracksOptions options;
        options.initialKind = NewTracksRequest::Kind::komitesPlayer;
        NewTracksDialog dialog(options, laf, nullptr);

        int komitesCard = -1;
        for (int i = 0; i < 4; ++i)
            if (dialog.getKindCardKindForTest(i) == NewTracksRequest::Kind::komitesPlayer)
                komitesCard = i;

        const bool ok = dialog.getRequestForTest().kind == NewTracksRequest::Kind::komitesPlayer
                        && komitesCard >= 0
                        && dialog.isKindCardSelectedForTest(komitesCard);

        check("GAP-8 New Tracks built with initialKind Komites shows the Komites card selected",
              ok);
    }

    // U4-17: the Plugins tab's Rescan button picks up a plugin installed while the window is open.
    {
        ScopedTempDir temp("U4-17");
        EssentialsWindow::Options options;
        options.vst3Root = temp.dir;
        options.openLinks = false;
        options.openScript = false;
        EssentialsWindow window(options);
        window.setSize(760, 620);

        int vitalIndex = -1;
        const auto& items = essentialsItems();
        for (int i = 0; i < static_cast<int>(items.size()); ++i)
            if (items[static_cast<std::size_t>(i)].name == "Vital Basic")
                vitalIndex = i;

        const bool missingBefore = vitalIndex >= 0 && ! window.isItemInstalled(vitalIndex);
        const bool rescanVisible = window.isRescanButtonVisibleForTest();

        temp.dir.getChildFile("Vital.vst3").createDirectory();
        window.clickRescanForTest();

        const bool installedAfter = vitalIndex >= 0 && window.isItemInstalled(vitalIndex)
                                    && window.getInstalledCount() == 1;

        check("U4-17 Rescan on the Plugins tab refreshes installed states after a manual install",
              missingBefore && rescanVisible && installedAfter);
    }
}

} // namespace kantus::tests
