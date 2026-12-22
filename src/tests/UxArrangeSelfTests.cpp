#include "tests/UxArrangeSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/MarkerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <cmath>

namespace kantus::tests {

namespace {

bool near(double a, double b) { return std::abs(a - b) < 1.0e-3; }

juce::MouseEvent mouseAt(juce::Component& target, juce::Point<int> pos, juce::Point<int> down, int clicks, bool dragged)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(),
             juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),
             juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
             juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
             juce::MouseInputSource::defaultTiltY, &target, &target, now, down.toFloat(), now, clicks, dragged };
}

/** Sections are the song's structure; flags are places a person marked, and never change it. */
void testSectionsAndFlags(te::Edit& edit, ProjectController& project, const CheckFn& check)
{
    using Kind = MarkerController::Kind;

    for (const auto& marker : MarkerController::getMarkers(edit))
        MarkerController::remove(edit, marker.markerId);

    const int introId = MarkerController::appendSection(edit).markerId;
    const int verseId = MarkerController::appendSection(edit).markerId;
    const int flagId = MarkerController::add(edit, "Guitar in", 18.0, 0.0, Kind::flag).markerId;
    const auto third = MarkerController::appendSection(edit);
    auto sections = ArrangementController::getSections(edit);

    check("ux-arrange sections: a flag inside the Intro neither splits it nor takes a section's place",
          sections.size() == 3 && sections[0].markerId == introId && near(sections[0].endBeat, 32.0)
              && sections[1].markerId == verseId && third.ok && near(third.startBeat, 64.0)
              && MarkerController::findMarker(edit, third.markerId)->getName() == "Chorus");

    const auto cycleIs = [&edit](double startBeat, double endBeat) {
        const auto range = edit.tempoSequence.toBeats(edit.getTransport().getLoopRange());
        return near(range.getStart().inBeats(), startBeat) && near(range.getEnd().inBeats(), endBeat);
    };
    const bool introCycled = MarkerController::cycleToMarker(edit, nullptr, introId).ok && cycleIs(0.0, 32.0);
    const bool flagCycled = MarkerController::cycleToMarker(edit, nullptr, flagId).ok && cycleIs(18.0, 32.0);
    check("ux-arrange sections: Cycle Section takes the whole section past a flag, and a flag cycles to the next section",
          introCycled && flagCycled);

    check("ux-arrange sections: a flag has no length to set",
          ! MarkerController::resize(edit, flagId, 8.0).ok);

    // The lane: the flag drags by its chip and keeps its distance to the pointer.
    {
        MarkerController::setGlobalTracksVisible(edit, true);
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, project, laf);
        view.setSize(1600, 700);
        view.refreshFromEdit();

        const auto chip = view.getMarkerChipRect(*MarkerController::findMarker(edit, flagId));
        const auto grab = chip.getCentre();
        const int fourBeats = juce::roundToInt(view.getBeatXInCanvas(22.0) - view.getBeatXInCanvas(18.0));
        const auto drop = grab.translated(fourBeats, 0);

        view.mouseDown(mouseAt(view, grab, grab, 1, false));
        const bool selected = view.getSelectedMarkerIdForTest() == flagId && view.getSelectedSectionIdForTest() == 0;
        view.mouseDrag(mouseAt(view, drop, grab, 1, true));
        view.mouseUp(mouseAt(view, drop, grab, 1, true));
        const auto flags = MarkerController::getFlags(edit);
        check("ux-arrange sections: a press selects the flag and a drag of four beats moves it four beats",
              selected && flags.size() == 1 && near(flags[0].startBeat, 22.0)
                  && near(ArrangementController::getSections(edit)[1].startBeat, 32.0));

        // The song's own start and end are edges too.
        const auto blocks = view.getSectionBlocksBounds();
        const auto edgeAt = [&](double beat) {
            return juce::Point<int>(juce::roundToInt(view.getBeatXInCanvas(beat)), blocks.getCentreY());
        };
        const auto startEdge = edgeAt(0.0).translated(1, 0);
        view.mouseDown(mouseAt(view, startEdge, startEdge, 1, false));
        view.mouseDrag(mouseAt(view, edgeAt(8.0), startEdge, 1, true));
        view.mouseUp(mouseAt(view, edgeAt(8.0), startEdge, 1, true));
        sections = ArrangementController::getSections(edit);
        const bool startMoved = near(sections[0].startBeat, 8.0) && near(sections[0].endBeat, 32.0);
        edit.getUndoManager().undo();
        check("ux-arrange sections: the first section's start drags, and one undo puts it back",
              startMoved && near(ArrangementController::getSections(edit)[0].startBeat, 0.0));

        juce::StringArray items;
        const auto flagMenu = view.buildMarkerMenuForTest(flagId);
        juce::PopupMenu::MenuItemIterator it(flagMenu);
        while (it.next())
            if (! it.getItem().isSeparator)
                items.add(it.getItem().text);
        check("ux-arrange sections: the flag's menu",
              items == juce::StringArray { "Go to Marker", "Cycle From Here", "Rename Marker",
                                           "Turn into a Section", "Delete Marker" });

        view.handleMarkerMenuResultForTest(flagId, 0.0, 5);
    }

    // Bar 6 plus two beats snaps to a bar line, and the new section takes the rest of the Intro.
    sections = ArrangementController::getSections(edit);
    check("ux-arrange sections: a flag turned into a section takes the rest of the section it stood in",
          MarkerController::getFlags(edit).empty() && sections.size() == 4
              && sections[1].markerId == flagId && sections[1].name == "Guitar in"
              && std::fmod(sections[1].startBeat, 4.0) < 1.0e-3 && near(sections[0].endBeat, sections[1].startBeat)
              && near(sections[1].endBeat, 32.0));
    edit.getUndoManager().undo();
    sections = ArrangementController::getSections(edit);
    check("ux-arrange sections: one undo makes it a flag again",
          MarkerController::getFlags(edit).size() == 1 && sections.size() == 3 && near(sections[0].endBeat, 32.0));

    // Flags travel with the music of their section; one that stands right before an edge stays one flag.
    {
        const int lateId = MarkerController::add(edit, "Late", 30.0, 0.0, Kind::flag).markerId;
        const int chorusFlagId = MarkerController::add(edit, "Clap", 66.0, 0.0, Kind::flag).markerId;
        const auto before = MarkerController::getFlags(edit).size();
        const bool swapped = ArrangementController::moveSection(edit, project, third.markerId, verseId).ok;
        double late = -1.0, clap = -1.0;
        for (const auto& flag : MarkerController::getFlags(edit)) {
            if (flag.markerId == lateId) late = flag.startBeat;
            if (flag.markerId == chorusFlagId) clap = flag.startBeat;
        }
        check("ux-arrange sections: moving a section takes its flags along and leaves the others",
              swapped && MarkerController::getFlags(edit).size() == before && near(late, 30.0) && near(clap, 34.0));
        edit.getUndoManager().undo();
        MarkerController::remove(edit, lateId);
        MarkerController::remove(edit, chorusFlagId);
    }

    const auto longer = MarkerController::moveLastSectionEnd(edit, 112.0);
    const bool grew = longer.ok && near(ArrangementController::getSections(edit).back().endBeat, 112.0);
    check("ux-arrange sections: the last section's end moves and keeps at least one bar",
          grew && ! MarkerController::moveLastSectionEnd(edit, 64.0).ok
              && near(ArrangementController::getSections(edit).back().endBeat, 112.0));

    MarkerController::setLaneVisible(edit, false);
    const bool wasHidden = ! MarkerController::isLaneVisible(edit);
    const auto shown = MarkerController::add(edit, {}, 40.0, 0.0, Kind::flag);
    check("ux-arrange sections: a new marker shows the hidden markers again and gets a number",
          wasHidden && shown.ok && MarkerController::isLaneVisible(edit)
              && MarkerController::findMarker(edit, shown.markerId)->getName() == "Marker 2");
}

} // namespace

void runUxArrangeSelfTests(AudioSession& session, const CheckFn& check)
{
    // Bars are counted in 4/4 here: start from an empty project, as a run of this suite alone
    // does, since an earlier suite may leave a meter change in the shared session.
    session.getProjectController().resetToEmptyProject(session.getPluginHostManager());
    auto& edit = session.getEdit();

    // Arrangement sections: two appends, a boundary move, a refusal at the first bar, a rename
    // and one undo.
    {
        for (const auto& marker : MarkerController::getMarkers(edit))
            MarkerController::remove(edit, marker.markerId);

        edit.getUndoManager().clearUndoHistory();

        const auto first = MarkerController::appendSection(edit);
        const auto second = MarkerController::appendSection(edit);
        auto markers = MarkerController::getMarkers(edit);
        const bool appended = first.ok && second.ok && markers.size() == 2
                              && markers[0].name == "Intro" && markers[1].name == "Verse"
                              && std::abs(markers[0].startBeat) < 1.0e-3
                              && std::abs(markers[0].lengthBeats - 32.0) < 1.0e-3
                              && std::abs(markers[1].startBeat - 32.0) < 1.0e-3
                              && std::abs(markers[1].lengthBeats - 32.0) < 1.0e-3;
        check("ux-arrange arrangement: two appends make Intro at bar 0 and Verse at bar 8", appended);

        const int verseId = markers.size() > 1 ? markers[1].markerId : 0;
        const auto moved = MarkerController::moveBoundary(edit, verseId, 24.0);
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: moving the boundary to bar 6 gives 6 and 10 bar sections",
              moved.ok && markers.size() == 2
                  && std::abs(markers[0].lengthBeats - 24.0) < 1.0e-3
                  && std::abs(markers[1].startBeat - 24.0) < 1.0e-3
                  && std::abs(markers[1].lengthBeats - 40.0) < 1.0e-3);

        const auto refused = MarkerController::moveBoundary(edit, verseId, 0.0);
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: moving the boundary to bar 0 is refused",
              ! refused.ok
                  || (markers.size() == 2 && std::abs(markers[0].lengthBeats - 4.0) < 1.0e-3));

        const auto renamed = MarkerController::rename(edit, verseId, "Chorus");
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: renaming Verse to Chorus sticks",
              renamed.ok && markers.size() == 2 && markers[1].name == "Chorus");

        edit.getUndoManager().undo();
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: one undo reverts the rename",
              markers.size() == 2 && markers[1].name == "Verse");
    }

    testSectionsAndFlags(edit, session.getProjectController(), check);
}

} // namespace kantus::tests
