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
    double inputLufs = -100.0;
    double inputTruePeak = -100.0;
    double loudnessRange = 0.0;
    float gainDb = 0.0f;
    float tiltDb = 0.0f;
    float compressThresholdDb = -18.0f;
    float compressRatio = 2.0f;
    float ceilingDb = -1.0f;
    double predictedLufs = -100.0;
    double predictedTruePeak = -100.0;
};

/** Rules based mastering proposal. It measures, proposes, and applies only when asked.
    There is no model, no cloud call and no hidden render on the message thread.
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

    static juce::var toVar(const MasteringPlan& plan);
};

} // namespace kantus
