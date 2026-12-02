#include "engine/SongEnding.h"

#include "engine/DrummerGenerator.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace kantus::songending {

namespace {

constexpr double kEps = 1.0e-6;
constexpr double kHalfBeat = 0.5;      // quarter beats, the BandContext unit
constexpr int kDrumChannel = 10;

// The drum generators emit GM pitches; the kit mapping happens when the events are written.
constexpr int kKick = 36;
constexpr int kRim = 37;
constexpr int kSnare = 38;
constexpr int kCrash = 49;
constexpr int kRide = 51;

int mod12 (int value) noexcept
{
    return ((value % 12) + 12) % 12;
}

/** The pitch of pitch class pc within six semitones below or five above reference. */
int nearestPitch (int pc, int reference) noexcept
{
    for (int offset = -6; offset <= 5; ++offset)
        if (mod12 (reference + offset) == pc)
            return reference + offset;

    return reference;
}

/** The highest pitch below above that has pitch class pc. */
int pitchBelow (int pc, int above) noexcept
{
    for (int p = above - 1; p >= above - 12; --p)
        if (mod12 (p) == pc)
            return p;

    return above - 1;
}

bool isCrash (int pitch) noexcept
{
    return pitch == 49 || pitch == 52 || pitch == 55 || pitch == 57;
}

PlayerEvent note (int pitch, double start, double length, int velocity, const char* articulation, int channel = 1)
{
    PlayerEvent e;
    e.kind = PlayerEvent::Kind::note;
    e.pitch = pitch;
    e.startBeats = start;
    e.lengthBeats = length;
    e.velocity = juce::jlimit (1, 127, velocity);
    e.channel = channel;
    e.articulation = articulation;
    return e;
}

PlayerEvent pedal (int value, double start)
{
    PlayerEvent e;
    e.kind = PlayerEvent::Kind::controller;
    e.pitch = 64;
    e.value = value;
    e.startBeats = start;
    e.lengthBeats = 0.0;
    e.articulation = "pedal";
    return e;
}

template <typename Predicate>
void removeWhere (std::vector<PlayerEvent>& events, Predicate predicate)
{
    events.erase (std::remove_if (events.begin(), events.end(), predicate), events.end());
}

/** Cuts every note that sounds across beat so it ends there. Controllers are left alone. With a
    positive minBeats, a note that the cut would leave shorter than that is removed instead (N6d): a
    stub that short cannot sound, and the writer stretches it to its 0.01 beat floor, so it played as
    a click just before the final bar (a pickup a few milliseconds early). */
void cutAt (std::vector<PlayerEvent>& events, double beat, double minBeats)
{
    removeWhere (events, [beat, minBeats] (const PlayerEvent& e) {
        return e.isNote() && e.startBeats < beat - kEps && e.endBeats() > beat + kEps
            && beat - e.startBeats < minBeats;
    });

    for (auto& e : events)
        if (e.isNote() && e.startBeats < beat - kEps && e.endBeats() > beat + kEps)
            e.lengthBeats = beat - e.startBeats;
}

/** The median pitch of the notes that start before beat, or fallback when there are none. */
int registerBefore (const std::vector<PlayerEvent>& events, double beat, int fallback)
{
    std::vector<int> pitches;
    for (const auto& e : events)
        if (e.isNote() && e.startBeats < beat - kEps)
            pitches.push_back (e.pitch);

    if (pitches.empty())
        return fallback;

    std::sort (pitches.begin(), pitches.end());
    return pitches[pitches.size() / 2];
}

struct Bars
{
    double bar = 4.0;           // one bar in quarter beats
    double finalStart = 0.0;    // region relative start of the final bar
    double previousStart = 0.0; // start of the bar before the final bar (may be negative)
    double pickupStart = 0.0;   // the last beat of the bar before the final bar
    double lastBeat = 1.0;      // one beat in quarter beats (the last beat of a bar, at most a bar)
    double length = 4.0;        // the region length
    bool hasPrevious = false;   // the region holds a bar before its final bar
    double minCutBeats = 0.0;   // the shortest note a cut may leave: 30 ms, the generators' own floor (N6d)
    double pulse = 1.0;         // one meter pulse in quarter beats (the denominator unit)
    std::vector<double> previousGroups; // N7A3: region relative group starts of the bar before the final bar
    bool oddMeter = false;              // N7A3: only an asymmetric meter takes the group pickup

    explicit Bars (const BandContext& context)
    {
        bar = context.beatsPerBar();
        length = context.regionLengthBeats;
        minCutBeats = players::msToBeats (30.0, context.pocket.bpm);
        pulse = context.pulseBeats();
        finalStart = length - bar;
        previousStart = finalStart - bar;
        hasPrevious = previousStart > -kEps;
        lastBeat = juce::jmin (1.0, bar);
        pickupStart = finalStart - lastBeat;

        oddMeter = context.isOddMeter();

        if (hasPrevious && oddMeter && context.numBars() >= 2)
            previousGroups = context.groupStartsInBar (context.numBars() - 2);
    }
};

/** N7A3: the style words that take a swung pickup, and the electronic words that take none. */
bool isSwungPickupStyle (const juce::String& style)
{
    const auto id = style.trim().toLowerCase();
    return id == "jazz" || id == "shuffle" || id == "blues" || id == "neworleans";
}

bool isElectronicPickupStyle (const juce::String& style)
{
    const auto id = style.trim().toLowerCase();
    return id == "electronic" || id == "idm" || id == "triphop" || DrummerGenerator::isElectronicStyle (style);
}

void endDrums (Family family, const juce::String& style, const Bars& bars, std::vector<PlayerEvent>& events)
{
    const bool jazzy = style == "jazz" || style == "bossa";

    if (family == Family::ballad) {
        // No crash in the last two bars.
        const double from = bars.hasPrevious ? bars.previousStart : bars.finalStart;
        removeWhere (events, [from] (const PlayerEvent& e) { return e.isNote() && isCrash (e.pitch) && e.startBeats >= from - kEps; });
    }

    if (bars.hasPrevious && family != Family::ballad) {
        // N7A3: an odd meter clears and fills its last group of the bar before, from that group's start.
        const bool oddPickup = bars.oddMeter && bars.previousGroups.size() >= 2;
        const double clearFrom = oddPickup ? bars.previousGroups.back() : bars.pickupStart;
        const bool electronic = isElectronicPickupStyle (style);
        const bool pop = family == Family::pop;
        const int quietest = pop ? 90 : 80;
        const int loudest = pop ? 112 : 104;

        cutAt (events, clearFrom, 0.0);
        removeWhere (events, [&bars, clearFrom] (const PlayerEvent& e) {
            return e.startBeats >= clearFrom - kEps && e.startBeats < bars.finalStart - kEps;
        });

        if (electronic) {
            // An electronic ending leaves the beat before the final hit empty.
        } else if (oddPickup) {
            // One snare on each pulse from the last group start to the bar line, rising evenly.
            std::vector<double> pulses;
            for (double t = clearFrom; t < bars.finalStart - kEps; t += bars.pulse)
                pulses.push_back (t);

            for (std::size_t k = 0; k < pulses.size(); ++k) {
                const int velocity = pulses.size() > 1
                    ? quietest + static_cast<int> (k) * (loudest - quietest) / static_cast<int> (pulses.size() - 1)
                    : quietest;
                events.push_back (note (kSnare, pulses[k], bars.pulse, velocity, "fill.pickup", kDrumChannel));
            }
        } else if (isSwungPickupStyle (style)) {
            // Swung styles fill the beat with its triplet eighths, which is where the swing lands.
            const bool jazzPickup = style.trim().equalsIgnoreCase ("jazz");
            const int base = jazzPickup ? 72 : 80;
            for (int k = 0; k < 3; ++k)
                events.push_back (note (kSnare, bars.pickupStart + k * bars.lastBeat / 3.0, bars.lastBeat / 3.0,
                                        base + 12 * k, "fill.pickup", kDrumChannel));
        } else if (family == Family::funk) {
            // A 16th pickup on "a" of beat 4, leading into the stinger.
            events.push_back (note (kSnare, bars.finalStart - 0.25, 0.25, 100, "fill.pickup", kDrumChannel));
        } else {
            // A short fill in the last beat of the bar before, rising into the final hit.
            for (int k = 0; k < 4; ++k)
                events.push_back (note (kSnare, bars.pickupStart + k * bars.lastBeat / 4.0, bars.lastBeat / 4.0,
                                        quietest + k * (loudest - quietest) / 3, "fill.pickup", kDrumChannel));
        }
    }

    switch (family) {
        case Family::pop:
            events.push_back (note (kKick, bars.finalStart, 0.5, 110, "ending", kDrumChannel));
            events.push_back (note (kCrash, bars.finalStart, 0.5, 115, "ending", kDrumChannel));
            break;

        case Family::funk:
            events.push_back (note (kKick, bars.finalStart, 0.15, 110, "ending", kDrumChannel));
            events.push_back (note (kSnare, bars.finalStart, 0.15, 110, "ending", kDrumChannel));
            events.push_back (note (kCrash, bars.finalStart, 0.15, 110, "ending.choke", kDrumChannel));
            break;

        case Family::ballad:
            events.push_back (note (kKick, bars.finalStart, 0.5, 58, "ending", kDrumChannel));
            events.push_back (note (kRim, bars.finalStart, 0.5, 62, "ending", kDrumChannel));
            break;

        case Family::generic:
            events.push_back (note (kKick, bars.finalStart, 0.5, jazzy ? 80 : 100, "ending", kDrumChannel));
            events.push_back (note (jazzy ? kRide : kCrash, bars.finalStart, 0.5, jazzy ? 104 : 108, "ending", kDrumChannel));
            break;
    }
}

void endBass (Family family, const ChordSpan& chord, const Bars& bars, std::vector<PlayerEvent>& events)
{
    const int reference = registerBefore (events, bars.finalStart, 48);
    const int rootPc = chord.rootPc;
    const int bassPc = chord.anchorPc();
    const double holdLength = bars.length - bars.finalStart;

    switch (family) {
        case Family::generic: {
            const int target = nearestPitch (bassPc, reference);

            if (bars.hasPrevious) {
                cutAt (events, bars.pickupStart, 0.0);
                removeWhere (events, [&bars] (const PlayerEvent& e) {
                    return e.startBeats >= bars.pickupStart - kEps && e.startBeats < bars.finalStart - kEps;
                });
                events.push_back (note (target - 1, bars.pickupStart, bars.lastBeat, 84, "approach"));
            }

            events.push_back (note (target, bars.finalStart, holdLength, 96, "ending"));
            break;
        }

        case Family::pop:
            // The low root rings to the bar end.
            events.push_back (note (nearestPitch (rootPc, 40), bars.finalStart, holdLength, 100, "ending"));
            break;

        case Family::funk: {
            // An octave pop on the stinger.
            const int root = nearestPitch (bassPc, reference);
            events.push_back (note (root, bars.finalStart, 0.15, 110, "ending.stinger"));
            events.push_back (note (root + 12, bars.finalStart, 0.15, 110, "ending.octave"));
            break;
        }

        case Family::ballad: {
            if (bars.hasPrevious) {
                // The walk 5 4 3 1 of the final chord fills the bar before, stepping down.
                cutAt (events, bars.previousStart, 0.0);
                removeWhere (events, [&bars] (const PlayerEvent& e) { return e.startBeats >= bars.previousStart - kEps; });

                const int thirdPc = rootPc + (chord.third() == 3 ? 3 : 4);
                const int fifth = nearestPitch (mod12 (rootPc + 7), reference);
                const int fourth = pitchBelow (mod12 (rootPc + 5), fifth);
                const int third = pitchBelow (mod12 (thirdPc), fourth);
                const int first = pitchBelow (mod12 (rootPc), third);
                const int walk[4] { fifth, fourth, third, first };
                const double step = bars.bar / 4.0;

                for (int i = 0; i < 4; ++i)
                    events.push_back (note (walk[i], bars.previousStart + i * step, step, 84, "walk"));

                const int hold = first - 12 >= 28 ? first - 12 : first;
                events.push_back (note (hold, bars.finalStart, holdLength, 92, "ending.hold"));
            } else {
                events.push_back (note (nearestPitch (rootPc, 40), bars.finalStart, holdLength, 92, "ending.hold"));
            }
            break;
        }
    }
}

void endKeys (Family family, const ChordSpan& chord, const BandContext& context, const Bars& bars,
              std::vector<PlayerEvent>& events)
{
    const int reference = registerBefore (events, bars.finalStart, 60);
    const int rootPc = chord.rootPc;
    const int third = chord.third() > 0 ? chord.third() : 4;
    const double holdLength = bars.length - bars.finalStart;
    const double bpm = context.pocket.bpm;

    switch (family) {
        case Family::generic: {
            const int root = nearestPitch (rootPc, reference);
            for (const int interval : chord.intervals)
                events.push_back (note (root + interval, bars.finalStart, holdLength, 90, "ending"));
            break;
        }

        case Family::pop: {
            // A wide tonic add9 rolled from the low root, held on the pedal to the bar end.
            const int low = nearestPitch (rootPc, 54);
            int tones[4] { low, low + 7, low + 12 + third, low + 14 };
            std::sort (std::begin (tones), std::end (tones));
            // Six milliseconds a note: the whole roll stays inside a twentieth of a beat at pop tempos.
            const double roll = players::msToBeats (6.0, bpm);

            events.push_back (pedal (127, bars.finalStart));
            for (int k = 0; k < 4; ++k) {
                const double start = bars.finalStart + k * roll;
                events.push_back (note (tones[k], start, bars.length - start, 88, "ending"));
            }
            if (bars.length - 0.05 > bars.finalStart)
                events.push_back (pedal (0, bars.length - 0.05));
            break;
        }

        case Family::funk: {
            // A stab of the third and the 9th.
            const int root = nearestPitch (rootPc, 60);
            events.push_back (note (root + (chord.third() > 0 ? third : 7), bars.finalStart, 0.15, 104, "ending.stab"));
            events.push_back (note (root + 14, bars.finalStart, 0.15, 104, "ending.stab"));
            break;
        }

        case Family::ballad: {
            // An ascending roll, 15 ms between notes, that ends on a maj9 bell in MIDI 74 to 81.
            const int maj9Pc = mod12 (rootPc + 2);
            int top = -1;
            for (int p = 74; p <= 81 && top < 0; ++p)
                if (mod12 (p) == maj9Pc)
                    top = p;
            if (top < 0)
                top = nearestPitch (maj9Pc, 78);

            const int low = nearestPitch (rootPc, 54);
            std::vector<int> pitches;
            for (const int interval : chord.intervals)
                if (low + interval < top)
                    pitches.push_back (low + interval);
            pitches.push_back (top);

            const double roll = players::msToBeats (15.0, bpm);
            for (std::size_t k = 0; k < pitches.size(); ++k) {
                const double start = bars.finalStart + static_cast<double> (k) * roll;
                const bool bell = k + 1 == pitches.size();
                events.push_back (note (pitches[k], start, bars.length - start, bell ? 96 : 84, bell ? "ending.bell" : "ending.roll"));
            }
            break;
        }
    }
}

void endSynth (const ChordSpan& chord, const Bars& bars, std::vector<PlayerEvent>& events)
{
    // A synth stops on beat 1: one stab of the final chord, then nothing.
    const int root = nearestPitch (chord.rootPc, registerBefore (events, bars.finalStart, 60));
    for (const int interval : chord.intervals)
        events.push_back (note (root + interval, bars.finalStart, 0.5, 96, "ending.stab"));
}

void endPercussion (const Bars& bars, std::vector<PlayerEvent>& events)
{
    // Final ensemble percussion punctuation on beat 1 of the last bar.
    events.push_back (note (60, bars.finalStart, 0.35, 102, "ending.accent", kDrumChannel));
    events.push_back (note (54, bars.finalStart, 0.35, 96, "ending.tambourine", kDrumChannel));
}

void endGuitar (const ChordSpan& chord, const BandContext& context, const Bars& bars, std::vector<PlayerEvent>& events)
{
    const double bpm = context.pocket.bpm > 0.0 ? context.pocket.bpm : 120.0;
    const int root = nearestPitch (chord.rootPc, registerBefore (events, bars.finalStart, 45));
    std::vector<int> pitches { root, root + chord.fifth(), root + 12 };
    if (chord.third() >= 0)
        pitches.push_back (root + 12 + chord.third());
    const double roll = players::msToBeats (16.0, bpm);
    const double dur = juce::jmax (0.5, bars.length - bars.finalStart);
    for (std::size_t k = 0; k < pitches.size(); ++k) {
        const double start = bars.finalStart + static_cast<double> (k) * roll;
        if (start < bars.length - kEps)
            events.push_back (note (pitches[k], start, bars.length - start, 92 - static_cast<int> (k * 3), "ending.strum"));
    }
    juce::ignoreUnused (dur);
}

void endStrings (const ChordSpan& chord, const Bars& bars, std::vector<PlayerEvent>& events)
{
    const int root = nearestPitch (chord.rootPc, 52);
    const int third = root + 12 + (chord.third() >= 0 ? chord.third() : 7);
    const int fifth = root + 7;
    const double dur = juce::jmax (0.5, bars.length - bars.finalStart);
    for (int p : { root, fifth, third, root + 24 })
        events.push_back (note (p, bars.finalStart, dur, 86, "ending.sustain"));
}

void endHorns (const ChordSpan& chord, const Bars& bars, std::vector<PlayerEvent>& events)
{
    const int root = juce::jlimit (46, 58, nearestPitch (chord.rootPc, 52));
    const int fifth = juce::jlimit (53, 66, root + chord.fifth());
    const int third = juce::jlimit (58, 74, root + 12 + (chord.third() >= 0 ? chord.third() : 4));
    const double dur = juce::jmin (0.75, juce::jmax (0.25, bars.length - bars.finalStart - 0.15));
    for (int p : { root, fifth, third })
        events.push_back (note (p, bars.finalStart, dur, 104, "ending.stab"));
}

/** Clears the final bar of this lane and writes its ending. */
void endSong (const juce::String& type, const juce::String& style, const BandContext& context,
              std::vector<PlayerEvent>& events)
{
    const Bars bars (context);
    const auto family = familyOf (type, style);
    const auto& chord = context.chordAt (bars.finalStart);

    // Whatever sounds into the final bar stops at its first beat, and the final bar is cleared. A drum
    // hit is an onset, so only a pitched note that the cut would leave too short to sound is dropped (N6d).
    cutAt (events, bars.finalStart, type == "drummer" ? 0.0 : bars.minCutBeats);
    removeWhere (events, [&bars] (const PlayerEvent& e) { return e.startBeats >= bars.finalStart - kEps; });

    if (type == "drummer")
        endDrums (family, style, bars, events);
    else if (type == "percussion")
        endPercussion (bars, events);
    else if (chord.noChord)
        return;
    else if (type == "bass")
        endBass (family, chord, bars, events);
    else if (type == "keys")
        endKeys (family, chord, context, bars, events);
    else if (type == "synth")
        endSynth (chord, bars, events);
    else if (type == "guitar")
        endGuitar (chord, context, bars, events);
    else if (type == "strings")
        endStrings (chord, bars, events);
    else if (type == "horns")
        endHorns (chord, bars, events);
}

} // namespace

Family familyOf (const juce::String& type, const juce::String& style)
{
    if (type == "drummer") {
        if (style == "pop") return Family::pop;
        if (style == "funk") return Family::funk;
        if (style == "ballad") return Family::ballad;
    } else if (type == "bass") {
        if (style == "popModern" || style == "turkishPop") return Family::pop;
        if (style == "funkSlap") return Family::funk;
        if (style == "balladSustain") return Family::ballad;
    } else if (type == "keys") {
        if (style == "blockChords" || style == "popStabs") return Family::pop;
        if (style == "rhodesGroove" || style == "funkClav") return Family::funk;
        if (style == "balladArpeggios" || style == "balladPiano") return Family::ballad;
    }

    return Family::generic;
}

std::vector<PlayerEvent> apply (const juce::String& type, const juce::String& style,
                                const BandContext& context, std::vector<PlayerEvent> events)
{
    const double length = context.regionLengthBeats;
    const double bar = context.beatsPerBar();

    if (context.holdsSongEnd && bar > 0.0 && length >= bar - kEps)
        endSong (type, style, context, events);

    // An arranged song region with no region after it on its track never starts a note in its last half beat.
    // Marker-less standalone loops keep playing all the way through the bar line.
    if (! context.regionHasFollower && (context.holdsSongEnd || ! context.sections.empty()))
        removeWhere (events, [length] (const PlayerEvent& e) {
            return e.isNote() && e.startBeats >= length - kHalfBeat - kEps && e.startBeats < length - kEps;
        });

    // Nothing sounds past the region end.
    removeWhere (events, [length] (const PlayerEvent& e) { return e.startBeats >= length - kEps; });
    for (auto& e : events)
        if (e.isNote() && e.endBeats() > length + kEps)
            e.lengthBeats = length - e.startBeats;

    return events;
}

} // namespace kantus::songending
