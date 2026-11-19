#include "tests/CycleTakeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CycleController.h"
#include "engine/CycleStripModel.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "ui/MainComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <limits>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kBeatTol = 1.0e-4;
constexpr double kTimeTol = 0.002;

bool near(double a, double b, double tol) noexcept
{
    return std::abs(a - b) <= tol;
}

bool nearBeat(double a, double b) noexcept
{
    return near(a, b, kBeatTol);
}

bool nearTime(double a, double b) noexcept
{
    return near(a, b, kTimeTol);
}

class EditFixture {
public:
    explicit EditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }

private:
    std::unique_ptr<te::Edit> edit;
};

juce::var makeSetRangeArgs(double startBeat, double endBeat, std::optional<bool> enabled = std::nullopt)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("startBeat", startBeat);
    obj->setProperty("endBeat", endBeat);
    if (enabled.has_value())
        obj->setProperty("enabled", *enabled);
    return juce::var(obj.release());
}

juce::var makeMoveArgs(double deltaBeats)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("deltaBeats", deltaBeats);
    return juce::var(obj.release());
}

double loopStartBeat(const te::Edit& edit)
{
    return edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getStart()).inBeats();
}

double loopEndBeat(const te::Edit& edit)
{
    return edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getEnd()).inBeats();
}

bool verifyAllBarNumbersMatchGrid(const te::Edit& edit, double maxBeat)
{
    for (double b = 0.0; b <= maxBeat + 1.0e-6; b += 0.5) {
        // Nudge forward slightly before converting through seconds so exact bar boundaries
        // under non-terminating BPMs like 140 BPM do not round 1 ulp into the previous bar.
        const auto t = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(b + 1.0e-5));
        const auto bb = edit.tempoSequence.toBarsAndBeats(t);
        const int engineBar = bb.bars + 1;
        const int gridBar = tempoGrid::barNumberForBeat(edit.tempoSequence, b);
        if (engineBar != gridBar)
            return false;
    }
    return true;
}

bool writeTestSineWav(const juce::File& file, float freqHz, double durationSec = 1.0)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buf(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.25f * static_cast<float>(std::sin(
            twoPi * static_cast<double>(freqHz) * static_cast<double>(i) / kSampleRate));
        buf.setSample(0, i, sample);
        buf.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate(kSampleRate)
                                   .withNumChannels(2)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
}

} // namespace

void runCycleTakeSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check)
{
    // 1. CycleStrip_ClickOnPillBodyToggles
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 10.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 46.0f;
        geom.timelineOriginX = 200.0f;
        geom.scrollBeats = 0.0;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState state { false, 4.0, 16.0 };
        const float centerX = geom.beatToX(10.0);
        const float stripY = geom.rulerY + 7.0f;

        const auto hit = CycleStripModel::hitTest(centerX, stripY, geom, state);
        const auto downAction = CycleStripModel::actionForPointerDown(hit);
        const auto click = CycleStripModel::resolveClick(downAction, false, state);
        const auto dragClick = CycleStripModel::resolveClick(downAction, true, state);

        check("CycleStrip_ClickOnPillBodyToggles",
              hit == CycleStripModel::HitZone::pillBody
                  && downAction == CycleStripModel::Action::move
                  && click.shouldToggle
                  && click.action == CycleStripModel::Action::toggle
                  && !dragClick.shouldToggle);
    }

    // 2. CycleStrip_ClickOnEmptyStripToggles
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 10.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 46.0f;
        geom.timelineOriginX = 200.0f;
        geom.scrollBeats = 0.0;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState state { true, 4.0, 16.0 };
        const float stripY = geom.rulerY + 7.0f;
        const float leftEmptyX = geom.beatToX(1.0);
        const float rightEmptyX = geom.beatToX(20.0);

        const auto hitL = CycleStripModel::hitTest(leftEmptyX, stripY, geom, state);
        const auto hitR = CycleStripModel::hitTest(rightEmptyX, stripY, geom, state);
        const auto actL = CycleStripModel::actionForPointerDown(hitL);
        const auto actR = CycleStripModel::actionForPointerDown(hitR);
        const auto clickL = CycleStripModel::resolveClick(actL, false, state);
        const auto clickR = CycleStripModel::resolveClick(actR, false, state);
        const auto microMove = CycleStripModel::resolveDrag(
            actL, leftEmptyX, leftEmptyX + 1.0f, 1.0, false, geom, state);

        check("CycleStrip_ClickOnEmptyStripToggles",
              hitL == CycleStripModel::HitZone::emptyStrip
                  && hitR == CycleStripModel::HitZone::emptyStrip
                  && actL == CycleStripModel::Action::create
                  && actR == CycleStripModel::Action::create
                  && clickL.shouldToggle && clickL.action == CycleStripModel::Action::toggle
                  && clickR.shouldToggle && clickR.action == CycleStripModel::Action::toggle
                  && !microMove.shouldApplyRange && !microMove.shouldEnableCycle);
    }

    // 3. CycleStrip_NarrowPillStillHasBody
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 0.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 36.0f;
        geom.timelineOriginX = 100.0f;
        geom.scrollBeats = 0.0;
        geom.pixelsPerBeat = 24.0;
        geom.handleZonePx = 8.0f;

        // 10 px pill (smaller than 2 * 8 px nominal handles)
        const CycleStripModel::CycleState state10 { true, 4.0, 4.0 + (10.0 / 24.0) };
        const float lx1 = geom.beatToX(state10.startBeat);
        const float lx2 = geom.beatToX(state10.endBeat);
        const float pillW10 = lx2 - lx1;
        const float eff10 = CycleStripModel::effectiveHandleZonePx(pillW10, geom.handleZonePx);
        const float centerX10 = 0.5f * (lx1 + lx2);
        const float stripY = 7.0f;

        const auto hitCenter10 = CycleStripModel::hitTest(centerX10, stripY, geom, state10);
        const auto hitLeft10 = CycleStripModel::hitTest(lx1, stripY, geom, state10);
        const auto hitRight10 = CycleStripModel::hitTest(lx2, stripY, geom, state10);
        const auto click10 = CycleStripModel::resolveClick(
            CycleStripModel::actionForPointerDown(hitCenter10), false, state10);

        // Ultra-narrow 4 px pill at zoomed-out 8 px/beat
        CycleStripModel::Geometry zoomOutGeom = geom;
        zoomOutGeom.pixelsPerBeat = 8.0;
        const CycleStripModel::CycleState state4 { false, 4.0, 4.5 };
        const float ux1 = zoomOutGeom.beatToX(state4.startBeat);
        const float ux2 = zoomOutGeom.beatToX(state4.endBeat);
        const float pillW4 = ux2 - ux1;
        const float eff4 = CycleStripModel::effectiveHandleZonePx(pillW4, zoomOutGeom.handleZonePx);
        const auto hitCenter4 = CycleStripModel::hitTest(0.5f * (ux1 + ux2), stripY, zoomOutGeom, state4);
        const auto hitLeft4 = CycleStripModel::hitTest(ux1, stripY, zoomOutGeom, state4);
        const auto hitRight4 = CycleStripModel::hitTest(ux2, stripY, zoomOutGeom, state4);

        check("CycleStrip_NarrowPillStillHasBody",
              eff10 > 0.0f && eff10 <= (pillW10 / 3.0f) + 1.0e-4f
                  && hitCenter10 == CycleStripModel::HitZone::pillBody
                  && hitLeft10 == CycleStripModel::HitZone::pillLeftEdge
                  && hitRight10 == CycleStripModel::HitZone::pillRightEdge
                  && click10.shouldToggle
                  && eff4 > 0.0f && eff4 <= (pillW4 / 3.0f) + 1.0e-4f
                  && hitCenter4 == CycleStripModel::HitZone::pillBody
                  && hitLeft4 == CycleStripModel::HitZone::pillLeftEdge
                  && hitRight4 == CycleStripModel::HitZone::pillRightEdge);
    }

    // 4. CycleStrip_DragOnEmptyStripCreatesSnappedRangeAndEnables
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 0.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 36.0f;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { false, 0.0, 0.0 };
        const float xStart = geom.beatToX(2.2);
        const float xEnd = geom.beatToX(9.7);
        const auto fwd = CycleStripModel::resolveDrag(
            CycleStripModel::Action::create, xStart, xEnd, 1.0, false, geom, initial);

        const float rxStart = geom.beatToX(12.3);
        const float rxEnd = geom.beatToX(5.8);
        const auto rev = CycleStripModel::resolveDrag(
            CycleStripModel::Action::create, rxStart, rxEnd, 1.0, false, geom, initial);

        check("CycleStrip_DragOnEmptyStripCreatesSnappedRangeAndEnables",
              fwd.action == CycleStripModel::Action::create
                  && fwd.shouldApplyRange && fwd.shouldEnableCycle
                  && nearBeat(fwd.startBeat, 2.0) && nearBeat(fwd.endBeat, 10.0)
                  && rev.shouldApplyRange && rev.shouldEnableCycle
                  && nearBeat(rev.startBeat, 6.0) && nearBeat(rev.endBeat, 12.0));
    }

    // 5. CycleStrip_DragShiftBypassesSnap
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 0.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 36.0f;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 40.0;

        const CycleStripModel::CycleState initial { true, 4.0, 12.0 };
        const auto createUnsnapped = CycleStripModel::resolveDrag(
            CycleStripModel::Action::create,
            geom.beatToX(2.2), geom.beatToX(7.65),
            1.0, true, geom, initial);

        const auto moveUnsnapped = CycleStripModel::resolveDrag(
            CycleStripModel::Action::move,
            geom.beatToX(5.0), geom.beatToX(6.37),
            1.0, true, geom, initial);

        const auto resizeUnsnapped = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeRight,
            geom.beatToX(12.0), geom.beatToX(14.3),
            1.0, true, geom, initial);

        check("CycleStrip_DragShiftBypassesSnap",
              createUnsnapped.shouldApplyRange && createUnsnapped.shouldEnableCycle
                  && near(createUnsnapped.startBeat, 2.2, 1.0e-3)
                  && near(createUnsnapped.endBeat, 7.65, 1.0e-3)
                  && moveUnsnapped.shouldApplyRange
                  && near(moveUnsnapped.startBeat, 5.37, 1.0e-3)
                  && near(moveUnsnapped.endBeat, 13.37, 1.0e-3)
                  && resizeUnsnapped.shouldApplyRange
                  && near(resizeUnsnapped.startBeat, 4.0, 1.0e-3)
                  && near(resizeUnsnapped.endBeat, 14.3, 1.0e-3));
    }

    // 6. CycleStrip_BodyDragMovesKeepingLength
    {
        CycleStripModel::Geometry geom;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { true, 8.0, 16.0 };
        const auto rightMove = CycleStripModel::resolveDrag(
            CycleStripModel::Action::move,
            geom.beatToX(10.0), geom.beatToX(14.1),
            1.0, false, geom, initial);

        const auto leftClamp = CycleStripModel::resolveDrag(
            CycleStripModel::Action::move,
            geom.beatToX(12.0), geom.beatToX(0.0),
            1.0, false, geom, initial);

        check("CycleStrip_BodyDragMovesKeepingLength",
              rightMove.shouldApplyRange && !rightMove.shouldEnableCycle
                  && nearBeat(rightMove.startBeat, 12.0)
                  && nearBeat(rightMove.endBeat, 20.0)
                  && leftClamp.shouldApplyRange
                  && nearBeat(leftClamp.startBeat, 0.0)
                  && nearBeat(leftClamp.endBeat, 8.0));
    }

    // 7. CycleStrip_EdgeDragResizesWithMinimumQuarterBeat
    {
        CycleStripModel::Geometry geom;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { true, 4.0, 8.0 };
        const auto leftPastRight = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeLeft,
            geom.beatToX(4.0), geom.beatToX(10.0),
            0.0, true, geom, initial);

        const auto rightPastLeft = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeRight,
            geom.beatToX(8.0), geom.beatToX(2.0),
            0.0, true, geom, initial);

        const auto leftNegative = CycleStripModel::resolveDrag(
            CycleStripModel::Action::resizeLeft,
            geom.beatToX(4.0), geom.beatToX(-3.0),
            0.0, true, geom, initial);

        check("CycleStrip_EdgeDragResizesWithMinimumQuarterBeat",
              leftPastRight.shouldApplyRange
                  && nearBeat(leftPastRight.startBeat, 7.75)
                  && nearBeat(leftPastRight.endBeat, 8.0)
                  && rightPastLeft.shouldApplyRange
                  && nearBeat(rightPastLeft.startBeat, 4.0)
                  && nearBeat(rightPastLeft.endBeat, 4.25)
                  && leftNegative.shouldApplyRange
                  && nearBeat(leftNegative.startBeat, 0.0)
                  && nearBeat(leftNegative.endBeat, 8.0));
    }

    // 8. CycleStrip_LowerBandNeverCreatesCycle
    {
        CycleStripModel::Geometry geom;
        geom.rulerY = 10.0f;
        geom.cycleStripHeight = 14.0f;
        geom.rulerBottomY = 46.0f;
        geom.timelineOriginX = 100.0f;
        geom.pixelsPerBeat = 24.0;

        const CycleStripModel::CycleState initial { false, 4.0, 16.0 };
        const float lowerY = geom.rulerY + geom.cycleStripHeight + 2.0f;
        const auto band = CycleStripModel::classifyBand(lowerY, geom);
        const auto hit = CycleStripModel::hitTest(geom.beatToX(8.0), lowerY, geom, initial);
        const auto downAct = CycleStripModel::actionForPointerDown(hit);
        const auto drag = CycleStripModel::resolveDrag(
            downAct, geom.beatToX(2.0), geom.beatToX(10.0), 1.0, false, geom, initial);
        const auto click = CycleStripModel::resolveClick(downAct, false, initial);

        check("CycleStrip_LowerBandNeverCreatesCycle",
              band == CycleStripModel::Band::lowerScrub
                  && hit == CycleStripModel::HitZone::lowerScrub
                  && downAct == CycleStripModel::Action::scrubPlayhead
                  && !drag.shouldApplyRange
                  && !drag.shouldEnableCycle
                  && !click.shouldToggle);
    }

    // 9. CycleCommand_SetRangeHeadless
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        session.getEdit().getUndoManager().clearUndoHistory();
        session.getSessionSafety().markClean();

        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        const auto& registry = view.getCommandRegistry();

        bool registeredOk = true;
        for (const auto& id : CycleController::getCommandIds()) {
            const auto* spec = registry.find(id);
            registeredOk = registeredOk
                           && spec != nullptr
                           && spec->category == "Record"
                           && spec->shortcuts.empty()
                           && !registry.isPlaceholder(id)
                           && registry.isEnabled(id);
        }

        const auto setOn = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(8.0, 20.0, true));
        const bool setOnOk = setOn.ok
                             && nearBeat(loopStartBeat(session.getEdit()), 8.0)
                             && nearBeat(loopEndBeat(session.getEdit()), 20.0)
                             && session.isCycleEnabled();

        const auto setKeepEnabled = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(12.0, 16.0));
        const bool keptOnOk = setKeepEnabled.ok
                              && nearBeat(loopStartBeat(session.getEdit()), 12.0)
                              && nearBeat(loopEndBeat(session.getEdit()), 16.0)
                              && session.isCycleEnabled();

        session.getEdit().getTransport().looping = false;
        const auto setKeepDisabled = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(2.0, 6.0));
        const bool keptOffOk = setKeepDisabled.ok
                               && nearBeat(loopStartBeat(session.getEdit()), 2.0)
                               && nearBeat(loopEndBeat(session.getEdit()), 6.0)
                               && !session.isCycleEnabled();

        const auto movedRight = CycleController::applyCommand(session, "kantus.cycle.move", makeMoveArgs(4.0));
        const bool movedRightOk = movedRight.ok
                                  && nearBeat(loopStartBeat(session.getEdit()), 6.0)
                                  && nearBeat(loopEndBeat(session.getEdit()), 10.0);

        const auto movedClamp = CycleController::applyCommand(session, "kantus.cycle.move", makeMoveArgs(-20.0));
        const bool movedClampOk = movedClamp.ok
                                  && nearBeat(loopStartBeat(session.getEdit()), 0.0)
                                  && nearBeat(loopEndBeat(session.getEdit()), 4.0);

        // Bad args rejection
        const auto nonObject = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(42));
        const auto unknownCmd = CycleController::applyCommand(session, "kantus.cycle.nope", makeMoveArgs(1.0));
        const auto missingEnd = CycleController::applyCommand(session, "kantus.cycle.setRange", makeMoveArgs(1.0));
        const auto missingDelta = CycleController::applyCommand(session, "kantus.cycle.move", makeSetRangeArgs(0.0, 4.0));

        auto nanObj = std::make_unique<juce::DynamicObject>();
        nanObj->setProperty("startBeat", std::numeric_limits<double>::quiet_NaN());
        nanObj->setProperty("endBeat", 4.0);
        const auto nanRes = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(nanObj.release()));

        auto strObj = std::make_unique<juce::DynamicObject>();
        strObj->setProperty("startBeat", "two");
        strObj->setProperty("endBeat", 4.0);
        const auto strRes = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(strObj.release()));

        const auto negStart = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(-1.0, 4.0));
        const auto inverted = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(8.0, 4.0));
        const auto tooShort = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(4.0, 4.1));

        auto badEnabledObj = std::make_unique<juce::DynamicObject>();
        badEnabledObj->setProperty("startBeat", 4.0);
        badEnabledObj->setProperty("endBeat", 8.0);
        badEnabledObj->setProperty("enabled", "yes");
        const auto badEnabled = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(badEnabledObj.release()));

        const bool rejectedAll = !nonObject.ok && !unknownCmd.ok && !missingEnd.ok && !missingDelta.ok
                                 && !nanRes.ok && !strRes.ok && !negStart.ok && !inverted.ok
                                 && !tooShort.ok && !badEnabled.ok;
        const bool rangePreservedAfterRejects = nearBeat(loopStartBeat(session.getEdit()), 0.0)
                                                && nearBeat(loopEndBeat(session.getEdit()), 4.0);

        check("CycleCommand_SetRangeHeadless",
              registeredOk && setOnOk && keptOnOk && keptOffOk
                  && movedRightOk && movedClampOk
                  && rejectedAll && rangePreservedAfterRejects);
    }

    // 10. CycleCommand_RangeEditMarksDirtyWithoutUndoStep
    {
        auto& edit = session.getEdit();
        auto& safety = session.getSessionSafety();
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        edit.getUndoManager().clearUndoHistory();
        safety.setProjectFile({});
        safety.markClean();

        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.configureForScreenshotView("arrange");

        const int undoBefore = SessionSafety::getUndoTransactionCount(edit);
        const bool cleanInitially = !safety.isDirty() && !view.getName().endsWith("*");

        const auto setRes = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(4.0, 12.0, true));
        const bool dirtyAfterSet = setRes.ok
                                   && safety.isDirty()
                                   && SessionSafety::getUndoTransactionCount(edit) == undoBefore
                                   && view.isCycleButtonToggled()
                                   && view.getName().endsWith("*");

        safety.markClean();
        const auto moveRes = CycleController::applyCommand(session, "kantus.cycle.move", makeMoveArgs(2.0));
        const bool dirtyAfterMove = moveRes.ok
                                    && safety.isDirty()
                                    && SessionSafety::getUndoTransactionCount(edit) == undoBefore
                                    && view.getName().endsWith("*");

        safety.markClean();
        const bool cycleBefore = session.isCycleEnabled();
        const bool toggled = view.getCommandRegistry().invoke("kantus.transport.toggleCycle");
        const bool dirtyAfterToggle = toggled
                                      && session.isCycleEnabled() != cycleBefore
                                      && safety.isDirty()
                                      && SessionSafety::getUndoTransactionCount(edit) == undoBefore
                                      && view.isCycleButtonToggled() == session.isCycleEnabled()
                                      && view.getName().endsWith("*");

        check("CycleCommand_RangeEditMarksDirtyWithoutUndoStep",
              cleanInitially && dirtyAfterSet && dirtyAfterMove && dirtyAfterToggle);
    }

    // 11. Cycle_RangeKeepsBeatsAcrossTempoChangeInside
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto setRes = CycleController::setRange(edit, nullptr, 8.0, 24.0, true);
        const double secBefore = edit.getTransport().getLoopRange().getLength().inSeconds();
        const auto tempoRes = map.setTempoAtBeat(14.5, 80.0);
        const double secAfter = edit.getTransport().getLoopRange().getLength().inSeconds();
        const bool keptAfterAdd = nearBeat(loopStartBeat(edit), 8.0)
                                  && nearBeat(loopEndBeat(edit), 24.0)
                                  && nearTime(secBefore, 8.0)
                                  && nearTime(secAfter, 10.375);

        edit.undo();
        const bool keptAfterUndo = nearBeat(loopStartBeat(edit), 8.0)
                                   && nearBeat(loopEndBeat(edit), 24.0)
                                   && near(map.getBpmAtBeat(16.0), 120.0, 0.01);

        edit.redo();
        const bool keptAfterRedo = nearBeat(loopStartBeat(edit), 8.0)
                                   && nearBeat(loopEndBeat(edit), 24.0)
                                   && near(map.getBpmAtBeat(16.0), 80.0, 0.01);

        check("Cycle_RangeKeepsBeatsAcrossTempoChangeInside",
              setRes.ok && tempoRes.ok && keptAfterAdd && keptAfterUndo && keptAfterRedo);
    }

    // 12. Cycle_RangeKeepsBeatsAcrossSignatureChangeInside
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto setRes = CycleController::setRange(edit, nullptr, 4.0, 20.0, true);
        const auto sig1 = map.setSignatureAtBeat(8.0, 3, 4);
        const auto sig2 = map.setSignatureAtBeat(14.0, 7, 8);
        const bool keptAfterAdd = nearBeat(loopStartBeat(edit), 4.0)
                                  && nearBeat(loopEndBeat(edit), 20.0)
                                  && verifyAllBarNumbersMatchGrid(edit, 32.0);

        edit.undo();
        edit.undo();
        const bool keptAfterUndo = nearBeat(loopStartBeat(edit), 4.0)
                                   && nearBeat(loopEndBeat(edit), 20.0)
                                   && map.getBarNumberForBeat(4.0) == 2
                                   && map.getBarNumberForBeat(20.0) == 6
                                   && verifyAllBarNumbersMatchGrid(edit, 32.0);

        edit.redo();
        edit.redo();
        const bool keptAfterRedo = nearBeat(loopStartBeat(edit), 4.0)
                                   && nearBeat(loopEndBeat(edit), 20.0)
                                   && verifyAllBarNumbersMatchGrid(edit, 32.0);

        check("Cycle_RangeKeepsBeatsAcrossSignatureChangeInside",
              setRes.ok && sig1.ok && sig2.ok && keptAfterAdd && keptAfterUndo && keptAfterRedo);
    }

    // 13. Cycle_WrapLandsOnStartBeatAfterTempoChange
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const auto tRes = map.setTempoAtBeat(16.0, 60.0);
        const auto cRes = CycleController::setRange(edit, nullptr, 8.0, 24.0, true);
        const auto range = edit.getTransport().getLoopRange();
        const double startSec = range.getStart().inSeconds();
        const double endSec = range.getEnd().inSeconds();
        const double lenSec = range.getLength().inSeconds();

        auto wrapTimeToBeat = [&](double candidateSec) {
            const double offset = std::fmod(candidateSec - startSec, lenSec);
            const double wrappedSec = startSec + (offset < 0.0 ? offset + lenSec : offset);
            return edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(wrappedSec)).inBeats();
        };

        check("Cycle_WrapLandsOnStartBeatAfterTempoChange",
              tRes.ok && cRes.ok
                  && nearBeat(loopStartBeat(edit), 8.0)
                  && nearBeat(loopEndBeat(edit), 24.0)
                  && nearTime(startSec, 4.0)
                  && nearTime(endSec, 16.0)
                  && nearTime(lenSec, 12.0)
                  && nearBeat(wrapTimeToBeat(endSec), 8.0)
                  && nearBeat(wrapTimeToBeat(endSec + 0.5), 9.0)
                  && nearBeat(wrapTimeToBeat(endSec + 6.0), 18.0));
    }

    // 14. Serializer_CycleFieldsRoundTrip
    {
        session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
        const auto setRes = CycleController::applyCommand(session, "kantus.cycle.setRange", makeSetRangeArgs(4.0, 16.0, true));

        const auto jsonBefore = SessionStateSerializer::serializeSessionState(session);
        const auto trBefore = jsonBefore.getProperty("transport", juce::var());
        const bool serializedOk = static_cast<bool>(trBefore.getProperty("cycleEnabled", false))
                                  && nearBeat(static_cast<double>(trBefore.getProperty("cycleStartBeat", -1.0)), 4.0)
                                  && nearBeat(static_cast<double>(trBefore.getProperty("cycleEndBeat", -1.0)), 16.0)
                                  && static_cast<int>(trBefore.getProperty("cycleStartBar", -1)) == 2
                                  && static_cast<int>(trBefore.getProperty("cycleEndBar", -1)) == 5;

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusCycleRoundTrip_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File bundleDir = tempDir.getChildFile("CycleRoundTrip.kantus");
        const bool saved = session.getProjectController().saveProjectBundle(bundleDir);
        auto reloaded = session.getProjectController().loadProjectBundle(bundleDir);
        bool reloadedOk = false;
        if (reloaded != nullptr) {
            session.replaceEdit(std::move(reloaded));
            const auto jsonAfter = SessionStateSerializer::serializeSessionState(session);
            const auto trAfter = jsonAfter.getProperty("transport", juce::var());
            reloadedOk = static_cast<bool>(trAfter.getProperty("cycleEnabled", false))
                         && nearBeat(static_cast<double>(trAfter.getProperty("cycleStartBeat", -1.0)), 4.0)
                         && nearBeat(static_cast<double>(trAfter.getProperty("cycleEndBeat", -1.0)), 16.0)
                         && static_cast<int>(trAfter.getProperty("cycleStartBar", -1)) == 2
                         && static_cast<int>(trAfter.getProperty("cycleEndBar", -1)) == 5;
        }
        tempDir.deleteRecursively();

        check("Serializer_CycleFieldsRoundTrip",
              setRes.ok && serializedOk && saved && reloadedOk);
    }

    // 15. Cycle_TempoChangesAtArbitraryAndBoundaryBeats
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        bool ok = CycleController::setRange(edit, nullptr, 8.0, 24.0, true).ok;
        auto checkCycleStillIntact = [&]() {
            return nearBeat(loopStartBeat(edit), 8.0) && nearBeat(loopEndBeat(edit), 24.0);
        };

        int steps = 0;
        if (map.setTempoAtIndex(0, 110.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(8.0, 95.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(11.375, 140.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(16.75, 72.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(24.0, 160.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }
        if (map.setTempoAtBeat(30.25, 100.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        const int idxMove = map.findTempoIndexAtBeat(11.375);
        if (idxMove >= 0 && map.moveTempoPoint(idxMove, 12.625).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        const int idxEdit = map.findTempoIndexAtBeat(16.75);
        if (idxEdit >= 0 && map.setTempoAtIndex(idxEdit, 84.0).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        const int idxRemove = map.findTempoIndexAtBeat(30.25);
        if (idxRemove > 0 && map.removeTempoPoint(idxRemove).ok) { ++steps; ok = ok && checkCycleStillIntact(); } else { ok = false; }

        for (int i = 0; i < steps; ++i) {
            edit.undo();
            ok = ok && checkCycleStillIntact();
        }
        ok = ok && map.getNumTempoPoints() == 1 && near(map.getBpmAtBeat(0.0), 120.0, 0.01);

        for (int i = 0; i < steps; ++i) {
            edit.redo();
            ok = ok && checkCycleStillIntact();
        }
        ok = ok && map.getNumTempoPoints() == 5
             && near(map.getBpmAtBeat(13.0), 140.0, 0.01)
             && near(map.getBpmAtBeat(17.0), 84.0, 0.01)
             && near(map.getBpmAtBeat(24.0), 160.0, 0.01);

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusCycleTempoDeep_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        ProjectController pc(session.getEngine(), edit);
        const juce::File bundleDir = tempDir.getChildFile("TempoDeep.kantus");
        ok = ok && pc.saveProjectBundle(bundleDir);
        auto reloaded = pc.loadProjectBundle(bundleDir);
        if (reloaded != nullptr) {
            TempoMapController reloadedMap(*reloaded);
            ok = ok && nearBeat(loopStartBeat(*reloaded), 8.0)
                 && nearBeat(loopEndBeat(*reloaded), 24.0)
                 && reloadedMap.getNumTempoPoints() == 5
                 && near(reloadedMap.getBpmAtBeat(13.0), 140.0, 0.01)
                 && near(reloadedMap.getBpmAtBeat(17.0), 84.0, 0.01);
        } else {
            ok = false;
        }
        tempDir.deleteRecursively();

        check("Cycle_TempoChangesAtArbitraryAndBoundaryBeats", ok);
    }

    // 16. Cycle_SignatureChangesAtArbitraryAndBoundaryBeats
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        bool ok = CycleController::setRange(edit, nullptr, 10.0, 28.0, true).ok;
        auto checkCycleAndGrid = [&]() {
            return nearBeat(loopStartBeat(edit), 10.0)
                   && nearBeat(loopEndBeat(edit), 28.0)
                   && verifyAllBarNumbersMatchGrid(edit, 44.0);
        };

        int steps = 0;
        if (map.setSignatureAtIndex(0, 5, 4).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(10.0, 3, 4).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(16.0, 7, 8).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(28.0, 6, 8).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }
        if (map.setSignatureAtBeat(36.0, 4, 4).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }

        const int idxMove = map.findSignatureIndexAtBeat(16.0);
        if (idxMove > 0 && map.moveSignaturePoint(idxMove, 18.0).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }

        const int idxRemove = map.findSignatureIndexAtBeat(36.0);
        if (idxRemove > 0 && map.removeSignaturePoint(idxRemove).ok) { ++steps; ok = ok && checkCycleAndGrid(); } else { ok = false; }

        for (int i = 0; i < steps; ++i) {
            edit.undo();
            ok = ok && checkCycleAndGrid();
        }
        ok = ok && map.getNumSignaturePoints() == 1;

        for (int i = 0; i < steps; ++i) {
            edit.redo();
            ok = ok && checkCycleAndGrid();
        }
        ok = ok && map.getNumSignaturePoints() == 4
             && map.findSignatureIndexAtBeat(18.0) >= 0
             && map.findSignatureIndexAtBeat(28.0) >= 0;

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusCycleSigDeep_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        ProjectController pc(session.getEngine(), edit);
        const juce::File bundleDir = tempDir.getChildFile("SigDeep.kantus");
        ok = ok && pc.saveProjectBundle(bundleDir);
        auto reloaded = pc.loadProjectBundle(bundleDir);
        if (reloaded != nullptr) {
            TempoMapController reloadedMap(*reloaded);
            ok = ok && nearBeat(loopStartBeat(*reloaded), 10.0)
                 && nearBeat(loopEndBeat(*reloaded), 28.0)
                 && reloadedMap.getNumSignaturePoints() == 4
                 && verifyAllBarNumbersMatchGrid(*reloaded, 44.0);
        } else {
            ok = false;
        }
        tempDir.deleteRecursively();

        check("Cycle_SignatureChangesAtArbitraryAndBoundaryBeats", ok);
    }

    // 17. Takes_LoopPassesBecomeOneFolderOneUndoStep
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Loop Vocal");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4bTakes1_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("T1.wav");
        const juce::File w2 = tempDir.getChildFile("T2.wav");
        const juce::File w3 = tempDir.getChildFile("T3.wav");
        const juce::File w4 = tempDir.getChildFile("T4.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0)
                            && writeTestSineWav(w2, 330.0f, 1.0)
                            && writeTestSineWav(w3, 440.0f, 1.0)
                            && writeTestSineWav(w4, 550.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
            auto waveClip = track->insertWaveClip(
                "Take Source", w1, te::ClipPosition{ { startTime, endTime }, {} }, false);
            if (waveClip != nullptr) {
                waveClip->addTake(w1);
                waveClip->addTake(w2);
                waveClip->addTake(w3);
                waveClip->addTake(w4);
            }

            edit.getUndoManager().clearUndoHistory();
            const int undoBefore = SessionSafety::getUndoTransactionCount(edit);
            const bool ingested = waveClip != nullptr
                                  && pc.ingestRecordedClips(*track, { waveClip.get() }, true);
            const int undoAfter = SessionSafety::getUndoTransactionCount(edit);
            const juce::String undoLabel = edit.getUndoManager().getUndoDescription();
            const bool countOk = pc.getTakeCount(*track) == 4
                                 && undoAfter == undoBefore + 1
                                 && undoLabel.contains("4 Takes");

            edit.undo();
            const bool undoOk = pc.getTakeCount(*track) == 0;
            edit.redo();
            const bool redoOk = pc.getTakeCount(*track) == 4;

            ok = ingested && countOk && undoOk && redoOk;
        }
        tempDir.deleteRecursively();
        check("Takes_LoopPassesBecomeOneFolderOneUndoStep", ok);
    }

    // 18. Takes_NoLeftoverMultiTakeClipAfterStop
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Loop Vocal Clean");

        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("KantusW4bTakes2_" + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const juce::File w1 = tempDir.getChildFile("T1.wav");
        const juce::File w2 = tempDir.getChildFile("T2.wav");
        const juce::File w3 = tempDir.getChildFile("T3.wav");
        const bool wavsOk = writeTestSineWav(w1, 220.0f, 1.0)
                            && writeTestSineWav(w2, 330.0f, 1.0)
                            && writeTestSineWav(w3, 440.0f, 1.0);

        bool ok = (track != nullptr && wavsOk);
        if (ok) {
            const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            auto waveClip = track->insertWaveClip(
                "MultiTake", w1, te::ClipPosition{ { startTime, endTime }, {} }, false);
            if (waveClip != nullptr) {
                waveClip->addTake(w1);
                waveClip->addTake(w2);
                waveClip->addTake(w3);
            }

            const te::EditItemID rawClipId = waveClip != nullptr ? waveClip->itemID : te::EditItemID{};
            edit.getUndoManager().clearUndoHistory();
            const bool ingested = waveClip != nullptr
                                  && pc.ingestRecordedClips(*track, { waveClip.get() }, true);

            bool hasRawOrMulti = false;
            int playableCompCount = 0;
            for (auto* clip : track->getClips()) {
                if (clip == nullptr)
                    continue;
                if (clip->itemID == rawClipId)
                    hasRawOrMulti = true;
                if (auto* wc = dynamic_cast<te::WaveAudioClip*>(clip)) {
                    if (wc->getTakes().size() > 1)
                        hasRawOrMulti = true;
                }
                if (static_cast<bool>(clip->state.getProperty("kantusTakeCompClip", false)))
                    ++playableCompCount;
            }

            ok = ingested && !hasRawOrMulti && playableCompCount == 1;
        }
        tempDir.deleteRecursively();
        check("Takes_NoLeftoverMultiTakeClipAfterStop", ok);
    }

    // 19. Takes_CycleWrapWithTempoAndSignatureInEngine
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        TempoMapController map(edit);

        const bool mapOk = map.setSignatureAtIndex(0, 3, 4).ok
                           && map.setSignatureAtBeat(12.0, 4, 4).ok
                           && map.setTempoAtIndex(0, 100.0).ok
                           && map.setTempoAtBeat(6.5, 140.0).ok;
        const auto cycleRes = CycleController::setRange(edit, nullptr, 3.0, 15.0, true);
        const auto loop = edit.getTransport().getLoopRange();
        const double startSec = loop.getStart().inSeconds();
        const double endSec = loop.getEnd().inSeconds();
        const double lenSec = loop.getLength().inSeconds();

        auto wrapTimeToBeat = [&](double candidateSec) {
            const double offset = std::fmod(candidateSec - startSec, lenSec);
            const double wrappedSec = startSec + (offset < 0.0 ? offset + lenSec : offset);
            return edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(wrappedSec)).inBeats();
        };

        // Beats [3.0, 6.5) at 100 BPM = 2.1s, [6.5, 15.0) at 140 BPM = 3.642857s, totaling 5.742857s
        const bool wrapOk = mapOk && cycleRes.ok
                            && edit.getTransport().looping.get()
                            && nearBeat(loopStartBeat(edit), 3.0)
                            && nearBeat(loopEndBeat(edit), 15.0)
                            && map.getBarNumberForBeat(3.0) == 2
                            && map.getBarNumberForBeat(12.0) == 5
                            && map.getBarNumberForBeat(15.0) == 5
                            && verifyAllBarNumbersMatchGrid(edit, 24.0)
                            && nearBeat(wrapTimeToBeat(endSec), 3.0)
                            && nearBeat(wrapTimeToBeat(endSec + 2.1), 6.5);

        check("Takes_CycleWrapWithTempoAndSignatureInEngine", wrapOk);
    }

    // Leave session clean at the end of the suite.
    session.getProjectController().resetToStarterDemo(session.getPluginHostManager());
    session.getEdit().getUndoManager().clearUndoHistory();
    session.getSessionSafety().setProjectFile({});
    session.getSessionSafety().markClean();
}

} // namespace kantus::tests
