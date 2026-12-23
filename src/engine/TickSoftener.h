#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <vector>

namespace kantus {

/** Magenta hears a beat to take the tempo from, and now and then plays a tick along with it: a
    millisecond that stands far over the music. This holds such ticks down to the music around them.

    Only at these beats, in seconds from the start of the audio: a short peak anywhere else is a pluck
    or a slap. Not for drums, whose hits belong on the beat. Returns how many it held. Any thread. */
int softenTicks(juce::AudioBuffer<float>& audio, double sampleRate, const std::vector<double>& beats);

} // namespace kantus
