#pragma once

#include <juce_core/juce_core.h>

namespace kantus {

/** A few words on some bars of a Magenta track in the timeline: they are being written, or they no
    longer fit the song. A click on the words opens a menu. */
struct LaneNote {
    enum class Kind {
        writing,
        doesNotFit
    };

    Kind kind = Kind::writing;
    juce::String trackId;
    double startBeat = 0.0;
    double endBeat = 0.0;
    juce::String text;     ///< "Writing 42 %", "Chords changed"
    double progress = 0.0; ///< of the writing, 0..1

    bool operator==(const LaneNote&) const = default;
};

} // namespace kantus
