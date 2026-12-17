#include "tests/NightPlayerSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesPlugins.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/KomitesJamView.h"
#include "ui/views/KomitesPlayerEditorView.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <memory>
#include <set>
#include <thread>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

namespace te = tracktion;

constexpr double kRate48 = 48000.0;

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

bool startSessionFake (KomitesEngineService& service, FakeKomitesEngine& fake,
                       const std::function<void (const juce::String&, bool)>& check,
                       const juce::String& label)
{
    service.setDeviceFormat (kRate48, 512);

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

using Signal = std::function<void (std::int64_t, float*, float*, int)>;

Signal constantSignal (float value)
{
    return [value] (std::int64_t, float* left, float* right, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            left[i] = value;
            right[i] = value;
        }
    };
}

/** Hub + player core + fake engine for one audio-thread scenario. */
struct CoreRig
{
    KomitesEngineClient client { 1 };
    FakeKomitesEngine fake;
    std::unique_ptr<KomitesListenHub> hub;
    std::unique_ptr<KomitesPlayerCore> core;
    KomitesListenHub::SourceId src = -1;
    double rate = kRate48;
    int blockSize = 512;
    int fdev = 1920;
    std::vector<float> srcL, srcR, clipL, clipR;
    std::vector<float> outL, outR;
    int fakeStart = 0;
    std::uint64_t pushedStart = 0;

    bool start (const std::function<void (const juce::String&, bool)>& check, const char* label,
                double deviceRate, int maxBlock, FakeKomitesEngine::Options options = {})
    {
        rate = deviceRate;
        blockSize = maxBlock;
        fdev = (int) std::llround (rate / 25.0);

        juce::String error;
        const bool opened = client.openChannelsOnly (error);
        check (juce::String ("night-player rig ") + label + ": channels open", opened);

        if (! opened)
            return false;

        const bool started = fake.start (client.getMappingName(), client.getEventName(),
                                         client.getPipeName(), options, error);
        check (juce::String ("night-player rig ") + label + ": fake starts", started);

        if (! started)
            return false;

        const bool ready = waitFor ([this]
        {
            return client.getStatus().state == kStateReady;
        }, 3000);
        check (juce::String ("night-player rig ") + label + ": ready", ready);

        if (! ready)
            return false;

        hub = std::make_unique<KomitesListenHub>();
        hub->setSampleRate (rate);
        src = hub->addSource ("rig-src", false);
        core = std::make_unique<KomitesPlayerCore> (*hub);
        core->prepare (rate, blockSize);
        core->setClient (&client, 0);
        core->setLive (true);
        core->setAutoLevel (false);

        KomitesPlayerCore::Selection selection;
        selection.count = 1;
        selection.ids[0] = src;
        selection.gains[0] = 1.0f;
        core->setSources (selection);

        srcL.assign ((std::size_t) blockSize, 0.0f);
        srcR.assign ((std::size_t) blockSize, 0.0f);
        clipL.assign ((std::size_t) blockSize, 0.0f);
        clipR.assign ((std::size_t) blockSize, 0.0f);
        fakeStart = fake.framesProcessed (0);
        pushedStart = core->getCounters().framesIn.load (std::memory_order_acquire);
        return src >= 0;
    }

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

    std::int64_t block (std::int64_t timeline, int numSamples, const Signal& sourceSignal)
    {
        std::fill (srcL.begin(), srcL.begin() + numSamples, 0.0f);
        std::fill (srcR.begin(), srcR.begin() + numSamples, 0.0f);
        std::fill (clipL.begin(), clipL.begin() + numSamples, 0.0f);
        std::fill (clipR.begin(), clipR.begin() + numSamples, 0.0f);

        if (sourceSignal)
            sourceSignal (timeline, srcL.data(), srcR.data(), numSamples);

        const auto stamp = hub->stamp (timeline, numSamples, true);
        float* sourceChannels[2] = { srcL.data(), srcR.data() };
        hub->write (src, stamp.stream, sourceChannels, 2, numSamples);

        float* channels[2] = { clipL.data(), clipR.data() };
        core->process (channels, 2, KomitesPlayerCore::Block { timeline, numSamples, true, false });

        const auto required = stamp.stream + numSamples;

        if ((std::int64_t) outL.size() < required)
        {
            outL.resize ((std::size_t) required, 0.0f);
            outR.resize ((std::size_t) required, 0.0f);
        }

        for (int i = 0; i < numSamples; ++i)
        {
            outL[(std::size_t) (stamp.stream + i)] = clipL[(std::size_t) i];
            outR[(std::size_t) (stamp.stream + i)] = clipR[(std::size_t) i];
        }

        return stamp.stream;
    }

    void play (std::int64_t from, std::int64_t to, const Signal& signal)
    {
        for (auto timeline = from; timeline < to;)
        {
            const auto count = (int) std::min<std::int64_t> (blockSize, to - timeline);
            block (timeline, count, signal);

            if (! waitForEngine (2000))
                return;

            timeline += count;
        }
    }
};

bool selectionsEqual (const KomitesPlayerCore::Selection& a, const KomitesPlayerCore::Selection& b)
{
    if (a.count != b.count)
        return false;

    for (int i = 0; i < a.count; ++i)
        if (a.ids[(std::size_t) i] != b.ids[(std::size_t) i]
            || a.gains[(std::size_t) i] != b.gains[(std::size_t) i])
            return false;

    return true;
}

juce::File writeToneWav (const juce::File& folder, const juce::String& name, double seconds)
{
    const auto file = folder.getChildFile (name);
    file.deleteFile();
    auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream());

    if (stream == nullptr)
        return {};

    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions{}
                             .withSampleRate (kRate48)
                             .withNumChannels (1)
                             .withBitsPerSample (16);
    auto writer = wav.createWriterFor (stream, options);

    if (writer == nullptr)
        return {};

    const int samples = (int) std::llround (seconds * kRate48);
    juce::AudioBuffer<float> buffer (1, samples);

    for (int i = 0; i < samples; ++i)
        buffer.setSample (0, i, 0.2f * std::sin (juce::MathConstants<float>::twoPi * 220.0f
                                                 * (float) i / (float) kRate48));

    writer->writeFromAudioSampleBuffer (buffer, 0, samples);
    writer->flush();
    return file;
}

/** The original resampler arithmetic with per-sample std::sin, as the reference. */
struct ReferenceResampler
{
    double inputRate = 48000.0, outputRate = 48000.0;
    bool passThrough = true;
    int taps = 33, half = 16, latencyOutput = 0;
    double delayInput = 0.0, cutoff = 1.0;
    std::vector<float> window, historyL, historyR;
    std::uint32_t historyMask = 0;
    std::int64_t inputReceived = 0, nextOutput = 0;

    void prepare (double inRate, double outRate, int maxInputBlock)
    {
        inputRate = inRate;
        outputRate = outRate;
        passThrough = std::abs (inputRate - outputRate) < 1.0e-9;
        latencyOutput = std::max (1, (int) std::ceil ((double) half * outputRate / inputRate));
        delayInput = (double) latencyOutput * inputRate / outputRate;
        cutoff = outputRate < inputRate ? outputRate / inputRate : 1.0;
        window.resize ((std::size_t) taps);

        for (int k = 0; k < taps; ++k)
        {
            const double x = 2.0 * juce::MathConstants<double>::pi * (double) k / (double) (taps - 1);
            window[(std::size_t) k] = (float) (0.42 - 0.5 * std::cos (x) + 0.08 * std::cos (2.0 * x));
        }

        std::uint64_t size = 1;
        const auto wanted = (std::uint64_t) (maxInputBlock + 2 * half + 16);
        while (size < wanted)
            size <<= 1;

        historyL.assign ((std::size_t) size, 0.0f);
        historyR.assign ((std::size_t) size, 0.0f);
        historyMask = (std::uint32_t) (size - 1u);
    }

    int process (const float* inL, const float* inR, int numInput, float* outL, float* outR,
                 int maxOutput)
    {
        if (passThrough)
        {
            const int count = std::min (numInput, maxOutput);
            for (int i = 0; i < count; ++i)
            {
                outL[i] = inL[i];
                outR[i] = inR[i];
            }
            return count;
        }

        const auto mask = historyMask;
        for (int i = 0; i < numInput; ++i)
        {
            const auto slot = (std::uint64_t) (inputReceived + i) & mask;
            historyL[slot] = inL[i];
            historyR[slot] = inR[i];
        }

        inputReceived += numInput;
        const auto ratio = inputRate / outputRate;
        const auto pi = juce::MathConstants<double>::pi;
        int produced = 0;

        while (produced < maxOutput)
        {
            const auto center = (double) nextOutput * ratio - delayInput;
            const auto base = (std::int64_t) std::floor (center);

            if (base + half >= inputReceived)
                break;

            double weightSum = 0.0, accumulatedL = 0.0, accumulatedR = 0.0;

            for (int k = 0; k < taps; ++k)
            {
                const auto index = base - half + k;
                const auto distance = center - (double) index;
                const auto scaled = cutoff * distance;
                double sincValue = 1.0;

                if (std::abs (scaled) > 1.0e-12)
                    sincValue = std::sin (pi * scaled) / (pi * scaled);

                const auto weight = (double) window[(std::size_t) k] * cutoff * sincValue;
                weightSum += weight;

                if (index >= 0 && index < inputReceived)
                {
                    const auto slot = (std::uint64_t) index & mask;
                    accumulatedL += weight * (double) historyL[slot];
                    accumulatedR += weight * (double) historyR[slot];
                }
            }

            if (std::abs (weightSum) > 1.0e-12)
            {
                outL[produced] = (float) (accumulatedL / weightSum);
                outR[produced] = (float) (accumulatedR / weightSum);
            }
            else
            {
                outL[produced] = 0.0f;
                outR[produced] = 0.0f;
            }

            ++produced;
            ++nextOutput;
        }

        return produced;
    }
};

} // namespace

void runNightPlayerSelfTests (AudioSession& session,
                              const std::function<void (const juce::String&, bool)>& check)
{
    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();

    check ("night-player setup: session has a Komites controller and service",
           controller != nullptr && service != nullptr);

    if (controller == nullptr || service == nullptr)
        return;

    auto currentTracks = [&edit]
    {
        juce::Array<te::AudioTrack*> list;
        for (auto* track : te::getAudioTracks (edit))
            list.add (track);
        return list;
    };

    auto deleteNewTracks = [&project, &currentTracks] (const juce::Array<te::AudioTrack*>& before)
    {
        for (auto* track : currentTracks())
            if (track != nullptr && ! before.contains (track))
                project.deleteTrack (*track);
    };

    //==============================================================================================
    // A5-01: saved controls are sent again when a project is reopened.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("bass_slap");
        check ("A5-01 reopen: a player is created", player != nullptr);

        if (player != nullptr)
        {
            const auto marker = MarkerController::add (edit, "Reopen Section", 0.0, 4.0);
            auto state = controller->getState (*player);
            state->role = "drums";
            state->styleText = "night reopened drums";
            state->styleTokens.clear();
            state->sections.clear();
            state->lapStyles.clear();

            if (marker.ok)
            {
                KomitesController::SectionStyle section;
                section.markerId = marker.markerId;
                section.styleText = "night section style";
                state->sections.add (section);

                KomitesController::LapStyle lap;
                lap.styleText = "night lap style";
                state->lapStyles.add (lap);
            }

            check ("A5-01 reopen: the state is saved", controller->setState (*player, *state));

            FakeKomitesEngine fake;

            if (startSessionFake (*service, fake, check, "A5-01 reopen"))
            {
                const auto trackId = player->itemID.toString();
                const int embedsBefore = service->getEmbedRequestCountForTesting();
                controller->setEdit (edit, project);
                const int embedsAfter = service->getEmbedRequestCountForTesting();

                check ("A5-01 reopen: missing style, section and lap embeds are requested again",
                       embedsAfter >= embedsBefore + (marker.ok ? 3 : 1));

                project.setTrackMonitoring (*player, true);
                const bool live = waitFor ([&service, trackId]
                {
                    service->tickForTesting();
                    return service->getLiveState (trackId)
                           == KomitesEngineService::PlayerLiveState::live;
                }, 3000);
                check ("A5-01 reopen: the player goes live after reopening", live);

                auto* sent = service->lastSentControlForTesting().getDynamicObject();
                auto* styleObject = sent != nullptr ? sent->getProperty ("style").getDynamicObject()
                                                  : nullptr;

                check ("A5-01 reopen: the engine gets the saved role and style",
                       sent != nullptr && sent->getProperty ("op").toString() == "set"
                           && sent->getProperty ("role").toString() == "drums"
                           && styleObject != nullptr
                           && styleObject->getProperty ("text").toString()
                                  == "night reopened drums");

                project.setTrackMonitoring (*player, false);
                service->setWantsLive (trackId, false);
                service->tickForTesting();
                fake.stop();
            }

            if (marker.ok)
                MarkerController::remove (edit, marker.markerId);
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // A5-02: undo and redo of controls are pushed to the engine.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("bass_slap");
        check ("A5-02 undo: a player is created", player != nullptr);

        if (player != nullptr)
        {
            FakeKomitesEngine fake;

            if (startSessionFake (*service, fake, check, "A5-02 undo"))
            {
                const auto trackId = player->itemID.toString();
                project.setTrackMonitoring (*player, true);
                const bool live = waitFor ([&service, trackId]
                {
                    service->tickForTesting();
                    return service->getLiveState (trackId)
                           == KomitesEngineService::PlayerLiveState::live;
                }, 3000);
                check ("A5-02 undo: the player is live", live);

                auto state = controller->getState (*player);
                state->follow = 2.0f;
                check ("A5-02 undo: Follow is changed", controller->setState (*player, *state));

                auto* changed = service->lastSentControlForTesting().getDynamicObject();
                check ("A5-02 undo: the changed Follow was sent",
                       changed != nullptr
                           && std::abs ((double) changed->getProperty ("cfgAudio") - 2.0) < 1.0e-4);

                check ("A5-02 undo: undo succeeds", edit.getUndoManager().undo());
                controller->pumpCapture();
                edit.getUndoManager().dispatchPendingMessages();

                auto* restored = service->lastSentControlForTesting().getDynamicObject();
                check ("A5-02 undo: the restored Follow is sent to the engine",
                       restored != nullptr
                           && std::abs ((double) restored->getProperty ("cfgAudio") - 0.6) < 1.0e-4);

                check ("A5-02 undo: redo succeeds", edit.getUndoManager().redo());
                controller->pumpCapture();
                edit.getUndoManager().dispatchPendingMessages();

                auto* redone = service->lastSentControlForTesting().getDynamicObject();
                check ("A5-02 undo: redo sends the changed Follow again",
                       redone != nullptr
                           && std::abs ((double) redone->getProperty ("cfgAudio") - 2.0) < 1.0e-4);

                project.setTrackMonitoring (*player, false);
                service->setWantsLive (trackId, false);
                service->tickForTesting();
                fake.stop();
            }
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // A5-03: Details -> Timing adds an offset to the output placement.
    //==============================================================================================
    {
        auto firstNonZero = [] (const std::vector<float>& samples)
        {
            for (std::size_t i = 0; i < samples.size(); ++i)
                if (std::abs (samples[i]) > 1.0e-6f)
                    return (std::int64_t) i;
            return (std::int64_t) -1;
        };

        CoreRig zeroRig;
        FakeKomitesEngine::Options options;
        options.frameDelayMs = 0.0f;
        const bool zeroStarted = zeroRig.start (check, "A5-03 0 ms", kRate48, 512, options);

        if (zeroStarted)
        {
            zeroRig.play (0, 20000, constantSignal (0.3f));
            const auto firstAtZero = firstNonZero (zeroRig.outL);

            CoreRig lateRig;
            const bool lateStarted = lateRig.start (check, "A5-03 +20 ms", kRate48, 512, options);

            if (lateStarted)
            {
                lateRig.core->setTimingOffsetSamples (960);
                lateRig.play (0, 22000, constantSignal (0.3f));
                const auto firstAtLate = firstNonZero (lateRig.outL);

                check ("A5-03 timing: 0 ms places the first answer at +6 frames",
                       firstAtZero == 6 * 1920);
                check ("A5-03 timing: +20 ms moves the first output sample 960 samples later",
                       firstAtLate == firstAtZero + 960);
            }
        }
    }

    //==============================================================================================
    // A5-13: output resampling keeps its state across 40 ms frames.
    //==============================================================================================
    {
        CoreRig rig;
        FakeKomitesEngine::Options options;
        options.frameDelayMs = 0.0f;
        const bool started = rig.start (check, "A5-13 44.1 kHz", 44100.0, 512, options);

        if (started)
        {
            rig.play (0, 44100, constantSignal (0.25f));

            const auto from = (std::int64_t) 15 * rig.fdev;
            const auto to = (std::int64_t) 20 * rig.fdev;
            float maxError = 0.0f;
            bool haveSamples = from < (std::int64_t) rig.outL.size();

            for (auto i = from; haveSamples && i < to && i < (std::int64_t) rig.outL.size(); ++i)
                maxError = std::max (maxError, std::abs (rig.outL[(std::size_t) i] - 0.25f));

            check ("A5-13 resampler: a constant answer has no dip at 44.1 kHz frame boundaries",
                   haveSamples && maxError < 0.002f);
        }
    }

    //==============================================================================================
    // A5-15: the hub holds 128 sources (100 tracks all get sources).
    //==============================================================================================
    {
        KomitesListenHub hub;
        hub.setSampleRate (kRate48);
        std::set<int> ids;

        for (int i = 0; i < 100; ++i)
        {
            const auto id = hub.addSource ("night-track-" + juce::String (i), false);
            if (id >= 0)
                ids.insert (id);
        }

        check ("A5-15 cap: 100 audio tracks all get hub sources",
               (int) ids.size() == 100 && *ids.begin() >= 0
                   && *ids.rbegin() < KomitesListenHub::kMaxSources);

        for (int i = 100; i < KomitesListenHub::kMaxSources; ++i)
            hub.addSource ("night-track-" + juce::String (i), false);

        check ("A5-15 cap: the hub holds 128 and refuses the 129th",
               KomitesListenHub::kMaxSources == 128
                   && hub.addSource ("night-over-cap", false) == -1);
    }

    //==============================================================================================
    // A5-16: another player can be ticked as a listen source.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* playerA = controller->createPlayer ("bass_slap");
        auto* playerB = controller->createPlayer ("drums_funk");

        check ("A5-16 player source: two players are created", playerA != nullptr && playerB != nullptr);

        if (playerA != nullptr && playerB != nullptr)
        {
            const auto idA = playerA->itemID.toString();
            const auto idB = playerB->itemID.toString();
            auto stateA = controller->getState (*playerA);
            stateA->listensTo = { idB };
            controller->setState (*playerA, *stateA);
            service->tickForTesting();

            auto hub = service->getHub();
            const auto sourceIdB = hub != nullptr ? hub->findSource (idB) : -1;
            const auto selectedA = service->selectedSourcesForTesting (idA);

            check ("A5-16 player source: the listed player has a hub source", sourceIdB >= 0);
            check ("A5-16 player source: the ticking player's selection includes the other player",
                   sourceIdB >= 0
                       && std::find (selectedA.begin(), selectedA.end(), sourceIdB) != selectedA.end());
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // A5-17: live.create accepts a combined role without naming a preset.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto args = juce::var (new juce::DynamicObject());
        args.getDynamicObject()->setProperty ("role", "bass+drums");
        const auto reply = controller->applyCommand ("live.create", args);
        auto* object = reply.getDynamicObject();
        const auto trackId = object != nullptr ? object->getProperty ("trackId").toString()
                                               : juce::String();
        te::AudioTrack* created = nullptr;

        for (auto* track : currentTracks())
            if (track != nullptr && track->itemID.toString() == trackId)
                created = track;

        const auto state = created != nullptr ? controller->getState (*created) : std::nullopt;

        check ("A5-17 create: live.create with role bass+drums succeeds",
               object != nullptr && (bool) object->getProperty ("ok") && created != nullptr);
        check ("A5-17 create: the combined role is kept and a preset is chosen",
               state.has_value() && state->role == "bass+drums" && state->presetId.isNotEmpty());

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // A5-18: Keep last pass reports failure and is disabled when there is no pass.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("bass_slap");
        check ("A5-18 keep: a player is created", player != nullptr);

        if (player != nullptr)
        {
            NormaLookAndFeel laf;
            KomitesPlayerEditorView view (session, *player, laf);
            view.setSize (1400, 340);
            view.refreshForTesting();

            juce::StringArray notices;
            view.onNotice = [&notices] (const juce::String& text) { notices.add (text); };

            check ("A5-18 keep: Keep last pass is disabled with no pass to keep",
                   ! view.isKeepLastEnabledForTesting());
            view.clickKeepLastButtonForTesting();
            check ("A5-18 keep: the failure gives a notice",
                   ! notices.isEmpty() && notices[0] == "Nothing played yet.");
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // A5-20: Jam history meta says only the last 2 minutes are kept.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("bass_slap");
        check ("A5-20 jam meta: a player is created", player != nullptr);

        if (player != nullptr)
        {
            NormaLookAndFeel laf;
            KomitesJamView view (session, laf, player->itemID);
            check ("A5-20 jam meta: the history note names the 2 minute limit",
                   view.getHistoryMetaTextForTesting()
                       == "the last 2 minutes are kept until you close Kantus");
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // A5-21: pass files live under "Komites passes" and stale ones are swept on project open.
    //==============================================================================================
    {
        const auto tempFolder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                    .getChildFile ("KantusNightPasses_"
                                                   + juce::String (juce::Time::currentTimeMillis()));
        tempFolder.createDirectory();
        const auto projectFile = tempFolder.getChildFile ("PassSweep.tracktionedit");
        const auto passFolder = tempFolder.getChildFile ("Audio").getChildFile ("Komites passes");
        passFolder.createDirectory();

        auto tempEdit = te::Edit::createSingleTrackEdit (session.getEngine());
        tempEdit->editFileRetriever = [projectFile] { return projectFile; };
        auto* tempTrack = te::getAudioTracks (*tempEdit)[0];

        ProjectController tempProject (session.getEngine(), *tempEdit);
        KomitesController tempController (session, *service);

        // The session starts before these files; stale ones are older than it.
        const auto staleFile = passFolder.getChildFile ("komites-pass-stale.wav");
        const auto referencedFile = passFolder.getChildFile ("komites-pass-referenced.wav");
        const auto freshFile = passFolder.getChildFile ("komites-pass-fresh.wav");

        staleFile.replaceWithText ("x");
        referencedFile.replaceWithText ("x");
        freshFile.replaceWithText ("x");
        staleFile.setLastModificationTime (juce::Time::getCurrentTime() - juce::RelativeTime::hours (1.0));

        // Reference the file from a take clip so the sweep must keep it.
        auto referencedClip = tempTrack->insertWaveClip (
            "Referenced Take", referencedFile,
            te::ClipPosition { { te::TimePosition(), te::TimeDuration::fromSeconds (1.0) }, {} },
            false);
        juce::ignoreUnused (referencedClip);
        referencedFile.setLastModificationTime (juce::Time::getCurrentTime() - juce::RelativeTime::hours (1.0));

        tempController.setEdit (*tempEdit, tempProject);

        check ("A5-21 passes: a stale unreferenced pass file is removed on project open",
               ! staleFile.existsAsFile());
        check ("A5-21 passes: a pass file a take references stays",
               referencedFile.existsAsFile());
        check ("A5-21 passes: a pass file newer than the session stays", freshFile.existsAsFile());

        tempFolder.deleteRecursively();
    }

    //==============================================================================================
    // A1-02: setSampleRate builds fresh rings and retires the old ones.
    //==============================================================================================
    {
        KomitesListenHub hub;
        hub.setSampleRate (96000.0);
        const auto id = hub.addSource ("rate-track", false);
        check ("A1-02 rates: the source exists before the rate changes", id >= 0);

        std::atomic<bool> stop { false };
        std::atomic<int> writes { 0 };
        std::vector<float> left (256, 0.2f), right (256, 0.2f);

        auto writer = std::thread ([&]
        {
            float* channels[2] = { left.data(), right.data() };
            std::int64_t stream = 0;

            while (! stop.load (std::memory_order_relaxed))
            {
                hub.write (id, stream, channels, 2, 256);
                stream += 256;
                writes.fetch_add (1, std::memory_order_relaxed);
            }

            hub.write (id, stream, channels, 2, 256);
            writes.fetch_add (1, std::memory_order_relaxed);
        });

        for (int i = 0; i < 40; ++i)
            hub.setSampleRate (i % 2 == 0 ? 44100.0 : 96000.0);

        stop.store (true, std::memory_order_relaxed);
        writer.join();

        std::vector<float> outL (64, 0.0f), outR (64, 0.0f);
        const auto covered = hub.readAdd (id, 0, 64, 1.0f, outL.data(), outR.data());
        check ("A1-02 rates: a writer running through rate changes stays consistent",
               writes.load() > 0 && std::abs (hub.getSampleRate() - 96000.0) < 1.0
                   && covered >= 0);
    }

    //==============================================================================================
    // A1-07: setClient waits for an in-flight process longer than 200 ms.
    //==============================================================================================
    {
        KomitesListenHub hub;
        hub.setSampleRate (kRate48);
        KomitesPlayerCore core (hub);
        core.prepare (kRate48, 512);
        core.setInProcessForTesting (true);

        std::thread releaser ([&core]
        {
            std::this_thread::sleep_for (std::chrono::milliseconds (300));
            core.setInProcessForTesting (false);
        });

        const auto started = juce::Time::getMillisecondCounter();
        core.setClient (nullptr, -1);
        const auto elapsed = juce::Time::getMillisecondCounter() - started;
        releaser.join();

        check ("A1-07 detach: setClient waits for in-flight process past 200 ms",
               elapsed >= 250u && core.getCounters().slowDetaches.load() >= 1);
    }

    //==============================================================================================
    // A1-08: setSources never overwrites the selection slot the reader holds.
    //==============================================================================================
    {
        KomitesListenHub hub;
        hub.setSampleRate (kRate48);
        KomitesPlayerCore core (hub);
        core.prepare (kRate48, 512);

        KomitesPlayerCore::Selection first;
        first.count = 1;
        first.ids[0] = 3;
        first.gains[0] = 0.5f;
        core.setSources (first);
        core.beginSelectionReadForTesting();
        const auto heldBefore = core.heldSelectionForTesting();

        KomitesPlayerCore::Selection second;
        second.count = 1;
        second.ids[0] = 7;
        second.gains[0] = 0.75f;
        core.setSources (second);

        KomitesPlayerCore::Selection third;
        third.count = 1;
        third.ids[0] = 9;
        third.gains[0] = 1.0f;
        core.setSources (third);

        const auto heldAfter = core.heldSelectionForTesting();
        core.endSelectionReadForTesting();
        core.beginSelectionReadForTesting();
        const auto latest = core.heldSelectionForTesting();
        core.endSelectionReadForTesting();

        check ("A1-08 sources: two setSources calls do not change the held reader slot",
               selectionsEqual (heldBefore, heldAfter) && first.ids[0] == 3);
        check ("A1-08 sources: a new reader claims the newest selection",
               selectionsEqual (latest, third));
    }

    //==============================================================================================
    // A1-09: the polyphase resampler matches the windowed-sinc reference; the leveller keeps
    // its convergence.
    //==============================================================================================
    {
        constexpr int samples = 48000;
        std::vector<float> inputL ((std::size_t) samples), inputR ((std::size_t) samples);

        for (int i = 0; i < samples; ++i)
        {
            const auto value = (float) (0.35 * std::sin (juce::MathConstants<double>::twoPi * 1000.0
                                                          * (double) i / 48000.0));
            inputL[(std::size_t) i] = value;
            inputR[(std::size_t) i] = value;
        }

        for (const auto& pair : { std::pair<double, double> { 48000.0, 44100.0 },
                                  std::pair<double, double> { 44100.0, 96000.0 } })
        {
            const double inRate = pair.first;
            const double outRate = pair.second;
            KomitesResampler resampler;
            resampler.prepare (inRate, outRate, 4096);
            ReferenceResampler reference;
            reference.prepare (inRate, outRate, 4096);

            constexpr int chunk = 512;
            std::vector<float> newL, newR, oldL, oldR;
            std::vector<float> tempL (8192), tempR (8192);

            for (int offset = 0; offset < samples; offset += chunk)
            {
                const int count = std::min (chunk, samples - offset);
                const auto producedNew = resampler.process (inputL.data() + offset, inputR.data() + offset,
                                                            count, tempL.data(), tempR.data(), 8192);
                newL.insert (newL.end(), tempL.begin(), tempL.begin() + producedNew);
                newR.insert (newR.end(), tempR.begin(), tempR.begin() + producedNew);
                const auto producedOld = reference.process (inputL.data() + offset, inputR.data() + offset,
                                                            count, tempL.data(), tempR.data(), 8192);
                oldL.insert (oldL.end(), tempL.begin(), tempL.begin() + producedOld);
                oldR.insert (oldR.end(), tempR.begin(), tempR.begin() + producedOld);
            }

            const auto latency = (int) std::llround (resampler.getLatencyOutputSamples());
            const auto compareFrom = (std::size_t) (latency + 2000);
            const auto compareTo = std::min (newL.size(), oldL.size());
            double error = 0.0, signal = 0.0;
            std::size_t compared = 0;

            for (auto i = compareFrom; i < compareTo; ++i)
            {
                const auto expected = (double) oldL[i];
                const auto actual = (double) newL[i];
                error += (actual - expected) * (actual - expected);
                signal += expected * expected;
                ++compared;
            }

            const auto errorDb = 10.0 * std::log10 ((error + 1.0e-30) / (signal + 1.0e-30));
            check ("A1-09 resampler: " + juce::String (inRate) + " -> " + juce::String (outRate)
                       + " matches the reference within 0.1 dB",
                   compared > 0 && errorDb <= -40.0);
        }

        KomitesAutoLeveller leveller;
        leveller.prepare (kRate48);
        std::vector<float> left (512, 0.01f), right (512, 0.01f);

        for (int i = 0; i < 100; ++i)
        {
            std::fill (left.begin(), left.end(), 0.01f);
            std::fill (right.begin(), right.end(), 0.01f);
            leveller.process (left.data(), right.data(), 512);
        }

        check ("A1-09 leveller: a quiet steady tone is raised toward -18 dBFS",
               leveller.currentGainDb() > 10.0f && leveller.currentGainDb() <= 12.001f);
    }

    //==============================================================================================
    // A1-12: the seek crossfade starts from the tail of the previous block.
    //==============================================================================================
    {
        CoreRig rig;
        FakeKomitesEngine::Options options;
        options.frameDelayMs = 0.0f;
        const bool started = rig.start (check, "A1-12 seek fade", kRate48, 1024, options);

        if (started)
        {
            auto ramp = [] (std::int64_t timeline, float* left, float* right, int numSamples)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const auto phase = (timeline + i + 256) % 1024;
                    const auto value = 0.1f + 0.8f * (float) phase / 1023.0f;
                    left[i] = value;
                    right[i] = value;
                }
            };

            rig.play (0, 20 * 1024, ramp);
            const auto oldBlockStart = (std::int64_t) rig.outL.size() - 1024;
            const auto tailSample = rig.outL[(std::size_t) (oldBlockStart + 544)];
            const auto headSample = rig.outL[(std::size_t) oldBlockStart];

            const auto seekAt = 5 * 48000;
            const auto newStream = rig.block (seekAt, 1024, ramp);
            const auto fadedFirst = rig.outL[(std::size_t) newStream];

            check ("A1-12 seek fade: the fade starts from the previous block's tail",
                   oldBlockStart >= 0 && std::abs (fadedFirst - tailSample) < 0.02f
                       && std::abs (fadedFirst - headSample) > 0.2f);
        }
    }

    //==============================================================================================
    // GAP-1 / GAP-2: one Freeze Player undo step, and no headroom line while frozen.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("bass_slap");
        check ("GAP-1 freeze: a player is created", player != nullptr);

        if (player != nullptr)
        {
            const auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                     .getChildFile ("KantusNightFreeze_"
                                                    + juce::String (juce::Time::currentTimeMillis()));
            tempDir.createDirectory();
            const auto wav = writeToneWav (tempDir, "freeze-tone.wav", 1.0);

            ProjectController::TakeInfo info;
            info.name = "Take 1";
            info.audioFile = wav;
            info.startBeat = 0.0;
            info.lengthBeats = 4.0;
            const auto folderId = wav.existsAsFile()
                                      ? project.addTakeToRegionFolder (*player, {}, info,
                                                                       ProjectController::TakeFolderKind::audio,
                                                                       false, true)
                                      : juce::String();

            project.setTrackMonitoring (*player, true);
            NormaLookAndFeel laf;
            KomitesPlayerEditorView view (session, *player, laf);
            view.setSize (1400, 340);
            view.refreshForTesting();

            const auto headroomBefore = view.getHeadroomTextForTesting();
            const bool frozen = view.clickFreezeForTesting();
            view.refreshForTesting();

            check ("GAP-1 freeze: the tab action freezes in one step named Freeze Player",
                   frozen && FreezeController::isFrozen (*player)
                       && edit.getUndoManager().getUndoDescription() == "Freeze Player");
            check ("GAP-2 frozen header: the headroom line is hidden while frozen",
                   headroomBefore.isNotEmpty() && view.getHeadroomTextForTesting().isEmpty());

            const bool undone = edit.getUndoManager().undo();
            view.refreshForTesting();

            check ("GAP-1 freeze: one undo unfreezes and restores monitoring",
                   undone && ! FreezeController::isFrozen (*player)
                       && project.isTrackMonitoring (*player)
                       && view.getHeadroomTextForTesting().isNotEmpty());

            project.setTrackMonitoring (*player, false);
            tempDir.deleteRecursively();
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // GAP-3: the jam history survives a Keep, so the same span can be kept again.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("bass_slap");
        check ("GAP-3 jam keep again: a player is created", player != nullptr);

        if (player != nullptr)
        {
            juce::AudioBuffer<float> input (2, (int) (90.0 * kRate48));
            juce::AudioBuffer<float> output (2, (int) (90.0 * kRate48));
            for (int i = 0; i < input.getNumSamples(); ++i)
            {
                input.setSample (0, i, 0.2f);
                input.setSample (1, i, 0.2f);
                output.setSample (0, i, 0.15f);
                output.setSample (1, i, 0.15f);
            }

            controller->injectJamHistoryForTesting (*player, input, output, kRate48);

            juce::String error;
            const bool first = controller->keepJam (*player, 30.0, error);
            const bool second = error.isEmpty() && controller->keepJam (*player, 30.0, error);
            const auto folders = project.getTakeFolders (*player);
            int takes = 0;
            for (const auto& folder : folders)
                takes += (int) folder.takes.size();

            check ("GAP-3 jam keep again: keeping the same span twice makes a second take",
                   first && second && takes == 2);
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // GAP-4: seeking into the middle of a section does not count its start as late.
    //==============================================================================================
    {
        const auto tracksBefore = currentTracks();
        auto* player = controller->createPlayer ("drums_funk");
        const auto marker = MarkerController::add (edit, "Night Section", 0.0, 16.0);
        check ("GAP-4 seek: a player and a section exist", player != nullptr && marker.ok);

        if (player != nullptr && marker.ok)
        {
            const auto trackId = player->itemID.toString();
            FakeKomitesEngine fake;

            if (startSessionFake (*service, fake, check, "GAP-4 seek"))
            {
                auto state = controller->getState (*player);
                state->sections.clear();
                KomitesController::SectionStyle section;
                section.markerId = marker.markerId;
                section.styleText = "night verse style";
                state->sections.add (section);
                controller->setState (*player, *state);

                auto serviceTick = [&service]
                {
                    service->tickForTesting();
                    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                        mm->runDispatchLoopUntil (2);
                };

                const bool embedded = waitFor ([&]
                {
                    serviceTick();
                    const auto loaded = controller->getState (*player);
                    return loaded.has_value() && loaded->sections.size() == 1
                           && loaded->sections[0].styleTokens.size() == 12;
                }, 4000, true);
                check ("GAP-4 seek: the section style embeds", embedded);

                auto* sourceTrack = project.addAudioTrack ("Night Seek Source");
                const auto sourceTrackId = sourceTrack != nullptr ? sourceTrack->itemID.toString()
                                                                  : juce::String();
                project.setTrackArmed (*player, true);
                const bool live = waitFor ([&]
                {
                    serviceTick();
                    return service->getLiveState (trackId)
                           == KomitesEngineService::PlayerLiveState::live;
                }, 3000);
                check ("GAP-4 seek: the player is live", live && sourceTrack != nullptr);

                auto hub = service->getHub();
                auto core = service->coreForTrack (trackId);
                auto source = hub != nullptr ? hub->findSource (sourceTrackId) : -1;

                if (source < 0 && hub != nullptr)
                    source = service->sourceForTrack (sourceTrackId);

                if (live && core != nullptr && hub != nullptr && source >= 0)
                {
                    std::vector<float> srcL (512, 0.25f), srcR (512, 0.25f);
                    std::vector<float> clipL (512, 0.0f), clipR (512, 0.0f);
                    float* sourceChannels[2] = { srcL.data(), srcR.data() };
                    float* clipChannels[2] = { clipL.data(), clipR.data() };

                    auto block = [&] (std::int64_t timeline)
                    {
                        const auto stamp = hub->stamp (timeline, 512, true);
                        hub->write (source, stamp.stream, sourceChannels, 2, 512);
                        core->process (clipChannels, 2,
                                       KomitesPlayerCore::Block { timeline, 512, true, false });

                        const auto pushed = core->getCounters().framesIn.load();
                        waitFor ([&]
                        {
                            return (std::uint64_t) fake.framesProcessed (0) >= pushed;
                        }, 2000);
                    };

                    for (int i = 0; i < 12; ++i)
                    {
                        block ((std::int64_t) i * 512);
                        serviceTick();
                    }

                    const auto lateBefore = core->getCounters().lateSectionChanges.load();
                    block (3 * 48000); // seek into the middle of the section
                    serviceTick();
                    const auto lateAfter = core->getCounters().lateSectionChanges.load();

                    check ("GAP-4 seek: seeking into a section does not count its start late",
                           lateAfter == lateBefore);
                }

                project.setTrackArmed (*player, false);
                service->setWantsLive (trackId, false);
                serviceTick();
                if (sourceTrack != nullptr)
                    project.deleteTrack (*sourceTrack);
                fake.stop();
            }

            MarkerController::remove (edit, marker.markerId);
        }

        deleteNewTracks (tracksBefore);
        controller->pumpCapture();
    }

    //==============================================================================================
    // Phase 0 A: raw input feed and level settings.
    //==============================================================================================
    {
        KomitesListenHub hub;
        const auto id = hub.addSource ("p0-a1-input", false);
        constexpr std::int64_t key = 1000;
        std::vector<float> input (256);

        for (int i = 0; i < 256; ++i)
            input[(std::size_t) i] = 0.001f * (float) (i + 1);

        const float* inputChannels[1] { input.data() };
        hub.setInputFeed (id, true);
        hub.pushInput (id, key, inputChannels, 1, 256);

        std::vector<float> left (256, 0.0f), right (256, 0.0f);
        const int first = hub.readInputAdd (id, key, 0, 100, left.data(), right.data());
        bool firstOk = first == 100;

        for (int i = 0; i < 100 && firstOk; ++i)
            firstOk = left[(std::size_t) i] == input[(std::size_t) i]
                      && right[(std::size_t) i] == input[(std::size_t) i];

        std::fill (left.begin(), left.end(), 0.0f);
        std::fill (right.begin(), right.end(), 0.0f);
        const int second = hub.readInputAdd (id, key, 100, 156, left.data(), right.data());
        bool secondOk = second == 156;

        for (int i = 0; i < 156 && secondOk; ++i)
            secondOk = left[(std::size_t) i] == input[(std::size_t) (100 + i)]
                       && right[(std::size_t) i] == input[(std::size_t) (100 + i)];

        std::fill (left.begin(), left.end(), 0.0f);
        std::fill (right.begin(), right.end(), 0.0f);
        const int third = hub.readInputAdd (id, key, 200, 100, left.data(), right.data());
        bool thirdOk = third == 56;

        for (int i = 0; i < 56 && thirdOk; ++i)
            thirdOk = left[(std::size_t) i] == input[(std::size_t) (200 + i)]
                      && right[(std::size_t) i] == input[(std::size_t) (200 + i)];

        check ("P0-A1 the hub keeps one callback's input per source",
               id >= 0 && firstOk && secondOk && thirdOk);
    }

    {
        KomitesListenHub hub;
        const auto id = hub.addSource ("p0-a1-stale", false);
        constexpr std::int64_t key = 2000;
        std::vector<float> input (256, 0.25f);
        const float* inputChannels[1] { input.data() };
        hub.setInputFeed (id, true);
        hub.pushInput (id, key, inputChannels, 1, 256);

        std::vector<float> left (64, 0.5f), right (64, -0.5f);
        const auto leftCopy = left;
        const auto rightCopy = right;
        const int stale = hub.readInputAdd (id, key + 256, 0, 64, left.data(), right.data());
        const bool staleSilent = stale == 0 && left == leftCopy && right == rightCopy;

        hub.setInputFeed (id, false);
        const int off = hub.readInputAdd (id, key, 0, 64, left.data(), right.data());
        const bool offSilent = off == 0 && left == leftCopy && right == rightCopy;
        check ("P0-A1 a stale key or a feed that is off reads as silence",
               id >= 0 && staleSilent && offSilent);
    }

    {
        KomitesListenHub hub;
        const auto id = hub.addSource ("p0-a1-stereo", false);
        constexpr std::int64_t key = 3000;
        std::vector<float> leftInput (128), rightInput (128), third (128);

        for (int i = 0; i < 128; ++i)
        {
            leftInput[(std::size_t) i] = 0.5f * (float) i;
            rightInput[(std::size_t) i] = -0.25f * (float) i;
            third[(std::size_t) i] = 99.0f;
        }

        const float* inputChannels[3] { leftInput.data(), rightInput.data(), third.data() };
        hub.setInputFeed (id, true);
        hub.pushInput (id, key, inputChannels, 3, 128);

        std::vector<float> left (128, 0.0f), right (128, 0.0f);
        const int got = hub.readInputAdd (id, key, 0, 128, left.data(), right.data());
        bool ok = got == 128;

        for (int i = 0; i < 128 && ok; ++i)
            ok = left[(std::size_t) i] == leftInput[(std::size_t) i]
                 && right[(std::size_t) i] == rightInput[(std::size_t) i];

        check ("P0-A1 stereo input keeps its channels", id >= 0 && ok);
    }

    {
        KomitesTapInputOffset offset;
        const bool ok = offset.take (4000, 128) == 0
                        && offset.take (4000, 128) == 128
                        && offset.take (4256, 64) == 0;
        check ("P0-A2 a split callback reads its input in order", ok);
    }

    {
        KomitesListenHub hub;
        const auto id = hub.addSource ("p0-a2-tap", false);
        constexpr std::int64_t key = 5000;
        constexpr std::int64_t stream = 10000;
        std::vector<float> inputLeft (512), inputRight (512);

        for (int i = 0; i < 512; ++i)
        {
            inputLeft[(std::size_t) i] = 1.0f + 0.001f * (float) i;
            inputRight[(std::size_t) i] = -1.0f - 0.002f * (float) i;
        }

        const float* inputChannels[2] { inputLeft.data(), inputRight.data() };
        hub.setInputFeed (id, true);
        hub.pushInput (id, key, inputChannels, 2, 512);

        std::vector<float> trackLeft (512), trackRight (512);

        for (int i = 0; i < 512; ++i)
        {
            trackLeft[(std::size_t) i] = 0.01f * (float) (i % 17);
            trackRight[(std::size_t) i] = -0.02f * (float) (i % 13);
        }

        const auto trackLeftCopy = trackLeft;
        const auto trackRightCopy = trackRight;
        const float* blockA[2] { trackLeft.data(), trackRight.data() };
        const float* blockB[2] { trackLeft.data() + 300, trackRight.data() + 300 };
        KomitesTapPlugin::writeWithInput (hub, id, stream, key, 0, blockA, 2, 300);
        KomitesTapPlugin::writeWithInput (hub, id, stream + 300, key, 300, blockB, 2, 212);

        std::vector<float> outLeft (512, 0.0f), outRight (512, 0.0f);
        const int read = hub.readAdd (id, stream, 512, 1.0f, outLeft.data(), outRight.data());
        bool fedOk = read == 512;

        for (int i = 0; i < 512 && fedOk; ++i)
            fedOk = std::abs (outLeft[(std::size_t) i]
                              - (trackLeft[(std::size_t) i] + inputLeft[(std::size_t) i]))
                        < 1.0e-5f
                    && std::abs (outRight[(std::size_t) i]
                                 - (trackRight[(std::size_t) i] + inputRight[(std::size_t) i]))
                           < 1.0e-5f;

        const bool buffersUnchanged = trackLeft == trackLeftCopy && trackRight == trackRightCopy;

        hub.setInputFeed (id, false);
        const auto streamOff = stream + 4096;
        KomitesTapPlugin::writeWithInput (hub, id, streamOff, key, 0, blockA, 2, 300);
        KomitesTapPlugin::writeWithInput (hub, id, streamOff + 300, key, 300, blockB, 2, 212);
        std::vector<float> offLeft (512, 0.0f), offRight (512, 0.0f);
        const int readOff = hub.readAdd (id, streamOff, 512, 1.0f, offLeft.data(),
                                         offRight.data());
        bool offOk = readOff == 512;

        for (int i = 0; i < 512 && offOk; ++i)
            offOk = offLeft[(std::size_t) i] == trackLeft[(std::size_t) i]
                     && offRight[(std::size_t) i] == trackRight[(std::size_t) i];

        constexpr int chunkFrames = 600;
        const auto chunkKey = key + 1;
        const auto chunkStream = streamOff + 4096;
        std::vector<float> chunkInputLeft (chunkFrames, 0.3f), chunkInputRight (chunkFrames, -0.4f);
        const float* chunkInputChannels[2] { chunkInputLeft.data(), chunkInputRight.data() };
        hub.setInputFeed (id, true);
        hub.pushInput (id, chunkKey, chunkInputChannels, 2, chunkFrames);
        std::vector<float> chunkTrackLeft (chunkFrames, 0.05f), chunkTrackRight (chunkFrames, 0.07f);
        const float* chunkBlock[2] { chunkTrackLeft.data(), chunkTrackRight.data() };
        KomitesTapPlugin::writeWithInput (hub, id, chunkStream, chunkKey, 0, chunkBlock, 2,
                                          chunkFrames);
        std::vector<float> chunkOutLeft (chunkFrames, 0.0f), chunkOutRight (chunkFrames, 0.0f);
        const int chunkRead = hub.readAdd (id, chunkStream, chunkFrames, 1.0f,
                                           chunkOutLeft.data(), chunkOutRight.data());
        bool chunkOk = chunkRead == chunkFrames;

        for (int i = 0; i < chunkFrames && chunkOk; ++i)
            chunkOk = std::abs (chunkOutLeft[(std::size_t) i]
                                - (chunkTrackLeft[(std::size_t) i]
                                   + chunkInputLeft[(std::size_t) i]))
                          < 1.0e-5f
                      && std::abs (chunkOutRight[(std::size_t) i]
                                   - (chunkTrackRight[(std::size_t) i]
                                      + chunkInputRight[(std::size_t) i]))
                             < 1.0e-5f;

        check ("P0-A2 the tap adds the fed input to what it writes",
               id >= 0 && fedOk && buffersUnchanged && offOk && chunkOk);
    }

    {
        bool ok = true;

        for (int mask = 0; mask < 16; ++mask)
        {
            const bool hardwareMonitoring = (mask & 1) != 0;
            const bool armed = (mask & 2) != 0;
            const bool kantusMonitors = (mask & 4) != 0;
            const bool hasWaveInput = (mask & 8) != 0;
            const bool expected = hardwareMonitoring && armed && ! kantusMonitors && hasWaveInput;

            if (KomitesEngineService::shouldFeedRawInput (hardwareMonitoring, armed,
                                                          kantusMonitors, hasWaveInput)
                != expected)
                ok = false;
        }

        check ("P0-A3 raw input feeds only an armed track that Kantus does not monitor", ok);
    }

    {
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("KantusP0AListen_"
                                               + juce::String (juce::Time::currentTimeMillis()));
        folder.createDirectory();
        const auto file = folder.getChildFile ("settings.xml");
        const auto missing = folder.getChildFile ("missing.xml");
        const auto defaults = KomitesEngineService::Settings::load (missing);
        KomitesEngineService::Settings settings;
        settings.hardwareMonitoring = false;
        settings.evenOutLevel = true;
        const bool saved = settings.save (file);
        const auto loaded = KomitesEngineService::Settings::load (file);
        check ("P0-A3 settings keep hardware monitoring on and even-out off by default, and save both",
               defaults.hardwareMonitoring && ! defaults.evenOutLevel && saved
                   && ! loaded.hardwareMonitoring && loaded.evenOutLevel);
        folder.deleteRecursively();
    }

    {
        const auto file = juce::File::createTempFile (".xml");
        bool ok = false;
        {
            KomitesEngineService localService (session.getEngine(), file);
            auto core = localService.coreForTrack ("p0-a3-level-track");
            const bool offByDefault = core != nullptr && ! core->isAutoLevelOn();
            auto settings = localService.getSettings();
            settings.evenOutLevel = true;
            localService.setSettings (settings);
            ok = offByDefault && core != nullptr && core->isAutoLevelOn();
        }
        file.deleteFile();
        check ("P0-A3 a new player core does not even out the level, and the setting turns it on", ok);
    }

    // Leave the session service stopped and its edit without our tracks.
    service->stopEngine();
    controller->setEdit (edit, project);
}

} // namespace kantus::tests
