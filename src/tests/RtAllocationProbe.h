#pragma once

#include "dsp/DspOpCounters.h"

#include <cstdint>

namespace kantus::tests {

/** Counts the heap allocations made by the calling thread while this object is alive.

    The counter is thread-local, so allocations made by other threads (the device
    thread, the message thread during a test, or a reader thread) are not counted.
    Scopes nest: the destructor restores the counter that was active before. */
class ScopedAllocationCounter final {
public:
    ScopedAllocationCounter() noexcept;
    ~ScopedAllocationCounter() noexcept;

    ScopedAllocationCounter(const ScopedAllocationCounter&) = delete;
    ScopedAllocationCounter& operator=(const ScopedAllocationCounter&) = delete;

    /** Allocations made by this thread since the counter was created. */
    std::uint64_t getCount() const noexcept { return count; }

private:
    std::uint64_t count = 0;
    std::uint64_t* previous = nullptr;
};

} // namespace kantus::tests
