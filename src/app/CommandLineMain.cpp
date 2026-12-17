#include "app/CommandLineMain.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/LoopbackServer.h"
#include "engine/ProjectController.h"

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <optional>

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

void writeConsoleLine(const juce::String& text)
{
#if JUCE_WINDOWS
    const juce::String line = text + "\n";
    const auto utf8 = line.toUTF8();
    const DWORD len = static_cast<DWORD>(std::strlen(utf8.getAddress()));

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);

    if (hOut == INVALID_HANDLE_VALUE || hOut == nullptr || GetFileType(hOut) == FILE_TYPE_UNKNOWN)
    {
        if (AttachConsole(ATTACH_PARENT_PROCESS))
        {
            hOut = CreateFileA("CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, 0, nullptr);

            if (hOut != INVALID_HANDLE_VALUE)
            {
                DWORD written = 0;
                WriteFile(hOut, utf8.getAddress(), len, &written, nullptr);
                CloseHandle(hOut);
                return;
            }
        }
    }
    else
    {
        DWORD written = 0;
        WriteFile(hOut, utf8.getAddress(), len, &written, nullptr);
    }
#else
    std::fwrite(text.toRawUTF8(), 1, text.getNumBytesAsUTF8(), stdout);
    std::fputc('\n', stdout);
#endif
}

void writeErrorLine(const juce::String& text)
{
#if JUCE_WINDOWS
    const juce::String line = text + "\n";
    const auto utf8 = line.toUTF8();
    const DWORD len = static_cast<DWORD>(std::strlen(utf8.getAddress()));
    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);

    if (hErr != INVALID_HANDLE_VALUE && hErr != nullptr && GetFileType(hErr) != FILE_TYPE_UNKNOWN)
    {
        DWORD written = 0;
        WriteFile(hErr, utf8.getAddress(), len, &written, nullptr);
    }
#else
    std::fwrite(text.toRawUTF8(), 1, text.getNumBytesAsUTF8(), stderr);
    std::fputc('\n', stderr);
#endif
}

juce::String compactJson(const juce::var& value)
{
    return juce::JSON::toString(value, true);
}

void fillDepth(AudioSession& session, CommandResult& result)
{
    result.undoDepth = session.getEdit().getUndoManager().getUndoDescriptions().size();
    result.redoDepth = session.getEdit().getUndoManager().getRedoDescriptions().size();
}

int emitUsageError(AudioSession* session, const juce::String& message, bool jsonToStdout = true)
{
    CommandResult result;
    result.status = "rejected";
    result.stateClass = "document";
    result.revision = session != nullptr ? session->getDocumentRevision() : 0;
    if (session != nullptr)
        fillDepth(*session, result);
    result.errorCode = "rejected.bad_args";
    result.errorMessage = message;

    if (jsonToStdout)
        writeConsoleLine(compactJson(result.toVar()));
    else
        writeErrorLine(message);

    return 2;
}

juce::String usageText()
{
    return "Usage: Kantus --state | --command <id> [json] | --command-schema | --list "
           "[--dry-run] [--confirm] [--expected-revision <n>] [--request-id <id>] [--json <path>]";
}

juce::File resolveCliFile(const juce::String& path)
{
    juce::File file(path);

    if (! juce::File::isAbsolutePath(path))
        file = juce::File::getCurrentWorkingDirectory().getChildFile(path);

    return file;
}

enum class Mode {
    none,
    state,
    command,
    schema,
    list
};

struct ParsedCliArgs {
    Mode mode = Mode::none;
    juce::String commandId;
    juce::String argsText;
    juce::String requestId;
    juce::String jsonPath;
    bool dryRun = false;
    bool confirm = false;
    bool offline = false;
    juce::File runDirOverride;
    int pidOverride = -1;
    std::optional<std::uint64_t> expectedRevision;
    juce::String usageError;
};

ParsedCliArgs parseCliArgs(const juce::StringArray& args)
{
    ParsedCliArgs parsed;

    auto setMode = [&parsed](Mode newMode) {
        if (parsed.mode != Mode::none)
        {
            parsed.usageError = "Only one of --state, --command, --command-schema or --list may be used.";
            return;
        }

        parsed.mode = newMode;
    };

    for (int i = 0; i < args.size() && parsed.usageError.isEmpty(); ++i)
    {
        const auto argument = args[i];
        const auto trimmed = argument.trim();

        if (trimmed == "--state")
        {
            setMode(Mode::state);
        }
        else if (trimmed == "--command")
        {
            if (i + 1 >= args.size() || args[i + 1].startsWith("--"))
            {
                parsed.usageError = "Missing command id after --command.";
                break;
            }

            setMode(Mode::command);
            parsed.commandId = args[++i];
        }
        else if (trimmed == "--args")
        {
            if (i + 1 >= args.size())
            {
                parsed.usageError = "Missing JSON after --args.";
                break;
            }

            if (parsed.argsText.isNotEmpty())
            {
                parsed.usageError = "Command arguments were supplied more than once.";
                break;
            }

            parsed.argsText = args[++i];
        }
        else if (trimmed == "--command-schema")
        {
            setMode(Mode::schema);
        }
        else if (trimmed == "--list")
        {
            setMode(Mode::list);
        }
        else if (trimmed == "--dry-run")
        {
            parsed.dryRun = true;
        }
        else if (trimmed == "--offline")
        {
            parsed.offline = true;
        }
        else if (trimmed == "--run-dir")
        {
            if (i + 1 >= args.size())
            {
                parsed.usageError = "Missing path after --run-dir.";
                break;
            }

            parsed.runDirOverride = resolveCliFile(args[++i]);
        }
        else if (trimmed == "--pid")
        {
            if (i + 1 >= args.size())
            {
                parsed.usageError = "Missing number after --pid.";
                break;
            }

            parsed.pidOverride = args[++i].getIntValue();
        }
        else if (trimmed == "--confirm")
        {
            parsed.confirm = true;
        }
        else if (trimmed == "--expected-revision")
        {
            if (i + 1 >= args.size())
            {
                parsed.usageError = "Missing number after --expected-revision.";
                break;
            }

            const auto number = args[++i].trim();

            if (number.isEmpty() || ! number.containsOnly("0123456789"))
            {
                parsed.usageError = "--expected-revision must be a non-negative integer.";
                break;
            }

            parsed.expectedRevision = static_cast<std::uint64_t>(number.getLargeIntValue());
        }
        else if (trimmed == "--request-id")
        {
            if (i + 1 >= args.size())
            {
                parsed.usageError = "Missing value after --request-id.";
                break;
            }

            parsed.requestId = args[++i];

            if (parsed.requestId.isEmpty())
            {
                parsed.usageError = "--request-id must not be empty.";
                break;
            }
        }
        else if (trimmed == "--json")
        {
            if (i + 1 >= args.size())
            {
                parsed.usageError = "Missing path after --json.";
                break;
            }

            parsed.jsonPath = args[++i];
        }
        else if (trimmed.startsWithChar('{'))
        {
            if (parsed.argsText.isNotEmpty())
            {
                parsed.usageError = "Command arguments were supplied more than once.";
                break;
            }

            parsed.argsText = trimmed;
        }
        else if (i == 0 && trimmed.endsWithIgnoreCase(".exe"))
        {
            // Tolerate callers that pass the executable as argv[0].
        }
        else
        {
            parsed.usageError = "Unknown argument: " + argument;
        }
    }

    if (parsed.usageError.isEmpty() && parsed.mode == Mode::none)
        parsed.usageError = usageText();

    if (parsed.usageError.isEmpty() && parsed.mode != Mode::command)
    {
        if (parsed.dryRun || parsed.confirm || parsed.expectedRevision.has_value()
            || parsed.requestId.isNotEmpty() || parsed.argsText.isNotEmpty())
            parsed.usageError = "--dry-run, --confirm, --expected-revision, --request-id and "
                                "command arguments require --command.";
    }

    return parsed;
}

std::optional<int> tryRunAgainstLiveDiscovery(const ParsedCliArgs& parsed)
{
    if (parsed.offline)
        return std::nullopt;

    const auto live = LoopbackServer::readLiveDiscovery(parsed.runDirOverride, parsed.pidOverride);
    if (! live.has_value())
        return std::nullopt;

    auto payload = juce::var(new juce::DynamicObject());
    auto* object = payload.getDynamicObject();
    object->setProperty("id", parsed.mode == Mode::state ? juce::var("state.get")
                         : parsed.mode == Mode::schema ? juce::var("schema.list")
                         : parsed.mode == Mode::list ? juce::var("command.list")
                                                     : juce::var(parsed.commandId));

    if (parsed.mode == Mode::command)
    {
        juce::var parsedArgs;

        if (parsed.argsText.isNotEmpty())
        {
            const auto parseResult = juce::JSON::parse(parsed.argsText, parsedArgs);

            if (parseResult.failed())
            {
                CommandResult result;
                result.status = "rejected";
                result.stateClass = "document";
                result.requestId = parsed.requestId;
                result.errorCode = "rejected.bad_args";
                result.errorMessage = "Invalid JSON arguments: "
                                      + parseResult.getErrorMessage();

                const auto json = compactJson(result.toVar());
                writeConsoleLine(json);

                if (parsed.jsonPath.isNotEmpty())
                    resolveCliFile(parsed.jsonPath).replaceWithText(json);

                return 1;
            }
        }

        object->setProperty("args", parsedArgs.isVoid() ? juce::var(new juce::DynamicObject())
                                                        : parsedArgs);

        if (parsed.requestId.isNotEmpty())
            object->setProperty("requestId", parsed.requestId);

        if (parsed.expectedRevision.has_value())
            object->setProperty("expectedRevision",
                                static_cast<juce::int64>(*parsed.expectedRevision));

        object->setProperty("dryRun", parsed.dryRun);
        object->setProperty("confirm", parsed.confirm);
    }

    int httpStatus = 0;
    const auto response = LoopbackServer::postJson(*live, "/command", payload, &httpStatus);

    if (response.isVoid() || httpStatus == 0)
    {
        writeErrorLine("Kantus: the live instance did not answer.");
        return 1;
    }

    const auto json = compactJson(response);
    writeConsoleLine(json);

    if (parsed.jsonPath.isNotEmpty())
    {
        const auto file = resolveCliFile(parsed.jsonPath);

        if (! file.replaceWithText(json))
            writeErrorLine("Could not write JSON to " + file.getFullPathName());
    }

    juce::String status;

    if (auto* responseObject = response.getDynamicObject())
        status = responseObject->getProperty("status").toString();

    return (status == "applied" || status == "applied_verified" || status == "runtime")
               ? 0
               : 1;
}

int runOfflineCommandLine(AudioSession& session, const ParsedCliArgs& parsed)
{
    CommandService service(session);
    juce::var output;
    int exitCode = 0;

    switch (parsed.mode)
    {
        case Mode::state:
            output = service.getState();
            break;

        case Mode::schema:
            output = service.getSchema();
            break;

        case Mode::list:
            output = service.listCommands();
            break;

        case Mode::command:
        {
            juce::var parsedArgs;

            if (parsed.argsText.isNotEmpty())
            {
                const auto parseResult = juce::JSON::parse(parsed.argsText, parsedArgs);

                if (parseResult.failed())
                {
                    CommandResult result;
                    result.status = "rejected";
                    result.stateClass = "document";
                    result.requestId = parsed.requestId;
                    result.revision = session.getDocumentRevision();
                    fillDepth(session, result);
                    result.errorCode = "rejected.bad_args";
                    result.errorMessage = "Invalid JSON arguments: "
                                          + parseResult.getErrorMessage();
                    output = result.toVar();
                    exitCode = 1;
                    break;
                }
            }

            const auto result = service.execute(parsed.commandId,
                                                parsedArgs,
                                                parsed.requestId,
                                                parsed.expectedRevision,
                                                parsed.dryRun,
                                                parsed.confirm);
            output = result.toVar();
            exitCode = (result.status == "applied"
                        || result.status == "applied_verified"
                        || result.status == "runtime")
                           ? 0
                           : 1;

            if (parsed.commandId == "render.export"
                && ! parsed.dryRun
                && result.status == "applied")
            {
                auto* readback = result.readback.getDynamicObject();
                const auto jobId = readback != nullptr
                                       ? readback->getProperty("jobId").toString()
                                       : juce::String();

                if (jobId.isNotEmpty())
                {
                    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();

                    for (;;)
                    {
                        if (messageManager != nullptr)
                            messageManager->runDispatchLoopUntil(10);

                        auto statusArgs = juce::var(new juce::DynamicObject());
                        statusArgs.getDynamicObject()->setProperty("jobId", jobId);

                        const auto status = service.execute("render.status", statusArgs);
                        output = status.toVar();

                        auto* statusReadback = status.readback.getDynamicObject();
                        const auto state = statusReadback != nullptr
                                               ? statusReadback->getProperty("state").toString()
                                               : juce::String();

                        if (state != "running")
                        {
                            exitCode = state == "succeeded" ? 0 : 1;
                            break;
                        }
                    }
                }
            }
            break;
        }

        case Mode::none:
            break;
    }

    const auto json = compactJson(output);
    writeConsoleLine(json);

    if (parsed.jsonPath.isNotEmpty())
    {
        const auto file = resolveCliFile(parsed.jsonPath);

        if (! file.replaceWithText(json))
            writeErrorLine("Could not write JSON to " + file.getFullPathName());
    }

    return exitCode;
}

} // namespace

bool isCommandLineRequest(const juce::StringArray& args)
{
    return args.contains("--state")
           || args.contains("--command")
           || args.contains("--command-schema")
           || args.contains("--list");
}

int runCommandLine(AudioSession& session, const juce::StringArray& args)
{
    const auto parsed = parseCliArgs(args);

    if (parsed.usageError.isNotEmpty())
        return emitUsageError(&session, parsed.usageError);

    if (const auto liveExitCode = tryRunAgainstLiveDiscovery(parsed))
        return *liveExitCode;

    return runOfflineCommandLine(session, parsed);
}

int runCommandLine(const juce::StringArray& args)
{
    const auto parsed = parseCliArgs(args);

    if (parsed.usageError.isNotEmpty())
        return emitUsageError(nullptr, parsed.usageError);

    if (const auto liveExitCode = tryRunAgainstLiveDiscovery(parsed))
        return *liveExitCode;

    AudioSession headless(false);
    return runOfflineCommandLine(headless, parsed);
}

} // namespace kantus
