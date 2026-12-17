#include "tests/NightEngineSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPlugins.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/KomitesSettingsPanel.h"
#include "ui/NormaLookAndFeel.h"

#include <cstring>
#include <functional>
#include <memory>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

namespace kantus::tests {

namespace {

using namespace kantus::komites;
namespace te = tracktion;

constexpr int kFrameSampleCount = (int) kFrameSamples * (int) kChannels;

bool waitFor (const std::function<bool()>& predicate, int timeoutMs, bool pumpMessages = false)
{
    const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

    for (;;)
    {
        if (predicate())
            return true;

        if (juce::Time::getMillisecondCounter() >= deadline)
            return false;

        if (pumpMessages)
        {
            if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                mm->runDispatchLoopUntil (2);
            else
                juce::Thread::sleep (2);
        }
        else
        {
            juce::Thread::sleep (2);
        }
    }
}

juce::File makeTempFolder (const juce::String& prefix)
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile (prefix + "_" + juce::String (juce::Time::currentTimeMillis())
                                           + "_" + juce::String (juce::Random::getSystemRandom().nextInt (100000)));
    folder.createDirectory();
    return folder;
}

KomitesEngineService::Settings makeCompleteSettings (const juce::File& root, int voices = 1)
{
    KomitesEngineService::Settings settings;
    settings.pythonExe = root.getChildFile ("venv").getChildFile ("python.exe");
    settings.serverScript = root.getChildFile ("server.py");
    settings.portDir = root.getChildFile ("port");
    settings.modelDir = root.getChildFile ("model");
    settings.musicCocaDir = root.getChildFile ("musiccoca");
    settings.cacheDir = root.getChildFile ("cache");
    settings.voices = voices;

    settings.pythonExe.getParentDirectory().createDirectory();
    settings.pythonExe.replaceWithText ("x");
    settings.serverScript.replaceWithText ("x");
    settings.portDir.createDirectory();
    settings.modelDir.createDirectory();
    settings.musicCocaDir.createDirectory();
    return settings;
}

bool startChannelsAndFake (KomitesEngineService& service, FakeKomitesEngine& fake,
                           const std::function<void (const juce::String&, bool)>& check,
                           const juce::String& label)
{
    juce::String error;
    const bool opened = service.startWithChannelsOnlyForTesting (error);
    check (label + ": the channels open", opened);

    if (! opened)
        return false;

    auto* client = service.getClient();

    if (client == nullptr)
    {
        check (label + ": the client exists", false);
        return false;
    }

    FakeKomitesEngine::Options options;
    options.frameDelayMs = 0.0f;
    const bool started = fake.start (client->getMappingName(), client->getEventName(),
                                     client->getPipeName(), options, error);
    check (label + ": the fake engine starts", started);

    if (! started)
        return false;

    const bool ready = waitFor ([&service]
    {
        service.tickForTesting();
        return service.getStatus().state == KomitesEngineService::State::ready;
    }, 3000);

    check (label + ": ready within 3 s", ready);
    return ready;
}

class StubLauncher final : public KomitesEngineClient::Launcher
{
public:
    bool launch (const juce::String&, juce::String&) override
    {
        running = true;
        return true;
    }

    bool isRunning() const override { return running; }
    void terminate() override { running = false; }

    bool running = false;
};

#if JUCE_WINDOWS
class TestPipeClient final
{
public:
    explicit TestPipeClient (const juce::String& pipeName)
    {
        for (int i = 0; i < 1500 && handle == INVALID_HANDLE_VALUE; ++i)
        {
            handle = CreateFileW (pipeName.toWideCharPointer(), GENERIC_READ | GENERIC_WRITE,
                                  0, nullptr, OPEN_EXISTING, 0, nullptr);

            if (handle == INVALID_HANDLE_VALUE)
                juce::Thread::sleep (1);
        }
    }

    ~TestPipeClient()
    {
        if (handle != INVALID_HANDLE_VALUE)
            CloseHandle (handle);
    }

    bool isOpen() const { return handle != INVALID_HANDLE_VALUE; }

    bool writeLine (const juce::String& line)
    {
        if (handle == INVALID_HANDLE_VALUE)
            return false;

        std::string data (line.toRawUTF8(), (std::size_t) line.getNumBytesAsUTF8());
        data += "\n";
        DWORD written = 0;
        const BOOL ok = WriteFile (handle, data.data(), (DWORD) data.size(), &written, nullptr);
        return ok && written == data.size();
    }

    bool pollLine (juce::String& out)
    {
        if (handle == INVALID_HANDLE_VALUE)
            return false;

        for (;;)
        {
            const int newline = buffer.indexOfChar ('\n');

            if (newline >= 0)
            {
                out = buffer.substring (0, newline).trim();
                buffer = buffer.substring (newline + 1);

                if (out.isNotEmpty())
                    return true;

                continue;
            }

            DWORD available = 0;

            if (! PeekNamedPipe (handle, nullptr, 0, nullptr, &available, nullptr) || available == 0)
                return false;

            char chunk[4096];
            DWORD got = 0;
            const DWORD want = available < (DWORD) sizeof (chunk) ? available : (DWORD) sizeof (chunk);

            if (! ReadFile (handle, chunk, want, &got, nullptr) || got == 0)
                return false;

            buffer += juce::String::fromUTF8 (chunk, (int) got);
        }
    }

    bool waitForLine (juce::String& out, int timeoutMs)
    {
        return waitFor ([this, &out] { return pollLine (out); }, timeoutMs);
    }

private:
    HANDLE handle = INVALID_HANDLE_VALUE;
    juce::String buffer;
};
#endif

bool clientSaysProtocolHello (KomitesEngineClient& client, TestPipeClient& pipe,
                              const std::function<void (const juce::String&, bool)>& check,
                              const juce::String& label)
{
    juce::String helloLine;
    const bool got = pipe.waitForLine (helloLine, 2000);
    juce::var parsed;
    bool protocolOk = false;

    if (got)
    {
        parsed = juce::JSON::parse (helloLine);

        if (auto* object = parsed.getDynamicObject())
            protocolOk = object->getProperty ("op").toString() == "hello"
                         && (int) object->getProperty ("protocol") == (int) kProtocolVersion;
    }

    check (label + ": the client sends hello with the shared header's protocol", got && protocolOk);
    juce::ignoreUnused (client);
    return got && protocolOk;
}

te::Plugin::Ptr addPlayerPluginForTesting (te::Edit& edit, te::AudioTrack& track)
{
    auto state = te::createValueTree (te::IDs::PLUGIN, te::IDs::type, KomitesPlayerPlugin::xmlTypeName);
    state.setProperty (te::IDs::enabled, true, nullptr);
    state.setProperty (te::IDs::remapOnTempoChange, true, nullptr);
    auto plugin = edit.getPluginCache().createNewPlugin (state);

    if (plugin != nullptr)
        track.pluginList.state.addChild (plugin->state, -1, nullptr);

    return plugin;
}

} // namespace

//==============================================================================
void runNightEngineSelfTests (AudioSession& session,
                              const std::function<void(const juce::String&, bool)>& check)
{
    // A5-04: notSetUp is startable once the settings are complete.
    {
        const auto folder = makeTempFolder ("KantusNightNotSetUp");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);

        service.setSettings (KomitesEngineService::Settings{});
        service.ensureStarted();
        check ("A5-04 service in notSetUp stays notSetUp while paths are missing",
               service.getStatus().state == KomitesEngineService::State::notSetUp);

        int launches = 0;
        service.setLauncherFactoryForTesting ([&launches]
        {
            ++launches;
            return std::make_unique<StubLauncher>();
        });

        service.setSettings (makeCompleteSettings (folder));
        const auto status = service.getStatus();
        check ("A5-04 complete settings leave notSetUp and start the engine",
               status.state != KomitesEngineService::State::notSetUp
                   && status.state == KomitesEngineService::State::starting && launches == 1);
        service.stopEngine();

        service.setStatusOverrideForScreenshot ([] {
            KomitesEngineService::Status s;
            s.state = KomitesEngineService::State::notSetUp;
            return s;
        }());

        NormaLookAndFeel laf;
        KomitesSettingsPanel panel (service, laf);
        panel.setSize (640, 460);
        panel.clickCheckForTesting();
        check ("A5-04 Check from notSetUp runs the check",
               panel.getPollIntervalMsForTesting() == 250);

        folder.deleteRecursively();
    }

    // A5-06: voice handover flushes rings and sends a new generation.
    {
        const auto folder = makeTempFolder ("KantusNightHandover");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);
        FakeKomitesEngine fake;

        if (startChannelsAndFake (service, fake, check, "A5-06 handover"))
        {
            auto* client = service.getClient();
            auto* block = client != nullptr ? client->getSharedBlockForTesting() : nullptr;

            service.setWantsLive ("night-handover-a", true);
            auto* grantA = service.lastSentControlForTesting().getDynamicObject();
            const int genGrantA = grantA != nullptr ? (int) grantA->getProperty ("generation") : 0;
            check ("A5-06 grant sends voice active with a generation",
                   grantA != nullptr && grantA->getProperty ("op").toString() == "voice"
                       && (bool) grantA->getProperty ("active")
                       && (int) grantA->getProperty ("voice") == 0 && genGrantA > 0
                       && service.getVoiceOf ("night-handover-a") == 0);

            if (block != nullptr)
            {
                std::vector<float> audio ((std::size_t) kFrameSampleCount, 0.1f);
                FrameHeader header;
                header.streamFrame = 3;
                header.epoch = 1;
                client->pushInput (0, audio.data(), header);
                block->voices[0].out.write.store (4, std::memory_order_release);
                block->voices[0].out.read.store (1, std::memory_order_release);
            }

            service.setWantsLive ("night-handover-a", false);
            auto* release = service.lastSentControlForTesting().getDynamicObject();
            const int genRelease = release != nullptr ? (int) release->getProperty ("generation") : 0;
            check ("A5-06 release flushes both rings and sends a newer generation",
                   release != nullptr && release->getProperty ("op").toString() == "voice"
                       && ! (bool) release->getProperty ("active")
                       && genRelease > genGrantA
                       && block != nullptr
                       && block->voices[0].in.write.load() == 0
                       && block->voices[0].in.read.load() == 0
                       && block->voices[0].out.write.load() == 0
                       && block->voices[0].out.read.load() == 0);

            service.setWantsLive ("night-handover-b", true);
            auto* grantB = service.lastSentControlForTesting().getDynamicObject();
            const int genGrantB = grantB != nullptr ? (int) grantB->getProperty ("generation") : 0;
            check ("A5-06 a new grant gets the slot with another newer generation and clean rings",
                   grantB != nullptr && grantB->getProperty ("op").toString() == "voice"
                       && (bool) grantB->getProperty ("active")
                       && genGrantB > genRelease
                       && service.getVoiceOf ("night-handover-b") == 0
                       && block != nullptr
                       && block->voices[0].in.write.load() == 0
                       && block->voices[0].out.write.load() == 0);
        }

        service.stopEngine();
        folder.deleteRecursively();
    }

    // A5-07: engine error text is kept and shown in the crash message.
    {
        const auto folder = makeTempFolder ("KantusNightErrorText");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);
        juce::String error;
        const bool opened = service.startWithChannelsOnlyForTesting (error);
        auto* client = service.getClient();
        check ("A5-07 scripted client opens", opened && client != nullptr);

        if (opened && client != nullptr)
        {
            TestPipeClient pipe (client->getPipeName());
            check ("A5-07 scripted pipe connects", pipe.isOpen());

            if (pipe.isOpen())
            {
                clientSaysProtocolHello (*client, pipe, check, "A5-07");
                pipe.writeLine ("{\"op\":\"hello\",\"protocol\":" + juce::String ((int) kProtocolVersion) + "}");
                waitFor ([client] { return client->lastMessageForTesting ("hello").isObject(); }, 1000);

                pipe.writeLine ("{\"op\":\"error\",\"message\":\"load failed: CUDA out of memory\",\"fatal\":true}");
                const bool messageKept = waitFor ([client]
                {
                    return client->getStatus().message.containsIgnoreCase ("out of memory");
                }, 1000);

                auto* block = client->getSharedBlockForTesting();

                if (block != nullptr)
                    block->header.engineState.store (kStateFailed, std::memory_order_release);

                waitFor ([&service]
                {
                    service.tickForTesting();
                    return service.getStatus().state == KomitesEngineService::State::restarting;
                }, 1000);

                const auto crashed = service.getStatus();
                check ("A5-07 the client keeps the engine error line",
                       messageKept);
                check ("A5-07 the crash message carries the engine's error text",
                       crashed.state == KomitesEngineService::State::restarting
                           && crashed.message.containsIgnoreCase ("out of memory"));
            }
        }

        service.stopEngine();
        folder.deleteRecursively();
    }

    // A5-08: pending embed callbacks finish empty on crash and stop.
    {
        for (int path = 0; path < 2; ++path)
        {
            const auto folder = makeTempFolder (path == 0 ? "KantusNightEmbedCrash" : "KantusNightEmbedStop");
            const auto file = folder.getChildFile ("settings.xml");
            const bool expectCrash = path == 0;
            KomitesEngineService service (session.getEngine(), file);
            juce::String error;
            const bool opened = service.startWithChannelsOnlyForTesting (error);
            auto* client = service.getClient();
            check (juce::String (expectCrash ? "A5-08 crash" : "A5-08 stop") + ": scripted client opens",
                   opened && client != nullptr);

            if (opened && client != nullptr)
            {
                TestPipeClient pipe (client->getPipeName());
                check (juce::String (expectCrash ? "A5-08 crash" : "A5-08 stop") + ": pipe connects",
                       pipe.isOpen());

                if (pipe.isOpen())
                {
                    clientSaysProtocolHello (*client, pipe, check, expectCrash ? "A5-08 crash" : "A5-08 stop");
                    pipe.writeLine ("{\"op\":\"hello\",\"protocol\":" + juce::String ((int) kProtocolVersion) + "}");
                    waitFor ([client] { return client->lastMessageForTesting ("hello").isObject(); }, 1000);

                    if (auto* block = client->getSharedBlockForTesting())
                    {
                        block->header.engineState.store (kStateReady, std::memory_order_release);
                        block->header.heartbeat.fetch_add (1, std::memory_order_acq_rel);
                    }

                    waitFor ([&service]
                    {
                        service.tickForTesting();
                        return service.getStatus().state == KomitesEngineService::State::ready;
                    }, 2000);

                    int calls = 0;
                    juce::Array<int> received;
                    received.add (42);
                    service.embedText ("pending embed", [&calls, &received] (juce::Array<int> tokens)
                    {
                        ++calls;
                        received = tokens;
                    });

                    bool sawEmbed = false;
                    waitFor ([&]
                    {
                        juce::String line;

                        while (pipe.pollLine (line))
                        {
                            auto parsed = juce::JSON::parse (line);

                            if (auto* object = parsed.getDynamicObject())
                                if (object->getProperty ("op").toString() == "embed")
                                    sawEmbed = true;
                        }

                        return sawEmbed;
                    }, 2000);

                    check (juce::String (expectCrash ? "A5-08 crash" : "A5-08 stop")
                               + ": the embed request is sent and waits for its answer",
                           sawEmbed && calls == 0);

                    if (expectCrash)
                    {
                        if (auto* block = client->getSharedBlockForTesting())
                            block->header.engineState.store (kStateFailed, std::memory_order_release);

                        service.tickForTesting();
                    }
                    else
                    {
                        service.stopEngine();
                    }

                    check (juce::String (expectCrash ? "A5-08 crash" : "A5-08 stop")
                               + ": the pending embed callback runs empty and once",
                           calls == 1 && received.isEmpty());
                }
            }

            service.stopEngine();
            folder.deleteRecursively();
        }
    }

    // A5-10: restartsMade survives a quick ready and clears only after a stable ready period.
    {
        const auto folder = makeTempFolder ("KantusNightStableReady");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);
        service.setSettings (makeCompleteSettings (folder));

        int launches = 0;
        service.setLauncherFactoryForTesting ([&launches]
        {
            ++launches;
            return std::make_unique<StubLauncher>();
        });
        service.setRestartDelaysForTesting (20, 500, 500);
        service.setReadyStableDelayForTesting (200);

        service.ensureStarted();
        FakeKomitesEngine fake1;
        FakeKomitesEngine::Options options;
        options.frameDelayMs = 0.0f;
        juce::String launchError;

        auto* firstClient = service.getClient();
        bool firstStarted = false;

        if (firstClient != nullptr)
            firstStarted = fake1.start (firstClient->getMappingName(), firstClient->getEventName(),
                                        firstClient->getPipeName(), options, launchError);

        check ("A5-10 the first fake engine starts", launches == 1 && firstStarted);
        const bool firstReady = waitFor ([&service]
        {
            service.tickForTesting();
            return service.getStatus().state == KomitesEngineService::State::ready;
        }, 2000);
        check ("A5-10 the first engine becomes ready", firstReady);

        const auto firstMapping = firstClient != nullptr ? firstClient->getMappingName() : juce::String();

        fake1.stop();
        waitFor ([&service]
        {
            service.tickForTesting();
            return service.getStatus().state == KomitesEngineService::State::restarting;
        }, 1500);

        check ("A5-10 the crash after ready is counted",
               service.getStatus().state == KomitesEngineService::State::restarting
                   && service.getStatus().restartsUsed == 1);

        const bool restarted = waitFor ([&service, &launches, &firstMapping]
        {
            service.tickForTesting();
            auto* c = service.getClient();
            return launches >= 2 && c != nullptr && c->getMappingName() != firstMapping
                   && service.getStatus().state == KomitesEngineService::State::starting;
        }, 1500);
        check ("A5-10 the engine restarts after the delay", restarted);

        FakeKomitesEngine fake2;
        bool secondStarted = false;

        if (restarted)
        {
            auto* secondClient = service.getClient();

            if (secondClient != nullptr)
                secondStarted = fake2.start (secondClient->getMappingName(), secondClient->getEventName(),
                                             secondClient->getPipeName(), options, launchError);
        }

        const bool secondReady = secondStarted && waitFor ([&service]
        {
            service.tickForTesting();
            return service.getStatus().state == KomitesEngineService::State::ready;
        }, 2000);
        check ("A5-10 a quick ready does not reset the failure count",
               secondReady && service.getStatus().restartsUsed == 1);

        if (secondReady)
        {
            juce::Thread::sleep (260);
            service.tickForTesting();
            check ("A5-10 a ready engine stable for the delay resets the failure count",
                   service.getStatus().state == KomitesEngineService::State::ready
                       && service.getStatus().restartsUsed == 0);
        }

        fake2.stop();
        service.stopEngine();
        folder.deleteRecursively();
    }

    // A5-11: stop returns without waiting for the process to exit.
    {
        KomitesEngineClient client (1);
        KomitesEngineClient::Paths paths;
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory);
        paths.pythonExe = folder.getChildFile ("night-python.exe");
        paths.serverScript = folder.getChildFile ("night-server.py");
        paths.portDir = folder;
        paths.modelDir = folder;
        paths.musicCocaDir = folder;
        paths.cacheDir = folder;
        juce::String error;
        const bool started = client.start (paths, error, std::make_unique<StubLauncher>());
        check ("A5-11 a client starts with a launcher that never exits on its own", started);

        const double startMs = juce::Time::getMillisecondCounterHiRes();
        client.stop();
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;
        check ("A5-11 stop returns at once instead of waiting two seconds", elapsedMs < 250.0);
    }

    // A client destroyed right after it opens: its pipe and writer threads may not have run yet,
    // and they must never read the freed client (found by AddressSanitizer, overnight audit
    // 2026-12-17: the service stopping a client it had just started).
    {
        bool allOpened = true;

        for (int i = 0; i < 64; ++i)
        {
            auto client = std::make_unique<KomitesEngineClient> (1);
            juce::String error;
            allOpened = client->openChannelsOnly (error) && allOpened;
            client.reset();
        }

        check ("night-engine: 64 clients destroyed right after they open stop cleanly", allOpened);
    }

    // A1-06: sendControl never blocks on a pipe that does not drain; voice is never dropped.
    {
        KomitesEngineClient client (1);
        juce::String error;
        const bool opened = client.openChannelsOnly (error);
        check ("A1-06 scripted client opens", opened);

        if (opened)
        {
            TestPipeClient pipe (client.getPipeName());
            check ("A1-06 a pipe that does not drain connects", pipe.isOpen());
            waitFor ([&client] { return client.isPipeConnected(); }, 1000);

            juce::String payload;

            for (int i = 0; i < 4096; ++i)
                payload << 'x';

            const double startMs = juce::Time::getMillisecondCounterHiRes();
            bool allQueued = true;

            for (int i = 0; i < 100; ++i)
            {
                juce::DynamicObject::Ptr message = new juce::DynamicObject();
                message->setProperty ("op", "set");
                message->setProperty ("voice", 0);
                message->setProperty ("text", payload);
                allQueued = client.sendControl (juce::var (message.get())) && allQueued;
            }

            const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;

            juce::DynamicObject::Ptr voice = new juce::DynamicObject();
            voice->setProperty ("op", "voice");
            voice->setProperty ("voice", 0);
            voice->setProperty ("active", true);
            voice->setProperty ("generation", 77);
            const bool voiceQueued = client.sendControl (juce::var (voice.get()));

            check ("A1-06 100 sendControl calls return within 50 ms on a full pipe",
                   allQueued && elapsedMs < 50.0);

            bool foundVoice = false;
            const auto deadline = juce::Time::getMillisecondCounter() + 2000u;

            while (! foundVoice && juce::Time::getMillisecondCounter() < deadline)
            {
                juce::String line;

                if (pipe.pollLine (line))
                {
                    const auto parsed = juce::JSON::parse (line);

                    if (auto* object = parsed.getDynamicObject())
                        foundVoice = object->getProperty ("op").toString() == "voice"
                                     && (int) object->getProperty ("generation") == 77;
                }
                else
                {
                    juce::Thread::sleep (1);
                }
            }

            check ("A1-06 a full queue never drops a voice message", voiceQueued && foundVoice);
        }
    }

    // A5-12: a tempo change changes the section schedule fingerprint.
    {
        const auto oldBpm = session.getEdit().tempoSequence.getTempo (0) != nullptr
                                ? session.getEdit().tempoSequence.getTempo (0)->getBpm()
                                : 120.0;
        KomitesController::PlayerState state;
        state.styleTokens = { 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120 };
        const auto before = KomitesEngineService::sectionsFingerprintForTesting (session.getEdit(), state);
        session.setBpm (oldBpm + 17.0);
        const auto changed = KomitesEngineService::sectionsFingerprintForTesting (session.getEdit(), state);
        session.setBpm (oldBpm);
        const auto restored = KomitesEngineService::sectionsFingerprintForTesting (session.getEdit(), state);

        check ("A5-12 a tempo change changes the section fingerprint",
               before == restored && before != changed);
    }

    // A5-14: an embed requested while the service has no client is sent when the engine is ready.
    {
        const auto folder = makeTempFolder ("KantusNightQueuedEmbed");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);
        service.setSettings (KomitesEngineService::Settings{});
        service.ensureStarted();
        check ("A5-14 the service is notSetUp with no client",
               service.getStatus().state == KomitesEngineService::State::notSetUp
                   && service.getClient() == nullptr);

        int calls = 0;
        juce::Array<int> received;
        service.embedText ("queued style", [&calls, &received] (juce::Array<int> tokens)
        {
            ++calls;
            received = tokens;
        });

        check ("A5-14 no callback runs just because the engine is down", calls == 0);

        FakeKomitesEngine fake;

        if (startChannelsAndFake (service, fake, check, "A5-14 queued embed"))
        {
            const bool answered = waitFor ([&] { return calls == 1; }, 3000, true);
            check ("A5-14 the queued embed is sent and answered when ready",
                   answered && received.size() == 12);
        }

        service.stopEngine();
        folder.deleteRecursively();
    }

    // A5-19: the settings status line leaves the old Check result when state or players change.
    {
        const auto folder = makeTempFolder ("KantusNightPanelResult");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);
        service.setSettings (KomitesEngineService::Settings{});

        auto makeStatus = [] (KomitesEngineService::State state)
        {
            KomitesEngineService::Status status;
            status.state = state;
            status.frameMs = 29.0f;
            status.p95FrameMs = 29.0f;
            status.vramBytes = 2800000000ULL;
            return status;
        };

        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::stopped));
        NormaLookAndFeel laf;
        KomitesSettingsPanel panel (service, laf);
        panel.setSize (640, 460);

        panel.clickCheckForTesting();
        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::ready));
        panel.tickForTesting();
        const auto startedLine = panel.getStatusLineForTesting();
        check ("A5-19 Check shows its result line", startedLine.contains ("Started in"));

        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::starting));
        panel.tickForTesting();
        const auto stateLine = panel.getStatusLineForTesting();
        check ("A5-19 a state change away from ready clears the Check result",
               ! stateLine.contains ("Started in") && stateLine.containsIgnoreCase ("starting"));

        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::stopped));
        panel.clickCheckForTesting();
        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::ready));
        panel.tickForTesting();
        const bool resultAgain = panel.getStatusLineForTesting().contains ("Started in");
        panel.clickVoicesForTesting (1);
        const auto voicesLine = panel.getStatusLineForTesting();
        check ("A5-19 changing Voices clears the old Check result and refreshes the status",
               resultAgain && ! voicesLine.contains ("Started in")
                   && voicesLine.containsIgnoreCase ("ready"));

        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::stopped));
        panel.clickCheckForTesting();
        service.setStatusOverrideForScreenshot (makeStatus (KomitesEngineService::State::ready));
        panel.tickForTesting();
        const bool resultBeforeClick = panel.getStatusLineForTesting().contains ("Started in");
        panel.clickCheckForTesting();
        const auto afterCheckClick = panel.getStatusLineForTesting();
        check ("A5-19 clicking Check again while showing a result refreshes the status",
               resultBeforeClick && ! afterCheckClick.contains ("Started in")
                   && afterCheckClick.containsIgnoreCase ("ready"));

        folder.deleteRecursively();
    }

    // A1-02: after a rate change a player plugin holds the service's fresh core.
    {
        const auto folder = makeTempFolder ("KantusNightRateCore");
        const auto file = folder.getChildFile ("settings.xml");
        KomitesEngineService service (session.getEngine(), file);
        service.setDeviceFormat (48000.0, 512);
        auto& project = session.getProjectController();
        auto* track = project.addAudioTrack ("Night Rate Player");

        if (track != nullptr)
        {
            track->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
            service.setEdit (session.getEdit(), project);
            addPlayerPluginForTesting (session.getEdit(), *track);
            auto* plugin = track->pluginList.findFirstPluginOfType<KomitesPlayerPlugin>();
            const auto id = track->itemID.toString();

            if (plugin != nullptr)
            {
                const te::PluginInitialisationInfo info { te::TimePosition(), 48000.0, 512 };
                plugin->initialise (info);
                const auto oldCore = plugin->getCore();
                check ("A1-02 the plugin starts on the service's core",
                       oldCore != nullptr && oldCore == service.coreForTrack (id));

                service.setDeviceFormat (96000.0, 512);
                const auto newCore = service.coreForTrack (id);
                check ("A1-02 a rate change replaces the core and the plugin picks it up",
                       newCore != nullptr && newCore != oldCore && plugin->getCore() == newCore);
            }
            else
            {
                check ("A1-02 the player plugin is created", false);
            }

            track->state.removeProperty (KomitesController::kPlayerProp, nullptr);
            project.deleteTrack (*track);
        }
        else
        {
            check ("A1-02 the player track is created", false);
        }

        folder.deleteRecursively();
    }

    // A5-22: the hello handshake checks the shared header's protocol version.
    {
        const juce::String expectedMessage =
            "The Komites engine is a different version. Update engine/komites_live.";

        {
            KomitesEngineClient client (1);
            juce::String error;
            const bool opened = client.openChannelsOnly (error);
            TestPipeClient pipe (client.getPipeName());
            check ("A5-22 mismatch: client and pipe open", opened && pipe.isOpen());

            if (opened && pipe.isOpen())
            {
                clientSaysProtocolHello (client, pipe, check, "A5-22 mismatch");
                pipe.writeLine ("{\"op\":\"hello\",\"protocol\":999}");
                const bool failed = waitFor ([&client, expectedMessage]
                {
                    const auto status = client.getStatus();
                    return status.state == kStateFailed && status.message == expectedMessage;
                }, 1500, true);
                check ("A5-22 a mismatched hello reply fails the start with the version message", failed);
            }
        }

        {
            KomitesEngineClient client (1);
            juce::String error;
            const bool opened = client.openChannelsOnly (error);
            TestPipeClient pipe (client.getPipeName());
            check ("A5-22 missing: client and pipe open", opened && pipe.isOpen());

            if (opened && pipe.isOpen())
            {
                clientSaysProtocolHello (client, pipe, check, "A5-22 missing");
                pipe.writeLine ("{\"op\":\"status\",\"state\":\"ready\"}");
                const bool failed = waitFor ([&client, expectedMessage]
                {
                    const auto status = client.getStatus();
                    return status.state == kStateFailed && status.message == expectedMessage;
                }, 1500, true);
                check ("A5-22 a missing hello reply fails the start with the version message", failed);
            }
        }
    }
}

} // namespace kantus::tests
