#include "tests/P4DockSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"
#include "ui/KomitesSettingsPanel.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/KomitesPlayerEditorView.h"

#include <juce_graphics/juce_graphics.h>

namespace kantus::tests {

namespace {

namespace te = tracktion;
using namespace kantus::komites;

/** Paints `component` through the normal paint path, limited to `clip` when given. */
void paintRegion (juce::Component& component, juce::Rectangle<int> clip)
{
    juce::Image image (juce::Image::ARGB,
                       juce::jmax (1, component.getWidth()),
                       juce::jmax (1, component.getHeight()),
                       true);
    juce::Graphics g (image);

    if (! clip.isEmpty())
        g.reduceClipRegion (clip);

    component.paintEntireComponent (g, true);
}

void paintHeader (KomitesPlayerEditorView& view)
{
    juce::Image image (juce::Image::ARGB, juce::jmax (1, view.getWidth()),
                       juce::jmax (1, view.getHeight()), true);
    juce::Graphics g (image);
    view.paint (g);
}

juce::var liveSetArgs (const juce::String& trackId, const juce::String& style)
{
    auto args = juce::var (new juce::DynamicObject());
    args.getDynamicObject()->setProperty ("trackId", trackId);
    args.getDynamicObject()->setProperty ("style", style);
    return args;
}

} // namespace

void runP4DockSelfTests(AudioSession& session,
                        const std::function<void (const juce::String&, bool)>& check)
{
    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();
    auto& project = session.getProjectController();

    check ("p4-dock setup: the session has a Komites controller and service",
           controller != nullptr && service != nullptr);

    if (controller == nullptr || service == nullptr)
        return;

    NormaLookAndFeel laf;

    //==============================================================================================
    // 1. U4-13: a listen-meter repaint paints its section only; caches are not rebuilt in paint.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        auto* other = project.addAudioTrack ("P4 Dock Listener");
        check ("p4-dock view: a player and a listen source exist", player != nullptr && other != nullptr);

        if (player != nullptr && other != nullptr)
        {
            KomitesPlayerEditorView view (session, *player, laf);
            view.setSize (1400, 340);
            view.refreshForTesting();

            paintRegion (view, view.getLocalBounds());
            view.resetPaintCountersForTesting();

            paintRegion (view, view.getLocalBounds());
            const auto full = view.getPaintCountersForTesting();

            check ("p4-dock U4-13: a full paint runs each section once",
                   full.playsPaints == 1 && full.listensPaints == 1
                       && full.feelPaints == 1 && full.takesPaints == 1);
            check ("p4-dock U4-13: two identical paints build no drop path or style strip",
                   full.dropPathBuilds == 0 && full.styleStripBuilds == 0);

            const auto meter = view.getListenMeterBoundsForTesting (0);
            check ("p4-dock U4-13: the listen meter has a rect to repaint", ! meter.isEmpty());

            view.resetPaintCountersForTesting();
            paintRegion (view, meter);
            const auto partial = view.getPaintCountersForTesting();

            check ("p4-dock U4-13: a listen-meter repaint paints the Listens section only",
                   partial.listensPaints == 1 && partial.playsPaints == 0
                       && partial.feelPaints == 0 && partial.takesPaints == 0);
            check ("p4-dock U4-13: a listen-meter repaint rebuilds no path or strip",
                   partial.dropPathBuilds == 0 && partial.styleStripBuilds == 0);

            //------------------------------------------------------------------------------------------
            // 2. U4-14: header paints reuse the cached strings and fonts.
            //------------------------------------------------------------------------------------------
            view.resetPaintCountersForTesting();
            paintHeader (view);
            paintHeader (view);
            const auto header = view.getPaintCountersForTesting();

            check ("p4-dock U4-14: two header paints build no separator or badge strings",
                   header.headerPaints == 2 && header.headerStringBuilds == 0);

            view.refreshForTesting();
            view.refreshForTesting();
            const auto rebuilt = view.getPaintCountersForTesting().headerStringBuilds;

            check ("p4-dock U4-14: a rebuild caches the header strings once",
                   rebuilt >= 2 && rebuilt <= 4);

            //------------------------------------------------------------------------------------------
            // 3. U4-15: ten idle timer ticks do not rebuild the model; the backstop still sees
            //    a command that changed the model without notifying the view.
            //------------------------------------------------------------------------------------------
            view.refreshForTesting();
            view.resetPaintCountersForTesting();

            for (int i = 0; i < 10; ++i)
                view.simulateTimerTickForTesting();

            const auto idle = view.getPaintCountersForTesting();

            check ("p4-dock U4-15: ten idle ticks rebuild the model at most once (the backstop)",
                   idle.buildCurrentCalls >= 1 && idle.buildCurrentCalls <= 2);
            check ("p4-dock U4-15: ten idle ticks lay out the body at most once",
                   idle.layoutBodyCalls <= 2);

            const auto style = juce::String ("p4 dock indirect style");
            controller->applyCommand ("live.set", liveSetArgs (player->itemID.toString(), style));

            bool noticed = false;
            for (int tick = 0; tick < 10 && ! noticed; ++tick)
            {
                view.simulateTimerTickForTesting();
                noticed = view.getStyleTextForTesting() == style;
            }

            check ("p4-dock U4-15: a command made elsewhere shows within the backstop's ticks", noticed);
        }

        if (other != nullptr)
            project.deleteTrack (*other);

        if (player != nullptr)
        {
            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    //==============================================================================================
    // 4. U3-12 / U4-16: the settings panel polls slower when idle, diffs the status text and
    //    still shows a status that changed with no notification.
    //==============================================================================================
    {
        KomitesEngineService::Status stopped;
        stopped.state = KomitesEngineService::State::stopped;
        service->setStatusOverrideForScreenshot (stopped);

        {
            KomitesSettingsPanel panel (*service, laf);
            panel.setSize (640, 460);

            check ("p4-dock U4-16: the idle poll interval is one second",
                   panel.getPollIntervalMsForTesting() == 1000);

            panel.tickForTesting();
            panel.resetCountersForTesting();

            for (int i = 0; i < 10; ++i)
                panel.tickForTesting();

            const auto idle = panel.getCountersForTesting();

            check ("p4-dock U4-16: ten idle ticks query the status once per tick",
                   idle.statusQueries == 10);
            check ("p4-dock U4-16: an unchanged status builds no pill and sets no text",
                   idle.pillBuilds == 0 && idle.statusTextUpdates == 0);

            panel.setCheckingForTesting (true);
            const bool fastPoll = panel.getPollIntervalMsForTesting() == 250;
            panel.setCheckingForTesting (false);
            const bool slowPoll = panel.getPollIntervalMsForTesting() == 1000;

            check ("p4-dock U4-16: a running check polls at 4 Hz and idle at 1 Hz",
                   fastPoll && slowPoll);

            KomitesEngineService::Status ready;
            ready.state = KomitesEngineService::State::ready;
            ready.p95FrameMs = 29.0f;
            service->setStatusOverrideForScreenshot (ready);

            panel.resetCountersForTesting();
            panel.tickForTesting();

            const auto changed = panel.getCountersForTesting();

            check ("p4-dock U4-16: a changed status builds the pill and updates the label once",
                   changed.statusTextUpdates == 1 && changed.pillBuilds == 1
                       && panel.getStatusLineForTesting().contains ("ready"));
        }

        service->setStatusOverrideForScreenshot (std::nullopt);
    }

    //==============================================================================================
    // 5. U4-20: the control bar timer repaints the readout rect, the meter repaints itself only
    //    when its shown level changes, and a stopped transport repaints nothing.
    //==============================================================================================
    {
        MainComponent view (session);
        view.setHeadlessDialogMode (true);
        view.setSize (1440, 800);

        view.runControlBarTimerForTest(); // settle the cached transport state
        view.resetControlBarTimerCountersForTest();

        view.runControlBarTimerForTest();
        view.runControlBarTimerForTest();

        const auto idle = view.getControlBarTimerCountersForTest();

        check ("p4-dock U4-20: a stopped transport repaints no part of the bar",
               idle.readoutRepaints == 0 && idle.wholeBarRepaints == 0);

        session.getEdit().getTransport().setPosition (te::TimePosition::fromSeconds (12.0));
        view.runControlBarTimerForTest();
        const auto moved = view.getControlBarTimerCountersForTest();
        const auto bar = view.getControlBarBounds();
        const auto readout = moved.lastReadoutRepaint;

        check ("p4-dock U4-20: a moving readout repaints its LCD rect, not the whole bar",
               moved.wholeBarRepaints == 0 && moved.readoutRepaints == 1
                   && ! readout.isEmpty() && bar.contains (readout)
                   && readout.getWidth() < bar.getWidth());

        // The tempo at the playhead changes without the position moving (a tempo map): the LCD
        // still shows it, as the whole-bar repaint used to.
        {
            auto& tempo = session.getEdit().tempoSequence;
            const int before = tempo.getNumTempos();
            view.resetControlBarTimerCountersForTest();
            tempo.insertTempo (te::BeatPosition::fromBeats (16.0), 90.0, 0.0f);
            view.runControlBarTimerForTest();
            const auto retimed = view.getControlBarTimerCountersForTest();

            check ("p4-dock U4-20: a tempo change at the playhead repaints the LCD",
                   tempo.getNumTempos() == before + 1 && retimed.lcdRepaints == 1
                       && retimed.wholeBarRepaints == 0);

            if (tempo.getNumTempos() > before)
                tempo.removeTempo (before, false);

            view.runControlBarTimerForTest();
        }

        auto* meter = view.getOutputMeterForTest();
        check ("p4-dock U4-20: the output meter is a child component", meter != nullptr);

        if (meter != nullptr)
        {
            meter->resetCountersForTesting();
            meter->updateShownLevelsForTesting (0.4f, 0.4f);
            meter->updateShownLevelsForTesting (0.4f, 0.4f);
            const int afterFirst = meter->getCountersForTesting().repaints;
            meter->updateShownLevelsForTesting (0.6f, 0.4f);
            meter->updateShownLevelsForTesting (0.6f, 0.4f);
            const int afterChange = meter->getCountersForTesting().repaints;

            check ("p4-dock U4-20: the meter repaints only when its shown level changes",
                   afterFirst == 1 && afterChange == 2);
        }

        session.getEdit().getTransport().setPosition (te::TimePosition::fromSeconds (0.0));
    }
}

} // namespace kantus::tests
