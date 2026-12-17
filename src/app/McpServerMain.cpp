#include "app/McpServerMain.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/LoopbackServer.h"
#include "engine/McpToolCatalog.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#if JUCE_WINDOWS
 #include <fcntl.h>
 #include <io.h>
 #include <windows.h>
#endif

#include <juce_events/juce_events.h>

namespace kantus {

namespace {

//==============================================================================
// JSON helpers. Every object the server publishes is built through these so the
// tool schemas, the responses and the journal agree.
//==============================================================================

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

bool isIntegralVar(const juce::var& value) noexcept
{
    return value.isInt() || value.isInt64();
}

bool boolProperty(const juce::var& object, const char* name)
{
    const auto value = getProp(object, name);
    return value.isBool() && static_cast<bool>(value);
}

juce::var stringArrayVar(const juce::StringArray& values)
{
    juce::Array<juce::var> array;

    for (int i = 0; i < values.size(); ++i)
        array.add(values[i]);

    return juce::var(array);
}

using kantus::mcp::findTool;
using kantus::mcp::ToolDefinition;
using kantus::mcp::toolDefinitions;

const CommandSpec* findCommandSpec(const juce::String& id)
{
    for (const auto& spec : CommandService::specs())
        if (spec.id == id)
            return &spec;

    return nullptr;
}

//==============================================================================
// Response builders
//==============================================================================

juce::var successResponse(const juce::var& id, const juce::var& result)
{
    auto response = makeObject();
    setProp(response, "jsonrpc", "2.0");
    setProp(response, "id", id);
    setProp(response, "result", result);
    return response;
}

juce::var errorResponse(const juce::var& id, int code, const juce::String& message)
{
    auto error = makeObject();
    setProp(error, "code", code);
    setProp(error, "message", message);

    auto response = makeObject();
    setProp(response, "jsonrpc", "2.0");
    setProp(response, "id", id);
    setProp(response, "error", error);
    return response;
}

/** A CommandResult-shaped rejection for lines that never reach CommandService. */
juce::var sessionErrorEnvelope(AudioSession& session,
                               const juce::String& code,
                               const juce::String& message,
                               const juce::String& stateClass,
                               const juce::String& requestId = {},
                               const juce::String& path = {})
{
    auto& edit = session.getEdit();

    CommandResult result;
    result.requestId = requestId;
    result.status = "rejected";
    result.stateClass = stateClass;
    result.revision = session.getDocumentRevision();
    result.undoDepth = edit.getUndoManager().getUndoDescriptions().size();
    result.redoDepth = edit.getUndoManager().getRedoDescriptions().size();
    result.errorCode = code;
    result.errorMessage = message;

    if (path.isNotEmpty())
    {
        auto readback = makeObject();
        setProp(readback, "path", path);
        result.readback = readback;
    }

    return result.toVar();
}

/** One text content item holding the CommandResult JSON, plus isError. */
juce::var toolCallResult(const juce::var& id, const juce::var& envelope, bool isError)
{
    auto textItem = makeObject();
    setProp(textItem, "type", "text");
    setProp(textItem, "text", juce::JSON::toString(envelope, true));

    juce::Array<juce::var> content;
    content.add(textItem);

    auto result = makeObject();
    setProp(result, "content", juce::var(content));
    setProp(result, "isError", isError);
    return successResponse(id, result);
}

juce::var initializeResult()
{
    auto result = makeObject();
    setProp(result, "protocolVersion", "2025-06-18");

    auto toolsCapability = makeObject();
    setProp(toolsCapability, "listChanged", false);

    auto capabilities = makeObject();
    setProp(capabilities, "tools", toolsCapability);
    setProp(result, "capabilities", capabilities);

    auto serverInfo = makeObject();
    setProp(serverInfo, "name", "kantus");
    setProp(serverInfo, "version", "0.1.0");
    setProp(result, "serverInfo", serverInfo);

    return result;
}

juce::var toolInputSchema(const ToolDefinition& tool)
{
    auto properties = makeObject();

    auto opSchema = makeObject();
    setProp(opSchema, "type", "string");
    setProp(opSchema, "description",
            "Command id. One of: " + tool.ops.joinIntoString(", ") + ".");
    setProp(opSchema, "enum", stringArrayVar(tool.ops));
    setProp(properties, "op", opSchema);

    auto argsSchema = makeObject();
    setProp(argsSchema, "type", "object");
    setProp(argsSchema, "description",
            "Command arguments for op, validated by the engine command schema "
            "(schema.list names every field).");
    setProp(argsSchema, "additionalProperties", true);
    setProp(properties, "args", argsSchema);

    auto requestIdSchema = makeObject();
    setProp(requestIdSchema, "type", "string");
    setProp(requestIdSchema, "description",
            "Optional idempotency key. Omit to run every call; the JSON-RPC id is not used.");
    setProp(properties, "requestId", requestIdSchema);

    auto revisionSchema = makeObject();
    setProp(revisionSchema, "type", "integer");
    setProp(revisionSchema, "minimum", 0);
    setProp(revisionSchema, "description",
            "Optional stale-write guard. A mismatched revision is rejected.");
    setProp(properties, "expectedRevision", revisionSchema);

    auto dryRunSchema = makeObject();
    setProp(dryRunSchema, "type", "boolean");
    setProp(dryRunSchema, "description", "Report the change without writing it.");
    setProp(properties, "dryRun", dryRunSchema);

    auto confirmSchema = makeObject();
    setProp(confirmSchema, "type", "boolean");
    setProp(confirmSchema, "description", "Required true for destructive ops.");
    setProp(properties, "confirm", confirmSchema);

    juce::Array<juce::var> required;
    required.add(juce::String("op"));

    auto schema = makeObject();
    setProp(schema, "type", "object");
    setProp(schema, "properties", properties);
    setProp(schema, "required", juce::var(required));
    setProp(schema, "additionalProperties", false);
    return schema;
}

juce::var toolsListResult()
{
    juce::Array<juce::var> entries;

    for (const auto& tool : toolDefinitions())
    {
        auto entry = makeObject();
        setProp(entry, "name", tool.name);
        setProp(entry, "title", tool.title);
        setProp(entry, "description", tool.description);
        setProp(entry, "inputSchema", toolInputSchema(tool));
        entries.add(entry);
    }

    auto result = makeObject();
    setProp(result, "tools", juce::var(entries));
    return result;
}

//==============================================================================
// Per-session protocol state
//==============================================================================

struct McpSessionState {
    explicit McpSessionState(AudioSession& sessionRef)
        : service(sessionRef)
    {
    }

    CommandService service;
    juce::File journalFile;
    bool journalFailureReported = false;
};

juce::CriticalSection& stateLock()
{
    static juce::CriticalSection lock;
    return lock;
}

std::map<AudioSession*, std::unique_ptr<McpSessionState>>& sessionStates()
{
    static std::map<AudioSession*, std::unique_ptr<McpSessionState>> states;
    return states;
}

McpSessionState& stateFor(AudioSession& session)
{
    const juce::ScopedLock lockGuard(stateLock());
    auto& states = sessionStates();
    auto& state = states[&session];

    if (state == nullptr)
        state = std::make_unique<McpSessionState>(session);

    return *state;
}

void appendJournalEntry(const juce::File& journalFile,
                        bool& failureReported,
                        const juce::String& requestLine,
                        const juce::var& response,
                        bool hasResponse)
{
    if (journalFile == juce::File{})
        return;

    auto entry = makeObject();
    setProp(entry, "timeMs", juce::Time::currentTimeMillis());
    setProp(entry, "request", requestLine);

    juce::var responseValue = hasResponse ? response : juce::var();
    setProp(entry, "response", responseValue);

    const auto parent = journalFile.getParentDirectory();
    const bool parentOk = parent.isDirectory() || parent.createDirectory().wasOk();

    if (! parentOk || ! journalFile.appendText(juce::JSON::toString(entry, true) + "\n",
                                                false, false, "\n"))
    {
        if (! failureReported)
        {
            failureReported = true;
            const auto line = "Kantus MCP: could not append to the journal "
                              + journalFile.getFullPathName() + "\n";
            std::fwrite(line.toRawUTF8(), 1, std::strlen(line.toRawUTF8()), stderr);
            std::fflush(stderr);
        }
    }
}

void writeJournalEntry(McpSessionState& state,
                       const juce::String& requestLine,
                       const juce::var& response,
                       bool hasResponse)
{
    appendJournalEntry(state.journalFile, state.journalFailureReported,
                       requestLine, response, hasResponse);
}

//==============================================================================
// tools/call
//==============================================================================

juce::var handleToolsCall(const juce::var& id,
                          const juce::var& params,
                          AudioSession& session,
                          McpSessionState& state,
                          bool readOnly)
{
    if (! params.isObject())
        return errorResponse(id, -32602, "Invalid params: tools/call needs name and arguments.");

    const auto toolName = getProp(params, "name").toString();
    const auto* tool = findTool(toolName);

    if (tool == nullptr)
        return errorResponse(id, -32602,
                             "Unknown tool '" + toolName + "'. Call tools/list first.");

    auto arguments = getProp(params, "arguments");

    if (arguments.isVoid())
        arguments = makeObject();
    else if (! arguments.isObject())
        return toolCallResult(id,
                              sessionErrorEnvelope(session, "rejected.bad_args",
                                                   "arguments must be a JSON object.", "document"),
                              true);

    // The explicit requestId is the idempotency key. The JSON-RPC id is only the transport
    // correlation id shown in the envelope: a reconnecting client reuses it, so it must not
    // replay a stale result.
    juce::String explicitRequestId;
    const auto requestIdValue = getProp(arguments, "requestId");

    if (requestIdValue.isString())
        explicitRequestId = requestIdValue.toString();
    else if (isIntegralVar(requestIdValue))
        explicitRequestId = juce::String(static_cast<juce::int64>(requestIdValue));

    juce::String requestId = explicitRequestId;

    if (requestId.isEmpty())
    {
        if (id.isString())
            requestId = id.toString();
        else if (isIntegralVar(id))
            requestId = juce::String(static_cast<juce::int64>(id));
    }

    const auto op = getProp(arguments, "op").toString().trim();

    if (op.isEmpty())
        return toolCallResult(id,
                              sessionErrorEnvelope(session, "rejected.bad_args",
                                                   "op is required. Valid ops: "
                                                       + tool->ops.joinIntoString(", ") + ".",
                                                   "document", requestId),
                              true);

    if (! tool->ops.contains(op))
        return toolCallResult(id,
                              sessionErrorEnvelope(session, "rejected.unknown_op",
                                                   "Tool '" + toolName + "' does not provide op '"
                                                       + op + "'. Valid ops: "
                                                       + tool->ops.joinIntoString(", ") + ".",
                                                   "document", requestId),
                              true);

    const auto* spec = findCommandSpec(op);

    // Read-only mode stops every write before CommandService sees it.
    if (readOnly && (spec == nullptr || spec->safetyClass != "read"))
        return toolCallResult(id,
                              sessionErrorEnvelope(session, "rejected.unsafe",
                                                   "Read-only mode: '" + op
                                                       + "' changes state. Restart without "
                                                         "--read-only to allow writes.",
                                                   spec != nullptr ? spec->stateClass
                                                                   : juce::String("document"),
                                                   requestId),
                              true);

    auto commandArgs = getProp(arguments, "args");

    if (commandArgs.isVoid())
        commandArgs = makeObject();
    else if (! commandArgs.isObject())
        return toolCallResult(id,
                              sessionErrorEnvelope(session, "rejected.bad_args",
                                                   "args must be a JSON object.", "document",
                                                   requestId),
                              true);

    std::optional<std::uint64_t> expectedRevision;

    if (hasProp(arguments, "expectedRevision"))
    {
        const auto revisionValue = getProp(arguments, "expectedRevision");
        bool validRevision = false;

        if (isIntegralVar(revisionValue))
        {
            const auto number = static_cast<juce::int64>(revisionValue);

            if (number >= 0)
            {
                expectedRevision = static_cast<std::uint64_t>(number);
                validRevision = true;
            }
        }
        else if (revisionValue.isDouble())
        {
            const double number = static_cast<double>(revisionValue);

            if (std::isfinite(number) && number >= 0.0 && std::floor(number) == number
                && number < 18446744073709551616.0)
            {
                expectedRevision = static_cast<std::uint64_t>(number);
                validRevision = true;
            }
        }

        if (! validRevision)
            return toolCallResult(id,
                                  sessionErrorEnvelope(session, "rejected.bad_args",
                                                       "expectedRevision must be a non-negative integer.",
                                                       "document", requestId, "expectedRevision"),
                                  true);
    }

    const auto result = state.service.execute(op,
                                              commandArgs,
                                              explicitRequestId,
                                              expectedRevision,
                                              boolProperty(arguments, "dryRun"),
                                              boolProperty(arguments, "confirm"));

    return toolCallResult(id, result.toVar(), result.status == "rejected");
}

//==============================================================================
// stdio helpers
//==============================================================================

void writeStdoutLine(const juce::String& text)
{
    const auto line = text + "\n";
    const auto* utf8 = line.toRawUTF8();
    std::fwrite(utf8, 1, std::strlen(utf8), stdout);
    std::fflush(stdout);
}

void writeStderrLine(const juce::String& text)
{
    const auto line = text + "\n";
    const auto* utf8 = line.toRawUTF8();
    std::fwrite(utf8, 1, std::strlen(utf8), stderr);
    std::fflush(stderr);
}

void configureBinaryStdio()
{
#if JUCE_WINDOWS
    // Keep LF line endings intact and stop text mode from treating 0x1A as EOF.
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
}

//==============================================================================
// stdin polling
//
// The MCP server must keep the JUCE message loop running while it waits for
// the next request. A render command runs on a worker thread and Tracktion
// needs the message thread to service its render graph; blocking in
// std::getline would deadlock it. On Windows, poll the stdin pipe instead so
// the loop can pump. Non-pipe (console) input keeps the blocking fallback.
//==============================================================================

#if JUCE_WINDOWS
class StdinLinePoller final
{
public:
    StdinLinePoller()
        : StdinLinePoller (GetStdHandle (STD_INPUT_HANDLE))
    {
    }

    /** Reads from an explicit handle; the self-tests use this with an anonymous pipe. */
    explicit StdinLinePoller (HANDLE inputHandle)
        : handle (inputHandle)
    {
        isPipe = GetFileType (handle) == FILE_TYPE_PIPE;
    }

    /** Returns true with one complete line, false when no line is ready. */
    bool poll (std::string& line, bool& finished)
    {
        finished = false;

        if (eof)
        {
            finished = true;
            return false;
        }

        if (! isPipe)
        {
            if (std::getline (std::cin, line))
                return true;

            eof = true;
            finished = true;
            return false;
        }

        for (;;)
        {
            // A burst can hold several lines. Drain what an earlier read already
            // buffered before asking the pipe for more.
            if (takePendingLine (line))
                return true;

            DWORD available = 0;

            if (! PeekNamedPipe (handle, nullptr, 0, nullptr, &available, nullptr))
            {
                if (GetLastError() == ERROR_BROKEN_PIPE)
                    return finishWithPendingLine (line, finished);

                // Not a pipe after all; fall back to the blocking reader.
                isPipe = false;
                return poll (line, finished);
            }

            if (available == 0)
                return false;

            char buffer[4096];
            DWORD read = 0;
            const DWORD bufferSize = static_cast<DWORD> (sizeof (buffer));
            const DWORD wanted = available < bufferSize ? available : bufferSize;

            if (! ReadFile (handle, buffer, wanted, &read, nullptr))
            {
                if (GetLastError() == ERROR_BROKEN_PIPE)
                    return finishWithPendingLine (line, finished);

                return false;
            }

            if (read == 0)
                return finishWithPendingLine (line, finished);

            pending.append (buffer, static_cast<std::size_t> (read));
        }
    }

private:
    /** Removes one newline-terminated line from pending, or returns false. */
    bool takePendingLine (std::string& line)
    {
        const auto newline = pending.find ('\n');

        if (newline == std::string::npos)
            return false;

        line = pending.substr (0, newline);
        pending.erase (0, newline + 1);

        if (! line.empty() && line.back() == '\r')
            line.pop_back();

        return true;
    }

    /**
        On EOF, returns a final line that was never newline-terminated. The next
        call reports finished, so the last request is not dropped.
    */
    bool finishWithPendingLine (std::string& line, bool& finished)
    {
        eof = true;
        finished = false;

        if (pending.empty())
        {
            finished = true;
            return false;
        }

        line.swap (pending);

        if (! line.empty() && line.back() == '\r')
            line.pop_back();

        return true;
    }

    HANDLE handle = INVALID_HANDLE_VALUE;
    bool isPipe = false;
    bool eof = false;
    std::string pending;
};
#endif

juce::File resolveFilePath(const juce::String& path)
{
    juce::File file(path);

    if (! juce::File::isAbsolutePath(path))
        file = juce::File::getCurrentWorkingDirectory().getChildFile(path);

    return file;
}

bool isExitNotification(const juce::String& line)
{
    juce::var message;

    if (juce::JSON::parse(line, message).failed() || ! message.isObject())
        return false;

    return getProp(message, "method").toString() == "exit" && ! hasProp(message, "id");
}

bool isReadOnlyOp(const juce::String& op)
{
    const auto* spec = findCommandSpec(op);
    return spec != nullptr && spec->safetyClass == "read";
}

/** Rejects a tools/call that is not a read op when attached in read-only mode. */
std::optional<juce::var> attachedReadOnlyRejection(const juce::var& message)
{
    if (! message.isObject() || getProp(message, "method").toString() != "tools/call")
        return std::nullopt;

    if (! hasProp(message, "id"))
        return std::nullopt;

    const auto params = getProp(message, "params");
    const auto arguments = getProp(params, "arguments");
    const auto op = arguments.isObject() ? getProp(arguments, "op").toString().trim()
                                         : juce::String();

    if (isReadOnlyOp(op))
        return std::nullopt;

    auto error = makeObject();
    setProp(error, "code", -32000);
    setProp(error, "message",
            op.isEmpty()
                ? juce::String("Read-only mode: this tool call does not name a read-only op. "
                               "Restart without --read-only to allow writes.")
                : "Read-only mode: '" + op + "' changes state. "
                  "Restart without --read-only to allow writes.");

    auto response = makeObject();
    setProp(response, "jsonrpc", "2.0");
    setProp(response, "id", getProp(message, "id"));
    setProp(response, "error", error);
    return response;
}

juce::var processAttachedLineImpl(const LoopbackServer::LiveDiscovery& live,
                                  const juce::String& line,
                                  bool readOnly,
                                  const juce::File& journalFile,
                                  bool& journalFailureReported)
{
    auto clean = line;

    if (clean.startsWithChar(static_cast<juce::juce_wchar>(0xFEFF)))
        clean = clean.substring(1);

    const auto trimmed = clean.trim();

    if (trimmed.isEmpty() || isExitNotification(trimmed))
        return {};

    if (readOnly)
    {
        juce::var parsed;

        if (juce::JSON::parse(trimmed, parsed).wasOk())
        {
            if (auto rejected = attachedReadOnlyRejection(parsed))
            {
                appendJournalEntry(journalFile, journalFailureReported,
                                   trimmed, *rejected, true);
                return *rejected;
            }
        }
    }

    const auto response = LoopbackServer::proxyMcpLine(live, trimmed);
    appendJournalEntry(journalFile, journalFailureReported,
                       trimmed, response, ! response.isVoid());
    return response;
}

} // namespace

//==============================================================================
// Public API
//==============================================================================

bool isMcpRequest(const juce::StringArray& args)
{
    return args.contains("--mcp-stdio");
}

juce::var processAttachedLine(const LoopbackServer::LiveDiscovery& live,
                              const juce::String& line,
                              bool readOnly,
                              const juce::File& journalFile)
{
    bool journalFailureReported = false;
    return processAttachedLineImpl(live, line, readOnly, journalFile, journalFailureReported);
}

juce::var processLine(const juce::String& line, AudioSession& session, bool readOnly)
{
    auto& state = stateFor(session);
    const auto trimmed = line.trim();

    if (trimmed.isEmpty())
        return {};

    auto journal = [&state, &trimmed](const juce::var& response, bool hasResponse) {
        writeJournalEntry(state, trimmed, response, hasResponse);
    };

    juce::var message;
    const auto parseResult = juce::JSON::parse(trimmed, message);

    if (parseResult.failed())
    {
        auto response = errorResponse(juce::var(), -32700,
                                      "Parse error: " + parseResult.getErrorMessage());
        journal(response, true);
        return response;
    }

    if (! message.isObject())
    {
        auto response = errorResponse(juce::var(), -32600,
                                      "Invalid Request: expected a JSON object.");
        journal(response, true);
        return response;
    }

    const auto id = hasProp(message, "id") ? getProp(message, "id") : juce::var();
    const auto method = getProp(message, "method").toString();

    if (method.isEmpty())
    {
        auto response = errorResponse(id, -32600, "Invalid Request: method is required.");
        journal(response, true);
        return response;
    }

    // Notifications carry no id and must never receive a response.
    if (! hasProp(message, "id"))
    {
        journal(juce::var(), false);
        return {};
    }

    const auto params = getProp(message, "params");
    juce::var response;

    if (method == "initialize")
        response = successResponse(id, initializeResult());
    else if (method == "ping")
        response = successResponse(id, makeObject());
    else if (method == "tools/list")
        response = successResponse(id, toolsListResult());
    else if (method == "tools/call")
        response = handleToolsCall(id, params, session, state, readOnly);
    else
        response = errorResponse(id, -32601, "Method not found: " + method);

    journal(response, true);
    return response;
}

#if JUCE_WINDOWS
//==============================================================================
// stdin pipe poller test hooks
//
// The self-test drives the real poller over an anonymous pipe so the pipe
// branch is covered without spawning a second process. The token owns one
// poller; destroy it with destroyStdinLinePollerForTests.
//==============================================================================

struct StdinLinePollerForTests
{
    explicit StdinLinePollerForTests (HANDLE pipeHandle) : poller (pipeHandle) {}

    StdinLinePoller poller;
};

StdinLinePollerForTests* createStdinLinePollerForTests (HANDLE pipeHandle)
{
    return new StdinLinePollerForTests (pipeHandle);
}

bool pollStdinLineForTests (StdinLinePollerForTests* poller,
                            std::string& line,
                            bool& finished)
{
    return poller != nullptr && poller->poller.poll (line, finished);
}

void destroyStdinLinePollerForTests (StdinLinePollerForTests* poller)
{
    delete poller;
}
#endif

void setMcpJournalFile(AudioSession& session, const juce::File& journalFile)
{
    auto& state = stateFor(session);
    state.journalFile = journalFile;
    state.journalFailureReported = false;
}

juce::File getMcpJournalFile(AudioSession& session)
{
    return stateFor(session).journalFile;
}

void resetMcpProtocolState(AudioSession& session)
{
    const juce::ScopedLock lockGuard(stateLock());
    sessionStates().erase(&session);
}

int runMcpServer(AudioSession& session, const juce::StringArray& args)
{    juce::File projectFile;
    juce::File journalFile;
    bool readOnly = false;
    juce::String usageError;

    for (int i = 0; i < args.size() && usageError.isEmpty(); ++i)
    {
        const auto argument = args[i].trim();

        if (argument == "--mcp-stdio")
            continue;

        if (argument == "--read-only")
        {
            readOnly = true;
            continue;
        }

        if (argument == "--project")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                usageError = "Missing path after --project.";
                break;
            }

            projectFile = resolveFilePath(args[++i]);
            continue;
        }

        if (argument == "--json")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                usageError = "Missing path after --json.";
                break;
            }

            journalFile = resolveFilePath(args[++i]);
            continue;
        }

        if (i == 0 && argument.endsWithIgnoreCase(".exe"))
        {
            // Tolerate callers that pass the executable as argv[0].
            continue;
        }

        usageError = "Unknown argument for --mcp-stdio: " + args[i];
    }

    if (usageError.isNotEmpty())
    {
        writeStderrLine("Kantus MCP: " + usageError);
        writeStderrLine("Usage: Kantus --mcp-stdio [--project <bundleOrEdit>] "
                        "[--read-only] [--json <logPath>]");
        return 2;
    }

    if (projectFile != juce::File{})
    {
        auto loaded = session.getProjectController().loadProjectBundle(projectFile);

        if (loaded == nullptr)
        {
            writeStderrLine("Kantus MCP: could not open project "
                            + projectFile.getFullPathName());
            return 2;
        }

        session.replaceEdit(std::move(loaded));
        session.getSessionSafety().setProjectFile(projectFile);
        session.getSessionSafety().markClean();
    }

    setMcpJournalFile(session, journalFile);
    configureBinaryStdio();

    writeStderrLine("Kantus MCP: serving JSON-RPC 2.0 on stdin/stdout"
                    + juce::String(readOnly ? " (read-only)" : ""));

    std::string rawLine;

    auto handleLine = [&](juce::String line) -> bool
    {
        if (line.startsWithChar(static_cast<juce::juce_wchar>(0xFEFF)))
            line = line.substring(1);

        if (line.trim().isEmpty())
            return true;

        if (isExitNotification(line))
            return false;

        const auto response = processLine(line, session, readOnly);

        if (! response.isVoid())
            writeStdoutLine(juce::JSON::toString(response, true));

        return true;
    };

   #if JUCE_WINDOWS
    StdinLinePoller poller;
    bool exitRequested = false;
    bool inputFinished = false;
    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();

    while (! exitRequested && ! inputFinished)
    {
        // Let a render worker service its Tracktion graph while stdin is idle.
        if (messageManager != nullptr)
            messageManager->runDispatchLoopUntil(10);

        bool finished = false;

        while (! exitRequested && poller.poll(rawLine, finished))
        {
            auto line = juce::String::fromUTF8(rawLine.c_str(),
                                               static_cast<int>(rawLine.size()));

            if (! handleLine(line))
                exitRequested = true;
        }

        if (finished)
            inputFinished = true;
    }
   #else
    while (std::getline(std::cin, rawLine))
    {
        if (! rawLine.empty() && rawLine.back() == '\r')
            rawLine.pop_back();

        auto line = juce::String::fromUTF8(rawLine.c_str(),
                                           static_cast<int>(rawLine.size()));

        if (! handleLine(line))
            break;
    }
   #endif

    writeStderrLine("Kantus MCP: stdin closed; stopping.");
    resetMcpProtocolState(session);
    return 0;
}

int runMcpServerStandalone(const juce::StringArray& args)
{
    bool offline = false;
    bool readOnly = false;
    juce::File runDirOverride;
    juce::File projectFile;
    juce::File journalFile;
    int pidOverride = -1;
    juce::String usageError;

    for (int i = 0; i < args.size() && usageError.isEmpty(); ++i)
    {
        const auto argument = args[i].trim();

        if (argument == "--mcp-stdio")
            continue;

        if (argument == "--offline")
        {
            offline = true;
            continue;
        }

        if (argument == "--read-only")
        {
            readOnly = true;
            continue;
        }

        if (argument == "--run-dir")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                usageError = "Missing path after --run-dir.";
                break;
            }

            runDirOverride = resolveFilePath(args[++i]);
            continue;
        }

        if (argument == "--pid")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                usageError = "Missing number after --pid.";
                break;
            }

            const auto value = args[++i].trim();

            if (value.isEmpty() || ! value.containsOnly("0123456789"))
            {
                usageError = "--pid must be a non-negative integer.";
                break;
            }

            pidOverride = value.getIntValue();
            continue;
        }

        if (argument == "--project")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                usageError = "Missing path after --project.";
                break;
            }

            projectFile = resolveFilePath(args[++i]);
            continue;
        }

        if (argument == "--json")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                usageError = "Missing path after --json.";
                break;
            }

            journalFile = resolveFilePath(args[++i]);
            continue;
        }

        if (i == 0 && argument.endsWithIgnoreCase(".exe"))
            continue;

        usageError = "Unknown argument for --mcp-stdio: " + args[i];
    }

    if (usageError.isNotEmpty())
    {
        writeStderrLine("Kantus MCP: " + usageError);
        writeStderrLine("Usage: Kantus --mcp-stdio [--project <bundleOrEdit>] "
                        "[--read-only] [--json <logPath>]");
        return 2;
    }

    if (! offline)
    {
        if (const auto live = LoopbackServer::readLiveDiscovery(runDirOverride, pidOverride))
        {
            if (projectFile != juce::File{})
            {
                writeStderrLine("Kantus MCP: --project cannot open a project while attached "
                                "to a live instance. Close Kantus or pass --offline.");
                return 2;
            }

            configureBinaryStdio();
            writeStderrLine("Kantus MCP: attached to a live instance"
                            + juce::String(readOnly ? " (read-only)" : ""));

            bool journalFailureReported = false;

            auto handleProxiedLine = [&](juce::String line) -> bool {
                if (line.startsWithChar(static_cast<juce::juce_wchar>(0xFEFF)))
                    line = line.substring(1);

                if (line.trim().isEmpty())
                    return true;

                if (isExitNotification(line))
                    return false;

                const auto response = processAttachedLineImpl(*live, line, readOnly,
                                                              journalFile,
                                                              journalFailureReported);

                if (! response.isVoid())
                    writeStdoutLine(juce::JSON::toString(response, true));

                return true;
            };

           #if JUCE_WINDOWS
            StdinLinePoller poller;
            bool exitRequested = false;
            bool inputFinished = false;
            auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();
            std::string rawLine;

            while (! exitRequested && ! inputFinished)
            {
                if (messageManager != nullptr)
                    messageManager->runDispatchLoopUntil(10);

                bool finished = false;

                while (! exitRequested && poller.poll(rawLine, finished))
                {
                    if (! handleProxiedLine(juce::String::fromUTF8(rawLine.c_str(),
                                                                   static_cast<int>(rawLine.size()))))
                        exitRequested = true;
                }

                if (finished)
                    inputFinished = true;
            }
           #else
            std::string rawLine;

            while (std::getline(std::cin, rawLine))
            {
                if (! rawLine.empty() && rawLine.back() == '\r')
                    rawLine.pop_back();

                if (! handleProxiedLine(juce::String::fromUTF8(rawLine.c_str(),
                                                               static_cast<int>(rawLine.size()))))
                    break;
            }
           #endif

            return 0;
        }
    }

    juce::StringArray serverArgs;
    serverArgs.add("--mcp-stdio");

    if (readOnly)
        serverArgs.add("--read-only");

    if (projectFile != juce::File{})
    {
        serverArgs.add("--project");
        serverArgs.add(projectFile.getFullPathName());
    }

    if (journalFile != juce::File{})
    {
        serverArgs.add("--json");
        serverArgs.add(journalFile.getFullPathName());
    }

    AudioSession offlineSession(false);
    return runMcpServer(offlineSession, serverArgs);
}

} // namespace kantus
