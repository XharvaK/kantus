#include "tests/UxAuditParityMainSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/PluginHostManager.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

juce::MouseEvent makeSearchFxMouseEvent(juce::Component& target, juce::Point<float> position)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), position,
                            juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            &target, &target, now, position, now, 1, false);
}

int searchFxPx(float value)
{
    return static_cast<int>(std::lround(value));
}

bool writeImportWav(const juce::File& file)
{
    juce::AudioBuffer<float> audio(1, 24000);
    for (int i = 0; i < audio.getNumSamples(); ++i)
        audio.setSample(0, i, 0.25f * std::sin(0.05f * static_cast<float>(i)));

    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (stream == nullptr)
        return false;
    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions {}
                                                     .withSampleRate(48000.0)
                                                     .withNumChannels(1)
                                                     .withBitsPerSample(16));
    return writer != nullptr && writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
}

juce::TextEditor* findSearchFxEditor(juce::Component& panel)
{
    for (auto* child : panel.getChildren())
        if (auto* editor = dynamic_cast<juce::TextEditor*>(child))
            return editor;

    return nullptr;
}

} // namespace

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

            ok = !strip.buildSearchFxMatchesForTest("studio").isEmpty()
                 && strip.buildSearchFxMatchesForTest("zz no such effect qq").isEmpty();

            strip.setDialogsSuppressedForTest(true);
            const int windowsBefore = juce::TopLevelWindow::getNumTopLevelWindows();
            strip.openSearchFxForTest();
            ok = ok && strip.getSuppressedSearchFxCountForTest() == 1
                 && juce::TopLevelWindow::getNumTopLevelWindows() == windowsBefore;
        }
        report("UX audit parity main: Search FX lists matches and opens no alert window", ok);
    }

    // Audit 32 card 7.11: a click on the second Search FX row inserts that row, not the top match;
    // Down then Return inserts the second row too.
    {
        const auto matches = [&] {
            auto* track = pc.addAudioTrack("Parity Search Rows");
            juce::StringArray names;

            if (track != nullptr) {
                ChannelStripComponent strip(edit, host, pc, laf, false);
                strip.setTrack(track);
                names = strip.buildSearchFxMatchesForTest("studio");
            }

            return names;
        }();

        bool ok = matches.size() >= 2;

        if (ok) {
            auto runPanel = [&](ChannelStripComponent& strip, bool useClick, bool& rowHandled) {
                auto panel = strip.createSearchFxPanelForTest();
                auto* editor = panel != nullptr ? findSearchFxEditor(*panel) : nullptr;

                if (editor == nullptr)
                    return false;

                editor->setText("studio");
                juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
                rowHandled = false;

                if (useClick) {
                    const int rowH = searchFxPx(norma::core::size::controlSm);
                    const int listTop = searchFxPx(norma::core::space::s8)
                                        + searchFxPx(norma::core::size::controlMd)
                                        + searchFxPx(norma::core::space::s4);
                    const juce::Point<float> secondRow(10.0f,
                                                       static_cast<float>(listTop + rowH + rowH / 2));

                    panel->mouseMove(makeSearchFxMouseEvent(*panel, secondRow));
                    panel->mouseDown(makeSearchFxMouseEvent(*panel, secondRow));
                    rowHandled = true;
                } else if (auto* listener = dynamic_cast<juce::KeyListener*>(panel.get())) {
                    const bool downUsed = listener->keyPressed(juce::KeyPress(juce::KeyPress::downKey),
                                                               editor);
                    const bool returnUsed = listener->keyPressed(juce::KeyPress(juce::KeyPress::returnKey),
                                                                 editor);
                    rowHandled = downUsed && returnUsed;
                }

                return true;
            };

            auto* clickTrack = pc.addAudioTrack("Parity Search Click");
            auto* keyTrack = pc.addAudioTrack("Parity Search Keys");
            ok = clickTrack != nullptr && keyTrack != nullptr;

            if (ok) {
                ChannelStripComponent clickComponent(edit, host, pc, laf, false);
                clickComponent.setTrack(clickTrack);
                clickComponent.setBounds(0, 0, 160, 640);
                clickComponent.onNotice = [](const juce::String&) {};

                bool clickHandled = false;
                const bool clickPanel = runPanel(clickComponent, true, clickHandled);
                const auto clicked = clickComponent.collectInsertEffectsForTest();
                const bool clickedSecond = clickHandled && clicked.size() == 1
                                           && clicked.front()->getDisplayName() == matches[1];

                ChannelStripComponent keyComponent(edit, host, pc, laf, false);
                keyComponent.setTrack(keyTrack);
                keyComponent.setBounds(0, 0, 160, 640);
                keyComponent.onNotice = [](const juce::String&) {};

                bool keyHandled = false;
                const bool keyPanel = runPanel(keyComponent, false, keyHandled);
                const auto keyed = keyComponent.collectInsertEffectsForTest();
                const bool keyedSecond = keyHandled && keyed.size() == 1
                                         && keyed.front()->getDisplayName() == matches[1];

                ok = clickPanel && clickedSecond && keyPanel && keyedSecond;
            }
        }

        report("Audit32 7.11: a Search FX click and Down then Return insert the second row", ok);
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

    // File > Import: an empty selected track takes the file at the playhead; otherwise it gets a track.
    {
        auto& songEdit = session.getEdit();
        auto& song = session.getProjectController();
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("kantus-import-" + juce::Uuid().toString());
        const auto wav = folder.getChildFile("Riff.wav");
        bool ok = folder.createDirectory().wasOk() && writeImportWav(wav);

        auto* keys = song.addMidiTrack("Import Keys");
        auto* target = song.addAudioTrack("Import Here");
        ok = ok && keys != nullptr && target != nullptr
             && keys->insertMIDIClip("Notes", { te::TimePosition(), te::TimePosition::fromSeconds(1.0) }, nullptr)
                    != nullptr;

        if (ok) {
            MainComponent view(session);
            view.setHeadlessDialogMode(true);
            view.setSize(1440, 900);
            songEdit.getTransport().setPosition(
                songEdit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0)));
            view.selectTrackForTest(te::getAudioTracks(songEdit).indexOf(target));

            const int tracksBefore = te::getAudioTracks(songEdit).size();
            view.importFilesForTest({ wav.getFullPathName() });
            const bool onTarget = target->getClips().size() == 1
                                  && std::abs(target->getClips()[0]->getStartBeat().inBeats() - 4.0) < 1.0e-3
                                  && te::getAudioTracks(songEdit).size() == tracksBefore;

            view.selectTrackForTest(te::getAudioTracks(songEdit).indexOf(target));
            view.importFilesForTest({ wav.getFullPathName() });
            const auto after = te::getAudioTracks(songEdit);
            const bool onNewTrack = target->getClips().size() == 1 && after.size() == tracksBefore + 1;

            report("UX audit parity main: Import fills an empty selected track at the playhead", onTarget);
            report("UX audit parity main: Import never covers a region, it adds a track", onNewTrack);

            if (after.size() > tracksBefore)
                song.deleteTrack(*after.getLast());

            const auto& registry = view.getCommandRegistry();
            bool bound = true;
            for (const char* id : { "kantus.file.import", "kantus.komites.newPlayer", "kantus.auris.ask",
                                    "kantus.auris.settings" })
                bound = bound && registry.find(id) != nullptr && ! registry.isPlaceholder(id);
            report("UX audit parity main: Import, New Player, Ask Auris and Auris Settings are wired",
                   bound && registry.shortcutText("kantus.auris.ask") == "Ctrl+Space");
        } else {
            report("UX audit parity main: Import could set up its song", false);
        }

        if (target != nullptr)
            song.deleteTrack(*target);
        if (keys != nullptr)
            song.deleteTrack(*keys);
        folder.deleteRecursively();
    }

    return failures;
}

} // namespace kantus::tests
