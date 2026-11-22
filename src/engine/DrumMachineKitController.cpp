#include "engine/DrumMachineKitController.h"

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

DrumPiece pieceFromStored(int stored)
{
    if (stored < 0 || stored > static_cast<int>(DrumPiece::other))
        return DrumPiece::other;

    return static_cast<DrumPiece>(stored);
}

} // namespace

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
        // The pad source goes first and writes this pad's notes and choke triggers for the sampler after it.
        // Both sit before the track's own volume and meter plugins, so the pad fader acts on the pad's audio.
        const auto source = KitPadSourcePlugin::create(conductor->itemID, pad.note, chokePartnersOf(pads, pad));
        track->pluginList.insertPlugin(source, 0);
        track->pluginList.insertPlugin(QuickSamplerPlugin::create(), 1);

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
