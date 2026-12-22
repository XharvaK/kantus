#include "tests/LiveServiceSelfTests.h"

#include "dsp/KitPadFilterPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPlugins.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"
#include "tests/FakeKomitesEngine.h"

#include <cmath>
#include <functional>
#include <memory>
#include <vector>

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

KomitesEngineService::Settings makeCompleteSettings (const juce::File& root)
{
    KomitesEngineService::Settings settings;
    settings.pythonExe = root.getChildFile ("venv").getChildFile ("python.exe");
    settings.serverScript = root.getChildFile ("server.py");
    settings.portDir = root.getChildFile ("port");
    settings.modelDir = root.getChildFile ("model");
    settings.musicCocaDir = root.getChildFile ("musiccoca");
    settings.cacheDir = root.getChildFile ("cache");

    settings.pythonExe.getParentDirectory().createDirectory();
    settings.pythonExe.replaceWithText ("x");
    settings.serverScript.replaceWithText ("x");
    settings.portDir.createDirectory();
    settings.modelDir.createDirectory();
    settings.musicCocaDir.createDirectory();
    return settings;
}

juce::var makeSetMessage (const char* role)
{
    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty ("op", "set");
    object->setProperty ("at", -1);
    object->setProperty ("role", role);
    return juce::var (object.get());
}

bool startChannelsAndFake (KomitesEngineService& service, FakeKomitesEngine& fake,
                           const CheckFn& check, const juce::String& label)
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

void pushFrames (KomitesEngineClient& client, int numFrames, int voice = 0)
{
    std::vector<float> audio ((std::size_t) kFrameSampleCount, 0.05f);

    for (int frame = 0; frame < numFrames; ++frame)
    {
        FrameHeader header;
        header.streamFrame = frame;
        header.timelineSample = (std::int64_t) frame * (std::int64_t) kFrameSamples;
        header.epoch = 1;
        client.pushInput (voice, audio.data(), header);
    }

    client.signalInput();
}

template <typename PluginType>
int countPluginsOfType (te::Edit& edit)
{
    int count = 0;

    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr)
            count += track->pluginList.getPluginsOfType<PluginType>().size();

    return count;
}

int countNonPlayerTracks (te::Edit& edit)
{
    int count = 0;

    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && ! KomitesController::isPlayerTrack (*track))
            ++count;

    return count;
}

bool tapIsLast (te::AudioTrack& track)
{
    auto taps = track.pluginList.getPluginsOfType<KomitesTapPlugin>();

    if (taps.size() != 1)
        return false;

    auto plugins = track.pluginList.getPlugins();
    return ! plugins.isEmpty() && plugins.getLast() == taps.getFirst();
}

/** Test-side twin of the service's helper: the plugin constructor and the cache write
    `enabled` and `remapOnTempoChange` through the edit's undo manager unless they are set. */
te::Plugin::Ptr createPluginWithoutUndo (te::Edit& edit, const juce::String& type)
{
    auto state = te::createValueTree (te::IDs::PLUGIN, te::IDs::type, type);
    state.setProperty (te::IDs::enabled, true, nullptr);
    state.setProperty (te::IDs::remapOnTempoChange, true, nullptr);
    return edit.getPluginCache().createNewPlugin (state);
}

class FakeLauncher final : public KomitesEngineClient::Launcher
{
public:
    explicit FakeLauncher (int runsForMs) : runTimeMs (runsForMs) {}

    bool launch (const juce::String& commandLine, juce::String& error) override
    {
        error.clear();
        command = commandLine;
        launchedAt = juce::Time::getMillisecondCounter();
        running = true;
        return true;
    }

    bool isRunning() const override
    {
        return running && juce::Time::getMillisecondCounter() - launchedAt < (juce::uint32) runTimeMs;
    }

    void terminate() override { running = false; }

    juce::String command;

private:
    int runTimeMs = 0;
    juce::uint32 launchedAt = 0;
    bool running = false;
};

} // namespace

//==============================================================================
namespace {

/** A track with an effect that delays its sound, beside one without, in a song that plays: the
    players' clock runs on, and they hear both tracks where they belong. */
void testDelayedTrack (const CheckFn& check)
{
    constexpr double rate = 48000.0;
    constexpr int block = 512;
    constexpr int second = 48000;

    const auto folder = makeTempFolder ("KantusDelayedTrack");
    const auto file = folder.getChildFile ("clicks.wav");
    {
        juce::AudioBuffer<float> clicks (1, 4 * second);
        clicks.clear();

        for (int at = 1000; at < clicks.getNumSamples(); at += 9600)
            clicks.setSample (0, at, 0.5f);

        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        juce::WavAudioFormat wav;

        if (stream != nullptr)
            if (auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                               .withSampleRate (rate).withNumChannels (1).withBitsPerSample (24)))
                writer->writeFromAudioSampleBuffer (clicks, 0, clicks.getNumSamples());
    }

    {
        AudioSession hosted (false);
        juce::String error;
        const bool started = hosted.startHostedAudio (rate, block, &error);
        auto& edit = hosted.getEdit();
        auto& project = hosted.getProjectController();
        auto* service = hosted.getKomitesService();
        auto* controller = hosted.getKomitesController();
        auto* plain = project.addAudioTrack ("Plain");
        auto* driven = project.addAudioTrack ("Driven");
        check ("live-service: delayed track: the song is set up",
               started && service != nullptr && controller != nullptr && plain != nullptr && driven != nullptr);

        if (! started || service == nullptr || controller == nullptr || plain == nullptr || driven == nullptr)
            return;

        const te::ClipPosition whole { { te::TimePosition(), te::TimePosition::fromSeconds (4.0) }, {} };
        plain->insertWaveClip ("Clicks", file, whole, false);
        driven->insertWaveClip ("Clicks", file, whole, false);
        auto drive = edit.getPluginCache().createNewPlugin (StudioDrivePlugin::xmlTypeName, {});
        driven->pluginList.insertPlugin (drive, 0, nullptr);
        controller->createPlayer ("bass_slap");
        service->tickForTesting();

        auto& transport = edit.getTransport();
        transport.setLoopRange ({ te::TimePosition(), te::TimePosition::fromSeconds (2.0) });
        transport.looping = true;
        transport.setPosition (te::TimePosition());
        edit.dispatchPendingUpdatesSynchronously();
        service->tickForTesting();
        transport.play (false);

        const auto hub = service->getHub();
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;

        const auto run = [&] (int blocks)
        {
            for (int i = 0; i < blocks; ++i)
            {
                buffer.clear();
                midi.clear();
                hosted.processHostedBlock (buffer, midi);
                waitFor ([] { return false; }, 4, true);
            }
        };

        const auto clicksOf = [&] (te::AudioTrack& track, std::int64_t from, int count)
        {
            std::vector<float> left ((std::size_t) count, 0.0f), right ((std::size_t) count, 0.0f);
            hub->readAdd (hub->findSource (track.itemID.toString()), from, count, 1.0f, left.data(), right.data());
            std::vector<std::int64_t> found;

            for (int i = 0; i + 200 < count; ++i)
                if (std::abs (left[(std::size_t) i]) > 0.05f)
                {
                    const auto* top = std::max_element (left.data() + i, left.data() + i + 200,
                                                        [] (float a, float b) { return std::abs (a) < std::abs (b); });
                    found.push_back (from + (top - left.data()));
                    i += 400;
                }

            return found;
        };

        run (20);
        const auto early = hub->lastStampForTesting();
        run (230);
        const auto late = hub->lastStampForTesting();
        const auto a = clicksOf (*plain, late.stream - second, second - 4000);
        const auto b = clicksOf (*driven, late.stream - second, second - 4000);
        std::int64_t apart = a.size() == b.size() && ! a.empty() ? 0 : 99999;

        for (std::size_t i = 0; apart != 99999 && i < a.size(); ++i)
            apart = std::max<std::int64_t> (apart, std::abs (a[i] - b[i]));

        check ("live-service: delayed track: the drive reports a delay", drive != nullptr && drive->getLatencySeconds() > 0.0);
        service->tickForTesting();
        const auto player = service->coreForTrack (te::getAudioTracks (edit).getLast()->itemID.toString());
        const auto late0 = player != nullptr ? player->getRtSamplesForTesting() : -1;
        const auto songDelay = (std::int64_t) std::llround ((drive != nullptr ? drive->getLatencySeconds() : 0.0) * rate);
        check ("live-service: delayed track: a live input counts as later by the effects' delay ("
                   + juce::String (late0) + " samples)",
               songDelay > 0 && std::abs (late0 - songDelay) <= 1);
        check ("live-service: delayed track: the clock runs on, also where the cycle starts over (epoch "
                   + juce::String ((int) early.epoch) + " to " + juce::String ((int) late.epoch) + ", lap "
                   + juce::String ((int) late.lap) + ")",
               late.epoch == early.epoch && late.lap == 1 && late.stream - early.stream == 230 * block);
        check ("live-service: delayed track: both tracks are heard at the same place ("
                   + juce::String ((int) a.size()) + " and " + juce::String ((int) b.size()) + " clicks, "
                   + juce::String (apart) + " samples apart)",
               a.size() >= 4 && apart <= 2);
        hosted.stopHostedAudio();
    }

    folder.deleteRecursively();
}

} // namespace

void runLiveServiceSelfTests (AudioSession& session, const CheckFn& check)
{
    testDelayedTrack (check);

    // 1. Settings round trip.
    {
        const auto folder = makeTempFolder ("KantusLiveSettings");
        const auto file = folder.getChildFile ("settings.xml");

        KomitesEngineService::Settings settings;
        settings.pythonExe = folder.getChildFile ("py").getChildFile ("python.exe");
        settings.serverScript = folder.getChildFile ("engine").getChildFile ("server.py");
        settings.portDir = folder.getChildFile ("port");
        settings.modelDir = folder.getChildFile ("model");
        settings.musicCocaDir = folder.getChildFile ("musiccoca");
        settings.cacheDir = folder.getChildFile ("cache");
        settings.logFile = folder.getChildFile ("engine.log");
        settings.voices = 2;
        settings.rows = 2;
        settings.startAtLaunch = true;

        check ("live-service settings: two voices by default (L6)",
               KomitesEngineService::Settings {}.voices == 2);
        check ("live-service settings: the section saves", settings.save (file));
        const auto loaded = KomitesEngineService::Settings::load (file);

        check ("live-service settings: every path round-trips",
               loaded.pythonExe == settings.pythonExe
                   && loaded.serverScript == settings.serverScript
                   && loaded.portDir == settings.portDir
                   && loaded.modelDir == settings.modelDir
                   && loaded.musicCocaDir == settings.musicCocaDir
                   && loaded.cacheDir == settings.cacheDir
                   && loaded.logFile == settings.logFile);
        check ("live-service settings: voices, rows and startAtLaunch round-trip",
               loaded.voices == 2 && loaded.rows == 2 && loaded.startAtLaunch);

        const auto bare = KomitesEngineService::Settings::load (folder.getChildFile ("none.xml"));
        auto off = settings;
        off.startAtLaunch = false;
        off.save (file);
        check ("live-service settings: startAtLaunch is on by default and an off is kept",
               bare.startAtLaunch && ! KomitesEngineService::Settings::load (file).startAtLaunch);

        folder.deleteRecursively();
    }

    // 2. isComplete.
    {
        const auto folder = makeTempFolder ("KantusLiveComplete");
        const auto settings = makeCompleteSettings (folder);

        juce::String missing = "unset";
        check ("live-service completeness: every path present is complete",
               settings.isComplete (missing) && missing.isEmpty());
        check ("live-service completeness: an empty log file does not matter", settings.logFile == juce::File{});

        auto expectMissing = [&check] (const KomitesEngineService::Settings& broken,
                                       const char* phrase, const juce::String& label)
        {
            juce::String text;
            const bool incomplete = ! broken.isComplete (text);
            check ("live-service completeness: " + label + " is named",
                   incomplete && text == phrase);
        };

        {
            auto broken = settings;
            broken.pythonExe = folder.getChildFile ("absent-python.exe");
            expectMissing (broken, "the Python program", "the missing Python program");
        }
        {
            auto broken = settings;
            broken.serverScript = folder.getChildFile ("absent-server.py");
            expectMissing (broken, "the Magenta script", "the missing Magenta script");
        }
        {
            auto broken = settings;
            broken.portDir = folder.getChildFile ("absent-port");
            expectMissing (broken, "the Magenta RealTime folder", "the missing port folder");
        }
        {
            auto broken = settings;
            broken.modelDir = folder.getChildFile ("absent-model");
            expectMissing (broken, "the model folder", "the missing model folder");
        }
        {
            auto broken = settings;
            broken.musicCocaDir = folder.getChildFile ("absent-musiccoca");
            expectMissing (broken, "the MusicCoCa folder", "the missing MusicCoCa folder");
        }
        {
            auto broken = settings;
            broken.cacheDir = juce::File{};
            expectMissing (broken, "the cache folder", "the missing cache folder");
        }

        folder.deleteRecursively();
    }

    // 3. findDefaultServerScript.
    {
        const auto folder = makeTempFolder ("KantusLiveFindScript");
        const auto tree = folder.getChildFile ("a");
        const auto script = tree.getChildFile ("engine").getChildFile ("komites_live").getChildFile ("server.py");
        script.getParentDirectory().createDirectory();
        script.replaceWithText ("x");
        const auto start = tree.getChildFile ("b").getChildFile ("c");
        start.createDirectory();

        check ("live-service findDefaultServerScript: finds the nearest engine script",
               KomitesEngineService::Settings::findDefaultServerScript (start) == script);

        const auto plain = folder.getChildFile ("plain");
        plain.createDirectory();
        check ("live-service findDefaultServerScript: a tree without one gives an empty file",
               KomitesEngineService::Settings::findDefaultServerScript (plain) == juce::File{});

        folder.deleteRecursively();
    }

    // 4. notSetUp.
    {
        const auto file = juce::File::createTempFile (".xml");
        KomitesEngineService service (session.getEngine(), file);
        service.setSettings (KomitesEngineService::Settings{});
        service.ensureStarted();

        const auto status = service.getStatus();
        check ("live-service notSetUp: an incomplete setup stays notSetUp",
               status.state == KomitesEngineService::State::notSetUp);
        check ("live-service notSetUp: the message names the missing item",
               status.message.contains ("the Python program"));
        file.deleteFile();
    }

    // 5. Start against the fake.
    {
        const auto file = juce::File::createTempFile (".xml");
        KomitesEngineService service (session.getEngine(), file);
        FakeKomitesEngine fake;
        startChannelsAndFake (service, fake, check, "live-service start");
        file.deleteFile();
    }

    // 6. Voice slots, one voice.
    {
        const auto file = juce::File::createTempFile (".xml");
        {
            // One voice, so the second player waits (two voices are the default since L6).
            KomitesEngineService::Settings oneVoice;
            oneVoice.voices = 1;
            oneVoice.save (file);
        }
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);

        {
            KomitesEngineService service (session.getEngine(), file);
            service.setEdit (*edit, project);
            FakeKomitesEngine fake;

            if (startChannelsAndFake (service, fake, check, "live-service voice slots"))
            {
                auto* first = project.addAudioTrack ("Komites First");
                auto* second = project.addAudioTrack ("Komites Second");

                if (first != nullptr && second != nullptr)
                {
                    first->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                    second->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                    service.syncEditPlugins();

                    const auto firstId = first->itemID.toString();
                    const auto secondId = second->itemID.toString();

                    service.setWantsLive (firstId, true);
                    service.setWantsLive (secondId, true);

                    check ("live-service voice slots: the first is live on voice 0",
                           service.getLiveState (firstId) == KomitesEngineService::PlayerLiveState::live
                               && service.getVoiceOf (firstId) == 0);
                    check ("live-service voice slots: the second waits",
                           service.getLiveState (secondId) == KomitesEngineService::PlayerLiveState::waiting
                               && service.getVoiceOf (secondId) == -1);

                    {
                        auto* voice = service.lastSentControlForTesting().getDynamicObject();
                        check ("live-service voice slots: the engine was told voice 0 is active",
                               voice != nullptr
                                   && voice->getProperty ("op").toString() == "voice"
                                   && (int) voice->getProperty ("voice") == 0
                                   && (bool) voice->getProperty ("active"));
                    }

                    service.setWantsLive (firstId, false);
                    check ("live-service voice slots: the second takes voice 0",
                           service.getLiveState (secondId) == KomitesEngineService::PlayerLiveState::live
                               && service.getVoiceOf (secondId) == 0);

                    project.deleteTrack (*second);
                    service.tickForTesting();
                    check ("live-service voice slots: removing the live player frees the slot",
                           service.getLiveState (secondId) == KomitesEngineService::PlayerLiveState::off
                               && service.getVoiceOf (secondId) == -1);
                }
                else
                {
                    check ("live-service voice slots: two player tracks are created", false);
                }
            }
        }

        file.deleteFile();
    }

    // 7. Controls.
    {
        const auto file = juce::File::createTempFile (".xml");
        {
            // One voice, so the second player waits (two voices are the default since L6).
            KomitesEngineService::Settings oneVoice;
            oneVoice.voices = 1;
            oneVoice.save (file);
        }
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);

        {
            KomitesEngineService service (session.getEngine(), file);
            service.setEdit (*edit, project);
            FakeKomitesEngine fake;

            if (startChannelsAndFake (service, fake, check, "live-service controls"))
            {
                auto* first = project.addAudioTrack ("Controls Live");
                auto* second = project.addAudioTrack ("Controls Waiting");

                if (first != nullptr && second != nullptr)
                {
                    first->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                    second->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                    service.syncEditPlugins();

                    const auto firstId = first->itemID.toString();
                    const auto secondId = second->itemID.toString();
                    service.setWantsLive (firstId, true);
                    service.setWantsLive (secondId, true);

                    check ("live-service controls: a set to the live player is written",
                           service.sendControls (firstId, makeSetMessage ("bass")));

                    auto* client = service.getClient();

                    if (client != nullptr)
                    {
                        check ("live-service controls: the fake receives the set",
                               waitFor ([&fake] { return fake.controlsReceivedForTesting (0) >= 1; }, 2000));

                        pushFrames (*client, 8);

                        check ("live-service controls: the fake applies the set with its role",
                               waitFor ([&fake]
                               {
                                   const auto applied = fake.controlsApplied (0);

                                   if (applied.isEmpty())
                                       return false;

                                   auto* object = applied.getFirst().getDynamicObject();
                                   return object != nullptr
                                          && object->getProperty ("role").toString() == "bass";
                               }, 2000));
                    }

                    check ("live-service controls: a set to a waiting player returns false",
                           ! service.sendControls (secondId, makeSetMessage ("drums")));

                    service.setWantsLive (firstId, false);

                    {
                        auto* set = service.lastSentControlForTesting().getDynamicObject();
                        check ("live-service controls: the kept set is sent on the grant",
                               set != nullptr
                                   && set->getProperty ("op").toString() == "set"
                                   && set->getProperty ("role").toString() == "drums"
                                   && (int) set->getProperty ("voice") == 0);
                    }
                }
                else
                {
                    check ("live-service controls: two player tracks are created", false);
                }
            }
        }

        file.deleteFile();
    }

    // 8. Embedding.
    {
        const auto file = juce::File::createTempFile (".xml");
        KomitesEngineService service (session.getEngine(), file);
        FakeKomitesEngine fake;

        if (startChannelsAndFake (service, fake, check, "live-service embedding"))
        {
            bool called = false;
            juce::Array<int> received;
            service.embedText ("slap bass", [&called, &received] (juce::Array<int> tokens)
            {
                received = tokens;
                called = true;
            });

            check ("live-service embedding: the callback runs within 2 s",
                   waitFor ([&called] { return called; }, 2000, true));

            bool tokensOk = received.size() == 12;

            for (int token : received)
                tokensOk = tokensOk && token >= 0 && token <= 1023;

            check ("live-service embedding: 12 tokens in 0..1023", tokensOk);

            service.stopEngine();

            bool calledNow = false;
            juce::Array<int> empty;
            empty.add (1);
            service.embedText ("slap bass", [&calledNow, &empty] (juce::Array<int> tokens)
            {
                empty = tokens;
                calledNow = true;
            });

            check ("live-service embedding: with the client stopped the callback is immediate and empty",
                   calledNow && empty.isEmpty());
        }

        file.deleteFile();
    }

    // 9. Crash and restart.
    {
        const auto folder = makeTempFolder ("KantusLiveRestart");
        const auto file = folder.getChildFile ("settings.xml");
        const auto settings = makeCompleteSettings (folder);

        KomitesEngineService service (session.getEngine(), file);
        service.setSettings (settings);

        int factoryCalls = 0;
        service.setLauncherFactoryForTesting ([&factoryCalls]
        {
            ++factoryCalls;
            return std::make_unique<FakeLauncher> (100);
        });
        service.setRestartDelaysForTesting (20, 100, 300);

        service.ensureStarted();
        check ("live-service restart: ensureStarted launches at once",
               service.getStatus().state == KomitesEngineService::State::starting && factoryCalls == 1);

        int restartsSeen = 0;
        auto lastState = service.getStatus().state;
        const auto deadline = juce::Time::getMillisecondCounter() + 5000u;

        while (service.getStatus().state != KomitesEngineService::State::stopped
               && juce::Time::getMillisecondCounter() < deadline)
        {
            service.tickForTesting();
            const auto state = service.getStatus().state;

            if (state != lastState && state == KomitesEngineService::State::restarting)
                ++restartsSeen;

            lastState = state;
            juce::Thread::sleep (5);
        }

        const auto status = service.getStatus();
        check ("live-service restart: three restarts then stopped",
               status.state == KomitesEngineService::State::stopped && restartsSeen == 3);
        check ("live-service restart: the launcher was called four times", factoryCalls == 4);
        check ("live-service restart: the message says to retry",
               status.message == "Magenta stopped three times. Click to start it again.");

        service.retry();
        check ("live-service restart: retry launches again at once",
               factoryCalls == 5 && service.getStatus().state == KomitesEngineService::State::starting);
        service.stopEngine();

        folder.deleteRecursively();
    }

    // 9b. A cold start: the process runs, but says nothing yet. Python reading PyTorch from a cold
    //     disk can hold its threads up for seconds, and a restart would only begin that again.
    {
        const auto folder = makeTempFolder ("KantusLiveColdStart");
        KomitesEngineService service (session.getEngine(), folder.getChildFile ("settings.xml"));
        service.setSettings (makeCompleteSettings (folder));

        int factoryCalls = 0;
        service.setLauncherFactoryForTesting ([&factoryCalls]
        {
            ++factoryCalls;
            return std::make_unique<FakeLauncher> (60000);
        });
        service.ensureStarted();

        const auto deadline = juce::Time::getMillisecondCounter() + 2600u;

        while (juce::Time::getMillisecondCounter() < deadline)
        {
            service.tickForTesting();
            juce::Thread::sleep (20);
        }

        check ("live-service cold start: a slow start is not taken for a crash",
               factoryCalls == 1 && service.getStatus().state == KomitesEngineService::State::starting);
        service.stopEngine();
        folder.deleteRecursively();
    }

    // 10. Taps.
    {
        auto& edit = session.getEdit();
        auto& project = session.getProjectController();
        auto* service = session.getKomitesService();

        if (service == nullptr)
        {
            check ("live-service taps: the session has a service", false);
        }
        else
        {
            for (auto* track : te::getAudioTracks (edit))
                if (track != nullptr)
                    track->state.removeProperty (KomitesController::kPlayerProp, nullptr);

            service->syncEditPlugins();

            auto* listened = project.addAudioTrack ("Tap Listened");
            auto* alsoListened = project.addAudioTrack ("Tap Also Listened");
            auto* player = project.addAudioTrack ("Tap Player");

            if (listened != nullptr && alsoListened != nullptr && player != nullptr)
            {
                service->syncEditPlugins();
                check ("live-service taps: no player adds no tap",
                       countPluginsOfType<KomitesTapPlugin> (edit) == 0
                           && countPluginsOfType<KomitesPlayerPlugin> (edit) == 0);

                edit.getUndoManager().clearUndoHistory();
                player->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                const bool undoBefore = edit.getUndoManager().canUndo();
                service->syncEditPlugins();

                auto* playerPlugin = player->pluginList.findFirstPluginOfType<KomitesPlayerPlugin>();
                auto plugins = player->pluginList.getPlugins();
                const int expectedTaps = countNonPlayerTracks (edit);

                check ("live-service taps: the player plugin is first on the player track",
                       playerPlugin != nullptr && ! plugins.isEmpty() && plugins.getFirst() == playerPlugin);
                check ("live-service taps: every other audio track has exactly one tap, last",
                       tapIsLast (*listened) && tapIsLast (*alsoListened)
                           && countPluginsOfType<KomitesTapPlugin> (edit) == expectedTaps);
                check ("live-service taps: syncing adds no undo step",
                       ! undoBefore && ! edit.getUndoManager().canUndo());

                // Tracktion sorts a track's clips and plugins through the undo manager: an order it
                // disagrees with would be put back on every tick, and take Redo each time.
                {
                    const auto settle = []
                    {
                        for (int i = 0; i < 10; ++i)
                            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
                    };

                    for (auto* track : { listened, player })
                        track->insertMIDIClip ("Clip", { te::TimePosition::fromSeconds (4.0), te::TimePosition::fromSeconds (8.0) }, nullptr);

                    service->syncEditPlugins();
                    settle();
                    kantus::undo::clearHistory (edit);
                    kantus::undo::beginTransaction (edit, "Rename");
                    listened->setName ("Renamed");
                    edit.getUndoManager().undo();

                    struct Moves final : juce::ValueTree::Listener
                    {
                        void valueTreeChildOrderChanged (juce::ValueTree&, int, int) override { ++count; }
                        int count = 0;
                    } moves;

                    edit.state.addListener (&moves);

                    for (int i = 0; i < 3; ++i)
                    {
                        service->syncEditPlugins();
                        settle();
                    }

                    edit.state.removeListener (&moves);
                    check ("live-service taps: an ordered project is left alone, and Redo survives ("
                               + juce::String (moves.count) + " moves)",
                           moves.count == 0 && edit.getUndoManager().canRedo());
                }

                if (auto inserted = createPluginWithoutUndo (edit, KitPadFilterPlugin::xmlTypeName))
                {
                    listened->pluginList.insertPlugin (inserted, -1, nullptr);
                    const bool undoBeforeInsert = edit.getUndoManager().canUndo();
                    service->syncEditPlugins();

                    check ("live-service taps: the tap is last again after another plugin is added",
                           tapIsLast (*listened)
                               && countPluginsOfType<KomitesTapPlugin> (edit) == expectedTaps);
                    check ("live-service taps: re-pinning adds no undo step",
                           edit.getUndoManager().canUndo() == undoBeforeInsert);
                }
                else
                {
                    check ("live-service taps: another plugin is inserted", false);
                }

                player->state.removeProperty (KomitesController::kPlayerProp, nullptr);
                const bool undoBeforeClear = edit.getUndoManager().canUndo();
                service->syncEditPlugins();

                check ("live-service taps: clearing the player removes every tap",
                       countPluginsOfType<KomitesTapPlugin> (edit) == 0);
                check ("live-service taps: removing the taps adds no undo step",
                       edit.getUndoManager().canUndo() == undoBeforeClear);

                project.deleteTrack (*listened);
                project.deleteTrack (*alsoListened);
                project.deleteTrack (*player);
            }
            else
            {
                check ("live-service taps: three audio tracks are created", false);
            }
        }
    }

    // 11. Plugins find the service.
    {
        auto& project = session.getProjectController();
        auto* service = session.getKomitesService();

        if (service == nullptr)
        {
            check ("live-service plugins: the session has a service", false);
        }
        else
        {
            auto* player = project.addAudioTrack ("Plugin Find Player");
            auto* listened = project.addAudioTrack ("Plugin Find Listened");

            if (player != nullptr && listened != nullptr)
            {
                player->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                service->syncEditPlugins();

                auto* playerPlugin = player->pluginList.findFirstPluginOfType<KomitesPlayerPlugin>();
                auto* tap = listened->pluginList.findFirstPluginOfType<KomitesTapPlugin>();

                if (playerPlugin != nullptr && tap != nullptr)
                {
                    const te::PluginInitialisationInfo info { te::TimePosition(), 48000.0, 512 };
                    playerPlugin->initialise (info);
                    tap->initialise (info);

                    const auto playerId = player->itemID.toString();
                    const auto listenedId = listened->itemID.toString();

                    check ("live-service plugins: the player plugin finds the service's core",
                           playerPlugin->getCore() != nullptr
                               && playerPlugin->getCore() == service->coreForTrack (playerId));
                    check ("live-service plugins: the tap finds the service's source",
                           tap->getSourceId() == service->sourceForTrack (listenedId));
                    check ("live-service plugins: the player produces audio without input",
                           playerPlugin->producesAudioWhenNoAudioInput());
                }
                else
                {
                    check ("live-service plugins: the plugins are in the edit", false);
                }

                player->state.removeProperty (KomitesController::kPlayerProp, nullptr);
                service->syncEditPlugins();
                project.deleteTrack (*player);
                project.deleteTrack (*listened);
            }
            else
            {
                check ("live-service plugins: the tracks are created", false);
            }
        }
    }

    // 12. Loop range.
    {
        auto* service = session.getKomitesService();

        if (service == nullptr)
        {
            check ("live-service loop: the session has a service", false);
        }
        else
        {
            auto& transport = session.getEdit().getTransport();
            const auto oldRange = transport.getLoopRange();
            const bool oldLooping = transport.looping.get();

            transport.setLoopRange ({ te::TimePosition::fromSeconds (2.0),
                                      te::TimePosition::fromSeconds (6.0) });
            transport.looping = true;
            service->tickForTesting();

            const auto loop = service->getHub()->getLoop();
            const auto rate = service->getHub()->getSampleRate();

            check ("live-service loop: the hub copies the transport loop at the device rate",
                   loop.looping
                       && loop.start == (std::int64_t) std::llround (2.0 * rate)
                       && loop.end == (std::int64_t) std::llround (6.0 * rate));

            transport.setLoopRange (oldRange);
            transport.looping = oldLooping;
        }
    }

    // 13. Wants live from arm and monitor.
    {
        const auto file = juce::File::createTempFile (".xml");
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);

        {
            KomitesEngineService service (session.getEngine(), file);
            service.setEdit (*edit, project);

            auto* track = project.addAudioTrack ("Monitor Player");

            if (track != nullptr)
            {
                track->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);

                project.setTrackMonitoring (*track, true);
                service.tickForTesting();

                const auto id = track->itemID.toString();
                const auto monitored = service.getLiveState (id);

                check ("live-service wants: monitoring makes the player want to be live",
                       monitored == KomitesEngineService::PlayerLiveState::waiting
                           || monitored == KomitesEngineService::PlayerLiveState::live);

                project.setTrackMonitoring (*track, false);
                service.tickForTesting();

                check ("live-service wants: monitoring off leaves it off",
                       service.getLiveState (id) == KomitesEngineService::PlayerLiveState::off);
            }
            else
            {
                check ("live-service wants: the player track is created", false);
            }
        }

        file.deleteFile();
    }

    // 15. Auto start: never without allowAutoStart; at launch if startAtLaunch; once per project
    //     when a player is there; a user stop holds it off.
    {
        const auto folder = makeTempFolder ("KantusLiveAutoStart");
        const auto file = folder.getChildFile ("settings.xml");
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);

        {
            KomitesEngineService service (session.getEngine(), file);
            auto settings = makeCompleteSettings (folder);
            settings.startAtLaunch = false;
            service.setSettings (settings);
            service.setEdit (*edit, project);

            int launches = 0;
            service.setLauncherFactoryForTesting ([&launches]
            {
                ++launches;
                return std::make_unique<FakeLauncher> (60000);
            });

            auto* track = project.addAudioTrack ("Auto Player");

            if (track != nullptr)
                track->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);

            service.tickForTesting();
            check ("live-service auto start: a player alone never starts the engine in tests",
                   launches == 0);

            service.allowAutoStart();
            check ("live-service auto start: startAtLaunch off waits for a player", launches == 0);

            service.tickForTesting();
            check ("live-service auto start: a player in the project starts it once",
                   launches == 1 && service.getStatus().state == KomitesEngineService::State::starting);

            service.stopEngine();
            service.tickForTesting();
            service.tickForTesting();
            check ("live-service auto start: a user stop is not undone", launches == 1);

            KomitesEngineService atLaunch (session.getEngine(), folder.getChildFile ("launch.xml"));
            auto launchSettings = makeCompleteSettings (folder);
            launchSettings.startAtLaunch = true;
            atLaunch.setSettings (launchSettings);

            int launchCalls = 0;
            atLaunch.setLauncherFactoryForTesting ([&launchCalls]
            {
                ++launchCalls;
                return std::make_unique<FakeLauncher> (60000);
            });
            atLaunch.allowAutoStart();
            check ("live-service auto start: startAtLaunch starts it at launch", launchCalls == 1);
            atLaunch.stopEngine();
        }

        folder.deleteRecursively();
    }

    // 16. Listens to: empty = every track but players and buses; "none" = nothing; a list = it.
    {
        const auto file = juce::File::createTempFile (".xml");
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);

        {
            KomitesEngineService service (session.getEngine(), file);
            service.setEdit (*edit, project);

            auto* drums = project.addAudioTrack ("Drums");
            auto* keys = project.addAudioTrack ("Keys");
            auto* bus = project.addAuxBusTrack ("Bus", project.allocateNextAuxBusNumber());
            auto* player = project.addAudioTrack ("Bass Player");

            if (drums != nullptr && keys != nullptr && bus != nullptr && player != nullptr)
            {
                player->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                service.tickForTesting();

                const auto playerId = player->itemID.toString();
                const auto drumsSource = service.sourceForTrack (drums->itemID.toString());
                const auto keysSource = service.sourceForTrack (keys->itemID.toString());
                const auto busSource = service.sourceForTrack (bus->itemID.toString());
                auto heard = service.selectedSourcesForTesting (playerId);
                auto hears = [&heard] (KomitesListenHub::SourceId id)
                {
                    return std::find (heard.begin(), heard.end(), id) != heard.end();
                };

                check ("live-service listens: by default it hears the tracks, not the bus",
                       hears (drumsSource) && hears (keysSource) && ! hears (busSource));

                // Another player: its takes are music like any other; live, the two would answer each other.
                if (auto* other = project.addAudioTrack ("Second Player"))
                {
                    other->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                    const auto otherSource = service.sourceForTrack (other->itemID.toString()); // as its plugin does
                    service.tickForTesting();
                    service.tickForTesting();
                    heard = service.selectedSourcesForTesting (playerId);
                    const bool takes = otherSource >= 0 && hears (otherSource);
                    project.setTrackMonitoring (*other, true);
                    service.tickForTesting();
                    service.tickForTesting();
                    heard = service.selectedSourcesForTesting (playerId);
                    check ("live-service listens: a player that plays its takes is heard, one that is live is not",
                           takes && ! hears (otherSource) && hears (drumsSource));
                    project.setTrackMonitoring (*other, false);
                    project.deleteTrack (*other);
                    service.tickForTesting();
                }

                auto stateTree = player->state.getOrCreateChildWithName (KomitesController::kStateNode, nullptr);
                stateTree.setProperty ("listensTo", "none", nullptr);
                service.tickForTesting();
                heard = service.selectedSourcesForTesting (playerId);
                check ("live-service listens: none hears nothing", heard.empty());

                stateTree.setProperty ("listensTo", keys->itemID.toString(), nullptr);
                service.tickForTesting();
                heard = service.selectedSourcesForTesting (playerId);
                check ("live-service listens: a list hears exactly it",
                       heard.size() == 1 && hears (keysSource));
            }
            else
            {
                check ("live-service listens: the tracks are created", false);
            }
        }

        file.deleteFile();
    }

    // 14. Client command line.
    {
        const auto logFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("kantus-live-command-line.log");

        {
            auto launcher = std::make_unique<FakeLauncher> (0);
            auto* recorded = launcher.get();
            KomitesEngineClient client (1);

            KomitesEngineClient::Paths paths;
            paths.pythonExe = juce::File ("C:/kantus-test/python.exe");
            paths.serverScript = juce::File ("C:/kantus-test/server.py");
            paths.portDir = juce::File ("C:/kantus-test/port");
            paths.modelDir = juce::File ("C:/kantus-test/model");
            paths.musicCocaDir = juce::File ("C:/kantus-test/musiccoca");
            paths.cacheDir = juce::File ("C:/kantus-test/cache");
            paths.rows = 2;
            paths.logFile = logFile;

            juce::String error;
            check ("live-service command line: the client starts",
                   client.start (paths, error, std::move (launcher)));
            check ("live-service command line: --rows 2 is passed",
                   recorded->command.contains ("--rows 2"));
            check ("live-service command line: --log and the quoted log path are passed",
                   recorded->command.contains ("--log \"")
                       && recorded->command.contains (logFile.getFullPathName()));
        }

        {
            auto launcher = std::make_unique<FakeLauncher> (0);
            auto* recorded = launcher.get();
            KomitesEngineClient client (1);

            KomitesEngineClient::Paths paths;
            paths.pythonExe = juce::File ("C:/kantus-test/python.exe");
            paths.serverScript = juce::File ("C:/kantus-test/server.py");
            paths.portDir = juce::File ("C:/kantus-test/port");
            paths.modelDir = juce::File ("C:/kantus-test/model");
            paths.musicCocaDir = juce::File ("C:/kantus-test/musiccoca");
            paths.cacheDir = juce::File ("C:/kantus-test/cache");

            juce::String error;
            check ("live-service command line: the client starts without a log file",
                   client.start (paths, error, std::move (launcher)));
            check ("live-service command line: --rows 1 is passed by default",
                   recorded->command.contains ("--rows 1"));
            check ("live-service command line: no --log is passed", ! recorded->command.contains ("--log"));
        }
    }

    // 17. SV-1: the service publishes the chord guide.
    {
        const auto file = juce::File::createTempFile (".xml");
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);

        {
            KomitesEngineService service (session.getEngine(), file);
            service.setEdit (*edit, project);

            auto* player = project.addAudioTrack ("Guide Player");

            if (player == nullptr)
            {
                check ("live-service SV-1 the service publishes the chord guide: player exists",
                       false);
            }
            else
            {
                player->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
                service.tickForTesting();
                const auto playerId = player->itemID.toString();
                auto core = service.coreForTrack (playerId);
                check ("live-service SV-1 the service publishes the chord guide: core exists",
                       core != nullptr);

                auto* first = ChordController::addChord (*edit, "C", 0.0, 4.0);
                auto* second = ChordController::addChord (*edit, "F", 4.0, 4.0);
                auto* third = ChordController::addChord (*edit, "G", 8.0, 4.0);
                const auto firstId = first != nullptr ? first->itemID : te::EditItemID {};
                check ("live-service SV-1 the service publishes the chord guide: three chords",
                       first != nullptr && second != nullptr && third != nullptr);

                service.tickForTesting();
                check ("live-service SV-1 the service publishes the chord guide: three segments",
                       service.chordGuideSegmentCountForTesting() == 3
                           && core != nullptr
                           && core->getChordGuideSegmentCountForTesting() == 3);

                std::vector<float> beforeTones;

                if (core != nullptr)
                    for (int tone = 0; tone < ChordGuideTimeline::kMaxTones; ++tone)
                    {
                        const auto hz = core->getChordGuideToneHzForTesting (0, tone);

                        if (hz > 0.0f)
                            beforeTones.push_back (hz);
                    }

                const bool changed = first != nullptr
                                     && ChordController::setChord (*edit, firstId, "Cmaj7");
                check ("live-service SV-1 the service publishes the chord guide: chord changes",
                       changed && ! beforeTones.empty());

                service.tickForTesting();
                std::vector<float> afterTones;

                if (core != nullptr)
                    for (int tone = 0; tone < ChordGuideTimeline::kMaxTones; ++tone)
                    {
                        const auto hz = core->getChordGuideToneHzForTesting (0, tone);

                        if (hz > 0.0f)
                            afterTones.push_back (hz);
                    }

                check ("live-service SV-1 the service publishes the chord guide: republished with new tones",
                       service.chordGuideSegmentCountForTesting() == 3
                           && core != nullptr
                           && core->getChordGuideSegmentCountForTesting() == 3
                           && afterTones != beforeTones);

                const auto toRemove = ChordController::getChords (*edit);

                for (const auto& chord : toRemove)
                    ChordController::removeChord (*edit, chord.clipId);

                service.tickForTesting();
                check ("live-service SV-1 the service publishes the chord guide: empty",
                       service.chordGuideSegmentCountForTesting() == 0
                           && core != nullptr
                           && core->getChordGuideSegmentCountForTesting() == 0);
            }
        }

        file.deleteFile();
    }

    // EN-6 changing the style embeds the energy styles.
    {
        const auto file = juce::File::createTempFile (".xml");
        auto edit = te::Edit::createSingleTrackEdit (session.getEngine());
        ProjectController project (session.getEngine(), *edit);
        KomitesEngineService service (session.getEngine(), file);
        service.setEdit (*edit, project);

        KomitesController controller (session, service);
        controller.setEdit (*edit, project);

        auto* player = controller.createPlayer ("bass_slap");
        check ("live-service EN-6 changing the style embeds the energy styles: a player exists",
               player != nullptr);

        if (player != nullptr)
        {
            auto args = juce::var (new juce::DynamicObject());
            args.getDynamicObject()->setProperty ("trackId", player->itemID.toString());
            args.getDynamicObject()->setProperty ("style", "new style words");
            controller.applyCommand ("live.set", args);

            const auto lowText = juce::String ("new style words") + KomitesController::kLowEnergySuffix;
            const auto highText = juce::String ("new style words") + KomitesController::kHighEnergySuffix;
            bool sawLow = false;
            bool sawHigh = false;

            for (const auto& request : service.getEmbedRequestsForTesting())
            {
                if (auto* object = request.getDynamicObject())
                {
                    const auto text = object->getProperty ("text").toString();

                    if (text == lowText)
                        sawLow = true;

                    if (text == highText)
                        sawHigh = true;
                }
            }

            check ("live-service EN-6 changing the style embeds the energy styles", sawLow && sawHigh);
        }

        file.deleteFile();
    }

    // Leave the session edit without Komites players or taps.
    if (auto* service = session.getKomitesService())
    {
        for (auto* track : te::getAudioTracks (session.getEdit()))
            if (track != nullptr)
                track->state.removeProperty (KomitesController::kPlayerProp, nullptr);

        service->syncEditPlugins();
    }
}

} // namespace kantus::tests
