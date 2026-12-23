#pragma once

namespace kantus::dsp {

/** The value between two samples, read with cubic Hermite interpolation from the four around it.
    `before`, `from`, `to` and `after` are neighbours in playing order, and `t` runs from `from` (0)
    to `to` (1). At t = 0 it is exactly `from`, so a sample at its own pitch is unchanged. Halfway
    between two samples, a straight line takes 3 dB off a tone at a quarter of the sample rate and this
    takes 1 dB; at an eighth it is 0.7 dB against less than 0.1. */
// Adapted from DSP for Vibecoders (github.com/georgi/dsp-for-vibecoders), MIT
inline float readBetween(float before, float from, float to, float after, float t) noexcept
{
    const float slope = 0.5f * (to - before);
    const float bend = before - 2.5f * from + 2.0f * to - 0.5f * after;
    const float twist = 0.5f * (after - before) + 1.5f * (from - to);
    return ((twist * t + bend) * t + slope) * t + from;
}

} // namespace kantus::dsp
