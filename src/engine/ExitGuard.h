#pragma once

#include <functional>
#include <thread>

namespace kantus {

/**
    Calls a function when it still exists after a while.

    The app leaves one behind when it closes: a plugin or a driver that never lets go would keep an
    invisible Kantus running, and that one keeps the next Kantus from starting. Its thread starts at once,
    because a program that cannot close may not be able to start threads any more.
*/
class ExitGuard final {
public:
    ExitGuard(int milliseconds, std::function<void()> whenLate);
    ~ExitGuard();

    /** Ends this program at once unless it has closed by itself by then. */
    static void closeWithin(int milliseconds);

private:
    void* gone = nullptr;
    std::thread watcher;

    ExitGuard(const ExitGuard&) = delete;
    ExitGuard& operator=(const ExitGuard&) = delete;
};

} // namespace kantus
