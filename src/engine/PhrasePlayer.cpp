#include "engine/PhrasePlayer.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <utility>

namespace kantus {

namespace {

using players::normal;
using players::unit;

constexpr double kGridEpsilon = 1.0e-6;
constexpr double kMaxFeelCorrectionBeats = 0.12;

double barLengthOf (const BandContext& context)
{
    return juce::jmax (1.0, context.beatsPerBar());
}

int unitBarsFor (const juce::String& role)
{
    return role == "drums" ? 2 : 4;
}

bool isFourFour (const BandContext& context)
{
    return std::abs (barLengthOf (context) - 4.0) < 1.0e-9;
}

std::uint32_t roleTagOf (const juce::String& role)
{
    return players::tag (role.toRawUTF8());
}

int wrapPc (int value) noexcept
{
    return ((value % 12) + 12) % 12;
}

/** The 16th slots a phrase onsets on, relative to the phrase start. */
std::set<int> onsetSlots (const Phrase& phrase, double spanBeats)
{
    std::set<int> slots;

    for (const auto& event : phrase.events)
    {
        if (spanBeats > 0.0 && event.gridBeat >= spanBeats - kGridEpsilon)
            continue;

        slots.insert (static_cast<int> (std::llround (event.gridBeat * 4.0)));
    }

    return slots;
}

double jaccardOf (const std::set<int>& a, const std::set<int>& b)
{
    if (a.empty() && b.empty())
        return 1.0;
    if (a.empty() || b.empty())
        return 0.0;

    int shared = 0;

    for (const int value : a)
        if (b.count (value) > 0)
            ++shared;

    const auto total = static_cast<int> (a.size() + b.size()) - shared;

    return total <= 0 ? 1.0 : static_cast<double> (shared) / static_cast<double> (total);
}

/** How far a phrase's energy, complexity and source tempo sit from what the region asks for. */
double baseScore (const Phrase& phrase, const PhraseRequest& request, const BandContext& context)
{
    const double bpm = juce::jmax (1.0, context.pocket.bpm);
    const double ratio = std::abs (std::log (juce::jmax (1.0, phrase.sourceBpm) / bpm));
    const double tempoTerm = juce::jmin (1.0, ratio / std::log (1.2));

    return std::abs (phrase.energy - request.intensity)
           + 0.5 * std::abs (phrase.complexity - request.complexity)
           + 0.5 * tempoTerm;
}

/** Bass only: the more the phrase locks to the followed kicks, the lower its cost. */
double kickLockBonus (const Phrase& phrase, const PhraseRequest& request, const BandContext& context,
                      double unitStartBeat, int unitBars)
{
    if (request.role != "bass" || context.followRhythm.empty())
        return 0.0;

    const double span = static_cast<double> (unitBars) * barLengthOf (context);
    std::set<int> kicks;

    for (const auto& onset : context.followRhythm)
        if (onset.kick > 0.0f && onset.beat >= unitStartBeat - kGridEpsilon
            && onset.beat < unitStartBeat + span - kGridEpsilon)
            kicks.insert (static_cast<int> (std::llround ((onset.gridBeat - unitStartBeat) * 4.0)));

    if (kicks.empty())
        return 0.0;

    return -0.6 * jaccardOf (onsetSlots (phrase, span), kicks);
}

const Phrase* pickAmongBest (std::vector<std::pair<double, const Phrase*>> scored, int count,
                             std::uint32_t seed, std::uint32_t a, std::uint32_t b)
{
    if (scored.empty())
        return nullptr;

    std::stable_sort (scored.begin(), scored.end(),
                      [] (const auto& x, const auto& y) { return x.first < y.first; });

    const auto available = static_cast<int> (scored.size());
    const auto usable = juce::jlimit (1, available, count);
    const auto draw = static_cast<int> (unit (seed, a, b) * static_cast<double> (usable));

    return scored[static_cast<std::size_t> (juce::jlimit (0, usable - 1, draw))].second;
}

const Phrase* bestOf (const std::vector<std::pair<double, const Phrase*>>& scored)
{
    if (scored.empty())
        return nullptr;

    auto best = scored.front();

    for (const auto& candidate : scored)
        if (candidate.first < best.first)
            best = candidate;

    return best.second;
}

int sectionIndexAt (const BandContext& context, double beat) noexcept
{
    for (std::size_t i = 0; i < context.sections.size(); ++i)
        if (beat >= context.sections[i].startBeat - kGridEpsilon
            && beat < context.sections[i].endBeat - kGridEpsilon)
            return static_cast<int> (i);

    return -1;
}

/** The nearest pitch to target with the given pitch class, kept inside [low, high]. */
int nearestWithPc (int target, int pc, int low, int high)
{
    int bestPitch = -1;
    int bestDistance = 0;

    for (int octave = -2; octave <= 9; ++octave)
    {
        const int pitch = octave * 12 + wrapPc (pc);

        if (pitch < low || pitch > high)
            continue;

        const int distance = std::abs (pitch - target);

        if (bestPitch < 0 || distance < bestDistance)
        {
            bestPitch = pitch;
            bestDistance = distance;
        }
    }

    if (bestPitch >= 0)
        return bestPitch;

    return juce::jlimit (low, high, target);
}

/** Moves a pitch by octaves until it sits inside [low, high]. */
int fitToRange (int pitch, int low, int high)
{
    while (pitch < low)
        pitch += 12;
    while (pitch > high)
        pitch -= 12;

    return juce::jlimit (low, high, pitch);
}

std::vector<std::vector<int>> cartesian (const std::vector<std::vector<int>>& options, std::size_t cap)
{
    std::vector<std::vector<int>> result;
    std::vector<int> current;

    std::function<void (std::size_t)> walk = [&] (std::size_t index) {
        if (result.size() >= cap)
            return;

        if (index >= options.size())
        {
            result.push_back (current);
            return;
        }

        for (const int pitch : options[index])
        {
            current.push_back (pitch);
            walk (index + 1);
            current.pop_back();

            if (result.size() >= cap)
                return;
        }
    };

    if (! options.empty())
        walk (0);

    return result;
}

//==============================================================================
/** One phrase event placed in the region, before its pitch and final timing are known. */
struct SourcedNote
{
    const Phrase* phrase = nullptr;
    const PhraseEvent* event = nullptr;
    double gridBeat = 0.0;   // region grid beat
    double played = 0.0;     // region played beat
    double length = 0.25;
    int velocity = 100;
    int unitIndex = 0;
};

double offsetMsForEvent (const SourcedNote& note, const PhraseRequest& request,
                         const BandContext& context)
{
    // Rule 5: Lucerne timing offsets are never changed.
    if (note.phrase->tier.equalsIgnoreCase ("timing"))
        return note.event->offsetMs;

    // Rule 3: the bass rides the followed drummer.
    if (request.role == "bass" && ! context.followRhythm.empty())
    {
        const RhythmOnset* nearestKick = nullptr;
        double kickDistance = 0.0;

        for (const auto& onset : context.followRhythm)
        {
            if (onset.kick <= 0.0f)
                continue;

            const double distance = std::abs (onset.gridBeat - note.gridBeat);

            if (distance <= 1.0 / 32.0 && (nearestKick == nullptr || distance < kickDistance))
            {
                nearestKick = &onset;
                kickDistance = distance;
            }
        }

        if (nearestKick != nullptr)
            return nearestKick->offsetMs;

        const RhythmOnset* before = nullptr;
        const RhythmOnset* after = nullptr;

        for (const auto& onset : context.followRhythm)
        {
            if (onset.gridBeat <= note.gridBeat + kGridEpsilon)
                before = &onset;
            if (onset.gridBeat >= note.gridBeat - kGridEpsilon && after == nullptr)
                after = &onset;
        }

        if (before != nullptr && after != nullptr && after != before)
        {
            const double span = after->gridBeat - before->gridBeat;
            const double t = span > kGridEpsilon ? (note.gridBeat - before->gridBeat) / span : 0.0;
            return before->offsetMs + juce::jlimit (0.0, 1.0, t) * (after->offsetMs - before->offsetMs);
        }

        if (before != nullptr)
            return before->offsetMs;
        if (after != nullptr)
            return after->offsetMs;
    }

    return note.event->offsetMs;
}

std::vector<int> playedVelocities (const PhraseBank& bank, const juce::String& genre,
                                   const juce::String& role)
{
    std::vector<int> velocities;

    const auto collect = [&velocities, &bank, &role] (const juce::String& g) {
        for (const auto& phrase : bank.phrases (g, role))
            if (phrase.tier.equalsIgnoreCase ("played"))
                for (const auto& event : phrase.events)
                    velocities.push_back (event.velocity);
    };

    collect (genre);

    if (velocities.empty())
        for (const auto& otherGenre : PhraseBank::genres())
            if (otherGenre != genre)
                collect (otherGenre);

    std::sort (velocities.begin(), velocities.end());
    return velocities;
}

int velocityForEvent (const PhraseEvent& event, const Phrase& phrase, const PhraseRequest& request,
                      const std::vector<int>& accentPool, const BandContext& context, std::uint32_t seed)
{
    if (phrase.tier.equalsIgnoreCase ("timing") && event.accent >= 0)
    {
        static const double kPercentiles[5] = { 10.0, 30.0, 50.0, 70.0, 90.0 };
        const double percentile = kPercentiles[juce::jlimit (0, 4, event.accent)];

        int base = juce::jlimit (1, 127, static_cast<int> (std::lround (static_cast<double> (event.velocity))));

        if (! accentPool.empty())
        {
            const double position = percentile / 100.0 * static_cast<double> (accentPool.size() - 1);
            const auto index = static_cast<std::size_t> (std::lround (position));
            base = accentPool[juce::jmin (index, accentPool.size() - 1)];
        }

        const auto bar = static_cast<std::uint32_t> (
            juce::jmax (0, static_cast<int> (std::floor (event.gridBeat / barLengthOf (context)))));
        const auto step = static_cast<std::uint32_t> (std::llround (event.gridBeat * 16.0));
        const auto jitter = static_cast<int> (std::lround (4.0 * normal (seed, bar, step,
                                                                        static_cast<std::uint32_t> (event.accent))));

        return juce::jlimit (1, 127, base + jitter);
    }

    const double scaled = static_cast<double> (event.velocity) * (0.8 + 0.4 * request.dynamics);
    return juce::jlimit (1, 127, static_cast<int> (std::lround (scaled)));
}

//==============================================================================
/** Bass: the pitch each event lands on, by chord tone, approach and the source's own intervals. */
void resolveBassPitches (const std::vector<SourcedNote>& notes, std::vector<int>& pitches,
                         const PhraseRequest& request, const BandContext& context)
{
    const int low = request.lowestNote >= 0 ? request.lowestNote : 28;
    const int high = request.highestNote >= 0 ? request.highestNote : 55;

    const auto count = notes.size();
    pitches.assign (count, -1);

    std::vector<int> targetPc (count, -1);
    std::vector<bool> isApproach (count, false);

    const auto sourceRootOf = [] (const SourcedNote& note) {
        if (note.event->chordIndex >= 0
            && static_cast<std::size_t> (note.event->chordIndex) < note.phrase->chords.size())
            return note.phrase->chords[static_cast<std::size_t> (note.event->chordIndex)].rootPc;

        return note.phrase->chords.empty() ? 0 : note.phrase->chords.front().rootPc;
    };

    for (std::size_t i = 0; i < count; ++i)
    {
        const auto& note = notes[i];
        const auto& chord = context.chordAt (note.gridBeat);

        if (note.event->role == "approach_chroma" || note.event->role == "approach_diatonic")
        {
            isApproach[i] = true;
            continue;
        }

        if (note.event->role == "root" || note.event->role == "octave" || note.event->role.isEmpty())
            targetPc[i] = chord.anchorPc();
        else if (note.event->role == "third")
            targetPc[i] = wrapPc (chord.rootPc + (chord.third() >= 0 ? chord.third() : chord.fifth()));
        else if (note.event->role == "fifth")
            targetPc[i] = wrapPc (chord.rootPc + chord.fifth());
        else if (note.event->role == "seventh")
            targetPc[i] = wrapPc (chord.rootPc + (chord.seventh() >= 0 ? chord.seventh() : 0));
        else
        {
            // "other": the source's interval above its own chord root, kept over the target root and
            // pulled to the nearest chord tone when it lands a semitone away on a whole beat.
            int pc = wrapPc (chord.rootPc + wrapPc (note.event->midi - sourceRootOf (note)));
            const bool onWholeBeat = std::abs (note.event->gridBeat - std::round (note.event->gridBeat)) < 1.0e-4;

            if (onWholeBeat)
            {
                for (const int interval : chord.intervals)
                {
                    const int chordPc = wrapPc (chord.rootPc + interval);

                    if (std::abs (wrapPc (pc - chordPc + 6) - 6) == 1)
                    {
                        pc = chordPc;
                        break;
                    }
                }
            }

            targetPc[i] = pc;
        }
    }

    // Octave placement: nearest to the previous output plus the source's interval; the first note
    // sits nearest its own source pitch.
    int previousPitch = -1;
    int previousSource = 0;
    bool havePrevious = false;

    for (std::size_t i = 0; i < count; ++i)
    {
        if (isApproach[i] || targetPc[i] < 0)
            continue;

        const int expected = havePrevious ? previousPitch + (notes[i].event->midi - previousSource)
                                          : notes[i].event->midi;

        pitches[i] = nearestWithPc (expected, targetPc[i], low, high);
        previousPitch = pitches[i];
        previousSource = notes[i].event->midi;
        havePrevious = true;
    }

    // Approach notes lead into the next resolved note, from the side the source came from.
    for (std::size_t i = 0; i < count; ++i)
    {
        if (! isApproach[i])
            continue;

        int nextPitch = -1;
        int nextSource = -1;

        for (std::size_t j = i + 1; j < count; ++j)
        {
            if (pitches[j] >= 0)
            {
                nextPitch = pitches[j];
                nextSource = notes[j].event->midi;
                break;
            }
        }

        int targetPcValue = -1;

        if (nextPitch >= 0)
            targetPcValue = wrapPc (nextPitch);
        else if (const auto* after = context.chordAfter (notes[i].gridBeat); after != nullptr)
            targetPcValue = after->anchorPc();
        else
            targetPcValue = context.chordAt (notes[i].gridBeat).anchorPc();

        const bool fromBelow = nextSource >= 0 ? notes[i].event->midi < nextSource
                                               : notes[i].event->midi <= nextPitch;

        const int step = notes[i].event->role == "approach_chroma" ? 1 : 2;
        const int pc = wrapPc (targetPcValue + (fromBelow ? -step : step));

        // Lead straight into the target from one or two semitones away, so the approach is heard
        // as one; only without a resolved next note does the contour place it.
        if (nextPitch >= 0)
        {
            pitches[i] = nextPitch + (fromBelow ? -step : step);
            continue;
        }

        int expected = notes[i].event->midi;

        if (i > 0 && pitches[i - 1] >= 0)
            expected = pitches[i - 1] + (notes[i].event->midi - notes[i - 1].event->midi);

        pitches[i] = nearestWithPc (expected, pc, low, high);
    }

    for (auto& pitch : pitches)
        if (pitch >= 0)
            pitch = fitToRange (pitch, low, high);
}

//==============================================================================
struct NoteGroup
{
    double onset = 0.0;
    const ChordSpan* chord = nullptr;
    std::vector<std::size_t> noteIndices;
};

std::vector<NoteGroup> groupsByUnit (const std::vector<SourcedNote>& notes, const BandContext& context,
                                     bool chordLookahead)
{
    std::map<std::pair<int, int>, NoteGroup> groups;
    std::vector<std::pair<int, int>> order;

    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        const int groupId = notes[i].event->group >= 0 ? notes[i].event->group : -1 - static_cast<int> (i);
        const auto key = std::make_pair (notes[i].unitIndex, groupId);

        auto found = groups.find (key);

        if (found == groups.end())
        {
            NoteGroup group;
            group.onset = notes[i].gridBeat;
            found = groups.emplace (key, group).first;
            order.push_back (key);
        }

        found->second.noteIndices.push_back (i);
        found->second.onset = juce::jmin (found->second.onset, notes[i].gridBeat);
    }

    std::vector<NoteGroup> ordered;

    for (const auto& key : order)
    {
        auto& group = groups[key];
        group.chord = &context.chordAt (group.onset);

        // K3a: keys voice a group that lands just before a chord change against the next chord.
        if (chordLookahead && group.chord->endBeat - group.onset > 0.0
            && group.chord->endBeat - group.onset < 0.25)
            if (const auto* next = context.chordAfter (group.onset); next != nullptr)
                group.chord = next;

        ordered.push_back (group);
    }

    std::stable_sort (ordered.begin(), ordered.end(),
                      [] (const NoteGroup& a, const NoteGroup& b) { return a.onset < b.onset; });

    return ordered;
}

double chordStateCost (const std::vector<int>& pitchesIn, const ChordSpan& chord, int sourceLow, int sourceHigh)
{
    auto pitches = pitchesIn;
    std::sort (pitches.begin(), pitches.end());

    double cost = 0.0;

    const auto hasPc = [&pitches] (int pc) {
        for (const int pitch : pitches)
            if (wrapPc (pitch) == pc)
                return true;
        return false;
    };

    if (chord.third() >= 0 && ! hasPc (wrapPc (chord.rootPc + chord.third())))
        cost += 6.0;

    if (chord.seventh() >= 0 && ! hasPc (wrapPc (chord.rootPc + chord.seventh())))
        cost += 5.0;

    for (std::size_t i = 1; i < pitches.size(); ++i)
    {
        const int gap = pitches[i] - pitches[i - 1];

        if (pitches[i] < 52 && gap < 7)
            cost += 9.0;
        if (pitches[i] < 48 && gap < 12)
            cost += 14.0;
    }

    for (const int pitch : pitches)
    {
        if (pitch < sourceLow)
            cost += 0.35 * static_cast<double> (sourceLow - pitch);
        if (pitch > sourceHigh)
            cost += 0.35 * static_cast<double> (pitch - sourceHigh);
    }

    return cost;
}

double keysMotionCost (const std::vector<int>& previousIn, const std::vector<int>& currentIn)
{
    auto previous = previousIn;
    auto current = currentIn;
    std::sort (previous.begin(), previous.end());
    std::sort (current.begin(), current.end());

    double cost = 0.0;

    const auto count = juce::jmin (previous.size(), current.size());

    for (std::size_t i = 0; i < count; ++i)
        cost += std::abs (current[i] - previous[i]);

    std::set<int> previousPcs, currentPcs;

    for (const int pitch : previous)
        previousPcs.insert (wrapPc (pitch));
    for (const int pitch : current)
        currentPcs.insert (wrapPc (pitch));

    for (const int pc : currentPcs)
        if (previousPcs.count (pc) > 0)
            cost -= 1.2;

    for (std::size_t i = 0; i < count; ++i)
        for (std::size_t j = i + 1; j < count; ++j)
        {
            const int previousDelta = previous[i] - previous[j];
            const int currentDelta = current[i] - current[j];

            if ((previousDelta > 0 && currentDelta < 0) || (previousDelta < 0 && currentDelta > 0))
                cost += 6.0;
        }

    if (! previous.empty() && ! current.empty())
    {
        const int previousTop = previous.back();
        const int currentTop = current.back();
        cost += 0.5 * juce::jmax (0, std::abs (currentTop - previousTop) - 4);
    }

    return cost;
}

bool handsWithinTwelve (const std::vector<int>& pitches, const std::vector<bool>& leftHand)
{
    int leftLow = 1000, leftHigh = -1000, rightLow = 1000, rightHigh = -1000;

    for (std::size_t i = 0; i < pitches.size(); ++i)
    {
        if (i < leftHand.size() && leftHand[i])
        {
            leftLow = juce::jmin (leftLow, pitches[i]);
            leftHigh = juce::jmax (leftHigh, pitches[i]);
        }
        else
        {
            rightLow = juce::jmin (rightLow, pitches[i]);
            rightHigh = juce::jmax (rightHigh, pitches[i]);
        }
    }

    if (leftHigh >= leftLow && leftHigh - leftLow > 12)
        return false;
    if (rightHigh >= rightLow && rightHigh - rightLow > 12)
        return false;

    return true;
}

void resolveKeysPitches (const std::vector<SourcedNote>& notes, std::vector<int>& pitches,
                         const BandContext& context)
{
    pitches.assign (notes.size(), -1);

    const auto ordered = groupsByUnit (notes, context, true);

    struct BeamState
    {
        double cost = 0.0;
        std::vector<int> pitches;
        std::vector<std::vector<int>> history;
    };

    std::vector<BeamState> beam;
    constexpr std::size_t beamWidth = 16;

    for (const auto& group : ordered)
    {
        const auto& chord = *group.chord;
        const auto count = group.noteIndices.size();

        if (count == 0 || count > 6)
            continue;

        std::vector<int> chordPcs;

        for (const int interval : chord.intervals)
            chordPcs.push_back (wrapPc (chord.rootPc + interval));

        if (chordPcs.empty())
            chordPcs.push_back (wrapPc (chord.rootPc));

        static const int majorScale[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int minorScale[7] = { 0, 2, 3, 5, 7, 8, 10 };
        const int* scale = context.keyIsMinor ? minorScale : majorScale;

        const auto inKey = [&scale, &context] (int pc) {
            for (int step = 0; step < 7; ++step)
                if (wrapPc (context.keyRootPc + scale[step]) == pc)
                    return true;
            return false;
        };

        std::vector<std::vector<int>> options;
        std::vector<bool> leftHand;
        int sourceLow = 1000, sourceHigh = -1000;

        for (const auto noteIndex : group.noteIndices)
        {
            const int source = notes[noteIndex].event->midi;
            const int window = count == 1 ? 7 : 4;

            sourceLow = juce::jmin (sourceLow, source);
            sourceHigh = juce::jmax (sourceHigh, source);

            std::vector<int> candidates;

            for (int pitch = source - window; pitch <= source + window; ++pitch)
            {
                const int pc = wrapPc (pitch);
                const bool chordTone = std::find (chordPcs.begin(), chordPcs.end(), pc) != chordPcs.end();

                if (chordTone || (count == 1 && inKey (pc)))
                    candidates.push_back (pitch);
            }

            if (candidates.empty())
                for (int pitch = source - 4; pitch <= source + 4; ++pitch)
                    if (std::find (chordPcs.begin(), chordPcs.end(), wrapPc (pitch)) != chordPcs.end())
                        candidates.push_back (pitch);

            if (candidates.empty())
                candidates.push_back (source);

            options.push_back (std::move (candidates));
            leftHand.push_back (notes[noteIndex].event->leftHand);
        }

        const bool onWholeBeat = std::abs (group.onset - std::round (group.onset)) < 1.0e-4;
        const auto voicings = cartesian (options, 256);
        std::vector<BeamState> next;

        for (const auto& voicing : voicings)
        {
            if (! handsWithinTwelve (voicing, leftHand))
                continue;

            bool hasRoot = false;

            for (const int pitch : voicing)
                if (wrapPc (pitch) == wrapPc (chord.rootPc))
                    hasRoot = true;

            if (context.bandHasBass && hasRoot)
            {
                bool lowLeftHand = false;

                for (std::size_t v = 0; v < voicing.size(); ++v)
                    if (v < leftHand.size() && leftHand[v] && voicing[v] < 52)
                        lowLeftHand = true;

                if (lowLeftHand)
                    continue;
            }

            auto sorted = voicing;
            std::sort (sorted.begin(), sorted.end());

            double stateCost = chordStateCost (sorted, chord, sourceLow, sourceHigh);

            if (count == 1)
            {
                const int pc = wrapPc (sorted.front());

                if (std::find (chordPcs.begin(), chordPcs.end(), pc) == chordPcs.end() && onWholeBeat)
                    stateCost += 4.0;
            }

            if (beam.empty())
            {
                BeamState state;
                state.cost = stateCost;
                state.pitches = sorted;
                state.history.push_back (sorted);
                next.push_back (std::move (state));
                continue;
            }

            for (const auto& previous : beam)
            {
                BeamState state;
                state.cost = previous.cost + stateCost + keysMotionCost (previous.pitches, sorted);
                state.pitches = sorted;
                state.history = previous.history;
                state.history.push_back (sorted);
                next.push_back (std::move (state));
            }
        }

        if (next.empty())
            continue;

        std::stable_sort (next.begin(), next.end(),
                          [] (const BeamState& a, const BeamState& b) { return a.cost < b.cost; });

        if (next.size() > beamWidth)
            next.resize (beamWidth);

        beam = std::move (next);
    }

    if (beam.empty())
        return;

    const auto& history = beam.front().history;

    for (std::size_t g = 0; g < ordered.size() && g < history.size(); ++g)
    {
        auto indices = ordered[g].noteIndices;
        std::stable_sort (indices.begin(), indices.end(), [&notes] (std::size_t a, std::size_t b) {
            return notes[a].event->midi < notes[b].event->midi;
        });

        const auto& voicing = history[g];

        for (std::size_t v = 0; v < indices.size() && v < voicing.size(); ++v)
            pitches[indices[v]] = voicing[v];
    }
}

//==============================================================================
/** Guitar: a beam search over shapes on the source's own strings. */
void resolveGuitarPitches (const std::vector<SourcedNote>& notes, std::vector<int>& pitches,
                           const BandContext& context)
{
    static const int kOpenStrings[6] = { 40, 45, 50, 55, 59, 64 };

    pitches.assign (notes.size(), -1);

    const auto ordered = groupsByUnit (notes, context, false);

    struct BeamState
    {
        double cost = 0.0;
        std::vector<int> pitches;
        double meanFret = 0.0;
        std::vector<std::vector<int>> history;
    };

    std::vector<BeamState> beam;
    constexpr std::size_t beamWidth = 16;

    for (const auto& group : ordered)
    {
        const auto& chord = *group.chord;

        if (group.noteIndices.empty() || group.noteIndices.size() > 6)
            continue;

        std::vector<int> chordPcs;

        for (const int interval : chord.intervals)
            chordPcs.push_back (wrapPc (chord.rootPc + interval));

        if (chordPcs.empty())
            chordPcs.push_back (wrapPc (chord.rootPc));

        std::vector<std::vector<int>> options;
        std::vector<int> openStrings;
        double sourceFretSum = 0.0;
        int sourceFretCount = 0;

        auto indices = group.noteIndices;
        std::stable_sort (indices.begin(), indices.end(), [&notes] (std::size_t a, std::size_t b) {
            const int stringA = notes[a].event->string;
            const int stringB = notes[b].event->string;
            return stringA < stringB;
        });

        for (const auto noteIndex : indices)
        {
            int stringIndex = notes[noteIndex].event->string;
            int fret = notes[noteIndex].event->fret;

            if (stringIndex < 0 || stringIndex > 5)
            {
                stringIndex = 0;

                for (int s = 5; s >= 0; --s)
                    if (notes[noteIndex].event->midi >= kOpenStrings[s])
                    {
                        stringIndex = s;
                        break;
                    }

                if (fret < 0)
                    fret = juce::jlimit (0, 15, notes[noteIndex].event->midi - kOpenStrings[stringIndex]);
            }

            if (fret < 0)
                fret = juce::jlimit (0, 15, notes[noteIndex].event->midi - kOpenStrings[stringIndex]);

            openStrings.push_back (kOpenStrings[stringIndex]);
            sourceFretSum += static_cast<double> (fret);
            ++sourceFretCount;

            std::vector<int> frets;

            for (int candidate = 0; candidate <= 15; ++candidate)
                if (std::find (chordPcs.begin(), chordPcs.end(),
                               wrapPc (kOpenStrings[stringIndex] + candidate)) != chordPcs.end())
                    frets.push_back (candidate);

            if (frets.empty())
                frets.push_back (fret);

            options.push_back (std::move (frets));
        }

        const double sourceMeanFret = sourceFretCount > 0 ? sourceFretSum / static_cast<double> (sourceFretCount) : 0.0;
        const auto shapes = cartesian (options, 256);
        std::vector<BeamState> next;

        for (const auto& shape : shapes)
        {
            int lowest = 1000, highest = -1000;

            for (const int fret : shape)
            {
                if (fret <= 0)
                    continue;
                lowest = juce::jmin (lowest, fret);
                highest = juce::jmax (highest, fret);
            }

            if (highest >= lowest && highest - lowest > 4)
                continue;

            std::vector<int> voicing;

            for (std::size_t v = 0; v < shape.size() && v < openStrings.size(); ++v)
                voicing.push_back (openStrings[v] + shape[v]);

            const auto hasPc = [&voicing] (int pc) {
                for (const int pitch : voicing)
                    if (wrapPc (pitch) == pc)
                        return true;
                return false;
            };

            double stateCost = 0.0;

            if (chord.third() >= 0 && ! hasPc (wrapPc (chord.rootPc + chord.third())))
                stateCost += 6.0;

            if (chord.seventh() >= 0 && ! hasPc (wrapPc (chord.rootPc + chord.seventh())))
                stateCost += 5.0;

            double meanFret = 0.0;

            for (const int fret : shape)
                meanFret += static_cast<double> (fret);

            meanFret = shape.empty() ? 0.0 : meanFret / static_cast<double> (shape.size());

            stateCost += 0.4 * std::abs (meanFret - sourceMeanFret);

            if (beam.empty())
            {
                BeamState state;
                state.cost = stateCost;
                state.pitches = voicing;
                state.meanFret = meanFret;
                state.history.push_back (voicing);
                next.push_back (std::move (state));
                continue;
            }

            for (const auto& previous : beam)
            {
                BeamState state;
                state.cost = previous.cost + stateCost
                             + 0.4 * std::abs (meanFret - previous.meanFret)
                             + keysMotionCost (previous.pitches, voicing);
                state.pitches = voicing;
                state.meanFret = meanFret;
                state.history = previous.history;
                state.history.push_back (voicing);
                next.push_back (std::move (state));
            }
        }

        if (next.empty())
            continue;

        std::stable_sort (next.begin(), next.end(),
                          [] (const BeamState& a, const BeamState& b) { return a.cost < b.cost; });

        if (next.size() > beamWidth)
            next.resize (beamWidth);

        beam = std::move (next);
    }

    if (beam.empty())
        return;

    const auto& history = beam.front().history;

    for (std::size_t g = 0; g < ordered.size() && g < history.size(); ++g)
    {
        auto indices = ordered[g].noteIndices;
        std::stable_sort (indices.begin(), indices.end(), [&notes] (std::size_t a, std::size_t b) {
            return notes[a].event->midi < notes[b].event->midi;
        });

        const auto& voicing = history[g];

        for (std::size_t v = 0; v < indices.size() && v < voicing.size(); ++v)
            pitches[indices[v]] = voicing[v];
    }
}

//==============================================================================
int gmPitchForBankNote (int midi) noexcept
{
    switch (midi)
    {
        case 35: case 36: return 36;
        case 37: return 37;
        case 38: case 40: return 38;
        case 22: case 42: return 42;
        case 44: return 44;
        case 26: case 46: return 46;
        case 49: case 52: case 55: case 57: return 49;
        case 51: case 53: case 59: return 51;
        case 48: case 50: return 48;
        case 45: case 47: return 45;
        case 43: case 58: return 43;
        default: return midi;
    }
}

} // namespace

//==============================================================================
PhraseRequest PhrasePlayer::requestFromVar (const juce::String& role, const juce::var& recipe,
                                            const BandContext& context)
{
    PhraseRequest request;
    request.role = role;

    const auto readNumber = [] (const juce::var& object, const char* key, double& out) {
        const auto value = object.getProperty (juce::Identifier (key), juce::var());

        if (value.isInt() || value.isInt64() || value.isDouble() || value.isBool())
        {
            out = static_cast<double> (value);
            return true;
        }

        if (value.isString() && value.toString().isNotEmpty()
            && value.toString().containsOnly ("0123456789.-+eE"))
        {
            out = value.toString().getDoubleValue();
            return true;
        }

        return false;
    };

    if (recipe.isObject())
    {
        juce::String parsedRole, parsedGenre;

        if (PhraseBank::parseStyleId (recipe.getProperty ("style", juce::var()).toString(),
                                      parsedRole, parsedGenre))
            request.genre = parsedGenre;

        double x = 0.0;

        if (readNumber (recipe, "intensity", x)) request.intensity = juce::jlimit (0.0, 1.0, x);
        if (readNumber (recipe, "complexity", x)) request.complexity = juce::jlimit (0.0, 1.0, x);
        if (readNumber (recipe, "dynamics", x)) request.dynamics = juce::jlimit (0.0, 1.0, x);
        if (readNumber (recipe, "lowestNote", x)) request.lowestNote = static_cast<int> (std::lround (x));
        if (readNumber (recipe, "highestNote", x)) request.highestNote = static_cast<int> (std::lround (x));
    }

    request.seed = players::hash (context.pocket.bandSeed,
                                  static_cast<std::uint32_t> (juce::jmax (0, context.regionStartBar)),
                                  roleTagOf (role));

    return request;
}

//==============================================================================
std::vector<PhrasePlayer::Placed> PhrasePlayer::plan (const std::vector<Phrase>& pool,
                                                      const PhraseRequest& request,
                                                      const BandContext& context)
{
    std::vector<Placed> placed;

    if (pool.empty())
        return placed;

    const double barLength = barLengthOf (context);
    const int unitBars = unitBarsFor (request.role);
    const int totalBars = juce::jmax (1, request.bars);
    const bool drums = request.role == "drums";

    std::vector<const Phrase*> grooves, fills;

    for (const auto& phrase : pool)
    {
        if (phrase.isFill())
            fills.push_back (&phrase);
        else if (phrase.isGroove() || phrase.kind.isEmpty())
            grooves.push_back (&phrase);
    }

    if (grooves.empty())
        return placed;

    int bar = 0;
    int currentSection = -999;
    int unitInSection = 0;

    const Phrase* sectionA = nullptr;
    const Phrase* sectionAprime = nullptr;
    const Phrase* sectionB = nullptr;

    while (bar < totalBars)
    {
        const int barsHere = juce::jmin (unitBars, totalBars - bar);
        const double unitStart = static_cast<double> (bar) * barLength;
        const int section = sectionIndexAt (context, unitStart);

        if (section != currentSection)
        {
            currentSection = section;
            unitInSection = 0;
            sectionA = sectionAprime = sectionB = nullptr;
        }

        const int letterIndex = unitInSection % 4;
        const auto seed = request.seed;
        const auto sectionKey = static_cast<std::uint32_t> (section + 1);

        const auto scoreGroove = [&] (const Phrase& phrase) {
            return baseScore (phrase, request, context)
                   + kickLockBonus (phrase, request, context, unitStart, barsHere);
        };

        if (letterIndex == 0 || letterIndex == 3)
        {
            if (sectionA == nullptr)
            {
                std::vector<std::pair<double, const Phrase*>> scored;

                for (const auto* phrase : grooves)
                    scored.emplace_back (scoreGroove (*phrase), phrase);

                sectionA = pickAmongBest (std::move (scored), 4, seed, sectionKey, 0xA0u);
            }

            placed.push_back ({ sectionA, unitStart, bar, barsHere });
        }
        else if (letterIndex == 1)
        {
            const Phrase* anchor = sectionA != nullptr ? sectionA : grooves.front();

            if (sectionAprime == nullptr)
            {
                const auto anchorSlots = onsetSlots (*anchor, 0.0);
                std::vector<std::pair<double, const Phrase*>> scored;

                for (const auto* phrase : grooves)
                {
                    if (phrase == anchor && grooves.size() > 1)
                        continue;

                    double score = scoreGroove (*phrase);

                    const double similarity = jaccardOf (onsetSlots (*phrase, 0.0), anchorSlots);

                    if (similarity < 0.55 || similarity > 0.85)
                        score += 0.3;

                    if (phrase->source.isNotEmpty() && phrase->source == anchor->source
                        && phrase->kind == anchor->kind)
                        score -= 0.3;

                    scored.emplace_back (score, phrase);
                }

                sectionAprime = bestOf (scored);
            }

            placed.push_back ({ sectionAprime != nullptr ? sectionAprime : anchor, unitStart, bar, barsHere });
        }
        else
        {
            const Phrase* anchor = sectionA != nullptr ? sectionA : grooves.front();

            if (sectionB == nullptr)
            {
                const auto anchorSlots = onsetSlots (*anchor, 0.0);
                std::vector<std::pair<double, const Phrase*>> scored;

                for (const auto* phrase : grooves)
                {
                    if (phrase == anchor && grooves.size() > 1)
                        continue;

                    const double similarity = jaccardOf (onsetSlots (*phrase, 0.0), anchorSlots);

                    double score = std::abs (phrase->energy - anchor->energy)
                                   + 0.5 * std::abs (phrase->complexity - request.complexity);

                    if (similarity < 0.35 || similarity > 0.55)
                        score += 0.3;

                    score += kickLockBonus (*phrase, request, context, unitStart, barsHere);
                    scored.emplace_back (score, phrase);
                }

                sectionB = pickAmongBest (std::move (scored), 4, seed, sectionKey, 0xB0u);
            }

            placed.push_back ({ sectionB != nullptr ? sectionB : anchor, unitStart, bar, barsHere });
        }

        if (drums && ! fills.empty())
        {
            const int endBar = bar + barsHere;
            const bool periodic = endBar % 8 == 0;
            const bool atRegionEnd = endBar == totalBars
                                     && (context.regionEndsAtSectionChange || context.holdsSongEnd);

            if (periodic || atRegionEnd)
            {
                std::vector<std::pair<double, const Phrase*>> scored;

                for (const auto* fill : fills)
                    scored.emplace_back (std::abs (fill->energy - request.intensity), fill);

                const Phrase* fill = pickAmongBest (std::move (scored), 3, seed,
                                                    static_cast<std::uint32_t> (endBar), 0xF111u);

                if (fill != nullptr && ! placed.empty() && placed.back().firstBar == bar)
                {
                    if (placed.back().bars > 1)
                    {
                        placed.back().bars -= 1;
                        placed.push_back ({ fill, static_cast<double> (endBar - 1) * barLength,
                                            endBar - 1, 1 });
                    }
                    else
                    {
                        placed.back() = { fill, static_cast<double> (endBar - 1) * barLength,
                                          endBar - 1, 1 };
                    }
                }
            }
        }

        bar += barsHere;
        ++unitInSection;
    }

    return placed;
}

//==============================================================================
std::vector<PlayerEvent> PhrasePlayer::generate (const PhraseRequest& request, const BandContext& context,
                                                 const PhraseBank& bank)
{
    std::vector<PlayerEvent> output;

    if (! isFourFour (context) || request.role == "drums" || request.role.isEmpty())
        return output;

    const auto& pool = bank.phrases (request.genre, request.role);

    if (pool.empty())
        return output;

    const auto plan = PhrasePlayer::plan (pool, request, context);
    const auto accentPool = playedVelocities (bank, request.genre, request.role);

    std::vector<SourcedNote> notes;

    for (std::size_t unitIndex = 0; unitIndex < plan.size(); ++unitIndex)
    {
        const auto& placed = plan[unitIndex];

        if (placed.phrase == nullptr)
            continue;

        const double limit = static_cast<double> (placed.bars) * 4.0;

        for (const auto& event : placed.phrase->events)
        {
            if (event.gridBeat >= limit - kGridEpsilon)
                continue;

            SourcedNote note;
            note.phrase = placed.phrase;
            note.event = &event;
            note.gridBeat = placed.startBeat + event.gridBeat;
            note.unitIndex = static_cast<int> (unitIndex);

            const double offsetMs = offsetMsForEvent (note, request, context);
            const double offsetBeats = juce::jlimit (-kMaxFeelCorrectionBeats, kMaxFeelCorrectionBeats,
                                                     offsetMs * context.pocket.bpm / 60000.0);

            note.played = note.gridBeat + offsetBeats;
            note.length = juce::jmax (0.01, event.durBeats);
            note.velocity = velocityForEvent (event, *placed.phrase, request, accentPool, context,
                                              request.seed);

            notes.push_back (note);
        }
    }

    std::stable_sort (notes.begin(), notes.end(), [] (const SourcedNote& a, const SourcedNote& b) {
        if (std::abs (a.played - b.played) > 1.0e-9)
            return a.played < b.played;
        return a.event->midi < b.event->midi;
    });

    std::vector<int> pitches;

    if (request.role == "bass")
        resolveBassPitches (notes, pitches, request, context);
    else if (request.role == "keys")
        resolveKeysPitches (notes, pitches, context);
    else if (request.role == "guitar")
        resolveGuitarPitches (notes, pitches, context);

    // Bass phrasing: shorten a note that would run into the next onset unless the source overlapped it.
    if (request.role == "bass")
    {
        for (std::size_t i = 0; i + 1 < notes.size(); ++i)
        {
            const bool sourceOverlapped = notes[i].event->gridBeat + notes[i].event->durBeats
                                          > notes[i + 1].event->gridBeat + kGridEpsilon;

            if (sourceOverlapped)
                continue;

            const double limit = notes[i + 1].played - notes[i].played - 0.02;

            if (limit > 0.0 && limit < notes[i].length)
                notes[i].length = juce::jmax (0.01, limit);
        }
    }

    const auto& layOutBass = context.decisions.layOutBass;
    const double barLength = barLengthOf (context);
    const int low = request.lowestNote >= 0 ? request.lowestNote : 28;
    const int high = request.highestNote >= 0 ? request.highestNote : 55;

    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        const auto& note = notes[i];

        if (request.role == "bass")
        {
            if (context.chordAt (note.gridBeat).noChord)
                continue;

            const int bar = static_cast<int> (std::floor (note.gridBeat / barLength + 1.0e-9));

            if (bar >= 0 && static_cast<std::size_t> (bar) < layOutBass.size()
                && layOutBass[static_cast<std::size_t> (bar)])
                continue;
        }

        PlayerEvent event;
        event.kind = PlayerEvent::Kind::note;
        event.startBeats = note.played;
        event.lengthBeats = note.length;
        event.velocity = note.velocity;
        event.channel = 1;

        if (request.role == "keys")
            event.articulation = note.event->leftHand ? "left" : "right";
        else if (request.role == "guitar")
            event.articulation = "shape";
        else
            event.articulation = note.event->role.isNotEmpty() ? note.event->role : juce::String ("root");

        event.pitch = pitches.empty() || pitches[i] < 0
                          ? fitToRange (note.event->midi, low, high)
                          : pitches[i];

        output.push_back (event);
    }

    if (request.role == "keys")
    {
        for (const auto& placed : plan)
        {
            if (placed.phrase == nullptr)
                continue;

            const double limit = static_cast<double> (placed.bars) * 4.0;

            for (const auto& point : placed.phrase->cc64)
            {
                if (point.first >= limit - kGridEpsilon)
                    continue;

                PlayerEvent event;
                event.kind = PlayerEvent::Kind::controller;
                event.pitch = 64;
                event.value = juce::jlimit (0, 127, point.second);
                event.startBeats = placed.startBeat + point.first;
                event.lengthBeats = 0.0;
                event.channel = 1;
                event.articulation = "sustain";
                output.push_back (event);
            }
        }
    }

    std::stable_sort (output.begin(), output.end(), [] (const PlayerEvent& a, const PlayerEvent& b) {
        if (std::abs (a.startBeats - b.startBeats) > 1.0e-9)
            return a.startBeats < b.startBeats;
        return a.pitch < b.pitch;
    });

    return output;
}

//==============================================================================
std::vector<DrumNote> PhrasePlayer::generateDrums (const PhraseRequest& request, const BandContext& context,
                                                   const PhraseBank& bank)
{
    std::vector<DrumNote> output;

    if (! isFourFour (context))
        return output;

    PhraseRequest drumRequest = request;
    drumRequest.role = "drums";

    const auto& pool = bank.phrases (drumRequest.genre, drumRequest.role);

    if (pool.empty())
        return output;

    const auto plan = PhrasePlayer::plan (pool, drumRequest, context);
    const auto accentPool = playedVelocities (bank, drumRequest.genre, drumRequest.role);

    for (const auto& placed : plan)
    {
        if (placed.phrase == nullptr)
            continue;

        const double limit = static_cast<double> (placed.bars) * 4.0;

        for (const auto& event : placed.phrase->events)
        {
            if (event.gridBeat >= limit - kGridEpsilon)
                continue;

            SourcedNote note;
            note.phrase = placed.phrase;
            note.event = &event;
            note.gridBeat = placed.startBeat + event.gridBeat;

            const double offsetMs = offsetMsForEvent (note, drumRequest, context);
            const double offsetBeats = juce::jlimit (-kMaxFeelCorrectionBeats, kMaxFeelCorrectionBeats,
                                                     offsetMs * context.pocket.bpm / 60000.0);

            DrumNote drum;
            drum.pitch = gmPitchForBankNote (event.midi);
            drum.startBeats = note.gridBeat + offsetBeats;
            drum.lengthBeats = juce::jmax (0.25, event.durBeats);
            drum.velocity = velocityForEvent (event, *placed.phrase, drumRequest, accentPool, context,
                                              drumRequest.seed);
            drum.channel = 10;
            drum.articulation = "phrase";
            output.push_back (std::move (drum));
        }
    }

    std::stable_sort (output.begin(), output.end(), [] (const DrumNote& a, const DrumNote& b) {
        if (std::abs (a.startBeats - b.startBeats) > 1.0e-9)
            return a.startBeats < b.startBeats;
        return a.pitch < b.pitch;
    });

    return output;
}

} // namespace kantus
