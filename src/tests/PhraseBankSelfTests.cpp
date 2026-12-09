#include "tests/PhraseBankSelfTests.h"

#include "engine/PhraseBank.h"
#include "engine/PhrasePlayer.h"
#include "engine/PlayerController.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <vector>

namespace kantus::tests {

namespace {

/** The phrase suite needs an Edit but no audio device. */
class PhraseBankHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

ChordSpan makeChord (double start, double end, int root, std::vector<int> intervals, const char* symbol,
                     int bass = -1)
{
    ChordSpan chord;
    chord.startBeat = start;
    chord.endBeat = end;
    chord.rootPc = root;
    chord.bassPc = bass;
    chord.intervals = std::move (intervals);
    chord.symbol = symbol;
    return chord;
}

BandContext makeContext (double lengthBeats, std::vector<ChordSpan> chords, double bpm = 120.0)
{
    BandContext context;
    context.regionLengthBeats = lengthBeats;
    context.pocket.bpm = bpm;
    context.pocket.beatsPerBar = 4;
    context.chords = std::move (chords);
    context.normalise();
    return context;
}

/** One bank phrase as JSON, with the fields the loader requires always present. */
juce::String phraseJson (const juce::String& id, const juce::String& role, const juce::String& genre,
                         const juce::String& kind, const juce::String& tier, int bars, double energy,
                         double complexity, const juce::String& eventsJson,
                         const juce::String& extraJson = {}, bool holdout = false)
{
    return "{ \"id\": \"" + id + "\", \"role\": \"" + role + "\", \"genre\": \"" + genre
           + "\", \"kind\": \"" + kind + "\", \"tier\": \"" + tier
           + "\", \"source\": \"lucerne\", \"source_file\": \"" + id + ".mid\", \"licence\": \"CC0\""
           + ", \"meter\": [4, 4], \"bars\": " + juce::String (bars)
           + ", \"source_bpm\": 120.0, \"swing_ratio\": null, \"energy\": " + juce::String (energy, 3)
           + ", \"complexity\": " + juce::String (complexity, 3)
           + ", \"holdout\": " + (holdout ? "true" : "false")
           + ", \"chords\": [{\"beat\": 0.0, \"root_pc\": 0, \"quality\": \"maj\"}]"
           + ", \"chords_source\": \"label\", \"events\": " + eventsJson
           + (extraJson.isNotEmpty() ? ", " + extraJson : juce::String())
           + " }";
}

juce::String bankJson (const juce::String& genre, const juce::String& role,
                       const juce::StringArray& phrases)
{
    juce::StringArray rows;

    for (const auto& phrase : phrases)
        rows.add (phrase);

    return "{ \"genre\": \"" + genre + "\", \"role\": \"" + role + "\", \"phrases\": ["
           + rows.joinIntoString (", ") + "] }";
}

/** A phrase whose onsets walk the 16th grid: `count` notes, one every `stepBeats`. */
juce::String simpleEvents (int count, double stepBeats = 1.0, int midi = 38)
{
    juce::StringArray rows;

    for (int i = 0; i < count; ++i)
        rows.add ("{\"grid_beat\": " + juce::String (static_cast<double> (i) * stepBeats)
                  + ", \"offset_ms\": 0.0, \"dur_beats\": 0.25, \"vel\": 100, \"midi\": "
                  + juce::String (midi) + "}");

    return "[" + rows.joinIntoString (", ") + "]";
}

std::vector<PlayerEvent> notesOf (const std::vector<PlayerEvent>& events)
{
    std::vector<PlayerEvent> result;

    for (const auto& event : events)
        if (event.isNote())
            result.push_back (event);

    return result;
}

int pitchClassOf (int pitch) noexcept
{
    return ((pitch % 12) + 12) % 12;
}

} // namespace

//==============================================================================
void runPhraseBankSelfTests (const CheckFn& check)
{
    // 1. The loader reads a two-phrase bass bank, skips the holdout and sorts by energy.
    {
        PhraseBank bank;
        const auto json = bankJson ("jazz", "bass",
                                    { phraseJson ("b_high", "bass", "jazz", "groove", "played", 4, 0.85, 0.5,
                                                  simpleEvents (4)),
                                      phraseJson ("b_hold", "bass", "jazz", "groove", "played", 4, 0.10, 0.5,
                                                  simpleEvents (4), {}, true),
                                      phraseJson ("b_low", "bass", "jazz", "groove", "played", 4, 0.20, 0.5,
                                                  simpleEvents (4))
                                          .replace ("\"source_bpm\": 120.0, \"swing_ratio\": null",
                                                    "\"source_bpm\": 96.0, \"swing_ratio\": 0.62") });

        const bool parsed = bank.addFromJson (json);
        const auto& list = bank.phrases ("jazz", "bass");

        bool sortedByEnergy = true;

        for (std::size_t i = 1; i < list.size(); ++i)
            if (list[i - 1].energy > list[i].energy + 1.0e-9)
                sortedByEnergy = false;

        bool holdoutGone = true;

        for (const auto& phrase : list)
            if (phrase.id == "b_hold")
                holdoutGone = false;

        // The bank writes source_bpm and swing_ratio; the defaults (120, none) must not hide a missed key.
        const bool tempoAndSwingRead = ! list.empty() && list.front().id == "b_low"
                                       && std::abs (list.front().sourceBpm - 96.0) < 1.0e-9
                                       && std::abs (list.front().swingRatio - 0.62) < 1.0e-9;

        check ("K3a loader reads two bass phrases, skips a holdout, sorts by energy and reads tempo and swing",
               parsed && list.size() == 2 && sortedByEnergy && holdoutGone && tempoAndSwingRead);
    }

    // 2. parseStyleId splits a played id and rejects anything else.
    {
        juce::String role, genre;
        const bool parsed = PhraseBank::parseStyleId ("played/keys/jazz", role, genre);
        const bool rejected = ! PhraseBank::parseStyleId ("jazzBallad", role, genre)
                              && ! PhraseBank::parseStyleId ("played/keys", role, genre)
                              && ! PhraseBank::parseStyleId ("sketch/keys/jazz", role, genre);

        check ("K3a parseStyleId reads played/keys/jazz and rejects other ids",
               parsed && role == "keys" && genre == "jazz" && rejected);
    }

    // A small six-groove bank the planning checks share.
    PhraseBank sixGrooves;
    {
        juce::StringArray rows;

        static const double kEnergies[6] = { 0.25, 0.35, 0.45, 0.55, 0.65, 0.8 };

        for (int i = 0; i < 6; ++i)
            rows.add (phraseJson ("g" + juce::String (i), "keys", "pop", "groove", "played", 4, kEnergies[i],
                                  0.5, simpleEvents (8, 0.5, 60 + i)));

        sixGrooves.addFromJson (bankJson ("pop", "keys", rows));
    }

    const auto popChords = [] (double lengthBeats) {
        return std::vector<ChordSpan> { makeChord (0.0, lengthBeats, 0, { 0, 4, 7 }, "C") };
    };

    // 3. Determinism: same request and context agree, a different band seed can move the plan.
    {
        const auto context = makeContext (64.0, popChords (64.0));
        PhraseRequest request;
        request.role = "keys";
        request.genre = "pop";
        request.bars = 16;
        request.seed = 12345;
        request.intensity = 0.5;
        request.complexity = 0.5;

        const auto first = PhrasePlayer::generate (request, context, sixGrooves);
        const auto second = PhrasePlayer::generate (request, context, sixGrooves);

        bool identical = first.size() == second.size();

        for (std::size_t i = 0; identical && i < first.size(); ++i)
            identical = first[i].pitch == second[i].pitch
                        && std::abs (first[i].startBeats - second[i].startBeats) < 1.0e-9
                        && first[i].velocity == second[i].velocity;

        const auto& pool = sixGrooves.phrases ("pop", "keys");
        const auto planA = PhrasePlayer::plan (pool, request, context);

        auto other = request;
        other.seed = 987654;
        const auto planB = PhrasePlayer::plan (pool, other, context);

        bool anyDifferent = planA.size() != planB.size();

        for (std::size_t i = 0; ! anyDifferent && i < planA.size() && i < planB.size(); ++i)
            if (planA[i].phrase != planB[i].phrase)
                anyDifferent = true;

        check ("K3a the same request gives identical events and a new seed can change the plan",
               identical && ! first.empty() && anyDifferent);
    }

    // 4. The form is A, A', B, A and restarts at a section start.
    {
        PhraseRequest request;
        request.role = "keys";
        request.genre = "pop";
        request.bars = 16;
        request.seed = 777;

        const auto& pool = sixGrooves.phrases ("pop", "keys");

        // One section of 16 bars: four units, the form A, A', B, A.
        const auto single = makeContext (64.0, popChords (64.0));
        const auto formPlan = PhrasePlayer::plan (pool, request, single);

        bool formOk = formPlan.size() == 4;

        if (formOk)
            formOk = formPlan[3].phrase == formPlan[0].phrase
                     && formPlan[1].phrase != formPlan[0].phrase
                     && formPlan[2].phrase != formPlan[0].phrase;

        // A section start at bar 8 restarts the form: with 24 bars the second section runs
        // A, A', B, A from bar 8, so its last unit restates its own first, and a continued form
        // (which would put A' there) cannot.
        auto sectioned = makeContext (96.0, popChords (96.0));
        sectioned.sections.push_back ({ "Verse", SectionRole::verse, 0.0, 32.0, 0.5, 0, 8 });
        sectioned.sections.push_back ({ "Chorus", SectionRole::chorus, 32.0, 96.0, 0.7, 8, 16 });

        auto sectionRequest = request;
        sectionRequest.bars = 24;
        const auto sectionPlan = PhrasePlayer::plan (pool, sectionRequest, sectioned);

        bool restartOk = sectionPlan.size() == 6;

        if (restartOk)
            restartOk = sectionPlan[2].firstBar == 8
                        && sectionPlan[3].phrase != sectionPlan[2].phrase
                        && sectionPlan[4].phrase != sectionPlan[2].phrase
                        && sectionPlan[5].phrase == sectionPlan[2].phrase;

        check ("K3a a 16-bar plan is A, A', B, A and restarts at the section start",
               formOk && restartOk);
    }

    // 5. Bass over a ii-V-I lands on the chord tones by role.
    {
        PhraseBank bank;
        auto context = makeContext (16.0, { makeChord (0.0, 4.0, 2, { 0, 3, 7, 10 }, "Dm7"),
                                            makeChord (4.0, 8.0, 7, { 0, 4, 7, 10 }, "G7"),
                                            makeChord (8.0, 16.0, 0, { 0, 4, 7 }, "Cmaj7") });

        const juce::String events =
            "[{\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 40,"
            " \"role\": \"root\", \"chord_index\": 0},"
            " {\"grid_beat\": 4.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 43,"
            " \"role\": \"third\", \"chord_index\": 1},"
            " {\"grid_beat\": 8.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 45,"
            " \"role\": \"fifth\", \"chord_index\": 2},"
            " {\"grid_beat\": 11.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 46,"
            " \"role\": \"approach_chroma\", \"chord_index\": 2},"
            " {\"grid_beat\": 12.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 43,"
            " \"role\": \"fifth\", \"chord_index\": 2}]";

        bank.addFromJson (bankJson ("jazz", "bass",
                                    { phraseJson ("ii_v_i", "bass", "jazz", "groove", "played", 4, 0.5, 0.5,
                                                  events) }));

        PhraseRequest request;
        request.role = "bass";
        request.genre = "jazz";
        request.bars = 4;
        request.seed = 4242;

        const auto eventsOut = notesOf (PhrasePlayer::generate (request, context, bank));

        bool rolesOk = eventsOut.size() == 5;

        if (rolesOk)
            rolesOk = pitchClassOf (eventsOut[0].pitch) == 2      // D, the root of Dm7
                      && pitchClassOf (eventsOut[1].pitch) == 11  // B, the third of G7
                      && pitchClassOf (eventsOut[2].pitch) == 7   // G, the fifth of Cmaj7
                      && std::abs (pitchClassOf (eventsOut[3].pitch) - 7) == 1
                      && pitchClassOf (eventsOut[4].pitch) == 7;  // G again

        bool inRange = true;

        for (const auto& event : eventsOut)
            if (event.pitch < 28 || event.pitch > 55)
                inRange = false;

        check ("K3a a ii-V-I bass line lands on D, B, G and a semitone under G, inside 28..55",
               rolesOk && inRange && eventsOut.size() == 5);
    }

    // 6. Rule 3: a followed kick at grid 1.0 with +8 ms moves a bass note at 1.0 by 8 ms.
    {
        PhraseBank bank;
        auto context = makeContext (16.0, { makeChord (0.0, 16.0, 0, { 0, 4, 7 }, "C") }, 120.0);

        context.hasFollowTrack = true;
        context.followRole = FollowRole::drums;

        RhythmOnset kick;
        kick.beat = 1.0;
        kick.gridBeat = 1.0;
        kick.offsetMs = 8.0;
        kick.kick = 1.0f;
        context.followRhythm.push_back (kick);

        const juce::String events =
            "[{\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 36,"
            " \"role\": \"root\", \"chord_index\": 0},"
            " {\"grid_beat\": 1.0, \"offset_ms\": 0.0, \"dur_beats\": 0.9, \"vel\": 100, \"midi\": 40,"
            " \"role\": \"root\", \"chord_index\": 0}]";

        bank.addFromJson (bankJson ("pop", "bass",
                                    { phraseJson ("lock", "bass", "pop", "groove", "played", 4, 0.5, 0.5,
                                                  events) }));

        PhraseRequest request;
        request.role = "bass";
        request.genre = "pop";
        request.bars = 4;
        request.seed = 11;

        const auto played = notesOf (PhrasePlayer::generate (request, context, bank));

        double secondStart = -1.0;

        for (const auto& event : played)
            if (std::abs (event.startBeats - 1.0) < 0.1)
                secondStart = event.startBeats;

        // 8 ms at 120 bpm is 0.016 beats.
        const bool late = secondStart > 0.0 && std::abs (secondStart - (1.0 + 8.0 * 120.0 / 60000.0)) < 1.0e-6;

        check ("K3a a bass note on a followed kick takes that kick's 8 ms offset", late);
    }

    // 7. Rule 5: Lucerne accents order the velocities and the offsets stay put.
    {
        PhraseBank bank;
        const auto context = makeContext (16.0, { makeChord (0.0, 16.0, 0, { 0, 4, 7 }, "C") }, 100.0);

        // The played phrases carry the accent percentile pool: 40 to 120 in steps.
        juce::StringArray playedRows;

        for (int i = 0; i < 9; ++i)
        {
            const int velocity = 40 + i * 10;
            playedRows.add (phraseJson ("p" + juce::String (i), "keys", "bossa", "groove", "played", 4, 0.5,
                                        0.5,
                                        "[{\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 0.5, \"vel\": "
                                            + juce::String (velocity) + ", \"midi\": 60}]"));
        }

        bank.addFromJson (bankJson ("bossa", "keys", playedRows));

        const juce::String lucerneEvents =
            "[{\"grid_beat\": 0.0, \"offset_ms\": -9.0, \"dur_beats\": 0.5, \"vel\": 70, \"midi\": 60,"
            " \"accent\": 0},"
            " {\"grid_beat\": 2.0, \"offset_ms\": 11.0, \"dur_beats\": 0.5, \"vel\": 70, \"midi\": 64,"
            " \"accent\": 4}]";

        bank.addFromJson (bankJson ("bossa", "keys",
                                    { phraseJson ("lu", "keys", "bossa", "groove", "timing", 4, 0.5, 0.5,
                                                  lucerneEvents) }));

        PhraseRequest request;
        request.role = "keys";
        request.genre = "bossa";
        request.bars = 4;
        request.seed = 99;

        const auto played = notesOf (PhrasePlayer::generate (request, context, bank));

        bool ordered = false;
        bool offsetsKept = false;

        if (played.size() == 2)
        {
            ordered = played[0].velocity < played[1].velocity;

            const double expectedFirm = -9.0 * 100.0 / 60000.0;
            const double expectedSecond = 2.0 + 11.0 * 100.0 / 60000.0;
            offsetsKept = std::abs (played[0].startBeats - expectedFirm) < 1.0e-6
                          && std::abs (played[1].startBeats - expectedSecond) < 1.0e-6;
        }

        check ("K3a Lucerne accents order the velocities low then high and keep the offsets",
               ordered && offsetsKept);
    }

    // 8. Keys: a three-note group over C then G7 keeps each third and moves at most 6 semitones.
    {
        PhraseBank bank;
        const auto context = makeContext (16.0, { makeChord (0.0, 4.0, 0, { 0, 4, 7 }, "C"),
                                                  makeChord (4.0, 16.0, 7, { 0, 4, 7, 10 }, "G7") }, 100.0);

        const juce::String events =
            "[{\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 48,"
            " \"hand\": \"LH\", \"group\": 0},"
            " {\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 60,"
            " \"hand\": \"RH\", \"group\": 0},"
            " {\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 64,"
            " \"hand\": \"RH\", \"group\": 0},"
            " {\"grid_beat\": 4.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 48,"
            " \"hand\": \"LH\", \"group\": 1},"
            " {\"grid_beat\": 4.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 60,"
            " \"hand\": \"RH\", \"group\": 1},"
            " {\"grid_beat\": 4.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 64,"
            " \"hand\": \"RH\", \"group\": 1}]";

        bank.addFromJson (bankJson ("pop", "keys",
                                    { phraseJson ("voicings", "keys", "pop", "groove", "played", 4, 0.5, 0.5,
                                                  events) }));

        PhraseRequest request;
        request.role = "keys";
        request.genre = "pop";
        request.bars = 4;
        request.seed = 5150;

        const auto played = notesOf (PhrasePlayer::generate (request, context, bank));

        std::vector<int> first, second;

        for (const auto& event : played)
        {
            if (event.startBeats < 2.0)
                first.push_back (event.pitch);
            else
                second.push_back (event.pitch);
        }

        std::sort (first.begin(), first.end());
        std::sort (second.begin(), second.end());

        const bool thirdC = std::any_of (first.begin(), first.end(),
                                         [] (int p) { return pitchClassOf (p) == 4; });
        const bool thirdG7 = std::any_of (second.begin(), second.end(),
                                          [] (int p) { return pitchClassOf (p) == 11; });

        // No voice crossing: each sorted voice keeps its order and moves by a small interval.
        int motion = 0;
        bool orderKept = first.size() == second.size() && first.size() == 3;

        if (orderKept)
            for (std::size_t i = 0; i < first.size(); ++i)
            {
                motion += std::abs (second[i] - first[i]);

                if (i > 0 && (second[i] <= second[i - 1] || first[i] <= first[i - 1]))
                    orderKept = false;
            }

        check ("K3a keys voicings keep each chord's third with no crossing and small motion",
               orderKept && thirdC && thirdG7 && motion <= 6);
    }

    // 9. Guitar: a four-string group over Em spans at most 4 frets and every pitch is a chord tone.
    {
        PhraseBank bank;
        const auto context = makeContext (16.0, { makeChord (0.0, 16.0, 4, { 0, 3, 7 }, "Em") }, 100.0);

        const juce::String events =
            "[{\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 40,"
            " \"string\": 0, \"fret\": 0, \"group\": 0},"
            " {\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 47,"
            " \"string\": 1, \"fret\": 2, \"group\": 0},"
            " {\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 52,"
            " \"string\": 2, \"fret\": 2, \"group\": 0},"
            " {\"grid_beat\": 0.0, \"offset_ms\": 0.0, \"dur_beats\": 3.5, \"vel\": 90, \"midi\": 55,"
            " \"string\": 3, \"fret\": 0, \"group\": 0}]";

        bank.addFromJson (bankJson ("rock", "guitar",
                                    { phraseJson ("em", "guitar", "rock", "groove", "played", 4, 0.5, 0.5,
                                                  events) }));

        PhraseRequest request;
        request.role = "guitar";
        request.genre = "rock";
        request.bars = 4;
        request.seed = 606;

        const auto played = notesOf (PhrasePlayer::generate (request, context, bank));

        std::vector<int> pitches;

        for (const auto& event : played)
            pitches.push_back (event.pitch);

        std::sort (pitches.begin(), pitches.end());

        bool allChordTones = true;

        for (const int pitch : pitches)
        {
            const int pc = pitchClassOf (pitch);

            if (pc != 4 && pc != 7 && pc != 11)
                allChordTones = false;
        }

        // A shape on standard tuning: each pitch on the lowest string that can play it, and every
        // non-open fret inside a four-fret window.
        static const int kOpenStrings[6] = { 40, 45, 50, 55, 59, 64 };

        std::vector<int> frets;
        bool playable = true;

        for (const int pitch : pitches)
        {
            int bestFret = -1;

            for (int s = 5; s >= 0; --s)
                if (pitch >= kOpenStrings[s])
                {
                    bestFret = pitch - kOpenStrings[s];
                    break;
                }

            if (bestFret < 0 || bestFret > 15)
                playable = false;
            else
                frets.push_back (bestFret);
        }

        int lowestFret = 100, highestFret = -100;

        for (const int fret : frets)
        {
            if (fret <= 0)
                continue;
            lowestFret = juce::jmin (lowestFret, fret);
            highestFret = juce::jmax (highestFret, fret);
        }

        const bool spanOk = playable && (! (highestFret >= lowestFret) || highestFret - lowestFret <= 4);

        check ("K3a guitar shapes stay inside a four-fret span and every pitch is a chord tone",
               pitches.size() == 4 && allChordTones && spanOk);
    }

    // 10. Drums: GMD 22 maps to 42, and a 9-bar region ending at a section change closes on a fill.
    {
        PhraseBank bank;

        const juce::String grooveEvents = simpleEvents (4, 1.0, 22);

        juce::StringArray rows;
        rows.add (phraseJson ("d_groove", "drums", "pop", "groove", "played", 2, 0.5, 0.5, grooveEvents));
        rows.add (phraseJson ("d_fill", "drums", "pop", "fill", "played", 1, 0.5, 0.5,
                              simpleEvents (4, 1.0, 38)));

        bank.addFromJson (bankJson ("pop", "drums", rows));

        PhraseRequest request;
        request.role = "drums";
        request.genre = "pop";
        request.bars = 9;
        request.seed = 321;

        auto context = makeContext (36.0, { makeChord (0.0, 36.0, 0, { 0, 4, 7 }, "C") });
        context.regionEndsAtSectionChange = true;

        const auto drums = PhrasePlayer::generateDrums (request, context, bank);

        bool hatMapped = false;

        for (const auto& note : drums)
            if (note.pitch == 42)
                hatMapped = true;

        bool fillInLastBar = false;

        for (const auto& note : drums)
            if (note.startBeats >= 32.0 - 1.0e-6 && note.pitch == 38)
                fillInLastBar = true;

        check ("K3a drums map GMD 22 to 42 and close a 9-bar region on a fill bar",
               hatMapped && fillInLastBar);
    }

    // 11. A played style with no bank entry falls back to the existing generator.
    {
        te::Engine engine (juce::String ("KantusPhraseBankN6dSelfTest"), nullptr,
                           std::make_unique<PhraseBankHeadlessBehaviour>());

        const auto edit = te::Edit::createSingleTrackEdit (engine);
        edit->getUndoManager().clearUndoHistory();

        te::AudioTrack* track = nullptr;

        for (auto* candidate : te::getAudioTracks (*edit))
        {
            track = candidate;
            break;
        }

        bool fellBack = false;
        bool hadClip = false;

        if (track != nullptr)
        {
            PlayerController::InsertOptions options;
            options.type = "bass";
            options.bars = 4;

            juce::String error;
            const auto* clip = PlayerController::insertRegion (*track, options, &error);
            hadClip = clip != nullptr;

            if (clip != nullptr)
            {
                // The bank holds no techno bass anywhere, so the played style cannot be served and
                // the dispatch must leave the source on the existing bass generator.
                auto params = juce::var (new juce::DynamicObject());
                params.getDynamicObject()->setProperty ("style", "played/bass/techno");

                const auto preview = PlayerController::previewParams (*clip, params);
                const auto source = preview.getProperty ("source", juce::var()).toString();

                fellBack = source.isNotEmpty() && ! source.equalsIgnoreCase ("phrase-bank");
            }
        }

        const bool noBankEntry = ! PhraseBank::shared().has ("techno", "bass");

        check ("K3a a played style with no bank falls back to the existing generator",
               hadClip && noBankEntry && fellBack);
    }

    // 12. A played style survives insertion for every pitched role. The generators' normalisers know
    //     only their own styles, and once turned a played id into their default, so the bank never
    //     played. Where the bank is installed, the region must also be generated from it.
    {
        te::Engine engine (juce::String ("KantusPhraseBankPlayedStyleSelfTest"), nullptr,
                           std::make_unique<PhraseBankHeadlessBehaviour>());

        const auto edit = te::Edit::createSingleTrackEdit (engine);
        edit->getUndoManager().clearUndoHistory();
        edit->ensureNumberOfAudioTracks (3);

        const auto tracks = te::getAudioTracks (*edit);
        const juce::StringArray roles { "bass", "keys", "guitar" };
        bool stylesKept = tracks.size() >= roles.size();
        bool playedWhereInstalled = true;
        juce::String detail;

        for (int i = 0; i < roles.size() && i < tracks.size(); ++i)
        {
            const auto style = PhraseBank::styleId (roles[i], "pop");
            auto params = juce::var (new juce::DynamicObject());
            params.getDynamicObject()->setProperty ("style", style);
            params.getDynamicObject()->setProperty ("seed", 7 + i);

            PlayerController::InsertOptions options;
            options.type = roles[i];
            options.bars = 4;
            options.params = params;

            juce::String error;
            auto* clip = PlayerController::insertRegion (*tracks.getUnchecked (i), options, &error);

            if (clip == nullptr)
            {
                stylesKept = false;
                detail << roles[i] << ": " << error << "; ";
                continue;
            }

            const auto recipe = PlayerController::getRecipe (*clip);
            const auto kept = recipe.getProperty ("style", juce::var()).toString();

            if (kept != style)
            {
                stylesKept = false;
                detail << roles[i] << " style became " << kept << "; ";
            }

            if (PhraseBank::shared().has ("pop", roles[i])
                && recipe.getProperty ("lastSource", juce::var()).toString() != "phrase-bank")
            {
                playedWhereInstalled = false;
                detail << roles[i] << " source " << recipe.getProperty ("lastSource", juce::var()).toString() << "; ";
            }
        }

        check ("K3a a played style survives insertion and plays from the bank where it is installed"
                   + (detail.isNotEmpty() ? " (" + detail + ")" : juce::String()),
               stylesKept && playedWhereInstalled);
    }
}

} // namespace kantus::tests
