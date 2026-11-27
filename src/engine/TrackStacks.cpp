#include "engine/TrackStacks.h"

#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <set>

namespace kantus {

namespace {

const juce::Identifier& drumKitProperty()
{
    static const juce::Identifier property("kantusDrumKit");
    return property;
}

const juce::Identifier& kitRoleProperty()
{
    static const juce::Identifier property("kantusKitRole");
    return property;
}

bool isInsideDrumKit(const te::Track& track)
{
    for (auto* parent = track.getParentFolderTrack(); parent != nullptr;
         parent = parent->getParentFolderTrack())
        if (static_cast<bool>(parent->state.getProperty(drumKitProperty(), false)))
            return true;

    return false;
}

bool isKitInternalTrack(const te::Track& track)
{
    return ! track.state.getProperty(kitRoleProperty()).isVoid() || isInsideDrumKit(track);
}

bool isUsableChildTrack(const te::Track& track)
{
    return dynamic_cast<const te::AudioTrack*>(&track) != nullptr
           && ! TrackStacks::isConductorTrack(&track)
           && ! isKitInternalTrack(track);
}

bool failWith(juce::String* error, const juce::String& message)
{
    if (error != nullptr)
        *error = message;

    return false;
}

const juce::Identifier& alwaysMonitorProperty()
{
    static const juce::Identifier property("kantusAlwaysMonitor");
    return property;
}

/** Writes the saved conductor-to-child track MIDI destination the engine patch reads for
    live monitoring and offline renders. The source device is enabled first so its live MIDI
    send node exists. */
void assignSavedMidiInput(te::AudioTrack& destination, te::AudioTrack& source, juce::UndoManager* um)
{
    auto& edit = destination.edit;
    source.getMidiInputDevice().setEnabled(true);

    auto deviceState = edit.getEditInputDevices().getInstanceStateForInputDevice(
        source.getMidiInputDevice());
    juce::ValueTree existing;

    for (auto target : deviceState)
        if (target.hasType(te::IDs::INPUTDEVICEDESTINATION)
            && te::EditItemID::fromVar(target[te::IDs::targetID]) == destination.itemID)
            existing = target;

    if (! existing.isValid()) {
        existing = juce::ValueTree(te::IDs::INPUTDEVICEDESTINATION);
        existing.setProperty(te::IDs::targetID, destination.itemID.toVar(), nullptr);
        deviceState.appendChild(existing, um);
    }

    existing.setProperty(alwaysMonitorProperty(), true, um);
}

void clearSavedMidiInput(te::AudioTrack& destination, te::AudioTrack& source, juce::UndoManager* um)
{
    auto deviceState = destination.edit.getEditInputDevices().getInstanceStateForInputDevice(
        source.getMidiInputDevice());

    for (int i = deviceState.getNumChildren(); --i >= 0;) {
        const auto target = deviceState.getChild(i);

        if (target.hasType(te::IDs::INPUTDEVICEDESTINATION)
            && te::EditItemID::fromVar(target[te::IDs::targetID]) == destination.itemID)
            deviceState.removeChild(i, um);
    }
}

} // namespace

const juce::Identifier& TrackStacks::kindProperty()
{
    static const juce::Identifier property("kantusTrackStackKind");
    return property;
}

const juce::Identifier& TrackStacks::roleProperty()
{
    static const juce::Identifier property("kantusStackRole");
    return property;
}

const juce::String& TrackStacks::conductorRole()
{
    static const juce::String role("midiConductor");
    return role;
}

juce::String TrackStacks::kindToString(Kind kind)
{
    switch (kind) {
        case Kind::folder: return "folder";
        case Kind::audioSumming: return "audioSumming";
        case Kind::midiSumming: return "midiSumming";
    }

    return {};
}

std::optional<TrackStacks::Kind> TrackStacks::kindFromString(const juce::String& text)
{
    const auto trimmed = text.trim();

    if (trimmed.equalsIgnoreCase("folder"))
        return Kind::folder;
    if (trimmed.equalsIgnoreCase("audioSumming"))
        return Kind::audioSumming;
    if (trimmed.equalsIgnoreCase("midiSumming"))
        return Kind::midiSumming;

    return std::nullopt;
}

bool TrackStacks::isStackFolder(const te::Track* track)
{
    if (track == nullptr || dynamic_cast<const te::FolderTrack*>(track) == nullptr)
        return false;

    if (static_cast<bool>(track->state.getProperty(drumKitProperty(), false)))
        return false;

    return kindOf(track).has_value();
}

std::optional<TrackStacks::Kind> TrackStacks::kindOf(const te::Track* track)
{
    if (track == nullptr)
        return std::nullopt;

    return kindFromString(track->state.getProperty(kindProperty()).toString());
}

bool TrackStacks::isConductorTrack(const te::Track* track)
{
    return track != nullptr
           && track->state.getProperty(roleProperty()).toString() == conductorRole();
}

te::AudioTrack* TrackStacks::findConductor(const te::FolderTrack& stack)
{
    for (auto* child : stack.getAllSubTracks(false))
        if (auto* audio = dynamic_cast<te::AudioTrack*>(child))
            if (isConductorTrack(audio))
                return audio;

    return nullptr;
}

te::FolderTrack* TrackStacks::findMidiSummingStackForTrack(te::Track& track)
{
    for (auto* parent = track.getParentFolderTrack(); parent != nullptr;
         parent = parent->getParentFolderTrack())
        if (kindOf(parent) == Kind::midiSumming)
            return parent;

    return nullptr;
}

te::FolderTrack* TrackStacks::createStack(te::Edit& edit,
                                          const juce::Array<te::Track*>& tracks,
                                          Kind kind,
                                          const juce::String& name,
                                          juce::String* error)
{
    juce::Array<te::Track*> children;
    std::set<std::uint64_t> seen;

    for (auto* track : tracks) {
        if (track == nullptr || ! te::containsTrack(edit, *track)) {
            failWith(error, "A stack member is not in this Edit.");
            return nullptr;
        }

        if (! track->isMovable() || ! isUsableChildTrack(*track)) {
            failWith(error, "A stack member is not a movable audio or instrument track.");
            return nullptr;
        }

        if (kind == Kind::midiSumming) {
            auto* audio = dynamic_cast<te::AudioTrack*>(track);

            if (audio == nullptr || ! ProjectController::isMidiTrack(*audio)) {
                failWith(error, "Every MIDI summing stack member must be a MIDI track.");
                return nullptr;
            }
        }

        if (! seen.insert(track->itemID.getRawID()).second)
            continue;

        children.add(track);
    }

    if (children.isEmpty()) {
        failWith(error, "A stack needs at least one track.");
        return nullptr;
    }

    auto& um = edit.getUndoManager();
    const juce::String label = kind == Kind::audioSumming
                                   ? "Create Summing Stack"
                                   : (kind == Kind::midiSumming ? "Create MIDI Summing Stack"
                                                                : "Create Folder Stack");
    undo::beginTransaction(edit, label);

    te::Track* firstMovable = children.getFirst();
    const te::TrackInsertPoint insertPoint = firstMovable != nullptr
                                                 ? te::TrackInsertPoint(*firstMovable, true)
                                                 : te::TrackInsertPoint::getEndOfTracks(edit);

    auto folder = edit.insertNewFolderTrack(insertPoint, nullptr, kind != Kind::folder);

    if (folder == nullptr) {
        failWith(error, "The engine could not create the stack folder.");
        return nullptr;
    }

    const auto trimmedName = name.trim();
    folder->setName(trimmedName.isNotEmpty()
                        ? trimmedName
                        : (kind == Kind::audioSumming ? "Summing Stack"
                                                      : (kind == Kind::midiSumming ? "MIDI Summing Stack"
                                                                                   : "Folder Stack")));
    folder->state.setProperty(kindProperty(), kindToString(kind), &um);

    te::Track* preceding = nullptr;
    te::AudioTrack* conductor = nullptr;

    if (kind == Kind::midiSumming) {
        conductor = edit.insertNewAudioTrack(te::TrackInsertPoint(folder.get(), nullptr),
                                             nullptr, true).get();

        if (conductor == nullptr) {
            failWith(error, "The engine could not create the MIDI conductor.");
            return nullptr;
        }

        conductor->setName("Conductor");
        conductor->state.setProperty(roleProperty(), conductorRole(), &um);
        conductor->state.setProperty(juce::Identifier("kantusTrackKind"), "midi", &um);
        // Soloing one child must not mute the conductor that feeds it.
        conductor->setSoloIsolate(true);
        preceding = conductor;
    }

    for (auto* track : children) {
        if (track == folder.get())
            continue;

        if (folder->isAChildOf(*track))
            continue;

        edit.moveTrack(te::Track::Ptr(track), te::TrackInsertPoint(folder.get(), preceding));
        preceding = track;
    }

    if (conductor != nullptr)
        for (auto* track : children)
            if (auto* audio = dynamic_cast<te::AudioTrack*>(track))
                assignSavedMidiInput(*audio, *conductor, &um);

    return folder.get();
}

bool TrackStacks::flattenStack(te::Edit& edit, te::FolderTrack& stack, juce::String* error)
{
    if (! isStackFolder(&stack)) {
        failWith(error, "The track is not a user track stack.");
        return false;
    }

    const auto kind = kindOf(&stack);
    auto& um = edit.getUndoManager();
    undo::beginTransaction(edit, "Flatten Track Stack");

    auto* parent = stack.getParentFolderTrack();
    te::Track* preceding = stack.getSiblingTrack(-1, true);
    auto* conductor = kind == Kind::midiSumming ? findConductor(stack) : nullptr;

    const auto children = stack.getAllSubTracks(false);

    if (conductor != nullptr)
        for (auto* child : children)
            if (auto* audio = dynamic_cast<te::AudioTrack*>(child))
                clearSavedMidiInput(*audio, *conductor, &um);

    for (auto* child : children) {
        if (child == nullptr || isConductorTrack(child))
            continue;

        edit.moveTrack(te::Track::Ptr(child), te::TrackInsertPoint(parent, preceding));
        preceding = child;
    }

    if (conductor != nullptr)
        edit.deleteTrack(conductor);

    edit.deleteTrack(&stack);
    return true;
}

std::vector<te::Track*> TrackStacks::getMixableTracks(te::Edit& edit)
{
    std::vector<te::Track*> result;

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr || te::TrackList::isFixedTrack(track->state))
            continue;

        if (auto* audio = dynamic_cast<te::AudioTrack*>(track)) {
            if (PluginHostManager::isSidechainKeyBus(*audio) || isConductorTrack(audio))
                continue;

            result.push_back(track);
        } else if (auto* folder = dynamic_cast<te::FolderTrack*>(track)) {
            if (isStackFolder(folder))
                result.push_back(track);
        }
    }

    return result;
}

te::Track* TrackStacks::findAnyTrackById(te::Edit& edit, te::EditItemID id)
{
    if (id.isInvalid())
        return nullptr;

    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr && track->itemID == id)
            return track;

    return nullptr;
}

te::Track* TrackStacks::findAnyTrackById(te::Edit& edit, const juce::String& idText)
{
    return findAnyTrackById(edit, te::EditItemID::fromString(idText.trim()));
}

bool TrackStacks::hasSavedMidiInput(const te::Track& destination, const te::Track& source)
{
    const auto devices = source.edit.state.getChildWithName(te::IDs::INPUTDEVICES);

    for (auto device : devices) {
        if (! device.hasType(te::IDs::INPUTDEVICE))
            continue;

        if (te::EditItemID::fromVar(device[te::IDs::sourceTrack]) != source.itemID)
            continue;

        for (auto target : device)
            if (target.hasType(te::IDs::INPUTDEVICEDESTINATION)
                && te::EditItemID::fromVar(target[te::IDs::targetID]) == destination.itemID)
                return true;
    }

    return false;
}

} // namespace kantus
