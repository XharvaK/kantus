#include "tests/LiveProtocolSelfTests.h"

#include "engine/KomitesEngineClient.h"
#include "engine/KomitesShm.h"
#include "tests/FakeKomitesEngine.h"
#include "tests/RtAllocationProbe.h"

#include <cstring>
#include <functional>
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

constexpr int kSamples = (int) kFrameSamples * (int) kChannels;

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

void fillFrame (std::vector<float>& audio, int frame)
{
    for (int i = 0; i < kSamples; ++i)
        audio[(std::size_t) i] = (float) frame * 0.001f + (float) (i & 1) * 0.5f;
}

bool frameAudioMatches (const std::vector<float>& audio, int frame)
{
    for (int i = 0; i < kSamples; ++i)
        if (audio[(std::size_t) i] != (float) frame * 0.001f + (float) (i & 1) * 0.5f)
            return false;

    return true;
}

FrameHeader makeHeader (int frame, std::uint32_t epoch = 1, std::uint32_t flags = 0)
{
    FrameHeader header;
    header.streamFrame = frame;
    header.timelineSample = (std::int64_t) frame * (std::int64_t) kFrameSamples;
    header.lap = (std::uint32_t) (frame % 3);
    header.epoch = epoch;
    header.flags = flags;
    return header;
}

bool pushFrame (KomitesEngineClient& client, std::vector<float>& audio, int frame,
                std::uint32_t epoch = 1, std::uint32_t flags = 0)
{
    fillFrame (audio, frame);
    return client.pushInput (0, audio.data(), makeHeader (frame, epoch, flags));
}

juce::var makeSetMessage (int voice, int at, const char* role)
{
    juce::DynamicObject::Ptr message = new juce::DynamicObject();
    message->setProperty ("op", "set");
    message->setProperty ("voice", voice);
    message->setProperty ("at", at);
    message->setProperty ("role", role);
    return juce::var (message.get());
}

bool startFake (KomitesEngineClient& client, FakeKomitesEngine& fake,
                FakeKomitesEngine::Options options, const CheckFn& check, const char* label)
{
    juce::String error;
    const bool started = fake.start (client.getMappingName(), client.getEventName(),
                                     client.getPipeName(), options, error);
    check (juce::String ("live-protocol ") + label + ": the fake engine starts", started);

    if (! started)
        return false;

    const bool ready = waitFor ([&client]() { return client.getStatus().state == kStateReady; }, 3000);
    check (juce::String ("live-protocol ") + label + ": ready within 3 s", ready);
    return ready;
}

void testNames (const CheckFn& check)
{
    KomitesEngineClient first;
    KomitesEngineClient second;

    juce::String error;
    const bool opened = first.openChannelsOnly (error) && second.openChannelsOnly (error);
    check ("live-protocol names: two clients open their channels", opened);

    if (! opened)
        return;

    check ("live-protocol names: mapping, event and pipe differ between clients",
           first.getMappingName() != second.getMappingName()
               && first.getEventName() != second.getEventName()
               && first.getPipeName() != second.getPipeName());

    check ("live-protocol names: the mapping, -in event and pipe prefixes",
           first.getMappingName().startsWith ("Local\\KantusKomites-")
               && first.getEventName() == first.getMappingName() + "-in"
               && first.getPipeName().startsWith ("\\\\.\\pipe\\kantus-komites-"));
}

void testRingOrder (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol ring order: the client opens its channels", false);
        return;
    }

    std::vector<float> audio ((std::size_t) kSamples);
    std::vector<float> output ((std::size_t) kSamples);

    bool pushed = true;

    for (int frame = 0; frame < 5; ++frame)
        pushed = pushFrame (client, audio, frame) && pushed;

    check ("live-protocol ring order: five input frames are pushed", pushed);

    auto* block = client.getSharedBlockForTesting();

    if (block == nullptr)
    {
        check ("live-protocol ring order: the shared block is mapped", false);
        return;
    }

    auto& voice = block->voices[0];
    auto read = voice.in.read.load (std::memory_order_acquire);
    const auto write = voice.in.write.load (std::memory_order_acquire);
    auto outWrite = voice.out.write.load (std::memory_order_acquire);

    for (; read < write; ++read)
    {
        const auto inSlot = (std::size_t) (read % kRingFrames);
        const auto outSlot = (std::size_t) (outWrite % kRingFrames);
        std::memcpy (voice.outAudio[outSlot], voice.inAudio[inSlot],
                     sizeof (float) * kFrameSamples * kChannels);
        voice.outHeaders[outSlot] = voice.inHeaders[inSlot];
        ++outWrite;
        voice.in.read.store (read + 1, std::memory_order_release);
    }

    voice.out.write.store (outWrite, std::memory_order_release);

    check ("live-protocol ring order: five outputs are waiting", client.availableOutput (0) == 5);

    bool orderOk = true;
    bool headerOk = true;
    bool audioOk = true;

    for (int frame = 0; frame < 5; ++frame)
    {
        FrameHeader header;
        const bool got = client.popOutput (0, output.data(), header);

        orderOk = orderOk && got && header.streamFrame == frame;
        headerOk = headerOk && got
                       && header.timelineSample == (std::int64_t) frame * (std::int64_t) kFrameSamples
                       && header.lap == (std::uint32_t) (frame % 3)
                       && header.epoch == 1;
        audioOk = audioOk && got && frameAudioMatches (output, frame);
    }

    FrameHeader empty;
    check ("live-protocol ring order: outputs arrive in order", orderOk);
    check ("live-protocol ring order: headers survive the rings", headerOk);
    check ("live-protocol ring order: audio survives the rings", audioOk);
    check ("live-protocol ring order: the ring is empty after the last frame",
           ! client.popOutput (0, output.data(), empty));
}

void testRingFull (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol ring full: the client opens its channels", false);
        return;
    }

    std::vector<float> audio ((std::size_t) kSamples);
    bool pushed = true;

    for (int frame = 0; frame < (int) kRingFrames; ++frame)
        pushed = pushFrame (client, audio, frame) && pushed;

    const bool extraPush = pushFrame (client, audio, (int) kRingFrames);

    auto* block = client.getSharedBlockForTesting();
    const auto dropped = block != nullptr
                           ? block->voices[0].stats.inDropped.load (std::memory_order_acquire)
                           : 0u;

    check ("live-protocol ring full: 32 pushes succeed and the 33rd fails", pushed && ! extraPush);
    check ("live-protocol ring full: the 33rd frame is counted as dropped", dropped == 1);
}

void testNoAllocation (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol no allocation: the client opens its channels", false);
        return;
    }

    auto* block = client.getSharedBlockForTesting();

    if (block == nullptr)
    {
        check ("live-protocol no allocation: the shared block is mapped", false);
        return;
    }

    std::vector<float> audio ((std::size_t) kSamples);
    std::vector<float> output ((std::size_t) kSamples);
    fillFrame (audio, 3);

    auto& voice = block->voices[0];
    std::uint64_t allocations = 0;

    {
        ScopedAllocationCounter counter;

        for (int round = 0; round < 1000; ++round)
        {
            const FrameHeader header = makeHeader (round);
            client.pushInput (0, audio.data(), header);
            client.signalInput();

            auto read = voice.in.read.load (std::memory_order_acquire);
            const auto write = voice.in.write.load (std::memory_order_acquire);
            auto outWrite = voice.out.write.load (std::memory_order_acquire);

            for (; read < write; ++read)
            {
                const auto inSlot = (std::size_t) (read % kRingFrames);
                const auto outSlot = (std::size_t) (outWrite % kRingFrames);
                std::memcpy (voice.outAudio[outSlot], voice.inAudio[inSlot],
                             sizeof (float) * kFrameSamples * kChannels);
                voice.outHeaders[outSlot] = voice.inHeaders[inSlot];
                ++outWrite;
                voice.in.read.store (read + 1, std::memory_order_release);
            }

            voice.out.write.store (outWrite, std::memory_order_release);

            FrameHeader popped;
            client.popOutput (0, output.data(), popped);
        }

        allocations = counter.getCount();
    }

    check ("live-protocol no allocation: 1000 rounds of push, signal and pop allocate nothing",
           allocations == 0);
}

void testEndToEnd (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol end to end: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;

    if (! startFake (client, fake, options, check, "end to end"))
        return;

    check ("live-protocol end to end: the loading progress was seen",
           waitFor ([&client]() { return client.getStatus().progress > 0.4f; }, 1000));

    std::vector<float> audio ((std::size_t) kSamples);
    std::vector<float> output ((std::size_t) kSamples);

    int pushed = 0;
    int popped = 0;
    bool orderOk = true;
    bool headerOk = true;
    bool audioOk = true;
    const auto deadline = juce::Time::getMillisecondCounter() + 5000u;

    while (popped < 200 && juce::Time::getMillisecondCounter() < deadline)
    {
        while (pushed < 200 && pushed - popped < 24)
        {
            if (! pushFrame (client, audio, pushed))
                break;

            client.signalInput();
            ++pushed;
        }

        FrameHeader header;

        while (client.popOutput (0, output.data(), header))
        {
            orderOk = orderOk && header.streamFrame == popped;
            headerOk = headerOk && header.timelineSample == (std::int64_t) popped * (std::int64_t) kFrameSamples
                           && header.lap == (std::uint32_t) (popped % 3)
                           && header.epoch == 1;
            audioOk = audioOk && frameAudioMatches (output, popped);
            ++popped;
        }

        if (popped < 200)
            juce::Thread::sleep (1);
    }

    check ("live-protocol end to end: all 200 outputs arrive within 5 s", popped == 200);
    check ("live-protocol end to end: outputs come back in order", orderOk);
    check ("live-protocol end to end: streamFrame, timelineSample, lap and epoch are echoed", headerOk);
    check ("live-protocol end to end: output audio equals the input audio", audioOk);
}

void testReset (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol reset: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;

    if (! startFake (client, fake, options, check, "reset"))
        return;

    std::vector<float> audio ((std::size_t) kSamples);
    std::vector<float> output ((std::size_t) kSamples);

    bool pushed = true;
    pushed = pushFrame (client, audio, 0, 1, 0) && pushed;
    pushed = pushFrame (client, audio, 1, 1, 0) && pushed;
    pushed = pushFrame (client, audio, 2, 1, 0) && pushed;
    pushed = pushFrame (client, audio, 3, 2, kFlagReset) && pushed;
    client.signalInput();

    check ("live-protocol reset: the epoch-2 reset frame is pushed", pushed);
    check ("live-protocol reset: the fake sees one reset",
           waitFor ([&fake]() { return fake.resetsSeen (0) == 1; }, 2000));

    std::vector<FrameHeader> headers;
    const auto deadline = juce::Time::getMillisecondCounter() + 2000u;

    while (headers.size() < 4 && juce::Time::getMillisecondCounter() < deadline)
    {
        FrameHeader header;

        if (client.popOutput (0, output.data(), header))
            headers.push_back (header);
        else
            juce::Thread::sleep (2);
    }

    check ("live-protocol reset: all four frames come back", headers.size() == 4);

    bool firstEpochTwoHasReset = false;
    bool foundEpochTwo = false;

    for (const auto& header : headers)
    {
        if (header.epoch == 2 && ! foundEpochTwo)
        {
            foundEpochTwo = true;
            firstEpochTwoHasReset = (header.flags & kFlagReset) != 0;
        }
    }

    check ("live-protocol reset: the first epoch-2 output carries kFlagReset",
           foundEpochTwo && firstEpochTwoHasReset);
}

void testControlTiming (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol control timing: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;

    if (! startFake (client, fake, options, check, "control timing"))
        return;

    std::vector<float> audio ((std::size_t) kSamples);
    std::vector<float> output ((std::size_t) kSamples);

    check ("live-protocol control timing: the first set is sent",
           client.sendControl (makeSetMessage (0, 10, "drums")));
    check ("live-protocol control timing: the fake receives the first set",
           waitFor ([&fake]() { return fake.controlsReceivedForTesting (0) == 1; }, 2000));

    bool pushed = true;

    for (int frame = 0; frame <= 20; ++frame)
        pushed = pushFrame (client, audio, frame) && pushed;

    client.signalInput();
    check ("live-protocol control timing: frames 0..20 are pushed", pushed);

    int popped = 0;
    const auto firstDeadline = juce::Time::getMillisecondCounter() + 2000u;

    while (popped < 21 && juce::Time::getMillisecondCounter() < firstDeadline)
    {
        FrameHeader header;

        if (client.popOutput (0, output.data(), header))
            ++popped;
        else
            juce::Thread::sleep (2);
    }

    check ("live-protocol control timing: frames 0..20 come back", popped == 21);

    {
        const auto applied = fake.controlsApplied (0);
        auto* object = applied.size() == 1 ? applied[0].getDynamicObject() : nullptr;
        const bool atTen = object != nullptr
                            && (int) object->getProperty ("appliedBeforeFrame") == 10
                            && object->getProperty ("role").toString() == "drums";
        check ("live-protocol control timing: the set at 10 applies before frame 10", atTen);
    }

    check ("live-protocol control timing: the -1 set is sent",
           client.sendControl (makeSetMessage (0, -1, "bass")));
    check ("live-protocol control timing: the fake receives the -1 set",
           waitFor ([&fake]() { return fake.controlsReceivedForTesting (0) == 2; }, 2000));

    pushed = true;

    for (int frame = 21; frame <= 25; ++frame)
        pushed = pushFrame (client, audio, frame) && pushed;

    client.signalInput();
    check ("live-protocol control timing: frames 21..25 are pushed", pushed);

    int laterPopped = 0;
    const auto secondDeadline = juce::Time::getMillisecondCounter() + 2000u;

    while (laterPopped < 5 && juce::Time::getMillisecondCounter() < secondDeadline)
    {
        FrameHeader header;

        if (client.popOutput (0, output.data(), header))
            ++laterPopped;
        else
            juce::Thread::sleep (2);
    }

    check ("live-protocol control timing: frames 21..25 come back", laterPopped == 5);

    {
        const auto applied = fake.controlsApplied (0);
        auto* object = applied.size() == 2 ? applied[1].getDynamicObject() : nullptr;
        const bool atTwentyOne = object != nullptr
                                  && (int) object->getProperty ("appliedBeforeFrame") == 21
                                  && object->getProperty ("role").toString() == "bass";
        check ("live-protocol control timing: the -1 set applies before frame 21", atTwentyOne);
    }
}

void testEmbed (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol embed: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;

    if (! startFake (client, fake, options, check, "embed"))
        return;

    check ("live-protocol embed: the request is sent", client.requestEmbedText ("e1", "slap bass"));
    check ("live-protocol embed: the answer arrives within 2 s",
           waitFor ([&client]() { return client.lastMessageForTesting ("embedded").isObject(); }, 2000));

    const auto answer = client.lastMessageForTesting ("embedded");
    auto* object = answer.getDynamicObject();

    bool idOk = false;
    bool tokensOk = false;

    if (object != nullptr)
    {
        idOk = object->getProperty ("id").toString() == "e1";

        const auto tokensVar = object->getProperty ("tokens");

        if (auto* tokens = tokensVar.getArray())
        {
            tokensOk = tokens->size() == 12;

            for (const auto& token : *tokens)
            {
                const int value = (int) token;

                if (value < 0 || value > 1023)
                    tokensOk = false;
            }
        }
    }

    check ("live-protocol embed: the answer carries id e1", idOk);
    check ("live-protocol embed: 12 tokens, each in 0..1023", tokensOk);
}

void testHeartbeat (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol heartbeat: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;

    if (! startFake (client, fake, options, check, "heartbeat"))
        return;

    auto* block = client.getSharedBlockForTesting();

    if (block == nullptr)
    {
        check ("live-protocol heartbeat: the shared block is mapped", false);
        return;
    }

    const auto first = block->header.heartbeat.load (std::memory_order_acquire);
    juce::Thread::sleep (300);
    const auto second = block->header.heartbeat.load (std::memory_order_acquire);

    check ("live-protocol heartbeat: the header heartbeat advances while the fake runs",
           second != first);
}

void testQuit (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol quit: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;

    if (! startFake (client, fake, options, check, "quit"))
        return;

    client.stop();

    check ("live-protocol quit: the fake saw the quit line",
           waitFor ([&fake]() { return fake.sawQuit(); }, 2000));
    check ("live-protocol quit: the fake did not crash", ! fake.crashedForTesting());
}

void testCrash (const CheckFn& check)
{
    KomitesEngineClient client (1);

    juce::String error;

    if (! client.openChannelsOnly (error))
    {
        check ("live-protocol crash: the client opens its channels", false);
        return;
    }

    FakeKomitesEngine fake;
    FakeKomitesEngine::Options options;
    options.crashAfterFrames = 20;

    if (! startFake (client, fake, options, check, "crash"))
        return;

    auto* block = client.getSharedBlockForTesting();

    if (block == nullptr)
    {
        check ("live-protocol crash: the shared block is mapped", false);
        return;
    }

    std::vector<float> audio ((std::size_t) kSamples);

    for (int frame = 0; frame < 40; ++frame)
    {
        pushFrame (client, audio, frame);
        client.signalInput();
    }

    check ("live-protocol crash: the pipe disconnects within 2 s",
           waitFor ([&client]() { return ! client.isPipeConnected(); }, 2000));

    const auto beatBefore = block->header.heartbeat.load (std::memory_order_acquire);
    juce::Thread::sleep (300);
    const auto beatAfter = block->header.heartbeat.load (std::memory_order_acquire);

    check ("live-protocol crash: the heartbeat stops advancing", beatBefore == beatAfter);

    bool ringFull = false;

    for (int frame = 0; frame < 200; ++frame)
    {
        fillFrame (audio, 1000 + frame);

        if (! client.pushInput (0, audio.data(), makeHeader (1000 + frame)))
        {
            ringFull = true;
            break;
        }
    }

    check ("live-protocol crash: pushes fail once the ring is full", ringFull);

    const auto ticks = juce::Time::getHighResolutionTicks();
    bool allFailed = true;

    for (int i = 0; i < 100; ++i)
        allFailed = ! client.pushInput (0, audio.data(), makeHeader (2000 + i)) && allFailed;

    const auto elapsedMs = juce::Time::highResolutionTicksToSeconds (
                               juce::Time::getHighResolutionTicks() - ticks) * 1000.0;

    check ("live-protocol crash: 100 pushes on a full ring fail and never block",
           allFailed && elapsedMs < 5.0);
}

void testLauncher (const CheckFn& check)
{
    auto launcher = KomitesEngineClient::createWin32Launcher();
    check ("live-protocol launcher: createWin32Launcher returns a launcher", launcher != nullptr);

    if (launcher == nullptr)
        return;

    juce::String error;
    const juce::String commandLine = "cmd.exe /c ping -n 30 127.0.0.1 > nul";
    const bool launched = launcher->launch (commandLine, error);

    check ("live-protocol launcher: it launches the test child", launched);

    if (launched)
    {
        check ("live-protocol launcher: the child is running", launcher->isRunning());

        HANDLE child = OpenProcess (SYNCHRONIZE, FALSE, (DWORD) launcher->processIdForTesting());
        check ("live-protocol launcher: the child process handle opens", child != nullptr);

        launcher.reset();

        if (child != nullptr)
        {
            check ("live-protocol launcher: destroying the launcher kills the child",
                   WaitForSingleObject (child, 2000) == WAIT_OBJECT_0);
            CloseHandle (child);
        }
    }

    auto terminator = KomitesEngineClient::createWin32Launcher();

    if (terminator != nullptr)
    {
        const bool started = terminator->launch (commandLine, error);
        check ("live-protocol launcher: a second launcher starts", started);

        if (started)
        {
            terminator->terminate();
            check ("live-protocol launcher: terminate stops it within 2 s",
                   waitFor ([&terminator]() { return ! terminator->isRunning(); }, 2000));
        }
    }
}

} // namespace

void runLiveProtocolSelfTests (const CheckFn& check)
{
    check ("live-protocol layout: the shared block is protocol v1's size",
           sizeof (SharedBlock) == 4096 + 4 * 987456 && kProtocolVersion == 1);

    testNames (check);
    testRingOrder (check);
    testRingFull (check);
    testNoAllocation (check);
    testEndToEnd (check);
    testReset (check);
    testControlTiming (check);
    testEmbed (check);
    testHeartbeat (check);
    testQuit (check);
    testCrash (check);
    testLauncher (check);
}

} // namespace kantus::tests
