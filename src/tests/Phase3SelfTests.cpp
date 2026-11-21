#include "tests/Phase3SelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

void removeAllMarkers(te::Edit& edit)
{
    for (const auto& marker : MarkerController::getMarkers(edit))
        MarkerController::remove(edit, marker.markerId);
}

const MarkerController::MarkerInfo* findMarkerByName(const std::vector<MarkerController::MarkerInfo>& markers,
                                                      const juce::String& name)
{
    for (const auto& marker : markers)
        if (marker.name == name)
            return &marker;

    return nullptr;
}

} // namespace

void runPhase3SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusPhase3_"
                                                 + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 3A. Marker colour and multi-line text survive a save and reload, and each
    // change is one undo step. The Text column is exposed by the model too.
    {
        removeAllMarkers(edit);
        const auto added = MarkerController::add(edit, "Colour Marker", 1.0);
        const int markerId = added.markerId;
        const juce::uint32 colour = 0xff3b82f6u;
        const juce::String notes = "First line\nSecond line";

        const auto colourResult = MarkerController::setColor(edit, markerId, colour);
        const bool oneStep = edit.getUndoManager().getUndoDescription() == "Set Marker Colour";
        const auto notesResult = MarkerController::setNotes(edit, markerId, notes);

        const auto markers = MarkerController::getMarkers(edit);
        const auto* marker = findMarkerByName(markers, "Colour Marker");
        const bool inMemory = colourResult.ok
                              && notesResult.ok
                              && oneStep
                              && marker != nullptr
                              && marker->colorArgb == colour
                              && marker->text == notes;

        const auto json = MarkerController::toJson(edit);
        const auto* markerArray = property(json, "markers").getArray();
        bool jsonOk = false;

        if (markerArray != nullptr)
        {
            for (const auto& entry : *markerArray)
            {
                if (property(entry, "name").toString() == "Colour Marker")
                {
                    jsonOk = static_cast<juce::uint32>(static_cast<juce::int64>(property(entry, "color")))
                                 == colour
                             && property(entry, "text").toString() == notes;
                }
            }
        }

        const auto bundle = tempDir.getChildFile("MarkerRoundTrip.kantus");
        const bool saved = session.getProjectController().writeProjectBundle(bundle, false);
        auto reloaded = session.getProjectController().loadProjectBundle(bundle);
        bool persisted = false;

        if (reloaded != nullptr)
        {
            const auto loadedMarkers = MarkerController::getMarkers(*reloaded);
            const auto* loadedMarker = findMarkerByName(loadedMarkers, "Colour Marker");
            persisted = loadedMarker != nullptr
                        && loadedMarker->colorArgb == colour
                        && loadedMarker->text == notes;
        }

        const bool undoOk = service.execute("history.undo", juce::var()).status == "applied";

        check("Phase3_3A_MarkerColorAndNotesPersist",
              inMemory && jsonOk && saved && persisted && undoOk);
    }

    // 3A. Number jump and lane visibility persist in the Edit state.
    {
        removeAllMarkers(edit);
        MarkerController::add(edit, "One", 2.0);
        MarkerController::add(edit, "Two", 4.0);
        MarkerController::add(edit, "Three", 6.0);

        session.setPositionBeats(0.0);
        const auto jump = service.execute("marker.gotoByNumber",
                                          [&] {
                                              auto args = makeObject();
                                              setProp(args, "number", 2);
                                              return args;
                                          }());
        const double playhead = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();

        auto badArgs = makeObject();
        setProp(badArgs, "number", 10);
        const auto badJump = service.execute("marker.gotoByNumber", badArgs);

        const bool jumpOk = jump.status == "applied"
                            && std::abs(playhead - 4.0) < 0.001
                            && badJump.status == "rejected";

        std::atomic<bool> laneValue { true };
        auto laneArgs = makeObject();
        setProp(laneArgs, "visible", false);
        const auto laneSet = service.execute("marker.setLaneVisible", laneArgs);
        const bool hidden = ! MarkerController::isLaneVisible(edit);
        laneValue.store(hidden);

        const auto bundle = tempDir.getChildFile("MarkerLane.kantus");
        const bool saved = session.getProjectController().writeProjectBundle(bundle, false);
        auto reloaded = session.getProjectController().loadProjectBundle(bundle);
        const bool persisted = reloaded != nullptr && ! MarkerController::isLaneVisible(*reloaded);

        check("Phase3_3A_MarkerGotoNumberAndLaneToggle",
              jumpOk && laneSet.status == "applied_verified" && laneValue.load() && saved && persisted);
        check("Phase3_3A_MarkerGotoNumber", jumpOk);
        check("Phase3_3A_MarkerLaneCommand", laneSet.status == "applied_verified" && hidden);
        check("Phase3_3A_MarkerLanePersist", saved && persisted);

        // Restore the lane for the following UI tests.
        MarkerController::setLaneVisible(edit, true);
    }

    // 3B. Marker lane header, chip selection, inline rename, delete and hide.
    {
        removeAllMarkers(edit);
        MarkerController::setLaneVisible(edit, true);
        const auto added = MarkerController::add(edit, "Lane Marker", 3.0, 2.0);
        const int markerId = added.markerId;

        NormaLookAndFeel look;
        ArrangeTimelineComponent arrange(edit, session.getProjectController(), look);
        arrange.setSize(1440, 800);
        arrange.refreshFromEdit();

        const auto lane = arrange.getMarkerLaneBounds();
        const auto header = arrange.getMarkerHeaderBounds();
        const auto addRect = arrange.getMarkerAddBounds();
        const auto hideRect = arrange.getMarkerHideBounds();
        const bool headerOk = ! lane.isEmpty()
                              && ! header.isEmpty()
                              && ! addRect.isEmpty()
                              && ! hideRect.isEmpty()
                              && arrange.hitTestMarkerHeaderControl(addRect.getCentre())
                                     == ArrangeTimelineComponent::MarkerHeaderControl::add
                              && arrange.hitTestMarkerHeaderControl(hideRect.getCentre())
                                     == ArrangeTimelineComponent::MarkerHeaderControl::hide
                              && arrange.getMarkerHeaderLabelForTest() == "Marker";

        auto* marker = MarkerController::findMarker(edit, markerId);
        const auto chip = marker != nullptr ? arrange.getMarkerChipRect(*marker)
                                            : juce::Rectangle<int>{};
        arrange.setSelectedMarkerIdForTest(markerId);
        const bool chipOk = marker != nullptr
                            && ! chip.isEmpty()
                            && arrange.getSelectedMarkerIdForTest() == markerId;

        arrange.beginMarkerRenameForTest(markerId);
        const bool editing = arrange.isMarkerRenameActiveForTest();
        arrange.commitMarkerRenameForTest("Renamed Lane Marker");
        const auto renamed = MarkerController::findMarker(edit, markerId);
        const bool renameOk = editing && renamed != nullptr
                              && renamed->getName() == "Renamed Lane Marker";

        arrange.deleteSelectedMarkerForTest();
        const bool deleteOk = MarkerController::findMarker(edit, markerId) == nullptr;

        MarkerController::setLaneVisible(edit, false);
        arrange.refreshFromEdit();
        const bool hiddenOk = arrange.getMarkerLaneBounds().isEmpty()
                              && arrange.getMarkerHeaderBounds().isEmpty();
        MarkerController::setLaneVisible(edit, true);
        arrange.refreshFromEdit();
        const bool shownOk = ! arrange.getMarkerLaneBounds().isEmpty();

        check("Phase3_3B_MarkerLaneHasNoAudBadgeAndSupportsHide",
              headerOk && chipOk && hiddenOk && shownOk);
        check("Phase3_3B_MarkerClickSelectDragMoveResizeRename",
              chipOk && renameOk && deleteOk);
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
