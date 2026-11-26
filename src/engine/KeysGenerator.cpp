#include "engine/KeysGenerator.h"

#include <algorithm>
#include <array>
#include <cmath>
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
};

const std::array<KeysStyle, 11>& styles()
{
    static const std::array<KeysStyle, 11> table {{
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
          "O.T.3.T.O.T.O.T.", "................" }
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

    r.style = isKnownStyle (r.style) ? r.style : juce::String ("blockChords");
    r.bars = clampInt (r.bars, 1, 64);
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

    static const std::array<const char*, 5> leftStyles { "auto", "followRightHand", "sustainOnly",
                                                         "rootFifthOctave", "broken" };
    bool knownLeftStyle = false;

    for (const char* v : leftStyles)
        if (r.lhStyle == v)
            knownLeftStyle = true;

    if (! knownLeftStyle)
        r.lhStyle = "auto";

    if (r.rhMode != "commonTone" && r.rhMode != "fixedInversion")
        r.rhMode = "commonTone";

    return r;
}

KeysRequest KeysGenerator::defaultsForStyle (const juce::String& styleId)
{
    KeysRequest r;
    const auto id = isKnownStyle (styleId) ? styleId : juce::String ("blockChords");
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

    return normalised (r);
}

juce::StringArray KeysGenerator::styleIds()
{
    juce::StringArray ids;

    for (const auto& s : styles())
        ids.add (s.id);

    return ids;
}

juce::String KeysGenerator::styleDisplayName (const juce::String& styleId)
{
    return styleFor (styleId).name;
}

juce::String KeysGenerator::styleDescription (const juce::String& styleId)
{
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
    r.extensions = readDouble (value, "extensions", d.extensions);
    r.strum = readDouble (value, "strum", d.strum);
    r.sustainPedal = readInt (value, "sustainPedal", d.sustainPedal);
    r.followChords = readBool (value, "followChords", d.followChords);
    r.feel = readDouble (value, "feel", d.feel);
    r.humanize = readDouble (value, "humanize", d.humanize);
    r.seed = static_cast<juce::uint32> (static_cast<juce::int64> (readInt (value, "seed", static_cast<int> (d.seed))));
    r.channel = readInt (value, "channel", d.channel);
    r.lhStyle = readString (value, "lhStyle", d.lhStyle);
    r.rhMode = readString (value, "rhMode", d.rhMode);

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
    return styleId == "rhodesGroove" || styleId == "gospelSoul" || styleId == "jazzComp";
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
    std::vector<std::vector<int>> voicings;      // one per chord span, computed in chord order
    std::map<int, std::vector<double>> anticipations;  // chord index -> hits before its change voice it
    std::vector<PlayerEvent> events;

    Engine (const KeysRequest& r, const BandContext& c)
        : request (r),
          context (c),
          style (styleFor (r.style)),
          beatsPerBar (c.beatsPerBar()),
          stepsPerBar (juce::jmax (1, c.pocket.beatsPerBar) * 4),
          bpm (juce::jmax (20.0, c.pocket.bpm)),
          velocitySeed (players::stream (r.seed, players::tag ("velocity"))),
          timingSeed (players::stream (r.seed, players::tag ("timing"))),
          tierSeed (players::stream (r.seed, players::tag ("tier"))),
          fillSeed (players::stream (r.seed, players::tag ("fill"))),
          pedalSeed (players::stream (r.seed, players::tag ("pedal"))),
          variantAPick (players::unit (players::stream (r.seed, players::tag ("pattern")), players::tag ("variantA")) < 0.5 ? 0 : 1)
    {
    }

    Controls controlsForBar (int bar) const
    {
        const double start = bar * beatsPerBar;
        const double energy = context.energyAt (start + 0.01);
        double cx = clamp01 (request.complexity + (energy - 0.5) * 0.35);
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

    int rightVelocity (double ix, int step, std::uint32_t absBar, int adjust, int extra, int voiceIndex) const
    {
        const double base = 58.0 + 40.0 * ix + adjust + extra
                          + metricAccent (step) * (0.45 + 0.55 * request.dynamics);
        return finishVelocity (base, step, absBar, voiceIndex);
    }

    int leftVelocity (double ix, int step, std::uint32_t absBar, int voiceIndex) const
    {
        const double base = 58.0 + 40.0 * ix - 6.0
                          + metricAccent (step) * (0.45 + 0.55 * request.dynamics);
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
    int tierFor (double cx, int group) const;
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
};

} // namespace

//==============================================================================
namespace {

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
    std::vector<int> previous;

    for (std::size_t i = 0; i < context.chords.size(); ++i)
    {
        const auto& chord = context.chords[i];
        const int bar = context.barOf (chord.startBeat);
        const auto ctl = controlsForBar (bar);
        const bool rootless = request.style == "jazzComp"
                           || (request.style == "rhodesGroove" && context.bandHasBass);
        const bool aeolian = context.keyIsMinor && pcOf (chord.rootPc) == context.keyRootPc;
        const auto policy = voicingPolicyFor (chord, aeolian);
        const auto intervals = chooseIntervals (chord, policy, request.style, request.extensions, rootless,
                                                voiceCount (ctl.ix));
        const int target = request.rightPosition + static_cast<int> (std::lround ((ctl.ix - 0.5) * 6.0));

        // First voicing of the region and first voicing of each section-start bar: centre distance only,
        // so the register changes at the section boundary and voice leading resumes after it.
        const bool newSection = context.isSectionStartBar (bar)
                             && (i == 0 || context.barOf (context.chords[i - 1].startBeat) != bar);
        const bool centreOnly = previous.empty() || newSection;

        previous = chooseVoicing (intervals, chord.rootPc, target, previous, centreOnly, policy);
        enforceVoicingRules (previous, policy);
        voicings.push_back (previous);
    }
}

int Engine::tierFor (double cx, int group) const
{
    const double u = players::unit (tierSeed, static_cast<std::uint32_t> (group));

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
    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.pitch < b.pitch; });

    const int n = static_cast<int> (hits.size());
    const double humanize = request.humanize;
    const double regionLen = context.regionLengthBeats;
    double clusterOnset = -1.0;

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
                leadMs = -(4.0 + 8.0 * humanize);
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
                    const double newEnd = outBeat + juce::jmax (length, players::msToBeats (30.0, bpm));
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

        const int velocity = left ? leftVelocity (ix, step, absBar, hit.voiceIndex)
                                  : rightVelocity (ix, step, absBar, hit.adjust, extraVel, hit.voiceIndex);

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
    const bool pushed = pushable && changeSoon && writtenEnd > nextChange + 1.0e-6;
    const bool approach = ch == 'A' && changeSoon;

    const auto& source = (pushed || approach) ? voicingAt (nextIdx) : voicingAt (idx);
    const int n = static_cast<int> (source.size());

    if (n == 0)
        return;

    std::vector<Hit> hits;
    const char* articulation = "chord";

    if (digit)
    {
        const int vi = juce::jmin (ch - '0', n) - 1;
        hits.push_back ({ source[static_cast<std::size_t> (vi)], vi, vi == n - 1 ? 7 : (vi == 0 ? -1 : -3) });
        articulation = "voice";
    }
    else if (ch == 'T')
    {
        hits.push_back ({ source.back(), n - 1, 7 });
        articulation = "voice";
    }
    else if (ch == 'O')
    {
        hits.push_back ({ source.back(), n - 1, 7 });
        hits.push_back ({ source.back() - 12, n, -3 });
        articulation = "voice";
    }
    else
    {
        const int shift = approach ? 1 : 0;

        for (int i = 0; i < n; ++i)
            hits.push_back ({ source[static_cast<std::size_t> (i)] + shift, i,
                              i == n - 1 ? 7 : (i == 0 ? -1 : -3) });

        articulation = stab ? "stab" : (approach ? "approach" : "chord");
    }

    if (pushed)
        articulation = "push";

    const double length = stab ? juce::jmin (writtenLen, 0.6 * 0.25) : writtenLen * style.lengthScale;
    const int extraVel = (stab ? 4 : 0) + (sectionBump ? 8 : 0);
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
    return c == 'R' || c == 'O' || c == 'F' || c == 'S' || c == '5' || c == '8';
}

std::string mapLeftCell (const std::string& cell, char to)
{
    std::string out = cell;

    for (auto& c : out)
        if (isLeftHitChar (c))
            c = to;

    return out;
}

} // namespace

namespace {

/** Left hand rules shared by every left hand cell. Index 0 is the root when hasRoot is set.
    The root is the lowest note and may sit below 28 only if the anchor already did. Other notes stay in
    28..60 and below the right hand (low is the lowest sounding right hand note, or -1). No pitch repeats,
    no two notes are closer than 3 semitones, and a pair whose lower note is below 52 (E3) is at least
    7 semitones apart: the upper note moves up an octave when that fits, else it is dropped. */
void finishLeft (std::vector<int>& pitches, int low, bool hasRoot)
{
    std::vector<int> kept;

    for (std::size_t i = 0; i < pitches.size(); ++i)
    {
        const int p = pitches[i];
        const bool isRoot = hasRoot && i == 0;

        if (! isRoot && (p < 28 || p > 60))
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
    std::vector<int> pitches;

    if (rootlessShell)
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
            case 'S': pitches = { anchor, anchor + (seventh >= 0 ? seventh : (third == 3 ? 15 : 16)) }; break;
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

    // Only R, O, F and S start from the root; 5 and 8 are a single upper note and get the same limits.
    finishLeft (pitches, low, ! rootlessShell && ch != '5' && ch != '8');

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
            hits.push_back ({ source[static_cast<std::size_t> (i)], i, i == n - 1 ? 7 : (i == 0 ? -1 : -3) });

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
        hits.push_back ({ current[static_cast<std::size_t> (i)], i, i == n - 1 ? 7 : (i == 0 ? -1 : -3) });

    emitNotes (hits, fillBeat, 0.45, "fill", fillStartStep, absBar, ix, 0, false, false, idx);

    const int lastOff = ((stepsPerBar - 2) / 4) * 4 + 2;

    if (lastOff > fillStartStep && lastOff < stepsPerBar)
    {
        const auto& next = voicingAt (juce::jmin (idx + 1, last));
        const int m = static_cast<int> (next.size());
        std::vector<Hit> approach;

        for (int i = 0; i < m; ++i)
            approach.push_back ({ next[static_cast<std::size_t> (i)] + 1, i, i == m - 1 ? 7 : (i == 0 ? -1 : -3) });

        emitNotes (approach, bs + lastOff * 0.25, 0.45, "approach", lastOff, absBar, ix, 0, false, false,
                   idx < last ? idx + 1 : -1);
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

    std::string rhCell;
    std::string lhCell;

    if (turnBar)
    {
        rhCell = style.turnRh;
        lhCell = style.turnLh;
    }
    else
    {
        const auto pair = tierCell (tierFor (ctl.cx, group), group % 2 == 0);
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

    const bool fillBar = turnBar && request.style != "synthPad" && request.fills > 0.15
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

        const char ch = rhCell[static_cast<std::size_t> (s % 16)];

        if (! isRightHitChar (ch))
            continue;

        int sustain = 0;

        while (s + 1 + sustain < stepsPerBar && rhCell[static_cast<std::size_t> ((s + 1 + sustain) % 16)] == '-')
            ++sustain;

        double writtenLen = (1 + sustain) * 0.25;

        if (fillBar)
            writtenLen = juce::jmin (writtenLen, fillStartBeat - beat);

        rightHit (ch, beat, writtenLen, s, absBar, ctl.ix, firstHit && sectionStart);
        firstHit = false;
    }

    if (fillBar)
    {
        if (request.style == "balladPiano" || request.style == "brokenChords" || request.style == "gospelSoul")
            fillRun (bs, absBar, ctl.ix, fillStartStep, grid);
        else if (request.style == "blockChords" || request.style == "popStabs" || request.style == "funkClav"
                 || request.style == "reggaeSkank" || request.style == "latinMontuno")
            fillPushes (bs, absBar, ctl.ix, fillStartStep);
        else if (request.style == "rhodesGroove" || request.style == "jazzComp")
            fillApproach (bs, absBar, ctl.ix, fillStartStep);
    }

    for (int s = 0; s < stepsPerBar; ++s)
    {
        const double beat = bs + s * 0.25;

        if (beat >= regionLen - 1.0e-9)
            break;

        const char ch = lhCell[static_cast<std::size_t> (s % 16)];

        if (! isLeftHitChar (ch))
            continue;

        int sustain = 0;

        while (s + 1 + sustain < stepsPerBar && lhCell[static_cast<std::size_t> ((s + 1 + sustain) % 16)] == '-')
            ++sustain;

        leftHit (ch, beat, (1 + sustain) * 0.25, s, absBar, ctl.ix, rootlessShell);
    }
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

    if (context.regionLengthBeats <= 1.0e-6 || context.chords.empty())
        return {};

    // The chord after the region joins the spans, so last-bar pushes and fills lead into what
    // really comes next. No note is placed in it: the bar loop stops at the region end.
    if (request.followChords && context.hasNextChord)
        context.chords.push_back (context.nextChord);

    Engine engine (request, context);
    engine.computeVoicings();

    for (int bar = 0; bar < request.bars; ++bar)
    {
        if (bar * engine.beatsPerBar >= context.regionLengthBeats - 1.0e-6)
            break;

        engine.generateBar (bar);
    }

    engine.addPedal();

    auto result = std::move (engine.events);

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

} // namespace kantus
