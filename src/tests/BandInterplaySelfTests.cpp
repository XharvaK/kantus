#include "tests/BandInterplaySelfTests.h"

#include "engine/BandContextBuilder.h"
#include "engine/BassGenerator.h"
#include "engine/ChordController.h"
#include "engine/KeysGenerator.h"
#include "engine/MarkerController.h"
#include "engine/PlayerController.h"
#include "engine/PlayerLfo.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/TempoMapController.h"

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

// W0-1: pins SP-1 claims 1, 7, 8 and 10 and SP-3 claim 11 at the band and region level.

juce::var numberParams(std::initializer_list<std::pair<const char*, juce::var>> entries)
{
    auto* object = new juce::DynamicObject();

    for (const auto& entry : entries)
        object->setProperty(entry.first, entry.second);

    return juce::var(object);
}

te::MidiClip* addMidiClipWithNotes(te::AudioTrack& track, double startBeat, double endBeat,
                                   const std::vector<std::pair<double, int>>& notes)
{
    auto& edit = track.edit;
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat));
    auto* clip = track.insertMIDIClip("W0-1 MIDI", te::TimeRange(start, end), nullptr).get();

    if (clip != nullptr)
        for (const auto& note : notes)
            clip->getSequence().addNote(note.second, te::BeatPosition::fromBeats(note.first),
                                        te::BeatDuration::fromBeats(0.25), 100, 0, nullptr);

    return clip;
}

// SP-1 claim 1: a looped MIDI clip unrolls its loop across the whole follow window.
void checkSp1LoopedMidiUnroll(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto& edit = fixture.get();
    auto* track = te::getAudioTracks(edit).getFirst();

    if (track == nullptr) {
        check("SP1_1 looped MIDI unroll has a track to test on", false);
        return;
    }

    // One bar of kick notes looped over 16 beats: the loop is 4 beats long, the clip 16.
    auto* clip = addMidiClipWithNotes(*track, 0.0, 16.0, { { 0.0, 36 } });

    if (clip == nullptr) {
        check("SP1_1 looped MIDI unroll has a clip to test on", false);
        return;
    }

    clip->setLoopRangeBeats({ te::BeatPosition::fromBeats(0.0), te::BeatPosition::fromBeats(4.0) });

    BandContext frame;
    frame.regionLengthBeats = 16.0;
    frame.pocket.bpm = 120.0;
    frame.pocket.beatsPerBar = 4;
    frame.pocket.beatUnit = 1.0;
    frame.pocket.humanize = 0.0;

    const auto onsets = BandContextBuilder::rhythmFromTrack(edit, track->itemID, 0.0, 16.0, frame, nullptr);
    juce::String starts;
    bool allBars = true;

    for (const auto& onset : onsets)
        starts << juce::String(onset.gridBeat, 1) << " ";

    for (double expected : { 0.0, 4.0, 8.0, 12.0 }) {
        bool found = false;
        for (const auto& onset : onsets)
            found = found || std::abs(onset.gridBeat - expected) < 0.05;
        allBars = allBars && found;
    }

    check("SP1_1 looped one-bar MIDI clip unrolls over the 16 beat follow window (" + juce::String(onsets.size())
              + " onsets at " + starts.trim() + ")",
          onsets.size() == 4 && allBars);
}

// SP-3 claim 11: the previous Drummer's lastFillSpans decide whether it ended with a fill.
bool previousEndedWithFill(const juce::String& spans, double fills)
{
    BandInterplayEditFixture fixture;
    auto& edit = fixture.get();
    auto* track = te::getAudioTracks(edit).getFirst();

    if (track == nullptr)
        return false;

    auto* previous = addMidiClipWithNotes(*track, 0.0, 4.0, { { 0.0, 36 } });
    auto* self = addMidiClipWithNotes(*track, 4.0, 8.0, { { 4.0, 36 } });

    if (previous == nullptr || self == nullptr)
        return false;

    juce::ValueTree player("PLAYER");
    player.setProperty("type", "drummer", nullptr);
    player.setProperty("fills", fills, nullptr);

    if (spans.isNotEmpty())
        player.setProperty("lastFillSpans", spans, nullptr);

    previous->state.appendChild(player, nullptr);

    BandContextBuilder::Options options;
    options.playerType = "drummer";
    options.self = self;

    return BandContextBuilder::build(edit, 4.0, 4.0, options).previousRegionEndedWithFill;
}

void checkSp3PreviousFillSpans(const CheckFn& check)
{
    const auto fillAtEnd = juce::String(R"([{"bar":0,"startBeats":3.0,"lengthBeats":1.0}])");
    const auto fillMidRegion = juce::String(R"([{"bar":0,"startBeats":0.0,"lengthBeats":1.0}])");

    const bool endedWithSpan = previousEndedWithFill(fillAtEnd, 0.0);
    const bool spanMidRegionOverFills = previousEndedWithFill(fillMidRegion, 0.9);
    const bool fallbackHigh = previousEndedWithFill({}, 0.5);
    const bool fallbackLow = previousEndedWithFill({}, 0.3);

    check("SP3_11 lastFillSpans with a fill at the end sets previousRegionEndedWithFill (end span "
              + juce::String(endedWithSpan ? 1 : 0) + ")",
          endedWithSpan);

    check("SP3_11 lastFillSpans wins over fills 0.9 when the fill is mid region (flag "
              + juce::String(spanMidRegionOverFills ? 1 : 0) + ")",
          ! spanMidRegionOverFills);

    check("SP3_11 without lastFillSpans fills 0.5 falls back to a fill at the end (flag "
              + juce::String(fallbackHigh ? 1 : 0) + ", 0.3 gives " + juce::String(fallbackLow ? 1 : 0) + ")",
          fallbackHigh && ! fallbackLow);
}

te::MidiClip* insertRegionOf(te::AudioTrack& track, const char* type, double startBeat, int bars, juce::var params)
{
    PlayerController::InsertOptions options;
    options.type = type;
    options.startBeat = startBeat;
    options.bars = bars;
    options.params = params;
    return PlayerController::insertRegion(track, options);
}

// SP-1 claim 7: an exact sub-bar lengthBeats is stored beside the integer bars.
void checkSp1ExactLength(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto* track = te::getAudioTracks(fixture.get()).getFirst();
    auto* clip = track != nullptr
                     ? insertRegionOf(*track, "drummer", 0.0, 2,
                                      numberParams({ { "style", "rock" }, { "engine", "rules" }, { "seed", 17 },
                                                     { "fills", 0.0 }, { "followTrackId", "" },
                                                     { "lengthBeats", 6.5 } }))
                     : nullptr;

    if (clip == nullptr) {
        check("SP1_7 exact lengthBeats region could be inserted", false);
        return;
    }

    const auto recipe = PlayerController::getRecipe(*clip);
    const double stored = static_cast<double>(recipe["lengthBeats"]);
    const int bars = static_cast<int>(recipe["bars"]);
    const double length = clip->getLengthInBeats().inBeats();

    check("SP1_7 6.5 beat region stores lengthBeats 6.5 beside bars (lengthBeats " + juce::String(stored, 2)
              + ", bars " + juce::String(bars) + ", clip " + juce::String(length, 2) + ")",
          std::abs(stored - 6.5) < 1.0e-6 && bars == 2 && std::abs(length - 6.5) < 1.0e-3);
}

// SP-1 claim 8: lengthening a 4 bar region to 8 bars regenerates bars 5 to 8 with no silent bar
// and no note past the new region end.
void checkSp1ResizeRegenerates(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto* track = te::getAudioTracks(fixture.get()).getFirst();
    auto* clip = track != nullptr
                     ? insertRegionOf(*track, "drummer", 0.0, 4,
                                      numberParams({ { "style", "rock" }, { "engine", "rules" }, { "seed", 17 },
                                                     { "fills", 0.0 }, { "followTrackId", "" } }))
                     : nullptr;

    if (clip == nullptr) {
        check("SP1_8 resize test region could be inserted", false);
        return;
    }

    PlayerController::resizeRegion(*clip, 0.0, 32.0, false);

    std::array<int, 8> perBar {};
    double furthest = 0.0;

    for (auto* note : clip->getSequence().getNotes()) {
        const double start = note->getStartBeat().inBeats();
        const double end = start + note->getLengthBeats().inBeats();
        const int bar = static_cast<int>(std::floor(start / 4.0 + 1.0e-9));

        if (bar >= 0 && bar < 8)
            ++perBar[static_cast<std::size_t>(bar)];

        furthest = std::max(furthest, end);
    }

    const int silent = static_cast<int>(std::count(perBar.begin() + 4, perBar.end(), 0));
    const int recipeBars = static_cast<int>(PlayerController::getRecipe(*clip)["bars"]);

    check("SP1_8 resize 4 to 8 bars fills bars 5 to 8 (notes per bar 5-8 " + juce::String(perBar[4]) + ", "
              + juce::String(perBar[5]) + ", " + juce::String(perBar[6]) + ", " + juce::String(perBar[7])
              + ", silent " + juce::String(silent) + ")",
          silent == 0 && recipeBars == 8);

    check("SP1_8 no note runs past the 32 beat region end after resize (furthest end "
              + juce::String(furthest, 3) + ")",
          furthest <= 32.0 + 1.0e-3);
}

// SP-1 claim 10: writeEvents keeps every note inside the region (the overhang clamp), and a synth
// region whose LFO drives CC11 gets the end of region reset back to 127.
void checkSp1RegionEndClamp(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto* track = te::getAudioTracks(fixture.get()).getFirst();

    if (track == nullptr) {
        check("SP1_10 region clamp test has a track", false);
        return;
    }

    const double regionLength = 6.5;
    auto* drums = insertRegionOf(*track, "drummer", 0.0, 2,
                                 numberParams({ { "style", "rock" }, { "engine", "rules" }, { "seed", 17 },
                                                { "fills", 0.6 }, { "humanize", 0.5 }, { "followTrackId", "" },
                                                { "lengthBeats", regionLength } }));
    int overhang = 0;
    double furthest = 0.0;
    int drumNotes = 0;

    if (drums != nullptr)
        for (auto* note : drums->getSequence().getNotes()) {
            const double start = note->getStartBeat().inBeats();
            const double end = start + note->getLengthBeats().inBeats();
            ++drumNotes;
            furthest = std::max(furthest, end);

            if (start >= regionLength - 1.0e-6 || end > regionLength + 1.0e-3)
                ++overhang;
        }

    check("SP1_10 drum notes stay inside the 6.5 beat region (" + juce::String(drumNotes) + " notes, overhang "
              + juce::String(overhang) + ", furthest end " + juce::String(furthest, 3) + ")",
          drumNotes > 0 && overhang == 0);

    auto* synth = insertRegionOf(*track, "synth", 16.0, 2,
                                 numberParams({ { "style", "arpUp" }, { "seed", 21 }, { "lengthBeats", regionLength },
                                                { "lfoEnabled", true }, { "lfoController", 11 }, { "lfoDepth", 50 },
                                                { "lfoRate", 1.0 } }));
    int cc11 = 0;
    int lastValue = -1;
    double lastBeat = -1.0;
    int resetValue = -1;
    double resetBeat = -1.0;

    if (synth != nullptr)
        for (auto* event : synth->getSequence().getControllerEvents()) {
            if (event->getType() != 11)
                continue;

            ++cc11;
            const double beat = event->getBeatPosition().inBeats();

            if (beat >= regionLength - 0.02) {
                resetValue = event->getControllerValue();
                resetBeat = beat;
            } else if (beat >= lastBeat) {
                lastBeat = beat;
                lastValue = event->getControllerValue();
            }
        }

    // Controller values are 14 bit here (value << 7), so the 7 bit CC value is value >> 7.
    const int lastCc = lastValue >> 7;
    const int resetCc = resetValue >> 7;
    const bool needsReset = lastCc >= 0 && lastCc != 127;
    check("SP1_10 region end resets CC11 to 127 after an LFO left it at " + juce::String(lastCc) + " ("
              + juce::String(cc11) + " CC11 events, reset to " + juce::String(resetCc) + " at "
              + juce::String(resetBeat, 3) + ")",
          cc11 > 0 && needsReset && resetCc == 127 && resetBeat >= regionLength - 0.02);
}

// SP-2: managed Change Patch plugins are tagged kantusSessionPatchFx, and a user effect on the
// track stops the curated chain from overwriting anything (the chain is never loaded).
void checkSp2ManagedFxTag(const CheckFn& check)
{
    auto taggedCount = [](te::AudioTrack& track) {
        int tagged = 0;
        for (auto* plugin : track.pluginList)
            if (plugin != nullptr && static_cast<bool>(plugin->state.getProperty("kantusSessionPatchFx", false)))
                ++tagged;
        return tagged;
    };

    {
        BandInterplayEditFixture fixture;
        auto* track = te::getAudioTracks(fixture.get()).getFirst();

        if (track == nullptr) {
            check("SP2_2 managed tag test has a track", false);
            return;
        }

        const auto result = SessionPlayerPatch::apply(*track, "drummer", "rock", false);
        const int tagged = taggedCount(*track);
        check("SP2_2 curated chain on an empty track tags its managed plugins (kind " + result.kind + ", tagged "
                  + juce::String(tagged) + ")",
              tagged > 0);
    }

    {
        BandInterplayEditFixture fixture;
        auto* track = te::getAudioTracks(fixture.get()).getFirst();

        if (track == nullptr) {
            check("SP2_2 user FX test has a track", false);
            return;
        }

        if (auto plugin = fixture.get().getPluginCache().createNewPlugin(te::ReverbPlugin::xmlTypeName, {}))
            track->pluginList.insertPlugin(*plugin, 0, nullptr);
        SessionPlayerPatch::apply(*track, "drummer", "rock", false);

        int userFx = 0;
        for (auto* plugin : track->pluginList)
            if (plugin != nullptr && dynamic_cast<te::ReverbPlugin*>(plugin) != nullptr)
                ++userFx;

        const int tagged = taggedCount(*track);
        check("SP2_2 a user effect blocks the curated chain, so nothing is tagged (user FX " + juce::String(userFx)
                  + ", tagged " + juce::String(tagged) + ")",
              userFx == 1 && tagged == 0);
    }
}

// Band and region checks for SP-1 and SP-3 (see the claims in each function).
void checkSp1Sp3BandAndRegion(const CheckFn& check)
{
    checkSp1LoopedMidiUnroll(check);
    checkSp3PreviousFillSpans(check);
    checkSp1ExactLength(check);
    checkSp1ResizeRegenerates(check);
    checkSp1RegionEndClamp(check);
    checkSp2ManagedFxTag(check);
}

} // namespace

// W0-4 (audit A3): tempo and marker edits regenerate only the player regions they change, and
// only once, after the debounce. Red: every edit still regenerates every region at once.
te::MidiClip* insertDrummerAtBeat(te::AudioTrack& track, double startBeat, int bars)
{
    PlayerController::Settings settings;
    settings.request.style = "rock";
    settings.request.seed = 41;
    settings.request.humanize = 0.2;
    settings.drumMap = "gm";
    return PlayerController::insertDrummerRegion(track, startBeat, bars, settings);
}

// A tempo burst (10 edits in a row) regenerates each region after the bpm at its start or its
// span changed, once, when the debounce fires. Nothing regenerates before the flush.
void checkW04TempoBurstRegeneratesOnce(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto& edit = fixture.get();
    auto* track = te::getAudioTracks(edit).getFirst();

    if (track == nullptr) {
        check("W0-4 burst test has a track", false);
        return;
    }

    auto* early = insertDrummerAtBeat(*track, 0.0, 16);    // beats 0 to 64, ends at bar 16
    auto* mid = insertDrummerAtBeat(*track, 96.0, 4);      // beats 96 to 112, after the tempo point
    auto* late = insertDrummerAtBeat(*track, 128.0, 4);    // beats 128 to 144

    TempoMapController map(edit);
    const auto added = map.setTempoAtBeat(96.0, 120.0);
    PlayerController::flushPendingRegeneration(edit);
    PlayerController::resetRegenerationCountsForTests();

    check("W0-4 burst setup: three regions and a tempo point at beat 96",
          early != nullptr && mid != nullptr && late != nullptr && added.ok && added.pointIndex > 0);

    if (early == nullptr || mid == nullptr || late == nullptr || added.pointIndex <= 0)
        return;

    for (int step = 0; step < 10; ++step)
        map.setTempoAtIndex(added.pointIndex, 100.0 + 2.0 * step);

    const int beforeFlush = PlayerController::totalRegenerationCountForTests();
    check("W0-4 a tempo burst regenerates nothing before the debounce fires (regenerated "
              + juce::String(beforeFlush) + ")",
          beforeFlush == 0);

    const int flushed = PlayerController::flushPendingRegeneration(edit);
    check("W0-4 a tempo burst regenerates each affected region once (mid "
              + juce::String(PlayerController::regenerationCountForTests(*mid)) + ", late "
              + juce::String(PlayerController::regenerationCountForTests(*late)) + ")",
          PlayerController::regenerationCountForTests(*mid) == 1
              && PlayerController::regenerationCountForTests(*late) == 1);
    check("W0-4 a tempo burst leaves the region ending at beat 64 alone (regenerated "
              + juce::String(PlayerController::regenerationCountForTests(*early)) + ")",
          PlayerController::regenerationCountForTests(*early) == 0);
    check("W0-4 the burst flush regenerates exactly the two affected regions (flushed "
              + juce::String(flushed) + ")",
          flushed == 2 && PlayerController::totalRegenerationCountForTests() == 2);
    check("W0-4 a second flush with nothing pending regenerates nothing",
          PlayerController::flushPendingRegeneration(edit) == 0);
}

// A tempo edit at bar 40 (beat 156) does not regenerate a region that ends at bar 16 (beat 64).
void checkW04TempoAtBar40SparesEarlierRegion(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto& edit = fixture.get();
    auto* track = te::getAudioTracks(edit).getFirst();

    if (track == nullptr) {
        check("W0-4 bar 40 test has a track", false);
        return;
    }

    auto* early = insertDrummerAtBeat(*track, 0.0, 16);    // beats 0 to 64, ends at bar 16
    auto* late = insertDrummerAtBeat(*track, 156.0, 4);    // starts at bar 40

    TempoMapController map(edit);
    PlayerController::flushPendingRegeneration(edit);
    PlayerController::resetRegenerationCountsForTests();

    const auto result = map.setTempoAtBeat(156.0, 110.0);
    PlayerController::flushPendingRegeneration(edit);

    check("W0-4 tempo at bar 40 is accepted and the region starting there regenerates (late "
              + juce::String(early != nullptr && late != nullptr ? PlayerController::regenerationCountForTests(*late) : -1)
              + ")",
          result.ok && late != nullptr && PlayerController::regenerationCountForTests(*late) == 1);
    check("W0-4 tempo at bar 40 does not regenerate the region that ends at bar 16 (regenerated "
              + juce::String(early != nullptr ? PlayerController::regenerationCountForTests(*early) : -1)
              + ")",
          early != nullptr && PlayerController::regenerationCountForTests(*early) == 0);
}

// A marker rename that keeps the section role regenerates nothing. A rename that changes the
// role (Verse to Chorus) does regenerate the region under the marker.
void checkW04MarkerRenameRegeneratesNothing(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto& edit = fixture.get();
    auto* track = te::getAudioTracks(edit).getFirst();
    const auto verse = MarkerController::add(edit, "Verse", 8.0, 16.0);

    if (track == nullptr || !verse.ok) {
        check("W0-4 rename test has a track and a marker", false);
        return;
    }

    auto* drummer = insertDrummerAtBeat(*track, 8.0, 4);
    PlayerController::flushPendingRegeneration(edit);
    PlayerController::resetRegenerationCountsForTests();

    MarkerController::rename(edit, verse.markerId, "Verse 2");
    const int renamed = PlayerController::flushPendingRegeneration(edit);
    check("W0-4 renaming a verse to Verse 2 regenerates nothing (regenerated "
              + juce::String(PlayerController::totalRegenerationCountForTests()) + ", flushed "
              + juce::String(renamed) + ")",
          renamed == 0 && PlayerController::totalRegenerationCountForTests() == 0);

    MarkerController::rename(edit, verse.markerId, "Chorus");
    PlayerController::flushPendingRegeneration(edit);
    check("W0-4 renaming a verse to a chorus regenerates its region once (drummer "
              + juce::String(drummer != nullptr ? PlayerController::regenerationCountForTests(*drummer) : -1)
              + ")",
          drummer != nullptr && PlayerController::regenerationCountForTests(*drummer) == 1);
}

// One undo of a tempo edit (and of a burst of them) restores the tempo and the notes generated
// from it. Red: a burst is one undo step per edit, so one undo leaves the regenerated notes behind.
void checkW04TempoUndoRestoresNotes(const CheckFn& check)
{
    BandInterplayEditFixture fixture;
    auto& edit = fixture.get();
    auto* track = te::getAudioTracks(edit).getFirst();

    if (track == nullptr) {
        check("W0-4 undo test has a track", false);
        return;
    }

    auto* region = insertDrummerAtBeat(*track, 0.0, 8);
    TempoMapController map(edit);
    PlayerController::flushPendingRegeneration(edit);

    if (region == nullptr) {
        check("W0-4 undo test has a region", false);
        return;
    }

    const double originalBpm = map.getBpmAtBeat(0.0);
    const auto originalNotes = PlayerController::clipContentHash(*region);

    map.setTempoAtIndex(0, 140.0);
    PlayerController::flushPendingRegeneration(edit);
    edit.getUndoManager().undo();
    PlayerController::flushPendingRegeneration(edit);

    check("W0-4 one undo of a tempo edit restores the tempo and the notes from it",
          std::abs(map.getBpmAtBeat(0.0) - originalBpm) < 1.0e-6
              && PlayerController::clipContentHash(*region) == originalNotes);

    for (int step = 0; step < 5; ++step)
        map.setTempoAtIndex(0, 130.0 + 2.0 * step);
    PlayerController::flushPendingRegeneration(edit);
    edit.getUndoManager().undo();
    PlayerController::flushPendingRegeneration(edit);

    check("W0-4 one undo of a tempo burst restores the tempo and the notes generated before it (bpm "
              + juce::String(map.getBpmAtBeat(0.0), 2) + ")",
          std::abs(map.getBpmAtBeat(0.0) - originalBpm) < 1.0e-6
              && PlayerController::clipContentHash(*region) == originalNotes);
}

void runBandInterplaySelfTests(const CheckFn& check)
{
    checkW04TempoBurstRegeneratesOnce(check);
    checkW04TempoAtBar40SparesEarlierRegion(check);
    checkW04MarkerRenameRegeneratesNothing(check);
    checkW04TempoUndoRestoresNotes(check);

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

        // N1: the fixture drummer is rock, and only pop, turkish pop and ballad drummers rest bars 1
        // and 2 of an intro, so bar 0 is no longer laid out here. The rests now follow the drummer style.
        check("A3-01 BandDecisionsRepeatForTheSameSongAndCarryTheDrummerFills (rock drummer plays its intro, bar 0 not laid out)",
              drummerClip != nullptr && sameDecisions(first.decisions, second.decisions)
                  && first.decisions.fillSpans.size() > 0 && fillsOwned
                  && static_cast<int>(first.decisions.fillOwner.size()) == 8
                  && first.decisions.pushIntoSection.size() == first.sections.size()
                  && first.sections.size() == 3
                  && static_cast<int>(first.decisions.layOut.size()) == 8
                  && ! first.decisions.layOut[0]);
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

    checkSp1Sp3BandAndRegion(check);
}

} // namespace kantus::tests
