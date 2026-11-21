#include "engine/AutomationController.h"

#include "dsp/TrimProcessor.h"

#include <algorithm>
#include <cmath>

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

juce::ValueTree findRegionParamNode(const te::Clip& clip, const juce::String& paramId)
{
    const auto root = clip.state.getChildWithName(kRegionAutomationNode);

    if (! root.isValid())
        return {};

    return root.getChildWithProperty(kRegionIdProperty, paramId);
}

juce::ValueTree findOrCreateRegionParamNode(te::Clip& clip, const juce::String& paramId,
                                            juce::UndoManager* um)
{
    auto root = clip.state.getChildWithName(kRegionAutomationNode);

    if (! root.isValid()) {
        root = juce::ValueTree(kRegionAutomationNode);
        clip.state.addChild(root, -1, um);
    }

    auto node = root.getChildWithProperty(kRegionIdProperty, paramId);

    if (! node.isValid()) {
        node = juce::ValueTree(kRegionParamNode);
        node.setProperty(kRegionIdProperty, paramId, nullptr);
        root.addChild(node, -1, um);
    }

    return node;
}

bool isInternalParameterPlugin(const te::Plugin* plugin)
{
    return dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::LevelMeterPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxSendPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxReturnPlugin*>(plugin) != nullptr
           || dynamic_cast<const TrimPlugin*>(plugin) != nullptr;
}

te::VolumeAndPanPlugin* volumePluginFor(te::Track& track)
{
    if (auto* audio = dynamic_cast<te::AudioTrack*>(&track))
        return audio->getVolumePlugin();
    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track))
        return folder->getVolumePlugin();
    return nullptr;
}

} // namespace

AutomationController::AutomationController(te::Edit& editToUse)
    : edit(editToUse)
{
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
    edit.state.setProperty(kAutomationModeProperty, modeToString(mode), nullptr);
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
    track.state.setProperty(kAutomationModeProperty, modeToString(mode), nullptr);
    refreshTrackBypass(track);
    refreshRecordManager();
}

bool AutomationController::isAutomationPlaybackActive(const te::Track& track) const
{
    return getTrackMode(track) != Mode::off;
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
}

void AutomationController::refreshRecordManager()
{
    bool anyWriting = false;

    for (auto* track : te::getAudioTracks(edit)) {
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

    gesture = {};
    gesture.active = true;
    gesture.parameter = &parameter;
    gesture.mode = mode;
    gesture.startBeat = std::max(0.0, beat);
    gesture.lastBeat = gesture.startBeat;
    gesture.startValue = parameter.getCurrentNormalisedValue();
    gesture.lastValue = gesture.startValue;

    // One transaction owns the whole gesture: the parameter move and both
    // automation points land in a single undo step.
    undoManager().beginNewTransaction("Write Automation (" + modeToString(mode) + ")");
    parameter.parameterChangeGestureBegin();

    // Kantus records the gesture itself, so Tracktion's writer stays quiet while
    // the control is held. Reading stays on so every other curve still follows.
    edit.getAutomationRecordManager().setWritingAutomation(false);
}

void AutomationController::noteGestureValue(te::AutomatableParameter& parameter, double beat)
{
    if (! gesture.active || gesture.parameter != &parameter)
        return;

    gesture.lastBeat = std::max(gesture.startBeat, beat);
    gesture.lastValue = parameter.getCurrentNormalisedValue();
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
    const auto addPoint = [&](double pointBeat, float value) {
        const auto position = positionForBeat(curve, edit, std::max(0.0, pointBeat));
        curve.addPoint(position, juce::jlimit(0.0f, 1.0f, value), 0.0f, &undoManager());
    };

    if (mode == Mode::touch || mode == Mode::latch || mode == Mode::write) {
        addPoint(startBeat, startValue);
        addPoint(endBeat, endValue);
        parameter.curveHasChanged();
    }

    parameter.parameterChangeGestureEnd();

    if (mode == Mode::latch || mode == Mode::write)
        edit.getAutomationRecordManager().setWritingAutomation(true);

    if (curve.getNumPoints() > 0)
        parameter.updateToFollowCurve(edit.getTransport().getPosition());

    gesture = {};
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
            ref.ownerName = track.getName();
            ref.name = "Volume";
            ref.isVolume = true;
            result.push_back(std::move(ref));
        }
        if (volume->panParam != nullptr) {
            ParameterRef ref;
            ref.parameter = volume->panParam;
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
            ref.ownerName = track.getName();
            ref.name = "Volume";
            ref.isVolume = true;
            result.push_back(std::move(ref));
        }
        if (volume->panParam != nullptr) {
            ParameterRef ref;
            ref.parameter = volume->panParam;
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
            ref.ownerName = "Master";
            ref.name = "Volume";
            ref.isVolume = true;
            result.push_back(std::move(ref));
        }
        if (masterVolume->panParam != nullptr) {
            ParameterRef ref;
            ref.parameter = masterVolume->panParam;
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
    track.state.setProperty(kActiveParameterProperty, paramId, nullptr);
}

juce::String AutomationController::formatParameterValue(const ParameterRef& ref, float normalizedValue)
{
    if (ref.parameter == nullptr)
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
        point.value = curve.getPointValue(i);
        point.curve = curve.getPointCurve(i);
        points.push_back(point);
    }
    return points;
}

bool AutomationController::addPoint(te::AutomatableParameter& parameter,
                                    double beat,
                                    float normalizedValue,
                                    const juce::String& label)
{
    auto& curve = parameter.getCurve();
    undoManager().beginNewTransaction(label);
    const auto position = positionForBeat(curve, edit, juce::jmax(0.0, beat));
    const int index = curve.addPoint(position, juce::jlimit(0.0f, 1.0f, normalizedValue), 0.0f, &undoManager());
    if (index >= 0)
        parameter.curveHasChanged();
    return index >= 0;
}

bool AutomationController::clear(te::AutomatableParameter& parameter)
{
    auto& curve = parameter.getCurve();
    if (curve.getNumPoints() == 0)
        return true;

    undoManager().beginNewTransaction("Clear Automation");
    curve.clear(&undoManager());
    parameter.curveHasChanged();
    return true;
}

int AutomationController::clearAll(te::AudioTrack& track)
{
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
    return mutableCurve.getValueAt(positionForBeat(mutableCurve, edit, beat),
                                   parameter.getCurrentNormalisedValue());
}

std::vector<AutomationController::RegionPoint> AutomationController::getRegionPoints(
    const te::Clip& clip, const juce::String& paramId)
{
    std::vector<RegionPoint> points;
    const auto node = findRegionParamNode(clip, paramId);

    if (! node.isValid())
        return points;

    for (const auto& child : node) {
        if (! child.hasType(kRegionPointNode))
            continue;

        RegionPoint point;
        point.beat = static_cast<double>(child.getProperty(kRegionBeatProperty, 0.0));
        point.value = static_cast<float>(child.getProperty(kRegionValueProperty, 0.0));
        point.curve = static_cast<float>(child.getProperty(kRegionCurveProperty, 0.0));
        points.push_back(point);
    }

    return points;
}

bool AutomationController::setRegionPoints(te::Clip& clip,
                                           const juce::String& paramId,
                                           const std::vector<RegionPoint>& points,
                                           const juce::String& label)
{
    auto& um = clip.edit.getUndoManager();
    um.beginNewTransaction(label);
    auto node = findOrCreateRegionParamNode(clip, paramId, &um);

    if (! node.isValid())
        return false;

    node.removeAllChildren(&um);

    for (const auto& point : points) {
        juce::ValueTree child(kRegionPointNode);
        child.setProperty(kRegionBeatProperty, point.beat, nullptr);
        child.setProperty(kRegionValueProperty, point.value, nullptr);
        child.setProperty(kRegionCurveProperty, point.curve, nullptr);
        node.addChild(child, -1, &um);
    }

    return true;
}

bool AutomationController::convertRegionToTrack(te::Clip& clip, te::Track& track, const juce::String& paramId)
{
    const auto points = getRegionPoints(clip, paramId);

    if (points.empty())
        return false;

    const auto ref = getActiveAutomationParameter(track);

    if (ref.parameter == nullptr)
        return false;

    const double clipStart = beatForPosition(edit, te::EditPosition(clip.getPosition().getStart()));
    auto& curve = ref.parameter->getCurve();
    undoManager().beginNewTransaction("Convert Region Automation to Track");

    for (const auto& point : points) {
        const auto position = positionForBeat(curve, edit, std::max(0.0, clipStart + point.beat));
        curve.addPoint(position, juce::jlimit(0.0f, 1.0f, point.value), point.curve, &undoManager());
    }

    ref.parameter->curveHasChanged();
    return true;
}

bool AutomationController::convertTrackToRegion(te::Clip& clip, te::Track& track, const juce::String& paramId)
{
    auto ref = getActiveAutomationParameter(track);

    if (ref.parameter == nullptr)
        return false;

    const double clipStart = beatForPosition(edit, te::EditPosition(clip.getPosition().getStart()));
    const double clipEnd = beatForPosition(edit, te::EditPosition(clip.getPosition().getEnd()));
    std::vector<RegionPoint> points;

    for (const auto& point : getPoints(*ref.parameter)) {
        if (point.beat + 1.0e-6 < clipStart || point.beat - 1.0e-6 > clipEnd)
            continue;

        RegionPoint region;
        region.beat = point.beat - clipStart;
        region.value = point.value;
        region.curve = point.curve;
        points.push_back(region);
    }

    if (points.empty())
        return false;

    return setRegionPoints(clip, paramId, points, "Convert Track Automation to Region");
}

bool AutomationController::partitionRegionAutomationOnSplit(te::Clip& left, te::Clip& right, te::Edit& editToUse)
{
    auto& um = editToUse.getUndoManager();
    const double leftStart = beatForPosition(editToUse, te::EditPosition(left.getPosition().getStart()));
    const double rightStart = beatForPosition(editToUse, te::EditPosition(right.getPosition().getStart()));
    const double splitOffset = std::max(0.0, rightStart - leftStart);
    auto leftRoot = left.state.getChildWithName(kRegionAutomationNode);

    if (! leftRoot.isValid())
        return false;

    auto rightRoot = right.state.getChildWithName(kRegionAutomationNode);

    if (! rightRoot.isValid()) {
        rightRoot = juce::ValueTree(kRegionAutomationNode);
        right.state.addChild(rightRoot, -1, &um);
    }

    bool changed = false;

    for (int paramIndex = leftRoot.getNumChildren(); --paramIndex >= 0;) {
        auto leftParam = leftRoot.getChild(paramIndex);

        if (! leftParam.hasType(kRegionParamNode))
            continue;

        const auto paramId = leftParam.getProperty(kRegionIdProperty).toString();
        auto rightParam = rightRoot.getChildWithProperty(kRegionIdProperty, paramId);

        if (! rightParam.isValid()) {
            rightParam = juce::ValueTree(kRegionParamNode);
            rightParam.setProperty(kRegionIdProperty, paramId, nullptr);
            rightRoot.addChild(rightParam, -1, &um);
        } else {
            rightParam.removeAllChildren(&um);
        }

        for (int pointIndex = leftParam.getNumChildren(); --pointIndex >= 0;) {
            auto point = leftParam.getChild(pointIndex);
            const double beat = static_cast<double>(point.getProperty(kRegionBeatProperty, 0.0));

            if (beat + 1.0e-6 < splitOffset)
                continue;

            auto moved = point.createCopy();
            moved.setProperty(kRegionBeatProperty, std::max(0.0, beat - splitOffset), nullptr);
            leftParam.removeChild(pointIndex, &um);
            rightParam.addChild(moved, -1, &um);
            changed = true;
        }

        std::vector<std::pair<double, juce::ValueTree>> ordered;

        for (const auto& child : rightParam) {
            const double beat = static_cast<double>(child.getProperty(kRegionBeatProperty, 0.0));
            ordered.emplace_back(beat, child.createCopy());
        }

        std::sort(ordered.begin(), ordered.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        rightParam.removeAllChildren(&um);

        for (auto& entry : ordered)
            rightParam.addChild(entry.second, -1, &um);
    }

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

    for (auto* track : te::getAudioTracks(edit)) {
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
            curve.addPoint(position, point.value, point.curve, &um);
        }
        entry.parameter->curveHasChanged();
    }
}

} // namespace kantus
