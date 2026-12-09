#include "engine/PhrasePlayer.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <numeric>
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
/** How steady a drum groove is: the mean Jaccard of its consecutive bars' (piece, 1/16) sets, the
    audit's groove similarity measured on the phrase itself. A loop scores 1, a fill-like take near 0. */
double grooveSteadiness (const Phrase& phrase)
{
    const int bars = juce::jmax (1, phrase.bars);
    std::vector<std::set<std::pair<int, int>>> sets (static_cast<std::size_t> (bars));

    for (const auto& event : phrase.events)
    {
        const int bar = static_cast<int> (std::floor (event.gridBeat / 4.0 + kGridEpsilon));

        if (bar >= 0 && bar < bars)
            sets[static_cast<std::size_t> (bar)].insert (
                { event.midi, static_cast<int> (std::lround (event.gridBeat * 4.0)) % 16 });
    }

    double sum = 0.0;
    int pairs = 0;

    for (std::size_t i = 1; i < sets.size(); ++i)
    {
        std::size_t shared = 0;

        for (const auto& item : sets[i])
            shared += sets[i - 1].count (item);

        const auto joined = sets[i].size() + sets[i - 1].size() - shared;

        if (joined > 0)
        {
            sum += static_cast<double> (shared) / static_cast<double> (joined);
            ++pairs;
        }
    }

    return pairs > 0 ? sum / pairs : 1.0;
}

/** A drummer keeps a groove a listener can hold on to, but not a loop (report 58 Q12, report 60
    section 4.9: 0.45 to 0.78). A section groove is chosen from the steady takes, with some margin. */
double steadinessCost (const Phrase& phrase, const PhraseRequest& request)
{
    if (request.role != "drums")
        return 0.0;

    const double steadiness = grooveSteadiness (phrase);
    return 4.0 * (juce::jmax (0.0, 0.50 - steadiness) + juce::jmax (0.0, steadiness - 0.75));
}

/** Pop, rock and funk basses lock to the kick: most of their notes land with one (K3a gate, report 60). */
bool genreLocksToKick (const juce::String& genre)
{
    return genre == "pop" || genre == "rock" || genre == "funk_soul";
}

bool locksToKick (const PhraseRequest& request)
{
    return request.role == "bass" && genreLocksToKick (request.genre);
}

/** How well a genre's basses can lock to a drum groove: the groove's regular kicks (a 1/16 of the bar
    with a kick in at least half its bars), and for each bass phrase the share of its onsets on them;
    the mean of the three best. */
double bassFitForKicks (const Phrase& drums, const std::vector<Phrase>& basses)
{
    const int bars = juce::jmax (1, drums.bars);
    std::map<int, int> kickBars;

    for (const auto& event : drums.events)
        if (event.midi == 35 || event.midi == 36)
            ++kickBars[static_cast<int> (std::lround (event.gridBeat * 4.0)) % 16];

    std::set<int> regular;

    for (const auto& [slot, count] : kickBars)
        if (count * 2 >= bars)
            regular.insert (slot);

    if (regular.empty())
        return 0.0;

    std::vector<double> shares;

    for (const auto& bass : basses)
    {
        if (! bass.isGroove() || bass.events.empty())
            continue;

        int onKick = 0;

        for (const auto& event : bass.events)
            if (regular.count (static_cast<int> (std::lround (event.gridBeat * 4.0)) % 16) > 0)
                ++onKick;

        shares.push_back (static_cast<double> (onKick) / static_cast<double> (bass.events.size()));
    }

    if (shares.empty())
        return 0.0;

    std::sort (shares.begin(), shares.end(), std::greater<double>());
    const auto top = juce::jmin<std::size_t> (3, shares.size());
    return std::accumulate (shares.begin(), shares.begin() + static_cast<std::ptrdiff_t> (top), 0.0)
           / static_cast<double> (top);
}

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

    const auto slots = onsetSlots (phrase, span);

    if (locksToKick (request) && ! slots.empty())
    {
        // The share of the bass's onsets that land on a kick, the measure the gate reads. Its weight
        // outranks an energy mismatch, so a sparser line on the kicks wins over a busy one beside them.
        int onKick = 0;

        for (const int slot : slots)
            if (kicks.count (slot) > 0)
                ++onKick;

        return -4.0 * static_cast<double> (onKick) / static_cast<double> (slots.size());
    }

    return -0.6 * jaccardOf (slots, kicks);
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

/** Every combination of one pitch per voice, in order, up to cap. Two voices may share a pitch: the
    keys drop the second when they write (a unison is one key), which leaves the beam free to thin. */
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
    // Rule 3a: a bass note that lands with a kick (within a 1/32) plays with it, at the kick's offset.
    // It comes before rule 5: a bass player locks to the kick where the two meet, whatever the
    // timing of the take, and the take's own timing stays on every other note.
    const bool followsDrums = request.role == "bass" && ! context.followRhythm.empty();

    if (followsDrums)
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
    }

    // Rule 5: Lucerne timing offsets are otherwise never changed.
    if (note.phrase->tier.equalsIgnoreCase ("timing"))
        return note.event->offsetMs;

    // Rule 3b: away from the kicks, the bass rides the followed drummer's pocket.
    if (followsDrums)
    {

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

    // Voices pair from the top down: a left-hand stab after a full chord moves the top voices, and the
    // ear follows the top. Keep only the top `count` of each chord for every term below.
    const auto count = juce::jmin (previous.size(), current.size());
    previous.erase (previous.begin(), previous.end() - static_cast<std::ptrdiff_t> (count));
    current.erase (current.begin(), current.end() - static_cast<std::ptrdiff_t> (count));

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

/** The chord tone nearest a source pitch at or above a floor: where a note could not be voiced, it
    still sounds inside the chord and above the bass, never at its raw source pitch. */
int nearestChordTone (int source, const ChordSpan& chord, int floor)
{
    std::vector<int> chordPcs;

    for (const int interval : chord.intervals)
        chordPcs.push_back (wrapPc (chord.rootPc + interval));

    if (chordPcs.empty())
        chordPcs.push_back (wrapPc (chord.rootPc));

    const int from = juce::jmax (floor, source - 6);
    int best = juce::jmax (source, floor);
    int bestDistance = 1000;

    for (int pitch = from; pitch <= from + 18; ++pitch)
    {
        if (std::find (chordPcs.begin(), chordPcs.end(), wrapPc (pitch)) == chordPcs.end())
            continue;

        if (std::abs (pitch - source) < bestDistance)
        {
            bestDistance = std::abs (pitch - source);
            best = pitch;
        }
    }

    return best;
}

/** Marks a note that a voicing leaves out (a big two-handed group thinned for the band). */
constexpr int kDroppedPitch = -2;

void resolveKeysPitches (const std::vector<SourcedNote>& notes, std::vector<int>& pitches,
                         const BandContext& context)
{
    pitches.assign (notes.size(), -1);

    // Groups that start together (the hands, or a chord split across source groups) sound as one
    // chord, so they are voiced as one: one hand rule, one voice limit, one motion to the next chord.
    std::vector<NoteGroup> ordered;

    for (auto& group : groupsByUnit (notes, context, true))
    {
        if (! ordered.empty() && group.onset - ordered.back().onset <= 0.06)
            ordered.back().noteIndices.insert (ordered.back().noteIndices.end(),
                                               group.noteIndices.begin(), group.noteIndices.end());
        else
            ordered.push_back (std::move (group));
    }

    struct BeamState
    {
        double cost = 0.0;
        std::vector<int> pitches;
        std::vector<int> lastStack;     // the last voicing of two or more notes
        std::vector<std::vector<int>> history;
    };

    std::vector<BeamState> beam;
    constexpr std::size_t beamWidth = 16;
    constexpr std::size_t maxVoices = 5;

    // With a bass in the band, the keys stay above its register (it tops out at E3).
    const int keysFloor = context.bandHasBass ? 53 : 0;

    // Every group adds exactly one history entry, so history[g] always belongs to ordered[g]. A group
    // with no voicing adds an empty one, and its notes fall back to the nearest chord tone below.
    const auto skipGroup = [&beam] {
        if (beam.empty())
            beam.emplace_back();

        for (auto& state : beam)
            state.history.emplace_back();
    };

    std::vector<std::vector<std::size_t>> voiced (ordered.size());

    // The right hand's middle register: the median right-hand source pitch (of every note, when the
    // phrase marks no right hand). The left hand comps just under it.
    int rightHandCentre = 67;
    {
        std::vector<int> right, all;

        for (const auto& note : notes)
        {
            all.push_back (note.event->midi);
            if (! note.event->leftHand)
                right.push_back (note.event->midi);
        }

        auto& source = right.empty() ? all : right;

        if (! source.empty())
        {
            std::nth_element (source.begin(), source.begin() + static_cast<std::ptrdiff_t> (source.size() / 2), source.end());
            rightHandCentre = juce::jlimit (60, 79, source[source.size() / 2]);
        }
    }

    for (std::size_t g = 0; g < ordered.size(); ++g)
    {
        const auto& group = ordered[g];
        const auto& chord = *group.chord;

        // A chord of more than five notes keeps its top five, doubled pitch classes left out first:
        // the bass carries the bottom, and five voices are as many as a band part needs.
        auto& kept = voiced[g];
        kept = group.noteIndices;

        if (kept.size() > maxVoices)
        {
            std::stable_sort (kept.begin(), kept.end(), [&notes] (std::size_t a, std::size_t b) {
                return notes[a].event->midi > notes[b].event->midi;
            });

            std::vector<std::size_t> distinct, doubled;
            std::set<int> seenPcs;

            for (const auto index : kept)
            {
                if (seenPcs.insert (wrapPc (notes[index].event->midi)).second)
                    distinct.push_back (index);
                else
                    doubled.push_back (index);
            }

            distinct.insert (distinct.end(), doubled.begin(), doubled.end());
            kept.assign (distinct.begin(), distinct.begin() + static_cast<std::ptrdiff_t> (maxVoices));

            for (const auto index : group.noteIndices)
                if (std::find (kept.begin(), kept.end(), index) == kept.end())
                    pitches[index] = kDroppedPitch;
        }

        const auto count = kept.size();

        if (count == 0)
        {
            skipGroup();
            continue;
        }

        std::vector<int> chordPcs;

        for (const int interval : chord.intervals)
            chordPcs.push_back (wrapPc (chord.rootPc + interval));

        if (chordPcs.empty())
            chordPcs.push_back (wrapPc (chord.rootPc));

        int thirdPc = -1, seventhPc = -1;

        for (const int interval : chord.intervals)
        {
            if (thirdPc < 0 && (interval == 3 || interval == 4))
                thirdPc = wrapPc (chord.rootPc + interval);
            if (seventhPc < 0 && (interval == 10 || interval == 11))
                seventhPc = wrapPc (chord.rootPc + interval);
        }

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

        // Each note folds by octaves into the band keys register: above the floor, under the ceiling
        // (C6 for a chord, G6 for a single note) and, with a bass in the band, a left-hand note within
        // about fifteen semitones of the right hand, so the hands comp in one register instead of
        // leaping between a low stab and a high chord. Then its candidates come from around the fold.
        const int ceiling = count >= 2 ? 84 : 91;

        for (const auto noteIndex : kept)
        {
            const bool left = notes[noteIndex].event->leftHand;
            const int floor = juce::jmin (ceiling - 12, left && context.bandHasBass
                                                            ? juce::jmax (keysFloor, rightHandCentre - 15)
                                                            : keysFloor);
            const int written = notes[noteIndex].event->midi;
            int folded = written;

            while (folded < floor)
                folded += 12;
            while (folded > ceiling)
                folded -= 12;

            const int window = count == 1 ? 7 : 4;

            sourceLow = juce::jmin (sourceLow, folded);
            sourceHigh = juce::jmax (sourceHigh, folded);

            std::vector<int> candidates;

            for (const int shift : { 0, 12, -12 })
            {
                const int source = folded + shift;

                for (int pitch = source - window; pitch <= source + window; ++pitch)
                {
                    const int pc = wrapPc (pitch);
                    const bool chordTone = std::find (chordPcs.begin(), chordPcs.end(), pc) != chordPcs.end();

                    if (pitch >= floor && pitch <= ceiling && (chordTone || (count == 1 && inKey (pc))))
                        candidates.push_back (pitch);
                }

                if (! candidates.empty())
                    break;
            }

            // A chord over a seventh chord can always reach its guide tones: the third and the seventh
            // within a fifth of the note join its candidates, even outside its own window.
            if (count >= 2 && seventhPc >= 0)
                for (int pitch = folded - 7; pitch <= folded + 7; ++pitch)
                    if (pitch >= floor && pitch <= ceiling
                        && (wrapPc (pitch) == seventhPc || wrapPc (pitch) == thirdPc)
                        && std::find (candidates.begin(), candidates.end(), pitch) == candidates.end())
                        candidates.push_back (pitch);

            if (candidates.empty())
                candidates.push_back (nearestChordTone (folded, chord, floor));

            // Nearest first, so a capped product keeps the voicings closest to the source.
            std::stable_sort (candidates.begin(), candidates.end(), [folded] (int a, int b) {
                return std::abs (a - folded) < std::abs (b - folded);
            });

            options.push_back (std::move (candidates));
            leftHand.push_back (notes[noteIndex].event->leftHand);
        }

        const bool onWholeBeat = std::abs (group.onset - std::round (group.onset)) < 1.0e-4;
        const auto voicings = cartesian (options, 512);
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

            // A band keys chord stays within about an octave and a fifth, top to bottom.
            if (sorted.size() >= 3)
                stateCost += juce::jmax (0, sorted.back() - sorted.front() - 19);

            // Over a seventh chord, a chord holds its third and its seventh: they carry its colour.
            if (sorted.size() >= 2 && seventhPc >= 0)
            {
                const auto holds = [&sorted] (int pc) {
                    return std::any_of (sorted.begin(), sorted.end(), [pc] (int p) { return wrapPc (p) == pc; });
                };

                if (thirdPc >= 0 && ! holds (thirdPc))
                    stateCost += 12.0;
                if (! holds (seventhPc))
                    stateCost += 12.0;
            }

            if (count == 1)
            {
                const int pc = wrapPc (sorted.front());

                if (std::find (chordPcs.begin(), chordPcs.end(), pc) == chordPcs.end() && onWholeBeat)
                    stateCost += 4.0;
            }

            const bool isStack = sorted.size() >= 2;

            if (beam.empty())
            {
                BeamState state;
                state.cost = stateCost;
                state.pitches = sorted;
                state.lastStack = isStack ? sorted : std::vector<int>();
                state.history.push_back (sorted);
                next.push_back (std::move (state));
                continue;
            }

            for (const auto& previous : beam)
            {
                // A chord moves from the last chord, as the ear follows it over single notes between.
                const auto& from = isStack && ! previous.lastStack.empty() ? previous.lastStack : previous.pitches;
                const double motion = isStack ? 2.5 * keysMotionCost (from, sorted)
                                              : 0.5 * keysMotionCost (previous.pitches, sorted);

                BeamState state;
                state.cost = previous.cost + stateCost + motion;
                state.pitches = sorted;
                state.lastStack = isStack ? sorted : previous.lastStack;
                state.history = previous.history;
                state.history.push_back (sorted);
                next.push_back (std::move (state));
            }
        }

        if (next.empty())
        {
            skipGroup();
            continue;
        }

        std::stable_sort (next.begin(), next.end(),
                          [] (const BeamState& a, const BeamState& b) { return a.cost < b.cost; });

        if (next.size() > beamWidth)
            next.resize (beamWidth);

        beam = std::move (next);
    }

    if (beam.empty())
        return;

    const auto& history = beam.front().history;
    jassert (history.size() == ordered.size());

    for (std::size_t g = 0; g < ordered.size(); ++g)
    {
        auto indices = voiced[g];
        std::stable_sort (indices.begin(), indices.end(), [&notes] (std::size_t a, std::size_t b) {
            return notes[a].event->midi < notes[b].event->midi;
        });

        const auto* voicing = g < history.size() ? &history[g] : nullptr;
        std::set<int> struck;

        for (std::size_t v = 0; v < indices.size(); ++v)
        {
            const int pitch = voicing != nullptr && v < voicing->size()
                                  ? (*voicing)[v]
                                  : nearestChordTone (notes[indices[v]].event->midi, *ordered[g].chord, keysFloor);

            // Two voices on one pitch are one key: the second is left out, not struck twice.
            pitches[indices[v]] = struck.insert (pitch).second ? pitch : kDroppedPitch;
        }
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
        std::vector<int> lastStack;     // the last voicing of two or more notes
        std::vector<std::vector<int>> history;
    };

    std::vector<BeamState> beam;
    constexpr std::size_t beamWidth = 16;

    // One history entry per group, as in the keys: a group with no shape adds an empty one.
    const auto skipGroup = [&beam] {
        if (beam.empty())
            beam.emplace_back();

        for (auto& state : beam)
            state.history.emplace_back();
    };

    // A group's notes in string order, the order its shapes are built and read back in.
    const auto byString = [&notes] (std::vector<std::size_t> indices) {
        std::stable_sort (indices.begin(), indices.end(), [&notes] (std::size_t a, std::size_t b) {
            return notes[a].event->string < notes[b].event->string;
        });
        return indices;
    };

    for (const auto& group : ordered)
    {
        const auto& chord = *group.chord;

        if (group.noteIndices.empty() || group.noteIndices.size() > 6)
        {
            skipGroup();
            continue;
        }

        std::vector<int> chordPcs;

        for (const int interval : chord.intervals)
            chordPcs.push_back (wrapPc (chord.rootPc + interval));

        if (chordPcs.empty())
            chordPcs.push_back (wrapPc (chord.rootPc));

        std::vector<std::vector<int>> options;
        std::vector<int> openStrings;
        double sourceFretSum = 0.0;
        int sourceFretCount = 0;

        const auto indices = byString (group.noteIndices);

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

            const bool isStack = voicing.size() >= 2;

            if (beam.empty())
            {
                BeamState state;
                state.cost = stateCost;
                state.pitches = voicing;
                state.meanFret = meanFret;
                state.lastStack = isStack ? voicing : std::vector<int>();
                state.history.push_back (voicing);
                next.push_back (std::move (state));
                continue;
            }

            for (const auto& previous : beam)
            {
                // A chord moves from the last chord, over the single notes between.
                const auto& from = isStack && ! previous.lastStack.empty() ? previous.lastStack : previous.pitches;
                const double motion = keysMotionCost (from, voicing);

                BeamState state;
                state.cost = previous.cost + stateCost
                             + 0.4 * std::abs (meanFret - previous.meanFret)
                             + motion;
                state.pitches = voicing;
                state.meanFret = meanFret;
                state.lastStack = isStack ? voicing : previous.lastStack;
                state.history = previous.history;
                state.history.push_back (voicing);
                next.push_back (std::move (state));
            }
        }

        if (next.empty())
        {
            skipGroup();
            continue;
        }

        std::stable_sort (next.begin(), next.end(),
                          [] (const BeamState& a, const BeamState& b) { return a.cost < b.cost; });

        if (next.size() > beamWidth)
            next.resize (beamWidth);

        beam = std::move (next);
    }

    if (beam.empty())
        return;

    const auto& history = beam.front().history;

    jassert (history.size() == ordered.size());

    for (std::size_t g = 0; g < ordered.size(); ++g)
    {
        const auto indices = byString (ordered[g].noteIndices);
        const auto* voicing = g < history.size() ? &history[g] : nullptr;

        for (std::size_t v = 0; v < indices.size(); ++v)
            pitches[indices[v]] = voicing != nullptr && v < voicing->size()
                                      ? (*voicing)[v]
                                      : nearestChordTone (notes[indices[v]].event->midi, *ordered[g].chord, 40);
    }
}

//==============================================================================
/** Report 58 Q12: below E3, two notes of one chord under a fifth apart (other than a unison or an
    octave) turn to mud. In each chord (onsets within 0.06 beat, the audit's window) the higher note of
    such a pair is dropped until none is left; the lower one usually carries the root. */
void dropLowIntervalMud (std::vector<PlayerEvent>& events)
{
    constexpr int kLowLimit = 52;
    constexpr double kChordWindow = 0.06;

    std::vector<std::size_t> order;

    for (std::size_t i = 0; i < events.size(); ++i)
        if (events[i].kind == PlayerEvent::Kind::note)
            order.push_back (i);

    std::stable_sort (order.begin(), order.end(), [&events] (std::size_t a, std::size_t b) {
        return events[a].startBeats < events[b].startBeats;
    });

    std::vector<bool> drop (events.size(), false);

    for (std::size_t first = 0; first < order.size();)
    {
        std::size_t end = first + 1;

        while (end < order.size()
               && events[order[end]].startBeats - events[order[first]].startBeats <= kChordWindow)
            ++end;

        for (bool changed = true; changed;)
        {
            changed = false;
            std::vector<std::size_t> low;

            for (std::size_t k = first; k < end; ++k)
                if (! drop[order[k]] && events[order[k]].pitch < kLowLimit)
                    low.push_back (order[k]);

            std::sort (low.begin(), low.end(), [&events] (std::size_t a, std::size_t b) {
                return events[a].pitch < events[b].pitch;
            });

            for (std::size_t a = 0; a < low.size() && ! changed; ++a)
                for (std::size_t b = a + 1; b < low.size() && ! changed; ++b)
                {
                    const int gap = events[low[b]].pitch - events[low[a]].pitch;

                    if (gap > 0 && gap < 7)
                    {
                        drop[low[b]] = true;
                        changed = true;
                    }
                }
        }

        first = end;
    }

    std::vector<PlayerEvent> kept;
    kept.reserve (events.size());

    for (std::size_t i = 0; i < events.size(); ++i)
        if (! drop[i])
            kept.push_back (std::move (events[i]));

    events = std::move (kept);
}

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
                                                      const BandContext& context,
                                                      const std::vector<Phrase>* partners)
{
    std::vector<Placed> placed;

    if (pool.empty())
        return placed;

    // A drummer in a kick-locked genre leans to the grooves the genre's basses can lock to.
    std::map<const Phrase*, double> partnerFit;

    if (request.role == "drums" && partners != nullptr && ! partners->empty() && genreLocksToKick (request.genre))
        for (const auto& phrase : pool)
            partnerFit[&phrase] = bassFitForKicks (phrase, *partners);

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

        // Bass, keys and guitar run A A' B A. A drummer keeps the section's groove: A A A' A, with the
        // contrast left to the fills.
        const int letterIndex = drums ? (unitInSection % 4 == 2 ? 1 : 0) : unitInSection % 4;
        const auto seed = request.seed;
        const auto sectionKey = static_cast<std::uint32_t> (section + 1);

        const auto scoreGroove = [&] (const Phrase& phrase) {
            const auto fit = partnerFit.find (&phrase);

            return baseScore (phrase, request, context)
                   + kickLockBonus (phrase, request, context, unitStart, barsHere)
                   + steadinessCost (phrase, request)
                   - (fit != partnerFit.end() ? 2.0 * fit->second : 0.0);
        };

        if (letterIndex == 0 || letterIndex == 3)
        {
            if (sectionA == nullptr)
            {
                std::vector<std::pair<double, const Phrase*>> scored;

                for (const auto* phrase : grooves)
                    scored.emplace_back (scoreGroove (*phrase), phrase);

                const bool kickGenre = genreLocksToKick (request.genre) && (request.role == "bass" || request.role == "drums");
                sectionA = pickAmongBest (std::move (scored),
                                          kickGenre ? 2 : 4,
                                          seed, sectionKey, 0xA0u);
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

        if (! pitches.empty() && pitches[i] == kDroppedPitch)
            continue;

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

    dropLowIntervalMud (output);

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

    const auto plan = PhrasePlayer::plan (pool, drumRequest, context, &bank.phrases (drumRequest.genre, "bass"));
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
