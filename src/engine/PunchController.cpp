#include "engine/PunchController.h"

#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kPunchNode { "KANTUS_PUNCH_SETTINGS" };
const juce::Identifier kPunchEnabledProp { "enabled" };
const juce::Identifier kPunchStartProp { "startBeat" };
const juce::Identifier kPunchEndProp { "endBeat" };
const juce::Identifier kRecordSettingsNode { "kantusRecordSettings" };
const juce::Identifier kAllowQuickPunchInProp { "allowQuickPunchIn" };

juce::ValueTree getPunchState(const te::Edit& edit)
{
    return edit.state.getChildWithName(kPunchNode);
}

juce::ValueTree ensurePunchState(te::Edit& edit)
{
    auto state = edit.state.getChildWithName(kPunchNode);
    if (!state.isValid()) {
        state = juce::ValueTree(kPunchNode);
        edit.state.addChild(state, -1, nullptr);
    }
    return state;
}

juce::ValueTree getRecordSettings(const te::Edit& edit)
{
    return edit.state.getChildWithName(kRecordSettingsNode);
}

juce::ValueTree ensureRecordSettings(te::Edit& edit)
{
    auto state = edit.state.getChildWithName(kRecordSettingsNode);
    if (!state.isValid()) {
        state = juce::ValueTree(kRecordSettingsNode);
        edit.state.addChild(state, -1, nullptr);
    }
    return state;
}

void markDirty(SessionSafety* safety)
{
    if (safety != nullptr)
        safety->markEdited();
}

// Edge fade on each end of a trimmed punch take, so the cut does not click.
constexpr double kPassFadeSeconds = 0.005;

} // namespace

PunchController::Result PunchController::Result::success(const juce::String& id, const juce::String& text)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    return r;
}

PunchController::Result PunchController::Result::failure(const juce::String& id,
                                                         const juce::String& code,
                                                         const juce::String& text)
{
    Result r;
    r.ok = false;
    r.commandId = id;
    r.errorCode = code;
    r.message = text;
    return r;
}

juce::StringArray PunchController::getCommandIds()
{
    return {
        "kantus.punch.toggle",
        "kantus.punch.setRange",
        "kantus.punch.setEnabled",
        "kantus.punch.setAllowQuickPunchIn"
    };
}

juce::var PunchController::describeCommands()
{
    juce::Array<juce::var> list;
    auto addCmd = [&list](const juce::String& id, const juce::String& desc, const juce::StringArray& argNames) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("id", id);
        obj->setProperty("description", desc);
        juce::Array<juce::var> argsArr;
        for (const auto& a : argNames)
            argsArr.add(a);
        obj->setProperty("args", argsArr);
        list.add(juce::var(obj.release()));
    };

    addCmd("kantus.punch.toggle", "Enable or disable Autopunch.", {});
    addCmd("kantus.punch.setRange", "Set the Autopunch in and out beats.", { "startBeat", "endBeat" });
    addCmd("kantus.punch.setEnabled", "Enable or disable Autopunch explicitly.", { "enabled" });
    addCmd("kantus.punch.setAllowQuickPunchIn",
           "Record on the fly during playback and keep the rolling pre-roll.",
           { "enabled" });
    return juce::var(list);
}

PunchController::Settings PunchController::getSettings(const te::Edit& edit)
{
    Settings settings;
    const auto state = getPunchState(edit);

    if (state.isValid()) {
        settings.enabled = static_cast<bool>(state.getProperty(kPunchEnabledProp, false));
        settings.startBeat = static_cast<double>(state.getProperty(kPunchStartProp, 0.0));
        settings.endBeat = static_cast<double>(state.getProperty(kPunchEndProp, 4.0));
    }

    const auto recordState = getRecordSettings(edit);

    if (recordState.isValid())
        settings.allowQuickPunchIn = static_cast<bool>(
            recordState.getProperty(kAllowQuickPunchInProp, false));

    return settings;
}

bool PunchController::setRange(te::Edit& edit, SessionSafety* safety, double startBeat, double endBeat)
{
    if (!std::isfinite(startBeat) || !std::isfinite(endBeat))
        return false;

    if (endBeat < startBeat)
        std::swap(startBeat, endBeat);

    const double clampedStart = std::max(0.0, startBeat);
    const double clampedEnd = std::max(clampedStart + kMinRangeBeats, endBeat);

    auto state = ensurePunchState(edit);
    state.setProperty(kPunchStartProp, clampedStart, nullptr);
    state.setProperty(kPunchEndProp, clampedEnd, nullptr);
    markDirty(safety);
    return true;
}

bool PunchController::setEnabled(te::Edit& edit, SessionSafety* safety, bool enabled)
{
    ensurePunchState(edit).setProperty(kPunchEnabledProp, enabled, nullptr);
    markDirty(safety);
    return true;
}

bool PunchController::toggle(te::Edit& edit, SessionSafety* safety)
{
    return setEnabled(edit, safety, !getSettings(edit).enabled);
}

bool PunchController::getAllowQuickPunchIn(const te::Edit& edit)
{
    const auto recordState = getRecordSettings(edit);
    return recordState.isValid()
           && static_cast<bool>(recordState.getProperty(kAllowQuickPunchInProp, false));
}

bool PunchController::setAllowQuickPunchIn(te::Edit& edit, SessionSafety* safety, bool enabled)
{
    ensureRecordSettings(edit).setProperty(kAllowQuickPunchInProp, enabled, nullptr);
    markDirty(safety);
    return true;
}

PunchController::GateAction PunchController::gate(double playheadBeat,
                                                   const Settings& settings,
                                                   bool currentlyRecording,
                                                   double epsilon,
                                                   double leadBeats)
{
    if (!settings.enabled || !settings.isValid())
        return GateAction::none;

    const double lead = std::max(0.0, leadBeats);

    if (currentlyRecording)
        return playheadBeat >= settings.endBeat + lead - epsilon ? GateAction::stopRecording : GateAction::none;

    if (playheadBeat >= settings.startBeat - lead - epsilon && playheadBeat < settings.endBeat - epsilon)
        return GateAction::beginRecording;

    return GateAction::none;
}

void PunchController::trimPassClips(te::Edit& edit,
                                    const juce::Array<te::Clip*>& clips,
                                    double startBeat,
                                    double endBeat)
{
    if (endBeat <= startBeat)
        return;

    const auto punchStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto punchEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat));
    const auto fade = te::TimeDuration::fromSeconds(kPassFadeSeconds);

    for (auto* clip : clips) {
        if (clip == nullptr)
            continue;

        const auto clipStart = clip->getPosition().getStart();
        const auto clipEnd = clip->getPosition().getEnd();

        if (clipEnd <= punchStart || clipStart >= punchEnd)
            continue;

        // preserveSync keeps the audio where it was on the timeline while the edge moves.
        if (clipStart < punchStart)
            clip->setStart(punchStart, true, false);

        if (clipEnd > punchEnd)
            clip->setEnd(punchEnd, true);

        if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip)) {
            audio->setFadeIn(fade);
            audio->setFadeOut(fade);
        }
    }
}

bool PunchController::shouldQuickPunch(const Settings& settings, bool transportPlaying)
{
    return settings.allowQuickPunchIn && transportPlaying;
}

PunchController::Result PunchController::applyCommand(AudioSession& session,
                                                      const juce::String& commandId,
                                                      const juce::var& args)
{
    auto result = applyCommand(session.getEdit(), &session.getSessionSafety(), commandId, args);
    if (result.ok)
        session.notifySessionMutated();
    return result;
}

PunchController::Result PunchController::applyCommand(te::Edit& edit,
                                                      SessionSafety* safety,
                                                      const juce::String& commandId,
                                                      const juce::var& args)
{
    if (commandId == "kantus.punch.toggle") {
        const bool next = !getSettings(edit).enabled;
        setEnabled(edit, safety, next);
        return Result::success(commandId, next ? "Autopunch on" : "Autopunch off");
    }

    if (commandId == "kantus.punch.setEnabled") {
        if (!args.isObject() || !args.hasProperty("enabled"))
            return Result::failure(commandId, "missingEnabled", "setEnabled requires enabled.");
        const bool enabled = static_cast<bool>(args.getProperty("enabled", false));
        setEnabled(edit, safety, enabled);
        return Result::success(commandId, enabled ? "Autopunch on" : "Autopunch off");
    }

    if (commandId == "kantus.punch.setRange") {
        if (!args.isObject() || !args.hasProperty("startBeat") || !args.hasProperty("endBeat"))
            return Result::failure(commandId, "missingRange", "setRange requires startBeat and endBeat.");

        const auto startVar = args.getProperty("startBeat", juce::var());
        const auto endVar = args.getProperty("endBeat", juce::var());
        if (!(startVar.isDouble() || startVar.isInt() || startVar.isInt64())
            || !(endVar.isDouble() || endVar.isInt() || endVar.isInt64()))
            return Result::failure(commandId, "badRange", "Punch range must be numeric.");

        const double startBeat = static_cast<double>(startVar);
        const double endBeat = static_cast<double>(endVar);
        if (!std::isfinite(startBeat) || !std::isfinite(endBeat))
            return Result::failure(commandId, "badRange", "Punch range must be finite.");

        setRange(edit, safety, startBeat, endBeat);
        const auto applied = getSettings(edit);
        return Result::success(commandId,
                               "Punch range " + juce::String(applied.startBeat, 3)
                                   + " to " + juce::String(applied.endBeat, 3) + " beats");
    }

    if (commandId == "kantus.punch.setAllowQuickPunchIn") {
        const bool enabled = (args.isObject() && args.hasProperty("enabled"))
                                 ? static_cast<bool>(args.getProperty("enabled", false))
                                 : !getAllowQuickPunchIn(edit);
        setAllowQuickPunchIn(edit, safety, enabled);
        return Result::success(commandId,
                               enabled ? "Quick Punch-In on" : "Quick Punch-In off");
    }

    return Result::failure(commandId, "unknownCommand", "Unknown punch command: " + commandId);
}

} // namespace kantus
