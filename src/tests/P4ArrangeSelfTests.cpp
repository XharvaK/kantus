#include "tests/P4ArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/PerfUiCounters.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/RightPaneHost.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/PianoRollComponent.h"
#include "ui/views/StepSequencerView.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace kantus::tests {

namespace {

juce::Image renderComponent(juce::Component& component)
{
    juce::Image image(juce::Image::ARGB, std::max(1, component.getWidth()),
                      std::max(1, component.getHeight()), true);
    juce::Graphics g(image);
    component.paintEntireComponent(g, false);
    return image;
}

bool imagesEqualInRect(const juce::Image& a, const juce::Image& b, juce::Rectangle<int> area)
{
    if (! a.isValid() || ! b.isValid()
        || a.getWidth() != b.getWidth() || a.getHeight() != b.getHeight())
        return false;

    area = area.getIntersection({ 0, 0, a.getWidth(), a.getHeight() });
    if (area.isEmpty())
        return false;

    const juce::Image::BitmapData da(a, juce::Image::BitmapData::readOnly);
    const juce::Image::BitmapData db(b, juce::Image::BitmapData::readOnly);
    const auto rowBytes = static_cast<std::size_t>(area.getWidth())
                          * static_cast<std::size_t>(da.pixelStride);

    for (int y = area.getY(); y < area.getBottom(); ++y) {
        const auto* rowA = da.getLinePointer(y)
                           + static_cast<std::size_t>(area.getX()) * static_cast<std::size_t>(da.pixelStride);
        const auto* rowB = db.getLinePointer(y)
                           + static_cast<std::size_t>(area.getX()) * static_cast<std::size_t>(db.pixelStride);
        if (std::memcmp(rowA, rowB, rowBytes) != 0)
            return false;
    }

    return true;
}

juce::MouseEvent makeMouseEvent(juce::Component& target,
                                juce::Point<int> pos,
                                juce::Point<int> downPos,
                                juce::ModifierKeys mods = {})
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(), mods,
                            1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now,
                            downPos.toFloat(), now, 1, false);
}

te::MidiClip* addMidiClip(te::Edit& edit, te::AudioTrack& track,
                          double startBeat, double lengthBeats)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    auto clip = track.insertMIDIClip("P4 Clip", { start, end }, nullptr);

    if (clip == nullptr)
        return nullptr;

    clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    return clip.get();
}

bool writeTone(const juce::File& file)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate);

    juce::AudioBuffer<float> buffer(1, numSamples);
    buffer.clear();

    for (int i = 0; i < numSamples; ++i)
        buffer.setSample(0, i, static_cast<float>(
            0.20 * std::sin(2.0 * juce::MathConstants<double>::pi
                            * 220.0 * static_cast<double>(i) / kSampleRate)));

    file.deleteFile();
    auto stream = file.createOutputStream();
    if (stream == nullptr || ! stream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> output(std::move(stream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(output,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(kSampleRate)
                                          .withNumChannels(1)
                                          .withBitsPerSample(16));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

} // namespace

void runP4ArrangeSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check)
{
    // The shared session is scratch space between suites; earlier suites leave markers on it,
    // and the sections list in later suites expects a clean marker track.
    {
        auto& sharedEdit = session.getEdit();
        for (const auto& marker : MarkerController::getMarkers(sharedEdit))
            MarkerController::remove(sharedEdit, marker.markerId);
        sharedEdit.getUndoManager().clearUndoHistory();
        sharedEdit.getTransport().stop(false, true);
        sharedEdit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
    }

    // U-05: the arrange fills every pixel of its bounds, so it can composite as opaque.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);

        check("P4 U-05 the arrange view is opaque", view.isOpaque());
    }

    // U-24: the piano roll's playhead strip covers the CC and automation lanes.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        PianoRollComponent roll(*edit, laf);
        roll.setSize(1200, 700);
        roll.setProjectController(&controller);

        auto* track = controller.addMidiTrack("P4 piano");
        auto* clip = track != nullptr ? addMidiClip(*edit, *track, 0.0, 16.0) : nullptr;
        roll.setTargetClip(clip);
        roll.setCcLaneVisible(true);
        roll.setAutomationLaneVisible(true);

        const auto cc = roll.getCcLaneBoundsForTest();
        const auto automation = roll.getAutomationLaneBoundsForTest();
        auto& transport = edit->getTransport();
        transport.setPosition(te::TimePosition::fromSeconds(0.0));
        roll.runPlaybackTimerTickForTest();
        transport.setPosition(te::TimePosition::fromSeconds(0.5));
        roll.runPlaybackTimerTickForTest();

        const auto area = roll.getPlayheadRepaintAreaForTest();
        check("P4 U-24 piano roll playhead strip includes the CC and automation lanes",
              clip != nullptr && ! cc.isEmpty() && ! automation.isEmpty()
                  && area.intersects(cc) && area.intersects(automation));
    }

    // U3-01: a velocity drag previews every event but sends one command on mouse up.
    {
        NormaLookAndFeel laf;
        StepSequencerView view(laf);
        view.setSize(900, 520);

        PatternRegion::Pattern pattern;
        auto& step = pattern.rows[0].steps[3];
        step.enabled = true;
        step.velocity = 64;
        view.setPattern(pattern);

        int changedCalls = 0;
        int lastVelocity = 0;
        view.setStepChangedCallback([&](int, int, const PatternRegion::Step& next) {
            ++changedCalls;
            lastVelocity = next.velocity;
        });

        const auto cell = view.getStepBoundsForTest(0, 3);
        const auto down = cell.getCentre();
        const juce::ModifierKeys shift(juce::ModifierKeys::shiftModifier);
        view.mouseDown(makeMouseEvent(view, down, down, shift));

        for (int i = 1; i <= 50; ++i)
            view.mouseDrag(makeMouseEvent(view, down + juce::Point<int>(0, -i), down, shift));

        const auto up = down + juce::Point<int>(0, -50);
        view.mouseUp(makeMouseEvent(view, up, down, shift));

        const auto& result = view.getPattern().rows[0].steps[3];
        check("P4 U3-01 a 50-event velocity drag sends one step command on mouse up",
              ! cell.isEmpty() && changedCalls == 1 && lastVelocity == result.velocity
                  && result.enabled && result.velocity == 89
                  && view.getVelocityRepaintCountForTest() > 0
                  && view.getVelocityRepaintAreaForTest() == cell);
    }

    // U3-26: idle List Editors ticks skip the row rebuild behind a cheap guard.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        RightPaneHost host(*edit, controller, laf);
        host.setSize(360, 720);
        host.openPane(RightPaneHost::Pane::lists);

        auto* track = controller.addMidiTrack("P4 list");
        auto* clip = track != nullptr ? addMidiClip(*edit, *track, 0.0, 8.0) : nullptr;
        host.showListEventsForClip(clip != nullptr ? clip->itemID : te::EditItemID{});
        const int rowsBefore = host.getListEditorRowCountForTest();
        const int buildsBefore = host.getListBuildRowsCountForTest();

        for (int i = 0; i < 10; ++i)
            host.runListEditorTimerForTest();

        check("P4 U3-26 ten idle list ticks rebuild no rows",
              clip != nullptr && rowsBefore > 0
                  && host.getListBuildRowsCountForTest() == buildsBefore);
    }

    // U-01: the record timer repaints only the strip the take grew this tick.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& transport = edit->getTransport();
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);
        view.refreshFromEdit();
        view.setRecordRepaintStateForTest(true, 0.0);

        auto& counters = arrangeP4Counters();
        counters.reset();
        counters.enable();

        transport.setPosition(te::TimePosition::fromSeconds(0.0));
        view.runPlaybackTimerTickForTest(); // record start: one full repaint

        transport.setPosition(te::TimePosition::fromSeconds(1.0));
        view.runPlaybackTimerTickForTest();
        const auto first = view.getRecordStripRepaintAreaForTest();

        transport.setPosition(te::TimePosition::fromSeconds(1.1));
        view.runPlaybackTimerTickForTest();
        const auto second = view.getRecordStripRepaintAreaForTest();

        counters.disable();
        view.setRecordRepaintStateForTest(false, 0.0);

        check("P4 U-01 a record tick repaints only the new take strip, not the whole take",
              ! first.isEmpty() && ! second.isEmpty()
                  && first.getWidth() > 0 && second.getWidth() < first.getWidth() / 3
                  && counters.recordStripPaints >= 2);
    }

    // U2-13: take paints build one MidiList per unchanged sequence, not one per paint.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;

        auto* track = controller.addMidiTrack("P4 takes");
        te::MidiList notes;
        notes.addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0),
                      100, 0, nullptr);

        bool created = false;
        if (track != nullptr) {
            const auto folderId = controller.addTakeToRegionFolder(
                *track, {}, { "Take 1", {}, notes.state.createCopy(), 1, 0.0, 4.0 },
                ProjectController::TakeFolderKind::midi);
            controller.setTakeFolderExpanded(*track, folderId, true);
            created = folderId.isNotEmpty();
        }

        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);
        view.refreshFromEdit();

        auto& counters = arrangeP4Counters();
        counters.reset();
        counters.enable();
        renderComponent(view);
        renderComponent(view);
        counters.disable();

        check("P4 U2-13 two take-folder paints build one MidiList, not two per paint",
              created && counters.takeMidiListBuilds == 1
                  && counters.takeMidiListCacheHits > 0);
    }

    // U4-17: the Komites badge label and width are measured once per facts change, not per paint.
    {
        auto measurePaints = [&](bool player) {
            auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
            ProjectController controller(session.getEngine(), *edit);
            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(*edit, controller, laf);
            view.setSize(1280, 720);
            auto* track = controller.addAudioTrack(player ? "P4 player" : "P4 plain");
            if (player && track != nullptr)
                track->state.setProperty(komites::KomitesController::kPlayerProp, 1, nullptr);
            view.refreshFromEdit();
            renderComponent(view); // warm the text-fit cache

            auto& textCounters = perf_ui::textFitCounters();
            textCounters.reset();
            textCounters.enable();
            renderComponent(view);
            renderComponent(view);
            textCounters.disable();
            return textCounters.widthMeasurements;
        };

        const int plainMeasures = measurePaints(false);
        const int playerMeasures = measurePaints(true);

        // The counters also prove a facts change rebuilds the cache once, and paints do not.
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);
        auto* track = controller.addAudioTrack("P4 player cache");
        if (track != nullptr)
            track->state.setProperty(komites::KomitesController::kPlayerProp, 1, nullptr);
        view.refreshFromEdit();

        auto& counters = arrangeP4Counters();
        counters.reset();
        counters.enable();
        view.refreshKomitesFactsForTest();
        const int unchangedMeasures = counters.komitesBadgeWidthMeasures;

        te::MidiList notes;
        notes.addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0),
                      100, 0, nullptr);
        if (track != nullptr)
            controller.addTakeToRegionFolder(*track, {},
                                             { "Take 1", {}, notes.state.createCopy(), 1, 0.0, 4.0 },
                                             ProjectController::TakeFolderKind::midi);
        view.refreshFromEdit();
        const int changedMeasures = counters.komitesBadgeWidthMeasures;

        renderComponent(view);
        renderComponent(view);
        const int afterPaints = counters.komitesBadgeWidthMeasures;
        counters.disable();

        check("P4 U4-17 header paints measure the Komites badge the same as a plain track",
              track != nullptr && playerMeasures <= plainMeasures + 2
                  && unchangedMeasures == 0 && changedMeasures > 0
                  && afterPaints == changedMeasures);
    }

    // U4-18: a capturing pass reuses its gradient, font and take label across paints.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);

        auto* track = controller.addAudioTrack("P4 pass");
        if (track != nullptr)
            track->state.setProperty(komites::KomitesController::kPlayerProp, 1, nullptr);
        view.refreshFromEdit();
        if (track != nullptr)
            view.setKomitesCapturingPassForTest(*track, true, 0.0, 2);

        const auto lane = view.getTrackLaneBounds(0);
        juce::Image image(juce::Image::ARGB, 1280, 720, true);
        juce::Graphics g(image);

        auto& counters = arrangeP4Counters();
        counters.reset();
        counters.enable();
        view.paintKomitesCapturingPassForTest(g, *track, lane, 0.0, 1.0);
        view.paintKomitesCapturingPassForTest(g, *track, lane, 0.0, 1.0);
        counters.disable();

        check("P4 U4-18 two pass paints build one gradient, one font and one label",
              track != nullptr && ! lane.isEmpty()
                  && counters.passGradientBuilds == 1 && counters.passFontBuilds == 1
                  && counters.passLabelBuilds == 1);
    }

    // U4-19: the live record header path and label are built once, then reused.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);

        auto* track = controller.addAudioTrack("P4 rec");
        view.refreshFromEdit();

        const auto lane = view.getTrackLaneBounds(0);
        juce::Image first(juce::Image::ARGB, 1280, 720, true);
        juce::Image second(juce::Image::ARGB, 1280, 720, true);

        auto& counters = arrangeP4Counters();
        counters.reset();
        counters.enable();
        {
            juce::Graphics g(first);
            view.paintLiveRecordingClipForTest(g, *track, lane, 0.0, 2.0);
        }
        {
            juce::Graphics g(second);
            view.paintLiveRecordingClipForTest(g, *track, lane, 0.0, 2.0);
        }
        counters.disable();

        const bool same = imagesEqualInRect(first, second, lane.expanded(4));

        if (track != nullptr)
            track->setName("P4 rec renamed");

        counters.reset();
        counters.enable();
        {
            juce::Graphics g(second);
            view.paintLiveRecordingClipForTest(g, *track, lane, 0.0, 2.0);
        }
        const int labelBuildsAfterRename = counters.recordLabelBuilds;
        counters.disable();

        check("P4 U4-19 the record header path and label build once and rebuild on rename",
              track != nullptr && ! lane.isEmpty() && same
                  && counters.recordHeaderPathBuilds == 0 && labelBuildsAfterRename == 1);
    }

    // U-06/U2-04: a trim drag writes at most every 66 ms plus once on mouse up, one undo step.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);

        auto* track = controller.addMidiTrack("P4 trim");
        auto* clip = track != nullptr ? addMidiClip(*edit, *track, 2.0, 8.0) : nullptr;
        view.refreshFromEdit();

        const int trackIndex = track != nullptr ? te::getAudioTracks(*edit).indexOf(track) : -1;
        const auto clipRect = (clip != nullptr && trackIndex >= 0)
                                  ? view.getClipBoundsInCanvas(*clip, trackIndex)
                                  : juce::Rectangle<int>{};
        const auto clipId = clip != nullptr ? clip->itemID : te::EditItemID{};
        int writes = 0;
        int undoSteps = 0;
        double startAfterUndo = -1.0;
        juce::String undoDescription;

        if (! clipRect.isEmpty()) {
            const juce::Point<int> down(clipRect.getX() + 1, clipRect.getY() + clipRect.getHeight() * 3 / 4);
            view.mouseDown(makeMouseEvent(view, down, down));

            auto& counters = perf_ui::arrangeCounters();
            counters.reset();
            counters.enable();

            constexpr int kMoves = 50;
            for (int i = 1; i <= kMoves; ++i)
                view.mouseDrag(makeMouseEvent(view, down + juce::Point<int>(i, 0), down));

            const auto finalPos = down + juce::Point<int>(kMoves, 0);
            view.mouseUp(makeMouseEvent(view, finalPos, down));

            writes = counters.dragModelWrites;
            undoSteps = counters.dragUndoSteps;
            counters.disable();
            undoDescription = edit->getUndoManager().getUndoDescription();

            edit->getUndoManager().undo();
            if (auto* restored = te::findClipForID(*edit, clipId))
                startAfterUndo = restored->getStartBeat().inBeats();
        }

        check("P4 U-06 a 50-event trim drag writes at most 3 times, one undo step",
              clipId.isValid() && ! clipRect.isEmpty() && undoSteps == 1
                  && undoDescription == "Trim Region Start"
                  && writes > 0 && writes <= 3
                  && std::abs(startAfterUndo - 2.0) < 1.0e-4);
    }

    // U-06/U2-04: the same throttle covers a fade drag on an audio clip.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);

        auto* track = controller.addAudioTrack("P4 fade");
        const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusP4Fade_" + juce::String(juce::Time::currentTimeMillis()));
        dir.createDirectory();
        const auto file = dir.getChildFile("tone.wav");
        const bool toneOk = writeTone(file);

        te::WaveAudioClip* clip = nullptr;
        if (track != nullptr && toneOk) {
            auto inserted = track->insertWaveClip(
                "P4 Fade Clip", file,
                te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(4.0) }, {} },
                false);
            clip = inserted.get();
        }
        view.refreshFromEdit();

        const int trackIndex = track != nullptr ? te::getAudioTracks(*edit).indexOf(track) : -1;
        const auto clipRect = (clip != nullptr && trackIndex >= 0)
                                  ? view.getClipBoundsInCanvas(*clip, trackIndex)
                                  : juce::Rectangle<int>{};
        int writes = 0;
        int undoSteps = 0;
        double fadeAfterUndo = -1.0;
        juce::String undoDescription;

        if (! clipRect.isEmpty()) {
            const juce::Point<int> down(clipRect.getX() + 1,
                                        clipRect.getY() + clipRect.getHeight() / 4);
            view.mouseDown(makeMouseEvent(view, down, down));

            auto& counters = perf_ui::arrangeCounters();
            counters.reset();
            counters.enable();

            constexpr int kMoves = 50;
            for (int i = 1; i <= kMoves; ++i)
                view.mouseDrag(makeMouseEvent(view, down + juce::Point<int>(i, 0), down));

            const auto finalPos = down + juce::Point<int>(kMoves, 0);
            view.mouseUp(makeMouseEvent(view, finalPos, down));

            writes = counters.dragModelWrites;
            undoSteps = counters.dragUndoSteps;
            counters.disable();
            undoDescription = edit->getUndoManager().getUndoDescription();

            edit->getUndoManager().undo();
            if (auto* restored = dynamic_cast<te::WaveAudioClip*>(te::findClipForID(*edit, clip->itemID)))
                fadeAfterUndo = restored->getFadeIn().inSeconds();
        }

        check("P4 U-06 a 50-event fade drag writes at most 3 times, one undo step",
              clip != nullptr && undoSteps == 1 && undoDescription == "Adjust Fade In"
                  && writes > 0 && writes <= 3 && std::abs(fadeAfterUndo) < 1.0e-4);

        file.deleteFile();
        dir.deleteRecursively();
    }
}

} // namespace kantus::tests
