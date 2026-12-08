#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

struct ClipNormalizeResult {
    bool success = false;
    float gainDb = 0.0f;
    float predictedPeakDb = -100.0f;
    float predictedTruePeakDb = -100.0f;
    juce::String error;
};

struct TrackGainProposal {
    te::EditItemID trackId;
    juce::String name;
    double integratedLufs = -100.0;
    double truePeakDb = -100.0;
    double deltaDb = 0.0;
    double predictedLufs = -100.0;
    double predictedTruePeakDb = -100.0;
    bool clipped = false;
};

/** Clip normalize and track gain staging, measured first and applied as proposals. */
class GainStaging final {
public:
    GainStaging() = delete;

    static ClipNormalizeResult normalizeClip(te::WaveAudioClip& clip,
                                             std::optional<double> targetLufs,
                                             double targetPeakDb,
                                             double ceilingDb = -1.0);

    static ClipNormalizeResult normalizeClip(te::WaveAudioClip& clip,
                                             const juce::File& sourceFile,
                                             std::optional<double> targetLufs,
                                             double targetPeakDb,
                                             double ceilingDb = -1.0);

    static std::vector<TrackGainProposal> propose(te::Edit& edit,
                                                  te::TimeRange range,
                                                  double targetLufs = -18.0,
                                                  double ceilingDb = -1.0,
                                                  const std::atomic<bool>* cancelFlag = nullptr);

    /** Applies every proposal as one undo step. */
    static bool apply(te::Edit& edit, const std::vector<TrackGainProposal>& proposals);

    static juce::var toVar(const std::vector<TrackGainProposal>&);
};

} // namespace kantus
