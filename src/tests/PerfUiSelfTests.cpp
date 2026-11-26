#include "tests/PerfUiSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <algorithm>
#include <cmath>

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

} // namespace

void runPerfUiSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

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
    }
}

} // namespace kantus::tests
