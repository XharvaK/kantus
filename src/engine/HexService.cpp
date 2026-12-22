#include "engine/HexService.h"

#include <algorithm>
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

constexpr int kLookEveryMs = 20;
constexpr double kReadyWithinMs = 10000.0;
constexpr int kConnectWithinMs = 2000;
constexpr int kLongestReadyLine = 16 * 1024;
constexpr const char* kAddress = "127.0.0.1";

} // namespace

#if JUCE_WINDOWS

namespace {

struct CloseIt {
    void operator()(HANDLE handle) const noexcept
    {
        if (handle != INVALID_HANDLE_VALUE)
            CloseHandle(handle);
    }
};

using Handle = std::unique_ptr<void, CloseIt>;

/** Kantus's own environment, and Hex kept off the graphics card. */
std::vector<wchar_t> environmentForHex()
{
    std::vector<std::wstring> entries;

    if (auto* all = GetEnvironmentStringsW()) {
        for (const auto* entry = all; *entry != 0; entry += entries.back().size() + 1)
            entries.emplace_back(entry);

        FreeEnvironmentStringsW(all);
    }

    const std::wstring name = L"GGML_DISABLE_VULKAN=";
    std::erase_if(entries, [&](const std::wstring& entry) { return _wcsnicmp(entry.c_str(), name.c_str(), name.size()) == 0; });
    // Windows keeps them sorted, without regard to case.
    const auto place = std::find_if(entries.begin(), entries.end(), [&](const std::wstring& entry) {
        return entry.front() != L'=' && _wcsicmp(entry.c_str(), name.c_str()) > 0;
    });
    entries.insert(place, name + L"1");

    std::vector<wchar_t> block;
    for (const auto& entry : entries)
        block.insert(block.end(), entry.c_str(), entry.c_str() + entry.size() + 1);

    block.push_back(0);
    return block;
}

} // namespace

struct HexService::Process {
    /** Closing the job ends the program and everything it started, also when Kantus itself is ended. */
    Handle job;
    Handle program;
    /** The service runs until this is closed. */
    Handle input;
    Handle output;

    bool isRunning() const { return program != nullptr && WaitForSingleObject(program.get(), 0) == WAIT_TIMEOUT; }

    bool start(const juce::File& file, const juce::String& arguments)
    {
        job.reset(CreateJobObjectW(nullptr, nullptr));
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits {};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;

        if (job == nullptr || ! SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
            return false;

        SECURITY_ATTRIBUTES inherited {};
        inherited.nLength = sizeof(inherited);
        inherited.bInheritHandle = TRUE;

        HANDLE inputRead = nullptr, inputWrite = nullptr, outputRead = nullptr, outputWrite = nullptr;
        const bool hasInput = CreatePipe(&inputRead, &inputWrite, &inherited, 0) != 0;
        const Handle itsInput(inputRead);
        input.reset(inputWrite);
        const bool hasOutput = CreatePipe(&outputRead, &outputWrite, &inherited, 0) != 0;
        const Handle itsOutput(outputWrite);
        output.reset(outputRead);

        if (! hasInput || ! hasOutput || ! SetHandleInformation(input.get(), HANDLE_FLAG_INHERIT, 0)
            || ! SetHandleInformation(output.get(), HANDLE_FLAG_INHERIT, 0))
            return false;

        const Handle nowhere(CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherited, OPEN_EXISTING, 0, nullptr));

        STARTUPINFOW startup {};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
        startup.hStdInput = itsInput.get();
        startup.hStdOutput = itsOutput.get();
        startup.hStdError = nowhere.get();

        PROCESS_INFORMATION started {};
        std::wstring commandLine((file.getFullPathName().quoted() + " " + arguments).toWideCharPointer());
        auto environment = environmentForHex();

        if (! CreateProcessW(file.getFullPathName().toWideCharPointer(), commandLine.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT, environment.data(), nullptr,
                             &startup, &started))
            return false;

        const Handle thread(started.hThread);
        program.reset(started.hProcess);

        if (! AssignProcessToJobObject(job.get(), program.get())) {
            TerminateProcess(program.get(), 1);
            return false;
        }

        ResumeThread(thread.get());
        return true;
    }

    /** The first line it prints, empty when none comes. */
    juce::String readLine(const ShouldStop& shouldStop) const
    {
        const double started = juce::Time::getMillisecondCounterHiRes();
        std::string line;

        while (! shouldStop() && juce::Time::getMillisecondCounterHiRes() - started < kReadyWithinMs) {
            DWORD waiting = 0;
            const bool isOpen = PeekNamedPipe(output.get(), nullptr, 0, nullptr, &waiting, nullptr) != 0;

            if (waiting == 0) {
                if (! isOpen || ! isRunning())
                    return {};

                juce::Thread::sleep(kLookEveryMs);
                continue;
            }

            char letter = 0;
            DWORD got = 0;
            if (! ReadFile(output.get(), &letter, 1, &got, nullptr) || got == 0 || line.size() > kLongestReadyLine)
                return {};

            if (letter == '\n')
                return juce::String::fromUTF8(line.data(), static_cast<int>(line.size())).trim();

            line += letter;
        }

        return {};
    }
};

#else

struct HexService::Process {
    bool isRunning() const { return false; }
    bool start(const juce::File&, const juce::String&) { return false; }
    juce::String readLine(const ShouldStop&) const { return {}; }
};

#endif

//==============================================================================
HexService::HexService() = default;

HexService::~HexService() { stop(); }

int HexService::readyPort(const juce::String& line, juce::String& token)
{
    const auto ready = juce::JSON::parse(line);
    const auto url = ready["url"].toString();
    const auto start = juce::String("http://") + kAddress + ":";

    if (ready["type"].toString() != "ready" || ! url.startsWith(start))
        return 0;

    token = ready["token"].toString();
    const int number = url.substring(start.length()).getIntValue();
    return number > 0 && number < 65536 ? number : 0;
}

bool HexService::start(const juce::File& program, const juce::String& arguments, const ShouldStop& shouldStop)
{
    stop();
    process = std::make_unique<Process>();

    if (process->start(program, arguments))
        port = readyPort(process->readLine(shouldStop), token);

    if (port == 0)
        stop();

    return port != 0;
}

void HexService::stop()
{
    process.reset();
    port = 0;
    token.clear();
}

bool HexService::isRunning() const { return process != nullptr && process->isRunning(); }

HexService::Answer HexService::ask(const juce::String& method, const juce::String& path, const juce::MemoryBlock& wav,
                                   const ShouldStop& shouldStop) const
{
    juce::StreamingSocket socket;
    if (port == 0 || ! socket.connect(kAddress, port, kConnectWithinMs))
        return {};

    juce::String head;
    head << method << " " << path << " HTTP/1.1\r\n"
         << "Host: " << kAddress << ":" << port << "\r\n"
         << "Authorization: Bearer " << token << "\r\n"
         << "Content-Length: " << juce::String(wav.getSize()) << "\r\n";
    if (! wav.isEmpty())
        head << "Content-Type: audio/wav\r\n";
    head << "Connection: close\r\n\r\n";

    juce::MemoryOutputStream request;
    request.write(head.toRawUTF8(), head.getNumBytesAsUTF8());
    request.write(wav.getData(), wav.getSize());
    const int size = static_cast<int>(request.getDataSize());

    if (socket.write(request.getData(), size) != size)
        return {};

    // It closes the connection when the answer is complete.
    std::string received;
    while (! shouldStop()) {
        const int ready = socket.waitUntilReady(true, kLookEveryMs);
        if (ready == 0)
            continue;

        char piece[4096];
        const int got = ready < 0 ? -1 : socket.read(piece, static_cast<int>(sizeof(piece)), false);
        if (got > 0) {
            received.append(piece, static_cast<std::size_t>(got));
            continue;
        }

        const auto headEnd = received.find("\r\n\r\n");
        if (got < 0 || headEnd == std::string::npos)
            return {};

        const auto status = juce::String::fromUTF8(received.data(), static_cast<int>(headEnd))
                                .fromFirstOccurrenceOf(" ", false, false).getIntValue();
        return { status, juce::String::fromUTF8(received.data() + headEnd + 4, static_cast<int>(received.size() - headEnd - 4)) };
    }

    return {};
}

} // namespace kantus
