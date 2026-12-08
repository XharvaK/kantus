#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <array>
#include <utility>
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
    Piecewise linear velocity curve from generator velocity to kit velocity.

    points are (input, output) pairs sorted by input. Inputs below the first point
    and above the last one take the end values. The result is clamped to 1..127.
    An empty curve is the identity.
*/
struct VelocityCurveProfile
{
    std::vector<std::pair<int, int>> points;

    int map (int velocity) const;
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

    /**
        Hand percussion: a GM key that is not a drum role (congas, bongos, claves, cabasa,
        agogo). The kit plays such a hit only when it declares the key here, on the kit note
        given; any other hit of that kind is dropped and counted. The first binding for a
        GM key wins, as with add().
    */
    DrumMap& addHandPercussion (int gmKey, int kitKey);

    /** Kit note for a GM hand percussion key, or -1 when the kit does not declare it. */
    int handKeyFor (int gmKey) const noexcept;

    /** True when the kit declares at least one hand percussion key. */
    bool declaresHandPercussion() const noexcept;

    /**
        Translates note on and note off pairs from this map onto target.

        Roles missing from the target are dropped and reported once per role, for
        example "3 notes dropped, no ride bell in kit". Notes that this map does not
        recognise pass through unchanged, and controller messages are never altered.
        The returned messages are sorted by timestamp.
    */
    RemapResult remap (const juce::MidiMessageSequence& source, const DrumMap& target) const;

    /** Hi-hat pedal polarity. True means closed is the high value (Roland and VST). */
    bool getCc4ClosedIsHigh() const noexcept { return cc4ClosedIsHigh; }
    void setCc4ClosedIsHigh (bool closedIsHigh) noexcept { cc4ClosedIsHigh = closedIsHigh; }

    /**
        Controller value for a hi-hat openness from 0 (closed) to 1 (open).

        Closed high gives round (110 - 100 * openness), clamped to 0..127. The
        inverted polarity gives 127 minus that value.
    */
    int cc4Value (double openness) const;

    /** Generator velocity to kit velocity for this map. */
    const VelocityCurveProfile& velocityCurve() const noexcept { return velocityCurveProfile; }
    void setVelocityCurve (VelocityCurveProfile curve) { velocityCurveProfile = std::move (curve); }

    /** A2-05 (R20 DR7): a per piece calibration from the kit's own SFZ velocity layers. A
        piece without one uses the map's single curve. Message thread, set at patch load. */
    void setPieceCurve (DrumPiece piece, VelocityCurveProfile curve);
    bool hasPieceCurve (DrumPiece piece) const noexcept;

    /** Generator velocity to kit velocity for one piece: the calibrated curve when the kit
        provided one, else the map's curve. */
    int mapVelocity (DrumPiece piece, int velocity) const;

    /** General MIDI percussion, 35 and 36 kick through 82 shaker. */
    static DrumMap generalMidi();

    /**
        AVL Drumkits SFZ kits (Black Pearl and Red Zeppelin share this layout).

        Built from the SFZ key and sample names on disk. Keys 35, 48, 50, 52 and 58
        are chokes, swishes or stick clicks and are not bound. 56 cowbell is kept as
        an unplayed role. The snare layers are 1-26, 27-52, 53-77, 78-102 and
        103-127, and the velocity curve keeps ghosts in the softest layer.
    */
    static DrumMap avlDrumkits();

    /**
        Roland TR-808 kit from TR808.sfz (Fischer samples).

        Kick, rimshot, snare, clap, toms, hats and the single cymbal sit on their
        note numbers. The cymbal serves crash and ride, and the map has no ride bell
        and no china. Cowbell, congas and claves are kept as unplayed roles.
    */
    static DrumMap tr808();

    /**
        Salamander Drumkit, from ALL.sfz with no includes.

        The kit has two toms (43 low, 45 high), so the high and mid tom both play 45.
        Snare off samples (37, 39) are not bound because they are not rimshots.
        The snare layers are ghost 1-29, mezzo piano 30-59, forte 60-100 and fortissimo
        101-127, and the velocity curve keeps ghosts in the ghost layer.
    */
    static DrumMap salamanderDrumkit();

    /**
        Roland TD-11 note layout. Tom 1 is tomHigh, tom 2 tomMid and tom 3 tomLow.
        Hat bow and edge, crash and ride pairs and the rim notes are all bound.
    */
    static DrumMap rolandTd11();

    /** MT Power Drum Kit 2. */
    static DrumMap mtPowerDrumKit();

    /** Karoryfer Swirly Drums brushed drum kit. */
    static DrumMap swirlyDrums();

    /**
        FreePats World Percussion (WorldPercussion.sfz). The keys come from the SFZ itself:
        cajon, bongos, congas, claves, maracas, egg shakers, tambourine and clap on 48 to 71.
        Congas, bongos and claves are hand percussion; the rest are bound roles.
    */
    static DrumMap freepatsWorld();

    /** FreePats darbuka, from the same SFZ: doum, tek and pa on 69 to 71, which the bongo and conga keys reach. */
    static DrumMap freepatsDarbuka();

    /** Map for a stable id: gm, avl, 808, salamander, td11, mtpower, swirly, freepats-world or freepats-darbuka. Unknown ids give gm. */
    static DrumMap byId (const juce::String& id);

    /** The ids byId() accepts. */
    static juce::StringArray ids();

private:
    juce::String name;
    std::vector<DrumMapEntry> entries;
    std::vector<std::pair<int, int>> handPercussion; // GM key, kit key
    bool cc4ClosedIsHigh = true;
    VelocityCurveProfile velocityCurveProfile;
    std::array<VelocityCurveProfile, 20> pieceCurves;
};

} // namespace kantus
