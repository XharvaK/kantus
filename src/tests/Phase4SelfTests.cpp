#include "tests/Phase4SelfTests.h"

#include "dsp/TrimProcessor.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/CommandService.h"
#include "engine/MixSnapshotController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <vector>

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

bool nearly(float a, float b, float tolerance = 1.0e-3f)
{
    return std::abs(a - b) <= tolerance;
}

te::AudioTrack* ensureTrack(AudioSession& session, int index)
{
    auto& edit = session.getEdit();
    auto tracks = te::getAudioTracks(edit);

    while (tracks.size() <= index) {
        auto* added = session.getProjectController().addAudioTrack(
            "Phase4 Track " + juce::String(tracks.size() + 1));

        if (added == nullptr)
            break;

        tracks = te::getAudioTracks(edit);
    }

    if (index >= 0 && index < tracks.size())
        return tracks[index];

    return nullptr;
}

double beatOf(te::Edit& edit, te::TimePosition position)
{
    return te::toBeats(position, edit.tempoSequence).inBeats();
}

bool hasWarningCode(const CommandResult& result, const juce::String& code)
{
    for (const auto& warning : result.warnings)
        if (property(warning, "code").toString() == code)
            return true;

    return false;
}

} // namespace

void runPhase4SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    CommandService service(session);

    // 4A. Per-track automation modes survive save and reload, and Off bypasses
    // playback without deleting any points.
    {
        auto* first = ensureTrack(session, 0);
        auto* second = ensureTrack(session, 1);
        auto* third = ensureTrack(session, 2);
        bool setupOk = first != nullptr && second != nullptr && third != nullptr;

        if (setupOk) {
            AutomationController automation(edit);
            automation.clearAll(*first);
            automation.clearAll(*second);
            automation.clearAll(*third);
            automation.setTrackMode(*first, AutomationController::Mode::touch);
            automation.setTrackMode(*second, AutomationController::Mode::off);
            automation.setTrackMode(*third, AutomationController::Mode::latch);

            if (auto* volume = second->getVolumePlugin()) {
                if (volume->volParam != nullptr) {
                    automation.addPoint(*volume->volParam, 2.0, 0.5f);
                    automation.addPoint(*volume->volParam, 6.0, 0.75f);
                }
            }

            const bool inMemory = automation.getTrackMode(*first) == AutomationController::Mode::touch
                                  && automation.getTrackMode(*second) == AutomationController::Mode::off
                                  && automation.getTrackMode(*third) == AutomationController::Mode::latch
                                  && ! automation.isAutomationPlaybackActive(*second)
                                  && automation.isAutomationPlaybackActive(*first);

            bool bypassed = false;

            if (auto* volume = second->getVolumePlugin())
                if (volume->volParam != nullptr)
                    bypassed = static_cast<bool>(volume->volParam->getCurve().bypass.get());

            const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile("KantusPhase4_"
                                                   + juce::String(juce::Time::currentTimeMillis()));
            tempDir.createDirectory();
            const auto bundle = tempDir.getChildFile("AutomationModes.kantus");
            const bool saved = controller.writeProjectBundle(bundle, false);
            auto reloaded = controller.loadProjectBundle(bundle);
            bool persisted = false;

            if (reloaded != nullptr) {
                AutomationController reloadedAutomation(*reloaded);
                const auto tracks = te::getAudioTracks(*reloaded);
                persisted = tracks.size() >= 3
                            && tracks[0] != nullptr && tracks[1] != nullptr && tracks[2] != nullptr
                            && reloadedAutomation.getTrackMode(*tracks[0]) == AutomationController::Mode::touch
                            && reloadedAutomation.getTrackMode(*tracks[1]) == AutomationController::Mode::off
                            && reloadedAutomation.getTrackMode(*tracks[2]) == AutomationController::Mode::latch;
            }

            automation.setTrackMode(*first, AutomationController::Mode::read);
            automation.setTrackMode(*second, AutomationController::Mode::read);
            automation.setTrackMode(*third, AutomationController::Mode::read);
            automation.clearAll(*second);
            tempDir.deleteRecursively();

            check("Phase4_4A_PerTrackAutomationModePersistence",
                  inMemory && bypassed && saved && persisted);
        } else {
            check("Phase4_4A_PerTrackAutomationModePersistence", false);
        }
    }

    // 4A. One touch gesture records its points and parameter move in one undo step.
    {
        auto* track = ensureTrack(session, 0);
        bool ok = false;

        if (track != nullptr) {
            if (auto* volume = track->getVolumePlugin()) {
                if (volume->volParam != nullptr) {
                    AutomationController automation(edit);
                    automation.setTrackMode(*track, AutomationController::Mode::touch);
                    automation.clear(*volume->volParam);
                    controller.setTrackVolumeNormalized(*track, 0.35f);
                    const double startBeat = beatOf(edit, edit.getTransport().getPosition());
                    automation.beginGesture(*volume->volParam, startBeat);
                    controller.setTrackVolumeNormalized(*track, 0.82f);
                    automation.noteGestureValue(*volume->volParam, startBeat + 2.0);
                    automation.endGesture(*volume->volParam, startBeat + 2.0);

                    const auto points = automation.getPoints(*volume->volParam);
                    const bool pointsOk = points.size() >= 2
                                          && nearly(points.back().value, 0.82f, 1.0e-2f);
                    const bool labelOk = edit.getUndoManager().getUndoDescription()
                                         == "Write Automation (touch)";
                    edit.getUndoManager().undo();
                    const bool undoOk = nearly(volume->getSliderPos(), 0.35f, 1.0e-2f)
                                        && automation.getPoints(*volume->volParam).empty();
                    edit.getUndoManager().redo();
                    const auto redoPoints = automation.getPoints(*volume->volParam);
                    const bool redoOk = redoPoints.size() >= 2;
                    automation.clear(*volume->volParam);
                    automation.setTrackMode(*track, AutomationController::Mode::read);
                    ok = pointsOk && labelOk && undoOk && redoOk;
                }
            }
        }

        check("Phase4_4A_TouchGestureRecordsOneUndoStep", ok);
    }

    // 4B. The timeline parameter picker is keyed per track, writes to the picked
    // curve, and formats each parameter in its own units.
    {
        auto* track = ensureTrack(session, 0);
        bool ok = false;

        if (track != nullptr) {
            controller.setTrackTrimDb(*track, -3.0f);
            AutomationController automation(edit);
            const auto parameters = AutomationController::collectParameters(*track);

            AutomationController::ParameterRef volumeRef;
            AutomationController::ParameterRef panRef;
            AutomationController::ParameterRef trimRef;

            for (const auto& ref : parameters) {
                if (ref.isVolume)
                    volumeRef = ref;
                else if (ref.isPan)
                    panRef = ref;
                else if (ref.isTrim)
                    trimRef = ref;
            }

            if (volumeRef.parameter != nullptr && panRef.parameter != nullptr
                && trimRef.parameter != nullptr) {
                automation.setActiveAutomationParameter(*track, panRef.parameter->paramID);
                const auto active = automation.getActiveAutomationParameter(*track);
                const bool pickedOk = active.parameter != nullptr && active.isPan;

                automation.clear(*volumeRef.parameter);
                automation.clear(*panRef.parameter);
                automation.addPoint(*panRef.parameter, 4.0, 1.0f);

                const bool curveOk = panRef.parameter->getCurve().getNumPoints() == 1
                                     && volumeRef.parameter->getCurve().getNumPoints() == 0;

                const auto panCentre = AutomationController::formatParameterValue(panRef, 0.5f);
                const auto panRight = AutomationController::formatParameterValue(panRef, 1.0f);
                const auto trimText = AutomationController::formatParameterValue(trimRef, 0.5f);
                const bool formatOk = panCentre == "C"
                                      && panRight.startsWith("R")
                                      && trimText.contains("dB");

                bool tempoOk = true;

                if (automation.addPoint(*panRef.parameter, 8.0, 0.25f)) {
                    const auto pointsBefore = automation.getPoints(*panRef.parameter);
                    {
                        AutomationController::TempoGuard guard(edit);
                        TempoMapController map(edit);
                        map.setTempoAtBeat(12.0, 132.0);
                    }
                    const auto pointsAfter = automation.getPoints(*panRef.parameter);
                    tempoOk = pointsBefore.size() == pointsAfter.size();

                    for (std::size_t i = 0; i < pointsBefore.size() && i < pointsAfter.size(); ++i)
                        tempoOk = tempoOk && nearly(static_cast<float>(pointsBefore[i].beat),
                                                    static_cast<float>(pointsAfter[i].beat),
                                                    1.0e-2f);
                }

                automation.clear(*panRef.parameter);
                automation.setActiveAutomationParameter(*track, volumeRef.parameter->paramID);
                ok = pickedOk && curveOk && formatOk && tempoOk;
            }
        }

        check("Phase4_4B_TrackAutomationOverlaySwitchesToPanAndPluginParam", ok);
    }

    // 4C. Region automation is clip-local, duplicates with the clip, splits with
    // it, and converts in both directions.
    {
        auto* regionTrack = controller.addMidiTrack("Phase4 Region Track");
        bool ok = false;

        if (regionTrack != nullptr) {
            AutomationController automation(edit);
            auto* pan = [&]() -> te::AutomatableParameter* {
                for (const auto& ref : AutomationController::collectParameters(*regionTrack))
                    if (ref.isPan)
                        return ref.parameter.get();
                return nullptr;
            }();

            auto clipArgs = makeObject();
            setProp(clipArgs, "trackId", regionTrack->itemID.toString());
            setProp(clipArgs, "name", "Phase4 Region");
            setProp(clipArgs, "startBeat", 0.0);
            setProp(clipArgs, "lengthBeats", 8.0);
            const auto clipResult = service.execute("clip.createMidi", clipArgs);
            auto* clip = te::findClipForID(edit, te::EditItemID::fromString(
                                                    property(clipResult.readback, "clipId").toString()));
            auto* track = regionTrack;

            if (pan != nullptr && clip != nullptr) {
                automation.setActiveAutomationParameter(*track, pan->paramID);
                automation.clear(*pan);

                std::vector<AutomationController::RegionPoint> points;
                points.push_back({ 0.0, 0.2f, 0.0f });
                points.push_back({ 2.0, 0.6f, 0.0f });
                points.push_back({ 4.0, 0.9f, 0.0f });
                const bool stored = AutomationController::setRegionPoints(*clip, "pan", points,
                                                                         "Set Region Automation");
                const auto storedPoints = AutomationController::getRegionPoints(*clip, "pan");
                const double regionStartBeat = beatOf(edit, clip->getPosition().getStart());
                const bool projectedOk = pan->getCurve().getNumPoints() > 0
                                         && AutomationController::isRegionProjectionPoint(
                                                pan->getCurve(), 0)
                                         && automation.getPoints(*pan).empty()
                                         && nearly(automation.valueAt(*pan,
                                                                      regionStartBeat + 2.0),
                                                   0.6f, 0.05f);
                const bool storedOk = stored && storedPoints.size() == 3 && projectedOk;

                const double originalStart = clip->getPosition().getStart().inSeconds();
                const auto moveTo = clip->getPosition().getStart()
                                    + te::TimeDuration::fromSeconds(edit.tempoSequence.toTime(
                                          te::BeatPosition::fromBeats(8.0)).inSeconds());
                clip->setStart(moveTo, false, true);
                const auto movedPoints = AutomationController::getRegionPoints(*clip, "pan");
                const bool moveOk = movedPoints.size() == 3
                                    && nearly(static_cast<float>(movedPoints[0].beat), 0.0f)
                                    && clip->getPosition().getStart().inSeconds() > originalStart;

                auto* duplicate = controller.duplicateClip(*clip);
                const bool duplicateOk = duplicate != nullptr
                                         && AutomationController::getRegionPoints(*duplicate, "pan").size() == 3;

                bool splitOk = false;
                bool convertOk = false;

                if (duplicate != nullptr) {
                    const double duplicateStartBeat = beatOf(edit, duplicate->getPosition().getStart());
                    const auto splitTime = edit.tempoSequence.toTime(
                        te::BeatPosition::fromBeats(duplicateStartBeat + 2.0));

                    if (auto* right = track->splitClip(*duplicate, splitTime)) {
                        AutomationController::partitionRegionAutomationOnSplit(*duplicate, *right, edit);
                        const auto leftPoints = AutomationController::getRegionPoints(*duplicate, "pan");
                        const auto rightPoints = AutomationController::getRegionPoints(*right, "pan");
                        splitOk = leftPoints.size() == 1 && rightPoints.size() == 2
                                  && nearly(static_cast<float>(rightPoints.front().beat), 0.0f);

                        automation.clear(*pan);
                        convertOk = automation.convertRegionToTrack(*duplicate, *track, "pan")
                                    && pan->getCurve().getNumPoints() >= 1;
                    }
                }

                automation.clear(*pan);
                if (clip != nullptr)
                    AutomationController::setRegionPoints(*clip, "pan", {}, "Clear Region Automation");
                ok = storedOk && moveOk && duplicateOk && splitOk && convertOk;
            }
        }

        check("Phase4_4C_RegionAutomationMovesSplitsAndConvertsCleanly", ok);
    }

    // 4D. Trim is a hidden pre-fader stage; volume automation is never touched and
    // a static volumeDb on an automated track emits mix.automation-shadow.
    {
        auto* track = ensureTrack(session, 0);
        bool ok = false;

        if (track != nullptr) {
            AutomationController automation(edit);
            auto* volume = track->getVolumePlugin();

            if (volume != nullptr && volume->volParam != nullptr) {
                automation.clear(*volume->volParam);
                automation.addPoint(*volume->volParam, 1.0, 0.4f);
                automation.addPoint(*volume->volParam, 5.0, 0.7f);
                const auto before = automation.getPoints(*volume->volParam);
                controller.setTrackTrimDb(*track, -3.0f);
                auto* trim = TrimPlugin::findOnTrack(*track);
                const bool trimOk = trim != nullptr && nearly(trim->getTrimDb(), -3.0f)
                                    && automation.getPoints(*volume->volParam).size() == before.size();
                bool orderOk = false;

                if (trim != nullptr) {
                    const int trimIndex = track->pluginList.indexOf(trim);
                    const int volumeIndex = track->pluginList.indexOf(volume);
                    orderOk = trimIndex >= 0 && volumeIndex >= 0 && trimIndex < volumeIndex;
                }

                auto mixArgs = makeObject();
                setProp(mixArgs, "trackId", track->itemID.toString());
                setProp(mixArgs, "volumeDb", -6.0);
                const auto mixResult = service.execute("mixer.set", mixArgs);
                const bool warningOk = hasWarningCode(mixResult, "mix.automation-shadow");

                controller.setTrackTrimDb(*track, -5.0f);
                edit.getUndoManager().undo();
                const bool trimUndoOk = trim != nullptr && nearly(trim->getTrimDb(), -3.0f, 1.0e-2f);
                edit.getUndoManager().redo();
                const bool undoOk = trimUndoOk;
                ok = trimOk && orderOk && warningOk && undoOk;
                automation.clear(*volume->volParam);
                controller.setTrackTrimDb(*track, 0.0f);
            }
        }

        check("Phase4_4D_StaticTrimDoesNotShadowVolumeAutomation", ok);
    }

    // 4D. The Trim ramp reaches its target in milliseconds, and the effective
    // gain follows live automation rather than the last ValueTree write.
    {
        bool rampOk = false;
        bool automationOk = false;

        if (auto* track = ensureTrack(session, 0)) {
            controller.setTrackTrimDb(*track, 0.0f);
            auto* trim = TrimPlugin::findOnTrack(*track);

            if (trim != nullptr && trim->trimParam != nullptr) {
                trim->setTrimDb(0.0f, &edit.getUndoManager());
                constexpr int blockSize = 480;
                juce::AudioBuffer<float> buffer(2, blockSize);
                te::MidiMessageArray midi;
                const te::TimeRange editRange(te::TimePosition::fromSeconds(0.0),
                                              te::TimePosition::fromSeconds(10.0));
                auto renderBlock = [&] {
                    for (int channel = 0; channel < 2; ++channel)
                        for (int sample = 0; sample < blockSize; ++sample)
                            buffer.setSample(channel, sample, 1.0f);

                    te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0,
                                                    editRange, true, false, false, false);
                    trim->applyToBuffer(context);
                };

                renderBlock();
                trim->setTrimDb(-12.0f, &edit.getUndoManager());
                float last = 0.0f;

                for (int block = 0; block < 20; ++block) {
                    renderBlock();
                    last = buffer.getSample(0, blockSize - 1);
                }

                const float expected = juce::Decibels::decibelsToGain(-12.0f);
                rampOk = std::abs(last - expected) < 0.01f;

                const float target = -6.0f;
                auto& curve = trim->trimParam->getCurve();
                curve.addPoint(te::EditPosition(te::BeatPosition::fromBeats(0.0)), target,
                               0.0f, &edit.getUndoManager());
                trim->trimParam->updateToFollowCurve(
                    edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1.0)));
                automationOk = nearly(trim->getEffectiveGainDb(), -6.0f, 0.01f);
                curve.clear(&edit.getUndoManager());
                controller.setTrackTrimDb(*track, 0.0f);
            }
        }

        check("Phase4_4D_TrimRampSettlesInMillisecondsAndFollowsAutomation",
              rampOk && automationOk);
    }

    // 4D. Dim Solo attenuates other tracks through Trim instead of hard muting.
    {
        auto* first = ensureTrack(session, 0);
        auto* second = ensureTrack(session, 1);
        bool ok = false;

        if (first != nullptr && second != nullptr) {
            controller.setDimSolo(false, -12.0f);
            controller.setTrackSoloed(*first, false);
            controller.setTrackSoloed(*second, false);
            controller.setTrackSoloed(*first, true);
            controller.setDimSolo(true, -15.0f);

            auto* firstTrim = TrimPlugin::findOnTrack(*first);
            auto* secondTrim = TrimPlugin::findOnTrack(*second);
            const bool enabledOk = controller.isDimSoloEnabled()
                                   && nearly(controller.getDimSoloDb(), -15.0f)
                                   && controller.isTrackSoloed(*first)
                                   && ! controller.isTrackSoloed(*second);
            const bool attenuateOk = firstTrim != nullptr && secondTrim != nullptr
                                     && nearly(firstTrim->getDimGainDb(), 0.0f)
                                     && nearly(secondTrim->getDimGainDb(), -15.0f)
                                     && ! static_cast<bool>(second->state.getProperty(te::IDs::solo, false));

            controller.setDimSolo(false, -12.0f);
            const bool restoreOk = ! controller.isDimSoloEnabled()
                                   && static_cast<bool>(first->state.getProperty(te::IDs::solo, false))
                                   && ! static_cast<bool>(second->state.getProperty(te::IDs::solo, false))
                                   && secondTrim != nullptr
                                   && nearly(secondTrim->getDimGainDb(), 0.0f);
            controller.setTrackSoloed(*first, false);
            ok = enabledOk && attenuateOk && restoreOk;
        }

        check("Phase4_4D_DimSoloAttenuatesInsteadOfHardMuting", ok);
    }

    // 4E. Snapshots capture and recall the mix in one undo step, and A/B recall
    // offsets the master Trim by the measured loudness delta.
    {
        auto* track = ensureTrack(session, 0);
        bool ok = false;

        if (track != nullptr) {
            MixSnapshotController snapshots(edit);
            snapshots.remove("A");
            snapshots.remove("B");
            controller.setMasterTrimDb(0.0f);
            controller.setDimSolo(false, -12.0f);

            auto reverb = session.getPluginHostManager().insertBuiltInOnTrack(*track, te::ReverbPlugin::xmlTypeName);
            auto* reverbPtr = reverb.get();
            controller.setTrackVolumeNormalized(*track, 0.70f);
            controller.setTrackPan(*track, -0.3f);
            controller.setTrackTrimDb(*track, -2.0f);
            controller.setTrackMuted(*track, false);

            if (reverbPtr != nullptr)
                reverbPtr->state.setProperty(te::IDs::enabled, false, &edit.getUndoManager());

            const bool savedA = snapshots.save("A", -14.0);
            controller.setTrackVolumeNormalized(*track, 0.40f);
            controller.setTrackPan(*track, 0.5f);
            controller.setTrackTrimDb(*track, 1.0f);

            if (reverbPtr != nullptr)
                reverbPtr->state.setProperty(te::IDs::enabled, true, &edit.getUndoManager());

            const bool savedB = snapshots.save("B", -17.0);
            const bool recalled = snapshots.recall("A");
            auto* volume = track->getVolumePlugin();
            auto* trim = TrimPlugin::findOnTrack(*track);
            const bool recallOk = recalled
                                  && volume != nullptr
                                  && nearly(volume->getSliderPos(), 0.70f, 1.0e-2f)
                                  && nearly(volume->getPan(), -0.3f, 1.0e-2f)
                                  && trim != nullptr && nearly(trim->getTrimDb(), -2.0f, 1.0e-2f)
                                  && reverbPtr != nullptr
                                  && ! static_cast<bool>(reverbPtr->state.getProperty(te::IDs::enabled, true));
            const bool oneStep = edit.getUndoManager().getUndoDescription().startsWith("Recall Snapshot A");
            const bool toggled = snapshots.toggleAb("A", "B", true);
            const bool matchOk = toggled
                                 && snapshots.getActiveName() == "B"
                                 && nearly(controller.getMasterTrimDb(), 3.0f, 1.0e-2f);

            // A is the fixed reference: going back to A must not inherit B's
            // loudness target, so the master trim returns to A's saved value.
            const bool toggledBack = snapshots.toggleAb("A", "B", true);
            const bool backOk = toggledBack
                                && snapshots.getActiveName() == "A"
                                && nearly(controller.getMasterTrimDb(), 0.0f, 1.0e-2f)
                                && trim != nullptr && nearly(trim->getTrimDb(), -2.0f, 1.0e-2f);

            snapshots.remove("A");
            snapshots.remove("B");
            controller.setMasterTrimDb(0.0f);
            controller.setTrackTrimDb(*track, 0.0f);

            if (reverbPtr != nullptr)
                reverbPtr->deleteFromParent();

            ok = savedA && savedB && recallOk && oneStep && matchOk && backOk;
        }

        check("Phase4_4E_MixSnapshotCaptureRecallAndLoudnessMatchedAb", ok);
    }

    // 4E. The agent highlight is a runtime overlay: no undo step, no focus change.
    {
        auto* track = ensureTrack(session, 0);
        const int undoBefore = edit.getUndoManager().getUndoDescriptions().size();

        auto args = makeObject();
        setProp(args, "trackId", track != nullptr ? track->itemID.toString() : juce::String());
        setProp(args, "startBeat", 4.0);
        setProp(args, "endBeat", 12.0);
        setProp(args, "label", "Agent check");
        setProp(args, "ttlMs", 5000);

        const auto result = service.execute("ui.highlight", args);
        const auto& highlight = session.getUiHighlight();
        const bool shown = result.status == "applied"
                           && highlight.active
                           && highlight.label == "Agent check"
                           && nearly(static_cast<float>(highlight.startBeat), 4.0f)
                           && nearly(static_cast<float>(highlight.endBeat), 12.0f);
        const bool noUndo = edit.getUndoManager().getUndoDescriptions().size() == undoBefore;
        const auto cleared = service.execute("ui.clearHighlight", makeObject());
        const bool clearedOk = cleared.status == "applied" && ! session.getUiHighlight().active;

        check("Phase4_4E_UiHighlightOverlayNonMutating", shown && noUndo && clearedOk);
    }
}

} // namespace kantus::tests
