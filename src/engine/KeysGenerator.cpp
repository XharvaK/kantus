#include "engine/KeysGenerator.h"

#include "engine/ExemplaLibrary.h"
#include "engine/ExemplaMelodicRenderer.h"
#include "engine/PlayerLfo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace kantus {

namespace {

//==============================================================================
// Style catalogue. Cells are 16 steps of 0.25 beats. Each tier has variant A
// and variant B (right hand and left hand strings), plus one turn cell.

struct KeysTierCells
{
    const char* rhA;
    const char* lhA;
    const char* rhB;
    const char* lhB;
};

struct KeysStyle
{
    const char* id;
    const char* name;
    const char* description;
    int gm;
    bool pedalDefault;
    int voices;
    int rightPosition;
    int leftPosition;
    double lengthScale;
    int offsetMs;
    KeysTierCells tiers[3];
    const char* turnRh;
    const char* turnLh;

    // C3-02 R20 K9: the optional PlayerLfo and the velocity and length targets it moves.
    bool lfo = false;
    const char* lfoShape = "sine";
    const char* lfoSync = "beats";
    int lfoDepth = 0;
    double lfoRate = 1.0;
    double lfoVelocity = 0.0;
    double lfoLength = 0.0;

    /** Optional hidden flag to omit legacy/internal styles from styleIds() unless includeHidden is set. */
    bool hidden = false;
};

const std::array<KeysStyle, 18>& styles()
{
    static const std::array<KeysStyle, 18> table {{
        { "blockChords", "Block Chords",
          "Full chords on the beat with a sustained bass, classic piano comping.",
          0, false, 3, 64, 45, 0.90, 2,
          { { "C---------------", "O---------------", "C-------C-------", "O-------O-------" },
            { "C-----C---C-C---", "O-------O-------", "C---C---C---C---", "O-------R-------" },
            { "C--C--C-.CC-.C-C", "O-----R-O-----R-", "C-.CC-.CC-.CC-.C", "O---R---O---R---" } },
          "C---C---C-C-C-C-", "O-------R---R---" },
        { "brokenChords", "Broken Chords",
          "Arpeggiated chord tones rolling across the bar over a root pedal.",
          0, true, 4, 64, 43, 1.00, 3,
          { { "1-2-3-4-3-2-3-4-", "R---------------", "1---3---4---3---", "O---------------" },
            { "1-2-3-4-1-2-3-4-", "R-------5-------", "1-3-2-4-1-3-2-4-", "O-------O-------" },
            { "1234321412343214", "R-------F-------", "12341234T4321234", "R---5---R---5---" } },
          "1234T4321234T432", "R-------5---8---" },
        { "balladPiano", "Ballad Piano",
          "Slow sustained voicings with a gentle arpeggio in the left hand.",
          0, true, 4, 67, 43, 1.00, 5,
          { { "C---------------", "O---------------", "C-------T-------", "O-------5-------" },
            { "C-----2-3-------", "R---5---8---5---", "C-------3-T-2---", "R-5-8---R-5-8---" },
            { "C---3-4-2-3-4-3-", "R-5-8-5-R-5-8-5-", "C-3-T-3-C-3-T-3-", "R-5-8-5-R-5-8-5-" } },
          "C---3-T-2-3-T-4-", "R-5-8-5-R-5-8---" },
        { "popStabs", "Pop Stabs",
          "Short staccato stabs on the offbeats, tight and percussive.",
          0, false, 3, 65, 45, 0.30, 0,
          { { "c-------c-------", "R---------------", "c-----c---------", "R-------R-------" },
            { "c-.c-.c-c-.c-.c-", "R-------R-------", "..c...c...c...c.", "R-------R-------" },
            { "c.c..c.cc.c..c.c", "R--R--R-R--R--R-", "c..c..c.c..c.cc.", "R-------R---R---" } },
          "c.c.c.c.c-c-c-c-", "R-------R---R---" },
        { "rhodesGroove", "Rhodes Groove",
          "Laid back electric piano with syncopated chords and a soft bass.",
          4, false, 4, 62, 45, 0.85, 10,
          { { "C---------------", "S---------------", "C-------C-------", "S-------S-------" },
            { "C-----C---.C----", "S-------S-------", "..C---C-..C---..", "S---------S-----" },
            { "C--C-.C-.C-.C-T-", "S-----S-----S---", ".C-.C-.CC-.C-.T-", "S-------S---S---" } },
          "C--C-.C-.C-.C-A-", "S-----S-----S---" },
        { "gospelSoul", "Gospel Soul",
          "Organ style chords with pushes and an active left hand.",
          16, true, 4, 65, 41, 0.80, 3,
          { { "C-------C-------", "O-------O-------", "C---------C-----", "O---------O-----" },
            { "C--C--C-C---C-C-", "O--O--O-O-------", "C-----C-C---C-A-", "O-----O-O-------" },
            { "C-CC-CC-C-CC-CA-", "O--O-O--O--O-O--", "C-.C-CC.C-.C-CA-", "O--O--O-O--O--O-" } },
          "C-CC-C-CA-C-C-A-", "O--O--O-O---O---" },
        { "jazzComp", "Jazz Comping",
          "Rootless shell voicings with swung, syncopated comping.",
          0, false, 4, 62, 45, 0.50, -2,
          { { "C-----C---------", "S---------------", "C-----------C---", "S-------S-------" },
            { "C-----C-----C---", "S-------S-------", "..C-....C-....C-", "S-------S-------" },
            { "C-.C..C-..C.C-..", "S-----S-----S---", "..C-.C..C-..C.C-", "S-------S---S---" } },
          "C-----C---C-C-A-", "S-------S---S---" },
        { "synthPad", "Synth Pad",
          "Slow pad chords that hold and tie common tones between changes.",
          89, false, 5, 64, 41, 1.00, 0,
          { { "C---------------", "R---------------", "C---------------", "O---------------" },
            { "C---------------", "O---------------", "C-------C-------", "O-------O-------" },
            { "C-------C-------", "O-------O-------", "C-----------C---", "O---------------" } },
          "C-------C---C---", "O-------O-------" },
        { "reggaeSkank", "Reggae Skank",
          "Off beat chord skanks with no left hand, light and bouncy.",
          0, false, 3, 67, 45, 0.35, 8,
          { { "....c.......c...", "................", "..c...c...c...c.", "................" },
            { "..c...c...c...c.", "................", "..c..cc...c..cc.", "................" },
            { "..cc..c...cc..c.", "................", "..c.c.c...c.c.c.", "................" } },
          "..c...c...c.c.c.", "................" },
        { "funkClav", "Funk Clav",
          "Tight clavinet riffs with muted chops and bright accents.",
          7, false, 3, 64, 45, 0.35, 0,
          { { "c...c.T.c...c.T.", "................", "c.c...T.c.c...T.", "................" },
            { "c.cTc.T.c.cTc.T.", "................", "cTc.c.TcTc.cc.T.", "................" },
            { "cTcTc.TcTc.cTcTc", "................", "c.TcTc.cTc.TcTc.", "................" } },
          "cTcTcTcTc.c.cTcT", "................" },
        { "latinMontuno", "Latin Montuno",
          "Montuno octaves and tops in a repeating two bar clave pattern.",
          0, false, 3, 67, 43, 0.55, -2,
          { { "O-.T-.O-.T-.O-..", "................", "O---T---O---T---", "................" },
            { "O.T.3.TO.3.T.3.T", "................", ".T.O.3.T.O.T.3.O", "................" },
            { "O.T3.TO.3.TO.3T.", "................", "OT.3T.O3.TO.3T.O", "................" } },
          "O.T.3.T.O.T.O.T.", "................" },
        // C3-02 and C3-03: the LFO depths, rates and the velocity and length targets of the
        // last six styles are UNVERIFIED starting points, not measured values.
        { "simplePad", "Simple Pad",
          "A plain sustained pad with a slow, calm filter movement.",
          89, true, 4, 64, 41, 1.00, 0,
          { { "C---------------", "R---------------", "C---------------", "O---------------" },
            { "C-------C-------", "O-------O-------", "C-------C-------", "O-------O-------" },
            { "C-------C-------", "O-------O-------", "C-------C-------", "O-------O-------" } },
          "C-------C-------", "O-------O-------",
          true, "sine", "region", 10, 1.0, 0.0, 0.0 },
        { "modulatedPad", "Modulated Pad",
          "A wide pad whose filter, velocity and note length breathe with the band.",
          89, true, 4, 64, 41, 1.00, 0,
          { { "C-------C-------", "R---------------", "C-------C-------", "O---------------" },
            { "C-----C---C-----", "O-----O---O-----", "C-----C---C-----", "O-----O---O-----" },
            { "C--C---C--C---C-", "O---O---O---O---", "C--C---C--C---C-", "O---O---O---O---" } },
          "C--C---C--C---C-", "O---O---O---O---",
          true, "sine", "beats", 45, 0.5, 18.0, 0.35 },
        { "rhythmicChords", "Rhythmic Chords",
          "Gated sixteenth note chord stabs with a moving filter.",
          4, false, 3, 64, 45, 0.50, 0,
          { { "cccccccccccccccc", "................", "cccccccccccccccc", "................" },
            { "cccccccccccccccc", "................", "cccccccccccccccc", "................" },
            { "cccccccccccccccc", "................", "cccccccccccccccc", "................" } },
          "cccccccccccccccc", "................",
          true, "triangle", "beats", 30, 1.0, 8.0, 0.5 },
        { "neoSoulExtended", "Neo Soul Extended",
          "Lush extended neo soul chords with a soft root and fifth left hand.",
          4, true, 4, 63, 43, 0.85, 8,
          { { "C-------C-------", "O-------O-------", "C-------C-------", "O-------O-------" },
            { "C-----C---C-C---", "O-----O---O-----", "C-----C---C-C---", "O-----O---O-----" },
            { "C--C--C-.C--C---", "O---S---O---S---", "C--C--C-.C--C---", "O---S---O---S---" } },
          "C--C--C-C---C-A-", "O---O---O---O---" },
        { "houseStabs", "House Stabs",
          "Short offbeat house stabs, tight and percussive.",
          16, false, 3, 64, 45, 0.30, 0,
          { { "..c...c...c...c.", "................", "..c...c...c...c.", "................" },
            { "..c..cc...c..cc.", "................", "..c..cc...c..cc.", "................" },
            { "..c.c.c...c.c.c.", "................", "..c.c.c...c.c.c.", "................" } },
          "..c...c...c.c.c.", "................" },
        { "balladArpeggios", "Ballad Arpeggios",
          "Rolling ballad arpeggios over a root pedal, with an optional stride left hand.",
          0, true, 4, 67, 43, 1.00, 5,
          { { "1-2-3-4-3-2-1-2-", "R---------------", "1-2-3-4-3-2-1-2-", "R---------------" },
            { "1-2-3-4-3-2-3-4-", "R-------5-------", "1-2-3-4-3-2-3-4-", "R-------5-------" },
            { "1234321234321234", "R---5---R---5---", "1234321234321234", "R---5---R---5---" } },
          "1234T4321234T432", "R-------5---8---" },
        { "turkishPop", "Turkish Pop",
          "Straight comping with a bright top voice and a pickup into the aksak group.",
          0, false, 3, 64, 45, 0.60, 2,
          { { "C-------C-------", "O---------------", "C-----C---C-----", "O---------------" },
            { "C---C---C---C---", "O---------------", "C-----C---C---C-", "O-------O-------" },
            { "C--C--C-.C--C-A-", "O---O---O---O---", "C--C---C-C--C---", "O---O---O---O---" } },
          "C---C---C-C-C-A-", "O-------O---O---",
          false, "sine", "beats", 0, 1.0, 0.0, 0.0, false }
    }};

    return table;
}

const KeysStyle& styleFor (const juce::String& styleId)
{
    for (const auto& s : styles())
        if (styleId == s.id)
            return s;

    return styles().front();
}

bool isKnownStyle (const juce::String& styleId)
{
    for (const auto& s : styles())
        if (styleId == s.id)
            return true;

    return false;
}

//==============================================================================
/** UNVERIFIED tuning for the Keyboard Player pedal timing of R20 K8.

    Every number below is a starting point, not a measured value. To tune, edit this
    one table and rerun the Keys tests; the comment on each row says what it does.

    - pedalLiftLeadMs: how long before the new harmony the pedal lifts.
    - pedalPressGapMs: the gap between the lift and the start of the press delay
      (the "10 ms" in "liftBeat + 10 ms + 60..100 ms").
    - pedalPressDelayMinMs and pedalPressDelayMaxMs: the press happens this long
      after the new harmony sounds, drawn per chord boundary. UNVERIFIED: tune by
      ear with a Ballad Piano take.
    - staccatoLengthScale: styles whose note length scale is at or under this value
      are staccato and never get a pedal.
*/
struct KeysTuning
{
    static constexpr double pedalLiftLeadMs = 10.0;
    static constexpr double pedalPressGapMs = 10.0;
    static constexpr double pedalPressDelayMinMs = 60.0;
    static constexpr double pedalPressDelayMaxMs = 100.0;
    static constexpr double staccatoLengthScale = 0.5;

    // C2-01 R20 K1: the Viterbi cost of the plan's cost line, in this order. UNVERIFIED: these
    // are the plan's weights, not measured; tune by ear with a Jazz Comp take and rerun the Keys tests.
    static constexpr double costVoiceMovement = 1.0;
    static constexpr double costTopMove = 2.0;
    static constexpr double costCentre = 0.5;
    static constexpr double costLowInterval = 8.0;
    static constexpr double costAvoid = 6.0;
    static constexpr double costSameShape = 1.5;
    static constexpr double costCommonTone = 1.0;
    static constexpr double costCentreBand = 3.0;   // semitones of free register drift before the centre pulls

    // C2-03 R20 K5: a top leap over four semitones costs extra, the top note held is worth a
    // little more in rhodes and pads, and a ballad top leans to the chord third.
    // UNVERIFIED: the three weights below are starting points; tune with Ballad Piano and Rhodes takes.
    static constexpr int topLeapFreeSemitones = 4;
    static constexpr double costTopLeapPerSemitone = 8.0;
    static constexpr double costBalladTopLeapPerSemitone = 50.0;   // UNVERIFIED: a ballad top stays stepwise
    static constexpr double costTopCommonTone = 2.0;
    static constexpr double costBalladThird = 1.5;

    // C2-04 R20 K7: the melody lead follows (vTop - vMean). The 0.5 coefficient is UNVERIFIED
    // (Goebl 2001 ties melody lead to velocity differences; the exact slope is not measured here).
    static constexpr double melodyLeadPerVelocity = 0.6;   // 2H-A08: 0.5 after the top bonus halved, UNVERIFIED
    static constexpr double melodyLeadMaxMs = 12.0;
    static constexpr double topVoiceVelocityBonus = 9.0;   // inside the plan's 6 to 12, UNVERIFIED

    // C2-07 R20 K6: comping with the drums. UNVERIFIED: tune with a Rhodes and a Funk Clav take.
    static constexpr float followOnsetWeight = 0.4f;        // kick or snare weight that counts as a hit
    static constexpr double followKickVelocity = 6.0;       // extra velocity on a kick in funk and stabs
};

//==============================================================================
// Small helpers

double clamp01 (double v) noexcept { return juce::jlimit (0.0, 1.0, v); }

double clampSigned (double v) noexcept { return juce::jlimit (-1.0, 1.0, v); }

int clampInt (int v, int lo, int hi) noexcept { return juce::jlimit (lo, hi, v); }

/** Pitch class 0..11 of any integer. */
int pcOf (int value) noexcept
{
    return ((value % 12) + 12) % 12;
}

/** The pitch of a pitch class closest to a target note. */
int nearestPitchOfClass (int pc, int target) noexcept
{
    int best = target;
    int bestDistance = 1000;

    for (int candidate = target - 12; candidate <= target + 12; ++candidate)
    {
        if (pcOf (candidate) != pc)
            continue;

        const int d = std::abs (candidate - target);

        if (d < bestDistance)
        {
            best = candidate;
            bestDistance = d;
        }
    }

    return best;
}

} // namespace

//==============================================================================
KeysRequest KeysGenerator::normalised (const KeysRequest& request)
{
    KeysRequest r = request;

    const bool validStyle = isKnownStyle (r.style) || ExemplaLibrary::shared().hasStyle ("Keys", r.style);
    r.style = validStyle ? r.style : juce::String ("blockChords");
    r.bars = clampInt (r.bars, 1, kMaxPlayerBars);
    r.complexity = clamp01 (r.complexity);
    r.intensity = clamp01 (r.intensity);
    r.dynamics = clamp01 (r.dynamics);
    r.fills = clamp01 (r.fills);
    r.fillComplexity = clamp01 (r.fillComplexity);
    r.extensions = clamp01 (r.extensions);
    r.humanize = clamp01 (r.humanize);
    r.strum = clampSigned (r.strum);
    r.feel = clampSigned (r.feel);

    if (r.rightVoices != 0)
        r.rightVoices = clampInt (r.rightVoices, 2, 5);

    r.leftPosition = clampInt (r.leftPosition, 36, 57);
    r.rightPosition = clampInt (r.rightPosition, 55, 79);
    r.sustainPedal = clampInt (r.sustainPedal, -1, 1);
    r.channel = clampInt (r.channel, 1, 16);

    static const std::array<const char*, 7> voicings { "auto", "root", "rootOctave", "rootFifth",
                                                       "shell", "steady8ths", "off" };
    bool knownVoicing = false;

    for (const char* v : voicings)
        if (r.leftVoicing == v)
            knownVoicing = true;

    if (! knownVoicing)
        r.leftVoicing = "auto";

    static const std::array<const char*, 6> leftStyles { "auto", "followRightHand", "sustainOnly",
                                                         "rootFifthOctave", "broken", "stride" };
    bool knownLeftStyle = false;

    for (const char* v : leftStyles)
        if (r.lhStyle == v)
            knownLeftStyle = true;

    if (! knownLeftStyle)
        r.lhStyle = "auto";

    if (r.rhMode != "commonTone" && r.rhMode != "fixedInversion")
        r.rhMode = "commonTone";

    // C3-02 R20 K9: the LFO overrides. -1 and 0 keep the style's own value.
    static const std::array<const char*, 6> lfoShapes { "auto", "sine", "triangle", "saw", "square",
                                                        "random" };
    bool knownShape = false;

    for (const char* s : lfoShapes)
        if (r.lfoShape == s)
            knownShape = true;

    if (! knownShape)
        r.lfoShape = "auto";

    static const std::array<const char*, 6> lfoSyncs { "auto", "region", "chord", "beats", "free",
                                                       "random" };
    bool knownSync = false;

    for (const char* s : lfoSyncs)
        if (r.lfoSync == s)
            knownSync = true;

    if (! knownSync)
        r.lfoSync = "auto";

    r.lfoRate = juce::jlimit (0.0, 16.0, r.lfoRate);
    r.lfoDepth = r.lfoDepth < 0 ? -1 : juce::jlimit (0, 127, r.lfoDepth);
    r.lfoController = juce::jlimit (0, 127, r.lfoController);
    r.lfoVelocity = r.lfoVelocity < 0.0 ? -1.0 : juce::jlimit (0.0, 63.0, r.lfoVelocity);
    r.lfoLength = r.lfoLength < 0.0 ? -1.0 : juce::jlimit (0.0, 1.0, r.lfoLength);

    return r;
}

KeysRequest KeysGenerator::defaultsForStyle (const juce::String& styleId)
{
    KeysRequest r;
    const bool valid = isKnownStyle (styleId) || ExemplaLibrary::shared().hasStyle ("Keys", styleId);
    const auto id = valid ? styleId : juce::String ("blockChords");
    const auto& s = styleFor (id);

    r.style = id;
    r.rightVoices = 0;
    r.sustainPedal = -1;
    r.rightPosition = s.rightPosition;
    r.leftPosition = s.leftPosition;

    if (id == "rhodesGroove") r.extensions = 0.8;
    if (id == "jazzComp")     r.extensions = 0.9;
    if (id == "gospelSoul")   r.extensions = 0.7;
    if (id == "synthPad")   { r.extensions = 0.6; r.complexity = 0.3; }
    if (id == "balladPiano")  r.complexity = 0.4;
    if (id == "simplePad")    r.complexity = 0.2;
    if (id == "modulatedPad") r.complexity = 0.25;
    if (id == "rhythmicChords") r.complexity = 0.7;
    if (id == "neoSoulExtended") r.extensions = 0.9;
    if (id == "balladArpeggios") r.complexity = 0.4;

    return normalised (r);
}

juce::StringArray KeysGenerator::styleIds (bool includeHidden)
{
    juce::StringArray ids;

    for (const auto& s : styles())
        if (includeHidden || ! s.hidden)
            ids.add (s.id);

    return ids;
}

juce::String KeysGenerator::styleDisplayName (const juce::String& styleId)
{
    if (! isKnownStyle (styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle ("Keys", styleId))
            return card->style;

    return styleFor (styleId).name;
}

juce::String KeysGenerator::styleDescription (const juce::String& styleId)
{
    if (! isKnownStyle (styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle ("Keys", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;

    return styleFor (styleId).description;
}

int KeysGenerator::gmProgramForStyle (const juce::String& styleId)
{
    return styleFor (styleId).gm;
}

//==============================================================================
namespace {

bool isNumberLike (const juce::var& value)
{
    return value.isDouble() || value.isInt() || value.isInt64() || value.isBool()
           || (value.isString() && value.toString().isNotEmpty()
               && value.toString().containsOnly ("0123456789.-+eE"));
}

double readDouble (const juce::var& object, const char* key, double fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());
    return isNumberLike (value) ? static_cast<double> (value) : fallback;
}

int readInt (const juce::var& object, const char* key, int fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (isNumberLike (value))
        return static_cast<int> (static_cast<juce::int64> (std::llround (static_cast<double> (value))));

    return fallback;
}

/** 2H-A08: a 64 bit read for the seed, so no precision is lost before the uint32 wrap. */
juce::int64 readInt64 (const juce::var& object, const char* key, juce::int64 fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isInt64())
        return static_cast<juce::int64> (value);

    if (isNumberLike (value))
        return static_cast<juce::int64> (std::llround (static_cast<double> (value)));

    return fallback;
}

bool readBool (const juce::var& object, const char* key, bool fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isBool())
        return static_cast<bool> (value);

    if (value.isDouble() || value.isInt() || value.isInt64())
        return static_cast<double> (value) != 0.0;

    if (value.isString()) {
        const auto text = value.toString().trim();
        if (text == "1" || text.equalsIgnoreCase ("true") || text.equalsIgnoreCase ("yes"))
            return true;
        if (text == "0" || text.equalsIgnoreCase ("false") || text.equalsIgnoreCase ("no"))
            return false;
    }

    return fallback;
}

juce::String readString (const juce::var& object, const char* key, const juce::String& fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isString())
        return value.toString();

    return fallback;
}

} // namespace

juce::var KeysGenerator::requestToVar (const KeysRequest& request)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("style", request.style);
    o->setProperty ("bars", request.bars);
    o->setProperty ("complexity", request.complexity);
    o->setProperty ("intensity", request.intensity);
    o->setProperty ("dynamics", request.dynamics);
    o->setProperty ("fills", request.fills);
    o->setProperty ("fillComplexity", request.fillComplexity);
    o->setProperty ("leftHand", request.leftHand);
    o->setProperty ("rightHand", request.rightHand);
    o->setProperty ("leftVoicing", request.leftVoicing);
    o->setProperty ("rightVoices", request.rightVoices);
    o->setProperty ("leftPosition", request.leftPosition);
    o->setProperty ("rightPosition", request.rightPosition);
    o->setProperty ("registerTop", request.registerTop);
    o->setProperty ("extensions", request.extensions);
    o->setProperty ("strum", request.strum);
    o->setProperty ("sustainPedal", request.sustainPedal);
    o->setProperty ("followChords", request.followChords);
    o->setProperty ("feel", request.feel);
    o->setProperty ("humanize", request.humanize);
    o->setProperty ("seed", static_cast<juce::int64> (request.seed));
    o->setProperty ("channel", request.channel);
    o->setProperty ("lhStyle", request.lhStyle);
    o->setProperty ("rhMode", request.rhMode);
    return juce::var (o);
}

KeysRequest KeysGenerator::requestFromVar (const juce::var& value)
{
    KeysRequest d;

    if (! value.isObject())
        return normalised (d);

    KeysRequest r;
    r.style = readString (value, "style", d.style);
    r.bars = readInt (value, "bars", d.bars);
    r.complexity = readDouble (value, "complexity", d.complexity);
    r.intensity = readDouble (value, "intensity", d.intensity);
    r.dynamics = readDouble (value, "dynamics", d.dynamics);
    r.fills = readDouble (value, "fills", d.fills);
    r.fillComplexity = readDouble (value, "fillComplexity", d.fillComplexity);
    r.leftHand = readBool (value, "leftHand", d.leftHand);
    r.rightHand = readBool (value, "rightHand", d.rightHand);
    r.leftVoicing = readString (value, "leftVoicing", d.leftVoicing);
    r.rightVoices = readInt (value, "rightVoices", d.rightVoices);
    r.leftPosition = readInt (value, "leftPosition", d.leftPosition);
    r.rightPosition = readInt (value, "rightPosition", d.rightPosition);
    r.registerTop = readInt (value, "registerTop", 0);
    r.extensions = readDouble (value, "extensions", d.extensions);
    r.strum = readDouble (value, "strum", d.strum);
    r.sustainPedal = readInt (value, "sustainPedal", d.sustainPedal);
    r.followChords = readBool (value, "followChords", d.followChords);
    r.feel = readDouble (value, "feel", d.feel);
    r.humanize = readDouble (value, "humanize", d.humanize);
    r.seed = static_cast<juce::uint32> (readInt64 (value, "seed", static_cast<juce::int64> (d.seed)));
    r.channel = readInt (value, "channel", d.channel);
    r.lhStyle = readString (value, "lhStyle", d.lhStyle);
    r.rhMode = readString (value, "rhMode", d.rhMode);

    // C3-02 / PL-H2: read both camelCase and dotted LFO keys from PlayerController recipes.
    r.synthLfo = readBool (value, "lfoEnabled", d.synthLfo);
    r.lfoShape = readString (value, "lfoShape", readString (value, "lfo.shape", d.lfoShape));
    r.lfoSync = readString (value, "lfoSync", readString (value, "lfo.sync", d.lfoSync));
    r.lfoRate = readDouble (value, "lfoRate", readDouble (value, "lfo.rate", d.lfoRate));
    r.lfoDepth = readInt (value, "lfoDepth", d.lfoDepth);
    if (r.lfoDepth <= 0) {
        const double dottedDepth = readDouble (value, "lfo.depth", 0.0);
        if (dottedDepth > 0.0) {
            r.lfoDepth = static_cast<int> (std::lround (juce::jlimit (0.0, 1.0, dottedDepth) * 63.0));
            if (! value.getDynamicObject()->hasProperty (juce::Identifier ("lfoEnabled")))
                r.synthLfo = true;
        }
    }
    r.lfoController = readInt (value, "lfoController", readInt (value, "lfo.cc", d.lfoController));
    r.lfoVelocity = readDouble (value, "lfoVelocity", d.lfoVelocity);
    r.lfoLength = readDouble (value, "lfoLength", d.lfoLength);
    if (const auto targets = readString (value, "lfo.targets", ""); targets.isNotEmpty()) {
        const bool wantVel = (targets == "all" || targets.contains ("velocity"));
        const bool wantLen = (targets == "all" || targets.contains ("length"));
        const double depthScale = r.lfoDepth > 0 ? juce::jlimit (0.0, 1.0, static_cast<double> (r.lfoDepth) / 63.0) : 0.5;
        if (wantVel && r.lfoVelocity <= 0.0)
            r.lfoVelocity = 24.0 * depthScale;
        if (wantLen && r.lfoLength <= 0.0)
            r.lfoLength = 0.25 * depthScale;
    }

    return normalised (r);
}

//==============================================================================
namespace {

struct Tone
{
    int interval;
    int priority;   // lower is chosen first: third 0, seventh 1, ninth 2, root 3, thirteenth 4, fifth 5
};

bool isJazzOrSoul (const juce::String& styleId)
{
    return styleId == "rhodesGroove" || styleId == "gospelSoul" || styleId == "jazzComp"
        || styleId == "neoSoulExtended";
}

/** N5: the pad styles keep every note inside their register (see foldIntoPadRegister). */
bool isPadStyle (const juce::String& styleId)
{
    return styleId == "synthPad" || styleId == "simplePad" || styleId == "modulatedPad";
}

/** N5: moves a pitch by octaves into [low, high]. The pitch class never changes. */
int foldPitchIntoRange (int pitch, int low, int high) noexcept
{
    while (pitch > high)
        pitch -= 12;

    while (pitch < low)
        pitch += 12;

    return pitch;
}

/** N5: folds every pitch of a pad voicing into the register, then sorts and drops repeats. */
void foldIntoPadRegister (std::vector<int>& notes, int low, int high)
{
    for (auto& note : notes)
        note = foldPitchIntoRange (note, low, high);

    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
}

//==============================================================================
/** UNVERIFIED low interval limits (R20 K2).

    The lowest MIDI note the lower voice of an adjacent pair may take for each simple
    interval, from 1 (minor 2nd) to 11 (major 7th). A unison and compound intervals
    (12 semitones and wider) are free. These values are arranging practice, not measured
    on the corpus: tune this one table and rerun the Keys tests.
*/
struct LowIntervalLimit
{
    int semitones;
    int lowestLowerNote;
};

constexpr std::array<LowIntervalLimit, 11> kLowIntervalLimits {{
    { 1, 52 },   // m2
    { 2, 51 },   // M2
    { 3, 48 },   // m3
    { 4, 46 },   // M3
    { 5, 46 },   // P4
    { 6, 47 },   // TT
    { 7, 34 },   // P5
    { 8, 43 },   // m6
    { 9, 41 },   // M6
    { 10, 41 },  // m7
    { 11, 41 }   // M7
}};

int lowestAllowedLowerNote (int semitones) noexcept
{
    if (semitones < 1 || semitones > 11)
        return 0;

    for (const auto& limit : kLowIntervalLimits)
        if (limit.semitones == semitones)
            return limit.lowestLowerNote;

    return 0;
}

//==============================================================================
/** UNVERIFIED avoid notes (R20 K3) for one chord.

    - a major chord without a sharp 11 mark avoids the natural 11;
    - a dominant without a sus mark avoids the natural 11;
    - a minor 7 chord avoids the flat 13 unless it is the tonic of an aeolian key;
    - any chord avoids a minor 9th between two voices, except the flat 9 over a dominant.

    The rules are the plan's, not measured. To tune, edit voicingPolicyFor and
    isForbiddenMinorNinth and rerun the Keys tests.
*/
struct VoicingPolicy
{
    int rootPc = 0;
    bool dominant = false;
    bool avoidNaturalEleven = false;
    bool avoidFlatThirteen = false;
};

VoicingPolicy voicingPolicyFor (const ChordSpan& chord, bool aeolianContext)
{
    VoicingPolicy policy;
    policy.rootPc = pcOf (chord.rootPc);
    const int third = chord.third();
    const int seventh = chord.seventh();

    if (third == 4 && seventh == 10)
    {
        policy.dominant = true;
        policy.avoidNaturalEleven = ! chord.hasInterval (5);
    }
    else if (third == 4)
    {
        policy.avoidNaturalEleven = ! chord.hasInterval (6);
    }
    else if (third == 3 && seventh == 10)
    {
        policy.avoidFlatThirteen = ! aeolianContext;
    }

    return policy;
}

bool isAvoidPitchClass (const VoicingPolicy& policy, int pc) noexcept
{
    if (policy.avoidNaturalEleven && pc == pcOf (policy.rootPc + 5))
        return true;

    if (policy.avoidFlatThirteen && pc == pcOf (policy.rootPc + 8))
        return true;

    return false;
}

/** True for a minor 9th between two voices that the chord does not allow. The flat 9
    over a dominant is allowed. */
bool isForbiddenMinorNinth (int lower, int upper, const VoicingPolicy& policy) noexcept
{
    if (upper - lower != 13)
        return false;

    if (policy.dominant && pcOf (lower) == policy.rootPc && pcOf (upper) == pcOf (policy.rootPc + 1))
        return false;

    return true;
}

bool hasLowIntervalViolation (const std::vector<int>& notes) noexcept
{
    for (std::size_t i = 1; i < notes.size(); ++i)
        if (notes[i - 1] < lowestAllowedLowerNote (notes[i] - notes[i - 1]))
            return true;

    return false;
}

bool hasForbiddenMinorNinth (const std::vector<int>& notes, const VoicingPolicy& policy) noexcept
{
    for (std::size_t i = 0; i < notes.size(); ++i)
        for (std::size_t j = i + 1; j < notes.size(); ++j)
            if (isForbiddenMinorNinth (notes[i], notes[j], policy))
                return true;

    return false;
}

/** Chord intervals to voice: priority choice, then octave doubling of the top tones. */
std::vector<int> chooseIntervals (const ChordSpan& chord, const VoicingPolicy& policy,
                                  const juce::String& styleId, double extensions, bool rootless, int voices)
{
    std::vector<Tone> tones;

    const int third = chord.third();
    const int seventh = chord.seventh();
    const int fifth = chord.fifth();

    if (third >= 0)
        tones.push_back ({ third, 0 });
    else if (chord.hasInterval (2))
        tones.push_back ({ 2, 0 });
    else if (chord.hasInterval (5))
        tones.push_back ({ 5, 0 });

    if (seventh >= 0)
        tones.push_back ({ seventh, 1 });

    if (extensions >= 0.35 && isJazzOrSoul (styleId) && seventh < 0)
    {
        if (third == 4 && fifth == 7)
            tones.push_back ({ 11, 1 });
        else if (third == 3 && fifth == 7)
            tones.push_back ({ 10, 1 });
    }

    if (extensions >= 0.7 && ! chord.hasInterval (1))
        tones.push_back ({ 2, 2 });

    if (extensions >= 0.7 && styleId == "jazzComp" && seventh == 10 && third == 4)
        tones.push_back ({ 9, 4 });

    tones.push_back ({ fifth, 5 });

    // Rootless: the root goes only when there are fewer other tones than voices.
    if (! rootless || static_cast<int> (tones.size()) < voices)
        tones.push_back ({ 0, 3 });

    // R20 K3: an avoid tone never enters a voicing, even when a chord marks it.
    tones.erase (std::remove_if (tones.begin(), tones.end(), [&] (const Tone& t)
                                 { return isAvoidPitchClass (policy, pcOf (chord.rootPc + t.interval)); }),
                 tones.end());

    if (tones.empty())
        tones.push_back ({ 0, 3 });

    std::stable_sort (tones.begin(), tones.end(),
                      [] (const Tone& a, const Tone& b) { return a.priority < b.priority; });

    std::vector<int> chosen;

    for (const auto& t : tones)
    {
        if (static_cast<int> (chosen.size()) >= voices)
            break;

        if (std::find (chosen.begin(), chosen.end(), t.interval) == chosen.end())
            chosen.push_back (t.interval);
    }

    if (chosen.empty())
        chosen.push_back (0);

    // A plain triad (no seventh, no extension tones) that needs four or more voices doubles the root an
    // octave up, then the fifth, then the third. Seventh chords and extensions keep the top tone rule.
    const bool plainTriad = third >= 0 && seventh < 0
                         && ! (extensions >= 0.35 && isJazzOrSoul (styleId))
                         && ! (extensions >= 0.7 && ! chord.hasInterval (1));

    std::vector<int> triadOrder;

    if (plainTriad && voices >= 4)
        for (int candidate : { 0, fifth, third })
            if (std::find (chosen.begin(), chosen.end(), candidate) != chosen.end())
                triadOrder.push_back (candidate);

    if (! triadOrder.empty())
    {
        std::size_t j = 0;

        while (static_cast<int> (chosen.size()) < voices)
        {
            chosen.push_back (triadOrder[j % triadOrder.size()] + 12);
            ++j;
        }
    }
    else
    {
        std::vector<int> descending = chosen;
        std::sort (descending.begin(), descending.end(), std::greater<int>());

        std::size_t k = 0;

        // Fewer tones than voices: add the top tone an octave up, then the next one down.
        while (static_cast<int> (chosen.size()) < voices)
        {
            chosen.push_back (descending[k % descending.size()] + 12);
            ++k;
        }
    }

    std::sort (chosen.begin(), chosen.end());
    return chosen;
}

/** Movement from one voicing to the next: sorted pairing when counts match, nearest voice otherwise. */
double voiceMove (const std::vector<int>& previous, const std::vector<int>& notes)
{
    double total = 0.0;

    if (previous.size() == notes.size())
    {
        for (std::size_t i = 0; i < notes.size(); ++i)
            total += std::abs (notes[i] - previous[i]);

        return total;
    }

    for (int x : notes)
    {
        int best = 1000;

        for (int y : previous)
            best = std::min (best, std::abs (x - y));

        total += best;
    }

    return total;
}

/** Best close, rotated or drop 2 voicing of the intervals, nearest the target centre and the previous voicing.
    A candidate that breaks a low interval limit or holds an avoid note is only used when no clean candidate
    exists; enforceVoicingRules then repairs it. */
std::vector<int> chooseVoicing (const std::vector<int>& intervals, int rootPc, int targetCentre,
                                const std::vector<int>& previous, bool centreOnly,
                                const VoicingPolicy& policy)
{
    const int n = static_cast<int> (intervals.size());
    std::vector<std::vector<int>> shapes;

    for (int r = 0; r < n; ++r)
    {
        std::vector<int> rel;

        for (int i = 0; i < n; ++i)
            rel.push_back (intervals[static_cast<std::size_t> ((i + r) % n)] + 12 * ((i + r) / n));

        shapes.push_back (rel);

        if (n == 4)
        {
            std::vector<int> drop { rel[2] - 12, rel[0], rel[1], rel[3] };
            std::sort (drop.begin(), drop.end());
            shapes.push_back (drop);
        }
    }

    std::vector<int> best;
    bool bestValid = false;
    double bestCost = 0.0;
    int bestSum = 0;

    for (const auto& rel : shapes)
    {
        double mean = 0.0;

        for (int v : rel)
            mean += v;

        mean /= static_cast<double> (rel.size());

        const int base = nearestPitchOfClass (rootPc, static_cast<int> (std::lround (targetCentre - mean)));

        std::vector<int> notes;

        for (int v : rel)
            notes.push_back (base + v);

        std::sort (notes.begin(), notes.end());

        // A pitch sounds once per chord: skip shapes that double a note (a rotation can repeat the doubled root).
        if (std::adjacent_find (notes.begin(), notes.end()) != notes.end())
            continue;

        const double centre = mean + base;
        const bool tooClose = static_cast<int> (notes.size()) >= 2 && notes[1] - notes[0] < 3 && notes[0] < 55;
        const bool outOfRange = notes.front() < 48 || notes.back() > 96;
        bool avoidTone = false;

        for (int v : notes)
            if (isAvoidPitchClass (policy, pcOf (v)))
                avoidTone = true;

        const bool valid = ! tooClose && ! outOfRange
                        && ! hasLowIntervalViolation (notes)
                        && ! hasForbiddenMinorNinth (notes, policy)
                        && ! avoidTone;

        double cost = 0.5 * std::abs (centre - targetCentre);

        if (! previous.empty() && ! centreOnly)
        {
            cost += voiceMove (previous, notes);
            cost += 2.0 * std::abs (notes.back() - previous.back());
        }

        int sum = 0;

        for (int v : notes)
            sum += v;

        bool better = best.empty();

        if (! better)
        {
            if (valid != bestValid)
                better = valid;
            else if (cost < bestCost - 1.0e-9)
                better = true;
            else if (std::abs (cost - bestCost) <= 1.0e-9 && sum < bestSum)
                better = true;
        }

        if (better)
        {
            best = notes;
            bestValid = valid;
            bestCost = cost;
            bestSum = sum;
        }
    }

    return best;
}

/** Moves one voice up an octave when it stays in range and does not double a pitch. */
bool raiseOctave (std::vector<int>& notes, std::size_t index)
{
    const int moved = notes[index] + 12;

    if (moved > 96)
        return false;

    for (std::size_t i = 0; i < notes.size(); ++i)
        if (i != index && notes[i] == moved)
            return false;

    notes[index] = moved;
    std::sort (notes.begin(), notes.end());
    return true;
}

/** Moves one voice down an octave when it stays in range and does not double a pitch. */
bool lowerOctave (std::vector<int>& notes, std::size_t index)
{
    const int moved = notes[index] - 12;

    if (moved < 48)
        return false;

    for (std::size_t i = 0; i < notes.size(); ++i)
        if (i != index && notes[i] == moved)
            return false;

    notes[index] = moved;
    std::sort (notes.begin(), notes.end());
    return true;
}

/** R20 K2 and R20 K3 after the greedy voicing: every adjacent pair obeys the low
    interval limit and no voice forms an avoid note. The top note stays where an inner
    voice can move instead; a pitch is dropped only when no octave move is in range. */
void enforceVoicingRules (std::vector<int>& notes, const VoicingPolicy& policy)
{
    if (notes.empty())
        return;

    for (int guard = 0; guard < 32; ++guard)
    {
        bool changed = false;

        for (std::size_t i = 0; i < notes.size() && notes.size() > 1; ++i)
            if (isAvoidPitchClass (policy, pcOf (notes[i])))
            {
                notes.erase (notes.begin() + static_cast<std::vector<int>::difference_type> (i));
                changed = true;
                break;
            }

        if (changed)
            continue;

        for (std::size_t i = 1; i < notes.size(); ++i)
        {
            if (notes[i - 1] >= lowestAllowedLowerNote (notes[i] - notes[i - 1]))
                continue;

            const bool topInvolved = i + 1 == notes.size();

            if (topInvolved ? lowerOctave (notes, i - 1) : raiseOctave (notes, i))
                changed = true;
            else if (! topInvolved && lowerOctave (notes, i - 1))
                changed = true;
            else if (topInvolved && raiseOctave (notes, i))
                changed = true;
            else
            {
                notes.erase (notes.begin() + static_cast<std::vector<int>::difference_type> (i - 1));
                changed = true;
            }

            break;
        }

        if (changed)
            continue;

        for (std::size_t i = 0; i < notes.size() && ! changed; ++i)
            for (std::size_t j = i + 1; j < notes.size() && ! changed; ++j)
            {
                if (! isForbiddenMinorNinth (notes[i], notes[j], policy))
                    continue;

                const bool topInvolved = j + 1 == notes.size();

                if (topInvolved ? lowerOctave (notes, i) : raiseOctave (notes, j))
                    changed = true;
                else if (! topInvolved && lowerOctave (notes, i))
                    changed = true;
                else if (topInvolved && raiseOctave (notes, j))
                    changed = true;
                else
                {
                    notes.erase (notes.begin() + static_cast<std::vector<int>::difference_type> (i));
                    changed = true;
                }
            }

        if (! changed)
            break;
    }
}

//==============================================================================
/** C2-01 R20 K1: one candidate voicing in the Viterbi lattice. */
struct VoicingCandidate
{
    std::vector<int> notes;      // sorted MIDI pitches
    int inversion = -1;          // rotation index, -1 for a family shape
    std::uint64_t shape = 0;     // intervals above the lowest note, for sameShapeRepeat
    int lil = 0;                 // low interval limit violations
    int avoid = 0;               // avoid note violations
    double centre = 0.0;         // mean pitch
    bool family = false;         // one of the style's named voicing families (C2-02)
};

struct ShapeSpec
{
    std::vector<int> rel;        // semitones above the chord root
    int inversion = -1;
    bool family = false;
};

int pitchClassDistance (int a, int b) noexcept
{
    const int d = std::abs (pcOf (a) - pcOf (b));
    return juce::jmin (d, 12 - d);
}

int countLowIntervalViolations (const std::vector<int>& notes) noexcept
{
    int count = 0;

    for (std::size_t i = 1; i < notes.size(); ++i)
        if (notes[i - 1] < lowestAllowedLowerNote (notes[i] - notes[i - 1]))
            ++count;

    return count;
}

int countAvoidNotes (const std::vector<int>& notes, const VoicingPolicy& policy) noexcept
{
    int count = 0;

    for (int note : notes)
        if (isAvoidPitchClass (policy, pcOf (note)))
            ++count;

    for (std::size_t i = 0; i < notes.size(); ++i)
        for (std::size_t j = i + 1; j < notes.size(); ++j)
            if (isForbiddenMinorNinth (notes[i], notes[j], policy))
                ++count;

    return count;
}

std::uint64_t shapeSignatureOf (const std::vector<int>& notes) noexcept
{
    std::uint64_t signature = 0;

    for (std::size_t i = 1; i < notes.size() && i < 15; ++i)
        signature = (signature << 4) | static_cast<std::uint64_t> (juce::jlimit (0, 15, notes[i] - notes[0]));

    return signature;
}

std::vector<ShapeSpec> closedRotations (const std::vector<int>& intervals)
{
    std::vector<ShapeSpec> shapes;
    const int n = static_cast<int> (intervals.size());

    for (int r = 0; r < n; ++r)
    {
        std::vector<int> rel;

        for (int i = 0; i < n; ++i)
            rel.push_back (intervals[static_cast<std::size_t> ((i + r) % n)] + 12 * ((i + r) / n));

        shapes.push_back ({ rel, r, false });
    }

    return shapes;
}

/** Places a shape so its centre lands nearest the target, then keeps it in the right hand range
    by whole octaves. */
std::vector<int> placeShape (const std::vector<int>& rel, int rootPc, int target)
{
    if (rel.empty())
        return {};

    double mean = 0.0;

    for (int value : rel)
        mean += value;

    mean /= static_cast<double> (rel.size());

    const int base = nearestPitchOfClass (rootPc, static_cast<int> (std::lround (target - mean)));
    std::vector<int> notes;

    for (int value : rel)
        notes.push_back (base + value);

    std::sort (notes.begin(), notes.end());

    for (int guard = 0; guard < 4 && notes.front() < 48; ++guard)
        for (auto& note : notes)
            note += 12;

    for (int guard = 0; guard < 4 && notes.back() > 96; ++guard)
        for (auto& note : notes)
            note -= 12;

    return notes;
}

/** Trims or doubles to the requested voice count, keeping the top and the bottom note. */
std::vector<int> fitVoices (std::vector<int> notes, int voices, const VoicingPolicy& policy)
{
    std::sort (notes.begin(), notes.end());

    while (static_cast<int> (notes.size()) > voices && notes.size() > 2)
    {
        int drop = -1;

        for (std::size_t i = 1; i + 1 < notes.size() && drop < 0; ++i)
            if (pcOf (notes[i]) == pcOf (policy.rootPc + 7))
                drop = static_cast<int> (i);

        for (std::size_t i = 1; i + 1 < notes.size() && drop < 0; ++i)
            if (pcOf (notes[i]) == pcOf (policy.rootPc + 9))
                drop = static_cast<int> (i);

        for (std::size_t i = 1; i + 1 < notes.size() && drop < 0; ++i)
            if (pcOf (notes[i]) == pcOf (policy.rootPc + 2) || pcOf (notes[i]) == pcOf (policy.rootPc + 5))
                drop = static_cast<int> (i);

        if (drop < 0)
            drop = static_cast<int> (notes.size() / 2);

        notes.erase (notes.begin() + drop);
    }

    while (static_cast<int> (notes.size()) < voices && notes.back() + 12 <= 96)
    {
        notes.push_back (notes.back() + 12);
        std::sort (notes.begin(), notes.end());
    }

    return notes;
}

bool isChordTonePc (const std::vector<int>& chordPcs, int pc) noexcept
{
    return std::find (chordPcs.begin(), chordPcs.end(), pc) != chordPcs.end();
}

/** C2-02 R20 K4: the voicing families of a style, as shapes above the chord root. Color tones
    (9, 11, 13) enter only when the chord carries them or the extensions knob asks for them, so a
    plain-triad request stays inside the chord. */
std::vector<ShapeSpec> familyShapesFor (const ChordSpan& chord, const VoicingPolicy& policy,
                                        const juce::String& styleId, bool bandHasBass, double extensions)
{
    std::vector<ShapeSpec> shapes;
    const int third = chord.third();
    const int fifth = chord.fifth();
    const int seventh = chord.seventh();
    const auto chordPcs = chord.pitchClasses();
    const int rootPc = chord.rootPc;
    const bool colorAllowed = extensions >= 0.7;

    auto pcAllowed = [&] (int rel)
    {
        const int pc = pcOf (rootPc + rel);

        if (isAvoidPitchClass (policy, pc))
            return false;

        if (isChordTonePc (chordPcs, pc))
            return true;

        if (! colorAllowed)
            return false;

        // 2H-A08: jazz comping colours a dominant with a #11 over the upper structure.
        if (styleId == "jazzComp" && pc == pcOf (rootPc + 6))
            return true;

        return pc == pcOf (rootPc + 2) || pc == pcOf (rootPc + 5) || pc == pcOf (rootPc + 9);
    };

    auto addShape = [&] (std::vector<int> rel, int inversion = 0)
    {
        bool allowed = true;

        for (int value : rel)
            allowed = allowed && pcAllowed (value);

        if (! allowed)
            return;

        if (bandHasBass && styleId != "gospelSoul")
            for (int value : rel)
                if (pcOf (rootPc + value) == pcOf (rootPc))
                    return;

        // Jazz comping keeps the third and the seventh on every voicing.
        if (styleId == "jazzComp")
        {
            auto hasPc = [&] (int pc)
            {
                for (int value : rel)
                    if (pcOf (rootPc + value) == pc)
                        return true;

                return false;
            };

            if (third >= 0 && ! hasPc (pcOf (rootPc + third)))
                return;

            if (seventh >= 0 && ! hasPc (pcOf (rootPc + seventh)))
                return;
        }

        shapes.push_back ({ rel, inversion, true });
    };

    if (styleId == "jazzComp" || styleId == "rhodesGroove")
    {
        if (third >= 0 && (seventh >= 0 || extensions >= 0.35))
        {
            const int seventhOffset = seventh >= 0 ? seventh : 10;
            addShape ({ third, fifth, seventhOffset, 14 });                    // rootless A: 3 5 7 9
            addShape ({ seventhOffset, 14, third + 12, fifth + 12 });          // rootless B: 7 9 3 5
        }
    }

    if (styleId == "jazzComp")
    {
        for (int start : { third, seventh })
            if (start >= 0)
                addShape ({ start, start + 5, start + 10, start + 15 });       // quartal

        if (third == 4 && seventh == 10 && colorAllowed)
        {
            addShape ({ 2, 6, 9, third, seventh });                           // upper structure on the 9th
            addShape ({ 2, 6, third, seventh });
        }
    }

    if (styleId == "gospelSoul" && third >= 0)
    {
        const int tones[3] = { 0, third, fifth };

        for (int rotation = 0; rotation < 3; ++rotation)
        {
            std::vector<int> rel;
            int last = 0;

            for (int i = 0; i < 3; ++i)
            {
                int offset = tones[(i + rotation) % 3];

                while (offset <= last)
                    offset += 12;

                rel.push_back (offset);
                last = offset;
            }

            rel.push_back (rel.front() + 12);                                  // triads with a doubled root top
            addShape (rel, rotation);
        }
    }

    if (styleId == "rhodesGroove" && third >= 0 && seventh >= 0)
    {
        addShape ({ 0, third, seventh, 14 });                                  // shell plus 9
        addShape ({ 0, third, seventh, 17 });                                  // shell plus 11
        addShape ({ third, seventh, 14, 17 });                                 // rootless shell plus 9 and 11
    }

    return shapes;
}

std::vector<VoicingCandidate> buildCandidates (const ChordSpan& chord, const VoicingPolicy& policy,
                                               const juce::String& styleId, double extensions,
                                               bool rootless, bool bandHasBass, int voices, int target,
                                               bool rightAddsRoot)
{
    struct PlacedShape
    {
        std::vector<int> notes;
        ShapeSpec spec;
    };

    const auto intervals = chooseIntervals (chord, policy, styleId, extensions, rootless, voices);
    auto shapes = closedRotations (intervals);
    const auto families = familyShapesFor (chord, policy, styleId, bandHasBass, extensions);
    shapes.insert (shapes.end(), families.begin(), families.end());

    // gospelSoul comps from its family only: right hand triads with a doubled top.
    const bool familyOnly = styleId == "gospelSoul" && ! families.empty();

    std::vector<PlacedShape> placed;

    for (const auto& shape : shapes)
    {
        if (familyOnly && ! shape.family)
            continue;

        auto notes = placeShape (shape.rel, chord.rootPc, target);

        // 2H-A08: two voice comping is a real setting, so a two note shape is a candidate.
        if (static_cast<int> (notes.size()) >= juce::jmin (3, juce::jmax (2, voices)))
            placed.push_back ({ notes, shape });
    }

    // C2-01 R20 K1 and 2H-A08: drop 2, drop 3, and drop 2 and 4 from the close rotations,
    // then re-centre each dropped shape into the right hand range before the range filter.
    auto recentre = [] (std::vector<int>& notes)
    {
        std::sort (notes.begin(), notes.end());

        for (int guard = 0; guard < 4 && ! notes.empty() && notes.front() < 48; ++guard)
            for (auto& note : notes)
                note += 12;

        for (int guard = 0; guard < 4 && ! notes.empty() && notes.back() > 96; ++guard)
            for (auto& note : notes)
                note -= 12;
    };

    const std::size_t placedCount = placed.size();

    if (! familyOnly)
        for (std::size_t p = 0; p < placedCount; ++p)
        {
            const auto base = placed[p];

            if (base.spec.family || base.notes.size() < 4)
                continue;

            for (int which : { 2, 3 })
            {
                auto dropped = base.notes;
                dropped[dropped.size() - static_cast<std::size_t> (which)] -= 12;
                recentre (dropped);
                placed.push_back ({ dropped, base.spec });
            }

            {
                auto dropped = base.notes;
                dropped[dropped.size() - 2] -= 12;
                dropped[dropped.size() - 4] -= 12;
                recentre (dropped);
                placed.push_back ({ dropped, base.spec });
            }
        }

    std::vector<VoicingCandidate> candidates;

    for (const auto& shape : placed)
    {
        auto notes = fitVoices (shape.notes, voices, policy);
        std::sort (notes.begin(), notes.end());

        if (notes.size() < 2 || notes.front() < 48 || notes.back() > 96)
            continue;

        if (std::adjacent_find (notes.begin(), notes.end()) != notes.end())
            continue;

        if (notes[1] - notes[0] < 3 && notes[0] < 55)
            continue;

        bool addedRoot = false;

        if (rightAddsRoot)
        {
            // C2-05 R20 K11: the root joins below the voicing, but never under the W1 right
            // hand floor of 48, so a muted left hand adds no left hand register note.
            const int root = nearestPitchOfClass (chord.rootPc, notes.front() - 12);

            if (root < 45)
                continue;

            notes.insert (notes.begin(), root);
            std::sort (notes.begin(), notes.end());
            addedRoot = true;
        }

        if (std::adjacent_find (notes.begin(), notes.end()) != notes.end())
            continue;

        if (addedRoot && (countLowIntervalViolations (notes) > 0 || countAvoidNotes (notes, policy) > 0))
            continue;

        bool duplicate = false;

        for (const auto& existing : candidates)
            duplicate = duplicate || existing.notes == notes;

        if (duplicate)
            continue;

        VoicingCandidate candidate;
        candidate.notes = notes;
        candidate.inversion = shape.spec.inversion;
        candidate.shape = shapeSignatureOf (notes);
        candidate.lil = countLowIntervalViolations (notes);
        candidate.avoid = countAvoidNotes (notes, policy);
        candidate.family = shape.spec.family;

        double sum = 0.0;

        for (int note : notes)
            sum += note;

        candidate.centre = sum / static_cast<double> (notes.size());
        candidates.push_back (candidate);
    }

    return candidates;
}

} // namespace

//==============================================================================
namespace {

struct Controls
{
    double energy;
    double cx;   // effective complexity
    double ix;   // effective intensity
};

const std::vector<int>& noVoicing()
{
    static const std::vector<int> none;
    return none;
}

/** One performance of a request over a context. Built once, then read by the bar loop. */
struct Engine
{
    KeysRequest request;
    BandContext context;
    const KeysStyle& style;
    double beatsPerBar;
    int stepsPerBar;
    double bpm;
    std::uint32_t velocitySeed;
    std::uint32_t timingSeed;
    std::uint32_t tierSeed;
    std::uint32_t fillSeed;
    std::uint32_t pedalSeed;
    int variantAPick;                            // 0 or 1: which stored pair plays as variant A
    int brokenLeftIndex = 0;                     // C2-07: the broken left hand alternates across bars
    std::vector<std::vector<int>> voicings;      // one per chord span, computed in chord order
    std::map<int, std::vector<double>> anticipations;  // chord index -> hits before its change voice it
    std::vector<PlayerEvent> events;

    // N5: the phrase plan (one entry per region bar) and the figure memory. The first anchor bar of each
    // figure key stores its comping cells, and later anchors of that figure replay them. A chord keeps the
    // voicing of its first anchor or varied bar in its section.
    struct FigureCells
    {
        std::string rh;
        std::string lh;
    };

    std::vector<PhraseBar> phrase;
    std::map<std::pair<int, int>, std::uint32_t> sectionFigures;             // (section, bar parity) -> anchor figure
    std::map<std::uint32_t, FigureCells> figureMemory;                       // figure key -> stored cells
    std::map<std::pair<int, juce::String>, std::vector<int>> sectionVoicings; // (section, chord) -> voicing

    Engine (const KeysRequest& r, const BandContext& c)
        : request (r),
          context (c),
          style (styleFor (r.style)),
          beatsPerBar (c.beatsPerBar()),
          stepsPerBar (juce::jmax (1, static_cast<int> (std::lround (c.beatsPerBar() * 4.0)))),
          bpm (juce::jmax (20.0, c.pocket.bpm)),
          velocitySeed (players::stream (r.seed, players::tag ("velocity"))),
          timingSeed (players::stream (r.seed, players::tag ("timing"))),
          tierSeed (players::stream (r.seed, players::tag ("tier"))),
          fillSeed (players::stream (r.seed, players::tag ("fill"))),
          pedalSeed (players::stream (r.seed, players::tag ("pedal"))),
          variantAPick (players::unit (players::stream (r.seed, players::tag ("pattern")), players::tag ("variantA")) < 0.5 ? 0 : 1)
    {
        phrase = context.phrasePlan();

        for (const auto& entry : phrase)
            if (entry.role == PhraseRole::anchor && entry.sectionIndex >= 0)
                sectionFigures.emplace (std::make_pair (entry.sectionIndex, ((entry.barInSection % 2) + 2) % 2),
                                        entry.figureKey);
    }

    /** N5: true when the chord sounding at a beat is a power chord ("5"), which voices its root and fifth only. */
    bool powerChordAt (double beat) const
    {
        if (context.chords.empty())
            return false;

        return context.chords[static_cast<std::size_t> (chordIndexAt (beat))].intervals == std::vector<int> { 0, 7 };
    }

    /** N5: the figure key a bar replays. Anchor bars use their own figure, varied bars the section's anchor
        figure of the same bar parity. Returns false for a bar with no section figure (fills and loose bars). */
    bool figureKeyFor (int bar, std::uint32_t& key) const
    {
        if (bar < 0 || static_cast<std::size_t> (bar) >= phrase.size())
            return false;

        const auto& entry = phrase[static_cast<std::size_t> (bar)];

        if (entry.sectionIndex < 0)
            return false;

        if (entry.role == PhraseRole::anchor)
        {
            key = entry.figureKey;
            return true;
        }

        if (entry.role == PhraseRole::varied)
        {
            const auto found = sectionFigures.find (std::make_pair (entry.sectionIndex, ((entry.barInSection % 2) + 2) % 2));

            if (found != sectionFigures.end())
            {
                key = found->second;
                return true;
            }
        }

        return false;
    }

    Controls controlsForBar (int bar) const
    {
        const double start = bar * beatsPerBar;
        const double energy = context.energyAt (start + 0.01);
        // N6c: energy moves the figure tier as far as the spec's sparse verse and driving chorus need.
        double cx = clamp01 (request.complexity + (energy - 0.5) * 0.9);
        const double ix = clamp01 (request.intensity + (energy - 0.5) * 0.5);
        const auto* section = context.sectionAt (start + 0.01);

        if (section != nullptr && section->role == SectionRole::breakdown)
            cx = std::min (cx, 0.2);

        return { energy, cx, ix };
    }

    int chordIndexAt (double beat) const
    {
        const auto& chords = context.chords;

        if (chords.empty() || beat < chords.front().startBeat)
            return 0;

        for (std::size_t i = 0; i < chords.size(); ++i)
            if (beat >= chords[i].startBeat - 1.0e-6 && beat < chords[i].endBeat - 1.0e-6)
                return static_cast<int> (i);

        return static_cast<int> (chords.size()) - 1;
    }

    /** Voicing for a chord index, clamped to the valid range. */
    const std::vector<int>& voicingAt (int index) const
    {
        if (voicings.empty())
            return noVoicing();

        const int last = static_cast<int> (voicings.size()) - 1;
        return voicings[static_cast<std::size_t> (juce::jlimit (0, last, index))];
    }

    /** Lowest right hand note sounding for a chord, or -1 when the right hand is off. */
    int lowestRightAt (int chordIndex) const
    {
        if (! request.rightHand || voicings.empty() || voicingAt (chordIndex).empty())
            return -1;

        return voicingAt (chordIndex).front();
    }

    /** Keeps a left hand note at least 3 semitones under the lowest right hand note. */
    static int placeLeft (int pitch, int lowestRight) noexcept
    {
        int p = pitch;

        if (lowestRight >= 0)
            while (p > lowestRight - 3 && p - 12 >= 24)
                p -= 12;

        return p;
    }

    static double metricAccent (int step) noexcept
    {
        if (step == 0)
            return 8.0;
        if (step == 8)
            return 3.0;
        if (step == 4 || step == 12)
            return 1.0;
        if (step % 4 == 2)
            return -3.0;
        if (step % 4 != 0)
            return -6.0;

        return 0.0;
    }

    int finishVelocity (double value, int step, std::uint32_t absBar, int voiceIndex) const
    {
        const double noise = std::round (players::normal (velocitySeed, absBar,
                                                          static_cast<std::uint32_t> (step * 8 + voiceIndex), 0u)
                                         * (2.0 + 4.0 * request.humanize));
        return juce::jlimit (1, 127, static_cast<int> (std::round (value + noise)));
    }

    int mapAccentForStep (std::uint32_t absBar, int step) const noexcept
    {
        const auto& map = context.decisions.accentMap;

        if (map.empty() || step < 0)
            return 0;

        const int bar = static_cast<int> (absBar) - context.regionStartBar;
        const int sixteenthsPerBar = juce::jmax (1, static_cast<int> (std::lround (context.beatsPerBar() * 4.0)));

        if (bar < 0 || step >= sixteenthsPerBar)
            return 0;

        const int idx = bar * sixteenthsPerBar + step;

        if (idx < 0 || static_cast<std::size_t> (idx) >= map.size())
            return 0;

        switch (map[static_cast<std::size_t> (idx)])
        {
            case 1: return 6;
            case 2: return 4;
            case 3: return 10;
            default: return 0;
        }
    }

    int rightVelocity (double ix, int step, std::uint32_t absBar, int adjust, int extra, int voiceIndex) const
    {
        const double base = 58.0 + 40.0 * ix + adjust + extra
                          + metricAccent (step) * (0.45 + 0.55 * request.dynamics)
                          + mapAccentForStep (absBar, step);
        return finishVelocity (base, step, absBar, voiceIndex);
    }

    int leftVelocity (double ix, int step, std::uint32_t absBar, int voiceIndex) const
    {
        const double base = 58.0 + 40.0 * ix - 6.0
                          + metricAccent (step) * (0.45 + 0.55 * request.dynamics)
                          + mapAccentForStep (absBar, step);
        return finishVelocity (base, step, absBar, voiceIndex);
    }

    struct CellPair
    {
        const char* rh;
        const char* lh;
    };

    struct Hit
    {
        int pitch;
        int voiceIndex;
        int adjust;
    };

    void computeVoicings();
    int voiceCount (double ix) const;
    int tierFor (double cx, int key) const;
    CellPair tierCell (int tier, bool slotA) const;
    void noteAnticipation (int chordIndex, double beat);
    void emitNotes (std::vector<Hit> hits, double beat, double length, const char* articulation, int step,
                    std::uint32_t absBar, double ix, int extraVel, bool left, bool tieSustain,
                    int voicedChordIndex = -1);
    void rightHit (char ch, double beat, double writtenLen, int step, std::uint32_t absBar, double ix, bool sectionBump);
    void leftHit (char ch, double beat, double writtenLen, int step, std::uint32_t absBar, double ix, bool rootlessShell);
    void fillRun (double bs, std::uint32_t absBar, double ix, int fillStartStep, int grid);
    void fillPushes (double bs, std::uint32_t absBar, double ix, int fillStartStep);
    void fillApproach (double bs, std::uint32_t absBar, double ix, int fillStartStep);
    void generateBar (int bar);
    void addPedal();

    // C3-02 R20 K9: the optional LFO and the velocity and length targets it moves.
    bool lfoActive() const;
    PlayerLfoSpec lfoSpec() const;
    double lfoVelocityTarget() const;
    double lfoLengthTarget() const;
    void applyLfoTargets (const std::vector<PlayerEvent>& controllerEvents);

    // C3-01 (R20 K6 part 2, I2..I5): the shared band decisions. Every reader is neutral when
    // the matching vector is empty, so the generator output is unchanged without a band brain.
    // N1: the keys never rest in an intro or a breakdown, so they no longer read the layout.
    bool barOwnedByAnotherPlayer (int bar) const;
    bool beatInFillSpan (double beat) const;
    bool barTouchesFillSpan (int bar) const;
    std::vector<double> landingBeatsInBar (int bar) const;
    void pushSectionChords (int bar, double ix, std::size_t firstEvent);
    void alignChordChangesToGroups (int bar, double ix);
    void emitLandingChords (int bar, double ix);
    void followDrumVelocity (int bar, std::size_t firstEvent);
    void simplifyToHalfBarAnchors (std::string& rhCell, std::string& lhCell) const;
};

} // namespace

//==============================================================================
namespace {

/** N6: a chorus-level bar lifts the right hand this many semitones (3 to 5 in the plan) and adds a voice. The
    pad fold ceiling lifts with it, so the top of the right hand stays inside the planned register. */
constexpr int kKeysChorusLift = 3;

int Engine::voiceCount (double ix) const
{
    int n = request.rightVoices != 0 ? request.rightVoices : style.voices;

    if (ix > 0.75)
        ++n;

    return juce::jlimit (2, 5, n);
}

void Engine::computeVoicings()
{
    voicings.clear();

    const std::size_t chordCount = context.chords.size();

    if (chordCount == 0)
        return;

    const bool fixedInversionMode = request.rhMode == "fixedInversion";
    const bool commonToneMode = ! fixedInversionMode;
    const bool keepTopCommon = request.style == "rhodesGroove" || request.style == "synthPad"
                            || request.style == "gospelSoul";
    int fixedInversion = -1;
    bool fixedInversionChosen = false;

    std::vector<std::vector<VoicingCandidate>> candidateTable (chordCount);
    std::vector<std::vector<double>> costTable (chordCount);
    std::vector<std::vector<int>> parentTable (chordCount);
    std::vector<VoicingPolicy> policies (chordCount);

    std::vector<VoicingCandidate> previousCandidates;
    std::vector<double> previousCosts;

    for (std::size_t i = 0; i < chordCount; ++i)
    {
        const auto& chord = context.chords[i];
        const int bar = context.barOf (chord.startBeat);
        const auto ctl = controlsForBar (bar);
        const bool rootless = request.style == "jazzComp"
                           || (request.style == "rhodesGroove" && context.bandHasBass);
        const bool aeolian = context.keyIsMinor && pcOf (chord.rootPc) == context.keyRootPc;
        const auto policy = voicingPolicyFor (chord, aeolian);
        const bool chorusBar = BandContext::isChorusLevel (ctl.energy);
        const int target = request.rightPosition + static_cast<int> (std::lround ((ctl.ix - 0.5) * 6.0))
                           + (chorusBar ? kKeysChorusLift : 0);
        const int voices = voiceCount (ctl.ix);
        const bool rightAddsRoot = request.rightHand && ! request.leftHand && ! context.bandHasBass;
        policies[i] = policy;

        auto candidates = buildCandidates (chord, policy, request.style, request.extensions, rootless,
                                           context.bandHasBass, voices, target, rightAddsRoot);

        // N5: a power chord ("5") voices its root and its fifth only, octaves allowed, never a third.
        if (chord.intervals == std::vector<int> { 0, 7 })
        {
            VoicingCandidate power;
            power.notes = placeShape ({ 0, 7 }, chord.rootPc, target);
            std::sort (power.notes.begin(), power.notes.end());
            power.shape = shapeSignatureOf (power.notes);
            power.lil = countLowIntervalViolations (power.notes);
            power.avoid = 0;

            double sum = 0.0;

            for (int note : power.notes)
                sum += note;

            power.centre = power.notes.empty() ? 0.0 : sum / static_cast<double> (power.notes.size());
            candidates = { power };
        }

        if (candidates.empty())
        {
            auto notes = chooseVoicing (chooseIntervals (chord, policy, request.style, request.extensions,
                                                          rootless, voices),
                                        chord.rootPc, target, voicings.empty() ? noVoicing() : voicings.back(),
                                        voicings.empty(), policy);
            enforceVoicingRules (notes, policy);

            VoicingCandidate fallback;
            fallback.notes = notes;
            fallback.shape = shapeSignatureOf (notes);
            fallback.lil = countLowIntervalViolations (notes);
            fallback.avoid = countAvoidNotes (notes, policy);

            double sum = 0.0;

            for (int note : notes)
                sum += note;

            fallback.centre = notes.empty() ? 0.0 : sum / static_cast<double> (notes.size());
            candidates.push_back (fallback);
        }

        if (fixedInversionMode && fixedInversionChosen && fixedInversion >= 0)
        {
            std::vector<VoicingCandidate> filtered;

            for (const auto& candidate : candidates)
                if (candidate.inversion == fixedInversion)
                    filtered.push_back (candidate);

            if (! filtered.empty())
                candidates = std::move (filtered);
        }

        // First chord of the region and first chord of each section start: a free reset.
        const bool newSection = context.isSectionStartBar (bar)
                             && (i == 0 || context.barOf (context.chords[i - 1].startBeat) != bar);
        const bool freeReset = i == 0 || newSection;

        std::vector<double> costs (candidates.size(), 1.0e18);
        std::vector<int> parents (candidates.size(), -1);

        for (std::size_t ci = 0; ci < candidates.size(); ++ci)
        {
            const auto& candidate = candidates[ci];

            if (candidate.notes.empty())
                continue;

            double base = KeysTuning::costCentre * juce::jmax (0.0, std::abs (candidate.centre - target)
                                                                     - KeysTuning::costCentreBand)
                        + KeysTuning::costLowInterval * candidate.lil
                        + KeysTuning::costAvoid * candidate.avoid;

            if (request.style == "balladPiano" && chord.third() >= 0 && ! candidate.notes.empty())
                base += KeysTuning::costBalladThird
                      * pitchClassDistance (candidate.notes.back(), pcOf (chord.rootPc + chord.third()));

            if (freeReset)
            {
                costs[ci] = base;
                continue;
            }

            for (std::size_t pi = 0; pi < previousCandidates.size(); ++pi)
            {
                const auto& before = previousCandidates[pi];

                if (before.notes.empty())
                    continue;

                const double topMove = std::abs (candidate.notes.back() - before.notes.back());
                const double topWeight = request.style == "balladPiano" ? 4.0 : KeysTuning::costTopMove;
                const double leapWeight = request.style == "balladPiano"
                                              ? KeysTuning::costBalladTopLeapPerSemitone
                                              : KeysTuning::costTopLeapPerSemitone;
                double cost = previousCosts[pi] + base
                            + KeysTuning::costVoiceMovement * voiceMove (before.notes, candidate.notes)
                            + topWeight * topMove
                            + KeysTuning::costSameShape * (before.shape == candidate.shape ? 1.0 : 0.0);

                if (topMove > static_cast<double> (KeysTuning::topLeapFreeSemitones))
                    cost += leapWeight * (topMove - static_cast<double> (KeysTuning::topLeapFreeSemitones));

                if (commonToneMode)
                {
                    int common = 0;

                    for (int a : before.notes)
                        for (int b : candidate.notes)
                            if (a == b)
                                ++common;

                    cost -= KeysTuning::costCommonTone * common;

                    if (keepTopCommon && before.notes.back() == candidate.notes.back())
                        cost -= KeysTuning::costTopCommonTone;
                }

                if (cost < costs[ci])
                {
                    costs[ci] = cost;
                    parents[ci] = static_cast<int> (pi);
                }
            }
        }

        if (fixedInversionMode && ! fixedInversionChosen && freeReset)
        {
            std::size_t best = 0;

            for (std::size_t ci = 1; ci < costs.size(); ++ci)
                if (costs[ci] < costs[best])
                    best = ci;

            fixedInversion = candidates[best].inversion;
            fixedInversionChosen = true;
        }

        candidateTable[i] = std::move (candidates);
        costTable[i] = std::move (costs);
        parentTable[i] = std::move (parents);
        previousCandidates = candidateTable[i];
        previousCosts = costTable[i];
    }

    // Viterbi backtrack from the best final state.
    std::size_t best = 0;

    for (std::size_t ci = 1; ci < costTable[chordCount - 1].size(); ++ci)
        if (costTable[chordCount - 1][ci] < costTable[chordCount - 1][best])
            best = ci;

    std::vector<std::vector<int>> chosen (chordCount);

    for (std::size_t i = chordCount; i-- > 0;)
    {
        if (best >= candidateTable[i].size())
            best = 0;

        chosen[i] = candidateTable[i][best].notes;

        if (i > 0)
        {
            const int parent = parentTable[i][best];

            if (parent >= 0)
            {
                best = static_cast<std::size_t> (parent);
            }
            else
            {
                best = 0;

                for (std::size_t ci = 1; ci < costTable[i - 1].size(); ++ci)
                    if (costTable[i - 1][ci] < costTable[i - 1][best])
                        best = ci;
            }
        }
    }

    voicings.reserve (chordCount);

    for (std::size_t i = 0; i < chordCount; ++i)
    {
        auto notes = chosen[i];
        enforceVoicingRules (notes, policies[i]);

        // N6: a non-pad chorus-level bar adds a voice, the top note doubled an octave up, when it fits under the
        // register top (the pack sets it; without one the ceiling is the top of the MIDI range). The lift itself
        // is in the voicing target. With a register top, a note above it drops an octave first.
        if (! isPadStyle (request.style)
            && BandContext::isChorusLevel (controlsForBar (context.barOf (context.chords[i].startBeat)).energy)
            && ! notes.empty())
        {
            bool changed = false;

            if (request.registerTop > 0)
                for (auto& pitch : notes)
                    while (pitch > request.registerTop && pitch - 12 >= 0)
                    {
                        pitch -= 12;
                        changed = true;
                    }

            const int top = *std::max_element (notes.begin(), notes.end());
            const int ceiling = request.registerTop > 0 ? request.registerTop : 127;

            if (top + 12 <= ceiling && notes.size() < 5)
            {
                notes.push_back (top + 12);
                changed = true;
            }

            if (changed)
                enforceVoicingRules (notes, policies[i]);
        }

        // N5: a pad voices inside its register, and the voicing rules run again on the folded notes. A pair the
        // register cannot fix (the upper note has no octave left in it) drops the upper note.
        if (isPadStyle (request.style))
        {
            foldIntoPadRegister (notes, request.leftPosition - 7, request.rightPosition + 7);
            enforceVoicingRules (notes, policies[i]);

            for (std::size_t k = 1; k < notes.size();)
            {
                if (notes[k - 1] < lowestAllowedLowerNote (notes[k] - notes[k - 1]))
                    notes.erase (notes.begin() + static_cast<std::ptrdiff_t> (k));
                else
                    ++k;
            }
        }

        // C2-05 R20 K11: a muted left hand with no bass keeps the root under the voicing even
        // after the repair pass.
        if (request.rightHand && ! request.leftHand && ! context.bandHasBass && ! notes.empty())
        {
            const int rootPc = pcOf (context.chords[i].anchorPc());

            if (pcOf (notes.front()) != rootPc)
            {
                int root = nearestPitchOfClass (rootPc, notes.front() - 12);

                // 2H-A08: a slash bass below the voicing may need its octave to stay above
                // the left hand floor (45), so the anchor is still heard.
                if (root < 45)
                    root += 12;

                if (root >= 45)
                {
                    auto withRoot = notes;
                    withRoot.insert (withRoot.begin(), root);
                    std::sort (withRoot.begin(), withRoot.end());

                    if (countLowIntervalViolations (withRoot) == 0
                        && countAvoidNotes (withRoot, policies[i]) == 0
                        && std::adjacent_find (withRoot.begin(), withRoot.end()) == withRoot.end())
                        notes = std::move (withRoot);
                }
            }
        }

        // N5: a chord in an anchor or varied bar keeps the voicing it had first in its section, so the same chord
        // comes back with the same notes. The first one stores its voicing.
        const int chordBar = context.barOf (context.chords[i].startBeat);

        if (chordBar >= 0 && static_cast<std::size_t> (chordBar) < phrase.size())
        {
            const auto& entry = phrase[static_cast<std::size_t> (chordBar)];

            if (entry.sectionIndex >= 0 && (entry.role == PhraseRole::anchor || entry.role == PhraseRole::varied))
            {
                const auto key = std::make_pair (entry.sectionIndex, context.chords[i].symbol);
                const auto stored = sectionVoicings.find (key);

                if (stored != sectionVoicings.end())
                    notes = stored->second;
                else
                    sectionVoicings[key] = notes;
            }
        }

        voicings.push_back (std::move (notes));
    }
}


int Engine::tierFor (double cx, int key) const
{
    const double u = players::unit (tierSeed, static_cast<std::uint32_t> (key));

    for (int k = 0; k < 2; ++k)
    {
        const double boundary = k == 0 ? 0.34 : 0.67;

        if (std::abs (cx - boundary) < 0.06)
        {
            const double p = clamp01 ((cx - (boundary - 0.06)) / 0.12);
            return u < p ? k + 1 : k;
        }
    }

    return cx < 0.34 ? 0 : (cx < 0.67 ? 1 : 2);
}

Engine::CellPair Engine::tierCell (int tier, bool slotA) const
{
    const auto& t = style.tiers[static_cast<std::size_t> (tier)];
    const bool firstPair = slotA == (variantAPick == 0);
    return firstPair ? CellPair { t.rhA, t.lhA } : CellPair { t.rhB, t.lhB };
}

/** Records a hit that already voices a chord before its change (a push, an approach or a
    fill push), at the beat it really sounds, so the pedal can lift before it (R20 K8). */
void Engine::noteAnticipation (int chordIndex, double beat)
{
    if (chordIndex >= 0 && beat >= 0.0)
        anticipations[chordIndex].push_back (beat);
}

void Engine::emitNotes (std::vector<Hit> hits, double beat, double length, const char* articulation, int step,
                        std::uint32_t absBar, double ix, int extraVel, bool left, bool tieSustain,
                        int voicedChordIndex)
{
    // N5: a pad's right hand keeps inside its register. The voicing already does, so a shifted hit that
    // leaves the register (the octave below, or an approach shifted up) is dropped rather than folded, since a
    // folded note would land next to a voice it does not belong with.
    if (! left && isPadStyle (request.style))
    {
        hits.erase (std::remove_if (hits.begin(), hits.end(), [this] (const Hit& h)
        {
            return h.pitch < request.leftPosition - 7 || h.pitch > request.rightPosition + 7;
        }), hits.end());

        if (hits.empty())
            return;
    }

    // N5: a power chord bar sounds its own root and fifth, whichever cell, push or approach made the hit.
    if (powerChordAt (beat))
    {
        const auto& chord = context.chords[static_cast<std::size_t> (chordIndexAt (beat))];
        const int rootPc = pcOf (chord.rootPc);
        const int fifthPc = pcOf (chord.rootPc + 7);
        hits.erase (std::remove_if (hits.begin(), hits.end(), [rootPc, fifthPc] (const Hit& h)
        {
            const int pc = pcOf (h.pitch);
            return pc != rootPc && pc != fifthPc;
        }), hits.end());

        if (hits.empty())
            return;
    }

    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.pitch < b.pitch; });

    const int n = static_cast<int> (hits.size());
    const double humanize = request.humanize;
    const double regionLen = context.regionLengthBeats;
    double clusterOnset = -1.0;

    // C2-04 R20 K7: velocities first, so the melody lead can follow the top voice's lead over
    // the chord mean. The top voice also speaks louder by the plan's 6 to 12.
    std::vector<int> velocities (static_cast<std::size_t> (n), 0);

    for (int i = 0; i < n; ++i)
    {
        const auto& hit = hits[static_cast<std::size_t> (i)];
        const int topBonus = ! left && n >= 2 && i == n - 1
                                 ? static_cast<int> (std::lround (KeysTuning::topVoiceVelocityBonus))
                                 : 0;
        velocities[static_cast<std::size_t> (i)] = left
            ? leftVelocity (ix, step, absBar, hit.voiceIndex)
            : rightVelocity (ix, step, absBar, hit.adjust + topBonus, extraVel, hit.voiceIndex);
    }

    double melodyLeadMs = 0.0;

    if (! left && n >= 2)
    {
        // 2H-A12: the lead follows the top voice's lead over the inner voices, the same gap
        // the top voice check measures, so the top bonus and the lead stay in one band.
        double mean = 0.0;

        for (int i = 0; i + 1 < n; ++i)
            mean += static_cast<double> (velocities[static_cast<std::size_t> (i)]);

        mean /= static_cast<double> (n - 1);
        melodyLeadMs = juce::jlimit (0.0, KeysTuning::melodyLeadMaxMs,
                                     KeysTuning::melodyLeadPerVelocity
                                         * (static_cast<double> (velocities.back()) - mean));
    }

    for (int i = 0; i < n; ++i)
    {
        const auto hit = hits[static_cast<std::size_t> (i)];
        double strumMs = 0.0;
        double leadMs = 0.0;

        if (left)
        {
            leadMs = 2.0;
        }
        else
        {
            if (request.strum != 0.0 && n >= 2)
            {
                if (request.strum > 0.0)
                    strumMs = i * request.strum * 30.0 / (n - 1);
                else
                    strumMs = (n - 1 - i) * (-request.strum) * 30.0 / (n - 1);
            }

            if (n >= 2 && i == n - 1)
                leadMs = -melodyLeadMs;
        }

        const double residual = players::normal (timingSeed, absBar,
                                                 static_cast<std::uint32_t> (step * 8 + hit.voiceIndex), 0u)
                              * (1.0 + 3.0 * humanize);
        const double extraMs = style.offsetMs + strumMs + leadMs + residual;
        const double outBeat = context.performedBeat (beat, extraMs);

        if (outBeat >= regionLen - 1.0e-9)
            continue;

        if (tieSustain)
        {
            bool tied = false;

            for (auto k = events.size(); k-- > 0;)
            {
                auto& prev = events[k];

                if (prev.isNote() && prev.pitch == hit.pitch && prev.articulation == "chord"
                    && prev.endBeats() >= beat - 0.02)
                {
                    const double maxNewEnd = juce::jmax (outBeat, regionLen);
                    const double newEnd = juce::jmin (maxNewEnd, outBeat + juce::jmax (length, players::msToBeats (30.0, bpm)));
                    prev.lengthBeats = juce::jmax (prev.endBeats(), newEnd) - prev.startBeats;
                    tied = true;
                    break;
                }
            }

            if (tied)
                continue;
        }

        if (clusterOnset < 0.0 || outBeat < clusterOnset)
            clusterOnset = outBeat;

        const int velocity = velocities[static_cast<std::size_t> (i)];

        PlayerEvent event;
        event.kind = PlayerEvent::Kind::note;
        event.pitch = juce::jlimit (0, 127, hit.pitch);
        event.startBeats = outBeat;
        event.lengthBeats = juce::jmin (juce::jmax (length, players::msToBeats (30.0, bpm)), regionLen - outBeat);
        event.velocity = velocity;
        event.value = 0;
        event.channel = request.channel;
        event.articulation = articulation;
        events.push_back (event);
    }

    if (voicedChordIndex >= 0 && clusterOnset >= 0.0)
        noteAnticipation (voicedChordIndex, clusterOnset);
}

void Engine::rightHit (char ch, double beat, double writtenLen, int step, std::uint32_t absBar, double ix,
                       bool sectionBump)
{
    const int idx = chordIndexAt (beat);
    const int last = static_cast<int> (context.chords.size()) - 1;
    const int nextIdx = idx < last ? idx + 1 : -1;
    const double nextChange = nextIdx >= 0 ? context.chords[static_cast<std::size_t> (nextIdx)].startBeat : 1.0e9;
    const double toChange = nextChange - beat;
    const bool changeSoon = toChange > 1.0e-6 && toChange <= 0.5 + 1.0e-6;

    const bool stab = ch == 'c';
    const bool digit = ch >= '1' && ch <= '5';
    const bool pushable = ch == 'C' || stab || digit || ch == 'T' || ch == 'O';
    const double writtenEnd = beat + (stab ? writtenLen : writtenLen * style.lengthScale);
    // N5: a power chord sounds only its own root and fifth, so it neither pushes nor approaches the next chord.
    const bool powerNow = context.chords[static_cast<std::size_t> (idx)].intervals == std::vector<int> { 0, 7 };
    const bool pushed = pushable && changeSoon && writtenEnd > nextChange + 1.0e-6 && ! powerNow;
    const bool approach = ch == 'A' && changeSoon && ! powerNow;

    const auto& source = (pushed || approach) ? voicingAt (nextIdx) : voicingAt (idx);
    const int n = static_cast<int> (source.size());

    if (n == 0)
        return;

    std::vector<Hit> hits;
    const char* articulation = "chord";

    if (digit)
    {
        const int vi = juce::jmin (ch - '0', n) - 1;
        hits.push_back ({ source[static_cast<std::size_t> (vi)], vi, vi == n - 1 ? 0 : (vi == 0 ? -1 : -3) });
        articulation = "voice";
    }
    else if (ch == 'T')
    {
        hits.push_back ({ source.back(), n - 1, 0 });
        articulation = "voice";
    }
    else if (ch == 'O')
    {
        hits.push_back ({ source.back(), n - 1, 0 });
        hits.push_back ({ source.back() - 12, n, -3 });
        articulation = "voice";
    }
    else
    {
        const int shift = approach ? 1 : 0;

        for (int i = 0; i < n; ++i)
            hits.push_back ({ source[static_cast<std::size_t> (i)] + shift, i,
                              i == n - 1 ? 0 : (i == 0 ? -1 : -3) });

        articulation = stab ? "stab" : (approach ? "approach" : "chord");
    }

    if (pushed)
        articulation = "push";

    const double length = stab ? juce::jmin (writtenLen, 0.6 * 0.25) : writtenLen * style.lengthScale;
    const bool followKick = (request.style == "funkClav" || request.style == "popStabs")
                         && context.kickAt (beat) > KeysTuning::followOnsetWeight;
    const int extraVel = (stab ? 4 : 0) + (sectionBump ? 8 : 0)
                       + (followKick ? static_cast<int> (std::lround (KeysTuning::followKickVelocity)) : 0);
    const bool tieSustain = request.style == "synthPad" && ch == 'C';
    const int voicedChordIndex = (pushed || approach) && nextIdx != idx ? nextIdx : idx;

    emitNotes (hits, beat, length, articulation, step, absBar, ix, extraVel, false, tieSustain, voicedChordIndex);
}

} // namespace

//==============================================================================
namespace {

int nextScaleAbove (int p, int rootPc, const std::array<int, 7>& scale)
{
    for (int q = p + 1; q < p + 13; ++q)
        if (std::find (scale.begin(), scale.end(), pcOf (q - rootPc)) != scale.end())
            return q;

    return p + 1;
}

bool isRightHitChar (char c) noexcept
{
    return c == 'C' || c == 'c' || c == 'A' || c == 'T' || c == 'O' || (c >= '1' && c <= '5');
}

bool isLeftHitChar (char c) noexcept
{
    return c == 'R' || c == 'O' || c == 'F' || c == 'S' || c == '5' || c == '8' || c == 'V';
}

std::string mapLeftCell (const std::string& cell, char to)
{
    std::string out = cell;

    for (auto& c : out)
        if (isLeftHitChar (c))
            c = to;

    return out;
}

bool isCellHitChar (char c) noexcept
{
    return c != '-' && c != '.';
}

/** C2-06 R20 K10: a cell for this bar's own length. 4/4 keeps the stored 16 steps, 3/4 keeps
    the first 12, and a longer bar stretches every hit group over the bar, so a 4/4 cell never
    wraps at step 16. */
std::string fitCellToBar (const char* cell, int stepsPerBar)
{
    const std::string source (cell != nullptr ? cell : "");
    const int steps = juce::jmax (1, stepsPerBar);
    std::string out (static_cast<std::size_t> (steps), '.');

    if (source.empty())
        return out;

    if (steps == 16)
        return source;

    // 2H-A03: a 5/4 bar keeps the 4/4 cell as written and pads one extra beat with the
    // downbeat cell, so the anchors stay on beats instead of stretching onto 5, 10 and 15.
    if (steps == 20)
    {
        for (int s = 0; s < 16 && s < static_cast<int> (source.size()); ++s)
            out[static_cast<std::size_t> (s)] = source[static_cast<std::size_t> (s)];

        out[16] = source.front();
        return out;
    }

    if (steps < 16)
    {
        for (int s = 0; s < steps && s < static_cast<int> (source.size()); ++s)
            out[static_cast<std::size_t> (s)] = source[static_cast<std::size_t> (s)];

        return out;
    }

    for (std::size_t i = 0; i < source.size();)
    {
        if (! isCellHitChar (source[i]))
        {
            ++i;
            continue;
        }

        std::size_t j = i;

        while (j + 1 < source.size() && source[j + 1] == '-')
            ++j;

        const int start = static_cast<int> ((static_cast<double> (i) * steps) / 16.0 + 0.5);
        const int length = juce::jmax (1, static_cast<int> ((static_cast<double> (j - i + 1) * steps) / 16.0 + 0.5));

        if (start >= 0 && start < steps)
        {
            out[static_cast<std::size_t> (start)] = source[i];

            for (int k = 1; k < length && start + k < steps; ++k)
                if (out[static_cast<std::size_t> (start + k)] == '.')
                    out[static_cast<std::size_t> (start + k)] = '-';
        }

        i = j + 1;
    }

    return out;
}

/** C2-07 R20 K6: comping listens to the drums. Rhodes moves a hit off the snare backbeat to
    the and before or after it; funk and stabs add a hit on the kick. */
void applyFollowWeights (std::string& cell, const BandContext& context, double barStartBeat,
                         const juce::String& styleId)
{
    if (cell.empty() || context.followRhythm.empty())
        return;

    const int steps = static_cast<int> (cell.size());
    const bool avoidSnares = styleId == "rhodesGroove";
    const bool rideKicks = styleId == "funkClav" || styleId == "popStabs";

    for (int s = 0; s < steps; ++s)
    {
        const double beat = barStartBeat + s * 0.25;

        if (avoidSnares && isCellHitChar (cell[static_cast<std::size_t> (s)])
            && context.snareAt (beat) > KeysTuning::followOnsetWeight)
        {
            cell[static_cast<std::size_t> (s)] = '.';

            // 2H-A08: the sustain tail the cleared hit owned goes with it.
            for (int k = s + 1; k < steps && cell[static_cast<std::size_t> (k)] == '-'; ++k)
                cell[static_cast<std::size_t> (k)] = '.';

            const int before = s - 2;
            const int after = s + 2;

            if (before >= 0 && (cell[static_cast<std::size_t> (before)] == '.'
                                || cell[static_cast<std::size_t> (before)] == '-'))
                cell[static_cast<std::size_t> (before)] = 'C';
            else if (after < steps && (cell[static_cast<std::size_t> (after)] == '.'
                                       || cell[static_cast<std::size_t> (after)] == '-'))
                cell[static_cast<std::size_t> (after)] = 'C';
        }

        if (rideKicks && cell[static_cast<std::size_t> (s)] == '.'
            && context.kickAt (beat) > KeysTuning::followOnsetWeight)
            cell[static_cast<std::size_t> (s)] = 'c';
    }
}

/** W1-5: a bar that had a hit before the half-bar anchors and the snare pass, and has none after
    them, keeps one of its own hits: the one on the weakest followed snare (earliest on a tie), with
    the sustain tail it owned. Without it a Rhodes bar owned by the drums could go silent. */
void keepOneHitIfCleared (std::string& cell, const std::string& before, const BandContext& context,
                          double barStartBeat)
{
    if (cell.size() != before.size())
        return;

    const auto hasHit = [] (const std::string& text)
    {
        return std::any_of (text.begin(), text.end(), [] (char c) { return isCellHitChar (c); });
    };

    if (hasHit (cell) || ! hasHit (before))
        return;

    int best = -1;
    float bestWeight = 0.0f;

    for (int s = 0; s < static_cast<int> (before.size()); ++s)
    {
        if (! isCellHitChar (before[static_cast<std::size_t> (s)]))
            continue;

        const float weight = context.snareAt (barStartBeat + s * 0.25);

        if (best < 0 || weight < bestWeight)
        {
            best = s;
            bestWeight = weight;
        }
    }

    cell[static_cast<std::size_t> (best)] = before[static_cast<std::size_t> (best)];

    for (int k = best + 1; k < static_cast<int> (before.size())
                           && before[static_cast<std::size_t> (k)] == '-'; ++k)
        cell[static_cast<std::size_t> (k)] = '-';
}

/** 2H-A02: holds each left hand hit up to the next hit or chord change, so the left hand
    plays a sustained chord instead of a single 16th. Only '.' steps become '-', so a hit
    that already owns a written sustain keeps it. */
void sustainLeftHits (std::string& cell, const BandContext& context, double barStartBeat, int stepsPerBar)
{
    if (cell.empty() || stepsPerBar <= 0)
        return;

    const double barEndBeat = barStartBeat + static_cast<double> (stepsPerBar) * 0.25;
    std::vector<int> boundaries;

    for (const auto& chord : context.chords)
        if (chord.startBeat > barStartBeat + 1.0e-6 && chord.startBeat < barEndBeat - 1.0e-6)
            boundaries.push_back (static_cast<int> (std::lround ((chord.startBeat - barStartBeat) * 4.0)));

    std::sort (boundaries.begin(), boundaries.end());

    for (int s = 0; s < stepsPerBar; ++s)
    {
        if (! isLeftHitChar (cell[static_cast<std::size_t> (s)]))
            continue;

        int end = stepsPerBar;

        for (int boundary : boundaries)
            if (boundary > s)
            {
                end = juce::jmin (end, boundary);
                break;
            }

        for (int k = s + 1; k < end; ++k)
            if (isCellHitChar (cell[static_cast<std::size_t> (k)]))
            {
                end = k;
                break;
            }

        for (int k = s + 1; k < end; ++k)
            if (cell[static_cast<std::size_t> (k)] == '.')
                cell[static_cast<std::size_t> (k)] = '-';
    }
}

} // namespace

namespace {

/** Left hand rules shared by every left hand cell. Index 0 is the root when hasRoot is set.
    The root is the lowest note and may sit below 28 only if the anchor already did. Other notes stay in
    28..60 and below the right hand (low is the lowest sounding right hand note, or -1). No pitch repeats,
    no two notes are closer than 3 semitones, and a pair whose lower note is below 52 (E3) is at least
    7 semitones apart: the upper note moves up an octave when that fits, else it is dropped. */
void finishLeft (std::vector<int>& pitches, int low, bool hasRoot, int lowestNote = 28, int highestNote = 60)
{
    std::vector<int> kept;

    for (std::size_t i = 0; i < pitches.size(); ++i)
    {
        const int p = pitches[i];
        const bool isRoot = hasRoot && i == 0;

        if (! isRoot && (p < lowestNote || p > highestNote))
            continue;

        if (! isRoot && low >= 0 && p > low - 3)
            continue;

        kept.push_back (p);
    }

    std::sort (kept.begin(), kept.end());
    kept.erase (std::unique (kept.begin(), kept.end()), kept.end());

    for (int guard = 0; guard < 16; ++guard)
    {
        bool changed = false;

        for (std::size_t i = 1; i < kept.size() && ! changed; ++i)
        {
            const int lo = kept[i - 1];
            const int hi = kept[i];
            const auto at = kept.begin() + static_cast<std::vector<int>::difference_type> (i);

            if (hi - lo < 3)
            {
                kept.erase (at);
                changed = true;
            }
            else if (lo < 52 && hi - lo < 7)
            {
                if (hi + 12 <= 60 && (low < 0 || hi + 12 <= low - 3))
                    kept[i] = hi + 12;
                else
                    kept.erase (at);

                changed = true;
            }
        }

        if (! changed)
            break;

        std::sort (kept.begin(), kept.end());
        kept.erase (std::unique (kept.begin(), kept.end()), kept.end());
    }

    pitches = kept;
}

void Engine::leftHit (char ch, double beat, double writtenLen, int step, std::uint32_t absBar, double ix,
                      bool rootlessShell)
{
    const int idx = chordIndexAt (beat);
    const auto& chord = context.chords[static_cast<std::size_t> (idx)];
    const int low = lowestRightAt (idx);
    const int anchor = placeLeft (nearestPitchOfClass (chord.anchorPc(), request.leftPosition), low);
    const int third = chord.third();
    const int seventh = chord.seventh();
    const bool powerChord = chord.intervals == std::vector<int> { 0, 7 };
    // The E3 floor over a bass is for comping hands. A pad keeps the register its card declares (N5),
    // and a power chord has no third or seventh to make a shell from.
    const bool bassInBand = context.bandHasBass && ! isPadStyle (request.style) && ! powerChord;
    std::vector<int> pitches;

    // W5b: with a bass in the band the left hand stays at E3 (52) or above. Its fallback is the
    // rootless shell, the third and seventh in the octave from E3 that holds each class, moved
    // under the right hand when one sounds.
    const auto bassShell = [&]
    {
        std::vector<int> shell;

        for (const int interval : { third, seventh })
        {
            if (interval < 0)
                continue;

            int p = 52 + pcOf (chord.rootPc + interval - 52);

            if (low >= 0)
                while (p > low - 3 && p - 12 >= 52)
                    p -= 12;

            shell.push_back (p);
        }

        return shell;
    };

    bool shell = rootlessShell;

    if (shell && bassInBand)
    {
        pitches = bassShell();
    }
    else if (shell)
    {
        const int target = request.leftPosition + 5;

        if (third >= 0)
            pitches.push_back (placeLeft (nearestPitchOfClass (pcOf (chord.rootPc + third), target), low));

        if (seventh >= 0)
            pitches.push_back (placeLeft (nearestPitchOfClass (pcOf (chord.rootPc + seventh), target), low));
    }
    else
    {
        const int upper = anchor + 12;

        // C2-02 R20 K4: gospel soul left hand 1 7 10, or 1 5 1 when the tenth has no room
        // under the right hand.
        if (request.style == "gospelSoul" && (ch == 'R' || ch == 'O' || ch == 'S'))
        {
            if (seventh >= 0 && third >= 0)
            {
                const int tenth = anchor + third + 12;
                pitches = { anchor, anchor + seventh };

                if (low < 0 || tenth <= low - 3)
                    pitches.push_back (tenth);
            }
            else
            {
                pitches = { anchor, anchor + 7, upper };
            }
        }
        else
        {
            switch (ch)
            {
                case 'R': pitches = { anchor }; break;
                case 'O':
                    // An octave that would sit above the right hand moves the root down instead, so the two
                    // notes never share a pitch: C2 plus C3 rather than C3 twice.
                    if (low >= 0 && upper > low - 3)
                        pitches = { anchor - 12, anchor };
                    else
                        pitches = { anchor, upper };
                    break;
                case 'F': pitches = { anchor, anchor + 7 }; break;
                // N5: a power chord has no third, so its shell is the fifth.
                case 'S': pitches = { anchor, anchor + (seventh >= 0 ? seventh : (powerChord ? 7 : (third == 3 ? 15 : 16))) }; break;
                case 'V': pitches = { anchor, anchor + 7, upper }; break;
                case '5': pitches = { anchor + 7 }; break;
                case '8':
                    if (low < 0 || upper <= low - 3)
                        pitches = { upper };
                    else
                        pitches.clear();
                    break;
                default: return;
            }
        }
    }

    // N5: a pad's left hand folds into its register before the interval rules run again.
    if (isPadStyle (request.style))
        for (auto& pitch : pitches)
            pitch = foldPitchIntoRange (pitch, request.leftPosition - 7, request.rightPosition + 7);

    // W5b: a voicing that would sit under E3 over a bass becomes the rootless shell instead.
    if (bassInBand && ! shell && std::any_of (pitches.begin(), pitches.end(), [] (int p) { return p < 52; }))
    {
        pitches = bassShell();
        shell = true;
    }

    // Only R, O, F, S and V start from the root; 5 and 8 are a single upper note and get the same limits.
    // Over a bass the register is E3 to the top of the third and seventh shell (63).
    if (bassInBand)
        finishLeft (pitches, low, ! shell && ch != '5' && ch != '8', 52, 63);
    else
        finishLeft (pitches, low, ! shell && ch != '5' && ch != '8');

    std::vector<Hit> hits;

    for (std::size_t k = 0; k < pitches.size(); ++k)
        hits.push_back ({ pitches[k], 5 + static_cast<int> (k), 0 });

    emitNotes (hits, beat, writtenLen, "left", step, absBar, ix, 0, true, false);
}

void Engine::fillRun (double bs, std::uint32_t absBar, double ix, int fillStartStep, int grid)
{
    const double fillStartBeat = bs + fillStartStep * 0.25;
    const int idx = chordIndexAt (fillStartBeat);
    const auto& chord = context.chords[static_cast<std::size_t> (idx)];
    const auto& current = voicingAt (idx);

    if (current.empty())
        return;

    const int last = static_cast<int> (context.chords.size()) - 1;
    const int target = idx < last ? voicingAt (idx + 1).back() : current.back() + 2;

    static const std::array<int, 7> major { 0, 2, 4, 5, 7, 9, 11 };
    static const std::array<int, 7> dorian { 0, 2, 3, 5, 7, 9, 10 };
    const auto& scale = chord.isMinor() ? dorian : major;

    int p = current.back();
    int k = 0;

    for (int s = fillStartStep; s < stepsPerBar; s += grid, ++k)
    {
        if (k > 0 && p >= target)
            break;

        p = nextScaleAbove (p, chord.rootPc, scale);

        if (p > 96)
            break;

        std::vector<Hit> hits;
        hits.push_back ({ p, 0, 0 });
        emitNotes (hits, bs + s * 0.25, grid * 0.25 * 0.9, "fill", s, absBar, ix, 0, false, false);
    }
}

void Engine::fillPushes (double bs, std::uint32_t absBar, double ix, int fillStartStep)
{
    const int lastOff = ((stepsPerBar - 2) / 4) * 4 + 2;
    const int offbeats[2] = { lastOff - 4, lastOff };

    for (int s : offbeats)
    {
        if (s < fillStartStep || s < 0 || s >= stepsPerBar)
            continue;

        const double beat = bs + s * 0.25;
        const int idx = chordIndexAt (beat);
        const int nextIdx = juce::jmin (idx + 1, static_cast<int> (context.chords.size()) - 1);
        const auto& source = voicingAt (nextIdx);
        const int n = static_cast<int> (source.size());

        std::vector<Hit> hits;

        for (int i = 0; i < n; ++i)
            hits.push_back ({ source[static_cast<std::size_t> (i)], i, i == 0 ? -1 : -3 });

        emitNotes (hits, beat, 0.15, "fill", s, absBar, ix, 4, false, false, nextIdx);
    }
}

void Engine::fillApproach (double bs, std::uint32_t absBar, double ix, int fillStartStep)
{
    const double fillBeat = bs + fillStartStep * 0.25;
    const int idx = chordIndexAt (fillBeat);
    const int last = static_cast<int> (context.chords.size()) - 1;
    const auto& current = voicingAt (idx);
    const int n = static_cast<int> (current.size());

    std::vector<Hit> hits;

    for (int i = 0; i < n; ++i)
        hits.push_back ({ current[static_cast<std::size_t> (i)], i, i == 0 ? -1 : -3 });

    emitNotes (hits, fillBeat, 0.45, "fill", fillStartStep, absBar, ix, 0, false, false, idx);

    const int lastOff = ((stepsPerBar - 2) / 4) * 4 + 2;

    if (lastOff > fillStartStep && lastOff < stepsPerBar)
    {
        const auto& next = voicingAt (juce::jmin (idx + 1, last));
        const int m = static_cast<int> (next.size());
        std::vector<Hit> approach;

        for (int i = 0; i < m; ++i)
            approach.push_back ({ next[static_cast<std::size_t> (i)] + 1, i, i == 0 ? -1 : -3 });

        emitNotes (approach, bs + lastOff * 0.25, 0.45, "approach", lastOff, absBar, ix, 0, false, false,
                   idx < last ? idx + 1 : -1);
    }
}

bool Engine::barOwnedByAnotherPlayer (int bar) const
{
    const auto& owners = context.decisions.fillOwner;

    if (bar < 0 || static_cast<std::size_t> (bar) >= owners.size())
        return false;

    const auto owner = owners[static_cast<std::size_t> (bar)];
    return owner == FillOwner::drums || owner == FillOwner::bass;
}

bool Engine::beatInFillSpan (double beat) const
{
    for (const auto& span : context.decisions.fillSpans)
        if (beat >= span.startBeat - 1.0e-6 && beat < span.endBeat - 1.0e-6)
            return true;

    return false;
}

bool Engine::barTouchesFillSpan (int bar) const
{
    const double bs = bar * beatsPerBar;
    const double be = bs + beatsPerBar;

    for (const auto& span : context.decisions.fillSpans)
        if (span.endBeat > bs + 1.0e-6 && span.startBeat < be - 1.0e-6)
            return true;

    return false;
}

std::vector<double> Engine::landingBeatsInBar (int bar) const
{
    const double bs = bar * beatsPerBar;
    const double be = bs + beatsPerBar;
    std::vector<double> beats;

    for (const auto& span : context.decisions.fillSpans)
        if (span.endBeat > bs - 1.0e-6 && span.endBeat < be - 1.0e-6
            && span.endBeat < context.regionLengthBeats - 1.0e-6)
            beats.push_back (span.endBeat);

    return beats;
}

/** I3: a section the band pushes into is anticipated by an eighth with the landing chord. */
void Engine::pushSectionChords (int bar, double ix, std::size_t firstEvent)
{
    const auto& pushes = context.decisions.pushIntoSection;

    if (pushes.empty())
        return;

    const double bs = bar * beatsPerBar;
    const double be = bs + beatsPerBar;
    const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);

    for (std::size_t i = 0; i < pushes.size() && i < context.sections.size(); ++i)
    {
        if (! pushes[i])
            continue;

        const double landing = context.sections[i].startBeat;

        if (landing <= 1.0e-6 || landing >= context.regionLengthBeats - 1.0e-6)
            continue;

        const double pushBeat = landing - (context.isOddMeter() ? context.pulseBeats() : 0.5);

        if (pushBeat < bs - 1.0e-6 || pushBeat >= be - 1.0e-6)
            continue;

        if (beatInFillSpan (pushBeat))
            continue;

        // A turn cell may already hit the same eighth with the old chord. The push replaces it,
        // voiced as the chord the section lands on.
        events.erase (std::remove_if (events.begin() + static_cast<std::ptrdiff_t> (firstEvent),
                                      events.end(),
                                      [pushBeat] (const PlayerEvent& e)
                                      {
                                          return e.isNote() && e.articulation != "left"
                                              && e.articulation != "landing"
                                              && std::abs (e.startBeats - pushBeat) <= 0.08;
                                      }),
                      events.end());

        const int idx = chordIndexAt (landing + 0.01);
        const auto& source = voicingAt (idx);
        const int n = static_cast<int> (source.size());

        if (n == 0)
            continue;

        std::vector<Hit> hits;

        for (int k = 0; k < n; ++k)
            hits.push_back ({ source[static_cast<std::size_t> (k)], k,
                              k == n - 1 ? 0 : (k == 0 ? -1 : -3) });

        const int step = juce::jlimit (0, juce::jmax (0, stepsPerBar - 1),
                                       static_cast<int> (std::lround ((pushBeat - bs) * 4.0)));
        emitNotes (hits, pushBeat, 0.4, "push", step, absBar, ix, 4, false, false, idx);
    }
}

/** K-02: in an odd meter a chord change belongs on the next group start. When the change
    fell inside a group, land the new voicing on that start and put the pickup on the last
    pulse before it. Every note is checked against the notes already written in this bar, so
    a cell that already speaks there is never doubled. */
void Engine::alignChordChangesToGroups (int bar, double ix)
{
    if (! context.isOddMeter())
        return;

    const double bs = bar * beatsPerBar;
    const double be = bs + beatsPerBar;
    const double pulse = context.pulseBeats();
    const double regionLen = context.regionLengthBeats;
    const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);

    auto occupiedAt = [this] (double beat)
    {
        for (const auto& event : events)
            if (event.isNote() && std::abs (event.startBeats - beat) <= 0.03)
                return true;

        return false;
    };

    for (std::size_t i = 0; i < context.chords.size(); ++i)
    {
        const double change = context.chords[i].startBeat;

        if (change < bs - 1.0e-6 || change >= be - 1.0e-6)
            continue;

        const double aligned = context.nextGroupStartAtOrAfter (change, 1.0e-3);

        if (aligned < bs - 1.0e-6 || aligned >= be - 1.0e-6 || aligned >= regionLen - 1.0e-6)
            continue;

        const int idx = chordIndexAt (aligned + 0.01);
        const auto& source = voicingAt (idx);
        const int n = static_cast<int> (source.size());

        if (n == 0)
            continue;

        auto emitChord = [&] (double beat, const char* articulation, int shift, double length)
        {
            std::vector<Hit> hits;

            for (int k = 0; k < n; ++k)
                hits.push_back ({ source[static_cast<std::size_t> (k)] + shift, k,
                                  k == n - 1 ? 0 : (k == 0 ? -1 : -3) });

            const int step = juce::jlimit (0, juce::jmax (0, stepsPerBar - 1),
                                           static_cast<int> (std::lround ((beat - bs) * 4.0)));
            const double clipped = juce::jmin (length, regionLen - beat);
            emitNotes (hits, beat, juce::jmax (0.05, clipped), articulation, step, absBar, ix,
                       articulation == std::string ("approach") ? 2 : 6,
                       false, false, idx);
        };

        if (! occupiedAt (aligned))
            emitChord (aligned, "chord", 0, 0.9);

        const double pickup = aligned - pulse;

        if (pickup >= bs - 1.0e-6 && pickup >= 0.0)
        {
            bool alreadyApproaches = false;

            for (const auto& event : events)
                if (event.isNote() && std::abs (event.startBeats - pickup) <= 0.03
                    && (event.articulation == "approach" || event.articulation == "push"))
                    alreadyApproaches = true;

            if (! alreadyApproaches)
            {
                // A cell may already hit the pickup beat with the old voicing. The pickup
                // replaces it, the same way a section push replaces a turn cell.
                events.erase (std::remove_if (events.begin(), events.end(),
                                              [pickup] (const PlayerEvent& e)
                                              {
                                                  return e.isNote() && e.articulation != "left"
                                                         && e.articulation != "landing"
                                                         && std::abs (e.startBeats - pickup) <= 0.08;
                                              }),
                              events.end());
                emitChord (pickup, "approach", 1, juce::jmax (0.2, pulse * 0.9));
            }
        }
    }
}

void Engine::emitLandingChords (int bar, double ix)
{
    const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
    const auto bs = bar * beatsPerBar;

    for (double beat : landingBeatsInBar (bar))
    {
        const int idx = chordIndexAt (beat + 0.01);
        const auto& source = voicingAt (idx);
        const int n = static_cast<int> (source.size());

        if (n == 0)
            continue;

        std::vector<Hit> hits;

        for (int k = 0; k < n; ++k)
            hits.push_back ({ source[static_cast<std::size_t> (k)], k,
                              k == n - 1 ? 7 : (k == 0 ? -1 : -3) });

        const int step = juce::jlimit (0, juce::jmax (0, stepsPerBar - 1),
                                       static_cast<int> (std::lround ((beat - bs) * 4.0)));
        emitNotes (hits, beat, 0.9, "landing", step, absBar, ix, 10, false, false, idx);
    }
}

/** K-02: keep every keys note inside its group, with the same short tie allowance the bass
    uses. A long pad may ring 0.25 beats over a group line; anything longer is trimmed. */
constexpr double kKeysGroupTieOverhangBeats = 0.25;

void clipEventsToGroupBoundaries (std::vector<PlayerEvent>& events, const BandContext& context)
{
    if (! context.isOddMeter())
        return;

    for (auto& event : events)
    {
        if (! event.isNote())
            continue;

        const double boundary = context.nextGroupStartAtOrAfter (event.startBeats + 1.0e-6);
        const double maxEnd = boundary + kKeysGroupTieOverhangBeats;

        if (boundary > event.startBeats + 1.0e-9 && event.endBeats() > maxEnd)
            event.lengthBeats = juce::jmax (0.05, maxEnd - event.startBeats);
    }
}

/** I4: the keys breathe with the followed drummer's bar velocity, mean within plus or minus 8. */
void Engine::followDrumVelocity (int bar, std::size_t firstEvent)
{
    if (bar < 0)
        return;

    // N6: a bar with no drum level follows its section energy: every note of the bar moves by the energy offset.
    if (context.drumLevelAt (bar) <= 0.0)
    {
        const int offset = static_cast<int> (std::lround (context.energyVelocityOffset (bar)));

        for (auto k = firstEvent; k < events.size(); ++k)
            if (events[k].isNote() && events[k].articulation != "left")
                events[k].velocity = juce::jlimit (1, 127, events[k].velocity + offset);

        return;
    }

    const double target = juce::jlimit (1.0, 127.0, context.drumLevelAt (bar));

    for (int pass = 0; pass < 4; ++pass)
    {
        double sum = 0.0;
        int count = 0;

        for (auto k = firstEvent; k < events.size(); ++k)
            if (events[k].isNote() && events[k].articulation != "left")
            {
                sum += static_cast<double> (events[k].velocity);
                ++count;
            }

        if (count == 0)
            return;

        const double mean = sum / static_cast<double> (count);

        if (std::abs (mean - target) < 0.5)
            return;

        const int delta = static_cast<int> (std::lround (target - mean));

        if (delta == 0)
            return;

        for (auto k = firstEvent; k < events.size(); ++k)
            if (events[k].isNote() && events[k].articulation != "left")
                events[k].velocity = juce::jlimit (1, 127, events[k].velocity + delta);
    }
}

//==============================================================================
// C3-02 R20 K9: the LFO curve and its velocity and length targets.

bool Engine::lfoActive() const
{
    return request.synthLfo && (style.lfo || request.lfoDepth > 0);
}

PlayerLfoSpec Engine::lfoSpec() const
{
    PlayerLfoSpec spec;

    const juce::String shape = request.lfoShape != "auto" ? request.lfoShape : juce::String (style.lfoShape);
    const juce::String sync = request.lfoSync != "auto" ? request.lfoSync : juce::String (style.lfoSync);

    if (shape == "triangle") spec.shape = PlayerLfoShape::triangle;
    else if (shape == "saw") spec.shape = PlayerLfoShape::saw;
    else if (shape == "square") spec.shape = PlayerLfoShape::square;
    else if (shape == "random") spec.shape = PlayerLfoShape::random;
    else spec.shape = PlayerLfoShape::sine;

    if (sync == "region") spec.sync = PlayerLfoSync::region;
    else if (sync == "chord") spec.sync = PlayerLfoSync::chord;
    else if (sync == "free") spec.sync = PlayerLfoSync::free;
    else if (sync == "random") spec.sync = PlayerLfoSync::random;
    else spec.sync = PlayerLfoSync::beats;

    spec.controller = request.lfoController;
    spec.channel = request.channel;
    spec.centre = 64;
    spec.depth = request.lfoDepth >= 0 ? request.lfoDepth : style.lfoDepth;
    spec.rate = request.lfoRate > 0.0 ? request.lfoRate : style.lfoRate;
    spec.seed = players::stream (request.seed, players::tag ("lfo"));
    return spec;
}

double Engine::lfoVelocityTarget() const
{
    return request.lfoVelocity >= 0.0 ? request.lfoVelocity : style.lfoVelocity;
}

double Engine::lfoLengthTarget() const
{
    return request.lfoLength >= 0.0 ? request.lfoLength : style.lfoLength;
}

void Engine::applyLfoTargets (const std::vector<PlayerEvent>& controllerEvents)
{
    const double velocityTarget = lfoVelocityTarget();
    const double lengthTarget = lfoLengthTarget();

    if (controllerEvents.empty() || (velocityTarget <= 0.0 && lengthTarget <= 0.0))
        return;

    const double regionLen = context.regionLengthBeats;

    for (auto& e : events)
    {
        if (! e.isNote())
            continue;

        int value = 64;

        for (const auto& cc : controllerEvents)
        {
            if (cc.startBeats > e.startBeats + 1.0e-6)
                break;

            value = cc.value;
        }

        const double norm = juce::jlimit (-1.0, 1.0, static_cast<double> (value - 64) / 63.0);

        if (velocityTarget > 0.0)
        {
            const int delta = static_cast<int> (std::lround (velocityTarget * norm));

            if (std::abs (delta) >= 1)
                e.velocity = juce::jlimit (1, 127, e.velocity + delta);
        }

        if (lengthTarget > 0.0)
        {
            const double target = e.lengthBeats * (1.0 + lengthTarget * norm);

            // The same thin rule as the controller: a change under one 1/32 does not count.
            if (std::abs (target - e.lengthBeats) >= 0.03125)
                e.lengthBeats = juce::jmin (juce::jmax (0.03, target),
                                            juce::jmax (0.03, regionLen - e.startBeats));
        }
    }
}

/** I5: another player owns the bar, so the keys keep only the half bar anchors. */
void Engine::simplifyToHalfBarAnchors (std::string& rhCell, std::string& lhCell) const
{
    const int steps = static_cast<int> (rhCell.size());
    const int half = juce::jmax (1, steps / 2);

    for (int s = 0; s < steps; ++s)
    {
        if (s % half == 0)
            continue;

        if (s < static_cast<int> (rhCell.size()))
            rhCell[static_cast<std::size_t> (s)] = '.';

        if (s < static_cast<int> (lhCell.size()))
            lhCell[static_cast<std::size_t> (s)] = '.';
    }
}

void Engine::generateBar (int bar)
{
    const double bs = bar * beatsPerBar;
    const double regionLen = context.regionLengthBeats;
    const auto ctl = controlsForBar (bar);
    const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
    const int group = bar / 4;
    const bool turnBar = (bar % 4 == 3) || context.isTransitionBar (bar);
    const bool sectionStart = context.isSectionStartBar (bar);
    const std::size_t firstEvent = events.size();

    const auto landings = landingBeatsInBar (bar);

    std::string rhCell;
    std::string lhCell;

    if (turnBar)
    {
        rhCell = style.turnRh;
        lhCell = style.turnLh;
    }
    else
    {
        // N6c: the near-boundary tier draw is per section, so a section keeps one tier and its figure repeats.
        const int tierKey = (static_cast<std::size_t> (bar) < phrase.size())
                                ? juce::jmax (0, phrase[static_cast<std::size_t> (bar)].sectionIndex)
                                : group;
        const auto pair = tierCell (tierFor (ctl.cx, tierKey), group % 2 == 0);
        rhCell = pair.rh;
        lhCell = pair.lh;
    }

    if (! request.rightHand)
        rhCell = std::string (16, '.');

    bool rootlessShell = false;

    if (! request.leftHand || request.leftVoicing == "off")
        lhCell = std::string (16, '.');
    else if (request.leftVoicing == "auto" && context.bandHasBass)
    {
        if (request.style == "jazzComp")
            lhCell = std::string (16, '.');
        else
        {
            lhCell = tierCell (0, true).lh;
            rootlessShell = request.style == "rhodesGroove";
        }
    }
    else if (request.leftVoicing == "steady8ths")
        lhCell = "R-R-R-R-R-R-R-R-";
    else if (request.leftVoicing == "root")
        lhCell = mapLeftCell (lhCell, 'R');
    else if (request.leftVoicing == "rootOctave")
        lhCell = mapLeftCell (lhCell, 'O');
    else if (request.leftVoicing == "rootFifth")
        lhCell = mapLeftCell (lhCell, 'F');
    else if (request.leftVoicing == "shell")
        lhCell = mapLeftCell (lhCell, 'S');

    // C2-06 R20 K10: every cell takes this bar's own length.
    std::string rhBar = fitCellToBar (rhCell.c_str(), stepsPerBar);
    std::string lhBar = fitCellToBar (lhCell.c_str(), stepsPerBar);

    // N5: the comping figure of a section. The first anchor bar of a figure stores its fitted cells, and every
    // later anchor of that figure replays them before the bar rules below, so ownership and drum follow still
    // apply. A varied bar replays its section's figure with the 4& step toggled, so it changes one step. The
    // voicing of each chord follows in computeVoicings.
    std::uint32_t figureKey = 0;

    if (figureKeyFor (bar, figureKey))
    {
        const bool varied = phrase[static_cast<std::size_t> (bar)].role == PhraseRole::varied;
        const auto stored = figureMemory.find (figureKey);

        if (stored != figureMemory.end())
        {
            rhBar = stored->second.rh;
            lhBar = stored->second.lh;

            // The 4& step: a short chord hit that ends before the change (no push, no pedal anticipation),
            // or the step is cleared when the figure already has a hit there.
            if (varied && request.rightHand && rhBar.size() > 15 && rhBar[15] != '-')
            {
                char& fourAnd = rhBar[14];
                fourAnd = fourAnd == '.' ? 'C' : (isRightHitChar (fourAnd) ? '.' : fourAnd);
            }
        }
        else if (phrase[static_cast<std::size_t> (bar)].role == PhraseRole::anchor)
        {
            figureMemory[figureKey] = { rhBar, lhBar };
        }
    }

    const std::string rhBeforeRules = rhBar;

    // C3-01 I5: when the drums or the bass own the bar, the keys leave room.
    if (barOwnedByAnotherPlayer (bar))
        simplifyToHalfBarAnchors (rhBar, lhBar);

    // C2-07 R20 K6: comping listens to the drums.
    if (request.rightHand)
        applyFollowWeights (rhBar, context, bs, request.style);

    // W1-5: the anchors and the snare pass may clear every Rhodes hit of a bar; keep one.
    if (request.rightHand && request.style == "rhodesGroove")
        keepOneHitIfCleared (rhBar, rhBeforeRules, context, bs);

    // C2-07 R20 K6: the left hand styles. The bass-aware left hand above keeps its room.
    if (request.leftHand && request.leftVoicing == "auto" && ! context.bandHasBass
        && request.lhStyle != "auto")
    {
        char followChar = 'O';

        for (char c : std::string (style.tiers[0].lhA))
            if (isLeftHitChar (c))
            {
                followChar = c;
                break;
            }

        const bool styleHasLeftHand = std::any_of (lhBar.begin(), lhBar.end(),
                                                   [] (char c) { return isLeftHitChar (c); });

        if (styleHasLeftHand)
        {
            if (request.lhStyle == "followRightHand")
            {
                if (request.rightHand)
                {
                    std::string follow (static_cast<std::size_t> (stepsPerBar), '.');

                    for (int s = 0; s < stepsPerBar; ++s)
                        if (isRightHitChar (rhBar[static_cast<std::size_t> (s)]))
                            follow[static_cast<std::size_t> (s)] = 'R';

                    sustainLeftHits (follow, context, bs, stepsPerBar);
                    lhBar = follow;
                }
            }
            else if (request.lhStyle == "sustainOnly")
            {
                std::string only (static_cast<std::size_t> (stepsPerBar), '.');

                for (const auto& chord : context.chords)
                {
                    if (context.barOf (chord.startBeat) != bar)
                        continue;

                    const int step = static_cast<int> (std::lround ((chord.startBeat - bs) * 4.0));

                    if (step >= 0 && step < stepsPerBar)
                        only[static_cast<std::size_t> (step)] = followChar;
                }

                sustainLeftHits (only, context, bs, stepsPerBar);
                lhBar = only;
            }
            else if (request.lhStyle == "rootFifthOctave")
            {
                lhBar = mapLeftCell (lhBar, 'V');
            }
            else if (request.lhStyle == "broken")
            {
                for (auto& c : lhBar)
                    if (isLeftHitChar (c))
                        c = (brokenLeftIndex++ % 2) == 0 ? 'R' : '5';
            }
            else if (request.lhStyle == "stride")
            {
                // C3-03: stride piano, the bass note on the beat and the chord on the half bar.
                std::string strideCell (static_cast<std::size_t> (stepsPerBar), '.');
                const int half = stepsPerBar / 2;

                if (stepsPerBar > 0)
                    strideCell[0] = 'R';

                if (half > 0 && half < stepsPerBar)
                    strideCell[static_cast<std::size_t> (half)] = 'F';

                lhBar = strideCell;
            }
        }
    }

    // 2H-A02 and 4M-02: in the sustained left hand modes every hit holds until the next
    // hit or chord change. The run covers the cells the half bar simplification, the bar
    // fit and the bass aware tier 0 cell hand over, which otherwise leave a hit with a
    // stray hold at the half bar and a single 16th note after it.
    const bool sustainedLeftMode = request.lhStyle == "auto"
                                || request.lhStyle == "sustainOnly"
                                || request.lhStyle == "followRightHand";

    if (request.leftHand && request.leftVoicing != "off" && sustainedLeftMode)
        sustainLeftHits (lhBar, context, bs, stepsPerBar);

    const bool fillBar = turnBar && request.style != "synthPad" && request.fills > 0.15
                      && ! barTouchesFillSpan (bar) && ! barOwnedByAnotherPlayer (bar)
                      && players::unit (fillSeed, absBar, players::tag ("fill")) < 0.35 + 0.65 * request.fills;
    const int fillBeats = request.fills < 0.5 ? 1 : 2;
    const int fillStartStep = juce::jmax (0, stepsPerBar - fillBeats * 4);
    const double fillStartBeat = bs + fillStartStep * 0.25;
    const int grid = request.fillComplexity >= 0.5 ? 1 : 2;

    bool firstHit = true;

    for (int s = 0; s < stepsPerBar; ++s)
    {
        const double beat = bs + s * 0.25;

        if (beat >= regionLen - 1.0e-9 || (fillBar && s >= fillStartStep))
            break;

        // C3-01 I2: rest where the drummer fills; the landing chord is emitted below.
        if (beatInFillSpan (beat))
            continue;

        bool isLanding = false;

        for (double landing : landings)
            if (std::abs (beat - landing) <= 1.0e-6)
                isLanding = true;

        if (isLanding)
            continue;

        const char ch = rhBar[static_cast<std::size_t> (s)];

        if (! isRightHitChar (ch))
            continue;

        int sustain = 0;

        while (s + 1 + sustain < stepsPerBar && rhBar[static_cast<std::size_t> (s + 1 + sustain)] == '-')
            ++sustain;

        double writtenLen = (1 + sustain) * 0.25;

        if (fillBar)
            writtenLen = juce::jmin (writtenLen, fillStartBeat - beat);

        rightHit (ch, beat, writtenLen, s, absBar, ctl.ix, firstHit && sectionStart);
        firstHit = false;
    }

    if (fillBar)
    {
        if (request.style == "balladPiano" || request.style == "brokenChords" || request.style == "gospelSoul"
            || request.style == "simplePad" || request.style == "modulatedPad"
            || request.style == "balladArpeggios")
            fillRun (bs, absBar, ctl.ix, fillStartStep, grid);
        else if (request.style == "blockChords" || request.style == "popStabs" || request.style == "funkClav"
                 || request.style == "reggaeSkank" || request.style == "latinMontuno"
                 || request.style == "rhythmicChords" || request.style == "houseStabs"
                 || request.style == "turkishPop")
            fillPushes (bs, absBar, ctl.ix, fillStartStep);
        else if (request.style == "rhodesGroove" || request.style == "jazzComp"
                 || request.style == "neoSoulExtended")
            fillApproach (bs, absBar, ctl.ix, fillStartStep);
    }

    // C3-01 I2 and I3: the fill landing chord and the push into a section.
    emitLandingChords (bar, ctl.ix);
    pushSectionChords (bar, ctl.ix, firstEvent);

    // K-02: an odd meter lands a chord on the group start and a pickup on the pulse before
    // it, so a change that fell inside a group does not speak against the old group.
    alignChordChangesToGroups (bar, ctl.ix);

    for (int s = 0; s < stepsPerBar; ++s)
    {
        const double beat = bs + s * 0.25;

        if (beat >= regionLen - 1.0e-9)
            break;

        // C3-01 I2: the left hand rests through the drummer's fill too.
        if (beatInFillSpan (beat))
            continue;

        const char ch = lhBar[static_cast<std::size_t> (s)];

        if (! isLeftHitChar (ch))
            continue;

        int sustain = 0;

        while (s + 1 + sustain < stepsPerBar && lhBar[static_cast<std::size_t> (s + 1 + sustain)] == '-')
            ++sustain;

        leftHit (ch, beat, (1 + sustain) * 0.25, s, absBar, ctl.ix, rootlessShell);
    }

    // C3-01 I4: follow the followed drummer's bar velocity.
    followDrumVelocity (bar, firstEvent);
}

void Engine::addPedal()
{
    const bool on = request.sustainPedal == 1 || (request.sustainPedal == -1 && style.pedalDefault);

    if (! on)
        return;

    // Staccato styles get no pedal (R20 K8): the gap between their chords is the point.
    if (style.lengthScale <= KeysTuning::staccatoLengthScale)
        return;

    const double regionLen = context.regionLengthBeats;
    const double liftLead = players::msToBeats (KeysTuning::pedalLiftLeadMs, bpm);
    const double pressGap = players::msToBeats (KeysTuning::pedalPressGapMs, bpm);

    auto cc = [&] (double beat, int value)
    {
        if (beat < 0.0 || beat >= regionLen - 1.0e-9)
            return;

        if (value == 127 && beat > regionLen - liftLead)
            return;

        PlayerEvent e;
        e.kind = PlayerEvent::Kind::controller;
        e.pitch = 64;
        e.startBeats = beat;
        e.lengthBeats = 0.0;
        e.velocity = 0;
        e.value = value;
        e.channel = request.channel;
        e.articulation = "pedal";
        events.push_back (e);
    };

    // The pedal follows the new harmony: the chord change, and every hit that already
    // voices that chord before it (a push, an approach or a fill push). Each pump lifts
    // 10 ms before the harmony sounds and presses 60 to 100 ms after it (R20 K8), so no
    // pedal down interval ever covers two chords.
    struct Pump
    {
        double at;
        double delayUnit;
    };

    std::vector<Pump> pumps;

    auto delayUnitFor = [&] (double beat)
    {
        const auto bar = static_cast<std::uint32_t> (context.regionStartBar
                                                     + static_cast<int> (std::floor (beat / beatsPerBar)));
        return players::unit (pedalSeed, bar, static_cast<std::uint32_t> (players::stepIndex (beat)));
    };

    double firstNote = -1.0;

    for (const auto& e : events)
        if (e.isNote() && (firstNote < 0.0 || e.startBeats < firstNote))
            firstNote = e.startBeats;

    for (std::size_t i = 0; i < context.chords.size(); ++i)
    {
        const double change = context.chords[i].startBeat;

        if (change >= regionLen - 1.0e-9)
            break;

        const auto found = anticipations.find (static_cast<int> (i));
        bool pumped = false;

        if (found != anticipations.end())
        {
            // Hits that already voice this chord before its change replace the change:
            // the pedal presses after the last of them and stays down through the change.
            for (double onset : found->second)
            {
                if (onset >= change - 1.0e-9)
                    continue;

                pumps.push_back ({ onset, delayUnitFor (onset) });
                pumped = true;
            }
        }

        if (! pumped)
        {
            // The chord's own first hit can sound a few milliseconds before the written
            // change (melody lead and pocket), so the lift follows it too.
            double at = change;

            if (found != anticipations.end())
                for (double onset : found->second)
                    at = juce::jmin (at, onset);

            pumps.push_back ({ at, delayUnitFor (at) });
        }
    }

    std::stable_sort (pumps.begin(), pumps.end(), [] (const Pump& a, const Pump& b) { return a.at < b.at; });

    // The first chord: when its first note comes later than the chord start, the pedal
    // waits for that note instead of pressing under silence.
    if (! pumps.empty() && pumps.front().at <= 1.0e-9 && firstNote > 1.0e-9)
        pumps.front().at = firstNote;

    std::vector<std::pair<double, int>> points;
    points.push_back ({ 0.0, 0 });

    for (const auto& pump : pumps)
    {
        const double liftBeat = pump.at - liftLead;
        const double delayMs = KeysTuning::pedalPressDelayMinMs
                             + (KeysTuning::pedalPressDelayMaxMs - KeysTuning::pedalPressDelayMinMs) * pump.delayUnit;
        points.push_back ({ liftBeat, 0 });
        points.push_back ({ liftBeat + liftLead + pressGap + players::msToBeats (delayMs, bpm), 127 });
    }

    points.push_back ({ regionLen - liftLead, 0 });

    std::stable_sort (points.begin(), points.end(), [] (const std::pair<double, int>& a, const std::pair<double, int>& b)
    {
        return a.first < b.first;
    });

    // 2H-A08: at a fast tempo a press can land at or after the next lift. Keep every press
    // 5 ms before that lift, so no pedal down interval ever covers two chords.
    {
        const double pressLead = players::msToBeats (5.0, bpm);

        for (std::size_t i = 0; i < points.size(); ++i)
        {
            if (points[i].second != 127)
                continue;

            for (std::size_t j = i + 1; j < points.size(); ++j)
                if (points[j].second == 0)
                {
                    const double limit = juce::jmax (0.0, points[j].first - pressLead);

                    if (points[i].first > limit)
                        points[i].first = limit;

                    break;
                }
        }

        std::stable_sort (points.begin(), points.end(), [] (const std::pair<double, int>& a, const std::pair<double, int>& b)
        {
            return a.first < b.first;
        });
    }

    int lastValue = -1;
    double lastBeat = -1.0e9;

    for (const auto& point : points)
    {
        // Thin repeated values: two pumps in the same breath only need one press.
        if (point.second == lastValue && point.first - lastBeat < players::msToBeats (1.0, bpm))
            continue;

        lastValue = point.second;
        lastBeat = point.first;
        cc (point.first, point.second);
    }
}

} // namespace

std::vector<PlayerEvent> KeysGenerator::generate (const KeysRequest& requestIn, const BandContext& contextIn)
{
    const auto request = normalised (requestIn);
    BandContext context = contextIn;
    context.normalise();

    if (! isKnownStyle (request.style))
    {
        if (const auto* card = ExemplaLibrary::shared().findStyle (
                "Keys", request.style, contextIn.pocket.beatsPerBar, contextIn.meterDenominator()))
            return renderExemplaKeys (*card, request, contextIn);
    }

    if (context.regionLengthBeats <= 1.0e-6 || context.chords.empty())
        return {};

    // W0-7: an N.C. span gets the chord tones of its neighbour so the voicing logic runs on a
    // real chord. No note is kept inside it (see BandContext::dropRestNotes). This runs before
    // the tonic fallback below so a region that starts on N.C. still gets real chord tones.
    context.fillNoChordSpans();

    if (! request.followChords && ! context.chords.empty())
    {
        auto tonic = context.chords.front();
        tonic.startBeat = 0.0;
        tonic.endBeat = context.regionLengthBeats;
        tonic.noChord = false; // not following the chords, so the region never rests
        context.chords = { tonic };
        context.hasNextChord = false;
    }

    // The chord after the region joins the spans, so last-bar pushes and fills lead into what
    // really comes next. No note is placed in it: the bar loop stops at the region end.
    if (request.followChords && context.hasNextChord)
        context.chords.push_back (context.nextChord);

    Engine engine (request, context);
    engine.computeVoicings();

    std::vector<PlayerEvent> lfoEvents;

    if (engine.lfoActive())
        lfoEvents = playerLfoEvents (context, engine.lfoSpec(), 0.0, context.regionLengthBeats);

    for (int bar = 0; bar < request.bars; ++bar)
    {
        if (bar * engine.beatsPerBar >= context.regionLengthBeats - 1.0e-6)
            break;

        engine.generateBar (bar);
    }

    engine.addPedal();

    if (! lfoEvents.empty())
        engine.applyLfoTargets (lfoEvents);

    auto result = std::move (engine.events);
    result.insert (result.end(), lfoEvents.begin(), lfoEvents.end());
    clipEventsToGroupBoundaries (result, context);
    context.dropRestNotes (result); // W0-7: the band rests in N.C. spans

    const double regionLen = context.regionLengthBeats;
    result.erase (std::remove_if (result.begin(), result.end(),
                                  [regionLen] (PlayerEvent& e)
                                  {
                                      if (e.isNote())
                                      {
                                          if (e.startBeats >= regionLen - 0.01)
                                              return true;
                                          e.lengthBeats = juce::jmin (juce::jmax (0.01, e.lengthBeats),
                                                                      juce::jmax (0.01, regionLen - e.startBeats));
                                      }
                                      else if (e.startBeats > regionLen - 0.005)
                                      {
                                          e.startBeats = juce::jmax (0.0, regionLen - 0.005);
                                      }
                                      return false;
                                  }),
                  result.end());

    std::stable_sort (result.begin(), result.end(), [] (const PlayerEvent& a, const PlayerEvent& b)
    {
        if (a.startBeats != b.startBeats)
            return a.startBeats < b.startBeats;

        const int ra = a.kind == PlayerEvent::Kind::controller ? 0 : 1;
        const int rb = b.kind == PlayerEvent::Kind::controller ? 0 : 1;

        if (ra != rb)
            return ra < rb;

        return a.pitch < b.pitch;
    });

    return result;
}

std::vector<std::vector<int>> KeysGenerator::voicingCandidatesForTest (const ChordSpan& chord,
                                                                       const juce::String& style,
                                                                       double extensions, int voices)
{
    const bool rootless = style == "jazzComp";
    const auto policy = voicingPolicyFor (chord, false);
    const auto candidates = buildCandidates (chord, policy, style, extensions, rootless, false,
                                             juce::jmax (2, voices), 64, false);
    std::vector<std::vector<int>> result;

    for (const auto& candidate : candidates)
        result.push_back (candidate.notes);

    return result;
}

} // namespace kantus
