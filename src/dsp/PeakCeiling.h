#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace kantus {

/** Holds peaks under a ceiling for audio whose next 1.5 ms are known already, so it adds no delay.

    A sample's gain is the smallest that any sample of the next 1.5 ms needs, let go over 60 ms, and
    then averaged over the last 1.5 ms: smooth, and never above what the sample itself needs. Away from
    peaks the gain is exactly 1. Both channels share it, so the picture stays in place.

    prepare() allocates; the rest is for the audio thread, with a fixed cost per sample. */
class PeakCeiling final {
public:
    void prepare(double sampleRate, float ceilingToHold)
    {
        ceiling = ceilingToHold;
        ahead = std::max(1, static_cast<int>(0.0015 * sampleRate));
        release = static_cast<float>(std::exp(-1.0 / (0.06 * std::max(1.0, sampleRate))));

        std::size_t size = 1;
        while (size < static_cast<std::size_t>(ahead) + 2)
            size *= 2;
        lowest.assign(size, {});
        held.assign(static_cast<std::size_t>(ahead), 1.0f);
        reset();
    }

    /** How many samples after the one it is asked about have to be known. */
    int getLookahead() const noexcept { return ahead; }

    /** Before audio that doesn't continue the last: then look() at its first getLookahead() samples. */
    void reset() noexcept
    {
        looked = asked = 0;
        first = last = 0;
        level = 1.0f;
        sum = static_cast<double>(ahead);
        ones = ahead;
        std::fill(held.begin(), held.end(), 1.0f);
    }

    void look(float peak) noexcept
    {
        const float need = ceiling / std::max(ceiling, std::abs(peak));
        const auto mask = static_cast<std::uint32_t>(lowest.size() - 1);
        while (first != last && lowest[(last - 1) & mask].need >= need)
            --last;
        lowest[last++ & mask] = { need, looked++ };
    }

    /** The gain for the next sample, given the peak of the one getLookahead() samples after it. */
    float next(float peakAhead) noexcept
    {
        look(peakAhead);
        const auto mask = static_cast<std::uint32_t>(lowest.size() - 1);
        while (lowest[first & mask].at < asked)
            ++first;

        level = std::min(lowest[first & mask].need, 1.0f - (1.0f - level) * release);
        if (level > 0.99999f)
            level = 1.0f; // or it would come closer for ever
        auto& oldest = held[static_cast<std::size_t>(asked++ % static_cast<std::uint64_t>(ahead))];
        sum += static_cast<double>(level) - static_cast<double>(oldest);
        oldest = level;
        ones = level == 1.0f ? ones + 1 : 0;
        if (ones >= ahead) {
            ones = ahead;
            sum = static_cast<double>(ahead); // free of rounding again
        }
        return static_cast<float>(sum / ahead);
    }

    /** Rounding never lets a sample through. */
    float hold(float sample, float gain) const noexcept { return std::clamp(sample * gain, -ceiling, ceiling); }

private:
    struct Need {
        float need = 1.0f;
        std::uint64_t at = 0;
    };

    int ahead = 1, ones = 1;
    float ceiling = 1.0f, release = 0.0f, level = 1.0f;
    double sum = 1.0;
    std::uint64_t looked = 0, asked = 0;
    std::vector<Need> lowest { Need {} }; ///< a ring of falling minima, oldest first; its size is a power of two
    std::uint32_t first = 0, last = 0;
    std::vector<float> held { 1.0f }; ///< the gains of the last 1.5 ms
};

} // namespace kantus
