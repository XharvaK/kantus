#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace kantus {

class AudioSession;
class CommandService;

/** What happened to one request handed to the message thread. */
enum class LoopbackDispatch {
    completed,       // the message thread ran the work
    notDispatched,   // the server is shutting down, so nothing was queued
    cancelled,       // STOP or shutdown cancelled it before it ran, so it never runs
    timedOutNotRun,  // timed out while still queued and is now cancelled, so it never runs
    mayRun           // timed out or aborted while running, or left queued for STOP, so it may still complete
};

/**
    Authenticated local HTTP and SSE server for a live Kantus GUI.

    Binds one ephemeral port on 127.0.0.1, writes an instance discovery file
    under %LOCALAPPDATA%\Kantus\run, and serves:

    - GET  /health    unauthenticated liveness and revision probe
    - GET  /events    text/event-stream notifications
    - POST /command   one CommandService call, read-only unless write is granted
    - POST /mcp       one JSON-RPC 2.0 line for the MCP tool surface
    - POST /stop      emergency transport stop and immediate write revoke

    Every edit mutation is marshalled onto the JUCE message thread, so te::Edit,
    CommandService and the plugin list are never touched by the socket thread.
*/
class LoopbackServer final : private juce::Thread {
public:
    explicit LoopbackServer(AudioSession& session,
                            juce::File runDirOverride = {},
                            bool grantWriteByDefault = false);
    ~LoopbackServer() override;

    /** Binds the port, writes the discovery file and starts the worker. */
    bool start();

    /** Stops the worker, closes clients and removes the discovery file. */
    void stop();

    bool isRunning() const;
    int getPort() const noexcept { return boundPort.load(std::memory_order_acquire); }
    juce::String getToken() const;
    juce::File getDiscoveryFile() const;
    juce::File getRunDir() const;

    bool hasWriteGrant() const noexcept { return writeGrant.load(std::memory_order_acquire); }
    void setWriteGrant(bool granted) noexcept;

    /** Test hook: how long a socket thread waits for the message thread, in milliseconds. */
    void setDispatchTimeoutsForTests(int commandMs, int stopMs) noexcept;

    /** Last client that identified itself over HTTP, or empty. */
    juce::String getLastClientName() const;
    int getConnectedClientCount() const noexcept;

    /** The process id written to this instance's discovery file. */
    int getPid() const noexcept;

    /** Finds and validates a live instance discovery file. */
    static std::optional<juce::File> findLiveInstance(const juce::File& runDirOverride = {},
                                                     int pidOverride = -1);

    struct LiveDiscovery {
        juce::File file;
        int pid = 0;
        int port = 0;
        juce::String token;
        // The server's /command and /mcp dispatch timeout, from the discovery record.
        int commandTimeoutMs = 15000;
    };

    /** Reads the first live discovery record under the run directory. */
    static std::optional<LiveDiscovery> readLiveDiscovery(const juce::File& runDirOverride = {},
                                                          int pidOverride = -1);

    /** Sends one authenticated JSON POST to a live instance. A transport failure returns an error envelope, never void; a 204 notification still returns void. */
    static juce::var postJson(const LiveDiscovery& discovery,
                              const juce::String& path,
                              const juce::var& payload,
                              int* httpStatus = nullptr);

    /** Proxies one MCP JSON-RPC line to a live instance. */
    static juce::var proxyMcpLine(const LiveDiscovery& discovery, const juce::String& line);

    /** Queues one named SSE event for every attached /events client. */
    static void queueEvent(const juce::String& eventName, const juce::var& payload);

    /** Drains queued SSE events so a headless test can inspect them. */
    static std::vector<std::pair<juce::String, juce::var>> takeQueuedEventsForTests();

    /** True when the discovery JSON names a process that is still alive. */
    static bool isProcessAlive(int pid);

    /** The default %LOCALAPPDATA%\Kantus\run directory. */
    static juce::File getDefaultRunDir();

private:
    struct PendingRequest;
    struct SseClient;

    void run() override;
    void handleConnection(std::shared_ptr<juce::StreamingSocket> connection);
    void cleanupStaleInstances();
    bool writeDiscoveryFile();
    void unpublishDiscoveryFile();
    bool authorised(const juce::String& authorizationHeader) const;
    bool originAllowed(const juce::String& originHeader) const;
    void emitPendingEvents();

    /** Writes one SSE message to every client without holding clientLock, then drops the clients that failed. */
    void broadcastSse(const juce::String& message);

    /** Drops /events clients whose socket has closed so they cannot keep snapshot polling alive. */
    void pruneClosedSseClients();

    /** Reads the transport, undo depth and project path into the cache. Message thread only. */
    void captureSnapshot();
    int getSseClientCount() const;

    /** Queues work for the message thread and waits at most timeoutMs for it. */
    LoopbackDispatch dispatchPending(const std::shared_ptr<PendingRequest>& pending,
                                     int timeoutMs,
                                     bool cancelOnTimeout);

    /** Cancels queued requests (writes only, or every request for shutdown) and wakes their waiters. */
    void abortPending(bool writesOnly);

    AudioSession& session;
    juce::File runDirOverride;
    juce::File discoveryFile;
    juce::String token;
    juce::StreamingSocket listener;
    std::atomic<bool> writeGrant { false };
    std::atomic<bool> shuttingDown { false };
    std::atomic<int> commandTimeoutMs { 15000 };
    std::atomic<int> stopTimeoutMs { 2000 };
    std::atomic<int> boundPort { 0 };
    mutable juce::CriticalSection clientLock;
    juce::String lastClientName;
    std::unique_ptr<CommandService> commandService;
    std::unique_ptr<juce::ThreadPool> connectionPool;
    std::vector<std::shared_ptr<SseClient>> sseClients;
    std::atomic<std::uint64_t> lastRevision { 0 };
    std::atomic<bool> lastPlaying { false };
    std::atomic<bool> lastRecording { false };
    std::atomic<int> cachedUndoDepth { 0 };
    std::atomic<bool> cachedPlaying { false };
    std::atomic<bool> cachedRecording { false };
    std::atomic<bool> snapshotRefreshPending { false };
    std::atomic<juce::uint32> lastSnapshotRequestMs { 0 };
    juce::SpinLock cachedProjectLock;
    juce::String cachedProjectPath;
    std::shared_ptr<std::atomic<bool>> ownerAlive;
    juce::CriticalSection pendingLock;
    std::vector<std::shared_ptr<PendingRequest>> pendingRequests;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopbackServer)
};

} // namespace kantus
