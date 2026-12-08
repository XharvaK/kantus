#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <vector>

namespace kantus {

/** The longest Session Player region, in bars (W0-5). The generators, the command schemas and
    the region timing all read this one cap, so a region is never silent after a shorter limit. */
inline constexpr int kMaxPlayerBars = 256;

/**
    The shared band brain for Session Players (Drummer, Bass, Keys).

    BandContext is a plain value: everything a player needs to know about the
    song around one region, already resolved from the Edit by
    BandContextBuilder on the message thread. Generators read it and never
    touch the Edit, so they stay pure, deterministic and testable without a
    session.

    All beats here are region relative: beat 0 is the region start. Absolute
    song position only enters through regionStartBar, which keys the shared
    pocket so two regions at the same song bar breathe the same way.
*/

//==============================================================================
/** Deterministic coordinate hashing shared by every player.

    Draws are keyed by musical coordinates (seed stream, bar, step, tag), never
    by how many events were generated before, so changing fills or ghosts in
    one bar never moves a note in another bar.
*/
namespace players {

std::uint32_t mix32 (std::uint32_t value) noexcept;
std::uint32_t hash (std::uint32_t seed, std::uint32_t a, std::uint32_t b = 0, std::uint32_t c = 0) noexcept;

/** Uniform in [0, 1). */
double unit (std::uint32_t seed, std::uint32_t a, std::uint32_t b = 0, std::uint32_t c = 0) noexcept;

/** Approximately standard normal (sum of four uniforms, scaled), clamped to +/-3. */
double normal (std::uint32_t seed, std::uint32_t a, std::uint32_t b = 0, std::uint32_t c = 0) noexcept;

/** The white and pink timing residuals of R20 S2, keyed by absolute sixteenth.

    white is a plain normal draw. pink sums one draw per octave over K = 6 octaves
    (floor(t16 / 2^k)), scaled by 1 / sqrt(K), so it keeps long memory: its lag one
    autocorrelation is about 5/6, while white is near 0. Same inputs give the same value.
*/
double white (std::uint32_t seed, std::uint32_t tagValue, std::int64_t t16) noexcept;
double pink (std::uint32_t seed, std::uint32_t tagValue, std::int64_t t16) noexcept;

/** Independent sub-seed for one facet of a player (pattern, pitch, timing...). */
std::uint32_t stream (std::uint32_t seed, std::uint32_t facet) noexcept;

/** Stable tag from a short text, for readable call sites: tag ("ghost"). */
std::uint32_t tag (const char* text) noexcept;

/** Index of a 16th step from a region beat, rounding to the nearest step. */
int stepIndex (double beat, int stepsPerBeat = 4) noexcept;

/** Milliseconds to beats at a tempo. */
inline double msToBeats (double ms, double bpm) noexcept { return ms * bpm / 60000.0; }

/** Beats to milliseconds at a tempo. */
inline double beatsToMs (double beats, double bpm) noexcept { return beats * 60000.0 / bpm; }

} // namespace players

//==============================================================================
/** Timing residual standard deviations in milliseconds (R20 S2), humanize is 0..1.
    The snare residual is clamped to [-4 ms, +10 ms] after scaling. */
double sigmaKickMs (double humanize) noexcept;
double sigmaSnareMs (double humanize) noexcept;
double sigmaHatMs (double humanize) noexcept;
double sigmaBassMs (double humanize) noexcept;
double sigmaKeysMs (double humanize) noexcept;

//==============================================================================
/** One output event from a melodic Session Player (Bass, Keys).

    Kinds:
    note        pitch, velocity, startBeats, lengthBeats.
    controller  controller number in pitch, value 0..127 in value, at startBeats.
    pitchBend   14 bit value 0..16383 in value (8192 is centre), at startBeats.
    keyswitch   a short note used only by articulation keyswitched instruments.

    articulation is a short readable tag ("root", "ghost", "slideIn",
    "approach", "fill", "push", "pedal") used by inspectRegion digests and tests.
*/
struct PlayerEvent
{
    /** note: pitch, startBeats, lengthBeats, velocity.
        controller: pitch is the controller number (64 sustain, 4 foot), value is 0..127.
        pitchBend: value is 0..16383 with 8192 at centre (bend range plus or minus 2 semitones).
        keyswitch: a short note that only selects an articulation on the instrument. */
    enum class Kind { note, controller, pitchBend, keyswitch };

    Kind kind = Kind::note;
    int pitch = 36;
    double startBeats = 0.0;
    double lengthBeats = 0.25;
    int velocity = 100;
    int value = 0;
    int channel = 1;
    juce::String articulation;

    bool isNote() const noexcept { return kind == Kind::note; }
    double endBeats() const noexcept { return startBeats + lengthBeats; }
};

/** Canonical text, one line per event, for hashing and traces:
    kind|pitch|startMicroBeats|lengthMicroBeats|velocity|value|channel|articulation */
juce::String playerEventsToCanonicalText (const std::vector<PlayerEvent>& events);

/** FNV-1a 64 bit over the canonical text, 16 lowercase hex characters. */
juce::String playerEventsHash (const std::vector<PlayerEvent>& events);

//==============================================================================
enum class SectionRole
{
    generic,
    intro,
    verse,
    preChorus,
    chorus,
    postChorus,
    bridge,
    solo,
    breakdown,
    outro
};

/** One chord over a span of the region. Pitch classes are 0..11, C is 0. */
struct ChordSpan
{
    double startBeat = 0.0;
    double endBeat = 4.0;
    juce::String symbol = "C";
    int rootPc = 0;
    int bassPc = -1;                       // slash bass (D/F# gives 6), -1 when none
    std::vector<int> intervals { 0, 4, 7 }; // semitones above the root, sorted, 0 first
    bool synthesized = false;              // tonic fallback, not from the Chord track
    bool noChord = false;                  // "N.C.": Bass and Keys rest, intervals is empty

    /** The note a bass player anchors on: the slash bass when present, else the root. */
    int anchorPc() const noexcept { return bassPc >= 0 ? bassPc : rootPc; }

    bool hasInterval (int semitones) const noexcept;

    /** 3 (minor) or 4 (major) when the chord has a third, else -1 (sus, power). */
    int third() const noexcept;

    /** 7 normally, 6 diminished, 8 augmented. */
    int fifth() const noexcept;

    /** 10, 11 or 9 (diminished seventh) when present, else -1. */
    int seventh() const noexcept;

    bool isMinor() const noexcept { return third() == 3; }
    double lengthBeats() const noexcept { return endBeat - startBeat; }

    /** Every chord tone as a pitch class, root first. */
    std::vector<int> pitchClasses() const;
};

/** One arrangement section from the marker track. */
struct SectionSpan
{
    juce::String name;
    SectionRole role = SectionRole::generic;
    double startBeat = 0.0;
    double endBeat = 16.0;
    double energy = 0.5;    // 0..1 baseline energy for the section

    // N3: the absolute bar the section starts on and its length in bars, both from the tempo map, so a
    // section of mixed meters counts bars and not beats. firstBar -1 and bars 0 when the context was not
    // built from an edit, and the phrase plan then counts beats.
    int firstBar = -1;
    int bars = 0;
};

/** K1: what the followed track plays, decided before its notes become kick and snare weights. */
enum class FollowRole
{
    none,     // nothing followed, or no notes in range
    drums,    // a drum part: pieces map one to one
    bass,     // a bass line: its rhythm drives the kick
    chords,   // a chord part: only chord changes on strong beats and anticipations
    melody,   // a single line above the bass: phrase starts and held pushes only
    audio     // an audio clip's transients
};

/** Plain words for a role, for the status line: "bass line", "chord changes", "melody". */
inline const char* followRoleName (FollowRole role) noexcept
{
    switch (role)
    {
        case FollowRole::drums:  return "drum part";
        case FollowRole::bass:   return "bass line";
        case FollowRole::chords: return "chord changes";
        case FollowRole::melody: return "melody";
        case FollowRole::audio:  return "audio hits";
        case FollowRole::none:   break;
    }
    return "nothing";
}

/** One hit of the followed track (usually the Drummer), as played. */
struct RhythmOnset
{
    double beat = 0.0;        // as played, region relative
    double gridBeat = 0.0;    // nearest straight 16th
    double offsetMs = 0.0;    // (beat - gridBeat) in milliseconds
    float kick = 0.0f;        // 0..1 piece weights; 0 means no kick (K1.5: a backbeat carries none)
    float snare = 0.0f;       // K1.5: the builder writes no followed snare, so it stays 0 for a followed track
    float hat = 0.0f;
    float cymbal = 0.0f;
    int velocity = 100;
};

/** Tempo, meter and the band's shared pocket. */
struct PocketFrame
{
    double bpm = 120.0;
    int beatsPerBar = 4;
    double beatUnit = 1.0;            // quarter notes per beat: 1 for x/4, 0.5 for x/8
    double swing = 0.0;               // 0..1, 1 is a full triplet feel
    bool swingSixteenths = false;     // swing the 16ths instead of the 8ths
    double feel = 0.0;                // -1 laid back .. +1 pushing
    double humanize = 0.5;            // 0..1, 0.5 is "as a good player plays"
    std::uint32_t bandSeed = 1;       // one seed for the whole band's pocket

    /** Odd meter grouping, one entry per bar of the region: bar relative group starts in
        quarter note beats, always starting at 0. Empty means the context has no grouping,
        which is the neutral 4/4 behaviour. Regular meters store their even grouping here
        too, but only an asymmetric meter takes the odd meter paths (BandContext::isOddMeter).
        Examples: 9/8 2+2+2+3 is { 0, 1, 2, 3 } and 3+2+2+2 is { 0, 1.5, 2.5, 3.5 };
        7/8 2+2+3 is { 0, 1, 2 }; 5/4 3+2 is { 0, 3 }. */
    std::vector<std::vector<double>> groupStarts;
};

//==============================================================================
/** The grouping vocabulary shared by the builder, the players and the tests.

    Group starts are quarter note beats relative to the bar, so the same values work for
    every player. The first variant of a signature is its default grouping (spec 45 Part C),
    which the builder stores for every bar. A second variant is the named alternate, kept for a
    later grouping override; no bar picks it by its position.
*/
namespace meters {

/** Number of named groupings for a signature: 2 for 5/8, 7/8, 9/8, 11/8, 5/4 and 7/4, 1 for 13/8 and the
    regular meters (4/4, 3/4, 6/8, 12/8), 0 for a signature with no model. */
int groupingVariantCount (int numerator, int denominator) noexcept;

/** The named groupings as bar relative group starts in quarter note beats. The first is the default. */
std::vector<std::vector<double>> groupingVariants (int numerator, int denominator);

/** True when the default grouping has groups of unequal length (5/8, 7/8, 9/8, 11/8, 13/8, 5/4, 7/4).
    The regular meters, whose groups are all equal, are false, and so is a signature with no model. */
bool isAsymmetric (int numerator, int denominator);

/** The canonical name, for example "2+2+2+3" or "3+2+2+2"; empty when there is no model. */
juce::String groupingName (int numerator, int denominator, int variant);

/** "9/8" style text, for reasons and receipts. */
juce::String signatureId (int numerator, int denominator);

} // namespace meters

/** Who may be busy in a bar, so the other players leave room (R20 I5). */
enum class FillOwner { none, drums, bass, keys };

/** One region where the followed drummer actually played a fill, in region beats. */
struct FillSpan
{
    double startBeat = 0.0;
    double endBeat = 0.0;
};

/** The role a bar plays in its phrase (spec 48 section 0.3). Anchor bars state the section's figure,
    varied bars change a step or two, and fills sit on smallFill and bigFill bars only. */
enum class PhraseRole { anchor, varied, smallFill, bigFill };

/** N7B: how the energy changes across a section end. Only a section end bar carries one. */
enum class TransitionDirection { hold, lift, drop, end };

/** N7B: how much fill a bar plays. A micro is a single snare or a kick, a phrase is a short fill, a transition
    is the fill into a new section, and none is the groove alone. */
enum class FillTier { none, micro, phrase, transition };

/** One bar of the phrase plan, shared by every player (N3). */
struct PhraseBar
{
    int barInSection = 0;            // 0-based, counted from the section's own first bar (may be negative mid section)
    int sectionIndex = 0;            // index into BandContext::sections, 0 with no markers, -1 for a bar no marker covers
    PhraseRole role = PhraseRole::anchor;
    std::uint32_t figureKey = 0;     // anchor bars of one section share two keys (by bar parity); other bars key by bar
    /** N4: the section's figure key for this bar's parity (the key its anchor bars share), 0 when no marker
        covers the bar. Varied and fill bars read it to find the figure they change or fill around. */
    std::uint32_t anchorKey = 0;

    /** N7B: the last bar of its section (the region's last bar too when the region ends at a section change). */
    bool isSectionEnd = false;
    /** N7B: the role of the section that covers the bar, generic when no marker covers it. */
    SectionRole sectionRole = SectionRole::generic;
    /** N7B: on a section end bar, the energy change into the next section: end at the song end, lift or drop by
        at least 0.15, else hold. Hold on every other bar. */
    TransitionDirection direction = TransitionDirection::hold;
};

/** Shared band decisions, filled once per band build (R20 S4).

    Every vector defaults to empty, which is the neutral case: no pushes, no owner, no
    fills, no bars laid out, no accents and no measured drum velocities. Players must
    behave as they did before when the struct is empty.
*/
struct BandDecisions
{
    /** Per section: the band anticipates it by an eighth. */
    std::vector<bool> pushIntoSection;
    /** Per bar: which player may be busy, so the others simplify. */
    std::vector<FillOwner> fillOwner;
    /** The followed drummer's fills. */
    std::vector<FillSpan> fillSpans;
    /** Per bar: the drums rest. Breakdown bars 1 and 2 always; intro bars 1 and 2 when a pop or
        ballad drummer is in the band (BandContext::bandDrumsRestIntro). The drum generators read it. */
    std::vector<bool> layOut;
    /** Per bar: the bass rests. Every breakdown bar when the band has keys or synth; intro bars 1
        and 2 when the drums rest them and the band has keys or synth. */
    std::vector<bool> layOutBass;
    /** Per bar: a breakdown bar from its third on, where the drums play a kick or rim heartbeat only. */
    std::vector<bool> drumHeartbeat;
    /** Per bar: a breakdown bar with no keys or synth in the band, where the bass holds the root. */
    std::vector<bool> bassHoldRoot;
    /** Per 16th: 0 none, 1 kick, 2 snare, 3 crash. */
    std::vector<int> accentMap;
    /** Per bar: mean velocity of the followed drum region. */
    std::vector<double> drumBarVelocity;

    bool isEmpty() const noexcept
    {
        return pushIntoSection.empty() && fillOwner.empty() && fillSpans.empty()
               && layOut.empty() && layOutBass.empty() && drumHeartbeat.empty() && bassHoldRoot.empty()
               && accentMap.empty() && drumBarVelocity.empty();
    }
};

//==============================================================================
struct BandContext
{
    double regionLengthBeats = 16.0;
    int regionStartBar = 0;           // absolute song bar of region beat 0

    int keyRootPc = 0;
    bool keyIsMinor = false;

    PocketFrame pocket;
    std::vector<ChordSpan> chords;     // sorted, gap free over [0, regionLengthBeats) after normalise()

    /** The chord heard right after the region ends, so fills, walks and pushes lead into it.
        The builder takes it from the Chord track; when nothing follows (no Chord track, region
        chords, a jam loop) normalise() assumes the region repeats and uses its first chord,
        marked synthesized. startBeat is regionLengthBeats. */
    ChordSpan nextChord;
    bool hasNextChord = false;

    std::vector<SectionSpan> sections; // sorted, may be empty
    std::vector<RhythmOnset> followRhythm; // sorted by beat, may be empty
    FollowRole followRole = FollowRole::none; // K1: what the followed track was read as

    bool hasFollowTrack = false;
    bool audioFollowUnavailable = false;   // following a track with no overlapping MIDI or audio clips
    bool chordsFromFollowTrack = false;    // harmony auto-detected from followed melodic MIDI track
    bool chordsDefaultProgression = false; // K1: no chords anywhere, so a style default plays
    juce::String chordsSource;             // K1: "Chord track", "region chords", a track name, or "default I-V-vi-IV"
    bool previousRegionEndedWithFill = false;
    bool regionEndsAtSectionChange = false;

    /** N7B1: energy of the section that starts within half a beat of the region end, and of the section that ends
        within half a beat of the region start. -1 when there is none. Read by the drum fill plan and the crash rule. */
    double nextSectionEnergy = -1.0;
    double previousSectionEnergy = -1.0;

    /** N2: the song ends where this region ends, so the region's last bar is the song's final bar. The
        song end is the end of the last marker when the edit has markers, else the end of the latest
        Session Player region. The ending rules (SongEnding) read it. */
    bool holdsSongEnd = false;

    /** N2: another clip on this region's track starts where the region ends. A region with no follower
        never starts a note in its last half beat, because nothing is there to lead into. */
    bool regionHasFollower = false;

    // Band membership, so players leave room for each other.
    bool bandHasBass = false;
    bool bandHasKeys = false;
    bool bandHasSynth = false;
    bool bandHasDrums = false;

    /** A pop or ballad drummer plays in the band (the player itself included), so the drums rest
        bars 1 and 2 of an intro. Every player reads the same flag, so they agree on the rests. */
    bool bandDrumsRestIntro = false;

    /** True when the band has a keys or a synth player: the bass then rests in a breakdown. */
    bool bandHasKeysOrSynth() const noexcept { return bandHasKeys || bandHasSynth; }

    /** Shared decisions, filled once per band build. Empty means neutral behaviour. */
    BandDecisions decisions;

    /** N4b cross-region figure memory: the figures the earlier regions of the same track stated, read from their
        clips (see PlayerController::carriedFiguresFor). An object with "bass" and "drums" members, each keyed by the
        figure key in hex. A region that starts inside a section reuses the stated figure of the same key and bar
        length instead of stating its own. Empty when no earlier region holds one. */
    juce::var carriedFigures;

    //==========================================================================
    // Meter helpers

    /** The bar length in quarter note beats: numerator * 4 / denominator, so a 6/8 bar is
        3 beats and a 12/8 bar is 6. Every player reads the same length. */
    double beatsPerBar() const noexcept
    {
        const double unit = pocket.beatUnit > 0.0 ? pocket.beatUnit : 1.0;
        return static_cast<double> (juce::jmax (1, pocket.beatsPerBar)) * unit;
    }
    int numBars() const noexcept;
    int barOf (double beat) const noexcept;
    double barStart (int bar) const noexcept { return bar * beatsPerBar(); }

    //==========================================================================
    // Meter grouping (R20 BA8 and K10)

    /** The signature denominator implied by beatUnit: 8 for an x/8 meter, else 4. */
    int meterDenominator() const noexcept
    {
        const double unit = pocket.beatUnit > 0.0 ? pocket.beatUnit : 1.0;
        return unit < 0.999 ? 8 : 4;
    }

    /** True for a meter whose default grouping is asymmetric (see meters::isAsymmetric): 5/8, 7/8,
        9/8, 11/8, 13/8, 5/4 and 7/4. Regular meters (4/4, 3/4, 6/8, 12/8) keep their existing player
        behaviour. */
    bool isOddMeter() const noexcept
    {
        return meters::isAsymmetric (pocket.beatsPerBar, meterDenominator());
    }

    /** The meter's own pulse in quarter note beats: the denominator unit. The last pulse
        before a group start is one pulse before it (BA2 approach placement). */
    double pulseBeats() const noexcept
    {
        return pocket.beatUnit > 0.0 ? pocket.beatUnit : 1.0;
    }

    bool hasGrouping() const noexcept { return ! pocket.groupStarts.empty(); }

    /** The stored group starts of one bar, bar relative. A context without a stored
        grouping answers from its odd meter's named variant (bar parity), so a hand built
        context behaves like a built one. Empty for a regular meter without grouping. */
    std::vector<double> groupStartsRelative (int bar) const;

    /** The group starts of one bar in region beats. Empty when the context has no grouping. */
    std::vector<double> groupStartsInBar (int bar) const;

    /** True when beat is a group start within tolerance. False without a grouping. */
    bool isGroupStart (double beat, double tolerance = 1.0e-6) const noexcept;

    /** The first group start at or after beat. Without a grouping the beat comes back
        unchanged, so a caller that always calls this keeps the neutral behaviour. */
    double nextGroupStartAtOrAfter (double beat, double tolerance = 1.0e-6) const noexcept;

    //==========================================================================
    // Harmony

    /** Sorts, clips to the region, fills gaps with the key tonic, merges nothing. */
    void normalise();

    /** Chord sounding at a region beat. Never fails: falls back to the key tonic. */
    const ChordSpan& chordAt (double beat) const noexcept;

    /** The first chord that starts after the chord sounding at beat, or nullptr. */
    const ChordSpan* chordAfter (double beat) const noexcept;

    /** The chord a note at beat should be heard against when it anticipates the
        next change: if a chord change falls inside (beat, beat + lookaheadBeats],
        the next chord, else the current one. */
    const ChordSpan& chordForAnticipation (double beat, double lookaheadBeats) const noexcept;

    /** Region beats where a new chord starts, excluding beat 0. */
    std::vector<double> chordChangeBeats() const;

    bool chordChangesAt (double beat, double toleranceBeats = 1.0e-3) const noexcept;

    /** Tonic triad of the key, used for empty Chord tracks. */
    ChordSpan tonicChord (double start, double end) const;

    /** W0-7: gives every no-chord span (N.C.) the chord tones of the nearest real chord before
        it, else after it, else the key tonic, so a generator's chord logic can run unchanged.
        The span keeps noChord set. Call on a copy, then dropRestNotes on the output. */
    void fillNoChordSpans();

    /** W0-7: the band rests in no-chord spans. Removes note events that start inside one and
        shortens notes that run into one from before. Controllers and bends are left alone. */
    void dropRestNotes (std::vector<PlayerEvent>& events) const;

    //==========================================================================
    // Arrangement

    const SectionSpan* sectionAt (double beat) const noexcept;

    /** N3: the phrase plan, one entry per region bar, built from the section markers (the whole region
        is one section when there are none). Roles follow spec 48 section 0.3: bars 1 and 2 of each
        4-bar unit anchor, bar 3 varies, bar 4 is a smallFill, bar 8 of an 8-bar period is a bigFill,
        and the last bar of a section is a bigFill when the section has 8 or more bars, else a smallFill.
        A section of 1 to 3 bars is anchors and a smallFill last bar. Odd meters use the same roles. */
    std::vector<PhraseBar> phrasePlan() const;

    static juce::String phraseRoleId (PhraseRole role);

    /** N3: a crash may sound in a bar only at a section's first bar, the bar after a bigFill, or the
        song's last bar. The plan is passed in so a caller that loops over bars builds it once. */
    bool crashAllowedInBar (const std::vector<PhraseBar>& plan, int bar) const noexcept;

    /** Section energy at a beat (0.5 without markers), lifted over the last bar
        before a section change so the band builds into it. */
    double energyAt (double beat) const noexcept;

    /** True for the last bar before a different section starts, inside the region
        or at its end when regionEndsAtSectionChange is set. */
    bool isTransitionBar (int bar) const noexcept;

    /** True when bar begins a new section (or is bar 0 after a fill upstream). */
    bool isSectionStartBar (int bar) const noexcept;

    static SectionRole roleForName (const juce::String& markerName) noexcept;

    /** True for the drummer styles that rest bars 1 and 2 of an intro: pop, turkish pop and ballad. */
    static bool drummerRestsIntro (const juce::String& style) noexcept;
    static double defaultEnergy (SectionRole role) noexcept;
    static juce::String roleId (SectionRole role);

    /** N6: energy at or above this is a chorus-level section: the drums open the hat, the bass plays more
        octaves and the keys lift the right hand. */
    static constexpr double chorusLevelEnergy = 0.80;

    /** N6: a section role's second and later occurrence in the song sits this much above its first. */
    static constexpr double repeatedRoleEnergyLift = 0.05;

    static bool isChorusLevel (double energy) noexcept { return energy >= chorusLevelEnergy; }

    /** N6: the mean velocity a section of this energy plays at, rising from 74 at 0.30 to 112 at 0.90. */
    static double levelForEnergy (double energy) noexcept;

    /** N6: the drummer's measured level of a bar (its kit hits), or 0 where the drums do not play it. */
    double drumLevelAt (int bar) const noexcept;

    /** N6: how far a bar's section energy lifts or drops a follower with no drum level: the energy level minus the
        level at energy 0.50, in velocity points. Added to each note, so the bar's own shape survives. */
    double energyVelocityOffset (int bar) const noexcept;

    //==========================================================================
    // Pocket and timing, shared so the whole band swings and breathes together

    /** Piecewise linear swing warp of a straight grid position. With 8th swing the
        first half of each beat stretches and the second half shrinks, so an off 8th
        moves by swing / 6 beats (a full triplet at swing 1) and 16ths move in
        proportion. Downbeats never move. */
    double swungBeat (double straightBeat) const noexcept;

    /** Shared correlated drift in milliseconds at a bar and beat: a first order
        autoregressive process (phi 0.54, the lag one correlation measured on
        human hi-hats) stepped on 16ths, seeded by bandSeed and the absolute bar,
        with RMS 2 + 6 * humanize ms. Same inputs always give the same value. */
    double sharedDriftMs (int bar, double beatInBar) const noexcept;

    /** Where the band's pocket sits at a beat, in milliseconds. With a followed
        drum track this is the drummer's own local timing (kernel weighted mean of
        nearby hit offsets, kicks and snares weighted most); without one it is
        sharedDriftMs. */
    double pocketOffsetMs (double beat) const noexcept;

    /** Systematic Feel offset in milliseconds: feel * min (12, 5 percent of a beat),
        negative feel is late (laid back), positive is early (pushing). */
    double feelOffsetMs() const noexcept;

    /** Final performed beat: swing, then pocket, feel and extra milliseconds. */
    double performedBeat (double straightBeat, double extraMs, bool usePocket = true) const noexcept;

    /** Coordinate keyed pink plus white timing residual in milliseconds for one piece
        ("kick", "snare", "hat", "bass" or "keys") at an absolute sixteenth. The weights are
        0.6 white and 0.8 pink (UNVERIFIED tuning, the Owner A/B decides); the snare residual
        is clamped to [-4 ms, +10 ms]. Nothing calls this yet, so the players are unchanged. */
    double residualMs (const juce::String& piece, std::int64_t t16) const noexcept;

    //==========================================================================
    // Follow track

    /** Followed onset nearest gridBeat within toleranceBeats, or nullptr. */
    const RhythmOnset* onsetNear (double gridBeat, double toleranceBeats = 0.07) const noexcept;

    /** Kick weight (0..1) at a straight grid beat, 0 without a follow track. */
    float kickAt (double gridBeat, double toleranceBeats = 0.07) const noexcept;
    float snareAt (double gridBeat, double toleranceBeats = 0.07) const noexcept;

    /** Every followed kick inside [startBeat, endBeat). */
    std::vector<RhythmOnset> kicksIn (double startBeat, double endBeat) const;

    /** Summary for state readback and receipts. */
    juce::var toVar() const;

    /** W0-4: every field the generators read, as text, so a region whose inputs did not change
        can be skipped by a tempo or marker edit. A section enters by its normalised name (trimmed,
        digits removed), the form the drum groove reads, so renaming Verse to Verse 2 keeps it. */
    juce::String inputsSignature() const;
};

} // namespace kantus
