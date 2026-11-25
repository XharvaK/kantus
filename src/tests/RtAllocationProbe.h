#pragma once

#include <atomic>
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

/** Counters for the transcendental calls inside the DSP inner loops.

    The self-tests use them to prove that a per-sample std::pow, std::tan, std::sin
    or std::log10 is really gone after a performance change, instead of trusting a
    visual scan of the source. Each increment is one relaxed add on the calling
    thread; the call it counts costs at least an order of magnitude more, so the
    probe stays far below one percent of the loop it measures.

    The header is deliberately free of JUCE and Tracktion so the DSP sources can
    include it in every build (there is no separate test configuration). */
struct DspOpCounters {
    std::atomic<std::uint64_t> powCalls { 0 };
    std::atomic<std::uint64_t> tanCalls { 0 };
    std::atomic<std::uint64_t> tanhCalls { 0 };
    std::atomic<std::uint64_t> sinCalls { 0 };
    std::atomic<std::uint64_t> lfoSinCalls { 0 };
    std::atomic<std::uint64_t> log10Calls { 0 };
    std::atomic<std::uint64_t> minScanSteps { 0 };
    std::atomic<std::uint64_t> voiceSamples { 0 };
    std::atomic<std::uint64_t> spectrumRingWrites { 0 };

    void reset() noexcept;
};

/** The single process-wide counter block. */
DspOpCounters& dspOpCounters() noexcept;

inline void countPowCall() noexcept { dspOpCounters().powCalls.fetch_add(1u, std::memory_order_relaxed); }
inline void countTanCall() noexcept { dspOpCounters().tanCalls.fetch_add(1u, std::memory_order_relaxed); }
inline void countTanhCall() noexcept { dspOpCounters().tanhCalls.fetch_add(1u, std::memory_order_relaxed); }
inline void countSinCall() noexcept { dspOpCounters().sinCalls.fetch_add(1u, std::memory_order_relaxed); }
inline void countLfoSinCall() noexcept { dspOpCounters().lfoSinCalls.fetch_add(1u, std::memory_order_relaxed); }
inline void countLog10Call() noexcept { dspOpCounters().log10Calls.fetch_add(1u, std::memory_order_relaxed); }
inline void countMinScanStep() noexcept { dspOpCounters().minScanSteps.fetch_add(1u, std::memory_order_relaxed); }
inline void countVoiceSample() noexcept { dspOpCounters().voiceSamples.fetch_add(1u, std::memory_order_relaxed); }
inline void countSpectrumRingWrites(std::uint64_t n) noexcept { dspOpCounters().spectrumRingWrites.fetch_add(n, std::memory_order_relaxed); }

} // namespace kantus::tests
