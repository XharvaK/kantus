#include "tests/NightShellSelfTests.h"

#include "app/CommandLineMain.h"
#include "app/McpServerMain.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/LoopbackServer.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace kantus::tests {

namespace {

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

void pumpMessageThreadFor(int milliseconds)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const auto deadline = juce::Time::getMillisecondCounter()
                          + static_cast<juce::uint32>(milliseconds);

    while (juce::Time::getMillisecondCounter() < deadline)
        messageManager->runDispatchLoopUntil(10);
}

juce::File uniqueRunDir(const juce::String& label)
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("KantusF2b" + label + "_"
                      + juce::String(juce::Time::currentTimeMillis()));
}

struct HttpResult {
    int status = 0;
    juce::String body;
};

HttpResult httpExchange(int port,
                        const juce::String& method,
                        const juce::String& path,
                        const juce::String& token = {},
                        const juce::String& body = {})
{
    HttpResult result;
    juce::StreamingSocket socket;

    if (! socket.connect("127.0.0.1", port, 1500))
        return result;

    auto request = method + " " + path + " HTTP/1.1\r\n"
                   "Host: 127.0.0.1\r\n"
                   "Connection: close\r\n";

    if (token.isNotEmpty())
        request += "Authorization: Bearer " + token + "\r\n";

    if (body.isNotEmpty())
        request += "Content-Type: application/json\r\n"
                   "Content-Length: " + juce::String(body.getNumBytesAsUTF8()) + "\r\n";

    request += "\r\n" + body;
    socket.write(request.toRawUTF8(), static_cast<int>(request.getNumBytesAsUTF8()));

    juce::MemoryOutputStream received;
    const auto deadline = juce::Time::getMillisecondCounter() + 5000;

    while (juce::Time::getMillisecondCounter() < deadline)
    {
        if (! socket.waitUntilReady(true, 50))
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

    const auto text = juce::String::fromUTF8(static_cast<const char*>(received.getData()),
                                             static_cast<int>(received.getDataSize()));
    const auto headerEnd = text.indexOf("\r\n\r\n");

    if (headerEnd < 0)
        return result;

    const auto statusLine = text.substring(0, text.indexOf("\r\n"));
    result.status = statusLine.fromFirstOccurrenceOf(" ", false, false)
                        .upToFirstOccurrenceOf(" ", false, false)
                        .getIntValue();
    result.body = text.substring(headerEnd + 4);
    return result;
}

std::unique_ptr<juce::StreamingSocket> openEvents(int port, const juce::String& token)
{
    auto socket = std::make_unique<juce::StreamingSocket>();

    if (! socket->connect("127.0.0.1", port, 1500))
        return nullptr;

    const auto request = "GET /events HTTP/1.1\r\nHost: 127.0.0.1\r\n"
                         "Authorization: Bearer " + token + "\r\n\r\n";
    socket->write(request.toRawUTF8(), static_cast<int>(request.getNumBytesAsUTF8()));
    return socket;
}

/** One-shot raw HTTP server used to stub a live instance that answers slowly or badly. */
class OneShotHttpServer
{
public:
    OneShotHttpServer(const juce::String& responseText, int delayBeforeReplyMs = 0)
        : response(responseText), delayMs(delayBeforeReplyMs)
    {
        listener.createListener(0, "127.0.0.1");
        port = listener.getBoundPort();
        worker = std::thread([this] {
            if (! listener.waitUntilReady(true, 5000))
                return;

            auto* connection = listener.waitForNextConnection();

            if (connection == nullptr)
                return;

            char buffer[4096];

            while (connection->waitUntilReady(true, 50))
            {
                const int bytes = connection->read(buffer, static_cast<int>(sizeof(buffer)), false);

                if (bytes <= 0)
                    break;

                if (juce::String::fromUTF8(buffer, bytes).contains("\r\n\r\n"))
                    break;
            }

            if (delayMs > 0)
                juce::Thread::sleep(delayMs);

            if (response.isNotEmpty())
                connection->write(response.toRawUTF8(),
                                  static_cast<int>(response.getNumBytesAsUTF8()));

            connection->close();
            delete connection;
        });
    }

    ~OneShotHttpServer()
    {
        if (worker.joinable())
            worker.join();

        listener.close();
    }

    int getPort() const noexcept { return port; }

private:
    juce::StreamingSocket listener;
    juce::String response;
    int delayMs = 0;
    int port = 0;
    std::thread worker;
};

juce::String toolCallLine(int id, const juce::String& toolName, const juce::String& op,
                          const juce::var& args)
{
    auto arguments = makeObject();
    setProp(arguments, "op", op);

    if (! args.isVoid())
        setProp(arguments, "args", args);

    auto params = makeObject();
    setProp(params, "name", toolName);
    setProp(params, "arguments", arguments);

    auto request = makeObject();
    setProp(request, "jsonrpc", "2.0");
    setProp(request, "id", id);
    setProp(request, "method", "tools/call");
    setProp(request, "params", params);
    return juce::JSON::toString(request, false);
}

juce::var envelopeOfResponse(const juce::var& response)
{
    juce::var envelope;
    auto* content = getProp(getProp(response, "result"), "content").getArray();

    if (content == nullptr || content->isEmpty())
        return envelope;

    juce::JSON::parse(getProp((*content)[0], "text").toString(), envelope);
    return envelope;
}

bool badRevisionEnvelopeOk(const juce::var& envelope)
{
    return getProp(envelope, "status").toString() == "rejected"
           && getProp(envelope, "errorCode").toString() == "rejected.bad_args"
           && getProp(getProp(envelope, "readback"), "path").toString() == "expectedRevision";
}

void testA408FlagValidation(const std::function<void(const juce::String&, bool)>& check)
{
    juce::StringArray unknown;
    unknown.add("--mcp-stdio");
    unknown.add("--bogus");
    const int unknownCode = runMcpServerStandalone(unknown);

    juce::StringArray unknownWithReadOnly;
    unknownWithReadOnly.add("--mcp-stdio");
    unknownWithReadOnly.add("--read-only");
    unknownWithReadOnly.add("--wat");
    const int unknownReadOnlyCode = runMcpServerStandalone(unknownWithReadOnly);

    juce::StringArray missingProject;
    missingProject.add("--mcp-stdio");
    missingProject.add("--project");
    const int missingProjectCode = runMcpServerStandalone(missingProject);

    check("A4-08 standalone rejects unknown and incomplete flags with exit code 2",
          unknownCode == 2 && unknownReadOnlyCode == 2 && missingProjectCode == 2);
}

void testA408AttachedReadOnlyAndJournal(AudioSession& session,
                                        const std::function<void(const juce::String&, bool)>& check)
{
    const auto runDir = uniqueRunDir("Attached");
    LoopbackServer server(session, runDir);
    const bool started = server.start();
    server.setWriteGrant(true);
    const auto live = started ? LoopbackServer::readLiveDiscovery(runDir, server.getPid())
                              : std::nullopt;

    const auto journal = runDir.getChildFile("attached-journal.jsonl");
    const auto trackName = juce::String("F2b ReadOnly Track ")
                           + juce::String(juce::Time::currentTimeMillis() % 100000);
    const int tracksBefore = static_cast<int>(te::getAudioTracks(session.getEdit()).size());
    const int undoBefore = session.getEdit().getUndoManager().getUndoDescriptions().size();

    juce::var rejection;
    juce::var readResponse;
    std::atomic<bool> readDone { false };

    if (live.has_value())
    {
        auto createArgs = makeObject();
        setProp(createArgs, "name", trackName);
        setProp(createArgs, "kind", "midi");

        rejection = processAttachedLine(*live,
                                        toolCallLine(41, "kantus.track", "track.create", createArgs),
                                        true, journal);

        const auto readLine = toolCallLine(42, "kantus.state", "state.get", makeObject());
        std::thread worker([&] {
            readResponse = processAttachedLine(*live, readLine, true, journal);
            readDone.store(true, std::memory_order_release);
        });

        auto* messageManager = juce::MessageManager::getInstance();
        const auto deadline = juce::Time::getMillisecondCounter() + 8000;

        while (! readDone.load(std::memory_order_acquire)
               && juce::Time::getMillisecondCounter() < deadline)
            messageManager->runDispatchLoopUntil(10);

        worker.join();
    }

    const bool rejected = hasProp(rejection, "id")
                          && getProp(rejection, "id").toString() == "41"
                          && getProp(rejection, "error").isObject()
                          && static_cast<int>(getProp(getProp(rejection, "error"), "code")) == -32000
                          && getProp(getProp(rejection, "error"), "message").toString()
                                 .containsIgnoreCase("read-only");
    const bool noWrite = static_cast<int>(te::getAudioTracks(session.getEdit()).size()) == tracksBefore
                         && session.getEdit().getUndoManager().getUndoDescriptions().size()
                                == undoBefore;
    const bool readOk = hasProp(readResponse, "id")
                        && getProp(readResponse, "id").toString() == "42"
                        && getProp(readResponse, "result").isObject()
                        && ! hasProp(readResponse, "error");

    bool journalOk = false;

    if (journal.existsAsFile())
    {
        juce::StringArray lines;
        lines.addLines(journal.loadFileAsString());

        if (lines.size() >= 2)
        {
            juce::var first;
            juce::var second;
            journalOk = juce::JSON::parse(lines[0], first).wasOk()
                        && juce::JSON::parse(lines[1], second).wasOk()
                        && getProp(first, "request").toString().contains("track.create")
                        && hasProp(getProp(first, "response"), "error")
                        && getProp(second, "request").toString().contains("state.get")
                        && hasProp(getProp(second, "response"), "result");
        }
    }

    if (started && live.has_value())
    {
        // --project cannot be applied to a live GUI; reject it before serving.
        juce::StringArray attachedProject;
        attachedProject.add("--mcp-stdio");
        attachedProject.add("--run-dir");
        attachedProject.add(runDir.getFullPathName());
        attachedProject.add("--pid");
        attachedProject.add(juce::String(server.getPid()));
        attachedProject.add("--project");
        attachedProject.add(runDir.getChildFile("missing.ktproj").getFullPathName());

        const int attachedProjectCode = runMcpServerStandalone(attachedProject);

        check("A4-08 attached read-only rejects mutating tools and journals locally",
              rejected && noWrite && readOk && journalOk && attachedProjectCode == 2);
    }
    else
    {
        check("A4-08 attached read-only rejects mutating tools and journals locally", false);
    }

    server.stop();
}

void testA412ExpectedRevisionValidation(AudioSession& session,
                                        const std::function<void(const juce::String&, bool)>& check)
{
    // MCP handleToolsCall rejects string, negative and fractional expectedRevision.
    bool mcpOk = true;

    for (int variant = 0; variant < 3; ++variant)
    {
        auto request = makeObject();
        setProp(request, "jsonrpc", "2.0");
        setProp(request, "id", 71 + variant);
        setProp(request, "method", "tools/call");

        auto params = makeObject();
        setProp(params, "name", "kantus.state");

        auto arguments = makeObject();
        setProp(arguments, "op", "state.get");

        if (variant == 0)
            setProp(arguments, "expectedRevision", juce::String("42"));
        else if (variant == 1)
            setProp(arguments, "expectedRevision", -1);
        else
            setProp(arguments, "expectedRevision", 1.5);

        setProp(params, "arguments", arguments);
        setProp(request, "params", params);

        const auto response = processLine(juce::JSON::toString(request, false), session, false);
        const auto envelope = envelopeOfResponse(response);
        const bool isError = getProp(getProp(response, "result"), "isError").isBool()
                             && static_cast<bool>(getProp(getProp(response, "result"), "isError"));

        mcpOk = mcpOk && isError && badRevisionEnvelopeOk(envelope);
    }

    // LoopbackServer /command rejects the same three forms before dispatch.
    const auto runDir = uniqueRunDir("Revision");
    LoopbackServer server(session, runDir);
    const bool started = server.start();
    bool loopbackOk = started;

    if (started)
    {
        const char* bodies[] = {
            R"({"id":"state.get","expectedRevision":"42"})",
            R"({"id":"state.get","expectedRevision":-1})",
            R"({"id":"state.get","expectedRevision":1.5})"
        };

        for (const auto* body : bodies)
        {
            const auto http = httpExchange(server.getPort(), "POST", "/command",
                                           server.getToken(), body);
            juce::var envelope;
            const bool parsed = juce::JSON::parse(http.body, envelope).wasOk();
            loopbackOk = loopbackOk && parsed && badRevisionEnvelopeOk(envelope);
        }
    }

    server.stop();

    // The CLI already validates --expected-revision text; keep that guarantee checked.
    bool cliOk = true;
    const char* badRevisions[] = { "-1", "1.5", "42x" };

    for (const auto* revision : badRevisions)
    {
        juce::StringArray args;
        args.add("--command");
        args.add("state.get");
        args.add("--expected-revision");
        args.add(revision);
        args.add("--offline");
        cliOk = cliOk && runCommandLine(session, args) == 2;
    }

    check("A4-12 malformed expectedRevision is rejected with bad_args and path",
          mcpOk && loopbackOk && cliOk);
}

void testA413PostJsonErrorsAndTimeoutWithSession(
    AudioSession& session,
    const std::function<void(const juce::String&, bool)>& check)
{
    const auto runDir = uniqueRunDir("Timeout");
    LoopbackServer server(session, runDir);
    server.setDispatchTimeoutsForTests(600, 300);
    const bool started = server.start();
    const auto live = started ? LoopbackServer::readLiveDiscovery(runDir, server.getPid())
                              : std::nullopt;
    bool discoveryOk = false;
    bool healthOk = false;

    if (started && live.has_value())
    {
        discoveryOk = live->commandTimeoutMs == 600;
        const auto health = httpExchange(server.getPort(), "GET", "/health");
        juce::var healthBody;
        healthOk = health.status == 200
                   && juce::JSON::parse(health.body, healthBody).wasOk()
                   && static_cast<int>(getProp(healthBody, "commandTimeoutMs")) == 600;
    }

    server.stop();

    // A dead port returns an error envelope, never void, and the MCP proxy wraps it.
    int deadPort = 0;

    {
        juce::StreamingSocket probe;

        if (probe.createListener(0, "127.0.0.1"))
        {
            deadPort = probe.getBoundPort();
            probe.close();
        }
    }

    LoopbackServer::LiveDiscovery dead;
    dead.port = deadPort;
    dead.token = "unused";

    int status = -1;
    const auto deadResponse = LoopbackServer::postJson(dead, "/command", makeObject(), &status);
    const bool deadEnvelopeOk = ! deadResponse.isVoid()
                                && status == 0
                                && getProp(deadResponse, "status").toString() == "rejected"
                                && getProp(deadResponse, "errorCode").toString().isNotEmpty();

    auto pingRequest = makeObject();
    setProp(pingRequest, "jsonrpc", "2.0");
    setProp(pingRequest, "id", 60);
    setProp(pingRequest, "method", "ping");
    const auto deadProxy = LoopbackServer::proxyMcpLine(dead, juce::JSON::toString(pingRequest, false));
    const bool deadProxyOk = getProp(deadProxy, "jsonrpc").toString() == "2.0"
                             && getProp(deadProxy, "id").toString() == "60"
                             && static_cast<int>(getProp(getProp(deadProxy, "error"), "code")) == -32000
                             && getProp(getProp(deadProxy, "error"), "message").toString().isNotEmpty();

    // A 204 body (void result) for a request with an id becomes a JSON-RPC error.
    OneShotHttpServer noContentServer("HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n");
    LoopbackServer::LiveDiscovery noContentDiscovery;
    noContentDiscovery.port = noContentServer.getPort();
    noContentDiscovery.token = "unused";
    setProp(pingRequest, "id", 61);
    const auto noContentProxy = LoopbackServer::proxyMcpLine(
        noContentDiscovery, juce::JSON::toString(pingRequest, false));
    const bool noContentOk = getProp(noContentProxy, "jsonrpc").toString() == "2.0"
                             && getProp(noContentProxy, "id").toString() == "61"
                             && static_cast<int>(getProp(getProp(noContentProxy, "error"), "code")) == -32000;

    // A non-200 CommandResult envelope is wrapped with the request id.
    const juce::String errorEnvelope =
        R"({"status":"rejected","stateClass":"document","errorCode":"rejected.timeout","errorMessage":"The message thread did not answer in time. The command did not run."})";
    OneShotHttpServer unavailableServer(
        "HTTP/1.1 503 Service Unavailable\r\nContent-Type: application/json\r\nConnection: close\r\n\r\n"
        + errorEnvelope);
    LoopbackServer::LiveDiscovery unavailableDiscovery;
    unavailableDiscovery.port = unavailableServer.getPort();
    unavailableDiscovery.token = "unused";
    setProp(pingRequest, "id", 62);
    const auto unavailableProxy = LoopbackServer::proxyMcpLine(
        unavailableDiscovery, juce::JSON::toString(pingRequest, false));
    const bool unavailableOk = getProp(unavailableProxy, "jsonrpc").toString() == "2.0"
                               && getProp(unavailableProxy, "id").toString() == "62"
                               && static_cast<int>(getProp(getProp(unavailableProxy, "error"), "code")) == -32000
                               && getProp(getProp(unavailableProxy, "error"), "message").toString()
                                      .containsIgnoreCase("did not answer in time");

    // The client waits commandTimeoutMs + 5 s, then reports a timeout envelope.
    OneShotHttpServer timeoutServer({}, 5400);
    LoopbackServer::LiveDiscovery timeoutDiscovery;
    timeoutDiscovery.port = timeoutServer.getPort();
    timeoutDiscovery.token = "unused";
    timeoutDiscovery.commandTimeoutMs = 1;
    int timeoutStatus = -1;
    const auto startedAt = juce::Time::getMillisecondCounter();
    const auto timeoutResponse = LoopbackServer::postJson(
        timeoutDiscovery, "/command", makeObject(), &timeoutStatus);
    const auto elapsedMs = static_cast<int>(juce::Time::getMillisecondCounter() - startedAt);
    const bool timeoutOk = ! timeoutResponse.isVoid()
                           && timeoutStatus == 0
                           && getProp(timeoutResponse, "errorCode").toString() == "rejected.timeout"
                           && elapsedMs >= 3500;

    check("A4-13 postJson reports errors instead of void and waits past the server timeout",
          started && discoveryOk && healthOk && deadEnvelopeOk && deadProxyOk && noContentOk
              && unavailableOk && timeoutOk);
}

void testA414Real503Wrapped(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check)
{
    const auto runDir = uniqueRunDir("Real503");
    LoopbackServer server(session, runDir);
    server.setDispatchTimeoutsForTests(120, 100);
    const bool started = server.start();
    const auto live = started ? LoopbackServer::readLiveDiscovery(runDir, server.getPid())
                              : std::nullopt;
    juce::var response;
    bool wrappedOk = false;

    if (live.has_value())
    {
        // No message loop pump here, so the /mcp dispatch times out and the server
        // answers HTTP 503 with a CommandResult envelope.
        const auto line = toolCallLine(91, "kantus.state", "state.get", makeObject());
        response = LoopbackServer::proxyMcpLine(*live, line);
        wrappedOk = getProp(response, "jsonrpc").toString() == "2.0"
                    && getProp(response, "id").toString() == "91"
                    && ! hasProp(response, "status")
                    && static_cast<int>(getProp(getProp(response, "error"), "code")) == -32000
                    && getProp(getProp(response, "error"), "message").toString().isNotEmpty();
    }

    pumpMessageThreadFor(50);
    server.stop();
    check("A4-14 a real 503 envelope is wrapped as a JSON-RPC error with the request id",
          started && live.has_value() && wrappedOk);
}

void testA421ClosedSseClientsRemoved(AudioSession& session,
                                     const std::function<void(const juce::String&, bool)>& check)
{
    const auto runDir = uniqueRunDir("Sse");
    LoopbackServer server(session, runDir);
    const bool started = server.start();
    bool cyclesOk = started;

    for (int cycle = 0; cycle < 2 && cyclesOk; ++cycle)
    {
        auto reader = openEvents(server.getPort(), server.getToken());
        const auto registerDeadline = juce::Time::getMillisecondCounter() + 2500;

        while (reader != nullptr && server.getConnectedClientCount() < 1
               && juce::Time::getMillisecondCounter() < registerDeadline)
            pumpMessageThreadFor(10);

        const bool registered = reader != nullptr && server.getConnectedClientCount() >= 1;

        if (reader != nullptr)
        {
            reader->close();
            reader.reset();
        }

        const auto dropDeadline = juce::Time::getMillisecondCounter() + 3000;

        while (server.getConnectedClientCount() > 0
               && juce::Time::getMillisecondCounter() < dropDeadline)
            pumpMessageThreadFor(20);

        cyclesOk = cyclesOk && registered && server.getConnectedClientCount() == 0;
    }

    const auto health = started ? httpExchange(server.getPort(), "GET", "/health") : HttpResult{};
    server.stop();
    check("A4-21 closed SSE clients are dropped and the client count returns to zero",
          started && cyclesOk && health.status == 200);
}

} // namespace

void runNightShellSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    // ===== F2b: loopback server, MCP stdio front end and CLI =====
    testA408FlagValidation(check);
    testA408AttachedReadOnlyAndJournal(session, check);
    testA412ExpectedRevisionValidation(session, check);
    testA413PostJsonErrorsAndTimeoutWithSession(session, check);
    testA414Real503Wrapped(session, check);
    testA421ClosedSseClientsRemoved(session, check);
    // ===== end F2b block =====

    juce::ignoreUnused(session, check);
}

} // namespace kantus::tests
