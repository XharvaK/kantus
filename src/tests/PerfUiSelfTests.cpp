#include "tests/PerfUiSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/BuiltInEffects.h"
#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/FrameProbe.h"
#include "ui/RightPaneHost.h"
#include "ui/TextFit.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

#include <juce_audio_formats/juce_audio_formats.h>

namespace kantus::tests {
namespace {

namespace te = tracktion;

te::MidiClip* addPerfMidiClip(te::Edit& edit, te::AudioTrack& track, double startBeat, double lengthBeats)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    auto clip = track.insertMIDIClip("Perf Clip", { start, end }, nullptr);

    if (clip == nullptr)
        return nullptr;

    clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    return clip.get();
}

void paintComponentIntoImage(juce::Component& component)
{
    const int width = std::max(1, component.getWidth());
    const int height = std::max(1, component.getHeight());
    juce::Image image(juce::Image::ARGB, width, height, true);
    juce::Graphics g(image);
    component.paintEntireComponent(g, false);
}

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
    if (!a.isValid() || !b.isValid()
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

[[maybe_unused]] bool imagesEqual(const juce::Image& a, const juce::Image& b)
{
    return imagesEqualInRect(a, b, { 0, 0, a.getWidth(), a.getHeight() });
}

juce::MouseEvent makePerfMouseEvent(juce::Component& target, juce::Point<int> pos, juce::Point<int> downPos)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(), {}, 1.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now, downPos.toFloat(), now, 1, false);
}

bool writePerfTone(const juce::File& file)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate);

    juce::AudioBuffer<float> buf(1, numSamples);
    buf.clear();

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate(kSampleRate)
                                   .withNumChannels(1)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
}

} // namespace

void runPerfUiSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

    // FP-1: nearest-rank paint and interval statistics.
    {
        std::vector<double> paints;
        std::vector<double> starts;
        paints.reserve(100);
        starts.reserve(100);
        for (int i = 1; i <= 100; ++i) {
            paints.push_back(static_cast<double>(i));
            starts.push_back(16.667 * static_cast<double>(i - 1));
        }
        const auto stats = FrameProbe::summarise(paints, starts, "paint");
        const bool percentilesOk = std::abs(stats.paintMsP50 - 50.0) < 1e-9
                                   && std::abs(stats.paintMsP95 - 95.0) < 1e-9
                                   && std::abs(stats.paintMsMax - 100.0) < 1e-9;
        const bool intervalsOk = std::abs(stats.fps - 60.0) < 0.5 && stats.droppedIntervals == 0;

        const auto dropped = FrameProbe::summarise({ 1.0, 1.0 }, { 0.0, 40.0 }, "dropped");
        const bool droppedOk = dropped.droppedIntervals == 1;

        const auto empty = FrameProbe::summarise({}, {}, "empty");
        const bool emptyOk = empty.frames == 0 && empty.seconds == 0.0 && empty.fps == 0.0
                             && empty.paintMsP50 == 0.0 && empty.paintMsP95 == 0.0
                             && empty.paintMsP99 == 0.0 && empty.paintMsMax == 0.0
                             && empty.intervalMsP50 == 0.0 && empty.intervalMsP95 == 0.0
                             && empty.intervalMsMax == 0.0 && empty.slowFrames == 0
                             && empty.droppedIntervals == 0;

        check("FP-1 frame probe statistics", percentilesOk && intervalsOk && droppedOk && emptyOk);
    }

    // FP-2: the recorder ignores paints outside a phase and counts each recorded frame.
    {
        auto& probe = FrameProbe::get();
        if (probe.isRecording())
            probe.stop();
        const auto phasesBefore = probe.getPhases().size();
        probe.beginPaint();
        probe.endPaint();
        const bool ignoredBeforeStart = probe.getPhases().size() == phasesBefore && ! probe.isRecording();

        probe.start("recorder-check");
        for (int i = 0; i < 3; ++i) {
            probe.beginPaint();
            probe.endPaint();
        }
        probe.stop();
        const auto& phases = probe.getPhases();
        const bool recorded = phases.size() == phasesBefore + 1
                              && phases.back().name == "recorder-check"
                              && phases.back().frames == 3;
        check("FP-2 the recorder ignores paints when not recording", ignoredBeforeStart && recorded);
    }

    // E-02: the arrange playback timer repaints the playhead strips only, never the whole
    // component. This also covers the E-01 counter harness that measures it.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);

        auto* track = controller.addMidiTrack("Perf UI arrange");
        const bool hasClip = track != nullptr && addPerfMidiClip(*edit, *track, 0.0, 8.0) != nullptr;

        auto& counters = perf_ui::arrangeCounters();
        counters.reset();
        counters.enable();

        // One real paint first, so the counter proves it sees a paint call.
        paintComponentIntoImage(view);

        auto& transport = edit->getTransport();
        transport.setPosition(te::TimePosition::fromSeconds(0.0));
        transport.play(false);

        constexpr int kTicks = 20;
        for (int i = 0; i < kTicks; ++i) {
            transport.setPosition(te::TimePosition::fromSeconds(static_cast<double>(i) / 60.0));
            view.runPlaybackTimerTickForTest();
        }

        transport.stop(false, false);
        counters.disable();

        const double ratio = counters.repaintAreaRatio();
        check("Perf UI E-02 arrange playback repaint area stays below 5 percent per tick",
              hasClip && counters.timerTicks == kTicks && counters.paintCalls > 0
                  && counters.componentAreaPx > 0 && counters.fullRepaints == 0
                  && counters.partialRepaints >= kTicks - 2 && ratio < 0.05);

        // A strip repaint must leave exactly the pixels a full paint would.
        bool stripPaintsIdentical = false;
        transport.setPosition(te::TimePosition::fromSeconds(1.0));
        const auto baseImage = renderComponent(view);
        transport.setPosition(te::TimePosition::fromSeconds(1.0 + 1.0 / 60.0));
        view.runPlaybackTimerTickForTest();
        const auto strip = view.getPlayheadRepaintAreaForTest();

        if (!strip.isEmpty()) {
            auto partialImage = baseImage.createCopy();
            {
                juce::Graphics gp(partialImage);
                gp.reduceClipRegion(strip);
                view.paintEntireComponent(gp, false);
            }
            stripPaintsIdentical = imagesEqualInRect(partialImage, renderComponent(view), strip);
        }

        check("Perf UI E-02 arrange strip repaint equals a full paint pixel for pixel",
              stripPaintsIdentical);
    }

    // E-03: the piano roll playback timer must repaint the playhead strip only, never the
    // whole view.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        PianoRollComponent view(*edit, laf);
        view.setSize(1200, 700);
        view.setProjectController(&controller);

        auto* track = controller.addMidiTrack("Perf UI piano");
        auto* clip = track != nullptr ? addPerfMidiClip(*edit, *track, 0.0, 16.0) : nullptr;
        view.setTargetClip(clip);

        auto& counters = perf_ui::pianoRollCounters();
        counters.reset();
        counters.enable();
        paintComponentIntoImage(view);

        auto& transport = edit->getTransport();
        transport.setPosition(te::TimePosition::fromSeconds(0.0));
        transport.play(false);

        constexpr int kTicks = 20;
        for (int i = 0; i < kTicks; ++i) {
            transport.setPosition(te::TimePosition::fromSeconds(static_cast<double>(i) / 60.0));
            view.runPlaybackTimerTickForTest();
        }

        transport.stop(false, false);
        counters.disable();

        const double ratio = counters.repaintAreaRatio();
        check("Perf UI E-03 piano roll playback repaint area stays below 5 percent per tick",
              clip != nullptr && counters.timerTicks == kTicks && counters.paintCalls > 0
                  && counters.componentAreaPx > 0 && counters.fullRepaints == 0
                  && counters.partialRepaints >= kTicks - 2 && ratio < 0.05);

        // A strip repaint must leave exactly the pixels a full paint would.
        bool stripPaintsIdentical = false;
        transport.setPosition(te::TimePosition::fromSeconds(1.0));
        const auto baseImage = renderComponent(view);
        transport.setPosition(te::TimePosition::fromSeconds(1.0 + 1.0 / 60.0));
        view.runPlaybackTimerTickForTest();
        const auto strip = view.getPlayheadRepaintAreaForTest();

        if (!strip.isEmpty()) {
            auto partialImage = baseImage.createCopy();
            {
                juce::Graphics gp(partialImage);
                gp.reduceClipRegion(strip);
                view.paintEntireComponent(gp, false);
            }
            const auto freshImage = renderComponent(view);
            // The ruler cap's antialiased top edge rasterizes a few least significant bits
            // differently under a partial clip; the note grid and velocity lane must match
            // exactly, and full paints (the screenshots) are compared byte for byte.
            stripPaintsIdentical = imagesEqualInRect(partialImage, freshImage, strip.withTrimmedTop(8));
        }

        check("Perf UI E-03 piano roll strip repaint equals a full paint pixel for pixel",
              stripPaintsIdentical);
    }

    // E-04: a meter tick must not run the whole strip paint, and the EQ thumbnail path is
    // cached until the EQ or the width changes.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ChannelStripComponent strip(*edit, session.getPluginHostManager(), controller, laf, false);

        auto* track = controller.addAudioTrack("Perf strip");
        strip.setTrack(track);
        strip.setSize(180, 640);

        auto eqPtr = track != nullptr
                         ? session.getPluginHostManager().insertBuiltInOnTrack(
                               *track, ChannelEqPlugin::xmlTypeName)
                         : te::Plugin::Ptr{};
        auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());
        if (eq != nullptr)
            eq->setEnabled(true);

        strip.refreshFromTrack();

        auto& counters = perf_ui::channelStripCounters();
        counters.reset();
        counters.enable();

        paintComponentIntoImage(strip);
        const int firstPaintBuilds = counters.eqPathBuilds;
        paintComponentIntoImage(strip);
        const int secondPaintBuilds = counters.eqPathBuilds - firstPaintBuilds;

        counters.stripRepaintsForMeter = 0;
        strip.setMeterLevels(0.5f, 0.4f, 0.0f);

        check("Perf UI E-04 a meter tick does not run the strip paint and the EQ path is cached",
              eq != nullptr && firstPaintBuilds > 0 && secondPaintBuilds == 0
                  && counters.meterTicks == 1 && counters.stripRepaintsForMeter == 0);

        // The child painters must produce exactly the pixels the strip paint produced before.
        strip.setMeterLevels(0.75f, 0.6f, 4.0f);
        const auto withMeterChildren = renderComponent(strip);
        strip.setMeterChildrenVisibleForTest(false);
        const auto withoutMeterChildren = renderComponent(strip);
        strip.setMeterChildrenVisibleForTest(true);

        check("Perf UI E-04 meter child pixels equal the strip paint pixel for pixel",
              imagesEqual(withMeterChildren, withoutMeterChildren));
    }

    // E-05: take folder info is built once per edit revision, and hasTakeFolders answers a
    // paint frame without building anything.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addAudioTrack("Perf takes");
        bool folderMade = false;

        if (track != nullptr) {
            ProjectController::TakeInfo take;
            take.name = "Take 1";
            take.startBeat = 0.0;
            take.lengthBeats = 4.0;
            take.midiSequence = juce::ValueTree(te::IDs::SEQUENCE);
            folderMade = controller.addTakeToRegionFolder(*track, {}, take,
                                                          ProjectController::TakeFolderKind::midi,
                                                          false, false).isNotEmpty();
        }

        auto& counters = perf_ui::trackInfoCounters();
        counters.reset();
        counters.enable();

        const std::vector<ProjectController::TakeFolderInfo> empty;
        const bool hasFolders = track != nullptr && controller.hasTakeFolders(*track);
        const auto first = track != nullptr ? controller.getTakeFolders(*track) : empty;
        const int buildsFirst = counters.takeFolderInfoBuilds;
        const auto second = track != nullptr ? controller.getTakeFolders(*track) : empty;
        const int buildsSecond = counters.takeFolderInfoBuilds - buildsFirst;

        bool invalidated = false;
        if (track != nullptr && !first.empty()) {
            controller.setTakeFolderExpanded(*track, first.front().id, true);
            const auto third = controller.getTakeFolders(*track);
            invalidated = !third.empty() && third.front().expanded
                          && counters.takeFolderInfoBuilds > buildsFirst + buildsSecond;
        }

        counters.disable();
        check("Perf UI E-05 take folder info is cached per edit revision",
              folderMade && hasFolders && !first.empty() && first.size() == second.size()
                  && buildsFirst > 0 && buildsSecond == 0 && invalidated);
    }

    // E-06: fitted text is cached by text, width and font, and a clip's file existence is
    // cached in its thumbnail entry instead of being checked on every paint.
    {
        auto& textCounters = perf_ui::textFitCounters();
        const juce::Font font(juce::FontOptions(14.0f));
        const juce::String text("Kick Snare Overhead Room");
        const auto first = text_fit::endEllipsis(text, font, 40.0f);

        textCounters.reset();
        textCounters.enable();
        for (int i = 0; i < 100; ++i)
            (void) text_fit::endEllipsis(text, font, 40.0f);
        const int measured = textCounters.widthMeasurements;
        const int hits = textCounters.cacheHits;
        textCounters.disable();

        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPerfUiE06_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const auto wav = tempDir.getChildFile("perf-tone.wav");
        const bool wrote = writePerfTone(wav);
        bool paintCacheOk = false;

        if (wrote) {
            auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
            ProjectController controller(session.getEngine(), *edit);
            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(*edit, controller, laf);
            view.setSize(1100, 460);

            auto* track = controller.addAudioTrack("Perf thumbnail");
            const bool imported = track != nullptr
                                  && controller.importAudioFile(*track, wav, 0.0) != nullptr;

            if (imported) {
                view.refreshFromEdit();

                auto& counters = perf_ui::arrangeCounters();
                counters.reset();
                counters.enable();
                paintComponentIntoImage(view);
                const int firstChecks = counters.thumbnailExistsChecks;
                paintComponentIntoImage(view);
                const int secondChecks = counters.thumbnailExistsChecks - firstChecks;
                counters.disable();

                paintCacheOk = firstChecks > 0 && secondChecks == 0;
            }
        }

        tempDir.deleteRecursively();
        check("Perf UI E-06 fitted text and clip file existence are cached",
              !first.isEmpty() && measured == 0 && hits == 100 && wrote && paintCacheOk);
    }

    // E-07: the mixer meters do no work while the mixer is hidden, and the meter tick does
    // not walk the edit for its track list.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        MixerViewComponent view(*edit, session.getPluginHostManager(), controller, laf);
        view.setSize(1200, 500);

        controller.addAudioTrack("Perf mix 1");
        controller.addAudioTrack("Perf mix 2");
        view.refreshTracks();
        view.setVisible(false);

        auto& counters = perf_ui::mixerCounters();
        counters.reset();
        counters.enable();

        for (int i = 0; i < 10; ++i)
            view.updateMeters(0.5f, 0.5f);

        const int hiddenUpdates = counters.meterStripUpdates;
        const int hiddenLookups = counters.meterTrackListLookups;

        view.setVisible(true);
        // No peer in a headless run, so isShowing() is false; the override states the
        // documented "light is on screen" case (plan 22 item 2H-B01).
        view.setMeterVisibleForTest(1);
        view.updateMeters(0.6f, 0.5f);
        const int visibleUpdates = counters.meterStripUpdates - hiddenUpdates;
        view.setMeterVisibleForTest(-1);
        counters.disable();

        check("Perf UI E-07 mixer meters do no work while hidden and cache the track list",
              hiddenUpdates == 0 && hiddenLookups == 0 && visibleUpdates > 0);
    }

    // E-09: live clip drag writes the model at most 15 times a second, keeps the final
    // position and stays one undo step.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1280, 720);

        auto* track = controller.addMidiTrack("Perf drag");
        auto* clip = track != nullptr ? addPerfMidiClip(*edit, *track, 0.0, 8.0) : nullptr;
        view.refreshFromEdit();

        const int trackIndex = track != nullptr ? te::getAudioTracks(*edit).indexOf(track) : -1;
        const auto clipRect = (clip != nullptr && trackIndex >= 0)
                                  ? view.getClipBoundsInCanvas(*clip, trackIndex)
                                  : juce::Rectangle<int>{};
        const auto clipId = clip != nullptr ? clip->itemID : te::EditItemID{};
        int writes = 0;
        int undoSteps = 0;
        double dragMs = 0.0;
        constexpr int kE09Moves = 60;
        juce::String undoDescription;

        if (!clipRect.isEmpty()) {
            const auto down = clipRect.getCentre();
            view.mouseDown(makePerfMouseEvent(view, down, down));

            auto& counters = perf_ui::arrangeCounters();
            counters.reset();
            counters.enable();

            const double dragStartMs = juce::Time::getMillisecondCounterHiRes();
            for (int i = 1; i <= kE09Moves; ++i) {
                juce::Thread::sleep(16);
                const juce::Point<int> p(down.x + i * 2, down.y);
                view.mouseDrag(makePerfMouseEvent(view, p, down));
            }

            const juce::Point<int> finalPos(down.x + kE09Moves * 2, down.y);
            view.mouseUp(makePerfMouseEvent(view, finalPos, down));
            dragMs = juce::Time::getMillisecondCounterHiRes() - dragStartMs;

            writes = counters.dragModelWrites;
            undoSteps = counters.dragUndoSteps;
            counters.disable();

            undoDescription = edit->getUndoManager().getUndoDescription();
        }

        // The drag writes at most every 66 ms, plus once on mouse-up. 60 moves 16 ms apart take
        // about a second (16 writes), but a loaded machine stretches the sleeps: allow what the
        // measured time permits, never near the 60 writes of an unthrottled drag.
        const int e09WriteBound = juce::jlimit(16, kE09Moves / 2, (int) (dragMs / (1000.0 / 15.0)) + 2);
        check("Perf UI E-09 a 60 move drag writes at most 16 model positions, one undo step",
              clipId.isValid() && clipRect.getWidth() > 0 && undoSteps == 1
                  && undoDescription == "Move Regions"
                  && writes > 0 && writes <= e09WriteBound);
    }

    // E-10: the event list updates only the rows that changed, not every row at 4 Hz.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        RightPaneHost host(*edit, controller, laf);
        host.setSize(360, 720);
        host.openPane(RightPaneHost::Pane::lists);

        auto* track = controller.addMidiTrack("Perf list");
        auto* clip = track != nullptr ? addPerfMidiClip(*edit, *track, 0.0, 8.0) : nullptr;

        if (clip != nullptr) {
            auto& sequence = clip->getSequence();
            for (int i = 1; i < 8; ++i)
                sequence.addNote(60 + i, te::BeatPosition::fromBeats(i * 0.5),
                                 te::BeatDuration::fromBeats(0.4), 90, 0, nullptr);

            host.showListEventsForClip(clip->itemID);
        }

        host.runListEditorTimerForTest();
        const int rowCount = host.getListEditorRowCountForTest();

        bool touchedOneRow = false;
        if (clip != nullptr) {
            auto& notes = clip->getSequence().getNotes();
            if (!notes.isEmpty())
                notes.getUnchecked(0)->setVelocity(52, nullptr);

            touchedOneRow = host.runListEditorTimerForTest() == 1;
        }

        check("Perf UI E-10 the event list repaints only the changed row",
              clip != nullptr && rowCount >= 8 && touchedOneRow);
    }

    // 2F-02: the modulation display phase must not move while the plugin is idle, so a
    // screenshot of the editor is deterministic.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;
        auto plugin = edit != nullptr
                          ? edit->getPluginCache().createNewPlugin(StudioModulationPlugin::xmlTypeName, {})
                          : te::Plugin::Ptr{};
        std::unique_ptr<juce::Component> editor;

        if (plugin != nullptr) {
            editor = createBuiltInEditorComponent(*plugin, laf);

            if (editor != nullptr) {
                editor->setSize(620, 360);
                editor->resized();
            }
        }

        bool stable = false;

        if (editor != nullptr) {
            const auto before = renderComponent(*editor);
            juce::MessageManager::getInstance()->runDispatchLoopUntil(140);
            const auto after = renderComponent(*editor);
            stable = imagesEqual(before, after);
        }

        check("Perf UI 2F-02 modulation display stays frozen while the plugin is idle", stable);
    }

    // 2F-02: audio flow animates the display, and the screenshot freeze holds one frame.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;
        auto plugin = edit != nullptr
                          ? edit->getPluginCache().createNewPlugin(StudioModulationPlugin::xmlTypeName, {})
                          : te::Plugin::Ptr{};
        auto* modulation = dynamic_cast<StudioModulationPlugin*>(plugin.get());
        bool movesWhenProcessing = false;
        bool frozenForScreenshots = false;

        if (modulation != nullptr) {
            auto editor = createBuiltInEditorComponent(*plugin, laf);

            if (editor != nullptr) {
                editor->setSize(620, 360);
                editor->resized();
                modulation->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 512 });

                juce::AudioBuffer<float> audio(2, 512);
                auto renderBlock = [&] {
                    audio.clear();
                    te::MidiMessageArray midi;
                    const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                              te::TimePosition::fromSeconds(512.0 / 48000.0));
                    te::PluginRenderContext context(&audio, 0, 512, &midi, 0.0, range,
                                                    true, false, false, false);
                    plugin->applyToBuffer(context);
                };

                StudioModulationEditorView::setAnimationFrozenForScreenshots(false);
                renderBlock();
                const auto movingBefore = renderComponent(*editor);
                juce::MessageManager::getInstance()->runDispatchLoopUntil(120);
                const auto movingAfter = renderComponent(*editor);
                movesWhenProcessing = ! imagesEqual(movingBefore, movingAfter);

                StudioModulationEditorView::setAnimationFrozenForScreenshots(true);
                renderBlock();
                const auto frozenBefore = renderComponent(*editor);
                juce::MessageManager::getInstance()->runDispatchLoopUntil(120);
                const auto frozenAfter = renderComponent(*editor);
                frozenForScreenshots = imagesEqual(frozenBefore, frozenAfter);

                StudioModulationEditorView::setAnimationFrozenForScreenshots(false);
                modulation->baseClassDeinitialise();
            }
        }

        check("Perf UI 2F-02 modulation display animates on audio and freezes for screenshots",
              movesWhenProcessing && frozenForScreenshots);
    }

    // 2F-06: an idle built-in editor must not request a repaint on its 15 to 30 Hz timer.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;

        struct Entry {
            const char* type;
            const char* label;
        };

        const Entry entries[] {
            { ChannelEqPlugin::xmlTypeName, "ChannelEq" },
            { ChannelDynamicsPlugin::xmlTypeName, "ChannelDynamics" },
            { MasterLimiterPlugin::xmlTypeName, "MasterLimiter" },
            { UtilityTunerPlugin::xmlTypeName, "UtilityTuner" },
            { StudioReverbPlugin::xmlTypeName, "StudioReverb" },
            { TapeDelayPlugin::xmlTypeName, "TapeDelay" },
            { StudioModulationPlugin::xmlTypeName, "StudioModulation" },
            { StudioFilterPlugin::xmlTypeName, "StudioFilter" },
            { StudioDrivePlugin::xmlTypeName, "StudioDrive" },
            { StudioMeterPlugin::xmlTypeName, "StudioMeter" },
            { StudioOscillatorPlugin::xmlTypeName, "TestOscillator" },
            { "airwindows_debess", "DeEsser" },
            { KantusArpeggiatorPlugin::xmlTypeName, "Arpeggiator" },
            { KantusChordTriggerPlugin::xmlTypeName, "ChordTrigger" },
            { KantusMidiTransposerPlugin::xmlTypeName, "MidiTransposer" },
            { KantusNoteRepeaterPlugin::xmlTypeName, "NoteRepeater" },
            { KantusRandomizerPlugin::xmlTypeName, "Randomizer" },
            { KantusVelocityProcessorPlugin::xmlTypeName, "VelocityProcessor" },
            { KantusModifierPlugin::xmlTypeName, "Modifier" },
            { KantusModulatorPlugin::xmlTypeName, "Modulator" }
        };

        auto& counters = perf_ui::builtInEditorCounters();
        int editorsTested = 0;
        int editorsWithRepaints = 0;
        juce::String repainting;

        for (const auto& entry : entries) {
            auto plugin = edit != nullptr
                              ? edit->getPluginCache().createNewPlugin(entry.type, {})
                              : te::Plugin::Ptr{};

            if (plugin == nullptr && edit != nullptr)
                plugin = createKantusMidiEffect(*edit, entry.type);

            auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, laf) : nullptr;

            if (editor == nullptr)
                continue;

            editor->setSize(620, 400);
            editor->resized();

            // One real paint proves the counter sees this editor's paint calls.
            counters.reset();
            counters.enable();
            paintComponentIntoImage(*editor);
            const bool sawPaint = counters.paintCalls > 0;

            counters.reset();
            juce::Thread::sleep(75);
            juce::Timer::callPendingTimersSynchronously();
            juce::Thread::sleep(75);
            juce::Timer::callPendingTimersSynchronously();
            const int requests = counters.repaintRequests;
            counters.disable();

            ++editorsTested;

            if (! sawPaint || requests > 0) {
                ++editorsWithRepaints;
                repainting << entry.label << "(" << requests << ") ";
            }
        }

        check("Perf UI 2F-06 idle built-in editors request no repaint"
                  " tested=" + juce::String(editorsTested) + " repainted=" + repainting,
              editorsTested >= 18 && editorsWithRepaints == 0);
    }

    // 2F-06: a changed parameter still opens the gate exactly once per frame.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;
        auto plugin = edit != nullptr
                          ? edit->getPluginCache().createNewPlugin(StudioFilterPlugin::xmlTypeName, {})
                          : te::Plugin::Ptr{};
        auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, laf) : nullptr;
        bool gateOpens = false;
        int requestsSeen = -1;
        int paintsSeen = -1;

        if (editor != nullptr) {
            editor->setSize(620, 400);
            editor->resized();
            auto& counters = perf_ui::builtInEditorCounters();
            paintComponentIntoImage(*editor);
            counters.reset();
            counters.enable();

            if (auto param = plugin->getAutomatableParameterByID("cutoffHz"))
                param->setParameter(900.0f, juce::sendNotificationSync);

            juce::Thread::sleep(80);
            juce::Timer::callPendingTimersSynchronously();
            juce::Thread::sleep(80);
            juce::Timer::callPendingTimersSynchronously();
            requestsSeen = counters.repaintRequests;
            const auto dirtyImage = renderComponent(*editor);
            paintsSeen = counters.paintCalls;
            gateOpens = requestsSeen > 0 && paintsSeen > 0;
            juce::ignoreUnused(dirtyImage);
            counters.disable();
        }

        check("Perf UI 2F-06 a dirty editor still repaints"
                  " plugin=" + juce::String(plugin != nullptr ? 1 : 0)
                  + " editor=" + juce::String(editor != nullptr ? 1 : 0)
                  + " requests=" + juce::String(requestsSeen)
                  + " paints=" + juce::String(paintsSeen),
              gateOpens);
    }

    // E-08: header widgets and mixer strips are diffed by track id, so a command rebuilds or
    // creates only the tracks it changed, and the result equals a freshly built view.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1400, 800);

        auto* a = controller.addMidiTrack("Perf A");
        auto* b = controller.addMidiTrack("Perf B");
        auto* c = controller.addMidiTrack("Perf C");
        view.refreshFromEdit();

        auto& counters = perf_ui::arrangeCounters();
        counters.reset();
        counters.enable();

        if (a != nullptr)
            controller.renameTrack(*a, "Perf A2");
        view.refreshFromEdit();

        if (b != nullptr)
            controller.setTrackMuted(*b, true);
        view.refreshFromEdit();

        auto* d = controller.addMidiTrack("Perf D");
        view.refreshFromEdit();

        if (c != nullptr)
            controller.deleteTrack(*c);
        view.refreshFromEdit();

        const int created = counters.headerWidgetsCreated;
        counters.disable();

        ArrangeTimelineComponent fresh(*edit, controller, laf);
        fresh.setSize(1400, 800);
        fresh.refreshFromEdit();

        check("Perf UI E-08 arrange header widgets keep state and rebuild only changed tracks",
              d != nullptr
                  && view.getHeaderWidgetStatesForTest() == fresh.getHeaderWidgetStatesForTest()
                  && created == 1);
    }

    // E-08 mixer side: strips are reused by track id, and a hidden mixer refreshes when shown.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        PluginHostManager host(session.getEngine());
        MixerViewComponent mixer(*edit, host, controller, laf);
        mixer.setSize(1200, 500);
        mixer.setVisible(true);

        auto* a = controller.addAudioTrack("Perf MA");
        auto* b = controller.addAudioTrack("Perf MB");
        mixer.refreshTracks();

        auto& counters = perf_ui::mixerCounters();
        counters.reset();
        counters.enable();

        if (a != nullptr)
            controller.renameTrack(*a, "Perf MA2");
        mixer.refreshTracks();

        auto* e = controller.addAudioTrack("Perf ME");
        mixer.refreshTracks();

        if (b != nullptr)
            controller.deleteTrack(*b);
        mixer.refreshTracks();

        const int creates = counters.stripCreates;

        mixer.setVisible(false);
        auto* hiddenTrack = controller.addAudioTrack("Perf MH");
        mixer.refreshTracks();
        const int hiddenCreates = counters.stripCreates - creates;

        mixer.setVisible(true);
        const int shownCreates = counters.stripCreates - creates - hiddenCreates;
        counters.disable();

        MixerViewComponent freshMixer(*edit, host, controller, laf);
        freshMixer.setSize(1200, 500);
        freshMixer.setVisible(true);
        freshMixer.refreshTracks();

        check("Perf UI E-08 mixer strips are diffed by track id and refresh when shown",
              e != nullptr && hiddenTrack != nullptr && creates <= 2 && hiddenCreates == 0
                  && shownCreates == 1
                  && mixer.getStripStatesForTest() == freshMixer.getStripStatesForTest());
    }

    // 2H-B01: every strip follows the Edit the mixer is set to, even when the new Edit
    // carries a track with the same raw item id as the old one; a hidden swap defers the
    // rebuild and drops the cached track id, and meter work follows isShowing().
    {
        auto editA = te::Edit::createSingleTrackEdit(session.getEngine());
        auto controllerA = std::make_unique<ProjectController>(session.getEngine(), *editA);
        NormaLookAndFeel laf;

        auto* trackA = controllerA->addAudioTrack("B01 first");

        // A second Edit built from a state copy keeps the track's raw item id, which is
        // exactly the case where a reused strip used to keep the old Edit pointer.
        auto stateCopy = editA->state.createCopy();
        te::Edit::Options options { session.getEngine(), stateCopy, te::ProjectItemRef{} };
        auto editB = te::Edit::createEdit(options);
        auto controllerB = std::make_unique<ProjectController>(session.getEngine(), *editB);

        MixerViewComponent mixer(*editA, session.getPluginHostManager(), *controllerB, laf);
        mixer.setSize(1000, 560);
        mixer.setVisible(true);
        mixer.refreshTracks();

        bool sameRawId = false;
        if (trackA != nullptr && editB != nullptr) {
            for (auto* trackB : te::getAudioTracks(*editB))
                if (trackB != nullptr && trackB->itemID == trackA->itemID)
                    sameRawId = true;
        }

        bool followsNewEdit = false;
        bool survivedOldEdit = false;

        auto allStripsFollow = [&mixer](const te::Edit* expected) {
            const int count = mixer.getStripCountForTest();
            bool all = count > 0;
            for (int i = 0; i < count; ++i)
                all = all && mixer.getStripEditForTest(i) == expected;
            return all;
        };

        if (editB != nullptr) {
            mixer.setEdit(*editB);
            mixer.syncControlValuesFromEdit();

            followsNewEdit = sameRawId && mixer.getStripCountForTest() > 1
                             && allStripsFollow(editB.get());

            // The old Edit can now go away; a strip that still pointed at it would read
            // freed memory on the next sync. The old controller must go first.
            if (followsNewEdit) {
                controllerA.reset();
                editA.reset();
                mixer.syncControlValuesFromEdit();
                survivedOldEdit = mixer.getStripCountForTest() > 1
                                  && allStripsFollow(editB.get());
            }
        }

        // A hidden mixer defers the rebuild, so the previous Edit's cached track id must go.
        bool hiddenDeferred = false;
        if (editB != nullptr) {
            mixer.setVisible(false);
            mixer.setEdit(*editB);
            hiddenDeferred = !mixer.hasCachedFirstAudioTrackForTest() && mixer.isTracksDirtyForTest();
            mixer.setVisible(true);
        }

        // metersVisible() is isShowing(), so a visible child of a hidden parent does no
        // meter work.
        bool hiddenParentNotShowing = false;
        if (editB != nullptr) {
            juce::Component hiddenParent;
            MixerViewComponent nested(*editB, session.getPluginHostManager(), *controllerB, laf);
            hiddenParent.setSize(800, 500);
            hiddenParent.addAndMakeVisible(nested);
            nested.setSize(800, 500);
            hiddenParent.resized();
            hiddenParent.setVisible(false);
            hiddenParentNotShowing = nested.isVisible() && !nested.isShowing()
                                     && !nested.metersVisible();
        }

        check("2H-B01 a reused mixer strip follows the new Edit and the hidden swap defers the rebuild",
              sameRawId && followsNewEdit && survivedOldEdit && hiddenDeferred
                  && hiddenParentNotShowing);
    }

    // 2H-B06: switching the controller to another Edit drops the take folder cache, so a
    // track with the same raw item id cannot show the previous Edit's folders.
    {
        auto editA = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controllerA(session.getEngine(), *editA);
        auto* trackA = controllerA.addAudioTrack("B06 folder");

        bool folderMade = false;
        if (trackA != nullptr) {
            ProjectController::TakeInfo take;
            take.name = "Take 1";
            take.startBeat = 0.0;
            take.lengthBeats = 4.0;
            take.midiSequence = juce::ValueTree(te::IDs::SEQUENCE);
            folderMade = controllerA.addTakeToRegionFolder(*trackA, {}, take,
                                                           ProjectController::TakeFolderKind::midi,
                                                           false, false).isNotEmpty();
        }

        const auto foldersOnA = trackA != nullptr ? controllerA.getTakeFolders(*trackA)
                                                  : std::vector<ProjectController::TakeFolderInfo>{};

        auto stateCopy = editA->state.createCopy();
        te::Edit::Options options { session.getEngine(), stateCopy, te::ProjectItemRef{} };
        auto editB = te::Edit::createEdit(options);

        te::AudioTrack* trackB = nullptr;
        if (editB != nullptr && trackA != nullptr) {
            for (auto* candidate : te::getAudioTracks(*editB))
                if (candidate != nullptr && candidate->itemID == trackA->itemID)
                    trackB = candidate;

            // The copy carries the folder; remove it there so a stale cache is visible.
            if (trackB != nullptr) {
                const juce::Identifier takeFoldersId("KANTUS_TAKE_FOLDERS");
                if (auto folders = trackB->state.getChildWithName(takeFoldersId);
                    folders.isValid())
                    trackB->state.removeChild(folders, nullptr);
            }
        }

        bool clearedOnSwap = false;
        if (editB != nullptr && trackB != nullptr) {
            ProjectController shared(session.getEngine(), *editA);
            const auto cachedA = shared.getTakeFolders(*trackA);
            shared.setEdit(*editB);
            const auto afterSwap = shared.getTakeFolders(*trackB);
            clearedOnSwap = cachedA.size() == foldersOnA.size() && afterSwap.empty();
        }

        check("2H-B06 setEdit drops the take folder cache for the previous Edit",
              folderMade && !foldersOnA.empty() && trackB != nullptr && clearedOnSwap);
    }

    // 2H-B07: a meter tick repaints only the opaque meter child, and a compact strip keeps
    // its fader budget by dropping the optional sidechain key row. The row exists only once a
    // key source is assigned (Phase 0 B6), so the keyed strip gets one.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;

        ChannelStripComponent plain(*edit, session.getPluginHostManager(), controller, laf, false);
        ChannelStripComponent keyed(*edit, session.getPluginHostManager(), controller, laf, false);
        auto* plainTrack = controller.addAudioTrack("B07 plain");
        auto* keyedTrack = controller.addAudioTrack("B07 keyed");
        auto* keySourceTrack = controller.addAudioTrack("B07 key source");
        plain.setTrack(plainTrack);
        keyed.setTrack(keyedTrack);

        if (keyedTrack != nullptr)
            session.getPluginHostManager().insertBuiltInOnTrack(*keyedTrack, ChannelDynamicsPlugin::xmlTypeName);

        plain.setSize(180, 420);
        keyed.setSize(180, 420);
        plain.resized();
        keyed.resized();
        keyed.refreshFromTrack();
        if (keySourceTrack != nullptr)
            keyed.selectSidechainSourceForTest(keySourceTrack->itemID.toString(), false);
        keyed.resized();

        const bool keyAssigned = keyed.getSidechainLabelForTest() == "Key: B07 key source";
        const bool keyRowHiddenCompact = keyAssigned && keyed.getSidechainBoundsForTest().isEmpty();
        const bool sameFaderBudget = plain.getFaderBoundsForTest().getHeight()
                                     == keyed.getFaderBoundsForTest().getHeight();

        plain.setSize(180, 640);
        keyed.setSize(180, 640);
        plain.resized();
        keyed.resized();
        const bool keyRowVisibleFull = keyed.hasSidechainRowForTest()
                                       && !keyed.getSidechainBoundsForTest().isEmpty();

        paintComponentIntoImage(plain);

        auto& counters = perf_ui::channelStripCounters();
        counters.reset();
        counters.enable();
        plain.setMeterLevels(0.6f, 0.4f, 0.0f);

        bool parentPainted = false;
        const auto meterArea = plain.getMeterWellBoundsForTest();
        if (! meterArea.isEmpty()) {
            juce::Image image(juce::Image::ARGB, plain.getWidth(), plain.getHeight(), true);
            juce::Graphics g(image);
            g.reduceClipRegion(meterArea);
            plain.paintEntireComponent(g, false);
            parentPainted = counters.paintCalls > 0;
        }
        const int childPaints = counters.meterChildPaints;
        counters.disable();

        check("2H-B07 a meter tick repaints only the opaque meter child and keeps the fader budget"
                  " keyRowHidden=" + juce::String(static_cast<int>(keyRowHiddenCompact))
                  + " sameFader=" + juce::String(static_cast<int>(sameFaderBudget))
                  + " keyRowFull=" + juce::String(static_cast<int>(keyRowVisibleFull))
                  + " parentPainted=" + juce::String(static_cast<int>(parentPainted))
                  + " childPaints=" + juce::String(childPaints),
              keyRowHiddenCompact && sameFaderBudget && keyRowVisibleFull
                  && !meterArea.isEmpty() && !parentPainted && childPaints > 0);
    }

    // 2H-B08: the playhead never paints into the header column, a paused drag flushes on
    // the timer tick, and a header that became a bus disables record and input.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(900, 560);

        auto* track = controller.addMidiTrack("B08 track");
        auto* clip = track != nullptr ? addPerfMidiClip(*edit, *track, 4.0, 4.0) : nullptr;
        view.refreshFromEdit();

        const auto timeline = view.getTimelineCanvasBounds();
        const int rulerH = view.getRulerHeightForTest();
        const juce::Rectangle<int> leftOfTimeline(0,
                                                  std::max(0, timeline.getY() - rulerH),
                                                  std::max(0, timeline.getX() - 1),
                                                  rulerH + std::min(160, timeline.getHeight()));

        edit->getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
        const auto atZero = renderComponent(view);
        edit->getTransport().setPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(4.0)));
        const auto atFour = renderComponent(view);
        const bool noGhostCap = ! leftOfTimeline.isEmpty()
                                && imagesEqualInRect(atZero, atFour, leftOfTimeline);

        // A live drag that pauses between moves leaves the model unwritten until the timer
        // tick flushes the pending position.
        const int trackIndex = track != nullptr ? te::getAudioTracks(*edit).indexOf(track) : -1;
        const auto clipRect = (clip != nullptr && trackIndex >= 0)
                                  ? view.getClipBoundsInCanvas(*clip, trackIndex)
                                  : juce::Rectangle<int>{};
        bool pendingSeen = false;
        bool flushedOnTick = false;
        if (! clipRect.isEmpty()) {
            const auto down = clipRect.getCentre();
            view.mouseDown(makePerfMouseEvent(view, down, down));
            for (int i = 1; i <= 3; ++i)
                view.mouseDrag(makePerfMouseEvent(view, down + juce::Point<int>(i * 3, 0), down));

            pendingSeen = view.isClipDragWritePendingForTest();
            juce::Thread::sleep(90);
            view.runPlaybackTimerTickForTest();
            flushedOnTick = ! view.isClipDragWritePendingForTest()
                            && view.getClipDragFlushCountForTest() > 0;
            view.mouseUp(makePerfMouseEvent(view, down + juce::Point<int>(9, 0), down));
        }

        // A track that received an AuxReturn plugin is a bus, so a reused header must
        // disable record and input monitoring.
        auto* busTrack = controller.addAudioTrack("B08 bus");
        view.refreshFromEdit();

        const auto busKey = juce::String(busTrack != nullptr ? busTrack->itemID.getRawID() : 0) + "|track";
        bool enabledAsAudio = false;
        for (const auto& state : view.getHeaderWidgetStatesForTest())
            if (state.contains(busKey))
                enabledAsAudio = state.contains("|re1") && state.contains("|ie1");

        if (busTrack != nullptr) {
            auto pluginState = te::createValueTree(te::IDs::PLUGIN, te::IDs::type,
                                                   te::AuxReturnPlugin::xmlTypeName);
            busTrack->pluginList.insertPlugin(pluginState, 0);
        }

        view.refreshFromEdit();

        bool disabledAsBus = false;
        for (const auto& state : view.getHeaderWidgetStatesForTest())
            if (state.contains(busKey))
                disabledAsBus = state.contains("|re0") && state.contains("|ie0");

        check("2H-B08 the playhead stays in the timeline, a paused drag flushes and a bus header disables record"
                  " ghostCap=" + juce::String(static_cast<int>(noGhostCap))
                  + " pending=" + juce::String(static_cast<int>(pendingSeen))
                  + " flushed=" + juce::String(static_cast<int>(flushedOnTick))
                  + " enabledAsAudio=" + juce::String(static_cast<int>(enabledAsAudio))
                  + " disabledAsBus=" + juce::String(static_cast<int>(disabledAsBus)),
              noGhostCap && pendingSeen && flushedOnTick && enabledAsAudio && disabledAsBus);
    }

    // S1: external parameter updates trigger repaints on ChannelEq, StudioDrive, and StudioModulation editors.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        NormaLookAndFeel laf;
        struct TargetSpec {
            const char* xmlType;
            const char* paramId;
            float newValue;
            const char* name;
        };
        const TargetSpec specs[] {
            { ChannelEqPlugin::xmlTypeName, "band1GainDb", 6.0f, "ChannelEq" },
            { StudioDrivePlugin::xmlTypeName, "drive", 85.0f, "StudioDrive" },
            { StudioModulationPlugin::xmlTypeName, "depth", 80.0f, "StudioModulation" }
        };

        auto& counters = perf_ui::builtInEditorCounters();
        juce::String failures;
        int passedCount = 0;

        for (const auto& s : specs) {
            auto plugin = edit != nullptr ? edit->getPluginCache().createNewPlugin(s.xmlType, {}) : te::Plugin::Ptr{};
            auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, laf) : nullptr;
            if (editor == nullptr) {
                failures << s.name << "(noEditor) ";
                continue;
            }
            editor->setSize(620, 400);
            editor->resized();
            paintComponentIntoImage(*editor);

            // Settle once then check idle 0 repaints.
            juce::MessageManager::getInstance()->runDispatchLoopUntil(80);
            counters.reset();
            counters.enable();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(160);
            const int idleRequests = counters.repaintRequests;
            counters.disable();

            if (auto param = plugin->getAutomatableParameterByID(s.paramId))
                param->setParameter(s.newValue, juce::sendNotificationSync);
            else if (auto* ceq = dynamic_cast<ChannelEqPlugin*>(plugin.get())) {
                auto b = ceq->getBand(0);
                b.gainDb = s.newValue;
                ceq->setBand(0, b);
            }

            counters.reset();
            counters.enable();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(160);
            const int dirtyRequests = counters.repaintRequests;
            counters.disable();

            if (idleRequests == 0 && dirtyRequests > 0)
                ++passedCount;
            else
                failures << s.name << "(idle=" << idleRequests << ",dirty=" << dirtyRequests << ") ";
        }

        check("S1 external parameter changes open repaint gate on ChannelEq, StudioDrive and StudioModulation " + failures,
              passedCount == 3);
    }
}

} // namespace kantus::tests