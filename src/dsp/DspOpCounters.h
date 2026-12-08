#pragma once

#include <atomic>
#include <cstdint>

#ifndef KANTUS_DSP_OP_COUNTERS
 #define KANTUS_DSP_OP_COUNTERS 0
#endif

namespace kantus::tests {

/** Counters for the transcendental calls inside the DSP inner loops.

    The self-tests use them to prove that a per-sample std::pow, std::tan, std::sin
    or std::log10 is really gone after a performance change, instead of trusting a
    visual scan of the source. In the shipping build (KANTUS_DSP_OP_COUNTERS == 0),
    all count* hooks compile to empty inline no-ops (P1 D-04). */
#if KANTUS_DSP_OP_COUNTERS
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
#else
inline void countPowCall() noexcept {}
inline void countTanCall() noexcept {}
inline void countTanhCall() noexcept {}
inline void countSinCall() noexcept {}
inline void countLfoSinCall() noexcept {}
inline void countLog10Call() noexcept {}
inline void countMinScanStep() noexcept {}
inline void countVoiceSample() noexcept {}
inline void countSpectrumRingWrites(std::uint64_t) noexcept {}
#endif

} // namespace kantus::tests
