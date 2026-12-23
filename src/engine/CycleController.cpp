#include "engine/CycleController.h"

#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"

#include <algorithm>
#include <cmath>

namespace kantus {

CycleController::Result CycleController::Result::success(const juce::String& id,
                                                         const juce::String& text,
                                                         double startBeatValue,
                                                         double endBeatValue,
                                                         bool isEnabled)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    r.startBeat = startBeatValue;
    r.endBeat = endBeatValue;
    r.enabled = isEnabled;
    return r;
}

CycleController::Result CycleController::Result::failure(const juce::String& id,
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

juce::StringArray CycleController::getCommandIds()
{
    return { "kantus.cycle.setRange", "kantus.cycle.move" };
}

juce::var CycleController::describeCommands()
{
    auto makeCommand = [](const juce::String& id,
                          const juce::String& label,
                          const juce::StringArray& arguments) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("id", id);
        obj->setProperty("label", label);

        juce::Array<juce::var> argArray;
        for (const auto& argument : arguments)
            argArray.add(argument);
        obj->setProperty("arguments", argArray);
        return juce::var(obj.release());
    };

    juce::Array<juce::var> commands;
    commands.add(makeCommand("kantus.cycle.setRange", "Set Cycle Range",
                             { "startBeat", "endBeat", "enabled" }));
    commands.add(makeCommand("kantus.cycle.move", "Move Cycle Range",
                             { "deltaBeats" }));

    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("commands", commands);
    root->setProperty("minRangeBeats", kMinRangeBeats);
    return juce::var(root.release());
}

CycleController::Result CycleController::setRange(te::Edit& edit,
                                                  SessionSafety* safety,
                                                  double startBeat,
                                                  double endBeat,
                                                  std::optional<bool> enabled)
{
    const juce::String id("kantus.cycle.setRange");

    // The laps of a take are cut by the cycle it was played to.
    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", "Stop recording first.");

    if (!std::isfinite(startBeat) || !std::isfinite(endBeat))
        return Result::failure(id, "invalidArgument", "Cycle range beats must be finite numbers.");

    if (startBeat < 0.0 || endBeat < 0.0)
        return Result::failure(id, "beatOutOfRange", "Cycle range beats must be at or after beat 0.");

    if (endBeat <= startBeat || (endBeat - startBeat) < kMinRangeBeats - 1.0e-6)
        return Result::failure(id, "rangeTooShort",
                               "Cycle range must be at least 0.25 beats long.");

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat));
    auto& transport = edit.getTransport();
    transport.setLoopRange({ startTime, endTime });
    if (enabled.has_value())
        transport.looping = *enabled;

    if (safety != nullptr)
        safety->markEdited();

    return Result::success(id,
                           "Cycle range set to beats " + juce::String(startBeat, 3)
                               + " to " + juce::String(endBeat, 3) + ".",
                           startBeat,
                           endBeat,
                           transport.looping.get());
}

CycleController::Result CycleController::moveRange(te::Edit& edit,
                                                   SessionSafety* safety,
                                                   double deltaBeats)
{
    const juce::String id("kantus.cycle.move");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", "Stop recording first.");

    if (!std::isfinite(deltaBeats))
        return Result::failure(id, "invalidArgument", "Cycle move delta must be a finite number.");

    auto& transport = edit.getTransport();
    const auto loop = transport.getLoopRange();
    if (loop.getLength() <= te::TimeDuration::fromSeconds(0.0))
        return Result::failure(id, "noCycleRange", "No cycle range is currently defined.");

    const double oldStart = edit.tempoSequence.toBeats(loop.getStart()).inBeats();
    const double oldEnd = edit.tempoSequence.toBeats(loop.getEnd()).inBeats();
    const double len = std::max(kMinRangeBeats, oldEnd - oldStart);
    const double newStart = std::max(0.0, oldStart + deltaBeats);
    const double newEnd = newStart + len;

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(newStart));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(newEnd));
    transport.setLoopRange({ startTime, endTime });

    if (safety != nullptr)
        safety->markEdited();

    return Result::success(id,
                           "Cycle range moved to beats " + juce::String(newStart, 3)
                               + " to " + juce::String(newEnd, 3) + ".",
                           newStart,
                           newEnd,
                           transport.looping.get());
}

CycleController::Result CycleController::applyCommand(te::Edit& edit,
                                                      SessionSafety* safety,
                                                      const juce::String& commandId,
                                                      const juce::var& args)
{
    if (!getCommandIds().contains(commandId))
        return Result::failure(commandId, "unknownCommand", "No cycle command named " + commandId + ".");

    if (!args.isObject())
        return Result::failure(commandId, "missingArguments", "Command " + commandId + " expects an object argument.");

    auto isNumeric = [&args](const juce::String& name) {
        const juce::var value = args.getProperty(name, juce::var());
        return !value.isBool() && (value.isDouble() || value.isInt() || value.isInt64());
    };

    auto requireNumber = [&](const juce::String& name, double& outValue) -> std::optional<Result> {
        const juce::var value = args.getProperty(name, juce::var());
        if (value.isVoid())
            return Result::failure(commandId, "missingArgument",
                                   "Command " + commandId + " requires the argument " + name + ".");
        if (!isNumeric(name))
            return Result::failure(commandId, "invalidArgument",
                                   "Command " + commandId + " requires a numeric " + name + " argument.");
        outValue = static_cast<double>(value);
        return std::nullopt;
    };

    if (commandId == "kantus.cycle.setRange") {
        double startBeat = 0.0;
        double endBeat = 0.0;
        if (auto failure = requireNumber("startBeat", startBeat))
            return *failure;
        if (auto failure = requireNumber("endBeat", endBeat))
            return *failure;

        std::optional<bool> enabledOpt;
        const juce::var enabledVar = args.getProperty("enabled", juce::var());
        if (!enabledVar.isVoid()) {
            if (!enabledVar.isBool())
                return Result::failure(commandId, "invalidArgument",
                                       "Command " + commandId + " requires a boolean enabled argument.");
            enabledOpt = static_cast<bool>(enabledVar);
        }

        return setRange(edit, safety, startBeat, endBeat, enabledOpt);
    }

    double deltaBeats = 0.0;
    if (auto failure = requireNumber("deltaBeats", deltaBeats))
        return *failure;

    return moveRange(edit, safety, deltaBeats);
}

CycleController::Result CycleController::applyCommand(AudioSession& session,
                                                      const juce::String& commandId,
                                                      const juce::var& args)
{
    const auto res = applyCommand(session.getEdit(), &session.getSessionSafety(), commandId, args);
    if (res.ok)
        session.notifySessionMutated();
    return res;
}

} // namespace kantus
