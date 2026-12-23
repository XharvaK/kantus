#include "dsp/LeadInStage.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace kantus {

namespace {

/** 0 before `from`, 1 after `to`, and a curve with no corners between them. */
double rise(std::int64_t at, std::int64_t from, std::int64_t to) noexcept
{
    if (at >= to)
        return 1.0;
    if (at <= from)
        return 0.0;
    const double u = static_cast<double>(at - from) / static_cast<double>(to - from);
    return u * u * (3.0 - 2.0 * u);
}

/** Catmull-Rom through four samples, t between y0 and y1.
    Adapted from DSP for Vibecoders (github.com/georgi/dsp-for-vibecoders), MIT */
float cubicHermite(float ym1, float y0, float y1, float y2, float t) noexcept
{
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * t + c2) * t + c1) * t + y0;
}

double usableRate(double sampleRate) noexcept
{
    return std::isfinite(sampleRate) && sampleRate >= 8000.0 ? sampleRate : 48000.0;
}

float finite(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

constexpr double kTapeQuietBelowSpeed = 0.15; // the last of a tape stop fades: a still tape is silent
constexpr std::uint32_t kTapeGuard = 2;       // the reader stays two samples behind, so all four exist

} // namespace

//==============================================================================
void LeadInStage::prepare(double sampleRate, int numChannels, std::vector<LeadInTimes> leadIns)
{
    rate = usableRate(sampleRate);
    times = std::move(leadIns);
    state.assign(static_cast<std::size_t>(std::max(0, numChannels)), {});

    gateFirst = std::llround(kGateFirstSeconds * rate);
    gateLast = std::llround(kGateLastSeconds * rate);
    sweepFade = std::max<std::int64_t>(1, std::llround(0.020 * rate));
    tapeFade = std::max<std::int64_t>(1, std::llround(0.005 * rate));

    gFrom = std::tan(juce::MathConstants<double>::pi * kSweepFromHz / rate);
    gTo = std::tan(juce::MathConstants<double>::pi * std::min(kSweepToHz, 0.4 * rate) / rate);

    // The reader falls behind by half the length of the slow-down, as the speed drops evenly to nothing.
    std::int64_t longestTape = 0;
    for (const auto& leadIn : times)
        if (leadIn.tape >= 0)
            longestTape = std::max(longestTape, leadIn.end() - leadIn.tape);

    std::uint32_t size = 0;
    if (longestTape > 0) {
        size = 16;
        while (size < static_cast<std::uint32_t>(longestTape / 2 + 16))
            size *= 2;
    }
    tapeMask = size > 0 ? size - 1 : 0;
    for (auto& channel : state)
        channel.tape.assign(size, 0.0f);

    running = false;
    startAfresh();
}

bool LeadInStage::isSameAs(double sampleRate, int numChannels, const std::vector<LeadInTimes>& leadIns) const noexcept
{
    return juce::exactlyEqual(rate, usableRate(sampleRate))
           && state.size() == static_cast<std::size_t>(std::max(0, numChannels)) && times == leadIns;
}

std::int64_t LeadInStage::firstSampleOf(const LeadInTimes& leadIn) const noexcept
{
    auto first = leadIn.target;
    if (leadIn.stop >= 0)
        first = std::min(first, leadIn.stop - gateFirst);
    if (leadIn.sweep >= 0)
        first = std::min(first, leadIn.sweep);
    if (leadIn.tape >= 0)
        first = std::min(first, leadIn.tape);
    return first;
}

bool LeadInStage::touches(std::int64_t position, int numSamples) const noexcept
{
    for (const auto& leadIn : times)
        if (position < leadIn.target && position + numSamples > firstSampleOf(leadIn))
            return true;
    return false;
}

void LeadInStage::startAfresh() noexcept
{
    current = nullptr;
    tapeWritten = 0;
    tapeRead = 0.0;
    for (auto& channel : state)
        channel.s1 = channel.s2 = 0.0;
}

void LeadInStage::skip(std::int64_t position, int numSamples) noexcept
{
    if (current != nullptr)
        startAfresh();
    running = true;
    expected = position + numSamples;
}

void LeadInStage::process(float* const* audio, int numChannels, int numSamples, std::int64_t position) noexcept
{
    if (audio == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    if (! running || position != expected)
        startAfresh();
    running = true;
    expected = position + numSamples;

    const int channels = std::min(numChannels, static_cast<int>(state.size()));
    for (const auto& leadIn : times) {
        const auto from = std::max(position, firstSampleOf(leadIn));
        const auto to = std::min(position + numSamples, leadIn.target);
        if (from >= to)
            continue;

        if (current != &leadIn) {
            startAfresh();
            current = &leadIn;
        }
        processOne(leadIn, audio, channels, static_cast<int>(from - position), static_cast<int>(to - from), from);
        if (to == leadIn.target)
            startAfresh();
    }
}

void LeadInStage::processOne(const LeadInTimes& leadIn, float* const* audio, int numChannels, int from, int count,
                             std::int64_t position) noexcept
{
    const auto end = leadIn.end();
    const auto opensFrom = leadIn.target - gateFirst;
    const auto opensTo = leadIn.target - gateLast;
    const bool hasTape = leadIn.tape >= 0 && tapeMask > 0;
    const auto tapeEnd = std::max(leadIn.tape + 1, end - gateFirst);
    const double tapeLength = static_cast<double>(tapeEnd - leadIn.tape);
    const double sweepLength = static_cast<double>(std::max<std::int64_t>(1, end - leadIn.sweep));

    constexpr double k = juce::MathConstants<double>::sqrt2; // no resonance: Butterworth
    const double growth = std::pow(gTo / gFrom, 1.0 / sweepLength);
    const bool hasSweep = leadIn.sweep >= 0;
    double g = hasSweep ? std::min(gTo, gFrom * std::pow(gTo / gFrom, static_cast<double>(std::max<std::int64_t>(0, position - leadIn.sweep))
                                                                          / sweepLength))
                        : gFrom;

    for (int i = 0; i < count; ++i) {
        const auto at = position + i;
        const int sample = from + i;

        // Once the way out is open the filter lets go, in the same 20 ms.
        const double open = rise(at, opensFrom, opensTo);
        const double wet = hasSweep && at >= leadIn.sweep
                               ? rise(at, leadIn.sweep, leadIn.sweep + sweepFade) * (1.0 - open)
                               : 0.0;
        const double a1 = 1.0 / (1.0 + g * (g + k));
        const double a2 = g * a1;
        const double a3 = g * a2;

        double gate = 1.0;
        if (at >= opensFrom && (leadIn.stop >= 0 || hasTape))
            gate = open;
        else if (leadIn.stop >= 0)
            gate = 1.0 - rise(at, leadIn.stop - gateFirst, leadIn.stop - gateLast);

        const bool tapeRuns = hasTape && at >= leadIn.tape && at < opensFrom;
        const double speed = tapeRuns ? std::max(0.0, 1.0 - static_cast<double>(at - leadIn.tape) / tapeLength) : 1.0;
        const double tapeMix = tapeRuns ? std::min(1.0, static_cast<double>(tapeWritten) / static_cast<double>(tapeFade)) : 0.0;
        const double slow = std::min(1.0, speed / kTapeQuietBelowSpeed);
        const double tapeGain = slow * slow * (3.0 - 2.0 * slow);

        const double readAt = tapeRead - static_cast<double>(kTapeGuard);
        const double readFloor = std::floor(readAt);
        const auto index = static_cast<std::int64_t>(readFloor);
        const float fraction = static_cast<float>(readAt - readFloor);

        for (int ch = 0; ch < numChannels; ++ch) {
            auto& channel = state[static_cast<std::size_t>(ch)];
            double value = finite(audio[ch][sample]);

            if (hasSweep && at >= leadIn.sweep) {
                const double v3 = value - channel.s2;
                const double v1 = a1 * channel.s1 + a2 * v3;
                const double v2 = channel.s2 + a2 * channel.s1 + a3 * v3;
                channel.s1 = 2.0 * v1 - channel.s1;
                channel.s2 = 2.0 * v2 - channel.s2;
                const double high = value - k * v1 - v2;
                value += wet * (high - value);
            }

            if (tapeRuns) {
                channel.tape[tapeWritten & tapeMask] = static_cast<float>(value);
                const auto heard = [&channel, this](std::int64_t place) {
                    return channel.tape[static_cast<std::uint32_t>(std::max<std::int64_t>(0, place)) & tapeMask];
                };
                const float slowed = cubicHermite(heard(index - 1), heard(index), heard(index + 1), heard(index + 2), fraction);
                value = tapeGain * (value + tapeMix * (static_cast<double>(slowed) - value));
            }

            audio[ch][sample] = static_cast<float>(gate * value);
        }

        if (tapeRuns) {
            ++tapeWritten;
            tapeRead += speed;
        }
        if (hasSweep && at >= leadIn.sweep && g < gTo)
            g = std::min(gTo, g * growth);
    }
}

//==============================================================================
void LeadInSounds::prepare(double sampleRate, std::vector<LeadInHit> hits)
{
    rate = usableRate(sampleRate);
    all = std::move(hits);
    std::erase_if(all, [](const LeadInHit& hit) {
        return hit.sound == nullptr || hit.sound->getNumChannels() <= 0 || hit.sound->getNumSamples() <= 0;
    });

    gateFirst = std::llround(LeadInStage::kGateFirstSeconds * rate);
    gateLast = std::llround(LeadInStage::kGateLastSeconds * rate);
    jumpFade = std::max<std::int64_t>(1, std::llround(0.008 * rate));
    running = false;
    restLeft = 0;
}

bool LeadInSounds::isSameAs(double sampleRate, const std::vector<LeadInHit>& hits) const noexcept
{
    return juce::exactlyEqual(rate, usableRate(sampleRate)) && all == hits;
}

bool LeadInSounds::touches(std::int64_t position, int numSamples) const noexcept
{
    if (restLeft > 0)
        return true;
    for (const auto& hit : all)
        if (position < hit.start + hit.sound->getNumSamples() && position + numSamples > hit.start)
            return true;
    return false;
}

float LeadInSounds::gainAt(const LeadInHit& hit, std::int64_t position) const noexcept
{
    double gain = hit.gain;
    if (hit.fadeInTo > hit.fadeInFrom)
        gain *= rise(position, hit.fadeInFrom, hit.fadeInTo);
    if (hit.choke >= 0)
        gain *= 1.0 - rise(position, hit.choke - gateFirst, hit.choke - gateLast);
    return static_cast<float>(gain);
}

void LeadInSounds::addHits(float* const* audio, int numChannels, int from, int count, std::int64_t position,
                           bool fadesOut) noexcept
{
    for (const auto& hit : all) {
        const auto length = static_cast<std::int64_t>(hit.sound->getNumSamples());
        const auto first = std::max(position, hit.start);
        const auto last = std::min(position + count, hit.start + length);
        const bool wasSounding = hit.start < cameInAt;

        for (int ch = 0; ch < numChannels && first < last; ++ch) {
            const float* sound = hit.sound->getReadPointer(std::min(ch, hit.sound->getNumChannels() - 1));
            float* out = audio[ch] + from;
            for (auto at = first; at < last; ++at) {
                double gain = gainAt(hit, at);
                if (fadesOut)
                    gain *= 1.0 - rise(at, restAt + restLeft - jumpFade, restAt + restLeft);
                else if (wasSounding)
                    gain *= rise(at, cameInAt, cameInAt + jumpFade);
                out[at - position] += static_cast<float>(gain) * sound[at - hit.start];
            }
        }
    }
}

void LeadInSounds::add(float* const* audio, int numChannels, int numSamples, std::int64_t position) noexcept
{
    if (audio == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    if (! running || position != expected) {
        if (running)
            stop();
        cameInAt = position;
    }
    if (restLeft > 0)
        addRest(audio, numChannels, numSamples);

    running = true;
    expected = position + numSamples;
    addHits(audio, numChannels, 0, numSamples, position, false);
}

void LeadInSounds::stop() noexcept
{
    if (! running)
        return;
    running = false;
    restAt = expected;
    restLeft = jumpFade;
}

void LeadInSounds::addRest(float* const* audio, int numChannels, int numSamples) noexcept
{
    if (audio == nullptr || numChannels <= 0 || numSamples <= 0 || restLeft <= 0)
        return;
    const int count = static_cast<int>(std::min<std::int64_t>(numSamples, restLeft));
    addHits(audio, numChannels, 0, count, restAt, true);
    restAt += count;
    restLeft -= count;
}

} // namespace kantus
