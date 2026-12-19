#include "tests/FakeKomitesEngine.h"

#include <cmath>
#include <cstring>
#include <deque>
#include <optional>
#include <thread>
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

using namespace kantus::komites;

#if JUCE_MSVC
 #pragma warning(push)
 #pragma warning(disable : 4324)
#endif

struct FakeKomitesEngine::Impl
{
    struct PendingAnswer
    {
        std::int64_t releaseAt = 0;
        FrameHeader header;
        std::vector<float> audio;
    };

    HANDLE mapping = nullptr;
    SharedBlock* block = nullptr;
    HANDLE event = nullptr;
    HANDLE pipe = INVALID_HANDLE_VALUE;

    std::thread reader;
    std::thread frameThread;

    std::atomic<bool> stopping { false };
    std::atomic<bool> quit { false };
    std::atomic<bool> crashed { false };

    Options options;
    int voices = 1;

    std::atomic<int> frames[kMaxVoices] {};
    std::atomic<int> resets[kMaxVoices] {};
    std::atomic<int> totalFrames { 0 };
    std::atomic<bool> resetPending[kMaxVoices] {};

    mutable juce::CriticalSection lock;
    mutable juce::CriticalSection handleLock;
    std::vector<juce::var> pendingSets[kMaxVoices];
    juce::Array<juce::var> applied[kMaxVoices];
    juce::Array<juce::var> imitations;
    juce::StringArray cancelledImitations;
    int controlsReceived[kMaxVoices] {};
    int droppedTimedSets[kMaxVoices] {};
    bool tacetCurrent[kMaxVoices] {};
    std::optional<bool> tacetNext[kMaxVoices];

    std::deque<PendingAnswer> extraPending[kMaxVoices];
    std::optional<PendingAnswer> latePending[kMaxVoices];
    std::int64_t inputIndex[kMaxVoices] {};

    void closeAllHandles()
    {
        const juce::ScopedLock sl (handleLock);

        if (pipe != INVALID_HANDLE_VALUE)
        {
            CancelIoEx (pipe, nullptr);
            CloseHandle (pipe);
            pipe = INVALID_HANDLE_VALUE;
        }

        if (event != nullptr)   { CloseHandle (event);     event = nullptr; }
        if (block != nullptr)   { UnmapViewOfFile (block); block = nullptr; }
        if (mapping != nullptr) { CloseHandle (mapping);   mapping = nullptr; }
    }

    void sendLine (const juce::var& message)
    {
        if (pipe == INVALID_HANDLE_VALUE)
            return;

        const auto line = juce::JSON::toString (message, true) + "\n";
        const auto* data = line.toRawUTF8();
        const auto length = (DWORD) std::strlen (data);

        HANDLE writeEvent = CreateEventW (nullptr, FALSE, FALSE, nullptr);

        if (writeEvent == nullptr)
            return;

        OVERLAPPED overlapped {};
        overlapped.hEvent = writeEvent;

        DWORD bytesWritten = 0;
        BOOL ok = WriteFile (pipe, data, length, &bytesWritten, &overlapped);

        if (! ok && GetLastError() == ERROR_IO_PENDING)
        {
            if (WaitForSingleObject (writeEvent, 1000) == WAIT_OBJECT_0)
            {
                GetOverlappedResult (pipe, &overlapped, &bytesWritten, FALSE);
            }
            else
            {
                CancelIoEx (pipe, &overlapped);
                WaitForSingleObject (writeEvent, 1000);
            }
        }

        CloseHandle (writeEvent);
    }

    void sendStatus (const juce::String& state, float progress, const juce::String& message, float frameMs, int vramMb)
    {
        juce::DynamicObject::Ptr status = new juce::DynamicObject();
        status->setProperty ("op", "status");
        status->setProperty ("state", state);

        if (progress >= 0.0f)
            status->setProperty ("progress", (double) progress);
        if (message.isNotEmpty())
            status->setProperty ("message", message);
        if (frameMs >= 0.0f)
            status->setProperty ("frameMs", (double) frameMs);
        if (vramMb >= 0)
            status->setProperty ("vramMb", vramMb);

        sendLine (juce::var (status.get()));
    }

    void bumpHeartbeat()
    {
        if (block != nullptr)
            block->header.heartbeat.fetch_add (1, std::memory_order_relaxed);
    }

    void applyControls (int voice, juce::int64 frame, std::uint32_t frameEpoch)
    {
        const juce::ScopedLock sl (lock);
        auto& queue = pendingSets[voice];

        for (int i = 0; i < (int) queue.size();)
        {
            auto& message = queue[(std::size_t) i];
            auto* object = message.getDynamicObject();
            const auto at = object != nullptr && object->hasProperty ("at")
                              ? (juce::int64) (int) object->getProperty ("at")
                              : (juce::int64) -1;

            if (at >= 0 && object != nullptr && object->hasProperty ("epoch"))
            {
                const auto setEpoch = (std::uint32_t) (int) object->getProperty ("epoch");

                if (frameEpoch > setEpoch)
                {
                    ++droppedTimedSets[voice];
                    queue.erase (queue.begin() + i);
                    continue;
                }

                if (frameEpoch < setEpoch)
                {
                    ++i;
                    continue;
                }
            }

            if (at == -1 || at <= frame)
            {
                if (object != nullptr)
                {
                    object->setProperty ("appliedBeforeFrame", (int) frame);

                    if (object->hasProperty ("tacet"))
                        tacetNext[voice] = (bool) object->getProperty ("tacet");
                }

                applied[voice].add (message);
                queue.erase (queue.begin() + i);
            }
            else
            {
                ++i;
            }
        }
    }

    void handleLine (const juce::String& line)
    {
        const auto parsed = juce::JSON::parse (line);
        auto* object = parsed.getDynamicObject();

        if (object == nullptr)
            return;

        const auto op = object->getProperty ("op").toString();

        if (op == "hello")
        {
            juce::DynamicObject::Ptr hello = new juce::DynamicObject();
            hello->setProperty ("op", "hello");
            hello->setProperty ("protocol", 1);
            hello->setProperty ("engine", "fake");
            sendLine (juce::var (hello.get()));

            if (block == nullptr)
                return;

            block->header.engineState.store (kStateLoading, std::memory_order_release);
            sendStatus ("loading", 0.5f, "fake load", -1.0f, -1);

            if (options.sendReady)
            {
                block->header.engineState.store (kStateReady, std::memory_order_release);
                sendStatus ("ready", -1.0f, {}, options.frameDelayMs, 0);
            }
        }
        else if (op == "set")
        {
            const int voice = object->hasProperty ("voice") ? (int) object->getProperty ("voice") : 0;

            if (voice >= 0 && voice < voices)
            {
                const juce::ScopedLock sl (lock);
                pendingSets[voice].push_back (parsed);
                ++controlsReceived[voice];
            }
        }
        else if (op == "embed")
        {
            juce::String source;

            if (object->hasProperty ("text"))
                source = object->getProperty ("text").toString();
            else if (object->hasProperty ("wav"))
                source = object->getProperty ("wav").toString();

            const auto hash = (std::uint32_t) source.hashCode() & 0x7fffffffu;

            juce::Array<juce::var> tokens;

            for (int i = 0; i < 12; ++i)
                tokens.add ((int) ((hash + (std::uint32_t) i * 97u) % 1024u));

            juce::DynamicObject::Ptr answer = new juce::DynamicObject();
            answer->setProperty ("op", "embedded");
            answer->setProperty ("id", object->getProperty ("id"));
            answer->setProperty ("tokens", juce::var (tokens));
            sendLine (juce::var (answer.get()));
        }
        else if (op == "imitate")
        {
            // The recording back at half level, after one progress report.
            const auto reply = [this, object] (const char* kind)
            {
                juce::DynamicObject::Ptr answer = new juce::DynamicObject();
                answer->setProperty ("op", kind);
                answer->setProperty ("id", object->getProperty ("id"));
                return answer;
            };

            {
                const juce::ScopedLock sl (lock);
                imitations.add (parsed);
            }

            auto working = reply ("imitating");
            working->setProperty ("progress", 0.5);
            sendLine (juce::var (working.get()));

            if (options.imitationsHang)
                return;

            juce::WavAudioFormat wav;
            const juce::File source (object->getProperty ("in").toString());
            const juce::File target (object->getProperty ("out").toString());
            std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (source.createInputStream().release(), true));

            if (reader == nullptr)
            {
                auto failed = reply ("error");
                failed->setProperty ("message", "imitate: no recording");
                failed->setProperty ("fatal", false);
                sendLine (juce::var (failed.get()));
                return;
            }

            juce::AudioBuffer<float> audio (2, (int) reader->lengthInSamples);
            reader->read (&audio, 0, audio.getNumSamples(), 0, true, true);
            audio.applyGain (0.5f);
            target.deleteFile();
            std::unique_ptr<juce::OutputStream> stream (target.createOutputStream());

            if (auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                               .withSampleRate (reader->sampleRate)
                                                               .withNumChannels (2)
                                                               .withBitsPerSample (24)))
                writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());

            auto finished = reply ("imitated");
            finished->setProperty ("out", target.getFullPathName());
            sendLine (juce::var (finished.get()));
        }
        else if (op == "cancelImitate")
        {
            const juce::ScopedLock sl (lock);
            cancelledImitations.add (object->getProperty ("id").toString());
        }
        else if (op == "quit")
        {
            quit.store (true, std::memory_order_release);
            sendStatus ("stopped", -1.0f, {}, -1.0f, -1);

            if (block != nullptr)
                block->header.engineState.store (kStateStopped, std::memory_order_release);

            stopping.store (true, std::memory_order_release);
        }
    }

    void readerThreadMain()
    {
        HANDLE readEvent = CreateEventW (nullptr, FALSE, FALSE, nullptr);

        if (readEvent == nullptr)
            return;

        std::vector<char> buffer (65536);
        juce::String pending;

        while (! stopping.load (std::memory_order_acquire))
        {
            OVERLAPPED overlapped {};
            overlapped.hEvent = readEvent;

            DWORD bytesRead = 0;
            const BOOL ok = ReadFile (pipe, buffer.data(), (DWORD) buffer.size(), &bytesRead, &overlapped);

            if (! ok)
            {
                if (GetLastError() != ERROR_IO_PENDING)
                    break;

                bool readFinished = false;

                for (;;)
                {
                    const DWORD wait = WaitForSingleObject (readEvent, 100);

                    if (wait == WAIT_OBJECT_0)
                    {
                        readFinished = GetOverlappedResult (pipe, &overlapped, &bytesRead, FALSE) != FALSE;
                        break;
                    }

                    if (stopping.load (std::memory_order_acquire))
                    {
                        CancelIoEx (pipe, &overlapped);
                        WaitForSingleObject (readEvent, 1000);
                        break;
                    }
                }

                if (! readFinished)
                    break;
            }

            if (bytesRead == 0)
                break;

            pending += juce::String::fromUTF8 (buffer.data(), (int) bytesRead);

            for (;;)
            {
                const int newline = pending.indexOfChar ('\n');

                if (newline < 0)
                    break;

                const auto line = pending.substring (0, newline).trim();
                pending = pending.substring (newline + 1);

                if (line.isNotEmpty())
                    handleLine (line);
            }
        }

        CloseHandle (readEvent);
    }

    void writeAnswer (int voice, FrameHeader header, const float* audio)
    {
        auto& voiceBlock = block->voices[voice];

        const auto outWrite = voiceBlock.out.write.load (std::memory_order_acquire);
        const auto outRead = voiceBlock.out.read.load (std::memory_order_acquire);

        if (outWrite - outRead >= kRingFrames)
        {
            voiceBlock.stats.outOverrun.fetch_add (1, std::memory_order_relaxed);
            return;
        }

        const auto outSlot = (std::size_t) (outWrite % kRingFrames);
        std::memcpy (voiceBlock.outAudio[outSlot], audio,
                     sizeof (float) * kFrameSamples * kChannels);

        header.engineMs = options.frameDelayMs;

        if (resetPending[voice].exchange (false, std::memory_order_acq_rel))
            header.flags |= kFlagReset;

        voiceBlock.outHeaders[outSlot] = header;
        voiceBlock.out.write.store (outWrite + 1, std::memory_order_release);
    }

    void flushDelayedAnswers (int voice, std::int64_t index)
    {
        auto& extra = extraPending[voice];

        while (! extra.empty() && extra.front().releaseAt <= index)
        {
            writeAnswer (voice, extra.front().header, extra.front().audio.data());
            extra.pop_front();
        }
    }

    void flushLateAnswer (int voice, std::int64_t index)
    {
        auto& late = latePending[voice];

        if (late.has_value() && late->releaseAt <= index)
        {
            writeAnswer (voice, late->header, late->audio.data());
            late.reset();
        }
    }

    void frameThreadMain()
    {
        std::vector<float> audio ((std::size_t) kFrameSamples * kChannels);
        std::vector<float> answerAudio ((std::size_t) kFrameSamples * kChannels);

        while (! stopping.load (std::memory_order_acquire))
        {
            WaitForSingleObject (event, 5);
            bumpHeartbeat();

            for (int voice = 0; voice < voices && ! stopping.load (std::memory_order_acquire); ++voice)
            {
                auto& voiceBlock = block->voices[voice];

                auto read = voiceBlock.in.read.load (std::memory_order_acquire);
                const auto write = voiceBlock.in.write.load (std::memory_order_acquire);

                while (read < write && ! stopping.load (std::memory_order_acquire))
                {
                    const auto slot = (std::size_t) (read % kRingFrames);
                    const FrameHeader inputHeader = voiceBlock.inHeaders[slot];
                    std::memcpy (audio.data(), voiceBlock.inAudio[slot],
                                 sizeof (float) * kFrameSamples * kChannels);
                    voiceBlock.in.read.store (read + 1, std::memory_order_release);
                    ++read;

                    const auto frame = inputHeader.streamFrame;
                    const bool silenced = tacetCurrent[voice];

                    if ((inputHeader.flags & kFlagReset) != 0)
                    {
                        resets[voice].fetch_add (1, std::memory_order_relaxed);
                        resetPending[voice].store (true, std::memory_order_release);
                    }

                    applyControls (voice, frame, inputHeader.epoch);

                    if (tacetNext[voice].has_value())
                    {
                        tacetCurrent[voice] = *tacetNext[voice];
                        tacetNext[voice].reset();
                    }

                    if (options.frameDelayMs > 0.0f)
                        juce::Thread::sleep ((int) std::lround (options.frameDelayMs));

                    ++inputIndex[voice];

                    for (std::size_t i = 0; i < (std::size_t) kFrameSamples * kChannels; ++i)
                        answerAudio[i] = silenced ? 0.0f
                                          : (options.answer == Answer::marker
                                                 ? options.markerValue
                                                 : audio[i]);

                    FrameHeader outputHeader = inputHeader;

                    flushDelayedAnswers (voice, inputIndex[voice]);

                    const bool skip = options.skipAnswerOfFrame >= 0
                                      && frame == options.skipAnswerOfFrame;
                    const bool late = options.lateAnswerOfFrame >= 0
                                      && frame == options.lateAnswerOfFrame;

                    if (! skip)
                    {
                        if (late)
                        {
                            PendingAnswer pending;
                            pending.releaseAt = inputIndex[voice]
                                                + (std::int64_t) options.lateByFrames;
                            pending.header = outputHeader;
                            pending.audio = answerAudio;
                            latePending[voice] = std::move (pending);
                        }
                        else if (options.extraAnswerDelayFrames > 0)
                        {
                            PendingAnswer pending;
                            pending.releaseAt = inputIndex[voice]
                                                + (std::int64_t) options.extraAnswerDelayFrames;
                            pending.header = outputHeader;
                            pending.audio = answerAudio;
                            extraPending[voice].push_back (std::move (pending));
                        }
                        else
                        {
                            writeAnswer (voice, outputHeader, answerAudio.data());
                        }
                    }

                    flushLateAnswer (voice, inputIndex[voice]);

                    const int processed = totalFrames.fetch_add (1, std::memory_order_relaxed) + 1;
                    frames[voice].fetch_add (1, std::memory_order_relaxed);
                    bumpHeartbeat();

                    if (options.crashAfterFrames >= 0 && processed >= options.crashAfterFrames)
                    {
                        crashed.store (true, std::memory_order_release);
                        stopping.store (true, std::memory_order_release);
                        closeAllHandles();
                        return;
                    }
                }
            }
        }
    }
};

#if JUCE_MSVC
 #pragma warning(pop)
#endif

FakeKomitesEngine::FakeKomitesEngine() : impl (std::make_unique<Impl>()) {}

FakeKomitesEngine::~FakeKomitesEngine()
{
    stop();
}

bool FakeKomitesEngine::start (const juce::String& mappingName, const juce::String& eventName,
                               const juce::String& pipeName, const Options& options, juce::String& error)
{
    stop();

    impl->options = options;
    impl->quit.store (false);
    impl->crashed.store (false);
    impl->totalFrames.store (0);

    for (std::size_t i = 0; i < (std::size_t) kMaxVoices; ++i)
    {
        impl->frames[i].store (0);
        impl->resets[i].store (0);
        impl->resetPending[i].store (false);
    }

    {
        const juce::ScopedLock sl (impl->lock);

        for (std::size_t i = 0; i < (std::size_t) kMaxVoices; ++i)
        {
            impl->pendingSets[i].clear();
            impl->applied[i].clearQuick();
            impl->controlsReceived[i] = 0;
            impl->droppedTimedSets[i] = 0;
            impl->tacetCurrent[i] = false;
            impl->tacetNext[i].reset();
            impl->extraPending[i].clear();
            impl->latePending[i].reset();
            impl->inputIndex[i] = 0;
        }
    }

#if JUCE_WINDOWS
    impl->mapping = OpenFileMappingW (FILE_MAP_ALL_ACCESS, FALSE, mappingName.toWideCharPointer());

    if (impl->mapping == nullptr)
    {
        error = "OpenFileMappingW failed";
        impl->closeAllHandles();
        return false;
    }

    void* view = MapViewOfFile (impl->mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof (SharedBlock));

    if (view == nullptr)
    {
        error = "MapViewOfFile failed";
        impl->closeAllHandles();
        return false;
    }

    impl->block = static_cast<SharedBlock*> (view);

    if (impl->block->header.magic != kMagic || impl->block->header.version != kProtocolVersion)
    {
        error = "the shared block is not protocol v1";
        impl->closeAllHandles();
        return false;
    }

    impl->voices = juce::jlimit (1, (int) kMaxVoices, (int) impl->block->header.voices);

    impl->event = OpenEventW (SYNCHRONIZE | EVENT_MODIFY_STATE, FALSE, eventName.toWideCharPointer());

    if (impl->event == nullptr)
    {
        error = "OpenEventW failed";
        impl->closeAllHandles();
        return false;
    }

    const auto deadline = juce::Time::getMillisecondCounter() + 2000u;

    for (;;)
    {
        WaitNamedPipeW (pipeName.toWideCharPointer(), 50);

        impl->pipe = CreateFileW (pipeName.toWideCharPointer(),
                                  GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                  OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);

        if (impl->pipe != INVALID_HANDLE_VALUE)
            break;

        if (juce::Time::getMillisecondCounter() > deadline)
        {
            error = "CreateFileW on the control pipe failed";
            impl->closeAllHandles();
            return false;
        }

        juce::Thread::sleep (10);
    }

    impl->stopping.store (false, std::memory_order_release);
    impl->reader = std::thread ([this]() { impl->readerThreadMain(); });
    impl->frameThread = std::thread ([this]() { impl->frameThreadMain(); });
    return true;
#else
    juce::ignoreUnused (mappingName, eventName, pipeName);
    error = "the fake engine requires Windows";
    return false;
#endif
}

void FakeKomitesEngine::stop()
{
    impl->stopping.store (true, std::memory_order_release);

    {
        const juce::ScopedLock sl (impl->handleLock);

        if (impl->pipe != INVALID_HANDLE_VALUE)
            CancelIoEx (impl->pipe, nullptr);
    }

    if (impl->reader.joinable())
        impl->reader.join();

    if (impl->frameThread.joinable())
        impl->frameThread.join();

    impl->closeAllHandles();
}

int FakeKomitesEngine::framesProcessed (int voice) const
{
    if (voice < 0 || voice >= (int) kMaxVoices)
        return 0;

    return impl->frames[voice].load (std::memory_order_acquire);
}

int FakeKomitesEngine::resetsSeen (int voice) const
{
    if (voice < 0 || voice >= (int) kMaxVoices)
        return 0;

    return impl->resets[voice].load (std::memory_order_acquire);
}

juce::Array<juce::var> FakeKomitesEngine::controlsApplied (int voice) const
{
    const juce::ScopedLock sl (impl->lock);

    if (voice < 0 || voice >= (int) kMaxVoices)
        return {};

    return impl->applied[voice];
}

int FakeKomitesEngine::droppedTimedSets (int voice) const
{
    const juce::ScopedLock sl (impl->lock);

    if (voice < 0 || voice >= (int) kMaxVoices)
        return 0;

    return impl->droppedTimedSets[voice];
}

juce::Array<juce::var> FakeKomitesEngine::imitationsSeen() const
{
    const juce::ScopedLock sl (impl->lock);
    return impl->imitations;
}

juce::StringArray FakeKomitesEngine::cancelledImitationsSeen() const
{
    const juce::ScopedLock sl (impl->lock);
    return impl->cancelledImitations;
}

bool FakeKomitesEngine::sawQuit() const
{
    return impl->quit.load (std::memory_order_acquire);
}

bool FakeKomitesEngine::crashedForTesting() const
{
    return impl->crashed.load (std::memory_order_acquire);
}

int FakeKomitesEngine::controlsReceivedForTesting (int voice) const
{
    const juce::ScopedLock sl (impl->lock);

    if (voice < 0 || voice >= (int) kMaxVoices)
        return 0;

    return impl->controlsReceived[voice];
}

} // namespace kantus::tests
