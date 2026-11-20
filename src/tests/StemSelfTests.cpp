#include "tests/StemSelfTests.h"

#include "engine/StemSeparation.h"

#include <atomic>
#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

/** The active edit the application already owns; tests must not build a second Engine. */
te::Edit* findActiveEdit()
{
    for (auto* engine : te::Engine::getEngines())
    {
        if (engine == nullptr)
            continue;

        const auto edits = engine->getActiveEdits().getEdits();
        for (auto* edit : edits)
            if (edit != nullptr)
                return edit;
    }

    return nullptr;
}

int countAudioClips (te::Edit& edit)
{
    int count = 0;

    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr)
            count += track->getClips().size();

    return count;
}

/** A sidecar link that never produces a result, so cancel must clean up. */
class HangingTransport final : public StemSeparationClient::SidecarTransport
{
public:
    HangingTransport (std::shared_ptr<juce::StringArray> logToUse,
                      std::shared_ptr<std::atomic<int>> commandCountToUse)
        : log (std::move (logToUse)),
          commandCount (std::move (commandCountToUse))
    {
    }

    bool begin (const juce::StringArray&, juce::String*) override
    {
        alive.store (true);
        return true;
    }

    bool writeText (const juce::String& text) override
    {
        const juce::ScopedLock sl (lock);
        log->addIfNotAlreadyThere (text.trim());
        commandCount->fetch_add (1, std::memory_order_acq_rel);
        return true;
    }

    int readBytes (char*, int) override
    {
        juce::Thread::sleep (2);
        return alive.load() ? -1 : 0;
    }

    bool isProcessAlive() const override
    {
        return alive.load();
    }

    void stop (bool) override
    {
        alive.store (false);
    }

private:
    std::shared_ptr<juce::StringArray> log;
    std::shared_ptr<std::atomic<int>> commandCount;
    juce::CriticalSection lock;
    std::atomic<bool> alive { true };
};

} // namespace

void runStemSelfTests (const CheckFn& check)
{
    //==========================================================================
    // Framing
    {
        const auto progress = StemSeparationClient::parseMessage (
            R"({"event":"progress","value":0.42,"label":"Separating"})");

        const auto loaded = StemSeparationClient::parseMessage (
            R"({"event":"loaded","model":"htdemucs","device":"cpu","gpu":false,"message":"CUDA is not available"})");

        const auto done = StemSeparationClient::parseMessage (
            R"({"event":"done","stems":["drums","bass","other","vocals"],"files":["C:\\stems\\drums.wav","C:\\stems\\bass.wav","C:\\stems\\other.wav","C:\\stems\\vocals.wav"],"device":"cuda","gpu":true,"model":"htdemucs"})");

        const auto failed = StemSeparationClient::parseMessage (
            R"({"event":"error","message":"CUDA out of memory"})");

        const auto malformed = StemSeparationClient::parseMessage ("not json");

        check ("Stems_ParseProgressAndDoneLines",
               progress.ok && progress.kind == StemSeparationClient::Message::Kind::progress
                   && std::abs (progress.progress - 0.42f) < 1.0e-5f
                   && loaded.ok && loaded.kind == StemSeparationClient::Message::Kind::loaded
                   && loaded.hasGpu && !loaded.gpu && loaded.message.contains ("CUDA")
                   && done.ok && done.kind == StemSeparationClient::Message::Kind::done
                   && done.stems.size() == 4 && done.stems.contains ("vocals")
                   && done.files.size() == 4 && done.gpu && done.hasGpu
                   && failed.ok && failed.kind == StemSeparationClient::Message::Kind::error
                   && failed.message.contains ("memory")
                   && !malformed.ok);
    }

    //==========================================================================
    // Presets
    {
        using Preset = StemSeparationClient::Preset;

        StemSeparationClient::Preset roundTrip = Preset::twoStems;
        const bool parsedName = StemSeparationClient::presetFromName ("6stems", roundTrip);

        const auto two = StemSeparationClient::presetStemNames (Preset::twoStems);
        const auto four = StemSeparationClient::presetStemNames (Preset::fourStems);
        const auto six = StemSeparationClient::presetStemNames (Preset::sixStems);

        check ("Stems_PresetNamesAndStemCounts",
               StemSeparationClient::presetName (Preset::twoStems) == "2stems"
                   && StemSeparationClient::presetName (Preset::fourStems) == "4stems"
                   && StemSeparationClient::presetName (Preset::sixStems) == "6stems"
                   && StemSeparationClient::stemCount (Preset::twoStems) == 2
                   && StemSeparationClient::stemCount (Preset::fourStems) == 4
                   && StemSeparationClient::stemCount (Preset::sixStems) == 6
                   && parsedName && roundTrip == Preset::sixStems
                   && two.size() == 2 && two.contains ("vocals") && two.contains ("no_vocals")
                   && four.size() == 4 && four.contains ("drums") && four.contains ("bass")
                   && four.contains ("other") && four.contains ("vocals")
                   && six.size() == 6 && six.contains ("guitar") && six.contains ("piano")
                   && StemSeparationClient::modelForPreset (Preset::sixStems, "htdemucs")
                          == "htdemucs_6s"
                   && StemSeparationClient::modelForPreset (Preset::fourStems, "htdemucs_ft")
                          == "htdemucs_ft");
    }

    //==========================================================================
    // GPU idle lifecycle
    {
        auto* edit = findActiveEdit();

        if (edit == nullptr)
        {
            check ("Stems_IdleTimerUnloadsAfterFiveMinutes", false);
            check ("Stems_ReuseResetsTimer", false);
        }
        else
        {
            auto log = std::make_shared<juce::StringArray>();
            auto commands = std::make_shared<std::atomic<int>> (0);

            StemSeparationClient client (*edit);
            client.setTransportForTests (std::make_unique<HangingTransport> (log, commands));

            const bool defaultTimeout = std::abs (client.getIdleTimeoutSeconds() - 300.0) < 0.001;

            client.setIdleTimeoutSeconds (0.0);
            client.setModelLoadedForTests (true);
            client.panelClosed();
            client.pumpIdleForTests();

            const auto text = log->joinIntoString ("\n");

            check ("Stems_IdleTimerUnloadsAfterFiveMinutes",
                   defaultTimeout
                       && client.getIdleUnloadCount() == 1
                       && !client.isModelLoaded()
                       && text.contains ("\"cmd\":\"unload\"")
                       && text.contains ("\"cmd\":\"quit\""));
        }
    }

    {
        auto* edit = findActiveEdit();

        if (edit != nullptr)
        {
            auto log = std::make_shared<juce::StringArray>();
            auto commands = std::make_shared<std::atomic<int>> (0);

            StemSeparationClient client (*edit);
            client.setTransportForTests (std::make_unique<HangingTransport> (log, commands));
            client.setIdleTimeoutSeconds (0.0);
            client.setModelLoadedForTests (true);

            // Closing, reopening and closing again must restart the countdown,
            // and the open panel must stop it entirely.
            client.panelClosed();
            client.panelOpened();
            client.pumpIdleForTests();

            const bool survivedWhileOpen = client.getIdleUnloadCount() == 0
                                           && client.isModelLoaded();

            client.panelClosed();
            client.pumpIdleForTests();

            check ("Stems_ReuseResetsTimer",
                   survivedWhileOpen && client.getIdleUnloadCount() == 1
                       && !client.isModelLoaded());
        }
    }

    //==========================================================================
    // Failure and cancel cleanup
    {
        auto* edit = findActiveEdit();

        if (edit == nullptr)
        {
            check ("Stems_MissingPythonFailsCleanly", false);
            check ("Stems_CancelLeavesNothing", false);
        }
        else
        {
            const auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("KantusStemSelfTest_"
                                                 + juce::String (juce::Time::currentTimeMillis()));
            temp.createDirectory();

            {
                StemSeparationClient client (*edit);

                const auto missingPython = temp.getChildFile ("definitely-not-python.exe");
                const auto script = temp.getChildFile ("stem_engine.py");
                script.replaceWithText ("# test stub\n");

                const auto output = temp.getChildFile ("MissingPythonStems");
                juce::String error;

                const bool started = client.start (missingPython, script,
                                                   StemSeparationClient::Preset::fourStems,
                                                   output, &error);

                check ("Stems_MissingPythonFailsCleanly",
                       !started && error.containsIgnoreCase ("python")
                           && !client.isRunning() && !output.exists());
            }

            {
                auto log = std::make_shared<juce::StringArray>();
                auto commands = std::make_shared<std::atomic<int>> (0);
                StemSeparationClient client (*edit);
                client.setTransportForTests (std::make_unique<HangingTransport> (log, commands));

                client.setSourceRange (
                    te::TimeRange (te::TimePosition::fromSeconds (0.0),
                                   te::TimePosition::fromSeconds (0.05)));

                int finishedCallbacks = 0;
                bool callbackSuccess = true;
                client.onFinished ([&] (StemSeparationClient::Result result) {
                    ++finishedCallbacks;
                    callbackSuccess = result.success;
                });

                const auto output = temp.getChildFile ("CancelledStems");
                const int tracksBefore = te::getAudioTracks (*edit).size();
                const int clipsBefore = countAudioClips (*edit);

                juce::String error;
                const bool started = client.start (juce::File{},
                                                   juce::File{},
                                                   StemSeparationClient::Preset::fourStems,
                                                   output,
                                                   &error);

                // Give the worker a moment to get past the render, then cancel.
                for (int i = 0; i < 50 && client.isRunning()
                                    && commands->load (std::memory_order_acquire) == 0; ++i)
                    juce::Thread::sleep (10);

                client.cancel();

                const bool folderGone = !output.exists()
                                        || output.getNumberOfChildFiles (
                                               juce::File::findFilesAndDirectories, true) == 0;

                check ("Stems_CancelLeavesNothing",
                       started && !client.isRunning()
                           && te::getAudioTracks (*edit).size() == tracksBefore
                           && countAudioClips (*edit) == clipsBefore
                           && folderGone
                           && finishedCallbacks == 1
                           && !callbackSuccess);
            }

            temp.deleteRecursively();
        }
    }
}

} // namespace kantus::tests
