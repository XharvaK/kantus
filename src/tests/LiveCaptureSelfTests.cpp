#include "tests/LiveCaptureSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesPlugins.h"
#include "engine/KomitesPresets.h"
#include "engine/McpToolCatalog.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/KomitesUiModel.h"
#include "ui/MainComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

namespace te = tracktion;

using Signal = std::function<void (std::int64_t, float*, float*, int)>;

bool waitFor (const std::function<bool()>& predicate, int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

    for (;;)
    {
        if (predicate())
            return true;

        if (juce::Time::getMillisecondCounter() >= deadline)
            return false;

        juce::Thread::sleep (2);
    }
}

Signal sineAt (double rate, double frequency, float amplitude)
{
    return [rate, frequency, amplitude] (std::int64_t timeline, float* left, float* right,
                                         int numSamples)
    {
        const auto twoPi = juce::MathConstants<double>::twoPi;

        for (int i = 0; i < numSamples; ++i)
        {
            const auto value = (float) (amplitude * std::sin (twoPi * frequency
                                                              * (double) (timeline + i) / rate));
            left[i] = value;
            right[i] = value;
        }
    };
}

bool sameState (const KomitesController::PlayerState& a, const KomitesController::PlayerState& b)
{
    if (a.styleTokens.size() != b.styleTokens.size())
        return false;

    for (int i = 0; i < a.styleTokens.size(); ++i)
        if (a.styleTokens[i] != b.styleTokens[i])
            return false;

    return a.presetId == b.presetId
           && a.role == b.role
           && a.styleText == b.styleText
           && a.styleLevels == b.styleLevels
           && a.follow == b.follow
           && a.styleAmount == b.styleAmount
           && a.roleStrength == b.roleStrength
           && a.variation == b.variation
           && a.range == b.range
           && a.seed == b.seed
           && a.tacet == b.tacet
           && a.tighterStyle == b.tighterStyle
           && a.listensTo == b.listensTo
           && a.mirror == b.mirror
           && a.mirrorMode == b.mirrorMode
           && a.mirrorObeysRole == b.mirrorObeysRole
           && a.coarseStyle == b.coarseStyle
           && a.fineStyle == b.fineStyle
           && a.styleLink == b.styleLink
           && a.cutoff == b.cutoff
           && a.memory == b.memory
           && a.nudge[0] == b.nudge[0] && a.nudge[1] == b.nudge[1] && a.nudge[2] == b.nudge[2]
           && a.wanderSeconds == b.wanderSeconds
           && a.listenFirstFrames == b.listenFirstFrames
           && a.timingOffsetMs == b.timingOffsetMs;
}

bool readWav (const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (manager.createReaderFor (file));

    if (reader == nullptr)
        return false;

    sampleRate = reader->sampleRate;

    if (reader->lengthInSamples <= 0 || reader->lengthInSamples > 200000000)
        return false;

    buffer.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
    return reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true);
}

double beatFor (te::Edit& edit, double seconds)
{
    return edit.tempoSequence.toBeats (te::TimePosition::fromSeconds (seconds)).inBeats();
}

te::AudioTrack* findTrack (te::Edit& edit, const juce::String& trackId)
{
    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && track->itemID.toString() == trackId)
            return track;

    return nullptr;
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
        return false;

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

struct Rig
{
    Rig (AudioSession& s, KomitesController& c, FakeKomitesEngine& engine,
         const juce::String& player)
        : session (s),
          service (*s.getKomitesService()),
          controller (c),
          project (s.getProjectController()),
          edit (s.getEdit()),
          fake (engine),
          playerId (player)
    {
    }

    ~Rig()
    {
        if (sourceTrackId.isNotEmpty())
            if (auto* track = findTrack (edit, sourceTrackId))
                project.deleteTrack (*track);
    }

    AudioSession& session;
    KomitesEngineService& service;
    KomitesController& controller;
    ProjectController& project;
    te::Edit& edit;
    FakeKomitesEngine& fake;
    juce::String playerId;

    double rate = 48000.0;
    int blockSize = 512;
    KomitesListenHub::SourceId source = -1;
    std::shared_ptr<KomitesPlayerCore> core;

    std::vector<float> outL;
    std::vector<float> outR;
    std::int64_t origin = -1;
    std::int64_t recordedEnd = 0;

    juce::String sourceTrackId;
    std::vector<float> sourceL;
    std::vector<float> sourceR;
    std::vector<float> clipL;
    std::vector<float> clipR;
    Signal clipSignal;

    int fakeStart = 0;
    std::uint64_t pushedStart = 0;

    bool waitForEngine (int timeoutMs = 5000)
    {
        return waitFor ([this]
        {
            const auto processed = (std::uint64_t) (fake.framesProcessed (0) - fakeStart);
            const auto pushed = core->getCounters().framesIn.load (std::memory_order_acquire)
                                - pushedStart;
            return processed >= pushed;
        }, timeoutMs);
    }

    bool start (const CheckFn& check)
    {
        service.setDeviceFormat (rate, blockSize);
        core = service.coreForTrack (playerId);

        if (core == nullptr)
        {
            check ("live-capture rig: the player has a core", false);
            return false;
        }

        auto* sourceTrack = project.addAudioTrack ("LC Source");

        if (sourceTrack == nullptr)
        {
            check ("live-capture rig: the source track is created", false);
            return false;
        }

        sourceTrackId = sourceTrack->itemID.toString();
        service.tickForTesting();
        source = service.getHub()->findSource (sourceTrackId);

        if (source < 0)
            source = service.sourceForTrack (sourceTrackId);

        check ("live-capture rig: the source registers in the hub", source >= 0);

        fakeStart = fake.framesProcessed (0);
        pushedStart = core->getCounters().framesIn.load (std::memory_order_acquire);

        sourceL.assign ((std::size_t) blockSize, 0.0f);
        sourceR.assign ((std::size_t) blockSize, 0.0f);
        clipL.assign ((std::size_t) blockSize, 0.0f);
        clipR.assign ((std::size_t) blockSize, 0.0f);
        return source >= 0;
    }

    void block (std::int64_t timeline, int numSamples, bool playing, const Signal& signal)
    {
        std::fill (sourceL.begin(), sourceL.begin() + numSamples, 0.0f);
        std::fill (sourceR.begin(), sourceR.begin() + numSamples, 0.0f);
        std::fill (clipL.begin(), clipL.begin() + numSamples, 0.0f);
        std::fill (clipR.begin(), clipR.begin() + numSamples, 0.0f);

        if (signal)
            signal (timeline, sourceL.data(), sourceR.data(), numSamples);

        const auto stamp = service.getHub()->stamp (timeline, numSamples, playing);

        if (playing && source >= 0)
        {
            float* sourceChannels[2] = { sourceL.data(), sourceR.data() };
            service.getHub()->write (source, stamp.stream, sourceChannels, 2, numSamples);
        }

        // What the player's own clips put on the track before the player plays.
        if (clipSignal)
            clipSignal (timeline, clipL.data(), clipR.data(), numSamples);

        float* channels[2] = { clipL.data(), clipR.data() };
        core->process (channels, 2, KomitesPlayerCore::Block { timeline, numSamples, playing, false });

        if (playing)
        {
            if (origin < 0)
                origin = stamp.stream;

            const auto required = (std::size_t) (stamp.stream + numSamples);

            if (outL.size() < required)
            {
                outL.resize (required, 0.0f);
                outR.resize (required, 0.0f);
            }

            for (int i = 0; i < numSamples; ++i)
            {
                outL[(std::size_t) (stamp.stream + i)] = clipL[(std::size_t) i];
                outR[(std::size_t) (stamp.stream + i)] = clipR[(std::size_t) i];
            }

            recordedEnd = std::max (recordedEnd, stamp.stream + numSamples);
        }
    }

    void play (std::int64_t from, std::int64_t length, const Signal& signal,
               std::int64_t loopStart = -1, std::int64_t loopEnd = -1)
    {
        auto timeline = from;
        auto remaining = length;

        while (remaining > 0)
        {
            auto numSamples = (int) juce::jmin<std::int64_t> (blockSize, remaining);

            if (loopStart >= 0 && loopEnd > loopStart && timeline + numSamples > loopEnd)
                numSamples = (int) (loopEnd - timeline);

            block (timeline, numSamples, true, signal);
            controller.pumpCapture();
            waitForEngine();

            timeline += numSamples;
            remaining -= numSamples;

            if (loopStart >= 0 && loopEnd > loopStart && timeline >= loopEnd)
                timeline = loopStart;
        }
    }

    void stopAndFinalise()
    {
        controller.setTransportForTesting (false, false);
        controller.pumpCapture();
        controller.forgetTestOverridesForTesting();
    }

    std::vector<ProjectController::TakeFolderInfo> folders (te::AudioTrack& track) const
    {
        return project.getTakeFolders (track);
    }
};

/** Starts from an empty project, as a run of this suite alone does. Earlier suites in a full
    run can leave more audio tracks than the listen hub has sources (64); the hub reuses a
    freed slot only after kReuseAfterMs, so that wait is taken once here. */
void startFromEmptyProject (AudioSession& session)
{
    session.getProjectController().resetToEmptyProject (session.getPluginHostManager());

    if (auto* service = session.getKomitesService())
        service->tickForTesting();

    juce::Thread::sleep ((int) KomitesListenHub::kReuseAfterMs + 100);
}

} // namespace

void runLiveCaptureSelfTests (AudioSession& session, const CheckFn& check)
{
    startFromEmptyProject (session);
    using namespace kantus::komites;

    const auto* preset = KomitesPresets::find ("bass_slap");
    check ("live-capture setup: the bass preset exists", preset != nullptr);

    auto* service = session.getKomitesService();
    auto* controller = session.getKomitesController();

    check ("live-capture setup: the session has a service and a controller",
           service != nullptr && controller != nullptr);

    if (preset == nullptr || service == nullptr || controller == nullptr)
        return;

    auto& project = session.getProjectController();
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();

    FakeKomitesEngine fake;

    if (! startChannelsAndFake (*service, fake, check, "live-capture"))
        return;

    // 1. createPlayer.
    {
        const auto tracksBefore = te::getAudioTracks (edit).size();
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-capture: createPlayer adds one player track",
               player != nullptr && te::getAudioTracks (edit).size() == tracksBefore + 1);

        if (player != nullptr)
        {
            check ("live-capture: the track carries kantusKomitesPlayer",
                   KomitesController::isPlayerTrack (*player)
                       && (bool) player->state.getProperty (KomitesController::kPlayerProp, false));

            auto plugins = player->pluginList.getPlugins();
            check ("live-capture: KomitesPlayerPlugin sits first",
                   ! plugins.isEmpty()
                       && dynamic_cast<KomitesPlayerPlugin*> (plugins.getFirst().get()) != nullptr);

            auto state = controller->getState (*player);
            check ("live-capture: the state comes from the preset",
                   state.has_value() && state->role == "bass"
                       && state->styleText == preset->prompt && state->styleLevels == 6);

            check ("live-capture: the undo step is named New Komites Player",
                   undoManager.getUndoDescription() == "New Magenta Player");

            const auto undoneId = player->itemID.toString();
            check ("live-capture: undo removes the whole player", undoManager.undo());
            check ("live-capture: the track list is back where it was",
                   te::getAudioTracks (edit).size() == tracksBefore
                       && findTrack (edit, undoneId) == nullptr);
        }

        const auto tracksNow = te::getAudioTracks (edit).size();
        auto* unknown = controller->createPlayer ("no_such_preset");
        check ("live-capture: an unknown preset returns null and adds nothing",
               unknown == nullptr && te::getAudioTracks (edit).size() == tracksNow);
    }

    // 2. State round trip.
    auto* player = controller->createPlayer ("bass_slap");
    check ("live-capture state: a player exists", player != nullptr);

    if (player == nullptr)
        return;

    const auto playerId = player->itemID.toString();

    {
        KomitesController::PlayerState state;
        state.presetId = "custom";
        state.role = "drums";
        state.styleText = "a deep pocket groove";
        state.styleTokens = { 11, 22, 33, 44, 55, 66, 77, 88, 99, 111, 222, 333 };
        state.styleLevels = 9;
        state.follow = 1.5f;
        state.styleAmount = 2.25f;
        state.roleStrength = 1.75f;
        state.variation = 0.8f;
        state.range = 44;
        state.seed = 1234;
        state.tacet = true;
        state.tighterStyle = true;
        state.listensTo = { "listened-one", "listened-two" };
        state.mirror = -0.5f;
        state.mirrorMode = "classic";
        state.mirrorObeysRole = true;
        state.coarseStyle = 0.25f;
        state.fineStyle = -0.25f;
        state.styleLink = true;
        state.cutoff = 7;
        state.memory = 0.75f;
        state.nudge[0] = 1;
        state.nudge[1] = 2;
        state.nudge[2] = 3;
        state.wanderSeconds = 2.5f;
        state.listenFirstFrames = 9;
        state.timingOffsetMs = -12;

        check ("live-capture state: setState succeeds", controller->setState (*player, state));
        auto readBack = controller->getState (*player);
        check ("live-capture state: every field round-trips",
               readBack.has_value() && sameState (*readBack, state));

        auto message = KomitesController::buildSetMessage (state, 2);
        auto* object = message.getDynamicObject();
        auto style = object != nullptr ? object->getProperty ("style") : juce::var();
        auto* styleObject = style.getDynamicObject();
        auto* tokens = styleObject != nullptr ? styleObject->getProperty ("tokens").getArray() : nullptr;
        auto* nudges = object != nullptr ? object->getProperty ("styleNudge").getArray() : nullptr;

        check ("live-capture state: the set message carries every field",
               object != nullptr
                   && object->getProperty ("op").toString() == "set"
                   && (int) object->getProperty ("voice") == 2
                   && (int) object->getProperty ("at") == -1
                   && object->getProperty ("role").toString() == "drums"
                   && tokens != nullptr && tokens->size() == 12
                   && (int) object->getProperty ("styleLevels") == 9
                   && std::abs ((double) object->getProperty ("cfgStyle") - 2.25) < 1.0e-6
                   && std::abs ((double) object->getProperty ("cfgAudio") - 1.5) < 1.0e-6
                   && std::abs ((double) object->getProperty ("cfgRole") - 1.75) < 1.0e-6
                   && std::abs ((double) object->getProperty ("temperature") - 0.8) < 1.0e-6
                   && (int) object->getProperty ("topK") == 44
                   && (int) object->getProperty ("seed") == 1234
                   && (bool) object->getProperty ("tacet")
                   && (bool) object->getProperty ("tighterStyle")
                   && std::abs ((double) object->getProperty ("mirror") + 0.5) < 1.0e-6
                   && object->getProperty ("mirrorMode").toString() == "classic"
                   && (bool) object->getProperty ("mirrorObeysRole")
                   && std::abs ((double) object->getProperty ("coarseStyle") - 0.25) < 1.0e-6
                   && std::abs ((double) object->getProperty ("fineStyle") + 0.25) < 1.0e-6
                   && (bool) object->getProperty ("styleLink")
                   && (int) object->getProperty ("cutoff") == 7
                   && std::abs ((double) object->getProperty ("memory") - 0.75) < 1.0e-6
                   && nudges != nullptr && nudges->size() == 3
                   && (int) nudges->getUnchecked (0) == 1
                   && (int) nudges->getUnchecked (1) == 2
                   && (int) nudges->getUnchecked (2) == 3
                   && std::abs ((double) object->getProperty ("wander") - 2.5) < 1.0e-6
                   && (int) object->getProperty ("listenFirstFrames") == 9
                   && ! object->hasProperty ("timingOffsetMs"));

        auto withoutTokens = state;
        withoutTokens.styleTokens.clear();
        auto textMessage = KomitesController::buildSetMessage (withoutTokens, 0);
        auto* textObject = textMessage.getDynamicObject();
        auto textStyle = textObject != nullptr ? textObject->getProperty ("style") : juce::var();
        auto* textStyleObject = textStyle.getDynamicObject();
        check ("live-capture state: no tokens sends the style as text",
               textStyleObject != nullptr
                   && textStyleObject->getProperty ("text").toString() == "a deep pocket groove"
                   && ! textStyleObject->hasProperty ("tokens"));

        auto withoutSeed = state;
        withoutSeed.seed = 0;
        auto seedless = KomitesController::buildSetMessage (withoutSeed, 0);
        auto* seedObject = seedless.getDynamicObject();
        check ("live-capture state: seed 0 leaves the field out",
               seedObject != nullptr && ! seedObject->hasProperty ("seed"));
    }

    {
        juce::ValueTree tree (KomitesController::kStateNode);
        tree.setProperty ("presetId", "saved-before", nullptr);
        tree.setProperty ("role", "drums", nullptr);

        KomitesController::PlayerState expected;
        expected.presetId = "saved-before";
        expected.role = "drums";

        check ("live-capture state: a tree with two fields reads back with defaults",
               sameState (KomitesController::PlayerState::fromValueTree (tree), expected));
    }

    // 3. One take with R, and 6. its metadata.
    {
        auto state = controller->getState (*player);
        check ("live-capture take: the player state is readable", state.has_value());

        if (state.has_value())
        {
            state->role = "bass";
            state->styleText = "bass groove";
            state->styleTokens.clear();
            state->seed = 4242;
            state->listensTo.clear();
            controller->setState (*player, *state);
        }

        project.setTrackArmed (*player, true);
        controller->setTransportForTesting (true, true);
        service->tickForTesting();

        check ("live-capture take: the player is live",
               service->getLiveState (playerId)
                   == KomitesEngineService::PlayerLiveState::live);

        Rig rig (session, *controller, fake, playerId);

        if (rig.start (check))
        {
            // The round-trip above saved Timing at -12 ms while the player was idle. Going
            // live must bring it to the new core; then put it back on the grid, live, for
            // the placement checks below (overnight audit A5-03, lead follow-up).
            controller->pumpCapture();
            const auto idleOffset = rig.core->getTimingOffsetSamplesForTesting();
            check ("live-capture take: a Timing offset saved while idle reaches the live core",
                   idleOffset == (std::int64_t) std::llround (-12.0 * rig.rate / 1000.0));

            if (auto onGrid = controller->getState (*player))
            {
                onGrid->timingOffsetMs = 0;
                controller->setState (*player, *onGrid);
            }

            check ("live-capture take: a Timing change while live reaches the core at once",
                   rig.core->getTimingOffsetSamplesForTesting() == 0);

            const auto start = (std::int64_t) std::llround (2.0 * rig.rate);
            const auto length = (std::int64_t) std::llround (8.0 * rig.rate);
            rig.play (start, length, sineAt (rig.rate, 330.0, 0.5f));
            rig.stopAndFinalise();

            const auto& counters = rig.core->getCounters();
            check ("live-capture take: the core pushed frames",
                   counters.framesIn.load() > 0);
            check ("live-capture take: the core placed answers",
                   counters.framesOut.load() > 0);
            check ("live-capture take: no late or stale frames",
                   counters.lateFrames.load() == 0 && counters.staleDropped.load() == 0);

            const auto selected = service->selectedSourcesForTesting (playerId);
            check ("live-capture take: the player has at least one source",
                   ! selected.empty());
            check ("live-capture take: the player listens to the source",
                   std::find (selected.begin(), selected.end(), rig.source) != selected.end());
            check ("live-capture take: the source ring saw the signal",
                   service->getHub()->getPeak (rig.source) > 0.01f);

            auto folders = rig.folders (*player);
            check ("live-capture take: one folder with one take",
                   folders.size() == 1 && folders[0].takes.size() == 1);

            if (folders.size() == 1 && folders[0].takes.size() == 1)
            {
                const auto& take = folders[0].takes[0];
                check ("live-capture take: the take starts at the beat of timeline 2 s",
                       std::abs (take.startBeat - beatFor (edit, 2.0)) < 1.0e-6);

                juce::AudioBuffer<float> audio;
                double sampleRate = 0.0;
                const bool read = readWav (take.audioFile, audio, sampleRate);
                check ("live-capture take: the take WAV reads back", read);

                if (read)
                {
                    check ("live-capture take: the WAV holds the 8 s pass",
                           audio.getNumChannels() == 2
                               && std::abs (audio.getNumSamples() - (int) length) <= 1
                               && sampleRate == rig.rate);

                    bool equal = rig.origin >= 0;

                    if (equal)
                        for (int i = 0; i < audio.getNumSamples(); ++i)
                        {
                            const auto expected = rig.outL[(std::size_t) (rig.origin + i)];

                            if (std::abs (audio.getSample (0, i) - expected) > 1.0e-7f)
                            {
                                equal = false;
                                break;
                            }
                        }

                    check ("live-capture take: the WAV equals the player's output", equal);

                    const auto lead = 6 * (int) std::llround (rig.rate / 25.0);
                    bool quietLead = true;

                    for (int i = 0; i < lead && i < audio.getNumSamples(); ++i)
                        if (std::abs (audio.getSample (0, i)) > 1.0e-7f)
                            quietLead = false;

                    bool echoLater = false;

                    for (int i = lead; i < audio.getNumSamples(); ++i)
                        if (std::abs (audio.getSample (0, i)) > 1.0e-4f)
                            echoLater = true;

                    check ("live-capture take: the first six frames are silent", quietLead);
                    check ("live-capture take: the echo is audible later", echoLater);
                }

                auto metadata = juce::JSON::parse (take.metadataJson);
                auto* metadataObject = metadata.getDynamicObject();
                check ("live-capture metadata: role, style text and seed are on the take",
                       metadataObject != nullptr
                           && metadataObject->getProperty ("role").toString() == "bass"
                           && metadataObject->getProperty ("styleText").toString() == "bass groove"
                           && (int) metadataObject->getProperty ("seed") == 4242);

                // The track's own clips put 440 Hz on it. How far is what you hear from that, over
                // two seconds (past the first half second, so past any crossfade)?
                const auto offFromClip = [&] (double fromSeconds, bool recording)
                {
                    controller->setTransportForTesting (true, recording);
                    service->tickForTesting();
                    controller->pumpCapture(); // the 100 ms timer has seen the clips before you press Play
                    rig.clipSignal = sineAt (rig.rate, 440.0, 0.5f);
                    const auto from = (std::int64_t) std::llround (fromSeconds * rig.rate);
                    const auto heardFrom = rig.outL.size();
                    rig.play (from, (std::int64_t) std::llround (2.0 * rig.rate),
                              sineAt (rig.rate, 330.0, 0.5f));
                    rig.clipSignal = nullptr;

                    const auto settle = (std::size_t) std::llround (0.5 * rig.rate);
                    float off = rig.outL.size() > heardFrom + settle ? 0.0f : -1.0f;

                    for (auto i = heardFrom + settle; i < rig.outL.size(); ++i)
                    {
                        const auto timeline = from + (std::int64_t) (i - heardFrom);
                        const auto clip = (float) (0.5 * std::sin (juce::MathConstants<double>::twoPi * 440.0
                                                                   * (double) timeline / rig.rate));
                        off = juce::jmax (off, std::abs (rig.outL[i] - clip));
                    }

                    return off;
                };

                // R is still on, as it is after recording.
                const auto overTake = offFromClip (2.0, false);
                check ("live-capture playback: a recorded take is heard, not new material over it (off by "
                           + juce::String (overTake, 3) + ")",
                       overTake >= 0.0f && overTake < 1.0e-3f);
                komites::ui::TrackFacts heard;
                heard.live = KomitesEngineService::PlayerLiveState::live;
                heard.takeHeard = rig.core->isOwnPartHeard();
                check ("live-capture playback: the badge says the take plays",
                       komites::ui::trackStateFor (heard).text == "Plays its take");

                rig.stopAndFinalise();
                check ("live-capture playback: playing the take back leaves nothing new to keep",
                       rig.folders (*player).size() == 1 && ! controller->hasPassToKeep (*player));

                const auto pastTake = offFromClip (11.0, false);
                check ("live-capture playback: after the take ends the player is heard again (off by "
                           + juce::String (pastTake, 3) + ")",
                       pastTake > 0.1f);
                rig.stopAndFinalise();

                for (auto* clip : player->getClips())
                    clip->setMuted (true);

                const auto overMuted = offFromClip (2.0, false);
                check ("live-capture playback: a muted take lets the player be heard (off by "
                           + juce::String (overMuted, 3) + ")",
                       overMuted > 0.1f);
                rig.stopAndFinalise();

                for (auto* clip : player->getClips())
                    clip->setMuted (false);

                const auto recordingOver = offFromClip (2.0, true);
                check ("live-capture playback: recording over a take, the player is heard (off by "
                           + juce::String (recordingOver, 3) + ")",
                       recordingOver > 0.1f);
                rig.stopAndFinalise();
            }
        }

        project.setTrackArmed (*player, false);
        project.deleteTrack (*player);
        controller->pumpCapture();
        player = nullptr;
    }

    // 4. Three laps.
    {
        auto* loopPlayer = controller->createPlayer ("drums_funk");
        check ("live-capture laps: a loop player exists", loopPlayer != nullptr);

        if (loopPlayer != nullptr)
        {
            const auto oldRange = edit.getTransport().getLoopRange();
            const auto oldLooping = edit.getTransport().looping.get();

            const auto loopStart = (std::int64_t) std::llround (4.0 * 48000.0);
            const auto loopEnd = (std::int64_t) std::llround (8.0 * 48000.0);

            edit.getTransport().setLoopRange ({ te::TimePosition::fromSeconds (4.0),
                                                te::TimePosition::fromSeconds (8.0) });
            edit.getTransport().looping = true;

            project.setTrackArmed (*loopPlayer, true);
            controller->setTransportForTesting (true, true);
            service->tickForTesting();

            Rig rig (session, *controller, fake, loopPlayer->itemID.toString());

            if (rig.start (check))
            {
                check ("live-capture laps: the hub holds the 4 s .. 8 s loop",
                       service->getHub()->getLoop().looping
                           && service->getHub()->getLoop().start == loopStart
                           && service->getHub()->getLoop().end == loopEnd);

                // 1.5 laps, then the capturing pass is the current lap: 4 s .. 6 s, take 1.
                const auto firstPart = (std::int64_t) std::llround (6.0 * rig.rate);
                const auto signal = sineAt (rig.rate, 220.0, 0.4f);
                rig.play (loopStart, firstPart, signal, loopStart, loopEnd);
                controller->pumpCapture();
                const auto capturing = controller->getCapturingPass (*loopPlayer);
                check ("live-capture laps: the capturing pass is the current lap so far",
                       capturing.has_value() && std::abs (capturing->startSeconds - 4.0) < 1.0e-6
                           && std::abs (capturing->endSeconds - 6.0) < 0.02
                           && capturing->takeNumber == 1);

                const auto total = (std::int64_t) std::llround (12.5 * rig.rate);
                rig.play (loopStart + (firstPart - (loopEnd - loopStart)), total - firstPart, signal,
                          loopStart, loopEnd);
                rig.stopAndFinalise();
                check ("live-capture laps: no capturing pass once stopped",
                       ! controller->getCapturingPass (*loopPlayer).has_value());

                auto folders = rig.folders (*loopPlayer);
                check ("live-capture laps: three full laps give three takes in one folder",
                       folders.size() == 1 && folders[0].takes.size() == 3);

                bool rangesOk = folders.size() == 1 && folders[0].takes.size() == 3;
                const auto expectedStart = beatFor (edit, 4.0);
                const auto expectedLength = beatFor (edit, 8.0) - expectedStart;

                if (folders.size() == 1)
                    for (const auto& take : folders[0].takes)
                    {
                        if (std::abs (take.startBeat - expectedStart) > 1.0e-6
                            || std::abs (take.lengthBeats - expectedLength) > 1.0e-6)
                            rangesOk = false;

                        juce::AudioBuffer<float> audio;
                        double sampleRate = 0.0;

                        if (! readWav (take.audioFile, audio, sampleRate)
                            || std::abs (audio.getNumSamples() - (int) (loopEnd - loopStart)) > 1)
                            rangesOk = false;
                    }

                check ("live-capture laps: every take covers the loop range", rangesOk);
            }

            edit.getTransport().setLoopRange (oldRange);
            edit.getTransport().looping = oldLooping;
            project.setTrackArmed (*loopPlayer, false);
            project.deleteTrack (*loopPlayer);
            controller->pumpCapture();
        }
    }

    // 5. Keep last pass without R, and 7. undo.
    {
        auto* keptPlayer = controller->createPlayer ("bass_slap");
        check ("live-capture keep: a player exists", keptPlayer != nullptr);

        if (keptPlayer != nullptr)
        {
            controller->setTransportForTesting (true, false);
            project.setTrackMonitoring (*keptPlayer, true);
            service->tickForTesting();

            Rig rig (session, *controller, fake, keptPlayer->itemID.toString());

            if (rig.start (check))
            {
                check ("live-capture keep: monitoring alone makes the player live",
                       service->getLiveState (keptPlayer->itemID.toString())
                           == KomitesEngineService::PlayerLiveState::live);
                rig.play (0, (std::int64_t) std::llround (5.0 * rig.rate),
                          sineAt (rig.rate, 180.0, 0.3f));
                rig.stopAndFinalise();

                check ("live-capture keep: no take is written without R",
                       project.getTakeFolders (*keptPlayer).empty());

                juce::String error;
                juce::String folderId;
                int takeIndex = -1;
                const bool kept = controller->keepLast (*keptPlayer, error, &folderId, &takeIndex);

                check ("live-capture keep: keepLast writes one take",
                       kept && error.isEmpty() && folderId.isNotEmpty() && takeIndex == 0);

                auto folders = project.getTakeFolders (*keptPlayer);
                check ("live-capture keep: the kept take is in a new folder",
                       folders.size() == 1 && folders[0].takes.size() == 1);

                if (folders.size() == 1 && folders[0].takes.size() == 1 && rig.origin >= 0)
                {
                    juce::AudioBuffer<float> audio;
                    double sampleRate = 0.0;
                    const bool read = readWav (folders[0].takes[0].audioFile, audio, sampleRate);

                    bool equal = read && audio.getNumSamples() == (int) (5 * rig.rate);

                    if (equal)
                        for (int i = 0; i < audio.getNumSamples(); ++i)
                        {
                            const auto expected = rig.outL[(std::size_t) (rig.origin + i)];

                            if (std::abs (audio.getSample (0, i) - expected) > 1.0e-7f)
                            {
                                equal = false;
                                break;
                            }
                        }

                    check ("live-capture keep: the kept audio equals what played", equal);
                }

                const auto takeCountBeforeUndo = project.getTakeFolders (*keptPlayer).size();
                check ("live-capture undo: one undo removes the kept take and its folder",
                       takeCountBeforeUndo == 1 && undoManager.undo()
                           && project.getTakeFolders (*keptPlayer).empty());
            }

            project.setTrackMonitoring (*keptPlayer, false);
            project.deleteTrack (*keptPlayer);
            controller->pumpCapture();
        }
    }

    // 5c. Keep last pass while cycling (no R): the newest complete lap, over the cycle range.
    {
        auto* cyclePlayer = controller->createPlayer ("bass_slap");
        check ("live-capture keep cycle: a player exists", cyclePlayer != nullptr);

        if (cyclePlayer != nullptr)
        {
            const auto oldRange = edit.getTransport().getLoopRange();
            const auto oldLooping = edit.getTransport().looping.get();
            edit.getTransport().setLoopRange ({ te::TimePosition::fromSeconds (4.0),
                                                te::TimePosition::fromSeconds (8.0) });
            edit.getTransport().looping = true;

            controller->setTransportForTesting (true, false);
            project.setTrackMonitoring (*cyclePlayer, true);
            service->tickForTesting();

            Rig rig (session, *controller, fake, cyclePlayer->itemID.toString());

            if (rig.start (check))
            {
                const auto loopStart = (std::int64_t) std::llround (4.0 * rig.rate);
                const auto loopEnd = (std::int64_t) std::llround (8.0 * rig.rate);
                const auto loopLength = loopEnd - loopStart;

                // Two full laps and 1.5 s of a third: the kept take is lap 1, complete.
                rig.play (loopStart, 2 * loopLength + (std::int64_t) std::llround (1.5 * rig.rate),
                          sineAt (rig.rate, 150.0, 0.3f), loopStart, loopEnd);
                rig.stopAndFinalise();

                juce::String error;
                const bool kept = controller->keepLast (*cyclePlayer, error);
                auto folders = project.getTakeFolders (*cyclePlayer);
                check ("live-capture keep cycle: one take over the cycle range",
                       kept && folders.size() == 1 && folders[0].takes.size() == 1
                           && std::abs (folders[0].takes[0].startBeat - beatFor (edit, 4.0)) < 1.0e-6);

                if (kept && folders.size() == 1 && folders[0].takes.size() == 1 && rig.origin >= 0)
                {
                    juce::AudioBuffer<float> audio;
                    double sampleRate = 0.0;
                    bool equal = readWav (folders[0].takes[0].audioFile, audio, sampleRate)
                                 && audio.getNumSamples() == (int) loopLength;

                    for (int i = 0; equal && i < audio.getNumSamples(); ++i)
                        if (std::abs (audio.getSample (0, i)
                                      - rig.outL[(std::size_t) (rig.origin + loopLength + i)]) > 1.0e-7f)
                            equal = false;

                    check ("live-capture keep cycle: the take is the second lap, sample for sample", equal);
                }
            }

            edit.getTransport().setLoopRange (oldRange);
            edit.getTransport().looping = oldLooping;
            project.setTrackMonitoring (*cyclePlayer, false);
            project.deleteTrack (*cyclePlayer);
            controller->pumpCapture();
        }
    }

    // 5e. The one Keep: when the transport stops, the main window offers what the players played.
    {
        std::vector<te::AudioTrack*> band { controller->createPlayer ("bass_slap", "Bass"),
                                            controller->createPlayer ("drums_funk", "Drums"),
                                            controller->createPlayer ("keys_rhodes", "Quiet") };
        const bool made = band[0] != nullptr && band[1] != nullptr && band[2] != nullptr;
        check ("live-capture keep bar: the players exist", made);

        if (made)
        {
            auto resting = *controller->getState (*band[2]);
            resting.tacet = true;
            controller->setState (*band[2], resting);
        }

        session.forgetWhatWasPlayed(); // earlier suites played in this session
        const double beforeTheyPlayed = juce::Time::getMillisecondCounterHiRes() / 1000.0;

        for (std::size_t i = 0; made && i < band.size(); ++i)
        {
            controller->setTransportForTesting (true, false);
            project.setTrackMonitoring (*band[i], true);
            service->tickForTesting();
            Rig rig (session, *controller, fake, band[i]->itemID.toString());

            if (rig.start (check))
                // The stand-in rests from its second frame on, so the resting one hears nothing in
                // its first: no band, and it starts after the beat guide's first beat.
                rig.play (i == 2 ? (std::int64_t) std::llround (0.25 * rig.rate) : 0, (std::int64_t) std::llround (3.0 * rig.rate),
                          sineAt (rig.rate, 180.0, i == 2 ? 0.0f : 0.3f));

            rig.stopAndFinalise();
            project.setTrackMonitoring (*band[i], false);
            service->tickForTesting();
        }

        if (made)
        {
            check ("live-capture keep bar: a pass has a length, a silent one has none",
                   std::abs (controller->getPassSeconds (*band[0]) - 3.0) < 0.2
                       && std::abs (controller->getPassSeconds (*band[1]) - 3.0) < 0.2
                       && juce::exactlyEqual (controller->getPassSeconds (*band[2]), 0.0));

            MainComponent mainView (session);
            mainView.setHeadlessDialogMode (true);
            mainView.setSize (1600, 1000);
            const auto ending = " just played" + juce::String::fromUTF8 (" \xc2\xb7 ") + "Shift+R keeps";
            const auto line = "Bass and Drums" + ending;
            const auto stopAfterPlaying = [&] (bool theyPlayed)
            {
                edit.getTransport().play (false);
                mainView.runKeepBarTickForTest();
                const bool hiddenWhilePlaying = mainView.getKeepBarTextForTest().isEmpty();
                edit.getTransport().stop (false, false);

                // The passes above were played block by block, before this transport ran.
                if (auto roll = session.getLastRoll(); roll.has_value() && theyPlayed)
                {
                    roll->startedAt = beforeTheyPlayed;
                    session.setRollForTest (roll);
                }

                mainView.runKeepBarTickForTest();
                return hiddenWhilePlaying;
            };

            mainView.runKeepBarTickForTest();
            const bool quietBefore = mainView.getKeepBarTextForTest().isEmpty();
            const bool offered = stopAfterPlaying (true) && mainView.getKeepBarTextForTest() == line;
            check ("live-capture keep bar: stopping offers the players that played ("
                       + mainView.getKeepBarTextForTest() + ")",
                   quietBefore && offered);

            // Play takes the offer away. A stop brings it back only for who played meanwhile.
            check ("live-capture keep bar: a pass from before the last Play is not offered",
                   stopAfterPlaying (false) && mainView.getKeepBarTextForTest().isEmpty());

            // Your own notes and your guitar join the players', in the same step.
            auto* keys = project.addMidiTrack ("Own Keys");
            project.setTrackArmed (*keys, true);
            session.pushRetrospectiveMidiForTest (60, 100, true, 0.2);
            session.pushRetrospectiveMidiForTest (60, 0, false, 0.1);
            auto* guitar = project.addAudioTrack ("Own Guitar");
            session.pushRetrospectiveAudioForTest (48000, 0.3f);
            mainView.selectTrackForTest (te::getAudioTracks (edit).indexOf (guitar));
            const bool again = stopAfterPlaying (true)
                               && mainView.getKeepBarTextForTest() == "Bass, Drums and you" + ending;
            const bool handled = mainView.keyPressed (juce::KeyPress ('R', juce::ModifierKeys::shiftModifier, 'R'));
            const auto takesOf = [&project] (te::AudioTrack& track) { return (int) project.getTakeFolders (track).size(); };
            check ("live-capture keep bar: Shift+R keeps every player's pass and what you played",
                   again && handled && takesOf (*band[0]) == 1 && takesOf (*band[1]) == 1 && takesOf (*band[2]) == 0
                       && keys->getClips().size() == 1 && guitar->getClips().size() == 1
                       && mainView.getLastNoticeForTest() == "Kept a take of Bass and Drums, and what you played.");

            mainView.runKeepBarTickForTest();
            check ("live-capture keep bar: a kept pass is offered no more", mainView.getKeepBarTextForTest().isEmpty());

            // With nothing left to keep, the one that rested is named, so nobody waits for its part.
            mainView.selectTrackForTest (te::getAudioTracks (edit).indexOf (guitar));
            mainView.keyPressed (juce::KeyPress ('R', juce::ModifierKeys::shiftModifier, 'R'));
            check ("live-capture keep bar: Shift+R says who made no sound (" + mainView.getLastNoticeForTest() + ")",
                   mainView.getLastNoticeForTest() == "Quiet made no sound since you pressed Play.");

            const bool undone = undoManager.undo();
            check ("live-capture keep bar: one undo takes it all back",
                   undone && takesOf (*band[0]) == 0 && takesOf (*band[1]) == 0 && keys->getClips().isEmpty()
                       && guitar->getClips().isEmpty());
            session.clearRetrospectiveCapture();
            session.setRollForTest ({});
            project.deleteTrack (*keys);
            project.deleteTrack (*guitar);
        }

        for (auto* track : band)
            if (track != nullptr)
                project.deleteTrack (*track);

        controller->pumpCapture();
    }

    // 5d. A slider gesture is one undo step.
    {
        auto* gesturePlayer = controller->createPlayer ("bass_slap");

        if (gesturePlayer != nullptr)
        {
            auto before = controller->getState (*gesturePlayer);
            auto state = *before;
            state.follow = 1.0f;
            controller->setState (*gesturePlayer, state, KomitesController::Undo::gestureStart);
            state.follow = 1.5f;
            controller->setState (*gesturePlayer, state, KomitesController::Undo::gestureContinue);
            state.follow = 2.0f;
            controller->setState (*gesturePlayer, state, KomitesController::Undo::gestureEnd);

            const bool changed = std::abs (controller->getState (*gesturePlayer)->follow - 2.0f) < 1.0e-6f;
            undoManager.undo();
            const auto after = controller->getState (*gesturePlayer);
            check ("live-capture gesture: three changes in one gesture undo in one step",
                   changed && after.has_value() && std::abs (after->follow - before->follow) < 1.0e-6f);

            project.deleteTrack (*gesturePlayer);
            controller->pumpCapture();
        }
        else
        {
            check ("live-capture gesture: a player exists", false);
        }
    }

    // 5b. live.keepLast on a player that never played.
    {
        auto* idlePlayer = controller->createPlayer ("bass_slap");
        check ("live-capture keep: an idle player exists", idlePlayer != nullptr);

        if (idlePlayer != nullptr)
        {
            auto args = juce::var (new juce::DynamicObject());
            args.getDynamicObject()->setProperty ("trackId", idlePlayer->itemID.toString());
            auto reply = controller->applyCommand ("live.keepLast", args);
            auto* object = reply.getDynamicObject();

            check ("live-capture keep: nothing_played for a player that never played",
                   object != nullptr && ! (bool) object->getProperty ("ok")
                       && object->getProperty ("error").toString() == "nothing_played");

            project.deleteTrack (*idlePlayer);
            controller->pumpCapture();
        }
    }

    // 8. Commands.
    {
        CommandService commands (session);

        auto createArgs = juce::var (new juce::DynamicObject());
        createArgs.getDynamicObject()->setProperty ("preset", "drums_funk");

        auto created = commands.execute ("live.create", createArgs);
        const auto trackId = created.readback.getDynamicObject() != nullptr
                                 ? created.readback.getDynamicObject()->getProperty ("trackId").toString()
                                 : juce::String();

        check ("live-capture commands: live.create makes a player and returns its trackId",
               created.status == "applied" && trackId.isNotEmpty()
                   && findTrack (edit, trackId) != nullptr);

        auto* commandPlayer = findTrack (edit, trackId);

        if (commandPlayer != nullptr)
        {
            auto setArgs = juce::var (new juce::DynamicObject());
            setArgs.getDynamicObject()->setProperty ("trackId", trackId);
            setArgs.getDynamicObject()->setProperty ("variation", 1.2);
            setArgs.getDynamicObject()->setProperty ("tighterStyle", true);

            auto set = commands.execute ("live.set", setArgs);
            auto state = controller->getState (*commandPlayer);

            check ("live-capture commands: live.set changes the state",
                   set.status == "applied" && state.has_value()
                       && std::abs (state->variation - 1.2f) < 1.0e-6f && state->tighterStyle);

            auto missingArgs = juce::var (new juce::DynamicObject());
            missingArgs.getDynamicObject()->setProperty ("trackId", "no-such-track");

            auto missing = commands.execute ("live.set", missingArgs);
            check ("live-capture commands: an unknown track is rejected",
                   missing.status == "rejected" && missing.errorCode == "unknown_track");

            auto status = commands.execute ("live.status", juce::var (new juce::DynamicObject()));
            juce::var readback = status.readback;
            auto* statusObject = readback.getDynamicObject();
            auto* engineObject = statusObject != nullptr
                                     ? statusObject->getProperty ("engine").getDynamicObject()
                                     : nullptr;
            auto* players = statusObject != nullptr
                                ? statusObject->getProperty ("players").getArray()
                                : nullptr;

            bool listed = false;

            if (players != nullptr)
                for (const auto& entry : *players)
                {
                    auto* playerObject = entry.getDynamicObject();

                    if (playerObject != nullptr
                        && playerObject->getProperty ("trackId").toString() == trackId)
                        listed = playerObject->getProperty ("liveState").toString() == "off"
                                 && (int) playerObject->getProperty ("voice") == -1
                                 && playerObject->hasProperty ("name")
                                 && playerObject->hasProperty ("presetId")
                                 && playerObject->hasProperty ("role");
                }

            check ("live-capture commands: live.status reports the engine and the players",
                   status.status == "applied" && engineObject != nullptr
                       && engineObject->getProperty ("state").toString() == "ready" && listed);

            // PS-1: follow chords and interact are saved and set.
            {
                const auto defaults = KomitesController::PlayerState{};
                check ("live-capture PS-1 follow chords and interact are saved and set: defaults",
                       defaults.followChords
                           && std::abs (defaults.interact - 0.6f) < 1.0e-6f);

                const auto* drumsPreset = KomitesPresets::find ("drums_funk");
                const auto* bassPreset = KomitesPresets::find ("bass_slap");
                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "preset role rule",
                       drumsPreset != nullptr && bassPreset != nullptr
                           && ! KomitesController::PlayerState::fromPreset (*drumsPreset).followChords
                           && KomitesController::PlayerState::fromPreset (*bassPreset).followChords);

                juce::ValueTree oldDrums (KomitesController::kStateNode);
                oldDrums.setProperty ("role", "drums", nullptr);
                juce::ValueTree oldBass (KomitesController::kStateNode);
                oldBass.setProperty ("role", "bass", nullptr);
                juce::ValueTree oldAuto (KomitesController::kStateNode);
                oldAuto.setProperty ("role", "", nullptr);
                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "an old tree follows the role rule",
                       ! KomitesController::PlayerState::fromValueTree (oldDrums).followChords
                           && KomitesController::PlayerState::fromValueTree (oldBass).followChords
                           && KomitesController::PlayerState::fromValueTree (oldAuto).followChords);

                KomitesController::PlayerState saved;
                saved.followChords = false;
                saved.interact = 0.35f;
                const auto restored = KomitesController::PlayerState::fromValueTree (
                    saved.toValueTree());
                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "the ValueTree round trip",
                       ! restored.followChords
                           && std::abs (restored.interact - 0.35f) < 1.0e-6f);

                saved.followChords = true;
                saved.interact = 0.8f;
                auto setMessage = KomitesController::buildSetMessage (saved, 0);
                auto* setMessageObject = setMessage.getDynamicObject();
                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "neither field is in the set message",
                       setMessageObject != nullptr
                           && ! setMessageObject->hasProperty ("followChords")
                           && ! setMessageObject->hasProperty ("interact"));

                auto psArgs = juce::var (new juce::DynamicObject());
                psArgs.getDynamicObject()->setProperty ("trackId", trackId);
                psArgs.getDynamicObject()->setProperty ("followChords", true);
                psArgs.getDynamicObject()->setProperty ("interact", 0.25);
                auto psSet = commands.execute ("live.set", psArgs);
                auto psState = controller->getState (*commandPlayer);
                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "live.set changes both",
                       psSet.status == "applied" && psState.has_value()
                           && psState->followChords
                           && std::abs (psState->interact - 0.25f) < 1.0e-6f);

                auto psStatus = commands.execute ("live.status",
                                                  juce::var (new juce::DynamicObject()));
                auto* psStatusObject = psStatus.readback.getDynamicObject();
                auto* psPlayers = psStatusObject != nullptr
                                      ? psStatusObject->getProperty ("players").getArray()
                                      : nullptr;
                bool psListed = false;

                if (psPlayers != nullptr)
                    for (const auto& entry : *psPlayers)
                    {
                        auto* playerObject = entry.getDynamicObject();

                        if (playerObject != nullptr
                            && playerObject->getProperty ("trackId").toString() == trackId)
                            psListed = (bool) playerObject->getProperty ("followChords")
                                       && std::abs ((double) playerObject->getProperty ("interact")
                                                    - 0.25) < 1.0e-6;
                    }

                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "live.status reads them back",
                       psStatus.status == "applied" && psListed);

                auto clampArgs = juce::var (new juce::DynamicObject());
                clampArgs.getDynamicObject()->setProperty ("trackId", trackId);
                clampArgs.getDynamicObject()->setProperty ("interact", 5.0);
                auto clampReply = controller->applyCommand ("live.set", clampArgs);
                auto clampState = controller->getState (*commandPlayer);
                check ("live-capture PS-1 follow chords and interact are saved and set: "
                       "interact is clamped to 0..1",
                       clampReply.getDynamicObject() != nullptr
                           && (bool) clampReply.getDynamicObject()->getProperty ("ok")
                           && clampState.has_value()
                           && std::abs (clampState->interact - 1.0f) < 1.0e-6f);
            }

            // EN-5: energy is saved and set by Auris.
            {
                const auto marker = MarkerController::add (edit, "Verse Energy", 60.0, 4.0);
                const auto energyMarkerId = marker.ok ? marker.markerId : 0;
                check ("live-capture EN-5 energy is saved and set by Auris: the marker exists",
                       energyMarkerId != 0);

                KomitesController::PlayerState saved;
                saved.styleText = "energy style";
                saved.energyBaseText = "energy style";

                for (int i = 0; i < 12; ++i)
                {
                    saved.lowTokens.add (100 + i);
                    saved.highTokens.add (200 + i);
                }

                KomitesController::SectionStyle section;
                section.markerId = energyMarkerId;
                section.energy = 2;
                saved.sections.add (section);

                const auto restored = KomitesController::PlayerState::fromValueTree (
                    saved.toValueTree());
                check ("live-capture EN-5 energy is saved and set by Auris: the tree round-trips",
                       restored.energyBaseText == saved.energyBaseText
                           && restored.lowTokens == saved.lowTokens
                           && restored.highTokens == saved.highTokens
                           && restored.sections.size() == 1
                           && restored.sections[0].markerId == energyMarkerId
                           && restored.sections[0].energy == 2);

                const auto energyArgs = [&trackId] (const char* energy)
                {
                    auto* object = new juce::DynamicObject();
                    object->setProperty ("trackId", trackId);
                    object->setProperty ("section", "Verse Energy");
                    object->setProperty ("energy", energy);
                    return juce::var (object);
                };

                const auto highReply = controller->applyCommand ("live.sectionStyle",
                                                                energyArgs ("high"));
                auto* highObject = highReply.getDynamicObject();
                auto highState = controller->getState (*commandPlayer);

                check ("live-capture EN-5 energy is saved and set by Auris: high stores 2",
                       highObject != nullptr && (bool) highObject->getProperty ("ok")
                           && highState.has_value() && highState->sections.size() == 1
                           && highState->sections[0].markerId == energyMarkerId
                           && highState->sections[0].energy == 2
                           && highObject->getProperty ("energy").toString() == "high"
                           && highObject->getProperty ("effectiveEnergy").toString() == "high");

                const auto autoReply = controller->applyCommand ("live.sectionStyle",
                                                                energyArgs ("auto"));
                auto* autoObject = autoReply.getDynamicObject();
                auto autoState = controller->getState (*commandPlayer);

                check ("live-capture EN-5 energy is saved and set by Auris: auto stores -1",
                       autoObject != nullptr && (bool) autoObject->getProperty ("ok")
                           && autoState.has_value() && autoState->sections.size() == 1
                           && autoState->sections[0].energy == -1
                           && autoObject->getProperty ("energy").toString() == "auto"
                           && autoObject->getProperty ("effectiveEnergy").toString() == "med");

                const auto status = controller->applyCommand ("live.status", juce::var());
                auto* statusObject = status.getDynamicObject();
                auto* players = statusObject != nullptr
                                    ? statusObject->getProperty ("players").getArray()
                                    : nullptr;
                bool listed = false;

                if (players != nullptr)
                    for (const auto& entry : *players)
                    {
                        auto* playerObject = entry.getDynamicObject();

                        if (playerObject == nullptr
                            || playerObject->getProperty ("trackId").toString() != trackId)
                            continue;

                        if (auto* sections = playerObject->getProperty ("sections").getArray())
                            for (const auto& sectionEntry : *sections)
                            {
                                auto* sectionObject = sectionEntry.getDynamicObject();

                                if (sectionObject != nullptr
                                    && (int) sectionObject->getProperty ("markerId") == energyMarkerId
                                    && sectionObject->getProperty ("name").toString() == "Verse Energy"
                                    && sectionObject->getProperty ("energy").toString() == "auto"
                                    && sectionObject->getProperty ("effectiveEnergy").toString()
                                           == "med")
                                    listed = true;
                            }
                    }

                check ("live-capture EN-5 energy is saved and set by Auris: live.status lists the sections",
                       listed);

                if (energyMarkerId != 0)
                    MarkerController::remove (edit, energyMarkerId);
            }

            project.deleteTrack (*commandPlayer);
            controller->pumpCapture();
        }

        const auto* tool = mcp::findTool ("kantus.live");
        check ("live-capture commands: the MCP catalogue lists kantus.live with its ops",
               tool != nullptr && tool->ops.size() == 13
                   && tool->ops.contains ("live.create") && tool->ops.contains ("live.band")
                   && tool->ops.contains ("live.set") && tool->ops.contains ("live.sectionStyle")
                   && tool->ops.contains ("live.arrange") && tool->ops.contains ("live.write")
                   && tool->ops.contains ("live.playAs")
                   && tool->ops.contains ("live.keepLast") && tool->ops.contains ("live.toMidi")
                   && tool->ops.contains ("live.freeze") && tool->ops.contains ("live.jam")
                   && tool->ops.contains ("live.jamKeep") && tool->ops.contains ("live.status"));
    }

    // 9. No temporary pass files are left.
    {
        controller->pumpCapture();
        const auto paths = controller->getTemporaryFilePathsForTesting();
        bool clean = true;

        for (const auto& path : paths)
            if (juce::File (path).existsAsFile())
                clean = false;

        check ("live-capture cleanup: no temporary pass file is left", clean);
    }

    // 10. A long pass that is not recorded rolls into bounded segment files (P5).
    {
        controller->setPassSegmentSecondsForTesting (1.0);

        const auto oldRange = edit.getTransport().getLoopRange();
        const auto oldLooping = edit.getTransport().looping.get();
        edit.getTransport().looping = false;

        auto countExisting = [controller] (std::int64_t& bytes)
        {
            int files = 0;
            bytes = 0;

            for (const auto& path : controller->getTemporaryFilePathsForTesting())
            {
                const juce::File file (path);

                if (file.existsAsFile())
                {
                    ++files;
                    bytes += file.getSize();
                }
            }

            return files;
        };

        // 10a. 5 s unarmed: two segment files at most, under 2.5 s of audio; keepLast then
        // takes the last two seconds.
        {
            auto* rollPlayer = controller->createPlayer ("bass_slap");
            check ("live-capture roll: a player exists", rollPlayer != nullptr);

            if (rollPlayer != nullptr)
            {
                controller->setTransportForTesting (true, false);
                project.setTrackMonitoring (*rollPlayer, true);
                service->tickForTesting();

                Rig rig (session, *controller, fake, rollPlayer->itemID.toString());

                if (rig.start (check))
                {
                    const auto signal = sineAt (rig.rate, 210.0, 0.35f);
                    const auto total = (std::int64_t) std::llround (5.0 * rig.rate);
                    const auto twoAndHalfSeconds = (std::int64_t) std::llround (2.5 * rig.rate);
                    int maxFiles = 0;
                    std::int64_t maxBytes = 0;
                    std::int64_t timeline = 0;

                    while (timeline < total)
                    {
                        const auto numSamples = (int) juce::jmin<std::int64_t> (rig.blockSize,
                                                                                total - timeline);
                        rig.block (timeline, numSamples, true, signal);
                        controller->pumpCapture();
                        rig.waitForEngine();

                        std::int64_t bytes = 0;
                        maxFiles = std::max (maxFiles, countExisting (bytes));
                        maxBytes = std::max (maxBytes, bytes);

                        timeline += numSamples;
                    }

                    check ("live-capture roll: an unarmed pass never holds more than two files",
                           maxFiles == 2);
                    check ("live-capture roll: the two files stay under 2.5 s of audio",
                           maxBytes < twoAndHalfSeconds * 2 * 4);

                    rig.stopAndFinalise();

                    juce::String error;
                    const bool kept = controller->keepLast (*rollPlayer, error);
                    auto folders = rig.folders (*rollPlayer);
                    const bool rollKeptOk = kept && error.isEmpty() && folders.size() == 1
                                            && folders[0].takes.size() == 1;
                    juce::String rollName ("live-capture roll: keepLast writes one take from the segments");

                    if (! rollKeptOk)
                        rollName << " (error '" << error << "', " << (int) folders.size() << " folders)";

                    check (rollName, rollKeptOk);

                    if (kept && folders.size() == 1 && folders[0].takes.size() == 1
                        && rig.origin >= 0)
                    {
                        juce::AudioBuffer<float> audio;
                        double sampleRate = 0.0;
                        const bool read = readWav (folders[0].takes[0].audioFile, audio, sampleRate);
                        const auto samples = audio.getNumSamples();
                        const auto twoSeconds = (std::int64_t) std::llround (2.0 * rig.rate);
                        bool equal = read && sampleRate == rig.rate
                                     && samples >= (int) twoSeconds - rig.blockSize
                                     && samples <= (int) twoSeconds + rig.blockSize;

                        if (equal)
                        {
                            const auto first = rig.recordedEnd - samples;

                            for (int channel = 0; channel < 2 && equal; ++channel)
                                for (int i = 0; i < samples && equal; ++i)
                                {
                                    const auto expected = channel == 0
                                                              ? rig.outL[(std::size_t) (first + i)]
                                                              : rig.outR[(std::size_t) (first + i)];

                                    if (std::abs (audio.getSample (channel, i) - expected) > 1.0e-6f)
                                        equal = false;
                                }
                        }

                        check ("live-capture roll: the kept take is the last two seconds of output",
                               equal);
                    }

                    std::int64_t remainingBytes = 0;
                    check ("live-capture roll: a kept pass leaves no segment file",
                           countExisting (remainingBytes) == 0);
                }

                project.setTrackMonitoring (*rollPlayer, false);
                project.deleteTrack (*rollPlayer);
                controller->pumpCapture();
            }
        }

        // 10b. 5 s armed with the transport recording: nothing rolls, the take covers it all.
        {
            auto* armedPlayer = controller->createPlayer ("bass_slap");
            check ("live-capture roll: an armed player exists", armedPlayer != nullptr);

            if (armedPlayer != nullptr)
            {
                project.setTrackArmed (*armedPlayer, true);
                project.setTrackMonitoring (*armedPlayer, true);
                controller->setTransportForTesting (true, true);
                service->tickForTesting();

                Rig rig (session, *controller, fake, armedPlayer->itemID.toString());

                if (rig.start (check))
                {
                    const auto total = (std::int64_t) std::llround (5.0 * rig.rate);
                    rig.play (0, total, sineAt (rig.rate, 240.0, 0.3f));
                    rig.stopAndFinalise();

                    auto folders = rig.folders (*armedPlayer);
                    check ("live-capture roll: an armed pass writes one take over the whole pass",
                           folders.size() == 1 && folders[0].takes.size() == 1);

                    if (folders.size() == 1 && folders[0].takes.size() == 1 && rig.origin >= 0)
                    {
                        juce::AudioBuffer<float> audio;
                        double sampleRate = 0.0;
                        bool equal = readWav (folders[0].takes[0].audioFile, audio, sampleRate)
                                     && sampleRate == rig.rate
                                     && audio.getNumSamples() == (int) total;

                        for (int i = 0; equal && i < audio.getNumSamples(); ++i)
                            if (std::abs (audio.getSample (0, i)
                                          - rig.outL[(std::size_t) (rig.origin + i)]) > 1.0e-6f)
                                equal = false;

                        check ("live-capture roll: the armed take matches the whole output", equal);
                    }

                    std::int64_t bytes = 0;
                    check ("live-capture roll: an armed stop leaves no segment file",
                           countExisting (bytes) == 0);
                }

                project.setTrackArmed (*armedPlayer, false);
                project.setTrackMonitoring (*armedPlayer, false);
                project.deleteTrack (*armedPlayer);
                controller->pumpCapture();
            }
        }

        // 10c. A 1.5 s cycle without R: the segment is twice the cycle (3 s), and keepLast takes
        // the newest complete lap.
        {
            auto* cyclePlayer = controller->createPlayer ("bass_slap");
            check ("live-capture roll: a cycle player exists", cyclePlayer != nullptr);

            if (cyclePlayer != nullptr)
            {
                edit.getTransport().setLoopRange ({ te::TimePosition::fromSeconds (4.0),
                                                    te::TimePosition::fromSeconds (5.5) });
                edit.getTransport().looping = true;

                controller->setTransportForTesting (true, false);
                project.setTrackMonitoring (*cyclePlayer, true);
                service->tickForTesting();

                Rig rig (session, *controller, fake, cyclePlayer->itemID.toString());

                if (rig.start (check))
                {
                    const auto loopStart = (std::int64_t) std::llround (4.0 * rig.rate);
                    const auto loopEnd = (std::int64_t) std::llround (5.5 * rig.rate);
                    const auto loopLength = loopEnd - loopStart;
                    const auto signal = sineAt (rig.rate, 160.0, 0.3f);
                    const auto cycleTotal = (std::int64_t) std::llround (6.0 * rig.rate);
                    const auto segmentBytes = (std::int64_t) std::llround (3.2 * rig.rate) * 2 * 4;
                    const auto shortestSegmentBytes =
                        (std::int64_t) std::llround (2.9 * rig.rate) * 2 * 4;
                    int maxFiles = 0;
                    std::int64_t maxFileBytes = 0;
                    std::int64_t timeline = loopStart;
                    std::int64_t remaining = cycleTotal;

                    while (remaining > 0)
                    {
                        auto numSamples = (int) juce::jmin<std::int64_t> (rig.blockSize, remaining);

                        if (timeline + numSamples > loopEnd)
                            numSamples = (int) (loopEnd - timeline);

                        rig.block (timeline, numSamples, true, signal);
                        controller->pumpCapture();
                        rig.waitForEngine();

                        std::int64_t bytes = 0;
                        maxFiles = std::max (maxFiles, countExisting (bytes));

                        for (const auto& path : controller->getTemporaryFilePathsForTesting())
                        {
                            const juce::File file (path);

                            if (file.existsAsFile())
                                maxFileBytes = std::max (maxFileBytes, file.getSize());
                        }

                        timeline += numSamples;
                        remaining -= numSamples;

                        if (timeline >= loopEnd)
                            timeline = loopStart;
                    }

                    check ("live-capture roll: a cycle rolls on twice its length, two files at most",
                           maxFiles == 2 && maxFileBytes <= segmentBytes
                               && maxFileBytes > shortestSegmentBytes);

                    rig.stopAndFinalise();

                    juce::String error;
                    const bool kept = controller->keepLast (*cyclePlayer, error);
                    auto folders = rig.folders (*cyclePlayer);
                    check ("live-capture roll: keepLast takes the newest complete lap",
                           kept && error.isEmpty() && folders.size() == 1
                               && folders[0].takes.size() == 1);

                    if (kept && folders.size() == 1 && folders[0].takes.size() == 1
                        && rig.origin >= 0)
                    {
                        juce::AudioBuffer<float> audio;
                        double sampleRate = 0.0;
                        bool equal = false;

                        if (readWav (folders[0].takes[0].audioFile, audio, sampleRate)
                            && audio.getNumSamples() == (int) loopLength)
                        {
                            equal = true;
                            const auto lapStart = rig.origin + 3 * loopLength;

                            for (int i = 0; equal && i < audio.getNumSamples(); ++i)
                                if (std::abs (audio.getSample (0, i)
                                              - rig.outL[(std::size_t) (lapStart + i)]) > 1.0e-6f)
                                    equal = false;
                        }

                        check ("live-capture roll: the kept lap is the newest lap, sample for sample",
                               equal);
                    }
                }

                project.setTrackMonitoring (*cyclePlayer, false);
                project.deleteTrack (*cyclePlayer);
                controller->pumpCapture();
                edit.getTransport().setLoopRange (oldRange);
                edit.getTransport().looping = oldLooping;
            }
        }

        // 10d. Stop with no take to make: every segment file is deleted.
        {
            auto* cleanupPlayer = controller->createPlayer ("bass_slap");
            check ("live-capture roll: a cleanup player exists", cleanupPlayer != nullptr);

            if (cleanupPlayer != nullptr)
            {
                controller->setTransportForTesting (true, false);
                project.setTrackMonitoring (*cleanupPlayer, true);
                service->tickForTesting();

                Rig rig (session, *controller, fake, cleanupPlayer->itemID.toString());
                const bool started = rig.start (check);

                if (started)
                {
                    rig.play (0, (std::int64_t) std::llround (2.5 * rig.rate),
                              sineAt (rig.rate, 190.0, 0.3f));
                    rig.stopAndFinalise();
                }

                std::int64_t bytes = 0;
                const juce::StringArray keptPaths = controller->getTemporaryFilePathsForTesting();

                if (started)
                    check ("live-capture roll: a stopped pass keeps its segment files for keepLast",
                           countExisting (bytes) == 2 && keptPaths.size() == 2);

                project.setTrackMonitoring (*cleanupPlayer, false);
                project.deleteTrack (*cleanupPlayer);
                controller->pumpCapture();

                bool anyFileLeft = false;

                for (const auto& path : keptPaths)
                    if (juce::File (path).existsAsFile())
                        anyFileLeft = true;

                check ("live-capture roll: every segment file is deleted when no take can be made",
                       ! anyFileLeft && countExisting (bytes) == 0);
            }
        }

        edit.getTransport().setLoopRange (oldRange);
        edit.getTransport().looping = oldLooping;
        controller->setPassSegmentSecondsForTesting (0.0);
        controller->pumpCapture();
    }

    // 10. Komites player tracks stay exempt from hardware wave inputs even when live wave inputs
    //     are open and Input 1-2 is stereo.
    {
        juce::String hostedErr;
        if (session.startHostedAudio (48000.0, 256, &hostedErr))
        {
            auto* stereoTrack = project.addAudioTrack ("Live Capture Stereo Guard");
            if (stereoTrack != nullptr)
            {
                project.setTrackInput (*stereoTrack, { 0, true });
                if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                    mm->runDispatchLoopUntil (30);
            }

            if (auto* guardedPlayer = controller->createPlayer ("bass_slap", "Guarded Live Player"))
            {
                const auto guardedId = guardedPlayer->itemID.toString();
                project.setTrackArmed (*guardedPlayer, true);
                project.setTrackMonitoring (*guardedPlayer, true);
                service->tickForTesting();

                bool waveBoundToPlayer = false;
                for (auto* instance : edit.getAllInputDevices())
                    if (instance != nullptr
                        && instance->getInputDevice().getDeviceType() == te::InputDevice::waveDevice
                        && te::isOnTargetTrack (*instance, *guardedPlayer, 0))
                        waveBoundToPlayer = true;

                check ("live-capture guard: armed Komites player binds no hardware wave input and goes live",
                       project.isTrackArmed (*guardedPlayer)
                           && project.isTrackMonitoring (*guardedPlayer)
                           && ! waveBoundToPlayer
                           && service->getLiveState (guardedId) == KomitesEngineService::PlayerLiveState::live);

                project.setTrackArmed (*guardedPlayer, false);
                project.setTrackMonitoring (*guardedPlayer, false);
                project.deleteTrack (*guardedPlayer);
            }

            if (stereoTrack != nullptr)
                project.deleteTrack (*stereoTrack);

            session.stopHostedAudio();
        }
        else
        {
            check ("live-capture guard: hosted audio starts", false);
        }
    }
}

} // namespace kantus::tests
