#include "tests/Phase4SelfTests.h"

#include "dsp/TrimProcessor.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/MixSnapshotController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cmath>
#include <memory>
#include <optional>
#include <thread>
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

te::TimePosition beatTime(te::Edit& edit, double beat)
{
    return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
}

te::AutomatableParameter* panParameter(te::Track& track)
{
    for (const auto& ref : AutomationController::collectParameters(track))
        if (ref.isPan)
            return ref.parameter.get();

    return nullptr;
}

/** The clip's own region curve value (normalized) at an edit beat, or nothing outside the clip. */
std::optional<float> regionValueAt(te::Clip& clip, te::AutomatableParameter& parameter, double beat)
{
    auto* list = clip.getAutomationCurveList(false);

    if (list == nullptr)
        return std::nullopt;

    for (auto& modifier : list->getItems()) {
        if (te::getParameter(*modifier).get() != &parameter)
            continue;

        const auto values = te::getValuesAtEditPosition(
            *modifier, parameter, te::EditPosition(te::BeatPosition::fromBeats(beat)));

        if (! values.baseValue.has_value())
            return std::nullopt;

        return AutomationController::toNormalizedValue(parameter, *values.baseValue);
    }

    return std::nullopt;
}

bool regionValueMatches(te::Clip& clip, te::AutomatableParameter& parameter, double beat, float expected)
{
    const auto value = regionValueAt(clip, parameter, beat);
    return value.has_value() && nearly(*value, expected, 0.05f);
}

int regionCount(te::Clip& clip, const juce::String& paramId)
{
    return static_cast<int>(AutomationController::getRegionPoints(clip, paramId).size());
}

struct PointExpectation {
    double beat = 0.0;
    float value = 0.0f;
};

/** True when the track curve holds exactly the expected user points and nothing else. */
bool userPointsMatch(AutomationController& automation, te::AutomatableParameter& parameter,
                     const std::vector<PointExpectation>& expected)
{
    const auto points = automation.getPoints(parameter);

    if (points.size() != expected.size()
        || parameter.getCurve().getNumPoints() != static_cast<int>(expected.size()))
        return false;

    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (std::abs(points[i].beat - expected[i].beat) > 1.0e-3
            || ! nearly(points[i].value, expected[i].value, 1.0e-3f))
            return false;
    }

    return true;
}

bool writePhase4Tone(const juce::File& file, double seconds)
{
    constexpr double kSampleRate = 48000.0;
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(kSampleRate)
                                .withNumChannels(1)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(seconds * kSampleRate));
    juce::AudioBuffer<float> buffer(1, samples);

    for (int i = 0; i < samples; ++i)
        buffer.setSample(0, i,
                         0.2f * static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * 440.0
                                                            * static_cast<double>(i) / kSampleRate)));

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

/** RMS over every channel between two times, so a silent span reads as zero. */
double bufferRms(const juce::AudioBuffer<float>& buffer, double sampleRate, double startSec, double endSec)
{
    const int start = juce::jlimit(0, buffer.getNumSamples(), static_cast<int>(startSec * sampleRate));
    const int end = juce::jlimit(start, buffer.getNumSamples(), static_cast<int>(endSec * sampleRate));
    double sum = 0.0;
    long long count = 0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
        const auto* samples = buffer.getReadPointer(channel);

        for (int i = start; i < end; ++i) {
            sum += static_cast<double>(samples[i]) * static_cast<double>(samples[i]);
            ++count;
        }
    }

    return count > 0 ? std::sqrt(sum / static_cast<double>(count)) : 0.0;
}

bool hasWarningCode(const CommandResult& result, const juce::String& code)
{
    for (const auto& warning : result.warnings)
        if (property(warning, "code").toString() == code)
            return true;

    return false;
}

/** Removes the attached volume and pan properties from every volume plugin in the tree, recursively. */
void stripAttachedVolumeAndPan(juce::ValueTree tree)
{
    for (int i = 0; i < tree.getNumChildren(); ++i) {
        auto child = tree.getChild(i);

        if (child.hasType(te::IDs::PLUGIN)
            && child.getProperty(te::IDs::type).toString() == te::VolumeAndPanPlugin::xmlTypeName) {
            child.removeProperty(te::IDs::volume, nullptr);
            child.removeProperty(te::IDs::pan, nullptr);
        }

        stripAttachedVolumeAndPan(child);
    }
}

/**
 * The Edit's XML with the change timestamp and the attached volume and pan values removed.
 * Tracktion mirrors an automated parameter into those values on the message thread during
 * any playback, so they are excluded from comparisons of the model's real state.
 */
juce::String normalisedEditXml(te::Edit& edit)
{
    auto copy = edit.state.createCopy();
    copy.removeProperty(te::IDs::lastSignificantChange, nullptr);
    stripAttachedVolumeAndPan(copy);
    return copy.toXmlString();
}

/**
 * Pumps the message loop until the whole Edit XML, mirrored parameter values included, has
 * stopped changing, so the asynchronous work left by setup or by a render has finished
 * before a snapshot is taken.
 */
void settleMessageThread(te::Edit& edit)
{
    constexpr juce::uint32 kMinimumMs = 300;
    constexpr juce::uint32 kMaximumMs = 3000;
    const auto start = juce::Time::getMillisecondCounter();
    auto previous = edit.state.toXmlString();
    int unchangedPumps = 0;

    for (;;) {
        juce::MessageManager::getInstance()->runDispatchLoopUntil(50);

        const auto current = edit.state.toXmlString();
        const auto elapsed = juce::Time::getMillisecondCounter() - start;
        unchangedPumps = current == previous ? unchangedPumps + 1 : 0;
        previous = current;

        if (elapsed >= kMaximumMs || (unchangedPumps >= 2 && elapsed >= kMinimumMs))
            break;
    }
}

/** Counts Edit model callbacks that arrive on any thread other than the message thread. */
struct OffThreadEditWriteCounter : juce::ValueTree::Listener {
    void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&) override
    {
        countIfOffThread();
    }

    void valueTreeChildAdded(juce::ValueTree&, juce::ValueTree&) override
    {
        countIfOffThread();
    }

    void valueTreeChildRemoved(juce::ValueTree&, juce::ValueTree&, int) override
    {
        countIfOffThread();
    }

    void valueTreeChildOrderChanged(juce::ValueTree&, int, int) override
    {
        countIfOffThread();
    }

    void valueTreeParentChanged(juce::ValueTree&) override
    {
        countIfOffThread();
    }

    void countIfOffThread()
    {
        if (! juce::MessageManager::getInstance()->isThisTheMessageThread())
            count.fetch_add(1);
    }

    std::atomic<int> count { 0 };
};

} // namespace

void runPhase4SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    CommandService service(session);

    // While automation is off for the whole song, a curve made on a new track is silent, and so
    // is the one on a copy of that track.
    {
        auto other = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController project(session.getEngine(), *other);
        AutomationController automation(*other);
        automation.setMode(AutomationController::Mode::off);
        const auto silent = [](te::AudioTrack* track) {
            auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr;
            return volume != nullptr && volume->volParam->getCurve().getNumPoints() == 1
                   && static_cast<bool>(volume->volParam->getCurve().bypass.get());
        };
        auto* track = other->insertNewAudioTrack(te::TrackInsertPoint(nullptr, nullptr), nullptr).get();
        const bool written = track != nullptr && track->getVolumePlugin() != nullptr
                             && automation.addPoint(*track->getVolumePlugin()->volParam, 2.0, 0.5f);
        auto* copy = written ? project.duplicateTrack(*track, true, "Duplicate Track") : nullptr;
        check("4A_OffForTheWholeSong_KeepsNewAndCopiedCurvesSilent", written && silent(track) && silent(copy));
    }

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

    // 4A. The fader in a track's header records like the one on its strip.
    {
        auto* track = ensureTrack(session, 0);
        auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr;
        if (volume == nullptr || volume->volParam == nullptr) {
            check("Phase4_4A_HeaderFaderRecordsATouch", false);
        } else {
            AutomationController automation(edit);
            NormaLookAndFeel headerLook;
            ArrangeTimelineComponent arrange(edit, controller, headerLook);
            arrange.setSize(1000, 600);
            arrange.refreshFromEdit();
            auto& fader = arrange.getTrackHeaderFaderForTest(0);
            const auto drag = [&](double to) {
                fader.onDragStart();
                fader.setValue(to, juce::sendNotificationSync);
                fader.onDragEnd();
            };

            automation.setTrackMode(*track, AutomationController::Mode::read);
            automation.clear(*volume->volParam);
            drag(0.4);
            const bool readOk = automation.getPoints(*volume->volParam).empty() && nearly(volume->getSliderPos(), 0.4f, 1.0e-2f)
                                && edit.getUndoManager().getUndoDescription() == "Adjust Volume";
            automation.setTrackMode(*track, AutomationController::Mode::touch);
            drag(0.7);
            const auto points = automation.getPoints(*volume->volParam);
            const bool touchOk = ! points.empty() && nearly(points.back().value, 0.7f, 1.0e-2f)
                                 && edit.getUndoManager().getUndoDescription() == "Write Automation (touch)";
            edit.getUndoManager().undo();
            const bool undoOk = automation.getPoints(*volume->volParam).empty() && nearly(volume->getSliderPos(), 0.4f, 1.0e-2f);
            automation.setTrackMode(*track, AutomationController::Mode::read);
            check("Phase4_4A_HeaderFaderRecordsATouch", readOk && touchOk && undoOk);
        }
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

    // 4C. Region automation is clip-local automation. It moves with the clip,
    // duplicates with it, splits into halves that each keep their own points, and
    // converts in both directions without ever writing the track curve.
    {
        auto* regionTrack = controller.addMidiTrack("Phase4 Region Track");
        bool ok = false;

        if (regionTrack != nullptr) {
            AutomationController automation(edit);
            auto* pan = panParameter(*regionTrack);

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
                const bool trackUntouched = pan->getCurve().getNumPoints() == 0;
                const bool evaluatedOk = regionValueMatches(*clip, *pan, regionStartBeat + 2.0, 0.6f)
                                         && ! regionValueAt(*clip, *pan, regionStartBeat + 10.0);
                const bool storedOk = stored && storedPoints.size() == 3 && trackUntouched && evaluatedOk;

                const double originalStart = clip->getPosition().getStart().inSeconds();
                const auto moveTo = clip->getPosition().getStart()
                                    + te::TimeDuration::fromSeconds(edit.tempoSequence.toTime(
                                          te::BeatPosition::fromBeats(8.0)).inSeconds());
                clip->setStart(moveTo, false, true);
                const double movedStartBeat = beatOf(edit, clip->getPosition().getStart());
                const auto movedPoints = AutomationController::getRegionPoints(*clip, "pan");
                const bool moveOk = movedPoints.size() == 3
                                    && nearly(static_cast<float>(movedPoints[0].beat), 0.0f)
                                    && clip->getPosition().getStart().inSeconds() > originalStart
                                    && regionValueMatches(*clip, *pan, movedStartBeat + 2.0, 0.6f)
                                    && ! regionValueAt(*clip, *pan, regionStartBeat + 2.0);

                auto* duplicate = controller.duplicateClip(*clip);
                const bool duplicateOk = duplicate != nullptr
                                         && AutomationController::getRegionPoints(*duplicate, "pan").size() == 3
                                         && regionValueMatches(*duplicate, *pan,
                                                               beatOf(edit, duplicate->getPosition().getStart())
                                                                   + 2.0,
                                                               0.6f);

                bool splitOk = false;
                bool convertOk = false;

                if (duplicate != nullptr) {
                    const double duplicateStartBeat = beatOf(edit, duplicate->getPosition().getStart());
                    const auto splitTime = edit.tempoSequence.toTime(
                        te::BeatPosition::fromBeats(duplicateStartBeat + 2.0));

                    if (auto* right = track->splitClip(*duplicate, splitTime)) {
                        // Each half keeps the points inside its own visible range, rebased to
                        // its own start. The point on the split line is in both halves.
                        const auto leftPoints = AutomationController::getRegionPoints(*duplicate, "pan");
                        const auto rightPoints = AutomationController::getRegionPoints(*right, "pan");
                        splitOk = leftPoints.size() == 2 && rightPoints.size() == 2
                                  && nearly(static_cast<float>(leftPoints.front().beat), 0.0f)
                                  && nearly(static_cast<float>(leftPoints.back().beat), 2.0f)
                                  && nearly(static_cast<float>(rightPoints.front().beat), 0.0f)
                                  && nearly(static_cast<float>(rightPoints.front().value), 0.6f)
                                  && nearly(static_cast<float>(rightPoints.back().beat), 2.0f)
                                  && nearly(static_cast<float>(rightPoints.back().value), 0.9f)
                                  && nearly(static_cast<float>(leftPoints.back().value), 0.6f)
                                  && regionValueMatches(*duplicate, *pan, duplicateStartBeat + 1.999, 0.6f)
                                  && regionValueMatches(*right, *pan,
                                                        beatOf(edit, right->getPosition().getStart()),
                                                        0.6f);

                        automation.clear(*pan);
                        const bool converted = automation.convertRegionToTrack(*duplicate, *track, "pan");
                        const auto trackPoints = automation.getPoints(*pan);
                        convertOk = converted && trackPoints.size() == 2
                                    && AutomationController::getRegionPoints(*duplicate, "pan").empty()
                                    && nearly(static_cast<float>(trackPoints[0].beat),
                                              static_cast<float>(duplicateStartBeat))
                                    && nearly(static_cast<float>(trackPoints[1].beat),
                                              static_cast<float>(duplicateStartBeat + 2.0));
                    }
                }

                automation.clear(*pan);
                AutomationController::setRegionPoints(*clip, "pan", {}, "Clear Region Automation");
                ok = storedOk && moveOk && duplicateOk && splitOk && convertOk;
            }
        }

        check("Phase4_4C_RegionAutomationMovesSplitsAndConvertsCleanly", ok);
    }

    // 4F. Undo and redo of region edits never touch user points on the track curve.
    // Each step is checked against the exact expected state.
    {
        auto* undoTrack = controller.addMidiTrack("Phase4 Undo Track");
        bool ok = false;

        if (undoTrack != nullptr) {
            AutomationController automation(edit);
            auto* pan = panParameter(*undoTrack);
            auto clipPtr = undoTrack->insertMIDIClip("Undo Region",
                                                     te::TimeRange(beatTime(edit, 0.0), beatTime(edit, 8.0)),
                                                     nullptr);
            auto* clip = clipPtr.get();

            if (pan != nullptr && clip != nullptr) {
                const std::vector<AutomationController::RegionPoint> region {
                    { 0.0, 0.2f, 0.0f }, { 2.0, 0.6f, 0.0f }, { 4.0, 0.9f, 0.0f } };
                const std::vector<PointExpectation> onlyA { { 1.0, 0.3f } };
                const std::vector<PointExpectation> both { { 1.0, 0.3f }, { 20.0, 0.8f } };

                bool steps = automation.addPoint(*pan, 1.0, 0.3f, "Add User Point A")
                             && AutomationController::setRegionPoints(*clip, "pan", region,
                                                                      "Set Region Automation")
                             && automation.addPoint(*pan, 20.0, 0.8f, "Add User Point B");

                edit.getUndoManager().beginNewTransaction("Move Region");
                clip->setStart(beatTime(edit, 4.0), false, true);

                // After the three edits and the move.
                steps = steps && userPointsMatch(automation, *pan, both)
                        && regionCount(*clip, "pan") == 3
                        && nearly(static_cast<float>(beatOf(edit, clip->getPosition().getStart())), 4.0f);

                edit.undo();  // Move Clip
                steps = steps && userPointsMatch(automation, *pan, both)
                        && regionCount(*clip, "pan") == 3
                        && nearly(static_cast<float>(beatOf(edit, clip->getPosition().getStart())), 0.0f);

                edit.undo();  // Add User Point B
                steps = steps && userPointsMatch(automation, *pan, onlyA)
                        && regionCount(*clip, "pan") == 3;

                edit.undo();  // Set Region Automation
                steps = steps && userPointsMatch(automation, *pan, onlyA)
                        && regionCount(*clip, "pan") == 0;

                edit.redo();  // Set Region Automation
                steps = steps && userPointsMatch(automation, *pan, onlyA)
                        && regionCount(*clip, "pan") == 3;

                edit.redo();  // Add User Point B
                steps = steps && userPointsMatch(automation, *pan, both)
                        && regionCount(*clip, "pan") == 3;

                // userPointsMatch also checks the raw track curve count, so a region
                // point that leaked onto the track would fail the last step.
                ok = steps;

                automation.clear(*pan);
                AutomationController::setRegionPoints(*clip, "pan", {}, "Clear Region Automation");
            }
        }

        check("Phase4_RegionAutomationUndoNeverTouchesUserPoints", ok);
    }

    // 4G. Bouncing with region automation leaves the Edit model untouched and the render
    // still obeys the region. The bounce runs on a worker thread like the app does, and
    // the contract checked here is that the worker never writes the Edit's ValueTree, the
    // render adds no undo actions, the clip and its automation curves are unchanged, and
    // the volume parameter ends at its base value. Tracktion mirrors an automated value
    // into the volume plugin's property on the message thread with no undo record, as it
    // does during any playback, so that mirror is excluded from the whole-Edit compare.
    {
        auto bounceEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        bounceEdit->getUndoManager().clearUndoHistory();
        auto bounceTracks = te::getAudioTracks(*bounceEdit);
        auto* track = bounceTracks.isEmpty() ? nullptr : bounceTracks[0];
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPhase4Bounce_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const auto tone = tempDir.getChildFile("bounce_tone.wav");
        bool ok = false;
        // The check callback is the only output that reaches the self-test log, so the
        // reasons for a failure travel in the check's name.
        juce::String failureDetail = " (setup failed)";

        if (track != nullptr && writePhase4Tone(tone, 4.0)) {
            auto clipPtr = track->insertWaveClip("Bounce Tone", tone,
                                                 te::ClipPosition { te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                                                  te::TimePosition::fromSeconds(4.0)),
                                                                    {} },
                                                 false);
            auto* clip = clipPtr.get();
            auto* volume = track->getVolumePlugin();

            if (clip != nullptr && volume != nullptr && volume->volParam != nullptr) {
                // Normal level for the first half, silence from the middle of the clip on.
                const float normal = volume->volParam->getCurrentNormalisedValue();
                const double lengthBeats = clip->getLengthInBeats().inBeats();
                const double half = lengthBeats * 0.5;
                const std::vector<AutomationController::RegionPoint> region {
                    { 0.0, normal, 0.0f },
                    { half, normal, 0.0f },
                    { half + 0.001, 0.0f, 0.0f },
                    { lengthBeats, 0.0f, 0.0f } };
                AutomationController::setRegionPoints(*clip, volume->volParam->paramID, region,
                                                      "Set Region Volume");

                // Setup leaves asynchronous message work pending, so let it finish first.
                settleMessageThread(*bounceEdit);
                const auto before = normalisedEditXml(*bounceEdit);
                const auto clipBefore = clip->state.toXmlString();
                const float valueBefore = volume->volParam->getCurrentValue();
                const float panBefore = volume->panParam != nullptr ? volume->panParam->getCurrentValue() : 0.0f;

                ExportController exporter(*bounceEdit);
                ExportSettings settings;
                settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                               te::TimePosition::fromSeconds(4.0));
                settings.format = ExportSettings::Format::wav;
                settings.bitDepth = 24;
                const auto output = tempDir.getChildFile("bounce_region.wav");

                OffThreadEditWriteCounter offThreadCounter;
                bounceEdit->state.addListener(&offThreadCounter);
                bounceEdit->getUndoManager().beginNewTransaction();
                const auto undoBefore = bounceEdit->getUndoManager().getUndoDescriptions();

                ExportOutcome outcome;
                std::atomic<bool> finished { false };
                std::thread worker([&] {
                    outcome = exporter.exportTo(output, settings);
                    finished.store(true);
                });

                const auto deadline = juce::Time::getMillisecondCounter() + 120000u;

                while (! finished.load() && juce::Time::getMillisecondCounter() < deadline)
                    juce::MessageManager::getInstance()->runDispatchLoopUntil(10);

                worker.join();

                // The render's own message-thread mirroring finishes during this settle.
                settleMessageThread(*bounceEdit);
                bounceEdit->state.removeListener(&offThreadCounter);

                const int offThreadWrites = offThreadCounter.count.load();
                const bool normalisedUnchanged = normalisedEditXml(*bounceEdit) == before;
                const bool clipUnchanged = clip->state.toXmlString() == clipBefore;
                const bool undoUnchanged
                    = bounceEdit->getUndoManager().getUndoDescriptions() == undoBefore
                      && bounceEdit->getUndoManager().getNumActionsInCurrentTransaction() == 0;
                const float valueAfter = volume->volParam->getCurrentValue();
                const bool valueRestored = std::abs(valueAfter - valueBefore) < 1.0e-5f;
                const float panAfter = volume->panParam != nullptr ? volume->panParam->getCurrentValue() : 0.0f;
                const bool panRestored = std::abs(panAfter - panBefore) < 1.0e-5f;

                juce::AudioFormatManager formats;
                formats.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(output));
                double firstRms = 0.0;
                double secondRms = 1.0;

                if (reader != nullptr && outcome.success) {
                    const int numSamples = static_cast<int>(reader->lengthInSamples);
                    juce::AudioBuffer<float> rendered(static_cast<int>(reader->numChannels), numSamples);
                    reader->read(&rendered, 0, numSamples, 0, true, true);
                    firstRms = bufferRms(rendered, reader->sampleRate, 0.25, 1.75);
                    secondRms = bufferRms(rendered, reader->sampleRate, 2.25, 3.75);
                }

                // A 0.2 peak tone reads about 0.1 to 0.14 RMS depending on the pan law, so
                // the loud bound stays well under that while silence must be near zero.
                ok = outcome.success && offThreadWrites == 0 && normalisedUnchanged && clipUnchanged
                     && undoUnchanged && valueRestored && panRestored && firstRms > 0.05 && secondRms < 0.01;

                juce::StringArray failures;

                if (! outcome.success)
                    failures.add("export failed: " + outcome.error);

                if (offThreadWrites != 0)
                    failures.add("the worker wrote to the Edit off the message thread");

                if (! normalisedUnchanged)
                    failures.add("the normalised Edit XML changed");

                if (! clipUnchanged)
                    failures.add("the clip state or its automation curves changed");

                if (! undoUnchanged)
                    failures.add("the render added undo actions");

                if (! valueRestored)
                    failures.add("volume did not return to its base value");

                if (! panRestored)
                    failures.add("pan did not return to its base value");

                if (! (firstRms > 0.05))
                    failures.add("the region's loud half was too quiet");

                if (! (secondRms < 0.01))
                    failures.add("the region's silent half was too loud");

                failureDetail = ok ? juce::String()
                                   : " (" + failures.joinIntoString("; ")
                                         + "; offThreadWrites=" + juce::String(offThreadWrites)
                                         + ", volume before " + juce::String(static_cast<double>(valueBefore))
                                         + " after " + juce::String(static_cast<double>(valueAfter))
                                         + ", pan before " + juce::String(static_cast<double>(panBefore))
                                         + " after " + juce::String(static_cast<double>(panAfter))
                                         + ", firstRms=" + juce::String(firstRms)
                                         + ", secondRms=" + juce::String(secondRms) + ")";
            }
        }

        tempDir.deleteRecursively();
        check("Phase4_RegionAutomationBounceLeavesEditUntouched" + (ok ? juce::String() : failureDetail), ok);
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
            const bool oneStep = edit.getUndoManager().getUndoDescription().startsWith("Switch to Mix A");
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

    // Audit32 4.5: the tempo guard snapshots automation on every track type, not only audio.
    {
        auto* audio = ensureTrack(session, 0);
        auto folder = edit.insertNewFolderTrack(te::TrackInsertPoint::getEndOfTracks(edit),
                                                nullptr, true);
        auto* folderVolume = folder != nullptr ? folder->getVolumePlugin() : nullptr;
        bool ok = audio != nullptr && folderVolume != nullptr;
        int beforeCount = 0;
        int afterCount = 0;

        if (ok) {
            AutomationController automation(edit);
            automation.clear(*folderVolume->volParam);
            automation.addPoint(*folderVolume->volParam, 16.0, 0.2f);

            const auto before = automation.getPoints(*folderVolume->volParam);
            beforeCount = static_cast<int>(before.size());
            {
                AutomationController::TempoGuard guard(edit);
                TempoMapController map(edit);
                map.setTempoAtBeat(12.0, 144.0);
            }
            const auto after = automation.getPoints(*folderVolume->volParam);
            afterCount = static_cast<int>(after.size());

            ok = before.size() == 1 && after.size() == 1
                 && nearly(static_cast<float>(before[0].beat),
                           static_cast<float>(after[0].beat), 1.0e-2f);

            edit.deleteTrack(folder.get());
        }

        check("Audit32 4.5 TempoGuard keeps folder-track automation on its beats"
                  + (ok ? juce::String()
                        : juce::String(" points=") + juce::String(beforeCount)
                              + "/" + juce::String(afterCount)),
              ok);
    }
}

} // namespace kantus::tests
