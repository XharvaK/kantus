#pragma once

#include <juce_core/juce_core.h>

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
    The complete recipe for one generated region.

    Ranges follow the Player region contract: Complexity, Intensity, Ghost Amount,
    Dynamics, Humanize and Fill Amount are 0..1, Feel is -1 (laid back) to +1
    (pushing). The generator clamps out of range input instead of asserting.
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
    double humanize = 0.25;           // 0..1
    double swing = 0.0;               // 0..1
    bool swingSixteenths = false;
    double fills = 0.0;               // 0..1 Fill Amount
    double fillComplexity = 0.5;
    juce::uint32 seed = 1;
    bool halfTime = false;
    bool doubleTime = false;
    int crashNote = 49;
    int rideNote = 51;
    int openHatNote = 46;
    int closedHatNote = 42;
    int pedalHatNote = 44;
};

/**
    Pure, deterministic drum generator.

    The generator is a rules player, not a model. The visible pipeline is:
    skeleton by style and meter, two and four bar variation, complexity ornaments,
    ghost layer, fills, swing, piece aware feel, seeded humanize, velocity clamp.

    Core kit notes (kick, snare, toms, clap) use General MIDI numbers. The five note
    fields in the request cover the cymbals and hats. Translate the result onto a
    kit with DrumMap::remap().

    Half Time and Double Time scale the skeleton and the hat subdivision. The bar
    count is the output bar count, so Half Time covers the same region with half as
    many written bars. When both flags are set, Half Time wins.

    Velocity model: two families. The accent family is the backbeat, downbeat and
    hat accents. The ghost family is the quiet snare layer. Ghost Amount changes how
    often ghosts appear, never the accent velocity. Intensity moves both families
    by the same amount, so the accent to ghost gap depends only on the style and on
    Dynamics. The gap is exposed by accentGapForStyle() so callers and tests read the
    same number the generator uses.

    Microtiming is piece aware and style shaped: positive Feel is pushing, so the
    snare moves up to 12 ms early and the hats move the opposite way, up to about
    6.6 ms late for rock, with the kick at 20 percent of the snare move. Style
    ratios scale those amounts. Swing delays off-beat subdivisions before Feel runs.
    Humanize is a seeded triangular residual with a per piece sigma in milliseconds,
    and one residual drives both timing and velocity, so the result is correlated and
    never uniform jitter.

    Fill ladder for a four bar phrase:
    fills 0: no fill.
    fills up to 0.33: one fill at the end of the final bar of the phrase.
    fills up to 0.66: also a shorter, lighter pickup at the end of bar 2.
    fills above 0.66: longer fills, a denser subdivision, and a crash on the next
    downbeat. Mid-phrase fills are always shorter than the phrase-end fill.
    The final crash sits on the region end, past the last note, so a caller baking
    into a fixed length clip may drop or move it.
*/
class DrummerGenerator
{
public:
    /** Generates the whole region. Same request and seed always produce the same notes. */
    static std::vector<DrumNote> generate (const DrummerRequest& request);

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

    /** Accent to ghost velocity gap in MIDI velocity units for a style and Dynamics. */
    static double accentGapForStyle (const juce::String& style, double dynamics);

    /** Serialises the recipe to a DynamicObject based var. */
    static juce::var presetToVar (const DrummerRequest& request);

    /** Reads a recipe back, filling missing or malformed fields from the defaults. */
    static DrummerRequest presetFromVar (const juce::var& preset);
};

} // namespace kantus
