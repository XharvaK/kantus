#include "engine/AutomationController.h"

#include "engine/KomitesPlugins.h"
#include "dsp/TrimProcessor.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <list>

namespace kantus {
namespace {

const juce::Identifier kAutomationModeProperty("kantusAutomationMode");
const juce::Identifier kActiveParameterProperty("kantusActiveAutoParamId");
const juce::Identifier kRegionAutomationNode("KANTUS_REGION_AUTOMATION");
const juce::Identifier kRegionParamNode("PARAM");
const juce::Identifier kRegionPointNode("PT");
const juce::Identifier kRegionIdProperty("id");
const juce::Identifier kRegionBeatProperty("beat");
const juce::Identifier kRegionValueProperty("value");
const juce::Identifier kRegionCurveProperty("curve");
// Written by the retired projection pass. Only the legacy migration reads it.
const juce::Identifier kLegacyProjectionProperty("kantusRegionProjection");

constexpr double kRegionEpsilon = 1.0e-6;
// Gesture edge points sit this far outside the recorded range. Touch returns to the
// existing curve one edge step after the release.
constexpr double kGestureEdgeBeats = 1.0e-3;

te::EditPosition positionForBeat(te::AutomationCurve& curve, te::Edit& edit, double beat)
{
    if (curve.timeBase == te::AutomationCurve::TimeBase::beats)
        return te::EditPosition(te::BeatPosition::fromBeats(beat));
    return te::EditPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)));
}

double beatForPosition(te::Edit& edit, te::EditPosition position)
{
    return te::toBeats(position, edit.tempoSequence).inBeats();
}

bool isNearlyEqual(double a, double b, double tolerance = 1.0e-6)
{
    return std::abs(a - b) <= tolerance;
}

/** UI automation values are normalized 0..1; curves store parameter units. */
float parameterValueFor(const te::AutomatableParameter& parameter, float normalized)
{
    return parameter.valueRange.convertFrom0to1(juce::jlimit(0.0f, 1.0f, normalized));
}

float normalizedFor(const te::AutomatableParameter& parameter, float value)
{
    return juce::jlimit(0.0f, 1.0f, parameter.valueRange.convertTo0to1(value));
}

/**
 * Clip automation curves measure beats from the clip's content start (start minus
 * offset), so region beat zero sits at this curve beat. The curve beat of a region
 * point is therefore region beat plus this origin.
 */
double regionOriginBeat(const te::Clip& clip)
{
    return clip.getStartBeat().inBeats() - clip.getContentStartBeat().inBeats();
}

/** Returns the clip's absolute automation curve for a parameter, or null when there is none. */
te::AutomationCurveModifier::Ptr findRegionModifier(te::Clip& clip, const te::AutomatableParameter& parameter)
{
    // Clips build their curve list when they are constructed, so this read never
    // writes to the Edit.
    auto* list = clip.getAutomationCurveList(false);

    if (list == nullptr)
        return {};

    for (auto& modifier : list->getItems())
        if (te::getParameter(*modifier).get() == &parameter)
            return modifier;

    return {};
}

bool isInternalParameterPlugin(const te::Plugin* plugin)
{
    return dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::LevelMeterPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxSendPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxReturnPlugin*>(plugin) != nullptr
           || dynamic_cast<const TrimPlugin*>(plugin) != nullptr
           || komites::isListenerPlugin(plugin);
}

/** Sets bypass on all three curves of a clip curve modifier. Returns true when anything changed. */
bool setModifierBypass(te::AutomationCurveModifier& modifier, bool bypassed)
{
    bool changed = false;

    for (auto type : { te::CurveModifierType::absolute,
                       te::CurveModifierType::relative,
                       te::CurveModifierType::scale }) {
        auto& curve = modifier.getCurve(type).curve;

        if (static_cast<bool>(curve.bypass.get()) != bypassed) {
            curve.bypass = bypassed;
            changed = true;
        }
    }

    return changed;
}

te::VolumeAndPanPlugin* volumePluginFor(te::Track& track)
{
    if (auto* audio = dynamic_cast<te::AudioTrack*>(&track))
        return audio->getVolumePlugin();
    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track))
        return folder->getVolumePlugin();
    return nullptr;
}

//==============================================================================
// Transport passes. Controllers are made per UI call, so the state that Latch and Write carry past
// one call lives beside the Edit. Entries exist only while the transport plays and are taken at Stop.

/** A span a gesture wrote during a pass. Write leaves these spans to the gesture. */
struct PassSpan {
    te::AutomatableParameter* parameter = nullptr;
    double startBeat = 0.0;
    double endBeat = 0.0;
};

/** A Latch release during playback. Its value is written from the release beat to the stop beat. */
struct LatchHold {
    te::AutomatableParameter* parameter = nullptr;
    double releaseBeat = 0.0;
    float value = 0.0f;
};

/** The last value a gesture or a Latch hold wrote during a pass, in normalized UI units. */
struct PassValue {
    te::AutomatableParameter* parameter = nullptr;
    float value = 0.0f;
};

struct TransportPass {
    bool playing = false;
    double startBeat = 0.0;
    // The undo position at the latest Latch release. Stop joins the held writes to that
    // transaction while it is still the open one.
    juce::String latchUndoSignature;
    std::vector<LatchHold> holds;
    std::vector<PassSpan> spans;
    // Write uses these at Stop instead of the parameter's curve-driven value.
    std::vector<PassValue> lastValues;
};

struct TransportPassEntry {
    // Identifies the Edit. The copy keeps the state tree alive, so a reused Edit address cannot match.
    juce::ValueTree editState;
    TransportPass pass;
};

std::vector<TransportPassEntry>& transportPasses()
{
    static std::vector<TransportPassEntry> entries;
    return entries;
}

TransportPass* findTransportPass(const te::Edit& edit)
{
    for (auto& entry : transportPasses())
        if (entry.editState == edit.state)
            return &entry.pass;

    return nullptr;
}

TransportPass& transportPassFor(te::Edit& edit)
{
    if (auto* pass = findTransportPass(edit))
        return *pass;

    transportPasses().push_back({ edit.state, {} });
    return transportPasses().back().pass;
}

std::optional<TransportPass> takeTransportPass(te::Edit& edit)
{
    auto& entries = transportPasses();

    for (auto entry = entries.begin(); entry != entries.end(); ++entry) {
        if (entry->editState == edit.state) {
            auto pass = std::move(entry->pass);
            entries.erase(entry);
            return pass;
        }
    }

    return std::nullopt;
}

/**
 * Replaces the curve between two beats with one flat value. The value just before the span stays as an
 * anchor one edge step earlier, as a gesture rewrite does. The caller owns the undo transaction.
 */
void writeFlatSpan(te::Edit& edit, te::AutomatableParameter& parameter,
                   double startBeat, double endBeat, float normalized)
{
    auto& curve = parameter.getCurve();
    auto& um = edit.getUndoManager();
    const float defaultValue = parameter.getCurrentBaseValue();
    const double anchorBeat = startBeat - kGestureEdgeBeats;
    const bool hasAnchor = curve.getNumPoints() > 0 && anchorBeat >= 0.0;
    // Read before the old points inside the span are removed.
    const float valueBefore = hasAnchor
        ? curve.getValueAt(positionForBeat(curve, edit, anchorBeat), defaultValue)
        : 0.0f;

    for (int i = curve.getNumPoints(); --i >= 0;) {
        const double pointBeat = beatForPosition(edit, curve.getPointPosition(i));

        if (pointBeat + 1.0e-6 >= startBeat && pointBeat <= endBeat + 1.0e-6)
            curve.removePoint(i, &um);
    }

    if (hasAnchor) {
        bool anchored = false;

        for (int i = 0; i < curve.getNumPoints(); ++i) {
            if (std::abs(beatForPosition(edit, curve.getPointPosition(i)) - anchorBeat) <= 1.0e-6) {
                anchored = true;
                break;
            }
        }

        if (! anchored)
            curve.addPoint(positionForBeat(curve, edit, anchorBeat), valueBefore, 0.0f, &um);
    }

    const float value = parameterValueFor(parameter, normalized);
    curve.addPoint(positionForBeat(curve, edit, startBeat), value, 0.0f, &um);
    curve.addPoint(positionForBeat(curve, edit, endBeat), value, 0.0f, &um);

    parameter.curveHasChanged();
    // The span ends at the stop beat, so the control follows the curve there, not at the playhead.
    parameter.updateToFollowCurve(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat)));
}

/** The parts of [startBeat, endBeat] that no span of this parameter covers. */
std::vector<std::pair<double, double>> uncoveredBeats(double startBeat, double endBeat,
                                                      const te::AutomatableParameter* parameter,
                                                      const std::vector<PassSpan>& spans)
{
    std::vector<PassSpan> covering;

    for (const auto& span : spans)
        if (span.parameter == parameter)
            covering.push_back(span);

    std::sort(covering.begin(), covering.end(),
              [](const PassSpan& a, const PassSpan& b) { return a.startBeat < b.startBeat; });

    std::vector<std::pair<double, double>> result;
    double cursor = startBeat;

    for (const auto& span : covering) {
        if (cursor >= endBeat)
            break;

        if (span.startBeat > cursor)
            result.emplace_back(cursor, std::min(span.startBeat, endBeat));

        cursor = std::max(cursor, span.endBeat);
    }

    if (cursor < endBeat)
        result.emplace_back(cursor, endBeat);

    result.erase(std::remove_if(result.begin(), result.end(),
                                [](const std::pair<double, double>& range) {
                                    return range.second - range.first <= 1.0e-4;
                                }),
                 result.end());
    return result;
}

/**
 * Writes the Latch holds that match from their release beat to the stop beat. An empty predicate
 * matches every hold. The writes join the open Latch transaction when nothing else has started one.
 */
/** True while the parameter still belongs to the Edit. A pass keeps raw pointers, and a plugin can be
    removed while the transport plays, so a pointer is compared against the live list before any use. */
bool isLiveParameter(te::Edit& edit, const te::AutomatableParameter* parameter)
{
    if (parameter == nullptr)
        return false;

    for (auto* live : edit.getAllAutomatableParams(true))
        if (live == parameter)
            return true;

    return false;
}

/** Remembers what a gesture or hold last wrote, so a Write pass does not fall back to the curve. */
void notePassValue(TransportPass& pass, te::AutomatableParameter& parameter, float value)
{
    for (auto& entry : pass.lastValues) {
        if (entry.parameter == &parameter) {
            entry.value = value;
            return;
        }
    }

    pass.lastValues.push_back({ &parameter, value });
}

std::optional<float> lastPassValue(const TransportPass& pass, const te::AutomatableParameter& parameter)
{
    for (const auto& entry : pass.lastValues)
        if (entry.parameter == &parameter)
            return entry.value;

    return std::nullopt;
}

void finishLatchHolds(te::Edit& edit, TransportPass& pass, double stopBeat,
                      const std::function<bool(const LatchHold&)>& matches)
{
    std::vector<LatchHold> remaining;
    bool joined = false;

    for (const auto& hold : pass.holds) {
        if (! isLiveParameter(edit, hold.parameter))
            continue;

        if (matches && ! matches(hold)) {
            remaining.push_back(hold);
            continue;
        }

        if (! joined) {
            auto& um = edit.getUndoManager();
            joined = um.getNumActionsInCurrentTransaction() > 0
                     && undo::makeHistoryPositionSignature(um) == pass.latchUndoSignature;

            if (! joined)
                undo::beginTransaction(edit, "Write Automation (latch)");

            joined = true;
        }

        const double endBeat = std::max(stopBeat, hold.releaseBeat + 1.0e-4);
        writeFlatSpan(edit, *hold.parameter, hold.releaseBeat, endBeat, hold.value);
        pass.spans.push_back({ hold.parameter, hold.releaseBeat, endBeat });
        notePassValue(pass, *hold.parameter, hold.value);
    }

    pass.holds = std::move(remaining);
}

} // namespace

AutomationController::AutomationController(te::Edit& editToUse)
    : edit(editToUse),
      gesture(gestureFor(editToUse))
{
}

AutomationController::Gesture& AutomationController::gestureFor(te::Edit& edit)
{
    // A list keeps every entry's address stable. The state copy identifies the Edit; an entry whose
    // Edit is gone (only this copy still refers to the state) is dropped. Message thread only.
    static std::list<std::pair<juce::ValueTree, Gesture>> gestures;

    gestures.remove_if([&edit](const auto& entry) {
        return entry.first != edit.state && entry.first.getReferenceCount() <= 1;
    });

    for (auto& entry : gestures)
        if (entry.first == edit.state)
            return entry.second;

    gestures.emplace_back(edit.state, Gesture {});
    return gestures.back().second;
}

juce::String AutomationController::modeToString(Mode mode)
{
    switch (mode) {
        case Mode::off: return "off";
        case Mode::read: return "read";
        case Mode::touch: return "touch";
        case Mode::latch: return "latch";
        case Mode::write: return "write";
    }
    return "read";
}

std::optional<AutomationController::Mode> AutomationController::modeFromString(const juce::String& text)
{
    const auto lower = text.trim().toLowerCase();
    if (lower == "off") return Mode::off;
    if (lower == "read") return Mode::read;
    if (lower == "touch") return Mode::touch;
    if (lower == "latch") return Mode::latch;
    if (lower == "write") return Mode::write;
    return std::nullopt;
}

AutomationController::Mode AutomationController::getMode() const
{
    const auto stored = edit.state.getProperty(kAutomationModeProperty).toString();
    return modeFromString(stored).value_or(Mode::read);
}

void AutomationController::setMode(Mode mode)
{
    undo::beginTransaction(edit, "Set Automation Mode");
    edit.state.setProperty(kAutomationModeProperty, modeToString(mode), &edit.getUndoManager());

    // Tracks without a stored mode move with this change. A track that was holding a Latch value
    // but no longer resolves to Latch ends its hold here, and every curve re-reads its bypass.
    if (auto* pass = findTransportPass(edit); pass != nullptr && pass->playing && ! pass->holds.empty()) {
        finishLatchHolds(edit, *pass, beatForPosition(edit, edit.getTransport().getPosition()),
                         [this](const LatchHold& hold) {
                             auto* track = hold.parameter != nullptr ? hold.parameter->getTrack() : nullptr;
                             return track == nullptr || getTrackMode(*track) != Mode::latch;
                         });
    }

    refreshAllBypass();
    refreshRecordManager();
}

AutomationController::Mode AutomationController::getTrackMode(const te::Track& track) const
{
    const auto stored = track.state.getProperty(kAutomationModeProperty).toString();

    if (stored.isEmpty())
        return getMode();

    return modeFromString(stored).value_or(getMode());
}

void AutomationController::setTrackMode(te::Track& track, Mode mode)
{
    const bool leavingLatch = getTrackMode(track) == Mode::latch && mode != Mode::latch;
    undo::beginTransaction(edit, "Set Track Automation Mode");
    track.state.setProperty(kAutomationModeProperty, modeToString(mode), &edit.getUndoManager());

    // A held Latch value ends when its track leaves Latch, not only at Stop.
    if (leavingLatch) {
        if (auto* pass = findTransportPass(edit); pass != nullptr && pass->playing && ! pass->holds.empty()) {
            finishLatchHolds(edit, *pass, beatForPosition(edit, edit.getTransport().getPosition()),
                             [&track](const LatchHold& hold) { return hold.parameter->getTrack() == &track; });
        }
    }

    refreshTrackBypass(track);
    refreshRecordManager();
}

bool AutomationController::isAutomationPlaybackActive(const te::Track& track) const
{
    return getTrackMode(track) != Mode::off;
}

juce::String AutomationController::parameterKey(const te::AutomatableParameter& parameter)
{
    const auto* plugin = parameter.getPlugin();

    if (plugin == nullptr || isInternalParameterPlugin(plugin))
        return parameter.paramID;

    return plugin->itemID.toString() + ":" + parameter.paramID;
}

void AutomationController::refreshTrackBypass(const te::Track& track)
{
    const bool bypassed = getTrackMode(track) == Mode::off;

    for (const auto& ref : collectParameters(const_cast<te::Track&>(track))) {
        if (ref.parameter == nullptr)
            continue;

        auto& curve = ref.parameter->getCurve();

        if (static_cast<bool>(curve.bypass.get()) != bypassed) {
            curve.bypass = bypassed;
            ref.parameter->curveHasChanged();
        }
    }

    applyRegionBypass(const_cast<te::Track&>(track), bypassed);
}

void AutomationController::refreshCurveBypass(te::AutomatableParameter& parameter)
{
    if (const auto* track = parameter.getTrack(); track != nullptr) {
        const bool bypassed = getTrackMode(*track) == Mode::off;
        if (auto& curve = parameter.getCurve(); static_cast<bool>(curve.bypass.get()) != bypassed)
            curve.bypass = bypassed;
    }
}

void AutomationController::refreshAllBypass()
{
    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr)
            refreshTrackBypass(*track);
}

void AutomationController::applyRegionBypass(te::Track& track, bool bypassed)
{
    // Region automation is a clip curve modifier, not a track curve. Its curves carry the
    // same bypass, so Off silences them as well. Mode is a setting, so no undo step.
    auto* clipOwner = dynamic_cast<te::ClipOwner*>(&track);

    if (clipOwner == nullptr)
        return;

    for (auto* clip : clipOwner->getClips()) {
        if (clip == nullptr)
            continue;

        auto* list = clip->getAutomationCurveList(false);

        if (list == nullptr)
            continue;

        for (auto& modifier : list->getItems()) {
            if (modifier == nullptr || ! setModifierBypass(*modifier, bypassed))
                continue;

            if (auto parameter = te::getParameter(*modifier))
                parameter->curveHasChanged();
        }
    }
}

void AutomationController::refreshRecordManager()
{
    bool anyWriting = false;

    // Folder tracks carry automation too, so every track type counts here.
    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr)
            continue;

        const auto mode = getTrackMode(*track);

        if (mode == Mode::latch || mode == Mode::write) {
            anyWriting = true;
            break;
        }
    }

    auto& manager = edit.getAutomationRecordManager();
    manager.setReadingAutomation(true);
    // Latch and Write arm the writer for the session; a gesture temporarily
    // disarms it so Kantus can own the sampled points, then re-evaluates here.
    manager.setWritingAutomation(anyWriting);
}

void AutomationController::beginGesture(te::AutomatableParameter& parameter)
{
    beginGesture(parameter, beatForPosition(edit, edit.getTransport().getPosition()));
}

void AutomationController::beginGesture(te::AutomatableParameter& parameter, double beat)
{
    auto* track = parameter.getTrack();

    if (track == nullptr)
        return;

    const auto mode = getTrackMode(*track);

    if (mode == Mode::off || mode == Mode::read)
        return;

    // A new gesture on a parameter that Latch still holds ends the hold where the gesture starts.
    if (auto* pass = findTransportPass(edit); pass != nullptr && pass->playing && ! pass->holds.empty()) {
        finishLatchHolds(edit, *pass, std::max(0.0, beat),
                         [&parameter](const LatchHold& hold) { return hold.parameter == &parameter; });
    }

    gesture = {};
    gesture.active = true;
    gesture.parameter = &parameter;
    gesture.mode = mode;
    gesture.startBeat = std::max(0.0, beat);
    gesture.lastBeat = gesture.startBeat;
    gesture.startValue = parameter.getCurrentNormalisedValue();
    gesture.lastValue = gesture.startValue;
    gesture.samples.clear();
    gesture.samples.push_back({ gesture.startBeat, gesture.startValue });

    // One transaction owns the whole gesture: the parameter move and every
    // sampled automation point land in a single undo step.
    undo::beginTransaction(edit, "Write Automation (" + modeToString(mode) + ")");
    parameter.parameterChangeGestureBegin();

    // Kantus records the gesture itself, so Tracktion's writer stays quiet.
    edit.getAutomationRecordManager().setWritingAutomation(false);
}

void AutomationController::noteGestureValue(te::AutomatableParameter& parameter, double beat)
{
    if (! gesture.active || gesture.parameter != &parameter)
        return;

    gesture.lastBeat = std::max(gesture.startBeat, beat);
    gesture.lastValue = parameter.getCurrentNormalisedValue();

    if (gesture.samples.size() >= 4096)
        return;

    const auto sampleBeat = std::max(gesture.startBeat, beat);

    if (! gesture.samples.empty()
        && std::abs(gesture.samples.back().beat - sampleBeat) <= 1.0e-6
        && std::abs(gesture.samples.back().value - gesture.lastValue) <= 1.0e-7f)
        return;

    gesture.samples.push_back({ sampleBeat, gesture.lastValue });
}

void AutomationController::endGesture(te::AutomatableParameter& parameter)
{
    endGesture(parameter, beatForPosition(edit, edit.getTransport().getPosition()));
}

void AutomationController::endGesture(te::AutomatableParameter& parameter, double beat)
{
    if (! gesture.active || gesture.parameter != &parameter)
        return;

    const auto mode = gesture.mode;
    const double startBeat = gesture.startBeat;
    const double endBeat = std::max(startBeat + 1.0e-4, std::max(beat, gesture.lastBeat));
    const float startValue = gesture.startValue;
    const float endValue = parameter.getCurrentNormalisedValue();

    auto& curve = parameter.getCurve();
    // Takes curve values in parameter units, as the curve stores them.
    const auto addRawPoint = [&](double pointBeat, float curveValue) {
        const auto position = positionForBeat(curve, edit, std::max(0.0, pointBeat));
        curve.addPoint(position, curveValue, 0.0f, &undoManager());
    };
    const auto addPoint = [&](double pointBeat, float value) {
        addRawPoint(pointBeat, parameterValueFor(parameter, value));
    };
    const auto hasPointAt = [&](double pointBeat) {
        for (int i = 0; i < curve.getNumPoints(); ++i)
            if (std::abs(beatForPosition(edit, curve.getPointPosition(i)) - pointBeat) <= 1.0e-6)
                return true;

        return false;
    };

    if (mode == Mode::touch || mode == Mode::latch || mode == Mode::write) {
        // The existing curve decides what Touch returns to, so it is read before the
        // old points inside the gesture are removed. An empty curve has nothing to return to.
        // A gesture made while stopped has no span: it overwrites one point and needs no
        // anchor or return point, which would leave a short blip.
        const bool hadPoints = curve.getNumPoints() > 0 && endBeat - startBeat > kGestureEdgeBeats;
        const float defaultValue = parameter.getCurrentBaseValue();
        const float valueBefore = hadPoints
            ? curve.getValueAt(positionForBeat(curve, edit, std::max(0.0, startBeat - kGestureEdgeBeats)), defaultValue)
            : 0.0f;
        const float valueAfter = hadPoints
            ? curve.getValueAt(positionForBeat(curve, edit, endBeat + kGestureEdgeBeats), defaultValue)
            : 0.0f;

        // Rewriting a passage replaces its old points instead of leaving a zigzag of takes.
        for (int i = curve.getNumPoints(); --i >= 0;) {
            const double pointBeat = beatForPosition(edit, curve.getPointPosition(i));

            if (pointBeat + 1.0e-6 >= startBeat && pointBeat <= endBeat + 1.0e-6)
                curve.removePoint(i, &undoManager());
        }

        // Anchor at the gesture start holds the previous value until the first sample.
        const double anchorBeat = startBeat - kGestureEdgeBeats;

        if (hadPoints && anchorBeat >= 0.0 && ! hasPointAt(anchorBeat))
            addRawPoint(anchorBeat, valueBefore);

        std::vector<GestureSample> points = gesture.samples;

        if (points.empty())
            points.push_back({ startBeat, startValue });

        points.push_back({ endBeat, endValue });
        std::stable_sort(points.begin(), points.end(),
                         [](const GestureSample& a, const GestureSample& b) {
                             return a.beat < b.beat;
                         });

        double lastWrittenBeat = -1.0;

        for (const auto& point : points) {
            if (point.beat + 1.0e-6 < lastWrittenBeat)
                continue;

            addPoint(point.beat, point.value);
            lastWrittenBeat = point.beat;
        }

        // Touch lets go of the control and the curve returns to its existing value.
        // Latch and Write keep the written value, so neither gets a return point.
        if (mode == Mode::touch && hadPoints)
            addRawPoint(endBeat + kGestureEdgeBeats, valueAfter);

        parameter.curveHasChanged();

        // During playback the pass remembers what this gesture wrote, so Write leaves that span alone.
        // Latch also holds the released value from here to Stop.
        if (auto* pass = findTransportPass(edit); pass != nullptr && pass->playing) {
            pass->spans.push_back({ &parameter, startBeat, endBeat });
            notePassValue(*pass, parameter, endValue);

            if (mode == Mode::latch) {
                pass->holds.erase(std::remove_if(pass->holds.begin(), pass->holds.end(),
                                                 [&parameter](const LatchHold& hold) {
                                                     return hold.parameter == &parameter;
                                                 }),
                                  pass->holds.end());
                pass->holds.push_back({ &parameter, endBeat, endValue });
                pass->latchUndoSignature = undo::makeHistoryPositionSignature(undoManager());
            }
        }
    }

    parameter.parameterChangeGestureEnd();

    // Re-evaluate from the current track modes instead of blindly re-arming:
    // Touch must leave the writer off, while Latch/Write keep it on until the
    // mode changes. Switching to Read during a gesture is therefore honoured.
    refreshRecordManager();

    if (curve.getNumPoints() > 0)
        parameter.updateToFollowCurve(edit.getTransport().getPosition());

    gesture = {};
}

void AutomationController::transportStarted(double beat)
{
    auto& pass = transportPassFor(edit);

    if (pass.playing)
        return;

    pass.playing = true;
    pass.startBeat = std::max(0.0, beat);
    pass.latchUndoSignature.clear();
    pass.holds.clear();
    pass.spans.clear();
    pass.lastValues.clear();
}

void AutomationController::transportStopped(double beat)
{
    auto taken = takeTransportPass(edit);

    if (! taken || ! taken->playing)
        return;

    auto& pass = *taken;
    const double stopBeat = std::max(0.0, beat);

    // Latch holds keep their released value until the transport stops.
    finishLatchHolds(edit, pass, stopBeat, {});

    // Write overwrites each automated parameter of a Write track across the pass. The pass is one
    // undo transaction, opened only when something is written.
    if (stopBeat <= pass.startBeat + 1.0e-4)
        return;

    bool opened = false;

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr || getTrackMode(*track) != Mode::write)
            continue;

        for (const auto& ref : collectParameters(*track)) {
            if (ref.parameter == nullptr || ! hasAutomation(*ref.parameter))
                continue;

            // The engine has been driving the parameter from the old curve during the pass, so
            // its current value is not what the user wrote. Fall back to it only when no gesture
            // or hold wrote anything for this parameter.
            const auto lastWritten = lastPassValue(pass, *ref.parameter);
            const float current = lastWritten.value_or(ref.parameter->getCurrentNormalisedValue());

            for (const auto& range : uncoveredBeats(pass.startBeat, stopBeat, ref.parameter.get(), pass.spans)) {
                if (! opened) {
                    undo::beginTransaction(edit, "Write Automation (write)");
                    opened = true;
                }

                writeFlatSpan(edit, *ref.parameter, range.first, range.second, current);
            }
        }
    }
}

void AutomationController::forgetTransportPass(te::Edit& editToForget)
{
    auto& entries = transportPasses();
    entries.erase(std::remove_if(entries.begin(), entries.end(),
                                 [&editToForget](const TransportPassEntry& entry) {
                                     return entry.editState == editToForget.state
                                            || entry.editState.getReferenceCount() <= 1;
                                 }),
                  entries.end());
}

int AutomationController::getTransportPassCountForTests(const juce::ValueTree& editState)
{
    int count = 0;

    for (const auto& entry : transportPasses())
        if (entry.editState == editState)
            ++count;

    return count;
}

std::vector<AutomationController::ParameterRef> AutomationController::collectFromPlugins(
    const te::Plugin::Array& plugins)
{
    std::vector<ParameterRef> result;
    for (auto* plugin : plugins) {
        if (plugin == nullptr || isInternalParameterPlugin(plugin))
            continue;

        for (auto* parameter : plugin->getAutomatableParameters()) {
            if (parameter == nullptr)
                continue;
            ParameterRef ref;
            ref.parameter = parameter;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = plugin->getName();
            ref.name = parameter->getParameterName();
            ref.isPluginParameter = true;
            result.push_back(std::move(ref));
        }
    }
    return result;
}

std::vector<AutomationController::ParameterRef> AutomationController::collectParameters(te::AudioTrack& track)
{
    std::vector<ParameterRef> result;

    if (auto* volume = track.getVolumePlugin()) {
        if (volume->volParam != nullptr) {
            ParameterRef ref;
            ref.parameter = volume->volParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = track.getName();
            ref.name = "Volume";
            ref.isVolume = true;
            result.push_back(std::move(ref));
        }
        if (volume->panParam != nullptr) {
            ParameterRef ref;
            ref.parameter = volume->panParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = track.getName();
            ref.name = "Pan";
            ref.isPan = true;
            result.push_back(std::move(ref));
        }
    }

    if (auto* trim = TrimPlugin::findOnTrack(track)) {
        if (trim->trimParam != nullptr) {
            ParameterRef ref;
            ref.parameter = trim->trimParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = track.getName();
            ref.name = "Trim";
            ref.isTrim = true;
            result.push_back(std::move(ref));
        }
    }

    auto pluginParameters = collectFromPlugins(track.pluginList.getPlugins());
    result.insert(result.end(), pluginParameters.begin(), pluginParameters.end());
    return result;
}

std::vector<AutomationController::ParameterRef> AutomationController::collectParameters(te::Track& track)
{
    if (auto* audio = dynamic_cast<te::AudioTrack*>(&track))
        return collectParameters(*audio);

    std::vector<ParameterRef> result;

    if (auto* volume = volumePluginFor(track)) {
        if (volume->volParam != nullptr) {
            ParameterRef ref;
            ref.parameter = volume->volParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = track.getName();
            ref.name = "Volume";
            ref.isVolume = true;
            result.push_back(std::move(ref));
        }
        if (volume->panParam != nullptr) {
            ParameterRef ref;
            ref.parameter = volume->panParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = track.getName();
            ref.name = "Pan";
            ref.isPan = true;
            result.push_back(std::move(ref));
        }
    }

    auto pluginParameters = collectFromPlugins(track.pluginList.getPlugins());
    result.insert(result.end(), pluginParameters.begin(), pluginParameters.end());
    return result;
}

std::vector<AutomationController::ParameterRef> AutomationController::collectMasterParameters(te::Edit& editToUse)
{
    std::vector<ParameterRef> result;

    if (auto masterVolume = editToUse.getMasterVolumePlugin()) {
        if (masterVolume->volParam != nullptr) {
            ParameterRef ref;
            ref.parameter = masterVolume->volParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = "Master";
            ref.name = "Volume";
            ref.isVolume = true;
            result.push_back(std::move(ref));
        }
        if (masterVolume->panParam != nullptr) {
            ParameterRef ref;
            ref.parameter = masterVolume->panParam;
            ref.key = parameterKey(*ref.parameter);
            ref.ownerName = "Master";
            ref.name = "Pan";
            ref.isPan = true;
            result.push_back(std::move(ref));
        }
    }

    auto pluginParameters = collectFromPlugins(editToUse.getMasterPluginList().getPlugins());
    result.insert(result.end(), pluginParameters.begin(), pluginParameters.end());
    return result;
}

AutomationController::ParameterRef AutomationController::getActiveAutomationParameter(te::Track& track) const
{
    const auto parameters = collectParameters(track);
    const auto requested = track.state.getProperty(kActiveParameterProperty).toString();

    if (requested.isNotEmpty()) {
        for (const auto& ref : parameters) {
            if (ref.parameter != nullptr && ref.key == requested)
                return ref;
        }

        // Projects saved before keys stored the plain paramID.
        for (const auto& ref : parameters) {
            if (ref.parameter != nullptr && ref.parameter->paramID == requested)
                return ref;
        }
    }

    for (const auto& ref : parameters) {
        if (ref.isVolume)
            return ref;
    }

    if (! parameters.empty())
        return parameters.front();

    return {};
}

void AutomationController::setActiveAutomationParameter(te::Track& track, const juce::String& paramId)
{
    // Store the key so two instances of one plugin keep separate lanes. An id that
    // does not resolve is stored as given, as before.
    auto stored = paramId;

    if (paramId.isNotEmpty())
        if (const auto ref = findParameter(track, paramId); ref.parameter != nullptr)
            stored = ref.key;

    track.state.setProperty(kActiveParameterProperty, stored, nullptr);
}

float AutomationController::toNormalizedValue(const te::AutomatableParameter& parameter,
                                               float parameterValue)
{
    return normalizedFor(parameter, parameterValue);
}

float AutomationController::toParameterValue(const te::AutomatableParameter& parameter,
                                              float normalizedValue)
{
    return parameterValueFor(parameter, normalizedValue);
}

juce::String AutomationController::formatParameterValue(const ParameterRef& ref, float normalizedValue)
{    if (ref.parameter == nullptr)
        return {};

    const float value = ref.parameter->valueRange.convertFrom0to1(juce::jlimit(0.0f, 1.0f, normalizedValue));

    if (ref.isPan) {
        const int steps = juce::roundToInt(value * 64.0f);

        if (steps == 0)
            return "C";

        return (steps < 0 ? "L" : "R") + juce::String(std::abs(steps));
    }

    if (ref.isVolume || ref.isTrim)
        return (value > 0.05f ? "+" : "") + juce::String(value, 1) + " dB";

    const auto text = ref.parameter->valueToString(value);

    if (text.isNotEmpty())
        return text;

    return juce::String(value, 2);
}

std::vector<AutomationController::Point> AutomationController::getPoints(te::AutomatableParameter& parameter) const
{
    std::vector<Point> points;
    const auto& curve = parameter.getCurve();
    const int count = curve.getNumPoints();
    points.reserve(static_cast<std::size_t>(juce::jmax(0, count)));

    for (int i = 0; i < count; ++i) {
        Point point;
        point.beat = beatForPosition(edit, curve.getPointPosition(i));
        point.value = normalizedFor(parameter, curve.getPointValue(i));
        point.curve = curve.getPointCurve(i);
        points.push_back(point);
    }
    return points;
}

void AutomationController::setPoints(te::AutomatableParameter& parameter,
                                     const std::vector<Point>& points)
{
    auto& um = undoManager();
    auto& curve = parameter.getCurve();

    curve.clear(&um);
    for (const auto& point : points) {
        const auto position = positionForBeat(curve, edit, point.beat);
        curve.addPoint(position, parameterValueFor(parameter, point.value), point.curve, &um);
    }
    refreshCurveBypass(parameter);
    parameter.curveHasChanged();
}

bool AutomationController::addPoint(te::AutomatableParameter& parameter,
                                    double beat,
                                    float normalizedValue,
                                    const juce::String& label)
{
    auto& curve = parameter.getCurve();
    undo::beginTransaction(edit, label);
    const auto position = positionForBeat(curve, edit, juce::jmax(0.0, beat));
    const int index = curve.addPoint(position, parameterValueFor(parameter, normalizedValue),
                                     0.0f, &undoManager());
    if (index >= 0) {
        refreshCurveBypass(parameter);
        parameter.curveHasChanged();
    }
    return index >= 0;
}

bool AutomationController::clear(te::AutomatableParameter& parameter)
{
    auto& curve = parameter.getCurve();
    if (curve.getNumPoints() == 0)
        return true;

    undo::beginTransaction(edit, "Clear Automation");
    curve.clear(&undoManager());
    parameter.curveHasChanged();
    return true;
}

int AutomationController::clearAll(te::AudioTrack& track)
{
    // One Undo brings all of it back.
    undo::beginTransaction(edit, "Clear Automation");
    const undo::BatchScope batch;
    int cleared = 0;
    for (const auto& ref : collectParameters(track)) {
        if (ref.parameter != nullptr && ref.parameter->getCurve().getNumPoints() > 0) {
            clear(*ref.parameter);
            ++cleared;
        }
    }
    return cleared;
}

bool AutomationController::hasAutomation(te::AutomatableParameter& parameter) const
{
    return parameter.getCurve().getNumPoints() > 0;
}

float AutomationController::valueAt(te::AutomatableParameter& parameter, double beat) const
{
    const auto& curve = parameter.getCurve();
    if (curve.getNumPoints() == 0)
        return parameter.getCurrentNormalisedValue();

    auto& mutableCurve = const_cast<te::AutomationCurve&>(curve);
    return normalizedFor(parameter,
                         mutableCurve.getValueAt(positionForBeat(mutableCurve, edit, beat),
                                                 parameter.getCurrentValue()));
}

std::vector<AutomationController::RegionPoint> AutomationController::getRegionPoints(
    const te::Clip& clip, const juce::String& paramId)
{
    std::vector<RegionPoint> points;
    auto& mutableClip = const_cast<te::Clip&>(clip);
    const auto parameter = resolveRegionParameter(mutableClip, paramId);

    if (parameter == nullptr)
        return points;

    const auto modifier = findRegionModifier(mutableClip, *parameter);

    if (modifier == nullptr)
        return points;

    auto& curve = modifier->getCurve(te::CurveModifierType::absolute).curve;
    const double origin = regionOriginBeat(clip);
    const double length = clip.getLengthInBeats().inBeats();

    for (int i = 0; i < curve.getNumPoints(); ++i) {
        const double beat = beatForPosition(clip.edit, curve.getPointPosition(i)) - origin;

        // Points outside the visible range are hidden handles. They stay in the
        // curve so they reappear if the clip is extended, but they are not reported.
        if (beat < -kRegionEpsilon || beat > length + kRegionEpsilon)
            continue;

        RegionPoint point;
        point.beat = std::max(0.0, beat);
        point.value = normalizedFor(*parameter, curve.getPointValue(i));
        point.curve = curve.getPointCurve(i);
        points.push_back(point);
    }

    std::stable_sort(points.begin(), points.end(),
                     [](const RegionPoint& a, const RegionPoint& b) {
                         return a.beat < b.beat;
                     });
    return points;
}

bool AutomationController::setRegionPoints(te::Clip& clip,
                                           const juce::String& paramId,
                                           const std::vector<RegionPoint>& points,
                                           const juce::String& label)
{
    // Every write below uses the edit's UndoManager, so one undo step reverts the
    // whole region edit and never touches the user points on the track curve.
    undo::beginTransaction(clip.edit, label);
    return writeRegionPoints(clip, paramId, points);
}

AutomationController::ParameterRef AutomationController::findParameter(te::Track& track,
                                                                       const juce::String& paramId)
{
    if (paramId.isEmpty()) {
        AutomationController automation(track.edit);
        return automation.getActiveAutomationParameter(track);
    }

    const auto parameters = collectParameters(track);

    for (const auto& ref : parameters)
        if (ref.parameter != nullptr && ref.key == paramId)
            return ref;

    // Plain paramID fallback for old projects. Two plugin instances share it, so
    // callers that take user input must check for ambiguity first.
    for (const auto& ref : parameters)
        if (ref.parameter != nullptr && ref.parameter->paramID == paramId)
            return ref;

    return {};
}

te::AutomatableParameter::Ptr AutomationController::resolveRegionParameter(te::Clip& clip,
                                                                           const juce::String& paramId)
{
    auto* track = clip.getTrack();

    if (track == nullptr)
        return {};

    return findParameter(*track, paramId).parameter;
}

bool AutomationController::writeRegionPoints(te::Clip& clip,
                                             const juce::String& paramId,
                                             const std::vector<RegionPoint>& points)
{
    auto& um = clip.edit.getUndoManager();
    const auto parameter = resolveRegionParameter(clip, paramId);

    if (parameter == nullptr)
        return false;

    auto modifier = findRegionModifier(clip, *parameter);

    if (modifier == nullptr) {
        if (points.empty())
            return true;

        auto* list = clip.getAutomationCurveList(true);

        if (list == nullptr)
            return false;

        modifier = list->addCurve(*parameter);

        if (modifier == nullptr)
            return false;

        // Set before any point is added, so a new region in an Off track is silent at once.
        if (auto* track = clip.getTrack(); track != nullptr
            && AutomationController(clip.edit).getTrackMode(*track) == Mode::off)
            setModifierBypass(*modifier, true);
    }

    auto& curve = modifier->getCurve(te::CurveModifierType::absolute).curve;
    const double origin = regionOriginBeat(clip);
    const double length = clip.getLengthInBeats().inBeats();

    // Only the visible points are replaced; hidden points outside the clip survive.
    for (int i = curve.getNumPoints(); --i >= 0;) {
        const double beat = beatForPosition(clip.edit, curve.getPointPosition(i)) - origin;

        if (beat >= -kRegionEpsilon && beat <= length + kRegionEpsilon)
            curve.removePoint(i, &um);
    }

    for (const auto& point : points) {
        const double curveBeat = std::max(0.0, point.beat + origin);
        curve.addPoint(te::EditPosition(te::BeatPosition::fromBeats(curveBeat)),
                       parameterValueFor(*parameter, point.value), point.curve, &um);
    }

    // A curve with nothing left in it, visible or hidden, is removed so the
    // parameter stops following an empty modifier.
    if (curve.getNumPoints() == 0)
        modifier->remove();

    parameter->curveHasChanged();
    return true;
}

bool AutomationController::convertRegionToTrack(te::Clip& clip, te::Track& track, const juce::String& paramId)
{
    const auto ref = findParameter(track, paramId);

    if (ref.parameter == nullptr)
        return false;

    const auto effectiveId = ref.key;
    const auto points = getRegionPoints(clip, effectiveId);

    if (points.empty())
        return false;

    const double clipStart = clip.getStartBeat().inBeats();
    const double clipEnd = clipStart + clip.getLengthInBeats().inBeats();
    auto& curve = ref.parameter->getCurve();
    auto& um = undoManager();
    undo::beginTransaction(edit, "Move Automation to the Track");

    // The region overrides the track inside the clip, so user points there are
    // replaced by the converted region points instead of being mixed with them.
    for (int i = curve.getNumPoints(); --i >= 0;) {
        const double beat = beatForPosition(edit, curve.getPointPosition(i));

        if (beat > clipStart + kRegionEpsilon && beat < clipEnd - kRegionEpsilon)
            curve.removePoint(i, &um);
    }

    for (const auto& point : points) {
        const auto position = positionForBeat(curve, edit, std::max(0.0, clipStart + point.beat));
        curve.addPoint(position, parameterValueFor(*ref.parameter, point.value), point.curve, &um);
    }

    // The modifier was the source of the conversion, so it goes in the same step.
    if (auto modifier = findRegionModifier(clip, *ref.parameter); modifier != nullptr)
        modifier->remove();

    ref.parameter->curveHasChanged();
    return true;
}

bool AutomationController::convertTrackToRegion(te::Clip& clip, te::Track& track, const juce::String& paramId)
{
    const auto ref = findParameter(track, paramId);

    if (ref.parameter == nullptr)
        return false;

    // Check the clip can hold curves before touching the track, so a failure
    // cannot leave the points removed from the track but not written to the clip.
    if (clip.getAutomationCurveList(true) == nullptr)
        return false;

    const auto effectiveId = ref.key;
    const double clipStart = beatForPosition(edit, te::EditPosition(clip.getPosition().getStart()));
    const double clipEnd = beatForPosition(edit, te::EditPosition(clip.getPosition().getEnd()));
    std::vector<RegionPoint> points;

    for (const auto& point : getPoints(*ref.parameter)) {
        if (point.beat + kRegionEpsilon < clipStart || point.beat - kRegionEpsilon > clipEnd)
            continue;

        RegionPoint region;
        region.beat = point.beat - clipStart;
        region.value = point.value;
        region.curve = point.curve;
        points.push_back(region);
    }

    if (points.empty())
        return false;

    auto& um = undoManager();
    undo::beginTransaction(edit, "Move Automation to the Region");
    auto& curve = ref.parameter->getCurve();

    for (int i = curve.getNumPoints(); --i >= 0;) {
        const double beat = beatForPosition(edit, curve.getPointPosition(i));

        if (beat + kRegionEpsilon >= clipStart && beat - kRegionEpsilon <= clipEnd)
            curve.removePoint(i, &um);
    }

    ref.parameter->curveHasChanged();
    return writeRegionPoints(clip, effectiveId, points);
}

int AutomationController::migrateLegacyRegionAutomation(te::Edit& editToUse)
{
    auto& um = editToUse.getUndoManager();
    int changed = 0;

    for (auto* track : te::getAllTracks(editToUse)) {
        if (track == nullptr)
            continue;

        // Older builds kept clip-local points in a KANTUS_REGION_AUTOMATION child
        // with beats relative to the clip start and normalized values. Move each
        // parameter's points onto the clip's own automation curve.
        if (auto* clipOwner = dynamic_cast<te::ClipOwner*>(track)) {
            for (auto* clip : clipOwner->getClips()) {
                if (clip == nullptr)
                    continue;

                auto root = clip->state.getChildWithName(kRegionAutomationNode);

                if (! root.isValid())
                    continue;

                for (int paramIndex = root.getNumChildren(); --paramIndex >= 0;) {
                    auto legacyParam = root.getChild(paramIndex);

                    if (! legacyParam.hasType(kRegionParamNode))
                        continue;

                    const auto paramId = legacyParam.getProperty(kRegionIdProperty).toString();

                    // A parameter this track no longer has is kept rather than dropped.
                    if (resolveRegionParameter(*clip, paramId) == nullptr)
                        continue;

                    std::vector<RegionPoint> points;

                    for (const auto& child : legacyParam) {
                        if (! child.hasType(kRegionPointNode))
                            continue;

                        RegionPoint point;
                        point.beat = static_cast<double>(child.getProperty(kRegionBeatProperty, 0.0));
                        point.value = static_cast<float>(child.getProperty(kRegionValueProperty, 0.0));
                        point.curve = static_cast<float>(child.getProperty(kRegionCurveProperty, 0.0));
                        points.push_back(point);
                    }

                    if (! writeRegionPoints(*clip, paramId, points))
                        continue;

                    root.removeChild(legacyParam, &um);
                    ++changed;
                }

                if (root.getNumChildren() == 0)
                    clip->state.removeChild(root, &um);
            }
        }

        // Earlier builds also projected clip points into track curves, marking each
        // copy with a property. Those marked points are stale, so drop them.
        for (const auto& ref : collectParameters(*track)) {
            if (ref.parameter == nullptr)
                continue;

            auto& curve = ref.parameter->getCurve();
            bool removed = false;

            for (int i = curve.getNumPoints(); --i >= 0;) {
                if (i < curve.state.getNumChildren()
                    && curve.state.getChild(i).hasProperty(kLegacyProjectionProperty)) {
                    curve.removePoint(i, &um);
                    ++changed;
                    removed = true;
                }
            }

            if (removed)
                ref.parameter->curveHasChanged();
        }
    }

    // The edit was just loaded, so the undo history holds only the migration itself.
    if (changed > 0)
        undo::clearHistory(editToUse);

    return changed;
}

juce::UndoManager& AutomationController::undoManager()
{
    return edit.getUndoManager();
}

AutomationController::TempoGuard::TempoGuard(te::Edit& editToUse)
    : edit(editToUse)
{
    beforeTempoState = edit.tempoSequence.getState().toXmlString();
    snapshot();
    active = true;
}

AutomationController::TempoGuard::~TempoGuard()
{
    restore();
}

void AutomationController::TempoGuard::restoreNow()
{
    restore();
    active = false;
}

void AutomationController::TempoGuard::snapshot()
{
    entries.clear();

    auto addParameter = [this](te::AutomatableParameter* parameter) {
        if (parameter == nullptr || parameter->getCurve().getNumPoints() == 0)
            return;

        Entry entry;
        entry.parameter = parameter;
        entry.points = AutomationController(edit).getPoints(*parameter);
        entries.push_back(std::move(entry));
    };

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr)
            continue;
        for (const auto& ref : AutomationController::collectParameters(*track)) {
            if (ref.parameter != nullptr)
                addParameter(ref.parameter.get());
        }
    }

    for (const auto& ref : AutomationController::collectMasterParameters(edit)) {
        if (ref.parameter != nullptr)
            addParameter(ref.parameter.get());
    }
}

void AutomationController::TempoGuard::restore()
{
    if (! active)
        return;

    const auto afterTempoState = edit.tempoSequence.getState().toXmlString();
    if (afterTempoState == beforeTempoState)
        return;

    auto& um = edit.getUndoManager();
    for (auto& entry : entries) {
        if (entry.parameter == nullptr)
            continue;

        auto& curve = entry.parameter->getCurve();
        const int currentCount = curve.getNumPoints();
        if (currentCount != static_cast<int>(entry.points.size())) {
            // Structure changed during the tempo edit; leave it alone rather than guessing.
            continue;
        }

        bool alreadyCorrect = true;
        for (int i = 0; i < currentCount && alreadyCorrect; ++i) {
            const double beat = beatForPosition(edit, curve.getPointPosition(i));
            alreadyCorrect = isNearlyEqual(beat, entry.points[static_cast<std::size_t>(i)].beat, 1.0e-4);
        }

        if (alreadyCorrect)
            continue;

        curve.clear(&um);
        for (const auto& point : entry.points) {
            const auto position = positionForBeat(curve, edit, point.beat);
            curve.addPoint(position, parameterValueFor(*entry.parameter, point.value),
                           point.curve, &um);
        }
        entry.parameter->curveHasChanged();
    }
}

} // namespace kantus
