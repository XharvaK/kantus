#include "tests/AuditBatchFSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"

#include <cmath>
#include <optional>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

constexpr double kBeatTolerance = 1.0e-3;
constexpr double kValueTolerance = 1.0e-2;

bool nearValue(double a, double b)
{
    return std::abs(a - b) <= kValueTolerance;
}

juce::String withReason(const juce::String& base, bool ok, const juce::String& reason)
{
    return ok ? base : base + ": " + reason;
}

// The volume entry of a track, the lane these cases write to.
AutomationController::ParameterRef findVolumeRef(te::Track& track)
{
    for (const auto& ref : AutomationController::collectParameters(track)) {
        if (ref.isVolume && ref.parameter != nullptr)
            return ref;
    }

    return {};
}

// Sets a parameter to a normalized UI value, the way a user moving the control does.
void setNormalized(te::AutomatableParameter& parameter, float normalized)
{
    parameter.setParameter(AutomationController::toParameterValue(parameter, normalized),
                           juce::dontSendNotification);
}

// Puts points at beats 0 to 8 holding one value, then seals the seed so later undo steps stand apart.
void seedVolumeCurve(AutomationController& automation, te::Edit& edit,
                     te::AutomatableParameter& parameter, float normalized)
{
    automation.clear(parameter);

    for (int beat = 0; beat <= 8; ++beat)
        automation.addPoint(parameter, static_cast<double>(beat), normalized, "Audit M10 seed");

    undo::beginTransaction(edit, "Audit M10 seed done");
}

// The value of the point at a beat, or nullopt when no point sits there.
std::optional<double> pointValueAt(const AutomationController& automation, te::AutomatableParameter& parameter,
                                   double beat)
{
    for (const auto& point : automation.getPoints(parameter))
        if (std::abs(point.beat - beat) <= kBeatTolerance)
            return point.value;

    return std::nullopt;
}

// True when two point lists hold the same beats and values, in order.
bool samePoints(const std::vector<AutomationController::Point>& a,
                const std::vector<AutomationController::Point>& b)
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i)
        if (std::abs(a[i].beat - b[i].beat) > kBeatTolerance || ! nearValue(a[i].value, b[i].value))
            return false;

    return true;
}

// Moves the playhead to a beat, the way the transport does while a fader is dragged during playback.
void setPlayheadBeat(te::Edit& edit, double beat)
{
    edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)));
}

// Sliders below a component in child order, so a case can drive the real drag callbacks.
void collectSliders(juce::Component& component, std::vector<juce::Slider*>& sliders)
{
    for (auto* child : component.getChildren()) {
        if (child == nullptr)
            continue;

        if (auto* slider = dynamic_cast<juce::Slider*>(child))
            sliders.push_back(slider);
        else
            collectSliders(*child, sliders);
    }
}

juce::Slider* findSliderByStyle(juce::Component& root, juce::Slider::SliderStyle style)
{
    std::vector<juce::Slider*> sliders;
    collectSliders(root, sliders);

    for (auto* slider : sliders)
        if (slider->getSliderStyle() == style)
            return slider;

    return nullptr;
}

juce::Slider* findFirstSlider(juce::Component& root)
{
    std::vector<juce::Slider*> sliders;
    collectSliders(root, sliders);
    return sliders.empty() ? nullptr : sliders.front();
}

// A captured value is on the curve at the beat, in normalized UI units.
bool pointValueIs(const AutomationController& automation, te::AutomatableParameter& parameter,
                  double beat, float expected)
{
    const auto value = pointValueAt(automation, parameter, beat);
    return value.has_value() && nearValue(*value, expected);
}

// Latch holds the released value until the transport stops, and one undo removes the whole pass.
void runLatchHoldCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit M10 Latch Hold");

    bool heldOk = false;
    bool oldGone = false;
    bool undoOk = false;
    juce::String reason;

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::latch);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            seedVolumeCurve(automation, *edit, *volume.parameter, 0.2f);
            const auto before = automation.getPoints(*volume.parameter);

            // Play from beat 0, then a gesture from 1 to 2 that ends at 0.8, released at 2.
            automation.transportStarted(0.0);
            automation.beginGesture(*volume.parameter, 1.0);
            setNormalized(*volume.parameter, 0.5f);
            automation.noteGestureValue(*volume.parameter, 1.5);
            setNormalized(*volume.parameter, 0.8f);
            automation.endGesture(*volume.parameter, 2.0);

            // The hold runs on past the release until the transport stops at beat 6.
            automation.transportStopped(6.0);

            heldOk = nearValue(automation.valueAt(*volume.parameter, 3.0), 0.8)
                     && nearValue(automation.valueAt(*volume.parameter, 4.0), 0.8)
                     && nearValue(automation.valueAt(*volume.parameter, 5.9), 0.8);

            // Seed points inside 2 to 6 carried 0.2. None may survive the hold.
            oldGone = true;

            for (const auto& point : automation.getPoints(*volume.parameter))
                if (point.beat > 2.0 + kBeatTolerance && point.beat < 6.0 - kBeatTolerance
                    && ! nearValue(point.value, 0.8))
                    oldGone = false;

            edit->getUndoManager().undo();
            undoOk = samePoints(automation.getPoints(*volume.parameter), before);
        }
    }

    if (! heldOk)
        reason = "the released value is not held from release to Stop";
    else if (! oldGone)
        reason = "old points between release and Stop were kept";
    else if (! undoOk)
        reason = "one undo did not restore the old curve";

    const bool ok = heldOk && oldGone && undoOk;
    check(withReason("Audit M10 Latch keeps writing the held value until Stop", ok, reason), ok);
}

// Latch outside playback finishes at the release, as Touch and Latch always did.
void runLatchStoppedCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit M10 Latch Stopped");

    bool finishedOk = false;
    bool noHoldOk = false;
    juce::String reason;

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::latch);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            seedVolumeCurve(automation, *edit, *volume.parameter, 0.2f);

            automation.beginGesture(*volume.parameter, 1.0);
            setNormalized(*volume.parameter, 0.8f);
            automation.endGesture(*volume.parameter, 2.0);

            // The release point is there at once, and the curve still returns to the seed after it.
            const auto atRelease = pointValueAt(automation, *volume.parameter, 2.0);
            finishedOk = atRelease.has_value() && nearValue(*atRelease, 0.8);

            // With no pass open, a later Stop writes nothing: the seed at beat 4 keeps its value.
            automation.transportStopped(6.0);
            noHoldOk = nearValue(automation.valueAt(*volume.parameter, 4.0), 0.2);
        }
    }

    if (! finishedOk)
        reason = "the release did not write its point at once";
    else if (! noHoldOk)
        reason = "a Stop with no pass wrote a hold";

    const bool ok = finishedOk && noHoldOk;
    check(withReason("Audit M10 Latch release while stopped finishes at once", ok, reason), ok);
}

// Write overwrites an automated parameter across the play pass, and one undo restores it.
void runWriteOverwriteCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit M10 Write Overwrite");

    bool overwriteOk = false;
    bool keptOk = false;
    bool undoOk = false;
    juce::String reason;

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::write);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            seedVolumeCurve(automation, *edit, *volume.parameter, 0.6f);
            const auto before = automation.getPoints(*volume.parameter);

            // The control sits at 0.3 while the transport plays from beat 2 to 6, with no touch.
            setNormalized(*volume.parameter, 0.3f);
            automation.transportStarted(2.0);
            automation.transportStopped(6.0);

            overwriteOk = nearValue(automation.valueAt(*volume.parameter, 3.0), 0.3)
                          && nearValue(automation.valueAt(*volume.parameter, 4.0), 0.3)
                          && nearValue(automation.valueAt(*volume.parameter, 5.0), 0.3);

            // Points outside the pass keep the seed value.
            keptOk = true;

            for (const double beat : { 0.0, 1.0, 7.0, 8.0 }) {
                const auto value = pointValueAt(automation, *volume.parameter, beat);
                if (! value.has_value() || ! nearValue(*value, 0.6))
                    keptOk = false;
            }

            edit->getUndoManager().undo();
            undoOk = samePoints(automation.getPoints(*volume.parameter), before);
        }
    }

    if (! overwriteOk)
        reason = "the pass did not write the parameter's value from start to Stop";
    else if (! keptOk)
        reason = "points outside the pass were not kept";
    else if (! undoOk)
        reason = "one undo did not restore the old curve";

    const bool ok = overwriteOk && keptOk && undoOk;
    check(withReason("Audit M10 Write overwrites automated parameters without a touch", ok, reason), ok);
}

// A Write track with no automation on any parameter is left alone, and the history does not change.
void runWriteUntouchedCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit M10 Write Untouched");

    bool untouchedOk = false;
    juce::String reason;

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::write);
        automation.clearAll(*track);
        const auto volume = findVolumeRef(*track);

        // Moving the fader is itself an undoable change, so it happens before the history is sealed.
        if (volume.parameter != nullptr)
            setNormalized(*volume.parameter, 0.3f);

        undo::beginTransaction(*edit, "Audit M10 untouched seal");
        const auto signatureBefore = undo::makeHistoryPositionSignature(edit->getUndoManager());

        if (volume.parameter != nullptr) {
            automation.transportStarted(2.0);
            automation.transportStopped(6.0);

            const bool noPoints = automation.getPoints(*volume.parameter).empty();
            const bool sameHistory = undo::makeHistoryPositionSignature(edit->getUndoManager()) == signatureBefore;
            untouchedOk = noPoints && sameHistory;

            if (! noPoints)
                reason = "a parameter without automation gained points";
            else if (! sameHistory)
                reason = "the pass opened an undo step for nothing";
        }
    }

    if (reason.isEmpty() && ! untouchedOk)
        reason = "no volume parameter was found";

    check(withReason("Audit M10 Write leaves parameters without automation alone", untouchedOk, reason),
          untouchedOk);
}

// The channel strip begins a gesture with one controller and ends it with a new one. The gesture
// belongs to the Edit, so the second controller finishes it: the points land and one undo removes them.
void runGestureAcrossControllersCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit M10 Gesture Across Controllers");

    bool writtenOk = false;
    bool undoOk = false;
    juce::String reason = "the track or its volume lane is missing";

    if (track != nullptr) {
        AutomationController setup(*edit);
        setup.setTrackMode(*track, AutomationController::Mode::touch);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            seedVolumeCurve(setup, *edit, *volume.parameter, 0.2f);
            const auto before = setup.getPoints(*volume.parameter);

            {
                AutomationController first(*edit);
                first.beginGesture(*volume.parameter, 1.0);
            }

            setNormalized(*volume.parameter, 0.8f);

            {
                AutomationController second(*edit);
                second.noteGestureValue(*volume.parameter, 1.5);
                second.endGesture(*volume.parameter, 2.0);
            }

            const auto atRelease = pointValueAt(setup, *volume.parameter, 2.0);
            writtenOk = atRelease.has_value() && nearValue(*atRelease, 0.8);

            edit->getUndoManager().undo();
            undoOk = samePoints(setup.getPoints(*volume.parameter), before);
            reason = ! writtenOk ? "a gesture ended by another controller wrote no point"
                                 : "one undo did not restore the old curve";
        }
    }

    const bool ok = writtenOk && undoOk;
    check(withReason("Audit M10 a gesture begun by one controller ends with another", ok, reason), ok);
}

// Audit32 4.1 part 1: a global mode change re-applies bypass from each track's own mode.
void runGlobalModeBypassCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* inheriting = controller.addAudioTrack("Audit32 4.1 Inheriting");
    auto* ownMode = controller.addAudioTrack("Audit32 4.1 Own Mode");

    bool inheritsOk = false;
    bool ownKeptOk = false;
    juce::String reason = "the tracks or their volume lanes are missing";

    if (inheriting != nullptr && ownMode != nullptr) {
        AutomationController automation(*edit);
        const auto inheritingVolume = findVolumeRef(*inheriting);
        const auto ownVolume = findVolumeRef(*ownMode);

        if (inheritingVolume.parameter != nullptr && ownVolume.parameter != nullptr) {
            // The second track stores its own mode, so the global change must not touch it.
            automation.setTrackMode(*ownMode, AutomationController::Mode::read);
            automation.addPoint(*inheritingVolume.parameter, 1.0, 0.5f, "Audit32 4.1 seed");
            automation.addPoint(*ownVolume.parameter, 1.0, 0.5f, "Audit32 4.1 seed");

            const bool unbypassedBefore = ! inheritingVolume.parameter->getCurve().bypass.get();

            automation.setMode(AutomationController::Mode::off);

            inheritsOk = unbypassedBefore
                         && inheritingVolume.parameter->getCurve().bypass.get()
                         && ! automation.isAutomationPlaybackActive(*inheriting);
            ownKeptOk = ! ownVolume.parameter->getCurve().bypass.get()
                        && automation.isAutomationPlaybackActive(*ownMode);

            automation.setMode(AutomationController::Mode::read);
        }
    }

    if (! inheritsOk)
        reason = "global Off did not bypass the inheriting track's curve";
    else if (! ownKeptOk)
        reason = "global Off bypassed a track that stores its own Read mode";

    const bool ok = inheritsOk && ownKeptOk;
    check(withReason("Audit32 4.1 global mode Off bypasses inheriting tracks and keeps stored modes", ok, reason), ok);
}

// Audit32 4.1 part 1: a track that inherits Latch ends its hold when the global mode leaves Latch.
void runGlobalModeEndsLatchCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit32 4.1 Global Latch");

    bool heldOk = false;
    juce::String reason = "the track or its volume lane is missing";

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setMode(AutomationController::Mode::latch);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            seedVolumeCurve(automation, *edit, *volume.parameter, 0.2f);

            automation.transportStarted(0.0);
            automation.beginGesture(*volume.parameter, 1.0);
            setNormalized(*volume.parameter, 0.8f);
            automation.endGesture(*volume.parameter, 2.0);

            // The hold has not run yet: the seed behind the release still carries 0.2.
            const bool staleAfterRelease = nearValue(automation.valueAt(*volume.parameter, 3.0), 0.2);

            setPlayheadBeat(*edit, 4.0);
            automation.setMode(AutomationController::Mode::read);

            heldOk = staleAfterRelease && nearValue(automation.valueAt(*volume.parameter, 3.0), 0.8);

            // Close the pass this case started.
            automation.transportStopped(8.0);
        }
    }

    if (! heldOk)
        reason = "the global mode change did not finish the inherited Latch hold";

    check(withReason("Audit32 4.1 a global mode change ends an inherited Latch hold", heldOk, reason), heldOk);
}

// Audit32 4.1 part 1: every track type counts when the record manager is armed.
void runFolderRecordManagerCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* first = controller.addAudioTrack("Audit32 4.1 Stack A");
    auto* second = controller.addAudioTrack("Audit32 4.1 Stack B");

    bool readOffOk = false;
    bool folderOnOk = false;
    juce::String reason = "the child tracks could not be created";

    if (first != nullptr && second != nullptr) {
        juce::Array<te::Track*> children;
        children.add(first);
        children.add(second);
        auto* folder = controller.createTrackStack(children, true, "Audit32 4.1 Stack");

        if (folder != nullptr) {
            AutomationController automation(*edit);
            automation.setMode(AutomationController::Mode::read);
            readOffOk = ! edit->getAutomationRecordManager().isWritingAutomation();

            automation.setTrackMode(*folder, AutomationController::Mode::write);
            folderOnOk = edit->getAutomationRecordManager().isWritingAutomation();
        } else {
            reason = "the folder track could not be created";
        }
    }

    if (! readOffOk)
        reason = "Read left the automation writer armed";
    else if (! folderOnOk)
        reason = "a folder track in Write did not arm the automation writer";

    const bool ok = readOffOk && folderOnOk;
    check(withReason("Audit32 4.1 a folder track in Write arms the automation record manager", ok, reason), ok);
}

// Audit32 4.1 part 2: Write stops on what the gesture wrote, not on the curve-driven value.
void runWriteStopGestureValueCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit32 4.1 Write Stop");

    bool staleOk = false;
    bool keptOk = false;
    bool pointOk = false;
    juce::String reason = "the track or its volume lane is missing";

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::write);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            seedVolumeCurve(automation, *edit, *volume.parameter, 0.2f);

            automation.transportStarted(0.0);
            automation.beginGesture(*volume.parameter, 1.0);
            setNormalized(*volume.parameter, 0.5f);
            automation.noteGestureValue(*volume.parameter, 1.5);
            setNormalized(*volume.parameter, 0.8f);
            automation.endGesture(*volume.parameter, 2.0);

            // The engine drives the control from the old curve while the pass records.
            staleOk = nearValue(volume.parameter->getCurrentNormalisedValue(), 0.2);

            automation.transportStopped(6.0);

            keptOk = nearValue(automation.valueAt(*volume.parameter, 5.5), 0.8);
            pointOk = pointValueIs(automation, *volume.parameter, 6.0, 0.8f);
        }
    }

    if (! staleOk)
        reason = "the control was not following the old curve before Stop";
    else if (! keptOk)
        reason = "Stop flattened the pass to the stale curve value";
    else if (! pointOk)
        reason = "the stop point does not carry the gesture value";

    const bool ok = staleOk && keptOk && pointOk;
    check(withReason("Audit32 4.1 a Write pass stops on the last gesture value", ok, reason), ok);
}

// Audit32 4.1 part 3: the channel strip fader feeds every value change to the gesture.
void runChannelStripDragCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit32 4.1 Strip Drag");

    bool recordedOk = false;
    juce::String reason = "the track or its volume lane is missing";

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::touch);
        const auto volume = findVolumeRef(*track);

        if (volume.parameter != nullptr) {
            automation.clearAll(*track);

            NormaLookAndFeel laf;
            PluginHostManager host(session.getEngine());
            ChannelStripComponent strip(*edit, host, controller, laf, false);
            strip.setTrack(track);
            strip.setSize(160, 600);

            if (auto* fader = findSliderByStyle(strip, juce::Slider::LinearVertical)) {
                setPlayheadBeat(*edit, 0.0);
                fader->onDragStart();

                setPlayheadBeat(*edit, 1.0);
                fader->setValue(0.1, juce::sendNotificationSync);
                const float firstValue = volume.parameter->getCurrentNormalisedValue();

                setPlayheadBeat(*edit, 2.0);
                fader->setValue(0.6, juce::sendNotificationSync);
                const float secondValue = volume.parameter->getCurrentNormalisedValue();

                setPlayheadBeat(*edit, 3.0);
                fader->setValue(0.9, juce::sendNotificationSync);
                const float thirdValue = volume.parameter->getCurrentNormalisedValue();

                fader->onDragEnd();

                recordedOk = pointValueIs(automation, *volume.parameter, 1.0, firstValue)
                             && pointValueIs(automation, *volume.parameter, 2.0, secondValue)
                             && pointValueIs(automation, *volume.parameter, 3.0, thirdValue);
            } else {
                reason = "the channel strip has no volume fader";
            }
        }
    }

    if (reason.isEmpty() && ! recordedOk)
        reason = "the fader drag did not record a point for each value change";

    check(withReason("Audit32 4.1 a channel strip fader drag records every value change", recordedOk, reason),
          recordedOk);
}

// Audit32 4.1 part 3: the generic plugin panel slider feeds every value change to the gesture, and a
// drag that opened a gesture ends it even after the track mode changes.
void runPluginSliderDragCase(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();
    ProjectController controller(session.getEngine(), *edit);
    auto* track = controller.addAudioTrack("Audit32 4.1 Plugin Drag");

    bool recordedOk = false;
    juce::String reason = "the track could not be created";

    if (track != nullptr) {
        AutomationController automation(*edit);
        automation.setTrackMode(*track, AutomationController::Mode::touch);

        NormaLookAndFeel laf;
        PluginHostManager host(session.getEngine());
        auto pluginPtr = host.insertBuiltInOnTrack(*track, juce::String(te::ReverbPlugin::xmlTypeName));
        auto* plugin = pluginPtr.get();

        if (plugin == nullptr) {
            reason = "the Reverb plugin could not be inserted";
        } else if (plugin->getAutomatableParameters().isEmpty()) {
            reason = "the plugin exposes no automatable parameters";
        } else {
            auto* parameter = plugin->getAutomatableParameters().getFirst();
            parameter->getCurve().clear(&edit->getUndoManager());

            GenericPluginEditorView view(*plugin, laf, &edit->getUndoManager());
            view.setSize(540, 560);

            if (auto* slider = findFirstSlider(view)) {
                setPlayheadBeat(*edit, 0.0);
                slider->onDragStart();

                setPlayheadBeat(*edit, 1.0);
                slider->setValue(0.1, juce::sendNotificationSync);
                const float firstValue = parameter->getCurrentNormalisedValue();

                setPlayheadBeat(*edit, 2.0);
                slider->setValue(0.6, juce::sendNotificationSync);
                const float secondValue = parameter->getCurrentNormalisedValue();

                setPlayheadBeat(*edit, 3.0);
                slider->setValue(0.9, juce::sendNotificationSync);
                const float thirdValue = parameter->getCurrentNormalisedValue();

                // Leaving Touch before the drag ends must not make the panel skip endGesture.
                automation.setTrackMode(*track, AutomationController::Mode::read);
                slider->onDragEnd();

                recordedOk = pointValueIs(automation, *parameter, 1.0, firstValue)
                             && pointValueIs(automation, *parameter, 2.0, secondValue)
                             && pointValueIs(automation, *parameter, 3.0, thirdValue);
            } else {
                reason = "the generic plugin panel has no parameter slider";
            }
        }
    }

    if (reason.isEmpty() && ! recordedOk)
        reason = "the plugin slider drag did not record a point for each value change";

    check(withReason("Audit32 4.1 a plugin slider drag records every value change", recordedOk, reason), recordedOk);
}

// Audit32 4.1 part 4: replacing the Edit drops its pass state and forgets the running transport.
void runReplaceEditPassCase(const CheckFn& check)
{
    AudioSession audioSession(false);
    auto& oldEdit = audioSession.getEdit();
    const auto oldState = oldEdit.state;

    audioSession.togglePlay();
    const bool started = audioSession.isPlaying();
    const bool oldPassBefore = AutomationController::getTransportPassCountForTests(oldState) == 1;

    auto replacement = te::Edit::createSingleTrackEdit(audioSession.getEngine());
    auto* replacementPtr = replacement.get();
    const auto replacementState = replacement->state;

    audioSession.replaceEdit(std::move(replacement));

    const bool swapped = &audioSession.getEdit() == replacementPtr;
    const bool oldPassGone = AutomationController::getTransportPassCountForTests(oldState) == 0;
    const bool replacementPassEmpty = AutomationController::getTransportPassCountForTests(replacementState) == 0;

    // With the playing flag reset, a start on the new Edit opens a pass of its own.
    audioSession.togglePlay();
    const bool replacementStarted = audioSession.isPlaying()
                                    && AutomationController::getTransportPassCountForTests(replacementState) == 1;

    audioSession.togglePlay();

    const bool ok = started && oldPassBefore && swapped && oldPassGone
                    && replacementPassEmpty && replacementStarted;

    check("Audit32 4.1 replaceEdit drops the outgoing Edit's transport pass and playing state"
              + (ok ? juce::String()
                    : juce::String(" started=") + juce::String(static_cast<int>(started))
                          + " oldPass=" + juce::String(static_cast<int>(oldPassBefore))
                          + " swapped=" + juce::String(static_cast<int>(swapped))
                          + " oldGone=" + juce::String(static_cast<int>(oldPassGone))
                          + " newEmpty=" + juce::String(static_cast<int>(replacementPassEmpty))
                          + " newStarted=" + juce::String(static_cast<int>(replacementStarted))),
          ok);
}

} // namespace

void runAuditBatchFSelfTests(AudioSession& session, const CheckFn& check)
{
    runLatchHoldCase(session, check);
    runLatchStoppedCase(session, check);
    runWriteOverwriteCase(session, check);
    runWriteUntouchedCase(session, check);
    runGestureAcrossControllersCase(session, check);

    runGlobalModeBypassCase(session, check);
    runGlobalModeEndsLatchCase(session, check);
    runFolderRecordManagerCase(session, check);
    runWriteStopGestureValueCase(session, check);
    runChannelStripDragCase(session, check);
    runPluginSliderDragCase(session, check);
    runReplaceEditPassCase(check);
}

} // namespace kantus::tests
