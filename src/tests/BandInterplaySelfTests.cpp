#include "tests/BandInterplaySelfTests.h"

#include "engine/BandContextBuilder.h"
#include "engine/BassGenerator.h"
#include "engine/ChordController.h"
#include "engine/KeysGenerator.h"
#include "engine/MarkerController.h"
#include "engine/PlayerController.h"
#include "engine/PlayerLfo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

int minValue(const std::vector<PlayerEvent>& events)
{
    int value = 127;

    for (const auto& event : events)
        value = std::min(value, event.value);

    return value;
}

int maxValue(const std::vector<PlayerEvent>& events)
{
    int value = 0;

    for (const auto& event : events)
        value = std::max(value, event.value);

    return value;
}

std::vector<int> distinctValues(const std::vector<PlayerEvent>& events)
{
    std::vector<int> values;

    for (const auto& event : events)
        if (std::find(values.begin(), values.end(), event.value) == values.end())
            values.push_back(event.value);

    std::sort(values.begin(), values.end());
    return values;
}

bool onlyControllerEvents(const std::vector<PlayerEvent>& events, int controller)
{
    for (const auto& event : events) {
        if (event.kind != PlayerEvent::Kind::controller || event.pitch != controller
            || event.value < 0 || event.value > 127)
            return false;
    }

    return true;
}

bool onTheOneThirtySecondGrid(const std::vector<PlayerEvent>& events)
{
    for (const auto& event : events) {
        const double steps = event.startBeats * 32.0;

        if (std::abs(steps - std::round(steps)) > 1.0e-9)
            return false;
    }

    return true;
}

/** The self-test suite runs without opening an audio device. */
class BandInterplayHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running application engine, or builds a headless one for a single Edit. */
class BandInterplayEditFixture
{
public:
    BandInterplayEditFixture()
    {
        auto engines = te::Engine::getEngines();

        if (!engines.isEmpty()) {
            edit = te::Edit::createSingleTrackEdit(*engines.getFirst());
        } else {
            engine = std::make_unique<te::Engine>(juce::String("KantusBandInterplaySelfTest"), nullptr,
                                                  std::make_unique<BandInterplayHeadlessBehaviour>());
            edit = te::Edit::createSingleTrackEdit(*engine);
        }
    }

    BandInterplayEditFixture(const BandInterplayEditFixture&) = delete;
    BandInterplayEditFixture& operator=(const BandInterplayEditFixture&) = delete;

    te::Edit& get() { return *edit; }

private:
    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<te::Edit> edit;
};

bool sameDecisions(const BandDecisions& a, const BandDecisions& b)
{
    if (a.pushIntoSection != b.pushIntoSection || a.fillOwner != b.fillOwner
        || a.layOut != b.layOut || a.accentMap != b.accentMap
        || a.drumBarVelocity != b.drumBarVelocity || a.fillSpans.size() != b.fillSpans.size())
        return false;

    for (std::size_t i = 0; i < a.fillSpans.size(); ++i)
        if (std::abs(a.fillSpans[i].startBeat - b.fillSpans[i].startBeat) > 1.0e-9
            || std::abs(a.fillSpans[i].endBeat - b.fillSpans[i].endBeat) > 1.0e-9)
            return false;

    return true;
}

} // namespace

void runBandInterplaySelfTests(const CheckFn& check)
{
    // 2M-03: the shared decisions start neutral, so every player behaves as before.
    const BandDecisions neutral;

    check("2M-03 BandDecisions defaults are neutral",
          neutral.isEmpty() && neutral.pushIntoSection.empty() && neutral.fillOwner.empty()
              && neutral.fillSpans.empty() && neutral.layOut.empty()
              && neutral.accentMap.empty() && neutral.drumBarVelocity.empty());

    BandContext context;
    context.regionLengthBeats = 4.0;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = 4;

    PlayerLfoSpec spec;
    spec.sync = PlayerLfoSync::beats;
    spec.controller = 74;
    spec.centre = 64;
    spec.depth = 63;
    spec.rate = 1.0;
    spec.seed = 7;

    spec.shape = PlayerLfoShape::sine;
    const auto sine = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo sine starts at the centre, rises and falls inside one bar",
          sine.size() > 2 && !sine.empty() && sine.front().value == 64
              && maxValue(sine) >= 126 && minValue(sine) <= 2
              && onlyControllerEvents(sine, 74) && onTheOneThirtySecondGrid(sine));

    spec.shape = PlayerLfoShape::triangle;
    const auto triangle = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo triangle reaches both rails and differs from sine",
          triangle.size() > 2 && triangle.front().value == 1
              && maxValue(triangle) >= 126 && minValue(triangle) <= 2
              && playerEventsToCanonicalText(triangle)
                     != playerEventsToCanonicalText(sine));

    spec.shape = PlayerLfoShape::saw;
    const auto saw = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo saw ramps from the bottom rail to near the top",
          saw.size() > 2 && saw.front().value <= 2 && saw.back().value >= 120
              && onlyControllerEvents(saw, 74));

    spec.shape = PlayerLfoShape::square;
    const auto square = playerLfoEvents(context, spec, 0.0, 4.0);
    const auto squareLevels = distinctValues(square);

    check("2M-03 PlayerLfo square holds two rails and thins to its transitions",
          square.size() >= 2 && square.size() <= 4 && squareLevels.size() == 2
              && squareLevels.front() <= 2 && squareLevels.back() >= 126);

    spec.shape = PlayerLfoShape::random;
    const auto random = playerLfoEvents(context, spec, 0.0, 4.0);
    const auto randomAgain = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo random is coordinate keyed and varied",
          random.size() >= 8 && distinctValues(random).size() >= 8
              && playerEventsToCanonicalText(random)
                     == playerEventsToCanonicalText(randomAgain)
              && onlyControllerEvents(random, 74));

    bool syncOk = true;

    for (const auto sync : { PlayerLfoSync::region, PlayerLfoSync::chord, PlayerLfoSync::beats,
                             PlayerLfoSync::free, PlayerLfoSync::random }) {
        spec.shape = PlayerLfoShape::sine;
        spec.sync = sync;
        const auto first = playerLfoEvents(context, spec, 0.0, 4.0);
        const auto second = playerLfoEvents(context, spec, 0.0, 4.0);

        syncOk = syncOk && !first.empty() && onlyControllerEvents(first, 74)
                 && playerEventsToCanonicalText(first) == playerEventsToCanonicalText(second);
    }

    check("2M-03 PlayerLfo writes every sync mode deterministically", syncOk);

    // A depth of 0 never moves the controller, so only the first point is written.
    spec.sync = PlayerLfoSync::beats;
    spec.shape = PlayerLfoShape::sine;
    spec.depth = 0;
    const auto flat = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo thins points whose change is under 1",
          flat.size() == 1 && flat.front().value == 64 && flat.front().startBeats == 0.0);

    // A3-01 (R20 S4, I2): the decisions are populated once per band build from the band
    // seed and the section map, and the followed drummer's fills arrive as fillSpans.
    {
        BandInterplayEditFixture fixture;
        auto& edit = fixture.get();
        edit.getUndoManager().clearUndoHistory();

        auto brain = BandContextBuilder::bandBrain(edit, true, nullptr);
        brain.setProperty(juce::Identifier("bandSeed"), static_cast<juce::int64>(20261127), nullptr);

        MarkerController::add(edit, "Intro", 0.0, 8.0);
        MarkerController::add(edit, "Verse", 8.0, 16.0);
        MarkerController::add(edit, "Chorus", 24.0, 8.0);

        auto* track = te::getAudioTracks(edit).getFirst();
        te::MidiClip* drummerClip = nullptr;

        if (track != nullptr) {
            PlayerController::Settings settings;
            settings.request.style = "rock";
            settings.request.seed = 31;
            settings.request.fills = 0.9;
            settings.request.humanize = 0.2;
            settings.drumMap = "gm";
            drummerClip = PlayerController::insertDrummerRegion(*track, 0.0, 8, settings);
        }

        BandContextBuilder::Options options;
        options.playerType = "bass";
        options.followChords = false;
        options.followTrackId = track != nullptr ? track->itemID : te::EditItemID();
        options.self = nullptr;

        const auto first = BandContextBuilder::build(edit, 0.0, 32.0, options);
        const auto second = BandContextBuilder::build(edit, 0.0, 32.0, options);

        bool fillsOwned = !first.decisions.fillSpans.empty();

        for (const auto& span : first.decisions.fillSpans) {
            const int firstBar = juce::jmax(0, static_cast<int>(std::floor(span.startBeat / 4.0)));
            const int lastBar = juce::jmin(7, static_cast<int>(std::floor((span.endBeat - 1.0e-6) / 4.0)));

            for (int bar = firstBar; bar <= lastBar; ++bar)
                fillsOwned = fillsOwned
                             && bar < static_cast<int>(first.decisions.fillOwner.size())
                             && first.decisions.fillOwner[static_cast<std::size_t>(bar)] == FillOwner::drums;
        }

        check("A3-01 BandDecisionsRepeatForTheSameSongAndCarryTheDrummerFills",
              drummerClip != nullptr && sameDecisions(first.decisions, second.decisions)
                  && first.decisions.fillSpans.size() > 0 && fillsOwned
                  && static_cast<int>(first.decisions.fillOwner.size()) == 8
                  && first.decisions.pushIntoSection.size() == first.sections.size()
                  && first.sections.size() == 3
                  && static_cast<int>(first.decisions.layOut.size()) == 8
                  && first.decisions.layOut[0]);
    }

    // A3-02 (R20 I1, I4): the accent map is per 16th and the drum bar velocity is the mean
    // of the followed drum region, on an exact hand written fixture.
    {
        BandContext meter;
        meter.regionLengthBeats = 8.0;
        meter.pocket.bpm = 120.0;
        meter.pocket.beatsPerBar = 4;

        auto onset = [](double gridBeat, int velocity, float kick, float snare, float cymbal) {
            RhythmOnset value;
            value.beat = gridBeat;
            value.gridBeat = gridBeat;
            value.velocity = velocity;
            value.kick = kick;
            value.snare = snare;
            value.cymbal = cymbal;
            return value;
        };

        meter.followRhythm = { onset(0.0, 100, 1.0f, 0.0f, 0.0f),
                               onset(0.5, 60, 0.0f, 0.0f, 0.0f),
                               onset(1.0, 80, 0.0f, 1.0f, 0.0f),
                               onset(2.0, 120, 0.0f, 0.0f, 1.0f),
                               onset(3.75, 70, 0.7f, 0.0f, 0.0f),
                               onset(4.25, 60, 0.0f, 0.8f, 0.0f) };

        BandContextBuilder::populateDecisions(meter, 99u, {});

        const bool mapped = meter.decisions.accentMap.size() == 32
                            && meter.decisions.accentMap[0] == 1
                            && meter.decisions.accentMap[2] == 0
                            && meter.decisions.accentMap[4] == 2
                            && meter.decisions.accentMap[8] == 3
                            && meter.decisions.accentMap[15] == 1
                            && meter.decisions.accentMap[17] == 2;
        int accentSum = 0;

        for (int value : meter.decisions.accentMap)
            accentSum += value;

        check("A3-02 AccentMapPerSixteenthAndDrumBarVelocityAreExact",
              mapped && accentSum == 9
                  && meter.decisions.drumBarVelocity.size() == 2
                  && std::abs(meter.decisions.drumBarVelocity[0] - 86.0) < 1.0e-9
                  && std::abs(meter.decisions.drumBarVelocity[1] - 60.0) < 1.0e-9);
    }

    // W0-7: "C | N.C. | F | G" through the chord track. The N.C. bar keeps its ChordSpan with no
    // intervals and no root, Bass and Keys start no note in it, and the other bars still play.
    {
        BandInterplayEditFixture fixture;
        auto& edit = fixture.get();
        edit.getUndoManager().clearUndoHistory();

        const std::array<const char*, 4> symbols { "C", "N.C.", "F", "G" };

        for (int bar = 0; bar < 4; ++bar)
            ChordController::addChord(edit, symbols[static_cast<std::size_t>(bar)], bar * 4.0, 4.0);

        auto buildFor = [&edit](const char* playerType) {
            BandContextBuilder::Options options;
            options.playerType = playerType;
            options.followChords = true;
            options.chordSource = "global";
            return BandContextBuilder::build(edit, 0.0, 16.0, options);
        };

        const auto bassContext = buildFor("bass");
        const auto keysContext = buildFor("keys");

        const ChordSpan* restSpan = nullptr;

        for (const auto& span : bassContext.chords)
            if (span.noChord)
                restSpan = &span;

        const bool spanOk = restSpan != nullptr && restSpan->intervals.empty()
                            && std::abs(restSpan->startBeat - 4.0) < 1.0e-6
                            && std::abs(restSpan->endBeat - 8.0) < 1.0e-6;

        check("W0-7 N.C. chord span carries noChord with no root interval (span "
                  + juce::String(restSpan != nullptr ? 1 : 0) + ")",
              spanOk);

        auto noteStartsIn = [](const std::vector<PlayerEvent>& events, double from, double to) {
            int count = 0;

            for (const auto& event : events)
                if (event.isNote() && event.startBeats >= from - 1.0e-6 && event.startBeats < to - 1.0e-6)
                    ++count;

            return count;
        };

        const auto bassEvents = BassGenerator::generate(
            BassGenerator::defaultsForStyle("motownSoul"), bassContext);
        KeysRequest keysRequest = KeysGenerator::defaultsForStyle("balladPiano");
        keysRequest.seed = 21;
        const auto keysEvents = KeysGenerator::generate(keysRequest, keysContext);

        const int bassRest = noteStartsIn(bassEvents, 4.0, 8.0);
        const int keysRest = noteStartsIn(keysEvents, 4.0, 8.0);
        const int bassPlayed = noteStartsIn(bassEvents, 0.0, 4.0) + noteStartsIn(bassEvents, 8.0, 16.0);
        const int keysPlayed = noteStartsIn(keysEvents, 0.0, 4.0) + noteStartsIn(keysEvents, 8.0, 16.0);

        check("W0-7 Bass and Keys start no note in the N.C. bar (bass " + juce::String(bassRest)
                  + ", keys " + juce::String(keysRest) + ")",
              bassRest == 0 && keysRest == 0);
        check("W0-7 Bass and Keys still play bars 1, 3 and 4 (bass " + juce::String(bassPlayed)
                  + ", keys " + juce::String(keysPlayed) + ")",
              bassPlayed > 0 && keysPlayed > 0
                  && noteStartsIn(bassEvents, 0.0, 4.0) > 0 && noteStartsIn(bassEvents, 12.0, 16.0) > 0
                  && noteStartsIn(keysEvents, 0.0, 4.0) > 0 && noteStartsIn(keysEvents, 12.0, 16.0) > 0);

        // Keys that ignore the chords hold one chord for the region. When the region starts on
        // N.C. that chord must still get real chord tones and play.
        BandContext leadingRest = keysContext;
        for (auto& span : leadingRest.chords)
            if (std::abs(span.startBeat) < 1.0e-6)
                span = ChordSpan { span.startBeat, span.endBeat, "N.C.", 0, -1, {}, false, true };
        KeysRequest unfollowed = keysRequest;
        unfollowed.followChords = false;
        const auto heldEvents = KeysGenerator::generate(unfollowed, leadingRest);
        check("W0-7 Keys not following chords still play when the region starts on N.C. (notes "
                  + juce::String(noteStartsIn(heldEvents, 0.0, 16.0)) + ")",
              noteStartsIn(heldEvents, 0.0, 16.0) > 0);
    }
}

} // namespace kantus::tests
