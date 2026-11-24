#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace kantus {

/**
    Where the Composer's agent answers from: the studio bridge process on this machine.

    The token is never written down in the clear. It is read from an environment
    variable, or from a DPAPI ciphertext (CurrentUser scope) stored in the config
    file. When neither is configured the client stays offline and says why.
*/
struct AgentBridgeConfig {
    bool enabled = false;
    juce::String host = "127.0.0.1";
    int port = 3721;
    /** Environment variable that carries the bearer token. */
    juce::String tokenEnv = "KANTUS_AGENT_TOKEN";
    /** Base64 of a DPAPI ciphertext, used when the environment variable is unset. */
    juce::String encryptedTokenDpapiBase64;

    /** Reads %LOCALAPPDATA%\Kantus\agent_bridge.json, or the defaults when it is absent. */
    static AgentBridgeConfig load();

    /** Writes the same file. Never writes a plaintext token. */
    bool save (juce::String* error = nullptr) const;

    /** The config file location. */
    static juce::File getConfigFile();
};

/** One thing the bridge told the UI, already mapped out of JSON. */
struct AgentBridgeEvent {
    juce::String kind;        // "connected", "disconnected", "handshake", "chat", "delta",
                              // "tool", "ask", "status", "error"
    juce::String entityName;
    juce::String text;
    juce::String toolName;
    juce::String toolSummary;
    juce::String askId;
    juce::StringArray options;
    juce::var raw;
};

/**
    NDJSON client for the studio agent bridge.

    Transport
    ---------
    - `POST /kantus/session` runs on the worker thread as one long lived, chunked
      NDJSON stream: lines are read as they arrive and outbound lines are written
      from a queue, so the message thread never touches the socket.
    - `POST /kantus/event`, `/kantus/rpc-result`, `/kantus/stop` and `/kantus/mode`
      are short `juce::WebInputStream` posts (`juce::URL`), also on the worker.
    - `Authorization: Bearer <token>` on every request. The token is never logged.

    Threading
    ---------
    Events are queued and delivered on the message thread through
    `juce::MessageManager`. `ToolHandler` is invoked on the message thread, so it may
    touch the session, the Edit and the command service directly.
*/
class AgentBridgeClient : private juce::Thread {
public:
    using EventCallback = std::function<void(const AgentBridgeEvent&)>;
    using ToolHandler = std::function<juce::var (const juce::String& op, const juce::var& args)>;

    AgentBridgeClient();
    ~AgentBridgeClient() override;

    void setEventCallback (EventCallback);
    /** Local dispatcher for kantus.* RPC requests. Called on the message thread. */
    void setToolHandler (ToolHandler);

    void connect (const AgentBridgeConfig&);
    void disconnect();
    bool isConnected() const noexcept;
    void setCapabilitiesDirectory (const juce::File& root);
    void syncCapabilitiesDirectory (bool full = true);
    static juce::var buildCapabilitiesSyncPayload (const juce::File& root, bool full = true);
    juce::String getEntityName() const;      // handshake name, else "Agent"
    juce::String getStatusLine() const;      // "mint · Ready" / "Thinking..." / "Offline"
    juce::String getLastError() const;

    void sendUserMessage (const juce::String& text, const juce::StringArray& contextChips);
    void sendStop();
    void sendMode (const juce::String& mode);   // "RO" | "RW" | "STOP"
    void sendAskAnswer (const juce::String& askId, const juce::String& answer);
    void sendToolResult (const juce::String& callId, const juce::var& result);
    void sendTransportEvent (const juce::String& json);

    /** Test seams: feed server lines without a network. */
    void injectLineForTest (const juce::String& ndjsonLine);
    static juce::String tokenFromEnvironment (const AgentBridgeConfig&);

    /** DPAPI (CurrentUser) helpers, so a settings panel can store a token without plaintext. */
    static juce::String encryptTokenForStorage (const juce::String& plaintext, juce::String* error = nullptr);
    static juce::String decryptStoredToken (const juce::String& base64Ciphertext, juce::String* error = nullptr);

    /** True when a token can be resolved from either source, without exposing it. */
    static bool hasResolvableToken (const AgentBridgeConfig&);

private:
    void run() override;
    void postEvents();
    void handleLine (const juce::String& line);

    /** Resolves the configured token (environment first, then DPAPI). Never logs it. */
    static juce::String resolveToken (const AgentBridgeConfig&, juce::String* error);

    void pushEvent (AgentBridgeEvent);
    void rememberError (const juce::String&);
    void setConnected (bool, const juce::String& status);
    void noteStatus (const juce::String&);

    void queueSessionLine (const juce::String&);
    void queuePost (const juce::String& path, const juce::var& payload);
    void dispatchToolRequest (const juce::String& callId, const juce::String& op, const juce::var& args);

    bool openSession (const AgentBridgeConfig&, int& httpStatus);
    void pumpSession (const AgentBridgeConfig&);
    bool flushSessionQueue();
    void flushPostQueue (const AgentBridgeConfig&);
    void closeSession();

    struct EventQueue;
    struct SessionBuffer;

    std::shared_ptr<EventQueue> events;
    std::shared_ptr<std::atomic<bool>> alive;

    mutable juce::CriticalSection callbackLock;
    EventCallback eventCallback;
    ToolHandler toolHandler;

    mutable juce::CriticalSection stateLock;
    juce::String entityName { "Agent" };
    juce::String statusWord { "Ready" };
    juce::String currentMode { "RO" };
    juce::String lastError;
    std::atomic<bool> connected { false };
    std::atomic<bool> turnRunning { false };

    juce::CriticalSection configLock;
    AgentBridgeConfig activeConfig;
    juce::File capabilitiesDir;

    juce::CriticalSection outboundLock;
    std::vector<juce::String> sessionLines;
    std::vector<std::pair<juce::String, juce::var>> pendingPosts;

    mutable juce::CriticalSection socketLock;
    std::shared_ptr<SessionBuffer> sessionBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AgentBridgeClient)
};

} // namespace kantus
