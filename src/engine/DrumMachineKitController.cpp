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
    and it survives save and load, so a fresh Edit does not need a playback context here. */
void assignMidiInput(te::AudioTrack& destination, te::AudioTrack& source)
{
    auto& edit = destination.edit;
    auto deviceState = edit.getEditInputDevices().getInstanceStateForInputDevice(
        source.getMidiInputDevice());
    bool hasTarget = false;

    for (auto target : deviceState)
        if (target.hasType(te::IDs::INPUTDEVICEDESTINATION)
            && te::EditItemID::fromVar(target[te::IDs::targetID]) == destination.itemID)
            hasTarget = true;

    if (!hasTarget) {
        juce::ValueTree target(te::IDs::INPUTDEVICEDESTINATION);
        target.setProperty(te::IDs::targetID, destination.itemID.toVar(), nullptr);
        deviceState.appendChild(target, nullptr);
    }

    source.getMidiInputDevice().setEnabled(true);
    source.getMidiInputDevice().setMonitorMode(te::InputDevice::MonitorMode::on);
}

DrumPiece pieceFromStored(int stored)
{
    if (stored < 0 || stored > static_cast<int>(DrumPiece::other))
        return DrumPiece::other;

    return static_cast<DrumPiece>(stored);
}

} // namespace

void DrumMachineKitController::assignPadInput(te::AudioTrack& pad, te::AudioTrack& conductor)
{
    assignMidiInput(pad, conductor);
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
    // The conductor's MIDI device feeds every pad, and live monitoring is on for the kit.
    conductor->getMidiInputDevice().setMonitorMode(te::InputDevice::MonitorMode::on);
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
        // keeps this pad's note (and turns a sibling's choke note into All Sound Off), then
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

        assignMidiInput(*track, *conductor);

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
                assignMidiInput(*audio, *conductor);
            }
    }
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
