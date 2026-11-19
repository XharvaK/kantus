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

    addCmd("kantus.take.selectActive", "Select an active take inside a take folder.", { "trackIndex", "folderId", "takeIndex" });
    addCmd("kantus.take.next", "Select the next take inside a take folder.", { "trackIndex", "folderId" });
    addCmd("kantus.take.previous", "Select the previous take inside a take folder.", { "trackIndex", "folderId" });
    addCmd("kantus.take.toggleExpand", "Expand or collapse a take folder's take lanes.", { "trackIndex", "folderId", "expanded" });
    addCmd("kantus.take.flatten", "Flatten a take folder to permanent clips.", { "trackIndex", "folderId" });
    addCmd("kantus.record.setOverlapAudio", "Set overlapping audio recording mode.", { "mode" });
    addCmd("kantus.record.setOverlapMidi", "Set overlapping MIDI recording mode.", { "mode" });

    return juce::var(list);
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

    const auto tracks = te::getAudioTracks(edit);
    te::AudioTrack* targetTrack = nullptr;
    int resolvedTrackIdx = -1;

    if (args.isObject() && args.hasProperty("trackId")) {
        const juce::String targetId = args.getProperty("trackId", "").toString().trim();
        for (int i = 0; i < tracks.size(); ++i) {
            auto* tr = tracks.getUnchecked(i);
            if (tr != nullptr && tr->itemID.toString() == targetId) {
                targetTrack = tr;
                resolvedTrackIdx = i;
                break;
            }
        }
    } else if (args.isObject() && args.hasProperty("trackIndex")) {
        const int reqIdx = static_cast<int>(args.getProperty("trackIndex", -1));
        if (reqIdx >= 0 && reqIdx < tracks.size()) {
            targetTrack = tracks.getUnchecked(reqIdx);
            resolvedTrackIdx = reqIdx;
        }
    } else {
        for (int i = 0; i < tracks.size(); ++i) {
            auto* tr = tracks.getUnchecked(i);
            if (tr != nullptr && !controller.getTakeFolders(*tr).empty()) {
                targetTrack = tr;
                resolvedTrackIdx = i;
                break;
            }
        }
    }

    if (targetTrack == nullptr)
        return Result::failure(commandId, "noTargetTrack", "No matching track found for take command.");

    const auto folders = controller.getTakeFolders(*targetTrack);
    if (folders.empty())
        return Result::failure(commandId, "noTakeFolder", "Track has no take folders.");

    juce::String folderId = args.isObject() ? args.getProperty("folderId", "").toString().trim() : juce::String{};
    if (folderId.isEmpty())
        folderId = folders.front().id;

    const auto folderInfo = controller.getTakeFolder(*targetTrack, folderId);
    if (!folderInfo.has_value())
        return Result::failure(commandId, "unknownFolder", "Unknown take folder: " + folderId);

    if (commandId == "kantus.take.selectActive") {
        if (!args.isObject() || !args.hasProperty("takeIndex"))
            return Result::failure(commandId, "missingTakeIndex", "selectActive requires takeIndex.");

        const int takeIdx = static_cast<int>(args.getProperty("takeIndex", -1));
        if (!controller.selectActiveTake(*targetTrack, folderId, takeIdx))
            return Result::failure(commandId, "invalidTakeIndex", "Take index out of range.");

        return Result::success(commandId, "Select Take " + juce::String(takeIdx + 1),
                               resolvedTrackIdx, folderId, takeIdx);
    }

    if (commandId == "kantus.take.next" || commandId == "kantus.take.previous") {
        const int delta = (commandId == "kantus.take.next") ? 1 : -1;
        if (!controller.selectAdjacentTake(*targetTrack, folderId, delta))
            return Result::failure(commandId, "selectFailed", "Failed to step active take.");

        const auto updated = controller.getTakeFolder(*targetTrack, folderId);
        const int activeIdx = updated.has_value() ? updated->activeTakeIndex : -1;
        return Result::success(commandId, "Select Take " + juce::String(activeIdx + 1),
                               resolvedTrackIdx, folderId, activeIdx);
    }

    if (commandId == "kantus.take.toggleExpand") {
        const bool nextExpanded = (args.isObject() && args.hasProperty("expanded"))
                                      ? static_cast<bool>(args.getProperty("expanded", false))
                                      : !controller.isTakeFolderExpanded(*targetTrack, folderId);
        controller.setTakeFolderExpanded(*targetTrack, folderId, nextExpanded);
        return Result::success(commandId, nextExpanded ? "Expand Take Folder" : "Collapse Take Folder",
                               resolvedTrackIdx, folderId, folderInfo->activeTakeIndex);
    }

    if (commandId == "kantus.take.flatten") {
        if (!controller.flattenTakeFolder(*targetTrack, folderId, 0.010))
            return Result::failure(commandId, "flattenFailed", "Failed to flatten take folder.");

        return Result::success(commandId, "Flatten Take Folder", resolvedTrackIdx, folderId, -1);
    }

    return Result::failure(commandId, "unknownCommand", "Unknown take command: " + commandId);
}

} // namespace kantus
