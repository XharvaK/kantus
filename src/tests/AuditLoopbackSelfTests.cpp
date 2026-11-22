#include "tests/AuditLoopbackSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/LoopbackServer.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace kantus::tests {

namespace {

constexpr int kFloodEventBytes = 16 * 1024;
constexpr int kFloodBatchEvents = 64;
constexpr int kFloodMaxEvents = 1024;          // about 16 MB of queued SSE payload
constexpr int kFloodTimeLimitMs = 3000;
constexpr int kHealthLimitMs = 2000;
constexpr int kCountLimitMs = 100;
constexpr int kPlayingWindowMs = 1000;

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

bool hasProperty(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->hasProperty(name);

    return false;
}

struct HttpResult {
    int status = 0;
    juce::String body;
};

// Blocking HTTP exchange that never pumps the message loop. The loopback
// request and health paths run on socket and pool threads, so this is safe to
// call from the test thread.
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
    const auto deadline = juce::Time::getMillisecondCounter() + 4000;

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

// Opens /events with the bearer token and returns the socket, or nullptr.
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

void pumpMessageThreadFor(int milliseconds)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const auto deadline = juce::Time::getMillisecondCounter()
                          + static_cast<juce::uint32>(milliseconds);

    while (juce::Time::getMillisecondCounter() < deadline)
        messageManager->runDispatchLoopUntil(10);
}

// True when a transport.changed or session.mutated event in the stream carries
// "playing": true. Only complete data lines parse, so partial reads are skipped.
bool sawPlayingEvent(const juce::String& stream)
{
    juce::StringArray lines;
    lines.addLines(stream);

    juce::String eventName;

    for (const auto& raw : lines)
    {
        const auto line = raw.trim();

        if (line.startsWith("event: "))
        {
            eventName = line.substring(7);
            continue;
        }

        if (line.startsWith("data: ")
            && (eventName == "transport.changed" || eventName == "session.mutated"))
        {
            juce::var payload;

            if (juce::JSON::parse(line.substring(6), payload).wasOk()
                && property(payload, "playing").isBool()
                && static_cast<bool>(property(payload, "playing")))
                return true;
        }
    }

    return false;
}

void testStalledSseClientDoesNotBlockLoop(AudioSession& session, const CheckFn& check)
{
    const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusAuditM2_" + juce::String(juce::Time::currentTimeMillis()));
    LoopbackServer server(session, runDir);
    const bool started = server.start();
    const auto port = server.getPort();
    const auto token = server.getToken();

    // The stalled client connects and never reads, so its receive side fills up.
    auto stalled = openEvents(port, token);
    const auto registerDeadline = juce::Time::getMillisecondCounter() + 2000;

    while (stalled != nullptr && server.getConnectedClientCount() < 1
           && juce::Time::getMillisecondCounter() < registerDeadline)
        pumpMessageThreadFor(10);

    const bool registered = started && stalled != nullptr && server.getConnectedClientCount() >= 1;

    const juce::String filler(std::string(static_cast<std::size_t>(kFloodEventBytes), 'x'));
    int queuedEvents = 0;
    int maxCountMs = 0;
    bool countsReturned = true;
    const auto floodStart = juce::Time::getMillisecondCounter();

    while (registered && queuedEvents < kFloodMaxEvents
           && juce::Time::getMillisecondCounter() - floodStart < static_cast<juce::uint32>(kFloodTimeLimitMs))
    {
        for (int i = 0; i < kFloodBatchEvents; ++i)
        {
            auto payload = makeObject();
            setProp(payload, "padding", filler);
            LoopbackServer::queueEvent("audit.flood", payload);
            ++queuedEvents;
        }

        pumpMessageThreadFor(20);

        const auto countStart = juce::Time::getMillisecondCounter();
        juce::ignoreUnused(server.getConnectedClientCount());
        const auto countMs = static_cast<int>(juce::Time::getMillisecondCounter() - countStart);

        maxCountMs = juce::jmax(maxCountMs, countMs);
        countsReturned = countsReturned && countMs < kCountLimitMs;
    }

    const auto healthStart = juce::Time::getMillisecondCounter();
    const auto health = httpExchange(port, "GET", "/health");
    const auto healthMs = static_cast<int>(juce::Time::getMillisecondCounter() - healthStart);
    juce::var healthEnvelope;
    juce::JSON::parse(health.body, healthEnvelope);

    const bool healthOk = health.status == 200
                          && property(healthEnvelope, "status").toString() == "ok"
                          && healthMs < kHealthLimitMs;

    if (stalled != nullptr)
        stalled->close();

    server.stop();

    const bool passed = started && registered && countsReturned && healthOk;
    const auto name = juce::String("Audit M2 stalled SSE client does not block the accept loop or the client count");

    if (passed)
    {
        check(name, true);
        return;
    }

    check(name + " [started=" + juce::String(started ? 1 : 0)
              + " registered=" + juce::String(registered ? 1 : 0)
              + " queued=" + juce::String(queuedEvents)
              + " maxCountMs=" + juce::String(maxCountMs)
              + " healthStatus=" + juce::String(health.status)
              + " healthMs=" + juce::String(healthMs) + "]",
          false);
}

void testEventsReportPlayingFromMessageThreadSnapshot(AudioSession& session, const CheckFn& check)
{
    const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusAuditM1_" + juce::String(juce::Time::currentTimeMillis()));
    LoopbackServer server(session, runDir);
    const bool started = server.start();
    const auto port = server.getPort();
    const auto token = server.getToken();

    auto reader = openEvents(port, token);
    juce::String stream;

    const auto readAvailable = [&reader, &stream] {
        if (reader == nullptr || ! reader->waitUntilReady(true, 10))
            return;

        char buffer[4096] {};
        const int bytes = reader->read(buffer, static_cast<int>(sizeof(buffer)), false);

        if (bytes > 0)
            stream += juce::String::fromUTF8(buffer, bytes);
    };

    const auto readyDeadline = juce::Time::getMillisecondCounter() + 2000;

    while (reader != nullptr && stream.indexOf("event: ready") < 0
           && juce::Time::getMillisecondCounter() < readyDeadline)
    {
        pumpMessageThreadFor(10);
        readAvailable();
    }

    const bool sawReady = stream.indexOf("event: ready") >= 0;
    const bool wasPlaying = session.isPlaying();

    // Playback starts on the message thread. The accept loop must report it
    // from the snapshot the message thread refreshes, not by reading the transport.
    if (! wasPlaying)
        session.togglePlay();

    bool sawPlaying = false;
    const auto playingDeadline = juce::Time::getMillisecondCounter() + kPlayingWindowMs;

    while (! sawPlaying && juce::Time::getMillisecondCounter() < playingDeadline)
    {
        pumpMessageThreadFor(10);
        readAvailable();
        sawPlaying = sawPlayingEvent(stream);
    }

    if (session.isPlaying())
        session.togglePlay();

    if (reader != nullptr)
        reader->close();

    server.stop();

    check("Audit M1 events report transport state from the message thread snapshot",
          started && sawReady && ! wasPlaying && sawPlaying && ! session.isPlaying());
}

void testNotificationsAndParseErrors(AudioSession& session, const CheckFn& check)
{
    const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusAudit25_"
                                          + juce::String(juce::Time::currentTimeMillis()));
    LoopbackServer server(session, runDir);
    const bool started = server.start();
    const auto port = server.getPort();
    const auto token = server.getToken();
    const auto live = LoopbackServer::readLiveDiscovery(runDir, server.getPid());

    auto notification = makeObject();
    setProp(notification, "jsonrpc", "2.0");
    setProp(notification, "method", "notifications/initialized");
    const auto notificationLine = juce::JSON::toString(notification, false);

    HttpResult notificationHttp;
    juce::var notificationProxyResponse;
    juce::var parseErrorResponse;
    std::atomic<bool> done { false };

    if (live.has_value())
    {
        std::thread worker([&] {
            notificationHttp = httpExchange(port, "POST", "/mcp", token, notificationLine);
            notificationProxyResponse = LoopbackServer::proxyMcpLine(*live, notificationLine);
            parseErrorResponse = LoopbackServer::proxyMcpLine(*live, "not json");
            done.store(true, std::memory_order_release);
        });

        auto* messageManager = juce::MessageManager::getInstance();
        const auto deadline = juce::Time::getMillisecondCounter() + 15000;

        while (! done.load(std::memory_order_acquire)
               && juce::Time::getMillisecondCounter() < deadline)
            messageManager->runDispatchLoopUntil(10);

        worker.join();
    }

    server.stop();

    const auto error = property(parseErrorResponse, "error");
    const bool parseErrorOk = property(parseErrorResponse, "jsonrpc").toString() == "2.0"
                              && hasProperty(parseErrorResponse, "id")
                              && property(parseErrorResponse, "id").isVoid()
                              && static_cast<int>(property(error, "code")) == -32700
                              && property(error, "message").toString().startsWith("Parse error:");

    check("Audit32 2.5 notifications answer 204 with no body and invalid JSON gets -32700",
          started && live.has_value()
              && notificationHttp.status == 204
              && notificationHttp.body.isEmpty()
              && notificationProxyResponse.isVoid()
              && parseErrorOk);
}

} // namespace

void runAuditLoopbackSelfTests(AudioSession& session, const CheckFn& check)
{
    // 29. Code audit loopback fixes
    testStalledSseClientDoesNotBlockLoop(session, check);
    testEventsReportPlayingFromMessageThreadSnapshot(session, check);

    // 29b. Audit 32: MCP proxy notifications and parse errors
    testNotificationsAndParseErrors(session, check);
}

} // namespace kantus::tests
