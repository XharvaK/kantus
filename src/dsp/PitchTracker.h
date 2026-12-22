#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace kantus {

/** Tells the pitch of one sound. The audio thread writes into a lock-free ring, and the message
    thread reads the pitch from it with YIN and a parabolic refinement. */
class PitchTracker {
public:
    struct Reading {
        bool valid = false;
        float freqHz = 0.0f;
        int midiNote = 69;
        float centsOffset = 0.0f;
    };

    PitchTracker() noexcept { clear(); }

    /** Audio thread. A second channel is mixed in; pass nullptr for a mono sound. */
    void write(const float* left, const float* right, int numSamples) noexcept;
    void clear() noexcept;

    void setSampleRate(double newRate) noexcept { sampleRate.store(newRate, std::memory_order_relaxed); }

    Reading read() const noexcept;

    std::uint32_t getWritePosForTest() const noexcept { return writePos.load(std::memory_order_relaxed); }

private:
    static constexpr int ringSize = 4096;

    std::array<std::atomic<float>, ringSize> ring;
    std::atomic<std::uint32_t> writePos { 0 };
    std::atomic<double> sampleRate { 48000.0 };
};

} // namespace kantus
