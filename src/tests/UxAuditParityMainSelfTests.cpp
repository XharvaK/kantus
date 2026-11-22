#include "tests/UxAuditParityMainSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/PluginHostManager.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace kantus::tests {

int runUxAuditParityMainSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    NormaLookAndFeel laf;
    auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
    auto& edit = *editPtr;
    edit.getUndoManager().clearUndoHistory();

    PluginHostManager host(session.getEngine());
    ProjectController pc(session.getEngine(), edit);

    // 1. A double-clicked strip name renames the track in place, as one Rename Track undo step
    {
        auto* track = pc.addAudioTrack("Parity Rename Before");
        bool ok = (track != nullptr);
        if (ok) {
            edit.getUndoManager().clearUndoHistory();

            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 160, 640);

            strip.beginRenameForTest();
            strip.setRenameTextForTest("Parity Renamed");
            const bool editing = strip.isRenamingForTest();
            strip.commitRenameForTest();

            const bool renamed = track->getName() == "Parity Renamed";
            const bool labelled = edit.getUndoManager().getUndoDescription() == "Rename Track";
            edit.getUndoManager().undo();
            const bool reverted = track->getName() == "Parity Rename Before";

            ok = editing && renamed && labelled && reverted && !strip.isRenamingForTest();
        }
        report("UX audit parity main: strip rename commits with one Rename Track undo step", ok);
    }

    // 2. Escape cancels an in-place rename and leaves the track and the undo history alone
    {
        auto* track = pc.addAudioTrack("Parity Escape");
        bool ok = (track != nullptr);
        if (ok) {
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 160, 640);

            const auto undoBefore = edit.getUndoManager().getUndoDescription();
            strip.beginRenameForTest();
            strip.setRenameTextForTest("Parity Escape Typed");
            strip.cancelRenameForTest();

            ok = !strip.isRenamingForTest()
                 && track->getName() == "Parity Escape"
                 && edit.getUndoManager().getUndoDescription() == undoBefore;
        }
        report("UX audit parity main: Escape cancels a strip rename", ok);
    }

    // 3. Empty text keeps the name
    {
        auto* track = pc.addAudioTrack("Parity Empty");
        bool ok = (track != nullptr);
        if (ok) {
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 160, 640);

            const auto undoBefore = edit.getUndoManager().getUndoDescription();
            strip.beginRenameForTest();
            strip.setRenameTextForTest("   ");
            strip.commitRenameForTest();

            ok = !strip.isRenamingForTest()
                 && track->getName() == "Parity Empty"
                 && edit.getUndoManager().getUndoDescription() == undoBefore;
        }
        report("UX audit parity main: empty strip rename text keeps the name", ok);
    }

    // 4. The master strip is not renamable
    {
        ChannelStripComponent master(edit, host, pc, laf, true);
        master.setBounds(0, 0, 160, 640);
        master.beginRenameForTest();
        report("UX audit parity main: the master strip cannot be renamed", !master.isRenamingForTest());
    }

    // 5. Search FX lists the matches for a query and opens no modal window
    {
        auto* track = pc.addAudioTrack("Parity Search");
        bool ok = (track != nullptr);
        if (ok) {
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 160, 640);

            ok = !strip.buildSearchFxMatchesForTest("comp").isEmpty()
                 && strip.buildSearchFxMatchesForTest("zz no such effect qq").isEmpty();

            strip.setDialogsSuppressedForTest(true);
            const int windowsBefore = juce::TopLevelWindow::getNumTopLevelWindows();
            strip.openSearchFxForTest();
            ok = ok && strip.getSuppressedSearchFxCountForTest() == 1
                 && juce::TopLevelWindow::getNumTopLevelWindows() == windowsBefore;
        }
        report("UX audit parity main: Search FX lists matches and opens no alert window", ok);
    }

    // 6. Record Settings, headless: a dialog request is recorded and no window opens
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.clearDialogRequests();

        const int windowsBefore = juce::TopLevelWindow::getNumTopLevelWindows();
        view.getCommandRegistry().invoke("kantus.record.settings");
        report("UX audit parity main: headless Record Settings records a request and opens no window",
               view.hasDialogRequest("kantus.record.settings")
               && juce::TopLevelWindow::getNumTopLevelWindows() == windowsBefore);
    }

    // 7. Record Settings applies each change at once, with no OK button, and restores what it read
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);

        auto& sessionController = session.getProjectController();
        const bool replaceBefore = session.isReplaceRecording();
        const auto overlapBefore = sessionController.getOverlapAudioMode();
        const auto countInBefore = session.getCountInMode();

        // Item indices as the panel lists them: Replace is 0 Off or 1 On; overlap is 0 Take Folder,
        // 1 Replace, 2 New Track; count-in is 0 Off, 1 to 6 bars, 7 one beat, 8 two beats.
        const int overlapIndex = overlapBefore == ProjectController::OverlapRecordingMode::replace ? 1
                                 : overlapBefore == ProjectController::OverlapRecordingMode::newTrack ? 2
                                 : 0;
        const int countInIndex = countInBefore.kind == RecordController::CountInMode::Kind::bars
                                     ? juce::jlimit(1, 6, countInBefore.bars)
                                 : countInBefore.kind == RecordController::CountInMode::Kind::beats
                                     ? (countInBefore.beats >= 2 ? 8 : 7)
                                     : 0;

        view.applyRecordSetting("replace", replaceBefore ? 0 : 1);
        const bool replaceApplied = session.isReplaceRecording() != replaceBefore;

        view.applyRecordSetting("audioOverlap", 2);
        const bool overlapApplied
            = sessionController.getOverlapAudioMode() == ProjectController::OverlapRecordingMode::newTrack;

        view.applyRecordSetting("countIn", 2);
        const auto countIn = session.getCountInMode();
        const bool countInApplied = countIn.kind == RecordController::CountInMode::Kind::bars
                                    && countIn.bars == 2;

        view.applyRecordSetting("replace", replaceBefore ? 1 : 0);
        view.applyRecordSetting("audioOverlap", overlapIndex);
        view.applyRecordSetting("countIn", countInIndex);

        report("UX audit parity main: Record Settings applies Replace, overlap and count-in at once",
               replaceApplied && overlapApplied && countInApplied
               && sessionController.getOverlapAudioMode() == overlapBefore
               && session.isReplaceRecording() == replaceBefore);
    }

    return failures;
}

} // namespace kantus::tests
