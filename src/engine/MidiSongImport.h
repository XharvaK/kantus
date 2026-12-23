#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

class ProjectController;

/** What a MIDI file holds, in quarter notes from its start, whatever the song it goes into. */
struct MidiFileSong {
    struct Note {
        int pitch = 60;
        int velocity = 100;
        double start = 0.0;
        double length = 0.5;
    };

    struct Controller {
        double at = 0.0;
        int type = 0;      ///< a controller number, or one of the engine's own types for bends and pressure
        int value = 0;     ///< 14 bits, as the engine keeps it
        int metadata = -1; ///< the key, for pressure on one key
    };

    /** One instrument: what one channel of one track plays. */
    struct Part {
        juce::String name;  ///< the track's name in the file, or the instrument's
        int program = -1;   ///< General MIDI, 0 to 127; -1 where the file doesn't say
        bool drums = false;
        std::vector<Note> notes;
        std::vector<Controller> controllers;           ///< pedal, bends, modulation: what the notes need
        std::vector<std::pair<double, int>> volumes;   ///< the channel's volume, 0 to 127
        int pan = -1;                                  ///< 0 to 127
    };

    struct Meter {
        double at = 0.0;
        int numerator = 4;
        int denominator = 4;
    };

    std::vector<Part> parts;
    std::vector<std::pair<double, double>> tempos;         ///< quarter notes a minute
    std::vector<Meter> meters;
    std::vector<std::pair<double, juce::String>> sections; ///< the file's markers

    static std::optional<MidiFileSong> read(const juce::File& file, juce::String* error = nullptr);
};

/** Brings a MIDI file into the song: one track for each part, with a sound that fits, its pedal and
    bends, and the file's volume and pan on the fader. A song that is still empty takes over the
    file's tempo, meter and section names; any other keeps its own. One undo step. Message thread. */
class MidiSongImport final {
public:
    MidiSongImport() = delete;

    struct Result {
        bool ok = false;
        juce::String error;
        std::vector<te::EditItemID> clips;
        juce::String message; ///< what there is to say about it, or empty
    };

    /** A single part goes onto the given track, if it is one for instruments; several get their own. */
    static Result import(ProjectController& project, const juce::File& file, te::AudioTrack* onto, double startBeat);

    /** Every note of the file in one region on this track. */
    static bool mergeOnto(te::AudioTrack& track, const juce::File& file, double startBeat, juce::String* error = nullptr);

    /** "Fretless Bass" for 35. */
    static juce::String instrumentName(int program);
};

} // namespace kantus
