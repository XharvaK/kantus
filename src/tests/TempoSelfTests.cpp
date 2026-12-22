#include "tests/TempoSelfTests.h"

#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionStateSerializer.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

namespace kantus::tests {

namespace {

constexpr double kBeatTolerance = 1.0e-4;
constexpr double kTimeTolerance = 0.002;

bool near(double a, double b, double tolerance) noexcept
{
    return std::abs(a - b) <= tolerance;
}

bool nearBeat(double a, double b) noexcept
{
    return near(a, b, kBeatTolerance);
}

bool nearTime(double a, double b) noexcept
{
    return near(a, b, kTimeTolerance);
}

// Safe point accessors: a failing map may report fewer points than a test expects.
double tempoStartBeat(const TempoMapController& map, int index)
{
    const auto points = map.getTempoPoints();
    if (index < 0 || index >= static_cast<int>(points.size()))
        return -1.0;
    return points[static_cast<std::size_t>(index)].startBeat;
}

double tempoBpm(const TempoMapController& map, int index)
{
    const auto points = map.getTempoPoints();
    if (index < 0 || index >= static_cast<int>(points.size()))
        return -1.0;
    return points[static_cast<std::size_t>(index)].bpm;
}

double signatureStartBeat(const TempoMapController& map, int index)
{
    const auto points = map.getSignaturePoints();
    if (index < 0 || index >= static_cast<int>(points.size()))
        return -1.0;
    return points[static_cast<std::size_t>(index)].startBeat;
}

int signatureNumerator(const TempoMapController& map, int index)
{
    const auto points = map.getSignaturePoints();
    if (index < 0 || index >= static_cast<int>(points.size()))
        return -1;
    return points[static_cast<std::size_t>(index)].numerator;
}

int signatureDenominator(const TempoMapController& map, int index)
{
    const auto points = map.getSignaturePoints();
    if (index < 0 || index >= static_cast<int>(points.size()))
        return -1;
    return points[static_cast<std::size_t>(index)].denominator;
}

/** Owns a private Edit so tempo tests never disturb the session under test. */
class Fixture {
public:
    explicit Fixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }

private:
    std::unique_ptr<te::Edit> edit;
};

bool writeTestWav(const juce::File& file, double durationSeconds = 1.0)
{
    constexpr double sampleRate = 48000.0;
    const int numSamples = static_cast<int>(sampleRate * durationSeconds);

    juce::AudioBuffer<float> buffer(2, numSamples);
    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * std::sin(static_cast<float>(juce::MathConstants<double>::twoPi * 220.0
                                                              * static_cast<double>(i) / sampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto stream = file.createOutputStream();
    if (stream == nullptr || !stream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> owned(std::move(stream));
    juce::WavAudioFormat wav;
    auto options = juce::AudioFormatWriterOptions()
                       .withSampleRate(sampleRate)
                       .withNumChannels(2)
                       .withBitsPerSample(16);
    auto writer = wav.createWriterFor(owned, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

/** Builds the map from the brief: 4/4 120, bar 17 3/4 100, bar 33 4/4 128. */
bool buildExampleMap(TempoMapController& map)
{
    // Signature changes first: each meter change moves the bar numbers after it.
    const int bar17Beat = static_cast<int>(map.getBeatForBarNumber(17));
    const auto sig17 = map.setSignatureAtBeat(static_cast<double>(bar17Beat), 3, 4);
    if (!sig17.ok)
        return false;

    const int bar33Beat = static_cast<int>(map.getBeatForBarNumber(33));
    const auto sig33 = map.setSignatureAtBeat(static_cast<double>(bar33Beat), 4, 4);
    if (!sig33.ok)
        return false;

    const auto first = map.setTempoAtBeat(static_cast<double>(bar17Beat), 100.0);
    if (!first.ok)
        return false;

    const auto second = map.setTempoAtBeat(static_cast<double>(bar33Beat), 128.0);
    return second.ok;
}

} // namespace

//==============================================================================
void runTempoSelfTests(te::Engine& engine, const std::function<void(const juce::String&, bool)>& check)
{
    //==========================================================================
    // Defaults: a fresh edit owns exactly one tempo and one signature at beat 0.
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());

        const auto tempos = map.getTempoPoints();
        const auto signatures = map.getSignaturePoints();

        check("TempoDefault: one tempo point at beat 0",
              tempos.size() == 1 && nearBeat(tempos.front().startBeat, 0.0));
        check("TempoDefault: one 4/4 signature at beat 0",
              signatures.size() == 1
                  && nearBeat(signatures.front().startBeat, 0.0)
                  && signatures.front().numerator == 4
                  && signatures.front().denominator == 4);
        check("TempoDefault: 120 BPM everywhere",
              near(map.getBpmAtBeat(0.0), 120.0, 0.001)
                  && near(map.getBpmAtBeat(1000.0), 120.0, 0.001));
        check("TempoDefault: bar 1 starts at beat 0 and bar 5 at beat 16",
              map.getBarNumberForBeat(0.0) == 1
                  && nearBeat(map.getBeatForBarNumber(1), 0.0)
                  && nearBeat(map.getBeatForBarNumber(5), 16.0));
    }

    //==========================================================================
    // The full example map: 4/4 120 at bar 1, 3/4 100 at bar 17, 4/4 128 at bar 33.
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());

        const bool built = buildExampleMap(map);
        check("TempoMapExample: map build commands succeed", built);

        const auto tempos = map.getTempoPoints();
        check("TempoMapExample: three tempo points at beats 0/64/112",
              tempos.size() == 3
                  && nearBeat(tempoStartBeat(map, 0), 0.0)
                  && nearBeat(tempoStartBeat(map, 1), 64.0)
                  && nearBeat(tempoStartBeat(map, 2), 112.0));

        const auto signatures = map.getSignaturePoints();
        check("TempoMapExample: three signature points at beats 0/64/112",
              signatures.size() == 3
                  && nearBeat(signatureStartBeat(map, 0), 0.0)
                  && nearBeat(signatureStartBeat(map, 1), 64.0)
                  && nearBeat(signatureStartBeat(map, 2), 112.0));

        check("TempoMapExample: BPM is 120 / 100 / 128 across the map",
              near(map.getBpmAtBeat(0.0), 120.0, 0.001)
                  && near(map.getBpmAtBeat(63.0), 120.0, 0.001)
                  && near(map.getBpmAtBeat(64.0), 100.0, 0.001)
                  && near(map.getBpmAtBeat(111.0), 100.0, 0.001)
                  && near(map.getBpmAtBeat(112.0), 128.0, 0.001));

        check("TempoMapExample: meters are 4-4 / 3-4 / 4-4 across the map",
              map.getSignatureAtBeat(63.0).numerator == 4
                  && map.getSignatureAtBeat(63.0).denominator == 4
                  && map.getSignatureAtBeat(64.0).numerator == 3
                  && map.getSignatureAtBeat(64.0).denominator == 4
                  && map.getSignatureAtBeat(112.0).numerator == 4
                  && map.getSignatureAtBeat(112.0).denominator == 4);

        check("TempoMapExample: bar numbers follow the changes",
              map.getBarNumberForBeat(64.0) == 17
                  && map.getBarNumberForBeat(112.0) == 33
                  && map.getBarNumberForBeat(111.9) == 32);

        check("TempoMapExample: bar start beats follow the changes",
              nearBeat(map.getBarStartBeatForBeat(65.0), 64.0)
                  && nearBeat(map.getBarStartBeatForBeat(110.0), 109.0)
                  && nearBeat(map.getBeatForBarNumber(32), 109.0)
                  && nearBeat(map.getBeatForBarNumber(33), 112.0));

        const auto middleBars = tempoGrid::buildBars(fixture.get().tempoSequence, 64.0, 112.0);
        bool allThreeBeatBars = middleBars.size() == 16;
        for (const auto& bar : middleBars)
            allThreeBeatBars = allThreeBeatBars
                               && nearBeat(bar.endBeat - bar.startBeat, 3.0)
                               && bar.numerator == 3
                               && !bar.truncated
                               && bar.barNumber >= 17
                               && bar.barNumber <= 32;

        check("TempoMapExample: bars 17 to 32 are 16 bars of 3 beats", allThreeBeatBars);

        const auto timeOfBar33 = fixture.get().tempoSequence.toTime(te::BeatPosition::fromBeats(112.0));
        // 64 beats at 120 BPM = 32 s, then 48 beats at 100 BPM = 28.8 s.
        check("TempoMapExample: bar 33 starts at 60.8 s", nearTime(timeOfBar33.inSeconds(), 60.8));

        const auto bar33 = tempoGrid::buildBars(fixture.get().tempoSequence, 112.0, 116.0);
        check("TempoMapExample: bar 33 is 4/4 again",
              !bar33.empty() && bar33.front().barNumber == 33
                  && bar33.front().numerator == 4
                  && nearBeat(bar33.front().endBeat, 116.0));
    }

    //==========================================================================
    // Ruler, grid and snap
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());
        buildExampleMap(map);

        const auto ticks = tempoGrid::buildTicks(fixture.get().tempoSequence, 64.0, 70.0, 1.0);
        int barStarts = 0;
        bool ticksOk = ticks.size() == 6;
        for (const auto& tick : ticks)
            if (tick.isBarStart)
                ++barStarts;

        ticksOk = ticksOk && barStarts == 2
                  && nearBeat(ticks.front().beat, 64.0)
                  && nearBeat(ticks[3].beat, 67.0)
                  && ticks[3].isBarStart
                  && ticks[3].barNumber == 18;

        check("Grid: 3/4 region draws 3 beat ticks per bar and 2 bar starts", ticksOk);

        const auto eighthTicks = tempoGrid::buildTicks(fixture.get().tempoSequence, 64.0, 65.5, 0.5);
        check("Grid: subdivision ticks respect the bar start",
              eighthTicks.size() == 3
                  && eighthTicks.front().isBarStart
                  && nearBeat(eighthTicks[1].beat, 64.5)
                  && !eighthTicks[1].isBarStart);

        check("Snap: bar snap lands on the 3/4 grid",
              nearBeat(tempoGrid::snapToBar(fixture.get().tempoSequence, 65.0), 64.0)
                  && nearBeat(tempoGrid::snapToBar(fixture.get().tempoSequence, 66.6), 67.0)
                  && nearBeat(tempoGrid::snapToBar(fixture.get().tempoSequence, 111.9), 112.0));

        check("Snap: beat and subdivision snap stay beat based",
              nearBeat(tempoGrid::snapToDivision(65.4, 1.0), 65.0)
                  && nearBeat(tempoGrid::snapToDivision(65.4, 0.25), 65.5)
                  && nearBeat(tempoGrid::snapToDivision(65.4, 0.0), 65.4));
    }

    //==========================================================================
    // Odd meters: 7/8, 5/4 and 6/8
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());

        const auto first = map.setSignatureAtIndex(0, 7, 8);
        const auto second = map.setSignatureAtBeat(14.0, 5, 4);
        const auto third = map.setSignatureAtBeat(24.0, 6, 8);

        check("OddMeters: 7-8, 5-4 and 6-8 commands succeed",
              first.ok && second.ok && third.ok);

        const auto bars = tempoGrid::buildBars(fixture.get().tempoSequence, 0.0, 40.0);
        bool lengthsOk = bars.size() >= 7;
        const int expectedLengths[7] = { 7, 7, 5, 5, 6, 6, 6 };
        for (int i = 0; i < 7 && i < static_cast<int>(bars.size()); ++i)
            lengthsOk = lengthsOk
                        && nearBeat(bars[static_cast<std::size_t>(i)].endBeat
                                        - bars[static_cast<std::size_t>(i)].startBeat,
                                    static_cast<double>(expectedLengths[i]));

        check("OddMeters: bar lengths are 7,7,5,5,6,6,6 beats", lengthsOk);

        check("OddMeters: bar numbers follow the meter changes",
              map.getBarNumberForBeat(14.0) == 3
                  && map.getBarNumberForBeat(24.0) == 5
                  && nearBeat(map.getBeatForBarNumber(5), 24.0));

        check("OddMeters: 7/8 beats are eighth notes at 120 BPM",
              map.getSignatureAtBeat(0.0).numerator == 7
                  && map.getSignatureAtBeat(0.0).denominator == 8
                  && nearTime(fixture.get().tempoSequence.toTime(te::BeatPosition::fromBeats(7.0)).inSeconds(),
                              1.75));

        // Snap and grid inside the 6/8 region (bars 5 and 6 span beats 24 to 36).
        check("OddMeters: grid ticks and bar snap follow 6/8",
              nearBeat(tempoGrid::snapToBar(fixture.get().tempoSequence, 25.0), 24.0)
                  && nearBeat(tempoGrid::snapToBar(fixture.get().tempoSequence, 29.0), 30.0)
                  && tempoGrid::buildTicks(fixture.get().tempoSequence, 24.0, 30.0, 1.0).size() == 6);
    }

    //==========================================================================
    // A meter change requested inside a bar starts on the next bar line
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto result = map.setSignatureAtBeat(66.0, 3, 4);
        const double startedAt = signatureStartBeat(map, 1);

        const auto bars = tempoGrid::buildBars(edit.tempoSequence, 64.0, 71.0);
        const bool nextBar = bars.size() >= 2
                             && nearBeat(startedAt, 68.0)
                             && nearBeat(bars[0].startBeat, 64.0)
                             && nearBeat(bars[0].endBeat, 68.0)
                             && bars[0].numerator == 4
                             && !bars[0].truncated
                             && nearBeat(bars[1].startBeat, 68.0)
                             && bars[1].numerator == 3;

        check("MidBar: a 3/4 change inside bar 17 lands on bar 18 at beat 68",
              result.ok && nextBar);

        const auto engineBars = edit.tempoSequence.toBarsAndBeats(
            edit.tempoSequence.toTime(te::BeatPosition::fromBeats(68.0)));

        check("MidBar: bar numbers agree with the engine section maths",
              tempoGrid::barNumberForBeat(edit.tempoSequence, 66.0) == 17
                  && tempoGrid::barNumberForBeat(edit.tempoSequence, 68.0) == 18
                  && engineBars.bars == 17
                  && nearBeat(tempoGrid::snapToBar(edit.tempoSequence, 66.5), 68.0));
    }

    //==========================================================================
    // Editing rules: merge, reject, first point lock
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());

        const auto add = map.setTempoAtBeat(64.0, 100.0);
        const auto merge = map.setTempoAtBeat(64.0, 90.0);
        check("Edit: adding a tempo at an occupied beat merges instead of duplicating",
              add.ok && !add.merged
                  && merge.ok && merge.merged
                  && map.getNumTempoPoints() == 2
                  && near(map.getBpmAtBeat(64.0), 90.0, 0.001));

        const auto sigAdd = map.setSignatureAtBeat(64.0, 3, 4);
        const auto sigMerge = map.setSignatureAtBeat(64.0, 5, 4);
        check("Edit: adding a signature at an occupied beat merges",
              sigAdd.ok && !sigAdd.merged
                  && sigMerge.ok && sigMerge.merged
                  && map.getNumSignaturePoints() == 2
                  && map.getSignatureAtBeat(64.0).numerator == 5
                  && map.getSignatureAtBeat(64.0).denominator == 4);

        const auto tempoMoveOnto = map.moveTempoPoint(1, 0.0);
        const auto sigMoveOnto = map.moveSignaturePoint(1, 0.0);
        check("Edit: moving onto an occupied beat is rejected",
              !tempoMoveOnto.ok && tempoMoveOnto.errorCode == "positionOccupied"
                  && !sigMoveOnto.ok && sigMoveOnto.errorCode == "positionOccupied"
                  && nearBeat(tempoStartBeat(map, 1), 64.0));

        const auto moveOk = map.moveTempoPoint(1, 70.5);
        check("Edit: a tempo change can move to a fractional beat",
              moveOk.ok && nearBeat(tempoStartBeat(map, 1), 70.5));

        const auto blocked = map.moveTempoPoint(0, 10.0);
        check("Edit: the bar 1 tempo point cannot be moved",
              !blocked.ok && blocked.errorCode == "firstPointLocked");

        const auto removeFirstTempo = map.removeTempoPoint(0);
        const auto removeFirstSig = map.removeSignaturePoint(0);
        check("Edit: deleting the first tempo or signature is rejected",
              !removeFirstTempo.ok && removeFirstTempo.errorCode == "firstPointLocked"
                  && !removeFirstSig.ok && removeFirstSig.errorCode == "firstPointLocked"
                  && map.getNumTempoPoints() == 2
                  && map.getNumSignaturePoints() == 2);

        // A signature point cannot jump over its neighbour.
        const auto thirdSig = map.setSignatureAtBeat(68.0, 2, 4);
        const auto crossing = map.moveSignaturePoint(1, 70.0);
        const auto noRoom = !crossing.ok && crossing.errorCode == "noRoom"
                            && nearBeat(signatureStartBeat(map, 1), 64.0);
        map.removeSignaturePoint(2);

        check("Edit: a signature move cannot cross a neighbouring change",
              thirdSig.ok && noRoom);

        const auto removeOk = map.removeTempoPoint(1);
        const auto removeSigOk = map.removeSignaturePoint(1);
        check("Edit: the last added tempo and signature can be deleted",
              removeOk.ok && removeSigOk.ok
                  && map.getNumTempoPoints() == 1
                  && map.getNumSignaturePoints() == 1);
    }

    //==========================================================================
    // Undo and redo of every operation, with human readable labels
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);

        auto undo = [&edit] { edit.undo(); return true; };
        auto redo = [&edit] { edit.redo(); return true; };

        const auto add = map.setTempoAtBeat(64.0, 100.0);
        const bool addLabel = edit.getUndoManager().getUndoDescription() == "Add Tempo Change";
        const bool addUndo = undo() && map.getNumTempoPoints() == 1;
        const bool addRedo = redo() && map.getNumTempoPoints() == 2;
        check("Undo: add tempo", add.ok && addLabel && addUndo && addRedo);

        const auto setBpm = map.setTempoAtIndex(1, 96.0);
        const bool bpmLabel = edit.getUndoManager().getUndoDescription() == "Change Tempo";
        const bool bpmUndo = undo() && near(map.getBpmAtBeat(64.0), 100.0, 0.001);
        const bool bpmRedo = redo() && near(map.getBpmAtBeat(64.0), 96.0, 0.001);
        check("Undo: edit tempo", setBpm.ok && bpmLabel && bpmUndo && bpmRedo);

        const auto moved = map.moveTempoPoint(1, 72.0);
        const bool moveLabel = edit.getUndoManager().getUndoDescription() == "Move Tempo Change";
        const bool moveUndo = undo() && nearBeat(tempoStartBeat(map, 1), 64.0);
        const bool moveRedo = redo() && nearBeat(tempoStartBeat(map, 1), 72.0);
        check("Undo: move tempo", moved.ok && moveLabel && moveUndo && moveRedo);

        const auto removed = map.removeTempoPoint(1);
        const bool removeLabel = edit.getUndoManager().getUndoDescription() == "Delete Tempo Change";
        const bool removeUndo = undo() && map.getNumTempoPoints() == 2;
        const bool removeRedo = redo() && map.getNumTempoPoints() == 1;
        check("Undo: delete tempo", removed.ok && removeLabel && removeUndo && removeRedo);

        const auto sigAdd = map.setSignatureAtBeat(64.0, 3, 4);
        const bool sigAddLabel = edit.getUndoManager().getUndoDescription() == "Add Time Signature Change";
        const bool sigAddUndo = undo() && map.getNumSignaturePoints() == 1;
        const bool sigAddRedo = redo() && map.getNumSignaturePoints() == 2;
        check("Undo: add signature", sigAdd.ok && sigAddLabel && sigAddUndo && sigAddRedo);

        const auto sigSet = map.setSignatureAtIndex(1, 6, 8);
        const bool sigSetLabel = edit.getUndoManager().getUndoDescription() == "Change Time Signature";
        const bool sigSetUndo = undo() && map.getSignatureAtBeat(64.0).numerator == 3;
        const bool sigSetRedo = redo() && map.getSignatureAtBeat(64.0).numerator == 6;
        check("Undo: edit signature", sigSet.ok && sigSetLabel && sigSetUndo && sigSetRedo);

        const auto sigMove = map.moveSignaturePoint(1, 80.0);
        const bool sigMoveLabel = edit.getUndoManager().getUndoDescription() == "Move Time Signature Change";
        const bool sigMoveUndo = undo() && nearBeat(signatureStartBeat(map, 1), 64.0);
        const bool sigMoveRedo = redo() && nearBeat(signatureStartBeat(map, 1), 80.0);
        check("Undo: move signature", sigMove.ok && sigMoveLabel && sigMoveUndo && sigMoveRedo);

        const auto sigRemove = map.removeSignaturePoint(1);
        const bool sigRemoveLabel = edit.getUndoManager().getUndoDescription() == "Delete Time Signature Change";
        const bool sigRemoveUndo = undo() && map.getNumSignaturePoints() == 2;
        const bool sigRemoveRedo = redo() && map.getNumSignaturePoints() == 1;
        check("Undo: delete signature",
              sigRemove.ok && sigRemoveLabel && sigRemoveUndo && sigRemoveRedo);
    }

    //==========================================================================
    // Changes at bar 1
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());

        const auto tempo = map.setTempoAtIndex(0, 90.0);
        const auto sig = map.setSignatureAtIndex(0, 3, 4);

        check("BarOne: editing the bar 1 tempo and signature keeps a single point each",
              tempo.ok && sig.ok
                  && map.getNumTempoPoints() == 1
                  && map.getNumSignaturePoints() == 1
                  && near(map.getBpmAtBeat(0.0), 90.0, 0.001)
                  && map.getSignatureAtBeat(0.0).numerator == 3
                  && map.getSignatureAtBeat(0.0).denominator == 4);

        check("BarOne: bar 2 starts at beat 3 after the 3/4 change",
              nearBeat(map.getBeatForBarNumber(2), 3.0)
                  && nearTime(fixture.get().tempoSequence.toTime(te::BeatPosition::fromBeats(3.0)).inSeconds(),
                              2.0));
    }

    //==========================================================================
    // Musical position rules
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        auto& track = *te::getAudioTracks(edit).getFirst();

        const juce::File wav = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusTempoTest_" + juce::String(juce::Time::currentTimeMillis())
                                                 + ".wav");
        const bool wavOk = writeTestWav(wav);

        const auto timeOfBar10 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(36.0));
        const auto timeOfBar20 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(76.0));

        auto midiClip = track.insertMIDIClip("Riff",
                                             { timeOfBar20, timeOfBar20 + te::TimeDuration::fromSeconds(2.0) },
                                             nullptr);
        auto audioClip = wavOk ? track.insertWaveClip("Bed",
                                                     wav,
                                                     { { timeOfBar10,
                                                         timeOfBar10 + te::TimeDuration::fromSeconds(1.0) },
                                                       te::TimeDuration() },
                                                     false)
                               : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();

        edit.getUndoManager().clearUndoHistory();

        TempoMapController map(edit);
        const auto result = map.setTempoAtIndex(0, 60.0);

        const double midiStartBeat = midiClip != nullptr
                                         ? edit.tempoSequence.toBeats(midiClip->getPosition().getStart()).inBeats()
                                         : -1.0;
        const double midiLengthBeats = midiClip != nullptr
                                           ? edit.tempoSequence.toBeats(midiClip->getPosition().getEnd()).inBeats()
                                                 - midiStartBeat
                                           : -1.0;

        check("Musical: MIDI region keeps its beat position when the tempo changes",
              result.ok && midiClip != nullptr
                  && nearBeat(midiStartBeat, 76.0)
                  && near(midiLengthBeats, 4.0, 0.01));

        const double audioStartSeconds = audioClip != nullptr
                                             ? audioClip->getPosition().getStart().inSeconds()
                                             : -1.0;
        check("Musical: audio region keeps its absolute time when the tempo changes",
              wavOk && audioClip != nullptr
                  && nearTime(audioStartSeconds, timeOfBar10.inSeconds()));

        // Undo must put both the map and the clips back in one step.
        edit.undo();
        const bool undoRestores = midiClip != nullptr
                                  && nearTime(midiClip->getPosition().getStart().inSeconds(),
                                              timeOfBar20.inSeconds())
                                  && near(map.getBpmAtBeat(0.0), 120.0, 0.001);
        edit.redo();
        check("Musical: undo restores the tempo and the MIDI clip time together", undoRestores);

        // Flagged audio (auto tempo) follows beats instead.
        const auto timeOfBeat40 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(40.0));
        auto flaggedClip = wavOk ? track.insertWaveClip("Loop",
                                                        wav,
                                                        { { timeOfBeat40,
                                                            timeOfBeat40 + te::TimeDuration::fromSeconds(1.0) },
                                                          te::TimeDuration() },
                                                        false)
                                 : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        if (flaggedClip != nullptr)
            flaggedClip->setAutoTempo(true);

        edit.getUndoManager().clearUndoHistory();
        const auto secondResult = map.setTempoAtIndex(0, 90.0);

        const double flaggedBeat = flaggedClip != nullptr
                                       ? edit.tempoSequence.toBeats(flaggedClip->getPosition().getStart()).inBeats()
                                       : -1.0;
        const double audioStartAfterSecondChange = audioClip != nullptr
                                                       ? audioClip->getPosition().getStart().inSeconds()
                                                       : -1.0;

        check("Musical: auto tempo audio region keeps its beat position",
              secondResult.ok && flaggedClip != nullptr
                  && near(flaggedBeat, 40.0, 0.01)
                  && nearTime(audioStartAfterSecondChange, timeOfBar10.inSeconds()));

        wav.deleteFile();
    }

    //==========================================================================
    // A tempo change that lands after the clips behaves the same way
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        auto& track = *te::getAudioTracks(edit).getFirst();

        TempoMapController map(edit);
        const int bar17Beat = static_cast<int>(map.getBeatForBarNumber(17));
        const auto sig = map.setSignatureAtBeat(static_cast<double>(bar17Beat), 3, 4);

        const auto midiTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(76.0));
        auto midiClip = track.insertMIDIClip("Chords",
                                             { midiTime, midiTime + te::TimeDuration::fromSeconds(2.0) },
                                             nullptr);

        const double timeBefore = midiClip != nullptr ? midiClip->getPosition().getStart().inSeconds() : -1.0;

        edit.getUndoManager().clearUndoHistory();
        const auto result = map.setTempoAtBeat(static_cast<double>(bar17Beat), 60.0);

        const double beatAfter = midiClip != nullptr
                                     ? edit.tempoSequence.toBeats(midiClip->getPosition().getStart()).inBeats()
                                     : -1.0;
        const double timeAfter = midiClip != nullptr ? midiClip->getPosition().getStart().inSeconds() : -1.0;

        check("Musical: a mid song tempo change shifts MIDI time but keeps its beat",
              sig.ok && result.ok && midiClip != nullptr
                  && near(beatAfter, 76.0, 0.01)
                  && timeAfter > timeBefore + 1.0);

        check("Musical: bar numbers after a mid song change stay sequential",
              map.getBarNumberForBeat(76.0) == 21
                  && nearBeat(map.getBeatForBarNumber(21), 76.0));
    }

    //==========================================================================
    // Cycle range, markers and playhead across a change
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto cycleStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(76.0));
        const auto cycleEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(92.0));
        edit.getTransport().setLoopRange({ cycleStart, cycleEnd });

        const auto markerTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(80.0));
        auto marker = edit.getMarkerManager().createMarker(1, markerTime,
                                                          te::TimeDuration::fromSeconds(1.0), nullptr);

        edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(78.0)));
        const double playheadBeatBefore = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
        const int playheadBarBefore = tempoGrid::barNumberForBeat(edit.tempoSequence, playheadBeatBefore);

        edit.getUndoManager().clearUndoHistory();
        const auto result = map.setTempoAtIndex(0, 75.0);

        const auto loop = edit.getTransport().getLoopRange();
        const double loopStartBeat = edit.tempoSequence.toBeats(loop.getStart()).inBeats();
        const double loopEndBeat = edit.tempoSequence.toBeats(loop.getEnd()).inBeats();

        const double markerBeat = marker != nullptr
                                      ? edit.tempoSequence.toBeats(marker->getPosition().getStart()).inBeats()
                                      : -1.0;

        const double playheadBeatAfter = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
        const int playheadBarAfter = tempoGrid::barNumberForBeat(edit.tempoSequence, playheadBeatAfter);

        check("Cycle: the cycle range keeps its beats across a tempo change",
              result.ok
                  && near(loopStartBeat, 76.0, 0.01)
                  && near(loopEndBeat, 92.0, 0.01));

        check("Marker: a marker keeps its beat across a tempo change",
              marker != nullptr && near(markerBeat, 80.0, 0.01));

        check("Playhead: the playhead keeps its bar across a tempo change",
              playheadBarBefore == 20 && playheadBarAfter == 20
                  && near(playheadBeatAfter, playheadBeatBefore, 0.01));
    }

    //==========================================================================
    // Bars and beats readout follows the map
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);
        buildExampleMap(map);

        const auto barsBeats = edit.tempoSequence.toBarsAndBeats(
            edit.tempoSequence.toTime(te::BeatPosition::fromBeats(66.0)));

        check("Display: beat 66 reports bar 17 beat 3 of 3/4",
              barsBeats.bars == 16
                  && barsBeats.getWholeBeats() == 2
                  && barsBeats.numerator == 3);

        check("Display: the readout string matches the bar map",
              tempoGrid::formatBarsBeatsTicks(edit.tempoSequence, 64.0) == "017 1 1 001"
                  && tempoGrid::formatBarsBeatsTicks(edit.tempoSequence, 66.0) == "017 3 1 001"
                  && tempoGrid::formatBarsBeatsTicks(edit.tempoSequence, 112.0) == "033 1 1 001"
                  && tempoGrid::formatBarsBeatsTicks(edit.tempoSequence, 66.5) == "017 3 3 001");
    }

    //==========================================================================
    // Metronome source data
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);
        buildExampleMap(map);

        edit.clickTrackEnabled = true;
        const auto& internal = edit.tempoSequence.getInternalSequence();
        const auto timeAtBar17 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(64.0));
        const auto timeAtBar33 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(112.0));
        const auto barStartAt17 = internal.toBarsAndBeats(timeAtBar17);
        const auto barStartAt33 = internal.toBarsAndBeats(timeAtBar33);

        check("Metronome: click track state follows the session",
              edit.clickTrackEnabled.get());

        check("Metronome: the click tempo source follows the map",
              near(internal.getBpmAt(timeAtBar17), 100.0, 0.001)
                  && near(internal.getBpmAt(timeAtBar33), 128.0, 0.001)
                  && barStartAt17.bars == 16
                  && barStartAt33.bars == 32
                  && internal.getTimeSignatureAt(timeAtBar17).numerator == 3);
    }

    //==========================================================================
    // Extreme values and validation
    {
        Fixture fixture(engine);
        TempoMapController map(fixture.get());

        const auto low = map.setTempoAtIndex(0, 5.0);
        const bool lowOk = low.ok && near(map.getBpmAtBeat(0.0), 20.0, 0.001);

        const auto high = map.setTempoAtIndex(0, 5000.0);
        const bool highOk = high.ok && near(map.getBpmAtBeat(0.0), 300.0, 0.001);

        check("Extremes: BPM below 20 clamps to 20 and above 300 clamps to 300", lowOk && highOk);

        const auto nan = map.setTempoAtIndex(0, std::numeric_limits<double>::quiet_NaN());
        const auto inf = map.setTempoAtBeat(32.0, std::numeric_limits<double>::infinity());
        check("Extremes: non finite BPM is rejected",
              !nan.ok && nan.errorCode == "bpmNotFinite"
                  && !inf.ok && inf.errorCode == "bpmNotFinite"
                  && map.getNumTempoPoints() == 1);

        const auto negativeBeat = map.setTempoAtBeat(-4.0, 100.0);
        check("Extremes: a negative beat is rejected",
              !negativeBeat.ok && negativeBeat.errorCode == "beatOutOfRange");

        bool denominatorsOk = true;
        const int valid[6] = { 1, 2, 4, 8, 16, 32 };
        for (int i = 0; i < 6; ++i) {
            const auto r = map.setSignatureAtIndex(0, 3, valid[i]);
            denominatorsOk = denominatorsOk && r.ok
                             && map.getSignatureAtBeat(0.0).denominator == valid[i];
        }
        const auto badDenominator = map.setSignatureAtIndex(0, 3, 3);
        const auto badDenominator64 = map.setSignatureAtBeat(0.0, 3, 64);
        const bool invalidOk = !badDenominator.ok && badDenominator.errorCode == "denominatorNotSupported"
                               && !badDenominator64.ok
                               && badDenominator64.errorCode == "denominatorNotSupported";

        check("Extremes: denominators 1/2/4/8/16/32 are accepted and 3/64 are rejected",
              denominatorsOk && invalidOk);

        const auto lowNumerator = map.setSignatureAtIndex(0, 0, 4);
        const bool lowOk2 = lowNumerator.ok && map.getSignatureAtBeat(0.0).numerator == 1;
        const auto highNumerator = map.setSignatureAtIndex(0, 100, 4);
        const bool highOk2 = highNumerator.ok && map.getSignatureAtBeat(0.0).numerator == 32;

        check("Extremes: numerator clamps into 1 to 32", lowOk2 && highOk2);

        // Back to 4/4 so the mid-bar request lands on the next 4-beat bar line.
        map.setSignatureAtIndex(0, 4, 4);
        const auto snap = map.setSignatureAtBeat(64.7, 7, 8);
        check("Extremes: a signature at a mid-bar beat lands on the next bar line",
              snap.ok && nearBeat(signatureStartBeat(map, 1), 68.0));
    }

    //==========================================================================
    // Tempo curves: step by default, linear ramp when requested
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto start = map.setTempoAtIndex(0, 100.0, 0.0f);
        const auto end = map.setTempoAtBeat(8.0, 200.0);

        const double midBpm = map.getBpmAtBeat(4.0);
        check("TempoCurve: curve 0 gives a linear ramp between tempo points",
              start.ok && end.ok
                  && near(map.getBpmAtBeat(0.0), 100.0, 0.5)
                  && near(map.getBpmAtBeat(8.0), 200.0, 0.5)
                  && midBpm > 110.0 && midBpm < 190.0);

        const auto stepped = map.setTempoAtIndex(0, 100.0, TempoMapController::kStepCurve);
        check("TempoCurve: the default curve is a step change",
              stepped.ok
                  && near(map.getBpmAtBeat(7.9), 100.0, 0.001)
                  && near(map.getBpmAtBeat(8.0), 200.0, 0.001));

        // A BPM-only edit keeps the ramp: the curve argument is optional.
        const auto rampAgain = map.setTempoAtIndex(0, 100.0, 0.0f);
        const auto bpmOnly = map.setTempoAtIndex(0, 120.0);
        const double midAfterBpmOnly = map.getBpmAtBeat(4.0);

        check("TempoCurve: setting only the BPM keeps the point's ramp",
              rampAgain.ok && bpmOnly.ok
                  && near(map.getBpmAtBeat(0.0), 120.0, 0.5)
                  && near(map.getBpmAtBeat(8.0), 200.0, 0.5)
                  && midAfterBpmOnly > 130.0 && midAfterBpmOnly < 200.0);

        juce::ignoreUnused(edit);
    }

    //==========================================================================
    // Data model compatibility and save / load round trip
    {
        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusTempoBundle_"
                                                     + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();

        const juce::File bundleDir = tempDir.getChildFile("TempoSession.kantus");

        int tempoNodes = 0;
        int sigNodes = 0;
        {
            Fixture fixture(engine);
            auto& edit = fixture.get();
            TempoMapController map(edit);
            buildExampleMap(map);

            const auto tempoState = edit.state.getChildWithName(te::IDs::TEMPOSEQUENCE);
            for (int i = 0; i < tempoState.getNumChildren(); ++i) {
                const auto child = tempoState.getChild(i);
                if (child.hasType(te::IDs::TEMPO))
                    ++tempoNodes;
                if (child.hasType(te::IDs::TIMESIG))
                    ++sigNodes;
            }

            ProjectController controller(engine, edit);
            const bool saved = controller.saveProjectBundle(bundleDir);
            check("SaveLoad: bundle save succeeds", saved);
        }

        check("DataModel: the tempo sequence state holds 3 TEMPO and 3 TIMESIG nodes",
              tempoNodes == 3 && sigNodes == 3);

        Fixture fixture(engine);
        ProjectController controller(engine, fixture.get());
        auto reloaded = controller.loadProjectBundle(bundleDir);

        bool reloadOk = reloaded != nullptr;
        if (reloaded != nullptr) {
            TempoMapController map(*reloaded);
            const auto tempos = map.getTempoPoints();
            const auto signatures = map.getSignaturePoints();

            reloadOk = tempos.size() == 3 && signatures.size() == 3
                       && nearBeat(tempoStartBeat(map, 1), 64.0)
                       && near(tempoBpm(map, 1), 100.0, 0.001)
                       && near(tempoBpm(map, 2), 128.0, 0.001)
                       && signatureNumerator(map, 1) == 3
                       && signatureDenominator(map, 1) == 4
                       && signatureNumerator(map, 2) == 4
                       && nearBeat(map.getBeatForBarNumber(33), 112.0);
        }

        check("SaveLoad: tempo and signature map round trip", reloadOk);

        tempDir.deleteRecursively();
    }

    //==========================================================================
    // Agent native command surface
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();

        const auto ids = TempoMapController::getCommandIds();
        check("Commands: eight stable tempo map command ids",
              ids.size() == 8
                  && ids.contains("kantus.tempo.add")
                  && ids.contains("kantus.tempo.remove")
                  && ids.contains("kantus.timeSignature.add")
                  && ids.contains("kantus.timeSignature.remove"));

        juce::DynamicObject::Ptr addArgs(new juce::DynamicObject());
        addArgs->setProperty("beat", 64.0);
        addArgs->setProperty("bpm", 100.0);
        const auto add = TempoMapController::applyCommand(edit, "kantus.tempo.add", juce::var(addArgs.get()));

        juce::DynamicObject::Ptr sigArgs(new juce::DynamicObject());
        sigArgs->setProperty("beat", 64.0);
        sigArgs->setProperty("numerator", 3);
        sigArgs->setProperty("denominator", 4);
        const auto sig = TempoMapController::applyCommand(edit, "kantus.timeSignature.add",
                                                         juce::var(sigArgs.get()));

        juce::DynamicObject::Ptr badArgs(new juce::DynamicObject());
        badArgs->setProperty("beat", 64.0);
        const auto missing = TempoMapController::applyCommand(edit, "kantus.tempo.add",
                                                              juce::var(badArgs.get()));
        const auto unknown = TempoMapController::applyCommand(edit, "kantus.tempo.nope", juce::var());

        TempoMapController map(edit);
        check("Commands: dispatch by id applies the change headlessly",
              add.ok && add.commandId == "kantus.tempo.add"
                  && sig.ok && sig.commandId == "kantus.timeSignature.add"
                  && map.getNumTempoPoints() == 2
                  && map.getNumSignaturePoints() == 2);

        check("Commands: missing arguments and unknown ids are rejected",
              !missing.ok && missing.errorCode == "missingArgument"
                  && !unknown.ok && unknown.errorCode == "unknownCommand");

        juce::DynamicObject::Ptr stringArgs(new juce::DynamicObject());
        stringArgs->setProperty("beat", "middle");
        stringArgs->setProperty("bpm", 100.0);
        const auto notNumeric = TempoMapController::applyCommand(edit, "kantus.tempo.add",
                                                                juce::var(stringArgs.get()));

        juce::DynamicObject::Ptr indexArgs(new juce::DynamicObject());
        indexArgs->setProperty("index", 99);
        indexArgs->setProperty("bpm", 100.0);
        const auto badIndex = TempoMapController::applyCommand(edit, "kantus.tempo.setBpm",
                                                               juce::var(indexArgs.get()));

        check("Commands: non numeric arguments and out of range indices are rejected",
              !notNumeric.ok && notNumeric.errorCode == "invalidArgument"
                  && !badIndex.ok && badIndex.errorCode == "pointMissing"
                  && map.getNumTempoPoints() == 2);

        const auto description = TempoMapController::describeCommands();
        const auto commands = description.getProperty("commands", juce::var());
        check("Commands: describeCommands lists every command",
              description.isObject()
                  && commands.isArray()
                  && commands.size() == 8);
    }

    //==========================================================================
    // Serializer surface
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);
        buildExampleMap(map);

        const auto json = SessionStateSerializer::serializeTempoMap(edit);
        const auto tempoPoints = json.getProperty("tempoPoints", juce::var());
        const auto sigPoints = json.getProperty("timeSignaturePoints", juce::var());
        const auto bpmRange = json.getProperty("bpmRange", juce::var());

        bool pointsOk = tempoPoints.isArray() && tempoPoints.size() == 3
                        && sigPoints.isArray() && sigPoints.size() == 3;

        if (pointsOk) {
            const auto firstTempo = tempoPoints[1];
            pointsOk = static_cast<double>(firstTempo.getProperty("startBeat", juce::var())) == 64.0
                       && static_cast<double>(firstTempo.getProperty("bpm", juce::var())) == 100.0
                       && static_cast<int>(firstTempo.getProperty("bar", juce::var())) == 17;

            const auto secondSig = sigPoints[1];
            pointsOk = pointsOk
                       && static_cast<int>(secondSig.getProperty("numerator", juce::var())) == 3
                       && static_cast<int>(secondSig.getProperty("denominator", juce::var())) == 4;
        }

        check("Serializer: tempo map JSON exposes every point and the BPM range",
              pointsOk && bpmRange.isArray() && bpmRange.size() == 2);
    }

    //==========================================================================
    // Conversions stay monotonic across changes
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);
        buildExampleMap(map);

        double previousTime = -1.0;
        bool monotonic = true;
        for (int beat = 0; beat <= 160; ++beat) {
            const double time = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(static_cast<double>(beat)))
                                    .inSeconds();
            if (time <= previousTime)
                monotonic = false;
            previousTime = time;
        }

        check("Conversion: beat to time is strictly monotonic across every change", monotonic);
    }

    //==========================================================================
    // Arrange zebra: every bar alternates, whatever its width, and the painted
    // band is identical on the marker lane, track lanes and the empty canvas.
    {
        Fixture fixture(engine);
        auto& edit = fixture.get();

        const auto spans = tempoGrid::shadedBarSpans(edit.tempoSequence, 0.0, 24.0);
        bool alternate = spans.size() == 3;
        for (std::size_t i = 0; i < spans.size(); ++i) {
            alternate = alternate
                        && nearBeat(spans[i].endBeat - spans[i].startBeat, 4.0)
                        && spans[i].barNumber == static_cast<int>(i) * 2 + 2;
            if (i > 0)
                alternate = alternate && nearBeat(spans[i].startBeat, spans[i - 1].endBeat + 4.0);
        }
        check("ArrangeZebra: 4/4 shaded spans are bars 2, 4 and 6, one bar apart", alternate);
    }

    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto sig = map.setSignatureAtBeat(0.0, 3, 4);
        const auto spans = tempoGrid::shadedBarSpans(edit.tempoSequence, 0.0, 12.0);
        check("ArrangeZebra: 3/4 shaded spans are [3,6) and [9,12)",
              sig.ok && spans.size() == 2
                  && nearBeat(spans[0].startBeat, 3.0) && nearBeat(spans[0].endBeat, 6.0)
                  && nearBeat(spans[1].startBeat, 9.0) && nearBeat(spans[1].endBeat, 12.0)
                  && spans[0].barNumber == 2 && spans[1].barNumber == 4);
    }

    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        TempoMapController map(edit);

        // Bars 1 to 2 are 4/4, then 3/4 from bar 3 (beat 8).
        const auto sig = map.setSignatureAtBeat(8.0, 3, 4);
        const auto spans = tempoGrid::shadedBarSpans(edit.tempoSequence, 0.0, 20.0);
        check("ArrangeZebra: shaded spans follow a mid timeline signature change",
              sig.ok && spans.size() == 3
                  && nearBeat(spans[0].startBeat, 4.0) && nearBeat(spans[0].endBeat, 8.0)
                  && nearBeat(spans[1].startBeat, 11.0) && nearBeat(spans[1].endBeat, 14.0)
                  && nearBeat(spans[2].startBeat, 17.0) && nearBeat(spans[2].endBeat, 20.0)
                  && spans[0].barNumber == 2 && spans[1].barNumber == 4 && spans[2].barNumber == 6);
    }

    {
        Fixture fixture(engine);
        auto& edit = fixture.get();
        edit.ensureNumberOfAudioTracks(2);

        auto tracks = te::getAudioTracks(edit);
        auto* audioTrack = tracks.getUnchecked(0);
        auto* midiTrack = tracks.getUnchecked(1);
        audioTrack->setName("Audio 1");
        midiTrack->setName("Inst 1");

        // The demo arrange project: a MIDI clip covers bars 1 to 4 on Inst 1.
        const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
        const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
        midiTrack->insertMIDIClip("Electric Piano Chords", te::TimeRange(start, end), nullptr);

        NormaLookAndFeel laf;
        ProjectController demoController(engine, edit);
        ArrangeTimelineComponent timeline(edit, demoController, laf);
        MarkerController::setGlobalTracksVisible(edit, true);
        timeline.refreshFromEdit();
        timeline.setSelectedTrackIndex(0);
        timeline.setSize(1200, 700);

        juce::Image image(juce::Image::ARGB, 1200, 700, true);
        {
            juce::Graphics g(image);
            timeline.paintEntireComponent(g, false);
        }

        // Bars 5 and 6 sit after the clip, so every lane shows plain background.
        const int oddX = juce::roundToInt(timeline.getBeatXInCanvas(18.5));
        const int evenX = juce::roundToInt(timeline.getBeatXInCanvas(22.5));
        const juce::Rectangle<int> lanes[] {
            timeline.getArrangementLaneBounds(),
            timeline.getTrackLaneBounds(0),
            timeline.getTrackLaneBounds(1),
            timeline.getEmptyCanvasBounds()
        };

        bool everyRow = image.isValid() && oddX > 0 && evenX < image.getWidth() && !lanes[0].isEmpty();
        for (const auto& lane : lanes) {
            const int y = lane.getCentreY();
            if (lane.isEmpty() || y < 0 || y >= image.getHeight()) {
                everyRow = false;
                break;
            }
            const int oddRed = image.getPixelAt(oddX, y).getRed();
            const int evenRed = image.getPixelAt(evenX, y).getRed();
            everyRow = everyRow && (evenRed - oddRed >= 4);
        }
        check("ArrangeZebra: every lane, the Sections lane and the empty area carry the same 5 level band", everyRow);
    }
}

} // namespace kantus::tests
