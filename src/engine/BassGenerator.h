#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Bass Player region. Ranges are clamped, never asserted.

    Complexity is rhythm (how busy and syncopated the line is). Melody is pitch
    vocabulary (root only up to chord tones, passing and approach notes). Logic
    keeps those two apart (Complexity on the XY pad, Melody in its own menu), so
    Kantus does too; they interact only gently (very high complexity unlocks
    passing notes a little earlier).

    MIDI notes are raw integers. 28 is the low E of a four string bass (E1 when
    C4 is 60), 23 is the low B of a five string bass.
*/
struct BassRequest
{
    juce::String style = "rockFinger";
    int bars = 4;
    double complexity = 0.5;      // rhythm density and syncopation
    double intensity = 0.5;       // effort: velocity, attack, octave and drive
    double dynamics = 0.5;        // accent spread
    double melody = 0.5;          // 0 root only, 0.35 root five octave, 0.6 chord tones, 0.8 passing, 1 riff
    double octaves = 0.3;         // octave jump probability
    double phrasing = 0.6;        // note length, 0 staccato .. 1 legato
    int lowestNote = 28;          // 23..36
    int highestNote = 55;         // 43..64
    double slides = 0.3;          // pitch bend slide probability

    /** How a slide is played (R20 BA6):
        pitchBend   RPN 0 declares the wheel range, then an eased bend over the slide.
        studioBass  the patch's own slide keyswitch, when emitKeyswitches says the patch has one;
                    without one the generator falls back to pitchBend.
        overlap     the previous note is held 30 to 60 ms into the next one, for a mono
                    instrument with portamento.
    */
    juce::String slideMode = "pitchBend";

    /** Wheel range in semitones for pitchBend slides. 0 follows the style: 12 for the gliding
        synth styles and 2 otherwise. The recipe's default of 2 is the generic two semitone
        wheel, so it also means "follow the style"; see slideRangeFor. */
    int slideRange = 0;

    double ghostsAndMutes = 0.3;  // dead notes and muted ghosts
    double fills = 0.4;           // turnarounds at phrase ends
    double fillComplexity = 0.5;
    bool followChords = true;     // false plays the key tonic everywhere
    double followStrength = 0.75; // how hard the line locks to followed kicks

    /** Lock mode (R20 BA5):
        auto        kicks lock and snare space stays where the style asks for it (the old behaviour)
        kickOnly    kicks lock, never snare space
        snareSpace  kicks lock and snare space applies to every style
        off         no kick lock and no snare space
    */
    juce::String lockMode = "auto";
    double feel = 0.0;            // -1..1, added to the band feel

    /** Phrase variation (R20 BA4). 0 keeps the curated cells exactly as written; each bar
        draws the four BA4 mutations at 0.15 x variation each. Anchors never mutate. */
    double variation = 0.0;

    /** Pickup hits on 2 and 4 (R20 BA7, the Logic option). Off by default. */
    bool pickupHits = false;

    /** The recipe's own swing, used only when the band context publishes none (R20 B5).
        When the followed drummer publishes measuredSwing, or the region has its own swing,
        the context value wins and this is ignored. */
    double swing = 0.0;

    /** R20 BA9 sequenced style: note length as a fraction of its step, 0.1 to 0.95. */
    double gate = 0.55;

    /** R20 BA9 808 style: chance an empty eighth right after a note repeats it, 0 to 1. */
    double repeats = 0.0;

    /** R20 BA9 808 style: chance the last beat of a four bar phrase becomes triplets, 0 to 1. */
    double triplets = 0.0;

    /** R20 BA9 pump style: ducking depth A of e(phi) = 1 - A (1 - phi)^s, 0 to 1. */
    double pumpAmount = 0.6;

    /** R20 BA9 pump style: curve s of e(phi) = 1 - A (1 - phi)^s, 0.25 to 8. */
    double pumpShape = 2.0;

    /** R20 BA9 optional CC LFO, shared with the synth keys. Off by default. */
    bool lfoEnabled = false;
    juce::String lfoShape = "sine";    // sine, triangle, saw, square, random
    juce::String lfoSync = "beats";    // region, chord, beats, free, random
    int lfoController = 74;
    int lfoCentre = 64;
    int lfoDepth = 40;                 // peak deviation in controller units
    double lfoRate = 1.0;

    double humanize = 0.5;        // 0..1, 0.5 is a good player
    juce::uint32 seed = 1;
    bool emitKeyswitches = false; // only for keyswitched bass instruments (MIDI 12..21)
    int channel = 1;
};

/** The target-note plan for one chord change, or one walking bar (R20 BA2 and BA3).
    Values are the ones the generator plays: a plan is drawn before any note is placed,
    so tests and receipts can read it without inspecting the events. */
struct BassApproachPlan
{
    double changeBeat = 0.0;     // region beat the target lands on
    int targetPitch = 0;         // T
    int approachPitch = 0;       // the note that resolves into T
    int firstPitch = 0;          // the first note of an enclosure, otherwise 0
    /** chromaticBelow, chromaticAbove, scaleStep, dominant, octave, enclosure or none. */
    juce::String kind;
};

/**
    Pure, deterministic Bass Player.

    How it plays (the short version, see the .cpp for the long one):

    1. Form. The line is built in four bar phrases: bar 1 states the groove,
       bars 2 and 3 repeat it with small seeded ornaments, bar 4 turns around
       into the next phrase (or fills when Fills asks for it). Bars 5 to 8 reuse
       the groove with a second variant so an eight bar phrase reads A A A' B.
       A player who repeats with intent sounds human; random per bar does not.

    2. Groove cells. Each style owns six bar rhythm cells in three complexity
       tiers. A cell step names a role, not a pitch: anchor, octave, fifth, third,
       seventh, approach, passing, dead note, next chord anticipation. A cell
       carries its own resolution and length, so a 3/4, 6/8, 12/8 or 5/4 bar reads
       it in its own meter instead of wrapping a 4/4 cell (R20 BA8).

    3. Harmony. Roles resolve against the chord at the note, with the slash bass
       as anchor. A note that starts within half a beat before a chord change and
       rings into it is heard against the next chord (anticipation). Anchor
       registers are chosen first for every chord span, minimising leaps inside
       [lowestNote, highestNote], so fills never change later bars.

    4. Band lock. With followed drum kicks (BandContext::followRhythm) the line
       snaps nearby notes onto strong kicks, keeps the kick's own played time and
       adds a small shared residual (BA1) so bass and kick breathe together,
       adds anchors on strong kicks it would have missed, never re-triggers on
       kick doubles closer than 160 ms (rebound rule), and in funk and soul ends
       notes just before snare backbeats so the snare speaks. In funk it also
       never starts one on a backbeat the cell leaves empty. lockMode picks the
       rules: auto keeps the style's own snare space, kickOnly drops it,
       snareSpace applies it everywhere and off locks nothing.

    5. Performance. Velocity follows the metric hierarchy, intensity and section
       energy, plus the R20 BA7 phrase arc and the per-style dead note table.
       Timing follows the band pocket (swing warp, shared drift or the drummer's
       own pocket, feel) plus a small style offset. A final pass keeps the line
       strictly monophonic (12 ms gaps) except deliberate legato pairs and overlap
       slides, and every pitch bend slide returns to centre.

    6. Targets. R20 BA2 and BA3: every chord change gets a target T and a weighted
       approach into it, the walking style plans target notes before its
       trajectory, variation mutates non-anchor notes only (R20 BA4), and pickup
       hits are optional. The plan is readable through planApproaches.
*/
class BassGenerator
{
public:
    /** figuresOut, when given, receives the figures this region stated (and the carried ones it reused), keyed by
        the figure key in hex, for the cross-region memory (N4b). */
    static std::vector<PlayerEvent> generate (const BassRequest& request, const BandContext& context,
                                              juce::var* figuresOut = nullptr);

    /** R20 BA2 and BA3: the target-note plan the generator draws for this request and context.
        One entry per chord change for the cell styles, one per bar for the walking style.
        A two feel walking bar still draws its approach but plays no beat 4. */
    static std::vector<BassApproachPlan> planApproaches (const BassRequest& request, const BandContext& context);

    /** R20 BA4: how many curated cells a style carries in one complexity tier (0 to 2). */
    static int grooveCellCount (const juce::String& styleId, int tier);

    /** R20 BA9 pump CC11 envelope e(phi) = 1 - amount (1 - phi)^shape for the beat phase
        phi in [0, 1], clamped to [0, 1]. At phi 0 it is 1 - amount, at phi 1 it is 1. */
    static double pumpEnvelope (double phi, double amount, double shape) noexcept;

    /** Style ids in display order, with display names and one line descriptions. Hidden styles
        (W0-9) are left out unless includeHidden is set; they still generate when named. */
    static juce::StringArray styleIds (bool includeHidden = false);
    static juce::String styleDisplayName (const juce::String& styleId);
    static juce::String styleDescription (const juce::String& styleId);

    /** Recommended starting recipe for a style (what choosing the style in the UI loads). */
    static BassRequest defaultsForStyle (const juce::String& styleId);

    /** General MIDI program (0 based) that suits a style on a GM SoundFont:
        32 acoustic, 33 finger, 34 pick, 36 slap, 38 synth. */
    static int gmProgramForStyle (const juce::String& styleId);

    /** The slide path a request really plays. studioBass without a keyswitching patch falls
        back to pitchBend; everything else is the request's own slideMode. */
    static juce::String effectiveSlideMode (const BassRequest& request);

    /** Wheel range in semitones a pitchBend slide declares, 1 to 24. */
    static int slideRangeFor (const BassRequest& request);

    static juce::var requestToVar (const BassRequest& request);
    static BassRequest requestFromVar (const juce::var& value);

    /** Clamps every field into range and lowercases nothing (style ids are camelCase). */
    static BassRequest normalised (const BassRequest& request);
};

} // namespace kantus
