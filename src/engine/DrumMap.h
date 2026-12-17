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
    snareRim,
    other
};

/** One note number bound to a role. Names are the kit's articulation labels. */
struct DrumMapEntry
{
    int midiNote = 36;
    DrumPiece piece = DrumPiece::kick;
    juce::String name;
};

/**
    A note layout for one drum instrument.

    The map is a plain ordered list, so noteFor() is deterministic when a kit maps
    several notes to one role (GM has two kicks, two crashes and so on). The first
    entry for a role wins.

    Articulation level substitutions are fixed and documented:
    snareGhost and snareRim resolve through snare, and hatPedal resolves through
    hatClosed, so a kit without a dedicated sample still plays the note.
    Every other missing role has no substitute and returns the fallback note.

    Notes that a kit ships only as chokes, swishes or stick clicks are deliberately
    left unbound, so they never play a role.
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

private:
    juce::String name;
    std::vector<DrumMapEntry> entries;
};

} // namespace kantus
