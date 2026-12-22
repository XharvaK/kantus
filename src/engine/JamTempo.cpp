#include "engine/JamTempo.h"

#include "engine/AudioToMidiEngine.h"

#include <cmath>

namespace kantus {

std::optional<JamTempo> findJamTempo(const juce::AudioBuffer<float>& mix, double rate, int beatsPerBarHint,
                                     const std::function<bool()>& shouldStop)
{
    AudioToMidiOptions options;
    options.preferDirectMl = false;
    options.beatsPerBarHint = beatsPerBarHint;

    const auto grid = AudioToMidiEngine::analyseBeatGrid(mix, rate, options, shouldStop);
    if ((shouldStop && shouldStop()) || ! grid.ok || grid.confidence < 0.45 || grid.beatSeconds.size() < 8 || grid.bpm <= 0.0)
        return std::nullopt;

    // One tempo for the song only fits when nearly every beat comes when it should.
    const double beat = 60.0 / grid.bpm;
    int steady = 0;
    for (std::size_t i = 1; i < grid.beatSeconds.size(); ++i) {
        const double beats = (grid.beatSeconds[i] - grid.beatSeconds[i - 1]) / beat;
        steady += beats > 0.5 && std::abs(beats - std::round(beats)) < 0.15 ? 1 : 0;
    }
    if (steady < 0.7 * static_cast<double>(grid.beatSeconds.size() - 1))
        return std::nullopt;

    return JamTempo { grid.bpm, juce::jmax(1, grid.numerator), juce::jmax(0.0, grid.firstDownbeatSeconds) };
}

} // namespace kantus
