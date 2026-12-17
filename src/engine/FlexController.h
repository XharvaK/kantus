#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** Flex Time and tempo following on Tracktion's WarpTimeManager and Rubber Band. */
class FlexController final {
public:
    enum class Mode {
        off,
        monophonic,
        polyphonic,
        slicing,
        speed
    };

    struct Transient {
        double seconds = 0.0;
        double strength = 0.0;
    };

    struct MarkerInfo {
        int index = 0;
        double sourceSeconds = 0.0;
        double warpSeconds = 0.0;
    };

    FlexController() = delete;

    static juce::String modeToString(Mode);
    static Mode modeFromString(const juce::String&);
    static te::TimeStretcher::Mode engineMode(Mode);

    static Mode getMode(const te::WaveAudioClip& clip);
    static bool setMode(te::WaveAudioClip& clip, Mode mode);

    static bool setAutoTempo(te::WaveAudioClip& clip, bool shouldFollowTempo);

    /** Energy based transient detection on a background-safe file read. Results cache by file and mtime. */
    static std::vector<Transient> detectTransients(const te::WaveAudioClip& clip,
                                                   double riseDb = 9.0,
                                                   double minimumGapSeconds = 0.035);

    /** Same analysis on a file directly; reported times start at the file's zero. */
    static std::vector<Transient> detectTransientsInFile(const juce::File& file,
                                                         double riseDb = 9.0,
                                                         double minimumGapSeconds = 0.035);

    static std::vector<MarkerInfo> getMarkers(const te::WaveAudioClip& clip);
    static int addMarker(te::WaveAudioClip& clip, double sourceSeconds, double warpSeconds);
    /** Moves a warp marker. Pass beginTransaction=false for a drag that already
        opened one transaction, so the whole gesture is a single undo step. */
    static bool moveMarker(te::WaveAudioClip& clip, int index, double warpSeconds,
                           bool beginTransaction = true);
    static bool removeMarker(te::WaveAudioClip& clip, int index);

    /** Aligns detected onsets to the beat grid at the clip start with a strength and optional swing. */
    static int quantize(te::WaveAudioClip& clip,
                        double strength = 1.0,
                        bool triplets = false,
                        double swing = 0.0,
                        double riseDb = 9.0,
                        double minimumGapSeconds = 0.035);

    static juce::var toJson(const te::WaveAudioClip& clip);
};

} // namespace kantus
