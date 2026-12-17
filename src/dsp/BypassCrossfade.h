#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kantus {

/** Zero-allocation 10 ms linear bypass crossfade helper for zero-latency DSP plugins.

    Pre-allocates its dry scratch buffer inside prepare(), called from Plugin::initialise().
    When enabled and settled at mix == 1.0f, captureDry() and apply() are no-ops so the
    wet path stays bit-for-bit untouched. When bypassed and settled at mix == 0.0f, shouldSkip()
    returns true so DSP work is skipped without losing smooth transition capability on re-enable;
    the first block back clears the frozen DSP state (see takeResumeAfterBypass()). */
class BypassCrossfade final {
public:
    static constexpr double kFadeSeconds = 0.010;

    void prepare(double sampleRate, int maxBlockSize)
    {
        const double safeRate = (std::isfinite(sampleRate) && sampleRate >= 8000.0) ? sampleRate : 48000.0;
        const int cap = std::max(4096, maxBlockSize);

        for (auto& ch : dryScratch)
            ch.assign(static_cast<std::size_t>(cap), 0.0f);

        dryCapacity = cap;
        step = 1.0f / std::max(1.0f, static_cast<float>(kFadeSeconds * safeRate));
    }

    void reset(bool enabled) noexcept
    {
        mix = enabled ? 1.0f : 0.0f;
        skippedSinceReset = false;
    }

    bool shouldSkip(bool enabled) noexcept
    {
        if (! enabled && mix <= 0.0f) {
            skippedSinceReset = true;
            return true;
        }
        return false;
    }

    /** True once, on the first enabled block after at least one block was skipped while fully
        bypassed. The skipped blocks froze the plugin's delay lines, tanks and envelopes on audio
        from before the bypass, so the plugin must clear them (its own reset(), which is RT-safe)
        and then call startFadeIn(): switching an effect back on never replays an old tail. A
        toggle that comes back mid-fade skips nothing, so a still-audible tail carries on. */
    bool takeResumeAfterBypass(bool enabled) noexcept
    {
        if (! enabled || ! skippedSinceReset)
            return false;
        skippedSinceReset = false;
        return true;
    }

    /** Restarts the crossfade from fully dry (the plugin's reset() settles it at fully wet). */
    void startFadeIn() noexcept
    {
        mix = 0.0f;
    }

    bool isSettledEnabled(bool enabled) const noexcept
    {
        return enabled && mix >= 1.0f;
    }

    void captureDry(const juce::AudioBuffer<float>& buffer, int startSample, int numSamples, int numAudioChannels) noexcept
    {
        const int channels = std::min(2, numAudioChannels);
        const int copySamples = std::min(numSamples, dryCapacity);
        if (copySamples <= 0 || channels <= 0)
            return;

        for (int ch = 0; ch < channels; ++ch) {
            const float* src = buffer.getReadPointer(ch, startSample);
            float* dst = dryScratch[static_cast<std::size_t>(ch)].data();
            for (int i = 0; i < copySamples; ++i) {
                const float s = src[i];
                dst[i] = std::isfinite(s) ? s : 0.0f;
            }
        }
    }

    void apply(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, int numAudioChannels,
               bool enabled) noexcept
    {
        if (isSettledEnabled(enabled))
            return;

        const float target = enabled ? 1.0f : 0.0f;
        const int channels = std::min(2, numAudioChannels);
        if (numSamples <= 0 || channels <= 0)
            return;

        float* ch0 = buffer.getWritePointer(0, startSample);
        float* ch1 = channels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;
        const float* dry0 = dryCapacity > 0 ? dryScratch[0].data() : nullptr;
        const float* dry1 = (channels > 1 && dryCapacity > 0) ? dryScratch[1].data() : nullptr;

        for (int i = 0; i < numSamples; ++i) {
            if (mix < target)
                mix = std::min(target, mix + step);
            else if (mix > target)
                mix = std::max(target, mix - step);

            const bool haveDry = i < dryCapacity && dry0 != nullptr;
            const float w0 = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
            const float d0 = haveDry ? dry0[i] : w0;
            const float out0 = d0 + mix * (w0 - d0);
            ch0[i] = (std::isfinite(out0) && out0 != 0.0f) ? out0 : 0.0f;

            if (ch1 != nullptr) {
                const float w1 = std::isfinite(ch1[i]) ? ch1[i] : 0.0f;
                const float d1 = (haveDry && dry1 != nullptr) ? dry1[i] : w1;
                const float out1 = d1 + mix * (w1 - d1);
                ch1[i] = (std::isfinite(out1) && out1 != 0.0f) ? out1 : 0.0f;
            }
        }
    }

private:
    std::array<std::vector<float>, 2> dryScratch;
    int dryCapacity = 0;
    float mix = 1.0f;
    float step = 1.0f / 480.0f;
    bool skippedSinceReset = false;
};

} // namespace kantus
