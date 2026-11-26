#include "tests/KeysGeneratorSelfTests.h"

#include "engine/ComposeEngine.h"
#include "engine/KeysGenerator.h"
#include "engine/PlayerController.h"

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

        const auto ids = KeysGenerator::styleIds();
        const juce::StringArray names { "Block Chords", "Broken Chords", "Ballad Piano", "Pop Stabs",
                                        "Rhodes Groove", "Gospel Soul", "Jazz Comping", "Synth Pad",
                                        "Reggae Skank", "Funk Clav", "Latin Montuno" };
        bool catalogue = ids.size() == 11;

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

        check ("Keys_PresetRoundTripAndStyleCatalog: 11 styles with names, descriptions, GM programs and notes",
               catalogue);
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

    // C-04 R20 W1 row 30: the style golden hashes pin the generated events. The table was
    // rebaselined once, in the dedicated commit that changed the voicings for C-02 and C-03.
    // A later change either keeps it or comes with its own Rebaseline commit.
    {
        struct Golden
        {
            const char* style;
            const char* hash;
        };

        const Golden cases[] = {
            { "blockChords", "79eb019524ec8652" },
            { "brokenChords", "57b1b565c7508ed0" },
            { "balladPiano", "a7aac817a294e258" },
            { "popStabs", "eda4e6d459f2960a" },
            { "rhodesGroove", "e3fe4d5c24f41a1b" },
            { "gospelSoul", "ba2479069a63a0c6" },
            { "jazzComp", "681041ca7c4c3f12" },
            { "synthPad", "744f88848b233620" },
            { "reggaeSkank", "0697d637be2f49b1" },
            { "funkClav", "b35b0ac7086f7db9" },
            { "latinMontuno", "4da85129c6bcd969" }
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
}

} // namespace kantus::tests
