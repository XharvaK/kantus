#include "tests/UxAuditParityListSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/RightPaneHost.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

// List Editor tabs: 0 Event, 1 Marker, 2 Tempo, 3 Signature.
constexpr int kMarkerTab = 1;
constexpr int kTempoTab = 2;

} // namespace

int runUxAuditParityListSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& report)
{
    int failures = 0;

    auto check = [&](const juce::String& name, bool ok) {
        report(name, ok);
        if (!ok)
            ++failures;
    };

    // Tempo: a typed value applies in place, as one named undo step, and undoes cleanly.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel look;
        RightPaneHost host(*edit, controller, look);
        host.setSize(360, 720);
        host.openPane(RightPaneHost::Pane::lists);
        host.showListTab(kTempoTab);

        TempoMapController map(*edit);
        auto& um = edit->getUndoManager();
        const double startBpm = map.getBpmAtBeat(0.0);

        const bool began = host.beginCellEditForTest(0, 2);
        host.setCellEditorTextForTest("90");
        const bool committed = host.commitCellEditForTest();
        const bool changed = std::abs(map.getBpmAtBeat(0.0) - 90.0) < 0.01;
        const bool namedStep = um.getUndoDescription() == "Edit Tempo";

        um.undo();
        const bool undone = std::abs(map.getBpmAtBeat(0.0) - startBpm) < 0.01;

        check("UX audit parity list: a tempo typed in its cell changes the tempo", began && committed && changed);
        check("UX audit parity list: a cell commit is one named undo step that undoes cleanly",
              namedStep && undone);

        // Committing the text that is already there adds no undo step.
        const auto undoMark = um.getUndoDescription();
        const bool reopened = host.beginCellEditForTest(0, 2);
        const bool closedUnchanged = host.commitCellEditForTest();
        check("UX audit parity list: committing unchanged text adds no undo step",
              reopened && closedUnchanged && um.getUndoDescription() == undoMark);

        // An out-of-range tempo keeps the editor open and says why.
        host.beginCellEditForTest(0, 2);
        host.setCellEditorTextForTest("5");
        const bool closedInvalid = host.commitCellEditForTest();
        const auto reason = host.getCellEditorTooltipForTest();

        check("UX audit parity list: an invalid tempo keeps the cell editor open",
              !closedInvalid && host.isCellEditorShowingForTest());
        check("UX audit parity list: an invalid tempo shows its reason as the tooltip",
              reason.contains("BPM") && reason.contains("20"));

        // Escape cancels whatever was typed.
        host.setCellEditorTextForTest("150");
        host.cancelCellEditForTest();
        check("UX audit parity list: Escape cancels the cell edit with no change",
              !host.isCellEditorShowingForTest() && std::abs(map.getBpmAtBeat(0.0) - startBpm) < 0.01);

        // The first tempo's position is locked: a notice, not an alert, and no editor.
        juce::String notice;
        host.onNotice = [&notice](const juce::String& text) { notice = text; };
        const bool lockedOpened = host.beginCellEditForTest(0, 1);

        check("UX audit parity list: the locked first tempo position sends a notice and opens no editor",
              !lockedOpened && notice.isNotEmpty() && !host.isCellEditorShowingForTest());
    }

    // Markers: a name edits in the cell, and a header click sorts ascending, then descending.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel look;
        RightPaneHost host(*edit, controller, look);
        host.setSize(360, 720);
        host.openPane(RightPaneHost::Pane::lists);

        MarkerController::add(*edit, "Bravo", 8.0);
        MarkerController::add(*edit, "Alpha", 4.0);
        host.showListTab(kMarkerTab);

        // Default view: position ascending, so Alpha (beat 4) comes first.
        const bool positionDefault = host.getRowTextForTest(0, 1) == "Alpha";

        auto& um = edit->getUndoManager();
        const auto undoMark = um.getUndoDescription();

        host.clickHeaderForTest(1);
        const bool ascending = host.getRowTextForTest(0, 1) == "Alpha";

        host.clickHeaderForTest(1);
        const bool descending = host.getRowTextForTest(0, 1) == "Bravo";

        check("UX audit parity list: the marker list opens in position order", positionDefault);
        check("UX audit parity list: a header click sorts ascending, then descending",
              ascending && descending);
        check("UX audit parity list: sorting adds no undo step", um.getUndoDescription() == undoMark);

        const bool began = host.beginCellEditForTest(1, 1);
        host.setCellEditorTextForTest("Chorus");
        const bool committed = host.commitCellEditForTest();

        check("UX audit parity list: a marker name renames in its cell",
              began && committed && host.getRowTextForTest(0, 1) == "Chorus");
    }

    return failures;
}

} // namespace kantus::tests
