#include "tests/RtAllocationProbe.h"

#include <cstdlib>
#include <cstddef>
#include <new>

// This file replaces the global non-aligned operator new and operator delete for
// the whole Kantus executable, not only for the self-tests. That is deliberate:
// the probe has to see every allocation the callbacks could make. It is safe
// because each replacement keeps malloc and free paired, the aligned forms are
// left to the runtime so their _aligned_malloc and _aligned_free pairing is
// untouched, and the only extra work per allocation is one thread-local load
// and a branch.

namespace {

thread_local std::uint64_t* activeCounter = nullptr;

void* allocate(std::size_t size, bool throwOnFailure)
{
    if (activeCounter != nullptr)
        ++*activeCounter;

    const std::size_t bytes = size == 0 ? 1 : size;

    for (;;) {
        if (void* memory = std::malloc(bytes))
            return memory;

        const std::new_handler handler = std::get_new_handler();

        if (handler == nullptr) {
            if (throwOnFailure)
                throw std::bad_alloc();

            return nullptr;
        }

        handler();
    }
}

} // namespace

namespace kantus::tests {

ScopedAllocationCounter::ScopedAllocationCounter() noexcept
    : previous(activeCounter)
{
    activeCounter = &count;
}

ScopedAllocationCounter::~ScopedAllocationCounter() noexcept
{
    activeCounter = previous;
}

void DspOpCounters::reset() noexcept
{
    powCalls.store(0u, std::memory_order_relaxed);
    tanCalls.store(0u, std::memory_order_relaxed);
    tanhCalls.store(0u, std::memory_order_relaxed);
    sinCalls.store(0u, std::memory_order_relaxed);
    lfoSinCalls.store(0u, std::memory_order_relaxed);
    log10Calls.store(0u, std::memory_order_relaxed);
    minScanSteps.store(0u, std::memory_order_relaxed);
    voiceSamples.store(0u, std::memory_order_relaxed);
    spectrumRingWrites.store(0u, std::memory_order_relaxed);
}

DspOpCounters& dspOpCounters() noexcept
{
    static DspOpCounters counters;
    return counters;
}

} // namespace kantus::tests

void* operator new(std::size_t size)
{
    return allocate(size, true);
}

void* operator new[](std::size_t size)
{
    return allocate(size, true);
}

void* operator new(std::size_t size, const std::nothrow_t&) noexcept
{
    try {
        return allocate(size, false);
    } catch (...) {
        return nullptr;
    }
}

void* operator new[](std::size_t size, const std::nothrow_t&) noexcept
{
    try {
        return allocate(size, false);
    } catch (...) {
        return nullptr;
    }
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory, std::size_t) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, const std::nothrow_t&) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory, const std::nothrow_t&) noexcept
{
    std::free(memory);
}
