#include "engine/AutomationController.h"

#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kAutomationModeProperty("kantusAutomationMode");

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

} // namespace

AutomationController::AutomationController(te::Edit& editToUse)
    : edit(editToUse)
{
}

juce::String AutomationController::modeToString(Mode mode)
{
    switch (mode) {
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
    edit.getAutomationRecordManager().setReadingAutomation(true);
    edit.getAutomationRecordManager().setWritingAutomation(mode == Mode::write || mode == Mode::latch);
}

void AutomationController::beginGesture(te::AutomatableParameter& parameter)
{
    if (getMode() == Mode::touch) {
        edit.getAutomationRecordManager().setWritingAutomation(true);
        parameter.parameterChangeGestureBegin();
    }
}

void AutomationController::endGesture(te::AutomatableParameter& parameter)
{
    if (getMode() == Mode::touch) {
        parameter.parameterChangeGestureEnd();
        edit.getAutomationRecordManager().setWritingAutomation(false);
    }
}

std::vector<AutomationController::ParameterRef> AutomationController::collectFromPlugins(
    const te::Plugin::Array& plugins)
{
    std::vector<ParameterRef> result;
    for (auto* plugin : plugins) {
        if (plugin == nullptr)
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

    auto pluginParameters = collectFromPlugins(track.pluginList.getPlugins());
    result.insert(result.end(), pluginParameters.begin(), pluginParameters.end());
    return result;
}

std::vector<AutomationController::ParameterRef> AutomationController::collectMasterParameters(te::Edit& editToUse)
{
    return collectFromPlugins(editToUse.getMasterPluginList().getPlugins());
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
    if (!active)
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
