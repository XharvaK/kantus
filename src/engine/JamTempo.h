#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <functional>
#include <optional>

namespace kantus {

/** The beat a jam was played to. */
struct JamTempo
{
    double bpm = 120.0;
    int beatsPerBar = 4;
    double firstBarSeconds = 0.0; ///< the first bar line, from the jam's start
};

/** Finds the beat of everything a jam's players played together, on the processor so the players
    keep the graphics card. Empty when it isn't steady. Takes seconds: not for the message thread. */
std::optional<JamTempo> findJamTempo(const juce::AudioBuffer<float>& mix, double rate, int beatsPerBarHint,
                                     const std::function<bool()>& shouldStop = {});

} // namespace kantus
