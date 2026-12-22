#include "dsp/PitchTracker.h"

#include <algorithm>
#include <cmath>

namespace kantus {

void PitchTracker::write(const float* left, const float* right, int numSamples) noexcept
{
    if (left == nullptr || numSamples <= 0)
        return;

    constexpr std::uint32_t kMask = static_cast<std::uint32_t>(ringSize - 1);
    std::uint32_t pos = writePos.load(std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i, ++pos) {
        const float l = std::isfinite(left[i]) ? left[i] : 0.0f;
        const float r = right != nullptr ? (std::isfinite(right[i]) ? right[i] : 0.0f) : l;
        ring[static_cast<std::size_t>(pos & kMask)].store(right != nullptr ? 0.5f * (l + r) : l,
                                                          std::memory_order_relaxed);
    }

    writePos.store(pos, std::memory_order_release);
}

void PitchTracker::clear() noexcept
{
    for (auto& slot : ring)
        slot.store(0.0f, std::memory_order_relaxed);
    writePos.store(0u, std::memory_order_release);
}

PitchTracker::Reading PitchTracker::read() const noexcept
{
    Reading reading;

    const double srRaw = sampleRate.load(std::memory_order_relaxed);
    const double sr = (std::isfinite(srRaw) && srRaw >= 8000.0) ? srRaw : 48000.0;

    // Copy the latest samples from the ring.
    std::array<float, static_cast<size_t>(ringSize)> raw {};
    const std::uint32_t end = writePos.load(std::memory_order_acquire);
    constexpr std::uint32_t kMask = static_cast<std::uint32_t>(ringSize - 1);

    for (int i = 0; i < ringSize; ++i) {
        const std::uint32_t idx = (end - static_cast<std::uint32_t>(ringSize) + static_cast<std::uint32_t>(i)) & kMask;
        const float s = ring[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
        raw[static_cast<size_t>(i)] = std::isfinite(s) ? s : 0.0f;
    }

    // Decimate to ~24 kHz for fast, wide-range vocal YIN coarse lag search.
    constexpr int kDecimWindow = 1024;
    constexpr int kHalfWindow = kDecimWindow / 2;
    const int decim = std::clamp(static_cast<int>(std::round(sr / 24000.0)), 1, 4);
    const int fullWindow = kDecimWindow * decim;
    const int startOffset = ringSize - fullWindow;
    const double effectiveSr = sr / static_cast<double>(decim);

    std::array<float, static_cast<size_t>(kDecimWindow)> decimated {};
    double mean = 0.0;
    const float invDecim = 1.0f / static_cast<float>(decim);
    for (int i = 0; i < kDecimWindow; ++i) {
        float acc = 0.0f;
        const int base = startOffset + i * decim;
        for (int k = 0; k < decim; ++k)
            acc += raw[static_cast<size_t>(base + k)];
        const float v = acc * invDecim;
        decimated[static_cast<size_t>(i)] = v;
        mean += static_cast<double>(v);
    }
    mean /= static_cast<double>(kDecimWindow);

    double sumSq = 0.0;
    const float meanF = static_cast<float>(mean);
    for (int i = 0; i < kDecimWindow; ++i) {
        const float centered = decimated[static_cast<size_t>(i)] - meanF;
        decimated[static_cast<size_t>(i)] = centered;
        sumSq += static_cast<double>(centered) * static_cast<double>(centered);
    }

    const double rms = std::sqrt(sumSq / static_cast<double>(kDecimWindow));
    if (!std::isfinite(rms) || rms < 0.003) // ~ -50 dBFS silence / noise floor gate
        return reading;

    // Vocal/instrument range: ~60 Hz (B1) to ~1200 Hz (D6).
    const int minLag = std::max(2, static_cast<int>(std::floor(effectiveSr / 1200.0)));
    const int maxLag = std::min(kHalfWindow - 2, static_cast<int>(std::ceil(effectiveSr / 60.0)));
    if (maxLag <= minLag)
        return reading;

    // Cumulative Mean Normalized Difference Function (YIN).
    std::array<float, static_cast<size_t>(kHalfWindow)> cmndf {};
    cmndf[0] = 1.0f;

    double runningSum = 0.0;
    for (int tau = 1; tau <= maxLag; ++tau) {
        double diffSum = 0.0;
        for (int j = 0; j < kHalfWindow; ++j) {
            const double d = static_cast<double>(decimated[static_cast<size_t>(j)])
                           - static_cast<double>(decimated[static_cast<size_t>(j + tau)]);
            diffSum += d * d;
        }
        runningSum += diffSum;
        cmndf[static_cast<size_t>(tau)] = (runningSum > 1e-12)
            ? static_cast<float>((diffSum * static_cast<double>(tau)) / runningSum)
            : 1.0f;
    }

    // Select first dip below the strict YIN periodicity threshold, or fallback to strong global dip.
    constexpr float kStrictThreshold = 0.15f;
    constexpr float kFallbackThreshold = 0.25f;

    int bestCoarseLag = -1;
    for (int tau = minLag; tau <= maxLag; ++tau) {
        if (cmndf[static_cast<size_t>(tau)] < kStrictThreshold) {
            while (tau + 1 <= maxLag && cmndf[static_cast<size_t>(tau + 1)] < cmndf[static_cast<size_t>(tau)])
                ++tau;
            bestCoarseLag = tau;
            break;
        }
    }

    if (bestCoarseLag < 0) {
        float bestVal = kFallbackThreshold;
        for (int tau = minLag; tau <= maxLag; ++tau) {
            if (cmndf[static_cast<size_t>(tau)] < bestVal) {
                bestVal = cmndf[static_cast<size_t>(tau)];
                bestCoarseLag = tau;
            }
        }
    }

    if (bestCoarseLag < 0)
        return reading;

    // Fine refinement at full sample rate around bestCoarseLag * decim + parabolic interpolation.
    const int fullHalf = fullWindow / 2;
    const int centerLag = bestCoarseLag * decim;
    const int radius = decim + 2;
    const int fineMin = std::max(2, centerLag - radius);
    const int fineMax = std::min(fullHalf - 2, centerLag + radius);

    constexpr int kMaxFineSpan = 32;
    std::array<double, kMaxFineSpan> fineDiff {};
    const int fineCount = std::min(kMaxFineSpan, fineMax - fineMin + 1);
    if (fineCount <= 0)
        return reading;

    int bestFineIdx = 0;
    double bestFineVal = 1e30;

    for (int k = 0; k < fineCount; ++k) {
        const int tau = fineMin + k;
        double diffSum = 0.0;
        for (int j = 0; j < fullHalf; ++j) {
            const double d = static_cast<double>(raw[static_cast<size_t>(startOffset + j)])
                           - static_cast<double>(raw[static_cast<size_t>(startOffset + j + tau)]);
            diffSum += d * d;
        }
        fineDiff[static_cast<size_t>(k)] = diffSum;
        if (diffSum < bestFineVal) {
            bestFineVal = diffSum;
            bestFineIdx = k;
        }
    }

    double exactLag = static_cast<double>(fineMin + bestFineIdx);
    if (bestFineIdx > 0 && bestFineIdx + 1 < fineCount) {
        const double y0 = fineDiff[static_cast<size_t>(bestFineIdx - 1)];
        const double y1 = fineDiff[static_cast<size_t>(bestFineIdx)];
        const double y2 = fineDiff[static_cast<size_t>(bestFineIdx + 1)];
        const double denom = 2.0 * (y0 - 2.0 * y1 + y2);
        if (std::abs(denom) > 1e-12) {
            const double delta = std::clamp((y0 - y2) / denom, -0.5, 0.5);
            exactLag += delta;
        }
    }

    if (exactLag <= 1.0)
        return reading;

    const double detectedHz = sr / exactLag;
    if (!std::isfinite(detectedHz) || detectedHz < 55.0 || detectedHz > 1300.0)
        return reading;

    const double midiFloat = 69.0 + 12.0 * std::log2(detectedHz / 440.0);
    const int midiNote = std::clamp(static_cast<int>(std::lround(midiFloat)), 0, 127);
    const double cents = std::clamp((midiFloat - static_cast<double>(midiNote)) * 100.0, -50.0, 50.0);

    reading.valid = true;
    reading.freqHz = static_cast<float>(detectedHz);
    reading.midiNote = midiNote;
    reading.centsOffset = static_cast<float>(cents);
    return reading;
}

} // namespace kantus
