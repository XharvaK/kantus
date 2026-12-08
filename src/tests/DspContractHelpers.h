#pragma once

// Helpers for the dsp-contract suite (DspContractSelfTests.cpp, spec docs/dsp-spec.md section 7).
// Offline rendering through a Tracktion plugin in chosen block partitions, deterministic signal
// generators, a Blackman-Harris FFT, a 4th-order high-pass for the click test and a tail check.
// Used only from the message thread; nothing here is part of the audio path.

#include <tracktion_engine/tracktion_engine.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include "tests/RtAllocationProbe.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests::dspc {

namespace te = tracktion;

using Signal = juce::AudioBuffer<float>;

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline double dbOf(double linear) noexcept
{
    return linear > 0.0 ? 20.0 * std::log10(linear) : -200.0;
}

inline double linearOf(double db) noexcept
{
    return std::pow(10.0, db / 20.0);
}

/** Deterministic white noise in [-1, 1). xorshift64, so every run sees the same samples. */
class Noise final {
public:
    explicit Noise(std::uint64_t seed) noexcept : state(seed != 0 ? seed : 0x9E3779B97F4A7C15ull) {}

    float next() noexcept
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return static_cast<float>(static_cast<double>(state >> 11) * (2.0 / 9007199254740992.0) - 1.0);
    }

private:
    std::uint64_t state;
};

inline Signal makeSine(int numSamples, double freq, double amplitude, double sr, double phase = 0.0)
{
    Signal signal(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const auto value = static_cast<float>(amplitude * std::sin(kTwoPi * freq * static_cast<double>(i) / sr + phase));
        signal.setSample(0, i, value);
        signal.setSample(1, i, value);
    }

    return signal;
}

/** Sine plus white noise, the broadband stimulus for the block-size test. */
inline Signal makeBroadband(int numSamples, double sr, std::uint64_t seed)
{
    Signal signal = makeSine(numSamples, 220.0, 0.25, sr);
    Noise noise(seed);

    for (int i = 0; i < numSamples; ++i) {
        const auto value = static_cast<float>(0.06 * noise.next());
        signal.setSample(0, i, signal.getSample(0, i) + value);
        signal.setSample(1, i, signal.getSample(1, i) + static_cast<float>(0.06 * noise.next()));
    }

    return signal;
}

inline Signal makeNoise(int numSamples, double amplitude, std::uint64_t seed)
{
    Signal signal(2, numSamples);
    Noise noise(seed);

    for (int i = 0; i < numSamples; ++i) {
        signal.setSample(0, i, static_cast<float>(amplitude * noise.next()));
        signal.setSample(1, i, static_cast<float>(amplitude * noise.next()));
    }

    return signal;
}

/** Linear ramp of a knob used by the sweeps. Ramps from a to b over `length` samples starting at
    `start`, back from b to a over the same length starting at `returnStart`. A zero length is a step. */
inline double sweepValue(double a, double b, std::int64_t pos, std::int64_t start, std::int64_t returnStart,
                         std::int64_t length) noexcept
{
    const auto ramp = [](double from, double to, std::int64_t p, std::int64_t s, std::int64_t len) {
        if (len <= 0)
            return p >= s ? to : from;
        const double t = std::clamp(static_cast<double>(p - s) / static_cast<double>(len), 0.0, 1.0);
        return from + (to - from) * t;
    };

    if (pos < start)
        return a;
    if (pos < returnStart)
        return ramp(a, b, pos, start, length);
    return ramp(b, a, pos, returnStart, length);
}

//==============================================================================
// Rendering.

struct RenderOptions {
    /** Block sizes, cycled. Empty means one block of maxBlock. Every size must be <= maxBlock. */
    std::vector<int> pattern;

    /** Positions where a block must start (automation and note events). Sorted. */
    std::vector<std::int64_t> boundaries;

    /** Called before each block with the block's first sample. Automation and MIDI go here. */
    std::function<void(std::int64_t, te::MidiMessageArray&)> beforeBlock;

    /** Calls applyToBuffer with a zero-sample block after every block (T3). */
    bool zeroBlockAfterEach = false;

    /** When set, heap allocations made inside applyToBuffer are added to this counter (T3). */
    std::uint64_t* allocations = nullptr;
};

/** Renders `input` through `plugin` into `output` (same length, stereo). The plugin must be initialised
    at `sr` with a block size of at least maxBlock. */
inline void renderPlugin(te::Plugin& plugin, const Signal& input, Signal& output, double sr, int maxBlock,
                         const RenderOptions& options)
{
    const auto total = static_cast<std::int64_t>(input.getNumSamples());
    Signal block(2, maxBlock);
    std::size_t boundaryIndex = 0;
    std::size_t patternIndex = 0;
    std::int64_t position = 0;

    while (position < total) {
        while (boundaryIndex < options.boundaries.size() && options.boundaries[boundaryIndex] <= position)
            ++boundaryIndex;

        std::int64_t limit = total;
        if (boundaryIndex < options.boundaries.size())
            limit = std::min(limit, options.boundaries[boundaryIndex]);

        int wanted = maxBlock;
        if (! options.pattern.empty())
            wanted = options.pattern[patternIndex++ % options.pattern.size()];

        const auto count = static_cast<int>(std::min<std::int64_t>(std::max(1, std::min(wanted, maxBlock)),
                                                                   limit - position));

        te::MidiMessageArray midi;
        if (options.beforeBlock)
            options.beforeBlock(position, midi);

        // The host hands applyToBuffer a buffer sized to the block, so the scratch buffer is too.
        block.setSize(2, count, true, false, true);
        for (int c = 0; c < 2; ++c)
            block.copyFrom(c, 0, input, c, static_cast<int>(position), count);

        const auto range = te::TimeRange(te::TimePosition::fromSeconds(static_cast<double>(position) / sr),
                                         te::TimePosition::fromSeconds(static_cast<double>(position + count) / sr));

        {
            std::uint64_t allocations = 0;
            {
                ScopedAllocationCounter counter;
                te::PluginRenderContext context(&block, 0, count, &midi, 0.0, range, true, false, false, false);
                plugin.applyToBuffer(context);
                allocations = counter.getCount();
            }
            if (options.allocations != nullptr)
                *options.allocations += allocations;
        }

        if (options.zeroBlockAfterEach) {
            te::MidiMessageArray none;
            te::PluginRenderContext zero(&block, 0, 0, &none, 0.0, range, true, false, false, false);
            plugin.applyToBuffer(zero);
        }

        for (int c = 0; c < 2; ++c)
            output.copyFrom(c, static_cast<int>(position), block, c, 0, count);

        position += count;
    }
}

//==============================================================================
// Measurements.

/** RMS over both channels of samples [from, to). */
inline double rmsOver(const Signal& s, int from, int to) noexcept
{
    double sum = 0.0;
    int count = 0;

    for (int c = 0; c < s.getNumChannels(); ++c) {
        const float* data = s.getReadPointer(c);
        for (int i = std::max(0, from); i < std::min(to, s.getNumSamples()); ++i) {
            sum += static_cast<double>(data[i]) * static_cast<double>(data[i]);
            ++count;
        }
    }

    return count > 0 ? std::sqrt(sum / static_cast<double>(count)) : 0.0;
}

/** Largest absolute sample over both channels of [from, to). */
inline double peakOver(const Signal& s, int from, int to) noexcept
{
    double peak = 0.0;

    for (int c = 0; c < s.getNumChannels(); ++c) {
        const float* data = s.getReadPointer(c);
        for (int i = std::max(0, from); i < std::min(to, s.getNumSamples()); ++i)
            peak = std::max(peak, static_cast<double>(std::abs(data[i])));
    }

    return peak;
}

/** Gain in dB of `out` against `in` over [from, to), from RMS. */
inline double gainDbOver(const Signal& out, const Signal& in, int from, int to) noexcept
{
    return dbOf(rmsOver(out, from, to) / std::max(1.0e-12, rmsOver(in, from, to)));
}

inline bool allFinite(const Signal& s) noexcept
{
    for (int c = 0; c < s.getNumChannels(); ++c) {
        const float* data = s.getReadPointer(c);
        for (int i = 0; i < s.getNumSamples(); ++i)
            if (! std::isfinite(data[i]))
                return false;
    }

    return true;
}

/** Largest absolute difference between two signals over the common length, both channels. */
inline double maxDifference(const Signal& a, const Signal& b) noexcept
{
    double diff = 0.0;
    const int n = std::min(a.getNumSamples(), b.getNumSamples());

    for (int c = 0; c < std::min(a.getNumChannels(), b.getNumChannels()); ++c)
        for (int i = 0; i < n; ++i)
            diff = std::max(diff, static_cast<double>(std::abs(a.getSample(c, i) - b.getSample(c, i))));

    return diff;
}

/** The sample index of the largest difference between two signals, for the T2 report. */
inline int maxDifferenceAt(const Signal& a, const Signal& b) noexcept
{
    double diff = -1.0;
    int at = 0;
    const int n = std::min(a.getNumSamples(), b.getNumSamples());

    for (int c = 0; c < std::min(a.getNumChannels(), b.getNumChannels()); ++c)
        for (int i = 0; i < n; ++i) {
            const double d = static_cast<double>(std::abs(a.getSample(c, i) - b.getSample(c, i)));
            if (d > diff) {
                diff = d;
                at = i;
            }
        }

    return at;
}

//==============================================================================
// Filters and spectra.

struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    double process(double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

/** RBJ high-pass section with the given Q. */
inline Biquad makeHighPassSection(double fc, double sr, double q) noexcept
{
    const double w = kTwoPi * fc / sr;
    const double c = std::cos(w);
    const double alpha = std::sin(w) / (2.0 * q);
    const double a0 = 1.0 + alpha;

    Biquad f;
    f.b0 = (1.0 + c) / 2.0 / a0;
    f.b1 = -(1.0 + c) / a0;
    f.b2 = (1.0 + c) / 2.0 / a0;
    f.a1 = -2.0 * c / a0;
    f.a2 = (1.0 - alpha) / a0;
    return f;
}

/** 8th-order Butterworth high-pass: four sections with Q 0.5098, 0.6013, 0.8999 and 2.5629. A 4th-order one
    passes the 440 Hz test tone itself at -52.6 dB, so a full-scale tone read -52.6 dBFS of "residue" with no click
    at all (found 2026-12-08); the 8th order puts that leak near -105 dB. */
struct HighPass8 {
    Biquad sections[4];

    HighPass8(double fc, double sr) noexcept
        : sections { makeHighPassSection(fc, sr, 0.5097956), makeHighPassSection(fc, sr, 0.6013449),
                     makeHighPassSection(fc, sr, 0.8999762), makeHighPassSection(fc, sr, 2.5629154) }
    {
    }

    double process(double x) noexcept
    {
        for (auto& section : sections)
            x = section.process(x);
        return x;
    }
};

/** Peak in dBFS of the 8th-order 2 kHz high-pass over [from, to), the larger of the two channels. */
inline double highPassPeakDb(const Signal& s, int from, int to, double sr, double fc = 2000.0)
{
    double peak = 0.0;

    for (int c = 0; c < s.getNumChannels(); ++c) {
        HighPass8 hp(fc, sr);
        const float* data = s.getReadPointer(c);

        for (int i = 0; i < std::min(to, s.getNumSamples()); ++i) {
            const double y = hp.process(static_cast<double>(data[i]));
            if (i >= from)
                peak = std::max(peak, std::abs(y));
        }
    }

    return dbOf(peak);
}

inline void fftInPlace(std::vector<std::complex<double>>& a)
{
    const std::size_t n = a.size();

    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1;
        for (; (j & bit) != 0; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[i], a[j]);
    }

    for (std::size_t len = 2; len <= n; len <<= 1) {
        const double angle = -kTwoPi / static_cast<double>(len);
        const std::complex<double> wLen(std::cos(angle), std::sin(angle));

        for (std::size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);

            for (std::size_t k = 0; k < len / 2; ++k) {
                const auto u = a[i + k];
                const auto v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wLen;
            }
        }
    }
}

/** Sine-equivalent amplitude of bins 0 .. n/2 of `n` samples from x, Blackman-Harris windowed.
    A sine of amplitude A at a bin centre reads A in its bin, so 1.0 is 0 dBFS. n must be a power of two. */
inline std::vector<double> amplitudeSpectrum(const float* x, int n)
{
    constexpr double a0 = 0.35875;
    constexpr double a1 = 0.48829;
    constexpr double a2 = 0.14128;
    constexpr double a3 = 0.01168;

    std::vector<std::complex<double>> buffer(static_cast<std::size_t>(n));
    double windowSum = 0.0;

    for (int i = 0; i < n; ++i) {
        const double phase = kTwoPi * static_cast<double>(i) / static_cast<double>(n - 1);
        const double w = a0 - a1 * std::cos(phase) + a2 * std::cos(2.0 * phase) - a3 * std::cos(3.0 * phase);
        windowSum += w;
        buffer[static_cast<std::size_t>(i)] = static_cast<double>(x[i]) * w;
    }

    fftInPlace(buffer);

    std::vector<double> amplitude(static_cast<std::size_t>(n / 2 + 1));
    for (int k = 0; k <= n / 2; ++k)
        amplitude[static_cast<std::size_t>(k)] = std::abs(buffer[static_cast<std::size_t>(k)]) * 2.0 / windowSum;

    return amplitude;
}

/** Largest amplitude in bins [centre - radius, centre + radius], and the bin it sits in. */
inline double peakNear(const std::vector<double>& amplitude, int centre, int radius)
{
    double peak = 0.0;

    for (int k = std::max(0, centre - radius); k <= std::min(static_cast<int>(amplitude.size()) - 1, centre + radius); ++k)
        peak = std::max(peak, amplitude[static_cast<std::size_t>(k)]);

    return peak;
}

//==============================================================================
// Tail check for the impulse guard in T3.

struct TailResult {
    bool crossesMinus100 = false;   ///< some non-zero window falls below -100 dBFS
    bool snapsAboveMinus140 = false; ///< the tail's last non-zero window is above -140 and exact zero follows it
    double lowestNonzeroDb = 0.0;   ///< lowest nonzero window level seen
};

/** Windowed peak levels after an impulse. A tail must pass -100 dBFS and keep decaying towards -140, not
    be gated to exact zero above -140. */
inline TailResult tailCheck(const Signal& s, int from, int windowSamples)
{
    TailResult result;
    bool haveNonzero = false;
    bool crossed = false;
    bool zeroSinceLastNonzero = false;
    double previousNonzeroDb = 0.0;

    for (int start = from; start + windowSamples <= s.getNumSamples(); start += windowSamples) {
        const double levelDb = dbOf(peakOver(s, start, start + windowSamples));

        if (levelDb <= -200.0) {
            zeroSinceLastNonzero = haveNonzero;
            continue;
        }

        // A non-zero window below -100 dBFS means the tail decayed through it. At 96 kHz a fast filter tail
        // can fall more than 40 dB inside one 1 ms window, so no window need land between -140 and -100
        // (2026-12-08); a gate is still caught by the exact-zero test below.
        if (levelDb < -100.0) {
            crossed = true;
            result.crossesMinus100 = true;
        }

        result.lowestNonzeroDb = haveNonzero ? std::min(result.lowestNonzeroDb, levelDb) : levelDb;
        previousNonzeroDb = levelDb;
        haveNonzero = true;
        zeroSinceLastNonzero = false;
    }

    // A gate is the tail's last step to exact zero from above -140 dBFS. Exact-zero windows that more non-zero
    // windows follow are gaps between repeats, not a gate: a chorus or delay with feedback is silent between
    // its echoes once its filter state decays past the float range (Studio Modulation, 2026-12-08).
    result.snapsAboveMinus140 = crossed && haveNonzero && zeroSinceLastNonzero && previousNonzeroDb > -140.0;
    return result;
}

} // namespace kantus::tests::dspc
