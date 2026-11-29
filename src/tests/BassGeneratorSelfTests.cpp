#include "tests/BassGeneratorSelfTests.h"

#include "engine/BandContext.h"
#include "engine/BassGenerator.h"
#include "engine/KeysGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace kantus::tests {

namespace {

ChordSpan makeChord (double start, double end, int root, int bass, std::vector<int> intervals)
{
    ChordSpan c;
    c.startBeat = start;
    c.endBeat = end;
    c.rootPc = root;
    c.bassPc = bass;
    c.intervals = std::move (intervals);
    c.symbol = "x";
    return c;
}

BandContext makeContext (double lengthBeats, double bpm = 120.0)
{
    BandContext c;
    c.regionLengthBeats = lengthBeats;
    c.pocket.bpm = bpm;
    c.pocket.beatsPerBar = 4;
    c.pocket.humanize = 0.5;
    c.pocket.bandSeed = 7;
    return c;
}

std::vector<PlayerEvent> notesOf (const std::vector<PlayerEvent>& events)
{
    std::vector<PlayerEvent> result;

    for (const auto& e : events)
        if (e.kind == PlayerEvent::Kind::note)
            result.push_back (e);

    return result;
}

std::vector<PlayerEvent> bendsOf (const std::vector<PlayerEvent>& events)
{
    std::vector<PlayerEvent> result;

    for (const auto& e : events)
        if (e.kind == PlayerEvent::Kind::pitchBend)
            result.push_back (e);

    return result;
}

int pcOf (int midi)
{
    return ((midi % 12) + 12) % 12;
}

BassRequest request (const char* style, std::uint32_t seed)
{
    BassRequest r = BassGenerator::defaultsForStyle (style);
    r.seed = seed;
    return r;
}

double ms (double milliseconds, double bpm)
{
    return players::msToBeats (milliseconds, bpm);
}

//==============================================================================

// R20 BA6: slide modes, a correct bend range and an eased slide. Every case goes through the
// recipe path, so the test proves the recipe keys reach the generator.
void testSlideModes (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                   makeChord (4.0, 8.0, 11, -1, { 0, 4, 7 }),
                   makeChord (8.0, 12.0, 0, -1, { 0, 4, 7 }),
                   makeChord (12.0, 16.0, 11, -1, { 0, 4, 7 }) };
    ctx.normalise();

    auto fromRecipe = [] (const BassRequest& base, std::initializer_list<std::pair<const char*, juce::var>> props)
    {
        auto v = BassGenerator::requestToVar (base);

        if (auto* o = v.getDynamicObject())
            for (const auto& p : props)
                o->setProperty (juce::Identifier (p.first), p.second);

        return BassGenerator::requestFromVar (v);
    };

    auto rpnOf = [] (const std::vector<PlayerEvent>& events)
    {
        std::vector<PlayerEvent> result;

        for (const auto& e : events)
            if (e.kind == PlayerEvent::Kind::controller && e.articulation == "rpn")
                result.push_back (e);

        return result;
    };

    auto rpnSequenceOk = [] (const std::vector<PlayerEvent>& rpn, int range)
    {
        const int expectedControllers[] = { 101, 100, 6, 38, 101, 100 };
        const int expectedValues[] = { 0, 0, range, 0, 127, 127 };

        if (rpn.size() != 6)
            return false;

        for (int i = 0; i < 6; ++i)
            if (rpn[static_cast<std::size_t> (i)].pitch != expectedControllers[i]
                || rpn[static_cast<std::size_t> (i)].value != expectedValues[i]
                || rpn[static_cast<std::size_t> (i)].startBeats != 0.0)
                return false;

        return true;
    };

    const auto synth = fromRecipe (request ("synth808", 401), { { "slides", 1.0 } });
    const auto synthEvents = BassGenerator::generate (synth, ctx);
    check ("BassGen_SlideRpnSetAtRegionStart RPN 0 with a 12 semitone range at beat 0",
           rpnSequenceOk (rpnOf (synthEvents), 12));

    const auto finger = fromRecipe (request ("motownSoul", 402), { { "slides", 1.0 } });
    check ("BassGen_SlideRpnSetAtRegionStart a fingered style declares the 2 semitone wheel",
           rpnSequenceOk (rpnOf (BassGenerator::generate (finger, ctx)), 2));

    const auto seven = fromRecipe (request ("synth808", 401), { { "slides", 1.0 }, { "slideRange", 7 } });
    check ("BassGen_SlideRpnSetAtRegionStart slideRange overrides the declared range",
           rpnSequenceOk (rpnOf (BassGenerator::generate (seven, ctx)), 7));

    // A twelve semitone glide reaches the full scale value the emitted range implies, and the
    // first eighth of the ramp already covers about a quarter of the way to centre.
    int octaveSlides = 0;
    bool reachedFullScale = true;
    bool eased = true;

    for (std::uint32_t seed = 1; seed <= 24; ++seed)
    {
        const auto r = fromRecipe (request ("synth808", seed), { { "slides", 1.0 }, { "fills", 0.0 } });
        const auto events = BassGenerator::generate (r, ctx);
        const auto notes = notesOf (events);
        const auto bends = bendsOf (events);

        for (std::size_t i = 1; i < notes.size(); ++i)
        {
            const auto& prev = notes[i - 1];
            const auto& n = notes[i];

            if (n.articulation != "slideIn" || prev.pitch - n.pitch != 12)
                continue;

            std::vector<const PlayerEvent*> ramp;

            for (const auto& b : bends)
                if (b.articulation == "slideIn"
                    && b.startBeats >= n.startBeats - ms (2.0, 120.0) - 1.0e-9
                    && b.startBeats <= n.startBeats + ms (100.0, 120.0))
                    ramp.push_back (&b);

            if (ramp.empty())
                continue;

            ++octaveSlides;

            if (ramp.front()->value != 16383)
                reachedFullScale = false;

            if (ramp.size() >= 2)
            {
                const double span = std::abs (8192.0 - static_cast<double> (ramp.front()->value));

                if (span > 0.0
                    && std::abs (8192.0 - static_cast<double> (ramp[1]->value)) > span * 0.8)
                    eased = false;
            }
        }
    }

    check ("BassGen_SlideRpnSetAtRegionStart a 12 semitone synth glide reaches the target bend value",
           octaveSlides > 0 && reachedFullScale);
    check ("BassGen_SlideRpnSetAtRegionStart the slide ramp is eased, not a straight line",
           octaveSlides > 0 && eased);

    // studioBass: the patch's own slide keyswitch, or a fall back to the wheel.
    const auto studio = fromRecipe (request ("motownSoul", 403),
                                    { { "slides", 1.0 }, { "slideMode", "studioBass" },
                                      { "emitKeyswitches", true } });
    const auto studioEvents = BassGenerator::generate (studio, ctx);

    bool slideKeyswitch = false;
    bool bendRamp = false;

    for (const auto& e : studioEvents)
    {
        if (e.kind == PlayerEvent::Kind::keyswitch && e.pitch == 17)
            slideKeyswitch = true;
        if (e.kind == PlayerEvent::Kind::pitchBend && e.articulation == "slideIn")
            bendRamp = true;
    }

    check ("BassGen_StudioBassSlideMode uses the patch slide keyswitch and writes no bend",
           slideKeyswitch && ! bendRamp);

    const auto fallback = fromRecipe (request ("motownSoul", 403),
                                      { { "slides", 1.0 }, { "slideMode", "studioBass" },
                                        { "emitKeyswitches", false } });
    check ("BassGen_StudioBassSlideMode falls back to pitch bend without a keyswitch patch",
           ! rpnOf (BassGenerator::generate (fallback, ctx)).empty());

    // overlap: the previous note is held into the next by 30 to 60 ms.
    const auto overlap = fromRecipe (request ("motownSoul", 405),
                                     { { "slides", 1.0 }, { "slideMode", "overlap" } });
    const auto overlapEvents = BassGenerator::generate (overlap, ctx);
    const auto overlapNotes = notesOf (overlapEvents);

    int overlaps = 0;
    bool overlapInRange = true;

    for (std::size_t i = 1; i < overlapNotes.size(); ++i)
    {
        if (overlapNotes[i].articulation != "slideIn")
            continue;

        const double overlapMs = players::beatsToMs (overlapNotes[i - 1].endBeats()
                                                         - overlapNotes[i].startBeats,
                                                     120.0);
        ++overlaps;

        if (overlapMs < 30.0 - 1.0e-6 || overlapMs > 60.0 + 1.0e-6)
            overlapInRange = false;
    }

    check ("BassGen_OverlapSlideMode holds the previous note 30 to 60 ms into the slide and writes no bend",
           bendsOf (overlapEvents).empty() && overlaps >= 3 && overlapInRange);
}

// R20 BA5: the lock mode is an option on every style, and funk leaves the backbeat empty.
void testLockModes (const CheckFn& check)
{
    constexpr double bpm = 100.0;

    auto fromRecipe = [] (const BassRequest& base, std::initializer_list<std::pair<const char*, juce::var>> props)
    {
        auto v = BassGenerator::requestToVar (base);

        if (auto* o = v.getDynamicObject())
            for (const auto& p : props)
                o->setProperty (juce::Identifier (p.first), p.second);

        return BassGenerator::requestFromVar (v);
    };

    auto firstNoteOf = [] (const std::vector<PlayerEvent>& notes)
    {
        const PlayerEvent* first = nullptr;

        for (const auto& n : notes)
            if (first == nullptr || n.startBeats < first->startBeats)
                first = &n;

        return first;
    };

    // kickOnly: kicks lock and no style keeps snare space. Motown's long opening note rings
    // across the backbeat snare where the automatic mode cuts it. The cell variant depends on
    // the seed, so the check sweeps seeds and looks at the ones the automatic mode really cuts.
    {
        BandContext ctx = makeContext (8.0, bpm);

        RhythmOnset kick;
        kick.gridBeat = 0.0;
        kick.beat = 0.0;
        kick.kick = 1.0f;
        ctx.followRhythm.push_back (kick);

        RhythmOnset snare;
        snare.gridBeat = 1.0;
        snare.beat = 1.0;
        snare.snare = 1.0f;
        ctx.followRhythm.push_back (snare);
        ctx.normalise();

        int autoCut = 0;
        int kickOnlyRings = 0;
        bool kickOnlyNeverShorter = true;
        bool kickOnlyOnKick = true;

        for (std::uint32_t seed = 501; seed <= 540; ++seed)
        {
            const auto autoRequest = fromRecipe (request ("motownSoul", seed), { { "followStrength", 0.8 } });
            const auto kickRequest = fromRecipe (request ("motownSoul", seed),
                                                 { { "followStrength", 0.8 }, { "lockMode", "kickOnly" } });
            const auto autoNotes = notesOf (BassGenerator::generate (autoRequest, ctx));
            const auto kickNotes = notesOf (BassGenerator::generate (kickRequest, ctx));
            const auto* autoFirst = firstNoteOf (autoNotes);
            const auto* kickFirst = firstNoteOf (kickNotes);

            if (autoFirst == nullptr || kickFirst == nullptr)
            {
                kickOnlyNeverShorter = false;
                continue;
            }

            if (kickFirst->endBeats() + 1.0e-6 < autoFirst->endBeats())
                kickOnlyNeverShorter = false;

            if (autoFirst->endBeats() < 0.99)
            {
                ++autoCut;

                if (kickFirst->endBeats() > 1.0)
                    ++kickOnlyRings;
            }

            if (std::abs (players::beatsToMs (kickFirst->startBeats, bpm)) > 20.0)
                kickOnlyOnKick = false;
        }

        check ("BassGen_KickOnlyLock keeps the opening note through the backbeat snare ("
                   + juce::String (kickOnlyRings) + " of " + juce::String (autoCut)
                   + " automatic cuts ring on, no seed gets shorter)",
               autoCut > 0 && kickOnlyRings > 0 && kickOnlyNeverShorter);
        check ("BassGen_KickOnlyLock the opening note sits on the kick", kickOnlyOnKick);
    }

    // snareSpace: snare space for a style that does not ask for it. A ballad keeps a long
    // opening note, which the forced snare space cuts before beat 2.
    {
        BandContext ctx = makeContext (8.0, bpm);

        RhythmOnset kick;
        kick.gridBeat = 0.0;
        kick.beat = 0.0;
        kick.kick = 1.0f;
        ctx.followRhythm.push_back (kick);

        RhythmOnset snare;
        snare.gridBeat = 1.0;
        snare.beat = 1.0;
        snare.snare = 1.0f;
        ctx.followRhythm.push_back (snare);
        ctx.normalise();

        const auto r = fromRecipe (request ("balladSustain", 502),
                                   { { "followStrength", 0.8 }, { "lockMode", "snareSpace" } });
        const auto notes = notesOf (BassGenerator::generate (r, ctx));
        const auto* first = firstNoteOf (notes);

        check ("BassGen_SnareSpaceOption cuts a ballad note before the backbeat snare ("
                   + juce::String (first != nullptr ? players::beatsToMs (1.0 - first->endBeats(), bpm) : -1000.0, 1)
                   + " ms before beat 2)",
               first != nullptr && first->endBeats() < 1.0);
    }

    // Funk: a backbeat snare the cell leaves empty never gets a bass onset, while the cell's
    // own backbeat hit (step 12 of the tier 0 cell) stays.
    {
        BandContext ctx = makeContext (8.0, bpm);
        ctx.chords = { makeChord (0.0, 8.0, 2, -1, { 0, 3, 7 }) };

        for (int bar = 0; bar < 2; ++bar)
            for (int beat = 0; beat < 4; ++beat)
            {
                RhythmOnset k;
                k.gridBeat = bar * 4.0 + beat;
                k.beat = k.gridBeat;
                k.kick = 1.0f;
                ctx.followRhythm.push_back (k);

                if (beat % 2 == 1)
                {
                    RhythmOnset s;
                    s.gridBeat = k.gridBeat;
                    s.beat = k.gridBeat;
                    s.snare = 1.0f;
                    ctx.followRhythm.push_back (s);
                }
            }

        ctx.normalise();

        const auto r = fromRecipe (request ("funkSlap", 503),
                                   { { "complexity", 0.1 }, { "followStrength", 1.0 }, { "fills", 0.0 } });
        const auto notes = notesOf (BassGenerator::generate (r, ctx));

        bool onsetOnEmptyBackbeat = false;

        for (const auto& n : notes)
        {
            const double toBackbeat = players::beatsToMs (n.startBeats - 1.0, bpm);

            if (toBackbeat > -12.0 && toBackbeat < 12.0)
                onsetOnEmptyBackbeat = true;
        }

        check ("BassGen_FunkBackbeatSpace no bass onset on a backbeat snare the cell leaves empty",
               ! onsetOnEmptyBackbeat && ! notes.empty());
    }
}

// R20 W1 row 30 (B-04) and R20 W3 (B2-07): fixed recipes pin every style's event hash, so a
// change in the generator nobody asked for fails here. The hashes were rebaselined after the
// phase 1 bass work, again after W3: BA2 targets, BA3 Walking 2.0, BA4 vocabulary and
// mutations, BA7 phrase arc and pickups, BA8 meter-aware cells and the published swing, and
// again after B3-02 and B3-03: 808 repeats, the pump and sequenced styles and the four new
// styles.
void testStyleGoldenHashes (const CheckFn& check)
{
    struct Golden
    {
        const char* style;
        std::uint32_t seed;
        const char* hash;
    };

    const Golden cases[] = {
        { "rockFinger", 601, "9aadff23b0f443aa" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "indiePick", 601, "7dc22d8a6f2054f6" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "popModern", 601, "c8e40c19f74ca1ea" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "funkSlap", 601, "75febd1bdcb8f679" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "motownSoul", 601, "33be571bb7f30f4e" },
        { "uprightJazz", 601, "8926fb0bf0ba7ce6" },
        { "discoOctave", 601, "9c07a5bb70926e8a" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "synth808", 601, "1e05254c345e3e33" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "balladSustain", 601, "2289f98f80c10b02" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "reggaeOneDrop", 601, "dce3bf9ace103834" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "countryTwoBeat", 601, "53da708128f09b0f" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "latinTumbao", 601, "69ddfdf4bca9d7cf" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "pump", 601, "065c70019abf920d" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "sequenced", 601, "3938984af5451e48" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "neoSoul", 601, "bf95d0f01668b535" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "gospel", 601, "33c2e860eefbf9d1" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "afrobeat", 601, "db53be9e11b270c8" }, // N4: figure memory, on purpose (the bass repeats its figure)
        { "jazzTwoFeel", 601, "1fbb45b4c0b2aeeb" },
    };

    const int caseCount = static_cast<int> (sizeof (cases) / sizeof (cases[0]));
    int matched = 0;

    for (const auto& golden : cases)
    {
        BandContext ctx = makeContext (8.0);
        ctx.pocket.bandSeed = 4242;
        ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                       makeChord (4.0, 8.0, 9, -1, { 0, 3, 7 }) };

        for (int bar = 0; bar < 2; ++bar)
        {
            const double kickGrids[] = { 0.0, 1.5, 2.0, 2.75 };
            int k = 0;

            for (const double grid : kickGrids)
            {
                RhythmOnset kick;
                kick.gridBeat = bar * 4.0 + grid;
                kick.offsetMs = (k % 2 == 0 ? 6.0 : -4.0);
                kick.beat = kick.gridBeat + players::msToBeats (kick.offsetMs, 120.0);
                kick.kick = 1.0f;
                ctx.followRhythm.push_back (kick);
                ++k;
            }

            for (const double grid : { 1.0, 3.0 })
            {
                RhythmOnset snare;
                snare.gridBeat = bar * 4.0 + grid;
                snare.beat = snare.gridBeat;
                snare.snare = 1.0f;
                ctx.followRhythm.push_back (snare);
            }
        }

        ctx.normalise();

        BassRequest r = request (golden.style, golden.seed);
        r.bars = 2;
        r.humanize = 0.35;
        r.followStrength = 0.85;
        r.fills = 0.0;
        const auto hash = playerEventsHash (BassGenerator::generate (r, ctx));
        const bool ok = hash == juce::String (golden.hash);

        check (juce::String ("BassGen_StyleGoldenHashes ") + golden.style + " actual " + hash, ok);

        if (ok)
            ++matched;
    }

    check ("BassGen_StyleGoldenHashes every style keeps its golden hash", matched == caseCount);
}

void testGoldenHash (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.normalise();

    BassRequest r = request ("rockFinger", 11);
    const auto a = BassGenerator::generate (r, ctx);
    const auto b = BassGenerator::generate (r, ctx);
    check ("BassGen_GoldenHashDeterministicAndFillLocal same request same hash",
           playerEventsHash (a) == playerEventsHash (b));

    BassRequest other = r;
    other.seed = 12;
    check ("BassGen_GoldenHashDeterministicAndFillLocal different seed changes hash",
           playerEventsHash (a) != playerEventsHash (BassGenerator::generate (other, ctx)));

    BassRequest noFills = r;
    noFills.fills = 0.0;
    BassRequest manyFills = r;
    manyFills.fills = 0.9;

    auto early = [] (const std::vector<PlayerEvent>& events)
    {
        std::vector<PlayerEvent> result;

        for (const auto& e : events)
            if (e.startBeats < 12.0)
                result.push_back (e);

        return result;
    };

    const auto x = early (BassGenerator::generate (noFills, ctx));
    const auto y = early (BassGenerator::generate (manyFills, ctx));
    check ("BassGen_GoldenHashDeterministicAndFillLocal fills leave bars 0..2 identical",
           playerEventsToCanonicalText (x) == playerEventsToCanonicalText (y));
}

void testSlashChord (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 4.0, 9, -1, { 0, 3, 7, 10 }),
                   makeChord (4.0, 8.0, 2, 6, { 0, 4, 7 }),
                   makeChord (8.0, 12.0, 7, -1, { 0, 4, 7 }),
                   makeChord (12.0, 16.0, 0, -1, { 0, 4, 7 }) };
    ctx.normalise();

    BassRequest r = request ("motownSoul", 21);
    r.melody = 0.9;
    r.complexity = 0.6;
    const auto notes = notesOf (BassGenerator::generate (r, ctx));

    const PlayerEvent* nearest = nullptr;

    for (const auto& n : notes)
        if (nearest == nullptr || std::abs (n.startBeats - 4.0) < std::abs (nearest->startBeats - 4.0))
            nearest = &n;

    check ("BassGen_SlashChordAnchorsAndAnticipatesNextChord beat 4 note is F sharp",
           nearest != nullptr && std::abs (nearest->startBeats - 4.0) < ms (30.0, 120.0)
               && pcOf (nearest->pitch) == 6);

    int checked = 0;
    int violations = 0;

    for (const double change : { 4.0, 8.0, 12.0 })
    {
        const ChordSpan& next = ctx.chordAt (change);

        for (const auto& n : notes)
        {
            if (n.startBeats < change - 0.5 || n.startBeats >= change || n.endBeats() <= change)
                continue;

            ++checked;
            const int pc = pcOf (n.pitch);
            const auto tones = next.pitchClasses();
            const bool inChord = std::find (tones.begin(), tones.end(), pc) != tones.end();
            const int anchorPc = next.anchorPc();
            const bool approach = pcOf (pc - anchorPc) == 1 || pcOf (pc - anchorPc) == 11;

            if (! inChord && ! approach)
                ++violations;
        }
    }

    check ("BassGen_SlashChordAnchorsAndAnticipatesNextChord anticipations are chord tones or approaches",
           checked > 0 && violations == 0);
}

void testKickLock (const CheckFn& check)
{
    const double bpm = 100.0;
    BandContext ctx = makeContext (16.0, bpm);

    const double offsets[] = { 0.0, 1.5, 2.0, 2.75 };

    for (int bar = 0; bar < 4; ++bar)
    {
        for (const double g : offsets)
        {
            RhythmOnset k;
            k.gridBeat = bar * 4.0 + g;
            k.beat = k.gridBeat + ms (6.0, bpm);
            k.offsetMs = 6.0;
            k.kick = 1.0f;
            ctx.followRhythm.push_back (k);
        }

        RhythmOnset first;
        first.gridBeat = bar * 4.0 + 3.5;
        first.beat = bar * 4.0 + 3.5 + ms (6.0, bpm);
        first.offsetMs = 6.0;
        first.kick = 1.0f;
        ctx.followRhythm.push_back (first);

        RhythmOnset second = first;
        second.gridBeat = bar * 4.0 + 3.5;
        second.beat = bar * 4.0 + 3.6 + ms (6.0, bpm);
        ctx.followRhythm.push_back (second);
    }

    ctx.normalise();

    BassRequest r = request ("rockFinger", 31);
    r.followStrength = 0.9;
    const auto events = BassGenerator::generate (r, ctx);
    const auto notes = notesOf (events);

    int kicks = 0;
    int matched = 0;

    for (const auto& k : ctx.followRhythm)
    {
        if (k.kick <= 0.5f)
            continue;

        ++kicks;
        // BA1: a locked note sits on the kick plus the style pocket, within the 12 ms residual window.
        const double performed = k.beat + ms (3.0, bpm);

        for (const auto& n : notes)
            if (n.articulation != "ghost" && std::abs (n.startBeats - performed) < ms (12.0, bpm))
            {
                ++matched;
                break;
            }
    }

    check ("BassGen_LocksToKicksAndHonoursRebounds at least 75 percent of kicks locked",
           kicks > 0 && matched * 4 >= kicks * 3);

    bool doubleViolated = false;

    for (const auto& k : ctx.followRhythm)
    {
        if (std::abs (k.beat - (k.gridBeat + 0.1 + ms (6.0, bpm))) > 1.0e-6)
            continue;

        const double performed = k.beat + ms (2.0, bpm);

        for (const auto& n : notes)
            if (n.articulation != "ghost" && std::abs (n.startBeats - performed) < ms (30.0, bpm))
                doubleViolated = true;
    }

    check ("BassGen_LocksToKicksAndHonoursRebounds no full note on a kick double second hit",
           ! doubleViolated);
}

void testMonophonicAndInRange (const CheckFn& check)
{
    const auto ids = BassGenerator::styleIds();

    bool overlapFree = true;
    bool inRange = true;
    bool lowNoteFound = false;
    juce::String overlapDetail;

    for (const int low : { 28, 23 })
    {
        for (int i = 0; i < ids.size(); ++i)
        {
            BandContext ctx = makeContext (16.0);
            ctx.chords = { makeChord (0.0, 4.0, 4, -1, { 0, 4, 7 }),
                           makeChord (4.0, 8.0, 11, -1, { 0, 4, 7 }),
                           makeChord (8.0, 12.0, 9, -1, { 0, 3, 7 }),
                           makeChord (12.0, 16.0, 4, -1, { 0, 4, 7 }) };
            ctx.normalise();

            BassRequest r = request (ids[i].toRawUTF8(), 41 + static_cast<std::uint32_t> (i));
            r.lowestNote = low;
            const auto notes = notesOf (BassGenerator::generate (r, ctx));

            for (std::size_t n = 0; n < notes.size(); ++n)
            {
                if (notes[n].pitch < low || notes[n].pitch > r.highestNote)
                    inRange = false;

                if (low == 23 && notes[n].pitch < 28 && notes[n].startBeats >= 4.0 && notes[n].startBeats < 8.0)
                    lowNoteFound = true;

                if (n + 1 < notes.size() && notes[n + 1].articulation != "legato")
                    if (notes[n + 1].startBeats - notes[n].endBeats() < ms (11.5, 120.0) - 1.0e-9) {
                        overlapFree = false;

                        if (overlapDetail.isEmpty())
                            overlapDetail = " (" + ids[i] + " low " + juce::String (low)
                                            + " gap " + juce::String ((notes[n + 1].startBeats
                                                                        - notes[n].endBeats()) * 500.0, 4)
                                            + " art " + notes[n + 1].articulation + ")";
                    }
            }
        }
    }

    check ("BassGen_MonophonicAndInRange no overlaps between non legato notes" + overlapDetail, overlapFree);
    check ("BassGen_MonophonicAndInRange every pitch inside the range", inRange);
    check ("BassGen_MonophonicAndInRange lowest 23 with a B chord reaches below 28", lowNoteFound);
}

void testMelodyAndComplexity (const CheckFn& check)
{
    // Eight bars of I vi IV V in C: C, A, F, G.
    const int anchorPcs[] = { 0, 9, 5, 7 };
    BandContext ctx = makeContext (32.0);

    for (int k = 0; k < 8; ++k)
    {
        const int idx = k % 4;
        const int rootPcs[] = { 0, 9, 5, 7 };
        ctx.chords.push_back (makeChord (k * 4.0, k * 4.0 + 4.0, rootPcs[idx],
                                         -1, idx == 1 ? std::vector<int> { 0, 3, 7 } : std::vector<int> { 0, 4, 7 }));
    }

    ctx.normalise();

    BassRequest low = request ("rockFinger", 51);
    low.complexity = 0.6;
    low.melody = 0.1;
    const auto lowNotes = notesOf (BassGenerator::generate (low, ctx));

    int anchorHits = 0;

    for (const auto& n : lowNotes)
    {
        const int idx = static_cast<int> (std::floor (n.startBeats / 4.0)) % 4;
        const int next = (idx + 1) % 4;

        if (pcOf (n.pitch) == anchorPcs[idx] || pcOf (n.pitch) == anchorPcs[next])
            ++anchorHits;
    }

    check ("BassGen_MelodyAndComplexityAreSeparateAxes melody 0.1 keeps anchors",
           ! lowNotes.empty() && anchorHits * 100 >= static_cast<int> (lowNotes.size()) * 95);

    BassRequest high = low;
    high.melody = 0.9;
    const auto highNotes = notesOf (BassGenerator::generate (high, ctx));
    std::set<int> others;

    for (const auto& n : highNotes)
    {
        const int idx = static_cast<int> (std::floor (n.startBeats / 4.0)) % 4;

        if (pcOf (n.pitch) != anchorPcs[idx])
            others.insert (pcOf (n.pitch));
    }

    check ("BassGen_MelodyAndComplexityAreSeparateAxes melody 0.9 gives at least 3 other pitch classes",
           others.size() >= 3);

    BandContext plain = makeContext (16.0);
    plain.normalise();

    BassRequest sparse = request ("rockFinger", 52);
    sparse.melody = 0.5;
    sparse.complexity = 0.1;
    BassRequest dense = sparse;
    dense.complexity = 0.9;

    const auto sparseCount = notesOf (BassGenerator::generate (sparse, plain)).size();
    const auto denseCount = notesOf (BassGenerator::generate (dense, plain)).size();

    check ("BassGen_MelodyAndComplexityAreSeparateAxes complexity 0.1 has far fewer notes",
           sparseCount > 0 && static_cast<double> (denseCount) >= 1.8 * static_cast<double> (sparseCount));
}

void testPitchBend (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                   makeChord (4.0, 8.0, 11, -1, { 0, 4, 7 }),
                   makeChord (8.0, 12.0, 0, -1, { 0, 4, 7 }),
                   makeChord (12.0, 16.0, 11, -1, { 0, 4, 7 }) };
    ctx.normalise();

    bool firstIsCentre = true;
    bool inRange = true;
    bool rampsResolved = true;
    bool lastIsCentre = true;
    int ramps = 0;

    for (const char* style : { "synth808", "motownSoul" })
    {
        BassRequest r = request (style, 61);
        r.slides = 1.0;
        const auto events = BassGenerator::generate (r, ctx);
        const auto bends = bendsOf (events);
        const auto notes = notesOf (events);

        if (bends.empty() || bends.front().startBeats != 0.0 || bends.front().value != 8192)
            firstIsCentre = false;

        for (const auto& b : bends)
            if (b.value < 0 || b.value > 16383)
                inRange = false;

        if (bends.empty() || bends.back().value != 8192)
            lastIsCentre = false;

        for (const auto& n : notes)
        {
            if (n.articulation != "slideIn")
                continue;

            ++ramps;
            double nextStart = 1.0e9;

            for (const auto& m : notes)
                if (m.startBeats > n.startBeats + 1.0e-9)
                    nextStart = std::min (nextStart, m.startBeats);

            bool resolved = false;

            for (const auto& b : bends)
                if (b.value == 8192 && b.startBeats >= n.startBeats - ms (2.0, 120.0) && b.startBeats < nextStart)
                    resolved = true;

            if (! resolved)
                rampsResolved = false;
        }
    }

    check ("BassGen_PitchBendSlidesResetToCentre first event is centre at beat 0", firstIsCentre);
    check ("BassGen_PitchBendSlidesResetToCentre every bend within 0..16383", inRange);
    check ("BassGen_PitchBendSlidesResetToCentre slides exist and each returns before the next note",
           ramps > 0 && rampsResolved);
    check ("BassGen_PitchBendSlidesResetToCentre last bend is centre", lastIsCentre);
}

void testGhosts (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.normalise();

    BassRequest r = request ("funkSlap", 71);
    r.ghostsAndMutes = 0.8;
    const auto notes = notesOf (BassGenerator::generate (r, ctx));

    int ghosts = 0;
    bool shortEnough = true;
    bool quiet = true;
    bool notOnOne = true;

    for (const auto& n : notes)
    {
        if (n.articulation != "ghost")
            continue;

        ++ghosts;

        if (n.lengthBeats >= 0.15)
            shortEnough = false;

        if (n.velocity < 20 || n.velocity > 42)
            quiet = false;

        const double inBar = std::fmod (n.startBeats, 4.0);

        if (inBar < 0.05 || inBar > 4.0 - 0.05)
            notOnOne = false;
    }

    check ("BassGen_GhostsAreShortQuietAndNeverOnTheOne at least 4 ghosts", ghosts >= 4);
    check ("BassGen_GhostsAreShortQuietAndNeverOnTheOne ghosts shorter than 0.15 beats", shortEnough);
    check ("BassGen_GhostsAreShortQuietAndNeverOnTheOne ghost velocity 20..42", quiet);
    check ("BassGen_GhostsAreShortQuietAndNeverOnTheOne no ghost on a bar start", notOnOne);
}

void testTurnaround (const CheckFn& check)
{
    BandContext ctx = makeContext (32.0);
    ctx.sections = { SectionSpan { "Verse", SectionRole::verse, 0.0, 16.0, 0.45 },
                     SectionSpan { "Chorus", SectionRole::chorus, 16.0, 32.0, 0.85 } };
    ctx.chords = { makeChord (0.0, 16.0, 7, -1, { 0, 4, 7 }),
                   makeChord (16.0, 32.0, 0, -1, { 0, 4, 7 }) };
    ctx.normalise();

    BassRequest r = request ("rockFinger", 81);
    r.bars = 8;
    r.fills = 0.8;
    r.melody = 0.9;
    const auto notes = notesOf (BassGenerator::generate (r, ctx));

    const PlayerEvent* last = nullptr;

    for (const auto& n : notes)
        if (n.startBeats < 16.0 && (last == nullptr || n.startBeats > last->startBeats))
            last = &n;

    const int cAnchor = 36;
    check ("BassGen_TurnaroundLeadsIntoNextSection last note before beat 16 near the C anchor",
           last != nullptr && std::abs (last->pitch - cAnchor) <= 2);

    BassRequest none = r;
    none.fills = 0.0;
    const auto plain = notesOf (BassGenerator::generate (none, ctx));

    auto bar3 = [] (const std::vector<PlayerEvent>& events)
    {
        std::vector<PlayerEvent> result;

        for (const auto& e : events)
            if (e.startBeats >= 12.0 && e.startBeats < 16.0)
                result.push_back (e);

        return playerEventsToCanonicalText (result);
    };

    check ("BassGen_TurnaroundLeadsIntoNextSection fills change bar 3",
           bar3 (plain) != bar3 (notes));
}

void testWalking (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.pocket.swing = 0.6;
    ctx.chords = { makeChord (0.0, 4.0, 2, -1, { 0, 3, 7, 10 }),
                   makeChord (4.0, 8.0, 7, -1, { 0, 4, 7, 10 }),
                   makeChord (8.0, 16.0, 0, -1, { 0, 4, 7, 11 }) };
    ctx.normalise();

    BassRequest r = request ("uprightJazz", 91);
    r.complexity = 0.6;
    const auto notes = notesOf (BassGenerator::generate (r, ctx));

    bool onBeats = true;
    int beats = 0;

    for (int beat = 0; beat < 16; ++beat)
    {
        const double swung = ctx.swungBeat (static_cast<double> (beat));
        bool found = false;

        for (const auto& n : notes)
            if (std::abs (n.startBeats - swung) < ms (30.0, 120.0))
            {
                found = true;
                break;
            }

        if (found)
            ++beats;
        else
            onBeats = false;
    }

    check ("BassGen_WalkingBassLandsOnRootsAndApproaches one note per beat in bars 0..3",
           onBeats && beats == 16);

    auto noteAt = [&notes] (double beat) -> const PlayerEvent*
    {
        for (const auto& n : notes)
            if (std::abs (n.startBeats - beat) < ms (30.0, 120.0))
                return &n;

        return nullptr;
    };

    const auto* one = noteAt (0.0);
    const auto* five = noteAt (4.0);
    const auto* eight = noteAt (8.0);
    check ("BassGen_WalkingBassLandsOnRootsAndApproaches chord roots on beat 1",
           one != nullptr && five != nullptr && eight != nullptr
               && pcOf (one->pitch) == 2 && pcOf (five->pitch) == 7 && pcOf (eight->pitch) == 0);

    const auto* approach = noteAt (3.0);
    const int g = five != nullptr ? pcOf (five->pitch) : -1;
    const int d = approach != nullptr ? pcOf (approach->pitch - five->pitch) : -1;
    check ("BassGen_WalkingBassLandsOnRootsAndApproaches beat 4 of bar 0 is a semitone or fifth from G",
           approach != nullptr && g >= 0
               && (d == 1 || d == 11 || d == 5 || d == 7));
}

void testEnergy (const CheckFn& check)
{
    auto render = [] (double energy, const char* role, SectionRole sectionRole)
    {
        BandContext ctx = makeContext (16.0);
        ctx.sections = { SectionSpan { role, sectionRole, 0.0, 16.0, energy } };
        ctx.normalise();

        BassRequest r = request ("rockFinger", 101);
        r.complexity = 0.6;
        return notesOf (BassGenerator::generate (r, ctx));
    };

    const auto verse = render (0.45, "Verse", SectionRole::verse);
    const auto chorus = render (0.85, "Chorus", SectionRole::chorus);

    auto mean = [] (const std::vector<PlayerEvent>& notes)
    {
        double sum = 0.0;

        for (const auto& n : notes)
            sum += n.velocity;

        return notes.empty() ? 0.0 : sum / static_cast<double> (notes.size());
    };

    check ("BassGen_SectionEnergyRaisesDrive chorus velocity at least 5 higher",
           mean (chorus) - mean (verse) >= 5.0);
    check ("BassGen_SectionEnergyRaisesDrive chorus has at least as many notes",
           chorus.size() >= verse.size());
}

void testPresetsAndCatalog (const CheckFn& check)
{
    const BassRequest original = request ("funkSlap", 99);
    const auto first = BassGenerator::requestToVar (original);
    const auto back = BassGenerator::requestFromVar (first);
    check ("BassGen_PresetRoundTripAndStyleCatalog preset round trip",
           juce::JSON::toString (first) == juce::JSON::toString (BassGenerator::requestToVar (back)));

    // W0-9 hides Turkish Pop (Doc's rule), so the listed catalogue is 18 styles. The full
    // table, hidden style included, is still 19 and is what the catalogue checks below walk.
    const auto ids = BassGenerator::styleIds();
    check ("BassGen_PresetRoundTripAndStyleCatalog eighteen listed styles", ids.size() == 18
           && BassGenerator::styleIds (true).size() == 19);

    bool catalogOk = true;
    bool programsOk = true;
    bool generates = true;
    BandContext plain = makeContext (16.0);
    plain.normalise();

    for (int i = 0; i < ids.size(); ++i)
    {
        const auto id = ids[i];

        if (BassGenerator::styleDisplayName (id).isEmpty() || BassGenerator::styleDescription (id).isEmpty()
            || BassGenerator::styleDescription (id).length() >= 90)
            catalogOk = false;

        const int gm = BassGenerator::gmProgramForStyle (id);

        if (gm != 32 && gm != 33 && gm != 34 && gm != 36 && gm != 38)
            programsOk = false;

        if (notesOf (BassGenerator::generate (BassGenerator::defaultsForStyle (id), plain)).empty())
            generates = false;
    }

    check ("BassGen_PresetRoundTripAndStyleCatalog names and descriptions present", catalogOk);
    check ("BassGen_PresetRoundTripAndStyleCatalog GM programs are valid", programsOk);
    check ("BassGen_PresetRoundTripAndStyleCatalog every style generates notes", generates);

    BassRequest unknown = request ("rockFinger", 5);
    unknown.style = "notAStyle";
    check ("BassGen_PresetRoundTripAndStyleCatalog unknown style normalises to rockFinger",
           BassGenerator::normalised (unknown).style == "rockFinger");
}

// Audit32 3.4: BandContext::performedBeat already applies the band feel, so Bass and Keys must not
// subtract their own feel again. Moving one context from feel 0 to feel 1 shifts a note by exactly
// one performed beat feel offset, and both generators shift by the same amount.
void testAudit32FeelAppliedOnce (const CheckFn& check)
{
    constexpr double bpm = 100.0;

    BandContext straight = makeContext (8.0, bpm);
    straight.chords = { makeChord (0.0, 8.0, 0, -1, { 0, 4, 7 }) };
    straight.pocket.feel = 0.0;
    straight.normalise();

    BandContext pushed = straight;
    pushed.pocket.feel = 1.0;

    auto shiftOf = [] (const std::vector<PlayerEvent>& plainEvents,
                       const std::vector<PlayerEvent>& feelEvents, double tempoBpm)
    {
        struct Result
        {
            bool valid = false;
            double ms = 0.0;
            juce::String reason;
        };

        // A note right at the region end can survive in one run only, and Keys interleaves left
        // and right hand notes that can reorder when feel moves them, so pair onsets per pitch.
        std::map<int, std::vector<double>> plainByPitch, feltByPitch;

        for (const auto& n : notesOf (plainEvents))
            plainByPitch[n.pitch].push_back (n.startBeats);

        for (const auto& n : notesOf (feelEvents))
            feltByPitch[n.pitch].push_back (n.startBeats);

        if (plainByPitch.empty() || plainByPitch.size() != feltByPitch.size())
            return Result { false, 0.0, "pitch sets differ" };

        double sum = 0.0;
        int matched = 0;
        int missingPitches = 0;

        for (auto& [pitch, starts] : plainByPitch)
        {
            auto felt = feltByPitch.find (pitch);

            if (felt == feltByPitch.end())
            {
                ++missingPitches;
                continue;
            }

            if (std::abs (static_cast<int> (felt->second.size()) - static_cast<int> (starts.size())) > 1)
                return Result { false, 0.0, "pitch " + juce::String (pitch) + " onsets differ" };

            const auto count = std::min (starts.size(), felt->second.size());

            for (std::size_t i = 0; i < count; ++i)
            {
                // performedBeat clamps at beat 0, so the first onset is not a fair comparison.
                if (starts[i] < 0.25)
                    continue;

                sum += (felt->second[i] - starts[i]) * 60000.0 / tempoBpm;
                ++matched;
            }
        }

        if (missingPitches > 1)
            return Result { false, 0.0, "too many pitches only in one run" };

        if (matched == 0)
            return Result { false, 0.0, "no comparable onsets" };

        return Result { true, sum / static_cast<double> (matched), {} };
    };

    BassRequest bassPlain = request ("rockFinger", 21);
    bassPlain.humanize = 0.0;
    bassPlain.fills = 0.0;
    bassPlain.feel = 0.0;

    BassRequest bassPushed = bassPlain;
    bassPushed.feel = 1.0;

    auto keysPlain = KeysGenerator::defaultsForStyle ("jazzComp");
    keysPlain.seed = 21;
    keysPlain.humanize = 0.0;
    keysPlain.fills = 0.0;
    keysPlain.feel = 0.0;

    auto keysPushed = keysPlain;
    keysPushed.feel = 1.0;

    const auto bassShift = shiftOf (BassGenerator::generate (bassPlain, straight),
                                    BassGenerator::generate (bassPushed, pushed), bpm);
    const auto keysShift = shiftOf (KeysGenerator::generate (keysPlain, straight),
                                    KeysGenerator::generate (keysPushed, pushed), bpm);
    // What the band reference itself says a grid beat should move: one feel offset, not two.
    const double expectedMs =
        (pushed.performedBeat (4.0, 0.0) - straight.performedBeat (4.0, 0.0)) * 60000.0 / bpm;

    const auto detailFor = [&expectedMs] (bool valid, double ms, const juce::String& reason)
    {
        return valid ? " (" + juce::String (ms, 2) + " ms, expected " + juce::String (expectedMs, 2) + ")"
                     : ": " + reason;
    };

    check ("Audit32 3.4 bass shifts by one performed beat feel offset"
               + detailFor (bassShift.valid, bassShift.ms, bassShift.reason),
           bassShift.valid && std::abs (bassShift.ms - expectedMs) <= 0.5);
    check ("Audit32 3.4 keys shifts by one performed beat feel offset"
               + detailFor (keysShift.valid, keysShift.ms, keysShift.reason),
           keysShift.valid && std::abs (keysShift.ms - expectedMs) <= 0.5);
    check ("Audit32 3.4 bass and keys land on the same feel offset"
               + detailFor (keysShift.valid, keysShift.ms - bassShift.ms, keysShift.reason),
           bassShift.valid && keysShift.valid && std::abs (bassShift.ms - keysShift.ms) <= 0.5);
}

// Audit32 3.8: a static chord walked in one direction instead of ping-ponging between the
// root and its neighbour. Eight bars of upright jazz over a static C span at least 5 pitches.
void testAudit32StaticChordWalk (const CheckFn& check)
{
    BandContext ctx = makeContext (32.0);
    ctx.chords = { makeChord (0.0, 32.0, 0, -1, { 0, 4, 7 }) };
    ctx.normalise();

    BassRequest r = request ("uprightJazz", 91);
    r.complexity = 0.6;
    r.fills = 0.0;

    std::set<int> pitches;

    for (const auto& n : notesOf (BassGenerator::generate (r, ctx)))
        pitches.insert (n.pitch);

    check ("Audit32 3.8 walking bass on a static C spans at least 5 pitches", pitches.size() >= 5);
}

// Audit32 3.8: 808 glides may cross the bar line and may span an octave, and the pitch bend
// is signed: a descending slide starts above the target and glides down to centre.
void testAudit32GlideDirection (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
    ctx.normalise();

    int octavePairs = 0;
    int crossBarSlides = 0;
    int crossBarDescendingSlides = 0;
    bool descendingStartsAbove = true;

    for (std::uint32_t seed = 1; seed <= 24; ++seed)
    {
        BassRequest r = request ("synth808", seed);
        r.fills = 0.0;
        r.slides = 1.0;
        const auto events = BassGenerator::generate (r, ctx);
        const auto notes = notesOf (events);
        const auto bends = bendsOf (events);

        for (std::size_t i = 1; i < notes.size(); ++i)
        {
            const auto& prev = notes[i - 1];
            const auto& n = notes[i];
            const int delta = prev.pitch - n.pitch;
            // The 808 plays slightly early or late; the 25 ms tolerance keeps a bar-start note
            // on its own side of the line for the cross-bar check.
            const int prevBar = static_cast<int> (std::floor ((prev.startBeats + 0.05) / 4.0));
            const int bar = static_cast<int> (std::floor ((n.startBeats + 0.05) / 4.0));
            const bool crossBar = prevBar != bar;

            if (delta == 12 && crossBar)
                ++octavePairs;

            if (n.articulation != "slideIn")
                continue;

            if (crossBar)
                ++crossBarSlides;

            int firstBend = -1;

            for (const auto& b : bends)
                if (b.articulation == "slideIn"
                    && b.startBeats >= n.startBeats - ms (2.0, 120.0) - 1.0e-9
                    && b.startBeats <= n.startBeats + 1.0e-9)
                {
                    firstBend = b.value;
                    break;
                }

            if (delta > 0)
            {
                if (firstBend <= 8192)
                    descendingStartsAbove = false;

                if (crossBar && delta == 12)
                    ++crossBarDescendingSlides;
            }
        }
    }

    check ("Audit32 3.8 808 descending octave slides cross the bar line and start above the target",
           octavePairs > 0 && crossBarSlides > 0 && crossBarDescendingSlides > 0 && descendingStartsAbove);
}

// R20 BA1 (T6): a kick-locked note shares part of the kick's own timing and adds a humanized
// residual of its own, so bass and kick breathe together instead of sitting on a fixed flam.
// The spread grows with Humanize and is zero at 0.
void testLockSpread (const CheckFn& check)
{
    constexpr double bpm = 100.0;
    constexpr int bars = 8;

    auto measure = [] (double humanize, double tempo, int barCount, double& sdMs, double& maxMs, int& pairs)
    {
        BandContext ctx = makeContext (barCount * 4.0, tempo);
        ctx.pocket.humanize = humanize;
        ctx.chords = { makeChord (0.0, barCount * 4.0, 0, -1, { 0, 4, 7 }) };

        for (int bar = 0; bar < barCount; ++bar)
        {
            const double grids[] = { 0.0, 1.5, 2.0, 2.75 };
            int k = 0;

            for (const double g : grids)
            {
                RhythmOnset onset;
                onset.gridBeat = bar * 4.0 + g;
                onset.offsetMs = (k % 2 == 0 ? 6.0 : -4.0);
                onset.beat = onset.gridBeat + players::msToBeats (onset.offsetMs, tempo);
                onset.kick = 1.0f;
                ctx.followRhythm.push_back (onset);
                ++k;
            }
        }

        ctx.normalise();

        BassRequest r = request ("rockFinger", 301);
        r.bars = barCount;
        r.humanize = humanize;
        r.followStrength = 1.0;
        r.fills = 0.0;
        const auto notes = notesOf (BassGenerator::generate (r, ctx));

        double sum = 0.0;
        double sumSq = 0.0;
        maxMs = 0.0;
        pairs = 0;

        for (const auto& n : notes)
        {
            if (n.articulation == "ghost")
                continue;

            const RhythmOnset* nearest = nullptr;
            double best = 1.0e9;

            for (const auto& kick : ctx.followRhythm)
            {
                const double d = std::abs (players::beatsToMs (n.startBeats - kick.beat, tempo));

                if (d < best)
                {
                    best = d;
                    nearest = &kick;
                }
            }

            if (nearest == nullptr || best > 30.0)
                continue;

            const double diff = players::beatsToMs (n.startBeats - nearest->beat, tempo);
            sum += diff;
            sumSq += diff * diff;
            maxMs = std::max (maxMs, std::abs (diff));
            ++pairs;
        }

        if (pairs > 1)
        {
            const double mean = sum / static_cast<double> (pairs);
            sdMs = std::sqrt (std::max (0.0, sumSq / static_cast<double> (pairs) - mean * mean));
        }
        else
        {
            sdMs = 0.0;
        }
    };

    double sdHalf = 0.0;
    double maxHalf = 0.0;
    double sdZero = 0.0;
    double maxZero = 0.0;
    int half = 0;
    int zero = 0;
    measure (0.5, bpm, bars, sdHalf, maxHalf, half);
    measure (0.0, bpm, bars, sdZero, maxZero, zero);

    check ("BassGen_LockSpread at humanize 0.5 the bass minus kick SD is 1 to 6 ms ("
               + juce::String (sdHalf, 2) + " ms over " + juce::String (half) + " notes)",
           half >= 24 && sdHalf >= 1.0 && sdHalf <= 6.0);
    check ("BassGen_LockSpread at humanize 0 the bass sits on the kick, SD under 0.5 ms ("
               + juce::String (sdZero, 2) + " ms over " + juce::String (zero) + " notes)",
           zero >= 24 && sdZero < 0.5);
    check ("BassGen_LockSpread the lock residual stays under 12 ms ("
               + juce::String (maxHalf, 2) + " and " + juce::String (maxZero, 2) + " ms)",
           maxHalf <= 12.0 + 1.0e-6 && maxZero <= 12.0 + 1.0e-6);
}

//==============================================================================
// Plan 22 phase 2, Stream B: R20 BA2, BA3, BA4, BA7, BA8 and the published swing.

// R20 BA2: every chord change gets a target and a weighted approach. The distribution is
// measured over 200 seeded changes per style against the report's own table.
void testTargetApproachPlanning (const CheckFn& check)
{
    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                   makeChord (4.0, 8.0, 5, -1, { 0, 4, 7 }),
                   makeChord (8.0, 12.0, 7, -1, { 0, 4, 7 }),
                   makeChord (12.0, 16.0, 9, -1, { 0, 3, 7 }) };
    ctx.normalise();

    const char* const kinds[6] = { "chromaticBelow", "chromaticAbove", "scaleStep",
                                   "dominant", "octave", "enclosure" };

    struct Column
    {
        const char* style;
        double weight[6];
    };

    // The BA2 table exactly as the brief lists it, so the test does not read the generator's copy.
    const Column columns[5] = {
        { "rockFinger",     { 0.15, 0.05, 0.30, 0.30, 0.20, 0.00 } },
        { "motownSoul",     { 0.30, 0.10, 0.25, 0.20, 0.10, 0.05 } },
        { "funkSlap",       { 0.25, 0.15, 0.15, 0.15, 0.20, 0.10 } },
        { "uprightJazz",    { 0.30, 0.20, 0.15, 0.15, 0.00, 0.20 } },
        { "countryTwoBeat", { 0.10, 0.00, 0.40, 0.40, 0.10, 0.00 } }
    };

    for (const auto& column : columns)
    {
        int counts[6] = { 0, 0, 0, 0, 0, 0 };
        int total = 0;

        for (std::uint32_t seed = 1; seed <= 67; ++seed)
        {
            BassRequest r = request (column.style, seed);
            r.melody = 0.8;
            r.fills = 0.0;

            for (const auto& plan : BassGenerator::planApproaches (r, ctx))
            {
                for (int k = 0; k < 6; ++k)
                    if (plan.kind == kinds[k])
                        ++counts[k];

                ++total;
            }
        }

        double maxDeviation = 0.0;

        for (int k = 0; k < 6; ++k)
        {
            const double share = total > 0 ? static_cast<double> (counts[k]) / static_cast<double> (total) : 0.0;
            maxDeviation = std::max (maxDeviation, std::abs (share - column.weight[k]));
        }

        check ("BassGen_TargetApproachDistribution " + juce::String (column.style)
                   + " within 0.05 of the BA2 weights over " + juce::String (total)
                   + " changes (max deviation " + juce::String (maxDeviation, 3) + ")",
               total >= 200 && maxDeviation <= 0.05 + 1.0e-9);
    }

    // Melody below 0.4 forces none: the approach repeats the root.
    bool forcedNone = true;

    for (std::uint32_t seed = 1; seed <= 12; ++seed)
    {
        BassRequest r = request ("motownSoul", seed);
        r.melody = 0.2;

        for (const auto& plan : BassGenerator::planApproaches (r, ctx))
            if (plan.kind != "none" || plan.approachPitch != plan.targetPitch)
                forcedNone = false;
    }

    check ("BassGen_TargetApproachDistribution melody under 0.4 forces none and repeats the root", forcedNone);

    // Melody high sometimes targets the third or the fifth.
    int nonRootTargets = 0;
    int targetPlans = 0;

    for (std::uint32_t seed = 1; seed <= 40; ++seed)
    {
        BassRequest r = request ("motownSoul", seed);
        r.melody = 0.95;

        for (const auto& plan : BassGenerator::planApproaches (r, ctx))
        {
            ++targetPlans;

            if (pcOf (plan.targetPitch) != ctx.chordAt (plan.changeBeat).anchorPc())
                ++nonRootTargets;
        }
    }

    check ("BassGen_TargetApproachDistribution melody 0.95 targets the third or fifth sometimes ("
               + juce::String (nonRootTargets) + " of " + juce::String (targetPlans) + ")",
           targetPlans > 100 && nonRootTargets * 10 >= targetPlans * 2);

    // The plan is what the line plays: the change note is T and the last note of the beat
    // before it is the planned approach.
    BassRequest applied = request ("motownSoul", 33);
    applied.humanize = 0.0;
    applied.fills = 0.0;
    applied.melody = 0.8;
    const auto plans = BassGenerator::planApproaches (applied, ctx);
    const auto notes = notesOf (BassGenerator::generate (applied, ctx));

    int changeNotes = 0;
    int approachNotes = 0;
    int wrongPitch = 0;

    for (const auto& plan : plans)
    {
        const PlayerEvent* target = nullptr;
        const PlayerEvent* approach = nullptr;

        for (const auto& n : notes)
        {
            if (std::abs (n.startBeats - plan.changeBeat) < 0.02)
                target = &n;

            if (n.startBeats >= plan.changeBeat - 1.0 - 0.02 && n.startBeats <= plan.changeBeat - 0.02
                && n.endBeats() <= plan.changeBeat + 0.02)
                approach = &n;
        }

        if (target != nullptr)
        {
            ++changeNotes;

            if (target->pitch != plan.targetPitch)
                ++wrongPitch;
        }

        if (approach != nullptr)
        {
            ++approachNotes;

            if (approach->pitch != plan.approachPitch)
                ++wrongPitch;
        }
    }

    check ("BassGen_TargetApproachApplied the change note is the target and the last beat note the approach ("
               + juce::String (changeNotes) + " changes, " + juce::String (approachNotes)
               + " approaches, " + juce::String (wrongPitch) + " wrong)",
           changeNotes >= 2 && approachNotes >= 1 && wrongPitch == 0);
}

// R20 BA3: Walking 2.0. Target first, then the trajectory, with the BA2 jazz column into the
// next beat 1, two feel at low energy and a triplet skip pickup.
void testWalkingTwoPointOh (const CheckFn& check)
{
    auto makeWalkContext = [] (double energy, SectionRole role)
    {
        BandContext ctx = makeContext (32.0);
        ctx.sections = { SectionSpan { "Part", role, 0.0, 32.0, energy } };
        ctx.chords = { makeChord (0.0, 8.0, 0, -1, { 0, 4, 7, 11 }),
                       makeChord (8.0, 16.0, 5, -1, { 0, 4, 7, 10 }),
                       makeChord (16.0, 24.0, 7, -1, { 0, 4, 7, 10 }),
                       makeChord (24.0, 32.0, 0, -1, { 0, 4, 7, 11 }) };
        ctx.normalise();
        return ctx;
    };

    const auto four = makeWalkContext (0.6, SectionRole::verse);

    BassRequest r = request ("uprightJazz", 91);
    r.complexity = 0.6;
    r.fills = 0.0;
    const auto notes = notesOf (BassGenerator::generate (r, four));

    auto noteAt = [&notes] (double beat) -> const PlayerEvent*
    {
        for (const auto& n : notes)
            if (std::abs (n.startBeats - beat) < 0.06)
                return &n;

        return nullptr;
    };

    int barsChecked = 0;
    int passingOk = 0;
    int thirdOk = 0;
    int fourthChecked = 0;
    int fourthOk = 0;
    int noRepeatOk = 0;
    int beatOneChordTone = 0;
    int beatOneCount = 0;

    for (int bar = 0; bar < 8; ++bar)
    {
        const double base = bar * 4.0;
        const auto* one = noteAt (base);
        const auto* two = noteAt (base + 1.0);
        const auto* three = noteAt (base + 2.0);
        const auto* fourNote = noteAt (base + 3.0);
        const auto* nextOne = noteAt (base + 4.0);

        if (one != nullptr)
        {
            ++beatOneCount;
            const auto tones = four.chordAt (base).pitchClasses();

            if (std::find (tones.begin(), tones.end(), pcOf (one->pitch)) != tones.end())
                ++beatOneChordTone;
        }

        if (one == nullptr || two == nullptr || three == nullptr || fourNote == nullptr)
            continue;

        ++barsChecked;

        const int low = std::min (one->pitch, three->pitch);
        const int high = std::max (one->pitch, three->pitch);
        const bool between = two->pitch > low && two->pitch < high;
        const bool chromaticPair = std::abs (three->pitch - one->pitch) == 2
                                   && std::abs (two->pitch - one->pitch) == 1;

        if (between || chromaticPair)
            ++passingOk;

        const auto& chord = four.chordAt (base + 2.0);
        const int relative = pcOf (three->pitch - chord.rootPc);
        const int third = chord.third();
        const int fifth = chord.fifth();
        const int seventh = chord.seventh();

        if ((third >= 0 && relative == third) || relative == fifth
            || (seventh >= 0 && relative == seventh))
            ++thirdOk;

        if (nextOne != nullptr)
        {
            ++fourthChecked;
            const int interval = std::abs (fourNote->pitch - nextOne->pitch);

            if (interval == 1 || interval == 2 || interval == 5 || interval == 7)
                ++fourthOk;

            if (one->pitch != two->pitch && two->pitch != three->pitch
                && three->pitch != fourNote->pitch && fourNote->pitch != nextOne->pitch)
                ++noRepeatOk;
        }
    }

    check ("BassGen_WalkingTwoPointOh four feel has one note per beat in eight bars ("
               + juce::String (barsChecked) + ")", barsChecked >= 7);
    check ("BassGen_WalkingTwoPointOh every beat 1 is a chord tone ("
               + juce::String (beatOneChordTone) + " of " + juce::String (beatOneCount) + ")",
           beatOneCount >= 7 && beatOneChordTone == beatOneCount);
    check ("BassGen_WalkingTwoPointOh beat 2 is a passing tone between beats 1 and 3 ("
               + juce::String (passingOk) + " of " + juce::String (barsChecked) + ")",
           barsChecked >= 7 && passingOk == barsChecked);
    check ("BassGen_WalkingTwoPointOh beat 3 is a third, fifth or seventh ("
               + juce::String (thirdOk) + " of " + juce::String (barsChecked) + ")",
           barsChecked >= 7 && thirdOk == barsChecked);
    check ("BassGen_WalkingTwoPointOh beat 4 resolves within two semitones or a fifth ("
               + juce::String (fourthOk) + " of " + juce::String (fourthChecked) + ")",
           fourthChecked >= 7 && fourthOk * 10 >= fourthChecked * 9);
    check ("BassGen_WalkingTwoPointOh no repeated pitch on consecutive beats ("
               + juce::String (noRepeatOk) + " of " + juce::String (fourthChecked) + ")",
           fourthChecked >= 7 && noRepeatOk == fourthChecked);

    // Two feel at low energy: two half notes in the first three beats of every bar.
    struct FeelCount
    {
        int bars = 0;
        int barsWithTwo = 0;
        juce::String counts;
    };

    auto countInFirstThreeBeats = [] (const std::vector<PlayerEvent>& events)
    {
        FeelCount result;

        for (int bar = 0; bar < 8; ++bar)
        {
            const double base = bar * 4.0;
            int count = 0;

            for (int beat = 0; beat < 4; ++beat)
            {
                bool present = false;

                for (const auto& n : events)
                    if (std::abs (n.startBeats - (base + beat)) < 0.12)
                        present = true;

                if (present && beat < 3)
                    ++count;
            }

            ++result.bars;
            result.counts += juce::String (count);

            if (count == 2)
                ++result.barsWithTwo;
        }

        return result;
    };

    const auto two = makeWalkContext (0.2, SectionRole::verse);
    BassRequest low = request ("uprightJazz", 92);
    low.complexity = 0.6;
    low.fills = 0.0;
    const auto twoFeel = countInFirstThreeBeats (notesOf (BassGenerator::generate (low, two)));
    check ("BassGen_WalkingTwoPointOh two feel at low energy has half notes ("
               + juce::String (twoFeel.barsWithTwo) + " of " + juce::String (twoFeel.bars)
               + " bars, counts " + twoFeel.counts + ")",
           twoFeel.barsWithTwo >= 6);

    const auto fourFeel = countInFirstThreeBeats (notes);
    check ("BassGen_WalkingTwoPointOh four feel at higher energy keeps one note per beat ("
               + juce::String (fourFeel.barsWithTwo) + " of " + juce::String (fourFeel.bars)
               + " bars, counts " + fourFeel.counts + ")",
           fourFeel.bars >= 8 && fourFeel.barsWithTwo == 0);

    const auto chorus = makeWalkContext (0.2, SectionRole::chorus);
    const auto chorusFeel = countInFirstThreeBeats (notesOf (BassGenerator::generate (low, chorus)));
    check ("BassGen_WalkingTwoPointOh a chorus at the same energy plays four feel ("
               + juce::String (chorusFeel.barsWithTwo) + " of " + juce::String (chorusFeel.bars)
               + " bars, counts " + chorusFeel.counts + ")",
           chorusFeel.bars >= 8 && chorusFeel.barsWithTwo == 0);

    // The triplet skip pickup appears at 0.3 x Complexity.
    int pickupBars = 0;

    for (std::uint32_t seed = 1; seed <= 24; ++seed)
    {
        BassRequest skip = request ("uprightJazz", seed);
        skip.complexity = 0.45;
        skip.fills = 0.0;
        const auto events = notesOf (BassGenerator::generate (skip, two));

        for (int bar = 0; bar < 8; ++bar)
        {
            const double from = bar * 4.0 + 3.05;
            int inLastBeat = 0;

            for (const auto& n : events)
                if (n.startBeats >= from && n.startBeats < from + 0.9)
                    ++inLastBeat;

            if (inLastBeat >= 2)
                ++pickupBars;
        }
    }

    check ("BassGen_WalkingTwoPointOh the triplet skip pickup appears at low energy ("
               + juce::String (pickupBars) + " bars over 24 seeds)", pickupBars >= 6);
}

// R20 BA4: six to eight cells per tier per style, and deterministic mutations that never touch
// an anchor.
void testVocabularyAndVariation (const CheckFn& check)
{
    bool countsOk = true;
    juce::String countsDetail;

    for (const auto& id : BassGenerator::styleIds())
    {
        if (id == "uprightJazz" || id == "jazzTwoFeel")
        {
            if (BassGenerator::grooveCellCount (id, 0) != 0 || BassGenerator::grooveCellCount (id, 2) != 0)
                countsOk = false;

            continue;
        }

        for (int tier = 0; tier < 3; ++tier)
        {
            const int count = BassGenerator::grooveCellCount (id, tier);

            if (count < 6 || count > 8)
            {
                countsOk = false;
                countsDetail += " " + id + "/" + juce::String (tier) + "=" + juce::String (count);
            }
        }
    }

    check ("BassGen_Vocabulary six to eight cells per tier per style" + countsDetail, countsOk);

    BandContext ctx = makeContext (64.0);
    ctx.chords = { makeChord (0.0, 64.0, 0, -1, { 0, 4, 7 }) };
    ctx.normalise();

    auto barTexts = [] (const std::vector<PlayerEvent>& events)
    {
        std::map<int, juce::String> bars;

        for (const auto& n : events)
        {
            const int bar = static_cast<int> (std::floor ((n.startBeats + 0.06) / 4.0));
            const int slot = static_cast<int> (std::llround ((n.startBeats - bar * 4.0) * 4.0));
            bars[bar] += juce::String (slot) + ":" + juce::String (n.pitch)
                         + (n.articulation == "ghost" ? "x" : "") + ";";
        }

        return bars;
    };

    BassRequest plain = request ("rockFinger", 77);
    plain.fills = 0.0;
    plain.complexity = 0.1;
    plain.ghostsAndMutes = 0.0;
    plain.octaves = 0.0;
    plain.humanize = 0.0;
    BassRequest varied = plain;
    varied.variation = 1.0;

    const auto plainNotes = notesOf (BassGenerator::generate (plain, ctx));
    const auto variedNotes = notesOf (BassGenerator::generate (varied, ctx));
    const auto plainBars = barTexts (plainNotes);
    const auto variedBars = barTexts (variedNotes);

    std::set<juce::String> plainSet, variedSet;

    for (const auto& entry : plainBars)
        plainSet.insert (entry.second);

    for (const auto& entry : variedBars)
        variedSet.insert (entry.second);

    check ("BassGen_VariationMutations variation raises the distinct bar count ("
               + juce::String (plainSet.size()) + " to " + juce::String (variedSet.size()) + ")",
           variedSet.size() > plainSet.size());

    int changedBars = 0;

    for (int bar = 0; bar < 16; ++bar)
    {
        const auto plainBar = plainBars.find (bar);
        const auto variedBar = variedBars.find (bar);

        if (plainBar != plainBars.end() && variedBar != variedBars.end()
            && plainBar->second != variedBar->second)
            ++changedBars;
    }

    check ("BassGen_VariationMutations mutations really change bars (" + juce::String (changedBars)
               + " of 16)", changedBars >= 2);

    bool anchorsSame = true;
    int anchorsChecked = 0;
    juce::String anchorDetail;

    for (int bar = 0; bar < 16; ++bar)
    {
        const double start = bar * 4.0;
        const PlayerEvent* plainAnchor = nullptr;
        const PlayerEvent* variedAnchor = nullptr;

        for (const auto& n : plainNotes)
            if (std::abs (n.startBeats - start) < 0.03)
            {
                plainAnchor = &n;
                break;
            }

        for (const auto& n : variedNotes)
            if (std::abs (n.startBeats - start) < 0.03)
            {
                variedAnchor = &n;
                break;
            }

        // 2H-A06: a tie over the bar line sounds the anchor through the line instead of
        // retriggering it, so a note crossing the start is the anchor.
        if (variedAnchor == nullptr)
            for (const auto& n : variedNotes)
                if (n.startBeats < start - 0.03 && n.startBeats + n.lengthBeats > start + 0.03)
                {
                    variedAnchor = &n;
                    break;
                }

        if (plainAnchor == nullptr || variedAnchor == nullptr)
        {
            anchorsSame = false;
            anchorDetail += " missing@" + juce::String (bar);
            continue;
        }

        ++anchorsChecked;

        if (plainAnchor->pitch != variedAnchor->pitch)
        {
            anchorsSame = false;
            anchorDetail += " bar" + juce::String (bar) + ":" + juce::String (plainAnchor->pitch)
                            + "/" + juce::String (variedAnchor->pitch);
        }
    }

    check ("BassGen_VariationMutations anchors never mutate (" + juce::String (anchorsChecked)
               + " bar starts)" + anchorDetail, anchorsSame && anchorsChecked == 16);
}

// R20 BA7: the phrase arc, optional pickup hits on 2 and 4, and the per-style dead note table.
void testPhraseArcPickupsAndDeadVelocities (const CheckFn& check)
{
    BandContext longCtx = makeContext (64.0);
    longCtx.chords = { makeChord (0.0, 64.0, 0, -1, { 0, 4, 7 }) };
    longCtx.normalise();

    BassRequest r = request ("rockFinger", 88);
    r.complexity = 0.45;
    r.humanize = 0.0;
    r.fills = 0.0;
    const auto notes = notesOf (BassGenerator::generate (r, longCtx));

    double positionSum[4] = { 0.0, 0.0, 0.0, 0.0 };
    int positionCount[4] = { 0, 0, 0, 0 };

    for (const auto& n : notes)
    {
        const int bar = static_cast<int> (std::floor (n.startBeats / 4.0 + 1.0e-6));

        if (bar < 0)
            continue;

        const int position = bar % 4;
        positionSum[position] += n.velocity;
        ++positionCount[position];
    }

    double positionMean[4] = { 0.0, 0.0, 0.0, 0.0 };

    for (int i = 0; i < 4; ++i)
        positionMean[i] = positionCount[i] > 0 ? positionSum[i] / static_cast<double> (positionCount[i]) : 0.0;

    check ("BassGen_PhraseArc the arc peaks in the middle of the phrase ("
               + juce::String (positionMean[0], 2) + ", " + juce::String (positionMean[1], 2) + ", "
               + juce::String (positionMean[2], 2) + ", " + juce::String (positionMean[3], 2) + ")",
           positionMean[1] > positionMean[0] + 1.2
               && positionMean[2] > positionMean[0] + 1.2);

    BandContext shortCtx = makeContext (16.0);
    shortCtx.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
    shortCtx.normalise();

    auto pickupOnsets = [&shortCtx] (bool on)
    {
        BassRequest p = request ("balladSustain", 12);
        p.fills = 0.0;
        p.humanize = 0.0;
        p.pickupHits = on;
        int count = 0;

        for (const auto& n : notesOf (BassGenerator::generate (p, shortCtx)))
        {
            const double inBar = std::fmod (n.startBeats, 4.0);

            // Pickups land on the eighth before beats 2 and 4, at 0.5 and 2.5 of the bar.
            if (std::abs (inBar - 0.5) < 0.06 || std::abs (inBar - 2.5) < 0.06)
                ++count;
        }

        return count;
    };

    const int pickupsOn = pickupOnsets (true);
    const int pickupsOff = pickupOnsets (false);
    check ("BassGen_PickupHits pickup hits land before 2 and 4 (" + juce::String (pickupsOn)
               + " on, " + juce::String (pickupsOff) + " off)",
           pickupsOn >= 6 && pickupsOn > pickupsOff);

    auto deadVelocity = [&shortCtx] (const char* style)
    {
        BassRequest d = request (style, 55);
        d.ghostsAndMutes = 1.0;
        d.fills = 0.0;
        double sum = 0.0;
        int count = 0;

        for (const auto& n : notesOf (BassGenerator::generate (d, shortCtx)))
            if (n.articulation == "ghost")
            {
                sum += n.velocity;
                ++count;
            }

        return count > 0 ? sum / static_cast<double> (count) : 0.0;
    };

    const double funkDead = deadVelocity ("funkSlap");
    const double balladDead = deadVelocity ("balladSustain");
    check ("BassGen_DeadNoteVelocityTable funk dead notes are louder than ballad ones ("
               + juce::String (funkDead, 1) + " vs " + juce::String (balladDead, 1) + ")",
           funkDead > balladDead + 4.0);
}

// R20 BA8 (fixes B8): cells work in 3/4, 6/8, 12/8 and 5/4. Notes stay inside their bar, the
// root falls on every downbeat, the compound pulse keeps its fifth and a 4/4 cell never wraps.
void testMeterAwareCells (const CheckFn& check)
{
    struct Case
    {
        const char* name;
        int beatsPerBar;
        double beatUnit;
        double length;
        double barLength;
    };

    const Case cases[4] = {
        { "3/4", 3, 1.0, 12.0, 3.0 },
        { "6/8", 6, 0.5, 12.0, 3.0 },
        { "12/8", 12, 0.5, 24.0, 6.0 },
        { "5/4", 5, 1.0, 20.0, 5.0 }
    };

    for (const auto& c : cases)
    {
        BandContext ctx = makeContext (c.length);
        ctx.pocket.beatsPerBar = c.beatsPerBar;
        ctx.pocket.beatUnit = c.beatUnit;
        ctx.chords = { makeChord (0.0, c.length, 0, -1, { 0, 4, 7 }) };
        ctx.normalise();

        BassRequest r = request ("rockFinger", 123);
        r.complexity = 0.6;
        r.humanize = 0.0;
        r.fills = 0.0;
        const auto notes = notesOf (BassGenerator::generate (r, ctx));
        const int bars = static_cast<int> (std::llround (c.length / c.barLength));

        bool insideBars = true;
        bool rootsOnDownbeats = true;

        for (const auto& n : notes)
        {
            const int bar = static_cast<int> (std::floor ((n.startBeats + 0.06) / c.barLength));
            const double barEnd = (bar + 1) * c.barLength;

            if (n.endBeats() > barEnd + 0.08)
                insideBars = false;
        }

        for (int bar = 0; bar < bars; ++bar)
        {
            const double start = bar * c.barLength;
            bool root = false;

            for (const auto& n : notes)
                if (std::abs (n.startBeats - start) < 0.06 && pcOf (n.pitch) == 0)
                    root = true;

            if (! root)
                rootsOnDownbeats = false;
        }

        check (juce::String ("BassGen_MeterAwareCells ") + c.name + " keeps notes inside bars",
               insideBars && ! notes.empty());
        check (juce::String ("BassGen_MeterAwareCells ") + c.name + " puts the root on every downbeat",
               rootsOnDownbeats && bars >= 4);

        if (std::string (c.name) == "6/8" || std::string (c.name) == "12/8")
        {
            bool fifthOnSecondPulse = true;

            for (int bar = 0; bar < bars; ++bar)
            {
                const double pulse = bar * c.barLength + 1.5;
                bool fifth = false;

                for (const auto& n : notes)
                    if (std::abs (n.startBeats - pulse) < 0.06 && pcOf (n.pitch) == 7)
                        fifth = true;

                if (! fifth)
                    fifthOnSecondPulse = false;
            }

            check (juce::String ("BassGen_MeterAwareCells ") + c.name
                       + " puts the fifth on the second dotted quarter pulse", fifthOnSecondPulse);
        }

        if (std::string (c.name) == "5/4")
        {
            bool approachOnLastPulse = true;

            for (int bar = 0; bar < bars; ++bar)
            {
                const double lastPulse = bar * c.barLength + 4.0;
                bool approach = false;

                for (const auto& n : notes)
                    if (std::abs (n.startBeats - lastPulse) < 0.06 && pcOf (n.pitch) != 0)
                        approach = true;

                if (! approach)
                    approachOnLastPulse = false;
            }

            check ("BassGen_MeterAwareCells 5/4 puts an approach on the last pulse, with no 4/4 cell wrap",
                   approachOnLastPulse);
        }
    }
}

// R20 B5: the bass uses the swing the band publishes. A swung drummer fixture measures 2/3 on
// its off eighths and the bass must land within 0.02 of it. The recipe swing applies only when
// the context publishes none.
void testPublishedSwing (const CheckFn& check)
{
    auto measuredSwingOf = [] (const std::vector<PlayerEvent>& notes)
    {
        double sum = 0.0;
        int count = 0;

        for (const auto& n : notes)
        {
            const double fraction = n.startBeats - std::floor (n.startBeats + 1.0e-9);

            if (fraction >= 0.45 && fraction < 0.72)
            {
                sum += fraction;
                ++count;
            }
        }

        return count > 0 ? sum / static_cast<double> (count) : 0.5;
    };

    const double drummerRatio = 2.0 / 3.0;

    BandContext swung = makeContext (16.0, 100.0);
    swung.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
    swung.pocket.swing = (drummerRatio - 0.5) * 6.0;   // what A-07 publishes

    for (int bar = 0; bar < 4; ++bar)
    {
        for (int beat = 0; beat < 4; ++beat)
        {
            RhythmOnset kick;
            kick.gridBeat = bar * 4.0 + beat;
            kick.beat = kick.gridBeat;
            kick.kick = 1.0f;
            swung.followRhythm.push_back (kick);

            RhythmOnset hat;
            hat.gridBeat = bar * 4.0 + beat + 0.5;
            hat.beat = hat.gridBeat + (drummerRatio - 0.5);
            hat.offsetMs = players::beatsToMs (drummerRatio - 0.5, 100.0);
            hat.hat = 1.0f;
            swung.followRhythm.push_back (hat);
        }
    }

    swung.normalise();

    BassRequest r = request ("rockFinger", 71);
    r.humanize = 0.0;
    r.fills = 0.0;
    r.followStrength = 0.0;   // grid time, so the swing warp is what moves the off eighths
    const double bassSwing = measuredSwingOf (notesOf (BassGenerator::generate (r, swung)));

    check ("BassGen_PublishedSwing the bass off eighths match the drummer ("
               + juce::String (bassSwing, 3) + " vs " + juce::String (drummerRatio, 3) + ")",
           std::abs (bassSwing - drummerRatio) <= 0.02);

    BandContext plain = makeContext (16.0, 100.0);
    plain.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
    plain.normalise();

    BassRequest recipe = r;
    recipe.swing = 0.5;
    const double recipeSwing = measuredSwingOf (notesOf (BassGenerator::generate (recipe, plain)));
    check ("BassGen_PublishedSwing the recipe swing applies when the context publishes none ("
               + juce::String (recipeSwing, 3) + " vs " + juce::String (0.5 + 0.5 / 6.0, 3) + ")",
           std::abs (recipeSwing - (0.5 + 0.5 / 6.0)) <= 0.02);

    BassRequest both = r;
    both.swing = 0.2;
    const double publishedWins = measuredSwingOf (notesOf (BassGenerator::generate (both, swung)));
    check ("BassGen_PublishedSwing the published swing wins over the recipe swing ("
               + juce::String (publishedWins, 3) + ")",
           std::abs (publishedWins - drummerRatio) <= 0.02);
}

// 2H-A06: the target plan, the kick lock, the bar line tie and the dead note mutation.
void testHardening (const CheckFn& check)
{
    // A low melody setting plans no approach into the changes.
    {
        BandContext ctx = makeContext (16.0);
        ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                       makeChord (4.0, 8.0, 7, -1, { 0, 4, 7, 10 }),
                       makeChord (8.0, 12.0, 9, -1, { 0, 3, 7 }),
                       makeChord (12.0, 16.0, 5, -1, { 0, 4, 7 }) };
        ctx.normalise();

        auto low = request ("rockFinger", 41);
        low.melody = 0.2;
        low.fills = 0.0;
        low.variation = 0.0;
        low.humanize = 0.0;

        int approaches = 0;

        for (const auto& n : notesOf (BassGenerator::generate (low, ctx)))
            if (n.articulation == "approach")
                ++approaches;

        check ("BassGen_LowMelodyPlansNoApproaches (" + juce::String (approaches) + ")", approaches == 0);
    }

    // A swung kick lock keeps the kick's played time instead of adding half the swing again.
    {
        BandContext ctx = makeContext (8.0);
        ctx.chords = { makeChord (0.0, 8.0, 0, -1, { 0, 4, 7 }) };
        ctx.pocket.swing = 0.6;
        ctx.pocket.humanize = 0.0;

        RhythmOnset onset;
        onset.gridBeat = 0.5;
        onset.offsetMs = 8.0;
        onset.beat = ctx.swungBeat (0.5) + ms (8.0, 120.0);
        onset.kick = 1.0f;
        onset.velocity = 100;
        ctx.followRhythm = { onset };
        ctx.normalise();

        auto locked = request ("funkSlap", 51);
        locked.followStrength = 1.0;
        locked.humanize = 0.0;
        locked.fills = 0.0;
        locked.complexity = 0.9;

        double nearestToGrid = 999.0;
        double startAtGrid = 0.0;

        for (const auto& n : notesOf (BassGenerator::generate (locked, ctx)))
            if (std::abs (n.startBeats - onset.gridBeat) < nearestToGrid)
            {
                nearestToGrid = std::abs (n.startBeats - onset.gridBeat);
                startAtGrid = n.startBeats;
            }

        const double worstMs = nearestToGrid < 0.15
                                   ? std::abs (startAtGrid - onset.beat) * 60000.0 / 120.0
                                   : 999.0;

        check ("BassGen_SwungKickLockKeepsTheKickTime (" + juce::String (worstMs, 1) + " ms)",
               worstMs <= 10.0);
    }

    // No event starts before the region, including the pitch bend that opens a slide.
    {
        BandContext ctx = makeContext (8.0);
        ctx.chords = { makeChord (0.0, 8.0, 0, -1, { 0, 4, 7 }) };
        ctx.normalise();

        auto sliding = request ("synth808", 61);
        sliding.slides = 1.0;
        sliding.feel = 1.0;
        sliding.fills = 0.0;
        sliding.humanize = 0.0;

        double earliest = 999.0;

        for (const auto& e : BassGenerator::generate (sliding, ctx))
            earliest = std::min (earliest, e.startBeats);

        check ("BassGen_NoEventStartsBeforeTheRegion (" + juce::String (earliest, 5) + " beats)",
               earliest >= -1.0e-9);
    }

    // A tie over the bar line is a real held note, and the dead note mutation never doubles a
    // dead note on the same tick.
    {
        int ties = 0;
        double longestTie = 0.0;
        int deadDuplicates = 0;

        for (std::uint32_t seed = 71; seed <= 74; ++seed)
        {
            BandContext ctx = makeContext (64.0);
            ctx.chords = { makeChord (0.0, 64.0, 0, -1, { 0, 4, 7, 10 }) };
            ctx.normalise();

            auto varied = request ("funkSlap", seed);
            varied.bars = 16;
            varied.variation = 1.0;
            varied.complexity = 0.8;
            varied.humanize = 0.0;
            varied.fills = 0.0;

            const auto events = notesOf (BassGenerator::generate (varied, ctx));

            for (const auto& n : events)
            {
                const double barline = std::floor (n.startBeats / 4.0 + 1.0e-9) * 4.0 + 4.0;

                if (n.startBeats < barline - 1.0e-6 && n.startBeats + n.lengthBeats > barline + 0.05)
                {
                    ++ties;
                    longestTie = std::max (longestTie, n.lengthBeats);
                }
            }

            for (std::size_t i = 0; i < events.size(); ++i)
                for (std::size_t j = i + 1; j < events.size(); ++j)
                    if (std::abs (events[i].startBeats - events[j].startBeats) < 1.0e-6
                        && events[i].articulation == "ghost" && events[j].articulation == "ghost")
                        ++deadDuplicates;
        }

        check ("BassGen_BarlineTieAndDeadNoteSlots (" + juce::String (ties) + " ties, longest "
                   + juce::String (longestTie, 2) + ", " + juce::String (deadDuplicates) + " doubles)",
               ties > 0 && longestTie > 0.5 && deadDuplicates == 0);
    }

    // An empty string keeps the request's fallback instead of reading as false.
    {
        auto defaults = request ("rockFinger", 81);
        auto recipe = BassGenerator::requestToVar (defaults);
        recipe.getDynamicObject()->setProperty (juce::Identifier ("followChords"), juce::String());
        const auto parsed = BassGenerator::requestFromVar (recipe);

        check ("BassGen_EmptyStringKeepsTheBooleanFallback",
               parsed.followChords == defaults.followChords);
    }
}

// 2H-A07: walking reads the bar's own beat count in every meter and the chord at each
// walking beat, so a two beat chord change uses the new chord on beat 3.
void testWalkingMeters (const CheckFn& check)
{
    struct MeterCase
    {
        int numerator;
        double beatUnit;
        double barBeats;
        const char* name;
    };

    const MeterCase meters[] = { { 3, 1.0, 3.0, "3/4" }, { 5, 1.0, 5.0, "5/4" }, { 6, 0.5, 3.0, "6/8" } };
    bool metersOk = true;
    juce::String detail;

    for (const auto& meter : meters)
    {
        BandContext ctx = makeContext (meter.barBeats * 4.0);
        ctx.pocket.beatsPerBar = meter.numerator;
        ctx.pocket.beatUnit = meter.beatUnit;
        ctx.pocket.humanize = 0.0;
        ctx.chords = { makeChord (0.0, ctx.regionLengthBeats, 0, -1, { 0, 4, 7, 10 }) };
        ctx.normalise();

        auto r = request ("uprightJazz", 91);
        r.bars = 4;
        r.fills = 0.0;
        r.complexity = 0.6;
        r.humanize = 0.0;
        const auto notes = notesOf (BassGenerator::generate (r, ctx));

        int fullBars = 0;
        const int beats = static_cast<int> (std::lround (meter.barBeats));

        for (int bar = 0; bar < 4; ++bar)
        {
            const double from = static_cast<double> (bar) * meter.barBeats;
            int covered = 0;

            for (int beat = 0; beat < beats; ++beat)
                for (const auto& n : notes)
                    if (std::abs (n.startBeats - (from + static_cast<double> (beat))) < ms (30.0, 120.0))
                    {
                        ++covered;
                        break;
                    }

            if (covered == beats)
                ++fullBars;
        }

        metersOk = metersOk && fullBars == 4;
        detail << meter.name << " " << fullBars << "/4; ";
    }

    BandContext pairs = makeContext (16.0);
    pairs.pocket.humanize = 0.0;
    pairs.chords = { makeChord (0.0, 2.0, 2, -1, { 0, 3, 7, 10 }),
                     makeChord (2.0, 4.0, 7, -1, { 0, 4, 7, 10 }),
                     makeChord (4.0, 6.0, 2, -1, { 0, 3, 7, 10 }),
                     makeChord (6.0, 8.0, 7, -1, { 0, 4, 7, 10 }),
                     makeChord (8.0, 10.0, 2, -1, { 0, 3, 7, 10 }),
                     makeChord (10.0, 12.0, 7, -1, { 0, 4, 7, 10 }),
                     makeChord (12.0, 14.0, 2, -1, { 0, 3, 7, 10 }),
                     makeChord (14.0, 16.0, 7, -1, { 0, 4, 7, 10 }) };
    pairs.normalise();

    auto walk = request ("uprightJazz", 93);
    walk.bars = 4;
    walk.fills = 0.0;
    walk.complexity = 0.6;
    walk.humanize = 0.0;

    const auto pairNotes = notesOf (BassGenerator::generate (walk, pairs));
    bool g7OnBeatThree = false;

    for (const auto& n : pairNotes)
        if (std::abs (std::fmod (n.startBeats, 4.0) - 2.0) < 0.06
            && (pcOf (n.pitch) == 7 || pcOf (n.pitch) == 11))
            g7OnBeatThree = true;

    check ("BassGen_WalkingFollowsTheBarAndTheChord (" + detail + " G7 on beat 3 "
               + juce::String (g7OnBeatThree ? 1 : 0) + ")",
           metersOk && g7OnBeatThree);
}

// R20 I2..I5: a fixture band brain with a drum fill, a pushed chorus, an owned bar and
// measured drum bar velocities. The bass must read it and leave room for the others.
BandContext makeDecisionContext (bool withFillSpan, double fillStart = 4.0, double fillEnd = 6.0)
{
    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                   makeChord (4.0, 8.0, 5, -1, { 0, 4, 7 }),
                   makeChord (8.0, 12.0, 7, -1, { 0, 4, 7, 10 }),
                   makeChord (12.0, 16.0, 0, -1, { 0, 4, 7 }) };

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
    chorus.energy = 0.8;

    ctx.sections = { verse, chorus };
    ctx.normalise();

    ctx.decisions.pushIntoSection = { false, true };
    ctx.decisions.fillOwner = { FillOwner::none, FillOwner::none, FillOwner::none, FillOwner::none };
    ctx.decisions.drumBarVelocity = { 40.0, 127.0, 60.0, 110.0 };

    if (withFillSpan)
        ctx.decisions.fillSpans = { FillSpan { fillStart, fillEnd } };

    return ctx;
}

int ghostCountInBar (const std::vector<PlayerEvent>& notes, int bar)
{
    int count = 0;

    for (const auto& n : notes)
        if (n.articulation == "ghost" && n.startBeats >= bar * 4.0 - 1.0e-6
            && n.startBeats < (bar + 1) * 4.0 - 1.0e-6)
            ++count;

    return count;
}

void testBandDecisions (const CheckFn& check)
{
    // Empty decisions are neutral: the same events as a context that never had any.
    {
        BandContext a = makeDecisionContext (false);
        a.decisions = BandDecisions();
        BandContext b = a;
        auto r = request ("rockFinger", 501);
        r.fills = 0.0;

        check ("BassGen_BandDecisions empty decisions stay neutral",
               playerEventsToCanonicalText (BassGenerator::generate (r, a))
               == playerEventsToCanonicalText (BassGenerator::generate (r, b)));
    }

    // A drum fill ending mid bar gets a bass approach run into the landing.
    {
        BandContext ctx = makeDecisionContext (true, 4.0, 6.0);
        auto r = request ("rockFinger", 502);
        r.fills = 0.0;
        r.humanize = 0.0;
        r.complexity = 0.5;

        int leads = 0;

        for (const auto& n : notesOf (BassGenerator::generate (r, ctx)))
            if (n.articulation == "approach" && n.startBeats >= 4.999 && n.startBeats < 5.999)
                ++leads;

        check ("BassGen_BandDecisions drum fill plays an approach run into the landing ("
                   + juce::String (leads) + ")",
               leads > 0);
    }

    // A large energy jump into the fill rests its first half.
    {
        BandContext ctx = makeDecisionContext (true, 6.0, 8.0);
        auto r = request ("rockFinger", 503);
        r.fills = 0.0;
        r.humanize = 0.0;
        r.complexity = 0.5;

        int inFirstHalf = 0;

        for (const auto& n : notesOf (BassGenerator::generate (r, ctx)))
            if (n.startBeats >= 6.0 - 1.0e-6 && n.startBeats < 7.0 - 1.0e-6)
                ++inFirstHalf;

        check ("BassGen_BandDecisions large energy jump rests the first half of the fill ("
                   + juce::String (inFirstHalf) + " notes)",
               inFirstHalf == 0);
    }

    // A pushed section is anticipated on the last eighth with its own root.
    {
        BandContext ctx = makeDecisionContext (false);
        auto r = request ("rockFinger", 504);
        r.fills = 0.0;
        r.humanize = 0.0;

        int pushes = 0;
        bool pitchOk = false;

        for (const auto& n : notesOf (BassGenerator::generate (r, ctx)))
            if (n.articulation == "push")
            {
                ++pushes;

                if (n.startBeats >= 7.49 && n.startBeats < 8.0 && pcOf (n.pitch) == 7)
                    pitchOk = true;
            }

        check ("BassGen_BandDecisions pushIntoSection anticipates the next root ("
                   + juce::String (pushes) + ")",
               pushes > 0 && pitchOk);
    }

    // The line follows the drummer's bar velocity within plus or minus 8.
    {
        BandContext ctx = makeDecisionContext (false);
        auto r = request ("rockFinger", 505);
        r.fills = 0.0;
        r.humanize = 0.0;
        r.ghostsAndMutes = 0.0;

        const auto notes = notesOf (BassGenerator::generate (r, ctx));
        bool tracked = true;
        juce::String detail;

        for (int bar = 0; bar < 4; ++bar)
        {
            double sum = 0.0;
            int count = 0;

            for (const auto& n : notes)
                if (n.startBeats >= bar * 4.0 - 1.0e-6 && n.startBeats < (bar + 1) * 4.0 - 1.0e-6)
                {
                    sum += static_cast<double> (n.velocity);
                    ++count;
                }

            const double target = ctx.decisions.drumBarVelocity[static_cast<std::size_t> (bar)];
            const double mean = count > 0 ? sum / static_cast<double> (count) : target;
            detail += " " + juce::String (bar) + ":" + juce::String (mean, 1)
                      + "/" + juce::String (target, 0);

            if (std::abs (mean - target) > 8.0 + 1.0e-6)
                tracked = false;
        }

        check ("BassGen_BandDecisions drumBarVelocity tracked within 8 (" + detail + ")", tracked);
    }

    // When keys own a bar the bass simplifies one tier; a bass-owned bar keeps its tier.
    {
        bool neutralDeadFound = false;
        bool ownedClean = true;
        bool bassKept = true;

        for (std::uint32_t seed = 1; seed <= 40; ++seed)
        {
            BandContext ctx = makeDecisionContext (false);
            ctx.decisions.fillOwner = { FillOwner::bass, FillOwner::none,
                                        FillOwner::keys, FillOwner::none };

            auto r = request ("rockFinger", seed);
            r.fills = 0.0;
            r.complexity = 0.9;
            r.ghostsAndMutes = 0.0;
            r.humanize = 0.0;
            r.variation = 0.0;

            const auto owned = notesOf (BassGenerator::generate (r, ctx));

            BandContext neutral = ctx;
            neutral.decisions.fillOwner.assign (4, FillOwner::none);
            const auto base = notesOf (BassGenerator::generate (r, neutral));

            const int baseDead = ghostCountInBar (base, 2);

            if (baseDead > 0)
            {
                neutralDeadFound = true;

                if (ghostCountInBar (owned, 2) > 0)
                    ownedClean = false;
            }

            if (ghostCountInBar (owned, 0) != ghostCountInBar (base, 0))
                bassKept = false;
        }

        check ("BassGen_BandDecisions another player owns the bar simplifies one tier",
               neutralDeadFound && ownedClean);
        check ("BassGen_BandDecisions a bass-owned bar keeps its own tier", bassKept);
    }
}

// R20 BA9: the synth bass styles. Pump ducks CC11 each beat, 808 repeats and triplets sit on
// the existing style, sequenced plays short root, octave and fifth sixteenths, and the optional
// CC74 LFO comes from the shared PlayerLfo.
void testSynthBassStyles (const CheckFn& check)
{
    auto withProps = [] (const BassRequest& base,
                         std::initializer_list<std::pair<const char*, juce::var>> props)
    {
        auto v = BassGenerator::requestToVar (base);

        if (auto* o = v.getDynamicObject())
            for (const auto& p : props)
                o->setProperty (juce::Identifier (p.first), p.second);

        return BassGenerator::requestFromVar (v);
    };

    auto ccOf = [] (const std::vector<PlayerEvent>& events, int controller)
    {
        std::vector<PlayerEvent> result;

        for (const auto& e : events)
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == controller)
                result.push_back (e);

        return result;
    };

    auto valueAt = [] (const std::vector<PlayerEvent>& cc, double beat)
    {
        for (const auto& e : cc)
            if (std::abs (e.startBeats - beat) < 1.0e-6)
                return e.value;

        return -1;
    };

    BandContext ctx = makeContext (16.0);
    ctx.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
    ctx.normalise();

    // The three synth style ids are known and generate notes.
    {
        BassRequest pumpId;
        pumpId.style = "pump";
        BassRequest seqId;
        seqId.style = "sequenced";

        check ("BassGen_SynthStyleIds pump and sequenced are known styles",
               BassGenerator::normalised (pumpId).style == "pump"
               && BassGenerator::normalised (seqId).style == "sequenced");

        auto pump = request ("pump", 700);
        pump.fills = 0.0;
        check ("BassGen_SynthStyleIds pump generates a driving line",
               notesOf (BassGenerator::generate (pump, ctx)).size() >= 32);
    }

    // Pump: the CC11 ducking curve is written at 1/32 with e(phi) = 1 - A (1 - phi)^s.
    {
        auto pump = withProps (request ("pump", 701),
                               { { "pumpAmount", 0.6 }, { "pumpShape", 2.0 },
                                 { "fills", 0.0 }, { "humanize", 0.0 } });
        const auto cc11 = ccOf (BassGenerator::generate (pump, ctx), 11);
        bool spacingOk = cc11.size() >= 64;

        for (std::size_t i = 1; i < cc11.size(); ++i)
            if (cc11[i].startBeats - cc11[i - 1].startBeats > 0.1251)
                spacingOk = false;

        check ("BassGen_SynthPump writes CC11 at 1/32 resolution (" + juce::String (cc11.size()) + ")",
               spacingOk);
        check ("BassGen_SynthPump phi 0 is 1 minus A (" + juce::String (valueAt (cc11, 0.0)) + ")",
               valueAt (cc11, 0.0) == 51);
        check ("BassGen_SynthPump phi 0.5 follows the shape (" + juce::String (valueAt (cc11, 0.5)) + ")",
               valueAt (cc11, 0.5) == 108);
        check ("BassGen_SynthPump envelope at phi 0, 0.5 and 1.0",
               std::abs (BassGenerator::pumpEnvelope (0.0, 0.6, 2.0) - 0.4) < 1.0e-9
               && std::abs (BassGenerator::pumpEnvelope (0.5, 0.6, 2.0) - 0.85) < 1.0e-9
               && std::abs (BassGenerator::pumpEnvelope (1.0, 0.6, 2.0) - 1.0) < 1.0e-9);
    }

    // Sequenced: sixteenth starts, root/octave/fifth only, short gates.
    {
        auto seq = withProps (request ("sequenced", 704),
                              { { "gate", 0.45 }, { "fills", 0.0 }, { "humanize", 0.0 },
                                { "melody", 0.7 }, { "octaves", 0.6 } });
        const auto notes = notesOf (BassGenerator::generate (seq, ctx));
        bool gridOk = notes.size() >= 16;
        bool tonesOk = true;
        bool gatesOk = true;
        double worstStep = 0.0;

        for (const auto& n : notes)
        {
            const double step = n.startBeats * 4.0;

            worstStep = std::max (worstStep, std::abs (step - std::round (step)));

            if (std::abs (step - std::round (step)) > 0.2)
                gridOk = false;

            const int pc = pcOf (n.pitch);

            if (pc != 0 && pc != 7)
                tonesOk = false;

            if (n.lengthBeats > 0.45 * 0.25 + 0.03)
                gatesOk = false;
        }

        check ("BassGen_SynthSequenced starts on the sixteenth grid (" + juce::String (notes.size())
                   + " notes, worst " + juce::String (worstStep, 3) + ")",
               gridOk);
        check ("BassGen_SynthSequenced plays roots, octaves and fifths only", tonesOk);
        check ("BassGen_SynthSequenced honours the gate length", gatesOk);
    }

    // 808: repeats and triplets add material over the same seed.
    {
        auto off = withProps (request ("synth808", 702),
                              { { "repeats", 0.0 }, { "triplets", 0.0 },
                                { "fills", 0.0 }, { "humanize", 0.0 } });
        auto on = withProps (request ("synth808", 702),
                             { { "repeats", 1.0 }, { "triplets", 1.0 },
                               { "fills", 0.0 }, { "humanize", 0.0 } });

        auto tripletBars = [] (const std::vector<PlayerEvent>& notes)
        {
            int count = 0;

            for (int bar = 0; bar < 4; ++bar)
            {
                std::vector<double> starts;

                for (const auto& n : notes)
                    if (n.startBeats >= bar * 4.0 + 3.0 - 0.05 && n.startBeats < bar * 4.0 + 4.0 - 1.0e-6)
                        starts.push_back (n.startBeats);

                std::sort (starts.begin(), starts.end());

                if (starts.size() == 3
                    && std::abs (starts[1] - starts[0] - 1.0 / 3.0) < 0.05
                    && std::abs (starts[2] - starts[1] - 1.0 / 3.0) < 0.05)
                    ++count;
            }

            return count;
        };

        juce::String tripletDetail;

        auto repeats = [] (const std::vector<PlayerEvent>& notes)
        {
            int count = 0;

            for (std::size_t i = 1; i < notes.size(); ++i)
                if (notes[i].pitch == notes[i - 1].pitch
                    && std::abs (notes[i].startBeats - notes[i - 1].startBeats - 0.5) < 0.03)
                    ++count;

            return count;
        };

        const auto offNotes = notesOf (BassGenerator::generate (off, ctx));
        const auto onNotes = notesOf (BassGenerator::generate (on, ctx));

        for (const auto& n : onNotes)
            if (n.startBeats >= 15.0 - 0.05 && n.startBeats < 16.0 - 1.0e-6)
                tripletDetail += " " + juce::String (n.startBeats, 3);

        check ("BassGen_Synth808 triplets add triplet bars (" + juce::String (tripletBars (onNotes))
                   + " against " + juce::String (tripletBars (offNotes)) + "; triplet "
                   + juce::String (on.triplets, 2) + " last beat" + tripletDetail + ")",
               tripletBars (onNotes) > tripletBars (offNotes));
        check ("BassGen_Synth808 repeats add repeated eighths (" + juce::String (repeats (onNotes))
                   + " against " + juce::String (repeats (offNotes)) + ")",
               repeats (onNotes) > repeats (offNotes));
    }

    // The optional CC74 LFO runs through PlayerLfo and moves through several values.
    {
        auto lfo = withProps (request ("sequenced", 705),
                              { { "lfoEnabled", true }, { "lfoDepth", 50 }, { "lfoRate", 2.0 },
                                { "lfoController", 74 }, { "lfoShape", "sine" }, { "lfoSync", "beats" },
                                { "fills", 0.0 }, { "humanize", 0.0 } });
        const auto cc74 = ccOf (BassGenerator::generate (lfo, ctx), 74);
        std::set<int> values;

        for (const auto& e : cc74)
            values.insert (e.value);

        check ("BassGen_SynthLfo writes a CC74 curve (" + juce::String (cc74.size())
                   + " points, " + juce::String (static_cast<int> (values.size())) + " values)",
               cc74.size() >= 8 && values.size() >= 3);
    }
}

// R20 section 10: the new bass styles. neoSoul lays back the last eighth of a beat, gospel
// walks up into the changes, afrobeat syncopates the sixteenths, and jazzTwoFeel walks half notes.
void testNewBassStyles (const CheckFn& check)
{
    auto knownStyle = [] (const char* id)
    {
        BassRequest r;
        r.style = id;
        return BassGenerator::normalised (r).style == juce::String (id);
    };

    check ("BassGen_NewStyles neoSoul, gospel, afrobeat and jazzTwoFeel are known styles",
           knownStyle ("neoSoul") && knownStyle ("gospel")
           && knownStyle ("afrobeat") && knownStyle ("jazzTwoFeel"));

    // neoSoul: the last eighth of each beat sits late by a named constant.
    {
        BandContext ctx = makeContext (16.0);
        ctx.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
        ctx.pocket.humanize = 0.0;
        ctx.normalise();

        auto r = request ("neoSoul", 801);
        r.fills = 0.0;
        r.humanize = 0.0;
        r.feel = 0.0;

        double sum = 0.0;
        int count = 0;

        for (const auto& n : notesOf (BassGenerator::generate (r, ctx)))
        {
            const double step = n.startBeats * 4.0;
            const int rounded = static_cast<int> (std::llround (step));

            if (rounded % 4 == 2 && std::abs (step - rounded) < 0.2)
            {
                const double beat = n.startBeats;
                const double grid = static_cast<double> (rounded) * 0.25;
                sum += (beat - grid) * 60000.0 / 120.0;
                ++count;
            }
        }

        const double meanMs = count > 0 ? sum / static_cast<double> (count) : 0.0;

        check ("BassGen_NeoSoul laid back last eighth (" + juce::String (count) + " notes, mean "
                   + juce::String (meanMs, 1) + " ms)",
               count >= 3 && meanMs > 10.0 && meanMs < 40.0);
    }

    // gospel: walk-ups into the chord changes.
    {
        BandContext ctx = makeContext (16.0);
        ctx.chords = { makeChord (0.0, 4.0, 0, -1, { 0, 4, 7 }),
                       makeChord (4.0, 8.0, 5, -1, { 0, 4, 7 }),
                       makeChord (8.0, 12.0, 7, -1, { 0, 4, 7, 10 }),
                       makeChord (12.0, 16.0, 0, -1, { 0, 4, 7 }) };
        ctx.pocket.humanize = 0.0;
        ctx.normalise();

        auto r = request ("gospel", 802);
        r.fills = 0.0;
        r.humanize = 0.0;
        r.variation = 0.0;

        const auto notes = notesOf (BassGenerator::generate (r, ctx));
        int walkBars = 0;
        juce::String walkDetail;

        for (int bar = 0; bar < 4; ++bar)
        {
            std::vector<int> pitches;

            for (const auto& n : notes)
                if (n.startBeats >= bar * 4.0 + 3.0 - 0.06 && n.startBeats < (bar + 1) * 4.0 - 1.0e-6)
                    pitches.push_back (n.pitch);

            bool ascending = pitches.size() >= 3;

            for (std::size_t i = 1; i < pitches.size(); ++i)
                if (pitches[i] <= pitches[i - 1])
                    ascending = false;

            if (ascending)
                ++walkBars;

            walkDetail += " [" + juce::String (bar) + ":";

            for (const int p : pitches)
                walkDetail += " " + juce::String (p);

            walkDetail += "]";
        }

        check ("BassGen_Gospel walks up into the changes (" + juce::String (walkBars) + " bars"
                   + walkDetail + ")",
               notes.size() >= 8 && walkBars >= 2);
    }

    // afrobeat: sixteenth syncopation off the metric grid.
    {
        BandContext ctx = makeContext (16.0);
        ctx.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };
        ctx.pocket.humanize = 0.0;
        ctx.normalise();

        auto r = request ("afrobeat", 803);
        r.fills = 0.0;
        r.humanize = 0.0;
        r.variation = 0.0;

        int syncopated = 0;

        for (const auto& n : notesOf (BassGenerator::generate (r, ctx)))
        {
            const int step = static_cast<int> (std::llround (n.startBeats * 4.0));

            if (step % 2 == 1 && n.articulation != "ghost")
                ++syncopated;
        }

        check ("BassGen_Afrobeat syncopates the sixteenths (" + juce::String (syncopated) + ")",
               syncopated >= 4);
    }

    // jazzTwoFeel: half note walking even in a loud section.
    {
        BandContext ctx = makeContext (16.0);
        ctx.chords = { makeChord (0.0, 16.0, 0, -1, { 0, 4, 7 }) };

        SectionSpan chorus;
        chorus.name = "Chorus";
        chorus.role = SectionRole::chorus;
        chorus.startBeat = 0.0;
        chorus.endBeat = 16.0;
        chorus.energy = 0.9;
        ctx.sections = { chorus };
        ctx.pocket.humanize = 0.0;
        ctx.normalise();

        auto r = request ("jazzTwoFeel", 804);
        r.complexity = 0.8;
        r.fills = 0.0;
        r.humanize = 0.0;

        const auto notes = notesOf (BassGenerator::generate (r, ctx));
        bool halfNotes = notes.size() >= 8;

        for (const auto& n : notes)
        {
            const double inBar = std::fmod (n.startBeats, 4.0);

            if (std::abs (inBar - 1.0) < 0.06 || std::abs (inBar - 3.0) < 0.06)
                halfNotes = false;
        }

        check ("BassGen_JazzTwoFeel walks half notes (" + juce::String (notes.size()) + " notes)",
               halfNotes);
    }
}

} // namespace

void runBassGeneratorSelfTests (const CheckFn& check)
{
    testLockSpread (check);
    testSlideModes (check);
    testLockModes (check);
    testStyleGoldenHashes (check);
    testGoldenHash (check);
    testSlashChord (check);
    testKickLock (check);
    testMonophonicAndInRange (check);
    testMelodyAndComplexity (check);
    testPitchBend (check);
    testGhosts (check);
    testTurnaround (check);
    testWalking (check);
    testEnergy (check);
    testPresetsAndCatalog (check);
    testAudit32FeelAppliedOnce (check);
    testAudit32StaticChordWalk (check);
    testAudit32GlideDirection (check);
    testTargetApproachPlanning (check);
    testWalkingTwoPointOh (check);
    testVocabularyAndVariation (check);
    testPhraseArcPickupsAndDeadVelocities (check);
    testMeterAwareCells (check);
    testPublishedSwing (check);
    testHardening (check);
    testWalkingMeters (check);
    testBandDecisions (check);
    testSynthBassStyles (check);
    testNewBassStyles (check);
}

} // namespace kantus::tests
