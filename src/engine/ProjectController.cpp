#include "engine/ProjectController.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/PluginHostManager.h"
#include "engine/SessionSafety.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace kantus {

const juce::Identifier ProjectController::kTrackKindProp { "kantusTrackKind" };
const juce::Identifier ProjectController::kBusNumberProp { "kantusBusNumber" };
const juce::Identifier ProjectController::kTakeFolderNode { "KANTUS_TAKE_FOLDER" };
const juce::Identifier ProjectController::kTakesListNode { "TAKES" };
const juce::Identifier ProjectController::kTakeItemNode { "TAKE" };
const juce::Identifier ProjectController::kCompListNode { "COMP_SEGMENTS" };
const juce::Identifier ProjectController::kCompSegmentNode { "SEGMENT" };
const juce::Identifier ProjectController::kExpandedProp { "expanded" };
const juce::Identifier ProjectController::kTakeNameProp { "name" };
const juce::Identifier ProjectController::kTakeFileProp { "file" };
const juce::Identifier ProjectController::kStartBeatProp { "startBeat" };
const juce::Identifier ProjectController::kLengthBeatsProp { "lengthBeats" };
const juce::Identifier ProjectController::kEndBeatProp { "endBeat" };
const juce::Identifier ProjectController::kTakeIndexProp { "takeIndex" };
const juce::Identifier ProjectController::kTakeCompClipProp { "kantusTakeCompClip" };

namespace {

constexpr double kBeatEpsilon = 1.0e-4;
constexpr double kSplitEdgeMarginSec = 1.0e-3;
constexpr double kDefaultFallbackSampleRate = 48000.0;
constexpr int kDefaultFallbackBlockSize = 512;
constexpr int kDefaultExportBitDepth = 24;
constexpr double kDefaultBounceFallbackBeats = 16.0;
constexpr int kMaxAuxBusCount = 32;

juce::File copyAudioAssetIntoDirectory(const juce::File& sourceFile, const juce::File& audioDir)
{
    if (!sourceFile.existsAsFile())
        return sourceFile;

    if (sourceFile.isAChildOf(audioDir))
        return sourceFile;

    const juce::String baseName = sourceFile.getFileNameWithoutExtension();
    const juce::String ext = sourceFile.getFileExtension();
    juce::File candidate = audioDir.getChildFile(sourceFile.getFileName());

    int suffix = 1;
    while (candidate.existsAsFile()) {
        if (candidate == sourceFile || candidate.hasIdenticalContentTo(sourceFile))
            return candidate;

        candidate = audioDir.getChildFile(baseName + "_" + juce::String(suffix++) + ext);
    }

    if (sourceFile.copyFileTo(candidate))
        return candidate;

    return sourceFile;
}

ChannelEqPlugin::Band makeBand(int type, float freqHz, float gainDb, float q, bool enabled = true) noexcept
{
    ChannelEqPlugin::Band b;
    b.enabled = enabled;
    b.type = type;
    b.freqHz = freqHz;
    b.gainDb = gainDb;
    b.q = q;
    return b;
}

void seedStarterVocalEq(ChannelEqPlugin& eq)
{
    eq.resetBands();
    eq.setBand(0, makeBand(ChannelEqPlugin::LowCut, 85.0f, 0.0f, 0.707f));
    eq.setBand(2, makeBand(ChannelEqPlugin::Peak, 260.0f, -2.2f, 1.4f));
    eq.setBand(5, makeBand(ChannelEqPlugin::Peak, 3400.0f, 2.0f, 1.1f));
    eq.setBand(7, makeBand(ChannelEqPlugin::HighShelf, 9800.0f, 2.6f, 0.707f));
}

void seedStarterKeysEq(ChannelEqPlugin& eq)
{
    eq.resetBands();
    eq.setBand(1, makeBand(ChannelEqPlugin::LowShelf, 140.0f, 1.5f, 0.707f));
    eq.setBand(5, makeBand(ChannelEqPlugin::Peak, 3200.0f, 1.4f, 1.2f));
}

void seedStarterMidiClip(te::Edit& edit, te::AudioTrack& midiTrack)
{
    if (!midiTrack.getClips().isEmpty())
        return;

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
    auto clip = midiTrack.insertMIDIClip("Electric Piano Chords",
                                         te::TimeRange(startTime, endTime),
                                         nullptr);
    if (clip == nullptr)
        return;

    auto& seq = clip->getSequence();
    struct StarterNote {
        int pitch;
        double startBeat;
        double lengthBeats;
        int velocity;
    };

    // Cmaj9 -> Am9 -> Fmaj7 -> G13 progression + top voice motion
    static constexpr StarterNote kNotes[] = {
        // Bar 1: Cmaj9
        { 48, 0.0,  3.75, 92 },
        { 55, 0.0,  3.75, 84 },
        { 59, 0.0,  3.75, 88 },
        { 62, 0.0,  1.75, 94 },
        { 64, 0.5,  3.25, 98 },
        { 67, 2.0,  1.75, 104 },
        // Bar 2: Am9
        { 45, 4.0,  3.75, 90 },
        { 52, 4.0,  3.75, 82 },
        { 55, 4.0,  3.75, 86 },
        { 59, 4.0,  3.75, 92 },
        { 60, 4.5,  1.50, 96 },
        { 64, 6.0,  1.75, 102 },
        // Bar 3: Fmaj7
        { 41, 8.0,  3.75, 94 },
        { 48, 8.0,  3.75, 84 },
        { 53, 8.0,  3.75, 88 },
        { 57, 8.0,  3.75, 90 },
        { 60, 8.5,  1.50, 98 },
        { 65, 10.0, 1.75, 106 },
        // Bar 4: G13
        { 43, 12.0, 3.75, 96 },
        { 50, 12.0, 3.75, 84 },
        { 53, 12.0, 3.75, 88 },
        { 57, 12.0, 1.75, 92 },
        { 59, 12.0, 3.75, 94 },
        { 64, 12.5, 1.50, 102 },
        { 62, 14.0, 1.75, 96 }
    };

    for (const auto& n : kNotes) {
        seq.addNote(n.pitch,
                    te::BeatPosition::fromBeats(n.startBeat),
                    te::BeatDuration::fromBeats(n.lengthBeats),
                    n.velocity,
                    0,
                    nullptr);
    }
}

} // namespace

ProjectController::ProjectController(te::Engine& engineRef, te::Edit& editRef)
    : engine(&engineRef), edit(&editRef)
{
}

void ProjectController::setEdit(te::Edit& newEdit) noexcept
{
    edit = &newEdit;
}

te::AudioTrack* ProjectController::addAudioTrack(const juce::String& name)
{
    if (edit == nullptr)
        return nullptr;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Add Audio Track");

    auto newTrack = edit->insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(*edit), nullptr, true);
    if (newTrack == nullptr)
        return nullptr;

    const int count = te::getAudioTracks(*edit).size();
    const juce::String finalName = name.trim().isNotEmpty()
                                       ? name.trim()
                                       : ("Audio " + juce::String(count));
    newTrack->setName(finalName);
    newTrack->state.setProperty(kTrackKindProp, "audio", &um);
    return newTrack.get();
}

te::AudioTrack* ProjectController::addMidiTrack(const juce::String& name)
{
    if (edit == nullptr)
        return nullptr;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Add MIDI Track");

    auto newTrack = edit->insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(*edit), nullptr, true);
    if (newTrack == nullptr)
        return nullptr;

    const int count = te::getAudioTracks(*edit).size();
    const juce::String finalName = name.trim().isNotEmpty()
                                       ? name.trim()
                                       : ("Inst " + juce::String(count));
    newTrack->setName(finalName);
    newTrack->state.setProperty(kTrackKindProp, "midi", &um);
    return newTrack.get();
}

te::AudioTrack* ProjectController::addAuxBusTrack(const juce::String& name, int busNumber)
{
    if (edit == nullptr)
        return nullptr;

    const int clampedBus = std::clamp(busNumber, 0, kMaxAuxBusCount - 1);
    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Add Aux Bus");

    auto newTrack = edit->insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(*edit), nullptr, true);
    if (newTrack == nullptr)
        return nullptr;

    const juce::String finalName = name.trim().isNotEmpty()
                                       ? name.trim()
                                       : ("Bus " + juce::String(clampedBus + 1));
    newTrack->setName(finalName);
    newTrack->state.setProperty(kTrackKindProp, "bus", &um);
    newTrack->state.setProperty(kBusNumberProp, clampedBus, &um);

    const auto pluginState = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, te::AuxReturnPlugin::xmlTypeName);
    if (auto plugin = newTrack->pluginList.insertPlugin(pluginState, 0)) {
        plugin->initialiseFully();
        if (auto* auxReturn = dynamic_cast<te::AuxReturnPlugin*>(plugin.get()))
            auxReturn->busNumber = clampedBus;
    }

    edit->setAuxBusName(clampedBus, finalName);
    return newTrack.get();
}

te::FolderTrack* ProjectController::createTrackStack(const juce::Array<te::Track*>& tracks,
                                                     bool summing,
                                                     const juce::String& name)
{
    if (edit == nullptr)
        return nullptr;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction(summing ? "Create Summing Stack" : "Create Folder Stack");

    te::Track* firstMovable = nullptr;
    for (auto* track : tracks) {
        if (track != nullptr && te::containsTrack(*edit, *track) && track->isMovable()) {
            firstMovable = track;
            break;
        }
    }

    const te::TrackInsertPoint insertPoint = firstMovable != nullptr
                                                 ? te::TrackInsertPoint(*firstMovable, true)
                                                 : te::TrackInsertPoint::getEndOfTracks(*edit);

    auto folder = edit->insertNewFolderTrack(insertPoint, nullptr, summing);
    if (folder == nullptr)
        return nullptr;

    const juce::String finalName = name.trim().isNotEmpty()
                                       ? name.trim()
                                       : (summing ? "Summing Stack" : "Folder Stack");
    folder->setName(finalName);

    te::Track* preceding = nullptr;
    for (auto* track : tracks) {
        if (track == nullptr || track == folder.get())
            continue;
        if (!te::containsTrack(*edit, *track) || !track->isMovable())
            continue;
        if (folder->isAChildOf(*track))
            continue;

        edit->moveTrack(te::Track::Ptr(track), te::TrackInsertPoint(folder.get(), preceding));
        preceding = track;
    }

    return folder.get();
}

te::AudioTrack* ProjectController::duplicateTrack(te::AudioTrack& track)
{
    if (edit == nullptr || !te::containsTrack(*edit, track))
        return nullptr;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Duplicate Track");

    const bool isBus = isAuxBusTrack(track);
    const bool isMidi = isMidiTrack(track);
    const int nextBus = isBus ? allocateNextAuxBusNumber() : -1;

    const te::TrackInsertPoint insertPoint(track.getParentFolderTrack(), &track);
    auto newTrack = edit->insertNewAudioTrack(insertPoint, nullptr, true);
    if (newTrack == nullptr)
        return nullptr;

    const juce::String copyName = track.getName().trim() + " Copy";
    newTrack->setName(copyName);
    if (isBus) {
        newTrack->state.setProperty(kTrackKindProp, "bus", &um);
        newTrack->state.setProperty(kBusNumberProp, nextBus, &um);
        edit->setAuxBusName(nextBus, copyName);
    } else if (isMidi) {
        newTrack->state.setProperty(kTrackKindProp, "midi", &um);
    } else {
        newTrack->state.setProperty(kTrackKindProp, "audio", &um);
    }

    // Copy plugins (skip default VolumeAndPan/LevelMeter and transfer volume/pan settings).
    int insertIdx = 0;
    for (auto* plugin : track.pluginList) {
        if (plugin == nullptr)
            continue;

        if (auto* srcVol = dynamic_cast<te::VolumeAndPanPlugin*>(plugin)) {
            if (auto* dstVol = newTrack->getVolumePlugin()) {
                dstVol->setSliderPos(srcVol->getSliderPos());
                dstVol->setPan(srcVol->getPan());
            }
            continue;
        }
        if (dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr)
            continue;

        plugin->flushPluginStateToValueTree();
        juce::ValueTree pluginState = plugin->state.createCopy();
        te::EditItemID::remapIDs(pluginState, nullptr, *edit);

        if (auto inserted = newTrack->pluginList.insertPlugin(pluginState, insertIdx)) {
            inserted->initialiseFully();
            if (isBus) {
                if (auto* auxRet = dynamic_cast<te::AuxReturnPlugin*>(inserted.get()))
                    auxRet->busNumber = nextBus;
            }
            ++insertIdx;
        }
    }

    newTrack->state.setProperty(te::IDs::mute, track.isMuted(false), &um);
    newTrack->state.setProperty(te::IDs::solo, track.isSolo(false), &um);

    // Copy clips cleanly with fresh EditItemIDs.
    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;
        const auto clipCopy = te::ClipCopy::fromClip(*clip).withNewItemID(*edit);
        te::insertClipCopy(*newTrack, clipCopy);
    }

    return newTrack.get();
}

bool ProjectController::deleteTrack(te::Track& track)
{
    if (edit == nullptr)
        return false;

    if (!te::containsTrack(*edit, track) || te::TrackList::isFixedTrack(track.state))
        return false;

    // Disable monitoring on any input device assigned to the track being deleted.
    if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track)) {
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0)) {
                instance->setRecordingEnabled(audioTrack->itemID, false);
                instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
            }
        }
    }

    edit->getUndoManager().beginNewTransaction("Delete Track");
    edit->deleteTrack(&track);
    recalculatePlayInStopEnabled();
    return true;
}

void ProjectController::renameTrack(te::Track& track, const juce::String& newName)
{
    if (edit == nullptr)
        return;

    const juce::String trimmed = newName.trim();
    if (trimmed.isEmpty())
        return;

    edit->getUndoManager().beginNewTransaction("Rename Track");
    track.setName(trimmed);

    if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track)) {
        if (isAuxBusTrack(*audioTrack)) {
            if (auto* auxRet = audioTrack->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>())
                edit->setAuxBusName(auxRet->busNumber.get(), trimmed);
        }
    }
}

int ProjectController::getMasterPreLimiterInsertIndex() const
{
    if (edit == nullptr)
        return 0;

    const auto& masterList = edit->getMasterPluginList();
    for (int i = masterList.size() - 1; i >= 0; --i) {
        if (dynamic_cast<ChannelDynamicsPlugin*>(masterList[i]) != nullptr)
            return i;
    }

    return masterList.size();
}

int ProjectController::allocateNextAuxBusNumber() const
{
    if (edit == nullptr)
        return 0;

    std::array<bool, kMaxAuxBusCount> used {};
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* auxRet : track->pluginList.getPluginsOfType<te::AuxReturnPlugin>()) {
            const int bus = auxRet->busNumber.get();
            if (bus >= 0 && bus < kMaxAuxBusCount)
                used[static_cast<std::size_t>(bus)] = true;
        }

        if (track->state.hasProperty(kBusNumberProp)) {
            const int bus = static_cast<int>(track->state.getProperty(kBusNumberProp, -1));
            if (bus >= 0 && bus < kMaxAuxBusCount)
                used[static_cast<std::size_t>(bus)] = true;
        }
    }

    for (int i = 0; i < kMaxAuxBusCount; ++i) {
        if (!used[static_cast<std::size_t>(i)])
            return i;
    }

    return kMaxAuxBusCount - 1;
}

void ProjectController::resetToEmptyProject(PluginHostManager& host)
{
    if (edit == nullptr)
        return;

    edit->getTransport().stop(false, false);

    // Ensure all live input monitoring is safely turned off before resetting.
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr)
            instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
    }
    edit->playInStopEnabled = false;
    edit->clickTrackEnabled = false;
    edit->setCountInMode(te::Edit::CountIn::none);

    // Delete all existing user tracks.
    juce::Array<te::Track*> toDelete;
    for (auto* track : te::getAllTracks(*edit)) {
        if (track != nullptr && !te::TrackList::isFixedTrack(track->state))
            toDelete.add(track);
    }
    for (int i = toDelete.size() - 1; i >= 0; --i)
        edit->deleteTrack(toDelete.getUnchecked(i));

    // Reset master bus FX & unity 0.0 dB gain.
    edit->getMasterPluginList().clear();
    edit->setMasterVolumeSliderPos(te::decibelsToVolumeFaderPosition(0.0f));

    // Tempo 120 BPM, 4/4, 4-bar cycle range.
    if (auto* tempoSetting = edit->tempoSequence.getTempo(0))
        tempoSetting->setBpm(120.0);
    if (auto* timeSig = edit->tempoSequence.getTimeSig(0)) {
        timeSig->numerator = 4;
        timeSig->denominator = 4;
    }

    const auto loopStart = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 0, te::BeatDuration::fromBeats(0.0) });
    const auto loopEnd = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 4, te::BeatDuration::fromBeats(0.0) });
    edit->getTransport().setLoopRange({ loopStart, loopEnd });
    edit->getTransport().looping = false;
    edit->getTransport().setPosition(te::TimePosition::fromSeconds(0.0));

    // Rebuild clean 2-track Audio + MIDI studio template.
    edit->ensureNumberOfAudioTracks(2);
    const auto audioTracks = te::getAudioTracks(*edit);

    if (audioTracks.size() >= 1) {
        if (auto* vocalTrack = audioTracks.getUnchecked(0)) {
            vocalTrack->setName("Audio 1 - Vocals");
            vocalTrack->state.setProperty(kTrackKindProp, "audio", nullptr);
            if (vocalTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>() == nullptr)
                host.insertBuiltInOnTrack(*vocalTrack, ChannelEqPlugin::xmlTypeName);
            if (vocalTrack->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr)
                host.insertBuiltInOnTrack(*vocalTrack, ChannelDynamicsPlugin::xmlTypeName);
            if (vocalTrack->pluginList.findFirstPluginOfType<UtilityTunerPlugin>() == nullptr)
                host.insertBuiltInOnTrack(*vocalTrack, UtilityTunerPlugin::xmlTypeName);
        }
    }

    if (audioTracks.size() >= 2) {
        if (auto* midiTrack = audioTracks.getUnchecked(1)) {
            midiTrack->setName("Inst 1 - MIDI");
            midiTrack->state.setProperty(kTrackKindProp, "midi", nullptr);
            if (midiTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() == nullptr) {
                if (auto instPtr = host.insertBuiltInOnTrack(*midiTrack, StarterInstrumentPlugin::xmlTypeName, 0)) {
                    if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(instPtr.get()))
                        starter->setPreset(0);
                }
            }
            if (midiTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>() == nullptr)
                host.insertBuiltInOnTrack(*midiTrack, ChannelEqPlugin::xmlTypeName);
        }
    }

    // Master Bus: Channel EQ + Brickwall Safety Limiter (always last).
    auto& masterList = edit->getMasterPluginList();
    if (masterList.findFirstPluginOfType<ChannelEqPlugin>() == nullptr) {
        if (auto masterEq = host.insertBuiltInOnMaster(*edit, ChannelEqPlugin::xmlTypeName)) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(masterEq.get()))
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 11500.0f, 1.0f, 0.707f));
        }
    }
    if (masterList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr) {
        if (auto masterDyn = host.insertBuiltInOnMaster(*edit, ChannelDynamicsPlugin::xmlTypeName)) {
            if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(masterDyn.get())) {
                dyn->setGateEnabled(false);
                dyn->setCompEnabled(false);
                dyn->setLimiterEnabled(true);
                dyn->setCeilingDb(-0.3f);
            }
        }
    }

    edit->getUndoManager().clearUndoHistory();
}

void ProjectController::resetToStarterDemo(PluginHostManager& host)
{
    if (edit == nullptr)
        return;

    resetToEmptyProject(host);

    const auto audioTracks = te::getAudioTracks(*edit);
    if (audioTracks.size() >= 1) {
        if (auto* vocalTrack = audioTracks.getUnchecked(0)) {
            if (auto* eq = vocalTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>())
                seedStarterVocalEq(*eq);
        }
    }

    if (audioTracks.size() >= 2) {
        if (auto* midiTrack = audioTracks.getUnchecked(1)) {
            if (auto* starter = midiTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>())
                starter->setPreset(0);
            if (auto* eq = midiTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>())
                seedStarterKeysEq(*eq);
            seedStarterMidiClip(*edit, *midiTrack);
        }
    }

    edit->getUndoManager().clearUndoHistory();
}

te::InputDeviceInstance* ProjectController::findPreferredInputDeviceForTrack(const te::AudioTrack& track) const
{
    if (edit == nullptr || isAuxBusTrack(track))
        return nullptr;

    const bool wantMidi = isMidiTrack(track);
    te::InputDeviceInstance* fallback = nullptr;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance == nullptr)
            continue;

        const auto devType = instance->getInputDevice().getDeviceType();
        if (wantMidi) {
            if (devType != te::InputDevice::physicalMidiDevice)
                continue;
            const auto devName = instance->getInputDevice().getName();
            if (devName.containsIgnoreCase("Launchkey") || devName.containsIgnoreCase("Novation"))
                return instance;
            if (fallback == nullptr)
                fallback = instance;
        } else {
            if (devType == te::InputDevice::waveDevice)
                return instance;
        }
    }

    return fallback;
}

te::InputDeviceInstance* ProjectController::ensureInputDeviceAssigned(te::AudioTrack& track)
{
    if (edit == nullptr || isAuxBusTrack(track))
        return nullptr;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0))
            return instance;
    }

    if (auto* preferred = findPreferredInputDeviceForTrack(track)) {
        [[maybe_unused]] auto res = preferred->setTarget(track.itemID, true, &edit->getUndoManager(), 0);
        return preferred;
    }

    return nullptr;
}

bool ProjectController::isTrackArmed(const te::AudioTrack& track) const
{
    if (edit == nullptr || isAuxBusTrack(track))
        return false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0))
            return instance->isRecordingEnabled(track.itemID);
    }
    return false;
}

void ProjectController::setTrackArmed(te::AudioTrack& track, bool armed)
{
    if (edit == nullptr || isAuxBusTrack(track))
        return;

    te::InputDeviceInstance* assigned = nullptr;
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0)) {
            assigned = instance;
            break;
        }
    }

    if (armed && assigned == nullptr)
        assigned = ensureInputDeviceAssigned(track);

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0))
            instance->setRecordingEnabled(track.itemID, armed);
    }

    recalculatePlayInStopEnabled();
}

bool ProjectController::isTrackMonitoring(const te::AudioTrack& track) const
{
    if (edit == nullptr || isAuxBusTrack(track))
        return false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0))
            return instance->isLivePlayEnabled(track);
    }
    return false;
}

void ProjectController::setTrackMonitoring(te::AudioTrack& track, bool monitoring)
{
    if (edit == nullptr || isAuxBusTrack(track))
        return;

    te::InputDeviceInstance* targetInstance = nullptr;
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0)) {
            targetInstance = instance;
            break;
        }
    }

    if (monitoring && targetInstance == nullptr)
        targetInstance = ensureInputDeviceAssigned(track);

    if (targetInstance != nullptr) {
        if (monitoring && targetInstance->getInputDevice().getDeviceType() == te::InputDevice::waveDevice) {
            // Prevent WaveIn 0 from double-monitoring another track simultaneously.
            const auto targets = targetInstance->getTargets();
            for (const auto& otherId : targets) {
                if (otherId != track.itemID)
                    [[maybe_unused]] auto removed = targetInstance->removeTarget(otherId, &edit->getUndoManager());
            }
        }

        targetInstance->getInputDevice().setMonitorMode(
            monitoring ? te::InputDevice::MonitorMode::on : te::InputDevice::MonitorMode::off);
    }

    recalculatePlayInStopEnabled();
}

void ProjectController::setTrackMuted(te::Track& track, bool muted)
{
    if (edit == nullptr)
        return;

    edit->getUndoManager().beginNewTransaction(muted ? "Mute Track" : "Unmute Track");
    track.state.setProperty(te::IDs::mute, muted, &edit->getUndoManager());
}

void ProjectController::setTrackSoloed(te::Track& track, bool soloed)
{
    if (edit == nullptr)
        return;

    edit->getUndoManager().beginNewTransaction(soloed ? "Solo Track" : "Unsolo Track");
    track.state.setProperty(te::IDs::solo, soloed, &edit->getUndoManager());
}

void ProjectController::setTrackVolumeNormalized(te::AudioTrack& track, float normalized)
{
    if (edit == nullptr)
        return;

    if (auto* vol = track.getVolumePlugin())
        vol->state.setProperty(te::IDs::volume, juce::jlimit(0.0f, 1.0f, normalized), &edit->getUndoManager());
}

void ProjectController::setTrackPan(te::AudioTrack& track, float pan)
{
    if (edit == nullptr)
        return;

    if (auto* vol = track.getVolumePlugin())
        vol->state.setProperty(te::IDs::pan, juce::jlimit(-1.0f, 1.0f, pan), &edit->getUndoManager());
}

void ProjectController::setMasterVolumeNormalized(float normalized)
{
    if (edit == nullptr)
        return;

    if (auto masterVol = edit->getMasterVolumePlugin())
        masterVol->state.setProperty(te::IDs::volume, juce::jlimit(0.0f, 1.0f, normalized), &edit->getUndoManager());
}

void ProjectController::setMasterPan(float pan)
{
    if (edit == nullptr)
        return;

    if (auto masterVol = edit->getMasterVolumePlugin())
        masterVol->state.setProperty(te::IDs::pan, juce::jlimit(-1.0f, 1.0f, pan), &edit->getUndoManager());
}

void ProjectController::setAuxSendGainDb(te::AuxSendPlugin& send, float db)
{
    if (edit == nullptr)
        return;

    const float position = te::decibelsToVolumeFaderPosition(juce::jlimit(-100.0f, 12.0f, db));
    send.state.setProperty(te::IDs::auxSendSliderPos, position, &edit->getUndoManager());
}

void ProjectController::recalculatePlayInStopEnabled()
{
    if (edit == nullptr)
        return;

    bool anyMonitoring = false;
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr
                && te::isOnTargetTrack(*instance, *track, 0)
                && instance->isLivePlayEnabled(*track)) {
                anyMonitoring = true;
                break;
            }
        }
        if (anyMonitoring)
            break;
    }

    edit->playInStopEnabled = anyMonitoring;
}

bool ProjectController::isAuxBusTrack(const te::AudioTrack& track)
{
    if (track.pluginList.findFirstPluginOfType<te::AuxReturnPlugin>() != nullptr)
        return true;

    return track.state.getProperty(kTrackKindProp).toString().equalsIgnoreCase("bus");
}

bool ProjectController::isMidiTrack(const te::AudioTrack& track)
{
    if (isAuxBusTrack(track))
        return false;

    const juce::String kind = track.state.getProperty(kTrackKindProp).toString();
    if (kind.equalsIgnoreCase("midi"))
        return true;
    if (kind.equalsIgnoreCase("audio"))
        return false;

    if (track.containsAnyMIDIClips())
        return true;

    for (auto* plugin : track.pluginList) {
        if (plugin != nullptr && plugin->isSynth())
            return true;
    }

    const juce::String lower = track.getName().toLowerCase();
    return lower.contains("midi") || lower.contains("inst") || lower.contains("synth") || lower.contains("keys");
}

std::vector<ProjectController::LibraryPatchInfo> ProjectController::getLibraryPatches()
{
    return {
        {
            "bright-vocal-podmic",
            "Bright Vocal (PodMic)",
            "Vocal Chains",
            "PodMic 95 Hz high-pass, 260 Hz mud carve, 3.5 kHz presence & 10 kHz air shelf with 3:1 compression.",
            false
        },
        {
            "warm-lead-vocal",
            "Warm Lead Vocal",
            "Vocal Chains",
            "Smooth 75 Hz roll-off, rich 210 Hz body warmth, gentle 3:1 leveling and brickwall safety ceiling.",
            false
        },
        {
            "podcast-dry-chain",
            "Podcast Dry Chain",
            "Vocal Chains",
            "Tight 110 Hz rumble filter, -44 dB noise gate, firm 4:1 broadcast leveling and -1.0 dB limiter.",
            false
        },
        {
            "airy-backing-vox",
            "Airy Backing Vox",
            "Vocal Chains",
            "150 Hz high-pass, tucked 480 Hz pocket, shimmering 11 kHz air lift and widened stereo polish.",
            false
        },
        {
            "warm-electric-piano",
            "Warm Electric Piano",
            "Instruments",
            "Classic tine electric piano with warm 140 Hz low shelf and 3.2 kHz bell articulation.",
            true
        },
        {
            "acoustic-keys",
            "Acoustic Keys",
            "Instruments",
            "Balanced acoustic keys with clear upper midrange focus and controlled low-end weight.",
            true
        },
        {
            "analog-synth-pad",
            "Analog Synth Pad",
            "Instruments",
            "Lush detuned analog synth pad with 100 Hz sub cleanup and silky 9 kHz top shimmer.",
            true
        },
        {
            "studio-drum-kit",
            "Studio Drum Kit",
            "Drum Kits",
            "Punchy synthesized studio drum kit with 65 Hz kick weight, 4.5 kHz snap and tight bus glue.",
            true
        }
    };
}

bool ProjectController::applyLibraryPatch(te::AudioTrack& track,
                                          const juce::String& patchId,
                                          PluginHostManager& host)
{
    if (edit == nullptr)
        return false;

    const auto patches = getLibraryPatches();
    const LibraryPatchInfo* matched = nullptr;
    for (const auto& p : patches) {
        if (p.id.equalsIgnoreCase(patchId) || p.name.equalsIgnoreCase(patchId)) {
            matched = &p;
            break;
        }
    }

    if (matched == nullptr)
        return false;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Apply Patch: " + matched->name);

    auto ensureEq = [&]() -> ChannelEqPlugin* {
        if (auto* existing = track.pluginList.findFirstPluginOfType<ChannelEqPlugin>())
            return existing;
        if (auto inserted = host.insertBuiltInOnTrack(track, ChannelEqPlugin::xmlTypeName))
            return dynamic_cast<ChannelEqPlugin*>(inserted.get());
        return nullptr;
    };

    auto ensureDyn = [&]() -> ChannelDynamicsPlugin* {
        if (auto* existing = track.pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>())
            return existing;
        if (auto inserted = host.insertBuiltInOnTrack(track, ChannelDynamicsPlugin::xmlTypeName))
            return dynamic_cast<ChannelDynamicsPlugin*>(inserted.get());
        return nullptr;
    };

    auto ensureUtil = [&]() -> UtilityTunerPlugin* {
        if (auto* existing = track.pluginList.findFirstPluginOfType<UtilityTunerPlugin>())
            return existing;
        if (auto inserted = host.insertBuiltInOnTrack(track, UtilityTunerPlugin::xmlTypeName))
            return dynamic_cast<UtilityTunerPlugin*>(inserted.get());
        return nullptr;
    };

    if (!matched->isInstrument) {
        auto* eq = ensureEq();
        auto* dyn = ensureDyn();
        auto* util = ensureUtil();

        if (matched->id == "bright-vocal-podmic") {
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(0, makeBand(ChannelEqPlugin::LowCut, 95.0f, 0.0f, 0.707f));
                eq->setBand(2, makeBand(ChannelEqPlugin::Peak, 260.0f, -2.5f, 1.4f));
                eq->setBand(5, makeBand(ChannelEqPlugin::Peak, 3500.0f, 2.4f, 1.1f));
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 10000.0f, 3.2f, 0.707f));
            }
            if (dyn != nullptr) {
                ChannelDynamicsPlugin::Params p;
                p.gateEnabled = false;
                p.gateThresholdDb = -48.0f;
                p.compEnabled = true;
                p.thresholdDb = -18.0f;
                p.ratio = 3.0f;
                p.attackMs = 8.0f;
                p.releaseMs = 110.0f;
                p.makeupDb = 2.0f;
                p.limiterEnabled = true;
                p.ceilingDb = -1.0f;
                dyn->setParams(p);
            }
            if (util != nullptr) {
                util->setGainDb(0.0f);
                util->setWidth(1.0f);
                util->setMonoSum(false);
            }
        } else if (matched->id == "warm-lead-vocal") {
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(0, makeBand(ChannelEqPlugin::LowCut, 75.0f, 0.0f, 0.707f));
                eq->setBand(1, makeBand(ChannelEqPlugin::Peak, 210.0f, 1.8f, 1.1f));
                eq->setBand(4, makeBand(ChannelEqPlugin::Peak, 2400.0f, -1.0f, 1.5f));
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 9500.0f, 1.4f, 0.707f));
            }
            if (dyn != nullptr) {
                ChannelDynamicsPlugin::Params p;
                p.gateEnabled = false;
                p.compEnabled = true;
                p.thresholdDb = -19.0f;
                p.ratio = 2.8f;
                p.attackMs = 14.0f;
                p.releaseMs = 150.0f;
                p.makeupDb = 1.8f;
                p.limiterEnabled = true;
                p.ceilingDb = -1.0f;
                dyn->setParams(p);
            }
            if (util != nullptr) {
                util->setGainDb(0.0f);
                util->setWidth(1.0f);
                util->setMonoSum(false);
            }
        } else if (matched->id == "podcast-dry-chain") {
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(0, makeBand(ChannelEqPlugin::LowCut, 110.0f, 0.0f, 0.707f));
                eq->setBand(2, makeBand(ChannelEqPlugin::Peak, 320.0f, -2.0f, 1.4f));
                eq->setBand(5, makeBand(ChannelEqPlugin::Peak, 3000.0f, 1.8f, 1.2f));
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 9500.0f, 0.8f, 0.707f));
            }
            if (dyn != nullptr) {
                ChannelDynamicsPlugin::Params p;
                p.gateEnabled = true;
                p.gateThresholdDb = -44.0f;
                p.compEnabled = true;
                p.thresholdDb = -22.0f;
                p.ratio = 4.0f;
                p.attackMs = 6.0f;
                p.releaseMs = 95.0f;
                p.makeupDb = 3.0f;
                p.limiterEnabled = true;
                p.ceilingDb = -1.0f;
                dyn->setParams(p);
            }
            if (util != nullptr) {
                util->setGainDb(0.0f);
                util->setWidth(1.0f);
                util->setMonoSum(true);
            }
        } else if (matched->id == "airy-backing-vox") {
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(0, makeBand(ChannelEqPlugin::LowCut, 150.0f, 0.0f, 0.707f));
                eq->setBand(3, makeBand(ChannelEqPlugin::Peak, 480.0f, -2.4f, 1.3f));
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 11000.0f, 3.8f, 0.707f));
            }
            if (dyn != nullptr) {
                ChannelDynamicsPlugin::Params p;
                p.gateEnabled = false;
                p.compEnabled = true;
                p.thresholdDb = -20.0f;
                p.ratio = 3.5f;
                p.attackMs = 5.0f;
                p.releaseMs = 100.0f;
                p.makeupDb = 1.5f;
                p.limiterEnabled = true;
                p.ceilingDb = -1.0f;
                dyn->setParams(p);
            }
            if (util != nullptr) {
                util->setGainDb(-1.5f);
                util->setWidth(1.35f);
                util->setMonoSum(false);
            }
        }
    } else {
        if (!isAuxBusTrack(track))
            track.state.setProperty(kTrackKindProp, "midi", &um);

        auto* starter = track.pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
        if (starter == nullptr) {
            if (auto inserted = host.insertBuiltInOnTrack(track, StarterInstrumentPlugin::xmlTypeName, 0))
                starter = dynamic_cast<StarterInstrumentPlugin*>(inserted.get());
        }

        auto* eq = ensureEq();

        if (matched->id == "warm-electric-piano") {
            if (starter != nullptr) {
                starter->clearSfz();
                starter->setPreset(0);
            }
            if (eq != nullptr)
                seedStarterKeysEq(*eq);
        } else if (matched->id == "acoustic-keys") {
            if (starter != nullptr) {
                starter->clearSfz();
                starter->setPreset(1);
            }
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(0, makeBand(ChannelEqPlugin::LowCut, 55.0f, 0.0f, 0.707f));
                eq->setBand(4, makeBand(ChannelEqPlugin::Peak, 2600.0f, 1.6f, 1.1f));
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 10500.0f, 1.2f, 0.707f));
            }
        } else if (matched->id == "analog-synth-pad") {
            if (starter != nullptr) {
                starter->clearSfz();
                starter->setPreset(2);
            }
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(0, makeBand(ChannelEqPlugin::LowCut, 100.0f, 0.0f, 0.707f));
                eq->setBand(3, makeBand(ChannelEqPlugin::Peak, 650.0f, -1.5f, 1.2f));
                eq->setBand(7, makeBand(ChannelEqPlugin::HighShelf, 9000.0f, 2.2f, 0.707f));
            }
        } else if (matched->id == "studio-drum-kit") {
            if (starter != nullptr) {
                starter->clearSfz();
                starter->setPreset(3);
            }
            if (eq != nullptr) {
                eq->resetBands();
                eq->setBand(1, makeBand(ChannelEqPlugin::Peak, 65.0f, 2.5f, 1.1f));
                eq->setBand(3, makeBand(ChannelEqPlugin::Peak, 420.0f, -2.0f, 1.4f));
                eq->setBand(6, makeBand(ChannelEqPlugin::Peak, 4500.0f, 2.2f, 1.1f));
            }
            if (auto* dyn = ensureDyn()) {
                ChannelDynamicsPlugin::Params p;
                p.gateEnabled = false;
                p.compEnabled = true;
                p.thresholdDb = -16.0f;
                p.ratio = 4.0f;
                p.attackMs = 15.0f;
                p.releaseMs = 80.0f;
                p.makeupDb = 2.0f;
                p.limiterEnabled = true;
                p.ceilingDb = -0.8f;
                dyn->setParams(p);
            }
        }
    }

    return true;
}

bool ProjectController::saveProjectBundle(const juce::File& bundleDir)
{
    return writeProjectBundle(bundleDir, true);
}

bool ProjectController::writeProjectBundle(const juce::File& bundleDir, bool markSaved)
{
    if (edit == nullptr || bundleDir == juce::File{})
        return false;

    if (!bundleDir.exists() && !bundleDir.createDirectory().wasOk())
        return false;

    const juce::File audioDir = bundleDir.getChildFile("Audio");
    if (!audioDir.exists() && !audioDir.createDirectory().wasOk())
        return false;

    const juce::File editFile = bundleDir.getChildFile("project.tracktionedit");

    if (markSaved) {
        edit->editFileRetriever = [editFile] { return editFile; };
        edit->alwaysUseRelativePaths = true;
    }

    if (!bundleAudioAssets(bundleDir, markSaved))
        return false;

    if (!writeEditStateAtomically(editFile))
        return false;

    if (markSaved)
        edit->resetChangedStatus();

    return true;
}

bool ProjectController::bundleAudioAssets(const juce::File& bundleDir, bool repointReferences)
{
    if (edit == nullptr)
        return false;

    const juce::File audioDir = bundleDir.getChildFile("Audio");
    if (!audioDir.exists() && !audioDir.createDirectory().wasOk())
        return false;

    // Snapshot copies keep the exact file names so relative paths inside the copy
    // resolve against its own Audio folder without touching the live clip references.
    auto copyPreservingName = [](const juce::File& sourceFile, const juce::File& destinationDir) {
        if (!sourceFile.existsAsFile())
            return true;

        const auto destination = destinationDir.getChildFile(sourceFile.getFileName());
        if (destination.existsAsFile()
            && destination.getSize() == sourceFile.getSize()
            && destination.getLastModificationTime() >= sourceFile.getLastModificationTime()) {
            return true;
        }

        return sourceFile.copyFileTo(destination);
    };

    // Bundle all audio clip assets and vocal take files into bundleDir/Audio.
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const juce::File src = waveClip->getOriginalFile();
                if (!src.existsAsFile())
                    continue;

                if (repointReferences) {
                    const juce::File bundled = copyAudioAssetIntoDirectory(src, audioDir);
                    if (bundled.existsAsFile()) {
                        waveClip->getSourceFileReference().setToFile(
                            bundled,
                            te::SourceFileReference::PathStyle::alwaysRelative,
                            false);
                    }
                } else if (!copyPreservingName(src, audioDir)) {
                    return false;
                }
            }
        }

        auto folderTree = track->state.getChildWithName(kTakeFolderNode);
        if (folderTree.isValid()) {
            auto takesTree = folderTree.getChildWithName(kTakesListNode);
            if (takesTree.isValid()) {
                for (int i = 0; i < takesTree.getNumChildren(); ++i) {
                    auto takeNode = takesTree.getChild(i);
                    const juce::File src = resolveTakeFilePath(takeNode.getProperty(kTakeFileProp).toString());
                    if (!src.existsAsFile())
                        continue;

                    if (repointReferences) {
                        const juce::File bundled = copyAudioAssetIntoDirectory(src, audioDir);
                        if (bundled.existsAsFile())
                            takeNode.setProperty(kTakeFileProp, encodeTakeFilePath(bundled, bundleDir), nullptr);
                    } else if (!copyPreservingName(src, audioDir)) {
                        return false;
                    }
                }
            }
        }
    }

    return true;
}

bool ProjectController::writeEditStateAtomically(const juce::File& targetFile)
{
    if (edit == nullptr || targetFile == juce::File{})
        return false;

    edit->flushState();

    const auto xml = edit->state.createXml();
    if (xml == nullptr)
        return false;

    return SessionSafety::writeXmlAtomically(targetFile, *xml);
}

bool ProjectController::writeEditFile(const juce::File& editFile, bool markSaved)
{
    if (edit == nullptr || editFile == juce::File{} || editFile.isDirectory())
        return false;

    if (!writeEditStateAtomically(editFile))
        return false;

    edit->editFileRetriever = [editFile] { return editFile; };

    if (markSaved)
        edit->resetChangedStatus();

    return true;
}

std::unique_ptr<te::Edit> ProjectController::loadProjectBundle(const juce::File& bundleDir)
{
    if (engine == nullptr || bundleDir == juce::File{})
        return nullptr;

    juce::File editFile;
    if (bundleDir.existsAsFile()) {
        editFile = bundleDir;
    } else if (bundleDir.isDirectory()) {
        editFile = bundleDir.getChildFile("project.tracktionedit");
        if (!editFile.existsAsFile()) {
            const auto candidates = bundleDir.findChildFiles(juce::File::findFiles, false, "*.tracktionedit");
            if (!candidates.isEmpty())
                editFile = candidates.getFirst();
        }
    }

    if (!editFile.existsAsFile())
        return nullptr;

    auto loaded = te::loadEditFromFile(*engine, editFile, te::Edit::EditRole::forEditing);
    if (loaded == nullptr)
        return nullptr;

    // Never auto-enable live monitoring on project load.
    loaded->playInStopEnabled = false;
    return loaded;
}

bool ProjectController::exportWav(const juce::File& outWav, std::optional<te::TimeRange> range)
{
    if (engine == nullptr || edit == nullptr || outWav == juce::File{})
        return false;

    const juce::File parentDir = outWav.getParentDirectory();
    if (parentDir != juce::File{} && !parentDir.exists() && !parentDir.createDirectory().wasOk())
        return false;

    if (outWav.existsAsFile() && !outWav.deleteFile())
        return false;

    te::TimeRange renderRange;
    if (range.has_value() && range->getLength() > te::TimeDuration::fromSeconds(0.0)) {
        renderRange = *range;
    } else if (edit->getLength() > te::TimeDuration::fromSeconds(0.0)) {
        renderRange = { te::TimePosition::fromSeconds(0.0), edit->getLength() };
    } else if (const auto loopRange = edit->getTransport().getLoopRange();
               loopRange.getLength() > te::TimeDuration::fromSeconds(0.0)) {
        renderRange = loopRange;
    } else {
        const auto endTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(kDefaultBounceFallbackBeats));
        renderRange = { te::TimePosition::fromSeconds(0.0), endTime };
    }

    const auto tracksToDo = te::toBitSet(te::getAllTracks(*edit));
    if (tracksToDo.countNumberOfSetBits() == 0)
        return false;

    const bool rendered = te::Renderer::renderToFile(
        "Export WAV",
        outWav,
        *edit,
        renderRange,
        tracksToDo,
        true,
        true,
        {},
        false);

    if (rendered && outWav.existsAsFile() && outWav.getSize() > 0)
        return true;

    const te::Edit::ScopedRenderStatus scopedRender(*edit, true);
    te::Renderer::Parameters params(*edit);
    params.destFile = outWav;
    params.audioFormat = engine->getAudioFileFormatManager().getWavFormat();
    params.bitDepth = kDefaultExportBitDepth;
    const double dmRate = engine->getDeviceManager().getSampleRate();
    const int dmBlock = engine->getDeviceManager().getBlockSize();
    params.sampleRateForAudio = (dmRate > 7000.0) ? dmRate : kDefaultFallbackSampleRate;
    params.blockSizeForAudio = (dmBlock > 0) ? dmBlock : kDefaultFallbackBlockSize;
    params.time = renderRange;
    params.tracksToDo = tracksToDo;
    params.usePlugins = true;
    params.useMasterPlugins = true;
    params.canRenderInMono = false;
    params.checkNodesForAudio = false;

    te::Renderer::RenderTask task("Export WAV", params, nullptr, nullptr);
    while (task.runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
    }

    return outWav.existsAsFile() && outWav.getSize() > 0 && task.errorMessage.isEmpty();
}

bool ProjectController::undo()
{
    if (edit == nullptr || !edit->getUndoManager().canUndo())
        return false;

    edit->undo();
    return true;
}

bool ProjectController::redo()
{
    if (edit == nullptr || !edit->getUndoManager().canRedo())
        return false;

    edit->redo();
    return true;
}

bool ProjectController::canUndo() const
{
    return edit != nullptr && edit->getUndoManager().canUndo();
}

bool ProjectController::canRedo() const
{
    return edit != nullptr && edit->getUndoManager().canRedo();
}

juce::String ProjectController::getUndoDescription() const
{
    if (edit == nullptr)
        return {};

    return edit->getUndoManager().getUndoDescription();
}

void ProjectController::splitClipsAtPlayhead(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || clips.isEmpty())
        return;

    const auto playhead = edit->getTransport().getPosition();
    const auto edgeMargin = te::TimeDuration::fromSeconds(kSplitEdgeMarginSec);

    juce::Array<te::Clip::Ptr> targets;
    for (auto* clip : clips) {
        if (clip == nullptr)
            continue;
        const auto pos = clip->getPosition();
        if (playhead > pos.getStart() + edgeMargin && playhead < pos.getEnd() - edgeMargin)
            targets.add(te::Clip::Ptr(clip));
    }

    if (targets.isEmpty())
        return;

    edit->getUndoManager().beginNewTransaction("Split Clips at Playhead");
    for (auto& clipPtr : targets) {
        if (clipPtr == nullptr)
            continue;
        if (auto* track = clipPtr->getClipTrack())
            track->splitClip(*clipPtr, playhead);
    }
}

te::Clip* ProjectController::duplicateClip(te::Clip& clip)
{
    if (edit == nullptr)
        return nullptr;

    edit->getUndoManager().beginNewTransaction("Duplicate Clip");
    const auto originalEnd = clip.getPosition().getEnd();
    auto dup = te::duplicateClip(clip);
    if (dup == nullptr)
        return nullptr;

    dup->setStart(originalEnd, false, true);
    return dup.get();
}

void ProjectController::setClipFades(te::AudioClipBase& clip, double fadeInSec, double fadeOutSec)
{
    if (edit == nullptr)
        return;

    const double maxLen = std::max(0.0, clip.getPosition().getLength().inSeconds());
    double clampedIn = std::clamp(fadeInSec, 0.0, maxLen);
    double clampedOut = std::clamp(fadeOutSec, 0.0, maxLen);

    if (clampedIn + clampedOut > maxLen && (clampedIn + clampedOut) > 0.0) {
        const double scale = maxLen / (clampedIn + clampedOut);
        clampedIn *= scale;
        clampedOut *= scale;
    }

    edit->getUndoManager().beginNewTransaction("Set Clip Fades");
    clip.setFadeIn(te::TimeDuration::fromSeconds(clampedIn));
    clip.setFadeOut(te::TimeDuration::fromSeconds(clampedOut));
}

void ProjectController::setClipLooping(te::Clip& clip, bool enabled, te::TimeDuration totalLength)
{
    if (edit == nullptr)
        return;

    edit->getUndoManager().beginNewTransaction(enabled ? "Enable Clip Looping" : "Disable Clip Looping");

    if (!enabled) {
        clip.disableLooping();
        if (totalLength > te::Clip::minimumLength)
            clip.setLength(totalLength, true);
        return;
    }

    if (!clip.canLoop())
        return;

    const auto pos = clip.getPosition();
    if (!clip.isLooping()) {
        if (auto* midiClip = dynamic_cast<te::MidiClip*>(&clip)) {
            const auto lenBeats = midiClip->getLengthInBeats();
            if (lenBeats > te::BeatDuration::fromBeats(kBeatEpsilon)) {
                const auto startBeat = te::BeatPosition::fromBeats(
                    pos.getOffset().inSeconds() * edit->tempoSequence.getBeatsPerSecondAt(pos.getStart()));
                midiClip->setLoopRangeBeats({ startBeat, startBeat + lenBeats });
            }
        } else if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(&clip)) {
            const auto srcLen = audioClip->getSourceLength();
            const double speed = std::max(0.01, audioClip->getSpeedRatio());
            const auto singleLen = (srcLen > te::TimeDuration::fromSeconds(0.0))
                                       ? std::min(srcLen / speed, pos.getLength())
                                       : pos.getLength();
            if (singleLen > te::Clip::minimumLength) {
                const auto loopStart = te::TimePosition::fromSeconds(pos.getOffset().inSeconds());
                audioClip->setLoopRange({ loopStart, loopStart + singleLen });
            }
        }
    }

    if (totalLength > te::Clip::minimumLength)
        clip.setLength(totalLength, true);
}

bool ProjectController::copyClips(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || clips.isEmpty())
        return false;

    const auto allTracks = te::getAudioTracks(*edit);
    struct SourceItem {
        te::Clip* clip = nullptr;
        double startBeat = 0.0;
        int trackIndex = 0;
    };

    std::vector<SourceItem> valid;
    valid.reserve(static_cast<std::size_t>(clips.size()));

    double earliestBeat = std::numeric_limits<double>::max();
    int minTrackIndex = std::numeric_limits<int>::max();

    for (auto* clip : clips) {
        if (clip == nullptr || &clip->edit != edit)
            continue;
        auto* ownerTrack = dynamic_cast<te::AudioTrack*>(clip->getClipTrack());
        const int tIdx = (ownerTrack != nullptr) ? allTracks.indexOf(ownerTrack) : 0;
        const int safeTrackIdx = std::max(0, tIdx);
        const double startBeat = edit->tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();

        earliestBeat = std::min(earliestBeat, startBeat);
        minTrackIndex = std::min(minTrackIndex, safeTrackIdx);
        valid.push_back({ clip, startBeat, safeTrackIdx });
    }

    if (valid.empty())
        return false;

    clipClipboard.clear();
    clipClipboard.reserve(valid.size());

    for (const auto& item : valid) {
        CopiedClipEntry entry;
        entry.state = item.clip->state.createCopy();
        entry.relativeStartBeats = std::max(0.0, item.startBeat - earliestBeat);
        entry.relativeTrackOffset = std::max(0, item.trackIndex - minTrackIndex);
        entry.isMidi = item.clip->isMidi();
        clipClipboard.push_back(std::move(entry));
    }

    return true;
}

bool ProjectController::cutClips(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || !copyClips(clips))
        return false;

    juce::Array<te::Clip::Ptr> toRemove;
    for (auto* clip : clips) {
        if (clip != nullptr && &clip->edit == edit)
            toRemove.add(te::Clip::Ptr(clip));
    }

    if (toRemove.isEmpty())
        return false;

    edit->getUndoManager().beginNewTransaction("Cut Clips");
    for (auto& clipPtr : toRemove) {
        if (clipPtr != nullptr)
            clipPtr->removeFromParent();
    }

    return true;
}

std::vector<te::EditItemID> ProjectController::pasteClipsAtPlayhead(te::AudioTrack& targetTrack,
                                                                    double playheadBeat)
{
    std::vector<te::EditItemID> pastedIds;
    if (edit == nullptr || clipClipboard.empty())
        return pastedIds;

    const double baseBeat = std::max(0.0, playheadBeat);
    const auto allTracks = te::getAudioTracks(*edit);
    const int baseTrackIdx = allTracks.indexOf(&targetTrack);

    auto isCompatible = [](const te::AudioTrack& track, bool clipIsMidi) {
        if (isAuxBusTrack(track))
            return false;
        return isMidiTrack(track) == clipIsMidi;
    };

    edit->getUndoManager().beginNewTransaction("Paste Clips");

    for (const auto& entry : clipClipboard) {
        te::AudioTrack* destTrack = &targetTrack;
        if (entry.relativeTrackOffset > 0 && baseTrackIdx >= 0) {
            const int candidateIdx = baseTrackIdx + entry.relativeTrackOffset;
            if (candidateIdx >= 0 && candidateIdx < allTracks.size())
                destTrack = allTracks.getUnchecked(candidateIdx);
        }

        if (destTrack == nullptr || !isCompatible(*destTrack, entry.isMidi)) {
            if (isCompatible(targetTrack, entry.isMidi))
                destTrack = &targetTrack;
            else
                continue;
        }

        const double pasteBeat = std::max(0.0, baseBeat + entry.relativeStartBeats);
        const auto pasteTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(pasteBeat));

        auto copy = te::ClipCopy::fromClipboardState(entry.state.createCopy(), false).withNewItemID(*edit);
        if (auto* pasted = te::insertClipCopy(*destTrack, copy)) {
            pasted->setStart(pasteTime, false, true);
            pastedIds.push_back(pasted->itemID);
        }
    }

    return pastedIds;
}

std::vector<te::EditItemID> ProjectController::repeatClips(const juce::Array<te::Clip*>& clips)
{
    std::vector<te::EditItemID> createdIds;
    if (edit == nullptr || clips.isEmpty())
        return createdIds;

    struct SourceClip {
        te::Clip::Ptr clip;
        te::AudioTrack* track = nullptr;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };

    std::vector<SourceClip> targets;
    targets.reserve(static_cast<std::size_t>(clips.size()));

    double minStartBeat = std::numeric_limits<double>::max();
    double maxEndBeat = 0.0;

    for (auto* clip : clips) {
        if (clip == nullptr || &clip->edit != edit)
            continue;
        auto* track = dynamic_cast<te::AudioTrack*>(clip->getClipTrack());
        if (track == nullptr)
            continue;

        const auto pos = clip->getPosition();
        const double s = edit->tempoSequence.toBeats(pos.getStart()).inBeats();
        const double e = edit->tempoSequence.toBeats(pos.getEnd()).inBeats();
        minStartBeat = std::min(minStartBeat, s);
        maxEndBeat = std::max(maxEndBeat, e);
        targets.push_back({ te::Clip::Ptr(clip), track, s, e });
    }

    const double spanBeats = maxEndBeat - minStartBeat;
    if (targets.empty() || spanBeats <= kBeatEpsilon)
        return createdIds;

    edit->getUndoManager().beginNewTransaction("Repeat Clips");

    for (const auto& src : targets) {
        const double newStartBeat = std::max(0.0, src.startBeat + spanBeats);
        const auto newStartTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newStartBeat));
        auto copy = te::ClipCopy::fromClip(*src.clip).withNewItemID(*edit);
        if (auto* created = te::insertClipCopy(*src.track, copy)) {
            created->setStart(newStartTime, false, true);
            createdIds.push_back(created->itemID);
        }
    }

    return createdIds;
}

void ProjectController::toggleClipLooping(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || clips.isEmpty())
        return;

    juce::Array<te::Clip::Ptr> targets;
    bool anyUnlooped = false;
    for (auto* clip : clips) {
        if (clip != nullptr && &clip->edit == edit && clip->canLoop()) {
            targets.add(te::Clip::Ptr(clip));
            if (!clip->isLooping())
                anyUnlooped = true;
        }
    }

    if (targets.isEmpty())
        return;

    edit->getUndoManager().beginNewTransaction("Toggle Loop");

    for (auto& clipPtr : targets) {
        if (clipPtr == nullptr)
            continue;

        if (!anyUnlooped) {
            clipPtr->disableLooping();
            continue;
        }

        const auto pos = clipPtr->getPosition();
        if (!clipPtr->isLooping()) {
            if (auto* midiClip = dynamic_cast<te::MidiClip*>(clipPtr.get())) {
                const auto lenBeats = midiClip->getLengthInBeats();
                if (lenBeats > te::BeatDuration::fromBeats(kBeatEpsilon)) {
                    const auto startBeat = te::BeatPosition::fromBeats(
                        pos.getOffset().inSeconds() * edit->tempoSequence.getBeatsPerSecondAt(pos.getStart()));
                    midiClip->setLoopRangeBeats({ startBeat, startBeat + lenBeats });
                    midiClip->setLength(pos.getLength() * 2.0, true);
                }
            } else if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(clipPtr.get())) {
                const auto srcLen = audioClip->getSourceLength();
                const double speed = std::max(0.01, audioClip->getSpeedRatio());
                const auto singleLen = (srcLen > te::TimeDuration::fromSeconds(0.0))
                                           ? std::min(srcLen / speed, pos.getLength())
                                           : pos.getLength();
                if (singleLen > te::Clip::minimumLength) {
                    const auto loopStart = te::TimePosition::fromSeconds(pos.getOffset().inSeconds());
                    audioClip->setLoopRange({ loopStart, loopStart + singleLen });
                    audioClip->setLength(pos.getLength() * 2.0, true);
                }
            }
        }
    }
}

void ProjectController::toggleClipMute(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || clips.isEmpty())
        return;

    juce::Array<te::Clip::Ptr> targets;
    bool anyUnmuted = false;
    for (auto* clip : clips) {
        if (clip != nullptr && &clip->edit == edit) {
            targets.add(te::Clip::Ptr(clip));
            if (!clip->isMuted())
                anyUnmuted = true;
        }
    }

    if (targets.isEmpty())
        return;

    edit->getUndoManager().beginNewTransaction("Mute/Unmute Clips");
    for (auto& clipPtr : targets) {
        if (clipPtr != nullptr)
            clipPtr->setMuted(anyUnmuted);
    }
}

te::MidiClip* ProjectController::joinMidiClips(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || clips.size() < 2)
        return nullptr;

    te::AudioTrack* ownerTrack = nullptr;
    std::vector<te::MidiClip*> midiClips;
    midiClips.reserve(static_cast<std::size_t>(clips.size()));

    for (auto* clip : clips) {
        auto* midiClip = dynamic_cast<te::MidiClip*>(clip);
        if (midiClip == nullptr || &midiClip->edit != edit)
            continue;

        auto* track = midiClip->getAudioTrack();
        if (track == nullptr)
            continue;

        if (ownerTrack == nullptr)
            ownerTrack = track;
        if (track == ownerTrack)
            midiClips.push_back(midiClip);
    }

    if (ownerTrack == nullptr || midiClips.size() < 2)
        return nullptr;

    std::sort(midiClips.begin(), midiClips.end(), [](const te::MidiClip* a, const te::MidiClip* b) {
        return a->getPosition().getStart() < b->getPosition().getStart();
    });

    te::TimePosition minStart = midiClips.front()->getPosition().getStart();
    te::TimePosition maxEnd = midiClips.front()->getPosition().getEnd();
    for (const auto* mc : midiClips) {
        minStart = std::min(minStart, mc->getPosition().getStart());
        maxEnd = std::max(maxEnd, mc->getPosition().getEnd());
    }

    if (maxEnd <= minStart + te::Clip::minimumLength)
        return nullptr;

    const juce::String mergedName = midiClips.front()->getName();
    const auto midiChannel = midiClips.front()->getMidiChannel();
    const double mergedStartBeat = edit->tempoSequence.toBeats(minStart).inBeats();

    struct MergedNote {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 0.25;
        int velocity = 100;
        int colour = 0;
        bool muted = false;
    };

    std::vector<MergedNote> notes;
    for (auto* mc : midiClips) {
        const auto clipPos = mc->getPosition();
        for (auto* note : mc->getSequence().getNotes()) {
            if (note == nullptr)
                continue;

            const auto editStart = std::max(clipPos.getStart(), note->getEditStartTime(*mc));
            const auto editEnd = std::min(clipPos.getEnd(), note->getEditEndTime(*mc));
            if (editEnd <= editStart)
                continue;

            const double sBeat = edit->tempoSequence.toBeats(editStart).inBeats() - mergedStartBeat;
            const double eBeat = edit->tempoSequence.toBeats(editEnd).inBeats() - mergedStartBeat;
            const double lenBeats = eBeat - sBeat;
            if (lenBeats <= kBeatEpsilon)
                continue;

            notes.push_back({
                note->getNoteNumber(),
                std::max(0.0, sBeat),
                lenBeats,
                note->getVelocity(),
                note->getColour(),
                note->isMute()
            });
        }
    }

    // Snapshot Ptr array before mutating track clips.
    juce::Array<te::MidiClip::Ptr> toRemove;
    for (auto* mc : midiClips)
        toRemove.add(te::MidiClip::Ptr(mc));

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Join MIDI Clips");

    auto merged = ownerTrack->insertMIDIClip(mergedName, te::TimeRange(minStart, maxEnd), nullptr);
    if (merged == nullptr)
        return nullptr;

    merged->setMidiChannel(midiChannel);
    auto& seq = merged->getSequence();
    for (const auto& n : notes) {
        if (auto* added = seq.addNote(n.pitch,
                                      te::BeatPosition::fromBeats(n.startBeat),
                                      te::BeatDuration::fromBeats(n.lengthBeats),
                                      n.velocity,
                                      n.colour,
                                      &um)) {
            if (n.muted)
                added->setMute(true, &um);
        }
    }

    for (auto& oldClip : toRemove) {
        if (oldClip != nullptr)
            oldClip->removeFromParent();
    }

    return merged.get();
}

void ProjectController::nudgeClips(const juce::Array<te::Clip*>& clips, double beatDelta)
{
    if (edit == nullptr || clips.isEmpty() || std::abs(beatDelta) <= kBeatEpsilon)
        return;

    juce::Array<te::Clip::Ptr> targets;
    for (auto* clip : clips) {
        if (clip != nullptr && &clip->edit == edit)
            targets.add(te::Clip::Ptr(clip));
    }

    if (targets.isEmpty())
        return;

    edit->getUndoManager().beginNewTransaction("Nudge Clips");
    for (auto& clipPtr : targets) {
        if (clipPtr == nullptr)
            continue;
        const double currentBeat = edit->tempoSequence.toBeats(clipPtr->getPosition().getStart()).inBeats();
        const double nextBeat = std::max(0.0, currentBeat + beatDelta);
        const auto nextTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(nextBeat));
        clipPtr->setStart(nextTime, false, true);
    }
}

void ProjectController::copyMidiNotes(const std::vector<MidiNoteData>& notes)
{
    midiNoteClipboard = notes;
}

void ProjectController::addTakeToFolder(te::AudioTrack& track,
                                        const juce::File& wavFile,
                                        double startBeat,
                                        double lengthBeats,
                                        const juce::String& label)
{
    if (edit == nullptr)
        return;

    double resolvedLengthBeats = lengthBeats;
    if (resolvedLengthBeats <= kBeatEpsilon && engine != nullptr && wavFile.existsAsFile()) {
        const double lenSec = te::AudioFile(*engine, wavFile).getLength();
        if (lenSec > 0.0) {
            const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, startBeat)));
            const auto endBeats = edit->tempoSequence.toBeats(startTime + te::TimeDuration::fromSeconds(lenSec));
            resolvedLengthBeats = std::max(0.25, endBeats.inBeats() - std::max(0.0, startBeat));
        }
    }
    if (resolvedLengthBeats <= kBeatEpsilon)
        resolvedLengthBeats = 4.0;

    const double clampedStart = std::max(0.0, startBeat);
    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Add Vocal Take");

    auto folderTree = track.state.getOrCreateChildWithName(kTakeFolderNode, &um);
    if (!folderTree.hasProperty(kExpandedProp))
        folderTree.setProperty(kExpandedProp, false, &um);

    auto takesTree = folderTree.getOrCreateChildWithName(kTakesListNode, &um);
    const int newTakeIndex = takesTree.getNumChildren();

    const juce::String takeLabel = label.trim().isNotEmpty()
                                       ? label.trim()
                                       : ("Take " + juce::String(newTakeIndex + 1));

    const juce::File editFile = edit->editFileRetriever ? edit->editFileRetriever() : juce::File{};
    const juce::File baseDir = editFile != juce::File{} ? editFile.getParentDirectory() : juce::File{};

    juce::ValueTree takeNode(kTakeItemNode);
    takeNode.setProperty(kTakeNameProp, takeLabel, nullptr);
    takeNode.setProperty(kTakeFileProp, encodeTakeFilePath(wavFile, baseDir), nullptr);
    takeNode.setProperty(kStartBeatProp, clampedStart, nullptr);
    takeNode.setProperty(kLengthBeatsProp, resolvedLengthBeats, nullptr);
    takesTree.addChild(takeNode, -1, &um);

    // Activate the newly added take over its beat span (Logic Pro default take-folder behavior).
    applyQuickSwipeComp(track, newTakeIndex, clampedStart, clampedStart + resolvedLengthBeats);
}

int ProjectController::getTakeCount(const te::AudioTrack& track) const
{
    const auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return 0;

    const auto takesTree = folderTree.getChildWithName(kTakesListNode);
    return takesTree.isValid() ? takesTree.getNumChildren() : 0;
}

std::vector<ProjectController::TakeInfo> ProjectController::getTakes(const te::AudioTrack& track) const
{
    std::vector<TakeInfo> result;
    const auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return result;

    const auto takesTree = folderTree.getChildWithName(kTakesListNode);
    if (!takesTree.isValid())
        return result;

    result.reserve(static_cast<std::size_t>(takesTree.getNumChildren()));
    for (int i = 0; i < takesTree.getNumChildren(); ++i) {
        const auto node = takesTree.getChild(i);
        TakeInfo info;
        info.name = node.getProperty(kTakeNameProp).toString();
        info.audioFile = resolveTakeFilePath(node.getProperty(kTakeFileProp).toString());
        info.startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
        info.lengthBeats = static_cast<double>(node.getProperty(kLengthBeatsProp, 4.0));
        result.push_back(std::move(info));
    }

    return result;
}

std::vector<ProjectController::CompSegment> ProjectController::getCompSegments(const te::AudioTrack& track) const
{
    const auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return {};

    return readCompSegments(folderTree);
}

bool ProjectController::isTakeFolderExpanded(const te::AudioTrack& track) const
{
    const auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return false;

    return static_cast<bool>(folderTree.getProperty(kExpandedProp, false));
}

void ProjectController::setTakeFolderExpanded(te::AudioTrack& track, bool expanded)
{
    if (edit == nullptr)
        return;

    auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return;

    edit->getUndoManager().beginNewTransaction(expanded ? "Expand Take Folder" : "Collapse Take Folder");
    folderTree.setProperty(kExpandedProp, expanded, &edit->getUndoManager());
}

void ProjectController::syncTakeFolderPlayableClips(te::AudioTrack& track, double crossfadeSeconds)
{
    if (edit == nullptr)
        return;

    auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return;

    const auto takes = getTakes(track);
    const auto segments = readCompSegments(folderTree);

    bool hasValidAudioFiles = false;
    for (const auto& seg : segments) {
        if (seg.takeIndex >= 0 && seg.takeIndex < static_cast<int>(takes.size())) {
            if (takes[static_cast<std::size_t>(seg.takeIndex)].audioFile.existsAsFile()) {
                hasValidAudioFiles = true;
                break;
            }
        }
    }

    if (!hasValidAudioFiles)
        return;

    // Remove previously synced comp preview clips cleanly before rebuilding.
    juce::Array<te::Clip::Ptr> oldPreviewClips;
    for (auto* clip : track.getClips()) {
        if (clip != nullptr && static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false)))
            oldPreviewClips.add(te::Clip::Ptr(clip));
    }
    for (auto& oldClip : oldPreviewClips) {
        if (oldClip != nullptr)
            oldClip->removeFromParent();
    }

    const auto& ts = edit->tempoSequence;
    const double safeCrossfade = std::max(0.0, crossfadeSeconds);

    for (const auto& seg : segments) {
        if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(takes.size()))
            continue;

        const auto& take = takes[static_cast<std::size_t>(seg.takeIndex)];
        if (!take.audioFile.existsAsFile())
            continue;

        const auto segStartTime = ts.toTime(te::BeatPosition::fromBeats(seg.startBeat));
        const auto segEndTime = ts.toTime(te::BeatPosition::fromBeats(seg.endBeat));
        const auto segLen = segEndTime - segStartTime;
        if (segLen <= te::Clip::minimumLength)
            continue;

        const auto takeOriginTime = ts.toTime(te::BeatPosition::fromBeats(take.startBeat));
        const auto offset = std::max(te::TimeDuration::fromSeconds(0.0), segStartTime - takeOriginTime);

        const juce::String clipName = take.name.isNotEmpty()
                                          ? (take.name + " (Comp)")
                                          : ("Take " + juce::String(seg.takeIndex + 1) + " (Comp)");

        auto clip = track.insertWaveClip(
            clipName,
            take.audioFile,
            te::ClipPosition{ { segStartTime, segEndTime }, offset },
            false);

        if (clip != nullptr) {
            const double fadeLen = std::min(safeCrossfade, segLen.inSeconds() * 0.45);
            if (fadeLen > 0.0) {
                clip->setFadeIn(te::TimeDuration::fromSeconds(fadeLen));
                clip->setFadeOut(te::TimeDuration::fromSeconds(fadeLen));
                clip->setAutoCrossfade(true);
            }
            clip->state.setProperty(kTakeCompClipProp, true, &edit->getUndoManager());
        }
    }
}

void ProjectController::applyQuickSwipeComp(te::AudioTrack& track,
                                            int takeIndex,
                                            double startBeat,
                                            double endBeat)
{
    if (edit == nullptr)
        return;

    auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return;

    const auto takes = getTakes(track);
    if (takeIndex < 0 || takeIndex >= static_cast<int>(takes.size()))
        return;

    if (startBeat > endBeat)
        std::swap(startBeat, endBeat);

    const auto& targetTake = takes[static_cast<std::size_t>(takeIndex)];
    const double takeStart = targetTake.startBeat;
    const double takeEnd = targetTake.startBeat + targetTake.lengthBeats;

    const double swipeStart = std::max(startBeat, takeStart);
    const double swipeEnd = std::min(endBeat, takeEnd);
    if (swipeEnd - swipeStart <= kBeatEpsilon)
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Quick Swipe Comp");

    const auto existing = readCompSegments(folderTree);
    std::vector<CompSegment> updated;
    updated.reserve(existing.size() + 3);

    for (const auto& seg : existing) {
        if (seg.endBeat <= swipeStart + kBeatEpsilon || seg.startBeat >= swipeEnd - kBeatEpsilon) {
            updated.push_back(seg);
            continue;
        }
        if (seg.startBeat < swipeStart - kBeatEpsilon)
            updated.push_back({ seg.takeIndex, seg.startBeat, swipeStart });
        if (seg.endBeat > swipeEnd + kBeatEpsilon)
            updated.push_back({ seg.takeIndex, swipeEnd, seg.endBeat });
    }

    updated.push_back({ takeIndex, swipeStart, swipeEnd });

    std::sort(updated.begin(), updated.end(), [](const CompSegment& a, const CompSegment& b) {
        if (std::abs(a.startBeat - b.startBeat) > kBeatEpsilon)
            return a.startBeat < b.startBeat;
        return a.endBeat < b.endBeat;
    });

    // Coalesce contiguous segments referencing the same take.
    std::vector<CompSegment> coalesced;
    coalesced.reserve(updated.size());
    for (const auto& seg : updated) {
        if (seg.endBeat - seg.startBeat <= kBeatEpsilon)
            continue;

        if (!coalesced.empty()
            && coalesced.back().takeIndex == seg.takeIndex
            && std::abs(coalesced.back().endBeat - seg.startBeat) <= kBeatEpsilon) {
            coalesced.back().endBeat = std::max(coalesced.back().endBeat, seg.endBeat);
        } else {
            coalesced.push_back(seg);
        }
    }

    writeCompSegments(folderTree, coalesced, &um);
    syncTakeFolderPlayableClips(track, 0.010);
}

bool ProjectController::flattenTakeFolder(te::AudioTrack& track, double crossfadeSeconds)
{
    if (edit == nullptr)
        return false;

    auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return false;

    const auto takes = getTakes(track);
    const auto segments = readCompSegments(folderTree);
    if (takes.empty() || segments.empty())
        return false;

    const auto& ts = edit->tempoSequence;

    struct PlannedClip {
        juce::String name;
        juce::File file;
        te::TimePosition startTime;
        te::TimePosition endTime;
        te::TimeDuration offset;
    };

    std::vector<PlannedClip> planned;
    planned.reserve(segments.size());

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;

    for (const auto& seg : segments) {
        if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(takes.size()))
            continue;

        const auto& take = takes[static_cast<std::size_t>(seg.takeIndex)];
        if (!take.audioFile.existsAsFile())
            continue;

        const auto segStartTime = ts.toTime(te::BeatPosition::fromBeats(seg.startBeat));
        const auto segEndTime = ts.toTime(te::BeatPosition::fromBeats(seg.endBeat));
        if (segEndTime - segStartTime <= te::Clip::minimumLength)
            continue;

        const auto takeOriginTime = ts.toTime(te::BeatPosition::fromBeats(take.startBeat));
        const auto offset = std::max(te::TimeDuration::fromSeconds(0.0), segStartTime - takeOriginTime);
        const juce::String clipName = take.name.isNotEmpty()
                                          ? (take.name + " (Comp)")
                                          : ("Take " + juce::String(seg.takeIndex + 1) + " (Comp)");

        planned.push_back({ clipName, take.audioFile, segStartTime, segEndTime, offset });
        minBeat = std::min(minBeat, seg.startBeat);
        maxBeat = std::max(maxBeat, seg.endBeat);
    }

    // Never destroy existing clips if zero valid backing audio files exist!
    if (planned.empty())
        return false;

    const auto totalStart = ts.toTime(te::BeatPosition::fromBeats(minBeat));
    const auto totalEnd = ts.toTime(te::BeatPosition::fromBeats(maxBeat));
    if (totalEnd <= totalStart)
        return false;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Flatten Take Folder");

    // Snapshot pre-existing take-folder preview clips or clips contained within the comp range.
    const auto margin = te::TimeDuration::fromSeconds(kSplitEdgeMarginSec);
    juce::Array<te::Clip::Ptr> priorClips;
    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;
        const bool isPreview = static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false));
        const auto pos = clip->getPosition();
        const bool contained = pos.getStart() >= totalStart - margin && pos.getEnd() <= totalEnd + margin;
        if (isPreview || contained)
            priorClips.add(te::Clip::Ptr(clip));
    }

    // Build all flattened comp clips FIRST before deleting anything.
    const double safeCrossfade = std::max(0.0, crossfadeSeconds);
    juce::Array<te::WaveAudioClip::Ptr> createdClips;

    for (const auto& plan : planned) {
        auto clip = track.insertWaveClip(
            plan.name,
            plan.file,
            te::ClipPosition{ { plan.startTime, plan.endTime }, plan.offset },
            false);

        if (clip != nullptr) {
            const auto segLen = plan.endTime - plan.startTime;
            const double fadeLen = std::min(safeCrossfade, segLen.inSeconds() * 0.45);
            if (fadeLen > 0.0) {
                clip->setFadeIn(te::TimeDuration::fromSeconds(fadeLen));
                clip->setFadeOut(te::TimeDuration::fromSeconds(fadeLen));
                clip->setAutoCrossfade(true);
            }
            createdClips.add(clip);
        }
    }

    if (createdClips.isEmpty())
        return false;

    // Now safely remove the old preview/overlapping clips and the take folder tree.
    for (auto& oldClip : priorClips) {
        if (oldClip != nullptr)
            oldClip->removeFromParent();
    }

    track.state.removeChild(folderTree, &um);
    return true;
}

bool ProjectController::ingestRecordedClips(te::AudioTrack& track,
                                            const juce::Array<te::Clip*>& recordedClips,
                                            bool wasCycleRecording)
{
    if (edit == nullptr || isAuxBusTrack(track) || isMidiTrack(track))
        return false;

    juce::ignoreUnused(wasCycleRecording);

    struct PendingWaveTake {
        juce::File file;
        double startBeat = 0.0;
        double lengthBeats = 4.0;
    };

    std::vector<juce::File> seenFiles;
    for (const auto& existingTake : getTakes(track))
        seenFiles.push_back(existingTake.audioFile);

    auto hasSeenFile = [&](const juce::File& f) {
        return std::find(seenFiles.begin(), seenFiles.end(), f) != seenFiles.end();
    };

    std::vector<te::WaveAudioClip*> multiTakeClips;
    for (auto* clip : recordedClips) {
        if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
            if (waveClip->getClipTrack() == &track && waveClip->getTakes().size() > 1)
                multiTakeClips.push_back(waveClip);
        }
    }

    if (multiTakeClips.empty())
        return false;

    std::vector<PendingWaveTake> pending;
    for (auto* waveClip : multiTakeClips) {
        const auto takes = waveClip->getTakes();
        const auto pos = waveClip->getPosition();
        const double startBeat = std::max(0.0, edit->tempoSequence.toBeats(pos.getStart()).inBeats());
        const double endBeat = edit->tempoSequence.toBeats(pos.getEnd()).inBeats();
        const double lengthBeats = std::max(0.25, endBeat - startBeat);

        for (int i = 0; i < takes.size(); ++i) {
            const juce::File takeFile = te::SourceFileReference::findFileFromString(
                *edit, takes.getUnchecked(i).toString());
            if (takeFile.existsAsFile() && !hasSeenFile(takeFile)) {
                seenFiles.push_back(takeFile);
                pending.push_back({ takeFile, startBeat, lengthBeats });
            }
        }
    }

    auto& um = edit->getUndoManager();
    const int numNew = static_cast<int>(pending.size());
    if (numNew == 0) {
        um.beginNewTransaction("Clean Up Recorded Takes");
        for (auto* waveClip : multiTakeClips) {
            if (waveClip != nullptr)
                waveClip->removeFromParent();
        }
        return false;
    }

    um.beginNewTransaction("Record " + juce::String(numNew) + (numNew == 1 ? " Take" : " Takes"));

    auto folderTree = track.state.getOrCreateChildWithName(kTakeFolderNode, &um);
    if (!folderTree.hasProperty(kExpandedProp))
        folderTree.setProperty(kExpandedProp, false, &um);

    auto takesTree = folderTree.getOrCreateChildWithName(kTakesListNode, &um);
    const juce::File editFile = edit->editFileRetriever ? edit->editFileRetriever() : juce::File{};
    const juce::File baseDir = editFile != juce::File{} ? editFile.getParentDirectory() : juce::File{};

    int lastAddedIndex = -1;
    double lastStartBeat = 0.0;
    double lastLengthBeats = 4.0;
    for (const auto& entry : pending) {
        const int takeIdx = takesTree.getNumChildren();
        juce::ValueTree takeNode(kTakeItemNode);
        takeNode.setProperty(kTakeNameProp, "Take " + juce::String(takeIdx + 1), nullptr);
        takeNode.setProperty(kTakeFileProp, encodeTakeFilePath(entry.file, baseDir), nullptr);
        takeNode.setProperty(kStartBeatProp, entry.startBeat, nullptr);
        takeNode.setProperty(kLengthBeatsProp, entry.lengthBeats, nullptr);
        takesTree.addChild(takeNode, -1, &um);

        lastAddedIndex = takeIdx;
        lastStartBeat = entry.startBeat;
        lastLengthBeats = entry.lengthBeats;
    }

    if (lastAddedIndex >= 0) {
        const double swipeStart = lastStartBeat;
        const double swipeEnd = lastStartBeat + lastLengthBeats;
        const auto existing = readCompSegments(folderTree);
        std::vector<CompSegment> updated;
        updated.reserve(existing.size() + 3);
        for (const auto& seg : existing) {
            if (seg.endBeat <= swipeStart + kBeatEpsilon || seg.startBeat >= swipeEnd - kBeatEpsilon) {
                updated.push_back(seg);
                continue;
            }
            if (seg.startBeat < swipeStart - kBeatEpsilon)
                updated.push_back({ seg.takeIndex, seg.startBeat, swipeStart });
            if (seg.endBeat > swipeEnd + kBeatEpsilon)
                updated.push_back({ seg.takeIndex, swipeEnd, seg.endBeat });
        }
        updated.push_back({ lastAddedIndex, swipeStart, swipeEnd });
        std::sort(updated.begin(), updated.end(), [](const CompSegment& a, const CompSegment& b) {
            if (std::abs(a.startBeat - b.startBeat) > kBeatEpsilon)
                return a.startBeat < b.startBeat;
            return a.endBeat < b.endBeat;
        });
        writeCompSegments(folderTree, updated, &um);
    }

    for (auto* waveClip : multiTakeClips) {
        if (waveClip != nullptr)
            waveClip->removeFromParent();
    }

    syncTakeFolderPlayableClips(track, 0.010);
    return true;
}

void ProjectController::migrateLegacyTakeFolders(te::Edit& targetEdit)
{
    juce::ignoreUnused(targetEdit);
}

juce::String ProjectController::overlapModeToString(OverlapRecordingMode mode)
{
    switch (mode) {
        case OverlapRecordingMode::takeFolder: return "takeFolder";
        case OverlapRecordingMode::merge:      return "merge";
        case OverlapRecordingMode::replace:    return "replace";
        case OverlapRecordingMode::newTrack:   return "newTrack";
    }
    return "takeFolder";
}

std::optional<ProjectController::OverlapRecordingMode> ProjectController::overlapModeFromString(const juce::String& text)
{
    const auto trimmed = text.trim();
    if (trimmed == "takeFolder") return OverlapRecordingMode::takeFolder;
    if (trimmed == "merge")      return OverlapRecordingMode::merge;
    if (trimmed == "replace")    return OverlapRecordingMode::replace;
    if (trimmed == "newTrack")   return OverlapRecordingMode::newTrack;
    return std::nullopt;
}

ProjectController::OverlapRecordingMode ProjectController::getOverlapAudioMode() const
{
    return OverlapRecordingMode::takeFolder;
}

bool ProjectController::setOverlapAudioMode(OverlapRecordingMode mode)
{
    juce::ignoreUnused(mode);
    return false;
}

ProjectController::OverlapRecordingMode ProjectController::getOverlapMidiMode() const
{
    return OverlapRecordingMode::takeFolder;
}

bool ProjectController::setOverlapMidiMode(OverlapRecordingMode mode)
{
    juce::ignoreUnused(mode);
    return false;
}

std::vector<ProjectController::TakeFolderInfo> ProjectController::getTakeFolders(const te::AudioTrack& track) const
{
    juce::ignoreUnused(track);
    return {};
}

std::optional<ProjectController::TakeFolderInfo> ProjectController::getTakeFolder(const te::AudioTrack& track,
                                                                                  const juce::String& folderId) const
{
    juce::ignoreUnused(track, folderId);
    return std::nullopt;
}

juce::String ProjectController::findOverlappingTakeFolderId(const te::AudioTrack& track,
                                                            double startBeat,
                                                            double endBeat,
                                                            std::optional<TakeFolderKind> kindFilter) const
{
    juce::ignoreUnused(track, startBeat, endBeat, kindFilter);
    return {};
}

juce::String ProjectController::addTakeToRegionFolder(te::AudioTrack& track,
                                                      const juce::String& folderId,
                                                      const TakeInfo& take,
                                                      TakeFolderKind kind,
                                                      bool openTransaction,
                                                      bool activateAndSync)
{
    juce::ignoreUnused(track, folderId, take, kind, openTransaction, activateAndSync);
    return {};
}

bool ProjectController::isTakeFolderExpanded(const te::AudioTrack& track, const juce::String& folderId) const
{
    juce::ignoreUnused(track, folderId);
    return false;
}

void ProjectController::setTakeFolderExpanded(te::AudioTrack& track, const juce::String& folderId, bool expanded)
{
    juce::ignoreUnused(track, folderId, expanded);
}

void ProjectController::applyQuickSwipeComp(te::AudioTrack& track,
                                            const juce::String& folderId,
                                            int takeIndex,
                                            double startBeat,
                                            double endBeat,
                                            bool openTransaction)
{
    juce::ignoreUnused(track, folderId, takeIndex, startBeat, endBeat, openTransaction);
}

bool ProjectController::selectActiveTake(te::AudioTrack& track, const juce::String& folderId, int takeIndex)
{
    juce::ignoreUnused(track, folderId, takeIndex);
    return false;
}

bool ProjectController::selectAdjacentTake(te::AudioTrack& track, const juce::String& folderId, int delta)
{
    juce::ignoreUnused(track, folderId, delta);
    return false;
}

bool ProjectController::flattenTakeFolder(te::AudioTrack& track,
                                          const juce::String& folderId,
                                          double crossfadeSeconds)
{
    juce::ignoreUnused(track, folderId, crossfadeSeconds);
    return false;
}

juce::File ProjectController::resolveTakeFilePath(const juce::String& storedPath) const
{
    if (storedPath.isEmpty())
        return {};

    if (juce::File::isAbsolutePath(storedPath))
        return juce::File(storedPath);

    if (edit != nullptr && edit->editFileRetriever) {
        const juce::File editFile = edit->editFileRetriever();
        if (editFile != juce::File{})
            return editFile.getParentDirectory().getChildFile(storedPath);
    }

    return juce::File::getCurrentWorkingDirectory().getChildFile(storedPath);
}

juce::String ProjectController::encodeTakeFilePath(const juce::File& file, const juce::File& baseDir) const
{
    if (file == juce::File{})
        return {};

    if (baseDir != juce::File{} && file.isAChildOf(baseDir))
        return file.getRelativePathFrom(baseDir);

    return file.getFullPathName();
}

void ProjectController::writeCompSegments(juce::ValueTree& folderTree,
                                          const std::vector<CompSegment>& segments,
                                          juce::UndoManager* um) const
{
    auto compTree = folderTree.getOrCreateChildWithName(kCompListNode, um);
    compTree.removeAllChildren(um);

    for (const auto& seg : segments) {
        juce::ValueTree segNode(kCompSegmentNode);
        segNode.setProperty(kTakeIndexProp, seg.takeIndex, nullptr);
        segNode.setProperty(kStartBeatProp, seg.startBeat, nullptr);
        segNode.setProperty(kEndBeatProp, seg.endBeat, nullptr);
        compTree.addChild(segNode, -1, um);
    }
}

std::vector<ProjectController::CompSegment> ProjectController::readCompSegments(const juce::ValueTree& folderTree) const
{
    std::vector<CompSegment> result;
    const auto compTree = folderTree.getChildWithName(kCompListNode);
    if (!compTree.isValid())
        return result;

    result.reserve(static_cast<std::size_t>(compTree.getNumChildren()));
    for (int i = 0; i < compTree.getNumChildren(); ++i) {
        const auto node = compTree.getChild(i);
        CompSegment seg;
        seg.takeIndex = static_cast<int>(node.getProperty(kTakeIndexProp, 0));
        seg.startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
        seg.endBeat = static_cast<double>(node.getProperty(kEndBeatProp, 0.0));
        if (seg.endBeat > seg.startBeat + kBeatEpsilon)
            result.push_back(seg);
    }

    return result;
}

} // namespace kantus
