#include "tests/NightDialogsSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CommentStore.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/MasteringAssistant.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/BounceDialog.h"
#include "ui/ChordEditorWindow.h"
#include "ui/EssentialsWindow.h"
#include "ui/MainComponent.h"
#include "ui/MainMenuModel.h"
#include "ui/MasteringWindow.h"
#include "ui/MusicalTypingWindow.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TextFit.h"
#include "ui/UiSettingsFile.h"
#include "ui/views/ChannelStripComponent.h"

#include <tracktion_engine/testing/tracktion_EnginePlayer.h>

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

struct ScopedTempPropertyStorage final : public te::PropertyStorage {
    ScopedTempPropertyStorage(const juce::String& appName, juce::File rootFolder)
        : te::PropertyStorage(appName), root(std::move(rootFolder))
    {
    }

    juce::File getAppPrefsFolder() override { return root.getChildFile("prefs"); }
    juce::File getAppCacheFolder() override { return root.getChildFile("cache"); }

    juce::File root;
};

struct LiveMidiInjectCapture final : public te::AudioTrack::Listener {
    void injectLiveMidiMessage(te::AudioTrack&,
                               const te::MidiMessageWithSource& message,
                               bool& wasUsed) override
    {
        messages.push_back(message);
        wasUsed = true;
    }

    void recordedMidiMessageSentToPlugins(te::AudioTrack&, const juce::MidiMessage&) override {}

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

    // U4-01: Musical Typing skips headless virtual devices, plays live via AudioTrack::injectLiveMidiMessage,
    // binds nothing while closed, detaches on close, and never shadows physical MIDI inputs.
    {
        pumpMessages(30);

        bool hasVirtualDeviceHeadless = false;
        for (const auto& device : session.getEngine().getDeviceManager().getMidiInDevices())
            if (device != nullptr && device->getName() == "Musical Typing")
                hasVirtualDeviceHeadless = true;

        check("U4-01 headless session creates no Musical Typing virtual MIDI device",
              ! hasVirtualDeviceHeadless && session.getMusicalTypingMidiDevice() == nullptr);

        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* midiTrack = controller.addMidiTrack("U4-01 Musical Typing Track");

        bool closedBindsNothing = false;
        bool liveInjectOk = false;
        bool detachOk = false;

        // "MIDI follows the selected track" binds the real keyboard on purpose. It is off here, so
        // what is left is what Musical Typing itself would bind.
        const auto settingsBefore = ui_settings::file();
        const juce::TemporaryFile followOffSettings(".xml");
        ui_settings::setFileOverrideForTest(followOffSettings.getFile());
        midi_follow::setOn(followOffSettings.getFile(), false);

        if (midiTrack != nullptr) {
            const int midiTrackIndex = te::getAudioTracks(edit).indexOf(midiTrack);

            MainComponent view(session);
            view.setHeadlessDialogMode(true);
            view.setSize(1280, 720);
            view.selectTrackForTest(0);
            view.selectTrackForTest(midiTrackIndex);

            bool anyBoundWhileClosed = false;
            for (auto* instance : edit.getAllInputDevices()) {
                if (instance != nullptr && te::isOnTargetTrack(*instance, *midiTrack, 0))
                    anyBoundWhileClosed = true;
            }
            const auto inputDevicesTree = edit.state.getChildWithName(te::IDs::INPUTDEVICES);
            bool anyMusicalTypingInEdit = false;
            for (int i = 0; i < inputDevicesTree.getNumChildren(); ++i) {
                if (inputDevicesTree.getChild(i)[te::IDs::name].toString() == "Musical Typing")
                    anyMusicalTypingInEdit = true;
            }

            closedBindsNothing = ! session.isMusicalTypingActive()
                                 && ! session.getMusicalTypingTargetTrackId().isValid()
                                 && ! anyBoundWhileClosed
                                 && ! anyMusicalTypingInEdit;

            LiveMidiInjectCapture capture;
            midiTrack->addListener(&capture);
            session.clearRetrospectiveCapture();
            session.setMusicalTypingActive(true, midiTrack);

            MusicalTypingWindow typing(session, laf);
            typing.onClosed = [&session] { session.setMusicalTypingActive(false, nullptr); };
            typing.clearSentMessagesForTest();

            const bool pressed = typing.handleKeyPressForTest(juce::KeyPress('A'));
            const bool gotNoteOn = std::any_of(capture.messages.begin(), capture.messages.end(),
                                               [](const juce::MidiMessage& message) {
                                                   return message.isNoteOn()
                                                          && message.getNoteNumber() == 60
                                                          && message.getVelocity() == 98;
                                               });

            typing.handleKeyReleaseForTest(juce::KeyPress('A'));
            const bool gotNoteOff = std::any_of(capture.messages.begin(), capture.messages.end(),
                                                [](const juce::MidiMessage& message) {
                                                    return message.isNoteOff()
                                                           && message.getNoteNumber() == 60;
                                                });

            midiTrack->removeListener(&capture);

            const auto activity = session.getLastMidiActivity();
            const auto retrospective = session.captureRetrospectiveMidi(60.0);
            const bool retroHasNote = std::any_of(retrospective.begin(), retrospective.end(),
                                                  [](const AudioSession::RetrospectiveMidiEvent& event) {
                                                      return event.pitch == 60 && event.noteOn
                                                             && event.velocity == 98;
                                                  });

            liveInjectOk = pressed && gotNoteOn && gotNoteOff
                           && activity.contains("98") && retroHasNote;

            // Opening and closing via the command toggles active state and detaches target.
            view.getCommandRegistry().invoke("kantus.view.musicalTyping");
            const bool openedTarget = session.isMusicalTypingActive()
                                      && session.getMusicalTypingTargetTrackId() == midiTrack->itemID;
            view.getCommandRegistry().invoke("kantus.view.musicalTyping");
            const bool detachedOnClose = ! session.isMusicalTypingActive()
                                         && ! session.getMusicalTypingTargetTrackId().isValid();

            // Direct MusicalTypingWindow close path also detaches.
            session.setMusicalTypingActive(true, midiTrack);
            typing.showOver(&view);
            typing.close();
            pumpMessages(20);
            const bool detachedOnWindowClose = ! session.isMusicalTypingActive()
                                               && ! session.getMusicalTypingTargetTrackId().isValid();

            detachOk = openedTarget && detachedOnClose && detachedOnWindowClose;
            [[maybe_unused]] const bool deleted = controller.deleteTrack(*midiTrack);
        }

        ui_settings::setFileOverrideForTest(settingsBefore);
        check("U4-01 selecting tracks with Musical Typing closed binds nothing", closedBindsNothing);
        check("U4-01 Musical Typing notes play via injectLiveMidiMessage and feed history", liveInjectOk);
        check("U4-01 closing Musical Typing detaches its target on every close path", detachOk);

        // Even when the virtual Musical Typing device is open and bound at slot 0, arming or checking
        // monitoring on a MIDI track must never let Musical Typing shadow hardware or other MIDI inputs.
        {
            ScopedTempDir temp("U4-01-launchkey");
            te::Engine liveEngine(
                std::make_unique<ScopedTempPropertyStorage>("KantusU401Launchkey", temp.dir),
                std::make_unique<te::UIBehaviour>(),
                nullptr);
            PluginHostManager::registerBuiltInPluginTypes(liveEngine);

            te::test_utilities::EnginePlayer player(
                liveEngine,
                { .sampleRate = 48000.0, .blockSize = 512, .inputChannels = 1,
                  .outputChannels = 2, .inputNames = {}, .outputNames = {} });

            [[maybe_unused]] auto vres = liveEngine.getDeviceManager().createVirtualMidiDevice("Musical Typing");
            liveEngine.getDeviceManager().rescanMidiDeviceList();
            pumpMessages(60);
            for (const auto& midiDev : liveEngine.getDeviceManager().getMidiInDevices())
                if (midiDev != nullptr && ! midiDev->isEnabled())
                    midiDev->setEnabled(true);
            pumpMessages(30);

            auto liveEdit = te::Edit::createSingleTrackEdit(liveEngine);
            ProjectController livePc(liveEngine, *liveEdit);
            livePc.setLiveHardwareOpen(true);
            liveEdit->getTransport().ensureContextAllocated();

            auto* track = livePc.addMidiTrack("U4-01 Hardware Priority");
            te::InputDeviceInstance* mtInstance = nullptr;
            te::InputDeviceInstance* hostedInstance = nullptr;

            for (auto* instance : liveEdit->getAllInputDevices()) {
                if (instance == nullptr)
                    continue;
                if (instance->getInputDevice().getName() == "Musical Typing")
                    mtInstance = instance;
                else if (auto* midi = dynamic_cast<te::MidiInputDevice*>(&instance->getInputDevice())) {
                    if (te::HostedAudioDeviceInterface::isHostedMidiInputDevice(*midi)
                        || midi->getName() == "MIDI Input")
                        hostedInstance = instance;
                }
            }

            bool noShadowOnAssign = false;
            bool noShadowOnArmOrMonitor = false;

            if (track != nullptr && mtInstance != nullptr && hostedInstance != nullptr) {
                [[maybe_unused]] auto mtRouted = mtInstance->setTarget(track->itemID, true, nullptr, 0);
                mtInstance->setRecordingEnabled(track->itemID, true);
                mtInstance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::on);

                // Even with Musical Typing routed at slot 0, ensureInputDeviceAssigned skips it.
                auto* assignedBeforeHardware = livePc.ensureInputDeviceAssignedForTest(*track);
                noShadowOnAssign = (assignedBeforeHardware != mtInstance);

                // With a non-Musical-Typing MIDI input bound on the same track (disarmed, monitor off),
                // isTrackArmed and isTrackMonitoring read the real input, not Musical Typing, and arming
                // arms the non-Musical-Typing input.
                [[maybe_unused]] auto hwRouted = hostedInstance->setTarget(track->itemID, false, nullptr, 0);
                hostedInstance->setRecordingEnabled(track->itemID, false);
                hostedInstance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);

                const bool armNotShadowed = ! livePc.isTrackArmed(*track);
                const bool monNotShadowed = ! livePc.isTrackMonitoring(*track);
                livePc.setTrackArmed(*track, true);
                const bool armedHosted = livePc.isTrackArmed(*track)
                                         && hostedInstance->isRecordingEnabled(track->itemID);

                noShadowOnArmOrMonitor = armNotShadowed && monNotShadowed && armedHosted;
            }

            // If physical MIDI hardware (e.g. Launchkey) is connected on the test machine, verify
            // ensureInputDeviceAssigned also selects it even when Musical Typing is already targeting the track.
            bool physicalHardwareOk = true;
            if (noShadowOnAssign && noShadowOnArmOrMonitor) {
                ScopedTempDir hwTemp("U4-01-physical-midi");
                te::Engine hwEngine(
                    std::make_unique<ScopedTempPropertyStorage>("KantusU401PhysicalMidi", hwTemp.dir),
                    std::make_unique<te::UIBehaviour>(),
                    nullptr);
                PluginHostManager::registerBuiltInPluginTypes(hwEngine);

                te::test_utilities::EnginePlayer hwPlayer(
                    hwEngine,
                    { .sampleRate = 48000.0, .blockSize = 512, .useMidiDevices = true,
                      .inputChannels = 1, .outputChannels = 2, .inputNames = {}, .outputNames = {} });

                [[maybe_unused]] auto hwVres = hwEngine.getDeviceManager().createVirtualMidiDevice("Musical Typing");
                hwEngine.getDeviceManager().rescanMidiDeviceList();
                pumpMessages(60);
                for (const auto& midiDev : hwEngine.getDeviceManager().getMidiInDevices())
                    if (midiDev != nullptr && ! midiDev->isEnabled())
                        midiDev->setEnabled(true);
                pumpMessages(30);

                auto hwEdit = te::Edit::createSingleTrackEdit(hwEngine);
                ProjectController hwPc(hwEngine, *hwEdit);
                hwPc.setLiveHardwareOpen(true);
                hwEdit->getTransport().ensureContextAllocated();

                auto* hwTrack = hwPc.addMidiTrack("U4-01 Physical Priority");
                te::InputDeviceInstance* hwMtInstance = nullptr;
                te::InputDeviceInstance* hwPhysical = nullptr;
                for (auto* instance : hwEdit->getAllInputDevices()) {
                    if (instance == nullptr)
                        continue;
                    if (instance->getInputDevice().getName() == "Musical Typing")
                        hwMtInstance = instance;
                    else if (instance->getInputDevice().getDeviceType() == te::InputDevice::physicalMidiDevice) {
                        const auto devName = instance->getInputDevice().getName();
                        if (hwPhysical == nullptr || devName.containsIgnoreCase("Launchkey")
                            || devName.containsIgnoreCase("Novation"))
                            hwPhysical = instance;
                    }
                }

                if (hwTrack != nullptr && hwMtInstance != nullptr && hwPhysical != nullptr) {
                    [[maybe_unused]] auto routed = hwMtInstance->setTarget(hwTrack->itemID, true, nullptr, 0);
                    auto* picked = hwPc.ensureInputDeviceAssignedForTest(*hwTrack);
                    hwPc.setTrackArmed(*hwTrack, true);
                    physicalHardwareOk = (picked != hwMtInstance)
                                         && (picked != nullptr)
                                         && (picked->getInputDevice().getDeviceType()
                                             == te::InputDevice::physicalMidiDevice)
                                         && hwPc.isTrackArmed(*hwTrack);
                }

                hwEdit.reset();
                hwEngine.prepareForShutdown([] {});
                pumpMessages(20);
            }

            check("U4-01 Musical Typing never shadows hardware or non-virtual MIDI inputs on arm/monitor",
                  noShadowOnAssign && noShadowOnArmOrMonitor && physicalHardwareOk);

            liveEdit.reset();
            liveEngine.prepareForShutdown([] {});
            pumpMessages(20);
        }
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

    // U4-15: the Software Instrument card title fits without truncation inside its card.
    {
        NewTracksOptions options;
        NewTracksDialog dialog(options, laf, nullptr);
        dialog.setSize(768, 540);
        dialog.resized();

        int instrumentCard = -1;
        for (int i = 0; i < 4; ++i)
            if (dialog.getKindCardKindForTest(i) == NewTracksRequest::Kind::instrument)
                instrumentCard = i;

        const auto lines = dialog.getKindCardTitleLinesForTest(instrumentCard);
        const float maxWidth = (768.0f - norma::core::space::s32 - norma::core::space::s8 * 3.0f) / 4.0f
                               - norma::core::border::width - norma::core::space::s12 * 2.0f;
        const auto font = laf.makeFont(norma::core::text::strong);

        bool linesFit = lines.size() >= 1 && lines.size() <= 2
                        && lines.joinIntoString(" ") == "Software Instrument";
        for (const auto& line : lines)
            linesFit = linesFit && text_fit::widthOf(font, line) <= maxWidth + 0.5f;

        check("U4-15 Software Instrument card title fits without truncation",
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

    // P0-B1: Bounce remembers its choices and starts on the whole song.
    {
        ScopedTempDir temp("P0B1");
        const auto settingsFile = temp.dir.getChildFile("settings.xml");

        {
            BounceDialog first(laf, true, "bars 1 to 4", {}, settingsFile);
            first.selectFormatChoiceForTest("MP3");
            first.selectNormalizeChoiceForTest("Peak, -1 dBTP");
            first.pressBounceForTest();
        }

        BounceDialog restored(laf, true, "bars 1 to 4", {}, settingsFile);
        const auto settings = restored.getSettings();
        const bool ok = restored.getFormatTextForTest() == "MP3"
                        && restored.getNormalizeTextForTest() == "Peak, -1 dBTP"
                        && settings.format == ExportSettings::Format::mp3
                        && settings.normalizePeak
                        && std::abs(settings.peakCeilingDb + 1.0) < 1.0e-9
                        && settings.rangeMode == ExportSettings::RangeMode::wholeSong;
        check("P0-B1 Bounce restores its last choices", ok);

        BounceDialog dialog(laf, true, "bars 9 to 16", {}, temp.dir.getChildFile("range.xml"));
        const bool startsWhole = dialog.getSettings().rangeMode == ExportSettings::RangeMode::wholeSong
                                 && ! dialog.isCycleHintVisibleForTest();
        dialog.setRangeSelection(true);
        const bool cycleShown = dialog.getSettings().rangeMode == ExportSettings::RangeMode::cycle
                                && dialog.isCycleHintVisibleForTest()
                                && dialog.getCycleHintTextForTest()
                                       == "Bounces only the cycle: bars 9 to 16.";
        dialog.setRangeSelection(false);
        const bool hiddenWhole = ! dialog.isCycleHintVisibleForTest()
                                 && dialog.getSettings().rangeMode
                                        == ExportSettings::RangeMode::wholeSong;
        dialog.setCustomRange("1", "4");
        const bool hiddenCustom = ! dialog.isCycleHintVisibleForTest();

        check("P0-B1 Bounce starts on the whole song even with Cycle on", startsWhole);
        check("P0-B1 the cycle line appears only for the Cycle range",
              cycleShown && hiddenWhole && hiddenCustom);
    }

    // P0-B1: the cycle's bar span helper.
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        auto barTime = [&edit](int bar) {
            return edit.tempoSequence.toTime(
                te::tempo::BarsAndBeats{ bar - 1, te::BeatDuration::fromBeats(0.0) });
        };

        edit.getTransport().setLoopRange({ barTime(9), barTime(17) });
        const auto barsNineToSixteen = BounceDialog::cycleBarSpanText(edit);
        edit.getTransport().setLoopRange({ barTime(1), barTime(5) });
        const auto barsOneToFour = BounceDialog::cycleBarSpanText(edit);

        check("P0-B1 the cycle's bar span",
              barsNineToSixteen == "bars 9 to 16" && barsOneToFour == "bars 1 to 4");
    }

    // P0-B2: a saved project bounces into its Bounces folder.
    {
        ScopedTempDir temp("P0B2");
        const auto bundle = temp.dir.getChildFile("Song.kantus");
        bundle.createDirectory();

        const auto suggested = MainComponent::suggestedBounceFile(bundle, ".wav");
        const auto expected = bundle.getChildFile("Bounces").getChildFile("Song.wav");
        const auto unsaved = MainComponent::suggestedBounceFile({}, ".wav");
        const auto unsavedExpected = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                         .getChildFile("Kantus-Bounce.wav");

        check("P0-B2 a saved project bounces into its Bounces folder",
              suggested == expected && unsaved == unsavedExpected);
    }

    // P0-B3: rough mix settings and file name.
    {
        ScopedTempDir temp("P0B3");
        const auto bundle = temp.dir.getChildFile("Song.kantus");
        bundle.createDirectory();
        const auto settings = MainComponent::roughMixSettings();
        const auto time = juce::Time(2026, 11, 17, 9, 5, 0);
        const auto saved = MainComponent::roughMixFile(bundle, time);
        const auto unsaved = MainComponent::roughMixFile({}, time);
        const auto documents = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);

        const bool settingsOk = settings.format == ExportSettings::Format::mp3
                                && settings.mp3BitrateKbps == 320
                                && ! settings.vbr
                                && settings.rangeMode == ExportSettings::RangeMode::wholeSong
                                && settings.normalizePeak
                                && std::abs(settings.peakCeilingDb + 1.0) < 1.0e-9
                                && ! settings.loudnessTargetLufs.has_value()
                                && ! settings.stems
                                && ! settings.dither
                                && settings.ditherMode == ExportSettings::DitherMode::none;
        const bool savedOk = saved
                             == bundle.getChildFile("Bounces")
                                    .getChildFile("Song - Rough Mix 2026-12-17 0905.mp3");
        const bool unsavedOk = unsaved
                               == documents.getChildFile("Kantus Rough Mix 2026-12-17 0905.mp3");

        check("P0-B3 the rough mix is MP3 320, whole song, peak -1 dBTP, into Bounces",
              settingsOk && savedOk && unsavedOk);

        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        const auto& registry = view.getCommandRegistry();
        const auto* spec = registry.find("kantus.file.roughMix");
        const juce::KeyPress expectedKey(
            'B',
            juce::ModifierKeys(juce::ModifierKeys::commandModifier
                               | juce::ModifierKeys::shiftModifier),
            0);
        bool hasKey = false;
        if (spec != nullptr)
            for (const auto& shortcut : spec->shortcuts)
                if (shortcut == expectedKey)
                    hasKey = true;

        check("P0-B3 Ctrl+Shift+B runs the rough mix",
              spec != nullptr && hasKey && ! registry.isPlaceholder("kantus.file.roughMix"));
    }

    // P0-B4: starter and new-project defaults.
    {
        AudioSession s(false);
        auto& edit = s.getEdit();

        auto countInOk = [&edit] {
            return edit.clickTrackEnabled.get()
                   && edit.clickTrackRecordingOnly.get()
                   && edit.getCountInMode() == te::Edit::CountIn::oneBar;
        };
        auto namesOk = [&edit] {
            const auto tracks = te::getAudioTracks(edit);
            return tracks.size() >= 2
                   && tracks[0]->getName() == "Vocals"
                   && tracks[1]->getName() == "Electric Piano";
        };

        const bool starterCountIn = countInOk();
        const bool starterNames = namesOk();
        s.getProjectController().resetToEmptyProject(s.getPluginHostManager());
        const bool emptyCountIn = countInOk();
        const bool emptyNames = namesOk();
        s.getProjectController().resetToStarterDemo(s.getPluginHostManager());
        const bool demoCountIn = countInOk();
        const bool demoNames = namesOk();

        check("P0-B4 a new project counts in one bar and clicks while recording only",
              starterCountIn && emptyCountIn && demoCountIn);
        check("P0-B4 the starter tracks are named Vocals and Electric Piano",
              starterNames && emptyNames && demoNames);
    }

    // P0-B5: reopen-last setting round trip.
    {
        ScopedTempDir temp("P0B5");
        const auto settingsFile = temp.dir.getChildFile("settings.xml");
        const bool defaultOn = startup_settings::reopenLastProject(settingsFile);
        const bool savedOff = startup_settings::setReopenLastProject(settingsFile, false);
        const bool readOff = ! startup_settings::reopenLastProject(settingsFile);
        const bool savedOn = startup_settings::setReopenLastProject(settingsFile, true);
        const bool readOn = startup_settings::reopenLastProject(settingsFile);

        check("P0-B5 reopen-last is on by default and saves",
              defaultOn && savedOff && readOff && savedOn && readOn);
    }

    // P0-B6: the Key row appears only when a key source is assigned.
    {
        ScopedTempDir temp("P0B6");
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController controller(session.getEngine(), edit);
        PluginHostManager host(session.getEngine(),
                               temp.dir.getChildFile("cache.xml"),
                               temp.dir.getChildFile("settings.xml"));
        auto* toneTrack = controller.addAudioTrack("P0-B6 Tone");
        auto* keyTrack = controller.addAudioTrack("P0-B6 Key");
        const bool setup = toneTrack != nullptr && keyTrack != nullptr
                           && host.insertBuiltInOnTrack(*toneTrack,
                                                        ChannelDynamicsPlugin::xmlTypeName)
                                  != nullptr;
        bool ok = false;

        if (setup) {
            ChannelStripComponent strip(edit, host, controller, laf, false);
            strip.setTrack(toneTrack);
            strip.setBounds(0, 0, 180, 780);
            strip.resized();

            const auto unassigned = strip.computeLayoutForTest({ 0, 0, 180, 780 });
            const bool noRowBefore = unassigned.keyRect.isEmpty()
                                     && strip.getSidechainBoundsForTest().isEmpty()
                                     && ! strip.hasSidechainRowForTest();

            strip.selectSidechainSourceForTest(keyTrack->itemID.toString(), false);
            strip.setBounds(0, 0, 180, 780);
            strip.resized();

            const auto assigned = strip.computeLayoutForTest({ 0, 0, 180, 780 });
            const bool rowAfter = ! assigned.keyRect.isEmpty()
                                  && ! strip.getSidechainBoundsForTest().isEmpty()
                                  && strip.hasSidechainRowForTest()
                                  && strip.getSidechainLabelForTest() == "Key: P0-B6 Key";
            const bool layoutChanged = assigned.keyRect != unassigned.keyRect
                                       && assigned.outputRect != unassigned.outputRect;

            strip.clearSidechainSourceForTest();
            strip.setBounds(0, 0, 180, 780);
            strip.resized();

            const auto cleared = strip.computeLayoutForTest({ 0, 0, 180, 780 });
            const bool rowGone = cleared.keyRect.isEmpty() && ! strip.hasSidechainRowForTest();

            ok = noRowBefore && rowAfter && layoutChanged && rowGone;
        }

        check("P0-B6 a strip with an unassigned key input has no Key row", ok);
    }

    // P0-F1: Three MIDI FX move under More MIDI FX with their ids intact.
    {
        ScopedTempDir temp("P0F1");
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController controller(session.getEngine(), edit);
        PluginHostManager host(session.getEngine(),
                               temp.dir.getChildFile("cache.xml"),
                               temp.dir.getChildFile("settings.xml"));
        auto* midiTrack = controller.addMidiTrack("P0-F1 MIDI");
        bool ok = midiTrack != nullptr;

        if (ok) {
            ChannelStripComponent strip(edit, host, controller, laf, false);
            strip.setTrack(midiTrack);
            const auto fxMenu = strip.buildFxListMenuForTests(juce::Array<juce::PluginDescription>{});
            const juce::PopupMenu* addMenu = nullptr;
            {
                juce::PopupMenu::MenuItemIterator it(fxMenu, false);
                while (it.next()) {
                    const auto& item = it.getItem();
                    if (item.text == "Add" && item.subMenu != nullptr)
                        addMenu = item.subMenu.get();
                }
            }
            const juce::PopupMenu* midiFxMenu = nullptr;
            if (addMenu != nullptr) {
                juce::PopupMenu::MenuItemIterator it(*addMenu, false);
                while (it.next()) {
                    const auto& item = it.getItem();
                    if (item.text == "MIDI FX" && item.subMenu != nullptr)
                        midiFxMenu = item.subMenu.get();
                }
            }

            juce::StringArray topNames, topIds, moreNames, moreIds;
            bool separatorBeforeMore = false;
            const juce::PopupMenu* moreMenu = nullptr;
            if (midiFxMenu != nullptr) {
                juce::PopupMenu::MenuItemIterator it(*midiFxMenu, false);
                bool sawSeparator = false;
                while (it.next()) {
                    const auto& item = it.getItem();
                    if (item.isSeparator) {
                        sawSeparator = true;
                        continue;
                    }
                    if (item.text == "More MIDI FX" && item.subMenu != nullptr) {
                        separatorBeforeMore = sawSeparator;
                        moreMenu = item.subMenu.get();
                        topNames.add(item.text);
                        continue;
                    }
                    topNames.add(item.text);
                    topIds.add(juce::String(item.itemID));
                    sawSeparator = false;
                }
            }

            bool moreIdsOk = false;
            if (moreMenu != nullptr) {
                juce::PopupMenu::MenuItemIterator it(*moreMenu, false);
                while (it.next()) {
                    const auto& item = it.getItem();
                    if (item.isSeparator)
                        continue;
                    moreNames.add(item.text);
                    moreIds.add(juce::String(item.itemID));
                }
                moreIdsOk = moreNames.size() == 3
                            && moreNames[0] == "MIDI Transposer" && moreIds[0] == "472"
                            && moreNames[1] == "Note Repeater" && moreIds[1] == "473"
                            && moreNames[2] == "Randomizer" && moreIds[2] == "474";
            }

            const bool topOk = topNames.size() == 6
                               && topNames[0] == "Arpeggiator" && topIds[0] == "470"
                               && topNames[1] == "Chord Trigger" && topIds[1] == "471"
                               && topNames[2] == "Velocity Processor" && topIds[2] == "475"
                               && topNames[3] == "Modifier" && topIds[3] == "476"
                               && topNames[4] == "Modulator" && topIds[4] == "477"
                               && topNames[5] == "More MIDI FX"
                               && topIds.size() == 5
                               && separatorBeforeMore
                               && ! topNames.contains("MIDI Transposer")
                               && ! topNames.contains("Note Repeater")
                               && ! topNames.contains("Randomizer");
            ok = topOk && moreIdsOk;
        }

        check("P0-F1 the MIDI FX menu keeps Arpeggiator and Chord Trigger on top and moves three into More MIDI FX", ok);
    }

    // P0-F2: Edit Pattern Region leaves the Edit menu but stays a bound command.
    {
        const auto definitions = menus::buildMainMenu();
        bool editHasPattern = false;
        for (const auto& menu : definitions) {
            if (menu.title != "Edit")
                continue;
            for (const auto& entry : menu.entries)
                if (entry.kind == menus::EntryKind::command
                    && entry.commandId == "kantus.pattern.edit")
                    editHasPattern = true;
        }

        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        const auto& registry = view.getCommandRegistry();
        const bool commandStays = registry.find("kantus.pattern.edit") != nullptr
                                  && ! registry.isPlaceholder("kantus.pattern.edit");
        check("P0-F2 Edit Pattern Region is off the Edit menu and still a command",
              ! editHasPattern && commandStays);
    }

    // P0-F3: Review comments are off by default and the host and pins obey it.
    {
        ScopedTempDir temp("P0F3A");
        const auto settingsFile = temp.dir.getChildFile("settings.xml");
        const bool defaultOff = ! review_comments::isShown(settingsFile);

        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController controller(session.getEngine(), edit);
        RightPaneHost host(edit, controller, laf);
        host.setReviewCommentsShown(false);
        host.openPane(RightPaneHost::Pane::notes);
        const bool hostStaysClosed = host.getActivePane() != RightPaneHost::Pane::notes
                                     && RightPaneHost::StateStore::read(edit).active
                                            != RightPaneHost::Pane::notes;

        const auto commentsPath = temp.dir.getChildFile("comments.jsonl");
        const auto previousOverride = CommentStore::getOverridePathForTests();
        CommentStore::setOverridePathForTests(commentsPath);
        CommentStore store(edit, commentsPath);
        CommentStore::Anchor anchor;
        anchor.kind = "timeline";
        anchor.startBeat = 1.0;
        anchor.endBeat = 2.0;
        const bool added = store.add("One saved comment", "Owner", anchor).isNotEmpty();

        ArrangeTimelineComponent timeline(edit, controller, laf);
        timeline.setCommentPinsShown(false);
        timeline.refreshComments();
        const bool noPins = timeline.getCommentPinCount() == 0;
        timeline.setCommentPinsShown(true);
        const bool pinsShown = timeline.getCommentPinCount() == 1;
        CommentStore::setOverridePathForTests(previousOverride);

        check("P0-F3 review comments are hidden by default",
              defaultOff && hostStaysClosed && added && noPins && pinsShown);
    }

    // P0-F3: The review-comments setting round-trips and turns the UI back on.
    {
        ScopedTempDir temp("P0F3B");
        const auto settingsFile = temp.dir.getChildFile("settings.xml");
        const bool defaultOff = ! review_comments::isShown(settingsFile);
        const bool savedOn = review_comments::setShown(settingsFile, true);
        const bool readOn = review_comments::isShown(settingsFile);
        const bool savedOff = review_comments::setShown(settingsFile, false);
        const bool readOff = ! review_comments::isShown(settingsFile);
        const bool savedAgain = review_comments::setShown(settingsFile, true);

        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController controller(session.getEngine(), edit);
        RightPaneHost host(edit, controller, laf);
        host.setReviewCommentsShown(false);
        host.openPane(RightPaneHost::Pane::notes);
        const bool closedWhileOff = host.getActivePane() != RightPaneHost::Pane::notes;
        host.setReviewCommentsShown(true);
        host.openPane(RightPaneHost::Pane::notes);
        const bool opensWhenOn = host.getActivePane() == RightPaneHost::Pane::notes
                                 && host.isVisible();

        check("P0-F3 the setting saves and turns the comment UI back on",
              defaultOff && savedOn && readOn && savedOff && readOff && savedAgain
                  && closedWhileOff && opensWhenOn);
    }

    // P0-F3: A project with saved comments opens unchanged and names them.
    {
        ScopedTempDir temp("P0F3C");
        const auto settingsFile = temp.dir.getChildFile("settings.xml");
        const auto previousSettings = ui_settings::file();
        const auto previousOverride = CommentStore::getOverridePathForTests();
        ui_settings::setFileOverrideForTest(settingsFile);
        CommentStore::setOverridePathForTests({});

        bool ok = false;
        {
            const auto bundle = temp.dir.getChildFile("CommentsProject.kantus");
            auto sourceEdit = te::Edit::createSingleTrackEdit(session.getEngine());
            ProjectController sourceController(session.getEngine(), *sourceEdit);
            const bool saved = sourceController.saveProjectBundle(bundle);
            const auto commentsFile = bundle.getChildFile("comments.jsonl");
            bool commentsWritten = false;
            if (saved) {
                CommentStore store(*sourceEdit, commentsFile);
                CommentStore::Anchor anchor;
                anchor.kind = "timeline";
                anchor.startBeat = 1.0;
                anchor.endBeat = 2.0;
                const auto firstId = store.add("First saved comment", "Owner", anchor);
                const auto secondId = store.add("Second saved comment", "Owner", anchor);
                commentsWritten = firstId.isNotEmpty() && secondId.isNotEmpty()
                                  && commentsFile.existsAsFile();
            }

            if (commentsWritten) {
                juce::MemoryBlock before;
                const bool readBefore = commentsFile.loadFileAsData(before);

                AudioSession openedSession(false);
                MainComponent view(openedSession);
                view.setHeadlessDialogMode(true);
                const bool opened = view.openProjectFileForTest(bundle);

                juce::MemoryBlock after;
                const bool readAfter = commentsFile.loadFileAsData(after);
                const auto expected = "2 saved comments are hidden. View > Show Review Comments shows them.";
                ok = opened && readBefore && readAfter && before == after
                     && view.getLastNoticeForTest().contains(expected);
            }
        }

        CommentStore::setOverridePathForTests(previousOverride);
        ui_settings::setFileOverrideForTest(previousSettings);

        check("P0-F3 a project with saved comments opens unchanged and names them", ok);
    }
}

} // namespace kantus::tests
