#include "tests/AuditBatchFSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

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

} // namespace

void runAuditBatchFSelfTests(AudioSession& session, const CheckFn& check)
{
    runLatchHoldCase(session, check);
    runLatchStoppedCase(session, check);
    runWriteOverwriteCase(session, check);
    runWriteUntouchedCase(session, check);
    runGestureAcrossControllersCase(session, check);
}

} // namespace kantus::tests
