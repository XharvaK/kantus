#include "engine/DrumMachineKitController.h"

#include "dsp/KitPadFilterPlugin.h"
#include "dsp/KitPadSourcePlugin.h"
#include "dsp/QuickSamplerPlugin.h"
#include "engine/UndoScope.h"

#include <set>

namespace kantus {

namespace {

const juce::Identifier kDrumKitProp("kantusDrumKit");
const juce::Identifier kKitRoleProp("kantusKitRole");
const juce::Identifier kPadNoteProp("kantusPadNote");
const juce::Identifier kChokeGroupProp("kantusChokeGroup");
const juce::Identifier kPadPieceProp("kantusPadPiece");
/** Marks a saved track-MIDI destination as always monitored, so pads copy live MIDI without
    the machine-wide monitor mode. The engine patch reads the same property. */
const juce::Identifier kAlwaysMonitorProp("kantusAlwaysMonitor");

const juce::String kRoleConductor("conductor");
const juce::String kRolePad("pad");

juce::String getKitRole(const te::Track& track)
{
    return track.state.getProperty(kKitRoleProp).toString();
}

// The other pads of a pad's choke group. A pad in group 0 has no choke partners.
std::vector<int> chokePartnersOf(const std::vector<KitPad>& pads, const KitPad& pad)
{
    std::vector<int> partners;
    if (pad.chokeGroup <= 0)
        return partners;

    for (const auto& other : pads)
        if (other.note != pad.note && other.chokeGroup == pad.chokeGroup)
            partners.push_back(other.note);

    return partners;
}

/** Writes the saved conductor-to-pad MIDI routing. Offline renders read this state directly,
    and it survives save and load, so a fresh Edit does not need a playback context here.
    The destination carries alwaysMonitor, so a pad copies the conductor's MIDI live without
    changing the machine-wide monitor mode on the conductor's track MIDI device. */
void assignMidiInput(te::AudioTrack& destination, te::AudioTrack& source, juce::UndoManager* um)
{
    auto& edit = destination.edit;

    // Enable the source before writing the state: a disabled track device is pruned from the
    // Edit's input devices, and its live MIDI send node would never be built.
    source.getMidiInputDevice().setEnabled(true);

    auto deviceState = edit.getEditInputDevices().getInstanceStateForInputDevice(
        source.getMidiInputDevice());
    juce::ValueTree existing;

    for (auto target : deviceState)
        if (target.hasType(te::IDs::INPUTDEVICEDESTINATION)
            && te::EditItemID::fromVar(target[te::IDs::targetID]) == destination.itemID)
            existing = target;

    if (!existing.isValid()) {
        existing = juce::ValueTree(te::IDs::INPUTDEVICEDESTINATION);
        existing.setProperty(te::IDs::targetID, destination.itemID.toVar(), nullptr);
        deviceState.appendChild(existing, um);
    }

    existing.setProperty(kAlwaysMonitorProp, true, um);
}

DrumPiece pieceFromStored(int stored)
{
    if (stored < 0 || stored > static_cast<int>(DrumPiece::other))
        return DrumPiece::other;

    return static_cast<DrumPiece>(stored);
}

} // namespace

void DrumMachineKitController::assignPadInput(te::AudioTrack& pad, te::AudioTrack& conductor,
                                             juce::UndoManager* um)
{
    assignMidiInput(pad, conductor, um);
}

te::FolderTrack* DrumMachineKitController::createKit(te::Edit& edit, const juce::String& name, const std::vector<KitPad>& pads)
{
    if (pads.empty())
        return nullptr;

    std::set<int> seenNotes;
    for (const auto& pad : pads) {
        if (pad.note < 0 || pad.note > 127 || !seenNotes.insert(pad.note).second)
            return nullptr;
    }

    auto& um = edit.getUndoManager();
    undo::beginTransaction(edit, "Create Drum Kit");

    auto folder = edit.insertNewFolderTrack(te::TrackInsertPoint::getEndOfTracks(edit), nullptr, true);
    if (folder == nullptr)
        return nullptr;

    const auto trimmedName = name.trim();
    folder->setName(trimmedName.isNotEmpty() ? trimmedName : juce::String("Drum Kit"));
    folder->state.setProperty(kDrumKitProp, true, &um);

    te::Track* preceding = nullptr;
    auto conductor = edit.insertNewAudioTrack(te::TrackInsertPoint(folder.get(), preceding), nullptr, true);
    if (conductor == nullptr)
        return nullptr;

    conductor->setName("Conductor");
    conductor->state.setProperty(kKitRoleProp, kRoleConductor, &um);
    conductor->state.setProperty("kantusTrackKind", "midi", &um);
    // Soloing one pad mutes the other pads by solo logic, and the conductor is what feeds the
    // soloed pad's MIDI. Solo isolate keeps the conductor running without adding any audio of
    // its own; an explicit mute on it or on the kit folder still silences the kit.
    conductor->setSoloIsolate(true);
    preceding = conductor.get();

    for (const auto& pad : pads) {
        auto track = edit.insertNewAudioTrack(te::TrackInsertPoint(folder.get(), preceding), nullptr, true);
        if (track == nullptr)
            return nullptr;

        const auto padName = pad.name.trim();
        track->setName(padName.isNotEmpty() ? padName : ("Pad " + juce::String(pad.note)));
        track->state.setProperty(kKitRoleProp, kRolePad, &um);
        track->state.setProperty(kPadNoteProp, pad.note, &um);
        track->state.setProperty(kChokeGroupProp, pad.chokeGroup, &um);
        track->state.setProperty(kPadPieceProp, static_cast<int>(pad.piece), &um);

        // The pad listens to the conductor's MIDI in real time, live and offline. The filter
        // keeps this pad's note (and turns a sibling's choke note into a CC 119 = 127 choke), then
        // the sampler plays it at the pad's root note in one-shot mode.
        const auto filterState = te::createValueTree(te::IDs::PLUGIN, te::IDs::type,
                                                    KitPadFilterPlugin::xmlTypeName);
        auto filter = edit.getPluginCache().createNewPlugin(filterState);

        track->pluginList.insertPlugin(filter, 0, nullptr);

        if (auto* padFilter = dynamic_cast<KitPadFilterPlugin*>(track->pluginList[0])) {
            padFilter->setPadNote(pad.note);
            padFilter->setChokeNotes(chokePartnersOf(pads, pad));
        }

        track->pluginList.insertPlugin(QuickSamplerPlugin::create(), 1);

        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(track->pluginList[1])) {
            sampler->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::oneShot));

            if (auto root = sampler->getAutomatableParameterByID("rootNote"))
                root->setParameter(static_cast<float>(pad.note), juce::sendNotificationSync);
        }

        assignMidiInput(*track, *conductor, &um);

        preceding = track.get();
    }

    return folder.get();
}

bool DrumMachineKitController::isKitFolder(const te::Track* track)
{
    return track != nullptr
           && dynamic_cast<const te::FolderTrack*>(track) != nullptr
           && static_cast<bool>(track->state.getProperty(kDrumKitProp, false));
}

te::AudioTrack* DrumMachineKitController::findConductor(const te::FolderTrack& kit)
{
    for (auto* child : kit.getAllSubTracks(false))
        if (auto* audio = dynamic_cast<te::AudioTrack*>(child))
            if (getKitRole(*audio) == kRoleConductor)
                return audio;

    return nullptr;
}

std::vector<te::AudioTrack*> DrumMachineKitController::findPadTracks(const te::FolderTrack& kit)
{
    std::vector<te::AudioTrack*> pads;

    for (auto* child : kit.getAllSubTracks(false))
        if (auto* audio = dynamic_cast<te::AudioTrack*>(child))
            if (getKitRole(*audio) == kRolePad)
                pads.push_back(audio);

    return pads;
}

te::FolderTrack* DrumMachineKitController::findKitForTrack(te::Track& track)
{
    te::Track* current = &track;

    while (current != nullptr) {
        if (isKitFolder(current))
            return dynamic_cast<te::FolderTrack*>(current);

        current = current->getParentFolderTrack();
    }

    return nullptr;
}

std::vector<te::FolderTrack*> DrumMachineKitController::findKitFolders(te::Edit& edit)
{
    std::vector<te::FolderTrack*> kits;

    for (auto* track : te::getAllTracks(edit))
        if (isKitFolder(track))
            kits.push_back(dynamic_cast<te::FolderTrack*>(track));

    return kits;
}

int DrumMachineKitController::getPadNote(const te::Track& track)
{
    return static_cast<int>(track.state.getProperty(kPadNoteProp, -1));
}

int DrumMachineKitController::getChokeGroup(const te::Track& track)
{
    return static_cast<int>(track.state.getProperty(kChokeGroupProp, 0));
}

bool DrumMachineKitController::isPadTrack(const te::Track& track)
{
    return getKitRole(track) == kRolePad;
}

void DrumMachineKitController::refreshChokeNotes(te::FolderTrack& kit)
{
    const auto pads = findPadTracks(kit);
    std::vector<KitPad> padInfo;

    for (auto* padTrack : pads) {
        KitPad info;
        info.note = getPadNote(*padTrack);
        info.chokeGroup = getChokeGroup(*padTrack);
        padInfo.push_back(info);
    }

    for (auto* padTrack : pads) {
        const int note = getPadNote(*padTrack);
        const int group = getChokeGroup(*padTrack);
        std::vector<int> chokes;

        for (const auto& other : padInfo)
            if (other.note != note && group > 0 && other.chokeGroup == group)
                chokes.push_back(other.note);

        if (auto* filter = padTrack->pluginList.findFirstPluginOfType<KitPadFilterPlugin>())
            filter->setChokeNotes(chokes);
    }
}

void DrumMachineKitController::migrateLegacyKits(te::Edit& edit)
{
    bool migrated = false;

    for (auto* track : te::getAllTracks(edit)) {
        auto* audio = dynamic_cast<te::AudioTrack*>(track);

        if (audio == nullptr)
            continue;

        auto* legacy = audio->pluginList.findFirstPluginOfType<KitPadSourcePlugin>();

        if (legacy == nullptr)
            continue;

        const int padNote = legacy->getPadNote();
        const auto chokeNotes = legacy->getChokeNotes();
        const int legacyIndex = juce::jmax(0, audio->pluginList.indexOf(legacy));

        legacy->deleteFromParent();

        const auto filterState = te::createValueTree(te::IDs::PLUGIN, te::IDs::type,
                                                    KitPadFilterPlugin::xmlTypeName);
        auto filter = edit.getPluginCache().createNewPlugin(filterState);
        audio->pluginList.insertPlugin(filter, legacyIndex, nullptr);

        if (auto* padFilter = audio->pluginList.findFirstPluginOfType<KitPadFilterPlugin>()) {
            padFilter->setPadNote(padNote);
            padFilter->setChokeNotes(chokeNotes);
        }

        if (auto* kit = findKitForTrack(*audio))
            if (auto* conductor = findConductor(*kit)) {
                // Kits made before solo isolate keep playing a soloed pad's notes.
                conductor->setSoloIsolate(true);
                assignMidiInput(*audio, *conductor, nullptr);
            }

        migrated = true;
    }

    // A migration is part of loading, not an edit: a freshly loaded project starts with no
    // undo steps, so Ctrl+Z cannot bring a legacy plugin back alongside its replacement.
    if (migrated)
        undo::clearHistory(edit);
}

bool DrumMachineKitController::hasSavedMidiInput(const te::AudioTrack& track)
{
    const auto devices = track.edit.state.getChildWithName(te::IDs::INPUTDEVICES);

    for (auto device : devices) {
        if (! device.hasProperty(te::IDs::sourceTrack))
            continue;
        if (te::EditItemID::fromVar(device[te::IDs::sourceTrack]) == track.itemID)
            continue;

        for (auto destination : device)
            if (destination.hasType(te::IDs::INPUTDEVICEDESTINATION)
                && te::EditItemID::fromVar(destination[te::IDs::targetID]) == track.itemID)
                return true;
    }

    return false;
}

bool DrumMachineKitController::hasRenderableContent(const te::AudioTrack& track)
{
    return ! track.getClips().isEmpty() || hasSavedMidiInput(track);
}

bool DrumMachineKitController::isConductor(const te::Track& track)
{
    auto* kit = findKitForTrack(const_cast<te::Track&>(track));
    return kit != nullptr && findConductor(*kit) == &track;
}

te::AudioTrack* DrumMachineKitController::resolveDrummerTarget(te::Track& selected)
{
    if (isKitFolder(&selected)) {
        if (auto* kit = dynamic_cast<te::FolderTrack*>(&selected))
            return findConductor(*kit);

        return nullptr;
    }

    if (auto* audio = dynamic_cast<te::AudioTrack*>(&selected)) {
        if (getKitRole(*audio) == kRolePad) {
            if (auto* kit = findKitForTrack(selected))
                return findConductor(*kit);

            return nullptr;
        }

        return audio;
    }

    return nullptr;
}

DrumMap DrumMachineKitController::buildKitDrumMap(const te::FolderTrack& kit)
{
    DrumMap map(kit.getName());

    for (auto* pad : findPadTracks(kit)) {
        const auto piece = pieceFromStored(static_cast<int>(pad->state.getProperty(kPadPieceProp, static_cast<int>(DrumPiece::other))));
        map.add(piece, getPadNote(*pad), pad->getName());
    }

    return map;
}

} // namespace kantus
