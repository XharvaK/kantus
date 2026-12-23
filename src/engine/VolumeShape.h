#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** Volume that changes along the song, in plain steps: the vocals louder in the chorus, the drums
    fading out in the outro, the song fading out at the end. They are ordinary points on the volume
    curve, so the lane shows them and every one can be dragged.

    Without a track it is the whole song: the volume of the Stereo Out. Each is one undo step.
    Message thread only. */
class VolumeShape final {
public:
    VolumeShape() = delete;

    struct Result {
        bool ok = false;
        juce::String message;
    };

    /** Everything between these beats this much louder or softer; what is drawn there keeps its shape. */
    static Result change(te::Edit& edit, te::AudioTrack* track, double startBeat, double endBeat, double byDb);
    /** Fades in from silence, or out to it. A fade out stays silent when nothing plays after it. */
    static Result fade(te::Edit& edit, te::AudioTrack* track, double startBeat, double endBeat, bool in);

    /** One volume all along again: the one the fader had. */
    static Result flatten(te::Edit& edit, te::AudioTrack* track);

    /** True when the volume moves along the song, so the fader alone no longer says how loud it is.
        Without a track it is about the Stereo Out. */
    static bool isDrawn(te::Edit& edit, te::AudioTrack* track);

    struct LinePoint {
        double beat = 0.0;
        float height = 0.0f; ///< 1 where the song is loudest, 0 where it is silent
    };

    /** The volume of the whole song as a line to draw, up to where the music ends. Empty when it
        stays the same. */
    static std::vector<LinePoint> songLine(te::Edit& edit);
};

} // namespace kantus
