#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include "engine/PluginHostManager.h"

#include <atomic>

namespace kantus {

namespace te = tracktion;

struct MasteringPlan {
    bool valid = false;
    juce::String character = "clean";
    double targetLufs = -14.0;
    double inputLufs = -100.0;
    double inputTruePeak = -100.0;
    double loudnessRange = 0.0;

    /** Shelves around 150 Hz and 6 kHz. 0 when the song's own balance is ordinary. */
    float lowShelfDb = 0.0f;
    float highShelfDb = 0.0f;

    float compressThresholdDb = -18.0f;
    float compressRatio = 1.5f;
    /** The gain between the compressor and the limiter. */
    float gainDb = 0.0f;
    /** Where the limiter holds the peaks, before the master fader. */
    float ceilingDb = -1.0f;

    /** Measured, by playing the song through the plan. */
    double predictedLufs = -100.0;
    double predictedTruePeak = -100.0;
    /** More loudness would flatten the song, so the plan stops short of the target. */
    bool heldBack = false;
};

/** Mastering in one step: a small tone correction, gentle compression, loudness and a limiter.
    It renders the song without any earlier mastering, plays that sound through the same
    plugins it would use, and measures what comes out. Nothing changes until it is applied.
*/
class MasteringAssistant final {
public:
    MasteringAssistant() = delete;

    static MasteringPlan buildPlan(te::Edit& edit,
                                   te::TimeRange range,
                                   const juce::String& character = "clean",
                                   double targetLufs = -14.0,
                                   const std::atomic<bool>* cancelFlag = nullptr);

    static bool applyPlan(te::Edit& edit,
                          PluginHostManager& host,
                          const MasteringPlan& plan,
                          juce::String* error = nullptr);

    static bool removePlan(te::Edit& edit);
    static bool isApplied(const te::Edit& edit);

    /** What the plan does, in a musician's words. */
    static juce::String describe(const MasteringPlan& plan);
    static juce::var toVar(const MasteringPlan& plan);
};

} // namespace kantus
