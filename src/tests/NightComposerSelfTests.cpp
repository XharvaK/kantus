#include "tests/NightComposerSelfTests.h"

#include "engine/AgentBridgeClient.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"
#include "engine/RenderThreading.h"
#include "engine/StemSeparation.h"
#include "engine/UndoScope.h"
#include "ui/ComposerComponent.h"
#include "ui/HumToBandDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/StemSeparationWindow.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

void paintOffscreen (juce::Component& component, int width, int height)
{
    juce::Image image (juce::Image::ARGB, width, height, true, juce::SoftwareImageType());
    juce::Graphics graphics (image);
    component.paintEntireComponent (graphics, true);
}

bool pumpUntil (const std::function<bool()>& predicate, int timeoutMs = 10000)
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    const double deadline = juce::Time::getMillisecondCounterHiRes() + timeoutMs;

    while (! predicate() && juce::Time::getMillisecondCounterHiRes() < deadline)
    {
        if (mm != nullptr)
            mm->runDispatchLoopUntil (5);
        else
            juce::Thread::sleep (5);
    }

    return predicate();
}

bool writeToneWav (const juce::File& file, double seconds, double sampleRate = 44100.0)
{
    juce::WavAudioFormat wav;
    file.deleteFile();
    auto stream = std::make_unique<juce::FileOutputStream> (file);

    if (! stream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> output (std::move (stream));
    std::unique_ptr<juce::AudioFormatWriter> writer (
        wav.createWriterFor (output, juce::AudioFormatWriterOptions()
                                         .withSampleRate (sampleRate)
                                         .withNumChannels (1)
                                         .withBitsPerSample (16)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int> (seconds * sampleRate);
    juce::AudioBuffer<float> buffer (1, samples);

    for (int i = 0; i < samples; ++i)
        buffer.setSample (0, i,
                          0.1f * std::sin (juce::MathConstants<float>::twoPi * 440.0f
                                           * static_cast<float> (i) / static_cast<float> (sampleRate)));

    return writer->writeFromAudioSampleBuffer (buffer, 0, samples);
}

juce::MouseEvent makeMouseEvent (juce::Component& target, juce::Point<int> position)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(),
                             position.toFloat(), {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                             &target, &target, now, position.toFloat(), now, 1, false);
}

class NightScriptedTransport final : public StemSeparationClient::SidecarTransport
{
public:
    explicit NightScriptedTransport (std::string linesToRead) : lines (std::move (linesToRead)) {}

    bool begin (const juce::StringArray&, juce::String*) override { return true; }
    bool writeText (const juce::String&) override { return true; }

    int readBytes (char* destination, int maxBytes) override
    {
        const juce::ScopedLock sl (lock);

        if (position >= lines.size())
            return -1;

        const auto count = juce::jmin (static_cast<std::size_t> (maxBytes),
                                       lines.size() - position);
        std::memcpy (destination, lines.data() + position, count);
        position += count;
        return static_cast<int> (count);
    }

    int readErrorBytes (char*, int) override { return -1; }
    bool isProcessAlive() const override { return true; }
    void stop (bool) override {}

private:
    std::string lines;
    std::size_t position = 0;
    juce::CriticalSection lock;
};

AgentBridgeEvent deltaEvent (const juce::String& text)
{
    AgentBridgeEvent event;
    event.kind = "delta";
    event.text = text;
    return event;
}

} // namespace

void runNightComposerSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    std::unique_ptr<juce::ScopedJuceInitialiser_GUI> initialiser;

    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr)
        initialiser = std::make_unique<juce::ScopedJuceInitialiser_GUI>();

    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    NormaLookAndFeel laf;

    const auto tempRoot = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("KantusNightComposer_" + juce::String (juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();

    const auto toneWav = tempRoot.getChildFile ("night_tone.wav");
    const bool toneWritten = writeToneWav (toneWav, 1.0, 44100.0);
    te::AudioTrack* sharedTrack = nullptr;
    te::WaveAudioClip* sharedClip = nullptr;

    if (toneWritten)
    {
        sharedTrack = controller.addAudioTrack ("Night Composer Tone");

        if (sharedTrack != nullptr)
        {
            if (auto* clip = controller.importAudioFile (*sharedTrack, toneWav, 0.0))
                sharedClip = dynamic_cast<te::WaveAudioClip*> (clip);
        }
    }

    session.flushPendingDocumentChanges();

    // A clean edit for the stem worker tests: earlier suites can leave clips whose
    // source files were in temp folders that no longer exist.
    std::unique_ptr<te::Edit> stemEditHolder;
    std::unique_ptr<ProjectController> stemController;
    bool stemReady = false;

    if (toneWritten)
    {
        stemEditHolder = te::Edit::createSingleTrackEdit (session.getEngine());
        if (stemEditHolder != nullptr)
        {
            stemController = std::make_unique<ProjectController> (session.getEngine(), *stemEditHolder);
            auto* stemTrack = stemController->addAudioTrack ("Night Stem Tone");
            if (stemTrack != nullptr)
                stemReady = stemController->importAudioFile (*stemTrack, toneWav, 0.0) != nullptr;
            stemEditHolder->getUndoManager().clearUndoHistory();
        }
    }

    //==========================================================================
    // U4-05: ask card keys work when the composer owns the keyboard
    //==========================================================================
    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        composer.setMode (ComposerComponent::Mode::readWrite, false);
        composer.openAskCardForTest ("Change the tempo of the session?",
                                     { "Allow once", "Always allow", "Deny" });

        const bool consumedBeforeGate = composer.keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
        const bool openBeforeGate = composer.isAskCardOpenForTest();

        juce::Thread::sleep (650);

        const bool consumedEnter = composer.keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
        const bool closedByEnter = ! composer.isAskCardOpenForTest();
        const bool enterPickedFirst = composer.getLastAskAnswerForTest() == "Allow once";
        const bool modeStillRw = composer.getModePillTextForTest() == "RW";

        check ("U4-05 Enter answers the ask card without changing the mode",
               consumedBeforeGate && openBeforeGate && consumedEnter && closedByEnter
                   && enterPickedFirst && modeStillRw);

        composer.openAskCardForTest ("Pick one", { "First", "Second", "Third" });
        juce::Thread::sleep (650);
        const bool consumedDigit = composer.keyPressed (juce::KeyPress ('2', juce::ModifierKeys::noModifiers, '2'));
        const bool digitPickedSecond = ! composer.isAskCardOpenForTest()
                                       && composer.getLastAskAnswerForTest() == "Second";

        composer.openAskCardForTest ("Deny me", { "First", "Second" });
        const bool consumedEscape = composer.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        const bool escapeDenied = ! composer.isAskCardOpenForTest()
                                  && composer.getLastAskAnswerForTest() == "Deny";

        check ("U4-05 digits pick an ask option and Escape denies",
               consumedDigit && digitPickedSecond && consumedEscape && escapeDenied);
    }

    //==========================================================================
    // U4-06: no timer transcript repaint without a working card; clip skip
    //==========================================================================
    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        composer.handleBridgeEventForTest (deltaEvent ("streamed words"));
        composer.runTimerTickForTest();
        composerTranscriptCounters() = ComposerTranscriptCounters {};

        for (int i = 0; i < 12; ++i)
            composer.runTimerTickForTest();

        const auto& counters = composerTranscriptCounters();
        check ("U4-06 a running turn with a streaming item causes no timer transcript repaint",
               composer.isTurnRunningForTest() && counters.transcriptTimerRepaints == 0
                   && counters.transcriptWorkingCardRepaints == 0);
    }

    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        AgentBridgeEvent status;
        status.kind = "status";
        status.text = "thinking";
        composer.handleBridgeEventForTest (status);
        composerTranscriptCounters() = ComposerTranscriptCounters {};

        for (int i = 0; i < 6; ++i)
            composer.runTimerTickForTest();

        const auto& counters = composerTranscriptCounters();
        check ("U4-06 a visible working card repaints only its bounds on the timer",
               ! composer.getWorkingCardRectForTest().isEmpty()
                   && counters.transcriptTimerRepaints == 2
                   && counters.transcriptWorkingCardRepaints == 2);
    }

    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);

        for (int i = 0; i < 40; ++i)
            composer.appendUserMessageForTest ("Message " + juce::String (i)
                                               + ": tighten the low end and keep the vocal clear.");

        paintOffscreen (composer, 380, 640);
        composerTranscriptCounters() = ComposerTranscriptCounters {};
        paintOffscreen (composer, 380, 640);

        const int painted = composerTranscriptCounters().paintedItems;
        check ("U4-06 a long transcript paints only the items in the viewport clip",
               painted > 0 && painted < 40);
    }

    //==========================================================================
    // U4-07: a 100 KB paste stops measuring at the row cap
    //==========================================================================
    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);

        juce::String big;
        while (big.length() < 103000)
            big << "The quick brown fox jumps over the lazy dog and keeps running on.\n";

        composer.setDraftTextForTest (big);
        const double startMs = juce::Time::getMillisecondCounterHiRes();
        const int rows = composer.measureEditorRowsForTest();
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;

        check ("U4-07 a 100 KB paste measures in under 50 ms ("
                   + juce::String (juce::roundToInt (elapsedMs)) + " ms, rows " + juce::String (rows) + ")",
               rows == 7 && elapsedMs < 50.0);
    }

    //==========================================================================
    // U4-12: offline send and retry do not start a turn
    //==========================================================================
    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        composer.setDraftTextForTest ("hello agent");
        composer.sendCurrentDraftForTest();

        const bool sendOfflineOk = composer.getBannerTextForTest() == "The agent is not connected."
                                   && ! composer.isTurnRunningForTest()
                                   && composer.getDraftTextForTest() == "hello agent"
                                   && composer.getMessageCountForTest() == 0;

        composer.setLastPromptForTest ("previous prompt");
        composer.retryLastPrompt();

        const bool retryOfflineOk = composer.getBannerTextForTest() == "The agent is not connected."
                                    && ! composer.isTurnRunningForTest()
                                    && composer.getMessageCountForTest() == 0;

        check ("U4-12 sending or retrying offline shows the banner and starts no turn",
               sendOfflineOk && retryOfflineOk);
    }

    //==========================================================================
    // U4-14: banner and ask-card hover repaints follow the mouse
    //==========================================================================
    {
        AgentBridgeClient bridge;
        ComposerComponent composer (bridge, laf);
        composer.setSize (380, 640);
        composer.notifyWriteBlockedInReadOnly ("edit");

        const auto actionRect = composer.getBannerActionRectForTest();
        composerTranscriptCounters() = ComposerTranscriptCounters {};

        if (! actionRect.isEmpty())
        {
            const auto point = actionRect.getCentre();
            composer.mouseMove (makeMouseEvent (composer, point));
            composer.mouseMove (makeMouseEvent (composer, point));
        }

        const int afterBannerHover = composerTranscriptCounters().hoverRepaints;
        const bool bannerHovered = composer.getHoveredControlForTest() == 1;

        composer.mouseMove (makeMouseEvent (composer, { 2, 2 }));
        const bool leftBanner = composer.getHoveredControlForTest() == 0;

        composer.openAskCardForTest ("Pick one", { "First", "Second" });
        composerTranscriptCounters() = ComposerTranscriptCounters {};
        const auto option0 = composer.getAskOptionRectForTest (0);
        const auto option1 = composer.getAskOptionRectForTest (1);

        if (! option0.isEmpty() && ! option1.isEmpty())
        {
            composer.mouseMove (makeMouseEvent (composer, option0.getCentre()));
            composer.mouseMove (makeMouseEvent (composer, option1.getCentre()));
            composer.mouseExit (makeMouseEvent (composer, { 2, 2 }));
        }

        const int askHoverMoves = composerTranscriptCounters().hoverRepaints;
        const bool askHoverCleared = composer.getHoveredControlForTest() == 0;

        check ("U4-14 banner and ask card hover repaints follow the mouse",
               ! actionRect.isEmpty() && afterBannerHover == 1 && bannerHovered && leftBanner
                   && ! option0.isEmpty() && ! option1.isEmpty() && askHoverMoves == 3
                   && askHoverCleared);
    }

    //==========================================================================
    // U4-09: one stem client is reused across jobs and window closes
    //==========================================================================
    if (sharedTrack != nullptr)
    {
        const auto stemDir = tempRoot.getChildFile ("StemReuse");
        stemDir.createDirectory();
        const auto fakePython = stemDir.getChildFile ("python.exe");
        const auto fakeScript = stemDir.getChildFile ("stem_engine.py");
        fakePython.replaceWithText ("not an executable");
        fakeScript.replaceWithText ("# test stub\n");

        const StemSeparationClient* firstClient = nullptr;
        bool startedFirst = false;
        bool startedSecond = false;
        bool reusedInWindow = false;
        bool startedAfterReopen = false;
        bool reusedAfterReopen = false;

        {
            StemSeparationWindow window (session, laf);
            window.setSize (528, 408);
            window.setScriptPathForTests (fakeScript);
            window.setPythonPathForTests (fakePython);
            window.setOutputDirForTests (stemDir.getChildFile ("OutA"));

            juce::String error;
            startedFirst = window.startSeparation (&error);
            firstClient = window.getClientForTest();
            window.cancelSeparation();

            juce::String error2;
            startedSecond = window.startSeparation (&error2);
            reusedInWindow = window.getClientForTest() == firstClient;
            window.cancelSeparation();
        }

        {
            StemSeparationWindow window (session, laf);
            window.setSize (528, 408);
            window.setScriptPathForTests (fakeScript);
            window.setPythonPathForTests (fakePython);
            window.setOutputDirForTests (stemDir.getChildFile ("OutB"));

            juce::String error;
            startedAfterReopen = window.startSeparation (&error);
            reusedAfterReopen = window.getClientForTest() == firstClient;
            window.cancelSeparation();
        }

        check ("U4-09 two starts reuse the same stem client",
               startedFirst && startedSecond && startedAfterReopen && firstClient != nullptr
                   && reusedInWindow && reusedAfterReopen);

        // Lead follow-up: the shared client ends when its owner releases it (a project change
        // or shutdown), so it never outlives the Edit it was made for.
        StemSeparationWindow::releaseSharedClient();
        bool freshAfterRelease = false;
        {
            StemSeparationWindow window (session, laf);
            window.setSize (528, 408);
            window.setScriptPathForTests (fakeScript);
            window.setPythonPathForTests (fakePython);
            window.setOutputDirForTests (stemDir.getChildFile ("OutC"));

            juce::String error;
            const bool started = window.startSeparation (&error);
            freshAfterRelease = started && window.getClientForTest() != nullptr;
            window.cancelSeparation();
        }
        StemSeparationWindow::releaseSharedClient();

        check ("U4-09 a released stem client is replaced by a new one on the next start",
               freshAfterRelease);
    }
    else
    {
        check ("U4-09 two starts reuse the same stem client", false);
    }

    //==========================================================================
    // GAP-9: Python falls back to the Komites Live engine Python
    //==========================================================================
    if (auto* service = session.getKomitesService())
    {
        const auto oldSettings = service->getSettings();
        const auto oldEnv = juce::SystemStats::getEnvironmentVariable ("KANTUS_PYTHON", {});
        const auto gapDir = tempRoot.getChildFile ("Gap9");
        gapDir.createDirectory();
        const auto fakeScript = gapDir.getChildFile ("stem_engine.py");
        const auto fakePython = gapDir.getChildFile ("komites_python.exe");
        fakeScript.replaceWithText ("# test stub\n");
        fakePython.replaceWithText ("fake python");

        _putenv_s ("KANTUS_PYTHON", "");

        auto settings = oldSettings;
        settings.pythonExe = fakePython;
        service->setSettings (settings);

        StemSeparationWindow window (session, laf);
        window.setSize (528, 408);
        window.setScriptPathForTests (fakeScript);
        window.resolvePythonForTests();
        const bool pickedKomitesPython = window.getPythonPathForTest() == fakePython;

        service->setSettings (oldSettings);

        if (oldEnv.isNotEmpty())
            _putenv_s ("KANTUS_PYTHON", oldEnv.toRawUTF8());

        check ("GAP-9 stem window falls back to the Komites Python", pickedKomitesPython);
    }
    else
    {
        check ("GAP-9 stem window falls back to the Komites Python", false);
    }

    //==========================================================================
    // A6-02: start returns before a long source render ends
    //==========================================================================
    if (stemReady && stemEditHolder != nullptr)
    {
        const auto outDir = tempRoot.getChildFile ("A602");
        const auto waitScript = tempRoot.getChildFile ("A602_sidecar.ps1");
        waitScript.replaceWithText ("Start-Sleep -Seconds 5\n");
        const auto systemRoot = juce::SystemStats::getEnvironmentVariable ("SystemRoot", "C:\\Windows");
        const auto powershell = juce::File (systemRoot + "\\System32\\WindowsPowerShell\\v1.0\\powershell.exe");
        StemSeparationClient client (*stemEditHolder);
        client.setSourceRange (te::TimeRange (te::TimePosition::fromSeconds (0.0),
                                              te::TimePosition::fromSeconds (600.0)));

        const double startMs = juce::Time::getMillisecondCounterHiRes();
        juce::String error;
        const bool started = client.start (powershell, waitScript,
                                           StemSeparationClient::Preset::fourStems,
                                           outDir, &error);
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;
        const bool runningRightAfter = client.isRunning();

        client.cancel();
        MessageThreadRenderStatus::releaseOrphans();

        check ("A6-02 start returns before a long source render ends",
               powershell.existsAsFile() && started && elapsedMs < 200.0 && runningRightAfter
                   && ! client.isRunning());
    }
    else
    {
        check ("A6-02 start returns before a long source render ends", false);
    }

    //==========================================================================
    // A6-20: the idle timer runs after a finished job even with the panel open
    //==========================================================================
    if (stemReady && stemEditHolder != nullptr)
    {
        const auto outDir = tempRoot.getChildFile ("A620");
        StemSeparationClient client (*stemEditHolder);
        client.setTransportForTests (std::make_unique<NightScriptedTransport> (
            "{\"event\":\"loaded\",\"model\":\"htdemucs\",\"device\":\"cpu\",\"gpu\":false,\"message\":\"ready\"}\n"
            "{\"event\":\"error\",\"error\":\"fake failure\"}\n"));
        client.setSourceRange (te::TimeRange (te::TimePosition::fromSeconds (0.0),
                                              te::TimePosition::fromSeconds (0.1)));

        int finished = 0;
        client.onFinished ([&finished] (StemSeparationClient::Result) { ++finished; });
        client.panelOpened();

        juce::String error;
        const bool started = client.start (juce::File{}, juce::File{},
                                           StemSeparationClient::Preset::fourStems,
                                           outDir, &error);
        pumpUntil ([&finished] { return finished > 0; }, 5000);

        const bool timerRunning = client.isIdleTimerRunningForTest();
        check ("A6-20 after a finished job the idle timer is running (started "
                   + juce::String (static_cast<int> (started)) + ", finished " + juce::String (finished)
                   + ", timer " + juce::String (static_cast<int> (timerRunning))
                   + ", loaded " + juce::String (static_cast<int> (client.isModelLoaded())) + ")",
               started && finished == 1 && timerRunning);
    }
    else
    {
        check ("A6-20 after a finished job the idle timer is running", false);
    }

    //==========================================================================
    // A6-19: stderr is separate from JSON stdout and split lines parse
    //==========================================================================
    if (stemReady && stemEditHolder != nullptr)
    {
        const auto fakeDir = tempRoot.getChildFile ("A619");
        fakeDir.createDirectory();
        const auto script = fakeDir.getChildFile ("fake_sidecar.ps1");
        script.replaceWithText (
            "[Console]::Error.WriteLine('warning: no cuda')\n"
            "[Console]::Out.Write('{\"event\":\"error\",')\n"
            "Start-Sleep -Milliseconds 80\n"
            "[Console]::Out.WriteLine('\"message\":\"boom from fake\"}')\n");

        const auto systemRoot = juce::SystemStats::getEnvironmentVariable ("SystemRoot", "C:\\Windows");
        const auto powershell = juce::File (systemRoot + "\\System32\\WindowsPowerShell\\v1.0\\powershell.exe");
        const auto outDir = fakeDir.getChildFile ("Out");
        outDir.createDirectory();

        StemSeparationClient client (*stemEditHolder);
        client.setSourceRange (te::TimeRange (te::TimePosition::fromSeconds (0.0),
                                              te::TimePosition::fromSeconds (0.1)));

        std::atomic<bool> done { false };
        StemSeparationClient::Result captured;
        client.onFinished ([&done, &captured] (StemSeparationClient::Result result) {
            captured = std::move (result);
            done.store (true, std::memory_order_release);
        });

        juce::String error;
        const bool started = powershell.existsAsFile()
                             && client.start (powershell, script,
                                              StemSeparationClient::Preset::twoStems,
                                              outDir, &error);
        pumpUntil ([&done] { return done.load (std::memory_order_acquire); }, 10000);

        const bool ok = started && done.load (std::memory_order_acquire)
                        && ! captured.success
                        && captured.error.contains ("boom from fake")
                        && captured.error.contains ("warning: no cuda");
        check ("A6-19 stderr stays out of JSON and split lines parse (started "
                   + juce::String (static_cast<int> (started)) + ", done "
                   + juce::String (static_cast<int> (done.load())) + ", running "
                   + juce::String (static_cast<int> (client.isRunning())) + ", progress "
                   + juce::String (client.getProgress(), 2) + ", error '" + captured.error + "' "
                   + error + ")",
               ok);
    }
    else
    {
        check ("A6-19 stderr stays out of JSON and split lines parse", false);
    }

    //==========================================================================
    // U4-11: Apply MIDI Only writes no chords
    //==========================================================================
    if (sharedClip != nullptr)
    {
        edit.getUndoManager().clearUndoHistory();
        const auto clipId = sharedClip->itemID;
        HumToBandDialog dialog (session, clipId, AudioToMidiMode::melodyMonophonic, false, laf);
        dialog.waitForAnalysis();

        AudioToMidiResult res;
        res.ok = true;
        res.resolvedMode = AudioToMidiMode::melodyMonophonic;
        res.audioDurationSeconds = 1.0;
        res.beatGrid.ok = true;
        res.beatGrid.bpm = 120.0;
        res.beatGrid.numerator = 4;
        res.beatGrid.denominator = 4;
        TranscribedNote note;
        note.startSeconds = 0.1;
        note.durationSeconds = 0.25;
        note.startBeat = 0.0;
        note.lengthBeats = 0.5;
        note.pitch = 60;
        note.velocity = 96;
        res.notes.push_back (note);
        DetectedChord chord;
        chord.startBeat = 0.0;
        chord.endBeat = 4.0;
        chord.name = "C";
        chord.rootPc = 0;
        res.inferredChords.push_back (chord);
        dialog.setResultForTests (res);

        const int chordsBefore = static_cast<int> (ChordController::getChords (edit).size());
        const bool applied = dialog.applyMidiOnly();
        session.flushPendingDocumentChanges();
        const int chordsAfter = static_cast<int> (ChordController::getChords (edit).size());

        if (edit.getUndoManager().canUndo())
            edit.getUndoManager().undo();
        session.flushPendingDocumentChanges();

        check ("U4-11 Apply MIDI Only leaves the chord track alone",
               applied && chordsAfter == chordsBefore);
    }
    else
    {
        check ("U4-11 Apply MIDI Only leaves the chord track alone", false);
    }

    //==========================================================================
    // U4-13: pitch preview is decimated per pixel column and cached
    //==========================================================================
    if (sharedClip != nullptr)
    {
        const auto clipId = sharedClip->itemID;
        HumToBandDialog dialog (session, clipId, AudioToMidiMode::melodyMonophonic, false, laf);
        dialog.setSize (900, 700);
        dialog.waitForAnalysis();

        AudioToMidiResult res;
        res.ok = true;
        res.resolvedMode = AudioToMidiMode::melodyMonophonic;
        res.audioDurationSeconds = 180.0;
        res.beatGrid.ok = true;
        res.beatGrid.bpm = 120.0;
        res.beatGrid.numerator = 4;
        res.beatGrid.denominator = 4;
        TranscribedNote note;
        note.startSeconds = 0.0;
        note.durationSeconds = 180.0;
        note.startBeat = 0.0;
        note.lengthBeats = 360.0;
        note.pitch = 60;
        note.velocity = 96;
        res.notes.push_back (note);

        const int frameCount = 18000;
        res.pitchFrames.reserve (static_cast<std::size_t> (frameCount));

        for (int i = 0; i < frameCount; ++i)
        {
            PitchFrame frame;
            frame.timeSeconds = static_cast<double> (i) * 0.01;
            const double midi = 60.0 + static_cast<double> (i % 5);
            frame.hz = 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
            frame.confidence = 0.9;
            res.pitchFrames.push_back (frame);
        }

        dialog.setResultForTests (res);
        paintOffscreen (dialog, 900, 700);
        const int pointsAfterFirstPaint = dialog.getPreviewPitchPointCountForTest();
        const int rebuildsAfterFirstPaint = dialog.getPreviewPitchRebuildsForTest();
        paintOffscreen (dialog, 900, 700);
        const int rebuildsAfterSecondPaint = dialog.getPreviewPitchRebuildsForTest();

        check ("U4-13 pitch preview decimates frames per pixel column and caches them",
               pointsAfterFirstPaint > 0 && pointsAfterFirstPaint <= 1800
                   && pointsAfterFirstPaint < frameCount / 4
                   && rebuildsAfterFirstPaint == 1 && rebuildsAfterSecondPaint == 1);
    }
    else
    {
        check ("U4-13 pitch preview decimates frames per pixel column and caches them", false);
    }

    //==========================================================================
    // A6-03: clip extraction runs on the dialog worker, not in startAnalysis
    //==========================================================================
    if (sharedClip != nullptr)
    {
        const auto clipId = sharedClip->itemID;
        const double startMs = juce::Time::getMillisecondCounterHiRes();
        HumToBandDialog dialog (session, clipId, AudioToMidiMode::melodyMonophonic, false, laf);
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;
        dialog.waitForAnalysis();

        check ("A6-03 clip extraction runs on the Hum to Band worker",
               elapsedMs < 200.0 && dialog.didExtractOffMessageThreadForTest());
    }
    else
    {
        check ("A6-03 clip extraction runs on the Hum to Band worker", false);
    }

    if (sharedTrack != nullptr)
    {
        controller.deleteTrack (*sharedTrack);
        session.flushPendingDocumentChanges();
    }

    stemController.reset();
    stemEditHolder.reset();
    tempRoot.deleteRecursively();
}

} // namespace kantus::tests
