#include "engine/AgentBridgeClient.h"
#include "engine/CommandService.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

namespace kantus {

namespace {

constexpr const char* kDefaultTokenEnv = "KANTUS_AGENT_TOKEN";
constexpr const char* kSessionPath = "/kantus/session";
constexpr const char* kCapabilitiesSyncPath = "/kantus/capabilities-sync";
constexpr int kReadPollMs = 120;
constexpr int kPostTimeoutMs = 10000;
constexpr int kConnectTimeoutMs = 1500;
constexpr juce::int64 kMaxCapabilitiesSyncBytes = 8LL * 1024LL * 1024LL;

juce::String shortMachineName()
{
    auto name = juce::SystemStats::getComputerName().trim().toLowerCase();

    if (name.isEmpty())
        name = "studio";

    return name;
}

juce::File kantusLocalAppDataDir()
{
    const auto local = juce::SystemStats::getEnvironmentVariable("LOCALAPPDATA", {});

    if (local.isNotEmpty())
        return juce::File(local).getChildFile("Kantus");

    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Kantus");
}

/** Path, size and write time of every capability file, folded to one string. */
juce::String capabilitiesSignature(const juce::File& root)
{
    juce::String signature;
    auto files = root.findChildFiles(juce::File::findFiles, true, "*.md");
    files.sort();

    for (const auto& file : files)
        signature << file.getRelativePathFrom(root) << '|' << juce::String(file.getSize()) << '|'
                  << juce::String(file.getLastModificationTime().toMilliseconds()) << '\n';

    return juce::String(signature.hashCode64());
}

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& object, const char* name, const juce::var& value)
{
    if (auto* dynamicObject = object.getDynamicObject())
        dynamicObject->setProperty(name, value);
}

juce::var makeStringArrayVar(const juce::StringArray& values)
{
    juce::Array<juce::var> items;

    for (const auto& value : values)
        items.add(value);

    return items;
}

juce::String stringProp(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name).toString();

    return {};
}

juce::var varProp(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name);

    return {};
}

/** The first non-empty of several spellings a bridge may use, so the client is tolerant. */
juce::String firstStringProp(const juce::var& object, std::initializer_list<const char*> names)
{
    for (const auto* name : names)
    {
        const auto value = stringProp(object, name).trim();

        if (value.isNotEmpty())
            return value;
    }

    return {};
}

#if JUCE_WINDOWS
// DPAPI through crypt32, loaded at run time so nothing else in the build has to link it.
// The blob layout matches DATA_BLOB exactly; <wincrypt.h> is not needed.
struct DpapiBlob {
    unsigned long cbData = 0;
    unsigned char* pbData = nullptr;
};

using DpapiProtectFn = int (WINAPI*) (DpapiBlob*, const wchar_t*, DpapiBlob*, void*, void*, unsigned long, DpapiBlob*);
using DpapiUnprotectFn = int (WINAPI*) (DpapiBlob*, wchar_t**, DpapiBlob*, void*, void*, unsigned long, DpapiBlob*);

struct DpapiApi {
    DpapiProtectFn protect = nullptr;
    DpapiUnprotectFn unprotect = nullptr;

    bool available() const noexcept { return protect != nullptr && unprotect != nullptr; }
};

const DpapiApi& dpapi()
{
    static const DpapiApi api = [] {
        DpapiApi found;

        if (auto* library = ::LoadLibraryW (L"crypt32.dll"))
        {
            found.protect = reinterpret_cast<DpapiProtectFn> (::GetProcAddress (library, "CryptProtectData"));
            found.unprotect = reinterpret_cast<DpapiUnprotectFn> (::GetProcAddress (library, "CryptUnprotectData"));
        }

        return found;
    }();

    return api;
}

constexpr unsigned long kCryptProtectUiForbidden = 0x1;
#endif

//==============================================================================
// A byte level reader for one HTTP response body, plain or chunked.
//==============================================================================
class NdjsonReader {
public:
    NdjsonReader (juce::StreamingSocket& socketToRead, std::string alreadyRead, bool chunkedMode)
        : socket (socketToRead), chunked (chunkedMode), raw (std::move (alreadyRead))
    {
        decode();
    }

    bool isEof() const noexcept { return eof; }

    /** 1 for a line, 0 when nothing arrived before the timeout, -1 at the end of the stream. */
    int readLine (juce::String& line, int timeoutMs)
    {
        const auto started = juce::Time::getMillisecondCounter();

        for (;;)
        {
            const auto newline = decoded.find ('\n');

            if (newline != std::string::npos)
            {
                auto text = juce::String::fromUTF8 (decoded.data(), static_cast<int> (newline));

                if (text.endsWithChar ('\r'))
                    text = text.dropLastCharacters (1);

                decoded.erase (0, newline + 1);
                line = text;
                return 1;
            }

            if (eof)
            {
                if (! decoded.empty())
                {
                    line = juce::String::fromUTF8 (decoded.data(), static_cast<int> (decoded.size()));
                    decoded.clear();
                    return 1;
                }

                return -1;
            }

            const auto spent = static_cast<int> (juce::Time::getMillisecondCounter() - started);

            if (spent >= timeoutMs)
                return 0;

            fill (juce::jmax (1, timeoutMs - spent));
            decode();
        }
    }

private:
    void fill (int timeoutMs)
    {
        if (! socket.waitUntilReady (true, timeoutMs))
        {
            if (! socket.isConnected())
                eof = true;

            return;
        }

        char buffer[8192];
        const int bytes = socket.read (buffer, static_cast<int> (sizeof (buffer)), false);

        if (bytes <= 0)
        {
            eof = true;
            return;
        }

        raw.append (buffer, static_cast<std::size_t> (bytes));
    }

    void decode()
    {
        if (! chunked)
        {
            decoded += raw;
            raw.clear();
            return;
        }

        for (;;)
        {
            switch (chunkState)
            {
                case ChunkState::size:
                {
                    const auto newline = raw.find ('\n');

                    if (newline == std::string::npos)
                        return;

                    auto sizeText = raw.substr (0, newline);
                    raw.erase (0, newline + 1);

                    if (! sizeText.empty() && sizeText.back() == '\r')
                        sizeText.pop_back();

                    const auto semicolon = sizeText.find (';');

                    if (semicolon != std::string::npos)
                        sizeText.erase (semicolon);

                    chunkRemaining = static_cast<std::size_t> (std::strtoul (sizeText.c_str(), nullptr, 16));

                    if (chunkRemaining == 0)
                    {
                        chunkState = ChunkState::done;
                        eof = true;
                        return;
                    }

                    chunkState = ChunkState::data;
                    break;
                }

                case ChunkState::data:
                {
                    if (raw.empty())
                        return;

                    const auto take = std::min (chunkRemaining, raw.size());
                    decoded.append (raw, 0, take);
                    raw.erase (0, take);
                    chunkRemaining -= take;

                    if (chunkRemaining == 0)
                        chunkState = ChunkState::crlf;

                    break;
                }

                case ChunkState::crlf:
                {
                    if (raw.empty())
                        return;

                    if (raw[0] == '\r' && raw.size() < 2)
                        return;

                    if (raw[0] == '\r')
                        raw.erase (0, 2);
                    else if (raw[0] == '\n')
                        raw.erase (0, 1);
                    else
                        raw.erase (0, 1);

                    chunkState = ChunkState::size;
                    break;
                }

                case ChunkState::done:
                    return;
            }
        }
    }

    enum class ChunkState { size, data, crlf, done };

    juce::StreamingSocket& socket;
    bool chunked = false;
    bool eof = false;
    ChunkState chunkState = ChunkState::size;
    std::size_t chunkRemaining = 0;
    std::string raw;
    std::string decoded;
};

bool writeChunkedLine (juce::StreamingSocket& socket, const juce::String& line)
{
    const auto payload = line + "\n";
    const auto payloadBytes = static_cast<int> (payload.getNumBytesAsUTF8());
    const auto frame = juce::String::formatted ("%x\r\n", payloadBytes) + payload + "\r\n";
    const auto frameBytes = static_cast<int> (frame.getNumBytesAsUTF8());

    return socket.write (frame.toRawUTF8(), frameBytes) == frameBytes;
}

/** Reads status and headers up to the blank line, handing back the bytes that follow it. */
bool readResponseHead (juce::StreamingSocket& socket,
                       int timeoutMs,
                       int& statusCode,
                       juce::String& headers,
                       std::string& leftover,
                       const std::function<bool()>& shouldStop)
{
    std::string received;
    const auto started = juce::Time::getMillisecondCounter();

    for (;;)
    {
        const auto boundary = received.find ("\r\n\r\n");

        if (boundary != std::string::npos)
        {
            headers = juce::String::fromUTF8 (received.data(), static_cast<int> (boundary));
            leftover = received.substr (boundary + 4);
            break;
        }

        if (shouldStop())
            return false;

        if (static_cast<int> (juce::Time::getMillisecondCounter() - started) >= timeoutMs)
            return false;

        if (! socket.waitUntilReady (true, 100))
        {
            if (! socket.isConnected())
                return false;

            continue;
        }

        char buffer[4096];
        const int bytes = socket.read (buffer, static_cast<int> (sizeof (buffer)), false);

        if (bytes <= 0)
            return false;

        received.append (buffer, static_cast<std::size_t> (bytes));

        if (received.size() > 65536)
            return false;
    }

    const auto statusLine = headers.upToFirstOccurrenceOf ("\r\n", false, false);
    const auto afterProtocol = statusLine.fromFirstOccurrenceOf (" ", false, false);
    statusCode = afterProtocol.upToFirstOccurrenceOf (" ", false, false).getIntValue();
    return statusCode > 0;
}

juce::String headerValue (const juce::String& headers, const char* name)
{
    juce::StringArray lines;
    lines.addLines (headers);

    for (const auto& line : lines)
    {
        const int colon = line.indexOfChar (':');

        if (colon <= 0)
            continue;

        if (line.substring (0, colon).trim().equalsIgnoreCase (name))
            return line.substring (colon + 1).trim();
    }

    return {};
}

} // namespace

//==============================================================================
// AgentBridgeConfig
//==============================================================================

juce::File AgentBridgeConfig::getConfigFile()
{
    return kantusLocalAppDataDir().getChildFile ("agent_bridge.json");
}

AgentBridgeConfig AgentBridgeConfig::load()
{
    AgentBridgeConfig config;
    const auto file = getConfigFile();

    if (! file.existsAsFile())
        return config;

    juce::var parsed;
    const auto result = juce::JSON::parse (file.loadFileAsString(), parsed);

    if (result.failed() || ! parsed.isObject())
        return config;

    if (auto* dynamicObject = parsed.getDynamicObject())
    {
        config.enabled = static_cast<bool> (dynamicObject->getProperty ("enabled"));
        config.host = dynamicObject->getProperty ("host").toString().trim();
        config.port = static_cast<int> (dynamicObject->getProperty ("port"));
        config.tokenEnv = dynamicObject->getProperty ("tokenEnv").toString().trim();
        config.encryptedTokenDpapiBase64 = dynamicObject->getProperty ("encryptedTokenDpapiBase64").toString().trim();
    }

    if (config.host.isEmpty())
        config.host = "127.0.0.1";

    if (config.port <= 0 || config.port > 65535)
        config.port = 3721;

    if (config.tokenEnv.isEmpty())
        config.tokenEnv = kDefaultTokenEnv;

    return config;
}

bool AgentBridgeConfig::save (juce::String* error) const
{
    auto object = makeObject();
    setProp (object, "enabled", enabled);
    setProp (object, "host", host.trim());
    setProp (object, "port", juce::jlimit (1, 65535, port));
    setProp (object, "tokenEnv", tokenEnv.trim().isEmpty() ? juce::String (kDefaultTokenEnv) : tokenEnv.trim());
    setProp (object, "encryptedTokenDpapiBase64", encryptedTokenDpapiBase64.trim());

    const auto file = getConfigFile();
    const auto parent = file.getParentDirectory();

    if (! parent.createDirectory().wasOk())
    {
        if (error != nullptr)
            *error = "Could not create " + parent.getFullPathName() + ".";

        return false;
    }

    if (! file.replaceWithText (juce::JSON::toString (object, true)))
    {
        if (error != nullptr)
            *error = "Could not write " + file.getFullPathName() + ".";

        return false;
    }

    if (error != nullptr)
        error->clear();

    return true;
}

//==============================================================================
// DPAPI helpers
//==============================================================================

juce::String AgentBridgeClient::encryptTokenForStorage (const juce::String& plaintext, juce::String* error)
{
    if (error != nullptr)
        error->clear();

    const auto trimmed = plaintext.trim();

    if (trimmed.isEmpty())
    {
        if (error != nullptr)
            *error = "Nothing to encrypt.";

        return {};
    }

   #if JUCE_WINDOWS
    if (! dpapi().available())
    {
        if (error != nullptr)
            *error = "Windows DPAPI is not available on this machine.";

        return {};
    }

    DpapiBlob input { static_cast<unsigned long> (trimmed.getNumBytesAsUTF8()),
                      reinterpret_cast<unsigned char*> (const_cast<char*> (trimmed.toRawUTF8())) };
    DpapiBlob output {};

    if (dpapi().protect (&input, L"Kantus agent bridge token", nullptr, nullptr, nullptr,
                         kCryptProtectUiForbidden, &output) == 0)
    {
        if (error != nullptr)
            *error = "DPAPI could not encrypt the token.";

        return {};
    }

    const juce::MemoryBlock cipher (output.pbData, static_cast<std::size_t> (output.cbData));
    ::LocalFree (output.pbData);
    return juce::Base64::toBase64 (cipher.getData(), cipher.getSize());
   #else
    if (error != nullptr)
        *error = "DPAPI is only available on Windows.";

    return {};
   #endif
}

juce::String AgentBridgeClient::decryptStoredToken (const juce::String& base64Ciphertext, juce::String* error)
{
    if (error != nullptr)
        error->clear();

    const auto ciphertext = base64Ciphertext.trim();

    if (ciphertext.isEmpty())
        return {};

    juce::MemoryOutputStream decoded;

    if (! juce::Base64::convertFromBase64 (decoded, ciphertext))
    {
        if (error != nullptr)
            *error = "The stored token is not valid base64.";

        return {};
    }

   #if JUCE_WINDOWS
    if (! dpapi().available())
    {
        if (error != nullptr)
            *error = "Windows DPAPI is not available on this machine.";

        return {};
    }

    DpapiBlob input { static_cast<unsigned long> (decoded.getDataSize()),
                      static_cast<unsigned char*> (const_cast<void*> (decoded.getData())) };
    DpapiBlob output {};

    if (dpapi().unprotect (&input, nullptr, nullptr, nullptr, nullptr,
                           kCryptProtectUiForbidden, &output) == 0)
    {
        if (error != nullptr)
            *error = "DPAPI could not decrypt the stored token.";

        return {};
    }

    const auto plaintext = juce::String::fromUTF8 (reinterpret_cast<const char*> (output.pbData),
                                                  static_cast<int> (output.cbData));
    ::LocalFree (output.pbData);
    return plaintext.trim();
   #else
    if (error != nullptr)
        *error = "DPAPI is only available on Windows.";

    return {};
   #endif
}

juce::String AgentBridgeClient::tokenFromEnvironment (const AgentBridgeConfig& config)
{
    auto name = config.tokenEnv.trim();

    if (name.isEmpty())
        name = kDefaultTokenEnv;

    return juce::SystemStats::getEnvironmentVariable (name, {}).trim();
}

juce::String AgentBridgeClient::resolveToken (const AgentBridgeConfig& config, juce::String* error)
{
    const auto fromEnvironment = tokenFromEnvironment (config);

    if (fromEnvironment.isNotEmpty())
        return fromEnvironment;

    const auto stored = config.encryptedTokenDpapiBase64.trim();

    if (stored.isNotEmpty())
    {
        juce::String decryptError;
        const auto plaintext = decryptStoredToken (stored, &decryptError);

        if (plaintext.isNotEmpty())
            return plaintext;

        if (error != nullptr && decryptError.isNotEmpty())
            *error = decryptError;

        return {};
    }

    if (error != nullptr)
        *error = "No bearer token configured.";

    return {};
}

bool AgentBridgeClient::hasResolvableToken (const AgentBridgeConfig& config)
{
    return resolveToken (config, nullptr).isNotEmpty();
}

//==============================================================================
// AgentBridgeClient
//==============================================================================

struct AgentBridgeClient::EventQueue {
    juce::CriticalSection lock;
    std::vector<AgentBridgeEvent> items;
    std::atomic<bool> scheduled { false };
};

struct AgentBridgeClient::SessionBuffer {
    juce::StreamingSocket socket;
    std::unique_ptr<NdjsonReader> reader;
};

/** Sends the short HTTP posts (mode, rpc results, capability sync) off the session thread, so a
    slow POST never stops the NDJSON stream from being read or answered. */
class AgentBridgeClient::PostWorker final : public juce::Thread {
public:
    explicit PostWorker (AgentBridgeClient& ownerToUse)
        : juce::Thread ("Kantus Agent Bridge POST"), owner (ownerToUse)
    {
    }

    void wake() { wakeEvent.signal(); }

    void run() override
    {
        while (! threadShouldExit())
        {
            wakeEvent.wait (250);

            if (threadShouldExit())
                break;

            if (! owner.isConnected())
                continue;

            AgentBridgeConfig config;

            {
                const juce::ScopedLock sl (owner.configLock);
                config = owner.activeConfig;
            }

            owner.flushPostQueue (config);
        }
    }

private:
    AgentBridgeClient& owner;
    juce::WaitableEvent wakeEvent;
};

AgentBridgeClient::AgentBridgeClient()
    : juce::Thread ("Kantus Agent Bridge")
{
    events = std::make_shared<EventQueue>();
    alive = std::make_shared<std::atomic<bool>> (true);
    postWorker = std::make_unique<PostWorker> (*this);
}

AgentBridgeClient::~AgentBridgeClient()
{
    alive->store (false);
    disconnect();
    events->scheduled.store (false);
}

double AgentBridgeClient::nowMs()
{
    return juce::Time::getMillisecondCounterHiRes();
}

void AgentBridgeClient::setEventCallback (EventCallback callback)
{
    const juce::ScopedLock sl (callbackLock);
    eventCallback = std::move (callback);
}

void AgentBridgeClient::setToolHandler (ToolHandler handler)
{
    const juce::ScopedLock sl (callbackLock);
    toolHandler = std::move (handler);
}

void AgentBridgeClient::connect (const AgentBridgeConfig& config)
{
    disconnect();

    {
        const juce::ScopedLock sl (configLock);
        activeConfig = config;
        lastSyncedCapSignature.clear();
    }

    capabilitiesSyncDisabled.store (false);

    {
        const juce::ScopedLock sl (stateLock);
        lastError.clear();
        statusWord = "Ready";
    }

    if (! config.enabled)
    {
        rememberError ("The agent bridge is switched off.");
        return;
    }

    juce::String tokenError;
    const auto token = resolveToken (config, &tokenError);

    if (token.isEmpty())
    {
        rememberError (tokenError.isNotEmpty() ? tokenError : juce::String ("No bearer token configured."));
        return;
    }

    setConnected (false, "Offline");
    startThread (juce::Thread::Priority::normal);
    postWorker->startThread (juce::Thread::Priority::normal);
}

void AgentBridgeClient::disconnect()
{
    signalThreadShouldExit();

    if (postWorker != nullptr)
    {
        postWorker->signalThreadShouldExit();
        postWorker->wake();
    }

    {
        const juce::ScopedLock sl (socketLock);

        if (sessionBuffer != nullptr)
            sessionBuffer->socket.close();
    }

    stopThread (3000);

    if (postWorker != nullptr)
        postWorker->stopThread (4000);

    {
        const juce::ScopedLock sl (socketLock);
        sessionBuffer.reset();
    }

    {
        const juce::ScopedLock sl (outboundLock);
        sessionLines.clear();
        pendingPosts.clear();
    }

    endTurnState();
    setConnected (false, "Offline");
}

bool AgentBridgeClient::isConnected() const noexcept
{
    return connected.load (std::memory_order_acquire);
}

void AgentBridgeClient::setCapabilitiesDirectory (const juce::File& root)
{
    const juce::ScopedLock sl (configLock);
    capabilitiesDir = root;
}

juce::var AgentBridgeClient::buildCapabilitiesSyncPayload (const juce::File& root, bool full)
{
    auto body = makeObject();
    juce::Array<juce::var> entries;
    juce::int64 totalBytes = 0;

    if (root.isDirectory())
    {
        auto files = root.findChildFiles (juce::File::findFiles, true, "*.md");
        files.sort();

        for (const auto& file : files)
        {
            const auto rel = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');
            if (rel.isEmpty() || rel.startsWith ("/") || rel.contains (".."))
                continue;

            const auto text = file.loadFileAsString();
            const auto bytes = static_cast<juce::int64> (text.getNumBytesAsUTF8());

            if (totalBytes + bytes > kMaxCapabilitiesSyncBytes)
                continue;

            totalBytes += bytes;

            auto entry = makeObject();
            setProp (entry, "path", rel);
            setProp (entry, "text", text);
            entries.add (entry);
        }
    }

    setProp (body, "entries", juce::var (entries));
    setProp (body, "full", full);
    return body;
}

std::vector<juce::var> AgentBridgeClient::buildCapabilitiesSyncBatches (const juce::File& root,
                                                                        bool full,
                                                                        juce::int64 maxBatchBytes,
                                                                        int maxFilesPerBatch)
{
    std::vector<juce::var> batches;
    juce::Array<juce::var> entries;
    juce::int64 batchBytes = 0;
    juce::int64 totalBytes = 0;
    const int fileLimit = juce::jmax (1, maxFilesPerBatch);

    const auto flushBatch = [&] {
        auto body = makeObject();
        setProp (body, "entries", juce::var (entries));
        setProp (body, "full", full && batches.empty());
        batches.push_back (body);
        entries.clear();
        batchBytes = 0;
    };

    if (root.isDirectory())
    {
        auto files = root.findChildFiles (juce::File::findFiles, true, "*.md");
        files.sort();

        for (const auto& file : files)
        {
            const auto rel = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');
            if (rel.isEmpty() || rel.startsWith ("/") || rel.contains (".."))
                continue;

            const auto text = file.loadFileAsString();
            const auto bytes = static_cast<juce::int64> (text.getNumBytesAsUTF8());

            if (totalBytes + bytes > kMaxCapabilitiesSyncBytes)
                continue;

            if (! entries.isEmpty() && (batchBytes + bytes > maxBatchBytes || entries.size() >= fileLimit))
                flushBatch();

            totalBytes += bytes;
            batchBytes += bytes;

            auto entry = makeObject();
            setProp (entry, "path", rel);
            setProp (entry, "text", text);
            entries.add (entry);
        }
    }

    if (! entries.isEmpty() || batches.empty())
        flushBatch();

    return batches;
}

void AgentBridgeClient::syncCapabilitiesDirectory (bool full)
{
    if (capabilitiesSyncDisabled.load (std::memory_order_acquire))
        return;

    juce::File root;
    {
        const juce::ScopedLock sl (configLock);
        root = capabilitiesDir;
    }

    if (! root.isDirectory())
        return;

    // A full sync of an unchanged tree is skipped inside one session. A new session always
    // syncs again, because the bridge may have restarted and lost the files.
    if (full)
    {
        const auto signature = capabilitiesSignature (root);
        const juce::ScopedLock sl (configLock);

        if (signature == lastSyncedCapSignature)
            return;

        lastSyncedCapSignature = signature;
    }

    for (const auto& batch : buildCapabilitiesSyncBatches (root, full))
        queuePost ("/kantus/capabilities-sync", batch);
}

juce::String AgentBridgeClient::getEntityName() const
{
    const juce::ScopedLock sl (stateLock);
    return entityName.trim().isEmpty() ? juce::String ("Agent") : entityName;
}

juce::String AgentBridgeClient::getStatusLine() const
{
    if (! isConnected())
        return "Offline";

    if (turnRunning.load (std::memory_order_acquire))
        return "Thinking...";

    juce::String word;

    {
        const juce::ScopedLock sl (stateLock);
        word = statusWord.trim();
    }

    if (word.isEmpty())
        word = "Ready";

    return shortMachineName() + juce::String::fromUTF8 (" \xc2\xb7 ") + word;
}

juce::String AgentBridgeClient::getLastError() const
{
    const juce::ScopedLock sl (stateLock);
    return lastError;
}

void AgentBridgeClient::rememberError (const juce::String& error)
{
    {
        const juce::ScopedLock sl (stateLock);
        lastError = error;
    }

    if (error.isNotEmpty())
    {
        AgentBridgeEvent event;
        event.kind = "error";
        event.text = error;
        event.entityName = getEntityName();
        pushEvent (std::move (event));
    }
}

void AgentBridgeClient::rememberWarning (const juce::String& warning)
{
    {
        const juce::ScopedLock sl (stateLock);
        lastError = warning;
    }

    if (warning.isEmpty())
        return;

    AgentBridgeEvent event;
    event.kind = "warning";
    event.isWarning = true;
    event.text = warning;
    event.entityName = getEntityName();
    pushEvent (std::move (event));
}

void AgentBridgeClient::noteStatus (const juce::String& status)
{
    const juce::ScopedLock sl (stateLock);
    statusWord = status;
}

void AgentBridgeClient::setConnected (bool nowConnected, const juce::String& status)
{
    noteStatus (status);

    const bool was = connected.exchange (nowConnected, std::memory_order_acq_rel);

    if (was == nowConnected)
        return;

    AgentBridgeEvent event;
    event.kind = nowConnected ? "connected" : "disconnected";
    event.text = getStatusLine();
    event.entityName = getEntityName();
    pushEvent (std::move (event));
}

void AgentBridgeClient::pushEvent (AgentBridgeEvent event)
{
    if (! alive->load())
        return;

    {
        const juce::ScopedLock sl (events->lock);
        events->items.push_back (std::move (event));
    }

    if (events->scheduled.exchange (true))
        return;

    const auto queue = events;
    const auto aliveFlag = alive;

    juce::MessageManager::callAsync ([this, queue, aliveFlag] {
        queue->scheduled.store (false);

        if (aliveFlag->load())
            postEvents();
    });
}

void AgentBridgeClient::postEvents()
{
    std::vector<AgentBridgeEvent> pending;

    {
        const juce::ScopedLock sl (events->lock);
        pending.swap (events->items);
    }

    if (pending.empty())
        return;

    EventCallback callback;

    {
        const juce::ScopedLock sl (callbackLock);
        callback = eventCallback;
    }

    if (callback == nullptr)
        return;

    for (const auto& event : pending)
        callback (event);
}

void AgentBridgeClient::queueSessionLine (const juce::String& line)
{
    if (line.trim().isEmpty())
        return;

    const juce::ScopedLock sl (outboundLock);
    sessionLines.push_back (line);
}

void AgentBridgeClient::queuePost (const juce::String& path, const juce::var& payload)
{
    {
        const juce::ScopedLock sl (outboundLock);
        pendingPosts.emplace_back (path, payload);
    }

    if (postWorker != nullptr)
        postWorker->wake();
}

//==============================================================================
// Turn state
//==============================================================================

bool AgentBridgeClient::isReadOnlyBridgeOp (const juce::String& op)
{
    if (op == "ui.screenshot" || op == "ui.highlight" || op == "ui.clearHighlight"
        || op.startsWith ("kantus_cap"))
        return true;

    for (const auto& spec : CommandService::specs())
        if (spec.id == op)
            return spec.safetyClass == "read";

    return false;
}

void AgentBridgeClient::endTurnState()
{
    turnRunning.store (false, std::memory_order_release);
    turnStartedAtMs.store (0.0);

    const juce::ScopedLock sl (stateLock);
    activeTurnId.clear();
}

double AgentBridgeClient::getActiveTurnElapsedSeconds() const noexcept
{
    if (! turnRunning.load (std::memory_order_acquire))
        return 0.0;

    return juce::jmax (0.0, (nowMs() - turnStartedAtMs.load()) / 1000.0);
}

juce::String AgentBridgeClient::getCurrentMode() const
{
    const juce::ScopedLock sl (stateLock);
    return currentMode;
}

bool AgentBridgeClient::checkTurnTimeout (double now)
{
    if (! turnRunning.load (std::memory_order_acquire))
        return false;

    if (now - lastTurnActivityMs.load() < kTurnIdleTimeoutMs)
        return false;

    juce::String timedOutTurn;

    {
        const juce::ScopedLock sl (stateLock);
        timedOutTurn = activeTurnId;
        lastTimedOutTurnId = timedOutTurn;
    }

    endTurnState();
    noteStatus ("Ready");

    auto raw = makeObject();
    setProp (raw, "timeout", true);

    AgentBridgeEvent event;
    event.kind = "error";
    event.entityName = getEntityName();
    event.turnId = timedOutTurn;
    event.text = "No reply from " + getEntityName() + " after "
                 + juce::String (juce::roundToInt (kTurnIdleTimeoutMs / 1000.0))
                 + " s. Click Retry to resend.";
    event.raw = raw;
    pushEvent (std::move (event));
    return true;
}

bool AgentBridgeClient::checkTurnTimeoutForTest (double now)
{
    return checkTurnTimeout (now);
}

void AgentBridgeClient::simulateDisconnectForTest()
{
    endTurnState();
    setConnected (false, "Offline");
}

//==============================================================================
// Outbound calls
//==============================================================================

void AgentBridgeClient::sendUserMessage (const juce::String& text, const juce::StringArray& contextChips)
{
    const auto trimmed = text.trim();

    if (trimmed.isEmpty())
        return;

    const auto turnId = "turn-" + juce::String (++turnSequence);

    auto message = makeObject();
    setProp (message, "type", "chat");
    setProp (message, "turnId", turnId);
    setProp (message, "text", trimmed);

    if (! contextChips.isEmpty())
        setProp (message, "context", makeStringArrayVar (contextChips));

    queueSessionLine (juce::JSON::toString (message, false));

    {
        const juce::ScopedLock sl (stateLock);
        activeTurnId = turnId;
    }

    const auto now = nowMs();
    turnStartedAtMs.store (now);
    lastTurnActivityMs.store (now);
    turnRunning.store (true, std::memory_order_release);
    noteStatus ("Thinking...");
}

void AgentBridgeClient::sendStop()
{
    {
        const juce::ScopedLock sl (stateLock);
        currentMode = "STOP";
    }

    auto stop = makeObject();
    setProp (stop, "type", "stop");
    queueSessionLine (juce::JSON::toString (stop, false));
    queuePost ("/kantus/stop", stop);
    endTurnState();
    noteStatus ("Ready");
}

void AgentBridgeClient::cancelTurn()
{
    juce::String turnId;

    {
        const juce::ScopedLock sl (stateLock);
        turnId = activeTurnId;
    }

    auto cancel = makeObject();
    setProp (cancel, "type", "cancel");

    if (turnId.isNotEmpty())
        setProp (cancel, "turnId", turnId);

    queueSessionLine (juce::JSON::toString (cancel, false));

    auto post = makeObject();
    setProp (post, "type", "cancel");
    setProp (post, "mode", getCurrentMode());

    if (turnId.isNotEmpty())
        setProp (post, "turnId", turnId);

    queuePost ("/kantus/stop", post);

    // The RO or RW mode is deliberately left alone; only the running turn ends.
    endTurnState();
    noteStatus ("Ready");
}

void AgentBridgeClient::sendMode (const juce::String& mode)
{
    const auto clean = mode.trim().isEmpty() ? juce::String ("RO") : mode.trim();
    {
        const juce::ScopedLock sl (stateLock);
        currentMode = clean;
    }

    auto message = makeObject();
    setProp (message, "type", "mode");
    setProp (message, "mode", clean);
    queuePost ("/kantus/mode", message);
}

void AgentBridgeClient::sendAskAnswer (const juce::String& askId, const juce::String& answer)
{
    auto message = makeObject();
    setProp (message, "type", "ask_answer");
    setProp (message, "askId", askId);
    setProp (message, "answer", answer);
    queueSessionLine (juce::JSON::toString (message, false));
}

void AgentBridgeClient::sendToolResult (const juce::String& callId, const juce::var& result)
{
    auto message = makeObject();
    setProp (message, "callId", callId);
    setProp (message, "result", result);
    queuePost ("/kantus/rpc-result", message);
}

void AgentBridgeClient::sendTransportEvent (const juce::String& json)
{
    auto message = makeObject();
    setProp (message, "type", "transport");

    juce::var parsed;
    const auto parseResult = juce::JSON::parse (json, parsed);
    setProp (message, "payload", parseResult.failed() ? juce::var (json) : parsed);

    queuePost ("/kantus/event", message);
}

//==============================================================================
// Inbound lines
//==============================================================================

void AgentBridgeClient::dispatchToolRequest (const juce::String& callId,
                                             const juce::String& op,
                                             const juce::var& args)
{
    ToolHandler handler;

    {
        const juce::ScopedLock sl (callbackLock);
        handler = toolHandler;
    }

    if (handler == nullptr)
    {
        sendToolResult (callId, juce::var());
        return;
    }

    const auto aliveFlag = alive;

    juce::MessageManager::callAsync ([this, aliveFlag, handler, callId, op, args] {
        if (! aliveFlag->load())
            return;

        const auto result = handler (op, args);

        if (turnRunning.load (std::memory_order_acquire))
            lastTurnActivityMs.store (nowMs());

        // Show every local tool call in the stream, including the ones the authority refused.
        const auto status = stringProp (result, "status");
        const auto errorCode = stringProp (result, "errorCode");
        const auto errorMessage = stringProp (result, "errorMessage");

        AgentBridgeEvent event;
        event.kind = "tool";
        event.entityName = getEntityName();
        event.toolName = op;
        event.blocked = status == "rejected.mode";

        if (event.blocked)
            event.toolSummary = errorCode == "studio_stopped" ? "Blocked (Stopped)" : "Blocked (Read Only)";
        else if (status.startsWith ("rejected") || status == "runtime" || errorCode.isNotEmpty())
            event.toolSummary = "Failed: " + (errorMessage.isNotEmpty() ? errorMessage : errorCode).substring (0, 80);
        else
            event.toolSummary = "done";

        auto raw = makeObject();
        setProp (raw, "local", true);
        event.raw = raw;
        pushEvent (std::move (event));

        sendToolResult (callId, result);
    });
}

void AgentBridgeClient::handleLine (const juce::String& line)
{
    if (line.trim().isEmpty())
        return;

    juce::var parsed;
    const auto result = juce::JSON::parse (line, parsed);

    if (result.failed() || ! parsed.isObject())
    {
        rememberError ("The agent bridge sent a line that is not a JSON object.");
        return;
    }

    auto type = firstStringProp (parsed, { "type", "kind" });

    if (type.isEmpty())
        type = "status";

    type = type.toLowerCase();

    // Any frame from the bridge proves it is alive, so it restarts the idle watchdog.
    if (turnRunning.load (std::memory_order_acquire))
        lastTurnActivityMs.store (nowMs());

    if (type == "handshake" || type == "hello")
    {
        auto name = firstStringProp (parsed, { "entityName", "name", "agent" });

        {
            const juce::ScopedLock sl (stateLock);
            entityName = name.trim().isEmpty() ? juce::String ("Agent") : name.trim();
        }

        noteStatus ("Ready");

        AgentBridgeEvent event;
        event.kind = "handshake";
        event.entityName = getEntityName();
        event.text = firstStringProp (parsed, { "greeting", "text" });
        event.raw = parsed;
        pushEvent (std::move (event));
        return;
    }

    if (type == "connected")
    {
        setConnected (true, "Ready");
        return;
    }

    if (type == "disconnected" || type == "bye")
    {
        setConnected (false, "Offline");
        return;
    }

    if (type == "chat" || type == "message" || type == "reply" || type == "assistant")
    {
        const auto incomingTurnId = firstStringProp (parsed, { "turnId", "inReplyTo" });
        bool proactive = static_cast<bool> (varProp (parsed, "proactive"));

        {
            const juce::ScopedLock sl (stateLock);
            const bool lateReply = incomingTurnId.isNotEmpty() && incomingTurnId == lastTimedOutTurnId;

            if (! lateReply)
            {
                if (! turnRunning.load (std::memory_order_acquire))
                    proactive = true;
                else if (incomingTurnId.isNotEmpty() && activeTurnId.isNotEmpty() && incomingTurnId != activeTurnId)
                    proactive = true;
            }
        }

        if (! proactive)
        {
            endTurnState();
            noteStatus ("Ready");
        }

        AgentBridgeEvent event;
        event.kind = "chat";
        event.entityName = firstStringProp (parsed, { "entityName" });
        event.text = firstStringProp (parsed, { "text", "message", "content" });
        event.turnId = incomingTurnId;
        event.isProactive = proactive;
        event.raw = parsed;
        pushEvent (std::move (event));
        return;
    }

    if (type == "delta" || type == "token" || type == "stream")
    {
        if (! turnRunning.exchange (true, std::memory_order_acq_rel))
        {
            const auto now = nowMs();
            turnStartedAtMs.store (now);
            lastTurnActivityMs.store (now);
        }

        noteStatus ("Thinking...");

        AgentBridgeEvent event;
        event.kind = "delta";
        event.entityName = firstStringProp (parsed, { "entityName" });
        event.text = firstStringProp (parsed, { "text", "delta", "token" });
        event.raw = parsed;
        pushEvent (std::move (event));
        return;
    }

    if (type == "tool" || type == "tool_call" || type == "action")
    {
        AgentBridgeEvent event;
        event.kind = "tool";
        event.entityName = firstStringProp (parsed, { "entityName" });
        event.toolName = firstStringProp (parsed, { "name", "tool", "toolName" });
        event.toolSummary = firstStringProp (parsed, { "summary", "label", "detail" });
        event.text = firstStringProp (parsed, { "state", "text" });
        event.raw = parsed;
        pushEvent (std::move (event));
        return;
    }

    if (type == "ask" || type == "permission" || type == "question")
    {
        AgentBridgeEvent event;
        event.kind = "ask";
        event.entityName = firstStringProp (parsed, { "entityName" });
        event.text = firstStringProp (parsed, { "prompt", "text", "question" });
        event.askId = firstStringProp (parsed, { "askId", "id" });

        if (const auto options = varProp (parsed, "options"); options.isArray())
            for (const auto& option : *options.getArray())
                event.options.add (option.toString());

        event.raw = parsed;
        pushEvent (std::move (event));
        return;
    }

    if (type == "status" || type == "state" || type == "turn" || type == "done" || type == "turn_end")
    {
        const auto state = firstStringProp (parsed, { "state", "status", "text" }).toLowerCase();
        const bool working = state == "thinking" || state == "working" || state == "running"
                             || state == "busy" || state == "streaming";

        turnRunning.store (working, std::memory_order_release);

        if (working)
        {
            if (turnStartedAtMs.load (std::memory_order_acquire) <= 0.0)
            {
                const auto now = nowMs();
                turnStartedAtMs.store (now, std::memory_order_release);
                lastTurnActivityMs.store (now, std::memory_order_release);
            }

            noteStatus ("Thinking...");
        }
        else
        {
            endTurnState();
            noteStatus (state.isEmpty() || state == "idle" || state == "ready" ? juce::String ("Ready")
                                                                              : state);
        }

        AgentBridgeEvent event;
        event.kind = "status";
        event.entityName = firstStringProp (parsed, { "entityName" });
        event.text = state;
        event.raw = parsed;
        pushEvent (std::move (event));
        return;
    }

    if (type == "error" || type == "failed")
    {
        endTurnState();
        const auto message = firstStringProp (parsed, { "message", "text", "error" });
        rememberError (message.isNotEmpty() ? message : juce::String ("The agent bridge reported an error."));
        return;
    }

    if (type == "rpc" || type == "call" || type == "tool_request" || type == "invoke")
    {
        const auto callId = firstStringProp (parsed, { "callId", "id", "requestId" });
        const auto op = firstStringProp (parsed, { "op", "method", "command" });
        dispatchToolRequest (callId, op, varProp (parsed, "args"));
        return;
    }

    AgentBridgeEvent event;
    event.kind = "status";
    event.entityName = firstStringProp (parsed, { "entityName" });
    event.text = type;
    event.raw = parsed;
    pushEvent (std::move (event));
}

void AgentBridgeClient::injectLineForTest (const juce::String& ndjsonLine)
{
    handleLine (ndjsonLine);
}

//==============================================================================
// Worker
//==============================================================================

bool AgentBridgeClient::openSession (const AgentBridgeConfig& config, int& httpStatus)
{
    httpStatus = 0;

    juce::String tokenError;
    const auto token = resolveToken (config, &tokenError);

    if (token.isEmpty())
    {
        rememberError (tokenError.isNotEmpty() ? tokenError : juce::String ("No bearer token configured."));
        return false;
    }

    auto buffer = std::make_shared<SessionBuffer>();

    if (! buffer->socket.connect (config.host, config.port, kConnectTimeoutMs))
    {
        rememberError ("Could not reach the agent bridge at " + config.host + ":"
                       + juce::String (config.port) + ".");
        return false;
    }

    const auto head = "POST " + juce::String (kSessionPath) + " HTTP/1.1\r\n"
                      "Host: " + config.host + ":" + juce::String (config.port) + "\r\n"
                      "Authorization: Bearer " + token + "\r\n"
                      "Content-Type: application/x-ndjson\r\n"
                      "Accept: application/x-ndjson\r\n"
                      "Transfer-Encoding: chunked\r\n"
                      "User-Agent: Kantus Composer\r\n"
                      "\r\n";

    if (buffer->socket.write (head.toRawUTF8(), static_cast<int> (head.getNumBytesAsUTF8()))
        != static_cast<int> (head.getNumBytesAsUTF8()))
    {
        rememberError ("The agent bridge closed the session while it was opening.");
        return false;
    }

    auto hello = makeObject();
    setProp (hello, "type", "hello");
    setProp (hello, "client", "kantus");
    setProp (hello, "protocol", 1);
    setProp (hello, "entityName", getEntityName());

    if (! writeChunkedLine (buffer->socket, juce::JSON::toString (hello, false)))
    {
        rememberError ("The agent bridge closed the session while it was opening.");
        return false;
    }

    juce::String headers;
    std::string leftover;

    if (! readResponseHead (buffer->socket, 8000, httpStatus, headers, leftover, [this] { return threadShouldExit(); }))
    {
        rememberError ("The agent bridge did not answer the session request.");
        return false;
    }

    if (httpStatus == 401 || httpStatus == 403)
    {
        rememberError ("The agent bridge rejected the bearer token.");
        return false;
    }

    if (httpStatus < 200 || httpStatus >= 300)
    {
        rememberError ("The agent bridge answered " + juce::String (httpStatus) + " for the session.");
        return false;
    }

    buffer->reader = std::make_unique<NdjsonReader> (
        buffer->socket,
        std::move (leftover),
        headerValue (headers, "Transfer-Encoding").containsIgnoreCase ("chunked"));

    {
        const juce::ScopedLock sl (socketLock);
        sessionBuffer = buffer;
    }

    return true;
}

void AgentBridgeClient::pumpSession (const AgentBridgeConfig& config)
{
    juce::ignoreUnused (config);
    std::shared_ptr<SessionBuffer> buffer;

    {
        const juce::ScopedLock sl (socketLock);
        buffer = sessionBuffer;
    }

    if (buffer == nullptr || buffer->reader == nullptr)
        return;

    while (! threadShouldExit())
    {
        if (! flushSessionQueue())
        {
            rememberError ("The agent bridge stopped accepting the session stream.");
            break;
        }

        checkTurnTimeout (nowMs());

        juce::String line;
        const int got = buffer->reader->readLine (line, kReadPollMs);

        if (got < 0)
            break;

        if (got > 0 && line.trim().isNotEmpty())
            handleLine (line);
    }
}

bool AgentBridgeClient::flushSessionQueue()
{
    std::vector<juce::String> lines;

    {
        const juce::ScopedLock sl (outboundLock);
        lines.swap (sessionLines);
    }

    if (lines.empty())
        return true;

    std::shared_ptr<SessionBuffer> buffer;

    {
        const juce::ScopedLock sl (socketLock);
        buffer = sessionBuffer;
    }

    if (buffer == nullptr)
    {
        const juce::ScopedLock sl (outboundLock);
        sessionLines.insert (sessionLines.begin(), lines.begin(), lines.end());
        return false;
    }

    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        if (! writeChunkedLine (buffer->socket, lines[i]))
        {
            const juce::ScopedLock sl (outboundLock);
            sessionLines.insert (sessionLines.begin(),
                                 lines.begin() + static_cast<std::ptrdiff_t> (i),
                                 lines.end());
            return false;
        }
    }

    return true;
}

void AgentBridgeClient::flushPostQueue (const AgentBridgeConfig& config)
{
    std::vector<std::pair<juce::String, juce::var>> posts;

    {
        const juce::ScopedLock sl (outboundLock);
        posts.swap (pendingPosts);
    }

    if (posts.empty())
        return;

    const auto token = resolveToken (config, nullptr);
    const auto base = "http://" + config.host + ":" + juce::String (config.port);

    for (const auto& post : posts)
    {
        if (threadShouldExit())
            return;

        if (post.first == kCapabilitiesSyncPath
            && capabilitiesSyncDisabled.load (std::memory_order_acquire))
            continue;

        const auto url = juce::URL (base + post.first).withPOSTData (juce::JSON::toString (post.second, false));
        int status = 0;

        const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                                 .withExtraHeaders ("Authorization: Bearer " + token + "\r\n"
                                                    "Content-Type: application/json\r\n")
                                 .withConnectionTimeoutMs (kPostTimeoutMs)
                                 .withNumRedirectsToFollow (0)
                                 .withStatusCode (&status);

        auto stream = url.createInputStream (options);

        if (stream == nullptr)
        {
            rememberError ("The agent bridge did not answer " + post.first + ".");
            continue;
        }

        const auto body = stream->readEntireStreamAsString()
                              .trim()
                              .replace ("\r", " ")
                              .replace ("\n", " ")
                              .substring (0, 180);

        if (status >= 400)
        {
            if (post.first == kCapabilitiesSyncPath && (status == 400 || status == 404 || status == 413))
            {
                if (! capabilitiesSyncDisabled.exchange (true, std::memory_order_acq_rel))
                {
                    rememberWarning ("Capabilities sync paused (HTTP " + juce::String (status)
                                     + (body.isNotEmpty() ? ": " + body : juce::String()) + ").");
                }
                continue;
            }

            rememberError ("The agent bridge answered " + juce::String (status) + " for " + post.first
                           + (body.isNotEmpty() ? " (" + body + ")" : juce::String()) + ".");
        }
    }
}

void AgentBridgeClient::closeSession()
{
    {
        const juce::ScopedLock sl (socketLock);

        if (sessionBuffer != nullptr)
            sessionBuffer->socket.close();

        sessionBuffer.reset();
    }
}

void AgentBridgeClient::run()
{
    static constexpr int backoffMs[] = { 1000, 2000, 5000, 15000 };

    int attempt = 0;

    while (! threadShouldExit())
    {
        AgentBridgeConfig config;

        {
            const juce::ScopedLock sl (configLock);
            config = activeConfig;
        }

        if (! config.enabled)
        {
            rememberError ("The agent bridge is switched off.");
            break;
        }

        int httpStatus = 0;

        if (openSession (config, httpStatus))
        {
            attempt = 0;
            setConnected (true, "Ready");

            juce::String initialMode;
            {
                const juce::ScopedLock sl (stateLock);
                initialMode = currentMode;
            }
            sendMode (initialMode);
            syncCapabilitiesDirectory (true);
            if (postWorker != nullptr)
                postWorker->wake();

            pumpSession (config);
            closeSession();
            endTurnState();
        }

        if (threadShouldExit())
            break;

        setConnected (false, "Offline");

        const int delay = backoffMs[juce::jmin (attempt, 3)];
        ++attempt;

        for (int waited = 0; waited < delay && ! threadShouldExit(); waited += 50)
            wait (50);
    }

    setConnected (false, "Offline");
}

} // namespace kantus
