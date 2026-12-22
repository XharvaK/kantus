#include "tests/LiveJamSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesPresets.h"
#include "engine/McpToolCatalog.h"
#include "engine/ProjectController.h"
#include "tests/FakeKomitesEngine.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <barrier>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <thread>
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
    return [rate, frequency, amplitude] (std::int64_t position, float* left, float* right,
                                         int numSamples)
    {
        const auto twoPi = juce::MathConstants<double>::twoPi;

        for (int i = 0; i < numSamples; ++i)
        {
            const auto value = (float) (amplitude * std::sin (twoPi * frequency
                                                              * (double) (position + i) / rate));
            left[i] = value;
            right[i] = value;
        }
    };
}

Signal impulseAt (std::int64_t position, float value = 1.0f)
{
    return [position, value] (std::int64_t start, float* left, float* right, int numSamples)
    {
        const auto local = position - start;

        if (local >= 0 && local < numSamples)
        {
            left[local] = value;
            right[local] = value;
        }
    };
}

Signal constant (float value)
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

bool readWav (const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (manager.createReaderFor (file));

    if (reader == nullptr)
        return false;

    sampleRate = reader->sampleRate;

    if (reader->lengthInSamples <= 0 || reader->lengthInSamples > 400000000)
        return false;

    buffer.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
    return reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true);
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

//==================================================================================================
// Hub, core and fake engine, driven block by block (as LiveTimingSelfTests does).

struct Rig
{
    KomitesEngineClient client { 1 };
    FakeKomitesEngine fake;
    std::unique_ptr<KomitesListenHub> hub;
    std::unique_ptr<KomitesPlayerCore> core;

    KomitesListenHub::SourceId src = -1;

    double rate = 48000.0;
    int maxBlock = 512;
    int fdev = (int) kFrameSamples;

    std::vector<float> outL;
    std::vector<float> outR;
    std::vector<float> srcL;
    std::vector<float> srcR;
    std::vector<float> clipL;
    std::vector<float> clipR;

    bool start (const CheckFn& check, const char* label, double deviceRate, int blockSize)
    {
        rate = deviceRate;
        fdev = (int) std::llround (rate / 25.0);
        maxBlock = blockSize;

        juce::String error;
        const bool opened = client.openChannelsOnly (error);
        check (juce::String ("live-jam: ") + label + ": the client opens its channels", opened);

        if (! opened)
            return false;

        const bool started = fake.start (client.getMappingName(), client.getEventName(),
                                         client.getPipeName(), FakeKomitesEngine::Options {},
                                         error);
        check (juce::String ("live-jam: ") + label + ": the fake engine starts", started);

        if (! started)
            return false;

        const bool ready = waitFor ([this]() { return client.getStatus().state == kStateReady; },
                                    3000);
        check (juce::String ("live-jam: ") + label + ": ready within 3 s", ready);

        if (! ready)
            return false;

        hub = std::make_unique<KomitesListenHub>();
        hub->setSampleRate (rate);

        src = hub->addSource ("src", false);
        check (juce::String ("live-jam: ") + label + ": the source registers", src >= 0);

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
        return src >= 0;
    }

    void block (std::int64_t timeline, int numSamples, bool playing, std::int64_t blockKey,
                const Signal& sourceSignal, const Signal& clipSignal)
    {
        const auto stamp = hub->stamp (timeline, numSamples, playing, blockKey);
        const bool live = playing || hub->isJam();

        std::fill (srcL.begin(), srcL.begin() + numSamples, 0.0f);
        std::fill (srcR.begin(), srcR.begin() + numSamples, 0.0f);
        std::fill (clipL.begin(), clipL.begin() + numSamples, 0.0f);
        std::fill (clipR.begin(), clipR.begin() + numSamples, 0.0f);

        if (sourceSignal)
            sourceSignal (stamp.stream, srcL.data(), srcR.data(), numSamples);

        if (clipSignal)
            clipSignal (stamp.stream, clipL.data(), clipR.data(), numSamples);

        if (live && src >= 0)
        {
            float* sourceChannels[2] = { srcL.data(), srcR.data() };
            hub->write (src, stamp.stream, sourceChannels, 2, numSamples);
        }

        float* channels[2] = { clipL.data(), clipR.data() };
        core->process (channels, 2,
                       KomitesPlayerCore::Block { timeline, numSamples, playing, false, blockKey });

        if (live)
        {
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
        }
    }

    bool waitForEngine (int timeoutMs = 5000)
    {
        const auto pushed = core->getCounters().framesIn.load (std::memory_order_acquire);
        return waitFor ([this, pushed]()
                        {
                            return (std::uint64_t) fake.framesProcessed (0) >= pushed;
                        }, timeoutMs);
    }

    void jam (std::int64_t length, int blockSize, const Signal& sourceSignal)
    {
        for (std::int64_t key = 0; key < length;)
        {
            const auto count = (int) std::min<std::int64_t> (blockSize, length - key);
            block (0, count, false, key, sourceSignal, {});
            waitForEngine();
            key += count;
        }
    }
};

//==================================================================================================
// The session's service and controller, with a jam player and one listened source.

struct SessionRig
{
    SessionRig (AudioSession& s, KomitesController& c, FakeKomitesEngine& engine,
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

    ~SessionRig()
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
    KomitesListenHub::SourceId source = -1;
    std::shared_ptr<KomitesPlayerCore> core;

    juce::String sourceTrackId;

    std::vector<float> srcL;
    std::vector<float> srcR;
    std::vector<float> clipL;
    std::vector<float> clipR;
    std::vector<float> inL;
    std::vector<float> inR;
    std::vector<float> outL;
    std::vector<float> outR;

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

    bool start (const CheckFn& check, const juce::String& label)
    {
        service.setDeviceFormat (rate, 4096);
        core = service.coreForTrack (playerId);

        if (core == nullptr)
        {
            check (label + ": the player has a core", false);
            return false;
        }

        // The jam's input capture is the raw selection mix; keep the leveller out of the test.
        core->setAutoLevel (false);

        auto* sourceTrack = project.addAudioTrack ("LJ Source");

        if (sourceTrack == nullptr)
        {
            check (label + ": the source track is created", false);
            return false;
        }

        sourceTrackId = sourceTrack->itemID.toString();
        service.tickForTesting();
        source = service.getHub()->findSource (sourceTrackId);

        if (source < 0)
            source = service.sourceForTrack (sourceTrackId);

        check (label + ": the source registers in the hub", source >= 0);
        check (label + ": the player is live",
               service.getLiveState (playerId) == KomitesEngineService::PlayerLiveState::live);

        fakeStart = fake.framesProcessed (0);
        pushedStart = core->getCounters().framesIn.load (std::memory_order_acquire);

        srcL.assign ((std::size_t) kMaxJamBlock, 0.0f);
        srcR.assign ((std::size_t) kMaxJamBlock, 0.0f);
        clipL.assign ((std::size_t) kMaxJamBlock, 0.0f);
        clipR.assign ((std::size_t) kMaxJamBlock, 0.0f);
        return source >= 0;
    }

    static constexpr int kMaxJamBlock = 4096;

    void grow (std::vector<float>& values, std::size_t required)
    {
        if (values.size() < required)
            values.resize (required, 0.0f);
    }

    std::int64_t firstStream = -1;

    void jam (std::int64_t length, int blockSize, const Signal& signal)
    {
        for (std::int64_t key = 0; key < length;)
        {
            const auto count = (int) std::min<std::int64_t> (blockSize, length - key);
            const auto stamp = service.getHub()->stamp (0, count, false, key);

            if (firstStream < 0)
                firstStream = stamp.stream;

            std::fill (srcL.begin(), srcL.begin() + count, 0.0f);
            std::fill (srcR.begin(), srcR.begin() + count, 0.0f);
            std::fill (clipL.begin(), clipL.begin() + count, 0.0f);
            std::fill (clipR.begin(), clipR.begin() + count, 0.0f);

            if (signal)
                signal (stamp.stream, srcL.data(), srcR.data(), count);

            if (source >= 0)
            {
                float* sourceChannels[2] = { srcL.data(), srcR.data() };
                service.getHub()->write (source, stamp.stream, sourceChannels, 2, count);
            }

            grow (inL, (std::size_t) (stamp.stream + count));
            grow (inR, (std::size_t) (stamp.stream + count));

            for (int i = 0; i < count; ++i)
            {
                inL[(std::size_t) (stamp.stream + i)] = srcL[(std::size_t) i];
                inR[(std::size_t) (stamp.stream + i)] = srcR[(std::size_t) i];
            }

            float* channels[2] = { clipL.data(), clipR.data() };
            core->process (channels, 2,
                           KomitesPlayerCore::Block { 0, count, false, false, key });

            grow (outL, (std::size_t) (stamp.stream + count));
            grow (outR, (std::size_t) (stamp.stream + count));

            for (int i = 0; i < count; ++i)
            {
                outL[(std::size_t) (stamp.stream + i)] = clipL[(std::size_t) i];
                outR[(std::size_t) (stamp.stream + i)] = clipR[(std::size_t) i];
            }

            controller.pumpCapture();
            waitForEngine();
            key += count;
        }
    }
};

bool sameStamp (const KomitesListenHub::Stamp& a, const KomitesListenHub::Stamp& b)
{
    return a.stream == b.stream && a.timelineSample == b.timelineSample && a.epoch == b.epoch
           && a.lap == b.lap && a.reset == b.reset && a.wrapped == b.wrapped;
}

//==================================================================================================

void testJamClock (const CheckFn& check)
{
    KomitesListenHub hub;
    hub.setSampleRate (48000.0);

    const auto stopped = hub.stamp (0, 512, false);
    check ("live-jam: jam clock: the stopped stamp keeps the stream", ! stopped.reset);

    hub.setJam (true);
    check ("live-jam: jam clock: the hub reports Jam", hub.isJam());

    constexpr int blocks = 100;
    std::vector<KomitesListenHub::Stamp> stamps;
    stamps.reserve (blocks);
    bool contiguous = true;
    bool noTimeline = true;
    bool lapsZero = true;
    bool oneReset = true;
    std::uint32_t epoch = 0;

    for (int i = 0; i < blocks; ++i)
    {
        const auto stamp = hub.stamp (0, 512, false, (std::int64_t) i * 512);
        stamps.push_back (stamp);

        contiguous = contiguous && stamp.stream == (std::int64_t) i * 512;
        noTimeline = noTimeline && stamp.timelineSample == KomitesListenHub::kNoTimeline;
        lapsZero = lapsZero && stamp.lap == 0;
        oneReset = oneReset && stamp.reset == (i == 0);

        if (i == 0)
            epoch = stamp.epoch;
        else
            oneReset = oneReset && stamp.epoch == epoch;
    }

    check ("live-jam: jam clock: 100 blocks of 512 advance the stream by 512 each",
           contiguous);
    check ("live-jam: jam clock: every jam stamp has kNoTimeline and lap 0",
           noTimeline && lapsZero);
    check ("live-jam: jam clock: the first jam block starts a new epoch with reset",
           oneReset && epoch == stopped.epoch + 1u);
    check ("live-jam: jam clock: only the first jam block is a reset", oneReset);

    // Two threads stamping the same jam blocks agree, as in the hub's playing test.
    constexpr int iterations = 2000;
    std::vector<KomitesListenHub::Stamp> first ((std::size_t) iterations);
    std::vector<KomitesListenHub::Stamp> second ((std::size_t) iterations);
    std::barrier<> sync (2);

    auto worker = [&] (std::vector<KomitesListenHub::Stamp>& destination)
    {
        for (int i = 0; i < iterations; ++i)
        {
            const auto key = (std::int64_t) (blocks + 10 + i) * 64;
            sync.arrive_and_wait();
            destination[(std::size_t) i] = hub.stamp (0, 64, false, key);
            sync.arrive_and_wait();
        }
    };

    std::thread a (worker, std::ref (first));
    std::thread b (worker, std::ref (second));
    a.join();
    b.join();

    bool identical = true;

    for (int i = 0; i < iterations && identical; ++i)
        identical = sameStamp (first[(std::size_t) i], second[(std::size_t) i]);

    check ("live-jam: jam clock: two threads stamping the same jam block agree", identical);
}

void testJamPlacement (const CheckFn& check)
{
    constexpr std::int64_t impulse = 48000 + 123;
    constexpr std::int64_t expected = impulse + 6 * 1920;

    Rig rig;

    if (! rig.start (check, "placement", 48000.0, 512))
        return;

    rig.hub->setJam (true);
    rig.jam (3 * 48000, 512, impulseAt (impulse));

    int nonZero = 0;
    std::int64_t position = -1;

    for (std::int64_t i = 0; i < (std::int64_t) rig.outL.size(); ++i)
        if (std::abs (rig.outL[(std::size_t) i]) > 1.0e-9f)
        {
            ++nonZero;
            position = i;
        }

    check ("live-jam: placement: an impulse at jam stream T is answered at T + 6 * 1920",
           nonZero == 1 && position == expected
               && rig.outL[(std::size_t) expected] == 1.0f);
    check ("live-jam: placement: no late frames",
           rig.core->getCounters().lateFrames.load() == 0);

    // The rings carry the same audio at the same stream positions as what played.
    std::vector<float> ringL (16384, 0.0f);
    std::vector<float> ringR (16384, 0.0f);
    std::vector<float> captured;
    KomitesCaptureRing::BlockInfo info;

    while (rig.core->getCaptureRing().read (info, ringL.data(), ringR.data(), 16384))
    {
        if ((std::int64_t) captured.size() < info.stream + info.numSamples)
            captured.resize ((std::size_t) (info.stream + info.numSamples), 0.0f);

        for (int i = 0; i < info.numSamples; ++i)
            captured[(std::size_t) (info.stream + i)] = ringL[(std::size_t) i];
    }

    bool ringMatches = (std::int64_t) captured.size() == (std::int64_t) rig.outL.size();

    if (ringMatches)
        for (std::size_t i = 0; i < captured.size(); ++i)
            if (captured[i] != rig.outL[i])
            {
                ringMatches = false;
                break;
            }

    check ("live-jam: placement: the output capture ring holds exactly what played",
           ringMatches);
}

/** You play into a jam through a sound card with a delay: what the jam keeps of you is whole, and
    lies where you heard it. */
void testJamKeepsLiveInput (const CheckFn& check)
{
    constexpr std::int64_t rt = 1300;
    constexpr std::int64_t impulse = 48000 + 123;

    Rig rig;

    if (! rig.start (check, "live input", 48000.0, 512))
        return;

    rig.hub->setSourceLive (rig.src, true);
    rig.core->setRtSamples (rt);
    rig.hub->setJam (true);
    rig.jam (2 * 48000, 512, [&] (std::int64_t at, float* left, float* right, int count)
             {
                 constant (0.25f) (at, left, right, count);
                 impulseAt (impulse + rt) (at, left, right, count);
             });

    std::vector<float> ringL (16384, 0.0f);
    std::vector<float> ringR (16384, 0.0f);
    std::vector<float> heard;
    KomitesCaptureRing::BlockInfo info;
    bool contiguous = true;

    while (rig.core->getInputCaptureRing().read (info, ringL.data(), ringR.data(), 16384))
    {
        contiguous = contiguous && info.stream == (std::int64_t) heard.size();
        heard.insert (heard.end(), ringL.begin(), ringL.begin() + info.numSamples);
    }

    int holes = 0;

    for (std::size_t i = 0; i < heard.size(); ++i)
        holes += (std::int64_t) i != impulse && heard[i] != 0.25f ? 1 : 0;

    check ("live-jam: live input: the kept input runs on up to the newest moment",
           contiguous && (std::int64_t) heard.size() == 187 * 512 + 256 - rt);
    check ("live-jam: live input: it has no holes (" + juce::String (holes) + ")", holes == 0);
    check ("live-jam: live input: a hit lies where the player answered it from",
           (std::int64_t) heard.size() > impulse && heard[(std::size_t) impulse] == 1.0f);
}

void testOffByDefault (const CheckFn& check)
{
    Rig rig;

    if (! rig.start (check, "off by default", 48000.0, 512))
        return;

    bool passedThrough = true;

    for (int i = 0; i < 20; ++i)
    {
        rig.block (0, 512, false, (std::int64_t) i * 512, {}, constant (0.5f));

        for (int j = 0; j < 512; ++j)
            passedThrough = passedThrough
                            && rig.clipL[(std::size_t) j] == 0.5f
                            && rig.clipR[(std::size_t) j] == 0.5f;
    }

    check ("live-jam: off by default: stopped blocks pass through", passedThrough);
    check ("live-jam: off by default: nothing is pushed",
           rig.core->getCounters().framesIn.load() == 0
               && rig.core->getCounters().framesOut.load() == 0);
}

void testTransportStartEndsJam (const CheckFn& check)
{
    KomitesListenHub hub;
    hub.setSampleRate (48000.0);
    hub.setJam (true);

    const auto first = hub.stamp (0, 512, false, 0);
    const auto second = hub.stamp (0, 512, false, 512);
    check ("live-jam: transport start: jam blocks advance the stream",
           first.stream == 0 && second.stream == 512 && second.timelineSample
               == KomitesListenHub::kNoTimeline);

    // The transport starts: the hub ignores the key and starts its own epoch, as on play from
    // stop.
    const auto playing = hub.stamp (0, 512, true);
    check ("live-jam: transport start: the playing block starts its own epoch with reset",
           playing.reset && playing.epoch == second.epoch + 1u && playing.stream == 1024
               && playing.timelineSample == 0 && playing.lap == 0);
}

void testKeep30 (AudioSession& session, KomitesController& controller,
                 KomitesEngineService& service, FakeKomitesEngine& fake, const CheckFn& check)
{
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();

    auto* player = controller.createPlayer ("bass_slap");
    check ("live-jam: keep 30: the player exists", player != nullptr);

    if (player == nullptr)
        return;

    const auto playerId = player->itemID.toString();
    project.setTrackMonitoring (*player, true);
    controller.setTransportForTesting (false, false);
    service.tickForTesting();

    SessionRig rig (session, controller, fake, playerId);

    if (rig.start (check, "keep 30"))
    {
        service.setJam (true);
        check ("live-jam: keep 30: the service is jamming", service.isJam());

        rig.jam ((std::int64_t) std::llround (40.0 * rig.rate), 2048,
                 sineAt (rig.rate, 330.0, 0.5f));
        controller.pumpCapture();

        const auto total = (std::int64_t) rig.outL.size();
        const auto keep = (std::int64_t) std::llround (30.0 * rig.rate);
        const auto tracksBeforeKeep = te::getAudioTracks (edit).size();

        juce::String error;
        const bool kept = controller.keepJam (*player, 30.0, error);
        check ("live-jam: keep 30: keepJam succeeds", kept && error.isEmpty());

        const auto tracks = te::getAudioTracks (edit);
        const int playerIndex = tracks.indexOf (player);
        auto* jamInput = playerIndex > 0 ? tracks[playerIndex - 1] : nullptr;

        check ("live-jam: keep 30: one new audio track 'Jam input' sits right above the player",
               tracks.size() == tracksBeforeKeep + 1 && jamInput != nullptr
                   && jamInput->getName() == "Jam input");

        const auto folders = project.getTakeFolders (*player);
        check ("live-jam: keep 30: one new take on the player",
               folders.size() == 1 && folders[0].takes.size() == 1);

        const auto playhead = edit.getTransport().getPosition();
        const auto startBeat = edit.tempoSequence.toBeats (playhead).inBeats();
        const auto endBeat = edit.tempoSequence.toBeats (
                                 playhead + te::TimeDuration::fromSeconds (30.0))
                                 .inBeats();

        if (jamInput != nullptr && jamInput->getClips().size() == 1)
        {
            auto* clip = jamInput->getClips().getFirst();
            const auto clipStart = clip->getPosition().getStart();
            const auto clipEnd = clip->getPosition().getEnd();

            check ("live-jam: keep 30: the input region starts at the playhead",
                   std::abs (clipStart.inSeconds() - playhead.inSeconds()) < 1.0e-6);
            check ("live-jam: keep 30: the input region is exactly 30 s",
                   std::abs ((clipEnd - clipStart).inSeconds() - 30.0) < 1.0e-3);

            if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip))
            {
                juce::AudioBuffer<float> audio;
                double sampleRate = 0.0;
                const bool read = readWav (wave->getAudioFile().getFile(), audio, sampleRate);
                bool equal = read && audio.getNumChannels() == 2
                             && audio.getNumSamples() == (int) keep
                             && sampleRate == rig.rate;

                if (equal)
                    for (int i = 0; i < audio.getNumSamples(); ++i)
                        if (std::abs (audio.getSample (0, i)
                                      - rig.inL[(std::size_t) (total - keep + i)]) > 1.0e-7f)
                        {
                            equal = false;
                            break;
                        }

                check ("live-jam: keep 30: the input region is the last 30 s of input", equal);
            }
        }
        else
        {
            check ("live-jam: keep 30: the input region is the last 30 s of input", false);
        }

        if (folders.size() == 1 && folders[0].takes.size() == 1)
        {
            const auto& take = folders[0].takes[0];
            check ("live-jam: keep 30: the take starts at the playhead and is exactly 30 s",
                   std::abs (take.startBeat - startBeat) < 1.0e-6
                       && std::abs (take.lengthBeats - (endBeat - startBeat)) < 1.0e-6);

            juce::AudioBuffer<float> audio;
            double sampleRate = 0.0;
            const bool read = readWav (take.audioFile, audio, sampleRate);
            bool equal = read && audio.getNumChannels() == 2
                         && audio.getNumSamples() == (int) keep && sampleRate == rig.rate;
            if (equal)
                for (int i = 0; i < audio.getNumSamples(); ++i)
                    if (std::abs (audio.getSample (0, i)
                                  - rig.outL[(std::size_t) (total - keep + i)]) > 1.0e-7f)
                    {
                        equal = false;
                        break;
                    }

            check ("live-jam: keep 30: the take is the last 30 s of the player's output", equal);
        }

        check ("live-jam: keep 30: one undo removes both regions",
               undoManager.undo() && te::getAudioTracks (edit).size() == tracksBeforeKeep
                   && project.getTakeFolders (*player).empty());
    }

    service.setJam (false);
    project.setTrackMonitoring (*player, false);
    project.deleteTrack (*player);
    controller.pumpCapture();
}

void testTooShort (AudioSession& session, KomitesController& controller,
                   KomitesEngineService& service, FakeKomitesEngine& fake, const CheckFn& check)
{
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();

    auto* player = controller.createPlayer ("bass_slap");
    check ("live-jam: too short: the player exists", player != nullptr);

    if (player == nullptr)
        return;

    project.setTrackMonitoring (*player, true);
    controller.setTransportForTesting (false, false);
    service.tickForTesting();

    SessionRig rig (session, controller, fake, player->itemID.toString());

    if (rig.start (check, "too short"))
    {
        service.setJam (true);
        rig.jam ((std::int64_t) std::llround (10.0 * rig.rate), 2048,
                 sineAt (rig.rate, 220.0, 0.4f));
        controller.pumpCapture();

        const auto tracksBefore = te::getAudioTracks (edit).size();
        juce::String error;
        const bool kept = controller.keepJam (*player, 30.0, error);

        check ("live-jam: too short: keepJam fails with too_short",
               ! kept && error == "too_short");
        check ("live-jam: too short: nothing is added",
               te::getAudioTracks (edit).size() == tracksBefore
                   && project.getTakeFolders (*player).empty());
    }

    service.setJam (false);
    project.setTrackMonitoring (*player, false);
    project.deleteTrack (*player);
    controller.pumpCapture();
}

void testRingsWrap (AudioSession& session, KomitesController& controller,
                    KomitesEngineService& service, FakeKomitesEngine& fake, const CheckFn& check)
{
    auto& project = session.getProjectController();

    auto* player = controller.createPlayer ("bass_slap");
    check ("live-jam: rings wrap: the player exists", player != nullptr);

    if (player == nullptr)
        return;

    project.setTrackMonitoring (*player, true);
    controller.setTransportForTesting (false, false);
    service.tickForTesting();

    SessionRig rig (session, controller, fake, player->itemID.toString());

    if (rig.start (check, "rings wrap"))
    {
        service.setJam (true);

        const auto total = (std::int64_t) std::llround (150.0 * rig.rate);
        rig.jam (total, 2048, sineAt (rig.rate, 180.0, 0.4f));
        controller.pumpCapture();

        const auto keep = (std::int64_t) std::llround (120.0 * rig.rate);
        const auto end = (std::int64_t) rig.outL.size();
        check ("live-jam: rings wrap: the jam ran past the 130 s ring",
               end == rig.firstStream + total);

        juce::String error;
        const bool kept = controller.keepJam (*player, 120.0, error);
        check ("live-jam: rings wrap: keepJam succeeds", kept && error.isEmpty());

        const auto folders = project.getTakeFolders (*player);

        if (folders.size() == 1 && folders[0].takes.size() == 1)
        {
            juce::AudioBuffer<float> audio;
            double sampleRate = 0.0;
            const bool read = readWav (folders[0].takes[0].audioFile, audio, sampleRate);
            bool equal = read && audio.getNumSamples() == (int) keep && sampleRate == rig.rate;

            if (equal)
                for (int i = 0; i < audio.getNumSamples(); ++i)
                    if (std::abs (audio.getSample (0, i)
                                  - rig.outL[(std::size_t) (end - keep + i)]) > 1.0e-7f)
                    {
                        equal = false;
                        break;
                    }

            check ("live-jam: rings wrap: the kept 120 s match the last 120 s played", equal);
        }
        else
        {
            check ("live-jam: rings wrap: the kept 120 s match the last 120 s played", false);
        }
    }

    service.setJam (false);
    project.setTrackMonitoring (*player, false);
    project.deleteTrack (*player);
    controller.pumpCapture();
}

void testCommands (AudioSession& session, KomitesController& controller,
                   KomitesEngineService& service, const CheckFn& check)
{
    auto& project = session.getProjectController();

    auto args = juce::var (new juce::DynamicObject());
    args.getDynamicObject()->setProperty ("on", true);

    const auto reply = controller.applyCommand ("live.jam", args);
    auto* replyObject = reply.getDynamicObject();
    check ("live-jam: commands: live.jam turns Jam on",
           replyObject != nullptr && (bool) replyObject->getProperty ("ok") && service.isJam());

    const auto status = controller.applyCommand ("live.status", juce::var());
    auto* statusObject = status.getDynamicObject();
    check ("live-jam: commands: live.status reports jam",
           statusObject != nullptr && (bool) statusObject->getProperty ("ok")
               && (bool) statusObject->getProperty ("jam"));

    const auto* tool = kantus::mcp::findTool ("kantus.live");
    check ("live-jam: commands: the kantus.live tool lists live.jam and live.jamKeep",
           tool != nullptr && tool->ops.contains ("live.jam")
               && tool->ops.contains ("live.jamKeep"));

    auto* player = controller.createPlayer ("bass_slap");
    check ("live-jam: commands: a player exists", player != nullptr);

    if (player != nullptr)
    {
        auto keepArgs = juce::var (new juce::DynamicObject());
        keepArgs.getDynamicObject()->setProperty ("trackId", player->itemID.toString());
        keepArgs.getDynamicObject()->setProperty ("seconds", 30.0);

        const auto keepReply = controller.applyCommand ("live.jamKeep", keepArgs);
        auto* keepObject = keepReply.getDynamicObject();

        check ("live-jam: commands: jamKeep with no jam returns nothing_played",
               keepObject != nullptr && ! (bool) keepObject->getProperty ("ok")
                   && keepObject->getProperty ("error").toString() == "nothing_played");

        project.deleteTrack (*player);
        controller.pumpCapture();
    }

    service.setJam (false);
}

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

/** The Jam tab's overview: 90 s injected at 48 kHz in 120 one-second bins leaves 30 empty bins,
    then each bin's peak is the injected maximum of that second (input: 0.2 + 0.005 * second,
    output: a 0.5 spike in second 60 only). */
void testOverview (AudioSession& session, KomitesController& controller, const CheckFn& check)
{
    auto* player = controller.createPlayer ("bass_slap");
    check ("live-jam: overview: the player exists", player != nullptr);

    if (player == nullptr)
        return;

    constexpr double rate = 48000.0;
    constexpr int seconds = 90;
    juce::AudioBuffer<float> input (1, seconds * (int) rate);
    juce::AudioBuffer<float> output (2, seconds * (int) rate);
    input.clear();
    output.clear();

    for (int second = 0; second < seconds; ++second)
    {
        // One sample at the second's level in its middle, a quieter one elsewhere in it.
        input.setSample (0, second * (int) rate + 24000, 0.2f + 0.005f * (float) second);
        input.setSample (0, second * (int) rate + 100, -0.1f);
    }

    output.setSample (1, 60 * (int) rate + 1000, -0.5f);
    controller.injectJamHistoryForTesting (*player, input, output, rate);

    const auto overview = controller.getJamOverview (*player, 120);
    bool leadingZero = overview.input.size() == 120 && overview.output.size() == 120;
    bool inputPeaks = leadingZero;
    bool outputPeaks = leadingZero;

    for (int bin = 0; leadingZero && bin < 30; ++bin)
        leadingZero = overview.input[(std::size_t) bin] == 0.0f && overview.output[(std::size_t) bin] == 0.0f;

    for (int bin = 30; inputPeaks && bin < 120; ++bin)
        inputPeaks = std::abs (overview.input[(std::size_t) bin] - (0.2f + 0.005f * (float) (bin - 30))) < 1.0e-6f;

    for (int bin = 30; outputPeaks && bin < 120; ++bin)
        outputPeaks = overview.output[(std::size_t) bin] == (bin == 90 ? 0.5f : 0.0f);

    check ("live-jam: overview: 30 leading empty bins on both sides", leadingZero);
    check ("live-jam: overview: each input bin holds that second's peak", inputPeaks);
    check ("live-jam: overview: the output's one spike lands in its bin, either channel", outputPeaks);
    check ("live-jam: overview: 90 s of history", std::abs (overview.seconds - 90.0) < 1.0e-9);

    const auto empty = controller.getJamOverview (*player, 0);
    check ("live-jam: overview: at least one bin", empty.input.size() == 1);

    session.getProjectController().deleteTrack (*player);
}

void runLiveJamSelfTests (AudioSession& session, const CheckFn& check)
{
    startFromEmptyProject (session);
    using namespace kantus::komites;

    testJamClock (check);
    testJamPlacement (check);
    testJamKeepsLiveInput (check);
    testOffByDefault (check);
    testTransportStartEndsJam (check);

    const auto* preset = KomitesPresets::find ("bass_slap");
    check ("live-jam setup: the bass preset exists", preset != nullptr);

    auto* service = session.getKomitesService();
    auto* controller = session.getKomitesController();

    check ("live-jam setup: the session has a service and a controller",
           service != nullptr && controller != nullptr);

    if (preset == nullptr || service == nullptr || controller == nullptr)
        return;

    FakeKomitesEngine fake;

    if (! startChannelsAndFake (*service, fake, check, "live-jam"))
        return;

    testKeep30 (session, *controller, *service, fake, check);
    testTooShort (session, *controller, *service, fake, check);
    testRingsWrap (session, *controller, *service, fake, check);
    testCommands (session, *controller, *service, check);
    testOverview (session, *controller, check);
}

} // namespace kantus::tests
