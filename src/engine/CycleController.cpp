#include "engine/CycleController.h"

#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"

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
    return {};
}

CycleController::Result CycleController::setRange(te::Edit& edit,
                                                  SessionSafety* safety,
                                                  double startBeat,
                                                  double endBeat,
                                                  std::optional<bool> enabled)
{
    juce::ignoreUnused(edit, safety, startBeat, endBeat, enabled);
    return Result::failure("kantus.cycle.setRange", "notImplemented", "Not implemented yet.");
}

CycleController::Result CycleController::moveRange(te::Edit& edit,
                                                   SessionSafety* safety,
                                                   double deltaBeats)
{
    juce::ignoreUnused(edit, safety, deltaBeats);
    return Result::failure("kantus.cycle.move", "notImplemented", "Not implemented yet.");
}

CycleController::Result CycleController::applyCommand(AudioSession& session,
                                                      const juce::String& commandId,
                                                      const juce::var& args)
{
    juce::ignoreUnused(session, args);
    return Result::failure(commandId, "notImplemented", "Not implemented yet.");
}

CycleController::Result CycleController::applyCommand(te::Edit& edit,
                                                      SessionSafety* safety,
                                                      const juce::String& commandId,
                                                      const juce::var& args)
{
    juce::ignoreUnused(edit, safety, args);
    return Result::failure(commandId, "notImplemented", "Not implemented yet.");
}

} // namespace kantus
