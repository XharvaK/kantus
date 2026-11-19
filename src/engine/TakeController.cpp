#include "engine/TakeController.h"

#include "engine/AudioSession.h"

namespace kantus {

TakeController::Result TakeController::Result::success(const juce::String& id,
                                                       const juce::String& text,
                                                       int trackIdx,
                                                       const juce::String& folder,
                                                       int activeTake)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    r.trackIndex = trackIdx;
    r.folderId = folder;
    r.activeTakeIndex = activeTake;
    return r;
}

TakeController::Result TakeController::Result::failure(const juce::String& id,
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

juce::StringArray TakeController::getCommandIds()
{
    return {
        "kantus.take.selectActive",
        "kantus.take.next",
        "kantus.take.previous",
        "kantus.take.toggleExpand",
        "kantus.take.flatten",
        "kantus.record.setOverlapAudio",
        "kantus.record.setOverlapMidi"
    };
}

juce::var TakeController::describeCommands()
{
    return {};
}

TakeController::Result TakeController::applyCommand(AudioSession& session,
                                                    const juce::String& commandId,
                                                    const juce::var& args)
{
    juce::ignoreUnused(session, args);
    return Result::failure(commandId, "notImplemented", "Not implemented yet.");
}

TakeController::Result TakeController::applyCommand(te::Edit& edit,
                                                    ProjectController& controller,
                                                    const juce::String& commandId,
                                                    const juce::var& args)
{
    juce::ignoreUnused(edit, controller, args);
    return Result::failure(commandId, "notImplemented", "Not implemented yet.");
}

} // namespace kantus
