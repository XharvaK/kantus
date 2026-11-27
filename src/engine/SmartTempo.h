#pragma once

#include "engine/FlexController.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Offline Smart Tempo analysis for one audio clip.

    The analysis uses FlexController::detectTransients (a file read on a background
    or message thread, never the audio thread) and estimates the pulse, the tempo in
    BPM, the first downbeat and a 0 to 1 confidence. Nothing is ever applied
    automatically: applyProjectTempo and conformClip only run when a command or the
    UI asks for them, each as one undo step.
*/
class SmartTempo final {
public:
    struct Analysis {
        bool ok = false;
        double bpm = 0.0;
        double confidence = 0.0;
        double firstDownbeatSeconds = 0.0;
        int beatsPerBar = 4;
        int transientCount = 0;
    };

    /** Analyses transient times alone; the pure, testable core. */
    static std::optional<Analysis> analyseOnsets(const std::vector<double>& onsetSeconds,
                                                 int beatsPerBar = 4,
                                                 const std::vector<double>* strengths = nullptr);

    static std::optional<Analysis> analyseTransients(
        const std::vector<FlexController::Transient>& transients, int beatsPerBar = 4);

    /** Reads the clip's source file and analyses it. Never applies anything. */
    static std::optional<Analysis> analyseClip(te::WaveAudioClip& clip, int beatsPerBar = 4);

    /** Writes the estimated BPM to the tempo point at beat 0. One undo step. */
    static bool applyProjectTempo(te::Edit& edit, const Analysis& analysis,
                                  juce::String* error = nullptr);

    /** Sets the clip to follow the project tempo and aligns its start to the downbeat. */
    static bool conformClip(te::WaveAudioClip& clip, const Analysis& analysis,
                            juce::String* error = nullptr);

    static juce::var toVar(const Analysis& analysis);
};

} // namespace kantus
