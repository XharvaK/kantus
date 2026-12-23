#include "engine/TickSoftener.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr double kNearBeat = 0.012; // seconds
constexpr float kOver = 4.0f;       // a tick is 12 dB over the loud part nearby ...
constexpr float kNarrow = 3.0f;     // ... and three times what comes just before and after it
constexpr float kLeft = 2.0f;       // held to 6 dB over the loud part: where the music's own peaks are

// In milliseconds.
constexpr int kBefore = 10, kAfter = 12, kGone = 5; // a tick is over within five
constexpr int kLoudness = 400, kNearby = 1000;      // the loudest 0.4 s within a second

/** The loudest sample of each millisecond, and the power of all milliseconds before it. */
struct Outline {
    Outline(const juce::AudioBuffer<float>& audio, int samplesPerStep)
        : peak(static_cast<std::size_t>(audio.getNumSamples() / samplesPerStep)), powerBefore(peak.size() + 1, 0.0)
    {
        for (std::size_t i = 0; i < peak.size(); ++i) {
            const int from = static_cast<int>(i) * samplesPerStep;
            double power = 0.0;
            for (int channel = 0; channel < audio.getNumChannels(); ++channel) {
                peak[i] = std::max(peak[i], audio.getMagnitude(channel, from, samplesPerStep));
                const double rms = audio.getRMSLevel(channel, from, samplesPerStep);
                power += rms * rms / audio.getNumChannels();
            }
            powerBefore[i + 1] = powerBefore[i] + power;
        }
    }

    float highest(int from, int to) const // `to` itself is left out
    {
        return *std::max_element(peak.begin() + from, peak.begin() + to);
    }

    float loudNear(int step) const
    {
        const int steps = static_cast<int>(peak.size()), window = std::min(kLoudness, steps);
        double most = 0.0;
        for (int from = std::max(0, step - kNearby - window); from + window <= steps && from <= step + kNearby; from += window / 4)
            most = std::max(most, powerBefore[static_cast<std::size_t>(from + window)] - powerBefore[static_cast<std::size_t>(from)]);
        return static_cast<float>(std::sqrt(most / window));
    }

    std::vector<float> peak;
    std::vector<double> powerBefore;
};

/** Brings what is over `most` in this range down to it, with a gain that moves within a millisecond. */
void hold(juce::AudioBuffer<float>& audio, int from, int to, int samplesPerStep, float most)
{
    const int count = to - from;
    std::vector<float> need(static_cast<std::size_t>(count), 1.0f), least(need);

    for (int i = 0; i < count; ++i)
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            need[static_cast<std::size_t>(i)] = std::min(need[static_cast<std::size_t>(i)],
                                                         most / std::max(most, std::abs(audio.getSample(channel, from + i))));

    for (int i = 0; i < count; ++i)
        least[static_cast<std::size_t>(i)] = *std::min_element(need.begin() + std::max(0, i - samplesPerStep),
                                                               need.begin() + std::min(count, i + samplesPerStep + 1));

    // The mean of the least gains over as long a time is smooth, and nowhere above what is needed.
    for (int i = 0; i < count; ++i) {
        double sum = 0.0;
        for (int near = i - samplesPerStep; near <= i + samplesPerStep; ++near)
            sum += near >= 0 && near < count ? least[static_cast<std::size_t>(near)] : 1.0f;
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            audio.getWritePointer(channel)[from + i] *= static_cast<float>(sum / (2 * samplesPerStep + 1));
    }
}

} // namespace

int softenTicks(juce::AudioBuffer<float>& audio, double sampleRate, const std::vector<double>& beats)
{
    const int samplesPerStep = juce::roundToInt(sampleRate / 1000.0);
    if (samplesPerStep < 1 || audio.getNumChannels() == 0 || audio.getNumSamples() < samplesPerStep * (kBefore + kAfter + 1))
        return 0;

    const Outline outline(audio, samplesPerStep);
    const int steps = static_cast<int>(outline.peak.size());
    int held = 0;

    for (const double beat : beats) {
        const int first = std::max(kBefore, static_cast<int>(std::floor((beat - kNearBeat) * 1000.0)));
        const int last = std::min(steps - kAfter - 1, static_cast<int>(std::ceil((beat + kNearBeat) * 1000.0)));
        if (first > last)
            continue;

        const auto top = std::max_element(outline.peak.begin() + first, outline.peak.begin() + last + 1);
        const int step = static_cast<int>(top - outline.peak.begin());
        const float around = std::max(outline.highest(step - kBefore, step - kGone + 2), outline.highest(step + kGone, step + kAfter + 1));
        const float loud = outline.loudNear(step);

        if (*top <= kOver * loud || *top <= kNarrow * around)
            continue;

        hold(audio, (step - kGone) * samplesPerStep, (step + kGone + 1) * samplesPerStep, samplesPerStep, std::max(around, kLeft * loud));
        ++held;
    }

    return held;
}

} // namespace kantus
