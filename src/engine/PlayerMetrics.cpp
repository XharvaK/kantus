#include "engine/PlayerMetrics.h"

#include "engine/BandContext.h"
#include "engine/DrummerGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <map>
#include <utility>

// Definitions follow W1_METRIC_DEFINITIONS.md (spec 38 section 10.2) and the Node reference in
// scripts/corpus/build-player-bands.mjs. Where the contract leaves a choice open, the choice is
// noted at the function.

namespace kantus
{

namespace
{

constexpr double kEps = 1.0e-9;
constexpr double kGridStep = 0.25;            // sixteenth grid, quarter note beats (contract 1)
constexpr std::size_t kMinTimingNotes = 8;    // contracts 1 and 2
constexpr double kSwingLow = 0.40;            // contract 2 window, revised 2026-11-28
constexpr double kSwingHigh = 0.71;
constexpr double kLocalRefTolerance = 0.15;   // contract 2 local beat reference
constexpr double kGroupStartTolerance = 0.06; // contract 8
constexpr double kDownbeatTolerance = 0.125;  // contract 9
constexpr double kCrashTolerance = 0.25;      // contract 6, landing
constexpr double kNearestOnsetTolerance = 0.3; // contract 3, polska and aksak
constexpr double kChordGroupMs = 30.0;        // contracts 13 and 12
constexpr double kPedalWindowMs = 40.0;       // contract 15
constexpr double kKickLockMatchMs = 60.0;     // contract 12
constexpr double kKickLockPairMs = 30.0;      // contract 12
constexpr double kHandWindowMs = 15.0;        // contract 7 (a)
constexpr double kSpeedWindowMs = 1000.0;     // contract 7 (b) and (c)
constexpr double kApproachWindowBeats = 1.0;  // contract 11
constexpr int kLowKeyLimit = 52;              // contracts 14 and 17
constexpr double kFillBarLastBeats = 2.0;     // contract 6 corpus rule
constexpr int kHatPedalPitch = 44;            // contract 7: not a hand hit

int pieceCode (MetricPiece piece)
{
    return static_cast<int> (piece);
}

bool isLowKeyInterval (int interval)
{
    return interval == 7 || interval == 12 || interval == 19 || interval == 24;
}

//==============================================================================
// Bars and time

struct BarSpan
{
    double start = 0.0;     // quarter note beats from the region start
    double length = 4.0;    // quarter note beats
    MetricBar bar;
};

std::vector<BarSpan> buildBars (const std::vector<MetricBar>& bars, double coverBeats, std::size_t minimumCount)
{
    std::vector<BarSpan> out;
    double start = 0.0;

    while (out.size() < minimumCount || start <= coverBeats + kEps)
    {
        MetricBar bar = bars.empty() ? MetricBar {} : bars[std::min (out.size(), bars.size() - 1)];
        if (bar.numerator <= 0) bar.numerator = 4;
        if (bar.denominator <= 0) bar.denominator = 4;

        const double length = bar.numerator * 4.0 / bar.denominator;
        out.push_back ({ start, length, bar });
        start += length;
    }

    return out;
}

struct Timeline
{
    double bpm = 120.0;
    std::function<double (double)> beatsToMs;
    std::vector<BarSpan> bars;

    double ms (double beat) const
    {
        if (beatsToMs)
            return beatsToMs (beat);

        return beat * 60000.0 / juce::jmax (20.0, bpm);
    }

    std::size_t barIndex (double beat) const
    {
        auto it = std::upper_bound (bars.begin(), bars.end(), beat + kEps,
                                    [] (double value, const BarSpan& bar) { return value < bar.start; });

        if (it == bars.begin())
            return 0;

        return static_cast<std::size_t> (std::distance (bars.begin(), it) - 1);
    }
};

Timeline makeTimeline (const PlayerMetricsInput& input)
{
    double cover = input.regionLengthBeats;
    for (const auto& note : input.notes)
        cover = juce::jmax (cover, note.startBeats);
    for (const auto& control : input.cc64)
        cover = juce::jmax (cover, control.beat);

    Timeline timeline;
    timeline.bpm = input.bpm;
    timeline.beatsToMs = input.beatsToMs;
    timeline.bars = buildBars (input.bars, cover, 1);
    return timeline;
}

// Bars of the region: up to regionLengthBeats, or up to the last note start when no length is given.
int regionBarCount (const PlayerMetricsInput& input, const Timeline& timeline)
{
    int count = 0;

    if (input.regionLengthBeats > kEps)
    {
        for (const auto& bar : timeline.bars)
            if (bar.start < input.regionLengthBeats - kEps)
                ++count;
        return count;
    }

    if (input.notes.empty())
        return 0;

    double lastStart = 0.0;
    for (const auto& note : input.notes)
        lastStart = juce::jmax (lastStart, note.startBeats);

    for (const auto& bar : timeline.bars)
        if (bar.start <= lastStart + kEps)
            ++count;

    return count;
}

// Nearest onset to a target beat within the tolerance, or nullopt. starts must be sorted.
std::optional<double> nearestOnset (const std::vector<double>& starts, double target, double tolerance)
{
    if (starts.empty())
        return std::nullopt;

    auto it = std::lower_bound (starts.begin(), starts.end(), target);
    std::optional<double> best;

    if (it != starts.end() && std::abs (*it - target) <= tolerance + kEps)
        best = *it;

    if (it != starts.begin())
    {
        const double before = *std::prev (it);
        if (std::abs (before - target) <= tolerance + kEps
            && (! best || std::abs (before - target) < std::abs (*best - target)))
            best = before;
    }

    return best;
}

std::vector<double> sortedStarts (const std::vector<MetricNote>& notes)
{
    std::vector<double> starts;
    starts.reserve (notes.size());
    for (const auto& note : notes)
        starts.push_back (note.startBeats);
    std::sort (starts.begin(), starts.end());
    return starts;
}

std::vector<MetricNote> sortedNotes (const std::vector<MetricNote>& notes)
{
    auto sorted = notes;
    std::stable_sort (sorted.begin(), sorted.end(),
                      [] (const MetricNote& a, const MetricNote& b) { return a.startBeats < b.startBeats; });
    return sorted;
}

double populationSd (const std::vector<double>& values)
{
    if (values.empty())
        return 0.0;

    double mean = 0.0;
    for (double value : values)
        mean += value;
    mean /= static_cast<double> (values.size());

    double sum = 0.0;
    for (double value : values)
        sum += (value - mean) * (value - mean);
    return std::sqrt (sum / static_cast<double> (values.size()));
}

double meanOf (const std::vector<double>& values)
{
    double sum = 0.0;
    for (double value : values)
        sum += value;
    return sum / static_cast<double> (values.size());
}

// Chord lookup with the same half open rule as BandContext::chordAt.
const MetricChord* chordAtBeat (const std::vector<MetricChord>& chords, double beat)
{
    for (const auto& chord : chords)
        if (beat >= chord.startBeats - 1.0e-6 && beat < chord.endBeats - 1.0e-6)
            return &chord;

    return nullptr;
}

// Pitch classes of a chord, root and intervals, plus the slash bass when there is one.
bool isChordTone (const MetricChord& chord, int pitch)
{
    const int pc = ((pitch % 12) + 12) % 12;

    if (((chord.rootPc % 12) + 12) % 12 == pc)
        return true;

    for (int interval : chord.intervals)
        if (((chord.rootPc + interval) % 12 + 12) % 12 == pc)
            return true;

    return chord.bassPc >= 0 && (chord.bassPc % 12) == pc;
}

// Chord groups for keys (contract 13): notes starting within 30 ms of the group's first note.
// Returns the pitches of each group that has two or more notes, in time order.
std::vector<std::vector<int>> chordGroupsMs (const std::vector<std::pair<double, int>>& timedPitches)
{
    std::vector<std::vector<int>> groups;
    std::size_t i = 0;

    while (i < timedPitches.size())
    {
        const double start = timedPitches[i].first;
        std::size_t j = i;
        while (j < timedPitches.size() && timedPitches[j].first - start <= kChordGroupMs + kEps)
            ++j;

        if (j - i >= 2)
        {
            std::vector<int> pitches;
            for (std::size_t k = i; k < j; ++k)
                pitches.push_back (timedPitches[k].second);
            groups.push_back (pitches);
        }
        i = j;
    }

    return groups;
}

// Ascending by milliseconds, with the pitch alongside.
std::vector<std::pair<double, int>> timedPitches (const PlayerMetricsInput& input, const Timeline& timeline)
{
    std::vector<std::pair<double, int>> out;
    out.reserve (input.notes.size());
    for (const auto& note : input.notes)
        out.emplace_back (timeline.ms (note.startBeats), note.pitch);
    std::stable_sort (out.begin(), out.end(),
                      [] (const auto& a, const auto& b) { return a.first < b.first; });
    return out;
}

// Mean over notes b of B of the smallest |b - a| over notes a of A (contract 13).
double voiceStep (const std::vector<int>& a, const std::vector<int>& b)
{
    double sum = 0.0;
    for (int x : b)
    {
        int best = 1000000;
        for (int y : a)
            best = std::min (best, std::abs (x - y));
        sum += best;
    }
    return sum / static_cast<double> (b.size());
}

//==============================================================================
// Swing helpers (contract 2)

// Local reference per grid point: median start of the measured notes within 0.15 beats, else the grid point.
std::vector<double> localReferences (const std::vector<double>& sortedBeats, double step, std::size_t count)
{
    std::vector<double> refs (count);

    for (std::size_t i = 0; i < count; ++i)
    {
        const double grid = static_cast<double> (i) * step;
        const auto lo = std::upper_bound (sortedBeats.begin(), sortedBeats.end(), grid - kLocalRefTolerance - 1.0e-9);
        const auto hi = std::upper_bound (sortedBeats.begin(), sortedBeats.end(), grid + kLocalRefTolerance);

        const auto n = std::distance (lo, hi);
        if (n <= 0)
        {
            refs[i] = grid;
            continue;
        }

        const auto first = lo;
        const auto m = n >> 1;
        refs[i] = (n % 2) != 0 ? *(first + m) : (*(first + m - 1) + *(first + m)) / 2.0;
    }

    return refs;
}

// Position of x inside [refs[k], refs[k+1]) as a fraction, or nullopt before the first reference.
std::optional<double> localPosition (double x, const std::vector<double>& refs)
{
    auto it = std::upper_bound (refs.begin(), refs.end(), x);
    if (it == refs.begin() || it == refs.end())
        return std::nullopt;

    const std::size_t k = static_cast<std::size_t> (std::distance (refs.begin(), it) - 1);
    if (k + 1 >= refs.size())
        return std::nullopt;

    return (x - refs[k]) / (refs[k + 1] - refs[k]);
}

std::optional<double> swingRatioFor (const PlayerMetricsInput& input, int subdivision)
{
    std::vector<MetricNote> measured;
    for (const auto& note : input.notes)
    {
        if (input.type != MetricPlayerType::drummer
            || note.piece == MetricPiece::hat || note.piece == MetricPiece::ride)
            measured.push_back (note);
    }

    if (measured.size() < kMinTimingNotes)
        return std::nullopt;

    std::vector<double> beats = sortedStarts (measured);
    double maxBeat = beats.back();
    const auto beatCount = static_cast<std::size_t> (std::ceil (maxBeat)) + 3;
    const auto eighthCount = 2 * static_cast<std::size_t> (std::ceil (maxBeat)) + 5;

    const auto beatRefs = localReferences (beats, 1.0, beatCount);
    const auto eighthRefs = localReferences (beats, 0.5, eighthCount);
    const auto& refs = subdivision == 8 ? beatRefs : eighthRefs;

    std::vector<double> values;
    for (const auto& note : measured)
    {
        const auto position = localPosition (note.startBeats, refs);
        if (position && *position >= kSwingLow && *position <= kSwingHigh)
            values.push_back (*position);
    }

    if (values.size() < kMinTimingNotes)
        return std::nullopt;

    return meanOf (values);
}

//==============================================================================
// Drums

bool isSnareFamily (const MetricNote& note)
{
    return note.piece == MetricPiece::snare;
}

// Corpus fill rule (contract 6): the last 2 beats hold 2 or more toms, or 4 or more snares
// at v >= 50 that are at least twice the snares at v >= 50 in the first 2 beats.
bool isCorpusFillBar (const std::vector<MetricNote>& notes, const BarSpan& bar)
{
    const double end = bar.start + bar.length;
    const double lastStart = std::max (bar.start, end - kFillBarLastBeats);
    const double firstEnd = std::min (bar.start + kFillBarLastBeats, end);

    int toms = 0;
    int lastSnares = 0;
    int firstSnares = 0;

    for (const auto& note : notes)
    {
        if (note.piece == MetricPiece::tom && note.startBeats >= lastStart && note.startBeats < end)
            ++toms;

        if (! isSnareFamily (note) || note.velocity < 50)
            continue;

        if (note.startBeats >= lastStart && note.startBeats < end)
            ++lastSnares;
        if (note.startBeats >= bar.start && note.startBeats < firstEnd)
            ++firstSnares;
    }

    return toms >= 2 || (lastSnares >= 4 && lastSnares >= 2 * firstSnares);
}

std::vector<bool> fillFlags (const PlayerMetricsInput& input, const Timeline& timeline, int bars)
{
    std::vector<bool> flags (static_cast<std::size_t> (juce::jmax (0, bars)), false);

    if (input.fillSpansProvided)
    {
        for (const auto& span : input.fillSpans)
            if (span.bar >= 0 && span.bar < bars)
                flags[static_cast<std::size_t> (span.bar)] = true;
        return flags;
    }

    for (int b = 0; b < bars && static_cast<std::size_t> (b) < timeline.bars.size(); ++b)
    {
        std::vector<MetricNote> inBar;
        const auto& bar = timeline.bars[static_cast<std::size_t> (b)];
        for (const auto& note : input.notes)
            if (note.startBeats >= bar.start - kEps && note.startBeats < bar.start + bar.length - kEps)
                inBar.push_back (note);
        flags[static_cast<std::size_t> (b)] = isCorpusFillBar (inBar, bar);
    }

    return flags;
}

// Violations of contract 7 for one ascending list of times: a window ending at each note counts
// when it holds more than limit hits; a run of consecutive offending windows counts once.
int countSpeedRuns (const std::vector<double>& times, double windowMs, double limit)
{
    int runs = 0;
    bool previous = false;
    std::size_t first = 0;

    for (std::size_t k = 0; k < times.size(); ++k)
    {
        while (first < k && times[first] <= times[k] - windowMs + kEps)
            ++first;

        const double count = static_cast<double> (k - first + 1);
        const bool offending = count > limit + kEps;

        if (offending && ! previous)
            ++runs;
        previous = offending;
    }

    return runs;
}

// Bass helpers

std::optional<double> nearestKickDistance (const std::vector<double>& sortedKicks, double ms, double& distanceOut)
{
    if (sortedKicks.empty())
        return std::nullopt;

    auto it = std::lower_bound (sortedKicks.begin(), sortedKicks.end(), ms);
    double best = 1.0e18;

    if (it != sortedKicks.end())
        best = std::min (best, std::abs (*it - ms));
    if (it != sortedKicks.begin())
        best = std::min (best, std::abs (*std::prev (it) - ms));

    distanceOut = best;
    return best;
}

// Keys helpers

bool sameChord (const MetricChord& a, const MetricChord& b)
{
    return a.noChord == b.noChord && a.rootPc == b.rootPc && a.bassPc == b.bassPc && a.intervals == b.intervals;
}

} // namespace

//==============================================================================
// Result

juce::var PlayerMetrics::toVar() const
{
    auto* object = new juce::DynamicObject();
    juce::var result (object);

    auto put = [object] (const char* name, const std::optional<double>& value)
    {
        object->setProperty (juce::Identifier (name), value ? juce::var (*value) : juce::var());
    };

    put ("microtimingSdMs", microtimingSdMs);
    put ("swingRatio8", swingRatio8);
    put ("swingRatio16", swingRatio16);

    if (polskaRatios)
    {
        juce::Array<juce::var> ratios;
        for (double ratio : *polskaRatios)
            ratios.add (juce::var (ratio));
        object->setProperty (juce::Identifier ("polskaRatios"), juce::var (ratios));
    }
    else
    {
        object->setProperty (juce::Identifier ("polskaRatios"), juce::var());
    }

    put ("aksakRatio", aksakRatio);
    put ("ghostVelocityGap", ghostVelocityGap);
    put ("ghostDensityPer2Bars", ghostDensityPer2Bars);
    put ("fillRate", fillRate);
    put ("plainLandingRate", plainLandingRate);
    put ("physicalSpeedViolations", physicalSpeedViolations);
    put ("groupAccentRatio", groupAccentRatio);
    put ("downbeatRootShare", downbeatRootShare);
    put ("chordToneShare", chordToneShare);
    put ("approachShare", approachShare);
    put ("kickLockMeanMs", kickLockMeanMs);
    put ("kickLockJaccard", kickLockJaccard);
    put ("voiceLeadingStep", voiceLeadingStep);
    put ("lowIntervalViolations", lowIntervalViolations);
    put ("pedalLiftClarity", pedalLiftClarity);
    put ("fillClearHits", fillClearHits);
    put ("lowEndViolations", lowEndViolations);

    object->setProperty (juce::Identifier ("arcMetrics"), juce::var (new juce::DynamicObject()));
    return result;
}

//==============================================================================
// Metrics

namespace playerMetrics
{

// Contract 1. Any player type. Groups are piece class and slot in the bar.
std::optional<double> microtimingSdMs (const PlayerMetricsInput& input)
{
    if (input.notes.size() < kMinTimingNotes)
        return std::nullopt;

    const auto timeline = makeTimeline (input);

    std::vector<double> offsets;
    std::vector<long long> keys;
    offsets.reserve (input.notes.size());
    keys.reserve (input.notes.size());

    for (const auto& note : input.notes)
    {
        const double grid = std::round (note.startBeats / kGridStep) * kGridStep;
        offsets.push_back (timeline.ms (note.startBeats) - timeline.ms (grid));

        const auto& bar = timeline.bars[timeline.barIndex (note.startBeats)];
        const long long slots = juce::jmax (1LL, std::llround (bar.length * 4.0));
        long long slot = std::llround ((note.startBeats - bar.start) * 4.0);
        slot = ((slot % slots) + slots) % slots;
        keys.push_back (static_cast<long long> (pieceCode (note.piece)) * 100000LL + slot);
    }

    std::map<long long, std::pair<double, int>> groups;
    for (std::size_t i = 0; i < offsets.size(); ++i)
    {
        auto& group = groups[keys[i]];
        group.first += offsets[i];
        group.second += 1;
    }

    std::vector<double> residuals;
    residuals.reserve (offsets.size());
    for (std::size_t i = 0; i < offsets.size(); ++i)
    {
        const auto& group = groups[keys[i]];
        residuals.push_back (offsets[i] - group.first / group.second);
    }

    return populationSd (residuals);
}

// Contract 2. Drums use hats and ride, other players use all notes.
std::optional<double> swingRatio8 (const PlayerMetricsInput& input)
{
    return swingRatioFor (input, 8);
}

std::optional<double> swingRatio16 (const PlayerMetricsInput& input)
{
    return swingRatioFor (input, 16);
}

// Contract 3. 3/4 bars only. Onsets nearest to beats 1, 2, 3 and the next downbeat, within 0.3 beat.
// Each duration is divided by the real length of the bar, so the three values sum to 1.
std::optional<std::array<double, 3>> polskaRatios (const PlayerMetricsInput& input)
{
    const auto timeline = makeTimeline (input);
    const auto starts = sortedStarts (input.notes);

    std::array<double, 3> sums { 0.0, 0.0, 0.0 };
    int count = 0;

    for (const auto& bar : timeline.bars)
    {
        if (bar.bar.numerator != 3 || bar.bar.denominator != 4 || ! bar.bar.groupEighths.empty())
            continue;

        const auto t0 = nearestOnset (starts, bar.start, kNearestOnsetTolerance);
        const auto t1 = nearestOnset (starts, bar.start + 1.0, kNearestOnsetTolerance);
        const auto t2 = nearestOnset (starts, bar.start + 2.0, kNearestOnsetTolerance);
        const auto t3 = nearestOnset (starts, bar.start + 3.0, kNearestOnsetTolerance);
        if (! t0 || ! t1 || ! t2 || ! t3)
            continue;

        const double m0 = timeline.ms (*t0);
        const double m1 = timeline.ms (*t1);
        const double m2 = timeline.ms (*t2);
        const double m3 = timeline.ms (*t3);
        const double total = m3 - m0;
        if (total <= kEps)
            continue;

        sums[0] += (m1 - m0) / total;
        sums[1] += (m2 - m1) / total;
        sums[2] += (m3 - m2) / total;
        ++count;
    }

    if (count == 0)
        return std::nullopt;

    return std::array<double, 3> { sums[0] / count, sums[1] / count, sums[2] / count };
}

// Contract 3. Mean real duration of 3-eighth groups over mean real duration of 2-eighth groups.
// Only bars whose groups are all 2 or 3 eighths count. Group ends use the nearest onset to the
// next group start, within 0.3 beat.
std::optional<double> aksakRatio (const PlayerMetricsInput& input)
{
    const auto timeline = makeTimeline (input);
    const auto starts = sortedStarts (input.notes);

    double twoSum = 0.0;
    double threeSum = 0.0;
    int twoCount = 0;
    int threeCount = 0;

    for (const auto& bar : timeline.bars)
    {
        const auto& groups = bar.bar.groupEighths;
        if (groups.empty())
            continue;

        if (! std::all_of (groups.begin(), groups.end(), [] (int g) { return g == 2 || g == 3; }))
            continue;

        double accumulated = 0.0;
        for (int group : groups)
        {
            const double startBeat = bar.start + accumulated * 0.5;
            accumulated += group;
            const double endBeat = bar.start + accumulated * 0.5;

            const auto onsetStart = nearestOnset (starts, startBeat, kNearestOnsetTolerance);
            const auto onsetEnd = nearestOnset (starts, endBeat, kNearestOnsetTolerance);
            if (! onsetStart || ! onsetEnd)
                continue;

            const double duration = timeline.ms (*onsetEnd) - timeline.ms (*onsetStart);
            if (group == 2)
            {
                twoSum += duration;
                ++twoCount;
            }
            else
            {
                threeSum += duration;
                ++threeCount;
            }
        }
    }

    if (twoCount == 0 || threeCount == 0 || twoSum <= kEps)
        return std::nullopt;

    return (threeSum / threeCount) / (twoSum / twoCount);
}

// Contract 4. Drums only.
std::optional<double> ghostVelocityGap (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::drummer)
        return std::nullopt;

    std::vector<double> accents;
    std::vector<double> ghosts;
    for (const auto& note : input.notes)
    {
        if (! isSnareFamily (note))
            continue;
        if (note.velocity >= 70)
            accents.push_back (note.velocity);
        else if (note.velocity < 50)
            ghosts.push_back (note.velocity);
    }

    if (accents.size() < 2 || ghosts.size() < 2)
        return std::nullopt;

    return meanOf (accents) - meanOf (ghosts);
}

// Contract 5. Ghost snares (v below 50) per 2 bars. Absent when the region has no snare notes.
std::optional<double> ghostDensityPer2Bars (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::drummer)
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    const int bars = regionBarCount (input, timeline);

    int snares = 0;
    int ghosts = 0;
    for (const auto& note : input.notes)
    {
        if (! isSnareFamily (note))
            continue;
        ++snares;
        if (note.velocity < 50)
            ++ghosts;
    }

    if (snares == 0 || bars == 0)
        return std::nullopt;

    return static_cast<double> (ghosts) / bars * 2.0;
}

// Contract 6. Fill bars over bars. With fill spans, a bar is a fill when a span is in it.
std::optional<double> fillRate (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::drummer)
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    const int bars = regionBarCount (input, timeline);
    if (bars == 0)
        return std::nullopt;

    const auto flags = fillFlags (input, timeline, bars);
    int fills = 0;
    for (bool flag : flags)
        if (flag)
            ++fills;

    return static_cast<double> (fills) / bars;
}

// Contract 6. Over bars that follow a fill bar, the share with no crash or china within 0.25 beat
// of the downbeat. Absent when there are no landings.
std::optional<double> plainLandingRate (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::drummer)
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    const int bars = regionBarCount (input, timeline);
    const auto flags = fillFlags (input, timeline, bars);

    int landings = 0;
    int plain = 0;
    for (int b = 1; b < bars; ++b)
    {
        if (! flags[static_cast<std::size_t> (b - 1)])
            continue;

        ++landings;
        const double downbeat = timeline.bars[static_cast<std::size_t> (b)].start;

        bool crashed = false;
        for (const auto& note : input.notes)
            if (note.piece == MetricPiece::crash && std::abs (note.startBeats - downbeat) <= kCrashTolerance + kEps)
                crashed = true;

        if (! crashed)
            ++plain;
    }

    if (landings == 0)
        return std::nullopt;

    return static_cast<double> (plain) / landings;
}

// Contract 7. Sum of the three violation counts. Hand hits are every piece except kick and the
// hat pedal (44). Each run of offending windows counts once, at its first offending note.
std::optional<double> physicalSpeedViolations (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::drummer || input.notes.empty())
        return std::nullopt;

    const auto timeline = makeTimeline (input);

    std::vector<double> hands;
    std::vector<double> kicks;
    for (const auto& note : input.notes)
    {
        if (note.piece == MetricPiece::kick)
            kicks.push_back (timeline.ms (note.startBeats));
        else if (note.pitch != kHatPedalPitch)
            hands.push_back (timeline.ms (note.startBeats));
    }

    std::sort (hands.begin(), hands.end());
    std::sort (kicks.begin(), kicks.end());

    const double kickCap = input.caps.doubleKickStyle ? input.caps.doubleKickSps : input.caps.singleFootSps;

    int violations = 0;
    violations += countSpeedRuns (hands, kHandWindowMs, 2.0);
    violations += countSpeedRuns (hands, kSpeedWindowMs, input.caps.alternatingHandsSps);
    violations += countSpeedRuns (kicks, kSpeedWindowMs, kickCap);

    return static_cast<double> (violations);
}

// Contract 8. Mean velocity at group starts over mean velocity on other eighth positions, in bars
// with additive groups. Absent when either set is empty.
std::optional<double> groupAccentRatio (const PlayerMetricsInput& input)
{
    const auto timeline = makeTimeline (input);

    std::vector<double> accents;
    std::vector<double> others;

    for (const auto& note : input.notes)
    {
        const auto& bar = timeline.bars[timeline.barIndex (note.startBeats)];
        const auto& groups = bar.bar.groupEighths;
        if (groups.empty())
            continue;

        const double relative = note.startBeats - bar.start;

        bool groupStart = false;
        double accumulated = 0.0;
        for (int group : groups)
        {
            if (std::abs (relative - accumulated * 0.5) <= kGroupStartTolerance + kEps)
                groupStart = true;
            accumulated += group;
        }

        if (groupStart)
        {
            accents.push_back (note.velocity);
            continue;
        }

        const double eighth = relative / 0.5;
        if (std::abs (eighth - std::round (eighth)) * 0.5 <= kGroupStartTolerance + kEps)
            others.push_back (note.velocity);
    }

    if (accents.empty() || others.empty())
        return std::nullopt;

    return meanOf (accents) / meanOf (others);
}

// Contract 9. Bass only. Bass notes within 0.125 beat of a bar downbeat, excluding N.C.
std::optional<double> downbeatRootShare (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::bass)
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    int hits = 0;
    int total = 0;

    for (const auto& note : input.notes)
    {
        const std::size_t index = timeline.barIndex (note.startBeats);
        const auto& bar = timeline.bars[index];
        const double nextStart = (index + 1 < timeline.bars.size()) ? timeline.bars[index + 1].start
                                                                    : bar.start + bar.length;
        const double toStart = std::abs (note.startBeats - bar.start);
        const double toNext = std::abs (note.startBeats - nextStart);
        if (std::min (toStart, toNext) > kDownbeatTolerance + kEps)
            continue;

        // The note belongs to the downbeat it lands on, so an anticipated downbeat reads the chord of
        // the bar it starts, not the chord still sounding at the note start.
        const double downbeat = toStart <= toNext ? bar.start : nextStart;
        const auto* chord = chordAtBeat (input.chords, downbeat);
        if (chord == nullptr || chord->noChord)
            continue;

        const int anchor = chord->bassPc >= 0 ? chord->bassPc : chord->rootPc;
        ++total;
        if (((note.pitch % 12) + 12) % 12 == ((anchor % 12) + 12) % 12)
            ++hits;
    }

    if (total == 0)
        return std::nullopt;

    return static_cast<double> (hits) / total;
}

// Contract 10. Bass and keys. Notes whose pitch class is in the chord at the note start, slash bass
// included. N.C. spans and notes outside every span are excluded. The engine's inspect readout
// differs (see the report); it stays as it is.
std::optional<double> chordToneShare (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::bass && input.type != MetricPlayerType::keys)
        return std::nullopt;

    int tones = 0;
    int total = 0;
    for (const auto& note : input.notes)
    {
        const auto* chord = chordAtBeat (input.chords, note.startBeats);
        if (chord == nullptr || chord->noChord)
            continue;

        ++total;
        if (isChordTone (*chord, note.pitch))
            ++tones;
    }

    if (total == 0)
        return std::nullopt;

    return static_cast<double> (tones) / total;
}

// Contract 11. Bass only. Share of all bass notes that are not chord tones, are followed within one
// beat by a note 1 or 2 semitones away, and that next note is a chord tone.
std::optional<double> approachShare (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::bass || input.notes.empty())
        return std::nullopt;

    const auto notes = sortedNotes (input.notes);
    const auto& chords = input.chords;
    auto isTone = [&chords] (const MetricNote& note)
    {
        const auto* chord = chordAtBeat (chords, note.startBeats);
        return chord != nullptr && ! chord->noChord && isChordTone (*chord, note.pitch);
    };

    int qualifying = 0;
    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        if (isTone (notes[i]))
            continue;

        std::size_t j = i + 1;
        while (j < notes.size() && notes[j].startBeats <= notes[i].startBeats + kEps)
            ++j;
        if (j >= notes.size())
            continue;

        if (notes[j].startBeats - notes[i].startBeats > kApproachWindowBeats + kEps)
            continue;

        const int move = std::abs (notes[j].pitch - notes[i].pitch);
        if (move != 1 && move != 2)
            continue;

        if (isTone (notes[j]))
            ++qualifying;
    }

    return static_cast<double> (qualifying) / static_cast<double> (notes.size());
}

// Contract 12. Bass with drums (the drum notes are the optional second input).
std::optional<double> kickLockMeanMs (const PlayerMetricsInput& input, const std::vector<MetricNote>& drumNotes)
{
    if (input.type != MetricPlayerType::bass || input.notes.empty())
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    std::vector<double> kicks;
    for (const auto& note : drumNotes)
        if (note.piece == MetricPiece::kick)
            kicks.push_back (timeline.ms (note.startBeats));
    std::sort (kicks.begin(), kicks.end());

    double sum = 0.0;
    int matches = 0;
    for (const auto& note : input.notes)
    {
        double distance = 0.0;
        const auto nearest = nearestKickDistance (kicks, timeline.ms (note.startBeats), distance);
        if (nearest && distance <= kKickLockMatchMs + kEps)
        {
            sum += distance;
            ++matches;
        }
    }

    if (matches == 0)
        return std::nullopt;

    return sum / matches;
}

std::optional<double> kickLockJaccard (const PlayerMetricsInput& input, const std::vector<MetricNote>& drumNotes)
{
    if (input.type != MetricPlayerType::bass || input.notes.empty())
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    std::vector<double> kicks;
    for (const auto& note : drumNotes)
        if (note.piece == MetricPiece::kick)
            kicks.push_back (timeline.ms (note.startBeats));
    std::sort (kicks.begin(), kicks.end());

    if (kicks.empty())
        return std::nullopt;

    int pairs = 0;
    for (const auto& note : input.notes)
    {
        double distance = 0.0;
        const auto nearest = nearestKickDistance (kicks, timeline.ms (note.startBeats), distance);
        if (nearest && distance <= kKickLockPairMs + kEps)
            ++pairs;
    }

    const double bassOnsets = static_cast<double> (input.notes.size());
    const double kickOnsets = static_cast<double> (kicks.size());
    return pairs / (bassOnsets + kickOnsets - pairs);
}

// Contract 13. Keys only. Mean over consecutive chord pairs of the voice-leading step.
std::optional<double> voiceLeadingStep (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::keys)
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    const auto groups = chordGroupsMs (timedPitches (input, timeline));

    std::vector<double> steps;
    for (std::size_t g = 1; g < groups.size(); ++g)
        steps.push_back (voiceStep (groups[g - 1], groups[g]));

    if (steps.empty())
        return std::nullopt;

    return meanOf (steps);
}

// Contract 14. Keys only. Pairs inside a chord group that are both below MIDI 52 and not a 7, 12, 19 or 24 interval.
std::optional<double> lowIntervalViolations (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::keys)
        return std::nullopt;

    const auto timeline = makeTimeline (input);
    const auto groups = chordGroupsMs (timedPitches (input, timeline));
    if (groups.empty())
        return std::nullopt;

    int violations = 0;
    for (const auto& group : groups)
    {
        for (std::size_t i = 0; i < group.size(); ++i)
        {
            for (std::size_t j = i + 1; j < group.size(); ++j)
            {
                const int low = std::min (group[i], group[j]);
                const int high = std::max (group[i], group[j]);
                if (high >= kLowKeyLimit)
                    continue;
                if (! isLowKeyInterval (high - low))
                    ++violations;
            }
        }
    }

    return static_cast<double> (violations);
}

// Contract 15. Keys only, when the region has any CC64. Share of chord changes after the first with
// a CC64 value below 64 within 40 ms of the change.
std::optional<double> pedalLiftClarity (const PlayerMetricsInput& input)
{
    if (input.type != MetricPlayerType::keys || input.cc64.empty())
        return std::nullopt;

    const auto timeline = makeTimeline (input);

    std::vector<double> lifts;
    for (const auto& control : input.cc64)
        if (control.value < 64)
            lifts.push_back (timeline.ms (control.beat));
    std::sort (lifts.begin(), lifts.end());

    auto chords = input.chords;
    std::stable_sort (chords.begin(), chords.end(),
                      [] (const MetricChord& a, const MetricChord& b) { return a.startBeats < b.startBeats; });

    int changes = 0;
    int lifted = 0;
    for (std::size_t i = 1; i < chords.size(); ++i)
    {
        if (chords[i].noChord || sameChord (chords[i - 1], chords[i]))
            continue;

        ++changes;
        const double change = timeline.ms (chords[i].startBeats);
        for (double lift : lifts)
        {
            if (lift > change - kPedalWindowMs - kEps && lift <= change + kPedalWindowMs + kEps)
            {
                ++lifted;
                break;
            }
        }
    }

    if (changes == 0)
        return std::nullopt;

    return static_cast<double> (lifted) / changes;
}

} // namespace playerMetrics

//==============================================================================
// Band metrics

namespace
{

// Contract 16. Bass and keys note starts inside drum fill spans. Each note counts once.
std::optional<double> fillClearHitsOf (const BandMetricsInput& band)
{
    if (band.fillSpans.empty())
        return std::nullopt;

    int maxBar = 0;
    double lastStart = 0.0;
    for (const auto& span : band.fillSpans)
        maxBar = std::max (maxBar, span.bar);
    for (const auto& note : band.bassNotes)
        lastStart = std::max (lastStart, note.startBeats);
    for (const auto& note : band.keysNotes)
        lastStart = std::max (lastStart, note.startBeats);

    Timeline timeline;
    timeline.bars = buildBars (band.bars, lastStart, static_cast<std::size_t> (maxBar) + 1);

    std::vector<std::pair<double, double>> spans;
    for (const auto& span : band.fillSpans)
    {
        if (span.bar < 0 || static_cast<std::size_t> (span.bar) >= timeline.bars.size())
            continue;
        const double start = timeline.bars[static_cast<std::size_t> (span.bar)].start + span.startBeats;
        spans.emplace_back (start, start + span.lengthBeats);
    }

    int hits = 0;
    auto countStarts = [&spans, &hits] (const std::vector<MetricNote>& notes)
    {
        for (const auto& note : notes)
        {
            for (const auto& [start, end] : spans)
            {
                if (note.startBeats >= start - kEps && note.startBeats < end - kEps)
                {
                    ++hits;
                    break;
                }
            }
        }
    };

    countStarts (band.bassNotes);
    countStarts (band.keysNotes);
    return static_cast<double> (hits);
}

// Contract 17. Keys notes below MIDI 52 while the band has a bass player. Unison riff styles are exempt.
std::optional<double> lowEndViolationsOf (const BandMetricsInput& band)
{
    if (! band.hasBassPlayer || band.unisonRiffStyle || band.keysNotes.empty())
        return std::nullopt;

    int violations = 0;
    for (const auto& note : band.keysNotes)
        if (note.pitch < kLowKeyLimit)
            ++violations;

    return static_cast<double> (violations);
}

} // namespace

namespace playerMetrics
{

std::optional<double> fillClearHits (const BandMetricsInput& band)
{
    return fillClearHitsOf (band);
}

std::optional<double> lowEndViolations (const BandMetricsInput& band)
{
    return lowEndViolationsOf (band);
}

} // namespace playerMetrics

//==============================================================================

PlayerMetrics computePlayerMetrics (const PlayerMetricsInput& input, const std::vector<MetricNote>* drumNotes)
{
    PlayerMetrics metrics;

    metrics.microtimingSdMs = playerMetrics::microtimingSdMs (input);
    metrics.swingRatio8 = playerMetrics::swingRatio8 (input);
    metrics.swingRatio16 = playerMetrics::swingRatio16 (input);
    metrics.polskaRatios = playerMetrics::polskaRatios (input);
    metrics.aksakRatio = playerMetrics::aksakRatio (input);
    metrics.groupAccentRatio = playerMetrics::groupAccentRatio (input);

    metrics.ghostVelocityGap = playerMetrics::ghostVelocityGap (input);
    metrics.ghostDensityPer2Bars = playerMetrics::ghostDensityPer2Bars (input);
    metrics.fillRate = playerMetrics::fillRate (input);
    metrics.plainLandingRate = playerMetrics::plainLandingRate (input);
    metrics.physicalSpeedViolations = playerMetrics::physicalSpeedViolations (input);

    metrics.downbeatRootShare = playerMetrics::downbeatRootShare (input);
    metrics.approachShare = playerMetrics::approachShare (input);
    if (drumNotes != nullptr)
    {
        metrics.kickLockMeanMs = playerMetrics::kickLockMeanMs (input, *drumNotes);
        metrics.kickLockJaccard = playerMetrics::kickLockJaccard (input, *drumNotes);
    }

    metrics.chordToneShare = playerMetrics::chordToneShare (input);

    metrics.voiceLeadingStep = playerMetrics::voiceLeadingStep (input);
    metrics.lowIntervalViolations = playerMetrics::lowIntervalViolations (input);
    metrics.pedalLiftClarity = playerMetrics::pedalLiftClarity (input);

    return metrics;
}

void computeBandMetrics (const BandMetricsInput& band, PlayerMetrics& target)
{
    target.fillClearHits = playerMetrics::fillClearHits (band);
    target.lowEndViolations = playerMetrics::lowEndViolations (band);
}

//==============================================================================
// Adapters

MetricPiece metricPieceForPitch (int gmPitch)
{
    switch (gmPitch)
    {
        case 35:
        case 36: return MetricPiece::kick;
        case 37:
        case 38:
        case 40: return MetricPiece::snare;
        case 22:
        case 26:
        case 42:
        case 44:
        case 46: return MetricPiece::hat;
        case 51:
        case 53:
        case 59: return MetricPiece::ride;
        case 49:
        case 52:
        case 55:
        case 57: return MetricPiece::crash;
        case 41:
        case 43:
        case 45:
        case 47:
        case 48:
        case 50: return MetricPiece::tom;
        default: return MetricPiece::perc;
    }
}

MetricPlayerType metricPlayerTypeFor (const juce::String& playerType)
{
    const auto type = playerType.trim().toLowerCase();
    if (type == "drummer") return MetricPlayerType::drummer;
    if (type == "bass") return MetricPlayerType::bass;
    if (type == "keys") return MetricPlayerType::keys;
    return MetricPlayerType::other;
}

std::vector<MetricNote> metricNotesFromPlayerEvents (const std::vector<PlayerEvent>& events)
{
    std::vector<MetricNote> notes;
    for (const auto& event : events)
    {
        if (! event.isNote())
            continue;

        MetricNote note;
        note.startBeats = event.startBeats;
        note.lengthBeats = event.lengthBeats;
        note.pitch = event.pitch;
        note.velocity = event.velocity;
        note.channel = event.channel;
        notes.push_back (note);
    }
    return notes;
}

std::vector<MetricControl> metricCc64FromPlayerEvents (const std::vector<PlayerEvent>& events)
{
    std::vector<MetricControl> controls;
    for (const auto& event : events)
    {
        if (event.kind == PlayerEvent::Kind::controller && event.pitch == 64)
            controls.push_back ({ event.startBeats, event.value });
    }
    return controls;
}

std::vector<MetricNote> metricNotesFromDrumNotes (const std::vector<DrumNote>& notes)
{
    std::vector<MetricNote> out;
    for (const auto& drum : notes)
    {
        if (drum.articulation == "cc4" || drum.muted)
            continue;

        MetricNote note;
        note.startBeats = drum.startBeats;
        note.lengthBeats = drum.lengthBeats;
        note.pitch = drum.pitch;
        note.velocity = drum.velocity;
        note.channel = drum.channel;
        note.piece = metricPieceForPitch (drum.pitch);
        out.push_back (note);
    }
    return out;
}

std::vector<MetricChord> metricChordsFromChordSpans (const std::vector<ChordSpan>& chords)
{
    std::vector<MetricChord> out;
    for (const auto& span : chords)
    {
        MetricChord chord;
        chord.startBeats = span.startBeat;
        chord.endBeats = span.endBeat;
        chord.rootPc = span.rootPc;
        chord.bassPc = span.bassPc;
        chord.intervals = span.intervals;
        chord.noChord = span.noChord;
        out.push_back (chord);
    }
    return out;
}

void applyBandContextToMetrics (PlayerMetricsInput& input, const BandContext& context)
{
    input.bpm = context.pocket.bpm;
    input.regionLengthBeats = context.regionLengthBeats;
    input.chords = metricChordsFromChordSpans (context.chords);

    const int numerator = juce::jmax (1, context.pocket.beatsPerBar);
    const int denominator = context.meterDenominator();
    const bool odd = context.isOddMeter();
    const int bars = juce::jmax (1, context.numBars());

    input.bars.clear();
    for (int b = 0; b < bars; ++b)
    {
        MetricBar bar;
        bar.numerator = numerator;
        bar.denominator = denominator;

        const auto index = static_cast<std::size_t> (b);
        if (odd && index < context.pocket.groupStarts.size())
        {
            const auto& starts = context.pocket.groupStarts[index];
            const double barQuarters = numerator * 4.0 / denominator;
            for (std::size_t k = 0; k < starts.size(); ++k)
            {
                const double next = k + 1 < starts.size() ? starts[k + 1] : barQuarters;
                bar.groupEighths.push_back (static_cast<int> (std::lround ((next - starts[k]) * 2.0)));
            }
        }

        input.bars.push_back (bar);
    }
}

} // namespace kantus
