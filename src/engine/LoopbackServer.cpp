#include "engine/LoopbackServer.h"

#include "app/McpServerMain.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/SessionSafety.h"

#include <juce_core/juce_core.h>

#include <algorithm>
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

juce::String fallbackToken()
{
    juce::Random random(static_cast<juce::int64>(juce::Time::currentTimeMillis())
                        ^ static_cast<juce::int64>(juce::Time::getHighResolutionTicks()));
    juce::String token;

    for (int i = 0; i < 4; ++i)
        token += juce::String::toHexString(random.nextInt64()).paddedLeft('0', 16);

    return token;
}

/** 256 bits from the OS CSPRNG, never juce::Random for a bearer token. */
juce::String generateToken()
{
    unsigned char bytes[32] {};

   #if JUCE_WINDOWS
    if (BCryptGenRandom(nullptr, bytes, static_cast<ULONG>(sizeof(bytes)),
                        BCRYPT_USE_SYSTEM_PREFERRED_RNG)
        != 0)
        return fallbackToken();
   #else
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
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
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
    std::function<void()> work;
    juce::WaitableEvent done { false };
    juce::WaitableEvent abort { false };
};

struct LoopbackServer::SseClient {
    explicit SseClient(std::unique_ptr<juce::StreamingSocket> socketToOwn)
        : socket(std::move(socketToOwn))
    {
    }

    std::unique_ptr<juce::StreamingSocket> socket;
};

namespace {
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

    shuttingDown.store(false, std::memory_order_release);
    auto runDir = getRunDir();

    if (! runDir.isDirectory() && runDir.createDirectory().failed())
        return false;

    cleanupStaleInstances();

    if (! listener.createListener(0, "127.0.0.1"))
        return false;

    boundPort.store(listener.getBoundPort(), std::memory_order_release);
    commandService = std::make_unique<CommandService>(session);
    lastRevision.store(session.getStateRevision(), std::memory_order_release);
    lastPlaying.store(session.isPlaying(), std::memory_order_release);
    lastRecording.store(session.isRecording(), std::memory_order_release);

    if (! writeDiscoveryFile())
    {
        listener.close();
        boundPort.store(0, std::memory_order_release);
        return false;
    }

    startThread(juce::Thread::Priority::normal);
    return true;
}

void LoopbackServer::stop()
{
    shuttingDown.store(true, std::memory_order_release);

    if (ownerAlive != nullptr)
        ownerAlive->store(false, std::memory_order_release);

    // Wake any socket thread parked on a message-thread reply. It must never
    // wait for a reply that can no longer be delivered.
    {
        const juce::ScopedLock lock(pendingLock);

        for (auto& pending : pendingRequests)
            if (pending != nullptr)
                pending->abort.signal();

        pendingRequests.clear();
    }

    if (isThreadRunning())
        signalThreadShouldExit();

    listener.close();

    if (isThreadRunning())
        stopThread(3000);

    {
        const juce::ScopedLock lock(clientLock);

        for (auto& client : sseClients)
            if (client != nullptr && client->socket != nullptr)
                client->socket->close();

        sseClients.clear();
    }

    unpublishDiscoveryFile();
    commandService.reset();
    boundPort.store(0, std::memory_order_release);
    writeGrant.store(false, std::memory_order_release);
}

void LoopbackServer::run()
{
    while (! threadShouldExit())
    {
        if (listener.waitUntilReady(true, 50))
        {
            if (auto* connection = listener.waitForNextConnection())
            {
                std::unique_ptr<juce::StreamingSocket> owned(connection);
                handleConnection(std::move(owned));
            }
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

bool LoopbackServer::dispatchPending(const std::shared_ptr<PendingRequest>& pending)
{
    if (pending == nullptr)
        return false;

    {
        const juce::ScopedLock lock(pendingLock);

        if (shuttingDown.load(std::memory_order_acquire))
            return false;

        pendingRequests.push_back(pending);
    }

    auto alive = ownerAlive;

    // The callback owns only shared state: it never dereferences this after
    // shutdown, so a late message-thread callback cannot use a dead server.
    juce::MessageManager::callAsync([pending, alive] {
        if (alive != nullptr && alive->load(std::memory_order_acquire))
            pending->work();

        pending->done.signal();
    });

    bool answered = false;

    while (! (answered = pending->done.wait(25))) {
        if (pending->abort.wait(0))
            break;

        if (alive != nullptr && ! alive->load(std::memory_order_acquire))
            break;
    }

    {
        const juce::ScopedLock lock(pendingLock);
        const auto it = std::find(pendingRequests.begin(), pendingRequests.end(), pending);

        if (it != pendingRequests.end())
            pendingRequests.erase(it);
    }

    return answered;
}

bool LoopbackServer::authorised(const juce::String& authorizationHeader) const
{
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
                     int& statusCode)
{
    juce::MemoryOutputStream received;
    const auto deadline = juce::Time::getMillisecondCounter() + 5000;
    bool headersDone = false;
    int headerBytes = 0;
    int contentLength = 0;
    statusCode = 400;

    while (juce::Time::getMillisecondCounter() < deadline)
    {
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

juce::var envelope(const juce::String& code, const juce::String& message)
{
    CommandResult result;
    result.status = "rejected";
    result.stateClass = "document";
    result.errorCode = code;
    result.errorMessage = message;
    return result.toVar();
}

} // namespace

void LoopbackServer::handleConnection(std::unique_ptr<juce::StreamingSocket> connection)
{
    if (connection == nullptr)
        return;

    HttpRequest request;
    juce::String error;
    int statusCode = 400;

    if (! readHttpRequest(*connection, request, error, statusCode))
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
        setProp(health, "revision", static_cast<juce::int64>(session.getStateRevision()));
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
            sseClients.push_back(std::make_unique<SseClient>(std::move(connection)));
        }
        return;
    }

    if (request.path == "/stop" && request.method == "POST")
    {
        setWriteGrant(false);

        auto pending = std::make_shared<PendingRequest>();
        pending->work = [this] {
            session.stop();
            session.panicSilence();
        };

        if (! dispatchPending(pending))
        {
            writeJson(*connection, 503, envelope("rejected.busy", "The message thread did not answer."));
            return;
        }

        auto body = makeObject();
        setProp(body, "stopped", true);
        setProp(body, "writeGrant", false);
        setProp(body, "revision", static_cast<juce::int64>(session.getStateRevision()));
        writeJson(*connection, 200, body);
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

        if (spec->safetyClass != "read" && ! hasWriteGrant())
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

        if (hasProp(body, "expectedRevision"))
        {
            const auto value = getProp(body, "expectedRevision");

            if (value.isInt() || value.isInt64() || value.isDouble())
            {
                const auto number = static_cast<juce::int64>(value);

                if (number >= 0)
                    expectedRevision = static_cast<std::uint64_t>(number);
            }
        }

        struct Outcome {
            CommandResult result;
        };

        auto outcome = std::make_shared<Outcome>();
        auto pending = std::make_shared<PendingRequest>();
        pending->work = [this, outcome, op, args, requestId, expectedRevision, dryRun, confirmed] {
            if (shuttingDown.load(std::memory_order_acquire) || commandService == nullptr)
            {
                outcome->result = CommandResult{};
                outcome->result.status = "rejected";
                outcome->result.errorCode = "rejected.shutting_down";
                outcome->result.errorMessage = "The Kantus window is closing.";
                return;
            }

            outcome->result = commandService->execute(op, args, requestId, expectedRevision,
                                                      dryRun, confirmed);
            cachedUndoDepth.store(session.getEdit().getUndoManager().getUndoDescriptions().size(),
                                  std::memory_order_relaxed);
        };

        if (! dispatchPending(pending))
        {
            writeJson(*connection, 503, envelope("rejected.busy", "The message thread did not answer."));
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
        pending->work = [this, outcome, line = request.body] {
            if (shuttingDown.load(std::memory_order_acquire))
            {
                outcome->response = envelope("rejected.shutting_down", "The Kantus window is closing.");
                return;
            }

            outcome->response = processLine(line, session, ! hasWriteGrant());
        };

        if (! dispatchPending(pending))
        {
            writeJson(*connection, 503, envelope("rejected.busy", "The message thread did not answer."));
            return;
        }

        if (outcome->response.isVoid())
        {
            writeJson(*connection, 200, makeObject());
            return;
        }

        writeJson(*connection, 200, outcome->response);
        return;
    }

    writeJson(*connection, 404, envelope("rejected.not_found", "Unknown loopback route."));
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
        const auto bytes = message.getNumBytesAsUTF8();
        const juce::ScopedLock lock(clientLock);

        for (int i = static_cast<int>(sseClients.size()); --i >= 0;)
        {
            auto& client = sseClients[static_cast<std::size_t>(i)];

            if (client == nullptr || client->socket == nullptr
                || client->socket->write(message.toRawUTF8(), static_cast<int>(bytes)) <= 0)
                sseClients.erase(sseClients.begin() + i);
        }
    }

    const auto revision = session.getStateRevision();
    const bool playing = session.isPlaying();
    const bool recording = session.isRecording();
    const auto previousRevision = lastRevision.exchange(revision, std::memory_order_acq_rel);
    const bool previousPlaying = lastPlaying.exchange(playing, std::memory_order_acq_rel);
    const bool previousRecording = lastRecording.exchange(recording, std::memory_order_acq_rel);

    if (revision == previousRevision
        && playing == previousPlaying
        && recording == previousRecording)
        return;

    auto payload = makeObject();
    setProp(payload, "revision", static_cast<juce::int64>(revision));
    setProp(payload, "undoDepth", cachedUndoDepth.load(std::memory_order_relaxed));
    setProp(payload, "playing", playing);
    setProp(payload, "recording", recording);

    const auto projectFile = session.getSessionSafety().getProjectFile();

    if (projectFile != juce::File{})
        setProp(payload, "projectPath", projectFile.getFullPathName());

    const auto eventName = revision != previousRevision ? "session.mutated" : "transport.changed";
    const auto message = "event: " + juce::String(eventName) + "\n"
                         + "data: " + juce::JSON::toString(payload, true) + "\n\n";
    const auto bytes = message.getNumBytesAsUTF8();
    const juce::ScopedLock lock(clientLock);

    for (int i = static_cast<int>(sseClients.size()); --i >= 0;)
    {
        auto& client = sseClients[static_cast<std::size_t>(i)];

        if (client == nullptr || client->socket == nullptr
            || client->socket->write(message.toRawUTF8(), static_cast<int>(bytes)) <= 0)
            sseClients.erase(sseClients.begin() + i);
    }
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
        return {};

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
    const auto deadline = juce::Time::getMillisecondCounter() + 10000;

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

    const auto text = juce::String::fromUTF8(
        static_cast<const char*>(received.getData()),
        static_cast<int>(received.getDataSize()));
    const auto headerEnd = text.indexOf("\r\n\r\n");

    if (headerEnd < 0)
        return {};

    const auto statusLine = text.substring(0, text.indexOf("\r\n"));
    const auto statusText = statusLine.fromFirstOccurrenceOf(" ", false, false);

    if (httpStatus != nullptr)
        *httpStatus = statusText.upToFirstOccurrenceOf(" ", false, false).getIntValue();

    juce::var parsed;
    juce::JSON::parse(text.substring(headerEnd + 4), parsed);
    return parsed;
}

juce::var LoopbackServer::proxyMcpLine(const LiveDiscovery& discovery, const juce::String& line)
{
    juce::var message;

    if (juce::JSON::parse(line, message).failed())
        return {};

    return postJson(discovery, "/mcp", message);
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
