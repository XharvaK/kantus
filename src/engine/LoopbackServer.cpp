#include "engine/LoopbackServer.h"

#include "app/McpServerMain.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/SessionSafety.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <bcrypt.h>
#endif

namespace kantus {

namespace {

/**
    256 bits from the OS CSPRNG. An empty result means no secure token could be
    made, and the server must then refuse to start rather than fall back to a
    weaker generator.
*/
juce::String generateToken()
{
    unsigned char bytes[32] {};

   #if JUCE_WINDOWS
    if (BCryptGenRandom(nullptr, bytes, static_cast<ULONG>(sizeof(bytes)),
                        BCRYPT_USE_SYSTEM_PREFERRED_RNG)
        != 0)
        return {};
   #else
    // Non-Windows builds are development only. This branch keeps them compiling
    // and is not a shipping security boundary.
    auto& random = juce::Random::getSystemRandom();

    for (auto& byte : bytes)
        byte = static_cast<unsigned char>(random.nextInt(256));
   #endif

    juce::String token;

    for (const auto byte : bytes)
        token += juce::String::toHexString(static_cast<int>(byte)).paddedLeft('0', 2);

    return token;
}

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var getProp(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

bool hasProp(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->hasProperty(name);

    return false;
}

/** Reads the optional expectedRevision guard. Presence requires a non-negative integral JSON number. */
bool parseExpectedRevision(const juce::var& source,
                           std::optional<std::uint64_t>& revision,
                           juce::String& error)
{
    revision.reset();

    if (! hasProp(source, "expectedRevision"))
        return true;

    const auto value = getProp(source, "expectedRevision");
    bool valid = false;

    if (value.isInt() || value.isInt64())
    {
        const auto number = static_cast<juce::int64>(value);

        if (number >= 0)
        {
            revision = static_cast<std::uint64_t>(number);
            valid = true;
        }
    }
    else if (value.isDouble())
    {
        const double number = static_cast<double>(value);

        if (std::isfinite(number) && number >= 0.0 && std::floor(number) == number
            && number < 18446744073709551616.0)
        {
            revision = static_cast<std::uint64_t>(number);
            valid = true;
        }
    }

    if (! valid)
        error = "expectedRevision must be a non-negative integer.";

    return valid;
}

int currentProcessId()
{
#if JUCE_WINDOWS
    return static_cast<int>(GetCurrentProcessId());
#else
    return 0;
#endif
}

bool constantTimeEquals(const juce::String& a, const juce::String& b)
{
    if (a.length() != b.length())
        return false;

    int difference = 0;

    for (int i = 0; i < a.length(); ++i)
        difference |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);

    return difference == 0;
}

juce::String statusText(int code)
{
    switch (code)
    {
        case 200: return "OK";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 202: return "Accepted";
        case 413: return "Payload Too Large";
        case 503: return "Service Unavailable";
        default:  return "OK";
    }
}

struct HttpRequest {
    juce::String method;
    juce::String path;
    std::map<juce::String, juce::String> headers;
    juce::String body;

    juce::String header(const char* name) const
    {
        const auto key = juce::String(name).toLowerCase();

        for (const auto& entry : headers)
            if (entry.first.toLowerCase() == key)
                return entry.second;

        return {};
    }
};

} // namespace

struct LoopbackServer::PendingRequest {
    // queued to running is the only way work starts. A socket thread moves
    // queued to cancelled on timeout or STOP, and then the work never runs.
    enum class State { queued, running, finished, cancelled };

    std::function<void()> work;
    std::atomic<State> state { State::queued };
    bool isWrite = false;
    juce::WaitableEvent done { false };
    juce::WaitableEvent abort { false };
};

struct LoopbackServer::SseClient {
    explicit SseClient(std::shared_ptr<juce::StreamingSocket> socketToOwn)
        : socket(std::move(socketToOwn))
    {
    }

    std::shared_ptr<juce::StreamingSocket> socket;
};

namespace {

// An SSE client that cannot take one message within this window is treated as
// stalled and dropped, so it can never hold up the accept loop.
constexpr int kSseWriteReadyTimeoutMs = 20;

// Transport and project state are re-read on the message thread at most this often.
constexpr juce::uint32 kSnapshotIntervalMs = 50;

juce::CriticalSection& eventQueueLock()
{
    static juce::CriticalSection lock;
    return lock;
}

std::vector<std::pair<juce::String, juce::var>>& eventQueue()
{
    static std::vector<std::pair<juce::String, juce::var>> queue;
    return queue;
}
} // namespace

LoopbackServer::LoopbackServer(AudioSession& sessionToServe,
                               juce::File runDirOverrideIn,
                               bool grantWriteByDefault)
    : juce::Thread("Kantus Loopback"),
      session(sessionToServe),
      runDirOverride(std::move(runDirOverrideIn)),
      writeGrant(grantWriteByDefault),
      ownerAlive(std::make_shared<std::atomic<bool>>(true))
{
    token = generateToken();
}

LoopbackServer::~LoopbackServer()
{
    stop();
}

juce::File LoopbackServer::getDefaultRunDir()
{
   #if JUCE_WINDOWS
    const auto localAppData = juce::SystemStats::getEnvironmentVariable("LOCALAPPDATA", {});

    if (localAppData.isNotEmpty())
        return juce::File(localAppData).getChildFile("Kantus").getChildFile("run");
   #endif

    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus")
        .getChildFile("run");
}

juce::File LoopbackServer::getRunDir() const
{
    return runDirOverride != juce::File{} ? runDirOverride : getDefaultRunDir();
}

juce::File LoopbackServer::getDiscoveryFile() const
{
    return getRunDir().getChildFile("instance-" + juce::String(currentProcessId()) + ".json");
}

int LoopbackServer::getPid() const noexcept
{
    return currentProcessId();
}

juce::String LoopbackServer::getToken() const
{
    return token;
}

void LoopbackServer::setWriteGrant(bool granted) noexcept
{
    writeGrant.store(granted, std::memory_order_release);
}

void LoopbackServer::setDispatchTimeoutsForTests(int commandMs, int stopMs) noexcept
{
    commandTimeoutMs.store(commandMs, std::memory_order_release);
    stopTimeoutMs.store(stopMs, std::memory_order_release);
}

juce::String LoopbackServer::getLastClientName() const
{
    const juce::ScopedLock lock(clientLock);
    return lastClientName;
}

int LoopbackServer::getConnectedClientCount() const noexcept
{
    const juce::ScopedLock lock(clientLock);
    return static_cast<int>(sseClients.size());
}

bool LoopbackServer::isRunning() const
{
    return isThreadRunning() && getPort() > 0;
}

bool LoopbackServer::start()
{
    if (isRunning())
        return true;

    // Fail closed: a server without a secure bearer token never listens.
    if (token.isEmpty())
        return false;

    // A fresh liveness flag per run: callbacks still queued from an earlier run
    // keep the old, cleared flag and stay inert. No worker thread exists here.
    ownerAlive = std::make_shared<std::atomic<bool>>(true);
    shuttingDown.store(false, std::memory_order_release);
    auto runDir = getRunDir();

    if (! runDir.isDirectory() && runDir.createDirectory().failed())
        return false;

    cleanupStaleInstances();

    if (! listener.createListener(0, "127.0.0.1"))
        return false;

    boundPort.store(listener.getBoundPort(), std::memory_order_release);
    commandService = std::make_unique<CommandService>(session);
    captureSnapshot();
    lastRevision.store(session.getStateRevision(), std::memory_order_release);
    lastPlaying.store(cachedPlaying.load(std::memory_order_acquire), std::memory_order_release);
    lastRecording.store(cachedRecording.load(std::memory_order_acquire), std::memory_order_release);
    snapshotRefreshPending.store(false, std::memory_order_release);

    if (! writeDiscoveryFile())
    {
        listener.close();
        boundPort.store(0, std::memory_order_release);
        return false;
    }

    juce::ThreadPool::Options options;
    // Eight workers: every request is bounded (5 s read, 15 s dispatch), so a few
    // stuck clients cannot hold STOP back for longer than one timeout.
    options = options.withThreadName("Kantus Loopback Requests").withNumberOfThreads(8);
    connectionPool = std::make_unique<juce::ThreadPool>(options);

    startThread(juce::Thread::Priority::normal);
    return true;
}

void LoopbackServer::stop()
{
    // Revoke writes first, so nothing accepted during shutdown can change the document.
    shuttingDown.store(true, std::memory_order_release);
    writeGrant.store(false, std::memory_order_release);

    if (ownerAlive != nullptr)
        ownerAlive->store(false, std::memory_order_release);

    // Cancel what has not started and wake every waiting socket thread, so none
    // of them waits for a message thread that is going away.
    abortPending(false);

    if (isThreadRunning())
        signalThreadShouldExit();

    listener.close();

    if (isThreadRunning())
        stopThread(3000);

    // Pool jobs return promptly once shuttingDown is set. The bound stops a
    // wedged job from holding shutdown forever.
    if (connectionPool != nullptr)
        connectionPool->removeAllJobs(true, 3000);

    {
        const juce::ScopedLock lock(clientLock);

        for (auto& client : sseClients)
            if (client != nullptr && client->socket != nullptr)
                client->socket->close();

        sseClients.clear();
    }

    connectionPool.reset();
    unpublishDiscoveryFile();
    commandService.reset();
    boundPort.store(0, std::memory_order_release);
}

int LoopbackServer::getSseClientCount() const
{
    const juce::ScopedLock lock(clientLock);
    return static_cast<int>(sseClients.size());
}

void LoopbackServer::run()
{
    lastSnapshotRequestMs.store(juce::Time::getMillisecondCounter(), std::memory_order_release);

    while (! threadShouldExit())
    {
        if (listener.waitUntilReady(true, 50))
        {
            if (auto* connection = listener.waitForNextConnection())
            {
                // Requests are read and answered on the pool, so this accept loop
                // never reads a request or waits on the message thread.
                std::shared_ptr<juce::StreamingSocket> owned(connection);

                if (connectionPool != nullptr)
                    connectionPool->addJob([this, owned] { handleConnection(owned); });
            }
        }

        // Drop clients that closed their /events socket before deciding whether
        // snapshot polling is still needed.
        pruneClosedSseClients();

        // E3-06: skip 50 ms message-thread polling when no SSE client is connected.
        const auto now = juce::Time::getMillisecondCounter();
        const auto prevSnapshotMs = lastSnapshotRequestMs.load(std::memory_order_acquire);

        if (getSseClientCount() > 0
            && (prevSnapshotMs == 0 || now - prevSnapshotMs >= kSnapshotIntervalMs)
            && ! snapshotRefreshPending.exchange(true, std::memory_order_acq_rel))
        {
            lastSnapshotRequestMs.store(now, std::memory_order_release);
            auto alive = ownerAlive;

            juce::MessageManager::callAsync([this, alive] {
                if (alive == nullptr || ! alive->load(std::memory_order_acquire))
                    return;

                captureSnapshot();
                snapshotRefreshPending.store(false, std::memory_order_release);
            });
        }

        emitPendingEvents();
    }
}

void LoopbackServer::cleanupStaleInstances()
{
    auto runDir = getRunDir();

    if (! runDir.isDirectory())
        return;

    for (const auto& file : runDir.findChildFiles(juce::File::findFiles, false, "instance-*.json"))
    {
        juce::var parsed;
        const auto text = file.loadFileAsString();

        if (juce::JSON::parse(text, parsed).failed() || ! parsed.isObject())
        {
            file.deleteFile();
            continue;
        }

        const int pid = static_cast<int>(parsed.getProperty("pid", 0));

        if (pid <= 0 || pid == currentProcessId() || ! isProcessAlive(pid))
            file.deleteFile();
    }
}

bool LoopbackServer::writeDiscoveryFile()
{
    auto root = makeObject();
    setProp(root, "pid", currentProcessId());
    setProp(root, "port", getPort());
    setProp(root, "token", token);
    setProp(root, "schemaVersion", 1);
    setProp(root, "transportRevision", static_cast<juce::int64>(session.getStateRevision()));
    setProp(root, "commandTimeoutMs",
            commandTimeoutMs.load(std::memory_order_acquire));

    const auto projectFile = session.getSessionSafety().getProjectFile();

    if (projectFile != juce::File{})
        setProp(root, "projectPath", projectFile.getFullPathName());

    discoveryFile = getDiscoveryFile();
    return discoveryFile.replaceWithText(juce::JSON::toString(root, true));
}

void LoopbackServer::unpublishDiscoveryFile()
{
    if (discoveryFile != juce::File{} && discoveryFile.existsAsFile())
        discoveryFile.deleteFile();
}

LoopbackDispatch LoopbackServer::dispatchPending(const std::shared_ptr<PendingRequest>& pending,
                                                 int timeoutMs,
                                                 bool cancelOnTimeout)
{
    using State = PendingRequest::State;

    if (pending == nullptr)
        return LoopbackDispatch::notDispatched;

    {
        // Checked under the lock that abortPending takes, so a request is either
        // refused here or seen by the cancel pass, never missed by both.
        const juce::ScopedLock lock(pendingLock);

        if (shuttingDown.load(std::memory_order_acquire))
            return LoopbackDispatch::notDispatched;

        pendingRequests.push_back(pending);
    }

    auto alive = ownerAlive;

    // The callback owns only shared state: it never dereferences this after
    // shutdown, so a late message-thread callback cannot use a dead server.
    juce::MessageManager::callAsync([pending, alive] {
        auto expected = State::queued;

        if (alive != nullptr && alive->load(std::memory_order_acquire)
            && pending->state.compare_exchange_strong(expected, State::running))
        {
            pending->work();
            pending->state.store(State::finished, std::memory_order_release);
        }
        else
        {
            // Cancelled by a timeout or STOP, or the owner is gone: never run it.
            auto queued = State::queued;
            pending->state.compare_exchange_strong(queued, State::cancelled);
        }

        pending->done.signal();
    });

    const auto deadline = juce::Time::getMillisecondCounter()
                          + static_cast<juce::uint32>(juce::jmax(0, timeoutMs));
    auto result = LoopbackDispatch::mayRun;

    for (;;)
    {
        if (pending->done.wait(25))
        {
            result = pending->state.load(std::memory_order_acquire) == State::cancelled
                         ? LoopbackDispatch::cancelled
                         : LoopbackDispatch::completed;
            break;
        }

        if (pending->abort.wait(0))
        {
            const auto current = pending->state.load(std::memory_order_acquire);

            if (current == State::cancelled)
            {
                result = LoopbackDispatch::cancelled;
                break;
            }

            if (current == State::running)
            {
                result = LoopbackDispatch::mayRun;
                break;
            }

            // Finished: done is about to be signalled, so keep waiting for it.
        }

        if (juce::Time::getMillisecondCounter() >= deadline)
        {
            auto current = pending->state.load(std::memory_order_acquire);

            if (current == State::queued && cancelOnTimeout
                && pending->state.compare_exchange_strong(current, State::cancelled))
            {
                result = LoopbackDispatch::timedOutNotRun;
                break;
            }

            if (current == State::cancelled)
            {
                result = LoopbackDispatch::cancelled;
                break;
            }

            if (current != State::finished)
            {
                // Running, or still queued behind a STOP that must not be cancelled.
                result = LoopbackDispatch::mayRun;
                break;
            }

            // Finished: done is about to be signalled, so keep waiting for it.
        }
    }

    {
        const juce::ScopedLock lock(pendingLock);
        const auto it = std::find(pendingRequests.begin(), pendingRequests.end(), pending);

        if (it != pendingRequests.end())
            pendingRequests.erase(it);
    }

    return result;
}

void LoopbackServer::abortPending(bool writesOnly)
{
    const juce::ScopedLock lock(pendingLock);

    for (auto& pending : pendingRequests)
    {
        if (pending == nullptr || (writesOnly && ! pending->isWrite))
            continue;

        auto queued = PendingRequest::State::queued;
        const bool cancelledNow = pending->state.compare_exchange_strong(
            queued, PendingRequest::State::cancelled);

        // A running request cannot be cancelled. Shutdown still wakes its waiter,
        // which then answers that the command may still complete.
        if (cancelledNow || ! writesOnly)
            pending->abort.signal();
    }
}

bool LoopbackServer::authorised(const juce::String& authorizationHeader) const
{
    if (token.isEmpty())
        return false;

    const auto prefix = juce::String("Bearer ");

    if (! authorizationHeader.startsWithIgnoreCase(prefix))
        return false;

    return constantTimeEquals(authorizationHeader.substring(prefix.length()).trim(), token);
}

bool LoopbackServer::originAllowed(const juce::String& originHeader) const
{
    const auto origin = originHeader.trim();

    if (origin.isEmpty())
        return true;

    const auto matchesHost = [&origin](const juce::String& prefix) {
        if (! origin.startsWithIgnoreCase(prefix))
            return false;

        if (origin.length() == prefix.length())
            return true;

        // Reject http://localhost.evil.com while accepting localhost:4321 and
        // localhost/path.
        const auto next = origin[prefix.length()];
        return next == ':' || next == '/';
    };

    return matchesHost("http://127.0.0.1") || matchesHost("http://localhost");
}

bool LoopbackServer::isProcessAlive(int pid)
{
   #if JUCE_WINDOWS
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));

    if (process == nullptr)
        return false;

    DWORD exitCode = 0;
    const bool alive = GetExitCodeProcess(process, &exitCode) && exitCode == STILL_ACTIVE;
    CloseHandle(process);
    return alive;
   #else
    juce::ignoreUnused(pid);
    return false;
   #endif
}

std::optional<juce::File> LoopbackServer::findLiveInstance(const juce::File& runDirOverride,
                                                            int pidOverride)
{
    auto runDir = runDirOverride != juce::File{} ? runDirOverride : getDefaultRunDir();
    const int selfPid = pidOverride > 0 ? pidOverride : currentProcessId();

    for (const auto& file : runDir.findChildFiles(juce::File::findFiles, false, "instance-*.json"))
    {
        juce::var parsed;

        if (juce::JSON::parse(file.loadFileAsString(), parsed).failed() || ! parsed.isObject())
            continue;

        const int pid = static_cast<int>(parsed.getProperty("pid", 0));

        if (pid <= 0 || pid == selfPid || ! isProcessAlive(pid))
            continue;

        const int port = static_cast<int>(parsed.getProperty("port", 0));

        if (port <= 0)
            continue;

        juce::StreamingSocket probe;
        probe.connect("127.0.0.1", port, 500);

        if (! probe.isConnected())
            continue;

        const auto request = "GET /health HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n";
        probe.write(request, static_cast<int>(std::strlen(request)));

        char reply[256] {};
        int bytes = 0;

        if (probe.waitUntilReady(true, 1000))
            bytes = probe.read(reply, static_cast<int>(sizeof(reply)) - 1, false);

        probe.close();

        if (bytes > 0 && juce::String(reply, bytes).contains(" 200 "))
            return file;
    }

    return std::nullopt;
}

namespace {

constexpr int kMaxHeaderBytes = 64 * 1024;
constexpr int kMaxBodyBytes = 4 * 1024 * 1024;

bool readHttpRequest(juce::StreamingSocket& socket,
                     HttpRequest& request,
                     juce::String& error,
                     int& statusCode,
                     const std::atomic<bool>& closing)
{
    juce::MemoryOutputStream received;
    const auto deadline = juce::Time::getMillisecondCounter() + 5000;
    bool headersDone = false;
    int headerBytes = 0;
    int contentLength = 0;
    statusCode = 400;

    while (juce::Time::getMillisecondCounter() < deadline)
    {
        if (closing.load(std::memory_order_acquire))
        {
            error = "the loopback server is closing";
            return false;
        }

        if (! socket.waitUntilReady(true, 50))
            continue;

        char buffer[4096] {};
        const int bytes = socket.read(buffer, static_cast<int>(sizeof(buffer)), false);

        if (bytes <= 0)
            break;

        received.write(buffer, static_cast<std::size_t>(bytes));

        const auto* raw = static_cast<const char*>(received.getData());
        const int rawSize = static_cast<int>(received.getDataSize());

        if (! headersDone)
        {
            if (rawSize > kMaxHeaderBytes)
            {
                error = "request headers too large";
                return false;
            }

            for (int i = 0; i + 3 < rawSize; ++i)
            {
                if (raw[i] == '\r' && raw[i + 1] == '\n' && raw[i + 2] == '\r'
                    && raw[i + 3] == '\n')
                {
                    headersDone = true;
                    headerBytes = i + 4;
                    break;
                }
            }

            if (headersDone)
            {
                const auto headerText = juce::String::fromUTF8(raw, headerBytes - 4);
                juce::StringArray lines;
                lines.addLines(headerText);

                if (! lines.isEmpty())
                {
                    juce::StringArray parts;
                    parts.addTokens(lines[0], " \t", "");
                    request.method = parts.size() > 0 ? parts[0] : juce::String();
                    request.path = parts.size() > 1 ? parts[1] : juce::String();
                }

                for (int i = 1; i < lines.size(); ++i)
                {
                    const int colon = lines[i].indexOfChar(':');

                    if (colon <= 0)
                        continue;

                    request.headers.emplace(lines[i].substring(0, colon).trim(),
                                            lines[i].substring(colon + 1).trim());
                }

                contentLength = 0;

                for (const auto& entry : request.headers)
                    if (entry.first.equalsIgnoreCase("Content-Length"))
                        contentLength = juce::jmax(0, entry.second.getIntValue());

                if (contentLength > kMaxBodyBytes)
                {
                    statusCode = 413;
                    error = "body too large";
                    return false;
                }
            }
        }

        if (headersDone)
        {
            const int bodyBytes = rawSize - headerBytes;

            if (bodyBytes > kMaxBodyBytes)
            {
                statusCode = 413;
                error = "body too large";
                return false;
            }

            if (bodyBytes >= contentLength)
            {
                // Body offsets are bytes, so UTF-8 JSON survives intact.
                request.body = juce::String::fromUTF8(raw + headerBytes, contentLength);
                return true;
            }
        }
    }

    error = "incomplete request";
    return false;
}

void writeHttpResponse(juce::StreamingSocket& socket,
                       int statusCode,
                       const juce::String& contentType,
                       const juce::String& body)
{
    const auto response = "HTTP/1.1 " + juce::String(statusCode) + " " + statusText(statusCode) + "\r\n"
                          + "Content-Type: " + contentType + "\r\n"
                          + "Content-Length: " + juce::String(body.getNumBytesAsUTF8()) + "\r\n"
                          + "Connection: close\r\n"
                          + "Cache-Control: no-store\r\n"
                          + "\r\n"
                          + body;
    socket.write(response.toRawUTF8(), static_cast<int>(response.getNumBytesAsUTF8()));
    socket.close();
}

void writeJson(juce::StreamingSocket& socket, int statusCode, const juce::var& body)
{
    writeHttpResponse(socket, statusCode, "application/json; charset=utf-8",
                      juce::JSON::toString(body, false));
}

/** A 204 for a JSON-RPC notification: no message body, so no Content-Length. */
void writeNoContent(juce::StreamingSocket& socket)
{
    const char* response = "HTTP/1.1 204 No Content\r\n"
                           "Connection: close\r\n"
                           "Cache-Control: no-store\r\n"
                           "\r\n";
    socket.write(response, static_cast<int>(std::strlen(response)));
    socket.close();
}

juce::var envelope(const juce::String& code, const juce::String& message)
{
    CommandResult result;
    result.status = "rejected";
    result.stateClass = "document";
    result.errorCode = code;
    result.errorMessage = message;
    return result.toVar();
}

juce::var badArgsEnvelope(const juce::String& message, const juce::String& path)
{
    auto result = envelope("rejected.bad_args", message);

    if (path.isNotEmpty())
    {
        auto readback = makeObject();
        setProp(readback, "path", path);
        setProp(result, "readback", readback);
    }

    return result;
}

juce::var transportErrorEnvelope(const juce::String& code, const juce::String& message)
{
    CommandResult result;
    result.status = "rejected";
    result.stateClass = "document";
    result.errorCode = code;
    result.errorMessage = message;
    return result.toVar();
}

/** The 503 for a request whose work did not return a result from the message thread. */
void writeUndelivered(juce::StreamingSocket& socket, LoopbackDispatch result)
{
    juce::var response;

    switch (result)
    {
        case LoopbackDispatch::cancelled:
            response = envelope("rejected.stopped",
                                "STOP arrived before this command ran, so it did not run.");
            setProp(response, "executed", false);
            break;

        case LoopbackDispatch::timedOutNotRun:
            response = envelope("rejected.timeout",
                                "The message thread did not answer in time. The command did not run.");
            setProp(response, "executed", false);
            break;

        case LoopbackDispatch::mayRun:
            response = envelope("rejected.timeout",
                                "The message thread did not answer in time. The command may still complete.");
            setProp(response, "executed", "unknown");
            break;

        case LoopbackDispatch::notDispatched:
        case LoopbackDispatch::completed:
        default:
            response = envelope("rejected.shutting_down", "The Kantus window is closing. The command did not run.");
            setProp(response, "executed", false);
            break;
    }

    writeJson(socket, 503, response);
}

} // namespace

void LoopbackServer::handleConnection(std::shared_ptr<juce::StreamingSocket> connection)
{
    if (connection == nullptr)
        return;

    HttpRequest request;
    juce::String error;
    int statusCode = 400;

    if (! readHttpRequest(*connection, request, error, statusCode, shuttingDown))
    {
        writeJson(*connection, statusCode,
                  envelope(statusCode == 413 ? "rejected.too_large" : "rejected.bad_request",
                           error));
        return;
    }

    const auto origin = request.header("Origin");

    if (! originAllowed(origin))
    {
        writeJson(*connection, 403, envelope("rejected.forbidden_origin",
                                             "Only http://127.0.0.1 and http://localhost origins may attach."));
        return;
    }

    if (request.path == "/health")
    {
        auto health = makeObject();
        setProp(health, "status", "ok");
        setProp(health, "pid", currentProcessId());
        setProp(health, "schemaVersion", 1);
        setProp(health, "revision", static_cast<juce::int64>(session.getDocumentRevision()));
        setProp(health, "commandTimeoutMs",
                commandTimeoutMs.load(std::memory_order_acquire));
        writeJson(*connection, 200, health);
        return;
    }

    if (! authorised(request.header("Authorization")))
    {
        writeJson(*connection, 401, envelope("rejected.unauthorized",
                                             "A valid per-launch bearer token is required."));
        return;
    }

    const auto clientName = request.header("X-Kantus-Client");

    if (clientName.isNotEmpty())
    {
        const juce::ScopedLock lock(clientLock);
        lastClientName = clientName;
    }

    if (request.path == "/events" && request.method == "GET")
    {
        const auto headers = juce::String("HTTP/1.1 200 OK\r\n"
                                          "Content-Type: text/event-stream\r\n"
                                          "Cache-Control: no-store\r\n"
                                          "Connection: keep-alive\r\n"
                                          "\r\n"
                                          "event: ready\n"
                                          "data: {\"schemaVersion\":1}\n\n");
        connection->write(headers.toRawUTF8(), static_cast<int>(headers.getNumBytesAsUTF8()));
        {
            const juce::ScopedLock lock(clientLock);
            sseClients.push_back(std::make_shared<SseClient>(connection));
        }
        lastSnapshotRequestMs.store(0, std::memory_order_release);
        return;
    }

    if (request.path == "/stop" && request.method == "POST")
    {
        // STOP must never wait behind other work. It revokes the grant, cancels the
        // writes that have not started, and only then queues the stop itself.
        setWriteGrant(false);
        abortPending(true);

        auto pending = std::make_shared<PendingRequest>();
        pending->work = [this] {
            // The panic stop never rewinds: a stop while already stopped keeps the playhead.
            session.stop(false);
            session.panicSilence();
        };

        // The stop is never cancelled on timeout: it stays queued and runs as soon
        // as the message thread is free.
        const auto result = dispatchPending(pending,
                                            stopTimeoutMs.load(std::memory_order_acquire),
                                            false);

        if (result == LoopbackDispatch::completed)
        {
            auto body = makeObject();
            setProp(body, "stopped", true);
            setProp(body, "writeGrant", false);
            setProp(body, "revision", static_cast<juce::int64>(session.getDocumentRevision()));
            writeJson(*connection, 200, body);
            return;
        }

        if (result == LoopbackDispatch::mayRun)
        {
            auto body = makeObject();
            setProp(body, "stopped", false);
            setProp(body, "stopQueued", true);
            setProp(body, "writeGrant", false);
            writeJson(*connection, 202, body);
            return;
        }

        writeUndelivered(*connection, result);
        return;
    }

    if (request.path == "/command" && request.method == "POST")
    {
        juce::var body;

        if (juce::JSON::parse(request.body, body).failed() || ! body.isObject())
        {
            writeJson(*connection, 400, envelope("rejected.bad_args", "Body must be one JSON object."));
            return;
        }

        const auto op = hasProp(body, "id") ? getProp(body, "id").toString()
                                            : getProp(body, "command").toString();

        if (op.isEmpty())
        {
            writeJson(*connection, 400, envelope("rejected.bad_args", "id is required."));
            return;
        }

        const auto* spec = [&op]() -> const CommandSpec* {
            for (const auto& candidate : CommandService::specs())
                if (candidate.id == op)
                    return &candidate;

            return nullptr;
        }();

        if (spec == nullptr)
        {
            writeJson(*connection, 200, envelope("rejected.unknown_op", "Unknown command '" + op + "'."));
            return;
        }

        const bool isWrite = spec->safetyClass != "read";

        if (isWrite && ! hasWriteGrant())
        {
            writeJson(*connection, 200,
                      envelope("rejected.permission_denied",
                               "This client is read-only. Allow write in the Kantus control bar first."));
            return;
        }

        juce::var args = hasProp(body, "args") ? getProp(body, "args") : makeObject();
        const auto requestId = getProp(body, "requestId").toString();
        const bool dryRun = static_cast<bool>(getProp(body, "dryRun"));
        const bool confirmed = static_cast<bool>(getProp(body, "confirm"));
        std::optional<std::uint64_t> expectedRevision;
        juce::String revisionError;

        if (! parseExpectedRevision(body, expectedRevision, revisionError))
        {
            writeJson(*connection, 200,
                      badArgsEnvelope(revisionError, "expectedRevision"));
            return;
        }

        struct Outcome {
            CommandResult result;
        };

        auto outcome = std::make_shared<Outcome>();
        auto pending = std::make_shared<PendingRequest>();
        pending->isWrite = isWrite;
        pending->work = [this, outcome, op, args, requestId, expectedRevision, dryRun, confirmed, isWrite] {
            if (shuttingDown.load(std::memory_order_acquire) || commandService == nullptr)
            {
                outcome->result = CommandResult{};
                outcome->result.status = "rejected";
                outcome->result.errorCode = "rejected.shutting_down";
                outcome->result.errorMessage = "The Kantus window is closing.";
                return;
            }

            // STOP can revoke the grant after this request was queued, so a write
            // checks it again here, at the moment it would change the document.
            if (isWrite && ! hasWriteGrant())
            {
                outcome->result = CommandResult{};
                outcome->result.status = "rejected";
                outcome->result.errorCode = "rejected.permission_denied";
                outcome->result.errorMessage = "Write was revoked before this command ran. "
                                               "Allow write in the Kantus control bar first.";
                return;
            }

            outcome->result = commandService->execute(op, args, requestId, expectedRevision,
                                                      dryRun, confirmed);
            cachedUndoDepth.store(session.getSessionSafety().getCachedUndoTransactionCount(),
                                  std::memory_order_relaxed);
        };

        const auto result = dispatchPending(pending,
                                            commandTimeoutMs.load(std::memory_order_acquire),
                                            true);

        if (result != LoopbackDispatch::completed)
        {
            writeUndelivered(*connection, result);
            return;
        }

        writeJson(*connection, 200, outcome->result.toVar());
        return;
    }

    if (request.path == "/mcp" && request.method == "POST")
    {
        struct Outcome {
            juce::var response;
        };

        auto outcome = std::make_shared<Outcome>();
        auto pending = std::make_shared<PendingRequest>();

        // A line queued without write can never be cancelled as a write. The
        // read-only flag itself is evaluated when the work runs, not here.
        pending->isWrite = hasWriteGrant();
        pending->work = [this, outcome, line = request.body] {
            if (shuttingDown.load(std::memory_order_acquire))
            {
                outcome->response = envelope("rejected.shutting_down", "The Kantus window is closing.");
                return;
            }

            outcome->response = processLine(line, session, ! hasWriteGrant());
        };

        const auto result = dispatchPending(pending,
                                            commandTimeoutMs.load(std::memory_order_acquire),
                                            true);

        if (result != LoopbackDispatch::completed)
        {
            writeUndelivered(*connection, result);
            return;
        }

        // A notification has no response. JSON-RPC forbids the "{}" body this
        // used to send, so answer 204 with no body.
        if (outcome->response.isVoid())
        {
            writeNoContent(*connection);
            return;
        }

        writeJson(*connection, 200, outcome->response);
        return;
    }

    writeJson(*connection, 404, envelope("rejected.not_found", "Unknown loopback route."));
}

void LoopbackServer::captureSnapshot()
{
    cachedPlaying.store(session.isPlaying(), std::memory_order_release);
    cachedRecording.store(session.isRecording(), std::memory_order_release);
    cachedUndoDepth.store(session.getSessionSafety().getCachedUndoTransactionCount(),
                          std::memory_order_relaxed);

    const auto projectFile = session.getSessionSafety().getProjectFile();
    const auto projectPath = projectFile != juce::File{} ? projectFile.getFullPathName() : juce::String();

    const juce::SpinLock::ScopedLockType lock(cachedProjectLock);
    cachedProjectPath = projectPath;
}

void LoopbackServer::pruneClosedSseClients()
{
    std::vector<std::shared_ptr<SseClient>> targets;

    {
        const juce::ScopedLock lock(clientLock);
        targets = sseClients;
    }

    if (targets.empty())
        return;

    std::vector<std::shared_ptr<SseClient>> dead;

    for (const auto& client : targets)
    {
        if (client == nullptr || client->socket == nullptr || ! client->socket->isConnected())
        {
            dead.push_back(client);
            continue;
        }

        // A readable socket whose read returns zero bytes has been closed by the peer.
        if (client->socket->waitUntilReady(true, 0) > 0)
        {
            char byte = 0;

            if (client->socket->read(&byte, 1, false) <= 0)
                dead.push_back(client);
        }
    }

    if (dead.empty())
        return;

    const juce::ScopedLock lock(clientLock);

    for (const auto& client : dead)
    {
        const auto it = std::find(sseClients.begin(), sseClients.end(), client);

        if (it == sseClients.end())
            continue;

        if (client != nullptr && client->socket != nullptr)
            client->socket->close();

        sseClients.erase(it);
    }
}

void LoopbackServer::broadcastSse(const juce::String& message)
{
    const auto bytes = static_cast<int>(message.getNumBytesAsUTF8());
    std::vector<std::shared_ptr<SseClient>> targets;

    {
        const juce::ScopedLock lock(clientLock);
        targets = sseClients;
    }

    // No lock is held while writing, so a stalled client costs only its own slot.
    std::vector<std::shared_ptr<SseClient>> dead;

    for (const auto& client : targets)
    {
        if (client == nullptr || client->socket == nullptr)
        {
            dead.push_back(client);
            continue;
        }

        if (client->socket->waitUntilReady(false, kSseWriteReadyTimeoutMs) != 1
            || client->socket->write(message.toRawUTF8(), bytes) < bytes)
            dead.push_back(client);
    }

    if (dead.empty())
        return;

    const juce::ScopedLock lock(clientLock);

    for (const auto& client : dead)
    {
        const auto it = std::find(sseClients.begin(), sseClients.end(), client);

        if (it == sseClients.end())
            continue;

        if (client != nullptr && client->socket != nullptr)
            client->socket->close();

        sseClients.erase(it);
    }
}

void LoopbackServer::emitPendingEvents()
{
    std::vector<std::pair<juce::String, juce::var>> pendingEvents;

    {
        const juce::ScopedLock lock(eventQueueLock());
        pendingEvents.swap(eventQueue());
    }

    for (const auto& event : pendingEvents)
    {
        const auto message = "event: " + event.first + "\n"
                             + "data: " + juce::JSON::toString(event.second, true) + "\n\n";
        broadcastSse(message);
    }

    // The revision is atomic. Playing, recording and the project path come from
    // the snapshot that captureSnapshot stores on the message thread.
    const auto revision = session.getStateRevision();
    const bool playing = cachedPlaying.load(std::memory_order_acquire);
    const bool recording = cachedRecording.load(std::memory_order_acquire);
    const auto previousRevision = lastRevision.exchange(revision, std::memory_order_acq_rel);
    const bool previousPlaying = lastPlaying.exchange(playing, std::memory_order_acq_rel);
    const bool previousRecording = lastRecording.exchange(recording, std::memory_order_acq_rel);

    if (revision == previousRevision
        && playing == previousPlaying
        && recording == previousRecording)
        return;

    auto payload = makeObject();
    // "revision" is the document revision that expectedRevision is checked against. The event
    // name still follows the state revision, so transport.changed keeps its meaning.
    setProp(payload, "revision", static_cast<juce::int64>(session.getDocumentRevision()));
    setProp(payload, "undoDepth", cachedUndoDepth.load(std::memory_order_relaxed));
    setProp(payload, "playing", playing);
    setProp(payload, "recording", recording);

    juce::String projectPath;

    {
        const juce::SpinLock::ScopedLockType lock(cachedProjectLock);
        projectPath = cachedProjectPath;
    }

    if (projectPath.isNotEmpty())
        setProp(payload, "projectPath", projectPath);

    const auto eventName = revision != previousRevision ? "session.mutated" : "transport.changed";
    const auto message = "event: " + juce::String(eventName) + "\n"
                         + "data: " + juce::JSON::toString(payload, true) + "\n\n";
    broadcastSse(message);
}

std::optional<LoopbackServer::LiveDiscovery> LoopbackServer::readLiveDiscovery(
    const juce::File& runDirOverride,
    int pidOverride)
{
    auto runDir = runDirOverride != juce::File{} ? runDirOverride : getDefaultRunDir();
    const bool specificPid = pidOverride > 0;
    const int selfPid = currentProcessId();

    for (const auto& file : runDir.findChildFiles(juce::File::findFiles, false, "instance-*.json"))
    {
        juce::var parsed;

        if (juce::JSON::parse(file.loadFileAsString(), parsed).failed() || ! parsed.isObject())
            continue;

        const int pid = static_cast<int>(getProp(parsed, "pid"));
        const int port = static_cast<int>(getProp(parsed, "port"));
        const auto token = getProp(parsed, "token").toString();

        if (pid <= 0 || port <= 0 || token.isEmpty() || ! isProcessAlive(pid))
            continue;

        if (specificPid ? pid != pidOverride : pid == selfPid)
            continue;

        juce::StreamingSocket probe;
        probe.connect("127.0.0.1", port, 500);

        if (! probe.isConnected())
            continue;

        const auto request = "GET /health HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n";
        probe.write(request, static_cast<int>(std::strlen(request)));

        char reply[256] {};
        int bytes = 0;

        if (probe.waitUntilReady(true, 1000))
            bytes = probe.read(reply, static_cast<int>(sizeof(reply)) - 1, false);

        probe.close();

        if (bytes <= 0 || ! juce::String(reply, bytes).contains(" 200 "))
            continue;

        LiveDiscovery discovery;
        discovery.file = file;
        discovery.pid = pid;
        discovery.port = port;
        discovery.token = token;
        const int timeoutMs = static_cast<int>(getProp(parsed, "commandTimeoutMs"));
        discovery.commandTimeoutMs = timeoutMs > 0 ? timeoutMs : 15000;
        return discovery;
    }

    return std::nullopt;
}

juce::var LoopbackServer::postJson(const LiveDiscovery& discovery,
                                   const juce::String& path,
                                   const juce::var& payload,
                                   int* httpStatus)
{
    if (httpStatus != nullptr)
        *httpStatus = 0;

    juce::StreamingSocket socket;

    if (! socket.connect("127.0.0.1", discovery.port, 1500))
        return transportErrorEnvelope("rejected.unreachable",
                                      "Could not connect to the live Kantus instance.");

    const auto body = juce::JSON::toString(payload, false);
    const auto request = "POST " + path + " HTTP/1.1\r\n"
                         "Host: 127.0.0.1\r\n"
                         "Connection: close\r\n"
                         "Authorization: Bearer " + discovery.token + "\r\n"
                         "X-Kantus-Client: cli\r\n"
                         "Content-Type: application/json\r\n"
                         "Content-Length: " + juce::String(body.getNumBytesAsUTF8()) + "\r\n"
                         "\r\n" + body;
    socket.write(request.toRawUTF8(), static_cast<int>(request.getNumBytesAsUTF8()));

    juce::MemoryOutputStream received;
    // Wait past the server's own command timeout so a command still running on
    // the message thread can return its result instead of being cut off here.
    const int serverTimeoutMs = discovery.commandTimeoutMs > 0 ? discovery.commandTimeoutMs : 15000;
    const int clientTimeoutMs = serverTimeoutMs + 5000;
    const auto deadline = juce::Time::getMillisecondCounter()
                          + static_cast<juce::uint32>(juce::jmax(0, clientTimeoutMs));

    while (juce::Time::getMillisecondCounter() < deadline)
    {
        if (! socket.waitUntilReady(true, 100))
        {
            if (! socket.isConnected())
                break;

            continue;
        }

        char buffer[4096] {};
        const int bytes = socket.read(buffer, static_cast<int>(sizeof(buffer)), false);

        if (bytes <= 0)
            break;

        received.write(buffer, static_cast<std::size_t>(bytes));
    }

    const bool timedOut = juce::Time::getMillisecondCounter() >= deadline;
    socket.close();

    const auto text = juce::String::fromUTF8(
        static_cast<const char*>(received.getData()),
        static_cast<int>(received.getDataSize()));
    const auto headerEnd = text.indexOf("\r\n\r\n");

    if (headerEnd < 0)
    {
        if (timedOut)
            return transportErrorEnvelope("rejected.timeout",
                                          "The live Kantus instance did not answer in time.");

        return transportErrorEnvelope("rejected.unreachable",
                                      "The live Kantus instance closed the connection before it answered.");
    }

    const auto statusLine = text.substring(0, text.indexOf("\r\n"));
    const auto statusText = statusLine.fromFirstOccurrenceOf(" ", false, false);
    const int statusCode = statusText.upToFirstOccurrenceOf(" ", false, false).getIntValue();

    if (httpStatus != nullptr)
        *httpStatus = statusCode;

    // A 204 notification has no body; return a void var so the stdio bridge
    // writes nothing to stdout.
    const auto bodyText = text.substring(headerEnd + 4);

    if (bodyText.isEmpty())
    {
        if (statusCode == 204)
            return {};

        if (timedOut)
            return transportErrorEnvelope("rejected.timeout",
                                          "The live Kantus instance did not answer in full.");

        return transportErrorEnvelope("rejected.empty_response",
                                      "The live Kantus instance sent an empty response.");
    }

    juce::var parsed;
    const auto parseResult = juce::JSON::parse(bodyText, parsed);

    if (parseResult.failed())
    {
        if (timedOut)
            return transportErrorEnvelope("rejected.timeout",
                                          "The live Kantus instance did not answer in full.");

        return transportErrorEnvelope("rejected.bad_response",
                                      "The live Kantus instance sent a response that was not JSON.");
    }

    return parsed;
}

juce::var LoopbackServer::proxyMcpLine(const LiveDiscovery& discovery, const juce::String& line)
{
    juce::var message;
    const auto parseResult = juce::JSON::parse(line, message);

    if (parseResult.failed())
    {
        // JSON-RPC 2.0 parse error: answer with id null instead of dropping the line.
        auto error = makeObject();
        setProp(error, "code", -32700);
        setProp(error, "message", "Parse error: " + parseResult.getErrorMessage());

        auto response = makeObject();
        setProp(response, "jsonrpc", "2.0");
        setProp(response, "id", juce::var());
        setProp(response, "error", error);
        return response;
    }

    const bool isObject = message.isObject();
    const bool hasId = isObject && hasProp(message, "id");
    const auto id = hasId ? getProp(message, "id") : juce::var();

    if (isObject && ! hasId)
    {
        // A JSON-RPC notification gets no reply, even when the transport fails.
        postJson(discovery, "/mcp", message);
        return {};
    }

    int httpStatus = 0;
    const auto response = postJson(discovery, "/mcp", message, &httpStatus);

    if (httpStatus == 200 && response.isObject() && hasProp(response, "jsonrpc"))
        return response;

    juce::String messageText;

    if (response.isObject())
    {
        messageText = getProp(response, "errorMessage").toString();

        if (messageText.isEmpty())
        {
            const auto nested = getProp(response, "error");

            if (nested.isObject())
                messageText = getProp(nested, "message").toString();
        }

        if (messageText.isEmpty())
            messageText = getProp(response, "errorCode").toString();
    }

    if (messageText.isEmpty())
    {
        if (httpStatus > 0)
            messageText = "The live Kantus instance rejected the request (HTTP "
                          + juce::String(httpStatus) + ").";
        else
            messageText = "The live Kantus instance did not answer.";
    }

    auto error = makeObject();
    setProp(error, "code", -32000);
    setProp(error, "message", messageText);

    auto wrapped = makeObject();
    setProp(wrapped, "jsonrpc", "2.0");
    setProp(wrapped, "id", id);
    setProp(wrapped, "error", error);
    return wrapped;
}

void LoopbackServer::queueEvent(const juce::String& eventName, const juce::var& payload)
{
    const juce::ScopedLock lock(eventQueueLock());
    eventQueue().emplace_back(eventName, payload);
}

std::vector<std::pair<juce::String, juce::var>> LoopbackServer::takeQueuedEventsForTests()
{
    std::vector<std::pair<juce::String, juce::var>> events;

    {
        const juce::ScopedLock lock(eventQueueLock());
        events.swap(eventQueue());
    }

    return events;
}

} // namespace kantus
