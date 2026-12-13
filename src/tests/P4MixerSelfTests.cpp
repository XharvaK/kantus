#include "tests/P4MixerSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/SmartControlsPanel.h"
#include "ui/StemSeparationWindow.h"
#include "ui/TunerWindow.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

void paintComponent(juce::Component& component)
{
    juce::Image image(juce::Image::ARGB,
                      std::max(1, component.getWidth()),
                      std::max(1, component.getHeight()),
                      true);
    juce::Graphics g(image);
    component.paintEntireComponent(g, false);
}

juce::MouseEvent makeMouseEvent(juce::Component& target,
                                juce::Point<int> pos,
                                juce::Point<int> downPos)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),
                            pos.toFloat(), {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            &target, &target, now, downPos.toFloat(), now, 1, false);
}

bool makeTrackSend(te::Edit& edit, ProjectController& controller, te::AudioTrack& track)
{
    auto sendPlugin = edit.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
    auto* send = dynamic_cast<te::AuxSendPlugin*>(sendPlugin.get());
    if (send == nullptr)
        return false;

    track.pluginList.insertPlugin(sendPlugin, -1, nullptr);
    send->busNumber = 0;
    controller.setAuxSendGainDb(*send, -6.0f);
    return true;
}

} // namespace

void runP4MixerSelfTests(AudioSession& session,
                         const std::function<void(const juce::String&, bool)>& check)
{
    NormaLookAndFeel laf;

    // U3-23, U3-25, U4-05: a strip paint with an unchanged model rebuilds no icon or send
    // arc paths, no labels and no insert list. The layout pass builds them once.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);

        auto* track = pc.addAudioTrack("P4 strip caches");
        bool ready = (track != nullptr);
        std::unique_ptr<ChannelStripComponent> strip;

        if (ready) {
            host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
            ready = makeTrackSend(e, pc, *track);
        }

        if (ready) {
            ChannelStripComponent::paintCountersForTest().reset();
            strip = std::make_unique<ChannelStripComponent>(e, host, pc, laf, false);
            strip->setTrack(track);
            strip->setBounds(0, 0, 180, 720);
        }

        bool ok = ready && strip != nullptr;
        if (ok) {
            auto& counters = ChannelStripComponent::paintCountersForTest();
            const bool builtByLayout = counters.iconPathBuilds > 0
                                       && counters.sendArcBuilds > 0
                                       && counters.insertListRebuilds > 0;
            counters.reset();

            paintComponent(*strip);
            const int labelsAfterFirst = counters.labelRebuilds;
            const int panAfterFirst = counters.panLabelBuilds;
            const int faderAfterFirst = counters.faderLabelBuilds;

            paintComponent(*strip);

            ok = builtByLayout
                 && counters.paints == 2
                 && labelsAfterFirst == 1 && counters.labelRebuilds == 1
                 && panAfterFirst == 1 && counters.panLabelBuilds == 1
                 && faderAfterFirst == 1 && counters.faderLabelBuilds == 1
                 && counters.iconPathBuilds == 0
                 && counters.sendArcBuilds == 0
                 && counters.insertListRebuilds == 0;
        }

        check("P4 mixer: two strip paints reuse icon paths, labels and the insert list", ok);
    }

    // U4-04: a hover change repaints only the old and new zone rectangles.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);

        auto* track = pc.addAudioTrack("P4 hover zones");
        bool ok = (track != nullptr);
        if (ok) {
            makeTrackSend(e, pc, *track);
            ChannelStripComponent strip(e, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 180, 720);
            paintComponent(strip);

            const auto fxSlot = strip.getFxSlotBoundsForTest(0);
            const auto inputSlot = strip.getInputSlotBoundsForTest();
            const auto ring = strip.getSendRingHitBoundsForTest();

            ok = !fxSlot.isEmpty() && !inputSlot.isEmpty() && !ring.isEmpty();
            if (ok) {
                auto& counters = ChannelStripComponent::paintCountersForTest();
                counters.reset();

                const auto fxPoint = fxSlot.getCentre();
                const auto inputPoint = inputSlot.getCentre();
                const auto ringPoint = ring.getCentre();

                strip.mouseMove(makeMouseEvent(strip, fxPoint, fxPoint));
                strip.mouseMove(makeMouseEvent(strip, inputPoint, inputPoint));
                strip.mouseMove(makeMouseEvent(strip, ringPoint, ringPoint));

                const int afterMoves = counters.hoverRepaints;
                // Moving inside the same zone again changes nothing.
                strip.mouseMove(makeMouseEvent(strip, ringPoint, ringPoint));

                const int64_t componentArea = static_cast<int64_t>(strip.getWidth()) * strip.getHeight();
                ok = afterMoves == 3
                     && counters.hoverRepaints == 3
                     && counters.hoverRepaintAreaPx > 0
                     && counters.hoverRepaintAreaPx < componentArea;
            }
        }

        check("P4 mixer: hover repaints only the old and new zones", ok);
    }

    // U3-05: a 50-event send drag previews locally, writes at most twice (one throttled,
    // one on mouse-up) and reverts in a single undo step.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);

        auto* track = pc.addAudioTrack("P4 send drag");
        bool ok = (track != nullptr);
        te::AuxSendPlugin* send = nullptr;

        if (ok) {
            auto sendPlugin = e.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
            send = dynamic_cast<te::AuxSendPlugin*>(sendPlugin.get());
            ok = (send != nullptr);
            if (ok) {
                track->pluginList.insertPlugin(sendPlugin, -1, nullptr);
                send->busNumber = 0;
                pc.setAuxSendGainDb(*send, -6.0f);
            }
        }

        if (ok) {
            ChannelStripComponent strip(e, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 180, 720);

            const auto ring = strip.getSendRingHitBoundsForTest();
            ok = !ring.isEmpty();
            if (ok) {
                auto& counters = ChannelStripComponent::paintCountersForTest();
                counters.reset();

                const float before = send->getGainDb();
                const double beforePos = static_cast<double>(send->state.getProperty(te::IDs::auxSendSliderPos));
                const auto down = ring.getCentre();
                strip.mouseDown(makeMouseEvent(strip, down, down));

                for (int i = 1; i <= 50; ++i) {
                    const juce::Point<int> p(down.x, down.y - i);
                    strip.mouseDrag(makeMouseEvent(strip, p, down));
                }

                const juce::Point<int> finalPos(down.x, down.y - 50);
                strip.mouseUp(makeMouseEvent(strip, finalPos, down));

                const int writes = counters.sendDragModelWrites;
                const int undoSteps = counters.sendDragUndoSteps;
                const float after = send->getGainDb();
                const double afterPos = static_cast<double>(send->state.getProperty(te::IDs::auxSendSliderPos));
                const bool undone = e.getUndoManager().undo();
                const double restoredPos = static_cast<double>(send->state.getProperty(te::IDs::auxSendSliderPos));

                ok = writes >= 1 && writes <= 2
                     && undoSteps == 1
                     && after > before + 0.05f
                     && afterPos > beforePos + 0.01
                     && undone
                     && std::abs(restoredPos - beforePos) < 1e-6;
            }
        }

        check("P4 mixer: a 50-event send drag writes at most twice and undoes in one step", ok);
    }

    // U4-06: with a silent input the mixer stops reading and updating settled strips.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);

        pc.addAudioTrack("P4 meter one");
        pc.addAudioTrack("P4 meter two");

        MixerViewComponent mixer(e, host, pc, laf);
        mixer.setSize(1200, 500);
        mixer.setVisible(true);
        mixer.refreshTracks();
        mixer.setMeterVisibleForTest(1);

        const int stripCount = mixer.getStripCountForTest();
        const std::array<float, 32> peaks {};
        const std::array<bool, 32> clipped {};

        bool ok = stripCount > 0;
        if (ok) {
            auto& counters = ChannelStripComponent::paintCountersForTest();
            counters.reset();

            mixer.updateMeters(session, peaks, clipped, 0.0f, 0.0f);
            const int firstReads = counters.inputMeterReads;

            mixer.updateMeters(session, peaks, clipped, 0.0f, 0.0f);
            const int secondReads = counters.inputMeterReads - firstReads;

            ok = firstReads > 0 && firstReads <= stripCount && secondReads == 0;
        }

        // Arming from the arrange header, the Launchkey or Auris may not refresh the strip, so
        // a settled strip still reads its input every 8th tick (about 4 Hz).
        bool stillLooks = stripCount > 0;
        if (stillLooks) {
            auto& counters = ChannelStripComponent::paintCountersForTest();
            const int before = counters.inputMeterReads;
            for (int tick = 0; tick < 8; ++tick)
                mixer.updateMeters(session, peaks, clipped, 0.0f, 0.0f);
            const int reads = counters.inputMeterReads - before;
            stillLooks = reads >= 1 && reads <= stripCount;
        }

        mixer.setMeterVisibleForTest(-1);
        check("P4 mixer: a silent mixer stops probing settled input meters", ok);
        check("P4 mixer: a settled strip still reads its input every 8th tick", stillLooks);
    }

    // U-14: the Smart Controls timer repaints only when a macro value or name changed.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        ProjectController pc(session.getEngine(), e);

        SmartControlsPanel panel(e, pc, laf);
        panel.setSize(400, 640);
        panel.setVisible(true);

        auto& counters = SmartControlsPanel::paintCountersForTest();
        counters.reset();

        panel.timerCallback();
        panel.timerCallback();
        const int idleRepaints = counters.repaintRequests;

        panel.setMacroValueForTest(1, 0.9f);
        const int changedRepaints = counters.repaintRequests;

        paintComponent(panel);

        const bool ok = !panel.getSelectedTrackId().isEmpty()
                        && idleRepaints == 0
                        && changedRepaints == 1
                        && counters.paints == 1;
        check("P4 mixer: Smart Controls repaints only on changed macro values", ok);
    }

    // U3-09: the tuner repaints only on a changed reading and slows down when idle.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        ProjectController pc(session.getEngine(), e);

        auto* track = pc.addAudioTrack("P4 tuner");
        auto plugin = e.getPluginCache().createNewPlugin(UtilityTunerPlugin::xmlTypeName, {});
        auto* tuner = dynamic_cast<UtilityTunerPlugin*>(plugin.get());
        bool ok = (track != nullptr && tuner != nullptr);

        if (ok) {
            track->pluginList.insertPlugin(plugin, -1, nullptr);
            TunerComponent component(*tuner, laf);
            auto& counters = TunerComponent::paintCountersForTest();
            counters.reset();

            component.timerCallbackForTest();
            component.timerCallbackForTest();
            const bool idleQuiet = counters.repaintRequests == 0;

            for (int i = 0; i < 20; ++i)
                component.timerCallbackForTest();
            const bool slowed = component.getTimerIntervalForTest() == 250;

            component.setTunerReadingForTest(true, 440.0f);
            component.timerCallbackForTest();
            const bool resumed = component.getTimerIntervalForTest() == 66;
            const int afterChange = counters.repaintRequests;

            component.timerCallbackForTest();
            const bool stable = counters.repaintRequests == afterChange;

            component.setTunerReadingForTest(true, 441.0f);
            component.timerCallbackForTest();
            const bool changed = counters.repaintRequests == afterChange + 1;

            ok = idleQuiet && slowed && resumed && afterChange == 1 && stable && changed;
        }

        check("P4 mixer: the tuner repaints on a changed reading and slows when idle", ok);
    }

    // U3-15: the stem panel repaints progress only while a running job's value changed,
    // and stops the timer when the job ends.
    {
        StemSeparationWindow window(session, laf);
        window.setSize(528, 408);

        auto& counters = StemSeparationWindow::paintCountersForTest();
        window.setSimulatedJobForTests(true, 0.25);
        counters.reset();

        window.runTimerForTest(); // 0.0 -> 0.25: one repaint
        window.runTimerForTest(); // unchanged: none
        const int afterStart = counters.progressRepaints;

        window.setSimulatedJobForTests(true, 0.5);
        window.runTimerForTest(); // 0.25 -> 0.5: one repaint
        window.runTimerForTest(); // unchanged: none
        const int afterChange = counters.progressRepaints;

        window.setSimulatedJobForTests(false, 1.0);
        window.runTimerForTest(); // progress moves to 1.0, buttons restored, timer stops
        window.runTimerForTest(); // idle: no work
        window.runTimerForTest();

        const bool ok = afterStart == 1
                        && afterChange == 2
                        && counters.progressRepaints == 3
                        && !window.isTimerRunningForTest();
        check("P4 mixer: stem progress repaints only while running and changed", ok);
    }
}

} // namespace kantus::tests
