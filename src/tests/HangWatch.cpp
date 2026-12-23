#include "tests/HangWatch.h"

#include <array>
#include <iostream>

#include <windows.h>
// after windows.h
#include <dbghelp.h>

#pragma comment(lib, "dbghelp.lib")

namespace kantus::tests {

namespace {

/** The return addresses of another thread. It stands still meanwhile and may hold any lock, so
    nothing here allocates or prints. */
int stackOf(HANDLE thread, std::array<DWORD64, 48>& frames)
{
    if (SuspendThread(thread) == static_cast<DWORD>(-1))
        return 0;

    CONTEXT context {};
    context.ContextFlags = CONTEXT_FULL;
    int count = 0;

    if (GetThreadContext(thread, &context) != 0) {
        while (count < static_cast<int>(frames.size()) && context.Rip != 0) {
            frames[static_cast<std::size_t>(count++)] = context.Rip;
            DWORD64 base = 0;
            if (auto* function = RtlLookupFunctionEntry(context.Rip, &base, nullptr)) {
                void* data = nullptr;
                DWORD64 frame = 0;
                RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, function, &context, &data, &frame, nullptr);
            } else {
                context.Rip = *reinterpret_cast<DWORD64*>(context.Rsp);
                context.Rsp += sizeof(DWORD64);
            }
        }
    }

    ResumeThread(thread);
    return count;
}

} // namespace

HangWatch::HangWatch(int seconds)
    : juce::Thread("KantusHangWatch"), limitMs(seconds * 1000), watched(GetCurrentThreadId()),
      lastSeen(juce::Time::getMillisecondCounter())
{
    startTimer(500);
    startThread();
}

HangWatch::~HangWatch()
{
    stopTimer();
    stopThread(2000);
}

void HangWatch::run()
{
    while (! threadShouldExit()) {
        wait(1000);
        const auto silentMs = static_cast<int>(juce::Time::getMillisecondCounter() - lastSeen.load());
        if (threadShouldExit() || silentMs < limitMs)
            continue;

        const auto thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, watched);
        if (thread == nullptr)
            return;

        const auto process = GetCurrentProcess();
        SymInitialize(process, nullptr, TRUE);
        SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
        std::cout << "HANG: nothing has moved for " << silentMs / 1000 << " s. The message thread is here:" << std::endl;

        for (int look = 0; look < 3; ++look) {
            std::array<DWORD64, 48> frames {};
            const int count = stackOf(thread, frames);
            std::cout << "  look " << look + 1 << std::endl;

            for (int i = 0; i < count; ++i) {
                alignas(SYMBOL_INFO) char room[sizeof(SYMBOL_INFO) + 512] {};
                auto* symbol = reinterpret_cast<SYMBOL_INFO*>(room);
                symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
                symbol->MaxNameLen = 511;
                DWORD64 past = 0;
                if (! SymFromAddr(process, frames[static_cast<std::size_t>(i)], &past, symbol))
                    continue;

                IMAGEHLP_LINE64 line {};
                line.SizeOfStruct = sizeof(line);
                DWORD column = 0;
                std::cout << "    " << symbol->Name;
                if (SymGetLineFromAddr64(process, frames[static_cast<std::size_t>(i)], &column, &line))
                    std::cout << "  " << juce::String(line.FileName).fromLastOccurrenceOf("\\", false, false) << ":" << line.LineNumber;
                std::cout << std::endl;
            }
            wait(150);
        }

        CloseHandle(thread);
        return;
    }
}

} // namespace kantus::tests
