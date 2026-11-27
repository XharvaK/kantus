#include "tests/McpSelfTests.h"

#include "app/McpServerMain.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/McpToolCatalog.h"
#include "engine/ProjectController.h"

#include <juce_core/juce_core.h>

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

namespace kantus {

// Test hooks defined in src/app/McpServerMain.cpp. They drive the real stdin
// pipe poller over an explicit handle so the pipe branch is covered.
struct StdinLinePollerForTests;
StdinLinePollerForTests* createStdinLinePollerForTests(HANDLE pipeHandle);
bool pollStdinLineForTests(StdinLinePollerForTests* poller, std::string& line, bool& finished);
void destroyStdinLinePollerForTests(StdinLinePollerForTests* poller);

} // namespace kantus
#endif

namespace kantus::tests {

namespace {

namespace te = tracktion;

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

bool isTrue(const juce::var& value) noexcept
{
    return value.isBool() && static_cast<bool>(value);
}

bool isIntegral(const juce::var& value) noexcept
{
    return value.isInt() || value.isInt64() || value.isDouble();
}

int undoDepthOf(AudioSession& session)
{
    return session.getEdit().getUndoManager().getUndoDescriptions().size();
}

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

const CommandSpec* findSpec(const juce::String& id)
{
    for (const auto& spec : CommandService::specs())
        if (spec.id == id)
            return &spec;

    return nullptr;
}

/** One JSON-RPC request/response round trip through processLine. */
juce::var rpc(AudioSession& session,
              int id,
              const juce::String& method,
              const juce::var& params,
              bool readOnly = false)
{
    auto request = makeObject();
    setProp(request, "jsonrpc", "2.0");
    setProp(request, "id", id);
    setProp(request, "method", method);

    if (! params.isVoid())
        setProp(request, "params", params);

    return processLine(juce::JSON::toString(request, true), session, readOnly);
}

/** tools/call with arguments {op, args, ...}. */
juce::var toolCall(AudioSession& session,
                   int id,
                   const juce::String& toolName,
                   const juce::var& arguments,
                   bool readOnly = false)
{
    auto params = makeObject();
    setProp(params, "name", toolName);
    setProp(params, "arguments", arguments);
    return rpc(session, id, "tools/call", params, readOnly);
}

/** Parses the single text content item of a tools/call result as JSON. */
juce::var envelopeOf(const juce::var& response)
{
    auto* content = property(property(response, "result"), "content").getArray();

    if (content == nullptr || content->isEmpty())
        return {};

    juce::var envelope;

    if (juce::JSON::parse(property((*content)[0], "text").toString(), envelope).failed())
        return {};

    return envelope;
}

juce::var toolsOf(AudioSession& session)
{
    return property(property(rpc(session, 2, "tools/list", juce::var()), "result"), "tools");
}

bool containsBannedWord(const juce::String& text)
{
    // Whole tokens only: "region.setGain" is a gain parameter, not an AI surface.
    const auto words = juce::StringArray::fromTokens(text.toLowerCase(), ".:_-/ ", "");
    return words.contains("ai")
           || words.contains("model")
           || words.contains("chat");
}

#if JUCE_WINDOWS

struct SpawnedMcpRun
{
    bool launched = false;
    bool exited = false;
    int exitCode = -1;
    juce::StringArray stdoutLines;
    juce::String commandLine;
    juce::String error;
};

/** Starts the real --mcp-stdio server with file-backed stdin/stdout. */
SpawnedMcpRun runSpawnedMcpServer(const juce::StringArray& requests,
                                  const juce::StringArray& extraArgs = {})
{
    SpawnedMcpRun run;

    const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusMcpSpawn_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    temp.createDirectory();

    const auto inputFile = temp.getChildFile("requests.jsonl");
    const auto outputFile = temp.getChildFile("responses.jsonl");
    const auto errorFile = temp.getChildFile("stderr.txt");

    juce::String input;

    for (const auto& request : requests)
        input << request << "\n";

    if (! inputFile.replaceWithText(input)) {
        run.error = "Could not write the MCP request file";
        temp.deleteRecursively();
        return run;
    }

    SECURITY_ATTRIBUTES attributes {};
    attributes.nLength = sizeof(attributes);
    attributes.bInheritHandle = TRUE;

    HANDLE in = CreateFileW(inputFile.getFullPathName().toWideCharPointer(),
                            GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            &attributes, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE out = CreateFileW(outputFile.getFullPathName().toWideCharPointer(),
                             GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             &attributes, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE err = CreateFileW(errorFile.getFullPathName().toWideCharPointer(),
                             GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             &attributes, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (in == INVALID_HANDLE_VALUE || out == INVALID_HANDLE_VALUE || err == INVALID_HANDLE_VALUE) {
        run.error = "Could not open the MCP stdio files";

        if (in != INVALID_HANDLE_VALUE) CloseHandle(in);
        if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
        if (err != INVALID_HANDLE_VALUE) CloseHandle(err);

        temp.deleteRecursively();
        return run;
    }

    STARTUPINFOW startup {};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    startup.hStdInput = in;
    startup.hStdOutput = out;
    startup.hStdError = err;

    PROCESS_INFORMATION process {};
    const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                         .getFullPathName();
    juce::String commandLine = "\"" + exe + "\" --mcp-stdio --offline";

    for (const auto& extra : extraArgs)
        commandLine << " " << extra.quoted();

    run.commandLine = commandLine;
    std::vector<wchar_t> commandBuffer(commandLine.toWideCharPointer(),
                                       commandLine.toWideCharPointer()
                                           + commandLine.length() + 1);
    const auto workingDirectory = juce::File::getCurrentWorkingDirectory().getFullPathName();

    const BOOL started = CreateProcessW(exe.toWideCharPointer(),
                                        commandBuffer.data(),
                                        nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW,
                                        nullptr,
                                        workingDirectory.toWideCharPointer(),
                                        &startup, &process);

    CloseHandle(in);
    CloseHandle(out);
    CloseHandle(err);

    if (! started) {
        run.error = "CreateProcess failed with error "
                    + juce::String(static_cast<int>(GetLastError()));
        temp.deleteRecursively();
        return run;
    }

    run.launched = true;

    if (WaitForSingleObject(process.hProcess, 120000) == WAIT_OBJECT_0) {
        DWORD exitCode = 1;
        GetExitCodeProcess(process.hProcess, &exitCode);
        run.exitCode = static_cast<int>(exitCode);
        run.exited = true;
    } else {
        TerminateProcess(process.hProcess, 1);
        run.error = "The spawned MCP server did not stop";
    }

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    run.stdoutLines.addLines(outputFile.loadFileAsString());
    run.stdoutLines.removeEmptyStrings();

    if (! run.exited) {
        const auto errors = errorFile.loadFileAsString().trim();
        if (errors.isNotEmpty())
            run.error << "\n" << errors;
    }

    outputFile.deleteFile();
    errorFile.deleteFile();
    temp.deleteRecursively();
    return run;
}

/** Drives the real pipe poller over an anonymous pipe. */
void testAudit32_2_2PipePollerReturnsEveryLine(const CheckFn& check)
{
    SECURITY_ATTRIBUTES attributes {};
    attributes.nLength = sizeof(attributes);
    attributes.bInheritHandle = FALSE;

    HANDLE readEnd = INVALID_HANDLE_VALUE;
    HANDLE writeEnd = INVALID_HANDLE_VALUE;

    if (! CreatePipe(&readEnd, &writeEnd, &attributes, 0)) {
        check("Audit32 2.2 stdin pipe poller keeps pipelined lines and the final line", false);
        return;
    }

    auto* poller = kantus::createStdinLinePollerForTests(readEnd);

    const std::string firstLine = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}";
    const std::string secondLine = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"ping\"}";
    const std::string burst = firstLine + "\n" + secondLine + "\n";

    DWORD written = 0;
    const bool wroteBurst = WriteFile(writeEnd, burst.data(),
                                      static_cast<DWORD>(burst.size()),
                                      &written, nullptr) != FALSE
                            && written == static_cast<DWORD>(burst.size());

    std::string line;
    bool finished = false;
    const bool gotFirst = kantus::pollStdinLineForTests(poller, line, finished)
                          && line == firstLine && ! finished;

    line.clear();
    finished = false;
    const bool gotSecond = kantus::pollStdinLineForTests(poller, line, finished)
                           && line == secondLine && ! finished;

    line.clear();
    finished = false;
    const bool noThird = ! kantus::pollStdinLineForTests(poller, line, finished)
                         && ! finished;

    // A last request without a trailing newline must survive the closed write end.
    const std::string finalLine = "{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}";
    written = 0;
    const bool wroteFinal = WriteFile(writeEnd, finalLine.data(),
                                      static_cast<DWORD>(finalLine.size()),
                                      &written, nullptr) != FALSE
                            && written == static_cast<DWORD>(finalLine.size());
    CloseHandle(writeEnd);
    writeEnd = INVALID_HANDLE_VALUE;

    line.clear();
    finished = false;
    const bool gotFinal = kantus::pollStdinLineForTests(poller, line, finished)
                          && line == finalLine && ! finished;

    line.clear();
    const bool thenFinished = ! kantus::pollStdinLineForTests(poller, line, finished)
                              && finished;

    kantus::destroyStdinLinePollerForTests(poller);

    if (readEnd != INVALID_HANDLE_VALUE)
        CloseHandle(readEnd);

    check("Audit32 2.2 stdin pipe poller keeps pipelined lines and the final line",
          wroteBurst && gotFirst && gotSecond && noThird
              && wroteFinal && gotFinal && thenFinished);
}

#endif

} // namespace

void runMcpSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusMcpSelfTest_"
                                                 + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 1. initialize answers with the fixed contract; tools/list publishes the 19
    //    compact domain tools, each schema requires op and only names ops that
    //    exist in the registry.
    {
        const auto init = rpc(session, 1, "initialize", makeObject());
        const auto initResult = property(init, "result");
        const auto capabilities = property(initResult, "capabilities");
        const auto serverInfo = property(initResult, "serverInfo");

        const bool initOk = property(init, "jsonrpc").toString() == "2.0"
                            && property(initResult, "protocolVersion").toString()
                                   == "2025-06-18"
                            && property(serverInfo, "name").toString() == "kantus"
                            && property(serverInfo, "version").toString() == "0.1.0"
                            && ! isTrue(property(property(capabilities, "tools"), "listChanged"))
                            && property(property(capabilities, "tools"), "listChanged")
                                   .isBool();

        const auto toolsVar = toolsOf(session);
        const auto* tools = toolsVar.getArray();
        bool toolsOk = tools != nullptr
                       && tools->size() == static_cast<int>(mcp::toolDefinitions().size());

        if (tools != nullptr)
        {
            for (const auto& entry : *tools)
            {
                const auto name = property(entry, "name").toString();
                const auto schema = property(entry, "inputSchema");
                const auto properties = property(schema, "properties");
                const auto required = property(schema, "required").getArray();
                const auto opList = property(property(properties, "op"), "enum").getArray();

                bool opRequired = false;

                if (required != nullptr)
                    for (const auto& requiredName : *required)
                        if (requiredName.toString() == "op")
                            opRequired = true;

                bool opsExist = opList != nullptr && ! opList->isEmpty();

                if (opList != nullptr)
                    for (const auto& opVar : *opList)
                        if (findSpec(opVar.toString()) == nullptr)
                            opsExist = false;

                if (! name.startsWith("kantus.")
                    || ! opRequired
                    || ! property(properties, "args").isObject()
                    || ! opsExist)
                    toolsOk = false;
            }
        }

        check("Mcp_InitializeAndToolsList", initOk && toolsOk);
    }

    // 2. Protocol errors and tool errors are separated: unknown method -32601,
    //    unknown tool -32602, unknown op and missing op as isError envelopes.
    {
        const auto badMethod = rpc(session, 11, "tools/nope", makeObject());
        const auto badTool = toolCall(session, 12, "kantus.nope", makeObject());
        const auto noName = rpc(session, 15, "tools/call", makeObject());

        auto wrongOpArgs = makeObject();
        setProp(wrongOpArgs, "op", "track.delete");
        const auto wrongOp = toolCall(session, 13, "kantus.state", wrongOpArgs);

        const auto missingOp = toolCall(session, 14, "kantus.state", makeObject());

        const bool ok = static_cast<int>(property(property(badMethod, "error"), "code")) == -32601
                        && static_cast<int>(property(property(badTool, "error"), "code")) == -32602
                        && static_cast<int>(property(property(noName, "error"), "code")) == -32602
                        && isTrue(property(property(wrongOp, "result"), "isError"))
                        && property(envelopeOf(wrongOp), "errorCode").toString()
                               == "rejected.unknown_op"
                        && isTrue(property(property(missingOp, "result"), "isError"))
                        && property(envelopeOf(missingOp), "errorCode").toString()
                               == "rejected.bad_args";

        check("Mcp_UnknownMethodAndToolRejected", ok);
    }

    // 3. kantus.state returns the CommandResult envelope, not a raw state dump.
    {
        auto arguments = makeObject();
        setProp(arguments, "op", "state.get");

        const auto response = toolCall(session, 21, "kantus.state", arguments);
        const auto result = property(response, "result");
        const auto envelope = envelopeOf(response);
        const auto readback = property(envelope, "readback");

        const bool ok = ! isTrue(property(result, "isError"))
                        && property(envelope, "status").toString() == "applied"
                        && property(envelope, "stateClass").toString() == "document"
                        && isIntegral(property(envelope, "revision"))
                        && static_cast<juce::int64>(property(envelope, "revision")) > 0
                        && isIntegral(property(envelope, "undoDepth"))
                        && isIntegral(property(envelope, "redoDepth"))
                        && isIntegral(property(readback, "revision"))
                        && isIntegral(property(readback, "undoDepth"));

        check("Mcp_StateToolReturnsEnvelope", ok);
    }

    // 4. kantus.track op track.create goes through CommandService: one undo step,
    //    an applied_verified envelope and the new track id.
    {
        const int undoBefore = undoDepthOf(session);
        const int tracksBefore = te::getAudioTracks(edit).size();

        auto args = makeObject();
        setProp(args, "name", "MCP Track");
        setProp(args, "kind", "midi");

        auto arguments = makeObject();
        setProp(arguments, "op", "track.create");
        setProp(arguments, "args", args);
        setProp(arguments, "requestId", "mcp-self-create");

        const auto response = toolCall(session, 31, "kantus.track", arguments);
        const auto envelope = envelopeOf(response);
        const auto readback = property(envelope, "readback");
        const auto trackId = property(readback, "trackId").toString();

        const bool ok = ! isTrue(property(property(response, "result"), "isError"))
                        && property(envelope, "status").toString() == "applied_verified"
                        && trackId.isNotEmpty()
                        && findTrackById(edit, trackId) != nullptr
                        && te::getAudioTracks(edit).size() == tracksBefore + 1
                        && undoDepthOf(session) == undoBefore + 1;

        check("Mcp_TrackCreateMapsToCommandService", ok);
    }

    // 4b. The MCP midi tool accepts an array of notes. This is the path that
    //     used to crash the server inside the array validator.
    {
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", "MCP Notes Track");
        setProp(trackArgs, "kind", "midi");

        auto trackRequest = makeObject();
        setProp(trackRequest, "op", "track.create");
        setProp(trackRequest, "args", trackArgs);

        const auto trackResponse = toolCall(session, 32, "kantus.track", trackRequest);
        const auto trackId = property(property(envelopeOf(trackResponse), "readback"),
                                      "trackId").toString();

        auto start = makeObject();
        setProp(start, "bar", 1);

        auto clipArgs = makeObject();
        setProp(clipArgs, "trackId", trackId);
        setProp(clipArgs, "name", "MCP Notes Clip");
        setProp(clipArgs, "start", start);
        setProp(clipArgs, "lengthBars", 1);

        auto clipRequest = makeObject();
        setProp(clipRequest, "op", "clip.createMidi");
        setProp(clipRequest, "args", clipArgs);

        const auto clipResponse = toolCall(session, 33, "kantus.clip", clipRequest);
        const auto clipId = property(property(envelopeOf(clipResponse), "readback"),
                                     "clipId").toString();

        auto note = makeObject();
        setProp(note, "pitch", 64);
        setProp(note, "startBeat", 0.0);
        setProp(note, "lengthBeats", 0.5);
        setProp(note, "velocity", 90);

        juce::Array<juce::var> notes;
        notes.add(note);

        auto noteArgs = makeObject();
        setProp(noteArgs, "clipId", clipId);
        setProp(noteArgs, "notes", juce::var(notes));

        auto noteRequest = makeObject();
        setProp(noteRequest, "op", "midi.addNotes");
        setProp(noteRequest, "args", noteArgs);

        const auto noteResponse = toolCall(session, 34, "kantus.midi", noteRequest);
        const auto noteEnvelope = envelopeOf(noteResponse);

        const bool ok = trackId.isNotEmpty()
                        && clipId.isNotEmpty()
                        && property(noteEnvelope, "status").toString() == "applied_verified"
                        && static_cast<int>(property(property(noteEnvelope, "readback"),
                                                     "noteCount")) == 1
                        && ! isTrue(property(property(noteResponse, "result"), "isError"));

        check("Mcp_MidiAddNotesAcceptsArray", ok);
    }

    // 5. Read-only mode rejects writes with rejected.unsafe before CommandService,
    //    and leaves the session untouched. Reads still work.
    {
        const int undoBefore = undoDepthOf(session);
        const int tracksBefore = te::getAudioTracks(edit).size();

        auto args = makeObject();
        setProp(args, "name", "MCP Read-Only Track");
        setProp(args, "kind", "audio");

        auto arguments = makeObject();
        setProp(arguments, "op", "track.create");
        setProp(arguments, "args", args);

        const auto writeResponse = toolCall(session, 41, "kantus.track", arguments, true);
        const auto writeEnvelope = envelopeOf(writeResponse);

        auto readArguments = makeObject();
        setProp(readArguments, "op", "state.get");
        const auto readResponse = toolCall(session, 42, "kantus.state", readArguments, true);
        const auto readEnvelope = envelopeOf(readResponse);

        const bool ok = isTrue(property(property(writeResponse, "result"), "isError"))
                        && property(writeEnvelope, "status").toString() == "rejected"
                        && property(writeEnvelope, "errorCode").toString() == "rejected.unsafe"
                        && property(writeEnvelope, "requestId").toString() == "41"
                        && te::getAudioTracks(edit).size() == tracksBefore
                        && undoDepthOf(session) == undoBefore
                        && ! isTrue(property(property(readResponse, "result"), "isError"))
                        && property(readEnvelope, "status").toString() == "applied";

        check("Mcp_ReadOnlyRejectsWrites", ok);
    }

    // 6. Notifications never receive a response.
    {
        const auto initialized = processLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})",
                                             session, false);
        const auto initNotification = processLine(R"({"jsonrpc":"2.0","method":"initialize","params":{}})",
                                                  session, false);
        const auto pingNotification = processLine(R"({"jsonrpc":"2.0","method":"ping"})",
                                                  session, false);
        const auto exitNotification = processLine(R"({"jsonrpc":"2.0","method":"exit"})",
                                                  session, false);

        check("Mcp_NotificationHasNoResponse",
              initialized.isVoid() && initNotification.isVoid()
                  && pingNotification.isVoid() && exitNotification.isVoid());
    }

    // 7. No AI surface: no tool name and no op mentions ai, model or chat.
    {
        const auto toolsVar = toolsOf(session);
        const auto* tools = toolsVar.getArray();
        bool ok = tools != nullptr
                  && tools->size() == static_cast<int>(mcp::toolDefinitions().size());

        if (tools != nullptr)
        {
            for (const auto& entry : *tools)
            {
                if (containsBannedWord(property(entry, "name").toString()))
                    ok = false;

                const auto opList = property(property(property(entry, "inputSchema"),
                                                      "properties"),
                                             "op");

                if (auto* values = property(opList, "enum").getArray())
                    for (const auto& value : *values)
                        if (containsBannedWord(value.toString()))
                            ok = false;
            }
        }

        check("Mcp_NoAiTool", ok);
    }

    // 8. The journal is local and optional: written only to the given path, one
    //    JSON object per request/response, and nothing is written when disabled.
    {
        const juce::File journal = tempDir.getChildFile("mcp-journal.jsonl");
        journal.deleteFile();

        const bool optionalOk = getMcpJournalFile(session) == juce::File{}
                                && ! journal.existsAsFile();

        setMcpJournalFile(session, journal);
        const bool pathOk = getMcpJournalFile(session).getFullPathName()
                            == journal.getFullPathName();

        auto arguments = makeObject();
        setProp(arguments, "op", "state.get");
        toolCall(session, 81, "kantus.state", arguments);

        const bool written = journal.existsAsFile() && journal.getSize() > 0;
        const auto contents = journal.loadFileAsString();

        juce::StringArray lines;
        lines.addLines(contents);

        juce::var entry;
        const bool parsed = lines.size() >= 1
                            && juce::JSON::parse(lines[0], entry).wasOk();

        const bool shapeOk = parsed
                             && property(entry, "request").isString()
                             && property(entry, "response").isObject()
                             && property(property(property(entry, "response"), "result"),
                                         "content")
                                    .isArray();

        const bool localOk = ! contents.containsIgnoreCase("http://")
                             && ! contents.containsIgnoreCase("https://")
                             && ! contents.containsIgnoreCase("ws://");

        const auto sizeBefore = journal.getSize();
        setMcpJournalFile(session, juce::File{});
        toolCall(session, 82, "kantus.state", arguments);
        const bool disabledOk = journal.getSize() == sizeBefore;

        check("Mcp_JournalIsLocalOnly",
              optionalOk && pathOk && written && shapeOk && localOk && disabledOk);

        setMcpJournalFile(session, juce::File{});
    }

#if JUCE_WINDOWS
    // 9. The real stdio server, spawned as a child process, answers the same
    //    contract over the wire. This is the path that used to block on stdin.
    {
        juce::StringArray requests;
        requests.add(R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})");
        requests.add(R"({"jsonrpc":"2.0","id":2,"method":"tools/list","params":{}})");
        requests.add(R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"kantus.track","arguments":{"op":"track.create","args":{"name":"MCP Spawn","kind":"midi"},"requestId":"spawn-1"}}})");
        requests.add(R"({"jsonrpc":"2.0","method":"exit"})");

        const auto run = runSpawnedMcpServer(requests);

        bool sawInitialize = false;
        bool sawTools = false;
        bool sawTrack = false;

        for (const auto& line : run.stdoutLines) {
            juce::var response;

            if (juce::JSON::parse(line, response).failed() || ! response.isObject())
                continue;

            const int id = property(response, "id").toString().getIntValue();

            if (id == 1) {
                const auto result = property(response, "result");
                sawInitialize = property(result, "protocolVersion").toString() == "2025-06-18"
                                && property(property(result, "serverInfo"), "name").toString()
                                       .isNotEmpty();
            } else if (id == 2) {
                sawTools = property(property(response, "result"), "tools").size()
                           == static_cast<int>(mcp::toolDefinitions().size());
            } else if (id == 3) {
                const auto envelope = envelopeOf(response);
                sawTrack = property(envelope, "status").toString() == "applied_verified"
                           && property(property(envelope, "readback"), "trackId").toString().isNotEmpty()
                           && ! isTrue(property(property(response, "result"), "isError"));
            }
        }

        check("Mcp_SpawnedStdioServerServesRequests",
              run.launched && run.exited && run.exitCode == 0
                  && sawInitialize && sawTools && sawTrack);
    }

    // Audit32 2.1: the spawned stdio server runs offline and accepts the transport flags that
    // used to reach runMcpServer and fail as unknown arguments.
    {
        juce::StringArray requests;
        requests.add(R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})");
        requests.add(R"({"jsonrpc":"2.0","method":"exit"})");

        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusAudit21RunDir_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        juce::StringArray extra;
        extra.add("--run-dir");
        extra.add(runDir.getFullPathName());
        extra.add("--pid");
        extra.add("12345");
        const auto run = runSpawnedMcpServer(requests, extra);

        bool initialized = false;

        for (const auto& line : run.stdoutLines) {
            juce::var response;

            if (juce::JSON::parse(line, response).failed() || ! response.isObject())
                continue;

            if (property(response, "id").toString().getIntValue() == 1)
                initialized = property(property(response, "result"), "protocolVersion").toString()
                                  == "2025-06-18";
        }

        check("Audit32 2.1 the stdio spawn is offline and accepts run-dir and pid",
              run.launched && run.exited && run.exitCode == 0 && initialized
                  && run.commandLine.contains("--offline"));
    }

    // Audit32 2.6: the same JSON-RPC id must not replay the first call's result.
    {
        const auto stamp = juce::String(juce::Time::currentTimeMillis() % 100000);
        const auto nameOne = "Audit32 Idem One " + stamp;
        const auto nameTwo = "Audit32 Idem Two " + stamp;

        const auto createArguments = [](const juce::String& name) {
            auto inner = makeObject();
            setProp(inner, "name", name);
            setProp(inner, "kind", "midi");
            auto args = makeObject();
            setProp(args, "op", "track.create");
            setProp(args, "args", inner);
            return args;
        };

        const auto first = toolCall(session, 777, "kantus.track", createArguments(nameOne));
        const auto second = toolCall(session, 777, "kantus.track", createArguments(nameTwo));
        std::vector<te::AudioTrack*> made;

        for (auto* track : te::getAudioTracks(session.getEdit()))
            if (track->getName() == nameOne || track->getName() == nameTwo)
                made.push_back(track);

        const bool ok = made.size() == 2
                        && property(envelopeOf(first), "status").toString() == "applied_verified"
                        && property(envelopeOf(second), "status").toString() == "applied_verified";
        check("Audit32 2.6 the same JSON-RPC id runs both commands", ok);

        for (auto* track : made)
            if (te::getAllTracks(session.getEdit()).contains(track))
                session.getProjectController().deleteTrack(*track);
    }

    // Audit32 2.1: a headless session uses a per-process temp folder and deletes only that.
    {
        juce::File parent;
        juce::File perProcess;

        {
            AudioSession headless(false);
            perProcess = headless.getEngine().getTemporaryFileManager().getTempDirectory();
            parent = perProcess.getParentDirectory();
            parent.createDirectory();
            parent.getChildFile("keep.tmp").replaceWithText("keep");
            perProcess.createDirectory();
            perProcess.getChildFile("probe.tmp").replaceWithText("x");
        }

        const bool ok = perProcess.getFileName().startsWith("pid-")
                        && perProcess.isAChildOf(parent)
                        && ! perProcess.getChildFile("probe.tmp").exists()
                        && parent.getChildFile("keep.tmp").existsAsFile();
        parent.getChildFile("keep.tmp").deleteFile();
        check("Audit32 2.1 a headless temp dir is a pid subfolder and only it is deleted", ok);
    }

    // 10. The pipe reader returns every line of a single burst and still hands
    //     over a last line that never got a newline before reporting EOF.
    testAudit32_2_2PipePollerReturnsEveryLine(check);
#endif

    resetMcpProtocolState(session);
    tempDir.deleteRecursively();
}

} // namespace kantus::tests
