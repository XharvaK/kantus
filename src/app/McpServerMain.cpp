#include "app/McpServerMain.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/LoopbackServer.h"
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

//==============================================================================
// Tool catalog. The op values map one-to-one to CommandService ids; every op
// below exists in CommandService::specs(). No agent, model or chat tool is part
// of this surface, by design (M5: no AI inside Kantus).
//==============================================================================

struct ToolDefinition {
    juce::String name;
    juce::String title;
    juce::String description;
    juce::StringArray ops;
};

const std::vector<ToolDefinition>& toolDefinitions()
{
    auto makeTool = [](const char* name, const char* title, const char* description,
                       std::initializer_list<const char*> ops) {
        ToolDefinition definition;
        definition.name = name;
        definition.title = title;
        definition.description = description;

        for (const auto* op : ops)
            definition.ops.add(op);

        return definition;
    };

    static const std::vector<ToolDefinition> tools = [makeTool] {
        std::vector<ToolDefinition> list;
        list.reserve(18);

        list.push_back(makeTool("kantus.state", "Session State",
                                "Read state, sheets and summary, undo and redo, or check out and commit Edit XML.",
                                { "state.get", "state.summary", "history.undo", "history.redo",
                                  "session.checkout", "session.commit",
                                  "session.arrangementSheet", "session.scoreSheet" }));

        list.push_back(makeTool("kantus.transport", "Transport",
                                "Runtime transport control: play, stop, playhead, cycle and punch settings.",
                                { "transport.play", "transport.stop", "transport.setPosition",
                                  "cycle.set", "cycle.toggle", "punch.get",
                                  "punch.setAllowQuickPunchIn", "record.captureLastTake" }));

        list.push_back(makeTool("kantus.track", "Tracks",
                                "Create, rename or delete a track.",
                                { "track.create", "track.rename", "track.delete" }));

        list.push_back(makeTool("kantus.clip", "Clips",
                                "Create, move, split, trim or delete MIDI and audio clips, create alias clips and convert them to real copies.",
                                { "clip.createMidi", "clip.createAudio", "clip.move", "clip.split",
                                  "clip.trim", "clip.delete", "clip.createAlias", "clip.convertAliasToReal" }));

        list.push_back(makeTool("kantus.region", "Regions",
                                "Read and edit region parameters.",
                                { "region.read", "region.setGain", "region.setFades",
                                  "region.setTranspose", "region.setLoop", "region.setMute",
                                  "region.rename" }));

        list.push_back(makeTool("kantus.midi", "MIDI Notes",
                                "Add, list, remove, transpose or quantize MIDI notes.",
                                { "midi.addNotes", "midi.list", "midi.removeNotes",
                                  "midi.transpose", "midi.quantize" }));

        list.push_back(makeTool("kantus.mixer", "Mixer",
                                "Set volume, pan, trim, mute, solo, arm, monitoring, sends and Dim Solo.",
                                { "mixer.set", "mixer.setTrim", "mixer.setDimSolo" }));

        list.push_back(makeTool("kantus.automation", "Automation",
                                "Read and write track automation modes, points and region automation.",
                                { "automation.setTrackMode", "automation.getTrackMode",
                                  "automation.addPoint", "automation.clear",
                                  "automation.regionSetPoints", "automation.convertScope" }));

        list.push_back(makeTool("kantus.plugin", "Plugins",
                                "List and insert built-in or VST3 plugins, read and set parameters, list and load presets, bypass or remove, and manage scanned plugins.",
                                { "plugin.listCatalog", "plugin.insert", "plugin.listParams",
                                  "plugin.setParams", "plugin.listPresets", "plugin.loadPreset",
                                  "plugin.bypass", "plugin.remove", "plugin.list",
                                  "plugin.enable", "plugin.rescan", "plugin.hide",
                                  "plugin.outputs.add", "plugin.outputs.remove",
                                  "plugin.ir.load" }));

        list.push_back(makeTool("kantus.library", "Channel Strip Library",
                                "List and load whole channel strip patches (instrument, MIDI FX, audio FX and sends in one step), and read content health.",
                                { "library.listPatches", "library.loadPatch", "library.health" }));

        list.push_back(makeTool("kantus.marker", "Markers",
                                "Add, list, rename, move, resize or remove markers and navigate between them.",
                                { "marker.add", "marker.list", "marker.rename", "marker.move",
                                  "marker.resize", "marker.remove", "marker.gotoNext",
                                  "marker.gotoPrevious", "marker.cycleToMarker", "marker.setColor",
                                  "marker.setNotes", "marker.gotoByNumber",
                                  "comment.add", "comment.list", "comment.reply",
                                  "comment.resolve", "comment.reopen", "comment.delete" }));

        list.push_back(makeTool("kantus.player", "Players",
                                "Insert Drummer, Bass and Keys regions, jam a band, change parameters, follow and chords, regenerate or convert to MIDI.",
                                { "player.insert", "player.insertDrummer", "player.insertBass",
                                  "player.insertKeys", "player.insertPerMarker", "player.setParam",
                                  "player.setParams", "player.setFollow", "player.setRegionChords",
                                  "player.regenerate", "player.convertToMidi", "player.inspectRegion",
                                  "player.listStyles", "player.jam", "player.upgradeAll" }));

        list.push_back(makeTool("kantus.tempo", "Tempo and Chords",
                                "Edit tempo and time signature points, and the chord track.",
                                { "tempo.add", "tempo.set", "tempo.remove", "tempo.signatureAdd",
                                  "chord.add", "chord.set", "chord.remove", "chord.list" }));

        list.push_back(makeTool("kantus.render", "Render",
                                "Start an offline export and poll its job status.",
                                { "render.export", "render.status" }));

        list.push_back(makeTool("kantus.analysis", "Analysis",
                                "Measure files and the project, evaluate checks, lint the score, "
                                "measure masking and render evidence images.",
                                { "analysis.measure", "analysis.measureEdit", "analysis.evaluate",
                                  "analysis.lintScore", "analysis.masking", "analysis.renderEvidence" }));

        list.push_back(makeTool("kantus.compose", "Composition",
                                "Generate deterministic MIDI from progressions, drum grids, Euclidean "
                                "rhythms, step sequences and automation shapes, with stored recipes.",
                                { "compose.progression", "compose.drumGrid", "compose.euclid",
                                  "compose.seq", "compose.automationShape", "compose.getRecipe",
                                  "compose.updateRecipe", "compose.detachRecipe" }));

        list.push_back(makeTool("kantus.project", "Project",
                                "Save the open project bundle, or manage loudness-matched mix snapshots.",
                                { "project.save", "snapshot.save", "snapshot.recall", "snapshot.list",
                                  "snapshot.delete", "snapshot.toggleAb" }));

        list.push_back(makeTool("kantus.ui", "UI Overlay",
                                "Show or clear the non-mutating agent highlight overlay, capture a screenshot, or read and choose the arrange tools, drag mode and snap grid.",
                                { "ui.highlight", "ui.clearHighlight", "ui.screenshot", "tool.get", "tool.set",
                                  "arrange.getState", "arrange.setDragMode", "arrange.setSnap" }));

        list.push_back(makeTool("kantus.batch", "Batch",
                                "Apply several ops atomically in one undo step, with dry run and confirmation.",
                                { "batch.apply" }));

        return list;
    }();

    return tools;
}

const ToolDefinition* findTool(const juce::String& name)
{
    for (const auto& tool : toolDefinitions())
        if (tool.name == name)
            return &tool;

    return nullptr;
}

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
                               const juce::String& requestId = {})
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

void writeJournalEntry(McpSessionState& state,
                       const juce::String& requestLine,
                       const juce::var& response,
                       bool hasResponse)
{
    if (state.journalFile == juce::File{})
        return;

    auto entry = makeObject();
    setProp(entry, "timeMs", juce::Time::currentTimeMillis());
    setProp(entry, "request", requestLine);

    juce::var responseValue = hasResponse ? response : juce::var();
    setProp(entry, "response", responseValue);

    const auto parent = state.journalFile.getParentDirectory();
    const bool parentOk = parent.isDirectory() || parent.createDirectory().wasOk();

    if (! parentOk || ! state.journalFile.appendText(juce::JSON::toString(entry, true) + "\n",
                                                     false, false, "\n"))
    {
        if (! state.journalFailureReported)
        {
            state.journalFailureReported = true;
            const auto line = "Kantus MCP: could not append to the journal "
                              + state.journalFile.getFullPathName() + "\n";
            std::fwrite(line.toRawUTF8(), 1, std::strlen(line.toRawUTF8()), stderr);
            std::fflush(stderr);
        }
    }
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
    const auto revisionValue = getProp(arguments, "expectedRevision");

    if (isIntegralVar(revisionValue))
    {
        const auto number = static_cast<juce::int64>(revisionValue);

        if (number >= 0)
            expectedRevision = static_cast<std::uint64_t>(number);
    }
    else if (revisionValue.isDouble())
    {
        const double number = static_cast<double>(revisionValue);

        if (std::isfinite(number) && number >= 0.0 && std::floor(number) == number)
            expectedRevision = static_cast<std::uint64_t>(number);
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

} // namespace

//==============================================================================
// Public API
//==============================================================================

bool isMcpRequest(const juce::StringArray& args)
{
    return args.contains("--mcp-stdio");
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
    juce::File runDirOverride;
    int pidOverride = -1;

    for (int i = 0; i < args.size(); ++i)
    {
        if (args[i] == "--offline")
            offline = true;
        else if (args[i] == "--run-dir" && i + 1 < args.size())
            runDirOverride = resolveFilePath(args[++i]);
        else if (args[i] == "--pid" && i + 1 < args.size())
            pidOverride = args[++i].getIntValue();
    }

    // These flags choose the transport; runMcpServer only knows the server's own switches.
    juce::StringArray serverArgs;

    for (int i = 0; i < args.size(); ++i)
    {
        if (args[i] == "--offline")
            continue;

        if ((args[i] == "--run-dir" || args[i] == "--pid") && i + 1 < args.size())
        {
            ++i;
            continue;
        }

        serverArgs.add(args[i]);
    }

    if (! offline)
    {
        if (const auto live = LoopbackServer::readLiveDiscovery(runDirOverride, pidOverride))
        {
            configureBinaryStdio();
            writeStderrLine("Kantus MCP: attached to a live instance");

            auto handleProxiedLine = [&live](juce::String line) -> bool {
                if (line.startsWithChar(static_cast<juce::juce_wchar>(0xFEFF)))
                    line = line.substring(1);

                if (line.trim().isEmpty())
                    return true;

                if (isExitNotification(line))
                    return false;

                const auto response = LoopbackServer::proxyMcpLine(*live, line);

                // A notification comes back as an empty body (HTTP 204). Nothing
                // goes to stdout for it; parse errors arrive as a normal response.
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

    AudioSession offlineSession(false);
    return runMcpServer(offlineSession, serverArgs);
}

} // namespace kantus
