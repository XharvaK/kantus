#include "tests/OddMeterSelfTests.h"

#include "engine/BandContext.h"
#include "engine/AudioSession.h"
#include "engine/BassGenerator.h"
#include "engine/CommandService.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/KeysGenerator.h"
#include "engine/PlayerController.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/SessionPlayerPatch.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

/** A real BandContext for an odd meter, with the quarter-note bar model of 2H-A03:
    beatsPerBar is the numerator and beatUnit is 4 / denominator, so a 9/8 bar is
    4.5 quarter beats and a 5/4 bar is 5. */
BandContext oddContext (int numerator, int denominator, int bars)
{
    BandContext context;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = numerator;
    context.pocket.beatUnit = 4.0 / static_cast<double> (denominator);
    context.pocket.humanize = 0.0;
    context.pocket.swing = 0.0;
    context.pocket.feel = 0.0;
    context.pocket.bandSeed = 4242;
    context.regionStartBar = 0;
    context.regionLengthBeats = static_cast<double> (bars) * context.beatsPerBar();
    return context;
}

DrummerRequest oddRequest (int bars, int legacyBeatsPerBar, double fills = 0.0)
{
    DrummerRequest request;
    request.style = "rock";
    request.bars = bars;
    request.beatsPerBar = legacyBeatsPerBar;
    request.bpm = 120.0;
    request.complexity = 0.5;
    request.intensity = 0.55;
    request.ghostAmount = 0.5;
    request.dynamics = 0.7;
    request.feel = 0.0;
    request.humanize = 0.0;
    request.swing = 0.0;
    request.fills = fills;
    request.seed = 4242;
    return request;
}

bool hasNoteAt (const std::vector<DrumNote>& notes, int pitch, double beat, double tolerance = 0.02)
{
    for (const auto& note : notes)
        if (note.pitch == pitch && std::abs (note.startBeats - beat) <= tolerance)
            return true;

    return false;
}

int countAt (const std::vector<DrumNote>& notes, int pitch, double beat, double tolerance = 0.02)
{
    int count = 0;

    for (const auto& note : notes)
        if (note.pitch == pitch && std::abs (note.startBeats - beat) <= tolerance)
            ++count;

    return count;
}

double velocityAt (const std::vector<DrumNote>& notes, int pitch, double beat, double tolerance = 0.02)
{
    double velocity = 0.0;

    for (const auto& note : notes)
        if (note.pitch == pitch && std::abs (note.startBeats - beat) <= tolerance)
            velocity = juce::jmax (velocity, static_cast<double> (note.velocity));

    return velocity;
}

/** The first bar of each variant: bar 0 is the first named grouping, bar 1 the second,
    so a region starting at bar 0 exposes both deterministically. */
constexpr int kBar0 = 0;
constexpr int kBar1 = 1;

/** The groups of bar 0 for the first named variant, as region beats. The tests write them
    explicitly so a failure names the musical position, not an internal index. */
std::vector<double> firstVariantGroups (int numerator, int denominator)
{
    if (denominator == 8 && numerator == 9) return { 0.0, 1.0, 2.0, 3.0, 4.5 };
    if (denominator == 8 && numerator == 7) return { 0.0, 1.0, 2.0, 3.5 };
    if (denominator == 4 && numerator == 5) return { 0.0, 3.0, 5.0 };
    return { 0.0 };
}

BandContext harmonyContext (int numerator, int denominator, int bars, double midGroupChange)
{
    auto context = oddContext (numerator, denominator, bars);
    const double bar = context.beatsPerBar();

    ChordSpan d;
    d.startBeat = 0.0;
    d.endBeat = midGroupChange;
    d.rootPc = 2;
    d.symbol = "Dm7";
    d.intervals = { 0, 3, 7, 10 };

    ChordSpan g;
    g.startBeat = midGroupChange;
    g.endBeat = bar;
    g.rootPc = 7;
    g.symbol = "G7";
    g.intervals = { 0, 4, 7, 10 };

    ChordSpan c;
    c.startBeat = bar;
    c.endBeat = static_cast<double> (bars) * bar;
    c.rootPc = 0;
    c.symbol = "Cmaj7";
    c.intervals = { 0, 4, 7, 11 };

    context.chords = { d, g, c };
    context.normalise();
    return context;
}

bool hasPlanAt (const std::vector<BassApproachPlan>& plans, double beat)
{
    for (const auto& plan : plans)
        if (std::abs (plan.changeBeat - beat) <= 0.02)
            return true;

    return false;
}

bool hasEventAt (const std::vector<PlayerEvent>& events, double beat,
                 const juce::StringArray& articulations, double tolerance = 0.02)
{
    for (const auto& event : events)
        if (event.isNote() && std::abs (event.startBeats - beat) <= tolerance
            && (articulations.isEmpty() || articulations.contains (event.articulation)))
            return true;

    return false;
}

bool crossesGroupBoundaryBeyondTie (const std::vector<PlayerEvent>& events,
                                    const std::vector<double>& boundaries)
{
    for (const auto& event : events)
    {
        if (! event.isNote())
            continue;

        const double end = event.endBeats();

        for (std::size_t i = 1; i < boundaries.size(); ++i)
        {
            const double boundary = boundaries[i];

            if (event.startBeats < boundary - 1.0e-6 && end > boundary + 0.25 + 1.0e-6)
                return true;
        }
    }

    return false;
}

juce::var paramsWithStyle (const juce::String& style)
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("style", style);
    return juce::var (object);
}

/** W1-FIX2: a one-cycle sine SFZ bank in a fresh folder, so an async load really decodes on the loader
    thread. Returns the SFZ file, or an empty file when the folder cannot be written. */
juce::File writeAsyncLoadTestSfz (const juce::File& folder)
{
    folder.createDirectory();
    const auto wav = folder.getChildFile ("asyncTone.wav");
    wav.deleteFile();
    std::unique_ptr<juce::OutputStream> stream (wav.createOutputStream().release());

    if (stream == nullptr)
        return {};

    juce::WavAudioFormat wavFormat;
    auto writer = wavFormat.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                         .withSampleRate (44100.0)
                                                         .withNumChannels (1)
                                                         .withBitsPerSample (16));
    if (writer == nullptr)
        return {};

    juce::AudioBuffer<float> tone (1, 4410);

    for (int i = 0; i < tone.getNumSamples(); ++i)
        tone.setSample (0, i, static_cast<float> (0.4 * std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / 44100.0)));

    if (! writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples()))
        return {};

    writer.reset();

    const auto sfz = folder.getChildFile ("asyncTone.sfz");
    sfz.replaceWithText ("<region> sample=asyncTone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127\n");
    return sfz;
}

/** W1-FIX2: a load still decoding when its plugin is destroyed must never reach the plugin, and no
    completion callback may run after the destruction. The loader thread is slowed by the test hook,
    so the destruction always lands mid load. The message loop is pumped after each destruction, which
    is where a publish posted by the loader thread would run. */
void testAsyncLoadDestroyedMidLoad (const CheckFn& check)
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("kantus-w1fix2-async-" + juce::Uuid().toString());
    const auto sfz = writeAsyncLoadTestSfz (folder);

    if (sfz == juce::File()) {
        check ("W1-FIX2 async load test bank could not be written", false);
        return;
    }

    constexpr int kRounds = 30;
    constexpr int kDelayMs = 40;
    StarterInstrumentPlugin::setLoadDelayForTest (kDelayMs);

    auto lateCallbacks = std::make_shared<std::atomic<int>> (0);
    int loadsStarted = 0;
    int pluginsGone = 0;

    for (int round = 0; round < kRounds; ++round) {
        auto destroyed = std::make_shared<std::atomic<bool>> (false);
        std::unique_ptr<te::SafeSelectable<te::Plugin>> watch;

        {
            // The session owns the edit and its plugin cache, so closing it destroys the plugin.
            AudioSession session (false);
            auto plugin = session.getEdit().getPluginCache().createNewPlugin (StarterInstrumentPlugin::xmlTypeName, {});
            auto* starter = dynamic_cast<StarterInstrumentPlugin*> (plugin.get());

            if (starter == nullptr)
                continue;

            watch = std::make_unique<te::SafeSelectable<te::Plugin>> (*plugin);
            const bool started = starter->loadSfzFileAsync (sfz, [destroyed, lateCallbacks] (bool) {
                if (destroyed->load())
                    lateCallbacks->fetch_add (1);
            });
            loadsStarted += started ? 1 : 0;
        }

        pluginsGone += (watch != nullptr && watch->get() == nullptr) ? 1 : 0;
        destroyed->store (true);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (kDelayMs + 60);
    }

    StarterInstrumentPlugin::setLoadDelayForTest (0);
    folder.deleteRecursively();

    check ("W1-FIX2 async loads destroyed mid load ran no callback after destruction (late "
               + juce::String (lateCallbacks->load()) + ", plugins gone " + juce::String (pluginsGone) + " of "
               + juce::String (kRounds) + ")",
           lateCallbacks->load() == 0 && loadsStarted == kRounds && pluginsGone == kRounds);
}

/** W1-FIX2: destroying a plugin must not wait behind another instance's decode of the same bank. The
    first instance holds the decode claim for three seconds (test hook), the second waits on that claim,
    and destroying the second must return at once rather than stalling until the claim is released. */
void testDestroyDoesNotWaitForForeignDecode (const CheckFn& check)
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("kantus-w1fix2-wait-" + juce::Uuid().toString());
    const auto sfz = writeAsyncLoadTestSfz (folder);

    if (sfz == juce::File()) {
        check ("W1-FIX2 wait test bank could not be written", false);
        return;
    }

    AudioSession owner (false);
    auto ownerPlugin = owner.getEdit().getPluginCache().createNewPlugin (StarterInstrumentPlugin::xmlTypeName, {});
    auto* owned = dynamic_cast<StarterInstrumentPlugin*> (ownerPlugin.get());

    StarterInstrumentPlugin::setLoadDelayForTest (3000);
    const bool ownerStarted = owned != nullptr && owned->loadSfzFileAsync (sfz);

    auto waiter = std::make_unique<AudioSession> (false);
    auto waiterPlugin = waiter->getEdit().getPluginCache().createNewPlugin (StarterInstrumentPlugin::xmlTypeName, {});
    auto* waiting = dynamic_cast<StarterInstrumentPlugin*> (waiterPlugin.get());
    const bool waiterStarted = waiting != nullptr && waiting->loadSfzFileAsync (sfz);

    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    waiterPlugin = nullptr;
    const auto start = juce::Time::getMillisecondCounterHiRes();
    waiter.reset();
    const double destroyMs = juce::Time::getMillisecondCounterHiRes() - start;

    StarterInstrumentPlugin::setLoadDelayForTest (0);
    ownerPlugin = nullptr;
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    folder.deleteRecursively();

    check ("W1-FIX2 destroying a plugin does not wait for another instance's decode (destroy took "
               + juce::String (static_cast<int> (destroyMs)) + " ms, started " + juce::String (ownerStarted ? 1 : 0)
               + "/" + juce::String (waiterStarted ? 1 : 0) + ")",
           ownerStarted && waiterStarted && destroyMs < 1500.0);
}

/** W1-FIX2: a player jam whose instrument loads run asynchronously, with its session destroyed straight
    after the jam returns, again and again. The test passes by surviving every round. */
void testAsyncJamSessionsDestroyedMidLoad (const CheckFn& check)
{
    constexpr int kRounds = 30;
    StarterInstrumentPlugin::setLoadDelayForTest (25);
    int completed = 0;

    for (int round = 0; round < kRounds; ++round) {
        {
            AudioSession jamSession (false);
            CommandService service (jamSession);
            auto request = new juce::DynamicObject();
            request->setProperty ("genre", "turkishpop");
            request->setProperty ("meter", "4/4");
            request->setProperty ("bars", 2);
            request->setProperty ("seed", 1000 + round);
            service.execute ("player.jam", juce::var (request), "w1fix2-jam-" + juce::String (round));
            ++completed;
        }

        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    StarterInstrumentPlugin::setLoadDelayForTest (0);
    check ("W1-FIX2 async jam sessions destroyed mid load all survive " + juce::String (kRounds) + " rounds (completed "
               + juce::String (completed) + ")",
           completed == kRounds);
}

} // namespace

void runOddMeterSelfTests (const CheckFn& check)
{
    // K-01: 9/8 is 4.5 quarter beats, grouped 2+2+2+3. The kick follows the group
    // starts, the backbeat lands on the last group, and nothing lands on a rounded
    // 5 beat bar line.
    {
        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        const auto notes = DrummerGenerator::generate (request, context);

        const double bar0 = 0.0;
        const bool groupKicks = hasNoteAt (notes, 36, bar0 + 0.0)
                                && hasNoteAt (notes, 36, bar0 + 1.0)
                                && hasNoteAt (notes, 36, bar0 + 2.0);
        const bool backbeat = hasNoteAt (notes, 38, bar0 + 3.0)
                              && ! hasNoteAt (notes, 38, bar0 + 1.0)
                              && ! hasNoteAt (notes, 38, bar0 + 4.0);
        const bool noRoundedBar = ! hasNoteAt (notes, 36, 5.0)
                                  && ! hasNoteAt (notes, 49, 5.0)
                                  && ! hasNoteAt (notes, 36, 9.0)
                                  && ! hasNoteAt (notes, 49, 9.0);

        check ("OddMeter_9_8KickAndSnareFollow2Plus2Plus2Plus3",
               groupKicks && backbeat && noRoundedBar);
        const int downbeatKickVelocity = static_cast<int> (velocityAt (notes, 36, 0.0));
        const int backbeatVelocity = static_cast<int> (velocityAt (notes, 38, 3.0));
        const int groupHatVelocity = static_cast<int> (velocityAt (notes, 42, 1.0));
        check ("OddMeter_9_8Measured (notes " + juce::String (static_cast<int> (notes.size()))
                   + ", kick " + juce::String (downbeatKickVelocity)
                   + ", snare " + juce::String (backbeatVelocity)
                   + ", hat " + juce::String (groupHatVelocity) + ")",
               downbeatKickVelocity > backbeatVelocity
               && backbeatVelocity > groupHatVelocity && groupHatVelocity > 0);
        check ("OddMeter_9_8GroupStartKickIsAccented",
               velocityAt (notes, 36, 0.0) > velocityAt (notes, 36, 1.0));
    }

    // N3b: spec 45 Part C gives 9/8 the default 2+2+2+3 in every bar. The alternate 3+2+2+2 is only a user
    // override, so the odd bar of the region must not switch to it by bar parity.
    {
        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        const auto notes = DrummerGenerator::generate (request, context);

        const double bar1 = 4.5;
        const bool groupKicks = hasNoteAt (notes, 36, bar1 + 0.0)
                                && hasNoteAt (notes, 36, bar1 + 1.0)
                                && hasNoteAt (notes, 36, bar1 + 2.0);
        const bool backbeat = hasNoteAt (notes, 38, bar1 + 3.0)
                              && ! hasNoteAt (notes, 38, bar1 + 3.5);

        check ("OddMeter_9_8EveryBarKeepsDefault2Plus2Plus2Plus3", groupKicks && backbeat);
    }

    // K-01 and N3b: 7/8 (legacy rounded to 4) must follow 2+2+3 in every bar, never 4/4 and never 3+2+2 by parity.
    {
        const auto context = oddContext (7, 8, 2);
        auto request = oddRequest (2, 4);
        const auto notes = DrummerGenerator::generate (request, context);

        const bool firstVariant = hasNoteAt (notes, 36, 0.0)
                                  && hasNoteAt (notes, 36, 1.0)
                                  && hasNoteAt (notes, 38, 2.0)
                                  && ! hasNoteAt (notes, 38, 1.0)
                                  && ! hasNoteAt (notes, 38, 3.0);

        const double bar1 = 3.5;
        const bool secondVariant = hasNoteAt (notes, 36, bar1 + 0.0)
                                   && hasNoteAt (notes, 36, bar1 + 1.0)
                                   && hasNoteAt (notes, 38, bar1 + 2.0)
                                   && ! hasNoteAt (notes, 38, bar1 + 2.5);

        check ("OddMeter_7_8FollowsGroupStartsNotFourFour", firstVariant && secondVariant);
    }

    // N3b: 5/4 keeps its default 3+2 in every bar (spec 45 Part C); 2+3 is only a user override.
    {
        const auto context = oddContext (5, 4, 2);
        auto request = oddRequest (2, 5);
        const auto notes = DrummerGenerator::generate (request, context);

        const bool firstVariant = hasNoteAt (notes, 36, 0.0)
                                  && hasNoteAt (notes, 38, 3.0)
                                  && ! hasNoteAt (notes, 38, 1.0)
                                  && ! hasNoteAt (notes, 38, 4.0);

        const double bar1 = 5.0;
        const bool secondVariant = hasNoteAt (notes, 36, bar1 + 0.0)
                                   && hasNoteAt (notes, 38, bar1 + 3.0)
                                   && ! hasNoteAt (notes, 38, bar1 + 2.0);

        check ("OddMeter_5_4KeepsDefault3Plus2InEveryBar", firstVariant && secondVariant);
    }

    // K-01: a fill ends exactly on the bar line and its crash lands on the next
    // downbeat, not on a rounded 5 beat bar.
    {
        // N3: a crash lands on a downbeat only after a big fill bar, and bar 3 of a five bar
        // region is a small fill. The fill is therefore on bar 7 of a nine bar region, whose
        // next downbeat is bar 8.
        const auto context = oddContext (9, 8, 9);
        auto request = oddRequest (9, 5, 1.0);
        const auto notes = DrummerGenerator::generate (request, context);

        const double fillEnd = 8.0 * 4.5;
        const double nextDownbeat = fillEnd;
        bool crashOnDownbeat = false;
        bool hitAfterFillEnd = false;

        for (const auto& note : notes)
        {
            if (std::abs (note.startBeats - nextDownbeat) <= 0.02 && note.pitch == request.crashNote)
                crashOnDownbeat = true;

            if (note.startBeats > fillEnd + 0.02 && note.startBeats < nextDownbeat + 0.25)
                hitAfterFillEnd = true;
        }

        check ("OddMeter_FillEndsAtBarLineAndCrashLandsOnNextDownbeat",
               crashOnDownbeat && ! hitAfterFillEnd
               && ! hasNoteAt (notes, request.crashNote, 20.0));
    }

    // K-01: same seed and context give the identical event hash.
    {
        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        const auto first = DrummerGenerator::generate (request, context);
        const auto second = DrummerGenerator::generate (request, context);

        check ("OddMeter_DrummerIsDeterministic",
               ! first.empty() && first.size() == second.size()
               && DrummerGenerator::goldenHash (first) == DrummerGenerator::goldenHash (second));
    }

    // K-01: zero corpus choice and zero rock fallback in an odd meter, even for a style
    // without a dedicated profile. Both named groupings are reachable and named.
    {
        const auto variants = meters::groupingVariants (9, 8);
        const bool twoVariants = variants.size() == 2
                                 && meters::groupingName (9, 8, 0) == "2+2+2+3"
                                 && meters::groupingName (9, 8, 1) == "3+2+2+2";
        check ("OddMeter_9_8BothGroupingsAreRepresentable", twoVariants);

        const auto context = oddContext (9, 8, 2);
        auto request = oddRequest (2, 5);
        request.style = "unknownStylePlaceholder";
        const auto notes = DrummerGenerator::generate (request, context);
        const auto info = DrummerGenerator::lastGenerationInfo();

        juce::String corpusReason;
        const bool corpusRefused = ! DrumGrooveEngine::canServe (request, context,
                                                                 GrooveLibrary::shared(),
                                                                 &corpusReason);
        check ("OddMeter_NoCorpusNoRockFallbackForUnknownStyle",
               ! notes.empty() && info.oddMeter && ! info.corpusTablesUsed
               && ! info.rockFallback && info.fallbackWarning.isEmpty()
               && info.rulesProfile == "oddMeter"
               && std::abs (info.barLengthBeats - 4.5) < 1.0e-9
               && corpusRefused && corpusReason.contains ("odd meter"));
    }

    // K-02: bass target planning moves a mid group chord change to the next group start,
    // and the approach is the last pulse before it, not the last beat of a 4 beat bar.
    {
        struct Case
        {
            const char* name;
            int numerator;
            int denominator;
            double midChange;
            double aligned;
            double pulse;
        };

        const Case cases[] = {
            { "9_8", 9, 8, 2.5, 3.0, 0.5 },
            { "7_8", 7, 8, 1.75, 2.0, 0.5 },
            { "5_4", 5, 4, 2.0, 3.0, 1.0 },
        };

        for (const auto& item : cases)
        {
            const auto context = harmonyContext (item.numerator, item.denominator, 2, item.midChange);

            BassRequest request;
            request.style = "rockFinger";
            request.bars = 2;
            request.complexity = 0.55;
            request.melody = 1.0;
            request.phrasing = 0.6;
            request.seed = 9191;

            const auto plans = BassGenerator::planApproaches (request, context);
            const bool aligned = hasPlanAt (plans, item.aligned);
            const bool leftBehind = hasPlanAt (plans, item.midChange);
            const auto events = BassGenerator::generate (request, context);
            const bool approachOnLastPulse = hasEventAt (events, item.aligned - item.pulse,
                                                         juce::StringArray { "approach" });

            if (item.numerator == 5)
            {
                int approaches = 0;

                for (const auto& event : events)
                    if (event.isNote() && event.articulation == "approach")
                        ++approaches;

                check ("OddMeter_Bass5_4Measured (approaches " + juce::String (approaches)
                           + ", notes " + juce::String (static_cast<int> (events.size())) + ")",
                       approaches >= 2);
            }

            check (juce::String ("OddMeter_BassAlignsChordChangeToGroupStart_") + item.name,
                   aligned && ! leftBehind);
            check (juce::String ("OddMeter_BassApproachIsLastPulse_") + item.name,
                   approachOnLastPulse);
        }
    }

    // K-02: no bass note crosses a group boundary except a short deliberate legato tie.
    {
        const auto context = harmonyContext (9, 8, 2, 2.5);

        BassRequest request;
        request.style = "rockFinger";
        request.bars = 2;
        request.complexity = 0.55;
        request.melody = 1.0;
        request.phrasing = 1.0;
        request.seed = 9191;

        const auto events = BassGenerator::generate (request, context);
        std::vector<double> boundaries;

        for (int bar = 0; bar < 2; ++bar)
        {
            for (double group : context.groupStartsInBar (bar))
                boundaries.push_back (group);

            boundaries.push_back (context.barStart (bar + 1));
        }

        std::sort (boundaries.begin(), boundaries.end());
        boundaries.erase (std::unique (boundaries.begin(), boundaries.end()), boundaries.end());

        check ("OddMeter_BassDoesNotCrossGroupBoundaries",
               ! events.empty() && ! crossesGroupBoundaryBeyondTie (events, boundaries));
    }

    // K-02: keys land a chord on the aligned group start and a pickup on the last pulse
    // before it. A 5/4 3+2 bar has a change at 2.0 that belongs on 3.0.
    {
        const auto context = harmonyContext (5, 4, 2, 2.0);

        KeysRequest request;
        request.style = "blockChords";
        request.bars = 2;
        request.complexity = 0.45;
        request.intensity = 0.5;
        request.seed = 9191;

        const auto events = KeysGenerator::generate (request, context);
        const juce::StringArray chordArticulations { "chord", "push", "landing", "approach", "stab", "voice" };
        const bool chordAtGroup = hasEventAt (events, 3.0, chordArticulations);
        const bool pickupOnLastPulse = hasEventAt (events, 2.0, juce::StringArray { "approach", "push" });

        check ("OddMeter_KeysChordLandsOnGroupStart", chordAtGroup);
        check ("OddMeter_KeysPickupIsLastPulse", pickupOnLastPulse);
    }

    // K-02: determinism for both players.
    {
        const auto context = harmonyContext (9, 8, 2, 2.5);

        BassRequest bass;
        bass.style = "rockFinger";
        bass.bars = 2;
        bass.melody = 1.0;
        bass.seed = 9191;

        KeysRequest keys;
        keys.style = "blockChords";
        keys.bars = 2;
        keys.seed = 9191;

        const auto bassFirst = BassGenerator::generate (bass, context);
        const auto bassSecond = BassGenerator::generate (bass, context);
        const auto keysFirst = KeysGenerator::generate (keys, context);
        const auto keysSecond = KeysGenerator::generate (keys, context);

        check ("OddMeter_BassAndKeysAreDeterministic",
               ! bassFirst.empty() && ! keysFirst.empty()
               && playerEventsHash (bassFirst) == playerEventsHash (bassSecond)
               && playerEventsHash (keysFirst) == playerEventsHash (keysSecond));

        check ("OddMeter_BassAndKeysHashes (bass " + playerEventsHash (bassFirst)
                   + ", keys " + playerEventsHash (keysFirst) + ")",
               playerEventsHash (bassFirst).length() == 16 && playerEventsHash (keysFirst).length() == 16);
    }

    // K-02: the two 5/4 variants differ only where the grouping differs. A note that moves
    // between the two takes sits on a group start of one variant or the other.
    {
        auto contextA = harmonyContext (5, 4, 2, 2.0);
        auto contextB = contextA;
        contextA.pocket.groupStarts = { { 0.0, 3.0 }, { 0.0, 3.0 } };
        contextB.pocket.groupStarts = { { 0.0, 2.0 }, { 0.0, 2.0 } };

        BassRequest bass;
        bass.style = "rockFinger";
        bass.bars = 2;
        bass.melody = 1.0;
        bass.seed = 9191;

        KeysRequest keys;
        keys.style = "blockChords";
        keys.bars = 2;
        keys.seed = 9191;

        const auto bassA = BassGenerator::generate (bass, contextA);
        const auto bassB = BassGenerator::generate (bass, contextB);
        const auto keysA = KeysGenerator::generate (keys, contextA);
        const auto keysB = KeysGenerator::generate (keys, contextB);

        auto hasMatch = [] (const std::vector<PlayerEvent>& events, const PlayerEvent& note)
        {
            for (const auto& other : events)
                if (other.isNote() && other.pitch == note.pitch
                    && std::abs (other.startBeats - note.startBeats) <= 0.05)
                    return true;

            return false;
        };

        auto differsOnlyAtGroupLines = [&hasMatch] (const std::vector<PlayerEvent>& a,
                                                  const std::vector<PlayerEvent>& b,
                                                  const BandContext& ca, const BandContext& cb)
        {
        auto groupOrPulseBefore = [] (const BandContext& context, double beat)
        {
            const double pulse = context.pulseBeats();
            const int bar = context.barOf (beat);

            for (int b = bar; b <= bar + 1; ++b)
                for (double group : context.groupStartsInBar (b))
                    if (beat >= group - pulse - 0.06 && beat <= group + 0.06)
                        return true;

            return false;
        };

            for (const auto& event : a)
            {
                if (! event.isNote())
                    continue;

                if (hasMatch (b, event))
                    continue;

                if (! groupOrPulseBefore (ca, event.startBeats)
                    && ! groupOrPulseBefore (cb, event.startBeats))
                    return false;
            }

            return true;
        };

        check ("OddMeter_5_4VariantsDiffer (bass " + juce::String (playerEventsHash (bassA) != playerEventsHash (bassB) ? 1 : 0)
                   + ", keys " + juce::String (playerEventsHash (keysA) != playerEventsHash (keysB) ? 1 : 0) + ")",
               playerEventsHash (bassA) != playerEventsHash (bassB)
               && playerEventsHash (keysA) != playerEventsHash (keysB));
        check ("OddMeter_5_4BassVariantsDifferOnlyAtGroupStarts",
               differsOnlyAtGroupLines (bassA, bassB, contextA, contextB));
        check ("OddMeter_5_4KeysVariantsDifferOnlyAtGroupStarts",
               differsOnlyAtGroupLines (keysA, keysB, contextA, contextB));
    }

    // K-02: the second 9/8 grouping (3+2+2+2) aligns a change at 2.0 to 2.5.
    {
        auto context = harmonyContext (9, 8, 2, 2.0);
        context.pocket.groupStarts = { { 0.0, 1.5, 2.5, 3.5 }, { 0.0, 1.5, 2.5, 3.5 } };

        BassRequest request;
        request.style = "rockFinger";
        request.bars = 2;
        request.melody = 1.0;
        request.seed = 9191;

        const auto plans = BassGenerator::planApproaches (request, context);
        check ("OddMeter_BassAlignsChangeToSecond9_8Grouping", hasPlanAt (plans, 2.5));
    }

    // K-03: the Turkish pop jam genre validates through the patch layer, and its three styles
    // generate. The drummer style is an existing dedicated profile; the Turkish pop voice
    // comes from the odd meter group layer.
    // W0-9 hides the genre and its styles from every list (Doc's rule: no Turkish music in
    // Session Players). A project or recipe that names them still works, so the style names
    // are written out here instead of read from the genre listing.
    {
        check ("OddMeter_TurkishPopGenreHiddenFromListings",
               ! SessionPlayerJam::genreNames().contains ("turkishpop"));

        const juce::String drummerStyle { "turkishpop" };
        const juce::String bassStyle { "turkishPop" };
        const juce::String keysStyle { "turkishPop" };

        const auto drummerProblem = SessionPlayerPatch::validateParams ("drummer", paramsWithStyle (drummerStyle));
        const auto bassProblem = SessionPlayerPatch::validateParams ("bass", paramsWithStyle (bassStyle));
        const auto keysProblem = SessionPlayerPatch::validateParams ("keys", paramsWithStyle (keysStyle));

        check ("OddMeter_TurkishPopGenreValidates",
               drummerProblem.isEmpty() && bassProblem.isEmpty() && keysProblem.isEmpty());
        // W0-9: the bass and keys turkish styles are hidden from styleIds() and kept in the
        // full list (includeHidden), which is what validation reads for old projects.
        check ("OddMeter_TurkishPopStyleLists",
               ! BassGenerator::styleIds().contains (bassStyle)
               && BassGenerator::styleIds (true).contains (bassStyle)
               && ! KeysGenerator::styleIds().contains (keysStyle)
               && KeysGenerator::styleIds (true).contains (keysStyle)
               && DrummerGenerator::hasDedicatedProfile (drummerStyle)
               && DrummerGenerator::hasDedicatedProfile ("turkishpop"));

        const auto context = harmonyContext (9, 8, 2, 2.0);

        DrummerRequest drums;
        drums.style = drummerStyle;
        drums.bars = 2;
        drums.beatsPerBar = 5;
        drums.humanize = 0.0;
        drums.seed = 6262;

        const auto drumNotes = DrummerGenerator::generate (drums, context);
        const bool aksakAccents = hasNoteAt (drumNotes, 36, 0.0)
                                  && hasNoteAt (drumNotes, 36, 1.0)
                                  && hasNoteAt (drumNotes, 36, 2.0)
                                  && hasNoteAt (drumNotes, 38, 3.0);

        BassRequest bass;
        bass.style = bassStyle;
        bass.bars = 2;
        bass.melody = 1.0;
        bass.seed = 6262;

        KeysRequest keys;
        keys.style = keysStyle;
        keys.bars = 2;
        keys.seed = 6262;

        const auto bassEvents = BassGenerator::generate (bass, context);
        const auto keysEvents = KeysGenerator::generate (keys, context);

        check ("OddMeter_TurkishPopBandFollowsAksak",
               aksakAccents && ! bassEvents.empty() && ! keysEvents.empty());

        const auto firstDrums = DrummerGenerator::generate (drums, context);
        check ("OddMeter_TurkishPopIsDeterministic",
               DrummerGenerator::goldenHash (drumNotes) == DrummerGenerator::goldenHash (firstDrums)
               && playerEventsHash (bassEvents) == playerEventsHash (BassGenerator::generate (bass, context))
               && playerEventsHash (keysEvents) == playerEventsHash (KeysGenerator::generate (keys, context)));

        check ("OddMeter_AksakRequires9_8",
               SessionPlayerJam::aksakProblem (9, 8).isEmpty()
               && ! SessionPlayerJam::aksakProblem (4, 4).isEmpty()
               && SessionPlayerJam::aksakProblem (5, 4).contains ("9/8"));

        // Section 8 #5: Session-backed player.jam execution in 9/8 aksak vs 4/4 rejection.
        AudioSession jamSession (false);
        auto& jamEdit = jamSession.getEdit();
        jamEdit.tempoSequence.getTimeSig (0)->numerator = 9;
        jamEdit.tempoSequence.getTimeSig (0)->denominator = 8;

        CommandService service (jamSession);
        auto reqAksak = new juce::DynamicObject();
        reqAksak->setProperty ("genre", "turkishpop");
        reqAksak->setProperty ("meter", "9/8");
        reqAksak->setProperty ("bars", 2);
        reqAksak->setProperty ("seed", 9876);
        const auto okResult = service.execute ("player.jam", juce::var (reqAksak), "odd-jam-98");

        jamEdit.tempoSequence.getTimeSig (0)->numerator = 4;
        jamEdit.tempoSequence.getTimeSig (0)->denominator = 4;
        auto reqBad = new juce::DynamicObject();
        reqBad->setProperty ("genre", "turkishpop");
        reqBad->setProperty ("aksak", true);
        reqBad->setProperty ("bars", 2);
        const auto badResult = service.execute ("player.jam", juce::var (reqBad), "odd-jam-44");

        int drumCount = 0;
        for (auto* t : te::getAudioTracks (jamEdit))
            for (auto* c : t->getClips())
                if (auto* mc = dynamic_cast<te::MidiClip*> (c))
                    if (PlayerController::isPlayerRegion (*mc) && PlayerController::playerType (*mc) == "drummer")
                        drumCount += mc->getSequence().getNumNotes();

        check ("OddMeter_PlayerJamAksakRunsOnSession",
               (okResult.status == "applied" || okResult.status == "applied_verified")
               && drumCount > 0 && badResult.status != "applied" && badResult.status != "applied_verified");
    }

    testAsyncLoadDestroyedMidLoad (check);
    testAsyncJamSessionsDestroyedMidLoad (check);
    testDestroyDoesNotWaitForForeignDecode (check);
}

} // namespace kantus::tests
