#include "engine/DrumGrooveEngine.h"

#include "engine/DrumFillPlan.h"
#include "engine/DrumMap.h"
#include "engine/GrooveStats.h"
#include "engine/StrongBeats.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace kantus {

namespace {

constexpr int kTicksPerBeat = 480;
constexpr int kBeatsPerBar = 4;
constexpr double kBarBeats = 4.0;
constexpr int kLandingTick = 1860;
constexpr int kLandingCeilingTick = 1800;
constexpr int kDrumChannel = 10;
constexpr double kWindowMs = 15.0;
constexpr double kMaxOffsetMs = 45.0;
constexpr int kSemiOpenness = 80;      // the o' value of a semi open hat (band 24..96)
constexpr int kOpennessJump = 12;
constexpr int kCc4Closed = 110;
constexpr int kCc4Pitch = 4;

// A-06 (R20 DR6): openness is normalised per performance. o' = 255 * (o - oRest - 8) / (255 - oRest - 8).
// A closed hat is labelled open at or above kOpenLabelOpen, and semi from kOpenLabelOpen up to
// kOpenLabelSemi. Both are UNVERIFIED A/B values: tune them against the taken kit samples.
constexpr int kOpenLabelOpen = 24;
constexpr int kOpenLabelSemi = 96;
constexpr int kOpennessRestPad = 8;
constexpr double kCc4LeadMs = 5.0;

// Measured swing: the mean position of the off-eighth onsets inside their beat, as a
// fraction of the beat. Even eighths sit at 0.5, a triplet feel at two thirds. A
// performance is treated as swung when its measured off-eighth reaches this position.
constexpr double kStraightSwingRatio = 0.5;
constexpr double kSwungSwingRatio = 0.58;
constexpr double kOffbeatWindowLow = 0.45;
constexpr double kOffbeatWindowHigh = 0.72;
constexpr double kTripletSwingRatio = 2.0 / 3.0;

// Complexity bands: below kSparseComplexity the groove thins to its core, above kRichComplexity every
// embellishment is kept and the selection leans toward busier performances.
constexpr double kSparseComplexity = 0.35;
constexpr double kRichComplexity = 0.65;

// A2-01 (R20 DR3): synthesised ghosts. A ghost never sits within a 32nd (60 ticks) of an existing
// snare or of a flam, the slot right after a backbeat takes a 0.3 weight (the measured ghost
// probability there overstates it), and the corpus ghost family tops out under 50.
constexpr double kGhostClearBeats = 0.125;
constexpr double kGhostAfterBackbeatWeight = 0.3;
constexpr int kGhostVelocityCap = 49;

/** 2H-A05: hits quieter than this are inaudible, so a sparse slot falls back to the pooled
    piece level. UNVERIFIED floor, shared with the rules engine. */
constexpr int kMeasuredVelocityFloor = 15;

// A2-02 (R20 S3): the measured sixteenth lean is applied at 0.6 of its measured size, because the
// measured means include the grid snapping error of the extraction (UNVERIFIED, Owner A/B decides).
constexpr double kLeanDepth = 0.6;

std::uint32_t u32 (int value) noexcept
{
    return static_cast<std::uint32_t> (value);
}

/** 2H-A11: "Verse 1" and "Verse 2" are the same section for the occurrence shift, so a
    repeated named section advances its phrase instead of restarting the run. */
juce::String normalisedSectionName (const juce::String& name)
{
    return name.trim().removeCharacters ("0123456789").trim();
}

double clamp01 (double value) noexcept
{
    return juce::jlimit (0.0, 1.0, value);
}

/** A 16th position that falls on a straight 8th (frac 0 or one half of a beat). */
bool onEighthGrid (double frac) noexcept
{
    return std::abs (frac) < 1.0e-3 || std::abs (frac - 0.5) < 1.0e-3;
}

/** Kicks kept in a sparse groove: beats 1 and 3, and the "and" of 2 and 4. */
bool keepsSparseKick (double inBar) noexcept
{
    return std::abs (inBar) < 1.0e-3 || std::abs (inBar - 2.0) < 1.0e-3
        || std::abs (inBar - 1.5) < 1.0e-3 || std::abs (inBar - 3.5) < 1.0e-3;
}

/** A-05: how strongly a followed kick on a 16th slot pulls a new kick in. The ands of 2
    and 4 are softer than the four downbeats. UNVERIFIED tuning, the Owner A/B decides. */
double kickOnsetWeight (int slotInBar) noexcept
{
    if (slotInBar == 0)
        return 1.0;

    if (slotInBar == 4 || slotInBar == 12)
        return 0.8;

    if (slotInBar == 8)
        return 0.7;

    return 0.55;
}

juce::String lowerTrimmed (const juce::String& text)
{
    return text.trim().toLowerCase();
}

//==============================================================================
// Styles and families

struct StyleFamilies
{
    const char* style;
    const char* families[4];
};

constexpr StyleFamilies kStyleFamilies[] =
{
    { "rock",        { "rock", nullptr, nullptr, nullptr } },
    { "pop",         { "pop", "rock", "soul", nullptr } },
    { "funk",        { "funk", nullptr, nullptr, nullptr } },
    { "soul",        { "soul", "funk", "gospel", nullptr } },
    { "hiphop",      { "hiphop", nullptr, nullptr, nullptr } },
    { "jazz",        { "jazz", nullptr, nullptr, nullptr } },
    { "latin",       { "latin", "afrocuban", nullptr, nullptr } },
    { "afrobeat",    { "afrobeat", "highlife", "funk", nullptr } },
    { "electronic",  { "dance", "hiphop", nullptr, nullptr } },
    { "gospel",      { "gospel", "soul", "funk", nullptr } },
    { "blues",       { "blues", "neworleans", "jazz", "rock" } },
    { "reggae",      { "reggae", nullptr, nullptr, nullptr } },
    { "neworleans",  { "neworleans", nullptr, nullptr, nullptr } },
    { "punk",        { "punk", "rock", nullptr, nullptr } },
    { "ballad",      { "rock", "soul", "pop", "blues" } },
    { "country",     { "country", "rock", nullptr, nullptr } },
    { "disco",       { "dance", "funk", nullptr, nullptr } },
    { "shuffle",     { "blues", "neworleans", "rock", nullptr } },
    { "halftimerock", { "rock", "pop", nullptr, nullptr } },
    { "motown",      { "soul", "funk", "pop", nullptr } },
    { "neosoul",     { "soul", "hiphop", "funk", "gospel" } },
    { "bossa",       { "latin", "afrocuban", nullptr, nullptr } },
    { "samba",       { "latin", "afrocuban", nullptr, nullptr } },
    // A3-07: the electronic rules profiles measure their table velocities from these families.
    { "house",       { "dance", "funk", nullptr, nullptr } },
    { "techno",      { "dance", nullptr, nullptr, nullptr } },
    { "trap",        { "hiphop", "dance", nullptr, nullptr } },
    { "boombap",     { "hiphop", "soul", nullptr, nullptr } },
    { "ukgarage",    { "hiphop", "dance", nullptr, nullptr } },
    { "drumandbass", { "funk", "hiphop", nullptr, nullptr } },
    { "electro",     { "dance", "hiphop", nullptr, nullptr } },
    { "lofi",        { "hiphop", "soul", nullptr, nullptr } },
    { "minimal",     { "dance", nullptr, nullptr, nullptr } },
};

std::vector<juce::String> familyNamesFor (const juce::String& style)
{
    std::vector<juce::String> names;
    const auto key = lowerTrimmed (style);

    for (const auto& row : kStyleFamilies)
    {
        if (key != juce::String (row.style))
            continue;

        for (const char* family : row.families)
            if (family != nullptr)
                names.emplace_back (family);
    }

    return names;
}

bool isSwungFamily (const juce::String& family)
{
    return family == "jazz" || family == "blues" || family == "neworleans";
}

//==============================================================================
// Pieces

bool isHatPiece (GroovePiece piece) noexcept
{
    return piece == GroovePiece::hatClosed || piece == GroovePiece::hatOpen || piece == GroovePiece::hatPedal;
}

bool isRidePiece (GroovePiece piece) noexcept
{
    return piece == GroovePiece::ride || piece == GroovePiece::rideBell;
}

bool isCrashPiece (GroovePiece piece) noexcept
{
    return piece == GroovePiece::crash || piece == GroovePiece::crash2;
}

bool isTomPiece (GroovePiece piece) noexcept
{
    return piece == GroovePiece::tomHigh || piece == GroovePiece::tomMid || piece == GroovePiece::tomLow;
}

bool isSnarePiece (GroovePiece piece) noexcept
{
    return piece == GroovePiece::snare || piece == GroovePiece::snareRim || piece == GroovePiece::sideStick;
}

/** Hands: snares, hats except the pedal, toms, crashes and rides. */
bool isHandPiece (GroovePiece piece) noexcept
{
    if (isHatPiece (piece))
        return piece != GroovePiece::hatPedal;

    return isSnarePiece (piece) || isCrashPiece (piece) || isRidePiece (piece) || isTomPiece (piece);
}

int pitchOf (GroovePiece piece) noexcept
{
    switch (piece)
    {
        case GroovePiece::kick:       return 36;
        case GroovePiece::snare:      return 38;
        case GroovePiece::snareRim:   return 40;
        case GroovePiece::sideStick:  return 37;
        case GroovePiece::hatClosed:  return 42;
        case GroovePiece::hatOpen:    return 46;
        case GroovePiece::hatPedal:   return 44;
        case GroovePiece::tomHigh:    return 50;
        case GroovePiece::tomMid:     return 47;
        case GroovePiece::tomLow:     return 43;
        case GroovePiece::crash:      return 49;
        case GroovePiece::crash2:     return 57;
        case GroovePiece::ride:       return 51;
        case GroovePiece::rideBell:   return 53;
    }

    return 36;
}

/** Hit lengths in beats. Open hats are resolved separately, up to the next hat. */
double baseLengthOf (GroovePiece piece) noexcept
{
    if (isHatPiece (piece))
        return 0.12;

    if (isTomPiece (piece))
        return 0.3;

    if (isCrashPiece (piece) || isRidePiece (piece))
        return 1.0;

    return 0.2;
}

/** Hi-hat openness on the 0..255 scale after the per performance normalisation of A-06.
    Closed hats compare against the take's own resting openness, so a kit that sits at 40
    reads as closed rather than half open. */
int normalisedOpenness (GroovePiece piece, int openness, int rest) noexcept
{
    if (piece != GroovePiece::hatClosed && piece != GroovePiece::hatOpen)
        return 0;

    const int raw = piece == GroovePiece::hatOpen ? (openness > 0 ? juce::jlimit (0, 255, openness) : 255)
                                                 : juce::jlimit (0, 255, openness);
    const double denominator = 255.0 - static_cast<double> (rest) - kOpennessRestPad;

    if (denominator <= 0.0)
        return raw > rest ? 255 : 0;

    return juce::jlimit (0, 255, static_cast<int> (std::lround (
        (static_cast<double> (raw) - static_cast<double> (rest) - kOpennessRestPad)
            * 255.0 / denominator)));
}

/** A-06 labels: 0 closed, 1 semi, 2 open, from the normalised openness o'. */
int opennessLabel (int normalised) noexcept
{
    if (normalised >= kOpenLabelSemi)
        return 2;

    return normalised >= kOpenLabelOpen ? 1 : 0;
}

//==============================================================================
// Timing

struct GridPoint
{
    int tick = 0;
    double offsetMs = 0.0;
};

int nearestMultiple (int value, int step) noexcept
{
    return static_cast<int> (std::floor (static_cast<double> (value) / step + 0.5)) * step;
}

double offsetMsFor (int tick, int grid, double sourceBpm) noexcept
{
    const double ms = static_cast<double> (tick - grid) / kTicksPerBeat * 60000.0 / juce::jmax (20.0, sourceBpm);
    return juce::jlimit (-kMaxOffsetMs, kMaxOffsetMs, ms);
}

/** Nearest grid point: multiples of 120 ticks, or for swung feels the nearer of 160 and 120. */
GridPoint gridFor (int tick, bool swungGrid, double sourceBpm) noexcept
{
    int grid = nearestMultiple (tick, 120);

    if (swungGrid)
    {
        const int alternative = nearestMultiple (tick, 160);

        if (std::abs (tick - alternative) < std::abs (tick - grid))
            grid = alternative;
    }

    return GridPoint { grid, offsetMsFor (tick, grid, sourceBpm) };
}

double tempoTarget (const DrummerRequest& request, const BandContext& context) noexcept
{
    double target = juce::jmax (20.0, context.pocket.bpm);

    if (request.halfTime)
        target *= 0.5;
    else if (request.doubleTime)
        target *= 2.0;

    return target;
}

//==============================================================================
// Corpus helpers

/** Non fillish phrases of a performance, as global phrase indices in recorded order. */
std::vector<int> playablePhrases (const GrooveLibrary& library, int performance)
{
    std::vector<int> out;
    const auto& perf = library.performances()[static_cast<size_t> (performance)];
    const auto& phrases = library.phrases();

    for (int i = perf.firstPhrase; i < perf.firstPhrase + perf.phraseCount; ++i)
        if (! phrases[static_cast<size_t> (i)].fillish)
            out.push_back (i);

    return out;
}

/** A-06: median openness of a performance's closed hats, the oRest of the take. */
int closedHatRestOpenness (const GrooveLibrary& library, int performance)
{
    std::vector<int> values;

    for (int index : playablePhrases (library, performance))
    {
        const auto& phrase = library.phrases()[static_cast<std::size_t> (index)];
        const GrooveEvent* events = library.phraseEvents (phrase);

        for (int e = 0; events != nullptr && e < phrase.eventCount; ++e)
            if (events[e].piece == GroovePiece::hatClosed)
                values.push_back (static_cast<int> (events[e].openness));
    }

    if (values.empty())
        return 0;

    std::sort (values.begin(), values.end());
    return values[values.size() / 2];
}

/** K1: the take's pocket, the median offset of its kicks and snares from the grid in ms.
    A take that sits early or late as a whole is a property of that session, not of the
    style, so the renderer subtracts it and keeps only the push and pull around it. Feel
    then moves the groove on purpose. Clamped so a wrongly gridded take cannot shift far. */
double takePocketMs (const GrooveLibrary& library, int performance, bool swungGrid, double* spreadMs)
{
    const auto& perf = library.performances()[static_cast<size_t> (performance)];
    std::vector<double> offsets;

    for (int index : playablePhrases (library, performance))
    {
        const auto& phrase = library.phrases()[static_cast<std::size_t> (index)];
        const GrooveEvent* events = library.phraseEvents (phrase);

        for (int e = 0; events != nullptr && e < phrase.eventCount; ++e)
            if (events[e].piece == GroovePiece::kick || events[e].piece == GroovePiece::snare)
                offsets.push_back (gridFor (events[e].tick, swungGrid, perf.bpm).offsetMs);
    }

    // K1.5: a loose take gives no pocket; see DrumGrooveEngine::pocketCentreFor.
    return DrumGrooveEngine::pocketCentreFor (std::move (offsets), spreadMs);
}

/** Mean position of the off-eighth onsets of a performance's playable phrases, as a
    fraction of the beat: 0.5 for even eighths, about two thirds for a triplet feel.
    Falls back to even eighths when the phrases hold no off-eighth. */
double measuredSwingRatio (const GrooveLibrary& library, int performance){
    const auto& phrases = library.phrases();
    double sum = 0.0;
    int count = 0;

    for (int index : playablePhrases (library, performance))
    {
        const auto& phrase = phrases[static_cast<size_t> (index)];
        const GrooveEvent* events = library.phraseEvents (phrase);

        if (events == nullptr)
            continue;

        for (int e = 0; e < phrase.eventCount; ++e)
        {
            const int tickInBeat = ((events[e].tick % kTicksPerBeat) + kTicksPerBeat) % kTicksPerBeat;
            const double inBeat = static_cast<double> (tickInBeat) / kTicksPerBeat;

            if (inBeat < kOffbeatWindowLow || inBeat >= kOffbeatWindowHigh)
                continue;

            sum += inBeat;
            ++count;
        }
    }

    return count > 0 ? sum / static_cast<double> (count) : kStraightSwingRatio;
}

/** Kick, hi-hat or ride: a performance without any of them is a colour part, not a groove. */
bool hasCoreGroovePiece (GroovePiece piece) noexcept
{
    return piece == GroovePiece::kick || isHatPiece (piece) || isRidePiece (piece);
}

/** Percentile rank of each value among all values, 0 for the lowest, 1 for the highest. */
std::vector<double> percentileRanks (const std::vector<double>& values)
{
    const auto n = values.size();
    std::vector<double> ranks (n, 0.5);

    if (n < 2)
        return ranks;

    std::vector<size_t> order (n);
    for (size_t i = 0; i < n; ++i)
        order[i] = i;

    std::sort (order.begin(), order.end(), [&values] (size_t a, size_t b)
    {
        return values[a] < values[b];
    });

    size_t below = 0;
    for (size_t k = 0; k < n; ++k)
    {
        if (k > 0 && values[order[k - 1]] < values[order[k]])
            below = k;
        ranks[order[k]] = static_cast<double> (below) / static_cast<double> (n - 1);
    }

    return ranks;
}

double phraseBusyness (const GroovePhrase& phrase) noexcept
{
    return 0.5 * phrase.density + 0.5 * phrase.syncopation;
}

/** Styles whose defining feel is a snare backbeat on beats 2 and 4. */
bool isBackbeatStyle (const juce::String& style)
{
    const auto key = lowerTrimmed (style);
    return key == "rock" || key == "pop" || key == "soul" || key == "funk" || key == "hiphop"
        || key == "punk" || key == "ballad" || key == "country" || key == "disco";
}

/** Share of a performance's playable phrases that put a snare (or rim) on both backbeats. */
double backbeatShare (const GrooveLibrary& library, int performance)
{
    const auto playable = playablePhrases (library, performance);
    int both = 0;

    for (int index : playable)
    {
        const auto& phrase = library.phrases()[static_cast<size_t> (index)];
        const GrooveEvent* events = library.phraseEvents (phrase);

        if (events == nullptr)
            continue;

        bool onTwo = false;
        bool onFour = false;

        for (int e = 0; e < phrase.eventCount; ++e)
        {
            if (events[e].piece != GroovePiece::snare && events[e].piece != GroovePiece::snareRim)
                continue;

            onTwo = onTwo || std::abs (events[e].tick - kTicksPerBeat) <= 48;
            onFour = onFour || std::abs (events[e].tick - 3 * kTicksPerBeat) <= 48;
        }

        if (onTwo && onFour)
            ++both;
    }

    return playable.empty() ? 0.0 : static_cast<double> (both) / static_cast<double> (playable.size());
}

//==============================================================================
// Performance choice

struct Candidate
{
    int performance = 0;
    int familyIndex = 0;
    int drummer = 0;
    double busy = 0.0;
    double velocity = 0.0;
    double busyRank = 0.5;
    double velRank = 0.5;
    double score = 0.0;
    bool pedalLed = false;           // the most used hat or ride piece is the pedal hat
};

struct Pick
{
    bool found = false;
    int performance = -1;
    int familyIndex = 0;
    double busyRank = 0.5;
    double velRank = 0.5;
};

Pick choosePerformance (const DrummerRequest& request, const BandContext& context, const GrooveLibrary& library,
                        const DrumGrooveOptions& options, const std::vector<int>& familyStyles, std::uint32_t seed)
{
    std::vector<Candidate> all;
    const auto& performances = library.performances();
    const auto& phrases = library.phrases();

    for (size_t familyIndex = 0; familyIndex < familyStyles.size(); ++familyIndex)
    {
        for (size_t p = 0; p < performances.size(); ++p)
        {
            const auto& perf = performances[p];

            if (perf.styleIndex != familyStyles[familyIndex])
                continue;

            const auto playable = playablePhrases (library, static_cast<int> (p));

            if (playable.empty())
                continue;

            double density = 0.0;
            double sync = 0.0;
            double velocity = 0.0;
            bool hasCore = false;
            int closedCount = 0;
            int openCount = 0;
            int rideCount = 0;
            int pedalCount = 0;

            for (int index : playable)
            {
                const auto& phrase = phrases[static_cast<size_t> (index)];
                density += phrase.density;
                sync += phrase.syncopation;
                velocity += phrase.meanVelocity;

                if (const GrooveEvent* events = library.phraseEvents (phrase))
                    for (int e = 0; e < phrase.eventCount; ++e)
                    {
                        if (hasCoreGroovePiece (events[e].piece))
                            hasCore = true;

                        switch (events[e].piece)
                        {
                            case GroovePiece::hatClosed: ++closedCount; break;
                            case GroovePiece::hatOpen:   ++openCount; break;
                            case GroovePiece::ride:
                            case GroovePiece::rideBell:  ++rideCount; break;
                            case GroovePiece::hatPedal:  ++pedalCount; break;
                            default: break;
                        }
                    }
            }

            // A groove without kick, hi-hat or ride cannot carry a song, whatever its style.
            if (! hasCore)
                continue;

            const double n = static_cast<double> (playable.size());
            Candidate candidate;
            candidate.performance = static_cast<int> (p);
            candidate.familyIndex = static_cast<int> (familyIndex);
            candidate.drummer = perf.drummer;
            candidate.busy = 0.5 * density / n + 0.5 * sync / n;
            candidate.velocity = velocity / n;

            // N3: the timekeeper is the piece used most. A pedal hat led groove is a soft foot chick, not a timekeeper.
            candidate.pedalLed = pedalCount > juce::jmax (closedCount, openCount, rideCount);
            all.push_back (candidate);
        }
    }

    if (options.drummer != 0)
    {
        const bool anyPinned = std::any_of (all.begin(), all.end(),
                                            [&options] (const Candidate& c) { return c.drummer == options.drummer; });

        if (anyPinned)
            all.erase (std::remove_if (all.begin(), all.end(),
                                       [&options] (const Candidate& c) { return c.drummer != options.drummer; }),
                       all.end());
    }

    // Backbeat feels need a snare on beats 2 and 4: drop performances whose phrases mostly lack one,
    // unless that leaves nothing to play. Applied after the persona pin, so a pin still holds.
    if (isBackbeatStyle (request.style))
    {
        constexpr double kMinBackbeatShare = 0.8;
        const bool anyBackbeat = std::any_of (all.begin(), all.end(), [&library] (const Candidate& c)
        {
            return backbeatShare (library, c.performance) >= kMinBackbeatShare;
        });

        if (anyBackbeat)
            all.erase (std::remove_if (all.begin(), all.end(), [&library] (const Candidate& c)
                       {
                           return backbeatShare (library, c.performance) < kMinBackbeatShare;
                       }),
                       all.end());
    }

    // N3: a style with a pop, rock or funk family prefers a take whose timekeeper is the closed hat or
    // ride. A pedal hat led take (a soft foot chick) is dropped while such a take is available.
    {
        const bool timekeeperStyle = std::any_of (familyStyles.begin(), familyStyles.end(), [&library] (int styleIndex)
        {
            if (styleIndex < 0)
                return false;

            const auto& name = library.styles()[styleIndex];
            return name == "pop" || name == "rock" || name == "funk";
        });

        const bool anyKeeper = std::any_of (all.begin(), all.end(), [] (const Candidate& c) { return ! c.pedalLed; });

        if (timekeeperStyle && anyKeeper)
            all.erase (std::remove_if (all.begin(), all.end(), [] (const Candidate& c) { return c.pedalLed; }),
                       all.end());
    }

    if (all.empty())
        return {};

    std::vector<double> busy;
    std::vector<double> velocity;

    for (const auto& candidate : all)
    {
        busy.push_back (candidate.busy);
        velocity.push_back (candidate.velocity);
    }

    const auto busyRanks = percentileRanks (busy);
    const auto velRanks = percentileRanks (velocity);

    const double complexity = clamp01 (request.complexity);
    const double intensity = clamp01 (request.intensity);
    const double target = tempoTarget (request, context);
    const bool ballad = lowerTrimmed (request.style) == "ballad";

    Pick pick;
    double best = -1.0;

    for (size_t i = 0; i < all.size(); ++i)
    {
        auto& candidate = all[i];
        candidate.busyRank = busyRanks[i];
        candidate.velRank = velRanks[i];

        const auto& perf = performances[static_cast<size_t> (candidate.performance)];
        const double bpm = juce::jmax (1.0, static_cast<double> (perf.bpm));
        const double x = std::log (bpm / target) / 0.25;
        double penalty = x * x;

        if (ballad && target > 95.0)
            penalty *= 2.0;

        const double tempoFit = std::exp (-penalty);
        const double familyWeight = candidate.familyIndex == 0 ? 1.0 : 0.6;
        const double jitter = players::unit (seed, u32 (candidate.performance), players::tag ("perf"));

        candidate.score = familyWeight * (0.4 + tempoFit)
                        * (1.3 - std::abs (candidate.busyRank - complexity))
                        * (1.5 - 0.8 * std::abs (candidate.velRank - intensity))
                        * (0.6 + 0.8 * jitter)
                        * std::pow (0.2 + candidate.busyRank, 6.0 * (complexity - 0.5));   // steers toward busy or sparse

        if (candidate.score > best)
        {
            best = candidate.score;
            pick.found = true;
            pick.performance = candidate.performance;
            pick.familyIndex = candidate.familyIndex;
            pick.busyRank = candidate.busyRank;
            pick.velRank = candidate.velRank;
        }
    }

    return pick;
}

//==============================================================================
// Rendering

struct Hit
{
    GroovePiece piece = GroovePiece::kick;
    int bar = 0;
    int tick = 0;
    double grid = 0.0;      // region beat on the output grid, before feel and humanize
    double beat = 0.0;      // performed region beat
    int velocity = 100;
    int openness = 0;
    bool fill = false;      // articulation "fill"
    bool fixed = false;     // placed by a fill landing or a crash, never removed by a later pass
    bool conformed = false; // placed or snapped by the follow kick conform
    bool dead = false;
};

/** N3b: one template bar of a section, bar relative (bar 0, with grid and beat counted from the bar start). Its
    hits are the live hits of the source bar, ghosts and velocities included. */
struct BarTemplate
{
    bool valid = false;
    int phrase = -1;
    std::vector<Hit> hits;
};

/** N3b: a section's two templates, one per figure parity (barInSection % 2). */
struct SectionTemplate
{
    std::array<BarTemplate, 2> parity;
};

struct FillPool
{
    std::vector<int> indices;     // global fill indices
    std::vector<double> ranks;    // density percentile among the pool
};

/** N4b: a template bar as a var, for the cross-region memory a later region of the track reads. Each hit keeps
    every field the replay uses. */
juce::var templateToVar (const BarTemplate& templ, int steps)
{
    juce::Array<juce::var> hits;

    for (const auto& hit : templ.hits)
    {
        juce::Array<juce::var> item;
        item.add (static_cast<int> (hit.piece));
        item.add (hit.bar);
        item.add (hit.tick);
        item.add (hit.grid);
        item.add (hit.beat);
        item.add (hit.velocity);
        item.add (hit.openness);
        item.add (hit.fill ? 1 : 0);
        item.add (hit.fixed ? 1 : 0);
        item.add (hit.conformed ? 1 : 0);
        item.add (hit.dead ? 1 : 0);
        hits.add (juce::var (item));
    }

    auto* object = new juce::DynamicObject();
    object->setProperty ("steps", steps);
    object->setProperty ("phrase", templ.phrase);
    object->setProperty ("hits", juce::var (hits));
    return juce::var (object);
}

/** N4b: reads one carried template back. False when it does not fit this region (another bar length, or a damaged
    entry). */
bool templateFromVar (const juce::var& value, int steps, BarTemplate& templ)
{
    const auto* object = value.getDynamicObject();

    if (object == nullptr || static_cast<int> (object->getProperty (juce::Identifier ("steps"))) != steps)
        return false;

    const auto* hits = object->getProperty (juce::Identifier ("hits")).getArray();

    if (hits == nullptr || hits->isEmpty())
        return false;

    BarTemplate loaded;
    loaded.valid = true;
    loaded.phrase = static_cast<int> (object->getProperty (juce::Identifier ("phrase")));

    for (const auto& item : *hits)
    {
        const auto* fields = item.getArray();

        if (fields == nullptr || fields->size() != 11)
            return false;

        Hit hit;
        hit.piece = static_cast<GroovePiece> (static_cast<int> (fields->getUnchecked (0)));
        hit.bar = static_cast<int> (fields->getUnchecked (1));
        hit.tick = static_cast<int> (fields->getUnchecked (2));
        hit.grid = static_cast<double> (fields->getUnchecked (3));
        hit.beat = static_cast<double> (fields->getUnchecked (4));
        hit.velocity = static_cast<int> (fields->getUnchecked (5));
        hit.openness = static_cast<int> (fields->getUnchecked (6));
        hit.fill = static_cast<int> (fields->getUnchecked (7)) != 0;
        hit.fixed = static_cast<int> (fields->getUnchecked (8)) != 0;
        hit.conformed = static_cast<int> (fields->getUnchecked (9)) != 0;
        hit.dead = static_cast<int> (fields->getUnchecked (10)) != 0;
        loaded.hits.push_back (hit);
    }

    templ = loaded;
    return true;
}

/** N4b: the key a template is saved under: the hex of its figure key, the same key the bass uses. */
juce::String templateKeyText (std::uint32_t key)
{
    return juce::String::toHexString (static_cast<juce::uint64> (key));
}

class Renderer
{
public:
    Renderer (const DrummerRequest& r, const BandContext& c, const GrooveLibrary& l)
        : request (r), context (c), library (l)
    {
    }

    // Configuration, set by generate() before rendering.
    std::uint32_t seed = 1;
    int bars = 1;
    int spanBars = 2;
    double timeScale = 1.0;
    double realBpm = 120.0;
    double humanScale = 1.0;
    double feelMs = 0.0;
    double pocketCentreMs = 0.0;          // K1: the chosen take's median kick/snare offset
    double pocketSpreadMs = 0.0;          // K1.5: the interquartile range of those offsets
    double feel = 0.0;
    double complexity = 0.5;
    double intensity = 0.5;
    double dynamics = 0.5;
    double ghostAmount = 0.0;
    double fillAmount = 0.0;
    double fillComplexity = 0.5;
    double variation = 0.0;
    double sourceSwingRatio = kStraightSwingRatio;
    bool ballad = false;
    bool swungGrid = false;
    int drummer = 0;
    int performanceIndex = -1;            // N8: chosen performance index for in-context fill harvesting
    int performanceBpm = 120;
    double busyRank = 0.5;
    double velRank = 0.5;
    double kickComplexity = -1.0;
    double snareComplexity = -1.0;
    double hatComplexity = -1.0;
    double followStrength = 0.0;
    int familyIndex = -1;                 // the corpus family of the chosen performance
    juce::String style;                   // N7B: the requested style, for the fill plan budget
    const GrooveStats* stats = nullptr;   // measured tables, for conform velocities
    int restOpenness = 0;                 // A-06: the take's resting closed hat openness
    std::vector<int> familyStyles;
    std::vector<PhraseBar> plan;          // N3: the phrase plan of the region, shared with the other players
    // N3b: bar templates. Each section keeps one template per figure parity (barInSection % 2), taken from
    // the section's first anchor bar of that parity. sourceOfBar marks those source bars (parity, or -1).
    std::map<int, SectionTemplate> sectionTemplates;
    std::map<int, std::array<int, 2>> sourceBars;    // section index -> first anchor bar of each parity, -1 if none
    std::vector<int> sourceOfBar;
    std::vector<int> variedBars;                     // N3b: the varied bars replayed from a template, in bar order

    // Outputs of the rendering.
    std::vector<int> usedPhrases;
    std::vector<int> fillsUsed;
    int inContextFillsUsed = 0;

    bool barLaysOut (int bar) const noexcept
    {
        return bar >= 0 && static_cast<size_t> (bar) < context.decisions.layOut.size()
            && context.decisions.layOut[static_cast<size_t> (bar)];
    }

    /** N3: the phrase role of a region bar. A bar the plan does not reach plays as a varied bar. */
    PhraseRole roleOf (int bar) const noexcept
    {
        return bar >= 0 && static_cast<size_t> (bar) < plan.size() ? plan[static_cast<size_t> (bar)].role
                                                                    : PhraseRole::varied;
    }

    bool anchorBar (int bar) const noexcept
    {
        return bar >= 0 && static_cast<size_t> (bar) < plan.size()
            && plan[static_cast<size_t> (bar)].role == PhraseRole::anchor;
    }

    /** N3: the key a bar's random draws use. An anchor bar keys by its section figure, so anchor bars that
        share a figure draw the same events; every other bar keys by its absolute bar, as before. */
    std::uint32_t drawKey (int bar) const noexcept
    {
        if (anchorBar (bar))
            return plan[static_cast<size_t> (bar)].figureKey;

        return u32 (context.regionStartBar + bar);
    }

    bool fillOwnedByOther (int bar) const noexcept
    {
        if (bar < 0 || static_cast<size_t> (bar) >= context.decisions.fillOwner.size())
            return false;

        const auto owner = context.decisions.fillOwner[static_cast<size_t> (bar)];
        return owner != FillOwner::none && owner != FillOwner::drums;
    }

    void prepareBars()
    {
        plan = context.phrasePlan();

        const auto n = static_cast<size_t> (bars);
        ixBar.assign (n, 0.5);
        cxBar.assign (n, 0.5);
        sectionOfBar.assign (n, 0);
        liftBar.assign (n, false);
        softBar.assign (n, false);
        simplifyBar.assign (n, false);
        thinBar.assign (n, false);
        landingBar.assign (n, false);

        for (int bar = 0; bar < bars; ++bar)
        {
            const auto b = static_cast<size_t> (bar);
            const double start = bar * kBarBeats;
            const double energy = context.energyAt (start + 0.01);
            const double cx = clamp01 (complexity + (energy - 0.5) * 0.35);
            const double ix = clamp01 (intensity + (energy - 0.5) * 0.5);

            const SectionSpan* section = context.sectionAt (start);
            const SectionRole role = section != nullptr ? section->role : SectionRole::generic;
            sectionOfBar[b] = section != nullptr ? static_cast<int> (section - context.sections.data()) : 0;

            cxBar[b] = cx;
            ixBar[b] = ix;
            liftBar[b] = (ix > 0.75 && (role == SectionRole::chorus || role == SectionRole::solo)) || ix > 0.85;
            softBar[b] = ix < 0.25;
            simplifyBar[b] = ((busyRank - cx) > 0.25 && cx <= kRichComplexity) || fillOwnedByOther (bar);
            thinBar[b] = cx < kSparseComplexity;
        }
    }

    /** Phrase run for the region: the chosen start and the ride-matching phrases in cyclic order. */
    std::vector<int> chooseRun (const std::vector<int>& playable) const
    {
        const auto& phrases = library.phrases();
        const auto n = playable.size();

        if (n == 0)
            return {};

        std::vector<double> busy;

        for (int index : playable)
            busy.push_back (phraseBusyness (phrases[static_cast<size_t> (index)]));

        const auto ranks = percentileRanks (busy);
        const int chunks = (bars + spanBars - 1) / spanBars;

        // A-05: the followed kick slots (16ths inside the bar) the phrase choice leans toward (E2-07 bitmask).
        std::uint16_t followedMask = 0;

        // K1.5: only the onsets that may carry a kick at this Lock count (the snares are not rendered yet).
        const bool bassFollowed = context.followRole == FollowRole::bass;

        for (const auto& onset : context.followRhythm)
        {
            const int bar = static_cast<int> (std::floor (onset.gridBeat / kBarBeats + 1.0e-9));
            if (strongbeats::followKickSlot (strongbeats::inBarOf (onset.gridBeat, kBarBeats), onset.kick, followStrength,
                                             strongbeats::barOf (context, bar, kBarBeats), bassFollowed, false)
                != strongbeats::KickSlot::none)
            {
                const int slot = ((static_cast<int> (std::llround (onset.gridBeat * 4.0)) % 16) + 16) % 16;
                followedMask |= static_cast<std::uint16_t> (1u << slot);
            }
        }

        const int followedCount = std::popcount (static_cast<unsigned> (followedMask));
        std::vector<double> phraseJaccard (n, 0.0);

        if (followedMask != 0)
        {
            for (size_t p = 0; p < n; ++p)
            {
                const auto& phrase = phrases[static_cast<size_t> (playable[p])];
                const GrooveEvent* events = library.phraseEvents (phrase);
                std::uint16_t slotsMask = 0;

                for (int e = 0; events != nullptr && e < phrase.eventCount; ++e)
                {
                    if (events[e].piece == GroovePiece::kick)
                    {
                        const int slot = ((static_cast<int> (std::llround (events[e].tick / 120.0)) % 16) + 16) % 16;
                        slotsMask |= static_cast<std::uint16_t> (1u << slot);
                    }
                }

                const int intersection = std::popcount (static_cast<unsigned> (slotsMask & followedMask));
                const int slotsCount = std::popcount (static_cast<unsigned> (slotsMask));
                const int unionCount = slotsCount + followedCount - intersection;
                phraseJaccard[p] = unionCount > 0 ? static_cast<double> (intersection) / static_cast<double> (unionCount)
                                                  : 0.0;
            }
        }

        double bestScore = 0.0;
        bool haveBest = false;
        std::vector<int> bestRun;
        std::vector<size_t> cycle;
        cycle.reserve (n);

        for (size_t s = 0; s < n; ++s)
        {
            const bool ride = phrases[static_cast<size_t> (playable[s])].usesRide;
            cycle.clear();

            for (size_t t = 0; t < n; ++t)
            {
                const size_t position = (s + t) % n;

                if (phrases[static_cast<size_t> (playable[position])].usesRide == ride)
                    cycle.push_back (position);
            }

            double fit = 0.0;

            for (int chunk = 0; chunk < chunks; ++chunk)
            {
                const size_t position = cycle[static_cast<size_t> (chunk) % cycle.size()];
                fit += 0.3 + 1.0 - std::abs (ranks[position] - complexity);
                fit += 2.0 * followStrength * phraseJaccard[position];
            }

            const double score = fit + 0.2 * players::unit (seed, u32 (static_cast<int> (s)), players::tag ("start"));

            if (! haveBest || score > bestScore)
            {
                haveBest = true;
                bestScore = score;
                bestRun.clear();

                for (size_t position : cycle)
                    bestRun.push_back (playable[position]);
            }
        }

        return bestRun;
    }

    /** N3b: the parity of a region bar inside its section (0 or 1). */
    int figureParityOf (int bar) const noexcept
    {
        return ((plan[static_cast<size_t> (bar)].barInSection % 2) + 2) % 2;
    }

    /** N3b: the template a bar of this parity plays: its own parity's template, else the other parity's. Null while
        the section has no ready template, and the bar then plays the run as before. */
    const BarTemplate* templateFor (int section, int parity) const noexcept
    {
        const auto found = sectionTemplates.find (section);

        if (found == sectionTemplates.end())
            return nullptr;

        const auto& own = found->second.parity[static_cast<size_t> (parity)];

        if (own.valid)
            return &own;

        const auto& other = found->second.parity[static_cast<size_t> (1 - parity)];
        return other.valid ? &other : nullptr;
    }

    /** N3b: true when a bar plays its section's template: it is in a section, it is not a template source
        (a source renders its own phrase first), and its parity's template is ready. */
    bool replaysTemplate (int bar) const noexcept
    {
        if (bar < 0 || bar >= bars || static_cast<size_t> (bar) >= plan.size() || barLaysOut (bar))
            return false;

        if (sourceOfBar[static_cast<size_t> (bar)] >= 0)
            return false;

        const int section = plan[static_cast<size_t> (bar)].sectionIndex;
        return section >= 0 && templateFor (section, figureParityOf (bar)) != nullptr;
    }

    /** N3b: the template source bars of each section: the first anchor bar of each figure parity. */
    void prepareTemplates()
    {
        sectionTemplates.clear();
        sourceBars.clear();
        sourceOfBar.assign (static_cast<size_t> (bars), -1);

        for (int bar = 0; bar < bars && static_cast<size_t> (bar) < plan.size(); ++bar)
        {
            const auto& entry = plan[static_cast<size_t> (bar)];

            if (barLaysOut (bar) || entry.sectionIndex < 0 || entry.role != PhraseRole::anchor)
                continue;

            const int parity = figureParityOf (bar);
            auto found = sourceBars.find (entry.sectionIndex);

            if (found == sourceBars.end())
                found = sourceBars.emplace (entry.sectionIndex, std::array<int, 2> { -1, -1 }).first;

            if (found->second[static_cast<size_t> (parity)] < 0)
            {
                found->second[static_cast<size_t> (parity)] = bar;
                sourceOfBar[static_cast<size_t> (bar)] = parity;
            }
        }

        // N4b: a source whose figure an earlier region of the track stated takes that template and renders nothing:
        // its bars replay the carried template, as the bars of this region would replay their own.
        for (auto& [section, parities] : sourceBars)
            for (int parity = 0; parity < 2; ++parity)
            {
                const int bar = parities[static_cast<size_t> (parity)];
                BarTemplate carried;

                if (bar < 0 || ! carriedTemplate (plan[static_cast<size_t> (bar)].figureKey, carried))
                    continue;

                sectionTemplates[section].parity[static_cast<size_t> (parity)] = carried;
                sourceOfBar[static_cast<size_t> (bar)] = -1;
            }
    }

    /** N4b: the template an earlier region of the track stated for this figure key and bar length, if any. */
    bool carriedTemplate (std::uint32_t key, BarTemplate& templ) const
    {
        const auto* root = context.carriedFigures.getDynamicObject();

        if (root == nullptr)
            return false;

        const auto* drums = root->getProperty (juce::Identifier ("drums")).getDynamicObject();

        if (drums == nullptr)
            return false;

        const auto value = drums->getProperty (juce::Identifier (templateKeyText (key)));
        return ! value.isVoid() && templateFromVar (value, templateSteps(), templ);
    }

    /** N4b: the bar length of this region in 16th steps, the length a template is saved for. */
    int templateSteps() const noexcept
    {
        return juce::jmax (1, static_cast<int> (std::lround (context.beatsPerBar() * 4.0)));
    }

    /** N4b: every template this region holds as a section's source, keyed by its source bar's figure key. */
    juce::var templatesVar() const
    {
        auto* object = new juce::DynamicObject();

        for (const auto& [section, parities] : sourceBars)
        {
            const auto found = sectionTemplates.find (section);

            if (found == sectionTemplates.end())
                continue;

            for (int parity = 0; parity < 2; ++parity)
            {
                const int bar = parities[static_cast<size_t> (parity)];
                const auto& templ = found->second.parity[static_cast<size_t> (parity)];

                if (bar < 0 || static_cast<size_t> (bar) >= plan.size() || ! templ.valid)
                    continue;

                object->setProperty (juce::Identifier (templateKeyText (plan[static_cast<size_t> (bar)].figureKey)),
                                     templateToVar (templ, templateSteps()));
            }
        }

        return juce::var (object);
    }

    /** N3b: a source bar of parity 0, or the only source of its section, is checked for fill-likeness. */
    bool fillChecked (int bar) const noexcept
    {
        const int parity = sourceOfBar[static_cast<size_t> (bar)];

        if (parity == 0)
            return true;

        const auto found = sourceBars.find (plan[static_cast<size_t> (bar)].sectionIndex);
        return found == sourceBars.end() || found->second[0] < 0;
    }

    /** N3b: the live hits of one bar of a render, bar relative (bar 0, grid and beat from the bar start). */
    static std::vector<Hit> relativeHits (const std::vector<Hit>& source, std::size_t from, int bar)
    {
        std::vector<Hit> out;

        for (std::size_t i = from; i < source.size(); ++i)
        {
            const Hit& hit = source[i];

            if (hit.dead || hit.bar != bar)
                continue;

            Hit rel = hit;
            rel.bar = 0;
            rel.grid -= bar * kBarBeats;
            rel.beat -= bar * kBarBeats;
            out.push_back (rel);
        }

        return out;
    }

    /** N3b: the class of a cell: kick, snare family, hat and ride, tom, crash, or the piece itself. */
    static int cellClassOf (GroovePiece piece) noexcept
    {
        if (piece == GroovePiece::kick)
            return 0;

        if (isSnarePiece (piece))
            return 1;

        if (isHatPiece (piece) || isRidePiece (piece))
            return 2;

        if (isTomPiece (piece))
            return 3;

        if (isCrashPiece (piece))
            return 4;

        return 5 + static_cast<int> (piece);
    }

    /** N3b: the (16th step, class) set of a bar's live hits, from bar relative hits. The step is rounded as the
        analyser rounds a note's position. */
    static std::set<std::pair<int, int>> cellsOfRelative (const std::vector<Hit>& barHits)
    {
        std::set<std::pair<int, int>> cells;

        for (const auto& hit : barHits)
            if (! hit.dead)
                cells.insert ({ static_cast<int> (std::lround (hit.beat * 4.0)), cellClassOf (hit.piece) });

        return cells;
    }

    /** N3b: the cells of a bar's live hits without its ghost snares (velocity below 50). Ghost Amount only adds or drops
        ghosts, so a comparison that leaves them out does not change when Ghost Amount changes. */
    static std::set<std::pair<int, int>> nonGhostCellsOfRelative (const std::vector<Hit>& barHits)
    {
        std::vector<Hit> kept;

        for (const auto& hit : barHits)
            if (! (isSnarePiece (hit.piece) && hit.velocity < 50))
                kept.push_back (hit);

        return cellsOfRelative (kept);
    }

    /** N3b: two cell sets are similar at a Jaccard of 0.75 or more (4 * common >= 3 * union, no rounding). */
    static bool similarCells (const std::set<std::pair<int, int>>& a, const std::set<std::pair<int, int>>& b)
    {
        int common = 0;

        for (const auto& cell : a)
            common += b.count (cell) > 0 ? 1 : 0;

        const int unionSize = static_cast<int> (a.size() + b.size()) - common;
        return unionSize == 0 || 4 * common >= 3 * unionSize;
    }

    /** N3b: non-ghost snare hits (velocity 50 or more) and toms from the bar's midpoint (16th step 8) on. */
    static int lateSnareAndTomCount (const std::vector<Hit>& barHits)
    {
        int count = 0;

        for (const auto& hit : barHits)
        {
            if (hit.dead || static_cast<int> (std::lround (hit.beat * 4.0)) < 8)
                continue;

            if (isTomPiece (hit.piece) || (isSnarePiece (hit.piece) && hit.velocity >= 50))
                ++count;
        }

        return count;
    }

    /** N3b: a fill-like bar has a tom, or more than 3 non-ghost snare hits (velocity 50 or more) from its midpoint. */
    static bool fillLikeRelative (const std::vector<Hit>& barHits)
    {
        int loudLate = 0;

        for (const auto& hit : barHits)
        {
            if (hit.dead)
                continue;

            if (isTomPiece (hit.piece))
                return true;

            if (isSnarePiece (hit.piece) && hit.velocity >= 50 && static_cast<int> (std::lround (hit.beat * 4.0)) >= 8)
                ++loudLate;
        }

        return loudLate > 3;
    }

    /** N3b: the mean velocity of a bar's kicks, or a steady 96 when the bar has none. */
    static int kickVelocityOf (const std::vector<Hit>& barHits)
    {
        int total = 0;
        int count = 0;

        for (const auto& hit : barHits)
            if (! hit.dead && hit.piece == GroovePiece::kick)
            {
                total += hit.velocity;
                ++count;
            }

        return count > 0 ? total / count : 96;
    }

    static std::size_t pickIndex (double draw, std::size_t count) noexcept
    {
        const auto index = static_cast<std::size_t> (draw * static_cast<double> (count));
        return index < count ? index : count - 1;
    }

    /** N3b: a hit's 16th step in a bar's relative hits, and whether a live hit sits on a step. */
    static bool stepTaken (const std::vector<Hit>& barHits, int step, std::size_t ignore = static_cast<std::size_t> (-1))
    {
        for (std::size_t i = 0; i < barHits.size(); ++i)
            if (i != ignore && ! barHits[i].dead && static_cast<int> (std::lround (barHits[i].beat * 4.0)) == step)
                return true;

        return false;
    }

    /** N3b change: a kick on an empty 16th. */
    static bool addKick (std::vector<Hit>& barHits, double draw, int velocity)
    {
        std::vector<int> freeSteps;

        for (int step = 0; step < 16; ++step)
            if (! stepTaken (barHits, step))
                freeSteps.push_back (step);

        if (freeSteps.empty())
            return false;

        const int step = freeSteps[pickIndex (draw, freeSteps.size())];
        Hit hit;
        hit.piece = GroovePiece::kick;
        hit.bar = 0;
        hit.tick = step * 120;
        hit.grid = step / 4.0;
        hit.beat = step / 4.0;
        hit.velocity = juce::jlimit (1, 127, velocity);
        barHits.push_back (hit);
        return true;
    }

    /** N3b change: one kick that is not on beat 1 moves a 16th, earlier or later, onto an empty 16th. */
    static bool moveKick (std::vector<Hit>& barHits, double draw, double directionDraw)
    {
        std::vector<std::size_t> candidates;

        for (std::size_t i = 0; i < barHits.size(); ++i)
            if (! barHits[i].dead && barHits[i].piece == GroovePiece::kick
                && static_cast<int> (std::lround (barHits[i].beat * 4.0)) != 0)
                candidates.push_back (i);

        if (candidates.empty())
            return false;

        const auto index = candidates[pickIndex (draw, candidates.size())];
        const int step = static_cast<int> (std::lround (barHits[index].beat * 4.0));
        int direction = directionDraw < 0.5 ? 1 : -1;

        for (int attempt = 0; attempt < 2; ++attempt, direction = -direction)
        {
            const int target = step + direction;

            if (target < 0 || target > 15 || stepTaken (barHits, target, index))
                continue;

            barHits[index].beat += (target - step) / 4.0;
            barHits[index].grid += (target - step) / 4.0;
            barHits[index].tick = target * 120;
            return true;
        }

        return false;
    }

    /** N3b change: one closed hat on an offbeat 8th opens. */
    static bool openHat (std::vector<Hit>& barHits, double draw)
    {
        std::vector<std::size_t> candidates;

        for (std::size_t i = 0; i < barHits.size(); ++i)
            if (! barHits[i].dead && barHits[i].piece == GroovePiece::hatClosed
                && static_cast<int> (std::lround (barHits[i].beat * 4.0)) % 4 == 2)
                candidates.push_back (i);

        if (candidates.empty())
            return false;

        auto& hit = barHits[candidates[pickIndex (draw, candidates.size())]];
        hit.piece = GroovePiece::hatOpen;
        hit.openness = 95;
        return true;
    }

    /** N3b change: one ghost snare is added on an empty 16th, or one ghost snare is dropped. */
    static bool ghostChange (std::vector<Hit>& barHits, double draw, bool add)
    {
        if (add)
        {
            std::vector<int> freeSteps;

            for (int step = 0; step < 16; ++step)
                if (! stepTaken (barHits, step))
                    freeSteps.push_back (step);

            if (freeSteps.empty())
                return false;

            const int step = freeSteps[pickIndex (draw, freeSteps.size())];
            Hit hit;
            hit.piece = GroovePiece::snare;
            hit.bar = 0;
            hit.tick = step * 120;
            hit.grid = step / 4.0;
            hit.beat = step / 4.0;
            hit.velocity = 30;
            barHits.push_back (hit);
            return true;
        }

        std::vector<std::size_t> candidates;

        for (std::size_t i = 0; i < barHits.size(); ++i)
            if (! barHits[i].dead && isSnarePiece (barHits[i].piece) && barHits[i].velocity < 50)
                candidates.push_back (i);

        if (candidates.empty())
            return false;

        barHits.erase (barHits.begin() + static_cast<std::ptrdiff_t> (candidates[pickIndex (draw, candidates.size())]));
        return true;
    }

    /** N3b: a varied bar replays its template, then changes 1 to 3 steps (1 at Variation 0, 3 at Variation 1). A
        step is one of: a kick on an empty 16th, a kick off beat 1 moved a 16th, a closed offbeat 8th hat opened, or a
        ghost snare added or dropped. Its draws are keyed by the absolute bar. A step is kept only while the bar keeps
        a Jaccard of 0.75 with the template. A bar that ends identical to its template gets a kick on an empty 16th. */
    void varyBar (std::vector<Hit>& barHits, std::uint32_t key, const std::set<std::pair<int, int>>& templateCells,
                  int kickVelocity) const
    {
        const int steps = 1 + static_cast<int> (std::lround (2.0 * clamp01 (variation)));

        for (int k = 0; k < steps; ++k)
        {
            const auto stepKey = u32 (k);
            const double pick = players::unit (seed, key, stepKey, players::tag ("anchorVary.pick"));
            const double where = players::unit (seed, key, stepKey, players::tag ("anchorVary.step"));
            const double direction = players::unit (seed, key, stepKey, players::tag ("anchorVary.dir"));
            const int kind = static_cast<int> (std::min (3.0, std::floor (pick * 4.0)));

            std::vector<Hit> trial = barHits;
            bool changed = false;

            // Ghost Amount and Hat Openness keep their own rules: no ghost is added at Ghost Amount 0, and no hat
            // opens below Hat Openness 0.25 (the same floor the hat colour rules use).
            const bool addGhost = ghostAmount > 0.0 && direction < 0.5;

            switch (kind)
            {
                case 0: changed = addKick (trial, where, kickVelocity); break;
                case 1: changed = moveKick (trial, where, direction); break;
                case 2: changed = request.hatOpenness >= 0.25 && openHat (trial, where); break;
                default:
                    changed = ghostChange (trial, where, addGhost);
                    if (! changed)
                        changed = ghostChange (trial, where, false);
                    break;
            }

            if (changed && similarCells (cellsOfRelative (trial), templateCells))
                barHits = trial;
        }

        if (cellsOfRelative (barHits) == templateCells)
        {
            std::vector<Hit> trial = barHits;

            if (addKick (trial, players::unit (seed, key, u32 (steps), players::tag ("anchorVary.step")), kickVelocity)
                && similarCells (cellsOfRelative (trial), templateCells))
                barHits = trial;
        }
    }

    /** N3b: appends a bar's template hits, moved to the bar. A varied bar is noted here and changes last, in
        varyVariedBars, once its reference bar has its final cells. */
    void appendTemplateBar (int bar)
    {
        const int section = plan[static_cast<size_t> (bar)].sectionIndex;
        const auto* templ = templateFor (section, figureParityOf (bar));

        if (templ == nullptr)
            return;

        if (plan[static_cast<size_t> (bar)].role == PhraseRole::varied)
            variedBars.push_back (bar);

        for (auto hit : templ->hits)
        {
            hit.bar = bar;
            hit.grid += bar * kBarBeats;
            hit.beat += bar * kBarBeats;
            hits.push_back (hit);
        }
    }

    /** N3b: the phrase after a phrase in the run (the first one when the phrase is not in the run). */
    static int nextInRun (const std::vector<int>& run, int phrase) noexcept
    {
        for (std::size_t i = 0; i < run.size(); ++i)
            if (run[i] == phrase)
                return run[(i + 1) % run.size()];

        return run.front();
    }

    /** N3b: the nearest earlier anchor bar of the same section and parity that sounds (has live hits), or -1. */
    int referenceBarOf (int bar, const std::vector<std::vector<Hit>>& relByBar) const
    {
        const auto& entry = plan[static_cast<size_t> (bar)];

        for (int r = bar - 1; r >= 0 && static_cast<size_t> (r) < plan.size(); --r)
        {
            const auto& earlier = plan[static_cast<size_t> (r)];

            if (earlier.role != PhraseRole::anchor || earlier.sectionIndex != entry.sectionIndex
                || figureParityOf (r) != figureParityOf (bar) || barLaysOut (r))
                continue;

            if (static_cast<size_t> (r) < relByBar.size() && ! cellsOfRelative (relByBar[static_cast<size_t> (r)]).empty())
                return r;
        }

        return -1;
    }

    /** N3b: the varied bars change their steps last, after the crashes, the fills and the hand limit, so each one
        is checked against the final cells of its reference bar (see referenceBarOf). A varied bar with no sounding
        reference keeps its template copy. */
    void varyVariedBars()
    {
        if (variedBars.empty())
            return;

        // E2-08: bucket live relative hits per bar once so reference/variation lookups stay O(hits) overall.
        std::vector<std::vector<Hit>> relByBar (static_cast<size_t> (bars));
        std::vector<std::vector<Hit>> ownByBar (static_cast<size_t> (bars));

        for (const auto& hit : hits)
        {
            if (hit.dead || hit.bar < 0 || hit.bar >= bars)
                continue;

            Hit rel = hit;
            rel.bar = 0;
            rel.grid -= hit.bar * kBarBeats;
            rel.beat -= hit.bar * kBarBeats;
            relByBar[static_cast<size_t> (hit.bar)].push_back (rel);
            if (! hit.fixed && ! hit.fill)
                ownByBar[static_cast<size_t> (hit.bar)].push_back (rel);
        }

        std::vector<bool> barReplaced (static_cast<size_t> (bars), false);
        std::vector<Hit> appendedVaried;

        for (const int bar : variedBars)
        {
            if (barLaysOut (bar) || static_cast<size_t> (bar) >= plan.size() || bar < 0 || bar >= bars)
                continue;

            const auto* templ = templateFor (plan[static_cast<size_t> (bar)].sectionIndex, figureParityOf (bar));
            const int reference = referenceBarOf (bar, relByBar);

            if (templ == nullptr || reference < 0)
                continue;

            auto& rel = ownByBar[static_cast<size_t> (bar)];
            varyBar (rel, drawKey (bar), cellsOfRelative (relByBar[static_cast<size_t> (reference)]),
                     kickVelocityOf (templ->hits));

            barReplaced[static_cast<size_t> (bar)] = true;

            // Keep relByBar[bar] current in case a later bar reads it.
            auto& rebuilt = relByBar[static_cast<size_t> (bar)];
            std::vector<Hit> fixedOrFill;
            for (const auto& h : rebuilt)
                if (h.fixed || h.fill)
                    fixedOrFill.push_back (h);
            rebuilt = std::move (fixedOrFill);
            for (const auto& h : rel)
                rebuilt.push_back (h);

            for (auto hit : rel)
            {
                hit.bar = bar;
                hit.grid += bar * kBarBeats;
                hit.beat += bar * kBarBeats;
                appendedVaried.push_back (hit);
            }
        }

        if (! appendedVaried.empty() || std::any_of (barReplaced.begin(), barReplaced.end(), [] (bool b) { return b; }))
        {
            hits.erase (std::remove_if (hits.begin(), hits.end(),
                                        [this, &barReplaced] (const Hit& hit)
                                        {
                                            return hit.bar >= 0 && hit.bar < bars
                                                   && barReplaced[static_cast<size_t> (hit.bar)]
                                                   && ! hit.fixed && ! hit.fill;
                                        }),
                        hits.end());
            hits.insert (hits.end(), appendedVaried.begin(), appendedVaried.end());
        }
    }

    /** Every 2 bar chunk (4 bars half time, 1 bar double time) takes the next phrase of the run. N3b: a bar of a
        section whose template is ready replays it (see replaysTemplate), and the chunk's phrase renders the other
        bars. The first anchor bar of each figure parity is a template source: its chunk's phrase is rendered first,
        and a fill-like source takes the next phrase of the run, up to the run's length. */
    void renderGrooves (const std::vector<int>& run)
    {
        if (run.empty())
            return;

        prepareTemplates();

        const int chunks = (bars + spanBars - 1) / spanBars;
        int previousPhrase = -1;
        int priorPhrase = -1;

        for (int chunk = 0; chunk < chunks; ++chunk)
        {
            const int firstBar = chunk * spanBars;
            const int lastBar = juce::jmin (bars, firstBar + spanBars);

            // The chunk's bars are classified before anything renders, so a source's template does not change which
            // bars of this chunk replay.
            std::vector<bool> replay (static_cast<size_t> (juce::jmax (0, lastBar - firstBar)), false);
            bool renderNeeded = false;
            bool checkSource = false;

            for (int bar = firstBar; bar < lastBar; ++bar)
            {
                if (barLaysOut (bar))
                    continue;

                if (sourceOfBar[static_cast<size_t> (bar)] >= 0)
                {
                    renderNeeded = true;
                    checkSource = checkSource || fillChecked (bar);
                    continue;
                }

                replay[static_cast<size_t> (bar - firstBar)] = replaysTemplate (bar);
                renderNeeded = renderNeeded || ! replay[static_cast<size_t> (bar - firstBar)];
            }

            if (! renderNeeded)
            {
                // Every bar of this chunk replays its template, so no phrase of the run is used here.
                bool recorded = false;

                for (int bar = firstBar; bar < lastBar; ++bar)
                {
                    if (! replay[static_cast<size_t> (bar - firstBar)])
                        continue;

                    if (! recorded)
                    {
                        const auto* templ = templateFor (plan[static_cast<size_t> (bar)].sectionIndex,
                                                         figureParityOf (bar));
                        if (templ != nullptr)
                        {
                            usedPhrases.push_back (templ->phrase);
                            recorded = true;
                        }
                    }

                    appendTemplateBar (bar);
                }

                continue;
            }

            // The chunk's phrase, as before: the run's next phrase, varied by A2-03.
            const int previousBefore = previousPhrase;
            const int base = chunkPhrase (chunk, run, previousPhrase, priorPhrase);

            // Render the phrase; a fill-like source takes the next phrase of the run, at most one full run.
            int phrase = base;
            std::vector<Hit> chosen;

            for (std::size_t attempt = 0;; ++attempt)
            {
                if (phrase != base)
                    chunkTempo.erase (chunk);

                const std::size_t mark = hits.size();
                renderPhrase (chunk, phrase);
                chosen.assign (hits.begin() + static_cast<std::ptrdiff_t> (mark), hits.end());
                hits.resize (mark);

                bool fillLike = false;

                if (checkSource)
                    for (int bar = firstBar; bar < lastBar; ++bar)
                        if (sourceOfBar[static_cast<size_t> (bar)] >= 0 && fillChecked (bar))
                            fillLike = fillLike || fillLikeRelative (relativeHits (chosen, 0, bar));

                if (! fillLike || attempt + 1 >= run.size())
                    break;

                phrase = nextInRun (run, phrase);
            }

            previousPhrase = phrase;
            priorPhrase = previousBefore;
            usedPhrases.push_back (phrase);

            const std::size_t firstHit = hits.size();
            hits.insert (hits.end(), chosen.begin(), chosen.end());

            // A source states its section's template from this render: parity 0 first, then parity 1, which is used
            // only when it is similar to parity 0 and no busier after the midpoint (at most one more hit).
            for (int pass = 0; pass < 2; ++pass)
                for (int bar = firstBar; bar < lastBar; ++bar)
                {
                    if (sourceOfBar[static_cast<size_t> (bar)] != pass)
                        continue;

                    const int section = plan[static_cast<size_t> (bar)].sectionIndex;
                    auto& state = sectionTemplates[section];
                    BarTemplate candidate;
                    candidate.phrase = phrase;
                    candidate.hits = relativeHits (hits, firstHit, bar);
                    candidate.valid = ! candidate.hits.empty();

                    if (pass == 1 && state.parity[0].valid && candidate.valid)
                        candidate.valid = similarCells (nonGhostCellsOfRelative (candidate.hits),
                                                        nonGhostCellsOfRelative (state.parity[0].hits))
                                          && lateSnareAndTomCount (candidate.hits)
                                                 <= lateSnareAndTomCount (state.parity[0].hits) + 1;

                    state.parity[static_cast<size_t> (pass)] = candidate;
                }

            // Replay the bars that take a template, and a source whose parity has no template of its own (it then plays
            // the other parity's template).
            for (int bar = firstBar; bar < lastBar; ++bar)
            {
                if (barLaysOut (bar))
                    continue;

                const int parity = sourceOfBar[static_cast<size_t> (bar)];
                const int section = plan[static_cast<size_t> (bar)].sectionIndex;
                const bool replaces = replay[static_cast<size_t> (bar - firstBar)]
                                      || (parity >= 0 && ! sectionTemplates[section].parity[static_cast<size_t> (parity)].valid
                                          && templateFor (section, parity) != nullptr);

                if (! replaces)
                    continue;

                hits.erase (std::remove_if (hits.begin() + static_cast<std::ptrdiff_t> (firstHit), hits.end(),
                                            [bar] (const Hit& hit) { return hit.bar == bar; }),
                            hits.end());
                appendTemplateBar (bar);
            }
        }
    }

    /** N3b: one phrase rendered over a chunk, appended to the hits, with the chunk's ghosts shaped. */
    void renderPhrase (int chunk, int phraseIndex)
    {
        const auto& phrases = library.phrases();
        const auto& phrase = phrases[static_cast<size_t> (phraseIndex)];
        const GrooveEvent* events = library.phraseEvents (phrase);

        if (events == nullptr)
            return;

        const double chunkStart = static_cast<double> (chunk * spanBars) * kBarBeats;
        const std::size_t firstHit = hits.size();

        // 2H-A11: a sibling take swap changes the source tempo and swing for this chunk.
        double chunkBpm = performanceBpm;
        double chunkSwingRatio = sourceSwingRatio;
        const auto chunkTempoEntry = chunkTempo.find (chunk);

        if (chunkTempoEntry != chunkTempo.end())
        {
            chunkBpm = chunkTempoEntry->second.first;
            chunkSwingRatio = chunkTempoEntry->second.second;
        }

        const bool chunkSwung = chunkSwingRatio >= kSwungSwingRatio;

        for (int e = 0; e < phrase.eventCount; ++e)
        {
            const GrooveEvent& event = events[e];
            const auto point = gridFor (event.tick, chunkSwung, chunkBpm);
            const double grid = chunkStart + static_cast<double> (point.tick) / kTicksPerBeat * timeScale;
            const int bar = static_cast<int> (std::floor (grid / kBarBeats + 1.0e-9));

            if (bar < 0 || bar >= bars || barLaysOut (bar))
                continue;

            const double inBar = grid - bar * kBarBeats;
            const double frac = inBar - std::floor (inBar);
            const bool eOrA = std::abs (frac - 0.25) < 1.0e-3 || std::abs (frac - 0.75) < 1.0e-3;
            const bool backbeat = std::abs (inBar - 1.0) < 0.05 || std::abs (inBar - 3.0) < 0.05;
            const int absBar = context.regionStartBar + bar;
            const auto b = static_cast<size_t> (bar);
            const double ix = ixBar[b];

            const double barKickCx = kickComplexity >= 0.0 ? clamp01 (kickComplexity) : cxBar[b];
            const double barHatCx = hatComplexity >= 0.0 ? clamp01 (hatComplexity) : cxBar[b];
            const bool simpKicks = simplifyBar[b] || (kickComplexity >= 0.0 && barKickCx < 0.35);

            if (simpKicks && event.piece == GroovePiece::kick && eOrA
                && players::unit (seed, drawKey (bar), u32 (event.tick), players::tag ("simpKick")) < 0.6)
                continue;

            if (kickComplexity >= 0.0 && barKickCx < 0.2 && event.piece == GroovePiece::kick && ! keepsSparseKick (inBar))
                continue;

            // Sparse grooves and explicit low Hat Complexity thin 16th hats to 8ths.
            if ((thinBar[b] || (hatComplexity >= 0.0 && barHatCx < 0.35))
                && isHatPiece (event.piece) && ! onEighthGrid (frac))
                continue;

            if (thinBar[b] && event.piece == GroovePiece::kick && ! keepsSparseKick (inBar))
                continue;

            // Open hat colour is an embellishment too; a sparse groove keeps closed 8ths only.
            if (thinBar[b] && event.piece == GroovePiece::hatOpen)
                continue;

            // A sparse ride keeps its quarter notes and drops the 8th offbeats.
            if (thinBar[b] && isRidePiece (event.piece) && std::abs (frac - 0.5) < 1.0e-3)
                continue;

            GroovePiece piece = event.piece;
            int openness = normalisedOpenness (event.piece, event.openness, restOpenness);

            if (request.hatOpenness < 0.25 && piece == GroovePiece::hatOpen)
            {
                piece = GroovePiece::hatClosed;
                openness = 0;
            }

            if (piece == GroovePiece::hatClosed && liftBar[b])
            {
                const double liftChance = juce::jlimit (0.0, 1.0, 0.5 + 0.4 * (request.hatOpenness - 0.5));

                if (players::unit (seed, u32 (sectionOfBar[b]), players::tag ("liftHat")) < liftChance)
                    openness = kSemiOpenness;
                else
                    piece = GroovePiece::ride;
            }

            // A-06: Hat Openness shifts the per bar probability of semi and open hats.
            if (piece == GroovePiece::hatClosed && ! thinBar[b] && request.hatOpenness >= 0.05)
            {
                const double openBias = juce::jlimit (-0.5, 0.5, request.hatOpenness - 0.5);
                const double semiChance = juce::jlimit (0.0, 0.5, 0.10 + 0.4 * openBias);

                if (players::unit (seed, drawKey (bar), u32 (event.tick), players::tag ("hatSemi")) < semiChance)
                    openness = kSemiOpenness;

                if (request.hatOpenness > 0.65 && std::abs (frac - 0.5) < 1.0e-3)
                {
                    const double fullOpenChance = juce::jlimit (0.0, 0.4, (request.hatOpenness - 0.65) * 0.75);
                    if (players::unit (seed, drawKey (bar), u32 (event.tick), players::tag ("hatFullOpen")) < fullOpenChance)
                    {
                        piece = GroovePiece::hatOpen;
                        openness = 95;
                    }
                }
            }

            int velocity = performedVelocity (event.velocity, phrase.meanVelocity, ix);

            if (piece == GroovePiece::snare && backbeat && liftBar[b] && velocity > 90)
                piece = GroovePiece::snareRim;

            if (piece == GroovePiece::snareRim && softBar[b])
                piece = GroovePiece::snare;

            if (piece == GroovePiece::snare && backbeat && ballad && ix < 0.15)
                piece = GroovePiece::sideStick;

            // A2-01 (R20 DR3): the old hard 1.6 saturation is gone. The ghost count of
            // each two bar chunk is set by GrooveStats::ghostTarget in shapeGhosts().

            // Sparse grooves drop ghosts off the backbeat; backbeat ghosts stay.
            if (thinBar[b] && piece == GroovePiece::snare && velocity < 50 && ! backbeat)
                continue;

            Hit hit;
            hit.piece = piece;
            hit.bar = bar;
            hit.tick = event.tick;
            hit.grid = grid;
            hit.beat = placeBeat (grid, point.offsetMs, chunkSwingRatio, isSnarePiece (piece), true);
            hit.velocity = velocity;
            hit.openness = openness;
            hits.push_back (hit);
        }

        shapeGhosts (chunk, firstHit);
    }

    /**
        A2-03 (R20 DR4, Owner Q7 a): Phrase Variation. Per two bar chunk, with probability
        0.5 x variation the phrase swaps to the nearest descriptor phrase of the same take,
        and with 0.25 x variation to a sibling take (same drummer and family, tempo within
        10 percent, same ride or hat usage). No phrase plays three chunks in a row unless
        variation is 0. A repeated section starts one phrase later in the run when variation
        is above 0.3, and its section seed carries the occurrence.
    */
    int chunkPhrase (int chunk, const std::vector<int>& run, int& previous, int& prior)
    {
        const auto& phrases = library.phrases();
        const auto runSize = static_cast<int> (run.size());

        if (runSize <= 0)
            return -1;

        const double amount = juce::jlimit (0.0, 1.0, variation);
        const double chunkStart = static_cast<double> (chunk * spanBars) * kBarBeats;

        std::uint32_t nameId = 0;
        int occurrence = 0;
        juce::String sectionName;

        if (const SectionSpan* section = context.sectionAt (chunkStart))
        {
            const auto sectionIndex = static_cast<int> (section - context.sections.data());
            sectionName = normalisedSectionName (section->name);
            nameId = players::tag (sectionName.toRawUTF8());

            for (int i = 0; i < sectionIndex; ++i)
                if (normalisedSectionName (context.sections[static_cast<size_t> (i)].name) == sectionName)
                    ++occurrence;
        }

        const bool shift = amount > 0.3 && occurrence > 0;
        const auto sectionSeed = players::hash (seed, nameId, static_cast<std::uint32_t> (occurrence),
                                                shift ? 1u : 0u);
        const int position = (chunk + (shift ? 1 : 0)) % runSize;
        int phrase = run[static_cast<size_t> (position)];

        if (amount > 0.0)
        {
            const auto chunkKey = static_cast<std::uint32_t> (chunk);
            const double u = players::unit (sectionSeed, chunkKey, 0u, players::tag ("variation"));

            if (u < 0.5 * amount)
                phrase = nearestDescriptor (phrase, sectionSeed, chunkKey);
            else if (u < 0.75 * amount)
                phrase = siblingPhrase (phrase, sectionSeed, chunkKey);
        }

        if (amount > 0.0 && phrase == previous && phrase == prior)
            phrase = nearestDescriptor (phrase, sectionSeed, static_cast<std::uint32_t> (chunk));

        prior = previous;
        previous = phrase;
        return phrase;
    }

    /** The same take's phrase whose density, syncopation and ghost count are closest. */
    int nearestDescriptor (int base, std::uint32_t sectionSeed, std::uint32_t chunkKey) const
    {
        const auto& phrases = library.phrases();
        const auto& reference = phrases[static_cast<size_t> (base)];
        int best = base;
        double bestScore = 1.0e18;

        for (int candidate : playablePhrases (library, reference.performance))
        {
            if (candidate == base)
                continue;

            const auto& other = phrases[static_cast<size_t> (candidate)];
            const double score = std::abs (static_cast<double> (other.density) - reference.density)
                                 + std::abs (static_cast<double> (other.syncopation) - reference.syncopation)
                                 + 0.05 * std::abs (static_cast<double> (other.ghostCount) - reference.ghostCount)
                                 + 0.005 * std::abs (static_cast<double> (other.meanVelocity) - reference.meanVelocity)
                                 + 0.01 * players::unit (sectionSeed, static_cast<std::uint32_t> (candidate),
                                                         chunkKey, players::tag ("descriptor"));

            if (score < bestScore - 1.0e-12)
            {
                bestScore = score;
                best = candidate;
            }
        }

        return best;
    }

    /** A phrase from a sibling take: same drummer and family, tempo within 10 percent, same ride. */
    int siblingPhrase (int base, std::uint32_t sectionSeed, std::uint32_t chunkKey) const
    {
        const auto& phrases = library.phrases();
        const auto& performances = library.performances();
        const auto& reference = phrases[static_cast<size_t> (base)];
        const auto& ownTake = performances[static_cast<size_t> (reference.performance)];
        std::vector<int> takes;

        for (int p = 0; p < static_cast<int> (performances.size()); ++p)
        {
            const auto& take = performances[static_cast<size_t> (p)];

            if (p == reference.performance || take.drummer != ownTake.drummer
                || take.styleIndex != ownTake.styleIndex)
                continue;

            if (std::abs (take.bpm - ownTake.bpm) > 0.1 * static_cast<double> (juce::jmax (1, ownTake.bpm)))
                continue;

            if (! playablePhrases (library, p).empty())
                takes.push_back (p);
        }

        if (takes.empty())
            return base;

        const auto pick = static_cast<size_t> (players::hash (sectionSeed, chunkKey, players::tag ("sibling"))
                                              % static_cast<std::uint32_t> (takes.size()));
        int best = base;
        double bestScore = 1.0e18;

        for (int candidate : playablePhrases (library, takes[pick]))
        {
            const auto& other = phrases[static_cast<size_t> (candidate)];

            if (other.usesRide != reference.usesRide)
                continue;

            const double score = std::abs (static_cast<double> (other.density) - reference.density)
                                 + std::abs (static_cast<double> (other.syncopation) - reference.syncopation)
                                 + 0.05 * std::abs (static_cast<double> (other.ghostCount) - reference.ghostCount)
                                 + 0.005 * std::abs (static_cast<double> (other.hatVelSd) - reference.hatVelSd);

            if (score < bestScore - 1.0e-12)
            {
                bestScore = score;
                best = candidate;
            }
        }

        // 2H-A11: a phrase from a sibling take carries that take's tempo and swing into this
        // chunk, so its offbeats keep the timing they were played at.
        if (best != base)
        {
            const auto& sibling = performances[static_cast<size_t> (takes[pick])];
            chunkTempo[static_cast<int> (chunkKey)] = { static_cast<double> (sibling.bpm),
                                                        measuredSwingRatio (library, takes[pick]) };
        }

        return best;
    }

    /**
        A2-01 (R20 DR3, fixes B3): Ghost Amount adds ghosts as well as removing them.
        The chunk's ghost count follows GrooveStats::ghostTarget from its own count and the
        family's 90th percentile. Below the target the lowest velocities go first, ties broken
        by unit(seed, bar, slot, "ghostDrop"); above it new ghosts fill free sixteenths
        weighted by the measured ghost probability, with a velocity from the ghost table and
        the S3 lean plus the S2 residual on the timing.
    */
    void shapeGhosts (int chunk, std::size_t firstHit)
    {
        std::vector<std::size_t> ghosts;

        for (std::size_t i = firstHit; i < hits.size(); ++i)
        {
            const auto& hit = hits[i];

            if (! hit.dead && hit.piece == GroovePiece::snare && hit.velocity < 50)
                ghosts.push_back (i);
        }

        const auto have = static_cast<int> (ghosts.size());
        const double g0 = static_cast<double> (have);
        double g90 = 0.0;
        const bool measured = stats != nullptr && stats->isBuilt() && familyIndex >= 0;

        if (measured)
        {
            // 2H-A11: the family quantile counts ghosts in a two bar phrase; a longer chunk
            // scales the goal with its span so a four bar chunk does not aim for two ghosts.
            g90 = stats->ghostCountQuantile (familyIndex, 0.9)
                  * (static_cast<double> (spanBars) / 2.0);
        }

        const double effectiveGhost = snareComplexity >= 0.0
                                          ? clamp01 (ghostAmount + (clamp01 (snareComplexity) - 0.5) * 0.6)
                                          : ghostAmount;
        const int target = static_cast<int> (std::lround (GrooveStats::ghostTarget (g0, g90, effectiveGhost)));

        if (target < have)
        {
            std::sort (ghosts.begin(), ghosts.end(), [this] (std::size_t a, std::size_t b)
            {
                const auto& hitA = hits[a];
                const auto& hitB = hits[b];

                if (hitA.velocity != hitB.velocity)
                    return hitA.velocity < hitB.velocity;

                return players::unit (seed, drawKey (hitA.bar), u32 (hitA.tick), players::tag ("ghostDrop"))
                     < players::unit (seed, drawKey (hitB.bar), u32 (hitB.tick), players::tag ("ghostDrop"));
            });

            for (int i = 0; i < have - target; ++i)
                hits[ghosts[static_cast<std::size_t> (i)]].dead = true;

            return;
        }

        if (target > have)
        {
            // 2H-A11: a chunk of thin bars keeps its sparse groove; the ghost target never
            // adds back the sixteenths the thinning pass removed.
            bool thinChunk = false;

            for (int bar = chunk * spanBars; bar < juce::jmin (bars, (chunk + 1) * spanBars); ++bar)
                thinChunk = thinChunk || thinBar[static_cast<std::size_t> (bar)];

            if (! thinChunk)
                addGhosts (chunk, target - have);
        }
    }

    /** Free sixteenths of the chunk, ranked by the measured ghost probability and the seed. */
    void addGhosts (int chunk, int count)
    {
        struct Candidate
        {
            int bar = 0;
            int slot = 0;
            double grid = 0.0;
            double rank = 0.0;
        };

        const bool measured = stats != nullptr && stats->isBuilt() && familyIndex >= 0;
        const double u2Stretch = 0.6 + 0.8 * juce::jlimit (0.0, 1.0, dynamics);
        const int firstBar = chunk * spanBars;
        const int lastBar = juce::jmin (bars, firstBar + spanBars);

        // E2-06: precompute sorted live snare grids and flam pair grids once per addGhosts call.
        std::vector<double> snareGrids;
        snareGrids.reserve (hits.size() / 3 + 4);
        for (const auto& hit : hits)
            if (! hit.dead && isSnarePiece (hit.piece))
                snareGrids.push_back (hit.grid);
        std::sort (snareGrids.begin(), snareGrids.end());

        std::vector<double> flamGrids;
        for (std::size_t i = 0; i < snareGrids.size(); ++i)
        {
            for (std::size_t j = i + 1; j < snareGrids.size(); ++j)
            {
                if (snareGrids[j] - snareGrids[i] > kGhostClearBeats)
                    break;
                flamGrids.push_back (snareGrids[i]);
                flamGrids.push_back (snareGrids[j]);
            }
        }
        std::sort (flamGrids.begin(), flamGrids.end());

        auto sortedNear = [] (const std::vector<double>& sorted, double grid, double tol) noexcept
        {
            if (sorted.empty())
                return false;
            auto it = std::lower_bound (sorted.begin(), sorted.end(), grid - tol);
            return it != sorted.end() && std::abs (*it - grid) <= tol;
        };

        std::vector<Candidate> candidates;

        for (int bar = firstBar; bar < lastBar; ++bar)
        {
            for (int slot = 0; slot < 16; ++slot)
            {
                const double grid = static_cast<double> (bar) * kBarBeats + static_cast<double> (slot) * 0.25;

                if (grid >= context.regionLengthBeats - 1.0e-9)
                    continue;

                if (sortedNear (snareGrids, grid, kGhostClearBeats + 1.0e-9)
                    || sortedNear (flamGrids, grid, 2.0 * kGhostClearBeats))
                    continue;

                double weight = 0.5;

                if (measured)
                    weight = stats->ghostProbability (familyIndex, slot);

                if (slot == 5 || slot == 13)
                    weight *= kGhostAfterBackbeatWeight;

                if (weight <= 1.0e-6)
                    continue;

                const double draw = players::unit (seed, drawKey (bar), u32 (slot * 120), players::tag ("ghostAdd"));

                Candidate candidate;
                candidate.bar = bar;
                candidate.slot = slot;
                candidate.grid = grid;
                candidate.rank = std::pow (juce::jmax (1.0e-9, draw), 1.0 / weight);
                candidates.push_back (candidate);
            }
        }

        std::sort (candidates.begin(), candidates.end(),
                   [] (const Candidate& a, const Candidate& b) { return a.rank > b.rank; });

        const auto pickCount = juce::jmin (count, static_cast<int> (candidates.size()));

        for (int i = 0; i < pickCount; ++i)
        {
            const auto& candidate = candidates[static_cast<std::size_t> (i)];
            const double u = players::unit (seed, drawKey (candidate.bar), u32 (candidate.slot * 120),
                                            players::tag ("ghostVel"));
            const double quantile = juce::jlimit (0.0, 1.0, 0.5 + (u - 0.5) * u2Stretch);

            int velocity = measured
                               ? static_cast<int> (std::lround (stats->ghostVelocityQuantile (familyIndex, quantile)))
                               : 30;

            // 2H-A05: a family without ghosts has a zero quantile; keep the rules ghost level.
            if (measured && velocity <= 0)
                velocity = 30;

            velocity = juce::jlimit (kMeasuredVelocityFloor, kGhostVelocityCap, velocity);

            Hit hit;
            hit.piece = GroovePiece::snare;
            hit.bar = candidate.bar;
            hit.tick = candidate.slot * 120;
            hit.grid = candidate.grid;
            hit.beat = ghostBeat (candidate.bar, candidate.slot, candidate.grid);
            hit.velocity = velocity;
            hits.push_back (hit);
        }
    }

    /** A synthesised ghost keeps the band's grid and takes the S3 lean plus the S2 residual. */
    double ghostBeat (int bar, int slot, double grid) const
    {
        double leanMs = 0.0;

        if (stats != nullptr && stats->isBuilt() && familyIndex >= 0)
            leanMs = kLeanDepth * juce::jlimit (-12.0, 12.0,
                                                stats->leanMsAtQ (familyIndex, GroovePiece::snare, slot % 4));

        const auto t16 = static_cast<std::int64_t> (context.regionStartBar + bar) * 16 + slot;
        const double residualMs = context.residualMs ("snare", t16);
        const auto tempo = chunkTempo.find (bar / juce::jmax (1, spanBars));
        const double swingRatio = tempo != chunkTempo.end() ? tempo->second.second : sourceSwingRatio;
        const double placed = placeBeat (grid, 0.0, swingRatio, true);

        return juce::jmax (0.0, placed + players::msToBeats (leanMs + residualMs, realBpm));
    }

    /** True when a live snare family hit sits within windowBeats of a grid beat. */
    bool snareNear (double grid, double windowBeats) const
    {
        for (const auto& hit : hits)
            if (! hit.dead && isSnarePiece (hit.piece) && std::abs (hit.grid - grid) <= windowBeats + 1.0e-9)
                return true;

        return false;
    }

    /** True when the grid beat lies near a flam: a 32nd guard around two snare hits struck together. */
    bool flamNear (double grid) const
    {
        for (std::size_t i = 0; i < hits.size(); ++i)
        {
            if (hits[i].dead || ! isSnarePiece (hits[i].piece))
                continue;

            for (std::size_t j = i + 1; j < hits.size(); ++j)
            {
                if (hits[j].dead || ! isSnarePiece (hits[j].piece))
                    continue;

                if (std::abs (hits[i].grid - hits[j].grid) > kGhostClearBeats)
                    continue;

                if (std::abs (grid - hits[i].grid) <= 2.0 * kGhostClearBeats
                    || std::abs (grid - hits[j].grid) <= 2.0 * kGhostClearBeats)
                    return true;
            }
        }

        return false;
    }

    /** A-05: keep the corpus groove and bend the kicks toward the followed track.
        K1.5: a followed onset is a kick candidate only where strongbeats::followKickSlot says so: a
        strong beat or a push with a weight past the Lock gate, or a bass sixteenth at Lock 0.75 and up.
        1. A corpus kick within one sixteenth of a candidate snaps to it with probability followStrength.
        2. A candidate with no corpus kick nearby gains one at a table velocity: on a strong beat or a
           push with probability followStrength * w(slot), on a bass sixteenth with probability
           followStrength.
        3. A corpus kick on e or a with no candidate nearby is dropped with probability
           0.5 * followStrength. */
    void conformKicks()
    {
        if (followStrength <= 0.0 || context.followRhythm.empty())
            return;

        const bool bassRole = context.followRole == FollowRole::bass;

        struct FollowedKick
        {
            const RhythmOnset* onset = nullptr;
            strongbeats::KickSlot slot = strongbeats::KickSlot::none;
        };

        std::vector<FollowedKick> candidates;

        for (const auto& onset : context.followRhythm)
        {
            const int bar = static_cast<int> (std::floor (onset.gridBeat / kBarBeats + 1.0e-9));
            const auto slot = strongbeats::followKickSlot (strongbeats::inBarOf (onset.gridBeat, kBarBeats), onset.kick,
                                                           followStrength, strongbeats::barOf (context, bar, kBarBeats),
                                                           bassRole,
                                                           snareNear (onset.gridBeat, strongbeats::kSnareWindowBeats));
            if (slot != strongbeats::KickSlot::none)
                candidates.push_back ({ &onset, slot });
        }

        std::vector<const RhythmOnset*> followed;

        for (const auto& candidate : candidates)
            followed.push_back (candidate.onset);

        if (followed.empty())
            return;

        constexpr double tolerance = 0.26;   // one sixteenth plus a little

        auto nearest = [&followed] (double beat) -> const RhythmOnset*
        {
            const RhythmOnset* best = nullptr;
            double bestDistance = tolerance;

            for (const auto* onset : followed)
            {
                const double distance = std::abs (onset->gridBeat - beat);

                if (distance <= bestDistance)
                {
                    best = onset;
                    bestDistance = distance;
                }
            }

            return best;
        };

        for (auto& hit : hits)
        {
            if (hit.dead || hit.piece != GroovePiece::kick || hit.fill || hit.fixed)
                continue;

            if (const auto* onset = nearest (hit.grid))
                if (players::unit (seed, u32 (hit.bar), u32 (hit.tick), players::tag ("conformSnap")) < followStrength)
                {
                    hit.beat = juce::jmax (0.0, hit.beat + onset->gridBeat - hit.grid);
                    hit.grid = onset->gridBeat;
                    hit.conformed = true;
                }
        }

        for (const auto& candidate : candidates)
        {
            const auto* onset = candidate.onset;
            const double inBar = onset->gridBeat - std::floor (onset->gridBeat / kBarBeats) * kBarBeats;
            const int slotInBar = ((static_cast<int> (std::llround (inBar * 4.0)) % 16) + 16) % 16;

            bool have = false;

            for (const auto& hit : hits)
                if (! hit.dead && hit.piece == GroovePiece::kick
                    && std::abs (hit.grid - onset->gridBeat) <= tolerance)
                {
                    have = true;
                    break;
                }

            if (have)
                continue;

            const int bar = static_cast<int> (std::floor (onset->gridBeat / kBarBeats + 1.0e-9));

            if (bar < 0 || bar >= bars)
                continue;

            // K1.5: a strong beat or push keeps the table weight of its slot. A bass sixteenth is
            // added with the Lock itself, since its gate already passed at this Lock.
            const double chance = candidate.slot == strongbeats::KickSlot::strongOrPush
                                      ? followStrength * kickOnsetWeight (slotInBar)
                                      : followStrength;

            if (players::unit (seed, u32 (bar), u32 (slotInBar), players::tag ("conformAdd")) >= chance)
                continue;

            Hit hit;
            hit.piece = GroovePiece::kick;
            hit.bar = bar;
            hit.grid = onset->gridBeat;
            hit.beat = placeBeat (onset->gridBeat, 0.0, kStraightSwingRatio, false);
            hit.velocity = conformVelocity (bar, slotInBar);
            hit.conformed = true;
            hits.push_back (hit);
        }

        for (auto& hit : hits)
        {
            if (hit.dead || hit.piece != GroovePiece::kick || hit.fill || hit.fixed || hit.conformed)
                continue;

            const double inBar = hit.grid - std::floor (hit.grid / kBarBeats) * kBarBeats;
            const double frac = inBar - std::floor (inBar);
            const bool eOrA = std::abs (frac - 0.25) < 1.0e-3 || std::abs (frac - 0.75) < 1.0e-3;

            if (! eOrA || nearest (hit.grid) != nullptr)
                continue;

            if (players::unit (seed, u32 (hit.bar), u32 (hit.tick), players::tag ("conformDrop")) < 0.5 * followStrength)
                hit.dead = true;
        }

        // W0-2 (A5): a chord stab lands only on the downbeat of a 4-bar phrase start or a
        // section start, never on beats 2 and 4, and at most one per phrase.
        if (followStrength >= 0.4)
        {
            std::vector<int> stabbedPhrases;

            for (const auto& onset : context.followRhythm)
            {
                if (onset.cymbal < 0.65f)
                    continue;

                const int bar = static_cast<int> (std::floor (onset.gridBeat / kBarBeats + 1.0e-9));
                if (bar < 0 || bar >= bars || barLaysOut (bar))
                    continue;

                const int absBar = context.regionStartBar + bar;
                const int phrase = absBar / 4;
                const bool downbeat = std::abs (onset.gridBeat - bar * kBarBeats) < 0.02;
                const bool anchor = bar < static_cast<int> (plan.size())
                                    && plan[static_cast<size_t> (bar)].barInSection == 0;
                if (! downbeat || ! anchor || std::find (stabbedPhrases.begin(), stabbedPhrases.end(), phrase) != stabbedPhrases.end())
                    continue;

                const bool nearCrash = std::any_of (hits.begin(), hits.end(), [&onset] (const Hit& existing) {
                    return ! existing.dead && isCrashPiece (existing.piece)
                           && std::abs (existing.beat - onset.gridBeat) < 0.5;
                });
                if (! nearCrash)
                {
                    const int slotInBar = ((static_cast<int> (std::llround (onset.gridBeat * 4.0)) % 16) + 16) % 16;
                    if (players::unit (seed, u32 (bar), u32 (slotInBar), players::tag ("conformStab")) < followStrength)
                    {
                        addFixed (GroovePiece::crash, bar, onset.gridBeat,
                                  juce::jlimit (78, 122, onset.velocity), 0, false);
                        stabbedPhrases.push_back (phrase);
                    }
                }
            }
        }
    }

    /** N7B3 + N8: the fill plan of each bar, shared with the rules engine. Uses the performance's
        own harvested in-context fills and a seeded SongFillMotif palette (escalating by lift count)
        with natural-length separate-fill fallback. */
    void applyFills()
    {
        if (fillAmount <= 0.0)
            return;

        harvestInContextFills();
        buildSongFillMotif();

        for (int bar = 0; bar < bars; ++bar)
        {
            if (barLaysOut (bar) || fillOwnedByOther (bar))
                continue;

            const auto decision = planFillForBar (context, plan, bar, style, fillAmount, seed);

            if (decision.tier == FillTier::none)
                continue;

            if (decision.tier == FillTier::micro)
            {
                applyMicroSetup (bar);
                continue;
            }

            if (decision.tier == FillTier::transition && decision.direction == TransitionDirection::drop)
            {
                applyDropGesture (bar, decision.beats);
                continue;
            }

            const double barStartBeat = static_cast<double> (bar) * kBarBeats;
            const double energyNow = context.energyAt (barStartBeat);
            const double energyNext = context.energyAt (barStartBeat + kBarBeats);
            const bool noCrash = decision.tier == FillTier::phrase && ! plan[static_cast<size_t> (bar)].isSectionEnd;
            const int liftIndex = priorLiftCount (bar);
            const auto chosen = selectMotifFill (decision, liftIndex);

            if (! chosen.valid)
                continue;

            const int finalCeiling = escalatedCeiling (decision, liftIndex);
            const int velBoost = escalationVelocityBoost (decision, liftIndex);

            if (chosen.inContext)
            {
                if (! spliceHarvestedFill (bar, decision.beats, chosen.index, noCrash, energyNow, energyNext,
                                           finalCeiling, velBoost))
                {
                    const int fallback = pickSeparateFill (decision.beats, fillComplexity, "motif.fallback", -1, -1);

                    if (fallback >= 0)
                        spliceFill (bar, decision.beats, fallback, noCrash, energyNow, energyNext,
                                    finalCeiling, velBoost);
                }
            }
            else
            {
                spliceFill (bar, decision.beats, chosen.index, noCrash, energyNow, energyNext,
                            finalCeiling, velBoost);
            }
        }
    }

    /** N7B3: a micro fill writes no tom and no crash, and leaves the landing alone. It opens the closed hat on the
        and of 4 (the hat that follows closes it, or a pedal does), or it adds a kick on the last 16th. */
    void applyMicroSetup (int bar)
    {
        const double barStartBeat = static_cast<double> (bar) * kBarBeats;
        const double hatGrid = barStartBeat + 3.5;
        const double nextGrid = barStartBeat + 4.0;

        Hit* closedHat = nullptr;

        for (auto& hit : hits)
            if (! hit.dead && hit.bar == bar && hit.piece == GroovePiece::hatClosed && std::abs (hit.grid - hatGrid) < 1.0e-6)
            {
                closedHat = &hit;
                break;
            }

        if (closedHat != nullptr)
        {
            const int hatVelocity = closedHat->velocity;
            closedHat->piece = GroovePiece::hatOpen;
            closedHat->openness = 200;
            closedHat->fill = true;

            bool closed = false;
            bool nextCrash = false;

            for (const auto& hit : hits)
            {
                if (hit.dead)
                    continue;

                closed = closed || (isHatPiece (hit.piece) && std::abs (hit.grid - nextGrid) < 1.0e-6);
                nextCrash = nextCrash || (isCrashPiece (hit.piece) && std::abs (hit.grid - nextGrid) < 1.0e-6);
            }

            if (! closed && ! nextCrash && bar + 1 < bars)
                addFixed (GroovePiece::hatPedal, bar + 1, nextGrid, hatVelocity, 0, true);

            return;
        }

        int loudest = 0;

        for (const auto& hit : hits)
            if (! hit.dead && hit.bar == bar && hit.piece == GroovePiece::kick)
                loudest = juce::jmax (loudest, hit.velocity);

        const int velocity = loudest > 0 ? juce::roundToInt (0.8 * loudest) : 90;
        addFixed (GroovePiece::kick, bar, barStartBeat + 3.75, velocity, 0, true);
    }

    /** N7B3: the gesture into a quieter section. The last beats of the bar thin and fade, the toms go, the last half beat
        keeps only its kick, and the next bar lands without a crash. */
    void applyDropGesture (int bar, int beats)
    {
        const double barStartBeat = static_cast<double> (bar) * kBarBeats;
        const double barEnd = barStartBeat + kBarBeats;
        const double windowStart = barEnd - static_cast<double> (beats);
        const double breathStart = barStartBeat + 3.5;

        for (auto& hit : hits)
        {
            const bool inWindow = hit.grid >= windowStart - 1.0e-6 && hit.grid < barEnd - 1.0e-6;

            if (inWindow && ! hit.dead && ! hit.fixed)
            {
                const double position = juce::jlimit (0.0, 1.0, (hit.grid - windowStart) / static_cast<double> (beats));
                hit.velocity = juce::roundToInt (hit.velocity * (0.78 + (0.45 - 0.78) * position));
            }

            if (inWindow && isTomPiece (hit.piece))
                hit.dead = true;

            if (hit.grid >= breathStart - 1.0e-6 && hit.grid < barEnd - 1.0e-6 && hit.piece != GroovePiece::kick)
                hit.dead = true;
        }

        if (bar + 1 < bars)
            landingBar[static_cast<size_t> (bar + 1)] = true;
    }

    void applyPushes()
    {
        const auto& pushes = context.decisions.pushIntoSection;

        for (size_t i = 0; i < context.sections.size() && i < pushes.size(); ++i)
        {
            if (! pushes[i])
                continue;

            const double anticipation = context.sections[i].startBeat
                                        - (context.isOddMeter() ? context.pulseBeats() : 0.5);

            if (anticipation < 0.0 || anticipation >= context.regionLengthBeats - 1.0e-6)
                continue;

            const int bar = juce::jlimit (0, bars - 1, static_cast<int> (std::floor (anticipation / kBarBeats + 1.0e-9)));

            if (barLaysOut (bar))
                continue;

            const int vel = 100 + static_cast<int> (std::lround (15.0 * ixAt (bar)));
            bool hasKick = false;
            bool hasCrash = false;

            for (const auto& existing : hits)
            {
                if (existing.dead || std::abs (existing.beat - anticipation) > 0.02)
                    continue;

                hasKick = hasKick || existing.piece == GroovePiece::kick;
                hasCrash = hasCrash || isCrashPiece (existing.piece);
            }

            if (! hasKick)
                addFixed (GroovePiece::kick, bar, anticipation, vel, 0, false);

            if (! hasCrash)
            {
                removeHatsAndRides (bar, anticipation);
                addFixed (GroovePiece::crash, bar, anticipation, vel, 0, false);
            }
        }
    }

    /** Crash on a fill landing or a section start, kick too when the previous region ended with a fill. */
    void applyCrashes()
    {
        for (int bar = 0; bar < bars; ++bar)
        {
            if (barLaysOut (bar))
                continue;

            const auto b = static_cast<size_t> (bar);
            const double start = bar * kBarBeats;
            const double ix = ixBar[b];

            if (bar == 0 && context.previousRegionEndedWithFill)
                addFixed (GroovePiece::kick, 0, 0.0, 100 + static_cast<int> (std::lround (15.0 * ix)), 0, false);

            if (context.isSectionStartBar (bar) && ! landingBar[b])
            {
                removeHatsAndRides (bar, start);
                addFixed (GroovePiece::crash, bar, start, 100 + static_cast<int> (std::lround (15.0 * ix)), 0, false);
            }
        }
    }

    /** N3: the beat a decided push anticipates a section on, as applyPushes places it. */
    bool isPushAnticipation (double beat) const
    {
        const auto& pushes = context.decisions.pushIntoSection;

        for (size_t i = 0; i < context.sections.size() && i < pushes.size(); ++i)
        {
            const double anticipation = context.sections[i].startBeat
                                        - (context.isOddMeter() ? context.pulseBeats() : 0.5);

            if (pushes[i] && std::abs (beat - anticipation) <= 0.02)
                return true;
        }

        return false;
    }

    /** N3: a crash sounds only at a section's first bar, the bar after a bigFill, or the song's last bar,
        or on the anticipation of a decided push. Fill landings and chord stabs pass through here. */
    void limitCrashes()
    {
        for (auto& hit : hits)
            if (! hit.dead && isCrashPiece (hit.piece) && ! isPushAnticipation (hit.beat)
                && ! context.crashAllowedInBar (plan, hit.bar))
                hit.dead = true;
    }

    void cutAtRegionEnd()
    {
        for (auto& hit : hits)
            if (hit.bar >= bars || hit.beat >= context.regionLengthBeats - 1.0e-9)
                hit.dead = true;
    }

    /** At most two hand pieces in any 15 ms window; no hat or ride within 15 ms of a crash or tom. */
    void limitHands()
    {
        // E2-09: sort crash/tom timestamps once and test hats/rides with lower_bound.
        std::vector<double> crashOrTomMs;
        for (const auto& other : hits)
            if (! other.dead && (isCrashPiece (other.piece) || isTomPiece (other.piece)))
                crashOrTomMs.push_back (msOf (other));

        if (! crashOrTomMs.empty())
        {
            std::sort (crashOrTomMs.begin(), crashOrTomMs.end());
            const double tol = kWindowMs + 1.0e-9;

            for (size_t i = 0; i < hits.size(); ++i)
            {
                auto& hit = hits[i];
                if (hit.dead || ! (isHatPiece (hit.piece) || isRidePiece (hit.piece)))
                    continue;

                const double t = msOf (hit);
                auto it = std::lower_bound (crashOrTomMs.begin(), crashOrTomMs.end(), t - tol);
                if (it != crashOrTomMs.end() && std::abs (*it - t) <= tol)
                    hit.dead = true;
            }
        }

        std::vector<size_t> order;

        for (size_t i = 0; i < hits.size(); ++i)
            if (! hits[i].dead && isHandPiece (hits[i].piece))
                order.push_back (i);

        std::stable_sort (order.begin(), order.end(),
                          [this] (size_t a, size_t b) { return msOf (hits[a]) < msOf (hits[b]); });

        std::vector<size_t> members;
        for (size_t pos = 0; pos < order.size(); ++pos)
        {
            const size_t anchor = order[pos];

            while (! hits[anchor].dead)
            {
                const double start = msOf (hits[anchor]);
                members.clear();

                for (size_t q = pos; q < order.size(); ++q)
                {
                    const size_t j = order[q];

                    if (hits[j].dead)
                        continue;

                    if (msOf (hits[j]) > start + kWindowMs + 1.0e-9)
                        break;

                    members.push_back (j);
                }

                if (members.size() <= 2)
                    break;

                size_t victim = members.front();

                for (size_t j : members)
                {
                    const int rankJ = victimRank (hits[j]);
                    const int rankV = victimRank (hits[victim]);

                    if (rankJ < rankV
                        || (rankJ == rankV && hits[j].velocity < hits[victim].velocity)
                        || (rankJ == rankV && hits[j].velocity == hits[victim].velocity
                            && msOf (hits[j]) > msOf (hits[victim])))
                        victim = j;
                }

                hits[victim].dead = true;
            }
        }
    }

    /** pieceMask bit i is DrumPiece i; a piece with its bit cleared is never output. */
    bool pieceAllowed (GroovePiece piece) const
    {
        static const DrumMap generalMap = DrumMap::generalMidi();
        const int bit = static_cast<int> (generalMap.pieceFor (pitchOf (piece)));
        return bit >= 32 || ((request.pieceMask >> bit) & 1u) != 0u;
    }

    /** 2H-A11: the request's own note numbers for the pieces it names, so a custom pad map
        survives the corpus render. */
    int pitchForPiece (GroovePiece piece) const noexcept
    {
        switch (piece)
        {
            case GroovePiece::hatClosed: return juce::jlimit (0, 127, request.closedHatNote);
            case GroovePiece::hatOpen:   return juce::jlimit (0, 127, request.openHatNote);
            case GroovePiece::hatPedal:  return juce::jlimit (0, 127, request.pedalHatNote);
            case GroovePiece::crash:     return juce::jlimit (0, 127, request.crashNote);
            case GroovePiece::ride:      return juce::jlimit (0, 127, request.rideNote);
            default:                     return pitchOf (piece);
        }
    }

    /** Final notes: articulation, lengths, CC4 hi-hat openness, sorted like the drummer generator. */
    std::vector<DrumNote> finish() const
    {
        const bool rideAllowed = pieceAllowed (GroovePiece::ride);
        const bool hatClosedAllowed = pieceAllowed (GroovePiece::hatClosed);
        const bool hatOpenAllowed = pieceAllowed (GroovePiece::hatOpen);
        const bool hatAllowed = hatClosedAllowed || hatOpenAllowed;

        std::vector<Hit> resolved;
        resolved.reserve (hits.size());

        for (const auto& hit : hits)
        {
            if (hit.dead)
                continue;

            Hit copy = hit;
            if ((copy.piece == GroovePiece::ride || copy.piece == GroovePiece::rideBell)
                && ! rideAllowed && hatAllowed)
            {
                const bool wantOpen = (hit.piece == GroovePiece::rideBell && hatOpenAllowed && request.hatOpenness >= 0.45)
                                      || ! hatClosedAllowed;
                copy.piece = wantOpen ? GroovePiece::hatOpen : GroovePiece::hatClosed;
                copy.openness = wantOpen ? 96 : 0;
            }
            else if ((copy.piece == GroovePiece::hatClosed || copy.piece == GroovePiece::hatOpen)
                     && ! hatAllowed && rideAllowed)
            {
                copy.piece = GroovePiece::ride;
                copy.openness = 0;
            }

            if (pieceAllowed (copy.piece))
                resolved.push_back (copy);
        }

        std::vector<double> hatBeats;

        for (const auto& hit : resolved)
            if (isHatPiece (hit.piece))
                hatBeats.push_back (hit.beat);

        std::sort (hatBeats.begin(), hatBeats.end());

        std::vector<DrumNote> notes;
        std::vector<std::pair<double, int>> hatOpenness;

        for (const auto& hit : resolved)
        {
            if (hit.beat >= context.regionLengthBeats - 0.01)
                continue;

            DrumNote note;
            note.pitch = pitchForPiece (hit.piece);
            note.startBeats = hit.beat;
            note.velocity = juce::jlimit (1, 127, hit.velocity);
            note.channel = kDrumChannel;
            note.muted = false;
            note.articulation = articulationOf (hit);
            const double maxAvail = juce::jmax (0.01, context.regionLengthBeats - hit.beat);
            note.lengthBeats = juce::jmin (maxAvail, lengthOf (hit, note.articulation, hatBeats));
            notes.push_back (note);

            if (hit.piece == GroovePiece::hatClosed || hit.piece == GroovePiece::hatOpen)
                hatOpenness.emplace_back (hit.beat, hit.openness);
        }

        std::sort (hatOpenness.begin(), hatOpenness.end());

        notes.push_back (controllerNote (0.0, kCc4Closed));

        // A-06: a CC4 goes out for a change of at least 12, five milliseconds before the hat,
        // and a closed value always follows an open hat.
        int lastSent = kCc4Closed;
        bool openPending = false;
        const double leadBeats = kCc4LeadMs * realBpm / 60000.0;

        for (const auto& entry : hatOpenness)
        {
            const int value = controllerFor (entry.second);
            const int label = opennessLabel (entry.second);
            const bool changed = std::abs (value - lastSent) >= kOpennessJump;
            const bool closesAfterOpen = openPending && label == 0;

            if (changed || closesAfterOpen)
            {
                notes.push_back (controllerNote (juce::jmax (0.0, entry.first - leadBeats), value));
                lastSent = value;
            }

            openPending = label != 0;
        }

        std::stable_sort (notes.begin(), notes.end(), [] (const DrumNote& a, const DrumNote& b)
        {
            if (a.startBeats != b.startBeats)
                return a.startBeats < b.startBeats;

            if (a.pitch != b.pitch)
                return a.pitch < b.pitch;

            return a.articulation < b.articulation;
        });

        return notes;
    }

private:
    const DrummerRequest& request;
    const BandContext& context;
    const GrooveLibrary& library;

    struct HarvestedFill
    {
        int phraseIndex = -1;
        int barInPhrase = 0;
        int startTick = 0;
        int naturalBeats = 2;
        int density = 0;
        int meanVelocity = 90;
        int sourceBpm = 120;
        bool sameTake = true;
        double densityRank = 0.5;
        std::vector<GrooveEvent> events;
        std::vector<GrooveEvent> landingEvents;
    };

    struct FillChoice
    {
        bool valid = false;
        bool inContext = false;
        int index = -1;
        int naturalBeats = 2;
    };

    struct SongFillMotif
    {
        bool built = false;
        FillChoice shortFill;
        FillChoice longFill;
        FillChoice climaxFill;
    };

    std::vector<double> ixBar;
    std::vector<double> cxBar;
    std::vector<int> sectionOfBar;
    std::vector<bool> liftBar;
    std::vector<bool> softBar;
    std::vector<bool> simplifyBar;
    std::vector<bool> thinBar;
    std::vector<bool> landingBar;
    std::vector<Hit> hits;
    std::map<int, FillPool> pools;
    mutable std::map<int, std::pair<double, double>> chunkTempo; // 2H-A11: sibling take bpm and swing
    std::vector<HarvestedFill> harvestedFills;
    SongFillMotif fillMotif;

    double msOf (const Hit& hit) const noexcept
    {
        return hit.beat * 60000.0 / realBpm;
    }

    double ixAt (int bar) const noexcept
    {
        return ixBar[static_cast<size_t> (bar)];
    }

    /** Inverse of a warp that moved the off-eighth to sourceRatio: the even grid position
        an as-played beat came from. */
    double unwarpSwing (double beat, double sourceRatio) const
    {
        const double pairStart = std::floor (beat + 1.0e-9);
        const double inPair = beat - pairStart;
        const double sourceOffset = juce::jlimit (0.1, 0.9, sourceRatio);

        if (inPair < sourceOffset)
            return pairStart + inPair * (0.5 / sourceOffset);

        return pairStart + 0.5 + (inPair - sourceOffset) * (0.5 / (1.0 - sourceOffset));
    }

    /** Moves the source off-eighth (sourceRatio of a beat) to the band's swing position.
        Downbeats stay put and both halves of the beat scale in proportion, so a swung
        performance is remapped to the band instead of being swung a second time. A
        straight source keeps its own microtiming and takes the band warp directly.
        With no band swing a swung take keeps its own swing (A-07, R20 B5). */
    double warpSwing (double beat, double sourceRatio) const
    {
        const double bandSwing = juce::jlimit (0.0, 1.0, context.pocket.swing);

        if (context.pocket.swingSixteenths)
        {
            // A triplet source is already swung; shaping it again would swing it twice.
            if (sourceRatio >= kSwungSwingRatio)
                return beat;

            return context.swungBeat (beat);
        }

        // 2H-A04 and 2H-A11: the source is swung when the take's own grid is swung or when
        // the chunk's sibling ratio says so. Keep the recorded off eighth with no band
        // swing, and unwarp from exactly 2/3 before a band swing.
        const bool swungSource = swungGrid || sourceRatio >= kSwungSwingRatio;

        if (! swungSource)
            return context.swungBeat (beat);

        if (bandSwing <= 0.0)
            return beat;

        return context.swungBeat (unwarpSwing (beat, 2.0 / 3.0));
    }

    /** Straight grid to a swung grid at ratio: the off-eighth of each beat lands on ratio. */
    static double swingWarp (double beat, double ratio) noexcept
    {
        const double pairStart = std::floor (beat + 1.0e-9);
        const double inPair = beat - pairStart;
        const double split = juce::jlimit (0.5, 0.75, ratio);

        if (inPair < 0.5)
            return pairStart + inPair * (split / 0.5);

        return pairStart + split + (inPair - 0.5) * ((1.0 - split) / 0.5);
    }

    /** Timing transform shared by grooves, fills and landings. sourceRatio is the
        off-eighth position the source performance was played at. */
    double placeBeat (double gridBeat, double offsetMs, double sourceRatio, bool snare,
                      bool fromChosenTake = false) const
    {
        const double base = warpSwing (gridBeat, sourceRatio);
        // K1: centre the chosen take's pocket on the grid before humanize and feel shape it.
        // Only offsets recorded in that take move; hits the renderer places itself (offset 0:
        // crashes, landings, conformed kicks) and fills from other takes are already on the grid.
        const double recorded = fromChosenTake ? offsetMs - pocketCentreMs : offsetMs;
        const double ms = recorded * humanScale - feelMs - (snare ? feel * 3.0 : 0.0);
        return juce::jmax (0.0, base + players::msToBeats (ms, realBpm));
    }

    /** Velocity of a conformed kick: the family's own table at the slot when the tables are
        built, else the intensity shaped nominal. */
    int conformVelocity (int bar, int slot) const
    {
        const int barIndex = juce::jlimit (0, juce::jmax (0, bars - 1), bar);
        const double ix = ixBar[static_cast<std::size_t> (barIndex)];

        if (stats != nullptr && stats->isBuilt() && familyIndex >= 0)
        {
            const double u = players::unit (seed, u32 (bar), u32 (slot), players::tag ("conformVel"));
            const int sampled = static_cast<int> (std::lround (
                stats->sampleVelocity (familyIndex, GroovePiece::kick, slot, u, ix, dynamics)));

            // 2H-A05: a slot with no corpus hits, or one whose quantile sits under the
            // audible floor, falls back to the pooled kick level.
            if (stats->pieceHitCount (familyIndex, GroovePiece::kick, slot) <= 0
                || sampled < kMeasuredVelocityFloor)
            {
                const double pooled = stats->meanVelocity (familyIndex, GroovePiece::kick);

                if (pooled > 0.0)
                    return juce::jlimit (1, 127, static_cast<int> (std::lround (pooled)));
            }

            return juce::jlimit (1, 127, sampled);
        }

        return 100 + static_cast<int> (std::lround (18.0 * ix));
    }

    int performedVelocity (int raw, double mean, double ix) const
    {
        const double shaped = mean + (raw - mean) * (0.7 + 0.6 * dynamics);
        const int hit = static_cast<int> (std::lround (shaped));
        // K1.5: the chorus boost is scaled by the headroom the hit has left under 127, so a hit near
        // the top gains little and the boost cannot push it past the knee on its own. A cut (a section
        // quieter than the take) is not scaled: headroom says nothing about how far a hit may drop.
        const double step = (ix - velRank) * 30.0;
        const double boost = step > 0.0 ? step * DrumGrooveEngine::chorusBoostShare (hit) : step;
        return softKnee (hit + static_cast<int> (std::lround (boost)));
    }

    /** K1: a soft knee above 112 keeps the top of the range for accents, landings and crashes.
        With the pocket centred, the N7A check saw half the chorus backbeats of some takes
        pinned at 127 (the old early timing had hidden them from it). 127 becomes 118, and
        only a value past 149 still reaches 127. */
    static int softKnee (int velocity) noexcept
    {
        constexpr int knee = 112;
        return velocity <= knee ? velocity : knee + static_cast<int> (std::lround ((velocity - knee) * 0.4));
    }

    /** N8: harvest in-context fill bars directly from the chosen performance's phrases at run time.
        A bar counts as an in-context fill when its late toms plus non-backbeat loud snares exceed
        the performance's median bar by at least 2 (guard from report 52 section 2).
        When the chosen take has fewer than 2 fill bars in its stored phrases, also harvests from
        same-drummer, same-family, close-tempo sibling beat takes (with lower weight than same-take). */
    void harvestInContextFills()
    {
        harvestedFills.clear();

        if (performanceIndex < 0 || static_cast<size_t> (performanceIndex) >= library.performances().size()
            || std::abs (timeScale - 1.0) > 1.0e-6)
            return;

        const auto& phrases = library.phrases();
        constexpr int kBarTicks = kBeatsPerBar * kTicksPerBeat; // 1920
        constexpr int kMinStartTick = 360;                      // beat 0.75
        constexpr int kMaxStartTick = 1848;                     // beat 3.85

        auto isBackbeatTick = [] (int tick) noexcept
        {
            return std::abs (tick - kTicksPerBeat) <= 60 || std::abs (tick - 3 * kTicksPerBeat) <= 60;
        };

        auto isFillSignalEvent = [&isBackbeatTick] (const GrooveEvent& e, int localTick) noexcept
        {
            if (localTick < kMinStartTick || localTick >= kLandingTick)
                return false;

            if (isTomPiece (e.piece))
                return true;

            return isSnarePiece (e.piece) && e.velocity >= 45 && ! isBackbeatTick (localTick);
        };

        auto harvestFromPerformance = [&] (int perfIdx, bool sameTake)
        {
            const auto& perf = library.performances()[static_cast<size_t> (perfIdx)];

            struct BarScan
            {
                int phraseIndex = -1;
                int barInPhrase = 0;
                int signalCount = 0;
                int firstSignalTick = 0;
                int meanVelocity = 90;
            };

            std::vector<BarScan> scans;
            std::vector<int> signalCounts;

            for (int p = perf.firstPhrase; p < perf.firstPhrase + perf.phraseCount; ++p)
            {
                if (p < 0 || static_cast<size_t> (p) >= phrases.size())
                    continue;

                const auto& phrase = phrases[static_cast<size_t> (p)];
                const GrooveEvent* events = library.phraseEvents (phrase);

                if (events == nullptr || phrase.eventCount <= 0)
                    continue;

                for (int localBar = 0; localBar < 2; ++localBar)
                {
                    const int barOffset = localBar * kBarTicks;
                    int totalInBar = 0;
                    int signal = 0;
                    int firstTick = kBarTicks;

                    for (int e = 0; e < phrase.eventCount; ++e)
                    {
                        const int localTick = static_cast<int> (events[e].tick) - barOffset;

                        if (localTick < 0 || localTick >= kBarTicks)
                            continue;

                        ++totalInBar;

                        if (isFillSignalEvent (events[e], localTick))
                        {
                            ++signal;
                            firstTick = juce::jmin (firstTick, localTick);
                        }
                    }

                    if (totalInBar == 0)
                        continue;

                    scans.push_back ({ p, localBar, signal, firstTick, juce::jmax (1, phrase.meanVelocity) });
                    signalCounts.push_back (signal);
                }
            }

            if (signalCounts.empty())
                return;

            std::sort (signalCounts.begin(), signalCounts.end());
            const int anchorMedian = signalCounts[signalCounts.size() / 2];

            for (const auto& scan : scans)
            {
                if (scan.signalCount < anchorMedian + 2)
                    continue;

                if (scan.firstSignalTick < kMinStartTick || scan.firstSignalTick >= kMaxStartTick)
                    continue;

                const auto& phrase = phrases[static_cast<size_t> (scan.phraseIndex)];
                const GrooveEvent* events = library.phraseEvents (phrase);

                if (events == nullptr)
                    continue;

                const int barOffset = scan.barInPhrase * kBarTicks;
                HarvestedFill candidate;
                candidate.phraseIndex = scan.phraseIndex;
                candidate.barInPhrase = scan.barInPhrase;
                candidate.startTick = scan.firstSignalTick;
                candidate.meanVelocity = scan.meanVelocity;
                candidate.sourceBpm = juce::jmax (40, perf.bpm);
                candidate.sameTake = sameTake;

                if (candidate.startTick >= 1320)
                    candidate.naturalBeats = 1;
                else if (candidate.startTick >= 840)
                    candidate.naturalBeats = 2;
                else if (candidate.startTick >= 480)
                    candidate.naturalBeats = 3;
                else
                    candidate.naturalBeats = 4;

                for (int e = 0; e < phrase.eventCount; ++e)
                {
                    const int localTick = static_cast<int> (events[e].tick) - barOffset;

                    if (localTick < candidate.startTick || localTick >= kLandingTick)
                        continue;

                    if (isCrashPiece (events[e].piece))
                        continue;

                    GrooveEvent rel = events[e];
                    rel.tick = static_cast<std::int16_t> (localTick);
                    candidate.events.push_back (rel);
                }

                if (candidate.events.size() < 2)
                    continue;

                auto collectLanding = [&candidate] (const GrooveEvent* nextEvents, int count, int targetTick)
                {
                    if (nextEvents == nullptr)
                        return;

                    for (int e = 0; e < count; ++e)
                    {
                        const int delta = static_cast<int> (nextEvents[e].tick) - targetTick;

                        if (delta >= -60 && delta <= 60
                            && (isCrashPiece (nextEvents[e].piece) || nextEvents[e].piece == GroovePiece::kick))
                        {
                            GrooveEvent land = nextEvents[e];
                            land.tick = static_cast<std::int16_t> (kLandingTick);
                            candidate.landingEvents.push_back (land);
                        }
                    }
                };

                if (scan.barInPhrase == 0)
                {
                    collectLanding (events, phrase.eventCount, kBarTicks);
                }
                else if (scan.phraseIndex + 1 < perf.firstPhrase + perf.phraseCount
                         && static_cast<size_t> (scan.phraseIndex + 1) < phrases.size())
                {
                    const auto& nextPhrase = phrases[static_cast<size_t> (scan.phraseIndex + 1)];

                    if (nextPhrase.indexInPerformance == phrase.indexInPerformance + 1)
                        collectLanding (library.phraseEvents (nextPhrase), nextPhrase.eventCount, 0);
                }

                candidate.density = static_cast<int> (candidate.events.size());
                harvestedFills.push_back (std::move (candidate));
            }
        };

        harvestFromPerformance (performanceIndex, true);

        if (harvestedFills.size() < 2)
        {
            const auto& allPerfs = library.performances();

            for (size_t p = 0; p < allPerfs.size(); ++p)
            {
                if (static_cast<int> (p) == performanceIndex)
                    continue;

                const auto& sibling = allPerfs[p];

                if (sibling.drummer != drummer)
                    continue;

                if (std::find (familyStyles.begin(), familyStyles.end(), sibling.styleIndex) == familyStyles.end())
                    continue;

                const double ratio = juce::jmax (1.0, static_cast<double> (sibling.bpm)) / realBpm;

                if (ratio < 0.78 || ratio > 1.28)
                    continue;

                harvestFromPerformance (static_cast<int> (p), false);
            }
        }

        std::vector<double> densities;
        densities.reserve (harvestedFills.size());

        for (const auto& h : harvestedFills)
            densities.push_back (static_cast<double> (h.density));

        const auto ranks = percentileRanks (densities);

        for (size_t i = 0; i < harvestedFills.size() && i < ranks.size(); ++i)
            harvestedFills[i].densityRank = ranks[i];
    }

    FillPool& poolFor (int length)
    {
        const auto found = pools.find (length);

        if (found != pools.end())
            return found->second;

        FillPool pool;
        const auto& libraryFills = library.fills();
        std::vector<double> densities;

        for (size_t i = 0; i < libraryFills.size(); ++i)
        {
            const auto& fill = libraryFills[i];

            if (std::find (familyStyles.begin(), familyStyles.end(), fill.styleIndex) == familyStyles.end())
                continue;

            if (! fillFitsWindow (static_cast<int> (i), length))
                continue;

            pool.indices.push_back (static_cast<int> (i));
            densities.push_back (static_cast<double> (fill.density));
        }

        pool.ranks = percentileRanks (densities);
        return pools.emplace (length, std::move (pool)).first->second;
    }

    /** True when the fill writes at least two events into the beats it would replace. */
    bool fillFitsWindow (int fillIndex, int length) const
    {
        const auto& fill = library.fills()[static_cast<size_t> (fillIndex)];
        const GrooveEvent* events = library.fillEvents (fill);

        if (events == nullptr)
            return false;

        const int threshold = (kBeatsPerBar - length) * kTicksPerBeat - 30;
        int inside = 0;

        for (int e = 0; e < fill.eventCount; ++e)
            if (events[e].tick >= threshold && events[e].tick < kLandingTick && ++inside >= 2)
                return true;

        return false;
    }

    /** N8: pick a harvested in-context fill from the chosen performance, keyed by (seed, performanceIndex, slotTag). */
    int pickHarvestedFill (int minBeats, int maxBeats, double targetCx, const char* slotTag,
                           int excludeA, int excludeB) const
    {
        const auto perfKey = u32 (juce::jmax (0, performanceIndex));
        int best = -1;
        double bestWeight = -1.0;

        for (size_t i = 0; i < harvestedFills.size(); ++i)
        {
            const int idx = static_cast<int> (i);

            if (idx == excludeA || idx == excludeB)
                continue;

            const auto& h = harvestedFills[i];

            if (h.naturalBeats < minBeats || h.naturalBeats > maxBeats)
                continue;

            const auto fillKey = u32 (h.phraseIndex * 2 + h.barInPhrase);
            const double sameTakeWeight = h.sameTake ? 3.0 : 1.0;
            const double weight = sameTakeWeight * (1.3 - std::abs (h.densityRank - targetCx))
                                * (0.5 + players::unit (seed, perfKey, players::tag (slotTag), fillKey));

            if (best < 0 || weight > bestWeight)
            {
                best = idx;
                bestWeight = weight;
            }
        }

        return best;
    }

    /** N8: natural-length separate-fill fallback, strongly preferring same drummer and un-cut length.
        No mutable recency state. */
    int pickSeparateFill (int length, double targetCx, const char* slotTag, int excludeA, int excludeB)
    {
        const FillPool& pool = poolFor (length);
        const auto& libraryFills = library.fills();
        const auto perfKey = u32 (juce::jmax (0, performanceIndex));

        auto pickWithExclude = [&] (bool applyExclude)
        {
            int best = -1;
            double bestWeight = -1.0;

            for (size_t j = 0; j < pool.indices.size(); ++j)
            {
                const int idx = pool.indices[j];

                if (applyExclude && (idx == excludeA || idx == excludeB))
                    continue;

                const auto& fill = libraryFills[static_cast<size_t> (idx)];
                const double sameDrummer = fill.drummer == drummer ? 3.5 : 1.0;
                const double lengthFit = fill.lengthBeats == length ? 3.0
                                       : (fill.lengthBeats < length ? 1.8 : 0.45);
                const double ratio = juce::jmax (1.0, static_cast<double> (fill.bpm)) / realBpm;
                const double logRatio = std::log (ratio) / 0.30;
                const double tempo = std::exp (-logRatio * logRatio);
                const double weight = sameDrummer * lengthFit * tempo
                                    * (1.3 - std::abs (pool.ranks[j] - targetCx))
                                    * (0.5 + players::unit (seed, perfKey, players::tag (slotTag), u32 (idx)));

                if (best < 0 || weight > bestWeight)
                {
                    best = idx;
                    bestWeight = weight;
                }
            }

            return best;
        };

        const int primary = pickWithExclude (true);
        return primary >= 0 ? primary : pickWithExclude (false);
    }

    /** N8: pick one seeded 3-slot fill palette (short, long, climax) per performance. */
    void buildSongFillMotif()
    {
        fillMotif = SongFillMotif {};
        fillMotif.built = true;

        int usedHarvestA = -1;
        int usedHarvestB = -1;
        int usedSepA = -1;
        int usedSepB = -1;

        auto makeHarvestChoice = [this] (int idx) -> FillChoice
        {
            FillChoice c;
            c.valid = true;
            c.inContext = true;
            c.index = idx;
            c.naturalBeats = harvestedFills[static_cast<size_t> (idx)].naturalBeats;
            return c;
        };

        auto makeSeparateChoice = [this] (int idx) -> FillChoice
        {
            FillChoice c;
            c.valid = true;
            c.inContext = false;
            c.index = idx;
            c.naturalBeats = juce::jlimit (1, 4, library.fills()[static_cast<size_t> (idx)].lengthBeats);
            return c;
        };

        // 1. Short motif (1-2b): internal phrase fills and Chorus 1 (lift 0).
        int hShort = pickHarvestedFill (1, 2, fillComplexity, "motif.short", -1, -1);

        if (hShort < 0)
            hShort = pickHarvestedFill (1, 3, fillComplexity, "motif.short", -1, -1);

        if (hShort >= 0)
        {
            fillMotif.shortFill = makeHarvestChoice (hShort);
            usedHarvestA = hShort;
        }
        else
        {
            int sShort = pickSeparateFill (2, fillComplexity, "motif.short", -1, -1);

            if (sShort < 0)
                sShort = pickSeparateFill (1, fillComplexity, "motif.short", -1, -1);

            if (sShort >= 0)
            {
                fillMotif.shortFill = makeSeparateChoice (sShort);
                usedSepA = sShort;
            }
        }

        // 2. Long motif (2-4b): Chorus 2 (lift 1), distinct from short when available.
        const double longCx = juce::jmin (1.0, fillComplexity + 0.08);
        int hLong = pickHarvestedFill (2, 4, longCx, "motif.long", usedHarvestA, -1);

        if (hLong < 0)
            hLong = pickHarvestedFill (1, 4, longCx, "motif.long", usedHarvestA, -1);

        if (hLong >= 0)
        {
            fillMotif.longFill = makeHarvestChoice (hLong);
            usedHarvestB = hLong;
        }
        else
        {
            int sLong = pickSeparateFill (3, longCx, "motif.long", usedSepA, -1);

            if (sLong < 0)
                sLong = pickSeparateFill (2, longCx, "motif.long", usedSepA, -1);

            if (sLong >= 0)
            {
                fillMotif.longFill = makeSeparateChoice (sLong);
                usedSepB = sLong;
            }
            else
            {
                fillMotif.longFill = fillMotif.shortFill;
            }
        }

        // 3. Climax motif (2-4b): Final Chorus / 3rd+ lift, escalating density.
        const double climaxCx = juce::jmin (1.0, fillComplexity + 0.18);
        int hClimax = pickHarvestedFill (2, 4, climaxCx, "motif.climax", usedHarvestA, usedHarvestB);

        if (hClimax < 0)
            hClimax = pickHarvestedFill (1, 4, climaxCx, "motif.climax", usedHarvestA, usedHarvestB);

        if (hClimax >= 0)
        {
            fillMotif.climaxFill = makeHarvestChoice (hClimax);
        }
        else
        {
            int sClimax = pickSeparateFill (4, climaxCx, "motif.climax", usedSepA, usedSepB);

            if (sClimax < 0)
                sClimax = pickSeparateFill (2, climaxCx, "motif.climax", usedSepA, usedSepB);

            if (sClimax >= 0)
                fillMotif.climaxFill = makeSeparateChoice (sClimax);
            else
                fillMotif.climaxFill = fillMotif.longFill;
        }

        if (! fillMotif.shortFill.valid)
            fillMotif.shortFill = fillMotif.longFill;
    }

    /** N8: 0-based count of prior section-end Lift bars before this bar, derived strictly from song form. */
    int priorLiftCount (int bar) const noexcept
    {
        int count = 0;

        for (int b = 0; b < bar && static_cast<size_t> (b) < plan.size(); ++b)
        {
            const auto& entry = plan[static_cast<size_t> (b)];

            if (entry.isSectionEnd && entry.direction == TransitionDirection::lift)
                ++count;
        }

        return count;
    }

    /** N8: map FillDecision + liftIndex onto the song's seeded motif palette.
        Any Lift escalates across liftIndex (0 short, 1 long, 2+ climax); Hold plays the short motif. */
    FillChoice selectMotifFill (const FillDecision& decision, int liftIndex) const noexcept
    {
        if (decision.direction != TransitionDirection::lift)
            return fillMotif.shortFill.valid ? fillMotif.shortFill : fillMotif.longFill;

        if (liftIndex <= 0)
            return fillMotif.shortFill.valid ? fillMotif.shortFill : fillMotif.longFill;

        if (liftIndex == 1)
            return fillMotif.longFill.valid ? fillMotif.longFill : fillMotif.shortFill;

        return fillMotif.climaxFill.valid ? fillMotif.climaxFill
                                          : (fillMotif.longFill.valid ? fillMotif.longFill : fillMotif.shortFill);
    }

    /** N8: escalation ceiling (always <= 122, preserving accent headroom from Chorus 1 to Final Chorus). */
    int escalatedCeiling (const FillDecision& decision, int liftIndex) const
    {
        const int bb = backbeatMaximum();

        if (decision.direction != TransitionDirection::lift)
            return juce::jlimit (76, 110, static_cast<int> (std::lround (0.85 * bb)));

        if (liftIndex <= 0)
            return juce::jlimit (80, 112, static_cast<int> (std::lround (0.88 * bb)));

        if (liftIndex == 1)
            return juce::jlimit (84, 118, static_cast<int> (std::lround (0.94 * bb)));

        return juce::jmin (122, juce::jmax (88, bb));
    }

    static int escalationVelocityBoost (const FillDecision& decision, int liftIndex) noexcept
    {
        if (decision.direction != TransitionDirection::lift)
            return -6;

        if (liftIndex <= 0)
            return -4;

        if (liftIndex == 1)
            return 2;

        return 8;
    }

    void removeHatsAndRides (int bar, double grid)
    {
        for (auto& hit : hits)
            if (! hit.dead && ! hit.fixed && ! hit.fill && hit.bar == bar
                && std::abs (hit.grid - grid) < 1.0e-6
                && (isHatPiece (hit.piece) || isRidePiece (hit.piece)))
                hit.dead = true;
    }

    void addFixed (GroovePiece piece, int bar, double grid, int velocity, int openness, bool fill)
    {
        Hit hit;
        hit.piece = piece;
        hit.bar = bar;
        hit.grid = grid;
        hit.beat = placeBeat (grid, 0.0, kStraightSwingRatio, isSnarePiece (piece));
        hit.velocity = velocity;
        hit.openness = openness;
        hit.fill = fill;
        hit.fixed = true;

        // 2H-A09: a fixed kick never doubles a kick the groove already plays on the same grid,
        // so a fill landing keeps one beat one kick.
        if (piece == GroovePiece::kick)
            for (auto& existing : hits)
                if (! existing.dead && existing.piece == GroovePiece::kick
                    && std::abs (existing.grid - grid) < 0.01)
                {
                    hit.velocity = juce::jmax (hit.velocity, existing.velocity);
                    existing = hit;
                    return;
                }

        hits.push_back (hit);
    }

    /** The take's own loudest backbeat snare, the floor for a landing (A2-04). */
    int backbeatMaximum() const
    {
        if (stats == nullptr || ! stats->isBuilt() || familyIndex < 0)
            return 120;

        return juce::jmax (static_cast<int> (std::lround (stats->quantile (familyIndex, GroovePiece::snare, 4, 0.95))),
                           static_cast<int> (std::lround (stats->quantile (familyIndex, GroovePiece::snare, 12, 0.95))));
    }

    void applyFillLanding (int bar, bool noCrash, double sourceMeanVelocity,
                           const std::vector<GrooveEvent>& landingEvents)
    {
        const int next = bar + 1;

        if (next >= bars)
            return;

        const double nextStart = next * kBarBeats;
        const auto nextIndex = static_cast<size_t> (next);
        const int landingFloor = backbeatMaximum();

        if (! landingEvents.empty() && ! noCrash)
        {
            removeHatsAndRides (next, nextStart);
            bool landedCrash = false;

            for (const auto& event : landingEvents)
            {
                landedCrash = landedCrash || isCrashPiece (event.piece);
                const int velocity = juce::jmax (performedVelocity (event.velocity, sourceMeanVelocity, ixAt (next)),
                                                 landingFloor);
                Hit hit;
                hit.piece = event.piece;
                hit.bar = next;
                hit.tick = event.tick;
                hit.grid = nextStart;
                hit.beat = placeBeat (nextStart, 0.0, kStraightSwingRatio, isSnarePiece (event.piece));
                hit.velocity = velocity;
                hit.openness = normalisedOpenness (event.piece, event.openness, restOpenness);
                hit.fill = false;
                hit.fixed = true;
                hits.push_back (hit);
            }

            // N8: an in-context take fill whose original next bar had only a kick still earns a crash
            // when landing into a new section or at high fill amount (limitCrashes still gates drops).
            if (! landedCrash && (fillAmount > 0.5 || context.isSectionStartBar (next)))
            {
                const int velocity = juce::jmax (96 + static_cast<int> (std::lround (20.0 * ixAt (next))), landingFloor);
                addFixed (GroovePiece::crash, next, nextStart, velocity, 0, false);
            }

            landingBar[nextIndex] = true;
        }
        else if (! noCrash && (fillAmount > 0.5 || context.isSectionStartBar (next)))
        {
            removeHatsAndRides (next, nextStart);
            const int velocity = juce::jmax (96 + static_cast<int> (std::lround (20.0 * ixAt (next))), landingFloor);
            addFixed (GroovePiece::crash, next, nextStart, velocity, 0, false);
            addFixed (GroovePiece::kick, next, nextStart, velocity, 0, false);
            landingBar[nextIndex] = true;
        }

        if (noCrash)
            landingBar[nextIndex] = true;
    }

    /** N8: splice a fill bar harvested from the chosen performance itself, preserving its natural start
        and take swing ratio. Returns false if the window holds no fill hits. */
    bool spliceHarvestedFill (int bar, int maxLength, int harvestedIndex, bool noCrash,
                              double energyNow, double energyNext, int finalCeiling, int velBoost)
    {
        if (harvestedIndex < 0 || static_cast<size_t> (harvestedIndex) >= harvestedFills.size())
            return false;

        const auto& h = harvestedFills[static_cast<size_t> (harvestedIndex)];
        const int encodedId = -(h.phraseIndex * 2 + h.barInPhrase + 1);

        const double barStart = bar * kBarBeats;
        const int clampedLength = juce::jlimit (1, 4, maxLength);
        const int minWindowTick = (kBeatsPerBar - clampedLength) * kTicksPerBeat - 30;
        const int effectiveStartTick = h.naturalBeats <= clampedLength ? h.startTick
                                                                       : juce::jmax (h.startTick, minWindowTick);
        const double cut = barStart + static_cast<double> (effectiveStartTick) / kTicksPerBeat;
        const double spanLength = juce::jmax (0.5, (barStart + kBarBeats) - cut);
        const double rise = juce::jmax (0.0, energyNext - energyNow);
        const double amplitude = 4.0 + 8.0 * fillAmount + 8.0 * rise;
        const bool lifting = rise >= 0.10;
        const int preCeiling = juce::jmax (60, finalCeiling - 8);

        auto crescendo = [cut, spanLength, amplitude, lifting] (Hit& hit)
        {
            const double position = juce::jlimit (0.0, 1.0, (hit.beat - cut) / spanLength);
            const double contour = lifting ? (0.84 + 0.16 * position) : 1.0;
            const double shaped = static_cast<double> (hit.velocity) * contour;
            const double target = shaped + amplitude * std::pow (position, 1.5) - amplitude * 0.35;
            hit.velocity = juce::jlimit (1, 127, static_cast<int> (std::lround (lifting ? target : std::max (shaped, target))));
        };

        std::vector<Hit> fillHits;

        for (const auto& event : h.events)
        {
            if (event.tick < effectiveStartTick || event.tick >= kLandingTick)
                continue;

            auto point = gridFor (event.tick, swungGrid, h.sourceBpm);

            if (point.tick > kLandingCeilingTick)
                point = GridPoint { kLandingCeilingTick, offsetMsFor (event.tick, kLandingCeilingTick, h.sourceBpm) };

            Hit hit;
            hit.piece = event.piece;
            hit.bar = bar;
            hit.tick = event.tick;
            hit.grid = barStart + static_cast<double> (point.tick) / kTicksPerBeat;
            hit.beat = placeBeat (hit.grid, point.offsetMs, sourceSwingRatio, isSnarePiece (event.piece), true);
            const int baseVel = performedVelocity (event.velocity, h.meanVelocity, ixAt (bar)) + velBoost;
            hit.velocity = juce::jlimit (1, preCeiling, baseVel);
            hit.openness = normalisedOpenness (event.piece, event.openness, restOpenness);
            hit.fill = true;
            crescendo (hit);
            hit.velocity = juce::jmin (hit.velocity, finalCeiling);
            fillHits.push_back (hit);
        }

        if (fillHits.empty())
            return false;

        fillsUsed.push_back (encodedId);
        ++inContextFillsUsed;

        for (auto& hit : hits)
            if (! hit.dead && ! hit.fixed && ! hit.fill && hit.bar == bar && hit.grid >= cut - 1.0e-6)
                hit.dead = true;

        hits.insert (hits.end(), fillHits.begin(), fillHits.end());
        applyFillLanding (bar, noCrash, static_cast<double> (h.meanVelocity), h.landingEvents);
        return true;
    }

    void spliceFill (int bar, int length, int fillIndex, bool noCrash, double energyNow, double energyNext,
                     int finalCeiling, int velBoost)
    {
        const auto& fill = library.fills()[static_cast<size_t> (fillIndex)];
        const GrooveEvent* events = library.fillEvents (fill);

        if (events == nullptr)
            return;

        const double barStart = bar * kBarBeats;
        const int effectiveLength = juce::jlimit (1, 4, juce::jmin (length, juce::jmax (1, fill.lengthBeats)));
        const double cut = barStart + (kBeatsPerBar - effectiveLength);
        // N8: re-quantise fallback fills to the take's own swing ratio rather than the fill's style family.
        const bool fillSwung = swungGrid;
        const double fillSwingRatio = sourceSwingRatio;
        const int threshold = (kBeatsPerBar - effectiveLength) * kTicksPerBeat - 30;

        const double spanStart = cut;
        const double spanLength = static_cast<double> (juce::jmax (1, effectiveLength));
        const double rise = juce::jmax (0.0, energyNext - energyNow);
        const double amplitude = 4.0 + 8.0 * fillAmount + 8.0 * rise;
        const bool lifting = rise >= 0.10;
        const int preCeiling = juce::jmax (60, finalCeiling - 8);

        auto crescendo = [spanStart, spanLength, amplitude, lifting] (Hit& hit)
        {
            const double position = juce::jlimit (0.0, 1.0, (hit.beat - spanStart) / spanLength);
            const double contour = lifting ? (0.84 + 0.16 * position) : 1.0;
            const double shaped = static_cast<double> (hit.velocity) * contour;
            const double target = shaped + amplitude * std::pow (position, 1.5) - amplitude * 0.35;
            hit.velocity = juce::jlimit (1, 127, static_cast<int> (std::lround (lifting ? target : std::max (shaped, target))));
        };

        std::vector<GrooveEvent> landingEvents;
        std::vector<Hit> fillHits;

        for (int e = 0; e < fill.eventCount; ++e)
        {
            const GrooveEvent& event = events[e];

            if (event.tick >= kLandingTick)
            {
                landingEvents.push_back (event);
                continue;
            }

            if (event.tick < threshold)
                continue;

            auto point = gridFor (event.tick, fillSwung, fill.bpm);

            if (point.tick > kLandingCeilingTick)
                point = GridPoint { kLandingCeilingTick, offsetMsFor (event.tick, kLandingCeilingTick, fill.bpm) };

            Hit hit;
            hit.piece = event.piece;
            hit.bar = bar;
            hit.tick = event.tick;
            hit.grid = barStart + static_cast<double> (point.tick) / kTicksPerBeat;
            hit.beat = placeBeat (hit.grid, point.offsetMs, fillSwingRatio, isSnarePiece (event.piece));
            const int baseVel = performedVelocity (event.velocity, fill.meanVelocity, ixAt (bar)) + velBoost;
            hit.velocity = juce::jlimit (1, preCeiling, baseVel);
            hit.openness = normalisedOpenness (event.piece, event.openness, restOpenness);
            hit.fill = true;
            crescendo (hit);
            hit.velocity = juce::jmin (hit.velocity, finalCeiling);
            fillHits.push_back (hit);
        }

        // A fill that writes nothing into this bar must not eat the groove it replaces.
        if (fillHits.empty())
            return;

        fillsUsed.push_back (fillIndex);

        // Groove events of this bar from beat 4 - L on are replaced by the fill.
        for (auto& hit : hits)
            if (! hit.dead && ! hit.fixed && ! hit.fill && hit.bar == bar && hit.grid >= cut - 1.0e-6)
                hit.dead = true;

        hits.insert (hits.end(), fillHits.begin(), fillHits.end());
        applyFillLanding (bar, noCrash, static_cast<double> (fill.meanVelocity), landingEvents);
    }

    static int victimRank (const Hit& hit) noexcept
    {
        if (isHatPiece (hit.piece))
            return 0;

        return isRidePiece (hit.piece) ? 1 : 2;
    }

    static juce::String articulationOf (const Hit& hit)
    {
        if (hit.fill)
            return "fill";

        if (isCrashPiece (hit.piece))
            return "crash";

        if (hit.piece == GroovePiece::hatOpen)
            return opennessLabel (hit.openness) >= 2 ? "open" : (opennessLabel (hit.openness) == 1 ? "semi" : "open");

        if (hit.piece == GroovePiece::hatClosed)
        {
            const int label = opennessLabel (hit.openness);

            if (label >= 2)
                return "open";

            if (label == 1)
                return "semi";
        }

        if (hit.piece == GroovePiece::snare && hit.velocity < 50)
            return "ghost";

        return "groove";
    }

    static double lengthOf (const Hit& hit, const juce::String& articulation, const std::vector<double>& hatBeats)
    {
        if (isHatPiece (hit.piece) && articulation == "open")
        {
            const auto next = std::upper_bound (hatBeats.begin(), hatBeats.end(), hit.beat + 1.0e-9);

            if (next == hatBeats.end())
                return 1.0;

            return juce::jlimit (0.12, 1.0, *next - hit.beat);
        }

        return baseLengthOf (hit.piece);
    }

    static int controllerFor (int openness) noexcept
    {
        const auto value = static_cast<int> (std::lround (110.0 - 100.0 * openness / 255.0));
        return juce::jlimit (0, 127, value);
    }

    static DrumNote controllerNote (double beat, int value)
    {
        DrumNote note;
        note.pitch = kCc4Pitch;
        note.startBeats = beat;
        note.lengthBeats = 0.0;
        note.velocity = juce::jlimit (1, 127, value);
        note.channel = kDrumChannel;
        note.muted = false;
        note.articulation = "cc4";
        return note;
    }
};

} // namespace

//==============================================================================
double DrumGrooveEngine::pocketCentreFor (std::vector<double> offsetsMs, double* spreadMs)
{
    if (spreadMs != nullptr)
        *spreadMs = 0.0;

    if (offsetsMs.size() < 8)
        return 0.0;

    // Sorted once: the median and the quartiles are read from the same order.
    std::sort (offsetsMs.begin(), offsetsMs.end());
    const std::size_t count = offsetsMs.size();
    const double median = offsetsMs[count / 2];
    const double spread = offsetsMs[(3 * count) / 4] - offsetsMs[count / 4];

    if (spreadMs != nullptr)
        *spreadMs = spread;

    // A loose take: its median is no real pocket, so the renderer must not centre on it.
    if (spread > 25.0)
        return 0.0;

    return juce::jlimit (-25.0, 25.0, median);
}

double DrumGrooveEngine::chorusBoostShare (int velocity) noexcept
{
    return juce::jlimit (0.0, 1.0, (127.0 - static_cast<double> (velocity)) / 63.0);
}

juce::var DrumGrooveChoice::toVar() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("served", served);
    object->setProperty ("reason", reason);
    object->setProperty ("family", family);
    object->setProperty ("drummer", drummer);
    object->setProperty ("performanceIndex", performanceIndex);
    object->setProperty ("sourceId", sourceId);
    object->setProperty ("sourceBpm", sourceBpm);
    object->setProperty ("pocketCentreMs", pocketCentreMs);
    object->setProperty ("pocketSpreadMs", pocketSpreadMs);

    juce::Array<juce::var> phrases;

    for (int index : phraseIndices)
        phrases.add (index);

    juce::Array<juce::var> fillList;

    for (int index : fillIndices)
        fillList.add (index);

    object->setProperty ("phraseIndices", juce::var (phrases));
    object->setProperty ("fillIndices", juce::var (fillList));
    object->setProperty ("inContextFillsUsed", inContextFillsUsed);
    return juce::var (object);
}

//==============================================================================
juce::StringArray DrumGrooveEngine::familiesForStyle (const juce::String& kantusStyle)
{
    juce::StringArray result;

    for (const auto& family : familyNamesFor (kantusStyle))
        result.add (family);

    return result;
}

bool DrumGrooveEngine::canServe (const DrummerRequest& request, const BandContext& context,
                                 const GrooveLibrary& library, juce::String* reason)
{
    const auto fail = [reason] (const juce::String& why)
    {
        if (reason != nullptr)
            *reason = why;

        return false;
    };

    if (! library.isLoaded())
        return fail ("library not loaded");

    // K-01: the corpus is a library of 4/4 phrases. Any other bar length, or any asymmetric
    // grouping, is the odd meter rules layer's job, and the reason says so before the style
    // is even considered.
    const double barBeats = context.beatsPerBar();
    const double roundedBar = std::round (barBeats);

    if (std::abs (barBeats - roundedBar) > 1.0e-9
        || context.isOddMeter()
        || std::abs (context.pocket.beatUnit - 1.0) > 1.0e-9
        || context.pocket.beatsPerBar != kBeatsPerBar)
    {
        return fail ("meter " + meters::signatureId (context.pocket.beatsPerBar,
                                                     context.meterDenominator())
                     + " is not a whole 4/4 phrase, the odd meter rules layer plays it");
    }

    const auto families = familyNamesFor (request.style);

    if (families.empty())
        return fail ("style " + request.style + " is programmed, rules engine plays it");

    // A3-07: the electronic rules profiles own their rolls and half time feels, so the
    // corpus never replaces them, even though their families measure the tables.
    if (DrummerGenerator::isElectronicStyle (request.style))
        return fail ("style " + request.style + " is programmed, rules engine plays it");

    for (const auto& family : families)
    {
        const int styleIndex = library.styleIndex (family);

        if (styleIndex < 0)
            continue;

        for (const auto& perf : library.performances())
            if (perf.styleIndex == styleIndex)
                return true;
    }

    return fail ("no performance in corpus for style " + request.style);
}

std::vector<DrumNote> DrumGrooveEngine::generate (const DrummerRequest& request, const BandContext& context,
                                                  const GrooveLibrary& library, const DrumGrooveOptions& options,
                                                  DrumGrooveChoice* choice)
{
    DrumGrooveChoice scratch;
    DrumGrooveChoice& result = choice != nullptr ? *choice : scratch;
    result = DrumGrooveChoice();

    juce::String reason;

    if (! canServe (request, context, library, &reason))
    {
        result.reason = reason;
        return {};
    }

    const auto families = familyNamesFor (request.style);
    std::vector<int> familyStyles;

    for (const auto& family : families)
        familyStyles.push_back (library.styleIndex (family));

    const auto seed = players::stream (request.seed, players::tag ("drumGroove"));
    const auto pick = choosePerformance (request, context, library, options, familyStyles, seed);

    if (! pick.found)
    {
        result.reason = "no performance in corpus for style " + request.style;
        return {};
    }

    const auto& perf = library.performances()[static_cast<size_t> (pick.performance)];

    Renderer renderer (request, context, library);
    renderer.seed = seed;
    renderer.bars = juce::jmax (1, request.bars);
    // R20 Sec 10: the half time rock style renders the corpus take at half speed.
    const bool styleHalfTime = lowerTrimmed (request.style) == "halftimerock";
    renderer.spanBars = (request.halfTime || styleHalfTime) ? 4 : (request.doubleTime ? 1 : 2);
    renderer.timeScale = (request.halfTime || styleHalfTime) ? 2.0 : (request.doubleTime ? 0.5 : 1.0);
    renderer.realBpm = juce::jmax (20.0, context.pocket.bpm);
    renderer.humanScale = juce::jlimit (0.0, 1.6, request.humanize / 0.5);
    renderer.feelMs = context.feelOffsetMs();
    renderer.feel = juce::jlimit (-1.0, 1.0, request.feel);
    renderer.complexity = clamp01 (request.complexity);
    renderer.intensity = clamp01 (request.intensity);
    renderer.dynamics = clamp01 (request.dynamics);
    renderer.ghostAmount = clamp01 (request.ghostAmount);
    renderer.fillAmount = clamp01 (request.fills);
    renderer.fillComplexity = clamp01 (request.fillComplexity);
    renderer.variation = clamp01 (request.variation);
    renderer.sourceSwingRatio = measuredSwingRatio (library, pick.performance);
    renderer.ballad = lowerTrimmed (request.style) == "ballad";
    renderer.swungGrid = renderer.sourceSwingRatio >= kSwungSwingRatio;
    // K1.5: takePocketMs gives 0 for a loose take. The spread is reported either way.
    renderer.pocketCentreMs = takePocketMs (library, pick.performance, renderer.swungGrid, &renderer.pocketSpreadMs);

    if (! options.centrePocket)
        renderer.pocketCentreMs = 0.0;

    renderer.drummer = perf.drummer;
    renderer.performanceIndex = pick.performance;
    renderer.performanceBpm = perf.bpm;
    renderer.busyRank = pick.busyRank;
    renderer.velRank = pick.velRank;
    renderer.kickComplexity = request.kickComplexity;
    renderer.snareComplexity = request.snareComplexity;
    renderer.hatComplexity = request.hatComplexity;
    renderer.familyStyles = familyStyles;
    renderer.stats = &GrooveStats::shared();
    renderer.restOpenness = closedHatRestOpenness (library, pick.performance);
    renderer.followStrength = juce::jlimit (0.0, 1.0, request.followStrength);
    renderer.style = request.style;
    renderer.familyIndex = pick.familyIndex >= 0 && pick.familyIndex < static_cast<int> (familyStyles.size())
                               ? familyStyles[static_cast<std::size_t> (pick.familyIndex)]
                               : -1;
    renderer.stats = &GrooveStats::shared();
    renderer.prepareBars();

    const auto run = renderer.chooseRun (playablePhrases (library, pick.performance));
    renderer.renderGrooves (run);
    result.figures = renderer.templatesVar();
    renderer.conformKicks();
    renderer.applyFills();
    renderer.applyPushes();
    renderer.applyCrashes();
    renderer.limitCrashes();
    renderer.cutAtRegionEnd();
    renderer.limitHands();
    renderer.varyVariedBars();

    auto notes = renderer.finish();
    DrummerGenerator::applySectionEnergy (notes, context, request);

    result.served = true;
    result.family = families[static_cast<size_t> (pick.familyIndex)];
    result.drummer = perf.drummer;
    result.performanceIndex = pick.performance;
    result.sourceId = perf.sourceId;
    result.sourceBpm = perf.bpm;
    result.phraseIndices = renderer.usedPhrases;
    result.fillIndices = renderer.fillsUsed;
    result.inContextFillsUsed = renderer.inContextFillsUsed;
    result.pocketCentreMs = renderer.pocketCentreMs;
    result.pocketSpreadMs = renderer.pocketSpreadMs;

    return notes;
}

juce::var DrumGrooveEngine::describePersonas (const GrooveLibrary& library)
{
    juce::Array<juce::var> rows;

    if (! library.isLoaded())
        return juce::var (rows);

    const auto& phrases = library.phrases();
    const auto& performances = library.performances();

    double maxDensity = 1.0;
    double maxSync = 1.0;

    for (const auto& phrase : phrases)
    {
        if (phrase.fillish)
            continue;

        maxDensity = juce::jmax (maxDensity, static_cast<double> (phrase.density));
        maxSync = juce::jmax (maxSync, static_cast<double> (phrase.syncopation));
    }

    struct Persona
    {
        bool any = false;
        int bpmMin = 0;
        int bpmMax = 0;
        std::map<int, int> styleCounts;
        double busySum = 0.0;
        int busyCount = 0;
        double pocketSum = 0.0;
        int pocketCount = 0;
    };

    std::map<int, Persona> personas;

    for (size_t p = 0; p < performances.size(); ++p)
    {
        const auto& perf = performances[p];
        auto& persona = personas[perf.drummer];

        if (! persona.any)
        {
            persona.any = true;
            persona.bpmMin = perf.bpm;
            persona.bpmMax = perf.bpm;
        }
        else
        {
            persona.bpmMin = juce::jmin (persona.bpmMin, perf.bpm);
            persona.bpmMax = juce::jmax (persona.bpmMax, perf.bpm);
        }

        const bool swungGrid = measuredSwingRatio (library, static_cast<int> (p)) >= kSwungSwingRatio;

        for (int index : playablePhrases (library, static_cast<int> (p)))
        {
            const auto& phrase = phrases[static_cast<size_t> (index)];
            persona.styleCounts[perf.styleIndex] += 1;
            persona.busySum += 0.5 * phrase.density / maxDensity + 0.5 * phrase.syncopation / maxSync;
            persona.busyCount += 1;

            const GrooveEvent* events = library.phraseEvents (phrase);

            if (events == nullptr)
                continue;

            for (int e = 0; e < phrase.eventCount; ++e)
            {
                if (events[e].piece != GroovePiece::kick && events[e].piece != GroovePiece::snare)
                    continue;

                persona.pocketSum += gridFor (events[e].tick, swungGrid, perf.bpm).offsetMs;
                persona.pocketCount += 1;
            }
        }
    }

    for (const auto& entry : personas)
    {
        const auto& persona = entry.second;

        if (! persona.any)
            continue;

        std::vector<std::pair<int, int>> styles;

        for (const auto& count : persona.styleCounts)
            styles.emplace_back (count.second, count.first);

        std::stable_sort (styles.begin(), styles.end(), [] (const std::pair<int, int>& a, const std::pair<int, int>& b)
        {
            if (a.first != b.first)
                return a.first > b.first;

            return a.second < b.second;
        });

        juce::Array<juce::var> families;

        for (size_t i = 0; i < styles.size() && i < 3; ++i)
            families.add (library.styles()[styles[i].second]);

        auto* object = new juce::DynamicObject();
        object->setProperty ("drummer", entry.first);
        object->setProperty ("families", juce::var (families));
        object->setProperty ("bpmMin", persona.bpmMin);
        object->setProperty ("bpmMax", persona.bpmMax);
        object->setProperty ("pocketMs", persona.pocketCount > 0 ? persona.pocketSum / persona.pocketCount : 0.0);
        object->setProperty ("busyness", persona.busyCount > 0 ? persona.busySum / persona.busyCount : 0.0);
        rows.add (juce::var (object));
    }

    return juce::var (rows);
}

} // namespace kantus
