#include "tests/P4PluginSelfTests.h"

#include "engine/AudioSession.h"
#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/QuickSamplerView.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <memory>

namespace kantus::tests {
namespace {

namespace te = tracktion;

void paintComponent(juce::Component& component)
{
    const int width = juce::jmax(1, component.getWidth());
    const int height = juce::jmax(1, component.getHeight());
    juce::Image image(juce::Image::ARGB, width, height, true);
    juce::Graphics g(image);
    component.paintEntireComponent(g, false);
}

void paintClipped(juce::Component& component, juce::Rectangle<int> clip)
{
    const int width = juce::jmax(1, component.getWidth());
    const int height = juce::jmax(1, component.getHeight());
    juce::Image image(juce::Image::ARGB, width, height, true);
    juce::Graphics g(image);
    g.reduceClipRegion(clip);
    component.paint(g);
}

juce::MouseEvent makeMouseEvent(juce::Component& target, juce::Point<int> pos, juce::Point<int> downPos)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(), {},
                            1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now,
                            downPos.toFloat(), now, 1, false);
}

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* type)
{
    return edit.getPluginCache().createNewPlugin(type, {});
}

bool sameBand(const ChannelEqPlugin::Band& a, const ChannelEqPlugin::Band& b)
{
    return a.enabled == b.enabled && a.type == b.type
           && std::abs(a.freqHz - b.freqHz) < 0.5f
           && std::abs(a.gainDb - b.gainDb) < 0.05f
           && std::abs(a.q - b.q) < 0.01f;
}

} // namespace

void runP4PluginSelfTests(AudioSession& session,
                          const std::function<void(const juce::String&, bool)>& check)
{
    NormaLookAndFeel laf;

    // U3-06 / U3-18 / U4-08: the EQ drag previews locally, writes at most every 66 ms plus
    // mouse-up in one transaction, and its paths and readouts are cached.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, ChannelEqPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* eq = dynamic_cast<ChannelEqPlugin*>(pluginPtr.get());

        bool dragOk = false;
        bool undoOk = false;
        int writes = -1;
        int writesDuringDrag = -1;
        float previewFreq = 0.0f;
        float committedFreq = 0.0f;

        if (eq != nullptr) {
            ChannelEqEditorView view(*eq, laf);
            view.setSize(900, 520);
            view.resized();
            paintComponent(view);

            const auto graph = view.getGraphBoundsForTests();
            const auto node = view.getBandNodePointForTests(4);
            const auto down = node.toInt();
            const auto original = eq->getBand(4);

            auto& counters = pluginViewCounters();
            counters.reset();
            view.mouseDown(makeMouseEvent(view, down, down));

            juce::Point<int> last = down;
            for (int i = 1; i <= 50; ++i) {
                const int x = down.x + i * 2;
                const int y = down.y + ((i % 2) == 0 ? i / 2 : -(i / 2));
                last = { juce::jlimit(graph.getX() + 4, graph.getRight() - 4, x),
                         juce::jlimit(graph.getY() + 4, graph.getBottom() - 4, y) };
                view.mouseDrag(makeMouseEvent(view, last, down));
            }

            previewFreq = view.getDisplayBandFreqForTests(4);
            writesDuringDrag = counters.eqModelWrites;
            view.mouseUp(makeMouseEvent(view, last, down));
            writes = counters.eqModelWrites;
            committedFreq = eq->getBand(4).freqHz;

            const float expectedFreq = view.xToFreqForTests(static_cast<float>(last.x));
            dragOk = graph.getWidth() > 0 && writes >= 1 && writes <= 2 && writesDuringDrag <= 1
                     && std::abs(previewFreq - expectedFreq) < 1.0f
                     && std::abs(committedFreq - previewFreq) < 1.0f;

            if (auto* undo = eq->getUndoManager()) {
                undo->undo();
                undoOk = sameBand(eq->getBand(4), original);
            }
        }

        check("P4 U3-06 EQ drag writes at most twice and previews the mouse value"
                  " writes=" + juce::String(writes)
                  + " duringDrag=" + juce::String(writesDuringDrag)
                  + " preview=" + juce::String(previewFreq, 1)
                  + " committed=" + juce::String(committedFreq, 1),
              dragOk);
        check("P4 U3-06 one undo restores the EQ band from before the drag", undoOk);
    }

    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, ChannelEqPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* eq = dynamic_cast<ChannelEqPlugin*>(pluginPtr.get());
        bool cachedOk = false;
        bool rebuildOk = false;

        if (eq != nullptr) {
            ChannelEqEditorView view(*eq, laf);
            view.setSize(900, 520);
            view.resized();
            paintComponent(view);

            const auto node = view.getBandNodePointForTests(4).toInt();
            view.mouseDown(makeMouseEvent(view, node, node));
            view.mouseUp(makeMouseEvent(view, node, node));
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.eqSpectrumPathBuilds == 0
                       && counters.eqBandPathBuilds == 0
                       && counters.eqResponsePathBuilds == 0
                       && counters.eqResponseEvaluations == 0
                       && counters.eqReadoutStringBuilds == 0;

            auto band = eq->getBand(4);
            band.gainDb = 6.0f;
            eq->setBand(4, band);
            counters.reset();
            paintComponent(view);
            rebuildOk = counters.eqResponsePathBuilds == 1
                        && counters.eqBandPathBuilds == 1
                        && counters.eqResponseEvaluations > 0
                        && counters.eqReadoutStringBuilds == 3;
        }

        check("P4 U3-18 two identical EQ paints rebuild no spectrum, band or response path",
              cachedOk);
        check("P4 U3-18 a changed EQ band rebuilds the curves and readouts exactly once",
              rebuildOk);
    }

    // U4-08: a graph-only repaint leaves the inspector card and its strings alone.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, ChannelEqPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* eq = dynamic_cast<ChannelEqPlugin*>(pluginPtr.get());
        bool graphOnlyOk = false;

        if (eq != nullptr) {
            ChannelEqEditorView view(*eq, laf);
            view.setSize(900, 520);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            paintClipped(view, view.getGraphBoundsForTests());
            graphOnlyOk = counters.eqReadoutStringBuilds == 0;
        }

        check("P4 U4-08 a graph-only EQ repaint formats no readout strings", graphOnlyOk);
    }

    // U3-19: the filter response path is cached.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioFilterPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* filter = dynamic_cast<StudioFilterPlugin*>(pluginPtr.get());
        bool cachedOk = false;
        bool rebuildOk = false;

        if (filter != nullptr) {
            StudioFilterEditorView view(*filter, laf);
            view.setSize(640, 420);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.filterPathBuilds == 0 && counters.filterEvaluations == 0;

            if (auto param = studio_ui::findParamById(*filter, "cutoffHz"))
                param->setParameter(700.0f, juce::sendNotificationSync);
            counters.reset();
            paintComponent(view);
            rebuildOk = counters.filterPathBuilds == 1 && counters.filterEvaluations >= 81;
        }

        check("P4 U3-19 two identical filter paints evaluate no magnitude", cachedOk);
        check("P4 U3-19 a changed cutoff rebuilds the filter curve once", rebuildOk);
    }

    // U4-01: the drive shaper and its two strings are cached.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioDrivePlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* drive = dynamic_cast<StudioDrivePlugin*>(pluginPtr.get());
        bool cachedOk = false;
        bool rebuildOk = false;

        if (drive != nullptr) {
            StudioDriveEditorView view(*drive, laf);
            view.setSize(640, 420);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.drivePathBuilds == 0 && counters.driveStringBuilds == 0;

            if (auto param = studio_ui::findParamById(*drive, "drive"))
                param->setParameter(70.0f, juce::sendNotificationSync);
            counters.reset();
            paintComponent(view);
            rebuildOk = counters.drivePathBuilds == 1 && counters.driveStringBuilds == 2;
        }

        check("P4 U4-01 two identical drive paints rebuild no shaper or labels", cachedOk);
        check("P4 U4-01 a changed drive rebuilds the shaper and both labels once", rebuildOk);
    }

    // U4-03: the de-esser curve is cached.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioFilterPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* plugin = pluginPtr.get();
        bool cachedOk = false;
        int initialBuilds = 0;

        if (plugin != nullptr) {
            DeEsserEditorView view(*plugin, laf);
            view.setSize(640, 420);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            initialBuilds = counters.deEsserPathBuilds;
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.deEsserPathBuilds == 0;
        }

        check("P4 U4-03 two identical de-esser paints rebuild no curve"
                  " initial=" + juce::String(initialBuilds),
              cachedOk && initialBuilds >= 1);
    }

    // U3-21 / U4-10: the reverb decay path and its two strings are cached.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioReverbPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* reverb = dynamic_cast<StudioReverbPlugin*>(pluginPtr.get());
        bool cachedOk = false;
        bool rebuildOk = false;

        if (reverb != nullptr) {
            StudioReverbEditorView view(*reverb, laf);
            view.setSize(680, 460);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.reverbPathBuilds == 0 && counters.reverbStringBuilds == 0;

            if (auto param = studio_ui::findParamById(*reverb, "decaySec"))
                param->setParameter(5.0f, juce::sendNotificationSync);
            counters.reset();
            paintComponent(view);
            rebuildOk = counters.reverbPathBuilds == 1 && counters.reverbStringBuilds == 2;
        }

        check("P4 U3-21 two identical reverb paints rebuild no decay path or labels",
              cachedOk);
        check("P4 U3-21 a changed decay rebuilds the path and both labels once", rebuildOk);
    }

    // U3-22: the two LFO paths are reused; only a phase or knob change rebuilds them.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioModulationPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* mod = dynamic_cast<StudioModulationPlugin*>(pluginPtr.get());
        bool cachedOk = false;
        bool phaseOk = false;

        if (mod != nullptr) {
            StudioModulationEditorView view(*mod, laf);
            view.setSize(640, 420);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.modulationPathBuilds == 0;

            view.setVisualPhaseForTests(0.3f);
            counters.reset();
            paintComponent(view);
            phaseOk = counters.modulationPathBuilds == 1;
        }

        check("P4 U3-22 two identical modulation paints rebuild no LFO paths", cachedOk);
        check("P4 U3-22 a phase step rebuilds the LFO path pair once", phaseOk);
    }

    // U4-02: the meter readouts are formatted once per changed value, never twice per paint.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioMeterPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* meter = dynamic_cast<StudioMeterPlugin*>(pluginPtr.get());
        bool cachedOk = false;
        bool idleOk = false;
        int initialBuilds = 0;

        if (meter != nullptr) {
            StudioMeterEditorView view(*meter, laf);
            view.setSize(680, 460);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            initialBuilds = counters.meterStringBuilds;
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.meterStringBuilds == 0;

            view.runTimerTickForTests();
            view.runTimerTickForTests();
            idleOk = counters.meterStringBuilds == 0;
        }

        check("P4 U4-02 two identical meter paints format no readout strings", cachedOk);
        check("P4 U4-02 two idle meter ticks format no readout strings"
                  " initial=" + juce::String(initialBuilds),
              idleOk && initialBuilds >= 4);
    }

    // U4-07: a meter-card repaint draws only that card and formats no parameter strings.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, ChannelDynamicsPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(pluginPtr.get());
        bool clipOk = false;

        if (dynamics != nullptr) {
            ChannelDynamicsEditorView view(*dynamics, laf);
            view.setSize(760, 480);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            counters.reset();
            const auto meterCard = view.getMeterCardBoundsForTests();
            paintClipped(view, meterCard);
            clipOk = ! meterCard.isEmpty()
                     && counters.dynamicsCardPaints == 1
                     && counters.dynamicsParamStringBuilds == 0;
        }

        check("P4 U4-07 a meter-card dynamics repaint draws one card and no param strings",
              clipOk);
    }

    // U4-09: the limiter's gain reduction string is cached.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, MasterLimiterPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* limiter = dynamic_cast<MasterLimiterPlugin*>(pluginPtr.get());
        bool cachedOk = false;
        int initialBuilds = 0;

        if (limiter != nullptr) {
            MasterLimiterEditorView view(*limiter, laf);
            view.setSize(640, 420);
            view.resized();
            paintComponent(view);

            auto& counters = pluginViewCounters();
            initialBuilds = counters.limiterGrStringBuilds;
            counters.reset();
            paintComponent(view);
            paintComponent(view);
            cachedOk = counters.limiterGrStringBuilds == 0;
        }

        check("P4 U4-09 two identical limiter paints reformat no GR string"
                  " initial=" + juce::String(initialBuilds),
              cachedOk && initialBuilds >= 1);
    }

    // U3-16 / U4-11: generic editor rows format only when their value changed.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioFilterPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* filter = dynamic_cast<StudioFilterPlugin*>(pluginPtr.get());
        bool idleOk = false;
        bool changedOk = false;

        if (filter != nullptr) {
            GenericPluginEditorView view(*filter, laf, filter->getUndoManager());
            view.setSize(620, 420);
            view.resized();

            auto& counters = pluginViewCounters();
            counters.reset();
            for (int i = 0; i < 10; ++i)
                view.runTimerTickForTests();
            idleOk = counters.genericValueStrings == 0;

            if (auto param = studio_ui::findParamById(*filter, "cutoffHz"))
                param->setParameter(1200.0f, juce::sendNotificationSync);
            counters.reset();
            view.runTimerTickForTests();
            changedOk = counters.genericValueStrings == 1;
        }

        check("P4 U3-16 ten idle generic-editor ticks format no value strings", idleOk);
        check("P4 U3-16 a changed parameter formats exactly one value string", changedOk);
    }

    // U4-12: the FX panel syncs only when its display key changes.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, StudioFilterPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* filter = dynamic_cast<StudioFilterPlugin*>(pluginPtr.get());
        bool idleOk = false;
        bool changedOk = false;

        if (filter != nullptr) {
            TracktionFxPanelView view(*filter, laf, {}, false);
            view.setSize(620, 420);
            view.resized();

            auto& counters = pluginViewCounters();
            counters.reset();
            for (int i = 0; i < 10; ++i)
                view.runTimerTickForTests();
            idleOk = counters.fxPanelSyncCalls == 0;

            if (auto param = studio_ui::findParamById(*filter, "cutoffHz"))
                param->setParameter(950.0f, juce::sendNotificationSync);
            counters.reset();
            view.runTimerTickForTests();
            changedOk = counters.fxPanelSyncCalls == 1;
        }

        check("P4 U4-12 ten idle FX panel ticks do not sync from the plugin", idleOk);
        check("P4 U4-12 a changed parameter syncs the FX panel once", changedOk);
    }

    // U-15: the Quick Sampler polls without repainting, and repaints on a real change.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto pluginPtr = edit != nullptr ? createPlugin(*edit, QuickSamplerPlugin::xmlTypeName)
                                         : te::Plugin::Ptr {};
        auto* quick = dynamic_cast<QuickSamplerPlugin*>(pluginPtr.get());
        bool idleOk = false;
        bool changeOk = false;

        if (quick != nullptr) {
            QuickSamplerView view(*quick, laf);
            view.setSize(760, 460);
            view.resized();
            paintComponent(view);

            auto& counters = quickSamplerViewCounters();
            counters.reset();
            view.runTimerTickForTests();
            view.runTimerTickForTests();
            idleOk = counters.timerRepaints == 0 && counters.paintCalls == 0;

            quick->setPlayMode(1);
            view.runTimerTickForTests();
            changeOk = counters.timerRepaints == 1;
        }

        check("P4 U-15 two idle Quick Sampler ticks request no repaint", idleOk);
        check("P4 U-15 a changed play mode requests one Quick Sampler repaint", changeOk);
    }
}

} // namespace kantus::tests
