#pragma once

#include <juce_core/juce_core.h>

#include "engine/BandContext.h"

#include <utility>
#include <vector>

namespace kantus {

/**
    One generated drum event, in beats relative to the region start.

    Hi-hat articulation encoding: a DrumNote with pitch 4 and articulation "cc4"
    is not a note. It carries a MIDI CC4 (hi-hat pedal) message: velocity holds the
    controller value 0..127, lengthBeats is 0, and the note is written at startBeats.
    Everything else is a normal note on with pitch as the note number.

    Drum notes use channel 10, the General MIDI drum channel.
*/
struct DrumNote
{
    int pitch = 36;
    double startBeats = 0.0;
    double lengthBeats = 0.25;
    int velocity = 100;
    int channel = 10;
    bool muted = false;
    juce::String articulation;
};

/**
    A3-09 (R20 DR12): one per-group pattern. There is one string per group with `.` off,
    `1` probable and `2` main, and an optional table velocity and piece per cell from the
    corpus build. The strings tile across the region, bars long.
*/
struct DrumPattern
{
    static constexpr int groupCount = 5;

    int bars = 2;
    juce::String cellStrings[groupCount];
    std::vector<int> velocities[groupCount];      // per cell, 0 means the style's own velocity
    juce::StringArray pieces[groupCount];         // per cell, a drumPieceId or empty

    bool isEmpty() const noexcept;
    int cellsPerBar() const noexcept;

    /** Reads one pattern in the patterns.json shape. */
    static DrumPattern fromVar (const juce::var& pattern, juce::String* error = nullptr);
};

/**
    The complete recipe for one generated region.

    Ranges follow the Player region contract: Complexity, Intensity, Ghost Amount,
    Dynamics, Humanize and Fill Amount are 0..1, Feel is -1 (laid back) to +1
    (pushing). The generator clamps out of range input instead of asserting.

    pieceMask has one bit per DrumPiece value (bit i set means DrumPiece i may
    play). Muted pieces are removed after everything else has been decided.
*/
struct DrummerRequest
{
    juce::String style = "rock";      // rock, pop, funk, jazz, ballad, punk, electronic
    int bars = 4;
    int beatsPerBar = 4;
    double bpm = 120.0;
    double complexity = 0.5;          // 0..1
    double intensity = 0.5;           // 0..1
    double ghostAmount = 0.3;         // 0..1
    double dynamics = 0.5;            // 0..1
    double feel = 0.0;                // -1..1, negative laid back, positive pushing
    double humanize = 0.35;           // 0..1, the shipped default for a new region (Owner R20 Q2 b)
    double swing = 0.0;               // 0..1
    bool swingSixteenths = false;
    double fills = 0.0;               // 0..1 Fill Amount
    double fillComplexity = 0.5;
    double followStrength = 0.75;     // 0..1 how hard the kicks bend toward a followed track
    double variation = 0.3;           // 0..1 Phrase Variation, the shipped default (A2-03)
    double hatOpenness = 0.5;         // 0..1 shifts the per bar probability of semi and open hats
    juce::String percussion = "off";  // off, tambourine, shaker, claps, auto (R20 DR8)
    juce::String brushMode = "off";   // off, taps, sweep, auto (R20 DR9)
    int sweepNote = -1;               // brush sweep pad, -1 plays the closest available articulation
    juce::uint32 seed = 1;
    bool halfTime = false;
    bool doubleTime = false;
    int crashNote = 49;
    int rideNote = 51;
    int openHatNote = 46;
    int closedHatNote = 42;
    int pedalHatNote = 44;
    juce::uint32 pieceMask = 0xffffffffu;

    // A3-07 (R20 DR10): per piece complexity, -1 follows the global Complexity.
    double kickComplexity = -1.0;
    double snareComplexity = -1.0;
    double hatComplexity = -1.0;
    double percComplexity = -1.0;

    // A3-07: hat roll override, 0 follows the style. The window is in beats, the rate is
    // the note denominator (24 or 32).
    double hatRollWindow = 0.0;
    int hatRollRate = 0;

    // A3-09: an optional per-group pattern that forces its mains and clears its off cells.
    DrumPattern pattern;
};

/**
    What the rules drummer did for the last generate() call, for receipts and tests.

    The rules generator never plays corpus phrases; corpusTablesUsed reports whether the
    measured GrooveStats velocity and ghost tables shaped this take. An odd meter sets
    oddMeter, never consults the corpus tables, and never reports a rock fallback: it plays
    the shared odd meter group layer, so fallbackWarning stays empty.
*/
struct DrummerGenerationInfo
{
    bool oddMeter = false;
    bool corpusTablesUsed = false;
    bool rockFallback = false;
    juce::String rulesProfile;
    juce::String fallbackWarning;
    double barLengthBeats = 4.0;
    std::vector<double> groupStarts;                 // bar 0, region relative quarter beats
    std::vector<std::pair<double, double>> fillSpans; // output beat start and end
};

/**
    Pure, deterministic drum generator: a rules player, not a model.

    Pipeline: skeleton by style and meter (kick, backbeat, ghosts on sixteenth
    slots, hats with a Moeller contour, ride pattern for jazz), fills (four shapes,
    chosen per bar), a crash for heavy fills, then the performance pass.

    Velocity: the accent family is the backbeat, downbeat and hat accents. The ghost
    family sits accentGapForStyle() below the accent. Ghost Amount changes how often
    ghosts appear, never the accent velocity. Intensity moves both families by the
    same amount, so the gap depends only on the style and on Dynamics. Closed hats
    follow a four step cycle on sixteenths (or two on eighths) and a rebound taper
    softens a second hit of the same piece that follows within 120 ms.

    Timing: swing comes from BandContext::swungBeat, and Feel and the shared drift
    come from the BandContext too, so the drummer and the other Session Players move
    together. Every hit adds a seeded per limb residual keyed by bar, slot tick and
    piece. The snare leans slightly earlier when pushing. Electronic keeps a fifth of
    the humanize amount.

    Limbs: at most two hand pieces sound in any 15 ms window. A crash or tom removes
    the hat or ride at its slot, and the hat goes before the snare.

    Fills: four shapes (snare build, descend, kick and snare, tom groove), chosen by a
    draw keyed by absolute bar. Fills never write a note at or past the region end,
    and a fill that ends a middle phrase puts its crash on the next downbeat. Bars
    that hold no fill are unchanged when fills change. A fill swings with the band
    when the style swings, shuffle and jazz fills sit on the triplet grid (every step
    is a whole 1/12 of a beat), and every hand stroke carries R or L sticking: right
    and left alternate, and a stroke a hand cannot reach inside fillHandFloorMs is
    left out. Fill kicks are played by the foot and carry no hand.

    Controllers: hi-hat CC4 uses the General MIDI map's Roland polarity, with closed
    at 110 and open at 10, and the value is sent with each hat change.

    Half Time and Double Time scale the skeleton and the hat subdivision. When both
    flags are set, Half Time wins.
*/
class DrummerGenerator
{
public:
    /**
        Generates the whole region from a plain context: regionLengthBeats is
        bars * beatsPerBar, the pocket comes from the request, and no fill precedes
        the region. Same request and seed always produce the same notes.
    */
    static std::vector<DrumNote> generate (const DrummerRequest& request);

    /**
        Generates the region against a shared band context: the swing, feel and
        drift come from context, the region length bounds every note, and a region
        that follows a fill starts with a crash. The request supplies the style,
        the humanize amount and the mask.
    */
    static std::vector<DrumNote> generate (const DrummerRequest& request, const BandContext& context);

    /**
        N6: the section level and arc of a rendered region, applied by both engines. Each section's kit hits
        (not ghosts, not percussion, not controllers) take one scale so their mean velocity lands on the level of
        the section energy, shifted by Intensity. Relative accents and ghost levels are kept. In a chorus-level
        section the offbeat hats of beats 2 and 4 open, when the piece mask allows the open hat.
    */
    static void applySectionEnergy (std::vector<DrumNote>& notes, const BandContext& context,
                                    const DrummerRequest& request);

    /**
        Stable FNV-1a 64 bit hash over the rounded note values, as 16 lowercase hex
        characters. The hashed text is one line per note:

        pitch|startMicroBeats|lengthMicroBeats|velocity|channel|muted|articulation

        Micro beats are beats * 100000 rounded with llround. Lines end with a single
        newline, including the last one.
    */
    static juce::String goldenHash (const std::vector<DrumNote>& notes);

    /** The canonical text described above, exposed for tracing and tests. */
    static juce::String notesToCanonicalText (const std::vector<DrumNote>& notes);

    /**
        The shortest time one hand may strike two loud fill notes.

        UNVERIFIED: a first estimate for an accented single stroke, not measured on the
        pad or against corpus fills. Tune it by ear; the value is used by the sticking
        pass, so a fill thins itself when the tempo is faster than one hand can play.
    */
    static constexpr double fillHandFloorMs = 80.0;

    /** Accent to ghost velocity gap in MIDI velocity units for a style and Dynamics. */
    static double accentGapForStyle (const juce::String& style, double dynamics);

    /**
        A3-07 (R20 DR10): true when the style is a programmed electronic profile, so its
        kit choice and its default Humanize (0.1) come from the electronic set.
    */
    static bool isElectronicStyle (const juce::String& style);

    /**
        A3-07: the velocities of a hat roll, v_i = v0 + delta * i / n, rounded to whole
        velocity units and clamped to 1..127. n is the count of notes.
    */
    static std::vector<int> hatRollVelocities (int startVelocity, int delta, int count);

    /** A3-09: the shipped resources/drummer/patterns.json, found from the working directory. */
    static juce::File locatePatternsFile();

    /** A3-09: one named pattern of one family from the patterns file. */
    static DrumPattern patternByName (const juce::String& family, const juce::String& name,
                                      juce::String* error = nullptr);

    /** Serialises the recipe to a DynamicObject based var. */
    static juce::var presetToVar (const DrummerRequest& request);

    /** True when the style has its own rules profile. Unknown styles fall back to rock. */
    static bool hasDedicatedProfile (const juce::String& style);

    /** The receipt of the last generate() call on this thread. */
    static DrummerGenerationInfo lastGenerationInfo();

    /** Reads a recipe back, filling missing or malformed fields from the defaults. */
    static DrummerRequest presetFromVar (const juce::var& preset);
};

} // namespace kantus
