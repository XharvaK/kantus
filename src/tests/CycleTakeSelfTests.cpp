#include "tests/CycleTakeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CycleController.h"
#include "engine/CycleStripModel.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/TakeController.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <limits>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kBeatTol = 1.0e-4;
constexpr double kTimeTol = 0.002;

bool near(double a, double b, double tol) noexcept
{
    return std::abs(a - b) <= tol;
}

bool nearBeat(double a, double b) noexcept
{
    return near(a, b, kBeatTol);
}

bool nearTime(double a, double b) noexcept
{
    return near(a, b, kTimeTol);
}

class EditFixture {
public:
    explicit EditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }

private:
    std::unique_ptr<te::Edit> edit;
};

juce::var makeSetRangeArgs(double startBeat, double endBeat, std::optional<bool> enabled = std::nullopt)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("startBeat", startBeat);
    obj->setProperty("endBeat", endBeat);
    if (enabled.has_value())
        obj->setProperty("enabled", *enabled);
    return juce::var(obj.release());
}

juce::var makeMoveArgs(double deltaBeats)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("deltaBeats", deltaBeats);
    return juce::var(obj.release());
}

double loopStartBeat(const te::Edit& edit)
{
    return edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getStart()).inBeats();
}

double loopEndBeat(const te::Edit& edit)
{
    return edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getEnd()).inBeats();
}

bool verifyAllBarNumbersMatchGrid(const te::Edit& edit, double maxBeat)
{
    for (double b = 0.0; b <= maxBeat + 1.0e-6; b += 0.5) {
        // Nudge forward slightly before converting through seconds so exact bar boundaries
        // under non-terminating BPMs like 140 BPM do not round 1 ulp into the previous bar.
        const auto t = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(b + 1.0e-5));
        const auto bb = edit.tempoSequence.toBarsAndBeats(t);
        const int engineBar = bb.bars + 1;
        const int gridBar = tempoGrid::barNumberForBeat(edit.tempoSequence, b);
        if (engineBar != gridBar)
            return false;
    }
    return true;
}

/** What a folder plays, such as "2:4-8 1:8-12". */
juce::String playedTakes(const ProjectController::TakeFolderInfo& folder)
{
    juce::StringArray all;
    for (const auto& segment : folder.compSegments)
        all.add(juce::String(segment.takeIndex + 1) + ":" + juce::String(segment.startBeat, 0) + "-" + juce::String(segment.endBeat, 0));
    return all.joinIntoString(" ");
}

bool writeTestSineWav(const juce::File& file, float freqHz, double durationSec = 1.0)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buf(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.25f * static_cast<float>(std::sin(
            twoPi * static_cast<double>(freqHz) * static_cast<double>(i) / kSampleRate));
        buf.setSample(0, i, sample);
        buf.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate(kSampleRate)
                                   .withNumChannels(2)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
}

/** A recording is stopped somewhere in its last lap. What was not played again goes on from the lap before. */
void testStoppedMidLap(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    const auto dir = juce::File::createTempFile("laps");
    dir.createDirectory();
    const auto full = dir.getChildFile("full.wav"), half = dir.getChildFile("half.wav"), scrap = dir.getChildFile("scrap.wav");
    // Four bars at 120 are 8 seconds.
    writeTestSineWav(full, 220.0f, 8.0);
    writeTestSineWav(half, 330.0f, 5.2);
    writeTestSineWav(scrap, 440.0f, 0.6);

    const auto record = [&](const std::vector<juce::File>& laps) {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController project(session.getEngine(), edit);
        auto* track = project.addAudioTrack("Vocals");
        auto clip = track->insertWaveClip("Take", laps.front(),
                                          te::ClipPosition { { edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0)),
                                                               edit.tempoSequence.toTime(te::BeatPosition::fromBeats(32.0)) }, {} }, false);
        for (const auto& lap : laps)
            clip->addTake(lap);
        project.ingestRecordedClips(*track, { clip.get() }, true);
        const auto folders = project.getTakeFolders(*track);
        return folders.size() == 1 ? juce::String(static_cast<int>(folders[0].takes.size())) + " takes, " + playedTakes(folders[0]) : juce::String();
    };

    const auto longer = record({ full, half }), brief = record({ full, scrap });
    check("Takes_WhereTheLastLapStopsTheOneBeforeGoesOn (" + longer + ")", longer == "2 takes, 2:16-26 1:26-32");
    check("Takes_AScrapOfALapIsKeptButTheWholeOnePlays (" + brief + ")", brief == "2 takes, 1:16-32");

    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController project(session.getEngine(), edit);
        auto* track = project.addMidiTrack("Keys");
        auto clip = track->insertMIDIClip("Take", { edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                                    edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0)) }, nullptr);
        juce::MidiMessageSequence notes;
        notes.addEvent(juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(100)), 0.5);
        notes.addEvent(juce::MidiMessage::noteOff(1, 64), 1.0);
        notes.updateMatchedPairs();
        clip->getSequence().addNote(60, te::BeatPosition::fromBeats(14.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        clip->addTake(notes, te::MidiList::NoteAutomationType::none);
        auto takes = clip->state.getChildWithName(te::IDs::TAKES);
        takes.getChild(takes.getNumChildren() - 1).setProperty("kantusLapSeconds", 4.0, nullptr);
        project.ingestRecordedClips(*track, { clip.get() }, true);
        const auto folders = project.getTakeFolders(*track);
        const auto played = folders.size() == 1 ? playedTakes(folders[0]) : juce::String();
        check("Takes_PlayedNotesGoOnFromTheLapBeforeToo (" + played + ")", played == "2:0-8 1:8-16");
    }
    dir.deleteRecursively();
}

/** Scissors, eraser, marquee, Select All and the clipboard work on takes as they do on regions. */
void testToolsOnTakes(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    const auto dir = juce::File::createTempFile("tools");
    dir.createDirectory();
    const auto file = dir.getChildFile("take.wav");
    writeTestSineWav(file, 220.0f, 4.0);

    struct Song {
        Song(te::Engine& engine, const juce::File& wave)
            : fixture(engine), project(engine, fixture.get()), track(project.addAudioTrack("Vocals"))
        {
            for (int i = 0; i < 2; ++i) {
                ProjectController::TakeInfo take;
                take.audioFile = wave;
                take.lengthBeats = 8.0;
                folder = project.addTakeToRegionFolder(*track, folder, take, ProjectController::TakeFolderKind::audio);
            }
            view = std::make_unique<ArrangeTimelineComponent>(fixture.get(), project, look);
            view->setSize(1200, 600);
            view->refreshFromEdit();
            fixture.get().getUndoManager().clearUndoHistory();
        }

        juce::Point<int> at(double beat) const
        {
            for (auto* clip : track->getClips())
                if (ProjectController::isTakeCompClip(*clip)) {
                    const auto box = view->getClipBoundsInCanvas(*clip, te::getAudioTracks(track->edit).indexOf(track));
                    return { box.getX() + juce::roundToInt(box.getWidth() * beat / 8.0), box.getCentreY() };
                }
            return {};
        }

        juce::String text() const
        {
            juce::StringArray all;
            for (const auto& one : project.getTakeFolders(*track))
                all.add(juce::String(one.startBeat, 0) + "-" + juce::String(one.endBeat, 0) + " [" + playedTakes(one) + "]");
            for (auto* clip : track->getClips())
                if (! ProjectController::isTakeCompClip(*clip))
                    all.add("region " + juce::String(clip->getStartBeat().inBeats(), 0) + "-" + juce::String(clip->getEndBeat().inBeats(), 0));
            all.sort(true);
            return all.joinIntoString(", ");
        }

        /** Takes drawn as one thing and heard as another would come back at the next change. */
        bool soundsAsDrawn() const
        {
            double drawn = 0.0, heard = 0.0;
            for (const auto& one : project.getTakeFolders(*track))
                for (const auto& segment : one.compSegments)
                    drawn += segment.endBeat - segment.startBeat;
            for (auto* clip : track->getClips())
                if (ProjectController::isTakeCompClip(*clip))
                    heard += clip->getLengthInBeats().inBeats();
            return std::abs(drawn - heard) < 0.01;
        }

        EditFixture fixture;
        ProjectController project;
        te::AudioTrack* track = nullptr;
        juce::String folder;
        NormaLookAndFeel look;
        std::unique_ptr<ArrangeTimelineComponent> view;
    };

    const auto run = [&](const juce::String& name, const juce::String& wanted, const std::function<void(Song&)>& act) {
        Song song(session.getEngine(), file);
        act(song);
        const auto got = song.text();
        const bool same = song.soundsAsDrawn();
        song.fixture.get().undo();
        const auto undone = song.text();
        check("Takes_" + name + " (" + got + (same ? "" : ", heard differs") + ", undone " + undone + ")",
              got == wanted && same && undone == "0-8 [2:0-8]");
    };

    run("ScissorsCutThem", "0-4 [2:0-4], 4-8 [2:4-8]", [](Song& song) { song.view->applyToolAtForTest(ArrangeTool::scissors, song.at(4.0)); });
    run("TheEraserRemovesThem", "", [](Song& song) { song.view->applyToolAtForTest(ArrangeTool::eraser, song.at(4.0)); });
    run("DeletingBarsLeavesThemSilentThere", "0-8 [2:0-2 2:4-8]", [](Song& song) {
        song.view->setMarqueeRangeForTest(song.track->itemID, 2.0, 4.0);
        song.view->deleteSelection();
    });
    run("DeletingAllBarsRemovesThem", "", [](Song& song) {
        song.view->setMarqueeRangeForTest(song.track->itemID, 0.0, 8.0);
        song.view->deleteSelection();
    });
    run("CutBars", "0-8 [2:0-2 2:4-8]", [](Song& song) {
        song.view->setMarqueeRangeForTest(song.track->itemID, 2.0, 4.0);
        song.view->cutSelection();
    });
    run("RepeatedBarsAreTakesToo", "0-8 [2:0-8], 8-12 [2:8-12]", [](Song& song) {
        song.view->setMarqueeRangeForTest(song.track->itemID, 4.0, 8.0);
        song.view->repeatSelection();
    });
    run("SelectAllAndDelete", "", [](Song& song) {
        song.view->selectAllClips();
        song.view->deleteSelection();
    });
    run("SelectAllAndDuplicate", "0-8 [2:0-8], 8-16 [2:8-16]", [](Song& song) {
        song.view->selectAllClips();
        song.view->duplicateSelection();
    });
    run("SelectAllAndNudge", "1-9 [2:1-9]", [](Song& song) {
        song.view->selectAllClips();
        song.view->nudgeSelection(1.0);
    });
    run("CopiedBarsArePastedAsARegion", "0-8 [2:0-8], region 16-18", [](Song& song) {
        song.view->setMarqueeRangeForTest(song.track->itemID, 2.0, 4.0);
        song.view->copySelection();
        auto& edit = song.fixture.get();
        edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0)));
        song.view->setSelectedTrackIndex(te::getAudioTracks(edit).indexOf(song.track));
        song.view->pasteAtPlayhead();
    });
    dir.deleteRecursively();
}

} // namespace

void runCycleTakeSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check)
{
    // 1. CycleStrip_ClickOnPillBodyToggles
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 10.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 46.0f;
        geom.timelineOriginX = 200.0f;
        geom.scrollBeats = 0.0;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState state { false, 4.0, 16.0 };
        const float centerX = geom.beatToX(10.0);
        const float stripY = geom.rulerY + 7.0f;

        const auto hit = CycleStripModel::hitTest(centerX, stripY, geom, state);
        const auto downAction = CycleStripModel::actionForPointerDown(hit);
        const auto click = CycleStripModel::resolveClick(downAction, false, state);
        const auto dragClick = CycleStripModel::resolveClick(downAction, true, state);

        check("CycleStrip_ClickOnPillBodyToggles",
              hit == CycleStripModel::HitZone::pillBody
                  && downAction == CycleStripModel::Action::move
                  && click.shouldToggle
                  && click.action == CycleStripModel::Action::toggle
                  && !dragClick.shouldToggle);
    }

    // 2. CycleStrip_ClickOnEmptyStripToggles
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 10.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 46.0f;
        geom.timelineOriginX = 200.0f;
        geom.scrollBeats = 0.0;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState state { true, 4.0, 16.0 };
        const float stripY = geom.rulerY + 7.0f;
        const float leftEmptyX = geom.beatToX(1.0);
        const float rightEmptyX = geom.beatToX(20.0);

        const auto hitL = CycleStripModel::hitTest(leftEmptyX, stripY, geom, state);
        const auto hitR = CycleStripModel::hitTest(rightEmptyX, stripY, geom, state);
        const auto actL = CycleStripModel::actionForPointerDown(hitL);
        const auto actR = CycleStripModel::actionForPointerDown(hitR);
        const auto clickL = CycleStripModel::resolveClick(actL, false, state);
        const auto clickR = CycleStripModel::resolveClick(actR, false, state);
        const auto microMove = CycleStripModel::resolveDrag(
            actL, leftEmptyX, leftEmptyX + 1.0f, 1.0, false, geom, state);

        check("CycleStrip_ClickOnEmptyStripToggles",
              hitL == CycleStripModel::HitZone::emptyStrip
                  && hitR == CycleStripModel::HitZone::emptyStrip
                  && actL == CycleStripModel::Action::create
                  && actR == CycleStripModel::Action::create
                  && clickL.shouldToggle && clickL.action == CycleStripModel::Action::toggle
                  && clickR.shouldToggle && clickR.action == CycleStripModel::Action::toggle
                  && !microMove.shouldApplyRange && !microMove.shouldEnableCycle);
    }

    // 3. CycleStrip_NarrowPillStillHasBody
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 0.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 36.0f;
        geom.timelineOriginX = 100.0f;
        geom.scrollBeats = 0.0;
        geom.pixelsPerBeat = 24.0;
        geom.handleZonePx = 8.0f;

        // 10 px pill (smaller than 2 * 8 px nominal handles)
        const CycleStripModel::CycleState state10 { true, 4.0, 4.0 + (10.0 / 24.0) };
        const float lx1 = geom.beatToX(state10.startBeat);
        const float lx2 = geom.beatToX(state10.endBeat);
        const float pillW10 = lx2 - lx1;
        const float eff10 = CycleStripModel::effectiveHandleZonePx(pillW10, geom.handleZonePx);
        const float centerX10 = 0.5f * (lx1 + lx2);
        const float stripY = 7.0f;

        const auto hitCenter10 = CycleStripModel::hitTest(centerX10, stripY, geom, state10);
        const auto hitLeft10 = CycleStripModel::hitTest(lx1, stripY, geom, state10);
        const auto hitRight10 = CycleStripModel::hitTest(lx2, stripY, geom, state10);
        const auto click10 = CycleStripModel::resolveClick(
            CycleStripModel::actionForPointerDown(hitCenter10), false, state10);

        // Ultra-narrow 4 px pill at zoomed-out 8 px/beat
        CycleStripModel::Geometry zoomOutGeom = geom;
        zoomOutGeom.pixelsPerBeat = 8.0;
        const CycleStripModel::CycleState state4 { false, 4.0, 4.5 };
        const float ux1 = zoomOutGeom.beatToX(state4.startBeat);
        const float ux2 = zoomOutGeom.beatToX(state4.endBeat);
        const float pillW4 = ux2 - ux1;
        const float eff4 = CycleStripModel::effectiveHandleZonePx(pillW4, zoomOutGeom.handleZonePx);
        const auto hitCenter4 = CycleStripModel::hitTest(0.5f * (ux1 + ux2), stripY, zoomOutGeom, state4);
        const auto hitLeft4 = CycleStripModel::hitTest(ux1, stripY, zoomOutGeom, state4);
        const auto hitRight4 = CycleStripModel::hitTest(ux2, stripY, zoomOutGeom, state4);

        check("CycleStrip_NarrowPillStillHasBody",
              eff10 > 0.0f && eff10 <= (pillW10 / 3.0f) + 1.0e-4f
                  && hitCenter10 == CycleStripModel::HitZone::pillBody
                  && hitLeft10 == CycleStripModel::HitZone::pillLeftEdge
                  && hitRight10 == CycleStripModel::HitZone::pillRightEdge
                  && click10.shouldToggle
                  && eff4 > 0.0f && eff4 <= (pillW4 / 3.0f) + 1.0e-4f
                  && hitCenter4 == CycleStripModel::HitZone::pillBody
                  && hitLeft4 == CycleStripModel::HitZone::pillLeftEdge
                  && hitRight4 == CycleStripModel::HitZone::pillRightEdge);
    }

    // 4. CycleStrip_DragOnEmptyStripCreatesSnappedRangeAndEnables
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 0.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 36.0f;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { false, 0.0, 0.0 };
        const float xStart = geom.beatToX(2.2);
        const float xEnd = geom.beatToX(9.7);
        const auto fwd = CycleStripModel::resolveDrag(
            CycleStripModel::Action::create, xStart, xEnd, 1.0, false, geom, initial);

        const float rxStart = geom.beatToX(12.3);
        const float rxEnd = geom.beatToX(5.8);
        const auto rev = CycleStripModel::resolveDrag(
            CycleStripModel::Action::create, rxStart, rxEnd, 1.0, false, geom, initial);

        check("CycleStrip_DragOnEmptyStripCreatesSnappedRangeAndEnables",
              fwd.action == CycleStripModel::Action::create
                  && fwd.shouldApplyRange && fwd.shouldEnableCycle
                  && nearBeat(fwd.startBeat, 2.0) && nearBeat(fwd.endBeat, 10.0)
                  && rev.shouldApplyRange && rev.shouldEnableCycle
                  && nearBeat(rev.startBeat, 6.0) && nearBeat(rev.endBeat, 12.0));
    }

    // 5. CycleStrip_DragShiftBypassesSnap
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 0.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 36.0f;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 40.0;

        const CycleStripModel::CycleState initial { true, 4.0, 12.0 };
        const auto createUnsnapped = CycleStripModel::resolveDrag(
            CycleStripModel::Action::create,
            geom.beatToX(2.2), geom.beatToX(7.65),
            1.0, true, geom, initial);

        const auto moveUnsnapped = CycleStripModel::resolveDrag(
            CycleStripModel::Action::move,
            geom.beatToX(5.0), geom.beatToX(6.37),
            1.0, true, geom, initial);

        const auto resizeUnsnapped = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeRight,
            geom.beatToX(12.0), geom.beatToX(14.3),
            1.0, true, geom, initial);

        check("CycleStrip_DragShiftBypassesSnap",
              createUnsnapped.shouldApplyRange && createUnsnapped.shouldEnableCycle
                  && near(createUnsnapped.startBeat, 2.2, 1.0e-3)
                  && near(createUnsnapped.endBeat, 7.65, 1.0e-3)
                  && moveUnsnapped.shouldApplyRange
                  && near(moveUnsnapped.startBeat, 5.37, 1.0e-3)
                  && near(moveUnsnapped.endBeat, 13.37, 1.0e-3)
                  && resizeUnsnapped.shouldApplyRange
                  && near(resizeUnsnapped.startBeat, 4.0, 1.0e-3)
                  && near(resizeUnsnapped.endBeat, 14.3, 1.0e-3));
    }

    // 6. CycleStrip_BodyDragMovesKeepingLength
    {
        CycleStripModel::Geometry geom;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { true, 8.0, 16.0 };
        const auto rightMove = CycleStripModel::resolveDrag(
            CycleStripModel::Action::move,
            geom.beatToX(10.0), geom.beatToX(14.1),
            1.0, false, geom, initial);

        const auto leftClamp = CycleStripModel::resolveDrag(
            CycleStripModel::Action::move,
            geom.beatToX(12.0), geom.beatToX(0.0),
            1.0, false, geom, initial);

        check("CycleStrip_BodyDragMovesKeepingLength",
              rightMove.shouldApplyRange && !rightMove.shouldEnableCycle
                  && nearBeat(rightMove.startBeat, 12.0)
                  && nearBeat(rightMove.endBeat, 20.0)
                  && leftClamp.shouldApplyRange
                  && nearBeat(leftClamp.startBeat, 0.0)
                  && nearBeat(leftClamp.endBeat, 8.0));
    }

    // 7. CycleStrip_EdgeDragResizesWithMinimumQuarterBeat
    {
        CycleStripModel::Geometry geom;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { true, 4.0, 8.0 };
        const auto leftPastRight = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeLeft,
            geom.beatToX(4.0), geom.beatToX(10.0),
            0.0, true, geom, initial);

        const auto rightPastLeft = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeRight,
            geom.beatToX(8.0), geom.beatToX(2.0),
            0.0, true, geom, initial);

        const auto leftNegative = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeLeft,
            geom.beatToX(4.0), geom.beatToX(-3.0),
            0.0, true, geom, initial);

        check("CycleStrip_EdgeDragResizesWithMinimumQuarterBeat",
              leftPastRight.shouldApplyRange
                  && nearBeat(leftPastRight.startBeat, 7.75)
                  && nearBeat(leftPastRight.endBeat, 8.0)
                  && rightPastLeft.shouldApplyRange
                  && nearBeat(rightPastLeft.startBeat, 4.0)
                  && nearBeat(rightPastLeft.endBeat, 4.25)
                  && leftNegative.shouldApplyRange
                  && nearBeat(leftNegative.startBeat, 0.0)
                  && nearBeat(leftNegative.endBeat, 8.0));
    }

    // 8. CycleStrip_LowerBandNeverCreatesCycle
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 10.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 46.0f;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { false, 4.0, 16.0 };
        const float lowerY = geom.rulerY + geom.cycleStripHeight + 2.0f;
        const auto band = CycleStripModel::classifyBand(lowerY, geom);
        const auto hit = CycleStripModel::hitTest(geom.beatToX(8.0), lowerY, geom, initial);
        const auto downAct = CycleStripModel::actionForPointerDown(hit);
        const auto drag = CycleStripModel::resolveDrag(
            downAct, geom.beatToX(2.0), geom.beatToX(10.0), 1.0, false, geom, initial);
        const auto click = CycleStripModel::resolveClick(downAct, false, initial);

        check("CycleStrip_LowerBandNeverCreatesCycle",
              band == CycleStripModel::Band::lowerScrub
                  && hit == CycleStripModel::HitZone::lowerScrub
                  && downAct == CycleStripModel::Action::scrubPlayhead
                  && !drag.shouldApplyRange
                  && !drag.shouldEnableCycle
                  && !click.shouldToggle);
    }

    // 9. CycleCommand_SetRangeHeadless
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        session.getEdit().getUndoManager().clearUndoHistory();
        session.getSessionSafety().markClean();

        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        const auto& registry = view.getCommandRegistry();

        bool registeredOk = true;
        for (const auto& id : CycleController::getCommandIds()) {
            const auto* spec = registry.find(id);
            registeredOk = registeredOk
                           && spec != nullptr
                           && spec->category == "Record"
                           && spec->shortcuts.empty()
                           && !registry.isPlaceholder(id)
                           && registry.isEnabled(id);
        }

        const auto setOn = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(8.0, 20.0, true));
        const bool setOnOk = setOn.ok
                             && nearBeat(loopStartBeat(session.getEdit()), 8.0)
                             && nearBeat(loopEndBeat(session.getEdit()), 20.0)
                             && session.isCycleEnabled();

        const auto setKeepEnabled = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(12.0, 16.0));
        const bool keptOnOk = setKeepEnabled.ok
                              && nearBeat(loopStartBeat(session.getEdit()), 12.0)
                              && nearBeat(loopEndBeat(session.getEdit()), 16.0)
                              && session.isCycleEnabled();

        session.getEdit().getTransport().looping = false;
        const auto setKeepDisabled = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(2.0, 6.0));
        const bool keptOffOk = setKeepDisabled.ok
                               && nearBeat(loopStartBeat(session.getEdit()), 2.0)
                               && nearBeat(loopEndBeat(session.getEdit()), 6.0)
                               && !session.isCycleEnabled();

        const auto movedRight = CycleController::applyCommand(session, "kantus.cycle.move", makeMoveArgs(4.0));
        const bool movedRightOk = movedRight.ok
                                  && nearBeat(loopStartBeat(session.getEdit()), 6.0)
                                  && nearBeat(loopEndBeat(session.getEdit()), 10.0);

        const auto movedClamp = CycleController::applyCommand(session, "kantus.cycle.move", makeMoveArgs(-20.0));
        const bool movedClampOk = movedClamp.ok
                                  && nearBeat(loopStartBeat(session.getEdit()), 0.0)
                                  && nearBeat(loopEndBeat(session.getEdit()), 4.0);

        // Bad args rejection
        const auto nonObject = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(42));
        const auto unknownCmd = CycleController::applyCommand(session, "kantus.cycle.nope", makeMoveArgs(1.0));
        const auto missingEnd = CycleController::applyCommand(session, "kantus.cycle.setRange", makeMoveArgs(1.0));
        const auto missingDelta = CycleController::applyCommand(session, "kantus.cycle.move", makeSetRangeArgs(0.0, 4.0));

        auto nanObj = std::make_unique<juce::DynamicObject>();
        nanObj->setProperty("startBeat", std::numeric_limits<double>::quiet_NaN());
        nanObj->setProperty("endBeat", 4.0);
        const auto nanRes = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(nanObj.release()));

        auto strObj = std::make_unique<juce::DynamicObject>();
        strObj->setProperty("startBeat", "two");
        strObj->setProperty("endBeat", 4.0);
        const auto strRes = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(strObj.release()));

        const auto negStart = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(-1.0, 4.0));
        const auto inverted = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(8.0, 4.0));
        const auto tooShort = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(4.0, 4.1));

        auto badEnabledObj = std::make_unique<juce::DynamicObject>();
        badEnabledObj->setProperty("startBeat", 4.0);
        badEnabledObj->setProperty("endBeat", 8.0);
        badEnabledObj->setProperty("enabled", "yes");
        const auto badEnabled = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(badEnabledObj.release()));

        const bool rejectedAll = !nonObject.ok && !unknownCmd.ok && !missingEnd.ok && !missingDelta.ok
                                 && !nanRes.ok && !strRes.ok && !negStart.ok && !inverted.ok
                                 && !tooShort.ok && !badEnabled.ok;
        const bool rangePreservedAfterRejects = nearBeat(loopStartBeat(session.getEdit()), 0.0)
                                                && nearBeat(loopEndBeat(session.getEdit()), 4.0);

        check("CycleCommand_SetRangeHeadless",
              registeredOk && setOnOk && keptOnOk && keptOffOk
                  && movedRightOk && movedClampOk
                  && rejectedAll && rangePreservedAfterRejects);
    }

    // 10. CycleCommand_RangeEditMarksDirtyWithoutUndoStep
    {
        auto& edit = session.getEdit();
        auto& safety = session.getSessionSafety();
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        edit.getUndoManager().clearUndoHistory();
        safety.setProjectFile({});
        safety.markClean();

        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.configureForScreenshotView("arrange");

        const int undoBefore = SessionSafety::getUndoTransactionCount(edit);
        const bool cleanInitially = !safety.isDirty() && !view.getName().endsWith("*");

        const auto setRes = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(4.0, 12.0, true));
        const bool dirtyAfterSet = setRes.ok
                                   && safety.isDirty()
                                   && SessionSafety::getUndoTransactionCount(edit) == undoBefore
                                   && view.isCycleButtonToggled()
                                   && view.getName().endsWith("*");

        safety.markClean();
        const auto moveRes = CycleController::applyCommand(session, "kantus.cycle.move", makeMoveArgs(2.0));
        const bool dirtyAfterMove = moveRes.ok
                                    && safety.isDirty()
                                    && SessionSafety::getUndoTransactionCount(edit) == undoBefore
                                    && view.getName().endsWith("*");

        safety.markClean();
        const bool cycleBefore = session.isCycleEnabled();
        const bool toggled = view.getCommandRegistry().invoke("kantus.transport.toggleCycle");
        const bool dirtyAfterToggle = toggled
                                      && session.isCycleEnabled() != cycleBefore
                                      && safety.isDirty()
                                      && SessionSafety::getUndoTransactionCount(edit) == undoBefore
                                      && view.isCycleButtonToggled() == session.isCycleEnabled()
                                      && view.getName().endsWith("*");

        check("CycleCommand_RangeEditMarksDirtyWithoutUndoStep",
              cleanInitially && dirtyAfterSet && dirtyAfterMove && dirtyAfterToggle);
    }

    // 11. Cycle_RangeKeepsBeatsAcrossTempoChangeInside
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto setRes = CycleController::setRange(edit, nullptr, 8.0, 24.0, true);
        const double secBefore = edit.getTransport().getLoopRange().getLength().inSeconds();
        const auto tempoRes = map.setTempoAtBeat(14.5, 80.0);
        const double secAfter = edit.getTransport().getLoopRange().getLength().inSeconds();
        const bool keptAfterAdd = nearBeat(loopStartBeat(edit), 8.0)
                                  && nearBeat(loopEndBeat(edit), 24.0)
                                  && nearTime(secBefore, 8.0)
                                  && nearTime(secAfter, 10.375);

        edit.undo();
        const bool keptAfterUndo = nearBeat(loopStartBeat(edit), 8.0)
                                   && nearBeat(loopEndBeat(edit), 24.0)
                                   && near(map.getBpmAtBeat(16.0), 120.0, 0.01);

        edit.redo();
        const bool keptAfterRedo = nearBeat(loopStartBeat(edit), 8.0)
                                   && nearBeat(loopEndBeat(edit), 24.0)
                                   && near(map.getBpmAtBeat(16.0), 80.0, 0.01);

        check("Cycle_RangeKeepsBeatsAcrossTempoChangeInside",
              setRes.ok && tempoRes.ok && keptAfterAdd && keptAfterUndo && keptAfterRedo);
    }

    // 12. Cycle_RangeKeepsBeatsAcrossSignatureChangeInside
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto setRes = CycleController::setRange(edit, nullptr, 4.0, 20.0, true);
        const auto sig1 = map.setSignatureAtBeat(8.0, 3, 4);
        const auto sig2 = map.setSignatureAtBeat(14.0, 7, 8);
        const bool keptAfterAdd = nearBeat(loopStartBeat(edit), 4.0)
                                  && nearBeat(loopEndBeat(edit), 20.0)
                                  && verifyAllBarNumbersMatchGrid(edit, 32.0);

        edit.undo();
        edit.undo();
        const bool keptAfterUndo = nearBeat(loopStartBeat(edit), 4.0)
                                   && nearBeat(loopEndBeat(edit), 20.0)
                                   && map.getBarNumberForBeat(4.0) == 2
                                   && map.getBarNumberForBeat(20.0) == 6
                                   && verifyAllBarNumbersMatchGrid(edit, 32.0);

        edit.redo();
        edit.redo();
        const bool keptAfterRedo = nearBeat(loopStartBeat(edit), 4.0)
                                   && nearBeat(loopEndBeat(edit), 20.0)
                                   && verifyAllBarNumbersMatchGrid(edit, 32.0);

        check("Cycle_RangeKeepsBeatsAcrossSignatureChangeInside",
              setRes.ok && sig1.ok && sig2.ok && keptAfterAdd && keptAfterUndo && keptAfterRedo);
    }

    // 13. Cycle_WrapLandsOnStartBeatAfterTempoChange
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto tRes = map.setTempoAtBeat(16.0, 60.0);
        const auto cRes = CycleController::setRange(edit, nullptr, 8.0, 24.0, true);
        const auto range = edit.getTransport().getLoopRange();
        const double startSec = range.getStart().inSeconds();
        const double endSec = range.getEnd().inSeconds();
        const double lenSec = range.getLength().inSeconds();

        auto wrapTimeToBeat = [&](double candidateSec) {
            const double offset = std::fmod(candidateSec - startSec, lenSec);
            const double wrappedSec = startSec + (offset < 0.0 ? offset + lenSec : offset);
            return edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(wrappedSec)).inBeats();
        };

        check("Cycle_WrapLandsOnStartBeatAfterTempoChange",
              tRes.ok && cRes.ok
                  && nearBeat(loopStartBeat(edit), 8.0)
                  && nearBeat(loopEndBeat(edit), 24.0)
                  && nearTime(startSec, 4.0)
                  && nearTime(endSec, 16.0)
                  && nearTime(lenSec, 12.0)
                  && nearBeat(wrapTimeToBeat(endSec), 8.0)
                  && nearBeat(wrapTimeToBeat(endSec + 0.5), 9.0)
                  && nearBeat(wrapTimeToBeat(endSec + 6.0), 18.0));
    }

    // 14. Serializer_CycleFieldsRoundTrip
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        const auto setRes = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(4.0, 16.0, true));

        const auto jsonBefore = SessionStateSerializer::serializeSessionState(session);
        const auto trBefore = jsonBefore.getProperty("transport", juce::var());
        const bool serializedOk = static_cast<bool>(trBefore.getProperty("cycleEnabled", false))
                                  && nearBeat(static_cast<double>(trBefore.getProperty("cycleStartBeat", -1.0)), 4.0)
                                  && nearBeat(static_cast<double>(trBefore.getProperty("cycleEndBeat", -1.0)), 16.0)
                                  && static_cast<int>(trBefore.getProperty("cycleStartBar", -1)) == 2
                                  && static_cast<int>(trBefore.getProperty("cycleEndBar", -1)) == 5;

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusCycleRoundTrip_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File bundleDir = tempDir.getChildFile("CycleRoundTrip.kantus");
        const bool saved = session.getProjectController().saveProjectBundle(bundleDir);
        auto reloaded = session.getProjectController().loadProjectBundle(bundleDir);
        bool reloadedOk = false;
        if (reloaded != nullptr) {
            session.replaceEdit(std::move(reloaded));
            const auto jsonAfter = SessionStateSerializer::serializeSessionState(session);
            const auto trAfter = jsonAfter.getProperty("transport", juce::var());
            reloadedOk = static_cast<bool>(trAfter.getProperty("cycleEnabled", false))
                         && nearBeat(static_cast<double>(trAfter.getProperty("cycleStartBeat", -1.0)), 4.0)
                         && nearBeat(static_cast<double>(trAfter.getProperty("cycleEndBeat", -1.0)), 16.0)
                         && static_cast<int>(trAfter.getProperty("cycleStartBar", -1)) == 2
                         && static_cast<int>(trAfter.getProperty("cycleEndBar", -1)) == 5;
        }
        tempDir.deleteRecursively();

        check("Serializer_CycleFieldsRoundTrip",
              setRes.ok && serializedOk && saved && reloadedOk);
    }

    // 15. Cycle_TempoChangesAtArbitraryAndBoundaryBeats
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        bool ok = CycleController::setRange(edit, nullptr, 8.0, 24.0, true).ok;
        auto checkCycleStillIntact = [&]() {
            return nearBeat(loopStartBeat(edit), 8.0) && nearBeat(loopEndBeat(edit), 24.0);
        };

        int steps = 0;
        if (map.setTempoAtIndex(0, 110.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(8.0, 95.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(11.375, 140.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(16.75, 72.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(24.0, 160.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(30.25, 100.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        const int idxMove = map.findTempoIndexAtBeat(11.375);
        if (idxMove >= 0 && map.moveTempoPoint(idxMove, 12.625).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        const int idxEdit = map.findTempoIndexAtBeat(16.75);
        if (idxEdit >= 0 && map.setTempoAtIndex(idxEdit, 84.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        const int idxRemove = map.findTempoIndexAtBeat(30.25);
        if (idxRemove > 0 && map.removeTempoPoint(idxRemove).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        for (int i = 0; i < steps; ++i) {
            edit.undo();
            ok = ok && checkCycleStillIntact();
        }
        ok = ok && map.getNumTempoPoints() == 1 && near(map.getBpmAtBeat(0.0), 120.0, 0.01);

        for (int i = 0; i < steps; ++i) {
            edit.redo();
            ok = ok && checkCycleStillIntact();
        }
        ok = ok && map.getNumTempoPoints() == 5
             && near(map.getBpmAtBeat(13.0), 140.0, 0.01)
             && near(map.getBpmAtBeat(17.0), 84.0, 0.01)
             && near(map.getBpmAtBeat(24.0), 160.0, 0.01);

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusCycleTempoDeep_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        ProjectController pc(session.getEngine(), edit);
        const juce::File bundleDir = tempDir.getChildFile("TempoDeep.kantus");
        ok = ok && pc.saveProjectBundle(bundleDir);
        auto reloaded = pc.loadProjectBundle(bundleDir);
        if (reloaded != nullptr) {
            TempoMapController reloadedMap(*reloaded);
            ok = ok && nearBeat(loopStartBeat(*reloaded), 8.0)
                 && nearBeat(loopEndBeat(*reloaded), 24.0)
                 && reloadedMap.getNumTempoPoints() == 5
                 && near(reloadedMap.getBpmAtBeat(13.0), 140.0, 0.01)
                 && near(reloadedMap.getBpmAtBeat(17.0), 84.0, 0.01);
        } else {
            ok = false;
        }
        tempDir.deleteRecursively();

        check("Cycle_TempoChangesAtArbitraryAndBoundaryBeats", ok);
    }

    // 16. Cycle_SignatureChangesAtArbitraryAndBoundaryBeats
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        bool ok = CycleController::setRange(edit, nullptr, 10.0, 28.0, true).ok;
        auto checkCycleAndGrid = [&]() {
            return nearBeat(loopStartBeat(edit), 10.0)
                   && nearBeat(loopEndBeat(edit), 28.0)
                   && verifyAllBarNumbersMatchGrid(edit, 44.0);
        };

        int steps = 0;
        if (map.setSignatureAtIndex(0, 5, 4).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(10.0, 3, 4).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(16.0, 7, 8).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(28.0, 6, 8).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(36.0, 4, 4).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }

        const int idxMove = map.findSignatureIndexAtBeat(16.0);
        if (idxMove > 0 && map.moveSignaturePoint(idxMove, 18.0).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }

        const int idxRemove = map.findSignatureIndexAtBeat(36.0);
        if (idxRemove > 0 && map.removeSignaturePoint(idxRemove).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }

        for (int i = 0; i < steps; ++i) {
            edit.undo();
            ok = ok && checkCycleAndGrid();
        }
        ok = ok && map.getNumSignaturePoints() == 1;

        for (int i = 0; i < steps; ++i) {
            edit.redo();
            ok = ok && checkCycleAndGrid();
        }
        ok = ok && map.getNumSignaturePoints() == 4
             && map.findSignatureIndexAtBeat(18.0) >= 0
             && map.findSignatureIndexAtBeat(30.0) >= 0;

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusCycleSigDeep_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        ProjectController pc(session.getEngine(), edit);
        const juce::File bundleDir = tempDir.getChildFile("SigDeep.kantus");
        ok = ok && pc.saveProjectBundle(bundleDir);
        auto reloaded = pc.loadProjectBundle(bundleDir);
        if (reloaded != nullptr) {
            TempoMapController reloadedMap(*reloaded);
            ok = ok && nearBeat(loopStartBeat(*reloaded), 10.0)
                 && nearBeat(loopEndBeat(*reloaded), 28.0)
                 && reloadedMap.getNumSignaturePoints() == 4
                 && verifyAllBarNumbersMatchGrid(*reloaded, 44.0);
        } else {
            ok = false;
        }
        tempDir.deleteRecursively();

        check("Cycle_SignatureChangesAtBarStartsKeepCycleAndGrid", ok);
    }

    // 17. Takes_LoopPassesBecomeOneFolderOneUndoStep
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Loop Vocal");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4bTakes1_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("T1.wav");
        const juce::File w2 = tempDir.getChildFile("T2.wav");
        const juce::File w3 = tempDir.getChildFile("T3.wav");
        const juce::File w4 = tempDir.getChildFile("T4.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0)
                            && writeTestSineWav(w2, 330.0f, 1.0)
                            && writeTestSineWav(w3, 440.0f, 1.0)
                            && writeTestSineWav(w4, 550.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
            auto waveClip = track->insertWaveClip(
                "Take Source", w1, te::ClipPosition{ { startTime, endTime }, {} }, false);
            if (waveClip != nullptr) {
                waveClip->addTake(w1);
                waveClip->addTake(w2);
                waveClip->addTake(w3);
                waveClip->addTake(w4);
            }

            edit.getUndoManager().clearUndoHistory();
            const int undoBefore = SessionSafety::getUndoTransactionCount(edit);
            const bool ingested = waveClip != nullptr
                                  && pc.ingestRecordedClips(*track, { waveClip.get() }, true);
            const int undoAfter = SessionSafety::getUndoTransactionCount(edit);
            const juce::String undoLabel = edit.getUndoManager().getUndoDescription();
            const bool countOk = pc.getTakeCount(*track) == 4
                                 && undoAfter == undoBefore + 1
                                 && undoLabel.contains("4 Takes");

            edit.undo();
            const bool undoOk = pc.getTakeCount(*track) == 0;
            edit.redo();
            const bool redoOk = pc.getTakeCount(*track) == 4;

            ok = ingested && countOk && undoOk && redoOk;
        }
        tempDir.deleteRecursively();
        check("Takes_LoopPassesBecomeOneFolderOneUndoStep", ok);
    }

    // 18. Takes_NoLeftoverMultiTakeClipAfterStop
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Loop Vocal Clean");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4bTakes2_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("T1.wav");
        const juce::File w2 = tempDir.getChildFile("T2.wav");
        const juce::File w3 = tempDir.getChildFile("T3.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0)
                            && writeTestSineWav(w2, 330.0f, 1.0)
                            && writeTestSineWav(w3, 440.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            auto waveClip = track->insertWaveClip(
                "MultiTake", w1, te::ClipPosition{ { startTime, endTime }, {} }, false);
            if (waveClip != nullptr) {
                waveClip->addTake(w1);
                waveClip->addTake(w2);
                waveClip->addTake(w3);
            }

            const te::EditItemID rawClipId = waveClip != nullptr ? waveClip->itemID : te::EditItemID{};
            edit.getUndoManager().clearUndoHistory();
            const bool ingested = waveClip != nullptr
                                  && pc.ingestRecordedClips(*track, { waveClip.get() }, true);

            bool hasRawOrMulti = false;
            int playableCompCount = 0;
            for (auto* clip : track->getClips()) {
                if (clip == nullptr)
                    continue;
                if (clip->itemID == rawClipId)
                    hasRawOrMulti = true;
                if (auto* wc = dynamic_cast<te::WaveAudioClip*>(clip)) {
                    if (wc->getTakes().size() > 1)
                        hasRawOrMulti = true;
                }
                if (static_cast<bool>(clip->state.getProperty("kantusTakeCompClip", false)))
                    ++playableCompCount;
            }

            ok = ingested && !hasRawOrMulti && playableCompCount == 1;
        }
        tempDir.deleteRecursively();
        check("Takes_NoLeftoverMultiTakeClipAfterStop", ok);
    }

    // 19. Takes_CycleWrapWithTempoAndSignatureInEngine
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const bool mapOk = map.setSignatureAtIndex(0, 3, 4).ok
                           && map.setSignatureAtBeat(12.0, 4, 4).ok
                           && map.setTempoAtIndex(0, 100.0).ok
                           && map.setTempoAtBeat(6.5, 140.0).ok;
        const auto cycleRes = CycleController::setRange(edit, nullptr, 3.0, 15.0, true);
        const auto loop = edit.getTransport().getLoopRange();
        const double startSec = loop.getStart().inSeconds();
        const double endSec = loop.getEnd().inSeconds();
        const double lenSec = loop.getLength().inSeconds();

        auto wrapTimeToBeat = [&](double candidateSec) {
            const double offset = std::fmod(candidateSec - startSec, lenSec);
            const double wrappedSec = startSec + (offset < 0.0 ? offset + lenSec : offset);
            return edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(wrappedSec)).inBeats();
        };

        // Beats [3.0, 6.5) at 100 BPM = 2.1s, [6.5, 15.0) at 140 BPM = 3.642857s, totaling 5.742857s
        const bool wrapOk = mapOk && cycleRes.ok
                            && edit.getTransport().looping.get()
                            && nearBeat(loopStartBeat(edit), 3.0)
                            && nearBeat(loopEndBeat(edit), 15.0)
                            && map.getBarNumberForBeat(3.0) == 2
                            && map.getBarNumberForBeat(12.0) == 5
                            && map.getBarNumberForBeat(15.0) == 5
                            && verifyAllBarNumbersMatchGrid(edit, 24.0)
                            && nearBeat(wrapTimeToBeat(endSec), 3.0)
                            && nearBeat(wrapTimeToBeat(endSec + 2.1), 6.5);

        check("Takes_CycleWrapWithTempoAndSignatureInEngine", wrapOk);
    }

    // 20. Takes_OverlapWithCycleOffCreatesFolderAudio
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Audio Overlap");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4cAudOvl_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("Pass1.wav");
        const juce::File w2 = tempDir.getChildFile("Pass2.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0) && writeTestSineWav(w2, 440.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            const auto tStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto tEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
            auto clip1 = track->insertWaveClip("Pass 1", w1, te::ClipPosition{ { tStart, tEnd }, {} }, false);
            auto clip2 = track->insertWaveClip("Pass 2", w2, te::ClipPosition{ { tStart, tEnd }, {} }, false);

            edit.getUndoManager().clearUndoHistory();
            const bool ingested = (clip1 != nullptr && clip2 != nullptr)
                                  && pc.ingestRecordedClips(*track, { clip2.get() }, false);
            const auto folders = pc.getTakeFolders(*track);
            int compCount = 0;
            bool hasPass2Comp = false;
            for (auto* c : track->getClips()) {
                if (auto* wc = dynamic_cast<te::WaveAudioClip*>(c)) {
                    if (static_cast<bool>(wc->state.getProperty("kantusTakeCompClip", false))) {
                        ++compCount;
                        if (wc->getOriginalFile() == w2)
                            hasPass2Comp = true;
                    }
                }
            }

            const bool folderOk = ingested && folders.size() == 1
                                  && folders[0].kind == ProjectController::TakeFolderKind::audio
                                  && folders[0].takes.size() == 2
                                  && folders[0].activeTakeIndex == 1
                                  && compCount == 1
                                  && hasPass2Comp;

            edit.undo();
            const bool undoOk = pc.getTakeFolders(*track).empty() && track->getClips().size() == 2;
            ok = folderOk && undoOk;
        }
        tempDir.deleteRecursively();
        check("Takes_OverlapWithCycleOffCreatesFolderAudio", ok);
    }

    // 21. Takes_OverlapWithCycleOffCreatesFolderMidi
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addMidiTrack("MIDI Overlap");

        bool ok = (track != nullptr);
        if (ok) {
            const auto tStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto tEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            auto clip1 = track->insertMIDIClip("MIDI 1", { tStart, tEnd }, nullptr);
            auto clip2 = track->insertMIDIClip("MIDI 2", { tStart, tEnd }, nullptr);
            if (clip1 != nullptr)
                clip1->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
            if (clip2 != nullptr)
                clip2->getSequence().addNote(64, te::BeatPosition::fromBeats(0.5), te::BeatDuration::fromBeats(1.0), 110, 0, nullptr);

            edit.getUndoManager().clearUndoHistory();
            const bool ingested = (clip1 != nullptr && clip2 != nullptr)
                                  && pc.ingestRecordedClips(*track, { clip2.get() }, false);
            const auto folders = pc.getTakeFolders(*track);
            int compNotes = 0;
            int firstPitch = -1;
            int compCount = 0;
            for (auto* c : track->getClips()) {
                if (auto* mc = dynamic_cast<te::MidiClip*>(c)) {
                    if (static_cast<bool>(mc->state.getProperty("kantusTakeCompClip", false))) {
                        ++compCount;
                        compNotes = mc->getSequence().getNumNotes();
                        if (compNotes > 0)
                            firstPitch = mc->getSequence().getNote(0)->getNoteNumber();
                    }
                }
            }

            const bool folderOk = ingested && folders.size() == 1
                                  && folders[0].kind == ProjectController::TakeFolderKind::midi
                                  && folders[0].takes.size() == 2
                                  && folders[0].activeTakeIndex == 1
                                  && compCount == 1
                                  && compNotes == 1
                                  && firstPitch == 64;

            edit.undo();
            const bool undoOk = pc.getTakeFolders(*track).empty() && track->getClips().size() == 2;
            ok = folderOk && undoOk;
        }
        check("Takes_OverlapWithCycleOffCreatesFolderMidi", ok);
    }

    // 22. Takes_MidiCyclePassesCreateMidiTakes
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addMidiTrack("MIDI Cycle");

        bool ok = (track != nullptr);
        if (ok) {
            const auto tStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto tEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
            auto midiClip = track->insertMIDIClip("MIDI MultiTake", { tStart, tEnd }, nullptr);
            if (midiClip != nullptr) {
                midiClip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);

                juce::MidiMessageSequence seq2;
                seq2.addEvent(juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(100)), tStart.inSeconds());
                seq2.addEvent(juce::MidiMessage::noteOff(1, 64), tStart.inSeconds() + 0.5);
                seq2.updateMatchedPairs();
                midiClip->addTake(seq2, te::MidiList::NoteAutomationType::none);

                juce::MidiMessageSequence seq3;
                seq3.addEvent(juce::MidiMessage::noteOn(1, 67, static_cast<juce::uint8>(100)), tStart.inSeconds());
                seq3.addEvent(juce::MidiMessage::noteOff(1, 67), tStart.inSeconds() + 0.5);
                seq3.updateMatchedPairs();
                midiClip->addTake(seq3, te::MidiList::NoteAutomationType::none);
            }

            const te::EditItemID rawId = midiClip != nullptr ? midiClip->itemID : te::EditItemID{};
            edit.getUndoManager().clearUndoHistory();
            const int undoBefore = SessionSafety::getUndoTransactionCount(edit);
            const bool ingested = midiClip != nullptr
                                  && pc.ingestRecordedClips(*track, { midiClip.get() }, true);
            const int undoAfter = SessionSafety::getUndoTransactionCount(edit);
            const auto folders = pc.getTakeFolders(*track);

            bool rawGone = true;
            int playablePitch = -1;
            int playableCount = 0;
            for (auto* c : track->getClips()) {
                if (c != nullptr && c->itemID == rawId)
                    rawGone = false;
                if (auto* mc = dynamic_cast<te::MidiClip*>(c)) {
                    if (static_cast<bool>(mc->state.getProperty("kantusTakeCompClip", false))) {
                        ++playableCount;
                        if (mc->getSequence().getNumNotes() > 0)
                            playablePitch = mc->getSequence().getNote(0)->getNoteNumber();
                    }
                }
            }

            ok = ingested && rawGone && undoAfter == undoBefore + 1
                 && folders.size() == 1
                 && folders[0].kind == ProjectController::TakeFolderKind::midi
                 && folders[0].takes.size() == 3
                 && folders[0].activeTakeIndex == 2
                 && folders[0].takes[0].midiNoteCount == 1
                 && folders[0].takes[1].midiNoteCount == 1
                 && folders[0].takes[2].midiNoteCount == 1
                 && playableCount == 1
                 && playablePitch == 67;
        }
        check("Takes_MidiCyclePassesCreateMidiTakes", ok);
    }

    // 23. Takes_TwoFoldersOnOneTrackAreIndependent
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Dual Folder Track");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4cDual_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("A1.wav");
        const juce::File w2 = tempDir.getChildFile("A2.wav");
        const juce::File w3 = tempDir.getChildFile("B1.wav");
        const juce::File w4 = tempDir.getChildFile("B2.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0)
                            && writeTestSineWav(w2, 330.0f, 1.0)
                            && writeTestSineWav(w3, 440.0f, 1.0)
                            && writeTestSineWav(w4, 550.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            ProjectController::TakeInfo a1 { "Take 1", w1, {}, 0, 0.0, 4.0 };
            ProjectController::TakeInfo a2 { "Take 2", w2, {}, 0, 0.0, 4.0 };
            ProjectController::TakeInfo b1 { "Take 1", w3, {}, 0, 16.0, 4.0 };
            ProjectController::TakeInfo b2 { "Take 2", w4, {}, 0, 16.0, 4.0 };

            const juce::String fA = pc.addTakeToRegionFolder(*track, {}, a1, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(*track, fA, a2, ProjectController::TakeFolderKind::audio);
            const juce::String fB = pc.addTakeToRegionFolder(*track, {}, b1, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(*track, fB, b2, ProjectController::TakeFolderKind::audio);

            const bool twoDistinct = fA.isNotEmpty() && fB.isNotEmpty() && fA != fB
                                     && pc.getTakeFolders(*track).size() == 2;

            pc.setTakeFolderExpanded(*track, fA, true);
            const bool expandIndependent = pc.isTakeFolderExpanded(*track, fA)
                                           && !pc.isTakeFolderExpanded(*track, fB);

            const bool selectedA = pc.selectActiveTake(*track, fA, 0);
            const auto infoA = pc.getTakeFolder(*track, fA);
            const auto infoB = pc.getTakeFolder(*track, fB);
            const bool selectIndependent = selectedA && infoA.has_value() && infoB.has_value()
                                           && infoA->activeTakeIndex == 0
                                           && infoB->activeTakeIndex == 1;

            const bool flatA = pc.flattenTakeFolder(*track, fA, 0.010);
            const auto remaining = pc.getTakeFolders(*track);
            const bool flattenIndependent = flatA && remaining.size() == 1
                                            && remaining[0].id == fB
                                            && remaining[0].takes.size() == 2;

            ok = twoDistinct && expandIndependent && selectIndependent && flattenIndependent;
        }
        tempDir.deleteRecursively();
        check("Takes_TwoFoldersOnOneTrackAreIndependent", ok);
    }

    // 24. Takes_OldPerTrackFolderMigratesOnLoad
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Legacy Take Track");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4cMigrate_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("Legacy1.wav");
        const juce::File w2 = tempDir.getChildFile("Legacy2.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0) && writeTestSineWav(w2, 440.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            // Manually write pre-W4 direct KANTUS_TAKE_FOLDER schema onto track.state
            juce::ValueTree legacyFolder("KANTUS_TAKE_FOLDER");
            legacyFolder.setProperty("expanded", true, nullptr);
            juce::ValueTree takes("TAKES");
            juce::ValueTree t1("TAKE");
            t1.setProperty("name", "Take 1", nullptr);
            t1.setProperty("file", w1.getFullPathName(), nullptr);
            t1.setProperty("startBeat", 2.0, nullptr);
            t1.setProperty("lengthBeats", 4.0, nullptr);
            juce::ValueTree t2("TAKE");
            t2.setProperty("name", "Take 2", nullptr);
            t2.setProperty("file", w2.getFullPathName(), nullptr);
            t2.setProperty("startBeat", 2.0, nullptr);
            t2.setProperty("lengthBeats", 4.0, nullptr);
            takes.addChild(t1, -1, nullptr);
            takes.addChild(t2, -1, nullptr);
            legacyFolder.addChild(takes, -1, nullptr);

            juce::ValueTree comps("COMP_SEGMENTS");
            juce::ValueTree seg("SEGMENT");
            seg.setProperty("takeIndex", 0, nullptr);
            seg.setProperty("startBeat", 2.0, nullptr);
            seg.setProperty("endBeat", 6.0, nullptr);
            comps.addChild(seg, -1, nullptr);
            legacyFolder.addChild(comps, -1, nullptr);
            track->state.addChild(legacyFolder, -1, nullptr);

            const juce::File bundleDir = tempDir.getChildFile("Legacy.kantus");
            const bool saved = pc.saveProjectBundle(bundleDir);
            auto reloaded = pc.loadProjectBundle(bundleDir);
            if (saved && reloaded != nullptr) {
                ProjectController reloadedPc(session.getEngine(), *reloaded);
                const auto tracks = te::getAudioTracks(*reloaded);
                te::AudioTrack* migratedTrack = nullptr;
                for (auto* tr : tracks) {
                    if (tr != nullptr && tr->getName() == "Legacy Take Track")
                        migratedTrack = tr;
                }
                if (migratedTrack != nullptr) {
                    const auto folders = reloadedPc.getTakeFolders(*migratedTrack);
                    ok = !migratedTrack->state.getChildWithName("KANTUS_TAKE_FOLDER").isValid()
                         && folders.size() == 1
                         && folders[0].id.isNotEmpty()
                         && folders[0].kind == ProjectController::TakeFolderKind::audio
                         && folders[0].expanded
                         && folders[0].activeTakeIndex == 0
                         && folders[0].takes.size() == 2
                         && folders[0].compSegments.size() == 1
                         && folders[0].takes[0].audioFile.existsAsFile()
                         && folders[0].takes[1].audioFile.existsAsFile();
                } else {
                    ok = false;
                }
            } else {
                ok = false;
            }
        }
        tempDir.deleteRecursively();
        check("Takes_OldPerTrackFolderMigratesOnLoad", ok);
    }

    // 25. Takes_SaveLoadRoundTripKeepsActiveTakeAndComps
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* audioTrack = pc.addAudioTrack("RoundTrip Audio");
        auto* midiTrack = pc.addMidiTrack("RoundTrip MIDI");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4cRT_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("R1.wav");
        const juce::File w2 = tempDir.getChildFile("R2.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0) && writeTestSineWav(w2, 440.0f, 1.0);

        bool ok = (audioTrack != nullptr && midiTrack != nullptr && wavsOk);
        if (ok) {
            const juce::String af = pc.addTakeToRegionFolder(
                *audioTrack, {}, { "Take 1", w1, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(
                *audioTrack, af, { "Take 2", w2, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
            pc.applyQuickSwipeComp(*audioTrack, af, 0, 0.0, 2.0);
            pc.applyQuickSwipeComp(*audioTrack, af, 1, 2.0, 4.0);

            te::MidiList ml1;
            ml1.addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
            te::MidiList ml2;
            ml2.addNote(65, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
            const juce::String mf = pc.addTakeToRegionFolder(
                *midiTrack, {}, { "Take 1", {}, ml1.state.createCopy(), 1, 0.0, 4.0 },
                ProjectController::TakeFolderKind::midi);
            pc.addTakeToRegionFolder(
                *midiTrack, mf, { "Take 2", {}, ml2.state.createCopy(), 1, 0.0, 4.0 },
                ProjectController::TakeFolderKind::midi);
            pc.selectActiveTake(*midiTrack, mf, 0);

            const juce::File bundleDir = tempDir.getChildFile("TakesRoundTrip.kantus");
            const bool saved = pc.saveProjectBundle(bundleDir);
            auto reloaded = pc.loadProjectBundle(bundleDir);
            if (saved && reloaded != nullptr) {
                ProjectController rpc(session.getEngine(), *reloaded);
                te::AudioTrack* rAud = nullptr;
                te::AudioTrack* rMid = nullptr;
                for (auto* tr : te::getAudioTracks(*reloaded)) {
                    if (tr == nullptr)
                        continue;
                    if (tr->getName() == "RoundTrip Audio") rAud = tr;
                    if (tr->getName() == "RoundTrip MIDI") rMid = tr;
                }
                if (rAud != nullptr && rMid != nullptr) {
                    const auto afs = rpc.getTakeFolders(*rAud);
                    const auto mfs = rpc.getTakeFolders(*rMid);
                    ok = afs.size() == 1 && afs[0].takes.size() == 2
                         && afs[0].compSegments.size() == 2 && afs[0].activeTakeIndex == -1
                         && mfs.size() == 1 && mfs[0].kind == ProjectController::TakeFolderKind::midi
                         && mfs[0].takes.size() == 2 && mfs[0].activeTakeIndex == 0
                         && mfs[0].takes[0].midiNoteCount == 1 && mfs[0].takes[1].midiNoteCount == 1;
                } else {
                    ok = false;
                }
            } else {
                ok = false;
            }
        }
        tempDir.deleteRecursively();
        check("Takes_SaveLoadRoundTripKeepsActiveTakeAndComps", ok);
    }

    // 26. Serializer_TakeFoldersExposed
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        auto tracks = te::getAudioTracks(edit);

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4cSer_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("S1.wav");
        const juce::File w2 = tempDir.getChildFile("S2.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0) && writeTestSineWav(w2, 330.0f, 1.0);

        bool ok = (tracks.size() >= 2 && wavsOk);
        if (ok) {
            auto* audTrack = tracks.getUnchecked(0);
            const juce::String fid = pc.addTakeToRegionFolder(
                *audTrack, {}, { "Take 1", w1, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(
                *audTrack, fid, { "Take 2", w2, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);

            auto makeModeArgs = [](const juce::String& mode) {
                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("mode", mode);
                return juce::var(obj.release());
            };
            const auto audioReject = TakeController::applyCommand(session, "kantus.record.setOverlapAudio", makeModeArgs("merge"));
            const auto audioSet = TakeController::applyCommand(session, "kantus.record.setOverlapAudio", makeModeArgs("takeFolder"));
            const auto midiSet = TakeController::applyCommand(session, "kantus.record.setOverlapMidi", makeModeArgs("merge"));

            const auto state = SessionStateSerializer::serializeSessionState(session);
            const auto rec = state.getProperty("record", juce::var());
            const auto tracksObj = state.getProperty("tracks", juce::var());
            const auto byId = tracksObj.getProperty("byId", juce::var());
            const auto trJson = byId.getProperty(audTrack->itemID.toString(), juce::var());
            const auto foldersArr = trJson.getProperty("takeFolders", juce::var());

            ok = !audioReject.ok && audioSet.ok && midiSet.ok
                 && rec.isObject()
                 && rec.getProperty("overlapAudio", "").toString() == "takeFolder"
                 && rec.getProperty("overlapMidi", "").toString() == "merge"
                 && foldersArr.isArray() && foldersArr.size() == 1
                 && foldersArr[0].getProperty("id", "").toString() == fid
                 && foldersArr[0].getProperty("kind", "").toString() == "audio"
                 && static_cast<int>(foldersArr[0].getProperty("activeTakeIndex", -1)) == 1
                 && foldersArr[0].getProperty("takes", juce::var()).size() == 2;
        }
        tempDir.deleteRecursively();
        check("Serializer_TakeFoldersExposed", ok);
    }

    // 27. Takes_TempoAndSignatureChangesAroundTakeFolder
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        TempoMapController map(edit);
        auto* audTrack = pc.addAudioTrack("Tempo Audio Folder");
        auto* midTrack = pc.addMidiTrack("Tempo MIDI Folder");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4cTempo_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("TA1.wav");
        const juce::File w2 = tempDir.getChildFile("TA2.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 8.0) && writeTestSineWav(w2, 440.0f, 8.0);

        bool ok = (audTrack != nullptr && midTrack != nullptr && wavsOk);
        if (ok) {
            const juce::String af = pc.addTakeToRegionFolder(
                *audTrack, {}, { "Take 1", w1, {}, 0, 8.0, 16.0 }, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(
                *audTrack, af, { "Take 2", w2, {}, 0, 8.0, 16.0 }, ProjectController::TakeFolderKind::audio);

            te::MidiList ml1;
            ml1.addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(2.0), 100, 0, nullptr);
            te::MidiList ml2;
            ml2.addNote(67, te::BeatPosition::fromBeats(4.0), te::BeatDuration::fromBeats(2.0), 100, 0, nullptr);
            const juce::String mf = pc.addTakeToRegionFolder(
                *midTrack, {}, { "Take 1", {}, ml1.state.createCopy(), 1, 8.0, 16.0 },
                ProjectController::TakeFolderKind::midi);
            pc.addTakeToRegionFolder(
                *midTrack, mf, { "Take 2", {}, ml2.state.createCopy(), 1, 8.0, 16.0 },
                ProjectController::TakeFolderKind::midi);

            auto checkFolders = [&]() {
                const auto aInfo = pc.getTakeFolder(*audTrack, af);
                const auto mInfo = pc.getTakeFolder(*midTrack, mf);
                if (!aInfo.has_value() || !mInfo.has_value())
                    return false;
                if (!nearBeat(aInfo->startBeat, 8.0) || !nearBeat(aInfo->endBeat, 24.0))
                    return false;
                if (!nearBeat(mInfo->startBeat, 8.0) || !nearBeat(mInfo->endBeat, 24.0))
                    return false;
                for (auto* c : midTrack->getClips()) {
                    if (auto* mc = dynamic_cast<te::MidiClip*>(c)) {
                        if (static_cast<bool>(mc->state.getProperty("kantusTakeCompClip", false))) {
                            const auto r = mc->getEditBeatRange();
                            if (!nearBeat(r.getStart().inBeats(), 8.0) || !nearBeat(r.getEnd().inBeats(), 24.0))
                                return false;
                        }
                    }
                }
                return true;
            };

            ok = checkFolders()
                 && map.setSignatureAtIndex(0, 3, 4).ok && checkFolders()
                 && map.setSignatureAtBeat(12.0, 7, 8).ok && checkFolders()
                 && map.setSignatureAtBeat(26.0, 4, 4).ok && checkFolders()
                 && map.setTempoAtIndex(0, 110.0).ok && checkFolders()
                 && map.setTempoAtBeat(8.0, 95.0).ok && checkFolders()
                 && map.setTempoAtBeat(12.25, 135.0).ok && checkFolders()
                 && map.setTempoAtBeat(24.0, 150.0).ok && checkFolders();

            for (int i = 0; i < 7; ++i) {
                edit.undo();
                ok = ok && checkFolders();
            }
            for (int i = 0; i < 7; ++i) {
                edit.redo();
                ok = ok && checkFolders();
            }

            const juce::File bundleDir = tempDir.getChildFile("TempoTakeFolder.kantus");
            ok = ok && pc.saveProjectBundle(bundleDir);
            auto reloaded = pc.loadProjectBundle(bundleDir);
            if (reloaded != nullptr) {
                ProjectController rpc(session.getEngine(), *reloaded);
                for (auto* tr : te::getAudioTracks(*reloaded)) {
                    if (tr != nullptr && tr->getName() == "Tempo MIDI Folder") {
                        const auto fs = rpc.getTakeFolders(*tr);
                        ok = ok && fs.size() == 1 && nearBeat(fs[0].startBeat, 8.0) && nearBeat(fs[0].endBeat, 24.0);
                    }
                }
            } else {
                ok = false;
            }
        }
        tempDir.deleteRecursively();
        check("Takes_TempoAndSignatureChangesAroundTakeFolder", ok);
    }

    // 28. Takes_SelectActiveTakeIsOneUndoStepWithLabel
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Select Take Undo");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4dSel_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("T1.wav");
        const juce::File w2 = tempDir.getChildFile("T2.wav");
        const juce::File w3 = tempDir.getChildFile("T3.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0)
                            && writeTestSineWav(w2, 330.0f, 1.0)
                            && writeTestSineWav(w3, 440.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            const juce::String fid = pc.addTakeToRegionFolder(
                *track, {}, { "Take 1", w1, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(
                *track, fid, { "Take 2", w2, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(
                *track, fid, { "Take 3", w3, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);

            auto playableMatchesFile = [&](const juce::File& expectedFile) {
                int count = 0;
                bool fileMatch = false;
                for (auto* c : track->getClips()) {
                    if (auto* wc = dynamic_cast<te::WaveAudioClip*>(c)) {
                        if (static_cast<bool>(wc->state.getProperty("kantusTakeCompClip", false))) {
                            ++count;
                            fileMatch = (wc->getOriginalFile() == expectedFile);
                        }
                    }
                }
                return count == 1 && fileMatch;
            };

            edit.getUndoManager().clearUndoHistory();
            const int undoBefore = SessionSafety::getUndoTransactionCount(edit);
            const bool selected = pc.selectActiveTake(*track, fid, 0);
            const int undoAfter = SessionSafety::getUndoTransactionCount(edit);
            const juce::String undoDesc = pc.getUndoDescription();
            const auto infoAfterSelect = pc.getTakeFolder(*track, fid);

            const bool selOk = selected
                               && undoAfter == undoBefore + 1
                               && undoDesc == "Select Take 1"
                               && infoAfterSelect.has_value()
                               && infoAfterSelect->activeTakeIndex == 0
                               && playableMatchesFile(w1);

            edit.undo();
            const auto infoAfterUndo = pc.getTakeFolder(*track, fid);
            const bool undoOk = infoAfterUndo.has_value()
                                && infoAfterUndo->activeTakeIndex == 2
                                && playableMatchesFile(w3);

            edit.redo();
            const auto infoAfterRedo = pc.getTakeFolder(*track, fid);
            const bool redoOk = infoAfterRedo.has_value()
                                && infoAfterRedo->activeTakeIndex == 0
                                && playableMatchesFile(w1);

            ok = selOk && undoOk && redoOk;
        }
        tempDir.deleteRecursively();
        check("Takes_SelectActiveTakeIsOneUndoStepWithLabel", ok);
    }

    // 29. Takes_SelectActiveTakeHeadlessCommand
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        auto* midiTrack = pc.addMidiTrack("W4d Headless MIDI");
        const int trackIdx = midiTrack != nullptr ? te::getAudioTracks(edit).indexOf(midiTrack) : -1;

        bool ok = (midiTrack != nullptr && trackIdx >= 0);
        if (ok) {
            auto makeMidi = [](int pitch) {
                te::MidiList ml;
                ml.addNote(pitch, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
                return ml.state.createCopy();
            };

            const juce::String fid = pc.addTakeToRegionFolder(
                *midiTrack, {}, { "Take 1", {}, makeMidi(60), 1, 0.0, 4.0 }, ProjectController::TakeFolderKind::midi);
            pc.addTakeToRegionFolder(
                *midiTrack, fid, { "Take 2", {}, makeMidi(64), 1, 0.0, 4.0 }, ProjectController::TakeFolderKind::midi);
            pc.addTakeToRegionFolder(
                *midiTrack, fid, { "Take 3", {}, makeMidi(67), 1, 0.0, 4.0 }, ProjectController::TakeFolderKind::midi);

            auto makeArgs = [&](int tIdx, const juce::String& folderId, int takeIdx = -1) {
                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("trackIndex", tIdx);
                obj->setProperty("folderId", folderId);
                if (takeIdx >= 0)
                    obj->setProperty("takeIndex", takeIdx);
                return juce::var(obj.release());
            };

            const auto selRes = TakeController::applyCommand(session, "kantus.take.selectActive", makeArgs(trackIdx, fid, 0));
            const auto nextRes = TakeController::applyCommand(session, "kantus.take.next", makeArgs(trackIdx, fid));
            const auto afterNext = pc.getTakeFolder(*midiTrack, fid);
            const auto prevRes = TakeController::applyCommand(session, "kantus.take.previous", makeArgs(trackIdx, fid));
            const auto afterPrev = pc.getTakeFolder(*midiTrack, fid);

            const auto expOnRes = TakeController::applyCommand(session, "kantus.take.toggleExpand", makeArgs(trackIdx, fid));
            const bool expandedOn = pc.isTakeFolderExpanded(*midiTrack, fid);
            const auto expOffRes = TakeController::applyCommand(session, "kantus.take.toggleExpand", makeArgs(trackIdx, fid));
            const bool expandedOff = !pc.isTakeFolderExpanded(*midiTrack, fid);

            const auto flatRes = TakeController::applyCommand(session, "kantus.take.flatten", makeArgs(trackIdx, fid));
            const bool folderGone = pc.getTakeFolders(*midiTrack).empty();
            bool hasPermMidiClip = false;
            for (auto* c : midiTrack->getClips()) {
                if (auto* mc = dynamic_cast<te::MidiClip*>(c)) {
                    if (!static_cast<bool>(mc->state.getProperty("kantusTakeCompClip", false)))
                        hasPermMidiClip = true;
                }
            }

            const auto catalogIds = kantus::commands::coreCommandIds();
            bool registryHasAll = true;
            for (const auto& cmdId : TakeController::getCommandIds()) {
                if (std::find(catalogIds.begin(), catalogIds.end(), cmdId) == catalogIds.end()) {
                    registryHasAll = false;
                    break;
                }
            }
            const auto described = TakeController::describeCommands();
            const bool describedOk = described.isArray()
                                     && described.size() == TakeController::getCommandIds().size()
                                     && described.size() >= 8;

            ok = selRes.ok && selRes.activeTakeIndex == 0
                 && nextRes.ok && afterNext.has_value() && afterNext->activeTakeIndex == 1
                 && prevRes.ok && afterPrev.has_value() && afterPrev->activeTakeIndex == 0
                 && expOnRes.ok && expandedOn
                 && expOffRes.ok && expandedOff
                 && flatRes.ok && folderGone && hasPermMidiClip
                 && registryHasAll && describedOk;
        }
        check("Takes_SelectActiveTakeHeadlessCommand", ok);
    }

    // 30. Inspector_VolumeAndPanUpdateEngineAndUndo
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Inspector Control Test");
        bool ok = (track != nullptr);
        if (ok) {
            auto* trackVol = track->getVolumePlugin();
            auto masterVol = edit.getMasterVolumePlugin();
            ok = (trackVol != nullptr && masterVol != nullptr);
            if (ok) {
                NormaLookAndFeel laf;
                ChannelStripComponent strip(edit, host, pc, laf, false);
                strip.setTrack(track);
                ChannelStripComponent masterStrip(edit, host, pc, laf, true);

                const float origTrackVol = trackVol->getSliderPos();
                const float origTrackPan = trackVol->getPan();
                const float origMasterVol = masterVol->getSliderPos();
                const float origMasterPan = masterVol->getPan();

                edit.getUndoManager().clearUndoHistory();
                edit.getUndoManager().beginNewTransaction("Adjust Pan");
                pc.setTrackPan(*track, -0.65f);
                edit.getUndoManager().beginNewTransaction("Adjust Volume");
                pc.setTrackVolumeNormalized(*track, 0.35f);
                edit.getUndoManager().beginNewTransaction("Adjust Pan");
                pc.setMasterPan(0.55f);
                edit.getUndoManager().beginNewTransaction("Adjust Volume");
                pc.setMasterVolumeNormalized(0.45f);

                // Refreshing the ChannelStripComponent must preserve the new values cleanly.
                strip.refreshFromTrack();
                masterStrip.refreshFromTrack();

                const bool updatedOk = std::abs(trackVol->getPan() - (-0.65f)) < 1.0e-3f
                                       && std::abs(trackVol->getSliderPos() - 0.35f) < 1.0e-3f
                                       && std::abs(masterVol->getPan() - 0.55f) < 1.0e-3f
                                       && std::abs(masterVol->getSliderPos() - 0.45f) < 1.0e-3f;

                ok = updatedOk
                     && pc.undo() && std::abs(masterVol->getSliderPos() - origMasterVol) < 1.0e-3f
                     && pc.undo() && std::abs(masterVol->getPan() - origMasterPan) < 1.0e-3f
                     && pc.undo() && std::abs(trackVol->getSliderPos() - origTrackVol) < 1.0e-3f
                     && pc.undo() && std::abs(trackVol->getPan() - origTrackPan) < 1.0e-3f
                     && pc.redo() && std::abs(trackVol->getPan() - (-0.65f)) < 1.0e-3f
                     && pc.redo() && std::abs(trackVol->getSliderPos() - 0.35f) < 1.0e-3f
                     && pc.redo() && std::abs(masterVol->getPan() - 0.55f) < 1.0e-3f
                     && pc.redo() && std::abs(masterVol->getSliderPos() - 0.45f) < 1.0e-3f
                     && ! edit.getUndoManager().canRedo();
            }
        }
        check("Inspector_VolumeAndPanUpdateEngineAndUndo", ok);
    }

    // 31. Transport_StopPausesThenSecondStopRewindsToStart
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        auto& edit = session.getEdit();
        session.setPositionBeats(16.0);
        edit.getTransport().play(false);
        session.stop();

        const double pausedBeat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
        const bool firstStopPausedInPlace = !session.isPlaying() && pausedBeat > 8.0;

        session.stop();
        const double rewoundBeat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
        const bool secondStopWentToStart = !session.isPlaying() && rewoundBeat <= kBeatTol;

        check("Transport_StopPausesThenSecondStopRewindsToStart",
              firstStopPausedInPlace && secondStopWentToStart);
    }

    // 32. TempoLane_AddSignatureChangeAtSpecificBarPreservesBar1
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);
        const double bar4Beat = map.getBeatForBarNumber(4);
        const auto addRes = map.setSignatureAtBeat(bar4Beat, 5, 4);
        const auto sigBar1 = map.getSignatureAtBeat(0.0);
        const auto sigBar4 = map.getSignatureAtBeat(bar4Beat);
        const bool ok = addRes.ok
                        && sigBar1.numerator == 4 && sigBar1.denominator == 4
                        && sigBar4.numerator == 5 && sigBar4.denominator == 4
                        && tempoGrid::barNumberForBeat(edit.tempoSequence, bar4Beat + 1.0e-5) == 4;
        check("TempoLane_AddSignatureChangeAtSpecificBarPreservesBar1", ok);
    }

    testStoppedMidLap(session, check);
    testToolsOnTakes(session, check);

    // Leave session clean at the end of the suite.
    session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
    session.getEdit().getUndoManager().clearUndoHistory();
    session.getSessionSafety().setProjectFile({});
    session.getSessionSafety().markClean();
}

} // namespace kantus::tests
