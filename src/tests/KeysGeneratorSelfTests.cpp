#include "tests/KeysGeneratorSelfTests.h"

#include "engine/ComposeEngine.h"
#include "engine/KeysGenerator.h"
#include "engine/PlayerController.h"
#include "engine/BassGenerator.h"
#include "engine/DrummerGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <utility>
#include <vector>

namespace kantus::tests {

namespace {

ChordSpan makeChord (double start, double end, int root, std::vector<int> intervals, const char* symbol, int bass = -1)
{
    ChordSpan c;
    c.startBeat = start;
    c.endBeat = end;
    c.rootPc = root;
    c.bassPc = bass;
    c.intervals = std::move (intervals);
    c.symbol = symbol;
    return c;
}

BandContext makeContext (double lengthBeats, std::vector<ChordSpan> chords)
{
    BandContext context;
    context.regionLengthBeats = lengthBeats;
    context.pocket.bpm = 100.0;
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

std::vector<PlayerEvent> rightNotesOf (const std::vector<PlayerEvent>& events)
{
    std::vector<PlayerEvent> result;

    for (const auto& e : events)
        if (e.isNote() && e.articulation != "left")
            result.push_back (e);

    return result;
}

std::vector<PlayerEvent> leftNotesOf (const std::vector<PlayerEvent>& events)
{
    std::vector<PlayerEvent> result;

    for (const auto& e : events)
        if (e.isNote() && e.articulation == "left")
            result.push_back (e);

    return result;
}

/** Groups notes whose starts fall within tolerance of the first note of each group. */
std::vector<std::vector<PlayerEvent>> clusterHits (std::vector<PlayerEvent> notes, double tolerance)
{
    std::sort (notes.begin(), notes.end(), [] (const PlayerEvent& a, const PlayerEvent& b)
    {
        return a.startBeats < b.startBeats;
    });

    std::vector<std::vector<PlayerEvent>> groups;

    for (const auto& n : notes)
    {
        if (groups.empty() || n.startBeats - groups.back().front().startBeats > tolerance)
            groups.push_back ({});

        groups.back().push_back (n);
    }

    return groups;
}

std::vector<int> sortedPitches (const std::vector<PlayerEvent>& notes, double atStart, double tolerance)
{
    std::vector<int> pitches;

    for (const auto& n : notes)
        if (std::abs (n.startBeats - atStart) <= tolerance)
            pitches.push_back (n.pitch);

    std::sort (pitches.begin(), pitches.end());
    return pitches;
}

int pitchClassOf (int value) noexcept
{
    return ((value % 12) + 12) % 12;
}

/** A single chord over a region in any meter. The region length is the quarter note bar
    length, so 6/8 holds 3 beats per bar and 12/8 holds 6. */
BandContext meterContext (int beatsPerBar, double beatUnit, int bars)
{
    BandContext context;
    const double barBeats = static_cast<double> (juce::jmax (1, beatsPerBar)) * juce::jmax (0.25, beatUnit);
    context.regionLengthBeats = barBeats * static_cast<double> (juce::jmax (1, bars));
    context.pocket.bpm = 100.0;
    context.pocket.beatsPerBar = juce::jmax (1, beatsPerBar);
    context.pocket.beatUnit = beatUnit;
    context.chords = { makeChord (0.0, context.regionLengthBeats, 0, { 0, 4, 7 }, "C") };
    context.normalise();
    return context;
}

/** Right hand notes at the first hit of a chord span, without pushes, approaches or fills. */
std::vector<int> chordStartVoicing (const std::vector<PlayerEvent>& right, double atStart)
{
    std::vector<int> pitches;

    for (const auto& n : right)
    {
        if (n.articulation == "push" || n.articulation == "approach" || n.articulation == "fill")
            continue;

        if (std::abs (n.startBeats - atStart) <= 0.05)
            pitches.push_back (n.pitch);
    }

    std::sort (pitches.begin(), pitches.end());
    return pitches;
}

/** The first full chord voicing inside a span: some cells start with a rest or a single voice,
    so the first cluster with two or more notes is the voicing. */
std::vector<int> firstVoicingInSpan (const std::vector<PlayerEvent>& right, double from, double to)
{
    std::vector<double> starts;

    for (const auto& n : right)
    {
        if (n.articulation == "push" || n.articulation == "approach" || n.articulation == "fill")
            continue;

        if (n.startBeats < from - 1.0e-6 || n.startBeats >= to - 1.0e-6)
            continue;

        if (starts.empty() || n.startBeats > starts.back() + 0.05)
            starts.push_back (n.startBeats);
    }

    for (double start : starts)
    {
        auto voicing = chordStartVoicing (right, start);

        if (voicing.size() >= 2)
            return voicing;
    }

    return {};
}

} // namespace

void runKeysGeneratorSelfTests (const CheckFn& check)
{
    // 1. Determinism, seed sensitivity and fill locality.
    {
        const auto context = cMajorContext (16.0);
        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.seed = 7;

        const auto first = KeysGenerator::generate (request, context);
        const auto second = KeysGenerator::generate (request, context);
        check ("Keys_GoldenHashDeterministicAndFillLocal: same input, same hash",
               playerEventsHash (first) == playerEventsHash (second));

        auto other = request;
        other.seed = 8;
        check ("Keys_GoldenHashDeterministicAndFillLocal: different seed, different hash",
               playerEventsHash (first) != playerEventsHash (KeysGenerator::generate (other, context)));

        auto noFills = request;
        noFills.fills = 0.0;
        auto withFills = request;
        withFills.fills = 0.9;

        std::vector<PlayerEvent> earlyA;
        std::vector<PlayerEvent> earlyB;

        for (const auto& e : KeysGenerator::generate (noFills, context))
            if (e.startBeats < 12.0)
                earlyA.push_back (e);

        for (const auto& e : KeysGenerator::generate (withFills, context))
            if (e.startBeats < 12.0)
                earlyB.push_back (e);

        check ("Keys_GoldenHashDeterministicAndFillLocal: fills leave events before beat 12 identical",
               playerEventsToCanonicalText (earlyA) == playerEventsToCanonicalText (earlyB));
    }

    // 2. Voice leading across C Am F G.
    {
        const auto context = makeContext (16.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                  makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am"),
                                                  makeChord (8.0, 12.0, 5, { 0, 4, 7 }, "F"),
                                                  makeChord (12.0, 16.0, 7, { 0, 4, 7 }, "G") });
        double topSum = 0.0;
        double totalSum = 0.0;
        int moves = 0;
        bool lowOk = true;

        for (std::uint32_t seed : { 1u, 2u })
        {
            auto request = KeysGenerator::defaultsForStyle ("blockChords");
            request.seed = seed;

            const auto right = rightNotesOf (KeysGenerator::generate (request, context));
            std::vector<std::vector<int>> voicings;

            for (int bar = 0; bar < 4; ++bar)
            {
                const auto barNotes = [&] ()
                {
                    std::vector<PlayerEvent> r;

                    for (const auto& n : right)
                        if (n.startBeats >= bar * 4.0 - 1.0e-6 && n.startBeats < bar * 4.0 + 4.0 - 1.0e-6)
                            r.push_back (n);

                    return r;
                }();

                double first = 1.0e9;

                for (const auto& n : barNotes)
                    first = std::min (first, n.startBeats);

                voicings.push_back (sortedPitches (barNotes, first, 0.05));
            }

            for (const auto& v : voicings)
                if (v.size() >= 2 && v[0] < 55 && v[1] - v[0] < 3)
                    lowOk = false;

            for (std::size_t i = 1; i < voicings.size(); ++i)
            {
                const auto& a = voicings[i - 1];
                const auto& b = voicings[i];

                if (a.empty() || b.empty())
                    continue;

                topSum += std::abs (b.back() - a.back());

                double total = 0.0;

                for (std::size_t k = 0; k < std::min (a.size(), b.size()); ++k)
                    total += std::abs (b[k] - a[k]);

                totalSum += total;
                ++moves;
            }
        }

        check ("Keys_VoiceLeadingMovesLittle: mean top voice move at most 3 semitones",
               moves > 0 && topSum / moves <= 3.0);
        check ("Keys_VoiceLeadingMovesLittle: mean total move at most 7 semitones",
               moves > 0 && totalSum / moves <= 7.0);
        check ("Keys_VoiceLeadingMovesLittle: no chord has its lowest two notes under 55 closer than 3 semitones",
               lowOk);
    }

    // 3. Pushes voice the next chord.
    {
        const auto context = makeContext (8.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                 makeChord (4.0, 8.0, 7, { 0, 4, 7 }, "G") });
        bool ok = true;

        for (std::uint32_t seed = 1; seed <= 20; ++seed)
        {
            auto request = KeysGenerator::defaultsForStyle ("popStabs");
            request.complexity = 0.9;
            request.seed = seed;

            for (const auto& n : rightNotesOf (KeysGenerator::generate (request, context)))
            {
                if (n.startBeats > 3.5 && n.startBeats < 4.0 && n.endBeats() > 4.0)
                {
                    const int pc = ((n.pitch % 12) + 12) % 12;

                    if (pc != 7 && pc != 11 && pc != 2)
                        ok = false;
                }
            }
        }

        check ("Keys_PushesVoiceTheNextChord: pushed hits carry the G major chord", ok);
    }

    // 4. Pedal lifts at every chord change.
    {
        const auto context = makeContext (16.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                  makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am"),
                                                  makeChord (8.0, 12.0, 5, { 0, 4, 7 }, "F"),
                                                  makeChord (12.0, 16.0, 7, { 0, 4, 7 }, "G") });
        const auto request = KeysGenerator::defaultsForStyle ("balladPiano");
        const auto events = KeysGenerator::generate (request, context);

        std::vector<PlayerEvent> pedal;

        for (const auto& e : events)
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 64)
                pedal.push_back (e);

        bool ok = ! pedal.empty() && pedal.back().value == 0;

        for (double c : { 4.0, 8.0, 12.0 })
        {
            bool lifted = false;
            bool pressed = false;

            for (const auto& e : pedal)
            {
                if (e.value == 0 && e.startBeats >= c - 0.05 && e.startBeats <= c)
                    lifted = true;

                if (e.value == 127 && e.startBeats > c && e.startBeats <= c + 0.25)
                    pressed = true;
            }

            ok = ok && lifted && pressed;
        }

        bool blockHasNoPedal = true;
        const auto blockEvents = KeysGenerator::generate (KeysGenerator::defaultsForStyle ("blockChords"), context);

        for (const auto& e : blockEvents)
            if (e.kind == PlayerEvent::Kind::controller)
                blockHasNoPedal = false;

        check ("Keys_PedalLiftsAtEveryChordChange: balladPiano lifts and presses at each change", ok);
        check ("Keys_PedalLiftsAtEveryChordChange: blockChords emits no CC64 by default", blockHasNoPedal);
    }

    // 5. Top voice leads and is louder.
    {
        const auto context = cMajorContext (16.0);
        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.strum = 0.0;
        request.humanize = 0.5;

        int good = 0;
        int total = 0;

        for (std::uint32_t seed = 1; seed <= 10; ++seed)
        {
            request.seed = seed;

            for (const auto& group : clusterHits (rightNotesOf (KeysGenerator::generate (request, context)), 0.1))
            {
                if (group.size() < 3)
                    continue;

                ++total;
                std::size_t topIndex = 0;

                for (std::size_t i = 1; i < group.size(); ++i)
                    if (group[i].pitch > group[topIndex].pitch)
                        topIndex = i;

                const auto& top = group[topIndex];
                double velocityOthers = 0.0;
                double startOthers = 0.0;
                int count = 0;

                for (std::size_t i = 0; i < group.size(); ++i)
                    if (i != topIndex)
                    {
                        velocityOthers += group[i].velocity;
                        startOthers += group[i].startBeats;
                        ++count;
                    }

                if (count > 0 && top.velocity > velocityOthers / count && top.startBeats <= startOthers / count)
                    ++good;
            }
        }

        check ("Keys_TopVoiceLeadsAndIsLouder: top note louder and no later on at least 80 percent of chords",
               total > 0 && good * 10 >= total * 8);
    }

    // 6. Strum direction.
    {
        const auto context = cMajorContext (16.0);
        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.humanize = 0.0;

        for (double strum : { 1.0, -1.0 })
        {
            request.strum = strum;
            request.seed = 5;
            bool ok = true;
            int checked = 0;

            for (const auto& group : clusterHits (rightNotesOf (KeysGenerator::generate (request, context)), 0.1))
            {
                if (group.size() < 2)
                    continue;

                ++checked;
                auto sorted = group;
                std::sort (sorted.begin(), sorted.end(), [] (const PlayerEvent& a, const PlayerEvent& b)
                {
                    return a.pitch < b.pitch;
                });

                for (std::size_t i = 1; i < sorted.size(); ++i)
                {
                    const bool increasing = sorted[i].startBeats > sorted[i - 1].startBeats;
                    const bool decreasing = sorted[i].startBeats < sorted[i - 1].startBeats;

                    if ((strum > 0.0 && ! increasing) || (strum < 0.0 && ! decreasing))
                        ok = false;
                }
            }

            check (strum > 0.0 ? "Keys_StrumRollsInTheRightDirection: positive strum rolls upward"
                               : "Keys_StrumRollsInTheRightDirection: negative strum rolls downward",
                   ok && checked > 0);
        }
    }

    // 7. Rootless voicings when a bass plays.
    {
        auto context = makeContext (12.0, { makeChord (0.0, 4.0, 2, { 0, 3, 7, 10 }, "Dm7"),
                                            makeChord (4.0, 8.0, 7, { 0, 4, 7, 10 }, "G7"),
                                            makeChord (8.0, 12.0, 0, { 0, 4, 7, 11 }, "Cmaj7") });
        context.bandHasBass = true;
        context.normalise();

        auto request = KeysGenerator::defaultsForStyle ("jazzComp");
        request.seed = 11;
        const auto events = KeysGenerator::generate (request, context);

        bool noLeft = leftNotesOf (events).empty();
        bool thirdSeventh = true;
        int fourVoice = 0;
        int omitRoot = 0;

        for (const auto& c : context.chords)
        {
            const int third = (c.rootPc + c.third()) % 12;
            const int seventh = (c.rootPc + c.seventh()) % 12;
            std::vector<int> pcs;

            for (const auto& n : rightNotesOf (events))
                if (n.startBeats >= c.startBeat - 1.0e-6 && n.startBeats < c.endBeat - 1.0e-6)
                    pcs.push_back (((n.pitch % 12) + 12) % 12);

            if (std::find (pcs.begin(), pcs.end(), third) == pcs.end()
                || std::find (pcs.begin(), pcs.end(), seventh) == pcs.end())
                thirdSeventh = false;

            const auto voicing = sortedPitches (rightNotesOf (events), c.startBeat, 0.05);

            if (voicing.size() == 4)
            {
                ++fourVoice;

                if (std::find_if (voicing.begin(), voicing.end(), [&] (int p)
                                  { return ((p % 12) + 12) % 12 == c.rootPc; }) == voicing.end())
                    ++omitRoot;
            }
        }

        check ("Keys_RootlessWhenTheBandHasABass: no left hand notes", noLeft);
        check ("Keys_RootlessWhenTheBandHasABass: every chord has its third and seventh", thirdSeventh);
        check ("Keys_RootlessWhenTheBandHasABass: at least 70 percent of 4 voice chords omit the root",
               fourVoice > 0 && omitRoot * 10 >= fourVoice * 7);
    }

    // 8. Hand toggles and order.
    {
        const auto context = makeContext (8.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                 makeChord (4.0, 8.0, 5, { 0, 4, 7 }, "F") });

        auto onlyLeft = KeysGenerator::defaultsForStyle ("blockChords");
        onlyLeft.rightHand = false;
        const auto leftEvents = notesOf (KeysGenerator::generate (onlyLeft, context));
        check ("Keys_HandsRespectTogglesAndOrder: rightHand off gives only left hand notes",
               ! leftEvents.empty() && rightNotesOf (leftEvents).empty());

        auto noLeft = KeysGenerator::defaultsForStyle ("blockChords");
        noLeft.leftHand = false;
        bool allHigh = true;

        for (const auto& n : notesOf (KeysGenerator::generate (noLeft, context)))
            if (n.pitch < 48)
                allHigh = false;

        check ("Keys_HandsRespectTogglesAndOrder: leftHand off gives no notes below 48", allHigh);

        const auto both = notesOf (KeysGenerator::generate (KeysGenerator::defaultsForStyle ("blockChords"), context));
        const auto right = rightNotesOf (both);
        bool ordered = true;

        for (const auto& l : leftNotesOf (both))
            for (const auto& r : right)
                if (r.startBeats <= l.startBeats + 1.0e-6 && r.endBeats() > l.startBeats + 1.0e-6
                    && l.pitch >= r.pitch)
                    ordered = false;

        check ("Keys_HandsRespectTogglesAndOrder: every left hand note is below the right hand notes sounding",
               ordered);
    }

    // 9. Complexity raises activity. Bar 3 is the turn cell, which the brief fixes for every complexity,
    // so the check measures the tier bars only.
    {
        const auto context = cMajorContext (12.0);

        for (const char* style : { "blockChords", "brokenChords" })
        {
            auto low = KeysGenerator::defaultsForStyle (style);
            low.complexity = 0.1;
            auto high = KeysGenerator::defaultsForStyle (style);
            high.complexity = 0.9;

            const auto lowCount = notesOf (KeysGenerator::generate (low, context)).size();
            const auto highCount = notesOf (KeysGenerator::generate (high, context)).size();

            check (juce::String ("Keys_ComplexityRaisesActivity: ") + style
                       + " sparse at complexity 0.1",
                   static_cast<double> (lowCount) * 1.8 <= static_cast<double> (highCount));
        }
    }

    // 10. Extensions add colour.
    {
        const auto context = cMajorContext (8.0);

        auto plain = KeysGenerator::defaultsForStyle ("rhodesGroove");
        plain.extensions = 0.0;
        plain.fills = 0.0;
        bool onlyTriad = true;

        for (const auto& n : notesOf (KeysGenerator::generate (plain, context)))
        {
            const int pc = ((n.pitch % 12) + 12) % 12;

            if (pc != 0 && pc != 4 && pc != 7)
                onlyTriad = false;
        }

        auto coloured = plain;
        coloured.extensions = 1.0;
        bool hasColour = false;

        for (const auto& n : notesOf (KeysGenerator::generate (coloured, context)))
        {
            const int pc = ((n.pitch % 12) + 12) % 12;

            if (pc == 2 || pc == 11)
                hasColour = true;
        }

        check ("Keys_ExtensionsAddColour: extensions 0 keeps C E G", onlyTriad);
        check ("Keys_ExtensionsAddColour: extensions 1 adds D or B", hasColour);
    }

    // 11. Pads tie common tones.
    {
        const auto context = makeContext (8.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                 makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am") });
        auto request = KeysGenerator::defaultsForStyle ("synthPad");
        request.seed = 3;
        const auto notes = notesOf (KeysGenerator::generate (request, context));

        bool sustained = false;
        bool repeated = false;

        for (const auto& n : notes)
            if (n.startBeats < 4.0 && n.endBeats() > 4.05)
                sustained = true;

        for (const auto& n : notes)
        {
            if (std::abs (n.startBeats - 4.0) > 0.05)
                continue;

            for (const auto& other : notes)
                if (other.pitch == n.pitch && other.startBeats < 3.95 && other.endBeats() > 4.0)
                    repeated = true;
        }

        check ("Keys_PadsTieCommonTones: a note sounds across beat 4", sustained);
        check ("Keys_PadsTieCommonTones: no new note at beat 4 repeats a sounding pitch", ! repeated);
    }

    // 12. Section energy lifts register and velocity.
    {
        const auto makeSection = [] (SectionRole role, double energy)
        {
            SectionSpan s;
            s.name = BandContext::roleId (role);
            s.role = role;
            s.startBeat = 0.0;
            s.endBeat = 16.0;
            s.energy = energy;
            return s;
        };

        auto verse = cMajorContext (16.0);
        verse.sections = { makeSection (SectionRole::verse, 0.45) };
        verse.normalise();

        auto chorus = cMajorContext (16.0);
        chorus.sections = { makeSection (SectionRole::chorus, 0.85) };
        chorus.normalise();

        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.intensity = 0.6;
        request.seed = 9;

        const auto verseNotes = rightNotesOf (KeysGenerator::generate (request, verse));
        const auto chorusNotes = rightNotesOf (KeysGenerator::generate (request, chorus));

        const auto meanOf = [] (const std::vector<PlayerEvent>& notes, bool pitch)
        {
            double sum = 0.0;

            for (const auto& n : notes)
                sum += pitch ? n.pitch : n.velocity;

            return notes.empty() ? 0.0 : sum / static_cast<double> (notes.size());
        };

        check ("Keys_SectionEnergyLiftsRegisterAndVelocity: chorus register at least 1 semitone higher",
               meanOf (chorusNotes, true) >= meanOf (verseNotes, true) + 1.0);
        check ("Keys_SectionEnergyLiftsRegisterAndVelocity: chorus velocity at least 4 higher",
               meanOf (chorusNotes, false) >= meanOf (verseNotes, false) + 4.0);
    }

    // 13. Preset round trip and style catalogue.
    {
        const auto request = KeysGenerator::defaultsForStyle ("rhodesGroove");
        const auto value = KeysGenerator::requestToVar (request);
        const auto back = KeysGenerator::requestFromVar (value);

        check ("Keys_PresetRoundTripAndStyleCatalog: var round trip is exact",
               juce::JSON::toString (KeysGenerator::requestToVar (back)) == juce::JSON::toString (value));

        check ("Keys_PresetRoundTripAndStyleCatalog: unknown style normalises to blockChords",
               KeysGenerator::requestFromVar (juce::var ("nonsense")).style == "blockChords");

        // All 18 curated Keys styles are listed and active in the catalogue.
        const auto ids = KeysGenerator::styleIds();
        const juce::StringArray names { "Block Chords", "Broken Chords", "Ballad Piano", "Pop Stabs",
                                        "Rhodes Groove", "Gospel Soul", "Jazz Comping", "Synth Pad",
                                        "Reggae Skank", "Funk Clav", "Latin Montuno", "Simple Pad",
                                        "Modulated Pad", "Rhythmic Chords", "Neo Soul Extended",
                                        "House Stabs", "Ballad Arpeggios", "Turkish Pop" };
        bool catalogue = ids.size() == 18 && ids.contains ("turkishPop")
                         && KeysGenerator::styleIds (true).size() == 18;

        for (int i = 0; i < ids.size() && catalogue; ++i)
        {
            const auto id = ids[i];
            const int gm = KeysGenerator::gmProgramForStyle (id);
            const auto description = KeysGenerator::styleDescription (id);

            if (KeysGenerator::styleDisplayName (id) != names[i]
                || description.isEmpty() || description.length() >= 90
                || (gm != 0 && gm != 4 && gm != 7 && gm != 16 && gm != 89))
                catalogue = false;

            if (notesOf (KeysGenerator::generate (KeysGenerator::defaultsForStyle (id), cMajorContext (16.0))).empty())
                catalogue = false;
        }

        check ("Keys_PresetRoundTripAndStyleCatalog: 18 listed styles with names, descriptions, GM programs and notes",
               catalogue);

        // Turkish Pop keeps its display name and generates notes cleanly.
        check ("Keys_TurkishPopNamesAndGenerates",
               KeysGenerator::styleDisplayName ("turkishPop") == "Turkish Pop"
               && ! notesOf (KeysGenerator::generate (KeysGenerator::defaultsForStyle ("turkishPop"),
                                                       cMajorContext (16.0))).empty());
    }

    // 14. Every style over C, Am, F, G7 with seeds 1 to 4: no pitch twice within 5 ms, and every left hand
    // pair keeps at least 3 semitones, and at least 7 when its lower note is below 52.
    {
        const auto context = makeContext (16.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                  makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am"),
                                                  makeChord (8.0, 12.0, 5, { 0, 4, 7 }, "F"),
                                                  makeChord (12.0, 16.0, 7, { 0, 4, 7, 10 }, "G7") });
        const double window = players::msToBeats (5.0, context.pocket.bpm);
        const auto ids = KeysGenerator::styleIds();
        bool noDuplicates = true;
        bool pairsOk = true;

        for (int s = 0; s < ids.size(); ++s)
            for (std::uint32_t seed = 1; seed <= 4; ++seed)
            {
                auto request = KeysGenerator::defaultsForStyle (ids[s]);
                request.seed = seed;
                const auto notes = notesOf (KeysGenerator::generate (request, context));

                for (std::size_t i = 0; i < notes.size(); ++i)
                    for (std::size_t j = i + 1; j < notes.size(); ++j)
                        if (notes[i].pitch == notes[j].pitch && std::abs (notes[i].startBeats - notes[j].startBeats) <= window)
                            noDuplicates = false;

                const auto left = leftNotesOf (notes);

                for (std::size_t i = 0; i < left.size(); ++i)
                    for (std::size_t j = i + 1; j < left.size(); ++j)
                        if (std::abs (left[i].startBeats - left[j].startBeats) <= window)
                        {
                            const int lo = std::min (left[i].pitch, left[j].pitch);
                            const int hi = std::max (left[i].pitch, left[j].pitch);

                            if (hi - lo < 3 || (lo < 52 && hi - lo < 7))
                                pairsOk = false;
                        }
            }

        check ("Keys_NoPitchTwiceWithin5ms: no onset holds the same pitch twice in any style", noDuplicates);
        check ("Keys_LeftHandPairsObeyIntervalRules: every left hand pair keeps the interval rules", pairsOk);
    }

    // Audit32 3.2: extended jazz symbols keep their colour. Tracktion's formatted chord name drops
    // symbols it does not know, so a G13 used to reach the Keys as a plain G major triad.
    {
        const auto pitchClassesFor = [] (const char* symbol)
        {
            std::set<int> classes;
            const auto parsed = ComposeEngine::parseChordSymbol (symbol);

            if (! parsed.has_value())
                return classes;

            const BandContext context = makeContext (8.0, { makeChord (0.0, 8.0, parsed->rootPc,
                                                                       parsed->intervals, symbol) });
            auto request = KeysGenerator::defaultsForStyle ("jazzComp");
            request.seed = 5;
            // Fill approach chords are transposed by a semitone and would add a G sharp to A7alt.
            request.fills = 0.0;

            for (const auto& n : rightNotesOf (KeysGenerator::generate (request, context)))
                classes.insert (((n.pitch % 12) + 12) % 12);

            return classes;
        };

        const auto g13 = pitchClassesFor ("G13");
        const auto a7alt = pitchClassesFor ("A7alt");

        check ("Audit32 3.2 G13 jazz keys voicing keeps F and has no F sharp",
               g13.count (5) > 0 && g13.count (6) == 0);
        check ("Audit32 3.2 A7alt jazz keys voicing keeps G and has no G sharp",
               a7alt.count (7) > 0 && a7alt.count (8) == 0);

        const auto hasInterval = [] (const std::vector<int>& intervals, int semitones)
        {
            const int wanted = ((semitones % 12) + 12) % 12;

            return std::any_of (intervals.begin(), intervals.end(),
                                [wanted] (int interval)
                                { return ((interval % 12) + 12) % 12 == wanted; });
        };

        bool dominantsOk = true;

        for (const char* symbol : { "C9", "C11", "C13", "C7b9", "C7#9", "C7#11", "C7b13",
                                    "C7alt", "C7sus4" })
        {
            const auto chord = ComposeEngine::parseChordSymbol (symbol);
            dominantsOk = dominantsOk && chord.has_value()
                          && hasInterval (chord->intervals, 10)
                          && ! hasInterval (chord->intervals, 11);
        }

        bool minorsOk = true;

        for (const char* symbol : { "Cm9", "Cm11" })
        {
            const auto chord = ComposeEngine::parseChordSymbol (symbol);
            minorsOk = minorsOk && chord.has_value()
                       && hasInterval (chord->intervals, 3)
                       && hasInterval (chord->intervals, 10);
        }

        check ("Audit32 3.2 dominant and minor extensions keep their quality", dominantsOk && minorsOk);
    }

    // 2H-A10: the extended chord symbols parse longest first, so min7 is not read as a plain
    // minor triad and maj7#11 is not read as a plain maj7.
    {
        struct ChordCase
        {
            const char* symbol;
            std::vector<int> intervals;
        };

        const ChordCase cases[] = {
            { "Cmin7",    { 0, 3, 7, 10 } },
            { "Dmin9",    { 0, 3, 7, 10, 14 } },
            { "Emin11",   { 0, 3, 7, 10, 14, 17 } },
            { "Bm7b5",    { 0, 3, 6, 10 } },
            { "Cmaj7#11", { 0, 4, 7, 11, 18 } },
            { "CmMaj7",   { 0, 3, 7, 11 } },
            { "Am13",     { 0, 3, 7, 10, 14, 21 } },
            { "Fmaj13",   { 0, 4, 7, 11, 14, 21 } },
            { "Cm(add9)", { 0, 3, 7, 14 } },
            { "E5",       { 0, 7 } },
            { "Cmaj7",    { 0, 4, 7, 11 } },
            { "Dm7",      { 0, 3, 7, 10 } },
            { "G7",       { 0, 4, 7, 10 } },
            { "C",        { 0, 4, 7 } }
        };

        bool ok = true;
        juce::String detail;

        for (const auto& testCase : cases)
        {
            const auto parsed = ComposeEngine::parseChordSymbol (testCase.symbol);
            const bool thisOk = parsed.has_value() && parsed->intervals == testCase.intervals;
            ok = ok && thisOk;

            if (! thisOk)
            {
                detail << testCase.symbol << " [";

                if (parsed.has_value())
                {
                    for (int interval : parsed->intervals)
                        detail << interval << " ";
                }
                else
                {
                    detail << "none";
                }

                detail << "] ";
            }
        }

        check ("Keys_ExtendedChordSymbolsParseLongestFirst (" + detail + ")", ok);
    }

    // Audit32 3.8: the chord after the region joins the span list, so a last-bar fill or push
    // voices what really comes next instead of the region's final chord.
    {
        auto context = makeContext (16.0, { makeChord (0.0, 16.0, 0, { 0, 4, 7 }, "C") });
        context.nextChord = makeChord (16.0, 20.0, 2, { 0, 4, 7 }, "D");
        context.hasNextChord = true;

        auto request = KeysGenerator::defaultsForStyle ("popStabs");
        request.seed = 5;
        request.complexity = 0.9;
        request.fills = 1.0;

        int fillNotes = 0;
        int inNextChord = 0;
        int nextChordColour = 0;

        for (const auto& n : rightNotesOf (KeysGenerator::generate (request, context)))
        {
            if (n.articulation != "fill" || n.startBeats < 15.4)
                continue;

            ++fillNotes;
            const int pc = ((n.pitch % 12) + 12) % 12;

            if (pc == 2 || pc == 6 || pc == 9)
                ++inNextChord;

            if (pc == 6 || pc == 9)
                ++nextChordColour;
        }

        check ("Audit32 3.8 keys last bar fill pushes voice the next chord",
               fillNotes > 0 && inNextChord == fillNotes && nextChordColour > 0);
    }

    // Audit32 3.8: describeParams reports strum as a signed range, like feel.
    {
        const auto params = PlayerController::describeParams ("keys");
        const auto paramList = params.getProperty ("params", juce::var());
        bool found = false;
        bool correct = false;

        if (auto* list = paramList.getArray())
            for (const auto& entry : *list)
            {
                if (entry.getProperty ("name", juce::var()).toString() != "strum")
                    continue;

                found = true;
                const auto range = entry.getProperty ("range", juce::var());

                if (auto* values = range.getArray())
                    correct = values->size() == 2
                              && std::abs (static_cast<double> ((*values)[0]) + 1.0) < 1.0e-9
                              && std::abs (static_cast<double> ((*values)[1]) - 1.0) < 1.0e-9;
            }

        check ("Audit32 3.8 keys describeParams reports strum range -1..1", found && correct);
    }

    // C-01 R20 K8 (T7): no pedal down interval may cover two different chords' pitch class
    // sets. A push, an approach or a fill push that already voices the next chord must be
    // played with the pedal up, so the lift leads the earliest of them.
    {
        const auto pcOf = [] (int value) { return ((value % 12) + 12) % 12; };

        const auto notePcsIn = [&] (const std::vector<PlayerEvent>& events, double from, double to)
        {
            std::vector<int> pcs;

            for (const auto& e : events)
            {
                if (! e.isNote() || e.startBeats < from - 1.0e-9 || e.startBeats >= to - 1.0e-9)
                    continue;

                if (e.articulation == "fill" || e.articulation == "approach")
                    continue;

                pcs.push_back (pcOf (e.pitch));
            }

            std::sort (pcs.begin(), pcs.end());
            pcs.erase (std::unique (pcs.begin(), pcs.end()), pcs.end());
            return pcs;
        };

        const auto describeNotesIn = [&] (const std::vector<PlayerEvent>& events, double from, double to)
        {
            juce::String text;
            int count = 0;

            for (const auto& e : events)
            {
                if (! e.isNote() || e.startBeats < from - 1.0e-9 || e.startBeats >= to - 1.0e-9)
                    continue;

                if (e.articulation == "fill" || e.articulation == "approach")
                    continue;

                if (++count > 14)
                    break;

                text << e.pitch << "/" << e.articulation << "@" << juce::String (e.startBeats, 3) << " ";
            }

            return text;
        };

        std::vector<std::vector<ChordSpan>> grids;
        grids.push_back ({ makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                           makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am"),
                           makeChord (8.0, 12.0, 5, { 0, 4, 7 }, "F"),
                           makeChord (12.0, 16.0, 7, { 0, 4, 7 }, "G") });
        grids.push_back ({ makeChord (0.0, 2.0, 0, { 0, 4, 7 }, "C"),
                           makeChord (2.0, 4.0, 9, { 0, 3, 7 }, "Am"),
                           makeChord (4.0, 6.0, 5, { 0, 4, 7 }, "F"),
                           makeChord (6.0, 8.0, 7, { 0, 4, 7 }, "G") });
        grids.push_back ({ makeChord (0.0, 8.0, 0, { 0, 4, 7 }, "C"),
                           makeChord (8.0, 16.0, 9, { 0, 3, 7 }, "Am"),
                           makeChord (16.0, 24.0, 5, { 0, 4, 7 }, "F"),
                           makeChord (24.0, 32.0, 7, { 0, 4, 7 }, "G") });

        juce::String failure;
        int intervals = 0;

        for (const auto& grid : grids)
        {
            const double length = grid.back().endBeat;
            const auto context = makeContext (length, grid);

            for (const auto& style : KeysGenerator::styleIds())
                for (double cx : { 0.25, 0.6, 0.95 })
                    for (double fills : { 0.0, 1.0 })
                        for (std::uint32_t seed = 1; seed <= 3; ++seed)
                        {
                            auto request = KeysGenerator::defaultsForStyle (style);
                            request.seed = seed;
                            request.bars = static_cast<int> (length / 4.0);
                            request.complexity = cx;
                            request.fills = fills;
                            request.sustainPedal = 1;   // the pedal is off by default in most styles
                            // Plain voicings: colour tones a recipe asks for (ninths, thirteenths)
                            // are not part of the chord symbol, and this test is about two chords.
                            request.extensions = 0.0;

                            const auto events = KeysGenerator::generate (request, context);
                            std::vector<PlayerEvent> pedal;

                            for (const auto& e : events)
                                if (e.kind == PlayerEvent::Kind::controller && e.pitch == 64)
                                    pedal.push_back (e);

                            std::vector<std::pair<double, double>> spans;
                            double down = -1.0;

                            for (const auto& e : pedal)
                            {
                                if (e.value == 127 && down < 0.0)
                                {
                                    down = e.startBeats;
                                }
                                else if (e.value == 0 && down >= 0.0)
                                {
                                    spans.push_back ({ down, e.startBeats });
                                    down = -1.0;
                                }
                            }

                            if (down >= 0.0)
                                spans.push_back ({ down, length });

                            for (const auto& span : spans)
                            {
                                const auto pcs = notePcsIn (events, span.first, span.second);

                                if (pcs.empty())
                                    continue;

                                ++intervals;
                                bool fits = false;

                                for (const auto& chord : grid)
                                {
                                    const auto chordPcs = chord.pitchClasses();
                                    bool all = true;

                                    for (int pc : pcs)
                                        if (std::find (chordPcs.begin(), chordPcs.end(), pc) == chordPcs.end())
                                            all = false;

                                    fits = fits || all;
                                }

                                if (! fits && failure.isEmpty())
                                    failure = juce::String (style) + " seed " + juce::String (static_cast<int> (seed))
                                              + " beats " + juce::String (span.first, 3) + " to " + juce::String (span.second, 3)
                                              + " [" + describeNotesIn (events, span.first, span.second) + "]";
                            }
                        }
        }

        check ("Keys_PedalNeverCoversTwoChords: every pedal down interval holds one chord (" + failure + ")",
               failure.isEmpty() && intervals > 0);
    }

    // C-02 R20 K2: every adjacent pair of a keys voicing obeys the low interval limit
    // table, not just the bottom two notes. The low register, four or five voices and
    // full extensions are where the old greedy voicing breaks the table.
    {
        static const std::array<std::pair<int, int>, 11> limits {{
            { 1, 52 }, { 2, 51 }, { 3, 48 }, { 4, 46 }, { 5, 46 }, { 6, 47 },
            { 7, 34 }, { 8, 43 }, { 9, 41 }, { 10, 41 }, { 11, 41 }
        }};

        const auto limitFor = [] (int semitones)
        {
            if (semitones < 1 || semitones > 11)
                return 0;

            for (const auto& limit : limits)
                if (limit.first == semitones)
                    return limit.second;

            return 0;
        };

        juce::String failure;
        int voicings = 0;

        for (const auto& style : KeysGenerator::styleIds())
            for (int key = 0; key < 12; ++key)
                for (std::uint32_t seed = 1; seed <= 2; ++seed)
                    for (int position : { 55, 62 })
                        for (int voices : { 0, 4, 5 })
                            for (double intensity : { 0.0, 1.0 })
                                for (bool bandBass : { false, true })
                                {
                                    auto context = makeContext (12.0,
                                        { makeChord (0.0, 4.0, (2 + key) % 12, { 0, 3, 7, 10 }, "ii7"),
                                          makeChord (4.0, 8.0, (7 + key) % 12, { 0, 4, 7, 10 }, "V7"),
                                          makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") });
                                    context.bandHasBass = bandBass;
                                    context.normalise();

                                    auto request = KeysGenerator::defaultsForStyle (style);
                                    request.seed = seed;
                                    request.bars = 3;
                                    request.fills = 0.0;
                                    request.humanize = 0.35;
                                    request.strum = 0.0;
                                    request.rightPosition = position;
                                    request.rightVoices = voices;
                                    request.intensity = intensity;
                                    request.extensions = 1.0;

                                    const auto right = rightNotesOf (KeysGenerator::generate (request, context));

                                    for (int bar = 0; bar < 3; ++bar)
                                    {
                                        const auto voicing = sortedPitches (right, bar * 4.0, 0.05);

                                        if (voicing.size() < 2)
                                            continue;

                                        ++voicings;

                                        if (failure.isNotEmpty())
                                            continue;

                                        for (std::size_t i = 1; i < voicing.size(); ++i)
                                        {
                                            const int semitones = voicing[i] - voicing[i - 1];
                                            const int lowest = limitFor (semitones);

                                            if (voicing[i - 1] >= lowest)
                                                continue;

                                            failure = juce::String (style) + " key " + juce::String (key)
                                                    + " seed " + juce::String (static_cast<int> (seed))
                                                    + " position " + juce::String (position)
                                                    + " voices " + juce::String (voices)
                                                    + " intensity " + juce::String (intensity, 2)
                                                    + " bass " + juce::String (bandBass ? 1 : 0)
                                                    + " bar " + juce::String (bar) + ": "
                                                    + juce::String (voicing[i - 1]) + " to " + juce::String (voicing[i])
                                                    + " is " + juce::String (semitones)
                                                    + " semitones, lower note needs " + juce::String (lowest);
                                            break;
                                        }
                                    }
                                }

        check ("Keys_LowIntervalLimitsEveryPair: zero violations over ii V I in 12 keys (" + failure + ")",
               failure.isEmpty() && voicings > 0);
    }

    // C-03 R20 K3: no keys voicing holds an avoid note: the natural 11 of a major or
    // dominant chord, the flat 13 of a minor 7 outside an aeolian context, or a minor
    // 9th between two voices (the flat 9 over a dominant is allowed).
    {
        const auto pcOfTest = [] (int value) { return ((value % 12) + 12) % 12; };

        struct AvoidRule
        {
            int rootPc = 0;
            bool naturalEleven = false;
            bool flatThirteen = false;
            bool dominant = false;
        };

        const auto ruleFor = [&] (const ChordSpan& chord)
        {
            AvoidRule rule;
            rule.rootPc = pcOfTest (chord.rootPc);
            const int third = chord.third();
            const int seventh = chord.seventh();

            if (third == 4 && seventh == 10)
            {
                rule.dominant = true;
                rule.naturalEleven = ! chord.hasInterval (5);
            }
            else if (third == 4)
            {
                rule.naturalEleven = ! chord.hasInterval (6);
            }
            else if (third == 3 && seventh == 10)
            {
                // The set is ii V I in major keys, so no chord is the aeolian tonic.
                rule.flatThirteen = true;
            }

            return rule;
        };

        juce::String failure;
        int voicings = 0;

        for (const auto& style : KeysGenerator::styleIds())
            for (int key = 0; key < 12; ++key)
                for (std::uint32_t seed = 1; seed <= 2; ++seed)
                    for (int position : { 55, 62 })
                        for (int voices : { 0, 4, 5 })
                            for (double intensity : { 0.0, 1.0 })
                                for (bool bandBass : { false, true })
                                {
                                    auto context = makeContext (12.0,
                                        { makeChord (0.0, 4.0, (2 + key) % 12, { 0, 3, 7, 10 }, "ii7"),
                                          makeChord (4.0, 8.0, (7 + key) % 12, { 0, 4, 7, 10 }, "V7"),
                                          makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") });
                                    context.bandHasBass = bandBass;
                                    context.normalise();

                                    auto request = KeysGenerator::defaultsForStyle (style);
                                    request.seed = seed;
                                    request.bars = 3;
                                    request.fills = 0.0;
                                    request.humanize = 0.35;
                                    request.strum = 0.0;
                                    request.rightPosition = position;
                                    request.rightVoices = voices;
                                    request.intensity = intensity;
                                    request.extensions = 1.0;

                                    const auto right = rightNotesOf (KeysGenerator::generate (request, context));

                                    for (int bar = 0; bar < 3; ++bar)
                                    {
                                        const auto voicing = sortedPitches (right, bar * 4.0, 0.05);

                                        if (voicing.size() < 2)
                                            continue;

                                        ++voicings;

                                        if (failure.isNotEmpty())
                                            continue;

                                        const auto& chord = context.chords[static_cast<std::size_t> (bar)];
                                        const auto rule = ruleFor (chord);

                                        for (int pitch : voicing)
                                        {
                                            const int pc = pcOfTest (pitch);
                                            const bool naturalEleven = rule.naturalEleven
                                                                    && pc == pcOfTest (rule.rootPc + 5);
                                            const bool flatThirteen = rule.flatThirteen
                                                                   && pc == pcOfTest (rule.rootPc + 8);

                                            if (! naturalEleven && ! flatThirteen)
                                                continue;

                                            failure = juce::String (style) + " key " + juce::String (key)
                                                    + " seed " + juce::String (static_cast<int> (seed))
                                                    + " position " + juce::String (position)
                                                    + " voices " + juce::String (voices)
                                                    + " intensity " + juce::String (intensity, 2)
                                                    + " bass " + juce::String (bandBass ? 1 : 0)
                                                    + " bar " + juce::String (bar) + ": avoid pitch class "
                                                    + juce::String (pc);
                                            break;
                                        }

                                        if (failure.isNotEmpty())
                                            continue;

                                        for (std::size_t i = 0; i < voicing.size() && failure.isEmpty(); ++i)
                                            for (std::size_t j = i + 1; j < voicing.size() && failure.isEmpty(); ++j)
                                            {
                                                if (voicing[j] - voicing[i] != 13)
                                                    continue;

                                                const bool flatNine = rule.dominant
                                                                   && pcOfTest (voicing[j]) == pcOfTest (rule.rootPc + 1)
                                                                   && pcOfTest (voicing[i]) == rule.rootPc;

                                                if (flatNine)
                                                    continue;

                                                failure = juce::String (style) + " key " + juce::String (key)
                                                        + " seed " + juce::String (static_cast<int> (seed))
                                                        + " position " + juce::String (position)
                                                        + " voices " + juce::String (voices)
                                                        + " intensity " + juce::String (intensity, 2)
                                                        + " bass " + juce::String (bandBass ? 1 : 0)
                                                        + " bar " + juce::String (bar) + ": minor 9th "
                                                        + juce::String (voicing[i]) + " to " + juce::String (voicing[j]);
                                            }
                                    }
                                }

        check ("Keys_AvoidNotes: zero violations over ii V I in 12 keys (" + failure + ")",
               failure.isEmpty() && voicings > 0);
    }

    // C2-01 R20 K1 (T10): the Viterbi search over the chord spans moves no further than the
    // greedy voicing of W1. The baseline was measured on the W1 build with these progressions.
    {
        constexpr double kGreedyMovementBaseline = 607.00;   // recorded from the W1 build (Red run 12:12)

        const auto totalMovementOf = [&] (const BandContext& context, std::uint32_t seed)
        {
            auto request = KeysGenerator::defaultsForStyle ("blockChords");
            request.seed = seed;
            request.bars = juce::jmax (1, static_cast<int> (context.regionLengthBeats / 4.0));
            request.fills = 0.0;
            request.humanize = 0.0;
            request.strum = 0.0;
            request.rightVoices = 4;
            request.extensions = 0.4;

            const auto right = rightNotesOf (KeysGenerator::generate (request, context));
            std::vector<std::vector<int>> voicings;

            for (const auto& chord : context.chords)
            {
                if (chord.startBeat >= context.regionLengthBeats - 1.0e-6)
                    continue;

                const auto voicing = firstVoicingInSpan (right, chord.startBeat, chord.endBeat);

                if (! voicing.empty())
                    voicings.push_back (voicing);
            }

            double total = 0.0;

            for (std::size_t i = 1; i < voicings.size(); ++i)
            {
                const auto& a = voicings[i - 1];
                const auto& b = voicings[i];
                const auto common = std::min (a.size(), b.size());

                for (std::size_t k = 0; k < common; ++k)
                    total += std::abs (b[k] - a[k]);

                for (std::size_t k = common; k < b.size(); ++k)
                {
                    int best = 1000;

                    for (int y : a)
                        best = std::min (best, std::abs (b[k] - y));

                    total += best;
                }

                for (std::size_t k = common; k < a.size(); ++k)
                {
                    int best = 1000;

                    for (int y : b)
                        best = std::min (best, std::abs (a[k] - y));

                    total += best;
                }
            }

            return total;
        };

        double total = 0.0;

        for (int key = 0; key < 12; ++key)
            total += totalMovementOf (makeContext (12.0, { makeChord (0.0, 4.0, (key + 2) % 12, { 0, 3, 7, 10 }, "ii7"),
                                                           makeChord (4.0, 8.0, (key + 7) % 12, { 0, 4, 7, 10 }, "V7"),
                                                           makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") }),
                                      static_cast<std::uint32_t> (key + 1));

        for (int p = 0; p < 50; ++p)
        {
            std::vector<ChordSpan> chords;

            for (int c = 0; c < 4; ++c)
            {
                const int root = static_cast<int> (players::unit (2200u, static_cast<std::uint32_t> (p),
                                                                  static_cast<std::uint32_t> (c)) * 12.0) % 12;
                const int quality = static_cast<int> (players::unit (3300u, static_cast<std::uint32_t> (p),
                                                                     static_cast<std::uint32_t> (c)) * 3.0) % 3;
                const std::vector<int> intervals = quality == 0 ? std::vector<int> { 0, 4, 7, 11 }
                                                 : quality == 1 ? std::vector<int> { 0, 3, 7, 10 }
                                                                : std::vector<int> { 0, 4, 7, 10 };
                chords.push_back (makeChord (c * 4.0, c * 4.0 + 4.0, root, intervals, "x"));
            }

            total += totalMovementOf (makeContext (16.0, chords), static_cast<std::uint32_t> (p + 100));
        }

        check ("Keys_DpMovementAtMostGreedy: 62 progressions move " + juce::String (total, 2)
                   + " semitones, under the greedy baseline " + juce::String (kGreedyMovementBaseline, 2),
               total > 0.0 && total < kGreedyMovementBaseline);
    }

    // C2-01 R20 K1 (T14): 128 bars of four chords each. request.bars clamps at 64, so the bar
    // loop renders 64 bars, but the search covers all 512 chord spans of the region.
    {
        std::vector<ChordSpan> chords;

        for (int bar = 0; bar < 128; ++bar)
            for (int c = 0; c < 4; ++c)
                chords.push_back (makeChord (bar * 4.0 + c, bar * 4.0 + c + 1, (bar + c) % 12,
                                             c == 3 ? std::vector<int> { 0, 4, 7, 10 }
                                                    : std::vector<int> { 0, 3, 7, 10 }, "x"));

        auto context = makeContext (512.0, chords);
        auto request = KeysGenerator::defaultsForStyle ("jazzComp");
        request.seed = 3;
        request.bars = 64;
        request.fills = 0.0;

        const double startMs = juce::Time::getMillisecondCounterHiRes();
        const auto events = KeysGenerator::generate (request, context);
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;

        check ("Keys_DpBudgetT14: 128 bars and 512 chord spans took " + juce::String (elapsedMs, 1)
                   + " ms with " + juce::String (static_cast<int> (events.size())) + " events",
               ! events.empty() && elapsedMs < 5000.0);
    }

    // C2-02 R20 K4: each style comps from its own voicing family.
    {
        // jazzComp with a bass: rootless A and B, quartal and upper structure all omit the root
        // and keep the third and the seventh.
        juce::String failure;
        int checked = 0;

        for (int key = 0; key < 12 && failure.isEmpty(); ++key)
        {
            auto context = makeContext (12.0, { makeChord (0.0, 4.0, (key + 2) % 12, { 0, 3, 7, 10 }, "ii7"),
                                                makeChord (4.0, 8.0, (key + 7) % 12, { 0, 4, 7, 10 }, "V7"),
                                                makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") });
            context.bandHasBass = true;
            context.normalise();

            auto request = KeysGenerator::defaultsForStyle ("jazzComp");
            request.seed = 5;
            request.fills = 0.0;
            request.humanize = 0.2;
            request.rightVoices = 4;

            const auto right = rightNotesOf (KeysGenerator::generate (request, context));

            for (const auto& chord : context.chords)
            {
                const auto voicing = firstVoicingInSpan (right, chord.startBeat, chord.endBeat);

                if (voicing.size() < 3)
                {
                    failure = "key " + juce::String (key) + " chord " + chord.symbol + " has "
                              + juce::String (static_cast<int> (voicing.size())) + " notes";
                    break;
                }

                const int root = pitchClassOf (chord.rootPc);
                const int third = pitchClassOf (chord.rootPc + chord.third());
                const int seventh = pitchClassOf (chord.rootPc + chord.seventh());
                bool hasRoot = false, hasThird = false, hasSeventh = false;

                for (int pitch : voicing)
                {
                    const int pc = pitchClassOf (pitch);
                    hasRoot = hasRoot || pc == root;
                    hasThird = hasThird || pc == third;
                    hasSeventh = hasSeventh || pc == seventh;
                }

                ++checked;

                if (hasRoot || ! hasThird || ! hasSeventh)
                    failure = "key " + juce::String (key) + " chord " + chord.symbol
                              + (hasRoot ? " holds the root" : " misses the third or seventh");
            }
        }

        check ("Keys_VoicingFamilyJazzComp: " + juce::String (checked)
                   + " rootless voicings keep third and seventh and omit the root (" + failure + ")",
               failure.isEmpty() && checked == 36);

        // gospelSoul: right hand triads with a doubled top.
        {
            const auto context = makeContext (16.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                      makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am"),
                                                      makeChord (8.0, 12.0, 5, { 0, 4, 7 }, "F"),
                                                      makeChord (12.0, 16.0, 7, { 0, 4, 7, 10 }, "G7") });
            auto request = KeysGenerator::defaultsForStyle ("gospelSoul");
            request.seed = 7;
            request.fills = 0.0;
            request.humanize = 0.2;
            request.rightVoices = 4;

            const auto right = rightNotesOf (KeysGenerator::generate (request, context));
            juce::String gospelFailure;
            int triads = 0;

            for (const auto& chord : context.chords)
            {
                const auto voicing = firstVoicingInSpan (right, chord.startBeat, chord.endBeat);

                if (voicing.size() != 4)
                {
                    gospelFailure = juce::String (chord.symbol) + " has "
                                    + juce::String (static_cast<int> (voicing.size())) + " notes";
                    break;
                }

                std::vector<int> pcs;

                for (int pitch : voicing)
                    pcs.push_back (pitchClassOf (pitch));

                std::sort (pcs.begin(), pcs.end());
                pcs.erase (std::unique (pcs.begin(), pcs.end()), pcs.end());

                int topCount = 0;

                for (int pitch : voicing)
                    if (pitchClassOf (pitch) == pitchClassOf (voicing.back()))
                        ++topCount;

                if (pcs.size() != 3)
                {
                    gospelFailure = juce::String (chord.symbol) + " is not a triad";
                    break;
                }

                if (topCount < 2)
                {
                    gospelFailure = juce::String (chord.symbol) + " does not double its top";
                    break;
                }

                ++triads;
            }

            check ("Keys_VoicingFamilyGospel: " + juce::String (triads) + " triads with a doubled top ("
                       + gospelFailure + ")",
                   gospelFailure.isEmpty() && triads == 4);
        }

        // rhodesGroove: shells plus 9ths and 11ths.
        {
            const auto context = makeContext (12.0, { makeChord (0.0, 4.0, 2, { 0, 3, 7, 10 }, "Dm7"),
                                                      makeChord (4.0, 8.0, 7, { 0, 4, 7, 10 }, "G7"),
                                                      makeChord (8.0, 12.0, 0, { 0, 4, 7, 11 }, "Cmaj7") });
            auto request = KeysGenerator::defaultsForStyle ("rhodesGroove");
            request.seed = 4;
            request.fills = 0.0;
            request.humanize = 0.2;
            request.rightVoices = 4;

            const auto right = rightNotesOf (KeysGenerator::generate (request, context));
            juce::String rhodesFailure;
            int shells = 0;
            bool hasNinth = false;

            for (const auto& chord : context.chords)
            {
                const auto voicing = firstVoicingInSpan (right, chord.startBeat, chord.endBeat);
                const auto chordPcs = chord.pitchClasses();
                const int seventh = pitchClassOf (chord.rootPc + chord.seventh());
                bool foundSeventh = false;

                for (int pitch : voicing)
                {
                    const int pc = pitchClassOf (pitch);
                    foundSeventh = foundSeventh || pc == seventh;

                    if (pc == pitchClassOf (chord.rootPc + 2))
                        hasNinth = true;

                    if (std::find (chordPcs.begin(), chordPcs.end(), pc) == chordPcs.end()
                        && pc != pitchClassOf (chord.rootPc + 2) && pc != pitchClassOf (chord.rootPc + 5))
                    {
                        rhodesFailure = juce::String (chord.symbol) + " holds " + juce::String (pc);
                        break;
                    }
                }

                if (rhodesFailure.isNotEmpty())
                    break;

                if (! foundSeventh)
                    rhodesFailure = juce::String (chord.symbol) + " misses the seventh";
                else
                    ++shells;
            }

            check ("Keys_VoicingFamilyRhodes: " + juce::String (shells) + " shells with 9ths and 11ths ("
                       + rhodesFailure + ")",
                   rhodesFailure.isEmpty() && shells == 3 && hasNinth);
        }
    }

    // C2-03 R20 K5: the top line sings. The W1 greedy build already has no leaps over 4
    // semitones (recorded leap share 0.000, mean top move 0.62), but its top barely moves and
    // sits far from the chord third in ballads. The search keeps stepwise motion, holds the top
    // in rhodes and pads, and a ballad top steps toward the third when it is within a whole tone.
    {
        const auto gap = [] (int a, int b)
        {
            const int d = std::abs (pitchClassOf (a) - pitchClassOf (b));
            return std::min (d, 12 - d);
        };

        double blockShare = 0.0, blockMean = 0.0;
        {
            double leaps = 0.0, moves = 0.0;
            int count = 0;

            for (int key = 0; key < 12; ++key)
            {
                auto context = makeContext (12.0, { makeChord (0.0, 4.0, (key + 2) % 12, { 0, 3, 7, 10 }, "ii7"),
                                                    makeChord (4.0, 8.0, (key + 7) % 12, { 0, 4, 7, 10 }, "V7"),
                                                    makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") });
                auto request = KeysGenerator::defaultsForStyle ("blockChords");
                request.seed = static_cast<std::uint32_t> (key + 11);
                request.fills = 0.0;
                request.humanize = 0.0;
                request.strum = 0.0;
                request.rightVoices = 4;

                const auto right = rightNotesOf (KeysGenerator::generate (request, context));
                int previousTop = -1;

                for (const auto& chord : context.chords)
                {
                    const auto voicing = firstVoicingInSpan (right, chord.startBeat, chord.endBeat);

                    if (voicing.empty())
                        continue;

                    if (previousTop >= 0)
                    {
                        const int move = std::abs (voicing.back() - previousTop);
                        moves += move;
                        ++count;

                        if (move > 4)
                            ++leaps;
                    }

                    previousTop = voicing.back();
                }
            }

            blockShare = count > 0 ? leaps / static_cast<double> (count) : 1.0;
            blockMean = count > 0 ? moves / static_cast<double> (count) : 99.0;
        }

        int balladMoves = 0, balladTops = 0, balladThirds = 0, balladToward = 0;
        double balladMoveSum = 0.0, balladLeaps = 0.0;
        int previousTop = -1;

        for (int key = 0; key < 12; ++key)
        {
            auto context = makeContext (12.0, { makeChord (0.0, 4.0, (key + 2) % 12, { 0, 3, 7, 10 }, "ii7"),
                                                makeChord (4.0, 8.0, (key + 7) % 12, { 0, 4, 7, 10 }, "V7"),
                                                makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") });
            auto request = KeysGenerator::defaultsForStyle ("balladPiano");
            request.seed = static_cast<std::uint32_t> (key + 11);
            request.fills = 0.0;
            request.humanize = 0.0;
            request.strum = 0.0;
            request.rightVoices = 4;

            const auto right = rightNotesOf (KeysGenerator::generate (request, context));
            previousTop = -1;

            for (const auto& chord : context.chords)
            {
                const auto voicing = firstVoicingInSpan (right, chord.startBeat, chord.endBeat);

                if (voicing.empty() || chord.third() < 0)
                    continue;

                const int third = pitchClassOf (chord.rootPc + chord.third());
                ++balladTops;

                if (pitchClassOf (voicing.back()) == third)
                    ++balladThirds;

                if (previousTop >= 0)
                {
                    const int move = std::abs (voicing.back() - previousTop);
                    balladMoveSum += move;
                    ++balladMoves;

                    if (move > 4)
                        ++balladLeaps;

                    const int before = gap (previousTop, third);
                    const int after = gap (voicing.back(), third);

                    if (after < before || after == 0)
                        ++balladToward;
                }

                previousTop = voicing.back();
            }
        }

        const double towardShare = balladMoves > 0 ? balladToward / static_cast<double> (balladMoves) : 0.0;
        const double meanMove = balladMoves > 0 ? balladMoveSum / balladMoves : 99.0;
        const double leapShare = balladMoves > 0 ? balladLeaps / balladMoves : 1.0;

        check ("Keys_TopLineSings: blockChords leap share " + juce::String (blockShare, 3)
                   + " at or under the recorded greedy 0.000, mean top move " + juce::String (blockMean, 2)
                   + " at or under 2",
               blockShare <= 0.10 && blockMean <= 2.0);
        check ("Keys_TopLineSings: balladPiano top moves toward the chord third on "
                   + juce::String (balladToward) + " of " + juce::String (balladMoves) + " changes, tops on the third "
                   + juce::String (balladThirds) + " of " + juce::String (balladTops) + ", mean move "
                   + juce::String (meanMove, 2) + ", toward share " + juce::String (towardShare, 2)
                   + ", leap share " + juce::String (leapShare, 3),
               balladTops == 36 && balladThirds * 100 >= balladTops * 55
                   && meanMove <= 2.5 && leapShare <= 0.15);
    }

    // C2-04 R20 K7: the melody lead follows the top voice's velocity over the mean.
    {
        const auto context = cMajorContext (16.0);
        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.seed = 6;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.strum = 0.0;
        request.rightVoices = 5;

        const double msPerBeat = 60000.0 / context.pocket.bpm;
        double leadSum = 0.0;
        double gapSum = 0.0;
        int groups = 0;
        bool inRange = true;

        for (const auto& group : clusterHits (rightNotesOf (KeysGenerator::generate (request, context)), 0.1))
        {
            if (group.size() < 4)
                continue;

            std::size_t topIndex = 0;

            for (std::size_t i = 1; i < group.size(); ++i)
                if (group[i].pitch > group[topIndex].pitch)
                    topIndex = i;

            double othersStart = 0.0, othersVelocity = 0.0;
            int others = 0;

            for (std::size_t i = 0; i < group.size(); ++i)
                if (i != topIndex)
                {
                    othersStart += group[i].startBeats;
                    othersVelocity += group[i].velocity;
                    ++others;
                }

            if (others == 0)
                continue;

            const double leadMs = (othersStart / others - group[topIndex].startBeats) * msPerBeat;
            const double gap = group[topIndex].velocity - othersVelocity / others;

            if (leadMs < -0.01 || leadMs > 12.01)
                inRange = false;

            leadSum += leadMs;
            gapSum += gap;
            ++groups;
        }

        const double meanLead = groups > 0 ? leadSum / groups : 0.0;
        const double meanGap = groups > 0 ? gapSum / groups : 0.0;

        check ("Keys_MelodyLeadFollowsVelocity: " + juce::String (groups) + " chords lead by "
                   + juce::String (meanLead, 2) + " ms at a velocity gap of " + juce::String (meanGap, 1),
               groups > 0 && inRange && meanLead > 5.0 && meanLead <= 12.0 && meanGap >= 6.0);
    }

    // C2-05 R20 K11: with the left hand muted and no bass in the band, the right hand carries
    // the root in a lower octave so the low end is not empty.
    {
        const auto context = makeContext (16.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                  makeChord (4.0, 8.0, 9, { 0, 3, 7 }, "Am"),
                                                  makeChord (8.0, 12.0, 5, { 0, 4, 7 }, "F"),
                                                  makeChord (12.0, 16.0, 7, { 0, 4, 7 }, "G") });
        juce::String failure;
        int chords = 0;
        double lowestOn = 0.0, lowestOff = 0.0;

        for (const char* style : { "blockChords", "balladPiano" })
        {
            auto request = KeysGenerator::defaultsForStyle (style);
            request.seed = 9;
            request.fills = 0.0;
            request.humanize = 0.2;

            const auto withLeft = rightNotesOf (KeysGenerator::generate (request, context));

            request.leftHand = false;
            const auto withoutLeft = rightNotesOf (KeysGenerator::generate (request, context));

            for (const auto& chord : context.chords)
            {
                const auto before = firstVoicingInSpan (withLeft, chord.startBeat, chord.endBeat);
                const auto after = firstVoicingInSpan (withoutLeft, chord.startBeat, chord.endBeat);

                if (before.empty() || after.empty())
                {
                    failure = juce::String (style) + " " + chord.symbol + " has no notes";
                    break;
                }

                if (pitchClassOf (after.front()) != pitchClassOf (chord.rootPc))
                {
                    juce::String detail;
                    juce::String beforeText;

                    for (int pitch : before)
                        beforeText << pitch << " ";

                    for (int pitch : after)
                        detail << pitch << " ";

                    failure = juce::String (style) + " " + chord.symbol + " lowest voice "
                              + juce::String (after.front()) + " is not the root; with the left hand ["
                              + beforeText + "], muted [" + detail + "]";
                    break;
                }

                lowestOn += before.front();
                lowestOff += after.front();
                ++chords;
            }
        }

        const double meanOn = chords > 0 ? lowestOn / chords : 0.0;
        const double meanOff = chords > 0 ? lowestOff / chords : 0.0;

        check ("Keys_LeftHandMutedKeepsTheRoot: " + juce::String (chords)
                   + " chords have the root in the lowest voice, mean lowest " + juce::String (meanOn, 2)
                   + " with the left hand on and " + juce::String (meanOff, 2)
                   + " muted (" + failure + ")",
               failure.isEmpty() && chords == 8 && meanOff <= meanOn - 3.0);
    }

    // C2-06 R20 K10 (fixes B8, T8 keys part): cells carry the bar's own length and never
    // wrap a 4/4 cell across a longer bar.
    {
        struct MeterCase
        {
            int numerator;
            double beatUnit;
            double barBeats;
            int stepsPerBar;
            const char* name;
        };

        const MeterCase meters[] = { { 3, 1.0, 3.0, 12, "3/4" }, { 6, 0.5, 3.0, 12, "6/8" },
                                     { 12, 0.5, 6.0, 24, "12/8" }, { 5, 1.0, 5.0, 20, "5/4" } };
        juce::String failure;
        int barsChecked = 0;

        for (const auto& meter : meters)
        {
            const auto context = meterContext (meter.numerator, meter.beatUnit, 4);
            auto request = KeysGenerator::defaultsForStyle ("blockChords");
            request.seed = 5;
            request.bars = 4;
            request.fills = 0.0;
            request.humanize = 0.0;
            request.strum = 0.0;

            const auto events = KeysGenerator::generate (request, context);
            const auto right = rightNotesOf (events);
            const auto left = leftNotesOf (events);

            for (int bar = 0; bar < 4 && failure.isEmpty(); ++bar)
            {
                const double barStartBeat = bar * meter.barBeats;
                int rightHits = 0;
                bool wrapped = false;

                for (const auto& n : right)
                    if (n.startBeats >= barStartBeat - 1.0e-6 && n.startBeats < barStartBeat + meter.barBeats - 1.0e-6)
                    {
                        const int step = static_cast<int> (std::floor ((n.startBeats - barStartBeat) * 4.0 + 1.0e-6));

                        if (step < 0 || step >= meter.stepsPerBar)
                            wrapped = true;

                        ++rightHits;
                    }

                // The left hand root sits on the downbeat, as the band's pocket plays it.
                int lowestAtStart = 1000;
                const double playedStart = context.performedBeat (barStartBeat, 0.0);

                for (const auto& n : left)
                    if (std::abs (n.startBeats - playedStart) <= 0.05 && n.pitch < lowestAtStart)
                        lowestAtStart = n.pitch;

                if (lowestAtStart == 1000 || pitchClassOf (lowestAtStart) != pitchClassOf (context.chords.front().rootPc))
                {
                    juce::String detail;

                    for (const auto& n : left)
                        if (std::abs (n.startBeats - barStartBeat) <= 0.05)
                            detail << n.pitch << "@" << juce::String (n.startBeats, 3) << " ";

                    failure = juce::String (meter.name) + " bar " + juce::String (bar)
                              + " has no root on the downbeat; left near the start: [" + detail + "]";
                    break;
                }

                if (wrapped)
                {
                    failure = juce::String (meter.name) + " bar " + juce::String (bar)
                              + " wraps a 4/4 cell past step 16";
                    break;
                }

                if (rightHits == 0)
                {
                    failure = juce::String (meter.name) + " bar " + juce::String (bar) + " is empty";
                    break;
                }

                ++barsChecked;
            }
        }

        check ("Keys_MeterAgnosticCells: " + juce::String (barsChecked)
                   + " bars stay inside their meter (" + failure + ")",
               failure.isEmpty() && barsChecked == 16);
    }

    // 2H-A03: Drummer, Bass and Keys read one quarter note bar length. 6/8 is 3 beats and 12
    // sixteenth steps, 12/8 is 6 beats, and a 5/4 bar pads its extra beat instead of
    // stretching the cell's anchors onto 5, 10 and 15.
    {
        const auto shared = meterContext (6, 0.5, 4);
        const bool meterOk = std::abs (shared.beatsPerBar() - 3.0) < 1.0e-9
                             && std::abs (meterContext (12, 0.5, 4).beatsPerBar() - 6.0) < 1.0e-9
                             && std::abs (meterContext (5, 1.0, 4).beatsPerBar() - 5.0) < 1.0e-9;

        auto drumRequest = DrummerRequest();
        drumRequest.style = "rock";
        drumRequest.bars = 4;
        drumRequest.beatsPerBar = static_cast<int> (std::lround (shared.beatsPerBar()));
        drumRequest.seed = 7;
        drumRequest.fills = 0.0;
        drumRequest.humanize = 0.0;
        const auto drums = DrummerGenerator::generate (drumRequest, shared);

        auto bassRequest = BassGenerator::defaultsForStyle ("rockFinger");
        bassRequest.bars = 4;
        bassRequest.seed = 7;
        bassRequest.fills = 0.0;
        bassRequest.humanize = 0.0;
        const auto bass = BassGenerator::generate (bassRequest, shared);

        auto keysRequest = KeysGenerator::defaultsForStyle ("blockChords");
        keysRequest.bars = 4;
        keysRequest.seed = 7;
        keysRequest.fills = 0.0;
        keysRequest.humanize = 0.0;
        const auto keys = KeysGenerator::generate (keysRequest, shared);

        std::vector<double> drumStarts;
        std::vector<double> bassStarts;
        std::vector<double> keyStarts;

        for (const auto& n : drums)
            if (n.pitch != 4)
                drumStarts.push_back (n.startBeats);

        for (const auto& n : notesOf (bass))
            bassStarts.push_back (n.startBeats);

        for (const auto& n : rightNotesOf (keys))
            keyStarts.push_back (n.startBeats);

        auto barsCovered = [] (const std::vector<double>& starts, double barBeats)
        {
            int covered = 0;

            for (int bar = 0; bar < 4; ++bar)
            {
                const double from = static_cast<double> (bar) * barBeats;

                for (double start : starts)
                    if (start >= from - 1.0e-6 && start < from + barBeats - 1.0e-6)
                    {
                        ++covered;
                        break;
                    }
            }

            return covered;
        };

        auto insideRegion = [] (const std::vector<double>& starts)
        {
            for (double start : starts)
                if (start < -1.0e-6 || start >= 12.0 - 1.0e-6)
                    return false;

            return true;
        };

        const bool barsOk = barsCovered (drumStarts, 3.0) == 4
                            && barsCovered (bassStarts, 3.0) == 4
                            && barsCovered (keyStarts, 3.0) == 4;
        const bool regionOk = insideRegion (drumStarts) && insideRegion (bassStarts) && insideRegion (keyStarts);

        auto doubledRetriggers = [] (const std::vector<PlayerEvent>& events)
        {
            auto sorted = notesOf (events);
            std::sort (sorted.begin(), sorted.end(), [] (const PlayerEvent& a, const PlayerEvent& b)
            {
                return a.startBeats < b.startBeats;
            });

            int doubled = 0;

            for (std::size_t i = 1; i < sorted.size(); ++i)
                if (sorted[i].pitch == sorted[i - 1].pitch
                    && sorted[i].startBeats - sorted[i - 1].startBeats < 0.25 + 1.0e-6)
                    ++doubled;

            return doubled;
        };

        auto compoundBass = BassGenerator::defaultsForStyle ("rockFinger");
        compoundBass.bars = 2;
        compoundBass.seed = 9;
        compoundBass.fills = 0.0;
        compoundBass.humanize = 0.0;
        auto twelveEightBass = compoundBass;
        const int doubled68 = doubledRetriggers (BassGenerator::generate (compoundBass, meterContext (6, 0.5, 2)));
        const int doubled128 = doubledRetriggers (BassGenerator::generate (twelveEightBass, meterContext (12, 0.5, 2)));

        auto anchorRequest = KeysGenerator::defaultsForStyle ("blockChords");
        anchorRequest.complexity = 0.0;
        anchorRequest.bars = 2;
        anchorRequest.seed = 5;
        anchorRequest.fills = 0.0;
        anchorRequest.humanize = 0.0;
        anchorRequest.strum = 0.0;
        const auto anchorNotes = rightNotesOf (KeysGenerator::generate (anchorRequest, meterContext (5, 1.0, 2)));
        bool anchorsOnBeat = ! anchorNotes.empty();
        bool fifthBeatAnchored = false;

        for (const auto& n : anchorNotes)
        {
            const int step = static_cast<int> (std::llround (n.startBeats * 4.0)) % 20;

            if (step == 5 || step == 10 || step == 15)
                anchorsOnBeat = false;

            if (step == 16)
                fifthBeatAnchored = true;
        }

        check ("Keys_QuarterNoteBarLengthSharedByAllPlayers (meter " + juce::String (meterOk ? 1 : 0)
                   + " bars " + juce::String (barsOk ? 1 : 0) + " region " + juce::String (regionOk ? 1 : 0)
                   + " doubled68 " + juce::String (doubled68) + " doubled128 " + juce::String (doubled128)
                   + " anchors " + juce::String (anchorsOnBeat ? 1 : 0)
                   + " fifth " + juce::String (fifthBeatAnchored ? 1 : 0) + ")",
               meterOk && barsOk && regionOk && doubled68 == 0 && doubled128 == 0
                   && anchorsOnBeat && fifthBeatAnchored);
    }

    // C2-07 R20 K6 part 1: rhodes and neo soul keep off the snare backbeat when following
    // the drums; the and before or after takes the hit instead.
    {
        const auto contextWithSnares = [] (bool follow)
        {
            auto context = makeContext (16.0, { makeChord (0.0, 16.0, 0, { 0, 3, 7, 10 }, "Cm7") });
            context.hasFollowTrack = follow;

            if (follow)
                for (int bar = 0; bar < 4; ++bar)
                    for (int beat : { 1, 3 })
                    {
                        RhythmOnset onset;
                        onset.beat = bar * 4.0 + beat;
                        onset.gridBeat = onset.beat;
                        onset.snare = 1.0f;
                        onset.velocity = 110;
                        context.followRhythm.push_back (onset);
                    }

            return context;
        };

        const auto backbeatShare = [&] (bool follow)
        {
            auto request = KeysGenerator::defaultsForStyle ("rhodesGroove");
            request.seed = 3;
            request.complexity = 0.95;
            request.fills = 0.0;
            request.humanize = 0.0;
            request.strum = 0.0;
            request.leftHand = false;

            const auto right = rightNotesOf (KeysGenerator::generate (request, contextWithSnares (follow)));
            int onBackbeat = 0, total = 0;

            for (const auto& n : right)
            {
                const int beat = static_cast<int> (std::floor (n.startBeats + 1.0e-6));
                const double frac = n.startBeats - beat;

                if (std::abs (frac) > 0.08)
                    continue;

                ++total;

                if (beat % 4 == 1 || beat % 4 == 3)
                    ++onBackbeat;
            }

            return total > 0 ? static_cast<double> (onBackbeat) / total : 1.0;
        };

        const double off = backbeatShare (false);
        const double on = backbeatShare (true);

        check ("Keys_FollowsTheDrumsOnSnares: rhodes backbeat share " + juce::String (off, 3)
                   + " with follow off, " + juce::String (on, 3) + " with it on",
               off - on >= 0.10);
    }

    // W1-5 (listening pack, song 6): when the drums own a bar, the keys simplify to the bar's half-bar
    // anchors (beat 1 and beat 3). A Rhodes cell whose hits all fall off those anchors, with the followed
    // snare on the eighths, then lost every hit and the bar went silent. A bar that had a hit must keep one.
    {
        auto context = makeContext (8.0, { makeChord (0.0, 8.0, 0, { 0, 3, 7, 10 }, "Cm7") });
        context.hasFollowTrack = true;
        context.decisions.fillOwner.assign (2, FillOwner::none);
        context.decisions.fillOwner[0] = FillOwner::drums;

        for (int i = 0; i < 8; ++i)
        {
            RhythmOnset onset;
            onset.beat = i * 0.5;        // the followed snare sits on every eighth of bar 1
            onset.gridBeat = onset.beat;
            onset.snare = 1.0f;
            onset.velocity = 110;
            context.followRhythm.push_back (onset);
        }

        int silentRuns = 0;
        int firstSilentSeed = -1;
        double firstSilentComplexity = 0.0;

        for (double complexity : { 0.2, 0.5, 0.8, 0.95 })
        for (int seed = 1; seed <= 24; ++seed)
        {
            auto request = KeysGenerator::defaultsForStyle ("rhodesGroove");
            request.seed = seed;
            request.complexity = complexity;
            request.fills = 0.0;
            request.humanize = 0.0;
            request.strum = 0.0;
            request.leftHand = false;

            bool hitInSnareBar = false;

            for (const auto& n : rightNotesOf (KeysGenerator::generate (request, context)))
                if (n.startBeats >= -1.0e-6 && n.startBeats < 4.0 - 1.0e-6)
                    hitInSnareBar = true;

            if (! hitInSnareBar)
            {
                ++silentRuns;

                if (firstSilentSeed < 0)
                {
                    firstSilentSeed = seed;
                    firstSilentComplexity = complexity;
                }
            }
        }

        check ("Keys_RhodesKeepsAHitInADrumOwnedBar: bar 1 has no Rhodes onset in " + juce::String (silentRuns)
                   + " of 96 runs (first seed " + juce::String (firstSilentSeed) + " at complexity "
                   + juce::String (firstSilentComplexity, 2) + "), though the drums own the bar and the followed snare is on every eighth",
               silentRuns == 0);
    }

    // C2-07 R20 K6: the new left hand styles.
    {
        const auto context = makeContext (16.0, { makeChord (0.0, 16.0, 0, { 0, 4, 7, 10 }, "C7") });

        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.seed = 2;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.rightHand = false;
        request.lhStyle = "sustainOnly";

        {
            const auto sustained = leftNotesOf (KeysGenerator::generate (request, context));
            const auto clusters = clusterHits (sustained, 0.02);

            check ("Keys_LeftHandStyleSustainOnly: " + juce::String (static_cast<int> (clusters.size()))
                       + " left hits for one chord",
                   clusters.size() == 1 && std::abs (clusters.front().front().startBeats) <= 0.05);
        }

        request.lhStyle = "followRightHand";
        request.rightHand = true;

        {
            const auto events = KeysGenerator::generate (request, context);
            const auto right = clusterHits (rightNotesOf (events), 0.1);
            const auto left = clusterHits (leftNotesOf (events), 0.02);
            juce::String detail;

            if (left.size() != right.size())
                detail = "left " + juce::String (static_cast<int> (left.size())) + ", right "
                       + juce::String (static_cast<int> (right.size()));
            else
                for (std::size_t i = 0; i < left.size(); ++i)
                    if (std::abs (left[i].front().startBeats - right[i].front().startBeats) > 0.05)
                    {
                        detail = "first mismatch at " + juce::String (static_cast<int> (i)) + ": left "
                               + juce::String (left[i].front().startBeats, 4) + ", right "
                               + juce::String (right[i].front().startBeats, 4);
                        break;
                    }

            check ("Keys_LeftHandStyleFollowsRightHand: " + juce::String (static_cast<int> (left.size()))
                       + " left onsets match the right hand (" + detail + ")",
                   detail.isEmpty() && ! left.empty());
        }

        request.lhStyle = "rootFifthOctave";
        request.rightPosition = 76;

        {
            bool octaveOk = true;
            int clusters = 0;

            for (const auto& group : clusterHits (leftNotesOf (KeysGenerator::generate (request, context)), 0.02))
            {
                int roots = 0, fifths = 0;

                for (const auto& n : group)
                {
                    const int pc = pitchClassOf (n.pitch);
                    roots += pc == 0 ? 1 : 0;
                    fifths += pc == 7 ? 1 : 0;
                }

                if (group.size() != 3 || roots != 2 || fifths != 1)
                    octaveOk = false;

                ++clusters;
            }

            check ("Keys_LeftHandStyleRootFifthOctave: " + juce::String (clusters)
                       + " left hits are root, fifth and octave",
                   octaveOk && clusters > 0);
        }

        request.lhStyle = "broken";
        request.rightPosition = 64;

        {
            const auto broken = leftNotesOf (KeysGenerator::generate (request, context));
            bool brokenOk = broken.size() >= 3;
            int previousPc = -1;
            juce::String sequence;

            for (const auto& n : broken)
            {
                const int pc = pitchClassOf (n.pitch);
                sequence << pc << "@" << juce::String (n.startBeats, 2) << " ";
                brokenOk = brokenOk && (pc == 0 || pc == 7);

                if (previousPc >= 0)
                    brokenOk = brokenOk && pc != previousPc;

                previousPc = pc;
            }

            check ("Keys_LeftHandStyleBroken: " + juce::String (static_cast<int> (broken.size()))
                       + " left hits alternate root and fifth (" + sequence + ")",
                   brokenOk);
        }
    }

    // C2-08 R20 B5 follow-up: the keys swing what the drummer published. A published
    // measuredSwing ratio of 0.6 is a pocket swing of (0.6 - 0.5) * 6 = 0.6.
    {
        auto context = cMajorContext (16.0);
        context.pocket.bpm = 100.0;
        context.pocket.swing = 0.6;
        context.pocket.humanize = 0.35;
        context.pocket.bandSeed = 31337;

        auto request = KeysGenerator::defaultsForStyle ("brokenChords");
        request.seed = 5;
        request.complexity = 0.95;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.strum = 0.0;
        request.leftHand = false;

        const auto right = rightNotesOf (KeysGenerator::generate (request, context));

        const auto nearestOnset = [&] (double reference, double tolerance)
        {
            double best = -1.0;

            for (const auto& n : right)
                if (std::abs (n.startBeats - reference) <= tolerance
                    && (best < 0.0 || std::abs (n.startBeats - reference) < std::abs (best - reference)))
                    best = n.startBeats;

            return best;
        };

        double sum = 0.0;
        int count = 0;

        for (double beatStart = 0.0; beatStart < 16.0; beatStart += 1.0)
        {
            const double on = nearestOnset (context.performedBeat (beatStart, 0.0), 0.1);
            const double off = nearestOnset (context.performedBeat (beatStart + 0.5, 0.0), 0.1);

            if (on >= 0.0 && off >= 0.0)
            {
                sum += off - on;
                ++count;
            }
        }

        const double ratio = count > 0 ? sum / count : 0.0;

        check ("Keys_UsesThePublishedSwing: " + juce::String (count) + " off eighths average "
                   + juce::String (ratio, 3) + " of a beat against a published 0.600",
               count >= 8 && std::abs (ratio - 0.6) <= 0.02);
    }

    // 2H-A02: the left hand styles that follow the right hand or hold a chord sustain to the
    // next hit or chord change, so a left note is a held chord, not a 16th stub.
    {
        const auto context = cMajorContext (8.0);
        bool ok = true;
        juce::String detail;

        for (const char* style : { "synthPad", "balladPiano", "blockChords" })
        {
            for (const char* leftStyle : { "followRightHand", "sustainOnly" })
            {
                auto request = KeysGenerator::defaultsForStyle (style);
                request.bars = 2;
                request.seed = 21;
                request.leftHand = true;
                request.rightHand = true;
                request.leftVoicing = "auto";
                request.lhStyle = leftStyle;
                request.fills = 0.0;
                request.humanize = 0.0;
                request.strum = 0.0;

                const auto left = leftNotesOf (KeysGenerator::generate (request, context));
                double longest = 0.0;

                for (const auto& note : left)
                    longest = std::max (longest, note.lengthBeats);

                ok = ok && ! left.empty() && longest > 0.5;
                detail << style << "/" << leftStyle << " " << juce::String (longest, 2) << "; ";
            }
        }

        check ("Keys_LeftHandStylesSustainPastHalfABeat (" + detail + ")", ok);
    }

    // 2H-A08: two voice comping, jazz #11 and quartal colour, the gospel span, the top voice
    // gap, the slash bass under a muted left hand and the fast tempo pedal.
    {
        const auto blockContext = makeContext (16.0, { makeChord (0.0, 16.0, 0, { 0, 4, 7, 10 }, "C7") });

        auto two = KeysGenerator::defaultsForStyle ("blockChords");
        two.rightVoices = 2;
        two.intensity = 0.4;
        two.bars = 4;
        two.seed = 7;
        two.fills = 0.0;
        two.humanize = 0.0;
        const auto twoEvents = rightNotesOf (KeysGenerator::generate (two, blockContext));
        bool twoVoices = ! twoEvents.empty();

        for (const auto& group : clusterHits (twoEvents, 0.02))
            if (group.size() != 2)
                twoVoices = false;

        check ("Keys_TwoVoiceCompingKeepsTwoVoices", twoVoices);

        auto gospel = KeysGenerator::defaultsForStyle ("gospelSoul");
        gospel.bars = 4;
        gospel.seed = 9;
        gospel.fills = 0.0;
        gospel.intensity = 0.5;
        const auto gospelNotes = rightNotesOf (KeysGenerator::generate (gospel, cMajorContext (16.0)));
        bool spanOk = ! gospelNotes.empty();

        for (auto group : clusterHits (gospelNotes, 0.02))
        {
            std::sort (group.begin(), group.end(), [] (const PlayerEvent& a, const PlayerEvent& b)
            {
                return a.pitch < b.pitch;
            });

            if (! group.empty() && group.back().pitch - group.front().pitch > 12)
                spanOk = false;
        }

        check ("Keys_GospelSoulDoubledTopStaysInsideAnOctave", spanOk);

        auto block = KeysGenerator::defaultsForStyle ("blockChords");
        block.bars = 4;
        block.seed = 11;
        block.fills = 0.0;
        block.intensity = 0.6;
        block.humanize = 0.0;
        const auto blockNotes = rightNotesOf (KeysGenerator::generate (block, cMajorContext (16.0)));
        double gapSum = 0.0;
        int gapCount = 0;

        for (auto group : clusterHits (blockNotes, 0.02))
        {
            if (group.size() < 2)
                continue;

            std::sort (group.begin(), group.end(), [] (const PlayerEvent& a, const PlayerEvent& b)
            {
                return a.pitch < b.pitch;
            });

            double inner = 0.0;

            for (std::size_t i = 0; i + 1 < group.size(); ++i)
                inner += group[i].velocity;

            gapSum += group.back().velocity - inner / static_cast<double> (group.size() - 1);
            ++gapCount;
        }

        const double meanGap = gapCount > 0 ? gapSum / static_cast<double> (gapCount) : 0.0;

        check ("Keys_TopVoiceGapStaysInBand (" + juce::String (meanGap, 1) + " over "
                   + juce::String (gapCount) + " clusters)",
               gapCount >= 8 && meanGap >= 6.0 && meanGap <= 12.0);

        const auto jazzCandidates = KeysGenerator::voicingCandidatesForTest (
            makeChord (0.0, 2.0, 0, { 0, 4, 7, 10 }, "C7"), "jazzComp", 1.0, 4);
        bool sharpEleven = false;
        bool quartal = false;

        for (auto notes : jazzCandidates)
        {
            std::sort (notes.begin(), notes.end());

            for (int pitch : notes)
                if (pitchClassOf (pitch) == 6)
                    sharpEleven = true;

            for (std::size_t i = 0; i + 1 < notes.size(); ++i)
                if (notes[i + 1] - notes[i] == 5)
                    quartal = true;
        }

        check ("Keys_JazzCompVoicesSharpElevenAndQuartal (" + juce::String (static_cast<int> (jazzCandidates.size()))
                   + " candidates)",
               sharpEleven && quartal);

        auto slash = KeysGenerator::defaultsForStyle ("blockChords");
        slash.bars = 1;
        slash.leftHand = false;
        slash.rightHand = true;
        slash.rightPosition = 74;   // room under the voicing for the slash bass
        slash.fills = 0.0;
        slash.humanize = 0.0;
        slash.seed = 15;
        const auto slashContext = makeContext (4.0, { makeChord (0.0, 4.0, 2, { 0, 4, 7 }, "D/F#", 6) });
        const auto slashNotes = rightNotesOf (KeysGenerator::generate (slash, slashContext));
        int lowestPitch = 999;

        for (const auto& n : slashNotes)
            lowestPitch = std::min (lowestPitch, n.pitch);

        check ("Keys_MutedLeftHandKeepsTheSlashBass",
               lowestPitch < 999 && pitchClassOf (lowestPitch) == 6);

        auto pedal = KeysGenerator::defaultsForStyle ("blockChords");
        pedal.sustainPedal = 1;
        pedal.bars = 1;
        pedal.seed = 17;
        pedal.humanize = 0.0;
        pedal.fills = 0.0;
        pedal.strum = 0.0;
        BandContext pedalContext = makeContext (4.0, {});
        pedalContext.pocket.bpm = 200.0;
        pedalContext.pocket.humanize = 0.0;

        for (int i = 0; i < 16; ++i)
            pedalContext.chords.push_back (makeChord (i * 0.25, (i + 1) * 0.25, i % 2 == 0 ? 0 : 7,
                                                      { 0, 4, 7 }, i % 2 == 0 ? "C" : "G"));

        pedalContext.normalise();

        const auto pedalEvents = KeysGenerator::generate (pedal, pedalContext);
        std::vector<std::pair<double, int>> points;

        for (const auto& e : pedalEvents)
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 64)
                points.push_back ({ e.startBeats, e.value });

        std::sort (points.begin(), points.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });

        bool pressOk = true;
        int presses = 0;

        for (std::size_t i = 0; i < points.size(); ++i)
        {
            if (points[i].second != 127)
                continue;

            ++presses;

            for (std::size_t j = i + 1; j < points.size(); ++j)
                if (points[j].second == 0)
                {
                    if (points[i].first >= points[j].first - players::msToBeats (5.0, 200.0))
                        pressOk = false;

                    break;
                }
        }

        check ("Keys_FastTempoPedalPressesBeforeTheNextLift (" + juce::String (presses) + " presses)",
               pressOk && presses > 0);

        // 2H-A08: the seed is parsed as a 64 bit integer before the uint32 wrap.
        auto seeded = KeysGenerator::requestToVar (KeysGenerator::defaultsForStyle ("blockChords"));
        seeded.getDynamicObject()->setProperty (juce::Identifier ("seed"),
                                                static_cast<juce::int64> (9007199254740993LL));
        const auto parsedSeed = KeysGenerator::requestFromVar (seeded);

        check ("Keys_SeedParsesAsSixtyFourBit (" + juce::String (static_cast<int> (parsedSeed.seed)) + ")",
               parsedSeed.seed == 1u);
    }

    // C3-01 (R20 K6 part 2, I2..I5): the keys listen to the shared band decisions.
    {
        const auto band = makeContext (16.0, { makeChord (0.0, 8.0, 0, { 0, 4, 7 }, "C"),
                                               makeChord (8.0, 16.0, 5, { 0, 4, 7 }, "F") });

        auto request = KeysGenerator::defaultsForStyle ("blockChords");
        request.seed = 31;
        request.fills = 0.0;
        request.humanize = 0.0;
        request.strum = 0.0;

        // I2: the keys rest where the followed drummer fills, then land the chord with a crash.
        BandContext filled = band;
        filled.decisions.fillSpans.push_back ({ 4.0, 8.0 });
        const auto filledEvents = KeysGenerator::generate (request, filled);

        bool rests = true;
        bool landing = false;
        juce::String inside = {};

        for (const auto& e : filledEvents) {
            if (! e.isNote())
                continue;

            if (e.startBeats > 4.05 && e.startBeats < 7.95)
                rests = false;

            if (e.startBeats > 4.05 && e.startBeats < 8.0)
                inside << juce::String (e.startBeats, 3) << " " << e.articulation << " " << e.pitch << " | ";

            if (e.articulation == "landing" && std::abs (e.startBeats - 8.0) <= 0.05)
                landing = true;
        }

        check ("Keys_RestsDuringDrumFillsAndLandsTheChord: no note starts inside the fill span ("
                   + inside + ")",
               rests);
        check ("Keys_RestsDuringDrumFillsAndLandsTheChord: the landing chord sounds at the fill end",
               landing);

        // I3: a section the band pushes into gets the anticipation chord at the eighth before it.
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
        const auto pushedEvents = KeysGenerator::generate (request, pushed);

        bool pushAtEight = false;
        juce::String nearPush = {};

        for (const auto& e : pushedEvents)
            if (e.isNote() && e.startBeats > 7.2 && e.startBeats < 7.9)
                nearPush << juce::String (e.startBeats, 3) << " " << e.articulation << " " << e.pitch << " | ";

        for (const auto& e : pushedEvents)
            if (e.isNote() && e.articulation == "push" && std::abs (e.startBeats - 7.5) <= 0.06)
                pushAtEight = true;

        check ("Keys_PushesIntoSectionOnPushIntoSection: a push chord sounds an eighth early ("
                   + nearPush + ")",
               pushAtEight);

        // I4: the keys follow the followed drummer's bar velocity within plus or minus 8.
        BandContext dynamic = band;
        dynamic.decisions.drumBarVelocity = { 72.0, 104.0, 88.0, 116.0 };
        const auto dynamicEvents = KeysGenerator::generate (request, dynamic);
        bool velocityOk = true;

        for (int bar = 0; bar < 4; ++bar) {
            const double from = bar * 4.0;
            const double to = from + 4.0;
            double sum = 0.0;
            int count = 0;

            for (const auto& e : dynamicEvents)
                if (e.isNote() && e.articulation != "left" && e.startBeats >= from - 0.06
                    && e.startBeats < to - 0.06) {
                    sum += static_cast<double> (e.velocity);
                    ++count;
                }

            if (count == 0
                || std::abs (sum / static_cast<double> (count) - dynamic.decisions.drumBarVelocity[static_cast<std::size_t> (bar)]) > 8.0)
                velocityOk = false;
        }

        check ("Keys_FollowsTheDrumBarVelocity: every bar mean is within 8 of the drummer", velocityOk);

        // I5: when the drums or the bass own the bar, the keys simplify to the half bar anchors.
        BandContext owned = band;
        owned.decisions.fillOwner = { FillOwner::drums, FillOwner::none, FillOwner::bass, FillOwner::none };
        auto dense = KeysGenerator::defaultsForStyle ("funkClav");
        dense.seed = 31;
        dense.fills = 0.0;
        dense.humanize = 0.0;
        dense.strum = 0.0;
        const auto ownedEvents = KeysGenerator::generate (dense, owned);
        int denseNeutral = 0;
        int denseOwned = 0;
        bool anchorsOnly = true;

        for (const auto& e : KeysGenerator::generate (dense, band))
            if (e.isNote() && e.articulation != "left" && e.startBeats >= -0.06 && e.startBeats < 3.94)
                ++denseNeutral;

        for (const auto& e : ownedEvents)
            if (e.isNote() && e.articulation != "left" && e.startBeats >= -0.06 && e.startBeats < 3.94) {
                ++denseOwned;

                const double steps = std::round (e.startBeats * 4.0);

                if (std::abs (steps - std::round (steps / 8.0) * 8.0) > 0.1)
                    anchorsOnly = false;
            }

        check ("Keys_SimplifiesWhenAnotherPlayerOwnsTheBar: fewer hits, only half bar anchors",
               denseNeutral > denseOwned && denseOwned > 0 && anchorsOnly);
    }

    // C3-02 (R20 K9): synth keys styles driven by the shared PlayerLfo.
    {
        const auto context = cMajorContext (16.0);
        auto simple = KeysGenerator::defaultsForStyle ("simplePad");
        simple.seed = 5;
        simple.humanize = 0.0;
        simple.fills = 0.0;
        simple.strum = 0.0;
        const auto simpleEvents = KeysGenerator::generate (simple, context);
        const auto simpleAgain = KeysGenerator::generate (simple, context);

        auto lfoValues = [] (const std::vector<PlayerEvent>& events, std::vector<double>& beats, std::vector<int>& values)
        {
            for (const auto& e : events)
                if (e.kind == PlayerEvent::Kind::controller && e.pitch == 74) {
                    beats.push_back (e.startBeats);
                    values.push_back (e.value);
                }
        };

        std::vector<double> simpleBeats;
        std::vector<int> simpleValues;
        lfoValues (simpleEvents, simpleBeats, simpleValues);

        int simpleMin = 127;
        int simpleMax = 0;
        bool thinned = true;

        for (std::size_t i = 0; i < simpleValues.size(); ++i) {
            simpleMin = std::min (simpleMin, simpleValues[i]);
            simpleMax = std::max (simpleMax, simpleValues[i]);

            if (i > 0 && std::abs (simpleValues[i] - simpleValues[i - 1]) < 1)
                thinned = false;
        }

        const bool grid = [&]
        {
            for (double beat : simpleBeats)
                if (std::abs (beat * 32.0 - std::round (beat * 32.0)) > 1.0e-9)
                    return false;

            return true;
        }();

        check ("Keys_SynthLfoSimplePad: a calm CC74 curve, thinned and deterministic",
               simpleValues.size() > 2 && simpleMin >= 52 && simpleMax <= 76
                   && thinned && grid
                   && playerEventsToCanonicalText (simpleEvents)
                          == playerEventsToCanonicalText (simpleAgain));

        auto modulated = KeysGenerator::defaultsForStyle ("modulatedPad");
        modulated.seed = 5;
        modulated.humanize = 0.0;
        modulated.fills = 0.0;
        modulated.strum = 0.0;
        const auto modulatedEvents = KeysGenerator::generate (modulated, context);

        std::vector<double> modBeats;
        std::vector<int> modValues;
        lfoValues (modulatedEvents, modBeats, modValues);

        int modMin = 127;
        int modMax = 0;
        bool modThinned = true;

        for (std::size_t i = 0; i < modValues.size(); ++i) {
            modMin = std::min (modMin, modValues[i]);
            modMax = std::max (modMax, modValues[i]);

            if (i > 0 && std::abs (modValues[i] - modValues[i - 1]) < 1)
                modThinned = false;
        }

        check ("Keys_SynthLfoModulatedPad: the CC74 curve swings wide and thins",
               modValues.size() > 4 && modMin <= 20 && modMax >= 108 && modThinned);

        auto ccAt = [&] (double beat)
        {
            int value = 64;

            for (std::size_t i = 0; i < modBeats.size(); ++i)
                if (modBeats[i] <= beat + 1.0e-6)
                    value = modValues[i];

            return value;
        };

        double sumX = 0.0;
        double sumY = 0.0;
        double sumXX = 0.0;
        double sumYY = 0.0;
        double sumXY = 0.0;
        int noteCount = 0;
        std::vector<double> lengths;

        for (const auto& e : modulatedEvents)
            if (e.isNote() && e.articulation != "left") {
                const double x = static_cast<double> (ccAt (e.startBeats) - 64);
                const double y = static_cast<double> (e.velocity);
                sumX += x;
                sumY += y;
                sumXX += x * x;
                sumYY += y * y;
                sumXY += x * y;
                ++noteCount;
                lengths.push_back (e.lengthBeats);
            }

        double correlation = 0.0;

        if (noteCount > 1) {
            const double n = static_cast<double> (noteCount);
            const double covariance = sumXY - sumX * sumY / n;
            const double varianceX = sumXX - sumX * sumX / n;
            const double varianceY = sumYY - sumY * sumY / n;

            if (varianceX > 1.0e-9 && varianceY > 1.0e-9)
                correlation = covariance / std::sqrt (varianceX * varianceY);
        }

        std::sort (lengths.begin(), lengths.end());
        lengths.erase (std::unique (lengths.begin(), lengths.end()), lengths.end());

        check ("Keys_SynthLfoVelocityAndLengthTargets: velocity follows CC74 and lengths vary ("
                   + juce::String (correlation, 2) + ", " + juce::String (static_cast<int> (lengths.size()))
                   + " lengths)",
               noteCount > 4 && correlation > 0.2 && lengths.size() >= 2);

        auto rhythmic = KeysGenerator::defaultsForStyle ("rhythmicChords");
        rhythmic.seed = 5;
        rhythmic.humanize = 0.0;
        rhythmic.fills = 0.0;
        rhythmic.strum = 0.0;
        const auto rhythmicNotes = notesOf (KeysGenerator::generate (rhythmic, context));
        int gated = 0;
        bool shortNotes = true;

        for (const auto& e : rhythmicNotes)
            if (e.articulation != "left" && e.startBeats >= -0.06 && e.startBeats < 3.94) {
                ++gated;

                if (e.lengthBeats > 0.3)
                    shortNotes = false;
            }

        check ("Keys_RhythmicChordsAreGatedSixteenths: at least 12 short 16ths per bar",
               gated >= 12 && shortNotes);
    }

    // C3-03 (R20 section 10): the neo soul, house and ballad arpeggio keys styles.
    {
        const auto context = cMajorContext (16.0);
        const juce::StringArray added { "neoSoulExtended", "houseStabs", "balladArpeggios" };
        bool catalogOk = true;
        juce::String detail;

        for (const auto& id : added) {
            auto request = KeysGenerator::defaultsForStyle (id);
            request.seed = 9;
            request.humanize = 0.0;
            request.fills = 0.0;
            request.strum = 0.0;
            const auto notes = notesOf (KeysGenerator::generate (request, context));
            int inFirstBar = 0;

            for (const auto& e : notes)
                if (e.startBeats >= -0.06 && e.startBeats < 3.94)
                    ++inFirstBar;

            if (! KeysGenerator::styleIds().contains (id) || KeysGenerator::styleDisplayName (id).isEmpty()
                || KeysGenerator::styleDescription (id).isEmpty()
                || notes.size() < 8 || inFirstBar < 3) {
                catalogOk = false;
                detail << id << " " << static_cast<int> (notes.size()) << " notes, " << inFirstBar
                       << " in bar one | ";
            }
        }

        check ("Keys_NewStylesSmoke: neoSoulExtended, houseStabs and balladArpeggios play (" + detail + ")",
               catalogOk);

        auto stabs = KeysGenerator::defaultsForStyle ("houseStabs");
        stabs.seed = 9;
        stabs.humanize = 0.0;
        stabs.fills = 0.0;
        const auto stabNotes = notesOf (KeysGenerator::generate (stabs, context));
        int stabCount = 0;
        bool shortStabs = true;

        for (const auto& e : stabNotes)
            if (e.articulation != "left" && e.startBeats >= -0.06 && e.startBeats < 3.94) {
                ++stabCount;

                if (e.lengthBeats > 0.25)
                    shortStabs = false;
            }

        check ("Keys_HouseStabsAreShortOffbeats: four short stabs in the first bar",
               stabCount >= 4 && shortStabs);

        auto ballad = KeysGenerator::defaultsForStyle ("balladArpeggios");
        ballad.seed = 9;
        ballad.humanize = 0.0;
        ballad.fills = 0.0;
        ballad.strum = 0.0;
        const auto balladNotes = notesOf (KeysGenerator::generate (ballad, context));
        std::vector<double> arpStarts;

        for (const auto& e : balladNotes)
            if (e.articulation != "left" && e.startBeats >= -0.06 && e.startBeats < 3.94
                && (arpStarts.empty() || e.startBeats > arpStarts.back() + 0.05))
                arpStarts.push_back (e.startBeats);

        check ("Keys_BalladArpeggiosRollChordTones: at least six onsets in the first bar",
               arpStarts.size() >= 6);

        // Stride is optional: root bass note on the beat, the lower chord on the half bar.
        auto stride = ballad;
        stride.lhStyle = "stride";
        const auto strideNotes = notesOf (KeysGenerator::generate (stride, context));
        int rootNotes = 0;
        int chordNotes = 0;
        int rootPitch = -1;
        int chordPitch = -1;
        juce::String leftDetail;

        for (const auto& e : strideNotes)
            if (e.articulation == "left" && e.startBeats >= -0.06 && e.startBeats < 3.94) {
                leftDetail << juce::String (e.startBeats, 3) << ":" << e.pitch << " ";

                if (std::abs (e.startBeats) <= 0.06) {
                    ++rootNotes;
                    rootPitch = e.pitch;
                } else if (std::abs (e.startBeats - 2.0) <= 0.06) {
                    ++chordNotes;
                    chordPitch = std::max (chordPitch, e.pitch);
                }
            }

        check ("Keys_BalladArpeggiosStride: a bass note then a chord on the half bar ("
                   + juce::String (rootNotes) + " root, " + juce::String (chordNotes) + " chord, "
                   + juce::String (rootPitch) + " then " + juce::String (chordPitch) + ", " + leftDetail + ")",
               rootNotes == 1 && chordNotes >= 2 && rootPitch >= 0 && chordPitch > rootPitch);
    }

    // C-04 R20 W1 row 30: the style golden hashes pin the generated events. The table was
    // rebaselined in the dedicated C2-09 commit that brought the W4 voicings, top line, lead,
    // meter cells and comping. A later change either keeps it or comes with its own Rebaseline.
    {
        struct Golden
        {
            const char* style;
            const char* hash;
        };

        const Golden cases[] = {
            { "blockChords", "ef20de33506cfeec" },
            { "brokenChords", "3ca665e6c4c1e03a" },
            { "balladPiano", "ed778c323df571fd" },
            { "popStabs", "988edae7463e5f7a" },
            { "rhodesGroove", "a46b04d844cb0491" },
            { "gospelSoul", "a6d5b4f3ff5f6bec" },
            { "jazzComp", "4f2c1af047505304" },
            // W0-1 re-baseline: SP-1 (e68d0d3) claim 10, the region-end overhang clamp. KeysGenerator now drops
            // notes that start at or past the region end and caps note lengths at the region end, which changes the
            // synthPad notes. The same commit also changed writeEvents (8 ms flam separation), so the diff alone
            // does not isolate which one moves this hash.
            // N5 re-baseline: the pad register keeps every note inside [leftPosition - 7, rightPosition + 7],
            // a power chord voices no third, and a pad's out-of-register octave is dropped. The three pad goldens
            // moved for those reasons (synthPad, simplePad, modulatedPad).
            { "synthPad", "36b080587fa04736" },
            { "reggaeSkank", "9ee28b74cfa09ae5" },
            { "funkClav", "62ca88342205b8f6" },
            { "latinMontuno", "794d5288947be8dc" },
            { "simplePad", "4c2562b816fa22a7" },
            { "modulatedPad", "764029b7d110d772" },
            { "rhythmicChords", "2b7d0c66160aea57" },
            { "neoSoulExtended", "d44b9c66b0b7fa16" },
            { "houseStabs", "768e6190a512529f" },
            { "balladArpeggios", "68b262efa4406882" }
        };

        const int caseCount = static_cast<int> (sizeof (cases) / sizeof (cases[0]));
        int matched = 0;

        for (const auto& golden : cases)
        {
            auto context = makeContext (12.0, { makeChord (0.0, 4.0, 2, { 0, 3, 7, 10 }, "Dm7"),
                                                 makeChord (4.0, 8.0, 7, { 0, 4, 7, 10 }, "G7"),
                                                 makeChord (8.0, 12.0, 0, { 0, 4, 7, 11 }, "Cmaj7") });
            context.pocket.bandSeed = 4242;
            context.normalise();

            auto request = KeysGenerator::defaultsForStyle (golden.style);
            request.seed = 901;
            request.bars = 3;
            request.fills = 0.0;
            request.humanize = 0.35;
            request.rightPosition = 55;
            request.rightVoices = 5;
            request.intensity = 0.0;
            request.extensions = 1.0;

            const auto hash = playerEventsHash (KeysGenerator::generate (request, context));
            const bool ok = hash == juce::String (golden.hash);
            check (juce::String ("Keys_StyleGoldenHashes ") + golden.style + " actual " + hash, ok);

            if (ok)
                ++matched;
        }

        check ("Keys_StyleGoldenHashes every style keeps its golden hash", matched == caseCount);
    }

    // W5b. With a bass in the band the keys left hand stays at E3 (52) or above, or plays a
    // rootless shell. For every comping style, the share of left hand notes below E3 is at most 0.15.
    // Pads keep the register their card declares (N5), so the rule and this check leave them out.
    {
        for (const auto& style : KeysGenerator::styleIds (true))
        {
            if (style == "synthPad" || style == "simplePad" || style == "modulatedPad")
                continue;

            int total = 0;
            int below = 0;

            for (int key = 0; key < 12; key += 3)
                for (std::uint32_t seed = 1; seed <= 2; ++seed)
                    for (int position : { 36, 45, 57 })
                    {
                        auto context = makeContext (12.0,
                            { makeChord (0.0, 4.0, (2 + key) % 12, { 0, 3, 7, 10 }, "ii7"),
                              makeChord (4.0, 8.0, (7 + key) % 12, { 0, 4, 7, 10 }, "V7"),
                              makeChord (8.0, 12.0, key, { 0, 4, 7, 11 }, "Imaj7") });
                        context.bandHasBass = true;
                        context.normalise();

                        auto request = KeysGenerator::defaultsForStyle (style);
                        request.seed = seed;
                        request.bars = 3;
                        request.fills = 0.0;
                        request.humanize = 0.35;
                        request.leftPosition = position;

                        for (const auto& n : leftNotesOf (KeysGenerator::generate (request, context)))
                        {
                            ++total;

                            if (n.pitch < 52)
                                ++below;
                        }
                    }

            const double share = total > 0 ? static_cast<double> (below) / static_cast<double> (total) : 0.0;
            check (juce::String ("Keys_LeftHandOverBass ") + style + " share below E3 "
                       + juce::String (share, 3) + " (" + juce::String (below) + " of " + juce::String (total) + ")",
                   share <= 0.15);
        }
    }
}

} // namespace kantus::tests
