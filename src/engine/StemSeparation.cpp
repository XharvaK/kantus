#include "engine/StemSeparation.h"
#include "engine/RenderThreading.h"

#include <juce_events/juce_events.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <exception>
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
#endif

namespace kantus {
namespace {

constexpr double kFallbackSampleRate = 48000.0;
constexpr double kFallbackBeats = 16.0;

juce::String quoteJson (const juce::String& text)
{
    return juce::JSON::toString (juce::var (text));
}

juce::String makeModelForPreset (StemSeparationClient::Preset preset, const juce::String& requested)
{
    if (preset == StemSeparationClient::Preset::sixStems)
        return "htdemucs_6s";

    const auto trimmed = requested.trim();
    if (trimmed.equalsIgnoreCase ("htdemucs_ft"))
        return "htdemucs_ft";

    return "htdemucs";
}

juce::String quoteWindowsArgument (const juce::String& arg)
{
    juce::String out = "\"";
    int backslashes = 0;

    for (int i = 0; i < arg.length(); ++i)
    {
        const auto c = arg[i];

        if (c == '\\')
        {
            ++backslashes;
        }
        else if (c == '"')
        {
            out << juce::String::repeatedString ("\\", backslashes * 2 + 1) << '"';
            backslashes = 0;
        }
        else
        {
            if (backslashes > 0)
            {
                out << juce::String::repeatedString ("\\", backslashes);
                backslashes = 0;
            }

            out << juce::String::charToString (c);
        }
    }

    if (backslashes > 0)
        out << juce::String::repeatedString ("\\", backslashes * 2);

    out << '"';
    return out;
}

/** Real process link: launches the sidecar and appends commands to its control file.
    A6-19: stdout and stderr are read from separate pipes so Python warnings and tracebacks
    never corrupt the JSON lines on stdout. */
class ProcessTransport final : public StemSeparationClient::SidecarTransport
{
public:
    explicit ProcessTransport (juce::File controlFileToUse)
        : controlFile (std::move (controlFileToUse))
    {
    }

    ~ProcessTransport() override
    {
        stop (true);
    }

    bool begin (const juce::StringArray& arguments, juce::String* error) override
    {
        controlFile.deleteFile();
        if (!controlFile.create().wasOk() && !controlFile.existsAsFile())
        {
            if (error != nullptr)
                *error = "Could not create the stem sidecar control file";
            return false;
        }

#if JUCE_WINDOWS
        juce::String commandLine;

        for (int i = 0; i < arguments.size(); ++i)
        {
            if (i > 0)
                commandLine << " ";

            commandLine << quoteWindowsArgument (arguments[i]);
        }

        const juce::ScopedLock sl (ioLock);
        closeHandlesLocked();

        SECURITY_ATTRIBUTES security {};

        security.nLength = sizeof (security);
        security.bInheritHandle = TRUE;

        HANDLE outRead = nullptr;
        HANDLE outWrite = nullptr;
        HANDLE errRead = nullptr;
        HANDLE errWrite = nullptr;

        const auto closeAll = [&] {
            if (outRead != nullptr) CloseHandle (outRead);
            if (outWrite != nullptr) CloseHandle (outWrite);
            if (errRead != nullptr) CloseHandle (errRead);
            if (errWrite != nullptr) CloseHandle (errWrite);
        };

        if (! CreatePipe (&outRead, &outWrite, &security, 0)
            || ! SetHandleInformation (outRead, HANDLE_FLAG_INHERIT, 0)
            || ! CreatePipe (&errRead, &errWrite, &security, 0)
            || ! SetHandleInformation (errRead, HANDLE_FLAG_INHERIT, 0))
        {
            closeAll();

            if (error != nullptr)
                *error = "Could not start the stem sidecar process";

            return false;
        }

        HANDLE nul = CreateFileW (L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  &security, OPEN_EXISTING, 0, nullptr);

        STARTUPINFOW startup {};
        startup.cb = sizeof (startup);
        startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
        startup.hStdOutput = outWrite;
        startup.hStdError = errWrite;
        startup.hStdInput = nul;

        PROCESS_INFORMATION processInfo {};
        std::wstring mutableCommand (commandLine.toWideCharPointer());
        const BOOL started = CreateProcessW (nullptr, mutableCommand.data(), nullptr, nullptr,
                                             TRUE, CREATE_NO_WINDOW, nullptr, nullptr,
                                             &startup, &processInfo);

        if (nul != nullptr)
            CloseHandle (nul);

        CloseHandle (outWrite);
        CloseHandle (errWrite);

        if (! started)
        {
            if (outRead != nullptr) CloseHandle (outRead);
            if (errRead != nullptr) CloseHandle (errRead);

            if (error != nullptr)
                *error = "Could not start the stem sidecar process";

            return false;
        }

        CloseHandle (processInfo.hThread);
        processHandle = processInfo.hProcess;
        stdoutPipe = outRead;
        stderrPipe = errRead;
        return true;
#else
        juce::ignoreUnused (arguments);
        if (error != nullptr)
            *error = "Could not start the stem sidecar process";
        return false;
#endif
    }

    bool writeText (const juce::String& text) override
    {
        if (!controlFile.existsAsFile() && !controlFile.create().wasOk())
            return false;

        // The sidecar may hold the file open for a poll; retry a sharing hiccup.
        for (int attempt = 0; attempt < 5; ++attempt)
        {
            if (controlFile.appendText (text, false, false, "\n"))
                return true;

            juce::Thread::sleep (5);
        }

        return false;
    }

    int readBytes (char* destination, int maxBytes) override
    {
        if (destination == nullptr || maxBytes <= 0)
            return 0;

        const juce::ScopedLock sl (ioLock);
        return readPipeLocked (stdoutPipe, destination, maxBytes);
    }

    int readErrorBytes (char* destination, int maxBytes) override
    {
        if (destination == nullptr || maxBytes <= 0)
            return 0;

        const juce::ScopedLock sl (ioLock);
        return readPipeLocked (stderrPipe, destination, maxBytes);
    }

    bool isProcessAlive() const override
    {
        const juce::ScopedLock sl (ioLock);
#if JUCE_WINDOWS
        return processHandle != nullptr
               && WaitForSingleObject (processHandle, 0) == WAIT_TIMEOUT;
#else
        return false;
#endif
    }

    void stop (bool forceKill) override
    {
        const juce::ScopedLock sl (ioLock);
#if JUCE_WINDOWS
        if (processHandle != nullptr)
        {
            if (WaitForSingleObject (processHandle, 0) == WAIT_TIMEOUT)
            {
                bool shouldKill = forceKill;

                if (! shouldKill)
                    shouldKill = WaitForSingleObject (processHandle, 1500) == WAIT_TIMEOUT;

                if (shouldKill)
                {
                    TerminateProcess (processHandle, 0);
                    WaitForSingleObject (processHandle, 1000);
                }
            }
        }
#endif
        closeHandlesLocked();
    }

private:
    void closeHandlesLocked()
    {
#if JUCE_WINDOWS
        if (processHandle != nullptr)
        {
            CloseHandle (processHandle);
            processHandle = nullptr;
        }

        if (stdoutPipe != nullptr)
        {
            CloseHandle (stdoutPipe);
            stdoutPipe = nullptr;
        }

        if (stderrPipe != nullptr)
        {
            CloseHandle (stderrPipe);
            stderrPipe = nullptr;
        }
#endif
    }

#if JUCE_WINDOWS
    int readPipeLocked (HANDLE pipe, char* destination, int maxBytes) const
    {
        if (pipe == nullptr)
            return 0;

        DWORD available = 0;

        if (! PeekNamedPipe (pipe, nullptr, 0, nullptr, &available, nullptr))
            return 0;

        if (available == 0)
        {
            if (processHandle != nullptr
                && WaitForSingleObject (processHandle, 0) == WAIT_OBJECT_0)
                return 0;

            return -1;
        }

        const DWORD toRead = available < static_cast<DWORD> (maxBytes)
                                 ? available
                                 : static_cast<DWORD> (maxBytes);
        DWORD bytesRead = 0;

        if (! ReadFile (pipe, destination, toRead, &bytesRead, nullptr))
            return 0;

        return static_cast<int> (bytesRead);
    }
#endif

    juce::File controlFile;
    mutable juce::CriticalSection ioLock;
#if JUCE_WINDOWS
    HANDLE processHandle = nullptr;
    HANDLE stdoutPipe = nullptr;
    HANDLE stderrPipe = nullptr;
#endif
};

} // namespace

//==============================================================================
StemSeparationClient::StemSeparationClient (te::Edit& editToUse)
    : edit (editToUse)
{
}

StemSeparationClient::~StemSeparationClient()
{
    shuttingDown.store (true, std::memory_order_release);
    aliveToken->store (false, std::memory_order_release);
    stopTimer();

    cancel();

    if (worker.joinable())
    {
        if (workerExitStatus.has_value())
            te::signalThreadShouldExit (worker.get_id());

        worker.join();
        workerExitStatus.reset();
    }

    MessageThreadRenderStatus::releaseOrphans();
    cleanupJobArtifacts();

    {
        const juce::ScopedLock sl (transportLock);
        if (transport != nullptr)
        {
            transport->writeText ("{\"cmd\":\"quit\"}");
            transport->stop (true);
            transport.reset();
        }
    }

    if (sessionControlFile != juce::File{})
    {
        const auto controlDir = sessionControlFile.getParentDirectory();
        sessionControlFile.deleteFile();
        controlDir.deleteRecursively();
    }
}

//==============================================================================
juce::String StemSeparationClient::presetName (Preset preset)
{
    switch (preset)
    {
        case Preset::twoStems:   return "2stems";
        case Preset::fourStems:  return "4stems";
        case Preset::sixStems:   return "6stems";
    }

    return "4stems";
}

bool StemSeparationClient::presetFromName (const juce::String& name, Preset& presetOut)
{
    const auto trimmed = name.trim();

    if (trimmed == "2stems" || trimmed == "2")
    {
        presetOut = Preset::twoStems;
        return true;
    }

    if (trimmed == "4stems" || trimmed == "4")
    {
        presetOut = Preset::fourStems;
        return true;
    }

    if (trimmed == "6stems" || trimmed == "6")
    {
        presetOut = Preset::sixStems;
        return true;
    }

    return false;
}

int StemSeparationClient::stemCount (Preset preset)
{
    switch (preset)
    {
        case Preset::twoStems:   return 2;
        case Preset::fourStems:  return 4;
        case Preset::sixStems:   return 6;
    }

    return 4;
}

juce::StringArray StemSeparationClient::presetStemNames (Preset preset)
{
    switch (preset)
    {
        case Preset::twoStems:
            return { "vocals", "no_vocals" };
        case Preset::fourStems:
            return { "drums", "bass", "other", "vocals" };
        case Preset::sixStems:
            return { "drums", "bass", "other", "vocals", "guitar", "piano" };
    }

    return {};
}

juce::String StemSeparationClient::modelForPreset (Preset preset, const juce::String& requestedModel)
{
    return makeModelForPreset (preset, requestedModel);
}

//==============================================================================
StemSeparationClient::Message StemSeparationClient::parseMessage (const juce::String& line)
{
    Message decoded;
    const auto trimmed = line.trim();

    if (trimmed.isEmpty())
    {
        decoded.error = "Empty sidecar line";
        return decoded;
    }

    const auto parsed = juce::JSON::parse (trimmed);
    auto* object = parsed.getDynamicObject();

    if (object == nullptr)
    {
        decoded.error = "Malformed JSON line";
        return decoded;
    }

    decoded.ok = true;
    const auto event = object->getProperty ("event").toString();
    const auto device = object->getProperty ("device").toString();
    decoded.device = device;
    decoded.model = object->getProperty ("model").toString();

    if (object->hasProperty ("gpu"))
    {
        decoded.gpu = static_cast<bool> (object->getProperty ("gpu"));
        decoded.hasGpu = true;
    }
    else if (device.isNotEmpty())
    {
        decoded.gpu = device.containsIgnoreCase ("cuda");
        decoded.hasGpu = true;
    }

    const auto value = object->getProperty ("value");
    if (value.isInt() || value.isInt64() || value.isDouble())
        decoded.progress = static_cast<float> (juce::jlimit (0.0, 1.0, static_cast<double> (value)));

    if (auto* stems = object->getProperty ("stems").getArray())
        for (const auto& stem : *stems)
            decoded.stems.add (stem.toString());

    if (auto* files = object->getProperty ("files").getArray())
        for (const auto& file : *files)
            decoded.files.add (file.toString());

    decoded.message = object->getProperty ("message").toString();
    if (decoded.message.isEmpty())
        decoded.message = object->getProperty ("label").toString();

    if (event == "progress")
    {
        decoded.kind = Message::Kind::progress;
    }
    else if (event == "loaded")
    {
        decoded.kind = Message::Kind::loaded;
    }
    else if (event == "done")
    {
        decoded.kind = Message::Kind::done;
    }
    else if (event == "error")
    {
        decoded.kind = Message::Kind::error;
        decoded.error = decoded.message.isNotEmpty() ? decoded.message
                                                    : juce::String ("The stem sidecar reported an error");
    }
    else if (event.isNotEmpty())
    {
        decoded.kind = Message::Kind::status;
        if (decoded.message.isEmpty())
            decoded.message = event;
    }

    return decoded;
}

//==============================================================================
void StemSeparationClient::setModel (const juce::String& modelName)
{
    const auto trimmed = modelName.trim();
    modelRequest = trimmed.equalsIgnoreCase ("htdemucs_ft") ? "htdemucs_ft" : "htdemucs";
}

juce::String StemSeparationClient::getModel() const
{
    return modelRequest;
}

void StemSeparationClient::setSourceRange (std::optional<te::TimeRange> range)
{
    requestedRange = range;
}

te::TimeRange StemSeparationClient::resolveSourceRange() const
{
    if (requestedRange.has_value()
        && requestedRange->getLength() > te::TimeDuration::fromSeconds (0.0))
        return *requestedRange;

    const auto& editTransport = edit.getTransport();
    const auto loop = editTransport.getLoopRange();
    if (editTransport.looping.get() && loop.getLength() > te::TimeDuration::fromSeconds (0.0))
        return loop;

    if (edit.getLength() > te::TimeDuration::fromSeconds (0.0))
        return { te::TimePosition::fromSeconds (0.0), edit.getLength() };

    const auto end = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (kFallbackBeats));
    return { te::TimePosition::fromSeconds (0.0), end };
}

juce::int64 StemSeparationClient::estimateDiskBytes (te::TimeRange range, Preset preset, double sampleRate)
{
    const double seconds = juce::jmax (0.0, range.getLength().inSeconds());
    const double rate = sampleRate > 7000.0 ? sampleRate : kFallbackSampleRate;
    const double bytes = seconds * rate * 2.0 * 4.0
                         * static_cast<double> (juce::jmax (1, stemCount (preset) + 1));
    return static_cast<juce::int64> (std::ceil (bytes * 1.1));
}

//==============================================================================
bool StemSeparationClient::start (const juce::File& pythonExe,
                                  const juce::File& script,
                                  Preset preset,
                                  const juce::File& outputDir,
                                  juce::String* error)
{
    if (running.load (std::memory_order_acquire))
    {
        if (error != nullptr)
            *error = "A stem separation job is already running";
        return false;
    }

    if (worker.joinable())
    {
        if (workerExitStatus.has_value())
            te::signalThreadShouldExit (worker.get_id());

        worker.join();
        workerExitStatus.reset();
        MessageThreadRenderStatus::releaseOrphans();
    }

    if (!testTransportInjected)
    {
        if (!pythonExe.existsAsFile())
        {
            if (error != nullptr)
                *error = "Python executable not found: " + pythonExe.getFullPathName();
            return false;
        }

        if (!script.existsAsFile())
        {
            if (error != nullptr)
                *error = "Stem engine script not found: " + script.getFullPathName();
            return false;
        }
    }

    if (outputDir == juce::File{})
    {
        if (error != nullptr)
            *error = "No stem output folder was given";
        return false;
    }

    const auto range = resolveSourceRange();
    if (range.getLength() <= te::TimeDuration::fromSeconds (0.001))
    {
        if (error != nullptr)
            *error = "The source range is empty";
        return false;
    }

    JobOptions options;
    options.pythonExe = pythonExe;
    options.script = script;
    options.outputBase = outputDir;
    options.preset = preset;
    options.model = makeModelForPreset (preset, modelRequest);
    options.testTransport = testTransportInjected;

    activeOutputBaseCreated = !outputDir.isDirectory();

    const auto stamp = juce::String (juce::Time::currentTimeMillis()) + "_"
                       + juce::String (juce::Random::getSystemRandom().nextInt (100000));
    options.jobDir = outputDir.getChildFile ("StemJob_" + stamp);

    if (!options.jobDir.createDirectory().wasOk())
    {
        if (error != nullptr)
            *error = "Could not create the stems folder: " + options.jobDir.getFullPathName();
        return false;
    }

    // A6-02: the source render runs on the worker, so start() returns at once.
    options.sourceWav = options.jobDir.getChildFile ("source.wav");

    // The injected-transport seam has no running message loop in the headless protocol
    // tests, so render up front for that test-only path; the real sidecar path renders async.
    if (options.testTransport)
    {
        juce::String renderError;

        if (! renderSourceToWav (edit, range, options.sourceWav, nullptr, {}, &renderError))
        {
            if (error != nullptr)
                *error = renderError.isNotEmpty() ? renderError
                                                  : juce::String ("Could not render the source range");
            options.jobDir.deleteRecursively();
            return false;
        }
    }

    {
        const juce::ScopedLock sl (transportLock);

        if (transport == nullptr || !transport->isProcessAlive())
        {
            if (sessionControlFile == juce::File{} || !sessionControlFile.getParentDirectory().isDirectory())
            {
                const auto controlDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                            .getChildFile ("KantusStemSidecar")
                                            .getChildFile ("Session_" + stamp);
                controlDir.createDirectory();
                sessionControlFile = controlDir.getChildFile ("commands.jsonl");
            }
        }

        options.controlFile = sessionControlFile;
        activeJobDir = options.jobDir;
        activeOutputBase = outputDir;
    }

    {
        const juce::ScopedLock sl (statusLock);
        lastStatusMessage.clear();
    }

    cancelRequested.store (false, std::memory_order_release);
    finishSent.store (false, std::memory_order_release);
    usedGpu.store (false, std::memory_order_release);
    progress.store (0.0f, std::memory_order_release);
    stopTimer();
    idleDeadlineMs = 0.0;
    idleCountdownRunsWhileOpen = false;

    const auto jobGeneration = generation.fetch_add (1, std::memory_order_acq_rel) + 1;

    running.store (true, std::memory_order_release);

    try
    {
        worker = std::thread ([this, options, range, jobGeneration] {
            try
            {
                workerMain (options, range, jobGeneration);
            }
            catch (const std::exception& exception)
            {
                Result failed;
                failed.error = juce::String ("Stem separation failed: ") + exception.what();
                deliverAsync (jobGeneration, failed, {}, range);
            }
            catch (...)
            {
                Result failed;
                failed.error = "Stem separation failed with an unknown error";
                deliverAsync (jobGeneration, failed, {}, range);
            }
        });

        workerExitStatus.emplace (worker.get_id());
    }
    catch (...)
    {
        running.store (false, std::memory_order_release);
        cleanupJobArtifacts();
        if (error != nullptr)
            *error = "Could not start the stem separation worker";
        return false;
    }

    return true;
}

void StemSeparationClient::onFinished (std::function<void (Result)> callback)
{
    finishedCallback = std::move (callback);
}

//==============================================================================
void StemSeparationClient::workerMain (JobOptions options,
                                       te::TimeRange range,
                                       std::uint64_t jobGeneration)
{
    Result result;

    const auto sourceWav = options.sourceWav;
    if (cancelRequested.load (std::memory_order_acquire))
        return;

    // A6-02: render the source range on this worker, with progress and cancellation.
    if (! options.testTransport)
    {
        juce::String renderError;
        if (! renderSourceToWav (edit, range, sourceWav, &cancelRequested,
                                 [this] (float value) {
                                     progress.store (juce::jlimit (0.0f, 0.99f, value),
                                                     std::memory_order_release);
                                 },
                                 &renderError))
        {
            if (cancelRequested.load (std::memory_order_acquire))
                return;

            result.error = renderError.isNotEmpty() ? renderError
                                                    : juce::String ("Could not render the source range");
            deliverAsync (jobGeneration, result, {}, range);
            return;
        }
    }

    if (cancelRequested.load (std::memory_order_acquire))
        return;

    if (! sourceWav.existsAsFile())
    {
        result.error = "The rendered source range is missing";
        deliverAsync (jobGeneration, result, {}, range);
        return;
    }

    bool needsLoad = false;
    juce::String transportError;
    if (!ensureTransport (options, needsLoad, transportError))
    {
        result.error = transportError;
        deliverAsync (jobGeneration, result, {}, range);
        return;
    }

    if (cancelRequested.load (std::memory_order_acquire))
        return;

    if (needsLoad)
        sendCommandLine ("{\"cmd\":\"load\",\"model\":" + quoteJson (options.model) + "}");

    const auto separateLine = juce::String ("{\"cmd\":\"separate\",\"input\":")
                              + quoteJson (sourceWav.getFullPathName())
                              + ",\"output\":" + quoteJson (options.jobDir.getFullPathName())
                              + ",\"preset\":" + quoteJson (presetName (options.preset))
                              + ",\"model\":" + quoteJson (options.model) + "}";

    if (!sendCommandLine (separateLine))
    {
        result.error = "Could not send the separation command to the sidecar";
        deliverAsync (jobGeneration, result, {}, range);
        return;
    }

    SidecarTransport* link = nullptr;
    {
        const juce::ScopedLock sl (transportLock);
        link = transport.get();
    }

    if (link == nullptr)
    {
        result.error = "The stem sidecar is not running";
        deliverAsync (jobGeneration, result, {}, range);
        return;
    }

    std::string pendingLine;
    std::string stdoutChunk;
    std::size_t stdoutChunkPos = 0;
    std::string pendingErrorLine;
    std::deque<juce::String> stderrLines;
    bool haveResult = false;

    const auto drainStderr = [&] {
        char errorBuffer[4096];

        for (;;)
        {
            const int got = link->readErrorBytes (errorBuffer, static_cast<int> (sizeof (errorBuffer)));

            if (got <= 0)
                break;

            for (int i = 0; i < got; ++i)
            {
                const char c = errorBuffer[i];

                if (c == '\r')
                    continue;

                if (c == '\n')
                {
                    const auto line = juce::String (pendingErrorLine.c_str()).trimEnd();
                    pendingErrorLine.clear();

                    if (line.isNotEmpty())
                    {
                        stderrLines.push_back (line);

                        while (stderrLines.size() > 20)
                            stderrLines.pop_front();
                    }
                }
                else
                {
                    pendingErrorLine.push_back (c);
                }
            }
        }
    };

    while (!cancelRequested.load (std::memory_order_acquire))
    {
        drainStderr();

        if (stdoutChunkPos >= stdoutChunk.size())
        {
            char chunkBuffer[4096];
            const int chunkBytes = link->readBytes (chunkBuffer, static_cast<int> (sizeof (chunkBuffer)));

            if (chunkBytes < 0)
            {
                juce::Thread::sleep (2);
                continue;
            }

            if (chunkBytes == 0)
            {
                if (! link->isProcessAlive())
                {
                    drainStderr();

                    if (! haveResult && ! pendingLine.empty())
                    {
                        const auto message = parseMessage (juce::String (pendingLine.c_str()));
                        pendingLine.clear();

                        if (message.ok && message.kind == Message::Kind::error)
                        {
                            result.error = message.error.isNotEmpty() ? message.error
                                                                      : juce::String ("The stem sidecar failed");
                            haveResult = true;
                        }
                    }

                    if (! haveResult)
                        result.error = "The stem sidecar stopped before reporting a result";
                    break;
                }

                juce::Thread::sleep (2);
                continue;
            }

            stdoutChunk.assign (chunkBuffer, static_cast<std::size_t> (chunkBytes));
            stdoutChunkPos = 0;
        }

        const char byte = stdoutChunk[stdoutChunkPos++];

        if (byte == '\r')
            continue;

        if (byte != '\n')
        {
            pendingLine.push_back (byte);
            continue;
        }

        const auto message = parseMessage (juce::String (pendingLine.c_str()));
        pendingLine.clear();

        if (!message.ok)
        {
            const juce::ScopedLock sl (statusLock);
            lastStatusMessage = message.error;
            continue;
        }

        switch (message.kind)
        {
            case Message::Kind::progress:
                progress.store (juce::jlimit (0.0f, 0.99f, message.progress),
                                std::memory_order_release);
                break;

            case Message::Kind::loaded:
                modelLoaded.store (true, std::memory_order_release);
                usedGpu.store (message.gpu, std::memory_order_release);
                {
                    const juce::ScopedLock sl (statusLock);
                    lastStatusMessage = message.message;
                }
                break;

            case Message::Kind::done:
            {
                result.success = true;
                result.stems = message.stems;
                result.usedGpu = message.hasGpu ? message.gpu
                                                : usedGpu.load (std::memory_order_acquire);
                progress.store (1.0f, std::memory_order_release);

                if (message.message.isNotEmpty())
                {
                    const juce::ScopedLock sl (statusLock);
                    lastStatusMessage = message.message;
                }

                if (!message.files.isEmpty())
                {
                    for (const auto& path : message.files)
                    {
                        const juce::File file (path);
                        if (file.existsAsFile())
                            result.files.push_back (file);
                    }
                }

                if (result.files.empty())
                {
                    for (const auto& stem : message.stems)
                    {
                        const auto file = options.jobDir.getChildFile (stem + ".wav");
                        if (file.existsAsFile())
                            result.files.push_back (file);
                    }
                }

                if (result.files.empty())
                {
                    result.success = false;
                    result.error = "The sidecar finished but produced no stem files";
                }
                else if (result.stems.isEmpty())
                {
                    for (const auto& file : result.files)
                        result.stems.add (file.getFileNameWithoutExtension());
                }

                haveResult = true;
                break;
            }

            case Message::Kind::error:
                result.error = message.error.isNotEmpty() ? message.error
                                                          : juce::String ("The stem sidecar failed");
                haveResult = true;
                break;

            case Message::Kind::status:
                if (message.message.isNotEmpty())
                {
                    const juce::ScopedLock sl (statusLock);
                    lastStatusMessage = message.message;
                }
                break;

            case Message::Kind::none:
                break;
        }

        if (haveResult)
            break;
    }

    if (cancelRequested.load (std::memory_order_acquire))
        return;

    if (!haveResult && result.error.isEmpty())
        result.error = "The stem separation was interrupted";

    if (result.success && result.files.empty())
    {
        result.success = false;
        result.error = "The sidecar finished but produced no stem files";
    }

    drainStderr();

    if (! pendingErrorLine.empty())
    {
        const auto line = juce::String (pendingErrorLine.c_str()).trimEnd();
        pendingErrorLine.clear();

        if (line.isNotEmpty())
        {
            stderrLines.push_back (line);

            while (stderrLines.size() > 20)
                stderrLines.pop_front();
        }
    }

    if (! result.success && ! stderrLines.empty())
    {
        juce::StringArray tail;

        for (const auto& line : stderrLines)
            tail.add (line);

        const auto stderrText = tail.joinIntoString ("\n");

        if (result.error.isNotEmpty())
            result.error << "\n" << stderrText;
        else
            result.error = stderrText;

        const juce::ScopedLock sl (statusLock);
        lastStatusMessage = result.error;
    }

    deliverAsync (jobGeneration, result, result.files, range);
}

bool StemSeparationClient::ensureTransport (const JobOptions& options,
                                            bool& needsLoad,
                                            juce::String& error)
{
    const juce::ScopedLock sl (transportLock);

    if (cancelRequested.load (std::memory_order_acquire))
    {
        error = "Cancelled";
        return false;
    }

    if (transport != nullptr && transport->isProcessAlive())
    {
        needsLoad = !modelLoaded.load (std::memory_order_acquire);
        return true;
    }

    if (options.testTransport)
    {
        error = "The injected stem sidecar transport is not running";
        return false;
    }

    if (transport != nullptr)
    {
        transport->stop (true);
        transport.reset();
        modelLoaded.store (false, std::memory_order_release);
    }

    if (!sessionControlFile.getParentDirectory().isDirectory())
        sessionControlFile.getParentDirectory().createDirectory();

    auto link = createProcessTransport (sessionControlFile);
    if (link == nullptr)
    {
        error = "Could not create the stem sidecar transport";
        return false;
    }

    juce::StringArray arguments;
    arguments.add (options.pythonExe.getFullPathName());
    arguments.add (options.script.getFullPathName());
    arguments.add ("--control");
    arguments.add (sessionControlFile.getFullPathName());

    juce::String launchError;
    if (!link->begin (arguments, &launchError))
    {
        error = launchError.isNotEmpty() ? launchError
                                         : juce::String ("Could not launch the stem sidecar");
        return false;
    }

    transport = std::move (link);
    modelLoaded.store (false, std::memory_order_release);
    needsLoad = true;
    return true;
}

void StemSeparationClient::deliverAsync (std::uint64_t jobGeneration,
                                         Result result,
                                         std::vector<juce::File> producedFiles,
                                         te::TimeRange range)
{
    auto token = aliveToken;

    juce::MessageManager::callAsync ([this, token, jobGeneration, result, producedFiles, range]() mutable {
        if (!token->load (std::memory_order_acquire))
            return;

        if (generation.load (std::memory_order_acquire) != jobGeneration)
            return;

        if (cancelRequested.load (std::memory_order_acquire))
            return;

        if (finishSent.exchange (true, std::memory_order_acq_rel))
            return;

        if (result.success)
        {
            juce::StringArray paths;
            for (const auto& file : producedFiles)
                paths.add (file.getFullPathName());

            juce::String importError;
            auto imported = importStems (edit, paths, range, &importError);

            if (imported.empty())
            {
                result.success = false;
                result.error = importError.isNotEmpty() ? importError
                                                        : juce::String ("Could not import the separated stems");
            }
            else
            {
                result.files = imported;
            }
        }

        cleanupJobArtifacts();
        running.store (false, std::memory_order_release);

        if (!result.success)
        {
            result.files.clear();
            progress.store (0.0f, std::memory_order_release);
        }

        if (!shuttingDown.load (std::memory_order_acquire) && finishedCallback)
            finishedCallback (result);

        // A6-20: the idle countdown starts when the job finishes, whether or not the panel is open.
        finishIdleTimerIfNeeded (true);
    });
}

//==============================================================================
void StemSeparationClient::cancel()
{
    if (!running.load (std::memory_order_acquire))
        return;

    cancelRequested.store (true, std::memory_order_release);
    stopTimer();

    if (worker.joinable() && workerExitStatus.has_value())
        te::signalThreadShouldExit (worker.get_id());

    {
        const juce::ScopedLock sl (transportLock);
        if (transport != nullptr)
            transport->stop (true);
    }

    if (worker.joinable())
    {
        worker.join();
        workerExitStatus.reset();
    }

    MessageThreadRenderStatus::releaseOrphans();
    generation.fetch_add (1, std::memory_order_acq_rel);

    {
        const juce::ScopedLock sl (transportLock);
        if (transport != nullptr)
        {
            transport->stop (true);
            transport.reset();
        }
    }

    modelLoaded.store (false, std::memory_order_release);

    const bool wasRunning = running.exchange (false, std::memory_order_acq_rel);
    cleanupJobArtifacts();

    if (!wasRunning)
        return;

    if (finishSent.exchange (true, std::memory_order_acq_rel))
        return;

    if (!shuttingDown.load (std::memory_order_acquire) && finishedCallback)
    {
        Result result;
        result.error = "Cancelled";
        finishedCallback (result);
    }
}

void StemSeparationClient::cleanupJobArtifacts()
{
    juce::File jobDir;
    juce::File outputBase;
    bool baseWasCreated = false;

    {
        const juce::ScopedLock sl (transportLock);
        jobDir = activeJobDir;
        outputBase = activeOutputBase;
        baseWasCreated = activeOutputBaseCreated;
        activeJobDir = juce::File{};
        activeOutputBase = juce::File{};
        activeOutputBaseCreated = false;
    }

    if (jobDir != juce::File{})
        jobDir.deleteRecursively();

    if (baseWasCreated
        && outputBase != juce::File{}
        && outputBase.isDirectory()
        && outputBase.findChildFiles (juce::File::findFilesAndDirectories, true).isEmpty())
    {
        outputBase.deleteRecursively();
    }
}

//==============================================================================
void StemSeparationClient::panelOpened()
{
    panelOpen = true;
    idleCountdownRunsWhileOpen = false;
    stopTimer();
    idleDeadlineMs = 0.0;
}

void StemSeparationClient::panelClosed()
{
    panelOpen = false;
    finishIdleTimerIfNeeded();
}

void StemSeparationClient::setIdleTimeoutSeconds (double seconds)
{
    idleTimeoutSeconds = juce::jmax (0.0, seconds);

    if (isTimerRunning() && (! panelOpen || idleCountdownRunsWhileOpen)
        && modelLoaded.load (std::memory_order_acquire))
        startIdleCountdown();
}

void StemSeparationClient::pumpIdleForTests()
{
    idleTick();
}

void StemSeparationClient::timerCallback()
{
    idleTick();
}

void StemSeparationClient::idleTick()
{
    if (! modelLoaded.load (std::memory_order_acquire)
        || (panelOpen && ! idleCountdownRunsWhileOpen))
    {
        stopTimer();
        idleDeadlineMs = 0.0;
        return;
    }

    if (running.load (std::memory_order_acquire))
    {
        startIdleCountdown();
        return;
    }

    const double now = juce::Time::getMillisecondCounterHiRes();
    if (now + 0.5 < idleDeadlineMs)
    {
        const auto remainingMs = static_cast<int> (juce::jlimit (1.0, 60000.0,
                                                                 idleDeadlineMs - now));
        startTimer (remainingMs);
        return;
    }

    performIdleUnload();
}

void StemSeparationClient::performIdleUnload()
{
    stopTimer();
    idleDeadlineMs = 0.0;

    if (!modelLoaded.exchange (false, std::memory_order_acq_rel))
        return;

    ++idleUnloadCount;

    sendCommandLine ("{\"cmd\":\"unload\"}");
    sendCommandLine ("{\"cmd\":\"quit\"}");

    {
        const juce::ScopedLock sl (transportLock);
        if (transport != nullptr)
        {
            transport->stop (true);
            transport.reset();
        }
    }

    running.store (false, std::memory_order_release);
    sessionControlFile.deleteFile();
}

void StemSeparationClient::startIdleCountdown()
{
    idleDeadlineMs = juce::Time::getMillisecondCounterHiRes()
                     + juce::jmax (0.0, idleTimeoutSeconds) * 1000.0;

    const int tickMs = static_cast<int> (juce::jlimit (1.0, 60000.0,
                                                       juce::jmax (1.0, idleTimeoutSeconds * 1000.0)));
    startTimer (tickMs);
}

void StemSeparationClient::finishIdleTimerIfNeeded (bool afterJob)
{
    if (running.load (std::memory_order_acquire)
        || !modelLoaded.load (std::memory_order_acquire))
        return;

    if (panelOpen && ! afterJob)
    {
        stopTimer();
        return;
    }

    idleCountdownRunsWhileOpen = afterJob && panelOpen;
    startIdleCountdown();
}

bool StemSeparationClient::sendCommandLine (const juce::String& line)
{
    const juce::ScopedLock sl (transportLock);

    if (transport == nullptr)
        return false;

    return transport->writeText (line + "\n");
}

juce::String StemSeparationClient::getLastStatusMessage() const
{
    const juce::ScopedLock sl (statusLock);
    return lastStatusMessage;
}

//==============================================================================
void StemSeparationClient::setTransportForTests (std::unique_ptr<SidecarTransport> transportToUse)
{
    const juce::ScopedLock sl (transportLock);

    if (transport != nullptr)
        transport->stop (true);

    transport = std::move (transportToUse);
    testTransportInjected = (transport != nullptr);
}

void StemSeparationClient::setModelLoadedForTests (bool loaded)
{
    modelLoaded.store (loaded, std::memory_order_release);

    if (loaded && !panelOpen && !running.load (std::memory_order_acquire))
        startIdleCountdown();
}

std::unique_ptr<StemSeparationClient::SidecarTransport>
StemSeparationClient::createProcessTransport (const juce::File& controlFile)
{
    return std::make_unique<ProcessTransport> (controlFile);
}

//==============================================================================
bool StemSeparationClient::renderSourceToWav (te::Edit& edit,
                                              te::TimeRange range,
                                              const juce::File& destination,
                                              const std::atomic<bool>* cancelFlag,
                                              const std::function<void (float)>& onProgress,
                                              juce::String* error)
{
    const auto isCancelled = [cancelFlag] {
        return (cancelFlag != nullptr && cancelFlag->load (std::memory_order_acquire))
               || (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit());
    };

    if (isCancelled())
    {
        if (error != nullptr)
            *error = "Render cancelled";
        return false;
    }

    const auto tracks = te::getAllTracks (edit);
    if (tracks.isEmpty())
    {
        if (error != nullptr)
            *error = "No tracks to render";
        return false;
    }

    // Stem sources are rendered from a worker, so the render status hops to the message thread.
    const MessageThreadRenderStatus scopedRender (edit);
    if (!scopedRender.isHeld())
    {
        if (error != nullptr)
            *error = "Render cancelled";
        return false;
    }

    te::Renderer::Parameters params (edit);
    params.destFile = destination;
    params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
    params.bitDepth = 32;
    params.sampleRateForAudio = kFallbackSampleRate;
    params.blockSizeForAudio = 512;
    params.time = range;
    params.tracksToDo = te::toBitSet (tracks);
    params.usePlugins = true;
    params.useMasterPlugins = false;
    params.canRenderInMono = false;
    params.checkNodesForAudio = false;

    destination.deleteFile();

    bool cancelled = false;
    juce::String taskError;
    std::unique_ptr<te::Renderer::RenderTask> task;

    try
    {
        task = std::make_unique<te::Renderer::RenderTask> ("Kantus stem source render", params, nullptr, nullptr);
        task->setCancellationCheck ([cancelFlag] {
            return cancelFlag != nullptr && cancelFlag->load (std::memory_order_acquire);
        });

        while (task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain)
        {
            if (isCancelled())
            {
                task->signalJobShouldExit();
                cancelled = true;
                break;
            }

            if (onProgress)
                onProgress (juce::jlimit (0.0f, 1.0f, task->getCurrentTaskProgress()));
        }

        if (! cancelled)
            taskError = task->errorMessage;
    }
    catch (const std::exception&)
    {
        // The message thread could not be reached because this worker is being asked to exit.
        cancelled = true;
    }

    if (cancelled || isCancelled())
    {
        // The worker is exiting, so the render graph goes back to the message thread via
        // releaseOrphans() after this worker has been joined.
        MessageThreadRenderStatus::orphanRenderTask (std::move (task));
        destination.deleteFile();

        if (error != nullptr)
            *error = "Render cancelled";

        return false;
    }

    task.reset();

    if (onProgress)
        onProgress (1.0f);

    if (!destination.existsAsFile() || destination.getSize() <= 44)
    {
        if (error != nullptr)
            *error = taskError.isNotEmpty() ? taskError
                                            : juce::String ("Render produced no audio");
        destination.deleteFile();
        return false;
    }

    return true;
}

//==============================================================================
std::vector<juce::File> StemSeparationClient::importStems (te::Edit& edit,
                                                           const juce::StringArray& files,
                                                           te::TimeRange sourceRange,
                                                           juce::String* error)
{
    std::vector<juce::File> imported;

    juce::Array<juce::File> sources;
    for (const auto& path : files)
    {
        const juce::File source (path);
        if (source.existsAsFile())
            sources.add (source);
    }

    if (sources.isEmpty())
    {
        if (error != nullptr)
            *error = "No stem files to import";
        return imported;
    }

    juce::File projectRoot;
    if (edit.editFileRetriever)
    {
        const auto editFile = edit.editFileRetriever();
        if (editFile != juce::File{})
            projectRoot = editFile.getParentDirectory();
    }

    juce::String clipId;
    for (auto* track : te::getAudioTracks (edit))
    {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips())
        {
            if (clip == nullptr)
                continue;

            const auto position = clip->getPosition();
            if (position.getEnd() > sourceRange.getStart()
                && position.getStart() < sourceRange.getEnd())
            {
                clipId = clip->itemID.toString();
                break;
            }
        }

        if (clipId.isNotEmpty())
            break;
    }

    clipId = clipId.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_");
    if (clipId.isEmpty())
        clipId = juce::String (juce::Time::currentTimeMillis());

    const juce::File stemFolder = projectRoot != juce::File{}
                                      ? projectRoot.getChildFile ("Stems").getChildFile (clipId)
                                      : juce::File::getSpecialLocation (juce::File::tempDirectory)
                                            .getChildFile ("KantusStems")
                                            .getChildFile (clipId);

    if (!stemFolder.createDirectory().wasOk() && !stemFolder.isDirectory())
    {
        if (error != nullptr)
            *error = "Could not create the stems folder: " + stemFolder.getFullPathName();
        return imported;
    }

    juce::Array<juce::File> targets;
    for (const auto& source : sources)
    {
        const auto target = stemFolder.getChildFile (source.getFileName());

        if (target.existsAsFile() && target != source)
            target.deleteFile();

        if (!target.existsAsFile() && !source.copyFileTo (target))
        {
            if (error != nullptr)
                *error = "Could not copy the stem " + source.getFileName();
            return {};
        }

        targets.add (target);
    }

    // Manifest is best effort: a read-only stem folder must not kill the import.
    {
        auto manifest = std::make_unique<juce::DynamicObject>();
        manifest->setProperty ("sourceStartSeconds", sourceRange.getStart().inSeconds());
        manifest->setProperty ("sourceEndSeconds", sourceRange.getEnd().inSeconds());
        manifest->setProperty ("created", juce::Time::getCurrentTime().toISO8601 (true));
        manifest->setProperty ("clipId", clipId);

        juce::Array<juce::var> stemArray;
        for (const auto& target : targets)
        {
            auto stem = std::make_unique<juce::DynamicObject>();
            stem->setProperty ("name", target.getFileNameWithoutExtension());
            stem->setProperty ("file", target.getFileName());
            stemArray.add (juce::var (stem.release()));
        }
        manifest->setProperty ("stems", stemArray);

        stemFolder.getChildFile ("manifest.json")
            .replaceWithText (juce::JSON::toString (juce::var (manifest.release()), true));
    }

    auto& undoManager = edit.getUndoManager();
    undoManager.beginNewTransaction ("Split Stems");

    const auto startTime = sourceRange.getStart();

    for (const auto& target : targets)
    {
        const te::AudioFile audioFile (edit.engine, target);
        const double fileLength = audioFile.getLength();
        if (fileLength <= 0.0)
            continue;

        auto newTrack = edit.insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (edit),
                                                  nullptr, true);
        if (newTrack == nullptr)
            continue;

        auto* track = newTrack.get();
        auto stemName = target.getFileNameWithoutExtension().replaceCharacter ('_', ' ');
        if (stemName == "no vocals")
            stemName = "No Vocals";
        else if (stemName.isNotEmpty())
            stemName = stemName.substring (0, 1).toUpperCase() + stemName.substring (1);

        track->setName (stemName);

        const double clipLength = juce::jmin (fileLength, sourceRange.getLength().inSeconds());
        if (clipLength <= 0.0)
            continue;

        const auto clipRange = te::TimeRange (startTime,
                                             startTime + te::TimeDuration::fromSeconds (clipLength));

        auto clip = te::insertWaveClip (*track,
                                        stemName,
                                        target,
                                        te::ClipPosition { clipRange, {} },
                                        te::DeleteExistingClips::no);
        if (clip == nullptr)
            continue;

        imported.push_back (target);
    }

    if (imported.empty() && error != nullptr)
        *error = "None of the stems could be added to the edit";

    return imported;
}

} // namespace kantus
