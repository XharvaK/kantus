#include "engine/TakeController.h"

#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"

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
    const auto result = applyCommand(session.getEdit(), session.getProjectController(), commandId, args);
    if (result.ok) {
        if (commandId == "kantus.record.setOverlapAudio" || commandId == "kantus.record.setOverlapMidi") {
            session.applyRecordingOverlapPolicyToDevices();
            session.getSessionSafety().markEdited();
        }
        session.notifySessionMutated();
    }
    return result;
}

TakeController::Result TakeController::applyCommand(te::Edit& edit,
                                                    ProjectController& controller,
                                                    const juce::String& commandId,
                                                    const juce::var& args)
{
    juce::ignoreUnused(edit);

    if (commandId == "kantus.record.setOverlapAudio" || commandId == "kantus.record.setOverlapMidi") {
        const juce::String modeText = args.isObject()
                                          ? args.getProperty("mode", "").toString().trim()
                                          : juce::String{};
        const auto parsed = ProjectController::overlapModeFromString(modeText);
        if (!parsed.has_value())
            return Result::failure(commandId, "invalidMode", "Unknown overlap recording mode: " + modeText);

        if (commandId == "kantus.record.setOverlapAudio") {
            if (!controller.setOverlapAudioMode(*parsed)) {
                return Result::failure(commandId, "invalidMode",
                                       "Overlap audio mode does not support: " + modeText);
            }
            return Result::success(commandId, "Audio overlap mode set to " + ProjectController::overlapModeToString(*parsed));
        }

        if (!controller.setOverlapMidiMode(*parsed))
            return Result::failure(commandId, "invalidMode", "Failed to set MIDI overlap mode.");
        return Result::success(commandId, "MIDI overlap mode set to " + ProjectController::overlapModeToString(*parsed));
    }

    return Result::failure(commandId, "notImplemented", "Not implemented yet.");
}

} // namespace kantus
