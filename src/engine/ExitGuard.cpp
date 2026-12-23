#include "engine/ExitGuard.h"

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
 #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace kantus {

ExitGuard::ExitGuard(int milliseconds, std::function<void()> whenLate)
    : gone(CreateEventW(nullptr, TRUE, FALSE, nullptr)),
      watcher([event = gone, milliseconds, whenLate = std::move(whenLate)] {
          if (WaitForSingleObject(event, static_cast<DWORD>(milliseconds)) == WAIT_TIMEOUT)
              whenLate();
      })
{
}

ExitGuard::~ExitGuard()
{
    SetEvent(gone);
    watcher.join();
    CloseHandle(gone);
}

void ExitGuard::closeWithin(int milliseconds)
{
    // Never freed: it watches until Windows has taken the program away.
    [[maybe_unused]] static auto* const guard =
        new ExitGuard(milliseconds, [] { TerminateProcess(GetCurrentProcess(), 1); });
}

} // namespace kantus
