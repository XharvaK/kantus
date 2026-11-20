#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/** Piece roles the Drummer generator asks for, independent of any kit's note numbers. */
enum class DrumPiece
{
    kick,
    snare,
    sideStick,
    snareGhost,
    hatClosed,
    hatPedal,
    hatOpen,
    tomLow,
    tomMid,
    tomHigh,
    ride,
    rideBell,
    crash,
    china,
    clap,
    rim,
    shaker,
    tambourine,
    other
};

/** Name used in drops and warnings, for example "no ride bell in kit". */
juce::String drumPieceName (DrumPiece piece);

/** Stable identifier used by presets and content tables, for example "rideBell". */
juce::String drumPieceId (DrumPiece piece);

/** One note number bound to a role. Names are the kit's articulation labels. */
struct DrumMapEntry
{
    int midiNote = 36;
    DrumPiece piece = DrumPiece::kick;
    juce::String name;
};

/** Outcome of translating a sequence from one map onto another. */
struct RemapResult
{
    juce::Array<juce::MidiMessage> messages;
    int droppedNotes = 0;
    juce::StringArray warnings;
};

/**
    A note layout for one drum instrument.

    The map is a plain ordered list, so noteFor() is deterministic when a kit maps
    several notes to one role (GM has two kicks, two crashes and so on). The first
    entry for a role wins.

    Articulation level substitutions are fixed and documented:
    snareGhost resolves through snare and hatPedal resolves through hatClosed, so a
    kit without a dedicated ghost sample or a pedal hat still plays the note.
    Every other missing role has no substitute and returns the fallback note.
*/
class DrumMap
{
public:
    DrumMap() = default;
    explicit DrumMap (juce::String mapName);

    const juce::String& getName() const noexcept { return name; }
    const std::vector<DrumMapEntry>& getEntries() const noexcept { return entries; }

    /** Appends one binding. Chained calls keep the table readable. */
    DrumMap& add (DrumPiece piece, int midiNote, juce::String entryName);

    /** Note number for a role, or fallbackNote when the map cannot play it. */
    int noteFor (DrumPiece piece, int fallbackNote = -1) const;

    /** Role for a note number, or DrumPiece::other when the note is not in the map. */
    DrumPiece pieceFor (int midiNote) const;

    /** True when noteFor() resolves the role, including the documented fallbacks. */
    bool hasPiece (DrumPiece piece) const;

    /** True when this map binds the note number explicitly. */
    bool containsNote (int midiNote) const;

    /**
        Translates note on and note off pairs from this map onto target.

        Roles missing from the target are dropped and reported once per role, for
        example "3 notes dropped, no ride bell in kit". Notes that this map does not
        recognise pass through unchanged, and controller messages are never altered.
        The returned messages are sorted by timestamp.
    */
    RemapResult remap (const juce::MidiMessageSequence& source, const DrumMap& target) const;

    /** General MIDI percussion, 35 and 36 kick through 82 shaker. */
    static DrumMap generalMidi();

    /**
        AVL Drumkits SFZ kits.

        Assumption: the AVL Drumkits SFZ kits ship the General MIDI note layout.
        The table is written out explicitly so a kit that deviates is corrected in
        one place rather than in the generator.
    */
    static DrumMap avlDrumkits();

    /**
        Roland TR-808 style electronic kit on a GM-like layout.

        Kick, snare, rim, clap, hats and toms sit on their GM numbers so a GM groove
        plays without edits. The 808 has one cymbal, so it serves crash and ride, and
        the map has no ride bell and no china.
    */
    static DrumMap tr808();

    /**
        MT Power Drum Kit 2.

        Assumption: the plugin advertises a General MIDI compatible layout. The
        names follow the plugin's own labels; the note numbers are GM.
    */
    static DrumMap mtPowerDrumKit();

private:
    juce::String name;
    std::vector<DrumMapEntry> entries;
};

} // namespace kantus
