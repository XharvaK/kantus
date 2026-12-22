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
};

/** What a track is in a mix, front to back. */
enum class MixPlace { voice, drums, bass, around, behind };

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

    /** By the player's role, the words of its sound and the name of the track. */
    static MixPlace placeOf(te::AudioTrack& track);
    /** How far behind the voice a place sits, in dB. */
    static double levelOf(MixPlace place) noexcept;

    /** Where each fader should be: the voice at targetLufs, everything else at its place behind it.
        When a fader would have to go past its top, or a peak past the ceiling, all of them come down
        instead, so that the places stay. The tracks of one kit or stack move together. */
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
