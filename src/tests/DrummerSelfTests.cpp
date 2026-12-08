#include "tests/DrummerSelfTests.h"

#include "engine/BandContext.h"
#include "engine/BandContextBuilder.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrumMap.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/GrooveStats.h"
#include "engine/MarkerController.h"
#include "engine/PlayerController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/StrongBeats.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <map>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

DrummerRequest baseRequest()
{
    DrummerRequest request;
    request.style = "rock";
    request.bars = 4;
    request.beatsPerBar = 4;
    request.bpm = 120.0;
    request.complexity = 0.6;
    request.intensity = 0.55;
    request.ghostAmount = 0.7;
    request.dynamics = 0.85;
    request.feel = 0.0;
    request.humanize = 0.25;
    request.swing = 0.0;
    request.fills = 0.0;
    request.seed = 4242;
    return request;
}

std::vector<DrumNote> notesForPitch (const std::vector<DrumNote>& notes, int pitch)
{
    std::vector<DrumNote> result;

    for (const auto& note : notes)
        if (note.pitch == pitch)
            result.push_back (note);

    return result;
}

std::vector<DrumNote> snareNotes (const std::vector<DrumNote>& notes, const juce::String& articulation)
{
    std::vector<DrumNote> result;

    for (const auto& note : notes)
        if (note.pitch == 38 && note.articulation == articulation)
            result.push_back (note);

    return result;
}

std::vector<double> velocitiesOf (const std::vector<DrumNote>& notes)
{
    std::vector<double> values;
    values.reserve (notes.size());

    for (const auto& note : notes)
        values.push_back (static_cast<double> (note.velocity));

    return values;
}

std::vector<double> startsOf (const std::vector<DrumNote>& notes)
{
    std::vector<double> values;
    values.reserve (notes.size());

    for (const auto& note : notes)
        values.push_back (note.startBeats);

    return values;
}

double mean (const std::vector<double>& values)
{
    if (values.empty())
        return 0.0;

    double sum = 0.0;

    for (double value : values)
        sum += value;

    return sum / static_cast<double> (values.size());
}

double standardDeviation (const std::vector<double>& values)
{
    if (values.size() < 2)
        return 0.0;

    const double m = mean (values);
    double sum = 0.0;

    for (double value : values)
        sum += (value - m) * (value - m);

    return std::sqrt (sum / static_cast<double> (values.size() - 1));
}

bool containsText (const juce::StringArray& strings, const juce::String& needle)
{
    for (const auto& string : strings)
        if (string.containsIgnoreCase (needle))
            return true;

    return false;
}

int countStartingBetween (const std::vector<DrumNote>& notes, double start, double end)
{
    int count = 0;

    for (const auto& note : notes)
        if (note.startBeats >= start - 1e-6 && note.startBeats < end - 1e-6)
            ++count;

    return count;
}

double meanOffsetFromGrid (const std::vector<DrumNote>& notes, double grid)
{
    std::vector<double> offsets;

    for (const auto& note : notes)
    {
        const double snapped = std::round (note.startBeats / grid) * grid;

        // Only notes that sit on this grid count; off-grid notes (an offbeat kick
        // snapped to a whole beat) would otherwise add a fixed half beat bias.
        if (std::abs (note.startBeats - snapped) > 0.1)
            continue;

        offsets.push_back (note.startBeats - snapped);
    }

    return mean (offsets);
}

// Independent copies of the documented canonical text and the FNV-1a 64 hash, so a
// change to field order, rounding or constants in the generator fails the test.
juce::String canonicalReference (const std::vector<DrumNote>& notes)
{
    juce::String text;

    for (const auto& note : notes)
    {
        const auto start = static_cast<juce::int64> (std::llround (note.startBeats * 100000.0));
        const auto length = static_cast<juce::int64> (std::llround (note.lengthBeats * 100000.0));

        text += juce::String (note.pitch) + "|"
              + juce::String (start) + "|"
              + juce::String (length) + "|"
              + juce::String (note.velocity) + "|"
              + juce::String (note.channel) + "|"
              + juce::String (note.muted ? 1 : 0) + "|"
              + note.articulation + "\n";
    }

    return text;
}

juce::String fnv1aHex (const juce::String& text)
{
    static constexpr char digits[] = "0123456789abcdef";

    const auto* bytes = reinterpret_cast<const unsigned char*> (text.toRawUTF8());
    const auto numBytes = text.getNumBytesAsUTF8();

    std::uint64_t hash = 14695981039346656037ULL;

    for (std::size_t i = 0; i < numBytes; ++i)
    {
        hash ^= static_cast<std::uint64_t> (bytes[i]);
        hash *= 1099511628211ULL;
    }

    juce::String hex;

    for (int shift = 60; shift >= 0; shift -= 4)
    {
        const auto digit = static_cast<int> ((hash >> shift) & 0xfu);
        hex += juce::String::charToString (static_cast<juce::juce_wchar> (digits[digit]));
    }

    return hex;
}

/** A plain var object, so a test can call the same public API the editor uses. */
juce::var testObject (std::initializer_list<std::pair<const char*, juce::var>> values)
{
    juce::DynamicObject::Ptr object (new juce::DynamicObject());

    for (const auto& value : values)
        object->setProperty (juce::Identifier (value.first), value.second);

    return juce::var (object.get());
}

juce::var propertyOf (const juce::var& object, const char* name, const juce::var& fallback = {})
{
    if (auto* dynamicObject = object.getDynamicObject())
        if (dynamicObject->hasProperty (juce::Identifier (name)))
            return dynamicObject->getProperty (juce::Identifier (name));

    return fallback;
}

/** The self-test suite runs without opening an audio device. */
class DrummerTestHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running application engine, or builds a headless one for a single Edit. */
class DrummerTestEditFixture
{
public:
    DrummerTestEditFixture()
    {
        auto engines = te::Engine::getEngines();

        if (! engines.isEmpty())
        {
            edit = te::Edit::createSingleTrackEdit (*engines.getFirst());
        }
        else
        {
            engine = std::make_unique<te::Engine> (juce::String ("KantusDrummerSelfTest"), nullptr,
                                                   std::make_unique<DrummerTestHeadlessBehaviour>());
            edit = te::Edit::createSingleTrackEdit (*engine);
        }
    }

    DrummerTestEditFixture (const DrummerTestEditFixture&) = delete;
    DrummerTestEditFixture& operator= (const DrummerTestEditFixture&) = delete;

    te::Edit& get() { return *edit; }

private:
    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<te::Edit> edit;
};

struct BakedNote
{
    int pitch = 0;
    double start = 0.0;
    double length = 0.0;
    int velocity = 0;
};

std::vector<BakedNote> bakedNotesOf (const te::MidiClip& clip)
{
    std::vector<BakedNote> notes;

    for (auto* note : clip.getSequence().getNotes())
        notes.push_back ({ note->getNoteNumber(), note->getStartBeat().inBeats(),
                           note->getLengthBeats().inBeats(), note->getVelocity() });

    return notes;
}

/** A stable hash of the baked note list, for the A3-10 undo comparison. */
juce::String bakedNotesHash (const te::MidiClip& clip)
{
    juce::String text;

    for (auto* note : clip.getSequence().getNotes())
        text += juce::String (note->getNoteNumber()) + "|"
              + juce::String (static_cast<juce::int64> (std::llround (note->getStartBeat().inBeats() * 100000.0))) + "|"
              + juce::String (static_cast<juce::int64> (std::llround (note->getLengthBeats().inBeats() * 100000.0))) + "|"
              + juce::String (note->getVelocity()) + "\n";

    return fnv1aHex (text);
}

/** The source tree's resources folder, found from the test working directory. */
juce::File sourceResourcesDir()
{
    auto dir = juce::File::getCurrentWorkingDirectory();

    for (int i = 0; i < 4; ++i)
    {
        const auto candidate = dir.getChildFile ("resources");

        if (candidate.isDirectory())
            return candidate;

        dir = dir.getParentDirectory();
    }

    return {};
}

/** A fixed band seed keeps the shared pocket drift out of a generator test. */
void pinBandSeed (te::Edit& edit, juce::int64 seed)
{
    auto brain = BandContextBuilder::bandBrain (edit, true, nullptr);
    brain.setProperty (juce::Identifier ("bandSeed"), seed, nullptr);
}

} // namespace

// 2H-A09: the rules engine wires Hat Openness, Follow Strength and Phrase Variation, keeps
// ghost velocities under the accent family, plays the Reggae one drop on beat 2, keeps the
// electronic style inside its tight timing, serialises the piece mask and reports fill spans
// in one pass.
void checkHardening (const CheckFn& check)
{
    // A one drop snare lands on beat 2, not beat 3.
    {
        auto request = baseRequest();
        request.style = "reggae";
        request.bars = 4;
        request.fills = 0.0;
        request.humanize = 0.0;
        int snares = 0;
        bool onTwo = true;

        for (const auto& note : DrummerGenerator::generate (request))
            if (note.pitch == 38 && note.articulation == "accent")
            {
                ++snares;
                const double inBar = note.startBeats - std::floor (note.startBeats / 4.0) * 4.0;

                if (std::abs (inBar - 2.0) > 0.06)
                    onTwo = false;
            }

        check ("Drummer_ReggaeOneDropLandsOnBeatTwo (" + juce::String (snares) + ")", onTwo && snares > 0);
    }

    // Hat Openness moves the open hat share.
    {
        auto open = baseRequest();
        open.style = "rock";
        open.bars = 8;
        open.fills = 0.0;
        open.hatOpenness = 1.0;
        open.seed = 5;
        auto shut = open;
        shut.hatOpenness = 0.0;

        auto openCount = [] (const std::vector<DrumNote>& notes)
        {
            int n = 0;

            for (const auto& note : notes)
                if (note.pitch == 46)
                    ++n;

            return n;
        };

        const int openHats = openCount (DrummerGenerator::generate (open));
        const int shutHats = openCount (DrummerGenerator::generate (shut));
        check ("Drummer_HatOpennessMovesTheOpenShare (" + juce::String (openHats) + " vs "
                   + juce::String (shutHats) + ")",
               shutHats == 0 && openHats > shutHats);
    }

    // Follow Strength gates the follow alignment.
    {
        BandContext context;
        context.regionLengthBeats = 8.0;
        context.pocket.bpm = 120.0;
        context.pocket.beatsPerBar = 4;
        context.pocket.humanize = 0.25;

        RhythmOnset onset;
        onset.beat = 3.5;
        onset.gridBeat = 3.5;
        onset.offsetMs = 0.0;
        onset.kick = 1.0f;
        onset.velocity = 100;
        context.followRhythm.push_back (onset);
        context.normalise();

        auto request = baseRequest();
        request.style = "rock";
        request.bars = 2;
        request.fills = 0.0;
        request.complexity = 0.5;
        auto quiet = request;
        quiet.followStrength = 0.0;

        auto kicksAtOnset = [&onset] (const std::vector<DrumNote>& notes)
        {
            int n = 0;

            for (const auto& note : notes)
                if (note.pitch == 36 && std::abs (note.startBeats - onset.gridBeat) < 0.03)
                    ++n;

            return n;
        };

        const int none = kicksAtOnset (DrummerGenerator::generate (quiet, context));
        const int full = kicksAtOnset (DrummerGenerator::generate (request, context));
        check ("Drummer_FollowStrengthGatesTheFollowOnsets (" + juce::String (none) + " vs "
                   + juce::String (full) + ")",
               none == 0 && full > 0);
    }

    // Phrase Variation changes the rules output.
    {
        auto plain = baseRequest();
        plain.style = "rock";
        plain.bars = 8;
        plain.fills = 0.0;
        plain.variation = 0.0;
        plain.seed = 6;
        plain.humanize = 0.0;
        auto varied = plain;
        varied.variation = 1.0;

        check ("Drummer_VariationChangesTheRulesPhrase",
               DrummerGenerator::notesToCanonicalText (DrummerGenerator::generate (plain))
                   != DrummerGenerator::notesToCanonicalText (DrummerGenerator::generate (varied)));
    }

    // Ghosts stay under the accent family at full intensity.
    {
        auto hot = baseRequest();
        hot.style = "funk";
        hot.bars = 8;
        hot.fills = 0.0;
        hot.intensity = 1.0;
        hot.ghostAmount = 0.8;
        hot.seed = 8;
        int loudestGhost = 0;

        for (const auto& note : DrummerGenerator::generate (hot))
            if (note.pitch == 38 && note.articulation == "ghost")
                loudestGhost = juce::jmax (loudestGhost, note.velocity);

        check ("Drummer_GhostsStayUnderFiftyAtFullIntensity (" + juce::String (loudestGhost) + ")",
               loudestGhost > 0 && loudestGhost < 50);
    }

    // The electronic style keeps its programmed timing tight at full humanize.
    {
        auto elec = baseRequest();
        elec.style = "electronic";
        elec.bars = 8;
        elec.fills = 0.0;
        elec.humanize = 1.0;
        elec.seed = 3;
        std::vector<double> deviations;
        const double msPerBeat = 60000.0 / elec.bpm;

        for (const auto& note : DrummerGenerator::generate (elec))
            if (note.pitch == 42)
            {
                const double grid = std::round (note.startBeats * 4.0) / 4.0;
                deviations.push_back ((note.startBeats - grid) * msPerBeat);
            }

        double lowest = 1.0e9;
        double highest = -1.0e9;
        double mean = 0.0;

        for (double deviation : deviations)
        {
            lowest = juce::jmin (lowest, deviation);
            highest = juce::jmax (highest, deviation);
            mean += deviation;
        }

        mean = deviations.empty() ? 0.0 : mean / static_cast<double> (deviations.size());
        double variance = 0.0;

        for (double deviation : deviations)
            variance += (deviation - mean) * (deviation - mean);

        variance = deviations.size() > 1 ? variance / static_cast<double> (deviations.size() - 1) : 0.0;
        const double spread = deviations.empty() ? 0.0 : highest - lowest;

        check ("Drummer_ElectronicTimingStaysTight (" + juce::String (spread, 2) + " ms spread, "
                   + juce::String (std::sqrt (variance), 2) + " ms sd)",
               deviations.size() >= 16 && spread <= 4.0 && std::sqrt (variance) <= 2.0);
    }

    // The piece mask survives the recipe round trip.
    {
        auto masked = baseRequest();
        masked.pieceMask = 0xffffffffu & ~(1u << static_cast<unsigned int> (DrumPiece::hatClosed));
        const auto parsed = DrummerGenerator::presetFromVar (DrummerGenerator::presetToVar (masked));

        check ("Drummer_PieceMaskSurvivesTheRecipe", parsed.pieceMask == masked.pieceMask);
    }

    // The fill span receipt is one pass, so 64 bars stay far under a millisecond.
    {
        std::vector<PlayerEvent> events;

        for (int bar = 0; bar < 64; ++bar)
        {
            PlayerEvent event;
            event.kind = PlayerEvent::Kind::note;
            event.pitch = 38;
            event.startBeats = bar * 4.0 + 3.0;
            event.lengthBeats = 0.25;
            event.articulation = "fill.descend";
            events.push_back (event);
        }

        const double started = juce::Time::getMillisecondCounterHiRes();
        const auto spans = PlayerController::fillSpansOfForTest (events, 4.0);
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - started;
        const int spanCount = spans.getArray() != nullptr ? spans.getArray()->size() : 0;

        check ("Drummer_FillSpansOfRunsInOnePass (" + juce::String (elapsedMs, 3) + " ms, "
                   + juce::String (spanCount) + " spans)",
               spanCount == 64 && elapsedMs < 1.0);
    }

    // 2H-A11: the non snare residual is clamped to +/-18 ms (UNVERIFIED limit).
    {
        BandContext context;
        context.pocket.humanize = 1.0;
        context.pocket.bandSeed = 4242;
        double worst = 0.0;

        for (std::int64_t t16 = 0; t16 < 4096; ++t16)
            worst = juce::jmax (worst, std::abs (context.residualMs ("kick", t16)));

        check ("Drummer_NonSnareResidualClamped (" + juce::String (worst, 1) + " ms)",
               worst <= 18.0 + 1.0e-9);
    }
}



// W0-1: pins what SP-1 and SP-3 (commits e68d0d3 and 0a910e7) claimed for the rules drummer, and
// the SP-2 swirly drum map. Only the check name reaches the log, so each name carries the numbers.
namespace {

double inBarBeat (double beat, double barLength)
{
    return beat - std::floor (beat / barLength + 1.0e-9) * barLength;
}

bool nearBeat (double a, double b, double tolerance = 0.02)
{
    return std::abs (a - b) <= tolerance;
}

std::vector<DrumNote> hitsOfPitch (const std::vector<DrumNote>& notes, int pitch)
{
    std::vector<DrumNote> result;

    for (const auto& note : notes)
        if (note.pitch == pitch)
            result.push_back (note);

    return result;
}

/** Distinct in-bar positions (in hundredths of a quarter beat) of the notes that pass the filter. */
template <typename Filter>
std::vector<double> distinctInBarPositions (const std::vector<DrumNote>& notes, double barLength, Filter keep)
{
    std::vector<double> positions;

    for (const auto& note : notes)
    {
        if (! keep (note))
            continue;

        const double position = std::round (inBarBeat (note.startBeats, barLength) * 100.0) / 100.0;

        if (std::none_of (positions.begin(), positions.end(), [position] (double p) { return nearBeat (p, position, 1.0e-6); }))
            positions.push_back (position);
    }

    std::sort (positions.begin(), positions.end());
    return positions;
}

juce::String positionsText (const std::vector<double>& positions)
{
    juce::StringArray parts;

    for (double p : positions)
        parts.add (juce::String (p, 2));

    return "{" + parts.joinIntoString (", ") + "}";
}

/** A native meter request: the legacy beatsPerBar is only read by the rules path, the meter comes from the context. */
DrummerRequest meterRequest (int bars, int numerator, double kickComplexity, std::uint32_t seed)
{
    DrummerRequest request;
    request.style = "rock";
    request.bars = bars;
    request.beatsPerBar = numerator;
    request.bpm = 120.0;
    request.complexity = 0.5;
    request.intensity = 0.55;
    request.ghostAmount = 0.5;
    request.dynamics = 0.7;
    request.feel = 0.0;
    request.humanize = 0.0;
    request.swing = 0.0;
    request.fills = 0.0;
    request.followStrength = 0.0;
    request.kickComplexity = kickComplexity;
    request.seed = seed;
    return request;
}

BandContext meterContext (int numerator, int denominator, int bars)
{
    BandContext context;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = numerator;
    context.pocket.beatUnit = 4.0 / static_cast<double> (denominator);
    context.pocket.humanize = 0.0;
    context.pocket.swing = 0.0;
    context.pocket.feel = 0.0;
    context.pocket.bandSeed = 4242;
    context.regionStartBar = 0;
    context.regionLengthBeats = static_cast<double> (bars) * context.beatsPerBar();
    return context;
}

// SP-3, after K1.5 and Neon 67 B. A followed onset carries a Follow kick only on a strong beat or a push
// (or, for a bass line at Lock 0.75 and up, on a sixteenth), never on the backbeat or inside a snare's
// window. The old SP3_1 and SP3_2 asked every followed onset for a kick, which the rule forbids.
struct FollowMeter
{
    int numerator;
    int denominator;
    const char* label;
};

constexpr FollowMeter kFollowMeters[] = { { 4, 4, "4/4" }, { 5, 4, "5/4" }, { 7, 8, "7/8" }, { 9, 8, "9/8" } };
constexpr std::uint32_t kFollowSeeds[] = { 11u, 23u, 37u };
constexpr int kFollowBars = 4;

DrummerRequest followRequest (const FollowMeter& meter, double lock, std::uint32_t seed)
{
    auto request = meterRequest (kFollowBars, meter.numerator, -1.0, seed);
    request.ghostAmount = 0.0; // only the placed backbeat snares, so the snare window is unambiguous
    request.followStrength = lock;
    return request;
}

/** The in-bar positions of the placed snares, read from a render with no Follow at all. */
std::vector<double> placedSnares (const FollowMeter& meter, double barLength)
{
    const auto context = meterContext (meter.numerator, meter.denominator, kFollowBars);
    const auto notes = DrummerGenerator::generate (followRequest (meter, 0.0, kFollowSeeds[0]), context);
    return distinctInBarPositions (hitsOfPitch (notes, 38), barLength, [] (const DrumNote&) { return true; });
}

bool withinSnareWindow (double position, const std::vector<double>& snares, double barLength)
{
    for (const double snare : snares)
        for (const double shift : { -barLength, 0.0, barLength })
            if (std::abs (position - (snare + shift)) <= strongbeats::kSnareWindowBeats + 1.0e-6)
                return true;

    return false;
}

/** Kicks at Lock 1.0 that the same request at Lock 0 does not have: the ones Follow added. */
std::vector<double> addedKicks (const std::vector<DrumNote>& locked, const std::vector<DrumNote>& free)
{
    std::vector<double> added;

    for (const auto& kick : locked)
        if (std::none_of (free.begin(), free.end(), [&kick] (const DrumNote& k) { return nearBeat (k.startBeats, kick.startBeats); }))
            added.push_back (kick.startBeats);

    return added;
}

struct FollowCounts
{
    int wanted = 0;      // eligible onsets
    int covered = 0;     // eligible onsets with a kick at Lock 1.0
    int forbidden = 0;   // added kicks on a backbeat, an interior non-push or inside a snare window
    int added = 0;
};

/** Renders one meter and role at Lock 0 and 1.0 with the given onsets, and counts against `eligible`. */
void countFollow (const FollowMeter& meter, FollowRole role, const std::vector<double>& onsets,
                  const std::vector<double>& eligible, const std::vector<double>& snares, FollowCounts& counts)
{
    const double barLength = meter.numerator * (4.0 / meter.denominator);
    auto context = meterContext (meter.numerator, meter.denominator, kFollowBars);
    context.followRole = role;

    for (int bar = 0; bar < kFollowBars; ++bar)
        for (const double p : onsets)
        {
            RhythmOnset onset;
            onset.beat = bar * barLength + p;
            onset.gridBeat = onset.beat;
            onset.velocity = 110;
            onset.kick = 1.0f;
            context.followRhythm.push_back (onset);
        }

    context.normalise();

    for (const auto seed : kFollowSeeds)
    {
        const auto locked = hitsOfPitch (DrummerGenerator::generate (followRequest (meter, 1.0, seed), context), 36);
        const auto free = hitsOfPitch (DrummerGenerator::generate (followRequest (meter, 0.0, seed), context), 36);

        for (int bar = 0; bar < kFollowBars; ++bar)
            for (const double p : eligible)
            {
                ++counts.wanted;
                if (std::any_of (locked.begin(), locked.end(), [&] (const DrumNote& k) { return nearBeat (k.startBeats, bar * barLength + p); }))
                    ++counts.covered;
            }

        for (const double beat : addedKicks (locked, free))
        {
            ++counts.added;
            const double inBar = inBarBeat (beat, barLength);
            const bool onEligible = std::any_of (eligible.begin(), eligible.end(), [inBar] (double p) { return nearBeat (p, inBar); });
            if (! onEligible || withinSnareWindow (inBar, snares, barLength))
                ++counts.forbidden;
        }
    }
}

/** Sixteenth positions of one bar, from 0.25 up to the bar's end. */
std::vector<double> sixteenthsOf (double barLength)
{
    std::vector<double> positions;
    for (double p = 0.25; p < barLength - 1.0e-6; p += 0.25)
        positions.push_back (p);
    return positions;
}

// Checks 1 and 3 (roles none, chords, drums): at Lock 1.0 every eligible strong beat or push gets a kick,
// and Follow adds none on the backbeat, on an interior non-push, or inside a snare's window.
void checkFollowEligibleKicks (const CheckFn& check)
{
    for (const auto& meter : kFollowMeters)
    {
        const double barLength = meter.numerator * (4.0 / meter.denominator);
        const auto snares = placedSnares (meter, barLength);
        const auto frame = meterContext (meter.numerator, meter.denominator, kFollowBars);
        const auto bar = strongbeats::barOf (frame, 0, barLength);

        std::vector<double> eligible;
        std::vector<double> interior;
        for (const double p : sixteenthsOf (barLength))
        {
            if (withinSnareWindow (p, snares, barLength))
                continue;
            if (strongbeats::isStrong (p, bar) || strongbeats::isPush (p, bar))
                eligible.push_back (p);
            else
                interior.push_back (p);
        }

        // The first and last eligible slots, one interior non-push, the snare itself and one sixteenth
        // inside its window.
        std::vector<double> chosen;
        if (! eligible.empty())
            chosen.push_back (eligible.front());
        if (eligible.size() > 1)
            chosen.push_back (eligible.back());

        std::vector<double> onsets = chosen;
        if (! interior.empty())
            onsets.push_back (interior[interior.size() / 2]);
        if (! snares.empty())
        {
            onsets.push_back (snares.front());
            if (snares.front() >= 0.25)
                onsets.push_back (snares.front() - 0.25);
        }

        FollowCounts counts;
        for (const auto role : { FollowRole::none, FollowRole::chords, FollowRole::drums })
            countFollow (meter, role, onsets, chosen, snares, counts);

        check (juce::String ("SP3_1 ") + meter.label + " Follow at Lock 1.0 kicks every eligible strong beat or push for roles "
                   "none, chords and drums (" + juce::String (counts.covered) + " of " + juce::String (counts.wanted)
                   + ", slots " + positionsText (chosen) + ", snares " + positionsText (snares) + ")",
               counts.wanted > 0 && counts.covered == counts.wanted);
        check (juce::String ("SP3_3 ") + meter.label + " Follow adds no kick on a backbeat, an interior non-push or inside "
                   "a snare window (" + juce::String (counts.forbidden) + " of " + juce::String (counts.added) + " added)",
               counts.forbidden == 0);
    }
}

// Check 2 (bass role): at Lock 1.0 every bass onset outside the snare windows gets a kick, sixteenths
// included, in 4/4, 5/4, 7/8 and 9/8; an onset inside a snare window gets none.
void checkFollowBassSixteenths (const CheckFn& check)
{
    for (const auto& meter : kFollowMeters)
    {
        const double barLength = meter.numerator * (4.0 / meter.denominator);
        const auto snares = placedSnares (meter, barLength);
        const auto frame = meterContext (meter.numerator, meter.denominator, kFollowBars);
        const auto bar = strongbeats::barOf (frame, 0, barLength);

        // Two interior sixteenths (neither strong nor a push, clear of every snare) and one inside a window.
        std::vector<double> interior;
        for (const double p : sixteenthsOf (barLength))
            if (! withinSnareWindow (p, snares, barLength) && ! strongbeats::isStrong (p, bar) && ! strongbeats::isPush (p, bar)
                && std::fmod (p, 0.5) > 0.1)
                interior.push_back (p);

        std::vector<double> chosen;
        if (! interior.empty())
            chosen.push_back (interior.front());
        if (interior.size() > 1)
            chosen.push_back (interior.back());

        std::vector<double> onsets = chosen;
        if (! snares.empty() && snares.front() >= 0.25)
            onsets.push_back (snares.front() - 0.25);

        FollowCounts counts;
        countFollow (meter, FollowRole::bass, onsets, chosen, snares, counts);

        check (juce::String ("SP3_2 ") + meter.label + " Follow at Lock 1.0 kicks every bass sixteenth clear of a snare ("
                   + juce::String (counts.covered) + " of " + juce::String (counts.wanted) + ", slots " + positionsText (chosen)
                   + "; " + juce::String (counts.forbidden) + " forbidden of " + juce::String (counts.added) + " added)",
               counts.wanted > 0 && counts.covered == counts.wanted && counts.forbidden == 0);
    }
}

// SP-3 #3: Hat Openness above 0.55 adds offbeat open hats, even for jazz (openHatChance 0),
// below 0.05 there are no open hats at all, and the 0.5 default is the shipped value.
void checkSp3HatOpenness (const CheckFn& check)
{
    auto openHatsOf = [] (const juce::String& style, double openness, std::uint32_t seed, int& offbeat)
    {
        auto request = baseRequest();
        request.style = style;
        request.bars = 8;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.hatOpenness = openness;
        request.seed = seed;
        int count = 0;
        offbeat = 0;

        for (const auto& note : hitsOfPitch (DrummerGenerator::generate (request), 46))
        {
            ++count;
            if (std::abs (inBarBeat (note.startBeats, 4.0) - std::floor (inBarBeat (note.startBeats, 4.0)) - 0.5) < 0.01)
                ++offbeat;
        }

        return count;
    };

    int rockOffbeatHigh = 0;
    int rockNone = 0;
    int rockDefault = 0;
    int rockHigh = 0;
    int jazzNone = 0;
    int jazzHigh = 0;
    int jazzDefault = 0;
    const std::uint32_t seeds[] = { 5u, 9u, 13u };

    for (auto seed : seeds)
    {
        int offbeat = 0;
        int ignored = 0;
        rockNone += openHatsOf ("rock", 0.0, seed, ignored);
        rockDefault += openHatsOf ("rock", 0.5, seed, ignored);
        rockHigh += openHatsOf ("rock", 0.9, seed, offbeat);
        rockOffbeatHigh += offbeat;
        jazzNone += openHatsOf ("jazz", 0.0, seed, ignored);
        jazzDefault += openHatsOf ("jazz", 0.5, seed, ignored);
        jazzHigh += openHatsOf ("jazz", 0.9, seed, ignored);
    }

    check ("SP3_3 hatOpenness 0.0 gives no open hats (rock " + juce::String (rockNone) + ", jazz "
               + juce::String (jazzNone) + ")",
           rockNone == 0 && jazzNone == 0);

    check ("SP3_3 hatOpenness 0.9 adds open hats above 0.5 (rock " + juce::String (rockDefault) + " to "
               + juce::String (rockHigh) + ")",
           rockHigh > rockDefault);

    check ("SP3_3 hatOpenness 0.9 open rock hats are all offbeat eighths (" + juce::String (rockOffbeatHigh)
               + " of " + juce::String (rockHigh) + ")",
           rockHigh > 0 && rockOffbeatHigh == rockHigh);

    check ("SP3_3 DrummerRequest default hatOpenness is the shipped 0.5 (" + juce::String (DrummerRequest().hatOpenness, 2) + ")",
           std::abs (DrummerRequest().hatOpenness - 0.5) < 1.0e-9);
}

// SP-3 #5: native 3/4, 6/8 and 12/8 skeletons. The kick complexity is set below 0.4 so the
// two-bar kick variation does not change the skeleton.
void checkSp3NativeSkeletons (const CheckFn& check)
{
    // 6/8: a bar of 3 quarter beats, kick on the bar, snare on the dotted half beat, eighth hats.
    {
        auto context = meterContext (6, 8, 4);
        context.normalise();
        const auto notes = DrummerGenerator::generate (meterRequest (4, 6, 0.3, 4242), context);
        const auto kicks = distinctInBarPositions (hitsOfPitch (notes, 36), 3.0, [] (const DrumNote&) { return true; });
        const auto snares = distinctInBarPositions (hitsOfPitch (notes, 38), 3.0,
                                                    [] (const DrumNote& n) { return n.articulation != "ghost"; });
        bool eighths = true;

        for (const auto& hat : hitsOfPitch (notes, 42))
            if (std::abs (inBarBeat (hat.startBeats, 3.0) * 2.0 - std::round (inBarBeat (hat.startBeats, 3.0) * 2.0)) > 1.0e-3)
                eighths = false;

        check ("SP3_5 6/8 kick on the bar only and snare on dotted beat 1.5 only (kicks "
                   + positionsText (kicks) + ", snares " + positionsText (snares) + ")",
               kicks.size() == 1 && nearBeat (kicks[0], 0.0, 1.0e-6)
                   && snares.size() == 1 && nearBeat (snares[0], 1.5, 1.0e-6));

        check ("SP3_5 6/8 closed hats sit on the eighth grid", eighths && ! hitsOfPitch (notes, 42).empty());
    }

    // 12/8: kicks on 0 and 3, backbeats on 1.5 and 4.5 (bar of 6 quarter beats).
    {
        auto context = meterContext (12, 8, 4);
        context.normalise();
        const auto notes = DrummerGenerator::generate (meterRequest (4, 12, 0.3, 4242), context);
        const auto kicks = distinctInBarPositions (hitsOfPitch (notes, 36), 6.0, [] (const DrumNote&) { return true; });
        const auto snares = distinctInBarPositions (hitsOfPitch (notes, 38), 6.0,
                                                    [] (const DrumNote& n) { return n.articulation != "ghost"; });

        check ("SP3_5 12/8 kicks on 0 and 3 and backbeats on 1.5 and 4.5 (kicks " + positionsText (kicks)
                   + ", snares " + positionsText (snares) + ")",
               kicks.size() == 2 && nearBeat (kicks[0], 0.0, 1.0e-6) && nearBeat (kicks[1], 3.0, 1.0e-6)
                   && snares.size() == 2 && nearBeat (snares[0], 1.5, 1.0e-6) && nearBeat (snares[1], 4.5, 1.0e-6));
    }

    // 3/4: kick on 1, snare on beat 2, and the two never share a time.
    {
        auto context = meterContext (3, 4, 4);
        context.normalise();
        const auto notes = DrummerGenerator::generate (meterRequest (4, 3, 0.3, 4242), context);
        const auto kicks = distinctInBarPositions (hitsOfPitch (notes, 36), 3.0, [] (const DrumNote&) { return true; });
        const auto snares = distinctInBarPositions (hitsOfPitch (notes, 38), 3.0,
                                                    [] (const DrumNote& n) { return n.articulation != "ghost"; });
        bool collide = false;

        for (const auto& kick : hitsOfPitch (notes, 36))
            for (const auto& snare : hitsOfPitch (notes, 38))
                if (nearBeat (kick.startBeats, snare.startBeats, 1.0e-3))
                    collide = true;

        check ("SP3_5 3/4 kick on beat 1 and snare on beat 2 without collision (kicks " + positionsText (kicks)
                   + ", snares " + positionsText (snares) + ", collide " + juce::String (collide ? 1 : 0) + ")",
               kicks.size() == 1 && nearBeat (kicks[0], 0.0, 1.0e-6)
                   && snares.size() == 1 && nearBeat (snares[0], 1.0, 1.0e-6) && ! collide);
    }
}

// SP-3 #6: trap hat rolls scale with half time and double time and never cross a bar line.
void checkSp3TrapRolls (const CheckFn& check)
{
    struct Mode
    {
        const char* label;
        bool halfTime;
        bool doubleTime;
        double barLength;   // output beats per groove bar
    };

    for (const auto& mode : { Mode { "normal", false, false, 4.0 }, Mode { "half time", true, false, 8.0 },
                              Mode { "double time", false, true, 2.0 } })
    {
        auto request = baseRequest();
        request.style = "trap";
        request.bars = 8;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.halfTime = mode.halfTime;
        request.doubleTime = mode.doubleTime;
        request.seed = 77;

        int rolls = 0;
        int crossing = 0;

        for (const auto& note : hitsOfPitch (DrummerGenerator::generate (request), 42))
        {
            if (note.articulation != "hat.roll")
                continue;

            ++rolls;
            const double barStart = std::floor (note.startBeats / mode.barLength + 1.0e-9) * mode.barLength;

            if (note.startBeats + note.lengthBeats > barStart + mode.barLength + 1.0e-6)
                ++crossing;
        }

        check (juce::String ("SP3_6 trap hat rolls stay inside a ") + mode.label + " bar (rolls "
                   + juce::String (rolls) + ", crossing a bar line " + juce::String (crossing) + ")",
               rolls > 0 && crossing == 0);
    }
}

// SP-3 #7: afrobeat and disco have dedicated profiles, and generating them does not fall back to rock.
void checkSp3DedicatedProfiles (const CheckFn& check)
{
    const bool dedicated = DrummerGenerator::hasDedicatedProfile ("afrobeat")
                           && DrummerGenerator::hasDedicatedProfile ("disco");
    check ("SP3_7 afrobeat and disco report a dedicated profile", dedicated);

    for (const char* style : { "afrobeat", "disco" })
    {
        auto request = baseRequest();
        request.style = style;
        request.bars = 4;
        request.fills = 0.0;
        request.humanize = 0.0;
        const auto notes = DrummerGenerator::generate (request);
        const auto info = DrummerGenerator::lastGenerationInfo();

        check (juce::String ("SP3_7 ") + style + " plays its own rules profile (profile '" + info.rulesProfile
                   + "', rock fallback " + juce::String (info.rockFallback ? 1 : 0) + ", notes "
                   + juce::String (static_cast<int> (notes.size())) + ")",
               ! notes.empty() && info.rulesProfile == style && ! info.rockFallback);
    }
}

// SP-3 #9: the piece mask runs before the crash and tom rule, so a muted tom never takes a
// hat or snare away, and humanize 0 keeps the systematic lean but strips the random jitter.
void checkSp3PieceMaskAndHumanize (const CheckFn& check)
{
    const auto gm = DrumMap::generalMidi();
    const int tomPitches[] = { gm.noteFor (DrumPiece::tomLow), gm.noteFor (DrumPiece::tomMid),
                               gm.noteFor (DrumPiece::tomHigh) };
    const std::uint32_t tomBits = (1u << static_cast<unsigned> (DrumPiece::tomLow))
                                  | (1u << static_cast<unsigned> (DrumPiece::tomMid))
                                  | (1u << static_cast<unsigned> (DrumPiece::tomHigh));
    const std::uint32_t seeds[] = { 3u, 17u, 29u, 41u, 59u, 73u };

    // Muting the toms must not change any other note. At HEAD the tom rule never removes a
    // hat or snare in these outputs, so this pins the invariant rather than the order of passes.
    int differingSeeds = 0;
    int tomsLeft = 0;
    int otherNotes = 0;

    for (auto seed : seeds)
    {
        auto plain = baseRequest();
        plain.style = "rock";
        plain.bars = 8;
        plain.fills = 0.7;
        plain.seed = seed;
        auto masked = plain;
        masked.pieceMask = 0xffffffffu & ~tomBits;

        const auto plainNotes = DrummerGenerator::generate (plain);
        const auto maskedNotes = DrummerGenerator::generate (masked);

        auto withoutToms = [&tomPitches] (const std::vector<DrumNote>& notes)
        {
            std::vector<std::pair<int, long long>> keys;

            for (const auto& note : notes)
            {
                if (std::find (std::begin (tomPitches), std::end (tomPitches), note.pitch) != std::end (tomPitches))
                    continue;

                keys.emplace_back (note.pitch, std::llround (note.startBeats * 100000.0));
            }

            std::sort (keys.begin(), keys.end());
            return keys;
        };

        const auto kept = withoutToms (plainNotes);
        const auto remaining = withoutToms (maskedNotes);
        otherNotes += static_cast<int> (kept.size());

        if (kept != remaining)
            ++differingSeeds;

        for (const auto& note : maskedNotes)
            if (std::find (std::begin (tomPitches), std::end (tomPitches), note.pitch) != std::end (tomPitches))
                ++tomsLeft;
    }

    check ("SP3_9 muting toms leaves every other note unchanged (" + juce::String (otherNotes) + " other notes, "
               + juce::String (differingSeeds) + " of " + juce::String (static_cast<int> (std::size (seeds)))
               + " seeds differ, toms left " + juce::String (tomsLeft) + ")",
           differingSeeds == 0 && tomsLeft == 0 && otherNotes > 0);

    // Humanize 0: a snare on a fixed in-bar position lands at the same time every bar, and the
    // ghost snares on off sixteenths keep the systematic lean (a non zero offset from the grid).
    auto humanized = baseRequest();
    humanized.style = "rock";
    humanized.bars = 8;
    humanized.fills = 0.0;
    humanized.humanize = 0.0;
    humanized.feel = 0.0;
    humanized.ghostAmount = 1.0;
    humanized.seed = 4242;

    // Spread: the widest gap between two snares on the same sixteenth of the bar, in milliseconds.
    // Lean: the largest offset of an off-beat snare from its sixteenth, in milliseconds (120 bpm).
    struct Timing
    {
        double spreadMs = 0.0;
        double leanMs = 0.0;
    };

    auto timingOf = [] (const std::vector<DrumNote>& notes)
    {
        // Offset of each snare from its nominal sixteenth, in ms, grouped by sixteenth index.
        std::map<int, std::pair<double, double>> range;   // sixteenth index, with the lowest and highest offset in beats
        Timing timing;

        for (const auto& note : notes)
        {
            if (note.pitch != 38)
                continue;

            const int index = static_cast<int> (std::llround (inBarBeat (note.startBeats, 4.0) * 4.0)) % 16;
            const double offset = note.startBeats - (std::floor (note.startBeats / 4.0 + 1.0e-9) * 4.0 + index / 4.0);
            auto found = range.find (index);

            if (found == range.end())
                range[index] = { offset, offset };
            else
            {
                found->second.first = std::min (found->second.first, offset);
                found->second.second = std::max (found->second.second, offset);
            }

            if (index % 4 != 0)
                timing.leanMs = std::max (timing.leanMs, std::abs (offset) * 500.0);
        }

        for (const auto& entry : range)
            timing.spreadMs = std::max (timing.spreadMs, (entry.second.second - entry.second.first) * 500.0);

        return timing;
    };

    const auto flat = timingOf (DrummerGenerator::generate (humanized));
    auto loose = humanized;
    loose.humanize = 0.5;
    const auto jittered = timingOf (DrummerGenerator::generate (loose));

    check ("SP3_9 humanize 0 repeats each snare position exactly (spread " + juce::String (flat.spreadMs, 4)
               + " ms at 0, " + juce::String (jittered.spreadMs, 1) + " ms at 0.5)",
           flat.spreadMs < 1.0e-3 && jittered.spreadMs > 1.0);

    check ("SP3_9 humanize 0 keeps the sixteenth lean on off-beat snares (lean " + juce::String (flat.leanMs, 2)
               + " ms)",
           flat.leanMs > 0.5);
}

// SP-2: the swirly drum map is registered by id, and resolves the General MIDI roles it names.
void checkSp2SwirlyMap (const CheckFn& check)
{
    const auto swirly = DrumMap::byId ("swirly");
    const auto ids = DrumMap::ids();

    check ("SP2_1 swirly is registered in ids() and byId() (" + swirly.getName() + ", kick "
               + juce::String (swirly.noteFor (DrumPiece::kick)) + ", snare "
               + juce::String (swirly.noteFor (DrumPiece::snare)) + ", hat "
               + juce::String (swirly.noteFor (DrumPiece::hatClosed)) + ")",
           ids.contains ("swirly") && swirly.getName() == DrumMap::swirlyDrums().getName()
               && swirly.getName() != DrumMap::generalMidi().getName()
               && swirly.noteFor (DrumPiece::kick) == 36 && swirly.noteFor (DrumPiece::snare) == 38
               && swirly.noteFor (DrumPiece::hatClosed) == 42 && swirly.noteFor (DrumPiece::crash) == 49);
}

// W0-2 (A5, A6): SP-3 added chord-stab crashes on every cymbal onset and made every fill of
// strength 0.35 or more end in a heavy crash. The report 32 corpus rules are: stab crashes only
// on a phrase or section downbeat, never on beats 2 and 4, at most one per phrase; heavy fills
// only above 0.66. A landing is beat 0 of the bar after a fill bar. A plain landing has no crash
// or china within 0.25 beats of it.

// Crash 1 (49), china (52) and crash 2 (57) are the crash family in the General MIDI map.
bool isCrashLike (const DrumNote& note)
{
    return note.pitch == 49 || note.pitch == 52 || note.pitch == 57;
}

// The bar a note belongs to. Humanize can move a downbeat crash a little early, so a note
// within 0.25 beats before a bar line belongs to the bar after it.
int barOfNote (const DrumNote& note)
{
    return static_cast<int> (std::floor ((note.startBeats + 0.25) / 4.0));
}

// A melodic track that carries a cymbal onset every 2 beats, the shape that drove the stabs.
// offset 0 puts the onsets on beats 1 and 3 of each bar, offset 1 on beats 2 and 4.
BandContext cymbalEveryTwoBeats (int bars, int offset)
{
    BandContext context;
    context.regionLengthBeats = bars * 4.0;
    context.regionStartBar = 0;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = 4;
    context.pocket.beatUnit = 1.0;
    context.pocket.humanize = 0.0;
    context.pocket.bandSeed = 7;

    for (int beat = offset; beat < bars * 4; beat += 2)
    {
        RhythmOnset onset;
        onset.beat = beat;
        onset.gridBeat = beat;
        onset.velocity = 100;
        onset.cymbal = 1.0f;
        onset.kick = 0.5f;   // the groove follow pass only reads followed kicks, kick above 0.3
        context.followRhythm.push_back (onset);
    }

    context.normalise();
    return context;
}

struct CrashTally
{
    int maxPerPhrase = 0;      // most crashes in one 4-bar phrase, bars that are not section starts
    int onBeatTwoOrFour = 0;   // crashes at position 1.0 or 3.0 of any bar
    int total = 0;
};

CrashTally crashTallyOf (const std::vector<DrumNote>& notes, const BandContext& context, int bars)
{
    CrashTally tally;
    std::vector<int> perPhrase (static_cast<std::size_t> ((bars + 3) / 4), 0);

    for (const auto& note : notes)
    {
        if (! isCrashLike (note))
            continue;

        const int bar = barOfNote (note);
        const double inBar = note.startBeats - bar * 4.0;
        ++tally.total;

        if (std::abs (inBar - 1.0) < 0.02 || std::abs (inBar - 3.0) < 0.02)
            ++tally.onBeatTwoOrFour;

        if (bar >= 0 && bar < bars && ! context.isSectionStartBar (bar))
            ++perPhrase[static_cast<std::size_t> (bar / 4)];
    }

    for (int count : perPhrase)
        tally.maxPerPhrase = std::max (tally.maxPerPhrase, count);

    return tally;
}

// Crashes per 4-bar phrase, bars that are not section starts only.
std::vector<int> crashesPerPhraseOf (const std::vector<DrumNote>& notes, const BandContext& context, int bars)
{
    std::vector<int> perPhrase (static_cast<std::size_t> ((bars + 3) / 4), 0);

    for (const auto& note : notes)
    {
        if (! isCrashLike (note))
            continue;

        const int bar = barOfNote (note);
        if (bar >= 0 && bar < bars && ! context.isSectionStartBar (bar))
            ++perPhrase[static_cast<std::size_t> (bar / 4)];
    }

    return perPhrase;
}

struct LandingTally
{
    int fillBars = 0;
    int landings = 0;
    int plain = 0;
    int crashes = 0;
};

// Fill bars come from the receipt's fill spans (output beats). A landing is the downbeat of the
// bar after a fill bar, and only counts when that bar is inside the region.
LandingTally landingTallyOf (const std::vector<DrumNote>& notes, const DrummerGenerationInfo& info,
                             int bars, double barLength)
{
    LandingTally tally;
    std::vector<bool> fill (static_cast<std::size_t> (bars), false);

    for (const auto& span : info.fillSpans)
    {
        const int bar = static_cast<int> (std::floor (span.first / barLength + 1.0e-9));
        if (bar >= 0 && bar < bars && ! fill[static_cast<std::size_t> (bar)])
        {
            fill[static_cast<std::size_t> (bar)] = true;
            ++tally.fillBars;
        }
    }

    for (int bar = 0; bar + 1 < bars; ++bar)
    {
        if (! fill[static_cast<std::size_t> (bar)])
            continue;

        const double landing = (bar + 1) * barLength;
        ++tally.landings;

        const bool crashed = std::any_of (notes.begin(), notes.end(), [landing] (const DrumNote& note)
        {
            return isCrashLike (note) && std::abs (note.startBeats - landing) <= 0.25 + 1.0e-9;
        });

        if (! crashed)
            ++tally.plain;
    }

    for (const auto& note : notes)
        if (isCrashLike (note))
            ++tally.crashes;

    return tally;
}

LandingTally pooledLandingsAt (double fills, int seedCount, int bars)
{
    LandingTally pooled;

    for (int i = 0; i < seedCount; ++i)
    {
        auto request = baseRequest();
        request.style = "rock";
        request.bars = bars;
        request.fills = fills;
        request.seed = static_cast<std::uint32_t> (1000 + 37 * i);

        const auto notes = DrummerGenerator::generate (request);
        const auto info = DrummerGenerator::lastGenerationInfo();
        const auto tally = landingTallyOf (notes, info, bars, info.barLengthBeats);

        pooled.fillBars += tally.fillBars;
        pooled.landings += tally.landings;
        pooled.plain += tally.plain;
        pooled.crashes += tally.crashes;
    }

    return pooled;
}

void checkW02ChordStabs (const CheckFn& check)
{
    const int bars = 16;
    const int seedCount = 8;
    const double strengths[] = { 0.5, 1.0 };
    const int offsets[] = { 0, 1 };

    for (int offset : offsets)
    {
        const auto context = cymbalEveryTwoBeats (bars, offset);
        const auto onsets = offset == 0 ? "onsets on beats 1 and 3" : "onsets on beats 2 and 4";

        for (double strength : strengths)
        {
            CrashTally worst;
            int crashesOnBeats24 = 0;
            int totalCrashes = 0;

            for (int i = 0; i < seedCount; ++i)
            {
                auto request = baseRequest();
                request.style = "rock";
                request.bars = bars;
                request.fills = 0.0;
                request.followStrength = strength;
                request.seed = static_cast<std::uint32_t> (4242 + i);

                const auto tally = crashTallyOf (DrummerGenerator::generate (request, context), context, bars);
                worst.maxPerPhrase = std::max (worst.maxPerPhrase, tally.maxPerPhrase);
                crashesOnBeats24 += tally.onBeatTwoOrFour;
                totalCrashes += tally.total;
            }

            const auto label = "rules, " + juce::String (onsets) + ", follow " + juce::String (strength, 1);

            check ("W0-2 " + label + ": most crashes in one 4-bar phrase outside section starts is "
                       + juce::String (worst.maxPerPhrase) + " (limit 1) over " + juce::String (seedCount)
                       + " seeds, " + juce::String (totalCrashes) + " crashes in all",
                   worst.maxPerPhrase <= 1);

            check ("W0-2 " + label + ": crashes on beats 2 and 4 is " + juce::String (crashesOnBeats24)
                       + " (limit 0)",
                   crashesOnBeats24 == 0);
        }

        for (double strength : strengths)
        {
            auto request = baseRequest();
            request.style = "rock";
            request.bars = bars;
            request.fills = 0.0;
            request.followStrength = strength;
            request.seed = 4242;

            juce::String reason;
            if (! DrumGrooveEngine::canServe (request, context, GrooveLibrary::shared(), &reason))
            {
                check ("W0-2 groove engine serves the cymbal follow test (" + reason + ")", false);
                continue;
            }

            // The groove path also plays corpus phrases, and their own crashes do not depend on
            // follow. So the cap is measured on the crashes that following adds: per phrase, the
            // follow take minus the same seed with followStrength 0. The literal per phrase count
            // of the follow take is reported too.
            int worstAdded = 0;
            int worstLiteral = 0;
            int crashesOnBeats24 = 0;

            for (int i = 0; i < seedCount; ++i)
            {
                request.seed = static_cast<std::uint32_t> (4242 + i);

                request.followStrength = 0.0;
                const auto without = crashesPerPhraseOf (DrumGrooveEngine::generate (request, context, GrooveLibrary::shared()),
                                                         context, bars);

                request.followStrength = strength;
                const auto notesWith = DrumGrooveEngine::generate (request, context, GrooveLibrary::shared());
                const auto with = crashesPerPhraseOf (notesWith, context, bars);

                for (std::size_t p = 0; p < with.size(); ++p)
                {
                    worstAdded = std::max (worstAdded, with[p] - without[p]);
                    worstLiteral = std::max (worstLiteral, with[p]);
                }

                crashesOnBeats24 += crashTallyOf (notesWith, context, bars).onBeatTwoOrFour;
            }

            const auto label = "groove engine, " + juce::String (onsets) + ", follow " + juce::String (strength, 1);

            check ("W0-2 " + label + ": most crashes the follow adds in one 4-bar phrase outside section starts is "
                       + juce::String (worstAdded) + " (limit 1) over " + juce::String (seedCount)
                       + " seeds (literal most per phrase " + juce::String (worstLiteral) + ")",
                   worstAdded <= 1);

            check ("W0-2 " + label + ": crashes on beats 2 and 4 is " + juce::String (crashesOnBeats24)
                       + " (limit 0)",
                   crashesOnBeats24 == 0);
        }
    }
}

void checkW02PlainLandings (const CheckFn& check)
{
    const int bars = 16;
    const int seedCount = 32;

    // The DrummerGenerator default request has fills 0.0 and so no fill bars. The Session
    // Player drummer default is 0.35, which is the default a user actually gets.
    const auto none = pooledLandingsAt (0.0, seedCount, bars);
    check ("W0-2 default request fills 0.0 has no fill bars to land on (fill bars "
               + juce::String (none.fillBars) + ")",
           none.fillBars == 0 && none.landings == 0);

    struct Point
    {
        double fills;
        const char* label;
    };

    const Point points[] = { { 0.35, "player default fills 0.35" }, { 0.5, "fills 0.5" } };

    for (const auto& point : points)
    {
        const auto pooled = pooledLandingsAt (point.fills, seedCount, bars);
        const double rate = pooled.landings > 0 ? static_cast<double> (pooled.plain) / pooled.landings : 0.0;

        // N3: crashes sound only after a big fill or on a section start, so fewer landings carry a
        // crash and the plain share rises. The band moved from 0.850 to 0.920 on purpose.
        // N7B: a transition lift now always lands on a crash (heavy is lift-only) and a drop never does, so
        // at fills 0.5 the plain share sits at 0.923 rather than above 0.94. The band is 0.900 to 0.980.
        check ("W0-2 plain landing rate at " + juce::String (point.label) + " is "
                   + juce::String (rate, 3) + " (" + juce::String (pooled.plain) + " of "
                   + juce::String (pooled.landings) + " landings, " + juce::String (pooled.fillBars)
                   + " fill bars, " + juce::String (seedCount) + " seeds of 16 bars; band 0.900 to 0.980)",
               pooled.landings > 0 && rate >= 0.90 - 1.0e-9 && rate <= 0.98 + 1.0e-9);

        // At these fills every crash note is a landing crash, so the crash notes equal the
        // non-plain landings. The expected landing crash share is 0.05 + 0.15 * fills. The SP-3
        // head had 7.000 per 16 bars at fills 0.5 (heavy fill ends only); this replaces that
        // ceiling, which pinned the heavy curve and not the landing behaviour.
        const int landingCrashes = pooled.landings - pooled.plain;
        const double perSixteenBars = static_cast<double> (pooled.crashes) / seedCount;
        const double expectedShare = 0.05 + 0.15 * point.fills;
        check ("W0-2 crash notes at " + juce::String (point.label) + " are only landing crashes: "
                   + juce::String (pooled.crashes) + " notes against " + juce::String (landingCrashes)
                   + " non-plain landings over " + juce::String (seedCount) + " seeds ("
                   + juce::String (perSixteenBars, 3) + " per 16 bars; expected landing share "
                   + juce::String (expectedShare, 3) + ")",
               pooled.crashes == landingCrashes);
    }
}

void checkW02Claims (const CheckFn& check)
{
    checkW02ChordStabs (check);
    checkW02PlainLandings (check);
}

void checkSp3Claims (const CheckFn& check)
{
    checkFollowEligibleKicks (check);
    checkFollowBassSixteenths (check);
    checkSp3HatOpenness (check);
    checkSp3NativeSkeletons (check);
    checkSp3TrapRolls (check);
    checkSp3DedicatedProfiles (check);
    checkSp3PieceMaskAndHumanize (check);
    checkSp2SwirlyMap (check);
}

} // namespace

void runDrummerSelfTests (const CheckFn& check)
{
    // Fixed seed output is stable, the canonical text matches an independent copy,
    // and one known line pins the hash to FNV-1a 64.
    {
        auto request = baseRequest();
        request.bars = 2;
        request.seed = 12345;

        const auto first = DrummerGenerator::generate (request);
        const auto second = DrummerGenerator::generate (request);
        const auto hash = DrummerGenerator::goldenHash (first);

        const bool deterministic = !first.empty()
                                   && first.size() == second.size()
                                   && hash == DrummerGenerator::goldenHash (second)
                                   && hash.length() == 16;

        const bool serialisationLocked = fnv1aHex (canonicalReference (first)) == hash;

        std::vector<DrumNote> single (1);
        single[0].pitch = 36;
        single[0].startBeats = 0.0;
        single[0].lengthBeats = 0.25;
        single[0].velocity = 100;
        single[0].channel = 10;
        single[0].muted = false;
        single[0].articulation = "kick";

        // FNV-1a 64 of "36|0|25000|100|10|0|kick\n".
        const bool algorithmLocked = DrummerGenerator::goldenHash (single) == "86d68b894337db55";

        check ("Drummer_GoldenHashForFixedSeed", deterministic && serialisationLocked && algorithmLocked);
    }

    // A different seed must change the generated notes.
    {
        auto request = baseRequest();
        request.seed = 7001;
        const auto first = DrummerGenerator::generate (request);

        request.seed = 7002;
        const auto second = DrummerGenerator::generate (request);

        check ("Drummer_NewSeedDiffers",
               !first.empty() && !second.empty()
               && DrummerGenerator::goldenHash (first) != DrummerGenerator::goldenHash (second));
    }

    // The accent to ghost gap is set by the style and Dynamics and survives Intensity.
    {
        auto request = baseRequest();
        request.style = "rock";
        request.bars = 8;
        request.complexity = 0.7;
        request.ghostAmount = 0.9;
        request.dynamics = 0.85;
        request.humanize = 0.2;
        request.fills = 0.0;

        const double documentedGap = DrummerGenerator::accentGapForStyle ("rock", request.dynamics);

        std::vector<double> gaps;
        int ghostCount = 0;
        bool accentsPresent = true;

        for (double intensity : { 0.0, 0.5, 1.0 })
        {
            request.intensity = intensity;

            const auto notes = DrummerGenerator::generate (request);
            const auto ghosts = snareNotes (notes, "ghost");
            const auto accents = snareNotes (notes, "accent");

            ghostCount += static_cast<int> (ghosts.size());
            accentsPresent = accentsPresent && !accents.empty();

            gaps.push_back (mean (velocitiesOf (accents)) - mean (velocitiesOf (ghosts)));
        }

        bool aboveFloor = true;
        bool stable = true;

        for (double gap : gaps)
        {
            aboveFloor = aboveFloor && gap >= documentedGap * 0.75;

            // 2H-A09: the ghost family stays under velocity 50 at full Intensity, so the gap
            // may widen there; it never narrows below the Dynamics gap.
            stable = stable && std::abs (gap - gaps.front()) < 10.0;
        }

        check ("Drummer_GhostAccentGapPreservedAcrossIntensity",
               documentedGap > 20.0 && ghostCount >= 8 && accentsPresent && aboveFloor && stable);
    }

    // Snare velocities form two clusters, not one smear.
    {
        auto request = baseRequest();
        request.style = "funk";
        request.bars = 8;
        request.complexity = 0.75;
        request.ghostAmount = 0.85;
        request.dynamics = 0.8;
        request.intensity = 0.6;
        request.humanize = 0.2;
        request.fills = 0.0;

        const auto notes = DrummerGenerator::generate (request);
        auto velocities = velocitiesOf (notesForPitch (notes, 38));
        std::sort (velocities.begin(), velocities.end());

        int splitIndex = -1;
        double largestGap = 0.0;

        for (std::size_t i = 1; i < velocities.size(); ++i)
        {
            const double gap = velocities[i] - velocities[i - 1];

            if (gap > largestGap)
            {
                largestGap = gap;
                splitIndex = static_cast<int> (i);
            }
        }

        const bool twoClusters = largestGap >= 15.0
                                 && splitIndex >= 4
                                 && static_cast<int> (velocities.size()) - splitIndex >= 4;

        bool clustersTight = false;
        double clusterSeparation = 0.0;

        if (twoClusters)
        {
            const std::vector<double> low (velocities.begin(), velocities.begin() + splitIndex);
            const std::vector<double> high (velocities.begin() + splitIndex, velocities.end());

            clusterSeparation = mean (high) - mean (low);
            clustersTight = standardDeviation (low) < 8.0 && standardDeviation (high) < 8.0;
        }

        check ("Drummer_VelocityBimodalOnSnare",
               twoClusters && clustersTight && clusterSeparation >= 20.0);
    }

    // Humanize is a seeded, style-shaped residual, not a uniform jitter.
    {
        auto request = baseRequest();
        request.bars = 4;
        request.style = "rock";
        request.fills = 0.0;
        request.swing = 0.0;
        request.feel = 0.0;
        request.ghostAmount = 0.9;

        request.humanize = 0.0;
        const auto straight = DrummerGenerator::generate (request);

        request.humanize = 0.9;
        const auto loose = DrummerGenerator::generate (request);

        auto sortedStartsForPitch = [] (const std::vector<DrumNote>& notes, int pitch)
        {
            auto starts = startsOf (notesForPitch (notes, pitch));
            std::sort (starts.begin(), starts.end());
            return starts;
        };

        const auto hatStraight = sortedStartsForPitch (straight, 42);
        const auto hatLoose = sortedStartsForPitch (loose, 42);
        const auto snareStraight = sortedStartsForPitch (straight, 38);
        const auto snareLoose = sortedStartsForPitch (loose, 38);

        const double msPerBeat = 60000.0 / request.bpm;

        std::vector<double> hatResiduals;
        std::vector<double> snareResiduals;

        const bool sameCounts = hatStraight.size() == hatLoose.size()
                                && snareStraight.size() == snareLoose.size()
                                && hatStraight.size() >= 12
                                && snareStraight.size() >= 6;

        if (sameCounts)
        {
            for (std::size_t i = 0; i < hatStraight.size(); ++i)
                hatResiduals.push_back ((hatLoose[i] - hatStraight[i]) * msPerBeat);

            for (std::size_t i = 0; i < snareStraight.size(); ++i)
                snareResiduals.push_back ((snareLoose[i] - snareStraight[i]) * msPerBeat);
        }

        std::vector<double> allResiduals = hatResiduals;
        allResiduals.insert (allResiduals.end(), snareResiduals.begin(), snareResiduals.end());

        auto middleShare = [] (const std::vector<double>& residuals)
        {
            if (residuals.empty())
                return 0.0;

            double largest = 0.0;

            for (double value : residuals)
                largest = std::max (largest, std::abs (value));

            if (largest <= 0.0)
                return 0.0;

            int middle = 0;

            for (double value : residuals)
                if (std::abs (value) <= 0.5 * largest)
                    ++middle;

            return static_cast<double> (middle) / static_cast<double> (residuals.size());
        };

        double maxAbs = 0.0;
        double hatMax = 0.0;
        double snareMax = 0.0;

        for (double value : allResiduals)
            maxAbs = std::max (maxAbs, std::abs (value));

        for (double value : hatResiduals)
            hatMax = std::max (hatMax, std::abs (value));

        for (double value : snareResiduals)
            snareMax = std::max (snareMax, std::abs (value));

        const double overallStd = standardDeviation (allResiduals);

        // A uniform +/-10 ms jitter has a standard deviation of 5.77 ms and a middle
        // share near 0.5. The seeded residuals are bell shaped, so most of their mass
        // sits near zero. Humanize 0.9 scales the per limb residual to about 4.7 ms
        // and the shared drift to about 5 ms RMS, so the spread bound is 8 ms here.
        const bool notUniform = middleShare (allResiduals) > 0.6;
        const bool smallResiduals = overallStd > 0.4 && overallStd < 8.0 && maxAbs < 25.0;

        // Hats and snare each move on their own residual, so both limbs wander.
        const bool limbsMove = snareMax > 3.0 && hatMax > 3.0;

        check ("Drummer_HumanizeNotUniform",
               sameCounts && notUniform && smallResiduals && limbsMove);
    }

    // Positive Feel moves every piece earlier, negative Feel later, and the snare
    // stays within a few milliseconds of the hats (the snare lean is 3 ms per unit).
    {
        auto request = baseRequest();
        request.bars = 2;
        request.style = "rock";
        request.fills = 0.0;
        request.humanize = 0.0;
        request.swing = 0.0;

        request.feel = 0.8;
        const auto pushed = DrummerGenerator::generate (request);

        request.feel = -0.8;
        const auto laidBack = DrummerGenerator::generate (request);

        const double msPerBeat = 60000.0 / request.bpm;

        const double kickPush = meanOffsetFromGrid (notesForPitch (pushed, 36), 1.0);
        const double kickLaid = meanOffsetFromGrid (notesForPitch (laidBack, 36), 1.0);
        const double snarePush = meanOffsetFromGrid (snareNotes (pushed, "accent"), 1.0);
        const double snareLaid = meanOffsetFromGrid (snareNotes (laidBack, "accent"), 1.0);
        const double hatPush = meanOffsetFromGrid (notesForPitch (pushed, 42), 0.5);
        const double hatLaid = meanOffsetFromGrid (notesForPitch (laidBack, 42), 0.5);

        const double flamMs = std::abs ((snarePush - hatPush) * msPerBeat);

        check ("Drummer_FeelShiftsSnareSystematically",
               kickPush < -0.004
               && hatPush < -0.004
               && snarePush < -0.004
               && kickLaid > 0.004
               && hatLaid > 0.004
               && snareLaid > 0.004
               && (snareLaid - snarePush) > 0.008
               && flamMs <= 8.5);
    }

    // Fill ladder on a nine bar region. N3: fills land only in a phrase's small and big fill
    // bars (bars 3, 7 and the last bar 8 of this region), and a crash lands on bar 8 only
    // because bar 7 is a big fill. A four bar region has no bar that may carry a mid phrase
    // fill, so the ladder needs nine bars.
    {
        auto request = baseRequest();
        request.bars = 9;
        request.beatsPerBar = 4;
        request.complexity = 0.5;
        request.fillComplexity = 0.7;
        request.humanize = 0.0;
        request.ghostAmount = 0.4;

        auto fillNotes = [] (const std::vector<DrumNote>& notes)
        {
            std::vector<DrumNote> result;

            for (const auto& note : notes)
                if (note.articulation.startsWith ("fill"))
                    result.push_back (note);

            return result;
        };

        request.fills = 0.0;
        const auto none = DrummerGenerator::generate (request);

        request.fills = 0.25;
        const auto low = fillNotes (DrummerGenerator::generate (request));

        request.fills = 0.5;
        const auto medium = fillNotes (DrummerGenerator::generate (request));

        request.fills = 0.9;
        const auto highNotes = DrummerGenerator::generate (request);
        const auto high = fillNotes (highNotes);

        // A fill starts only on bar 3 (small), bar 7 or bar 8 (big).
        auto onPlannedBars = [] (const std::vector<DrumNote>& notes)
        {
            for (const auto& note : notes)
            {
                const int bar = static_cast<int> (std::floor (note.startBeats / 4.0 + 1.0e-9));

                if (bar != 3 && bar != 7 && bar != 8)
                    return false;
            }

            return true;
        };

        const bool noFill = fillNotes (none).empty();
        const bool lowPlanned = ! low.empty() && onPlannedBars (low);
        const bool mediumPlanned = ! medium.empty() && onPlannedBars (medium);
        const bool highPlanned = ! high.empty() && onPlannedBars (high);
        const bool highIsBusier = high.size() > medium.size();

        // N7B: the small fill on bar 3 is a budgeted draw (rule 10 of the fill plan), so this seed may leave it
        // out at every level; the ladder is checked by the planned bars and by the busier high level.
        // N7B: heavy fills are lift-only now, so a big fill on bar 7 no longer has to crash on the next downbeat
        // (beat 32); the crash after a lift is tested in DrumGroove_FillLadderCrescendoAndLanding. The phrase-end
        // fill of the last bar must not write a crash at or past the region end (36).
        bool crashPastRegionEnd = false;

        for (const auto& note : highNotes)
        {
            if (note.articulation != "crash")
                continue;

            if (note.startBeats >= 36.0 - 1e-9)
                crashPastRegionEnd = true;
        }

        check ("Drummer_FillLadder (low " + juce::String (static_cast<int> (low.size())) + ", medium "
                   + juce::String (static_cast<int> (medium.size())) + ", high "
                   + juce::String (static_cast<int> (high.size())) + ", planned "
                   + juce::String (static_cast<int> (lowPlanned && mediumPlanned && highPlanned)) + ")",
               noFill && lowPlanned && mediumPlanned && highPlanned
               && highIsBusier && ! crashPastRegionEnd);
    }

    // Swing delays off-beat eighths and leaves downbeats and the backbeat alone.
    {
        auto request = baseRequest();
        request.bars = 2;
        request.style = "rock";
        request.fills = 0.0;
        request.humanize = 0.0;
        request.feel = 0.0;

        request.swing = 0.0;
        const auto straight = DrummerGenerator::generate (request);

        request.swing = 0.6;
        const auto swung = DrummerGenerator::generate (request);

        auto sortedStartsForPitch = [] (const std::vector<DrumNote>& notes, int pitch)
        {
            auto starts = startsOf (notesForPitch (notes, pitch));
            std::sort (starts.begin(), starts.end());
            return starts;
        };

        const auto hatStraight = sortedStartsForPitch (straight, 42);
        const auto hatSwung = sortedStartsForPitch (swung, 42);

        auto sortedAccentStarts = [] (const std::vector<DrumNote>& notes)
        {
            auto starts = startsOf (snareNotes (notes, "accent"));
            std::sort (starts.begin(), starts.end());
            return starts;
        };

        const auto snareStraight = sortedAccentStarts (straight);
        const auto snareSwung = sortedAccentStarts (swung);

        const bool sameCounts = hatStraight.size() == hatSwung.size()
                                && snareStraight.size() == snareSwung.size()
                                && hatStraight.size() >= 8;

        double offbeatTotal = 0.0;
        double onbeatTotal = 0.0;
        double snareTotal = 0.0;
        int offbeatCount = 0;
        int onbeatCount = 0;

        if (sameCounts)
        {
            for (std::size_t i = 0; i < hatStraight.size(); ++i)
            {
                const double delta = hatSwung[i] - hatStraight[i];
                const auto gridIndex = std::llround (hatStraight[i] * 2.0);

                if ((gridIndex % 2) != 0)
                {
                    offbeatTotal += delta;
                    ++offbeatCount;
                }
                else
                {
                    onbeatTotal += std::abs (delta);
                    ++onbeatCount;
                }
            }

            for (std::size_t i = 0; i < snareStraight.size(); ++i)
                snareTotal += std::abs (snareSwung[i] - snareStraight[i]);
        }

        const bool offbeatsLate = offbeatCount > 0 && (offbeatTotal / offbeatCount) > 0.05;
        const bool onbeatsStill = onbeatCount > 0 && (onbeatTotal / onbeatCount) < 1e-9;
        const bool backbeatStill = !snareStraight.empty()
                                   && (snareTotal / static_cast<double> (snareStraight.size())) < 1e-9;

        check ("Drummer_SwingDelaysOffbeats",
               sameCounts && offbeatsLate && onbeatsStill && backbeatStill);
    }

    // A-08 (R20 B10, DR5 rules part): a rules fill in a swung style swings with the
    // band, and its strokes carry sticking one hand can play. The off eighth ratio is
    // the mean position of fill onsets in the swung second half of a beat.
    {
        auto request = baseRequest();
        request.style = "jazz";
        // N3: fills only land in a phrase's small and big fill bars (bars 3 and 7 of an 8 bar
        // phrase), so a four bar region has one fill bar and too few off eighths to measure.
        // N7B: the small bar 3 fill is a budgeted draw, so two phrases give the measure enough off eighths.
        request.bars = 16;
        request.swing = 0.6;
        request.fills = 1.0;
        request.fillComplexity = 0.5;
        request.feel = 0.0;
        request.humanize = 0.0;

        const auto notes = DrummerGenerator::generate (request);

        std::vector<std::pair<double, char>> handOnsets;
        double offSum = 0.0;
        int offCount = 0;
        bool handsPresent = true;

        for (const auto& note : notes)
        {
            if (! note.articulation.startsWith ("fill"))
                continue;

            // N7B: a micro setup is one straight hat or kick, not a swung fill stroke, so it is left out.
            if (note.articulation.startsWith ("fill.micro"))
                continue;

            const double frac = note.startBeats - std::floor (note.startBeats + 1e-9);

            if (frac >= 0.45 && frac < 0.72)
            {
                offSum += frac;
                ++offCount;
            }

            if (note.pitch == 36)
                continue;                       // a kick is the foot and needs no hand

            const bool right = note.articulation.endsWith (".R");
            const bool left = note.articulation.endsWith (".L");
            handsPresent = handsPresent && (right || left);

            if (right || left)
                handOnsets.emplace_back (note.startBeats, right ? 'R' : 'L');
        }

        std::sort (handOnsets.begin(), handOnsets.end());

        const double offRatio = offCount > 0 ? offSum / static_cast<double> (offCount) : 0.5;
        const double msPerBeat = 60000.0 / request.bpm;

        bool gapOk = true;
        bool alternates = true;
        double lastBeat[2] { -1.0e9, -1.0e9 };

        for (std::size_t i = 0; i < handOnsets.size(); ++i)
        {
            const int hand = handOnsets[i].second == 'R' ? 0 : 1;
            const double gapMs = (handOnsets[i].first - lastBeat[hand]) * msPerBeat;

            gapOk = gapOk && gapMs >= DrummerGenerator::fillHandFloorMs - 1.0e-6;
            lastBeat[hand] = handOnsets[i].first;

            // Alternation is checked inside one fill run; the next fill may start on R again.
            if (i > 0 && handOnsets[i].first - handOnsets[i - 1].first < 0.75
                && handOnsets[i].second == handOnsets[i - 1].second)
                alternates = false;
        }

        check ("Drummer_SwungRulesFillsSwing (" + juce::String (offRatio, 3) + ", off-grid onsets "
                   + juce::String (offCount) + ")",
               offCount >= 3 && offRatio >= 0.55);
        check ("Drummer_SwungRulesFillsStick (" + juce::String (static_cast<int> (handOnsets.size())) + ")",
               handsPresent && alternates && gapOk && handOnsets.size() >= 8);
    }

    // A-08: shuffle and jazz fills sit on the triplet grid, so in straight positions every
    // fill onset is a whole 1/12 of a beat from the bar line. A sixteenth grid (1/8 beat)
    // would leave every other onset half a triplet step off.
    {
        auto request = baseRequest();
        request.style = "jazz";
        request.bars = 4;
        request.swing = 0.0;
        request.fills = 1.0;
        request.fillComplexity = 0.6;
        request.humanize = 0.0;

        const auto notes = DrummerGenerator::generate (request);

        int fillCount = 0;
        bool onGrid = true;
        bool offEighthGrid = false;

        for (const auto& note : notes)
        {
            if (! note.articulation.startsWith ("fill"))
                continue;

            ++fillCount;

            const double twelfths = note.startBeats * 12.0;
            // 2H-A11: the measured lean adds a few milliseconds of microtiming; a sixteenth
            // grid would still sit half a triplet step (0.5) away.
            onGrid = onGrid && std::abs (twelfths - std::round (twelfths)) < 0.3;

            const double frac = note.startBeats - std::floor (note.startBeats + 1e-9);
            const bool onEighth = std::abs (frac) < 0.03 || std::abs (frac - 0.5) < 0.03;
            offEighthGrid = offEighthGrid || ! onEighth;
        }

        check ("Drummer_JazzFillsUseTripletGrid (" + juce::String (fillCount) + ")",
               fillCount >= 8 && onGrid && offEighthGrid);
    }

    // Unmapped roles are dropped with a warning, and controller data survives.
    {
        DrumMap sparse ("Sparse Kit");
        sparse.add (DrumPiece::kick, 36, "Kick")
              .add (DrumPiece::snare, 38, "Snare")
              .add (DrumPiece::hatClosed, 42, "Closed Hat");

        juce::MidiMessageSequence source;

        auto addNote = [&source] (int noteNumber, double start, double end, int velocity)
        {
            source.addEvent (juce::MidiMessage::noteOn (10, noteNumber, static_cast<juce::uint8> (velocity)), start);
            source.addEvent (juce::MidiMessage::noteOff (10, noteNumber), end);
        };

        addNote (36, 0.0, 0.25, 110);
        addNote (38, 1.0, 1.25, 104);
        addNote (53, 2.0, 2.25, 96);    // ride bell, absent from the sparse kit
        addNote (53, 3.0, 3.25, 98);
        addNote (52, 4.0, 4.25, 94);    // china, absent from the sparse kit
        source.addEvent (juce::MidiMessage::controllerEvent (10, 4, 70), 0.5);
        source.updateMatchedPairs();

        const auto generalMidi = DrumMap::generalMidi();

        const auto result = generalMidi.remap (source, sparse);
        const auto identity = generalMidi.remap (source, generalMidi);

        std::vector<int> keptNotes;
        int controllers = 0;

        for (const auto& message : result.messages)
        {
            if (message.isNoteOn())
                keptNotes.push_back (message.getNoteNumber());

            if (message.isController())
                ++controllers;
        }

        const bool droppedAsExpected = result.droppedNotes == 3
                                       && result.messages.size() == 5
                                       && keptNotes.size() == 2
                                       && keptNotes[0] == 36
                                       && keptNotes[1] == 38
                                       && controllers == 1;

        const bool identityKeepsEverything = identity.droppedNotes == 0
                                             && identity.messages.size() == source.getNumEvents();

        check ("DrumMap_UnmappedNotesDroppedWithWarning",
               droppedAsExpected
               && identityKeepsEverything
               && containsText (result.warnings, "ride bell")
               && containsText (result.warnings, "china")
               && containsText (result.warnings, "notes dropped"));
    }

    // The same MIDI number is the same role on the acoustic and the 808 layouts.
    {
        const auto generalMidi = DrumMap::generalMidi();
        const auto avl = DrumMap::avlDrumkits();
        const auto eightOhEight = DrumMap::tr808();

        // The 808 cymbal is note 51 (crash and ride), so the crash check uses it there.
        const bool sameRoles = avl.pieceFor (36) == DrumPiece::kick
                               && eightOhEight.pieceFor (36) == DrumPiece::kick
                               && avl.pieceFor (38) == DrumPiece::snare
                               && eightOhEight.pieceFor (38) == DrumPiece::snare
                               && avl.pieceFor (42) == DrumPiece::hatClosed
                               && eightOhEight.pieceFor (42) == DrumPiece::hatClosed
                               && avl.pieceFor (49) == DrumPiece::crash
                               && eightOhEight.pieceFor (51) == DrumPiece::crash;

        const bool sameNumbers = avl.noteFor (DrumPiece::kick) == 36
                                 && eightOhEight.noteFor (DrumPiece::kick) == 36
                                 && avl.noteFor (DrumPiece::snare) == 38
                                 && eightOhEight.noteFor (DrumPiece::snare) == 38
                                 && avl.noteFor (DrumPiece::hatClosed) == 42
                                 && eightOhEight.noteFor (DrumPiece::hatClosed) == 42;

        // The 808 has no china, so a GM china drops when the groove moves to it.
        juce::MidiMessageSequence chinaGroove;
        chinaGroove.addEvent (juce::MidiMessage::noteOn (10, 52, static_cast<juce::uint8> (100)), 0.0);
        chinaGroove.addEvent (juce::MidiMessage::noteOff (10, 52), 0.25);
        chinaGroove.updateMatchedPairs();

        const auto onAvl = generalMidi.remap (chinaGroove, avl);
        const auto onEightOhEight = generalMidi.remap (chinaGroove, eightOhEight);

        const bool avlKeepsChina = onAvl.droppedNotes == 0 && onAvl.messages.size() == 2;
        const bool eightDropsChina = onEightOhEight.droppedNotes == 1
                                     && onEightOhEight.messages.isEmpty();

        check ("DrumMap_SameMidiPlaysAvlAnd808",
               sameRoles && sameNumbers && avlKeepsChina && eightDropsChina);
    }

    // Plan 22 Z8: the shared pink and white timing residuals and the piece sigmas.
    {
        auto lagOne = [] (const std::vector<double>& values)
        {
            if (values.size() < 3)
                return 0.0;

            double mean = 0.0;
            for (double value : values)
                mean += value;
            mean /= static_cast<double> (values.size());

            double numerator = 0.0;
            double denominator = 0.0;

            for (std::size_t i = 0; i < values.size(); ++i) {
                const double centred = values[i] - mean;
                denominator += centred * centred;
                if (i > 0)
                    numerator += centred * (values[i - 1] - mean);
            }

            return denominator > 0.0 ? numerator / denominator : 0.0;
        };

        std::vector<double> pinkValues;
        std::vector<double> whiteValues;

        for (std::int64_t t = 0; t < 4096; ++t) {
            pinkValues.push_back (players::pink (7u, players::tag ("p"), t));
            whiteValues.push_back (players::white (7u, players::tag ("w"), t));
        }

        const double pinkLag = lagOne (pinkValues);
        const double whiteLag = lagOne (whiteValues);

        check ("BandContext_PinkKeepsLongMemoryWhiteDoesNot",
               pinkLag > 0.5 && std::abs (whiteLag) <= 0.1);
        check ("BandContext_ResidualDrawsAreDeterministic",
               players::pink (9u, 11u, 12345) == players::pink (9u, 11u, 12345)
                   && players::white (9u, 11u, 12345) == players::white (9u, 11u, 12345));
    }

    {
        const double h = 0.5;
        const double expectedKick = 1.0 + 5.0 * std::pow (h, 1.5);
        const double expectedSnare = 0.8 + 4.0 * std::pow (h, 1.5);
        const double expectedBass = 1.0 + 4.0 * std::pow (h, 1.5);
        const double expectedKeys = 1.0 + 3.0 * std::pow (h, 1.5);

        check ("BandContext_PieceSigmasMatchR20S2",
               std::abs (sigmaKickMs (h) - expectedKick) < 1.0e-9
                   && std::abs (sigmaSnareMs (h) - expectedSnare) < 1.0e-9
                   && std::abs (sigmaHatMs (h) - 0.7 * expectedKick) < 1.0e-9
                   && std::abs (sigmaBassMs (h) - expectedBass) < 1.0e-9
                   && std::abs (sigmaKeysMs (h) - expectedKeys) < 1.0e-9);
    }

    {
        BandContext context;
        context.pocket.bandSeed = 17u;
        context.pocket.humanize = 1.0;

        bool snareClamped = true;
        double kickPeak = 0.0;
        std::vector<double> kickValues;
        std::vector<double> snareValues;

        for (std::int64_t t = 0; t < 4096; ++t) {
            const double kick = context.residualMs ("kick", t);
            const double snare = context.residualMs ("snare", t);
            kickValues.push_back (kick);
            snareValues.push_back (snare);
            kickPeak = juce::jmax (kickPeak, std::abs (kick));
            snareClamped = snareClamped && snare >= -4.0 && snare <= 10.0;
        }

        bool pieceSpecific = false;

        for (std::size_t i = 0; i < kickValues.size(); ++i)
            if (kickValues[i] != snareValues[i]) {
                pieceSpecific = true;
                break;
            }

        check ("BandContext_SnareResidualIsClamped", snareClamped && kickPeak > 10.0);
        check ("BandContext_ResidualIsPieceSpecific", pieceSpecific);
    }

    // T13 (R20 S1): the rules engine takes the shape of its velocities from the measured
    // corpus table, per slot, instead of from one hand tuned value. The KS distance is
    // taken with both sides placed on their own mean, because the profile's nominal keeps
    // the kit balance while the corpus supplies the variation (A2-02).
    {
        const auto& stats = GrooveStats::shared();
        const int funk = stats.familyIndex ("funk");

        auto request = baseRequest();
        request.style = "funk";
        request.bars = 64;
        request.fills = 0.0;
        request.ghostAmount = 0.6;
        request.humanize = 0.0;
        // The reference is sampled at the same Dynamics, so the test compares shape only.
        request.dynamics = 0.5;

        std::vector<std::vector<double>> hatsBySlot (16);
        std::vector<std::vector<double>> kicksBySlot (16);

        // Six seeds of 64 bars (the generator caps a region at 64 bars): 384 hats per slot,
        // which puts the two sample KS noise floor near 0.10 against the 0.2 threshold.
        for (std::uint32_t seed = 1; seed <= 6; ++seed)
        {
            request.seed = seed * 7919u;
            const auto notes = DrummerGenerator::generate (request);

            // The rebound taper lowers a second hat within 120 ms, which is a phase 1 feature
            // of its own (DrummerV2a_MoellerHatsAndReboundTaper). The shape test keeps only
            // the hats the taper left alone, so it compares the measured table with itself.
            double previousHatBeat = -1.0e9;

            for (const auto& note : notes)
            {
                const int slot = ((static_cast<int> (std::llround (note.startBeats * 4.0)) % 16) + 16) % 16;

                if (note.pitch == 42)
                {
                    const bool tapered = (note.startBeats - previousHatBeat) * 60000.0 / request.bpm < 120.0;
                    previousHatBeat = note.startBeats;

                    if (! tapered)
                        hatsBySlot[static_cast<std::size_t> (slot)].push_back (static_cast<double> (note.velocity));
                }
                else if (note.pitch == 36)
                {
                    kicksBySlot[static_cast<std::size_t> (slot)].push_back (static_cast<double> (note.velocity));
                }
            }
        }

        auto meanOf = [] (const std::vector<double>& values)
        {
            double sum = 0.0;

            for (double value : values)
                sum += value;

            return values.empty() ? 0.0 : sum / static_cast<double> (values.size());
        };

        auto ksOf = [] (const std::vector<double>& a, const std::vector<double>& b)
        {
            double worst = 0.0;

            auto shareBelow = [] (const std::vector<double>& values, double x)
            {
                int count = 0;

                for (double value : values)
                    if (value <= x + 1.0e-9)
                        ++count;

                return values.empty() ? 0.0 : static_cast<double> (count) / static_cast<double> (values.size());
            };

            for (double value : a)
                worst = juce::jmax (worst, std::abs (shareBelow (a, value) - shareBelow (b, value)));

            for (double value : b)
                worst = juce::jmax (worst, std::abs (shareBelow (a, value) - shareBelow (b, value)));

            return worst;
        };

        // Both sides are moved onto the rules engine's own mean so the test measures shape.
        auto alignedKs = [&meanOf, &ksOf] (const std::vector<double>& ours, const std::vector<double>& reference)
        {
            const double offset = meanOf (ours) - meanOf (reference);
            std::vector<double> shifted;

            for (double value : reference)
                shifted.push_back (value + offset);

            return ksOf (ours, shifted);
        };

        auto sdOf = [] (const std::vector<double>& values)
        {
            double sum = 0.0;

            for (double value : values)
                sum += value;

            const double mean = values.empty() ? 0.0 : sum / static_cast<double> (values.size());
            double variance = 0.0;

            for (double value : values)
                variance += (value - mean) * (value - mean);

            return values.empty() ? 0.0 : std::sqrt (variance / static_cast<double> (values.size()));
        };

        auto worstOf = [&alignedKs, &meanOf, &sdOf, &stats, funk] (std::vector<std::vector<double>>& bySlot,
                                                                   GroovePiece piece, double& outKs, int& outSlots)
        {
            double worst = 0.0;
            int slots = 0;
            juce::String detail;

            for (int slot = 0; slot < 16; ++slot)
            {
                auto& ours = bySlot[static_cast<std::size_t> (slot)];

                if (ours.size() < 24 || stats.pieceHitCount (funk, piece, slot) < 20)
                    continue;

                std::vector<double> reference;

                for (int i = 1; i <= 200; ++i)
                    reference.push_back (stats.sampleVelocity (funk, piece, slot,
                                                               static_cast<double> (i) / 200.0, 0.5, 0.5));

                const double ks = alignedKs (ours, reference);

                if (ks > worst)
                {
                    worst = ks;
                    detail = "slot " + juce::String (slot) + " n " + juce::String (static_cast<int> (ours.size()))
                             + " mean " + juce::String (meanOf (ours), 1) + " sd " + juce::String (sdOf (ours), 1)
                             + " vs mean " + juce::String (meanOf (reference), 1) + " sd "
                             + juce::String (sdOf (reference), 1);
                }

                ++slots;
            }

            outKs = worst;
            outSlots = slots;
            return detail;
        };

        double worstHat = 0.0;
        double worstKick = 0.0;
        int hatSlots = 0;
        int kickSlots = 0;
        const auto hatDetail = worstOf (hatsBySlot, GroovePiece::hatClosed, worstHat, hatSlots);
        const auto kickDetail = worstOf (kicksBySlot, GroovePiece::kick, worstKick, kickSlots);

        check ("Drummer_VelocityShapeFollowsTheCorpus (hat KS " + juce::String (worstHat, 3)
                   + " over " + juce::String (hatSlots) + " slots [" + hatDetail + "], kick KS "
                   + juce::String (worstKick, 3) + " over " + juce::String (kickSlots) + " slots ["
                   + kickDetail + "])",
               funk >= 0 && hatSlots >= 8 && kickSlots >= 3 && worstHat < 0.2 && worstKick < 0.2);
    }

    // T13 (R20 S3): the measured sixteenth lean of the non accent snare hits. Funk's e and a
    // snares sit about 7 ms late in the corpus, so the rules engine plays them late by the
    // measured lean at its depth, and the on-beat hits stay near the grid.
    {
        auto request = baseRequest();
        request.style = "funk";
        request.bars = 24;
        request.fills = 0.0;
        request.ghostAmount = 0.6;
        request.humanize = 0.0;
        request.dynamics = 0.5;

        const auto notes = DrummerGenerator::generate (request);
        const double msPerBeat = 60000.0 / request.bpm;
        double lateSum = 0.0;
        int lateCount = 0;
        double onSum = 0.0;
        int onCount = 0;

        for (const auto& note : notes)
        {
            if (note.pitch != 38)
                continue;

            const double grid = std::round (note.startBeats * 4.0) / 4.0;
            const int q = ((static_cast<int> (std::llround (note.startBeats * 4.0)) % 4) + 4) % 4;
            const double offsetMs = (note.startBeats - grid) * msPerBeat;

            if (q == 1 || q == 3)
            {
                lateSum += offsetMs;
                ++lateCount;
            }
            else if (q == 0)
            {
                onSum += offsetMs;
                ++onCount;
            }
        }

        const double lateMean = lateCount > 0 ? lateSum / static_cast<double> (lateCount) : 0.0;
        const double onMean = onCount > 0 ? onSum / static_cast<double> (onCount) : 0.0;

        check ("Drummer_SixteenthLeanIsMeasured (" + juce::String (lateMean, 2) + " ms late vs "
                   + juce::String (onMean, 2) + " ms on beat)",
               lateCount >= 12 && onCount >= 8 && lateMean - onMean >= 2.0);
    }

    // 2H-A05: sparse slots, a ride slot and an empty ghost family never sample a zero
    // quantile and clamp it to velocity 1. A followed sixteenth before the bar line asks the
    // corpus for a kick slot it usually leaves empty.
    {
        int lowest = 127;
        juce::String detail;

        for (const char* style : { "rock", "jazz" })
        {
            for (std::uint32_t seed = 1; seed <= 4; ++seed)
            {
                auto request = baseRequest();
                request.style = style;
                request.bars = 8;
                request.seed = seed;
                request.fills = 0.0;
                request.complexity = 0.7;
                request.ghostAmount = 0.0;
                request.humanize = 0.25;

                BandContext context;
                context.regionLengthBeats = 32.0;
                context.pocket.bpm = request.bpm;
                context.pocket.beatsPerBar = 4;
                context.pocket.humanize = request.humanize;
                context.pocket.bandSeed = 4242;

                RhythmOnset onset;
                onset.beat = 3.75;
                onset.gridBeat = 3.75;
                onset.offsetMs = 0.0;
                onset.kick = 1.0f;
                onset.velocity = 100;
                context.followRhythm.push_back (onset);

                for (const auto& note : DrummerGenerator::generate (request, context))
                    if (note.pitch != 4)
                        lowest = juce::jmin (lowest, note.velocity);

                detail << style << "/" << juce::String (static_cast<int> (seed)) << " ";
            }
        }

        check ("Drummer_SparseSlotsNeverClampToVelocityOne (lowest " + juce::String (lowest)
                   + ", " + detail + ")",
               lowest >= 15);
    }

    // A3-03 (R20 I3, I5): a decided push plays a kick and a crash on the anticipation
    // eighth, and a bar owned by the bass or the keys costs the drummer one complexity tier.
    {
        auto request = baseRequest();
        request.style = "rock";
        request.bars = 4;
        request.fills = 0.0;
        request.complexity = 0.65;
        request.humanize = 0.0;

        BandContext context;
        context.regionLengthBeats = 16.0;
        context.pocket.bpm = 120.0;
        context.pocket.beatsPerBar = 4;
        context.pocket.humanize = 0.0;
        context.pocket.bandSeed = request.seed;

        SectionSpan verse;
        verse.name = "Verse";
        verse.role = SectionRole::verse;
        verse.startBeat = 0.0;
        verse.endBeat = 8.0;
        verse.energy = 0.45;

        SectionSpan chorus;
        chorus.name = "Chorus";
        chorus.role = SectionRole::chorus;
        chorus.startBeat = 8.0;
        chorus.endBeat = 16.0;
        chorus.energy = 0.85;

        context.sections = { verse, chorus };
        context.decisions.pushIntoSection = { false, true };
        context.decisions.fillOwner.assign (4, FillOwner::none);

        bool crashOnPush = false, kickOnPush = false;

        for (const auto& note : DrummerGenerator::generate (request, context))
        {
            if (std::abs (note.startBeats - 7.5) > 0.12)
                continue;

            if (note.pitch == 49)
                crashOnPush = true;

            if (note.pitch == 36)
                kickOnPush = true;
        }

        auto plainContext = context;
        plainContext.decisions.pushIntoSection = { false, false };
        bool crashWithoutPush = false;

        for (const auto& note : DrummerGenerator::generate (request, plainContext))
            if (note.pitch == 49 && std::abs (note.startBeats - 7.5) <= 0.12)
                crashWithoutPush = true;

        auto owned = context;
        owned.decisions.fillOwner.assign (4, FillOwner::keys);

        int plainHats = 0, ownedHats = 0;

        for (const auto& note : DrummerGenerator::generate (request, plainContext))
            if (note.pitch == 42 || note.pitch == 46)
                ++plainHats;

        for (const auto& note : DrummerGenerator::generate (request, owned))
            if (note.pitch == 42 || note.pitch == 46)
                ++ownedHats;

        check ("A3-03 PushPlaysKickAndCrashAndOwnedBarsSimplifyOneTier (crash "
                   + juce::String (static_cast<int> (crashOnPush)) + " kick "
                   + juce::String (static_cast<int> (kickOnPush)) + " hats "
                   + juce::String (plainHats) + " to " + juce::String (ownedHats) + ")",
               crashOnPush && kickOnPush && ! crashWithoutPush && plainHats > 0
                   && ownedHats < plainHats);
    }

    // A3-04 (R20 DR8): percussion writes its own piece per mode, auto joins a high energy
    // section, and a kit without the piece drops it and reports lastDroppedForKit.
    {
        DrummerTestEditFixture fixture;
        auto& edit = fixture.get();
        pinBandSeed (edit, 7001);
        auto* track = te::getAudioTracks (edit).getFirst();

        auto insertMode = [track] (double startBeat, const juce::String& mode) -> te::MidiClip*
        {
            if (track == nullptr)
                return nullptr;

            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = startBeat;
            options.bars = 4;
            options.params = testObject ({ { "style", "rock" }, { "seed", 17 }, { "engine", "rules" },
                                           { "fills", 0.0 }, { "humanize", 0.08 }, { "swing", 0.0 },
                                           { "followTrackId", "" }, { "drumMap", "gm" },
                                           { "percussion", mode } });
            return PlayerController::insertRegion (*track, options);
        };

        // N2: a region that is the only one in its edit ends the song and takes the ending rules. The
        // modes are written first from the last bar back, so each region has its follower when it is
        // generated, and the whole of each four bar region is counted.
        insertMode (48.0, "shaker");
        auto* clapClip = insertMode (32.0, "claps");
        auto* tambourineClip = insertMode (16.0, "tambourine");
        auto* shakerClip = insertMode (0.0, "shaker");

        int shakerNotes = 0;
        bool sixteenths = true;

        if (shakerClip != nullptr)
            for (const auto& note : bakedNotesOf (*shakerClip))
                if (note.pitch == 82)
                {
                    ++shakerNotes;
                    const double steps = note.start * 4.0;

                    if (std::abs (steps - std::round (steps)) > 0.05)
                        sixteenths = false;
                }

        int tambourineNotes = 0;
        bool onTwoAndFour = true;

        if (tambourineClip != nullptr)
            for (const auto& note : bakedNotesOf (*tambourineClip))
                if (note.pitch == 54)
                {
                    ++tambourineNotes;
                    const double inBar = note.start - std::floor (note.start / 4.0) * 4.0;

                    if (std::abs (inBar - 1.0) > 0.06 && std::abs (inBar - 3.0) > 0.06)
                        onTwoAndFour = false;
                }

        int clapNotes = 0;
        double spreadSum = 0.0;
        bool spreadInRange = true;

        if (clapClip != nullptr)
        {
            const auto notes = bakedNotesOf (*clapClip);

            for (const auto& note : notes)
            {
                if (note.pitch != 39)
                    continue;

                ++clapNotes;
                double nearest = 1.0;

                for (const auto& snare : notes)
                    if (snare.pitch == 38)
                        nearest = std::min (nearest, std::abs (snare.start - note.start));

                const double spreadMs = nearest * 60000.0 / 120.0;
                spreadSum += spreadMs;

                if (spreadMs < 2.5 || spreadMs > 9.0)
                    spreadInRange = false;
            }
        }

        auto countPercussion = [] (const te::MidiClip* clip)
        {
            int count = 0;

            if (clip != nullptr)
                for (const auto& note : bakedNotesOf (*clip))
                    if (note.pitch == 39 || note.pitch == 54 || note.pitch == 82)
                        ++count;

            return count;
        };

        int loudAuto = 0, quietAuto = 0;
        {
            DrummerTestEditFixture loudFixture;
            auto& loudEdit = loudFixture.get();
            pinBandSeed (loudEdit, 7002);
            MarkerController::add (loudEdit, "Chorus", 0.0, 16.0);
            auto* loudTrack = te::getAudioTracks (loudEdit).getFirst();

            if (loudTrack != nullptr)
            {
                PlayerController::InsertOptions options;
                options.type = "drummer";
                options.startBeat = 0.0;
                options.bars = 4;
                options.params = testObject ({ { "style", "rock" }, { "seed", 19 }, { "engine", "rules" },
                                               { "fills", 0.0 }, { "humanize", 0.08 }, { "swing", 0.0 },
                                               { "followTrackId", "" }, { "drumMap", "gm" },
                                               { "percussion", "auto" } });
                loudAuto = countPercussion (PlayerController::insertRegion (*loudTrack, options));
            }
        }
        {
            DrummerTestEditFixture quietFixture;
            auto& quietEdit = quietFixture.get();
            pinBandSeed (quietEdit, 7003);
            MarkerController::add (quietEdit, "Intro", 0.0, 16.0);
            auto* quietTrack = te::getAudioTracks (quietEdit).getFirst();

            if (quietTrack != nullptr)
            {
                PlayerController::InsertOptions options;
                options.type = "drummer";
                options.startBeat = 0.0;
                options.bars = 4;
                options.params = testObject ({ { "style", "rock" }, { "seed", 19 }, { "engine", "rules" },
                                               { "fills", 0.0 }, { "humanize", 0.08 }, { "swing", 0.0 },
                                               { "followTrackId", "" }, { "drumMap", "gm" },
                                               { "percussion", "auto" } });
                quietAuto = countPercussion (PlayerController::insertRegion (*quietTrack, options));
            }
        }

        DrummerTestEditFixture kitFixture;
        auto& kitEdit = kitFixture.get();
        pinBandSeed (kitEdit, 7004);
        const std::vector<KitPad> pads { KitPad { 36, "Kick", 0, DrumPiece::kick },
                                         KitPad { 38, "Snare", 0, DrumPiece::snare },
                                         KitPad { 42, "Closed Hat", 1, DrumPiece::hatClosed } };
        auto* kit = DrumMachineKitController::createKit (kitEdit, "Percussion Drop Kit", pads);
        auto* conductor = kit != nullptr ? DrumMachineKitController::findConductor (*kit) : nullptr;
        int dropped = -1, kitNotes = 0;

        if (conductor != nullptr)
        {
            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 4;
            options.params = testObject ({ { "style", "rock" }, { "seed", 23 }, { "engine", "rules" },
                                           { "fills", 0.0 }, { "humanize", 0.08 }, { "swing", 0.0 },
                                           { "followTrackId", "" }, { "percussion", "shaker" } });
            // N2: a region that is the only one in its edit ends the song, and its last bar takes the
            // ending rules. A follower region right after it keeps all four bars mid-song, so the modes
            // are still counted over the whole region.
            auto follower = options;
            follower.startBeat = 16.0;
            PlayerController::insertRegion (*conductor, follower);

            auto* clip = PlayerController::insertRegion (*conductor, options);

            if (clip != nullptr)
            {
                const auto node = clip->state.getChildWithName (PlayerController::playerNode());
                dropped = static_cast<int> (node.getProperty ("lastDroppedForKit"));
                kitNotes = static_cast<int> (clip->getSequence().getNotes().size());
            }
        }

        const bool modes = shakerNotes >= 60 && sixteenths
                           && tambourineNotes == 8 && onTwoAndFour
                           && clapNotes == 8 && spreadInRange;
        const bool autoMode = loudAuto > 0 && quietAuto == 0;
        const bool kitDrops = conductor != nullptr && dropped > 0 && kitNotes > 0;

        check ("A3-04 PercussionModesWriteTheirPieceAndMissingKitPiecesDrop (shaker "
                   + juce::String (shakerNotes) + " tambourine " + juce::String (tambourineNotes)
                   + " claps " + juce::String (clapNotes) + " spread "
                   + juce::String (clapNotes > 0 ? spreadSum / static_cast<double> (clapNotes) : 0.0, 2)
                   + " ms, auto " + juce::String (loudAuto) + "/" + juce::String (quietAuto)
                   + ", dropped " + juce::String (dropped)
                   + ", grid " + juce::String (static_cast<int> (sixteenths))
                   + ", twoFour " + juce::String (static_cast<int> (onTwoAndFour))
                   + ", spreadOk " + juce::String (static_cast<int> (spreadInRange)) + ")",
               modes && autoMode && kitDrops);
    }

    // A3-06 (R20 DR9, Owner Q8 a): brush mode reaches the region. Taps soften the snare
    // backbeat without changing its rhythm, sweeps add a note on every beat, and inspect
    // names the articulation the sweep falls back to.
    {
        DrummerTestEditFixture fixture;
        auto& edit = fixture.get();
        pinBandSeed (edit, 7006);
        auto* track = te::getAudioTracks (edit).getFirst();

        auto insertBrush = [track] (double startBeat, const juce::String& mode) -> te::MidiClip*
        {
            if (track == nullptr)
                return nullptr;

            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = startBeat;
            options.bars = 4;
            options.params = testObject ({ { "style", "rock" }, { "seed", 29 }, { "engine", "rules" },
                                           { "fills", 0.0 }, { "humanize", 0.05 }, { "swing", 0.0 },
                                           { "followTrackId", "" }, { "drumMap", "gm" },
                                           { "brushMode", mode } });
            return PlayerController::insertRegion (*track, options);
        };

        auto* plain = insertBrush (0.0, "off");
        auto* taps = insertBrush (16.0, "taps");
        auto* sweeps = insertBrush (32.0, "sweep");

        struct SnareStats
        {
            int count = 0;
            double sum = 0.0;
        };

        auto snareStats = [] (const te::MidiClip* clip)
        {
            SnareStats stats;

            if (clip != nullptr)
                for (const auto& note : bakedNotesOf (*clip))
                    if (note.pitch == 38)
                    {
                        ++stats.count;
                        stats.sum += note.velocity;
                    }

            return stats;
        };

        const auto plainStats = snareStats (plain);
        const auto tapStats = snareStats (taps);
        const auto sweepStats = snareStats (sweeps);
        const double plainMean = plainStats.count > 0
                                     ? plainStats.sum / static_cast<double> (plainStats.count) : 0.0;
        const double tapMean = tapStats.count > 0
                                   ? tapStats.sum / static_cast<double> (tapStats.count) : 0.0;
        const auto sweepDigest = sweeps != nullptr ? PlayerController::inspect (*sweeps) : juce::var();
        const auto sweepSource = sweepDigest.getProperty (juce::Identifier ("brushSweepSource"),
                                                          juce::var()).toString();

        check ("A3-06 BrushTapsSoftenTheSnareAndSweepsAddBeatNotes (snares "
                   + juce::String (plainStats.count) + " to " + juce::String (tapStats.count)
                   + " to " + juce::String (sweepStats.count) + ", mean "
                   + juce::String (plainMean, 1) + " to " + juce::String (tapMean, 1)
                   + ", source " + sweepSource + ")",
               plainStats.count > 0 && tapStats.count == plainStats.count
                   && tapMean <= plainMean - 4.0 && sweepStats.count > plainStats.count
                   && sweepSource.isNotEmpty());
    }

    // A3-06: the generator names the brush articulations, and a mapped sweep pad writes
    // its own note instead of the snare fallback.
    {
        auto request = baseRequest();
        request.style = "rock";
        request.bars = 2;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.brushMode = "sweep";
        request.sweepNote = 60;

        int sweepAt60 = 0;

        for (const auto& note : DrummerGenerator::generate (request))
            if (note.pitch == 60 && note.articulation == "brush.sweep")
                ++sweepAt60;

        request.brushMode = "taps";
        request.sweepNote = -1;
        int tapOnSnare = 0;

        for (const auto& note : DrummerGenerator::generate (request))
            if (note.pitch == 38 && note.articulation == "brush.tap")
                ++tapOnSnare;

        check ("A3-06 BrushSweepUsesTheMappedSweepPadAndTapsKeepTheSnare (sweep "
                   + juce::String (sweepAt60) + ", taps " + juce::String (tapOnSnare) + ")",
               sweepAt60 >= 6 && tapOnSnare >= 4);
    }

    // A3-08 (R20 Sec 10): six acoustic styles have a dedicated rules profile and the
    // latin and afrocuban corpus families behind them.
    {
        auto rockRequest = baseRequest();
        rockRequest.style = "rock";
        rockRequest.fills = 0.0;
        rockRequest.humanize = 0.0;
        const auto rockHash = DrummerGenerator::goldenHash (DrummerGenerator::generate (rockRequest));
        juce::StringArray missing;

        for (const char* style : { "shuffle", "halfTimeRock", "motown", "neoSoul", "bossa", "samba" })
        {
            auto request = rockRequest;
            request.style = style;
            const auto notes = DrummerGenerator::generate (request);

            if (! DrummerGenerator::hasDedicatedProfile (style))
                missing.add (juce::String (style) + ":profile");

            if (notes.empty() || DrummerGenerator::goldenHash (notes) == rockHash)
                missing.add (juce::String (style) + ":notes");
        }

        const auto bossaFamilies = DrumGrooveEngine::familiesForStyle ("bossa");
        const auto sambaFamilies = DrumGrooveEngine::familiesForStyle ("samba");
        const auto neoFamilies = DrumGrooveEngine::familiesForStyle ("neoSoul");
        const bool families = bossaFamilies.contains ("latin") && bossaFamilies.contains ("afrocuban")
                              && sambaFamilies.contains ("latin") && sambaFamilies.contains ("afrocuban")
                              && neoFamilies.contains ("soul");

        check ("A3-08 AcousticStylesHaveDedicatedProfilesAndCorpusFamilies ("
                   + missing.joinIntoString (",") + ")",
               missing.isEmpty() && families);
    }

    // A3-05 (R20 section 10): every electronic style maps to its kit patch, each kit patch
    // declares a pad map that matches DrumMap, and every piece the style writes resolves
    // through that map (or is reported as dropped by the writer).
    {
        struct KitCase
        {
            const char* style;
            const char* patchId;
            const char* drumMap;
        };

        const KitCase cases[] = {
            { "trap",    "edrum.classic_analog_808", "808" },
            { "house",   "edrum.crisp_house_kit",    "808" },
            { "ukgarage","edrum.crisp_house_kit",    "808" },
            { "techno",  "edrum.electro_crunch_kit","808" },
            { "electro", "edrum.electro_crunch_kit","808" },
            { "lofi",    "edrum.lo_fi_dust_beat_kit","808" },
            { "minimal", "edrum.minimal_deep_kit",   "808" },
            { "boombap", "edrum.punchy_boom_bap_kit","808" },
        };

        const auto resources = sourceResourcesDir();
        const auto patches = resources.getChildFile ("patches").getChildFile ("10_Electronic_Drum_Kit");
        juce::StringArray problems;

        for (const auto& kitCase : cases)
        {
            const juce::String style (kitCase.style);
            const auto patchId = SessionPlayerPatch::drummerKitPatchForStyle (style);
            const auto mapId = SessionPlayerPatch::drummerKitMapForStyle (style);

            if (patchId != kitCase.patchId)
                problems.add (style + ": patch '" + patchId + "' expected '" + kitCase.patchId + "'");

            if (mapId != kitCase.drumMap)
                problems.add (style + ": map '" + mapId + "' expected '" + kitCase.drumMap + "'");

            const auto file = patches.getChildFile (juce::String (kitCase.patchId) + ".kpatch");

            if (! file.existsAsFile())
            {
                problems.add (style + ": patch file missing " + file.getFullPathName());
                continue;
            }

            const auto parsed = juce::JSON::parse (file);
            const auto* object = parsed.getDynamicObject();

            if (object == nullptr)
            {
                problems.add (style + ": patch JSON unreadable");
                continue;
            }

            if (object->getProperty ("drumMap").toString() != kitCase.drumMap)
                problems.add (style + ": patch drumMap '" + object->getProperty ("drumMap").toString() + "'");

            const auto padMap = object->getProperty ("padMap");
            auto* pads = padMap.getDynamicObject();

            if (pads == nullptr)
            {
                problems.add (style + ": patch has no padMap");
            }
            else
            {
                const auto map = DrumMap::byId (kitCase.drumMap);

                for (const auto& pad : pads->getProperties())
                {
                    DrumPiece piece = DrumPiece::other;
                    bool found = false;

                    for (int i = 0; i < 20; ++i)
                        if (drumPieceId (static_cast<DrumPiece> (i)) == pad.name.toString())
                        {
                            piece = static_cast<DrumPiece> (i);
                            found = true;
                            break;
                        }

                    if (! found)
                    {
                        problems.add (style + ": unknown pad role '" + pad.name.toString() + "'");
                        continue;
                    }

                    if (map.noteFor (piece, -1) != static_cast<int> (pad.value))
                        problems.add (style + ": pad " + pad.name.toString() + " at "
                                      + juce::String (static_cast<int> (pad.value)) + " plays "
                                      + juce::String (map.noteFor (piece, -1)));
                }
            }

            const auto missing = SessionPlayerPatch::drummerKitMissingPieces (style);

            if (! missing.isEmpty())
                problems.add (style + ": unplayable " + missing.joinIntoString (","));

            // The writer must report nothing dropped on this kit for the style's own notes.
            DrummerTestEditFixture fixture;
            auto& edit = fixture.get();
            pinBandSeed (edit, 7105);
            auto* track = te::getAudioTracks (edit).getFirst();

            if (track == nullptr)
            {
                problems.add (style + ": no track");
                continue;
            }

            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 2;
            options.params = testObject ({ { "style", style }, { "seed", 501 }, { "engine", "rules" },
                                           { "fills", 0.0 }, { "humanize", 0.0 }, { "followTrackId", "" },
                                           { "drumMap", kitCase.drumMap } });

            if (auto* clip = PlayerController::insertRegion (*track, options))
            {
                const auto digest = PlayerController::inspect (*clip);
                const int dropped = digest.getDynamicObject() != nullptr
                                        ? static_cast<int> (digest.getDynamicObject()->getProperty ("droppedForKit"))
                                        : -1;

                if (dropped != 0)
                    problems.add (style + ": dropped " + juce::String (dropped));
            }
            else
            {
                problems.add (style + ": region did not insert");
            }
        }

        check ("A3-05 ElectronicStylesMapToKitPatchesAndPadMapsResolve ("
                   + problems.joinIntoString ("; ") + ")",
               problems.isEmpty());
    }

    // A3-07 (R20 DR10, Owner Q10 c): the six electronic rules profiles, their measured
    // velocities, the hat roll generator, the per piece complexity keys and the exposed
    // 16th swing value.
    {
        auto electronicRequest = [] (const char* style)
        {
            auto request = baseRequest();
            request.style = style;
            request.bars = 2;
            request.fills = 0.0;
            request.humanize = 0.0;
            request.swing = 0.0;
            request.complexity = 0.5;
            request.intensity = 0.55;
            request.ghostAmount = 0.3;
            return request;
        };

        auto countPitch = [] (const std::vector<DrumNote>& notes, int pitch)
        {
            int count = 0;

            for (const auto& note : notes)
                if (note.pitch == pitch)
                    ++count;

            return count;
        };

        auto hasPitchNear = [&countPitch] (const std::vector<DrumNote>& notes, int pitch, double position)
        {
            juce::ignoreUnused (countPitch);

            for (const auto& note : notes)
                if (note.pitch == pitch && std::abs (note.startBeats - position) < 0.05)
                    return true;

            return false;
        };

        // House: four on the floor, open hats on the offbeats, clap on 2 and 4.
        {
            const auto notes = DrummerGenerator::generate (electronicRequest ("house"));
            int kickBeats = 0;
            int openOffbeats = 0;

            for (int bar = 0; bar < 2; ++bar)
            {
                for (int beat = 0; beat < 4; ++beat)
                    if (hasPitchNear (notes, 36, static_cast<double> (bar) * 4.0 + beat))
                        ++kickBeats;

                for (double off : { 0.5, 1.5, 2.5, 3.5 })
                    if (hasPitchNear (notes, 46, static_cast<double> (bar) * 4.0 + off))
                        ++openOffbeats;
            }

            const int claps = countPitch (notes, 39);
            check ("A3-07 HouseKickEveryBeatOpenOffbeatHatsClapOnTwoAndFour (kick beats "
                       + juce::String (kickBeats) + ", opens " + juce::String (openOffbeats)
                       + ", claps " + juce::String (claps) + ")",
                   kickBeats == 8 && openOffbeats == 8 && claps == 4);
        }

        // Techno: as house, with rides and 16th hats.
        {
            const auto notes = DrummerGenerator::generate (electronicRequest ("techno"));
            int kickBeats = 0;

            for (int bar = 0; bar < 2; ++bar)
                for (int beat = 0; beat < 4; ++beat)
                    if (hasPitchNear (notes, 36, static_cast<double> (bar) * 4.0 + beat))
                        ++kickBeats;

            const int closed = countPitch (notes, 42);
            const int opens = countPitch (notes, 46);
            const int rides = countPitch (notes, 51);
            check ("A3-07 TechnoAddsRidesAndSixteenthHats (kick beats " + juce::String (kickBeats)
                       + ", closed " + juce::String (closed) + ", opens " + juce::String (opens)
                       + ", rides " + juce::String (rides) + ")",
                   kickBeats == 8 && closed >= 16 && opens >= 8 && rides >= 8);
        }

        // Trap: a half time snare on beat 3 and a hat roll in every bar, a half beat window at
        // 1/32 in four steps, v_i = v0 + D * i / n.
        {
            auto request = electronicRequest ("trap");
            const auto notes = DrummerGenerator::generate (request);
            int snaresOnThree = 0;
            std::vector<double> rollStarts;

            for (const auto& note : notes)
            {
                if (note.pitch == 38 && (std::abs (note.startBeats - 2.0) < 0.05
                                         || std::abs (note.startBeats - 6.0) < 0.05))
                    ++snaresOnThree;

                if (note.articulation == "hat.roll")
                    rollStarts.push_back (note.startBeats);
            }

            std::sort (rollStarts.begin(), rollStarts.end());
            bool spacingOk = rollStarts.size() >= 8;

            // The roll is the last half beat of each bar: four 1/32 steps from 3.5 to 3.875.
            for (double start : rollStarts)
            {
                const double inBar = std::fmod (start + 1.0e-9, 4.0);

                if (std::abs (inBar - 3.5) > 0.02 && std::abs (inBar - 3.625) > 0.02
                    && std::abs (inBar - 3.75) > 0.02 && std::abs (inBar - 3.875) > 0.02)
                    spacingOk = false;
            }

            check ("A3-07 TrapHalfTimeSnareOnBeatThreeAndHatRolls (snares " + juce::String (snaresOnThree)
                       + ", rolls " + juce::String (static_cast<int> (rollStarts.size())) + ")",
                   snaresOnThree == 2 && rollStarts.size() == 8 && spacingOk);
        }

        // The roll formula itself: four rising steps over a half beat.
        {
            const auto velocities = DrummerGenerator::hatRollVelocities (80, 24, 4);
            const bool formula = velocities.size() == 4
                                 && velocities[0] == 80 && velocities[1] == 86
                                 && velocities[2] == 92 && velocities[3] == 98;
            check ("A3-07 HatRollVelocityFormula ("
                       + juce::String (velocities.size() > 0 ? velocities[0] : -1) + ","
                       + juce::String (velocities.size() > 1 ? velocities[1] : -1) + ","
                       + juce::String (velocities.size() > 2 ? velocities[2] : -1) + ","
                       + juce::String (velocities.size() > 3 ? velocities[3] : -1) + ")",
                   formula);
        }

        // Drum and bass: a breakbeat at 170 with the kick pushing the and of 2, and the style
        // resolves to normal tempo handling at that speed.
        {
            auto request = electronicRequest ("drumandbass");
            request.bpm = 170.0;
            const auto notes = DrummerGenerator::generate (request);
            int snares = 0;
            bool andOfTwo = false;

            for (const auto& note : notes)
            {
                if (note.pitch == 38)
                    ++snares;

                for (int bar = 0; bar < 2; ++bar)
                    if (note.pitch == 36 && std::abs (note.startBeats - (static_cast<double> (bar) * 4.0 + 1.5)) < 0.05)
                        andOfTwo = true;
            }

            const auto mode = PlayerController::resolvedTempoMode ({}, "drumandbass", 170.0, false, false);
            check ("A3-07 DrumAndBassBreakbeatAtOneSeventy (snares " + juce::String (snares)
                       + ", and of 2 " + juce::String (static_cast<int> (andOfTwo))
                       + ", mode " + mode + ")",
                   snares >= 4 && andOfTwo && mode == "normal");
        }

        // The styles are dedicated profiles and the electronic set is named in one place.
        {
            juce::StringArray notElectronic;

            for (const char* style : { "house", "techno", "trap", "boombap", "ukgarage", "drumandbass" })
                if (! DrummerGenerator::hasDedicatedProfile (style)
                    || ! DrummerGenerator::isElectronicStyle (style))
                    notElectronic.add (style);

            check ("A3-07 SixElectronicStylesHaveDedicatedProfiles ("
                       + notElectronic.joinIntoString (",") + ")",
                   notElectronic.isEmpty());
        }

        // Default Humanize 0.1, the exposed 16th swing value and the swing percentages.
        {
            DrummerTestEditFixture fixture;
            auto& edit = fixture.get();
            pinBandSeed (edit, 7007);
            auto* track = te::getAudioTracks (edit).getFirst();
            juce::StringArray problems;

            for (const char* style : { "house", "techno", "trap", "boombap", "ukgarage", "drumandbass" })
            {
                if (track == nullptr)
                {
                    problems.add ("no track");
                    break;
                }

                PlayerController::InsertOptions options;
                options.type = "drummer";
                options.startBeat = 0.0;
                options.bars = 2;
                options.params = testObject ({ { "style", style }, { "seed", 601 }, { "engine", "rules" },
                                               { "fills", 0.0 }, { "followTrackId", "" } });

                if (auto* clip = PlayerController::insertRegion (*track, options))
                {
                    const auto recipe = PlayerController::getRecipe (*clip);

                    if (std::abs (propertyOf (recipe, "humanize", 0.0).toString().getDoubleValue() - 0.1) > 1.0e-9)
                        problems.add (juce::String (style) + ": humanize "
                                      + propertyOf (recipe, "humanize", 0.0).toString());

                    if (juce::String (style) == "boombap" || juce::String (style) == "ukgarage")
                    {
                        if (! static_cast<bool> (propertyOf (recipe, "swingSixteenths", false)))
                            problems.add (juce::String (style) + ": no 16th swing");
                        if (propertyOf (recipe, "swing", 0.0).toString().getDoubleValue() < 0.2)
                            problems.add (juce::String (style) + ": swing too low");
                    }
                }
                else
                {
                    problems.add (juce::String (style) + ": region did not insert");
                }
            }

            const bool percent = std::abs (PlayerController::mpcSwingPercent (0.0) - 50.0) < 1.0e-9
                                 && std::abs (PlayerController::mpcSwingPercent (1.0) - 66.6667) < 0.01
                                 && PlayerController::mpcSwingPercent (0.5) > 55.0;
            check ("A3-07 ElectronicDefaultsAndSixteenthSwingExposure ("
                       + problems.joinIntoString ("; ") + ")",
                   problems.isEmpty() && percent);
        }

        // Per piece complexity: -1 follows the global value, otherwise it steers its layer.
        {
            auto request = electronicRequest ("funk");
            request.complexity = 0.9;
            request.ghostAmount = 0.8;

            request.kickComplexity = 0.0;
            const int kickLow = countPitch (DrummerGenerator::generate (request), 36);
            request.kickComplexity = 1.0;
            const int kickHigh = countPitch (DrummerGenerator::generate (request), 36);

            request.kickComplexity = -1.0;
            request.hatComplexity = 0.0;
            const int hatLow = countPitch (DrummerGenerator::generate (request), 42);
            request.hatComplexity = 1.0;
            const int hatHigh = countPitch (DrummerGenerator::generate (request), 42);

            request.hatComplexity = -1.0;
            request.snareComplexity = 0.0;
            int ghostLow = 0;
            for (const auto& note : DrummerGenerator::generate (request))
                if (note.articulation == "ghost")
                    ++ghostLow;
            request.snareComplexity = 1.0;
            int ghostHigh = 0;
            for (const auto& note : DrummerGenerator::generate (request))
                if (note.articulation == "ghost")
                    ++ghostHigh;

            request.snareComplexity = -1.0;
            request.percussion = "shaker";
            request.percComplexity = 0.0;
            const int shakerLow = countPitch (DrummerGenerator::generate (request), 70);
            request.percComplexity = 1.0;
            const int shakerHigh = countPitch (DrummerGenerator::generate (request), 70);

            check ("A3-07 PerPieceComplexityKeysSteerTheirLayers (kick "
                       + juce::String (kickLow) + "/" + juce::String (kickHigh) + ", hat "
                       + juce::String (hatLow) + "/" + juce::String (hatHigh) + ", ghost "
                       + juce::String (ghostLow) + "/" + juce::String (ghostHigh) + ", shaker "
                       + juce::String (shakerLow) + "/" + juce::String (shakerHigh) + ")",
                   kickLow < kickHigh && hatLow < hatHigh && ghostLow < ghostHigh
                       && shakerLow < shakerHigh);
        }

        // Measured velocities: the house kick takes its level from the corpus family's slot
        // tables, so it is below the profile's nominal 118 and moves with the seed.
        {
            const auto& stats = GrooveStats::shared();
            bool measured = true;
            double meanKickForLabel = 0.0;

            if (stats.isBuilt())
            {
                const int family = stats.familyIndex ("dance");

                if (family >= 0 && stats.meanVelocity (family, GroovePiece::kick) > 0.0)
                {
                    auto first = electronicRequest ("house");
                    first.seed = 771;
                    auto second = first;
                    second.seed = 772;

                    const auto firstNotes = DrummerGenerator::generate (first);
                    const auto secondNotes = DrummerGenerator::generate (second);
                    double sum = 0.0;
                    int count = 0;
                    bool seedMovesVelocities = false;

                    for (const auto& note : firstNotes)
                        if (note.pitch == 36)
                        {
                            sum += static_cast<double> (note.velocity);
                            ++count;
                        }

                    meanKickForLabel = count > 0 ? sum / static_cast<double> (count) : 0.0;

                    for (const auto& a : firstNotes)
                        for (const auto& b : secondNotes)
                            if (a.pitch == 36 && b.pitch == 36
                                && std::abs (a.startBeats - b.startBeats) < 0.01
                                && a.velocity != b.velocity)
                                seedMovesVelocities = true;

                    measured = meanKickForLabel < 112.0 && seedMovesVelocities;
                }
            }

            check ("A3-07 HouseKickUsesTheMeasuredCorpusLevel (mean " + juce::String (meanKickForLabel, 1) + ")",
                   measured);
        }
    }

    // A3-09 (R20 DR12): per group pattern strings with `.` off, `1` probable and `2` main.
    {
        auto patternRequest = []
        {
            auto request = baseRequest();
            request.style = "rock";
            request.bars = 2;
            request.fills = 0.0;
            request.humanize = 0.0;
            request.swing = 0.0;
            request.complexity = 0.5;
            request.seed = 91;
            return request;
        };

        // 0 kick and snare, 1 hats, 2 cymbals, 3 toms, 4 percussion.
        auto groupOfPitch = [] (int pitch)
        {
            if (pitch == 36 || pitch == 38 || pitch == 39 || pitch == 37 || pitch == 40)
                return 0;
            if (pitch == 42 || pitch == 44 || pitch == 46)
                return 1;
            if (pitch == 49 || pitch == 51 || pitch == 53 || pitch == 52)
                return 2;
            if (pitch == 43 || pitch == 47 || pitch == 50)
                return 3;
            if (pitch == 82 || pitch == 70 || pitch == 54)
                return 4;
            return -1;
        };

        auto cellOf = [] (double startBeats)
        {
            const int bar = static_cast<int> (std::floor (startBeats / 4.0 + 1.0e-9));
            const double inBar = startBeats - static_cast<double> (bar) * 4.0;
            return static_cast<int> (std::llround (inBar * 4.0)) % 16;
        };

        auto hasCell = [&groupOfPitch, &cellOf] (const std::vector<DrumNote>& notes, int group, int cell)
        {
            for (const auto& note : notes)
                if (note.articulation != "cc4" && groupOfPitch (note.pitch) == group
                    && cellOf (note.startBeats) == cell)
                    return true;

            return false;
        };

        // Main cells always play, off cells never, probable cells follow the complexity.
        {
            auto request = patternRequest();
            DrumPattern pattern;
            pattern.bars = 1;
            pattern.cellStrings[0] = "2.1.2.1.2.1.2.1.";
            pattern.cellStrings[1] = "2.1.2.1.2.1.2.1.";
            pattern.cellStrings[2] = "................";
            pattern.cellStrings[3] = "................";
            pattern.cellStrings[4] = "................";
            pattern.velocities[0].assign (16, 0);
            for (int cell : { 0, 4, 8, 12 })
                pattern.velocities[0][static_cast<std::size_t> (cell)] = 111;
            request.pattern = pattern;
            request.complexity = 0.5;
            const auto strict = DrummerGenerator::generate (request);
            request.complexity = 1.0;
            const auto filled = DrummerGenerator::generate (request);

            bool mainsOk = true;
            bool offOk = true;
            bool probableOk = true;

            for (int bar = 0; bar < 2; ++bar)
            {
                for (int cell = 0; cell < 16; ++cell)
                {
                    const auto main = pattern.cellStrings[0][cell];
                    const auto hats = pattern.cellStrings[1][cell];

                    if (main == '2')
                        mainsOk = mainsOk && hasCell (strict, 0, cell)
                                           && hasCell (filled, 0, cell);
                    if (hats == '2')
                        mainsOk = mainsOk && hasCell (strict, 1, cell)
                                           && hasCell (filled, 1, cell);
                    if (main == '.')
                        offOk = offOk && ! hasCell (strict, 0, cell) && ! hasCell (filled, 0, cell);
                    if (hats == '.')
                        offOk = offOk && ! hasCell (strict, 1, cell) && ! hasCell (filled, 1, cell);
                    if (main == '1')
                        probableOk = probableOk && ! hasCell (strict, 0, cell)
                                                 && hasCell (filled, 0, cell);
                    if (hats == '1')
                        probableOk = probableOk && ! hasCell (strict, 1, cell)
                                                 && hasCell (filled, 1, cell);
                }
            }

            for (int group = 2; group < 5; ++group)
                for (const auto& note : filled)
                    if (note.articulation != "cc4" && groupOfPitch (note.pitch) == group)
                        offOk = false;

            // The table velocity lands on every main kick and snare.
            bool velocityOk = true;
            for (const auto& note : strict)
                if (note.articulation != "cc4" && groupOfPitch (note.pitch) == 0
                    && (cellOf (note.startBeats) % 4) == 0 && note.velocity != 111)
                    velocityOk = false;

            // The default mains put a kick on the downbeat and a snare on the backbeat.
            const bool defaultPieces = hasCell (strict, 0, 0) && hasCell (strict, 0, 4)
                                       && [&strict, &cellOf] ()
                                       {
                                           for (const auto& note : strict)
                                               if (note.pitch == 38 && cellOf (note.startBeats) % 4 == 0)
                                                   return true;

                                           return false;
                                       } ();
            int snareCount = 0;
            int firstSnareCell = -1;

            for (const auto& note : strict)
                if (note.pitch == 38)
                {
                    ++snareCount;

                    if (firstSnareCell < 0)
                        firstSnareCell = cellOf (note.startBeats);
                }

            check ("A3-09 PatternMainCellsAlwaysPlayOffCellsNeverProbableFollowComplexity (mains "
                       + juce::String (static_cast<int> (mainsOk)) + ", off "
                       + juce::String (static_cast<int> (offOk)) + ", probable "
                       + juce::String (static_cast<int> (probableOk)) + ", velocity "
                       + juce::String (static_cast<int> (velocityOk)) + ", defaults "
                       + juce::String (static_cast<int> (defaultPieces)) + ", snares "
                       + juce::String (snareCount) + " at " + juce::String (firstSnareCell) + ")",
                   mainsOk && offOk && probableOk && velocityOk && defaultPieces);
        }

        // The offline build ships patterns.json with 6 to 10 neutral patterns per family.
        {
            const auto file = DrummerGenerator::locatePatternsFile();
            juce::StringArray problems;
            int families = 0;
            int patternCount = 0;

            if (! file.existsAsFile())
            {
                problems.add ("patterns.json missing");
            }
            else
            {
                const auto parsed = juce::JSON::parse (file);
                auto* root = parsed.getDynamicObject();

                if (root == nullptr)
                {
                    problems.add ("patterns.json unreadable");
                }
                else
                {
                    if (static_cast<int> (root->getProperty ("version")) != 1)
                        problems.add ("version");

                    if (root->getProperty ("contentHash").toString() != "cb39c8d94974949f")
                        problems.add ("contentHash '" + root->getProperty ("contentHash").toString() + "'");

                    if (auto* familyList = root->getProperty ("families").getArray())
                    {
                        families = familyList->size();

                        for (const auto& familyVar : *familyList)
                        {
                            auto* family = familyVar.getDynamicObject();

                            if (family == nullptr)
                            {
                                problems.add ("family not an object");
                                continue;
                            }

                            auto* patterns = family->getProperty ("patterns").getArray();

                            if (patterns == nullptr || patterns->size() < 6 || patterns->size() > 10)
                            {
                                problems.add (family->getProperty ("family").toString() + ": count");
                                continue;
                            }

                            for (const auto& patternVar : *patterns)
                            {
                                ++patternCount;
                                juce::String error;
                                const auto pattern = DrumPattern::fromVar (patternVar, &error);

                                if (error.isNotEmpty() || pattern.isEmpty() || pattern.cellsPerBar() != 16)
                                    problems.add (family->getProperty ("family").toString() + ": pattern shape");

                                const auto name = patternVar.getDynamicObject() != nullptr
                                                      ? patternVar.getDynamicObject()->getProperty ("name").toString()
                                                      : juce::String();

                                if (! name.contains (" "))
                                    problems.add ("name '" + name + "'");
                            }
                        }
                    }
                }
            }

            check ("A3-09 PatternsFileIsDeterministicAndCoversFamilies (families " + juce::String (families)
                       + ", patterns " + juce::String (patternCount) + ", "
                       + problems.joinIntoString ("; ") + ")",
                   problems.isEmpty() && families == 18 && patternCount >= 108);

            juce::String error;
            const auto rock = DrummerGenerator::patternByName ("rock", "Rock 1", &error);
            check ("A3-09 PatternByNameReadsTheShippedFile", error.isEmpty() && ! rock.isEmpty()
                                                               && rock.cellsPerBar() == 16);
        }
    }

    // A3-10 (R21 P13): a regenerate replaces the SEQUENCE in one undoable swap, so the
    // MidiClip rebinds and one undo restores the exact note list. The 64 bar time is the
    // measured baseline.
    {
        DrummerTestEditFixture fixture;
        auto& edit = fixture.get();
        pinBandSeed (edit, 9011);
        auto* track = te::getAudioTracks (edit).getFirst();

        bool swapOk = false;
        bool rebindOk = false;
        bool undoOk = false;
        bool redoOk = false;
        bool modeOk = false;
        double microsecondsPerRegenerate = 0.0;

        if (track != nullptr)
        {
            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 64;
            options.params = testObject ({ { "style", "rock" }, { "seed", 7001 }, { "engine", "rules" },
                                           { "fills", 0.0 }, { "humanize", 0.0 }, { "followTrackId", "" } });

            if (auto* clip = PlayerController::insertRegion (*track, options))
            {
                const auto beforeSequence = clip->state.getChildWithName (te::IDs::SEQUENCE);
                const auto beforeHash = bakedNotesHash (*clip);
                const int beforeNotes = clip->getSequence().getNumNotes();

                PlayerController::setParameter (*clip, "seed", 7002);
                const auto afterSequence = clip->state.getChildWithName (te::IDs::SEQUENCE);
                const auto afterHash = bakedNotesHash (*clip);
                const int afterNotes = clip->getSequence().getNumNotes();

                swapOk = ! (beforeSequence == afterSequence);
                rebindOk = afterNotes > 0 && afterNotes == clip->getSequence().getNumNotes()
                           && afterHash != beforeHash;

                edit.getUndoManager().undo();
                undoOk = bakedNotesHash (*clip) == beforeHash
                         && clip->getSequence().getNumNotes() == beforeNotes;
                edit.getUndoManager().redo();
                redoOk = bakedNotesHash (*clip) == afterHash
                         && clip->getSequence().getNumNotes() == afterNotes;

                const auto player = clip->state.getChildWithName (PlayerController::playerNode());
                modeOk = player.getProperty ("lastWriteMode").toString() == "batched";

                const auto start = juce::Time::getMillisecondCounterHiRes();

                for (int i = 0; i < 5; ++i)
                    PlayerController::setParameter (*clip, "seed", 7100 + i);

                microsecondsPerRegenerate = (juce::Time::getMillisecondCounterHiRes() - start) * 1000.0 / 5.0;
            }
        }

        check ("A3-10 RegenerateSwapsTheSequenceInOneUndoableStep (swap " + juce::String (static_cast<int> (swapOk))
                   + ", rebind " + juce::String (static_cast<int> (rebindOk))
                   + ", undo " + juce::String (static_cast<int> (undoOk))
                   + ", redo " + juce::String (static_cast<int> (redoOk))
                   + ", mode " + juce::String (static_cast<int> (modeOk))
                   + ", 64 bar " + juce::String (microsecondsPerRegenerate / 1000.0, 2) + " ms)",
               swapOk && rebindOk && undoOk && redoOk && modeOk);
    }

    // A3-04: a requested percussion layer must survive the default auto engine, which
    // otherwise plays a corpus take that has no percussion part.
    {
        DrummerTestEditFixture fixture;
        auto& edit = fixture.get();
        pinBandSeed (edit, 7005);
        auto* track = te::getAudioTracks (edit).getFirst();
        int shakers = 0;

        if (track != nullptr)
        {
            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 4;
            options.params = testObject ({ { "style", "rock" }, { "seed", 41 }, { "engine", "auto" },
                                           { "fills", 0.0 }, { "humanize", 0.08 }, { "swing", 0.0 },
                                           { "followTrackId", "" }, { "drumMap", "gm" },
                                           { "percussion", "shaker" } });

            if (auto* clip = PlayerController::insertRegion (*track, options))
                for (const auto& note : bakedNotesOf (*clip))
                    if (note.pitch == 82)
                        ++shakers;
        }

        const bool libraryLoaded = GrooveLibrary::shared().isLoaded();
        check ("A3-04 LayeredPercussionPlaysOnTheAutoEngine (shakers " + juce::String (shakers)
                   + ", library " + juce::String (static_cast<int> (libraryLoaded)) + ")",
               ! libraryLoaded || shakers > 0);
    }

    checkHardening (check);
    checkSp3Claims (check);
    checkW02Claims (check);
}

} // namespace kantus::tests
