#include "engine/KomitesEngineClient.h"

#include <cstring>
#include <map>
#include <memory>
#include <new>
#include <string>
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

namespace kantus::komites {

namespace {

std::atomic<int> gInstanceCounter { 0 };

EngineState engineStateFromName (const juce::String& name) noexcept
{
    if (name == "loading") return kStateLoading;
    if (name == "ready")   return kStateReady;
    if (name == "stopped") return kStateStopped;
    if (name == "failed")  return kStateFailed;
    return kStateStarting;
}

juce::String quotedPath (const juce::File& file)
{
    return "\"" + file.getFullPathName() + "\"";
}

int clampVoices (int voices) noexcept
{
    return juce::jlimit (1, (int) kMaxVoices, voices);
}

#if JUCE_WINDOWS

class Win32Launcher final : public KomitesEngineClient::Launcher
{
public:
    ~Win32Launcher() override { closeHandles(); }

    bool launch (const juce::String& commandLine, juce::String& error) override
    {
        closeHandles();

        job = CreateJobObjectW (nullptr, nullptr);
        if (job == nullptr)
        {
            error = "CreateJobObjectW failed";
            return false;
        }

        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits {};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;

        if (! SetInformationJobObject (job, JobObjectExtendedLimitInformation, &limits, sizeof (limits)))
        {
            error = "SetInformationJobObject failed";
            closeHandles();
            return false;
        }

        std::wstring commandLineWide (commandLine.toWideCharPointer());

        STARTUPINFOW startup {};
        startup.cb = sizeof (startup);
        PROCESS_INFORMATION processInfo {};

        if (! CreateProcessW (nullptr, commandLineWide.data(), nullptr, nullptr, FALSE,
                              CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr,
                              &startup, &processInfo))
        {
            error = "CreateProcessW failed";
            closeHandles();
            return false;
        }

        if (! AssignProcessToJobObject (job, processInfo.hProcess))
        {
            TerminateProcess (processInfo.hProcess, 1);
            CloseHandle (processInfo.hThread);
            CloseHandle (processInfo.hProcess);
            error = "AssignProcessToJobObject failed";
            closeHandles();
            return false;
        }

        SetPriorityClass (processInfo.hProcess, HIGH_PRIORITY_CLASS);
        ResumeThread (processInfo.hThread);

        process = processInfo.hProcess;
        processId = processInfo.dwProcessId;
        CloseHandle (processInfo.hThread);
        return true;
    }

    bool isRunning() const override
    {
        return process != nullptr && WaitForSingleObject (process, 0) == WAIT_TIMEOUT;
    }

    void terminate() override
    {
        if (job != nullptr)
            TerminateJobObject (job, 1);
        else if (process != nullptr)
            TerminateProcess (process, 1);
    }

    unsigned long processIdForTesting() const override { return processId; }

private:
    void closeHandles()
    {
        if (process != nullptr) { CloseHandle (process); process = nullptr; }
        if (job != nullptr)     { CloseHandle (job);     job = nullptr; }
    }

    HANDLE job = nullptr;
    HANDLE process = nullptr;
    DWORD processId = 0;
};

#endif

} // namespace

struct KomitesEngineClient::Impl
{
    KomitesEngineClient* owner = nullptr;
    int voices = 1;

    HANDLE mapping = nullptr;
    HANDLE event = nullptr;
    HANDLE pipe = INVALID_HANDLE_VALUE;
    SharedBlock* block = nullptr;

    juce::String mappingName;
    juce::String eventName;
    juce::String pipeName;

    std::atomic<bool> pipeConnected { false };
    std::atomic<bool> stopping { false };
    std::atomic<bool> stopped { false };
    std::unique_ptr<Launcher> launcher;
    std::thread pipeThread;

    std::shared_ptr<std::atomic<bool>> aliveFlag = std::make_shared<std::atomic<bool>> (true);

    mutable juce::CriticalSection statusLock;
    std::map<juce::String, juce::var> lastMessages;
    EngineState statusState = kStateStarting;
    float statusProgress = 0.0f;
    juce::String statusMessage;

    juce::CriticalSection writeLock;

    void closeHandles()
    {
        if (block != nullptr)            { UnmapViewOfFile (block); block = nullptr; }
        if (event != nullptr)            { CloseHandle (event);     event = nullptr; }
        if (pipe != INVALID_HANDLE_VALUE) { CloseHandle (pipe);     pipe = INVALID_HANDLE_VALUE; }
        if (mapping != nullptr)          { CloseHandle (mapping);   mapping = nullptr; }
    }

    void handleLine (const juce::String& line);
    void pipeThreadMain();
};

void KomitesEngineClient::Impl::handleLine (const juce::String& line)
{
    const auto parsed = juce::JSON::parse (line);
    auto* object = parsed.getDynamicObject();

    if (object == nullptr)
        return;

    const auto op = object->getProperty ("op").toString();

    {
        const juce::ScopedLock sl (statusLock);

        lastMessages[op] = parsed;

        if (op == "status")
        {
            if (object->hasProperty ("state"))
                statusState = engineStateFromName (object->getProperty ("state").toString());
            if (object->hasProperty ("progress"))
                statusProgress = static_cast<float> (static_cast<double> (object->getProperty ("progress")));
            if (object->hasProperty ("message"))
                statusMessage = object->getProperty ("message").toString();
        }
    }

    auto guard = std::weak_ptr<std::atomic<bool>> (aliveFlag);
    auto* self = owner;

    juce::MessageManager::callAsync ([self, guard, parsed]() mutable
    {
        auto flag = guard.lock();

        if (flag == nullptr || ! flag->load())
            return;

        if (self->onMessage)
            self->onMessage (parsed);
    });
}

void KomitesEngineClient::Impl::pipeThreadMain()
{
#if JUCE_WINDOWS
    HANDLE connectEvent = CreateEventW (nullptr, TRUE, FALSE, nullptr);
    bool connected = false;

    if (connectEvent != nullptr)
    {
        OVERLAPPED connectOverlapped {};
        connectOverlapped.hEvent = connectEvent;
        const BOOL started = ConnectNamedPipe (pipe, &connectOverlapped);

        if (started)
        {
            connected = true;
        }
        else
        {
            const DWORD connectError = GetLastError();

            if (connectError == ERROR_PIPE_CONNECTED)
            {
                connected = true;
            }
            else if (connectError == ERROR_IO_PENDING)
            {
                for (;;)
                {
                    const DWORD wait = WaitForSingleObject (connectEvent, 100);

                    if (wait == WAIT_OBJECT_0)
                    {
                        DWORD transferred = 0;
                        connected = GetOverlappedResult (pipe, &connectOverlapped, &transferred, FALSE) != FALSE;
                        break;
                    }

                    if (stopping.load (std::memory_order_acquire))
                    {
                        CancelIoEx (pipe, &connectOverlapped);
                        WaitForSingleObject (connectEvent, 1000);
                        break;
                    }
                }
            }
        }

        CloseHandle (connectEvent);
    }

    if (! connected || stopping.load (std::memory_order_acquire))
        return;

    pipeConnected.store (true, std::memory_order_release);

    {
        juce::DynamicObject::Ptr hello = new juce::DynamicObject();
        hello->setProperty ("op", "hello");
        hello->setProperty ("protocol", 1);
        owner->sendControl (juce::var (hello.get()));
    }

    HANDLE readEvent = CreateEventW (nullptr, FALSE, FALSE, nullptr);

    if (readEvent == nullptr)
    {
        pipeConnected.store (false, std::memory_order_release);
        return;
    }

    std::vector<char> buffer (65536);
    juce::String pending;

    while (! stopping.load (std::memory_order_acquire))
    {
        OVERLAPPED readOverlapped {};
        readOverlapped.hEvent = readEvent;

        DWORD bytesRead = 0;
        const BOOL ok = ReadFile (pipe, buffer.data(), (DWORD) buffer.size(), &bytesRead, &readOverlapped);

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
                    readFinished = GetOverlappedResult (pipe, &readOverlapped, &bytesRead, FALSE) != FALSE;
                    break;
                }

                if (stopping.load (std::memory_order_acquire))
                {
                    CancelIoEx (pipe, &readOverlapped);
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
    pipeConnected.store (false, std::memory_order_release);
#endif
}

KomitesEngineClient::KomitesEngineClient (int voices)
    : impl (std::make_unique<Impl>())
{
    impl->owner = this;
    impl->voices = clampVoices (voices);
}

KomitesEngineClient::~KomitesEngineClient()
{
    stop();
}

std::unique_ptr<KomitesEngineClient::Launcher> KomitesEngineClient::createWin32Launcher()
{
#if JUCE_WINDOWS
    return std::make_unique<Win32Launcher>();
#else
    return nullptr;
#endif
}

bool KomitesEngineClient::openChannelsOnly (juce::String& error)
{
    if (impl->mapping != nullptr || impl->pipe != INVALID_HANDLE_VALUE)
    {
        error = "Komites channels are already open";
        return false;
    }

#if JUCE_WINDOWS
    const int instance = gInstanceCounter.fetch_add (1) + 1;
    const auto processId = (juce::int64) GetCurrentProcessId();

    impl->mappingName = "Local\\KantusKomites-" + juce::String (processId) + "-" + juce::String (instance);
    impl->eventName = impl->mappingName + "-in";
    impl->pipeName = "\\\\.\\pipe\\kantus-komites-" + juce::String (processId) + "-" + juce::String (instance);

    impl->mapping = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                        0, (DWORD) sizeof (SharedBlock),
                                        impl->mappingName.toWideCharPointer());

    if (impl->mapping == nullptr)
    {
        error = "CreateFileMappingW failed";
        impl->closeHandles();
        return false;
    }

    void* view = MapViewOfFile (impl->mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof (SharedBlock));

    if (view == nullptr)
    {
        error = "MapViewOfFile failed";
        impl->closeHandles();
        return false;
    }

    impl->block = new (view) SharedBlock();
    impl->block->header.voices = (std::uint32_t) clampVoices (impl->voices);
    impl->voices = (int) impl->block->header.voices;

    impl->event = CreateEventW (nullptr, FALSE, FALSE, impl->eventName.toWideCharPointer());

    if (impl->event == nullptr)
    {
        error = "CreateEventW failed";
        impl->closeHandles();
        return false;
    }

    impl->pipe = CreateNamedPipeW (impl->pipeName.toWideCharPointer(),
                                   PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
                                   PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
                                   1, 65536, 65536, 0, nullptr);

    if (impl->pipe == INVALID_HANDLE_VALUE)
    {
        error = "CreateNamedPipeW failed";
        impl->closeHandles();
        return false;
    }

    impl->stopping.store (false, std::memory_order_release);
    impl->stopped.store (false, std::memory_order_release);
    impl->pipeConnected.store (false, std::memory_order_release);
    impl->aliveFlag->store (true);

    {
        const juce::ScopedLock sl (impl->statusLock);
        impl->lastMessages.clear();
        impl->statusState = kStateStarting;
        impl->statusProgress = 0.0f;
        impl->statusMessage.clear();
    }

    impl->pipeThread = std::thread ([this]() { impl->pipeThreadMain(); });
    return true;
#else
    error = "Komites requires Windows";
    return false;
#endif
}

bool KomitesEngineClient::start (const Paths& paths, juce::String& error, std::unique_ptr<Launcher> launcher)
{
    if (! openChannelsOnly (error))
        return false;

    juce::String commandLine =
        quotedPath (paths.pythonExe) + " -u " + quotedPath (paths.serverScript)
        + " --shm " + impl->mappingName
        + " --event " + impl->eventName
        + " --pipe " + impl->pipeName
        + " --voices " + juce::String (impl->voices)
        + " --port-dir " + quotedPath (paths.portDir)
        + " --model-dir " + quotedPath (paths.modelDir)
        + " --musiccoca-dir " + quotedPath (paths.musicCocaDir)
        + " --cache-dir " + quotedPath (paths.cacheDir)
        + " --rows " + juce::String (juce::jlimit (1, 2, paths.rows));

    if (paths.logFile.getFullPathName().isNotEmpty())
        commandLine += " --log " + quotedPath (paths.logFile);

    auto processLauncher = launcher != nullptr ? std::move (launcher) : createWin32Launcher();

    if (processLauncher == nullptr)
    {
        stop();
        error = "no process launcher is available";
        return false;
    }

    juce::String launchError;

    if (! processLauncher->launch (commandLine, launchError))
    {
        stop();
        error = launchError.isNotEmpty() ? launchError : "failed to launch the engine";
        return false;
    }

    impl->launcher = std::move (processLauncher);
    return true;
}

void KomitesEngineClient::stop()
{
    if (impl->stopped.exchange (true))
        return;

    impl->aliveFlag->store (false);

    if (impl->pipeConnected.load (std::memory_order_acquire) && impl->pipe != INVALID_HANDLE_VALUE)
    {
        juce::DynamicObject::Ptr quit = new juce::DynamicObject();
        quit->setProperty ("op", "quit");
        sendControl (juce::var (quit.get()));
    }

    if (impl->launcher != nullptr)
    {
        const auto deadline = juce::Time::getMillisecondCounter() + 2000u;

        while (impl->launcher->isRunning() && juce::Time::getMillisecondCounter() < deadline)
            juce::Thread::sleep (10);

        impl->launcher->terminate();
        impl->launcher.reset();
    }

    impl->stopping.store (true, std::memory_order_release);

    if (impl->pipe != INVALID_HANDLE_VALUE)
        CancelIoEx (impl->pipe, nullptr);

    if (impl->pipeThread.joinable())
        impl->pipeThread.join();

    impl->closeHandles();
    impl->pipeConnected.store (false, std::memory_order_release);
}

bool KomitesEngineClient::pushInput (int voice, const float* interleavedStereo, const FrameHeader& header) noexcept
{
    if (impl->block == nullptr || voice < 0 || voice >= impl->voices || interleavedStereo == nullptr)
        return false;

    auto& ring = impl->block->voices[voice];

    const auto write = ring.in.write.load (std::memory_order_acquire);
    const auto read = ring.in.read.load (std::memory_order_acquire);

    if (write - read >= kRingFrames)
    {
        ring.stats.inDropped.fetch_add (1, std::memory_order_relaxed);
        return false;
    }

    const auto slot = (std::size_t) (write % kRingFrames);
    std::memcpy (ring.inAudio[slot], interleavedStereo, sizeof (float) * kFrameSamples * kChannels);
    ring.inHeaders[slot] = header;
    ring.in.write.store (write + 1, std::memory_order_release);
    return true;
}

void KomitesEngineClient::signalInput() noexcept
{
    if (impl->event != nullptr)
        SetEvent (impl->event);
}

bool KomitesEngineClient::popOutput (int voice, float* interleavedStereoOut, FrameHeader& header) noexcept
{
    if (impl->block == nullptr || voice < 0 || voice >= impl->voices || interleavedStereoOut == nullptr)
        return false;

    auto& ring = impl->block->voices[voice];

    const auto write = ring.out.write.load (std::memory_order_acquire);
    const auto read = ring.out.read.load (std::memory_order_acquire);

    if (read >= write)
        return false;

    const auto slot = (std::size_t) (read % kRingFrames);
    std::memcpy (interleavedStereoOut, ring.outAudio[slot], sizeof (float) * kFrameSamples * kChannels);
    header = ring.outHeaders[slot];
    ring.out.read.store (read + 1, std::memory_order_release);
    return true;
}

int KomitesEngineClient::availableOutput (int voice) const noexcept
{
    if (impl->block == nullptr || voice < 0 || voice >= impl->voices)
        return 0;

    const auto& ring = impl->block->voices[voice];
    const auto write = ring.out.write.load (std::memory_order_acquire);
    const auto read = ring.out.read.load (std::memory_order_acquire);
    return (int) (write - read);
}

bool KomitesEngineClient::sendControl (const juce::var& message)
{
#if JUCE_WINDOWS
    if (! impl->pipeConnected.load (std::memory_order_acquire) || impl->pipe == INVALID_HANDLE_VALUE)
        return false;

    const auto line = juce::JSON::toString (message, true) + "\n";
    const auto* data = line.toRawUTF8();
    const auto length = (DWORD) std::strlen (data);

    const juce::ScopedLock sl (impl->writeLock);

    HANDLE writeEvent = CreateEventW (nullptr, TRUE, FALSE, nullptr);

    if (writeEvent == nullptr)
        return false;

    OVERLAPPED writeOverlapped {};
    writeOverlapped.hEvent = writeEvent;

    DWORD bytesWritten = 0;
    BOOL ok = WriteFile (impl->pipe, data, length, &bytesWritten, &writeOverlapped);

    if (! ok)
    {
        const DWORD writeError = GetLastError();

        if (writeError == ERROR_IO_PENDING)
        {
            if (WaitForSingleObject (writeEvent, 1000) != WAIT_OBJECT_0)
            {
                CancelIoEx (impl->pipe, &writeOverlapped);
                WaitForSingleObject (writeEvent, 1000);
                CloseHandle (writeEvent);
                return false;
            }

            if (! GetOverlappedResult (impl->pipe, &writeOverlapped, &bytesWritten, FALSE))
            {
                CloseHandle (writeEvent);
                return false;
            }
        }
        else
        {
            if (writeError == ERROR_BROKEN_PIPE || writeError == ERROR_NO_DATA
                || writeError == ERROR_PIPE_NOT_CONNECTED)
                impl->pipeConnected.store (false, std::memory_order_release);

            CloseHandle (writeEvent);
            return false;
        }
    }

    CloseHandle (writeEvent);
    return bytesWritten == length;
#else
    juce::ignoreUnused (message);
    return false;
#endif
}

bool KomitesEngineClient::requestEmbedText (const juce::String& id, const juce::String& text)
{
    juce::DynamicObject::Ptr message = new juce::DynamicObject();
    message->setProperty ("op", "embed");
    message->setProperty ("id", id);
    message->setProperty ("text", text);
    return sendControl (juce::var (message.get()));
}

bool KomitesEngineClient::requestEmbedAudio (const juce::String& id, const juce::File& wav)
{
    juce::DynamicObject::Ptr message = new juce::DynamicObject();
    message->setProperty ("op", "embed");
    message->setProperty ("id", id);
    message->setProperty ("wav", wav.getFullPathName());
    return sendControl (juce::var (message.get()));
}

KomitesEngineClient::Status KomitesEngineClient::getStatus() const
{
    Status status;

    {
        const juce::ScopedLock sl (impl->statusLock);
        status.state = impl->statusState;
        status.progress = impl->statusProgress;
        status.message = impl->statusMessage;
    }

    if (impl->block != nullptr)
    {
        const auto& header = impl->block->header;
        status.state = (EngineState) header.engineState.load (std::memory_order_acquire);
        status.frameMs = header.lastFrameMs;
        status.p95FrameMs = header.p95FrameMs;
        status.vramBytes = header.vramBytes;
    }

    if (impl->launcher != nullptr)
        status.processAlive = impl->launcher->isRunning();

    return status;
}

bool KomitesEngineClient::isPipeConnected() const noexcept
{
    return impl->pipeConnected.load (std::memory_order_acquire);
}

juce::String KomitesEngineClient::getMappingName() const { return impl->mappingName; }
juce::String KomitesEngineClient::getEventName() const { return impl->eventName; }
juce::String KomitesEngineClient::getPipeName() const { return impl->pipeName; }
int KomitesEngineClient::getVoices() const noexcept { return impl->voices; }

SharedBlock* KomitesEngineClient::getSharedBlockForTesting() noexcept
{
    return impl->block;
}

juce::var KomitesEngineClient::lastMessageForTesting (const juce::String& op) const
{
    const juce::ScopedLock sl (impl->statusLock);
    const auto found = impl->lastMessages.find (op);
    return found != impl->lastMessages.end() ? found->second : juce::var();
}

} // namespace kantus::komites
