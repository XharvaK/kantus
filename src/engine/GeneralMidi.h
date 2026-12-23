#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

struct PatchInfo;

/** The 128 instruments every MIDI program knows by number, and the sounds of Kantus that play them:
    what a MIDI file asks for on its way in, and what a track says it is on its way out. */
class GeneralMidi final {
public:
    GeneralMidi() = delete;

    /** "Fretless Bass" for 35. */
    static juce::String nameOf(int program);

    struct Patch {
        juce::String id;
        bool isClose = false; ///< false where it is only a relative, for want of anything better
    };
    static Patch patchFor(int program);

    struct Sound {
        bool drums = false;
        int program = -1; ///< -1 where nobody can say, such as another maker's plugin
    };
    static Sound of(const PatchInfo& patch);
    static Sound of(te::AudioTrack& track);

    /** The words that ask Magenta for this instrument, or for the nearest one it plays well. */
    static juce::String wordsForMagenta(int program, bool chords);
};

} // namespace kantus
