#include "tests/UxAuditArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

class ArrangeAuditFixture {
public:
    explicit ArrangeAuditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine)),
          controller(engine, *edit)
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

te::MidiClip* createAuditClip(te::Edit& edit, te::AudioTrack& track, double startBeat, double lengthBeats)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    edit.getUndoManager().beginNewTransaction("UX audit arrange clip");
    auto clip = track.insertMIDIClip("Audit Clip", { start, end }, nullptr);
    return clip.get();
}

bool nearly(double a, double b) noexcept
{
    return std::abs(a - b) < 1.0e-3;
}

double startBeatOf(const te::Clip& clip)
{
    return clip.getStartBeat().inBeats();
}

double lengthBeatOf(const te::Clip& clip)
{
    return clip.getLengthInBeats().inBeats();
}

} // namespace

int runUxAuditArrangeSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    // 1. No Overlap trims the neighbour once a body move ends, and one undo step reverts both.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        auto* track = controller.addMidiTrack("UX audit arrange no overlap");
        auto* a = track != nullptr ? createAuditClip(edit, *track, 0.0, 4.0) : nullptr;
        auto* b = track != nullptr ? createAuditClip(edit, *track, 4.0, 4.0) : nullptr;
        controller.setDragModePolicy(DragModePolicy::noOverlap);

        const bool moved = a != nullptr && b != nullptr && view.dragClipForTest(*a, 2.0);
        const bool trimmed = moved
                             && nearly(startBeatOf(*a), 2.0)
                             && nearly(startBeatOf(*b), 6.0) && nearly(lengthBeatOf(*b), 2.0);
        report("UX audit arrange: No Overlap trims the neighbour after a body move", trimmed);

        const bool sameStep = trimmed && edit.getUndoManager().getUndoDescription() == "Move Regions";
        if (sameStep)
            edit.getUndoManager().undo();
        const bool reverted = sameStep
                              && nearly(startBeatOf(*a), 0.0)
                              && nearly(startBeatOf(*b), 4.0) && nearly(lengthBeatOf(*b), 4.0);
        report("UX audit arrange: No Overlap move and trim share one undo step", reverted);
    }

    // 2. Shuffle Left closes the gap when a region is deleted.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        auto* track = controller.addMidiTrack("UX audit arrange shuffle");
        auto* a = track != nullptr ? createAuditClip(edit, *track, 0.0, 4.0) : nullptr;
        auto* b = track != nullptr ? createAuditClip(edit, *track, 4.0, 4.0) : nullptr;
        controller.setDragModePolicy(DragModePolicy::shuffleLeft);

        if (a != nullptr && b != nullptr) {
            view.selectSingleClip(a->itemID);
            view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        }

        report("UX audit arrange: Delete under Shuffle Left closes the gap",
               a != nullptr && b != nullptr && te::findClipForID(edit, a->itemID) == nullptr
                   && nearly(startBeatOf(*b), 0.0));
    }

    // 3. Delete after a marker press and a region selection removes the region and keeps the marker.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        auto* track = controller.addMidiTrack("UX audit arrange marker");
        auto* clip = track != nullptr ? createAuditClip(edit, *track, 0.0, 4.0) : nullptr;
        const auto marker = MarkerController::add(edit, "Audit Marker", 8.0);

        if (clip != nullptr && marker.ok) {
            const auto clipId = clip->itemID;
            view.setSelectedMarkerIdForTest(marker.markerId);
            view.selectSingleClip(clipId);
            view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));

            const bool regionGone = te::findClipForID(edit, clipId) == nullptr;
            const bool markerKept = MarkerController::findMarker(edit, marker.markerId) != nullptr;
            report("UX audit arrange: Delete after a marker and a region selection removes the region and keeps the marker",
                   regionGone && markerKept);

            view.setSelectedMarkerIdForTest(marker.markerId);
            view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
            report("UX audit arrange: Delete removes a marker that is the current selection",
                   MarkerController::findMarker(edit, marker.markerId) == nullptr);
        } else {
            report("UX audit arrange: Delete after a marker and a region selection removes the region and keeps the marker", false);
        }
    }

    // 4. Double-click removal on a Pan lane removes the pan point and leaves volume points alone.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);

        auto* track = controller.addMidiTrack("UX audit arrange pan lane");
        bool panOk = false;

        if (track != nullptr) {
            AutomationController automation(edit);
            const auto params = AutomationController::collectParameters(*track);
            AutomationController::ParameterRef volumeRef;
            AutomationController::ParameterRef panRef;

            for (const auto& ref : params) {
                if (ref.isVolume && ref.parameter != nullptr)
                    volumeRef = ref;
                if (ref.isPan && ref.parameter != nullptr)
                    panRef = ref;
            }

            if (volumeRef.parameter != nullptr && panRef.parameter != nullptr) {
                view.setAutomationVisible(true);
                view.setActiveAutomationParameterForTrack(*track, panRef.parameter->paramID);
                view.resized();
                view.refreshFromEdit();

                automation.addPoint(*volumeRef.parameter, 2.0, 0.75f);
                automation.addPoint(*panRef.parameter, 2.0, 0.5f);

                const auto volumeBefore = automation.getPoints(*volumeRef.parameter).size();
                const bool removed = view.removeAutomationPointAtForTest(*track, 2.0, 0.5f);
                const auto panAfter = automation.getPoints(*panRef.parameter).size();
                const auto volumeAfter = automation.getPoints(*volumeRef.parameter).size();
                panOk = removed && panAfter == 0 && volumeAfter == volumeBefore && volumeBefore == 1;
            }
        }

        report("UX audit arrange: Double-click removal on a Pan lane removes only the pan point", panOk);
    }

    // 5. Region scope removes a clip-local point and leaves the track curve untouched.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);

        auto* track = controller.addMidiTrack("UX audit arrange region scope");
        auto* clip = track != nullptr ? createAuditClip(edit, *track, 0.0, 8.0) : nullptr;
        bool regionOk = false;

        if (clip != nullptr) {
            AutomationController automation(edit);
            const auto params = AutomationController::collectParameters(*track);
            AutomationController::ParameterRef volumeRef;

            for (const auto& ref : params) {
                if (ref.isVolume && ref.parameter != nullptr)
                    volumeRef = ref;
            }

            if (volumeRef.parameter != nullptr) {
                AutomationController::RegionPoint regionPoint;
                regionPoint.beat = 1.0;
                regionPoint.value = 0.5f;
                regionPoint.curve = 0.0f;

                const bool written = AutomationController::setRegionPoints(
                    *clip, volumeRef.parameter->paramID, { regionPoint }, "UX audit arrange region point");
                automation.addPoint(*volumeRef.parameter, 3.0, 0.5f);

                view.setAutomationVisible(true);
                view.setAutomationScope(ArrangeTimelineComponent::AutomationScope::region);
                view.resized();
                view.refreshFromEdit();

                const bool removed = written && view.removeAutomationPointAtForTest(*track, 1.0, 0.5f);
                const auto regionAfter = AutomationController::getRegionPoints(*clip, volumeRef.parameter->paramID);
                const auto trackAfter = automation.getPoints(*volumeRef.parameter).size();
                regionOk = removed && regionAfter.empty() && trackAfter == 1;
            }
        }

        report("UX audit arrange: Region scope removes the clip point and leaves the track curve alone", regionOk);
    }

    // 5b. In the automation view a click on a region adds a point; only its name selects it.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);

        auto* track = controller.addMidiTrack("UX audit arrange curve clicks");
        auto* clip = track != nullptr ? createAuditClip(edit, *track, 0.0, 8.0) : nullptr;
        const auto volume = track != nullptr ? AutomationController(edit).getActiveAutomationParameter(*track)
                                             : AutomationController::ParameterRef();
        bool pointAdded = false, doubleClickKeepsIt = false, nameSelects = false, secondDoubleClickRemovesIt = false;

        if (clip != nullptr && volume.parameter != nullptr) {
            view.setAutomationVisible(true);
            view.resized();
            view.refreshFromEdit();

            const auto lane = view.getTrackLaneBounds(te::getAudioTracks(edit).indexOf(track));
            const auto press = [&view](juce::Point<int> at, int clicks) {
                const auto now = juce::Time::getCurrentTime();
                const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), at.toFloat(), {},
                                             1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &view, &view, now, at.toFloat(), now,
                                             clicks, false);
                view.mouseDown(event);
                view.mouseUp(event);
                if (clicks == 2)
                    view.mouseDoubleClick(event);
            };
            const auto points = [&] { return AutomationController(edit).getPoints(*volume.parameter).size(); };
            const int x = juce::roundToInt(view.getBeatXInCanvas(4.0));
            const juce::Point<int> body(x, lane.getBottom() - 8), name(x, lane.getY() + 6);

            press(body, 1);
            pointAdded = points() == 1 && !view.isClipSelectedForTest(clip->itemID);
            press(body, 2);
            doubleClickKeepsIt = points() == 1;
            press(body, 1);
            press(body, 2);
            secondDoubleClickRemovesIt = points() == 0;
            press(name, 1);
            nameSelects = points() == 0 && view.isClipSelectedForTest(clip->itemID);
        }

        report("UX audit arrange: A click on a region in the automation view adds a point and does not select the region",
               pointAdded);
        report("UX audit arrange: A double-click that adds a point leaves it there, and one on a point removes it",
               doubleClickKeepsIt && secondDoubleClickRemovesIt);
        report("UX audit arrange: The name of a region still selects it in the automation view", nameSelects);
    }

    // 6. Copy with a marquee range leaves the region count and the undo history unchanged.
    {
        ArrangeAuditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        auto* track = controller.addMidiTrack("UX audit arrange marquee copy");
        auto* clip = track != nullptr ? createAuditClip(edit, *track, 0.0, 8.0) : nullptr;

        if (track != nullptr && clip != nullptr) {
            view.setMarqueeRangeForTest(track->itemID, 2.0, 4.0);

            const auto regionsBefore = track->getClips().size();
            const auto undoBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
            const auto descriptionBefore = edit.getUndoManager().getUndoDescription();

            view.copySelection();

            const bool unchanged = track->getClips().size() == regionsBefore
                                   && undo::makeHistoryPositionSignature(edit.getUndoManager()) == undoBefore
                                   && edit.getUndoManager().getUndoDescription() == descriptionBefore
                                   && nearly(startBeatOf(*clip), 0.0) && nearly(lengthBeatOf(*clip), 8.0);
            report("UX audit arrange: Copy with a marquee range leaves regions and undo history unchanged", unchanged);
        } else {
            report("UX audit arrange: Copy with a marquee range leaves regions and undo history unchanged", false);
        }
    }

    // 7. Tool names are display names, not raw ids.
    {
        const bool glue = ArrangeTimelineComponent::toolDisplayName(ArrangeTool::join) == "Glue";
        const bool pointer = ArrangeTimelineComponent::toolDisplayName(ArrangeTool::pointer) == "Pointer";
        report("UX audit arrange: Tool display names read Glue Tool and Pointer Tool", glue && pointer);
    }

    return failures;
}

} // namespace kantus::tests
