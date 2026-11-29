#include "tests/SynthPlayerSelfTests.h"

#include "engine/SynthPlayerGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kantus::tests {

namespace {

ChordSpan makeChord (double start, double end, int root, std::vector<int> intervals, const char* symbol)
{
    ChordSpan c;
    c.startBeat = start;
    c.endBeat = end;
    c.rootPc = root;
    c.intervals = std::move (intervals);
    c.symbol = symbol;
    return c;
}

BandContext makeContext (double lengthBeats, std::vector<ChordSpan> chords)
{
    BandContext context;
    context.regionLengthBeats = lengthBeats;
    context.pocket.bpm = 110.0;
    context.pocket.beatsPerBar = 4;
    context.chords = std::move (chords);
    context.normalise();
    return context;
}

BandContext cMajorContext (double lengthBeats)
{
    return makeContext (lengthBeats, { makeChord (0.0, lengthBeats, 0, { 0, 4, 7 }, "C") });
}

std::vector<PlayerEvent> notesOf (const std::vector<PlayerEvent>& events)
{
    std::vector<PlayerEvent> result;

    for (const auto& e : events)
        if (e.isNote())
            result.push_back (e);

    return result;
}

int pitchClassOf (int value) noexcept
{
    return ((value % 12) + 12) % 12;
}

bool inScale (int pc, int root, bool minor)
{
    static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int naturalMinor[] = { 0, 2, 3, 5, 7, 8, 10 };
    const int relative = pitchClassOf (pc - root);

    for (int step : (minor ? naturalMinor : major))
        if (relative == step)
            return true;

    return false;
}

double meanVelocity (const std::vector<PlayerEvent>& notes, double from, double to)
{
    double sum = 0.0;
    int count = 0;

    for (const auto& e : notes)
        if (e.startBeats >= from - 0.06 && e.startBeats < to - 0.06) {
            sum += static_cast<double> (e.velocity);
            ++count;
        }

    return count > 0 ? sum / static_cast<double> (count) : 0.0;
}

bool tagged (const PlayerEvent& e, const char* marker)
{
    return e.articulation.contains (marker);
}

} // namespace

void runSynthPlayerSelfTests (const CheckFn& check)
{
    // C3-04: seven styles with names, descriptions, GM programs and notes.
    {
        const auto ids = SynthPlayerGenerator::styleIds();
        const auto context = cMajorContext (16.0);
        bool catalogue = ids.size() == 7;
        juce::String detail;

        for (const auto& id : ids) {
            auto request = SynthPlayerGenerator::defaultsForStyle (id);
            request.seed = 3;
            request.humanize = 0.0;
            const auto notes = notesOf (SynthPlayerGenerator::generate (request, context));
            const int gm = SynthPlayerGenerator::gmProgramForStyle (id);

            if (SynthPlayerGenerator::styleDisplayName (id).isEmpty()
                || SynthPlayerGenerator::styleDescription (id).isEmpty()
                || (gm != 0 && gm != 4 && gm != 38 && gm != 81 && gm != 89)
                || notes.size() < 4)
                catalogue = false;

            detail << id << " " << static_cast<int> (notes.size()) << " | ";
        }

        check ("SynthPlayer_Catalog: seven styles play over a major context (" + detail + ")", catalogue);
    }

    // Determinism by coordinates.
    {
        const auto context = cMajorContext (16.0);
        auto request = SynthPlayerGenerator::defaultsForStyle ("arpUp");
        request.seed = 7;
        const auto first = SynthPlayerGenerator::generate (request, context);
        const auto second = SynthPlayerGenerator::generate (request, context);
        auto other = request;
        other.seed = 8;

        check ("SynthPlayer_Deterministic: same coordinates, same hash",
               ! first.empty() && playerEventsHash (first) == playerEventsHash (second));
        check ("SynthPlayer_Deterministic: a different seed changes the phrase",
               ! first.empty()
                   && playerEventsHash (first)
                          != playerEventsHash (SynthPlayerGenerator::generate (other, context)));
    }

    // Chord and scale tone membership across 12 keys, major and minor.
    {
        bool membership = true;
        juce::String failure;
        int checkedNotes = 0;
        const auto ids = SynthPlayerGenerator::styleIds();

        for (int root = 0; root < 12; ++root)
            for (bool minor : { false, true }) {
                const int third = minor ? 3 : 4;
                auto context = makeContext (12.0, {
                    makeChord (0.0, 4.0, root, { 0, third, 7 }, "i"),
                    makeChord (4.0, 8.0, pitchClassOf (root + 5), { 0, third, 7 }, "iv"),
                    makeChord (8.0, 12.0, pitchClassOf (root + 7), { 0, third, 7 }, "v") });
                context.keyRootPc = root;
                context.keyIsMinor = minor;

                for (const auto& id : ids) {
                    auto request = SynthPlayerGenerator::defaultsForStyle (id);
                    request.seed = static_cast<juce::uint32> (root * 2 + (minor ? 1 : 0) + 1);
                    request.humanize = 0.0;
                    request.rhythmVariation = 0.0;
                    request.octaveVariation = 0.0;
                    request.melodyVariation = 0.0;
                    const auto notes = notesOf (SynthPlayerGenerator::generate (request, context));

                    for (const auto& e : notes) {
                        ++checkedNotes;
                        const auto& chord = context.chordAt (e.startBeats);
                        bool chordTone = false;

                        for (int pc : chord.pitchClasses())
                            if (pitchClassOf (e.pitch) == pc)
                                chordTone = true;

                        if (! chordTone && ! inScale (e.pitch, root, minor) && failure.isEmpty())
                            failure = id + " root " + juce::String (root) + " pc "
                                      + juce::String (pitchClassOf (e.pitch));
                        membership = membership && (chordTone || inScale (e.pitch, root, minor));
                    }
                }
            }

        check ("SynthPlayer_ChordAndScaleTones: every note is a chord or scale tone ("
                   + juce::String (checkedNotes) + " notes, " + failure + ")",
               membership && checkedNotes > 0);
    }

    // Gate lengths and legato.
    {
        const auto context = cMajorContext (16.0);
        auto request = SynthPlayerGenerator::defaultsForStyle ("arpUp");
        request.seed = 5;
        request.rate = 4;
        request.gate = 0.5;
        request.humanize = 0.0;
        const auto half = notesOf (SynthPlayerGenerator::generate (request, context));
        bool halfGate = ! half.empty();

        for (const auto& e : half)
            halfGate = halfGate && std::abs (e.lengthBeats - 0.125) <= 0.01;

        auto full = request;
        full.gate = 1.0;
        const auto fullNotes = notesOf (SynthPlayerGenerator::generate (full, context));
        bool fullGate = ! fullNotes.empty();

        for (const auto& e : fullNotes)
            fullGate = fullGate && std::abs (e.lengthBeats - 0.25) <= 0.01;

        auto legato = request;
        legato.legato = true;
        const auto legatoNotes = notesOf (SynthPlayerGenerator::generate (legato, context));
        bool legatoGate = ! legatoNotes.empty();

        for (const auto& e : legatoNotes)
            legatoGate = legatoGate && e.lengthBeats >= 0.24;

        check ("SynthPlayer_GateLengths: 16ths gate to the recipe fraction", halfGate);
        check ("SynthPlayer_GateLengths: a gate of one fills the step", fullGate);
        check ("SynthPlayer_GateLengths: legato fills the step", legatoGate);
    }

    // Variation rates within 0.05 over 200 bars.
    {
        std::vector<ChordSpan> progression;
        const int roots[4] = { 0, 7, 9, 5 };
        const char* symbols[4] = { "C", "G", "Am", "F" };
        const std::vector<int> intervals[4] = { { 0, 4, 7 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7 } };

        for (int bar = 0; bar < 200; ++bar) {
            const int slot = bar % 4;
            progression.push_back (makeChord (bar * 4.0, bar * 4.0 + 4.0, roots[slot], intervals[slot],
                                              symbols[slot]));
        }

        const auto context = makeContext (800.0, progression);
        auto request = SynthPlayerGenerator::defaultsForStyle ("arpUp");
        request.seed = 11;
        request.rate = 4;
        request.bars = 200;
        request.humanize = 0.0;
        request.rhythmVariation = 0.3;
        request.octaveVariation = 0.25;
        request.melodyVariation = 0.4;
        const auto notes = notesOf (SynthPlayerGenerator::generate (request, context));
        int rhythm = 0;
        int octave = 0;
        int melody = 0;

        for (const auto& e : notes) {
            if (tagged (e, "|R")) ++rhythm;
            if (tagged (e, "|O")) ++octave;
            if (tagged (e, "|M")) ++melody;
        }

        const double total = static_cast<double> (juce::jmax (1, static_cast<int> (notes.size())));
        const double rhythmRate = static_cast<double> (rhythm) / total;
        const double octaveRate = static_cast<double> (octave) / total;
        const double melodyRate = static_cast<double> (melody) / total;

        check ("SynthPlayer_VariationRates (" + juce::String (rhythmRate, 3) + ", "
                   + juce::String (octaveRate, 3) + ", " + juce::String (melodyRate, 3) + " over "
                   + juce::String (static_cast<int> (notes.size())) + " notes)",
               notes.size() > 2000 && std::abs (rhythmRate - 0.3) <= 0.05
                   && std::abs (octaveRate - 0.25) <= 0.05 && std::abs (melodyRate - 0.4) <= 0.05);
    }

    // PlayerLfo on a synth style.
    {
        const auto context = cMajorContext (16.0);
        auto request = SynthPlayerGenerator::defaultsForStyle ("pump");
        request.seed = 5;
        request.humanize = 0.0;
        const auto first = SynthPlayerGenerator::generate (request, context);
        const auto second = SynthPlayerGenerator::generate (request, context);
        std::vector<int> values;

        for (const auto& e : first)
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 74)
                values.push_back (e.value);

        bool thinned = true;

        for (std::size_t i = 1; i < values.size(); ++i)
            if (std::abs (values[i] - values[i - 1]) < 1)
                thinned = false;

        check ("SynthPlayer_Lfo: CC74 is written, thinned and deterministic",
               values.size() > 4 && thinned
                   && playerEventsToCanonicalText (first) == playerEventsToCanonicalText (second));
    }

    // Slides: a pitch bend ramp at the start of phrases.
    {
        const auto context = cMajorContext (16.0);
        auto request = SynthPlayerGenerator::defaultsForStyle ("arpUp");
        request.seed = 5;
        request.humanize = 0.0;
        request.slideTime = 0.1;
        const auto events = SynthPlayerGenerator::generate (request, context);
        int bends = 0;
        bool valuesOk = true;
        bool deterministic = ! events.empty()
                             && playerEventsToCanonicalText (events)
                                    == playerEventsToCanonicalText (SynthPlayerGenerator::generate (request, context));

        for (const auto& e : events)
            if (e.kind == PlayerEvent::Kind::pitchBend) {
                ++bends;
                valuesOk = valuesOk && e.value >= 0 && e.value <= 16383;
            }

        check ("SynthPlayer_Slides: pitch bends stay in range and are deterministic",
               bends > 0 && valuesOk && deterministic);
    }

    // BandDecisions: rest through fills, land, push, follow velocity, simplify, lay out.
    {
        const auto band = makeContext (16.0, { makeChord (0.0, 8.0, 0, { 0, 4, 7 }, "C"),
                                               makeChord (8.0, 16.0, 5, { 0, 4, 7 }, "F") });
        auto request = SynthPlayerGenerator::defaultsForStyle ("arpUp");
        request.seed = 21;
        request.bars = 4;
        request.humanize = 0.0;

        BandContext filled = band;
        filled.decisions.fillSpans.push_back ({ 4.0, 8.0 });
        const auto filledNotes = notesOf (SynthPlayerGenerator::generate (request, filled));
        bool rests = ! filledNotes.empty();
        bool landing = false;

        for (const auto& e : filledNotes) {
            if (e.startBeats > 4.05 && e.startBeats < 7.95)
                rests = false;

            if (e.articulation == "landing" && std::abs (e.startBeats - 8.0) <= 0.06)
                landing = true;
        }

        check ("SynthPlayer_RestsThroughFills: no note starts inside the fill span", rests);
        check ("SynthPlayer_RestsThroughFills: the landing chord sounds at the fill end", landing);

        BandContext pushed = band;
        SectionSpan verse;
        verse.name = "Verse";
        verse.role = SectionRole::verse;
        verse.startBeat = 0.0;
        verse.endBeat = 8.0;
        verse.energy = 0.4;
        SectionSpan chorus;
        chorus.name = "Chorus";
        chorus.role = SectionRole::chorus;
        chorus.startBeat = 8.0;
        chorus.endBeat = 16.0;
        chorus.energy = 0.9;
        pushed.sections = { verse, chorus };
        pushed.decisions.pushIntoSection = { false, true };
        const auto pushedNotes = notesOf (SynthPlayerGenerator::generate (request, pushed));
        bool pushAtEight = false;

        for (const auto& e : pushedNotes)
            if (e.articulation == "push" && std::abs (e.startBeats - 7.5) <= 0.06)
                pushAtEight = true;

        check ("SynthPlayer_PushesIntoSection: a push chord sounds an eighth early", pushAtEight);

        BandContext dynamic = band;
        dynamic.decisions.drumBarVelocity = { 72.0, 104.0, 88.0, 116.0 };
        const auto dynamicNotes = notesOf (SynthPlayerGenerator::generate (request, dynamic));
        bool velocityOk = true;

        for (int bar = 0; bar < 4; ++bar) {
            const double mean = meanVelocity (dynamicNotes, bar * 4.0, bar * 4.0 + 4.0);

            if (mean <= 0.0
                || std::abs (mean - dynamic.decisions.drumBarVelocity[static_cast<std::size_t> (bar)]) > 8.0)
                velocityOk = false;
        }

        check ("SynthPlayer_FollowsDrumBarVelocity: every bar mean is within 8", velocityOk);

        BandContext owned = band;
        owned.decisions.fillOwner = { FillOwner::drums, FillOwner::none, FillOwner::bass, FillOwner::none };
        const auto neutralNotes = notesOf (SynthPlayerGenerator::generate (request, band));
        const auto ownedNotes = notesOf (SynthPlayerGenerator::generate (request, owned));
        int neutralFirst = 0;
        int ownedFirst = 0;
        bool anchorsOnly = true;

        for (const auto& e : neutralNotes)
            if (e.startBeats >= -0.06 && e.startBeats < 3.94)
                ++neutralFirst;

        for (const auto& e : ownedNotes)
            if (e.startBeats >= -0.06 && e.startBeats < 3.94) {
                ++ownedFirst;

                const double halfBar = e.startBeats / 2.0;

                if (std::abs (halfBar - std::round (halfBar)) > 0.03)
                    anchorsOnly = false;
            }

        check ("SynthPlayer_SimplifiesWhenAnotherPlayerOwnsTheBar: fewer notes on half bar anchors",
               neutralFirst > ownedFirst && ownedFirst > 0 && anchorsOnly);

        BandContext laidOut = band;
        laidOut.decisions.layOut = { true, false, false, false };
        const auto laidOutNotes = notesOf (SynthPlayerGenerator::generate (request, laidOut));
        bool rested = true;

        for (const auto& e : laidOutNotes)
            if (e.startBeats >= -0.06 && e.startBeats < 4.0)
                rested = false;

        // N1: the synth never rests on the band layout (keys and synth play through intros and
        // breakdowns). The drums and the bass own the rests now, so a layOut bar keeps its notes.
        check ("SynthPlayer_KeepsPlayingThroughALayOutBar (N1: the synth never rests on the layout): a layOut bar has notes",
               ! rested && ! laidOutNotes.empty());
    }

    // No same pitch twice within 5 ms and nothing past the region end.
    {
        const auto context = cMajorContext (16.0);
        const double window = players::msToBeats (5.0, context.pocket.bpm);
        bool noDuplicates = true;
        bool inside = true;

        for (const auto& id : SynthPlayerGenerator::styleIds()) {
            auto request = SynthPlayerGenerator::defaultsForStyle (id);
            request.seed = 13;
            request.humanize = 0.5;
            const auto notes = notesOf (SynthPlayerGenerator::generate (request, context));

            for (std::size_t i = 0; i < notes.size(); ++i) {
                if (notes[i].startBeats >= context.regionLengthBeats - 1.0e-9
                    || notes[i].startBeats < -1.0e-9)
                    inside = false;

                for (std::size_t j = i + 1; j < notes.size(); ++j)
                    if (notes[i].pitch == notes[j].pitch
                        && std::abs (notes[i].startBeats - notes[j].startBeats) <= window)
                        noDuplicates = false;
            }
        }

        check ("SynthPlayer_NoPitchTwiceWithin5ms", noDuplicates);
        check ("SynthPlayer_StaysInsideTheRegion", inside);
    }
}

} // namespace kantus::tests
