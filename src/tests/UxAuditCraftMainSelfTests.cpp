#include "tests/UxAuditCraftMainSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ExportController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/ControlBarModel.h"
#include "ui/MainComponent.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/tokens/norma_core.hpp"

#include <cmath>
#include <set>

namespace kantus::tests {
namespace {

int targetSize()
{
    return static_cast<int>(norma::core::space::s24);
}

int arrangeMinHeight()
{
    return static_cast<int>(norma::core::space::s48 * 4.0f + norma::core::space::s8);
}

int defaultDockHeight()
{
    return static_cast<int>(norma::core::space::s48 * 8.75f);
}

} // namespace

int runUxAuditCraftMainSelfTests(AudioSession& session,
                                 const std::function<void(const juce::String&, bool)>& report)
{
    int failures = 0;
    auto check = [&report, &failures](const juce::String& name, bool ok) {
        report("UX audit craft main: " + name, ok);
        if (!ok)
            ++failures;
    };

    // 1. The arrange keeps its minimum height with the mixer docked at 1024x680.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1024, 680);
        view.toggleMixerPane();
        check("arrange keeps minimum height at 1024x680 with the mixer docked",
              view.getArrangeBoundsForTest().getHeight() >= arrangeMinHeight()
                  && !view.getBottomDockBoundsForTest().isEmpty());
    }

    // 2. The dock is 420 px at large sizes, and its splitter hit zone is at least 24 px tall.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setBottomDockHeightForTest(defaultDockHeight());
        view.setSize(1920, 1080);
        view.toggleMixerPane();
        check("bottom dock keeps its 420 px height at 1920x1080",
              view.getBottomDockBoundsForTest().getHeight() == defaultDockHeight());
        check("dock splitter hit zone is at least 24 px tall",
              view.getDockSplitterBoundsForTest().getHeight() >= targetSize());
        view.setBottomDockHeightForTest(defaultDockHeight());
    }

    // 3. Dragging the divider changes the dock height, and the height survives a new window.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1024, 680);
        view.toggleMixerPane();
        view.setBottomDockHeightForTest(defaultDockHeight());
        const int startHeight = view.getBottomDockBoundsForTest().getHeight();
        view.moveDockSplitterForTest(80);
        const int shrunk = view.getBottomDockBoundsForTest().getHeight();
        view.moveDockSplitterForTest(-40);
        const int grown = view.getBottomDockBoundsForTest().getHeight();
        check("dragging the divider down shrinks the dock and up grows it",
              shrunk == startHeight - 80 && grown == startHeight - 40);

        MainComponent reopened(session);
        reopened.setHeadlessDialogMode(true);
        reopened.setSize(1024, 680);
        reopened.toggleMixerPane();
        check("dock height survives a new window on the same project",
              reopened.getBottomDockBoundsForTest().getHeight() == grown);
        view.setBottomDockHeightForTest(defaultDockHeight());
    }

    // 4. With every control bar item on, the More menu lists exactly the hidden items at 1024 wide.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setControlBarConfig(ControlBarModel::Config::allEnabled());
        view.setSize(1024, 680);
        const auto hidden = view.getHiddenControlBarItemsForTest();
        bool hiddenHaveNoBounds = !hidden.isEmpty();
        for (const auto& id : hidden)
            hiddenHaveNoBounds = hiddenHaveNoBounds && view.getControlBarItemBounds(id).isEmpty();
        check("control bar hides items with every item on at 1024 wide",
              !hidden.isEmpty() && hiddenHaveNoBounds);
        check("More menu lists exactly the hidden items at 1024 wide",
              view.buildOverflowMenuForTest().getNumItems() == hidden.size());
        check("More button shows when items are hidden",
              !view.getControlBarItemBounds("more").isEmpty());
        // Every item fitted at 1920 until the Komites pill and the Jam button joined the bar;
        // with all 25 on, the full set now needs a QHD-wide window.
        view.setSize(2560, 1440);
        check("More menu is empty at 2560 wide",
              view.getHiddenControlBarItemsForTest().isEmpty()
                  && view.buildOverflowMenuForTest().getNumItems() == 0
                  && view.getControlBarItemBounds("more").isEmpty());
        view.setControlBarConfig(ControlBarModel::Config::defaults());
    }

    // 4b. The bar a project starts with (the defaults plus the Komites pill) hides
    //     nothing at 1600 wide; live-ui main checks it down to 1280. Below that, Master Volume
    //     goes to More first (the LCD stays centred, as in Logic).
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1600, 900);
        const auto config = view.getControlBarConfig();
        check("the starting bar shows the Komites pill, and no Jam button",
              config.isEnabled("komitesLive") && ControlBarModel::findSpec("komitesJam") == nullptr);
        check("the starting bar hides nothing at 1600 wide",
              view.getHiddenControlBarItemsForTest().isEmpty()
                  && view.getControlBarItemBounds("more").isEmpty()
                  && !view.getControlBarItemBounds("komitesLive").isEmpty());
    }

    // 5. The LCD menu hit zone is at least 24 px in both directions.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1024, 680);
        const auto hit = view.getLcdMenuHitBoundsForTest();
        check("LCD menu hit zone is at least 24 px",
              hit.getWidth() >= targetSize() && hit.getHeight() >= targetSize());
    }

    // 6. Walking focus from the first control reaches the Library search and the bottom tabs.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1024, 680);
        view.toggleLibraryPane();
        view.toggleMixerPane();
        juce::KeyboardFocusTraverser traverser;
        auto* start = view.getFocusTargetForTest("library");
        std::set<juce::Component*> reached;
        auto* current = start;
        for (int step = 0; step < 5000 && current != nullptr; ++step) {
            current = traverser.getNextComponent(current);
            if (current == start || current == nullptr)
                break;
            reached.insert(current);
        }
        check("keyboard focus reaches the Library search",
              reached.count(view.getFocusTargetForTest("librarySearch")) == 1);
        check("keyboard focus reaches the bottom Mixer tab",
              reached.count(view.getFocusTargetForTest("bottomMixerTab")) == 1);
        check("keyboard focus reaches the bottom Piano Roll tab",
              reached.count(view.getFocusTargetForTest("bottomPianoRollTab")) == 1);
        // The traverser skips hidden and disabled controls, so only ask for the ones on screen.
        auto reachedIfAvailable = [&reached](juce::Component* c) {
            return c == nullptr || !c->isVisible() || !c->isEnabled() || reached.count(c) == 1;
        };
        check("keyboard focus reaches the tuner and More controls",
              reachedIfAvailable(view.getFocusTargetForTest("tuner"))
                  && reachedIfAvailable(view.getFocusTargetForTest("more")));
    }

    // UI34 C.4: the Inspector shows its two strips side by side, and the fader keeps at
    // least 40 percent of the strip at the Inspector and full Mixer sizes.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1440, 900);
        view.resized();

        const auto trackStrip = view.getInspectorTrackStripBoundsForTest();
        const auto masterStrip = view.getInspectorMasterStripBoundsForTest();
        const int stripGap = static_cast<int>(std::lround(norma::core::space::s8));

        check("the Inspector strips sit side by side and share one top",
              !trackStrip.isEmpty() && !masterStrip.isEmpty()
                  && trackStrip.getY() == masterStrip.getY()
                  && masterStrip.getX() - trackStrip.getRight() == stripGap);
        check("the Inspector strips share one height and width",
              trackStrip.getHeight() == masterStrip.getHeight()
                  && trackStrip.getWidth() == masterStrip.getWidth());

        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController project(session.getEngine(), *editPtr);
        PluginHostManager host(session.getEngine());
        ChannelStripComponent strip(*editPtr, host, project, view.getLookAndFeelForTest(), false);
        strip.setTrack(project.addAudioTrack("C4 fader room"));

        const auto inspectorLayout = strip.computeLayoutForTest(
            { 0, 0, trackStrip.getWidth(), trackStrip.getHeight() });
        check("the fader keeps at least 40 percent of the Inspector strip",
              trackStrip.getHeight() > 0
                  && inspectorLayout.faderRect.getHeight() * 5 >= trackStrip.getHeight() * 2);

        const int mixerH = static_cast<int>(std::lround(norma::core::space::s48 * 10.0f));
        const auto mixerLayout = strip.computeLayoutForTest({ 0, 0, 160, mixerH });
        check("the fader keeps at least 40 percent of a full-height Mixer strip",
              mixerLayout.faderRect.getHeight() * 5 >= mixerH * 2);
    }

    // 7. A finished bounce goes to the notice strip, and a failed one names its reason there.
    {
        MainComponent view(session);
        view.setHeadlessDialogMode(true);
        view.setSize(1024, 680);

        ExportOutcome success;
        success.success = true;
        success.files = { juce::File("/tmp/Kantus-Bounce.wav"), juce::File("/tmp/Kantus-Bounce-2.wav") };
        view.announceBounceOutcome(success);
        check("Bounce complete goes to the notice strip",
              view.getLastNoticeForTest() == "Bounce complete. Bounced 2 files.");

        success.turnedDownDb = 1.43;
        success.measured = true;
        view.announceBounceOutcome(success);
        check("The notice says how far the stems were turned down, and leaves the last one's loudness out",
              view.getLastNoticeForTest()
                  == "Bounce complete. Bounced 2 files. All turned down 1.4 dB, so no peak is cut off.");

        ExportOutcome failure;
        failure.success = false;
        failure.error = "The disk is full.";
        view.announceBounceOutcome(failure);
        check("Bounce failed goes to the notice strip with the reason",
              view.getLastNoticeForTest() == "Bounce failed. The disk is full.");
    }

    return failures;
}

} // namespace kantus::tests
