#pragma once

#include "engine/AudioToMidiEngine.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace kantus {

/** Renders an offline preview of a Song Sketch: the hum, the detected chords on a simple
    electric piano and a click on the detected beats. Runs on a worker thread, never the
    audio thread. Returns stereo audio as long as the hum at outRate plus 0.5 seconds. */
juce::AudioBuffer<float> renderSketchPreview(const juce::AudioBuffer<float>& hum,
                                             double humRate,
                                             const AudioToMidiResult& result,
                                             double outRate);

} // namespace kantus
