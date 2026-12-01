#include "engine/SynthPlayerGenerator.h"

#include "engine/ExemplaLibrary.h"
#include "engine/ExemplaMelodicRenderer.h"
#include "engine/PlayerLfo.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

namespace kantus {

namespace {

//==============================================================================
// Style catalogue.

struct SynthStyle
{
    const char* id;
    const char* name;
    const char* description;
    int gm;
    int rate;
    double gate;
    int octaveRange;
    int baseNote;
    const char* pattern;
    const char* accentPattern;
    bool lfo;
    PlayerLfoShape lfoShape;
    PlayerLfoSync lfoSync;
    int lfoDepth;
    double lfoRate;
    double lfoVelocity;
    double lfoLength;
};

const std::vector<SynthStyle>& styles()
{
    // UNVERIFIED tuning: the LFO depths, rates, velocity targets and the style registers below
    // are starting points, not measured values. Tune by ear with an Owner listening pass.
    static const std::vector<SynthStyle> table {
        { "arpUp", "Arp Up", "Chord tone arpeggio climbing from the root through the octaves.",
          81, 4, 0.5, 2, 60, "xxxxxxxxxxxxxxxx", "x..x..x..x..x..x",
          true, PlayerLfoShape::sine, PlayerLfoSync::beats, 18, 0.5, 0.0, 0.0 },
        { "arpDown", "Arp Down", "Chord tone arpeggio falling from the top octave to the root.",
          81, 4, 0.5, 2, 72, "xxxxxxxxxxxxxxxx", "x..x..x..x..x..x",
          true, PlayerLfoShape::sine, PlayerLfoSync::beats, 18, 0.5, 0.0, 0.0 },
        { "arpUpDown", "Arp Up Down", "Chord tone arpeggio that climbs and turns back down.",
          81, 4, 0.5, 2, 60, "xxxxxxxxxxxxxxxx", "x..x..x..x..x..x",
          true, PlayerLfoShape::sine, PlayerLfoSync::beats, 18, 0.5, 0.0, 0.0 },
        { "arpRandom", "Arp Random", "Chord tone arpeggio that picks its next tone at random.",
          81, 4, 0.5, 2, 60, "xxxxxxxxxxxxxxxx", "x..x..x..x..x..x",
          true, PlayerLfoShape::sine, PlayerLfoSync::beats, 18, 0.5, 0.0, 0.0 },
        { "sequencedBass", "Sequenced Bass", "A root, fifth and octave bass sequence on the sixteenths.",
          38, 4, 0.9, 1, 36, "R..R..F..R..O...", "x...x...x...x...",
          true, PlayerLfoShape::sine, PlayerLfoSync::beats, 12, 0.5, 0.0, 0.0 },
        { "pump", "Pump", "Eighth note root and octave pump stabs for house and garage.",
          89, 2, 0.6, 2, 48, "RORORORORORORORO", "x.x.x.x.x.x.x.x.",
          true, PlayerLfoShape::sine, PlayerLfoSync::beats, 25, 0.25, 6.0, 0.0 },
        { "padPulses", "Pad Pulses", "Sustained chord pulses on every beat, wide and still.",
          89, 1, 0.9, 1, 60, "C---C---C---C---", "x...x...x...x...",
          true, PlayerLfoShape::sine, PlayerLfoSync::region, 15, 1.0, 0.0, 0.2 }
    };

    return table;
}

const SynthStyle& styleFor (const juce::String& styleId)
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
// Small helpers.

double clamp01 (double v) noexcept { return juce::jlimit (0.0, 1.0, v); }

int clampInt (int v, int lo, int hi) noexcept { return juce::jlimit (lo, hi, v); }

int pcOf (int value) noexcept
{
    return ((value % 12) + 12) % 12;
}

/** The pitch of a pitch class nearest a target note. */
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

/** The root of a chord near a register anchor. */
int rootNear (int pc, int base) noexcept
{
    int root = base + pcOf (pc) - pcOf (base);

    if (root < base - 6)
        root += 12;

    return root;
}

std::vector<int> chordIntervalsOf (const ChordSpan& chord)
{
    if (! chord.intervals.empty())
        return chord.intervals;

    return { 0, 4, 7 };
}

/** Every chord tone from base over octaves octaves, sorted and unique. */
std::vector<int> arpTonesOf (const ChordSpan& chord, int base, int octaves)
{
    const int root = rootNear (chord.rootPc, base);
    std::vector<int> tones;

    for (int k = 0; k < juce::jmax (1, octaves); ++k)
        for (int interval : chordIntervalsOf (chord))
        {
            const int pitch = root + k * 12 + interval;

            if (pitch >= 24 && pitch <= 100)
                tones.push_back (pitch);
        }

    std::sort (tones.begin(), tones.end());
    tones.erase (std::unique (tones.begin(), tones.end()), tones.end());
    return tones;
}

/** A four note or less chord voicing around base for the pad and landing clusters. */
std::vector<int> padVoicingOf (const ChordSpan& chord, int base)
{
    const int root = rootNear (chord.rootPc, base);
    std::vector<int> notes;

    for (int interval : chordIntervalsOf (chord))
        notes.push_back (juce::jlimit (24, 100, root + interval));

    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());

    if (notes.size() > 4)
        notes.resize (4);

    return notes;
}

/** C3-04: the scale tone one step above a pitch, used by the melody variation. */
int nextScaleTone (int pitch, int root, bool minor)
{
    static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int naturalMinor[] = { 0, 2, 3, 5, 7, 8, 10 };
    const auto& scale = minor ? naturalMinor : major;
    const int relative = pcOf (pitch - root);
    int index = 0;

    for (int i = 0; i < 7; ++i)
        if (scale[i] == relative)
            index = i;

    const int upRel = scale[(index + 1) % 7];
    int step = pcOf (upRel - relative);

    if (step <= 0)
        step += 12;

    if (pitch + step > 100)
    {
        const int downRel = scale[(index + 6) % 7];
        step = -pcOf (relative - downRel);

        if (step >= 0)
            step -= 12;
    }

    return pitch + step;
}

//==============================================================================
// Recipe serialisation. Synth Player is not registered in PlayerController yet, so this
// generator owns the whole recipe shape. The registration is an integration request.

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

    if (value.isString())
    {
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

//==============================================================================
SynthPlayerRequest SynthPlayerGenerator::normalised (const SynthPlayerRequest& request)
{
    SynthPlayerRequest r = request;

    const bool validStyle = isKnownStyle (r.style) || ExemplaLibrary::shared().hasStyle ("Synth", r.style);
    r.style = validStyle ? r.style : juce::String ("arpUp");
    r.bars = clampInt (r.bars, 1, kMaxPlayerBars);

    if (r.rate != 1 && r.rate != 2 && r.rate != 4 && r.rate != 8)
        r.rate = 4;

    r.gate = juce::jlimit (0.05, 1.5, r.gate);
    r.octaveRange = clampInt (r.octaveRange, 1, 4);
    r.phraseLength = clampInt (r.phraseLength, 1, 8);
    r.rhythmVariation = clamp01 (r.rhythmVariation);
    r.octaveVariation = clamp01 (r.octaveVariation);
    r.melodyVariation = clamp01 (r.melodyVariation);
    r.slideTime = juce::jlimit (0.0, 1.0, r.slideTime);
    r.complexity = clamp01 (r.complexity);
    r.intensity = clamp01 (r.intensity);
    r.humanize = clamp01 (r.humanize);
    r.channel = clampInt (r.channel, 1, 16);

    if (r.accentPattern.length() > 32)
        r.accentPattern = r.accentPattern.substring (0, 32);

    static const juce::StringArray lfoShapes { "auto", "sine", "triangle", "saw", "square", "random" };

    if (! lfoShapes.contains (r.lfoShape))
        r.lfoShape = "auto";

    static const juce::StringArray lfoSyncs { "auto", "region", "chord", "beats", "free", "random" };

    if (! lfoSyncs.contains (r.lfoSync))
        r.lfoSync = "auto";

    r.lfoRate = juce::jlimit (0.0, 16.0, r.lfoRate);
    r.lfoDepth = r.lfoDepth < 0 ? -1 : juce::jlimit (0, 127, r.lfoDepth);
    r.lfoController = juce::jlimit (0, 127, r.lfoController);
    r.lfoVelocity = r.lfoVelocity < 0.0 ? -1.0 : juce::jlimit (0.0, 63.0, r.lfoVelocity);
    r.lfoLength = r.lfoLength < 0.0 ? -1.0 : juce::jlimit (0.0, 1.0, r.lfoLength);

    return r;
}

SynthPlayerRequest SynthPlayerGenerator::defaultsForStyle (const juce::String& styleId)
{
    SynthPlayerRequest r;
    const bool valid = isKnownStyle (styleId) || ExemplaLibrary::shared().hasStyle ("Synth", styleId);
    const auto id = valid ? styleId : juce::String ("arpUp");
    const auto& s = styleFor (id);

    r.style = id;
    r.rate = s.rate;
    r.gate = s.gate;
    r.octaveRange = s.octaveRange;
    r.accentPattern = s.accentPattern;

    if (id == "padPulses")
    {
        r.phraseLength = 4;
        r.gate = 0.9;
    }

    if (id == "pump")
    {
        r.phraseLength = 2;
        r.rhythmVariation = 0.05;
    }

    return normalised (r);
}

juce::StringArray SynthPlayerGenerator::styleIds()
{
    juce::StringArray ids;

    for (const auto& s : styles())
        ids.add (s.id);

    return ids;
}

juce::String SynthPlayerGenerator::styleDisplayName (const juce::String& styleId)
{
    if (! isKnownStyle (styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle ("Synth", styleId))
            return card->style;

    return styleFor (styleId).name;
}

juce::String SynthPlayerGenerator::styleDescription (const juce::String& styleId)
{
    if (! isKnownStyle (styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle ("Synth", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;

    return styleFor (styleId).description;
}

int SynthPlayerGenerator::gmProgramForStyle (const juce::String& styleId)
{
    return styleFor (styleId).gm;
}

juce::var SynthPlayerGenerator::requestToVar (const SynthPlayerRequest& request)
{
    const auto r = normalised (request);
    auto* o = new juce::DynamicObject();
    o->setProperty ("style", r.style);
    o->setProperty ("bars", r.bars);
    o->setProperty ("rate", r.rate);
    o->setProperty ("gate", r.gate);
    o->setProperty ("octaveRange", r.octaveRange);
    o->setProperty ("accentPattern", r.accentPattern);
    o->setProperty ("phraseLength", r.phraseLength);
    o->setProperty ("rhythmVariation", r.rhythmVariation);
    o->setProperty ("octaveVariation", r.octaveVariation);
    o->setProperty ("melodyVariation", r.melodyVariation);
    o->setProperty ("slideTime", r.slideTime);
    o->setProperty ("legato", r.legato);
    o->setProperty ("lfoEnabled", r.synthLfo);
    o->setProperty ("lfoShape", r.lfoShape);
    o->setProperty ("lfoSync", r.lfoSync);
    o->setProperty ("lfoRate", r.lfoRate);
    o->setProperty ("lfoDepth", r.lfoDepth);
    o->setProperty ("lfoController", r.lfoController);
    o->setProperty ("lfoVelocity", r.lfoVelocity);
    o->setProperty ("lfoLength", r.lfoLength);
    o->setProperty ("complexity", r.complexity);
    o->setProperty ("intensity", r.intensity);
    o->setProperty ("humanize", r.humanize);
    o->setProperty ("seed", static_cast<juce::int64> (r.seed));
    o->setProperty ("channel", r.channel);
    return juce::var (o);
}

SynthPlayerRequest SynthPlayerGenerator::requestFromVar (const juce::var& value)
{
    SynthPlayerRequest d;

    if (! value.isObject())
        return normalised (d);

    SynthPlayerRequest r;
    r.style = readString (value, "style", d.style);
    r.bars = readInt (value, "bars", d.bars);
    r.rate = readInt (value, "rate", d.rate);
    r.gate = readDouble (value, "gate", d.gate);
    r.octaveRange = readInt (value, "octaveRange", d.octaveRange);
    r.accentPattern = readString (value, "accentPattern", d.accentPattern);
    r.phraseLength = readInt (value, "phraseLength", d.phraseLength);
    r.rhythmVariation = readDouble (value, "rhythmVariation", d.rhythmVariation);
    r.octaveVariation = readDouble (value, "octaveVariation", d.octaveVariation);
    r.melodyVariation = readDouble (value, "melodyVariation", d.melodyVariation);
    r.slideTime = readDouble (value, "slideTime", d.slideTime);
    r.legato = readBool (value, "legato", d.legato);
    r.synthLfo = readBool (value, "lfoEnabled", d.synthLfo);
    r.lfoShape = readString (value, "lfoShape", d.lfoShape);
    r.lfoSync = readString (value, "lfoSync", d.lfoSync);
    r.lfoRate = readDouble (value, "lfoRate", d.lfoRate);
    r.lfoDepth = readInt (value, "lfoDepth", d.lfoDepth);
    r.lfoController = readInt (value, "lfoController", d.lfoController);
    r.lfoVelocity = readDouble (value, "lfoVelocity", d.lfoVelocity);
    r.lfoLength = readDouble (value, "lfoLength", d.lfoLength);
    r.complexity = readDouble (value, "complexity", d.complexity);
    r.intensity = readDouble (value, "intensity", d.intensity);
    r.humanize = readDouble (value, "humanize", d.humanize);
    r.seed = static_cast<juce::uint32> (readInt64 (value, "seed", static_cast<juce::int64> (d.seed)));
    r.channel = readInt (value, "channel", d.channel);
    return normalised (r);
}

//==============================================================================
namespace {

struct SynthEngine
{
    SynthPlayerRequest request;
    BandContext context;
    const SynthStyle& style;
    double beatsPerBar;
    int stepsPerBar;
    double stepBeats;
    std::uint32_t variationSeed;
    std::vector<PlayerEvent> events;
    int previousPitch = -1;

    SynthEngine (const SynthPlayerRequest& r, const BandContext& c)
        : request (r),
          context (c),
          style (styleFor (r.style)),
          beatsPerBar (c.beatsPerBar()),
          stepsPerBar (juce::jmax (1, static_cast<int> (std::lround (c.beatsPerBar() * r.rate)))),
          stepBeats (1.0 / static_cast<double> (juce::jmax (1, r.rate))),
          variationSeed (players::stream (r.seed, players::tag ("variation")))
    {
    }

    int absBarOf (int bar) const { return context.regionStartBar + bar; }

    bool barOwnedByAnotherPlayer (int bar) const
    {
        const auto& owners = context.decisions.fillOwner;

        if (bar < 0 || static_cast<std::size_t> (bar) >= owners.size())
            return false;

        const auto owner = owners[static_cast<std::size_t> (bar)];
        return owner == FillOwner::drums || owner == FillOwner::bass;
    }

    bool beatInFillSpan (double beat) const
    {
        for (const auto& span : context.decisions.fillSpans)
            if (beat >= span.startBeat - 1.0e-6 && beat < span.endBeat - 1.0e-6)
                return true;

        return false;
    }

    std::vector<double> landingBeatsInBar (int bar) const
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

    int accentForStep (int absStep) const
    {
        const auto& pattern = request.accentPattern.isNotEmpty() ? request.accentPattern
                                                                 : juce::String (style.accentPattern);

        if (pattern.isEmpty())
            return 0;

        const juce::juce_wchar c = pattern[absStep % pattern.length()];

        if (c >= '1' && c <= '9')
            return static_cast<int> (c - '0') * 3;

        if (c == 'x' || c == 'X')
            return 10;

        return 0;
    }

    int mapAccentForStep (int bar, int step) const
    {
        const auto& map = context.decisions.accentMap;

        if (map.empty())
            return 0;

        // The shared accent map is per sixteenth, indexed relative to the region start.
        const int sixteenthsPerBar = juce::jmax (1, static_cast<int> (std::lround (beatsPerBar * 4.0)));
        const int absSixteenth = bar * sixteenthsPerBar
                              + static_cast<int> (std::lround (step * stepBeats * 4.0));

        if (absSixteenth < 0 || static_cast<std::size_t> (absSixteenth) >= map.size())
            return 0;

        switch (map[static_cast<std::size_t> (absSixteenth)])
        {
            case 1: return 6;
            case 2: return 4;
            case 3: return 10;
            default: return 0;
        }
    }

    int velocityFor (int bar, int step, int absStep) const
    {
        const double base = 70.0 + 38.0 * request.intensity
                          + static_cast<double> (accentForStep (absStep))
                          + static_cast<double> (mapAccentForStep (bar, step))
                          + (step == 0 ? 6.0 : (step % juce::jmax (1, request.rate) == 0 ? 3.0 : 0.0));
        const double noise = std::round (players::normal (players::stream (request.seed, players::tag ("velocity")),
                                                         static_cast<std::uint32_t> (absBarOf (bar)),
                                                         static_cast<std::uint32_t> (step), 0u)
                                         * (1.0 + 3.0 * request.humanize));
        return juce::jlimit (1, 127, static_cast<int> (std::lround (base + noise)));
    }

    /** One step of the current style: the pitches it plays, empty for a rest. */
    std::vector<int> pitchesAt (int bar, int step, double beat, int absStep)
    {
        const auto& chord = context.chordAt (beat);
        const int patternIndex = absStep % 16;

        std::vector<int> pitches;

        if (request.style == "sequencedBass")
        {
            const auto& pattern = style.pattern;
            const char c = pattern[patternIndex % juce::jmax (1, static_cast<int> (std::strlen (pattern)))];

            if (c == '.')
                return pitches;

            const int root = rootNear (chord.anchorPc(), style.baseNote);

            if (c == 'F' || c == '5')
                pitches.push_back (juce::jlimit (24, 60, root + 7));
            else if (c == 'O')
                pitches.push_back (juce::jlimit (24, 60, root + 12));
            else
                pitches.push_back (juce::jlimit (24, 60, root));

            return pitches;
        }

        if (request.style == "pump")
        {
            const auto& pattern = style.pattern;
            const char c = pattern[patternIndex % juce::jmax (1, static_cast<int> (std::strlen (pattern)))];

            if (c == '.')
                return pitches;

            const int root = rootNear (chord.rootPc, style.baseNote);
            pitches.push_back (juce::jlimit (24, 100, c == 'O' ? root + 12 : root));
            return pitches;
        }

        if (request.style == "padPulses")
        {
            const auto& pattern = style.pattern;
            const char c = pattern[patternIndex % juce::jmax (1, static_cast<int> (std::strlen (pattern)))];

            if (c == '.' || c == '-')
                return pitches;

            return padVoicingOf (chord, style.baseNote);
        }

        const auto tones = arpTonesOf (chord, style.baseNote, request.octaveRange);

        if (tones.empty())
            return pitches;

        const int n = static_cast<int> (tones.size());
        int index = 0;

        if (request.style == "arpDown")
            index = n - 1 - (step % n);
        else if (request.style == "arpUpDown")
        {
            if (n <= 1)
                index = 0;
            else
            {
                const int cycle = 2 * n - 2;
                const int position = step % cycle;
                index = position < n ? position : cycle - position;
            }
        }
        else if (request.style == "arpRandom")
            index = juce::jlimit (0, n - 1,
                                  static_cast<int> (players::unit (request.seed,
                                                                   static_cast<std::uint32_t> (absBarOf (bar)),
                                                                   static_cast<std::uint32_t> (step),
                                                                   players::tag ("arp")) * static_cast<double> (n)));
        else
            index = step % n;

        pitches.push_back (tones[static_cast<std::size_t> (juce::jlimit (0, n - 1, index))]);
        return pitches;
    }

    void addPitchBend (double start, int value)
    {
        PlayerEvent event;
        event.kind = PlayerEvent::Kind::pitchBend;
        event.startBeats = start;
        event.lengthBeats = 0.0;
        event.pitch = 0;
        event.velocity = 0;
        event.value = juce::jlimit (0, 16383, value);
        event.channel = request.channel;
        event.articulation = "slide";
        events.push_back (event);
    }

    void emitStep (int bar, int step, double beat, int absStep, std::vector<int> pitches)
    {
        if (pitches.empty() || beat >= context.regionLengthBeats - 1.0e-9)
            return;

        bool rhythm = false;
        bool octave = false;
        bool melody = false;
        const auto absBar = static_cast<std::uint32_t> (absBarOf (bar));
        const auto stepValue = static_cast<std::uint32_t> (step);

        if (request.rhythmVariation > 0.0)
            rhythm = players::unit (variationSeed, absBar, stepValue, players::tag ("varyRhythm"))
                     < request.rhythmVariation;

        if (request.octaveVariation > 0.0)
            octave = players::unit (variationSeed, absBar, stepValue, players::tag ("varyOctave"))
                     < request.octaveVariation;

        if (request.melodyVariation > 0.0)
            melody = players::unit (variationSeed, absBar, stepValue, players::tag ("varyMelody"))
                     < request.melodyVariation;

        const int barSteps = juce::jmax (1, static_cast<int> (std::lround (beatsPerBar * 4.0)));
        const auto t16 = static_cast<std::int64_t> (absBarOf (bar)) * barSteps
                         + static_cast<std::int64_t> (std::llround (step * stepBeats * 4.0));
        const double extraMs = 0.5 * request.humanize * context.residualMs ("keys", t16);
        const double straightStart = beat + (rhythm ? stepBeats * 0.5 : 0.0);
        double start = juce::jmax (0.0, context.performedBeat (straightStart, extraMs, true));

        if (start >= context.regionLengthBeats - 1.0e-9)
            return;

        if (octave)
            for (auto& pitch : pitches)
                pitch = pitch + 12 <= 100 ? pitch + 12 : pitch - 12;

        if (melody && pitches.size() == 1)
            pitches.front() = nextScaleTone (pitches.front(), context.keyRootPc, context.keyIsMinor);

        double stepSpan = 1.0;
        if (request.style == "padPulses") {
            const int len = juce::jmax (1, static_cast<int> (std::strlen (style.pattern)));
            const int idx0 = absStep % len;
            int hold = 1;
            while (hold < len && style.pattern[(idx0 + hold) % len] == '-')
                ++hold;
            stepSpan = static_cast<double> (hold);
        }

        double length = stepBeats * stepSpan * request.gate;

        if (request.legato)
            length = stepBeats * stepSpan;

        const double regionLen = context.regionLengthBeats;
        const double maxNoteEnd = juce::jmax (0.0, regionLen - start);
        if (maxNoteEnd <= 0.01)
            return;

        length = juce::jmin (juce::jmax (0.01, length), maxNoteEnd);

        const int velocity = velocityFor (bar, step, absStep);
        juce::String articulation = style.id;

        if (rhythm) articulation << "|R";
        if (octave) articulation << "|O";
        if (melody) articulation << "|M";

        for (int pitch : pitches)
        {
            if (request.slideTime > 0.0 && previousPitch > 0 && pitches.size() == 1 && previousPitch != pitch)
            {
                const int delta = juce::jlimit (-2, 2, previousPitch - pitch);
                const double slideEnd = juce::jmin (start + request.slideTime,
                                                    juce::jmin (start + length, juce::jmax (start, regionLen - 0.005)));
                if (slideEnd > start + 1.0e-4)
                {
                    constexpr int kRampSteps = 6;
                    const int startBend = 8192 + delta * 4096;
                    addPitchBend (start, startBend);
                    for (int s = 1; s < kRampSteps; ++s)
                    {
                        const double frac = static_cast<double> (s) / static_cast<double> (kRampSteps);
                        const double at = start + (slideEnd - start) * frac;
                        const int val = startBend + static_cast<int> (std::lround ((8192 - startBend) * frac));
                        addPitchBend (at, val);
                    }
                    addPitchBend (slideEnd, 8192);
                }
            }

            PlayerEvent event;
            event.kind = PlayerEvent::Kind::note;
            event.pitch = juce::jlimit (0, 127, pitch);
            event.startBeats = start;
            event.lengthBeats = length;
            event.velocity = velocity;
            event.value = 0;
            event.channel = request.channel;
            event.articulation = articulation;
            events.push_back (event);
            previousPitch = pitch;
        }
    }

    void pushSectionChords (int bar, std::size_t firstEvent)
    {
        const auto& pushes = context.decisions.pushIntoSection;

        if (pushes.empty())
            return;

        const double bs = bar * beatsPerBar;
        const double be = bs + beatsPerBar;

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

            events.erase (std::remove_if (events.begin() + static_cast<std::ptrdiff_t> (firstEvent),
                                          events.end(),
                                          [pushBeat] (const PlayerEvent& e)
                                          {
                                              return e.isNote() && e.articulation != "landing"
                                                  && std::abs (e.startBeats - pushBeat) <= 0.08;
                                          }),
                          events.end());

            const auto& chord = context.chordAt (landing + 0.01);
            const auto pitches = padVoicingOf (chord, style.baseNote);
            const double maxAvail = juce::jmax (0.0, context.regionLengthBeats - pushBeat);
            if (maxAvail < 0.01)
                continue;
            const double length = juce::jmin (0.4, maxAvail);

            for (int pitch : pitches)
            {
                PlayerEvent event;
                event.kind = PlayerEvent::Kind::note;
                event.pitch = juce::jlimit (0, 127, pitch);
                event.startBeats = pushBeat;
                event.lengthBeats = juce::jmin (maxAvail, juce::jmax (0.01, length));
                event.velocity = juce::jlimit (1, 127, velocityFor (bar, 0, 0) + 4);
                event.value = 0;
                event.channel = request.channel;
                event.articulation = "push";
                events.push_back (event);
            }
        }
    }

    void emitLandingChords (int bar)
    {
        const double bs = bar * beatsPerBar;

        for (double beat : landingBeatsInBar (bar))
        {
            const double maxAvail = juce::jmax (0.0, context.regionLengthBeats - beat);
            if (maxAvail < 0.01)
                continue;
            const auto& chord = context.chordAt (beat + 0.01);
            const auto pitches = padVoicingOf (chord, style.baseNote);

            for (int pitch : pitches)
            {
                PlayerEvent event;
                event.kind = PlayerEvent::Kind::note;
                event.pitch = juce::jlimit (0, 127, pitch);
                event.startBeats = beat;
                event.lengthBeats = juce::jmin (maxAvail, juce::jmax (0.01, juce::jmin (0.9, maxAvail)));
                event.velocity = juce::jlimit (1, 127, velocityFor (bar, 0, 0) + 10);
                event.value = 0;
                event.channel = request.channel;
                event.articulation = "landing";
                events.push_back (event);
            }
        }

        juce::ignoreUnused (bs);
    }

    /** I5: keep only the half bar anchors. */
    bool stepAllowedWhenSimplified (int step) const
    {
        const int half = juce::jmax (1, stepsPerBar / 2);
        return step % half == 0;
    }

    void followDrumVelocity (int bar, std::size_t firstEvent)
    {
        if (bar < 0)
            return;

        // N6: a bar with no drum level follows its section energy: every note of the bar moves by the energy offset.
        if (context.drumLevelAt (bar) <= 0.0)
        {
            const int offset = static_cast<int> (std::lround (context.energyVelocityOffset (bar)));

            for (auto k = firstEvent; k < events.size(); ++k)
                if (events[k].isNote())
                    events[k].velocity = juce::jlimit (1, 127, events[k].velocity + offset);

            return;
        }

        const double target = juce::jlimit (1.0, 127.0, context.drumLevelAt (bar));

        for (int pass = 0; pass < 4; ++pass)
        {
            double sum = 0.0;
            int count = 0;

            for (auto k = firstEvent; k < events.size(); ++k)
                if (events[k].isNote())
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
                if (events[k].isNote())
                    events[k].velocity = juce::jlimit (1, 127, events[k].velocity + delta);
        }
    }

    void generateBar (int bar)
    {
        const double bs = bar * beatsPerBar;
        const double regionLen = context.regionLengthBeats;
        const auto absBar = absBarOf (bar);
        const std::size_t firstEvent = events.size();
        const auto landings = landingBeatsInBar (bar);
        const bool simplified = barOwnedByAnotherPlayer (bar);

        for (int step = 0; step < stepsPerBar; ++step)
        {
            const double beat = bs + step * stepBeats;

            if (beat >= regionLen - 1.0e-9)
                break;

            if (beatInFillSpan (beat))
                continue;

            // complexity 0..1 thins non-downbeat subdivisions gracefully on sparser settings
            if (request.complexity < 0.48 && step > 0 && (step % juce::jmax (1, request.rate) != 0))
            {
                const double keepChance = juce::jlimit (0.15, 1.0, request.complexity / 0.48);
                if (players::unit (request.seed, static_cast<std::uint32_t> (absBar),
                                   static_cast<std::uint32_t> (step), players::tag ("cxThin")) >= keepChance)
                    continue;
            }

            bool isLanding = false;

            for (double landing : landings)
                if (std::abs (beat - landing) <= 1.0e-6)
                    isLanding = true;

            if (isLanding)
                continue;

            if (simplified && ! stepAllowedWhenSimplified (step))
                continue;

            emitStep (bar, step, beat, absBar * stepsPerBar + step,
                      pitchesAt (bar, step, beat, absBar * stepsPerBar + step));
        }

        emitLandingChords (bar);
        pushSectionChords (bar, firstEvent);
        followDrumVelocity (bar, firstEvent);
    }
};

/** C3-04: the style's LFO, with the request overrides on top. */
PlayerLfoSpec lfoSpecFor (const SynthPlayerRequest& request, const SynthStyle& style)
{
    PlayerLfoSpec spec;
    const juce::String shape = request.lfoShape != "auto" ? request.lfoShape : juce::String();
    const juce::String sync = request.lfoSync != "auto" ? request.lfoSync : juce::String();

    spec.shape = style.lfoShape;
    spec.sync = style.lfoSync;

    if (shape == "sine") spec.shape = PlayerLfoShape::sine;
    else if (shape == "triangle") spec.shape = PlayerLfoShape::triangle;
    else if (shape == "saw") spec.shape = PlayerLfoShape::saw;
    else if (shape == "square") spec.shape = PlayerLfoShape::square;
    else if (shape == "random") spec.shape = PlayerLfoShape::random;

    if (sync == "region") spec.sync = PlayerLfoSync::region;
    else if (sync == "chord") spec.sync = PlayerLfoSync::chord;
    else if (sync == "beats") spec.sync = PlayerLfoSync::beats;
    else if (sync == "free") spec.sync = PlayerLfoSync::free;
    else if (sync == "random") spec.sync = PlayerLfoSync::random;

    spec.controller = request.lfoController;
    spec.channel = request.channel;
    spec.centre = 64;
    spec.depth = request.lfoDepth >= 0 ? request.lfoDepth : style.lfoDepth;
    spec.rate = request.lfoRate > 0.0 ? request.lfoRate : style.lfoRate;
    spec.seed = players::stream (request.seed, players::tag ("lfo"));
    return spec;
}

} // namespace

std::vector<PlayerEvent> SynthPlayerGenerator::generate (const SynthPlayerRequest& requestIn,
                                                         const BandContext& contextIn)
{
    const auto request = normalised (requestIn);
    BandContext context = contextIn;
    context.normalise();

    if (! isKnownStyle (request.style))
    {
        if (const auto* card = ExemplaLibrary::shared().findStyle (
                "Synth", request.style, contextIn.pocket.beatsPerBar, contextIn.meterDenominator()))
            return renderExemplaSynth (*card, request, contextIn);
    }

    if (context.regionLengthBeats <= 1.0e-6 || context.chords.empty())
        return {};

    const bool lfoActive = request.synthLfo && styleFor (request.style).lfo;
    std::vector<PlayerEvent> lfoEvents;

    if (lfoActive)
        lfoEvents = playerLfoEvents (context, lfoSpecFor (request, styleFor (request.style)), 0.0,
                                     context.regionLengthBeats);

    SynthEngine engine (request, context);

    for (int bar = 0; bar < request.bars; ++bar)
    {
        if (bar * engine.beatsPerBar >= context.regionLengthBeats - 1.0e-6)
            break;

        engine.generateBar (bar);
    }

    // The style's velocity and length targets follow the same curve as the controller.
    const auto& style = styleFor (request.style);
    const double velocityTarget = request.lfoVelocity >= 0.0 ? request.lfoVelocity : style.lfoVelocity;
    const double lengthTarget = request.lfoLength >= 0.0 ? request.lfoLength : style.lfoLength;

    if (! lfoEvents.empty() && (velocityTarget > 0.0 || lengthTarget > 0.0))
        for (auto& e : engine.events)
        {
            if (! e.isNote())
                continue;

            int value = 64;

            for (const auto& cc : lfoEvents)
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

                if (std::abs (target - e.lengthBeats) >= 0.03125)
                    e.lengthBeats = juce::jmin (juce::jmax (0.03, target),
                                                juce::jmax (0.03, context.regionLengthBeats - e.startBeats));
            }
        }

    auto result = std::move (engine.events);
    result.insert (result.end(), lfoEvents.begin(), lfoEvents.end());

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
