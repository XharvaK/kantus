#include "engine/ProjectController.h"
#include "engine/MarkerController.h"
#include "engine/MessageStallWatch.h"

#include "engine/PartFit.h"
#include "engine/PatchLibrary.h"
#include "engine/PerfUiCounters.h"

#include "engine/RecordController.h"
#include "engine/RenderThreading.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/TrimProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/CommentStore.h"
#include "engine/DrumMachineKitController.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPlugins.h"
#include "engine/LeadIns.h"
#include "engine/LegacyPlayerRegions.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/PluginHostManager.h"
#include "engine/LowLatencyMigration.h"
#include "engine/RegionController.h"
#include "engine/SessionSafety.h"
#include "engine/SongRepair.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"

#include <juce_events/juce_events.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <set>

namespace kantus {

const juce::Identifier ProjectController::kTrackKindProp { "kantusTrackKind" };
const juce::Identifier ProjectController::kMadeByMagentaProp { "kantusMadeByMagenta" };
/** The name a track got from its sound; the track follows its sound while it still has this name. */
static const juce::Identifier kNamedAfterSoundProp { "kantusNamedAfterSound" };
const juce::Identifier ProjectController::kFormatVersionProp { "kantusFormatVersion" };
const juce::Identifier ProjectController::kBusNumberProp { "kantusBusNumber" };
const juce::Identifier ProjectController::kTrackArmedProp { "kantusTrackArmed" };
const juce::Identifier ProjectController::kTrackMonitoringProp { "kantusTrackMonitoring" };
const juce::Identifier ProjectController::kTrackInputChannelProp { "kantusInputChannel" };
const juce::Identifier ProjectController::kTrackInputStereoProp { "kantusInputStereo" };
const juce::Identifier ProjectController::kTakeFoldersNode { "KANTUS_TAKE_FOLDERS" };
const juce::Identifier ProjectController::kTakeFolderNode { "KANTUS_TAKE_FOLDER" };
const juce::Identifier ProjectController::kFolderIdProp { "id" };
const juce::Identifier ProjectController::kFolderKindProp { "kind" };
const juce::Identifier ProjectController::kActiveTakeProp { "activeTakeIndex" };
const juce::Identifier ProjectController::kTakesListNode { "TAKES" };
const juce::Identifier ProjectController::kAliasGroupProp { "kantusAliasGroupId" };
const juce::Identifier ProjectController::kTakeItemNode { "TAKE" };
const juce::Identifier ProjectController::kCompListNode { "COMP_SEGMENTS" };
const juce::Identifier ProjectController::kCompSegmentNode { "SEGMENT" };
const juce::Identifier ProjectController::kExpandedProp { "expanded" };
const juce::Identifier ProjectController::kTakeNameProp { "name" };
const juce::Identifier ProjectController::kTakeFileProp { "file" };
const juce::Identifier ProjectController::kMidiNoteCountProp { "midiNoteCount" };
const juce::Identifier ProjectController::kTakeMetadataProp { "metadata" };
const juce::Identifier ProjectController::kTakeOffsetProp { "sourceOffset" };
const juce::Identifier ProjectController::kTakeGainProp { "gainDb" };
const juce::Identifier ProjectController::kStartBeatProp { "startBeat" };
const juce::Identifier ProjectController::kLengthBeatsProp { "lengthBeats" };
const juce::Identifier ProjectController::kEndBeatProp { "endBeat" };
const juce::Identifier ProjectController::kTakeIndexProp { "takeIndex" };
const juce::Identifier ProjectController::kTakeCompClipProp { "kantusTakeCompClip" };
const juce::Identifier ProjectController::kTakeFolderIdProp { "kantusTakeFolderId" };
const juce::Identifier ProjectController::kRecordSettingsNode { "kantusRecordSettings" };
const juce::Identifier kDimSoloProp { "kantusDimSoloEnabled" };
const juce::Identifier kDimSoloDbProp { "kantusDimSoloDb" };
const juce::Identifier kDimSoloTrackSoloProp { "kantusDimSoloSoloed" };const juce::Identifier ProjectController::kOverlapAudioProp { "overlapAudio" };
const juce::Identifier ProjectController::kOverlapMidiProp { "overlapMidi" };

namespace {

const juce::Identifier kLegacyRecordSettingsNode { "KANTUS_RECORD_SETTINGS" };
constexpr const char* kMusicalTypingDeviceName = "Musical Typing";

bool isMusicalTypingDevice(const te::InputDevice& device)
{
    return device.getDeviceType() == te::InputDevice::virtualMidiDevice
           && device.getName() == kMusicalTypingDeviceName;
}
constexpr double kBeatEpsilon = 1.0e-4;
constexpr double kSplitEdgeMarginSec = 1.0e-3;
constexpr double kDefaultFallbackSampleRate = 48000.0;
constexpr int kDefaultFallbackBlockSize = 512;
constexpr int kDefaultExportBitDepth = 24;
constexpr double kDefaultBounceFallbackBeats = 16.0;
constexpr int kMaxAuxBusCount = 32;

/** Sibling temp path ending in .wav so Tracktion's renderer recognises the format. */
juce::File makeExportTempWav(const juce::File& target, const juce::String& tag)
{
    static std::atomic<int> counter { 0 };
    const int index = counter.fetch_add(1, std::memory_order_relaxed);
    return target.getSiblingFile(target.getFileNameWithoutExtension() + "."
                                 + tag + "-" + juce::String(index) + ".wav");
}

juce::ValueTree findStateNodeById(juce::ValueTree node, te::EditItemID id)
{
    if (! node.isValid())
        return {};

    if (te::EditItemID::fromID(node) == id)
        return node;

    for (int i = 0; i < node.getNumChildren(); ++i) {
        if (auto found = findStateNodeById(node.getChild(i), id); found.isValid())
            return found;
    }

    return {};
}

/** A kit pad, kit folder, or MIDI summing stack takes its live MIDI and recordings on the conductor. */
te::AudioTrack& resolveLiveMidiTarget(te::AudioTrack& track)
{
    if (auto* conductor = DrumMachineKitController::resolveDrummerTarget(track))
        return *conductor;

    if (auto* stack = TrackStacks::findMidiSummingStackForTrack(track))
        if (auto* conductor = TrackStacks::findConductor(*stack))
            return *conductor;

    return track;
}

/** The conductor's mute and solo act on the kit/stack folder, which the engine applies to every
    child track. Soloing or muting a child track still acts on that track alone. */
te::Track& resolveKitMainTrack(te::Track& track)
{
    if (auto* kit = DrumMachineKitController::findKitForTrack(track))
        if (DrumMachineKitController::findConductor(*kit) == &track)
            return *kit;

    if (auto* stack = TrackStacks::findMidiSummingStackForTrack(track))
        if (TrackStacks::findConductor(*stack) == &track)
            return *stack;

    return track;
}

class ScopedRuntimeBypassGuard {
public:
    explicit ScopedRuntimeBypassGuard(const std::function<void()>& resumeFn)
        : resume(resumeFn)
    {
    }

    ~ScopedRuntimeBypassGuard()
    {
        if (resume)
            resume();
    }

private:
    std::function<void()> resume;
};

/** Removes one time range from a clip, splitting it when the range sits inside. */
void trimClipAwayRange(te::ClipTrack& track, te::Clip& clip, te::TimeRange range)
{
    const auto pos = clip.getPosition();
    if (!pos.time.intersects(range))
        return;

    if (range.getStart() <= pos.getStart() && range.getEnd() >= pos.getEnd()) {
        clip.removeFromParent();
        return;
    }

    if (range.getStart() <= pos.getStart()) {
        clip.setStart(range.getEnd(), true, false);
        return;
    }

    if (range.getEnd() >= pos.getEnd()) {
        clip.setEnd(range.getStart(), true);
        return;
    }

    if (auto* right = track.splitClip(clip, range.getStart())) {
        if (track.splitClip(*right, range.getEnd()) != nullptr)
            right->removeFromParent();
    }
}

void syncParamFromCachedValue(const te::AutomatableParameter::Ptr& param,
                              juce::CachedValue<float>& cached)
{
    if (param == nullptr)
        return;

    cached.forceUpdateOfCachedValue();
    const float target = cached.get();
    param->detachFromCurrentValue();
    param->setParameter(target, juce::dontSendNotification);
    param->attachToCurrentValue(cached);
}

void copyClipNotes(const te::MidiClip& source, te::MidiClip& target, juce::UndoManager* um)
{
    std::vector<MidiBatchNote> batchNotes;
    const auto& srcNotes = source.getSequence().getNotes();
    batchNotes.reserve(static_cast<std::size_t>(srcNotes.size()));

    for (auto* note : srcNotes) {
        if (note == nullptr)
            continue;
        MidiBatchNote bn;
        bn.pitch = note->getNoteNumber();
        bn.startBeat = note->getStartBeat().inBeats();
        bn.lengthBeats = note->getLengthBeats().inBeats();
        bn.velocity = note->getVelocity();
        bn.colour = note->getColour();
        bn.muted = note->isMute();
        batchNotes.push_back(bn);
    }

    MidiBatchWriteOptions opts;
    opts.replaceNotes = true;
    opts.replaceControllers = false;
    opts.keepSysex = true;
    writeMidiBatchToClip(target, batchNotes, {}, opts, um);
}


int countMidiNotesInTree(const juce::ValueTree& seqTree)
{    if (!seqTree.isValid())
        return 0;

    int count = 0;
    for (int i = 0; i < seqTree.getNumChildren(); ++i) {
        if (seqTree.getChild(i).hasType(te::IDs::NOTE))
            ++count;
    }
    return count;
}

/** Controllers from a beat on: those before it leave the latest value of each type there, so a held
    pedal or a bend goes on. */
class ControllersFrom
{
public:
    void add(double beat, const te::MidiControllerEvent& event)
    {
        MidiBatchController out;
        out.beat = std::max(0.0, beat);
        out.type = event.getType();
        out.value = event.getControllerValue();
        out.metadata = event.getMetadata();
        out.hasMetadata = true;
        if (beat < -kBeatEpsilon)
            before[{ out.type, out.metadata }] = out;
        else
            events.push_back(out);
    }

    std::vector<MidiBatchController> take()
    {
        for (const auto& [type, event] : before)
            if (std::none_of(events.begin(), events.end(), [&](const MidiBatchController& other) {
                    return other.beat <= kBeatEpsilon && other.type == type.first && other.metadata == type.second;
                }))
                events.push_back(event);
        std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) { return a.beat < b.beat; });
        return std::move(events);
    }

private:
    std::map<std::pair<int, int>, MidiBatchController> before;
    std::vector<MidiBatchController> events;
};

void copyMidiSegmentIntoList(const te::MidiList& srcList,
                             double takeStartBeat,
                             double segStartBeat,
                             double segEndBeat,
                             te::MidiList& dstList,
                             juce::UndoManager* um,
                             bool replaceExisting = true)
{
    const double segLen = segEndBeat - segStartBeat;
    if (segLen <= kBeatEpsilon)
        return;

    const double beatOffset = takeStartBeat - segStartBeat;
    if (replaceExisting && std::abs(beatOffset) <= kBeatEpsilon && srcList.getNumNotes() > 0) {
        bool allInside = true;
        for (auto* note : srcList.getNotes()) {
            const double start = note->getStartBeat().inBeats();
            const double end = note->getEndBeat().inBeats();
            if (start < -kBeatEpsilon || end > segLen + kBeatEpsilon) {
                allInside = false;
                break;
            }
        }
        if (allInside) {
            dstList.copyFrom(srcList, um);
            return;
        }
    }

    if (replaceExisting)
        dstList.setMidiChannel(srcList.getMidiChannel());

    std::vector<MidiBatchNote> batchNotes;
    ControllersFrom controllers;
    batchNotes.reserve(static_cast<std::size_t>(srcList.getNumNotes()));

    for (auto* note : srcList.getNotes()) {
        if (note == nullptr)
            continue;
        const double relStart = note->getStartBeat().inBeats() + beatOffset;
        if (relStart < -kBeatEpsilon || relStart >= segLen - kBeatEpsilon)
            continue;

        const double clampedStart = std::max(0.0, relStart);
        const double rawLen = note->getLengthBeats().inBeats();
        const double clampedLen = std::max(0.01, std::min(rawLen, segLen - clampedStart));

        MidiBatchNote bn;
        bn.pitch = note->getNoteNumber();
        bn.startBeat = clampedStart;
        bn.lengthBeats = clampedLen;
        bn.velocity = note->getVelocity();
        bn.colour = note->getColour();
        bn.muted = note->isMute();
        batchNotes.push_back(bn);
    }

    for (auto* cc : srcList.getControllerEvents()) {
        if (cc == nullptr)
            continue;
        const double relBeat = cc->getBeatPosition().inBeats() + beatOffset;
        if (relBeat < segLen - kBeatEpsilon)
            controllers.add(relBeat, *cc);
    }

    MidiBatchWriteOptions opts;
    opts.replaceNotes = false;
    opts.replaceControllers = false;
    opts.keepSysex = true;
    writeMidiBatchToList(dstList, batchNotes, controllers.take(), opts, um);
}

/** A region's notes and controllers as they play, beat 0 being its start: loops unrolled, and the
    trim, the quantise and the region's own settings applied. */
juce::ValueTree playedSequence(te::MidiClip& clip)
{
    const auto info = RegionController::read(clip);
    const double origin = clip.getContentStartBeat().inBeats() - clip.getStartBeat().inBeats();
    if (! clip.isLooping() && std::abs(origin) <= kBeatEpsilon && info.transposeSemitones == 0
        && info.velocityOffset == 0 && info.delayTicks == 0 && info.quantize == "Off")
        return clip.getSequence().state.createCopy();

    const double length = clip.getLengthInBeats().inBeats();
    const double delay = info.delayTicks / 960.0;
    auto& source = clip.getSequenceLooped();
    std::vector<MidiBatchNote> notes;
    ControllersFrom controllers;

    for (auto* note : source.getNotes()) {
        // As it plays: a note that reaches into the region starts with it, and one ends with it.
        const double start = note->getPlaybackBeats(te::MidiNote::startEdge, clip, nullptr).inBeats() + delay;
        const double end = std::min(length, start + note->getLengthBeats().inBeats());
        if (end <= kBeatEpsilon || start >= length - kBeatEpsilon)
            continue;

        MidiBatchNote out;
        out.pitch = juce::jlimit(0, 127, note->getNoteNumber() + juce::roundToInt(info.transposeSemitones));
        out.startBeat = std::max(0.0, start);
        out.lengthBeats = std::max(0.01, end - out.startBeat);
        out.velocity = juce::jlimit(1, 127, note->getVelocity() + info.velocityOffset);
        out.colour = note->getColour();
        out.muted = note->isMute();
        notes.push_back(out);
    }

    for (auto* event : source.getControllerEvents()) {
        const double beat = event->getBeatPosition().inBeats() + origin + delay;
        if (beat < length - kBeatEpsilon)
            controllers.add(beat, *event);
    }

    te::MidiList list(te::MidiList::createMidiList(), nullptr);
    list.setMidiChannel(source.getMidiChannel());
    MidiBatchWriteOptions options;
    options.replaceControllers = true;
    writeMidiBatchToList(list, notes, controllers.take(), options, nullptr);
    return list.state.createCopy();
}

/** A take plays a file from a point on, at a level: no loop, no stretch, no other pitch. */
bool canBeTake(const te::WaveAudioClip& clip)
{
    return ! clip.isLooping() && ! clip.getAutoTempo() && ! clip.getAutoPitch() && ! clip.getWarpTime()
           && ! clip.getIsReversed() && std::abs(clip.getSpeedRatio() - 1.0) < 1.0e-6
           && std::abs(clip.getPitchChange()) < 1.0e-4f && clip.getOriginalFile().existsAsFile();
}

std::vector<ProjectController::CompSegment> spliceAndCoalesceCompSegments(
    const std::vector<ProjectController::CompSegment>& existing,
    int takeIndex,
    double swipeStart,
    double swipeEnd)
{
    std::vector<ProjectController::CompSegment> updated;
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

    std::sort(updated.begin(), updated.end(), [](const ProjectController::CompSegment& a,
                                                 const ProjectController::CompSegment& b) {
        if (std::abs(a.startBeat - b.startBeat) > kBeatEpsilon)
            return a.startBeat < b.startBeat;
        return a.endBeat < b.endBeat;
    });

    std::vector<ProjectController::CompSegment> coalesced;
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

    return coalesced;
}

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

    if (SessionSafety::copyFileAtomically(sourceFile, candidate))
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

    clip->state.setProperty("kantusStarterDemo", true, nullptr);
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

//==============================================================================
// Hardware inputs. Tracktion splits the interface's input channels into wave input devices
// (one per mono channel or stereo pair) and keeps a track's binding in the Edit under that
// device's ID. When the layout changes, the old device's binding is deleted. Kantus therefore
// stores each track's chosen input on the track and binds it again after every rebuild.

te::WaveInputDevice* waveDeviceOf(te::InputDeviceInstance* instance)
{
    if (instance == nullptr || instance->getInputDevice().getDeviceType() != te::InputDevice::waveDevice)
        return nullptr;
    return dynamic_cast<te::WaveInputDevice*>(&instance->getInputDevice());
}

int firstHardwareChannelOf(const te::WaveInputDevice& device)
{
    int first = -1;
    for (const auto& channel : device.getChannels())
        if (channel.indexInDevice >= 0 && (first < 0 || channel.indexInDevice < first))
            first = channel.indexInDevice;
    return first;
}

bool waveDeviceCoversChannel(const te::WaveInputDevice& device, int hardwareChannel)
{
    for (const auto& channel : device.getChannels())
        if (channel.indexInDevice == hardwareChannel)
            return true;
    return false;
}

bool waveDeviceMatches(const te::WaveInputDevice& device, int firstChannel, bool stereo)
{
    return firstChannel >= 0
           && firstHardwareChannelOf(device) == firstChannel
           && device.getChannels().getNumChannels() == (stereo ? 2 : 1);
}

int destinationCountFor(const te::InputDeviceInstance& instance, te::EditItemID trackId)
{
    int count = 0;
    for (auto* destination : instance.destinations)
        if (destination != nullptr && destination->targetID == trackId)
            ++count;
    return count;
}

} // namespace

ProjectController::ProjectController(te::Engine& engineRef, te::Edit& editRef)
    : engine(&engineRef), edit(&editRef)
{
    attachEditRevisionListener();
}

ProjectController::~ProjectController()
{
    detachEditRevisionListener();
    exportAliveToken->store(false, std::memory_order_release);
    cancelAndWaitForExport();
}

void ProjectController::setEdit(te::Edit& newEdit)
{
    detachEditRevisionListener();

    // The take folder cache is keyed by raw item id, and a reloaded project can reuse the
    // ids of the previous Edit, so the cached folders must go with it (plan 22 item 2H-B06).
    takeFolderCache.clear();
    ++editStateRevision;
    takeFolderCacheRevision = editStateRevision;

    keyboardTrack = {};
    followedMidiTrack = {};
    followedMidiTrackAddedByFollow = false;
    followedMidiMonitorSuppressed = false;
    edit = &newEdit;
    attachEditRevisionListener();
}

class ProjectController::EditRevisionListener final : public juce::ValueTree::Listener
{
public:
    explicit EditRevisionListener(std::uint64_t& revisionRef) : revision(revisionRef) {}

    void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&) override { ++revision; }
    void valueTreeChildAdded(juce::ValueTree&, juce::ValueTree&) override { ++revision; }
    void valueTreeChildRemoved(juce::ValueTree&, juce::ValueTree&, int) override { ++revision; }
    void valueTreeChildOrderChanged(juce::ValueTree&, int, int) override { ++revision; }
    void valueTreeParentChanged(juce::ValueTree&) override { ++revision; }
    void valueTreeRedirected(juce::ValueTree&) override { ++revision; }

private:
    std::uint64_t& revision;
};

void ProjectController::attachEditRevisionListener()
{
    if (edit == nullptr || editRevisionListener != nullptr)
        return;

    editRevisionListener = std::make_unique<EditRevisionListener>(editStateRevision);
    listenedEditState = edit->state;
    listenedEditState.addListener(editRevisionListener.get());
    leadInWatcher = std::make_unique<LeadInWatcher>(*edit);
}

void ProjectController::detachEditRevisionListener()
{
    leadInWatcher.reset();
    if (editRevisionListener != nullptr)
        listenedEditState.removeListener(editRevisionListener.get());

    listenedEditState = {};
    editRevisionListener.reset();
}

te::AudioTrack* ProjectController::addAudioTrack(const juce::String& name)
{
    if (edit == nullptr)
        return nullptr;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "New Audio Track");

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
    undo::beginTransaction(*edit, "New Instrument Track");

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
    undo::beginTransaction(*edit, "New Bus");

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

    return TrackStacks::createStack(*edit, tracks,
                                    summing ? TrackStacks::Kind::audioSumming
                                            : TrackStacks::Kind::folder,
                                    name);
}

std::vector<te::Track*> ProjectController::getMixableTracks() const
{
    if (edit == nullptr)
        return {};

    return TrackStacks::getMixableTracks(*edit);
}

te::Track* ProjectController::findAnyTrackById(const juce::String& trackId) const
{
    if (edit == nullptr)
        return nullptr;

    return TrackStacks::findAnyTrackById(*edit, trackId);
}

void ProjectController::setStackVolumeNormalized(te::FolderTrack& stack, float normalized)
{
    if (edit == nullptr)
        return;

    const float clamped = juce::jlimit(0.0f, 1.0f, normalized);

    if (auto* volume = stack.getVolumePlugin()) {
        volume->state.setProperty(te::IDs::volume, clamped, &edit->getUndoManager());
        syncParamFromCachedValue(volume->volParam, volume->volume);
        return;
    }

    if (auto* vca = stack.getVCAPlugin()) {
        vca->state.setProperty(te::IDs::volume, clamped, &edit->getUndoManager());
        syncParamFromCachedValue(vca->volParam, vca->volumeValue);
    }
}

float ProjectController::getStackVolumeNormalized(const te::FolderTrack& stack) const
{
    if (auto* volume = const_cast<te::FolderTrack&>(stack).getVolumePlugin())
        return volume->getSliderPos();

    if (auto* vca = const_cast<te::FolderTrack&>(stack).getVCAPlugin())
        return vca->getSliderPos();

    return te::decibelsToVolumeFaderPosition(0.0f);
}


te::AudioTrack* ProjectController::duplicateTrack(te::AudioTrack& track, bool copyClips,
                                                   const juce::String& label)
{
    if (edit == nullptr || !te::containsTrack(*edit, track))
        return nullptr;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, label);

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
        if (dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr || komites::isListenerPlugin(plugin))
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

    PatchLibrary::copySoundOnTrack(track, *newTrack);

    // A duplicated kit pad listens to its own kit's conductor, not the original's.
    if (DrumMachineKitController::isPadTrack(track))
        if (auto* kit = DrumMachineKitController::findKitForTrack(track))
            if (auto* conductor = DrumMachineKitController::findConductor(*kit))
                DrumMachineKitController::assignPadInput(*newTrack, *conductor, &um);

    newTrack->state.setProperty(te::IDs::mute, track.isMuted(false), &um);
    newTrack->state.setProperty(te::IDs::solo, track.isSolo(false), &um);

    // Where it goes, what it listens to and how it looks are part of the track too.
    if (auto* there = track.getOutput().getDestinationTrack())
        newTrack->getOutput().setOutputToTrack(there);
    else if (track.getOutput().outputsToNone())
        newTrack->getOutput().setOutputToNone();
    else if (const auto device = track.getOutput().getOutputDeviceID(); device.isNotEmpty() && ! track.getOutput().usesDefaultAudioOut())
        newTrack->getOutput().setOutputToDeviceID(device);

    for (const auto& property : { kTrackInputChannelProp, kTrackInputStereoProp, juce::Identifier("kantusTrackColour"),
                                  juce::Identifier("kantusTrackPower"), juce::Identifier("kantusAutomationMode") })
        if (track.state.hasProperty(property))
            newTrack->state.setProperty(property, track.state.getProperty(property), &um);

    komites::KomitesController::copyPlayer(track, *newTrack, &um);

    if (newTrack->state.hasProperty(kTrackInputChannelProp))
        applyTrackInput(*newTrack, &um);

    if (copyClips) {
        // What plays a take belongs to its folder, which makes its own.
        for (auto* clip : track.getClips())
            if (clip != nullptr && ! isTakeCompClip(*clip))
                te::insertClipCopy(*newTrack, te::ClipCopy::fromClip(*clip).withNewItemID(*edit));
        for (const auto& folder : getTakeFolders(track))
            copyTakeFolder(track, folder.id, 0.0, 0.0, std::numeric_limits<double>::infinity(), newTrack.get());

        AutomationController automation(*edit);
        const auto from = AutomationController::collectParameters(track), to = AutomationController::collectParameters(*newTrack);
        for (const auto& source : from)
            if (source.parameter != nullptr && (source.isVolume || source.isPan) && source.parameter->getCurve().getNumPoints() > 0)
                for (const auto& copy : to)
                    if (copy.parameter != nullptr && copy.isVolume == source.isVolume && copy.isPan == source.isPan)
                        automation.setPoints(*copy.parameter, automation.getPoints(*source.parameter));
    }

    // Where the automation is switched off, the copied curves are silent too.
    AutomationController(*edit).refreshAllBypass();
    return newTrack.get();
}

bool ProjectController::isBeingRecorded(te::Track& track) const
{
    if (edit == nullptr || ! edit->getTransport().isRecording())
        return false;

    auto tracks = track.getAllSubTracks(true);
    tracks.add(&track);
    if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track))
        tracks.add(&resolveLiveMidiTarget(*audioTrack)); // a pad is recorded on its kit's track

    for (auto* instance : edit->getAllInputDevices())
        for (auto* each : tracks)
            if (instance != nullptr && each != nullptr && instance->isRecording(each->itemID))
                return true;

    return false;
}

bool ProjectController::waitsForRecording(te::Track& track) const
{
    if (! isBeingRecorded(track))
        return false;

    if (onWaitsForRecording)
        onWaitsForRecording();
    return true;
}

bool ProjectController::movePlayhead(te::TimePosition position)
{
    if (edit == nullptr)
        return false;

    if (edit->getTransport().isRecording()) {
        if (onWaitsForRecording)
            onWaitsForRecording();
        return false;
    }

    edit->getTransport().setPosition(position);
    return true;
}

bool ProjectController::movePlayheadToBeat(double beat)
{
    return edit != nullptr
           && movePlayhead(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, beat))));
}

bool ProjectController::deleteTrack(te::Track& track)
{
    if (edit == nullptr)
        return false;

    if (!te::containsTrack(*edit, track) || te::TrackList::isFixedTrack(track.state) || waitsForRecording(track))
        return false;

    std::vector<te::Track*> dyingTracks { &track };
    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track)) {
        for (auto* child : folder->getAllSubTracks(true))
            if (child != nullptr)
                dyingTracks.push_back(child);
    }

    undo::beginTransaction(*edit, "Delete Track");
    auto* um = &edit->getUndoManager();

    // Disable monitoring and clear saved track-MIDI routing inside the transaction so undo
    // restores stack conductor-to-child MIDI routes as well as sidechain key references.
    for (auto* dying : dyingTracks) {
        if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(dying)) {
            for (auto* instance : edit->getAllInputDevices()) {
                if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0)) {
                    instance->setRecordingEnabled(audioTrack->itemID, false);
                    instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
                }
            }
        }

        if (auto devices = edit->state.getChildWithName(te::IDs::INPUTDEVICES); devices.isValid()) {
            for (int i = devices.getNumChildren(); --i >= 0;) {
                auto deviceState = devices.getChild(i);

                if (deviceState.hasProperty(te::IDs::sourceTrack)
                    && te::EditItemID::fromVar(deviceState[te::IDs::sourceTrack]) == dying->itemID) {
                    devices.removeChild(i, um);
                    continue;
                }

                for (int j = deviceState.getNumChildren(); --j >= 0;)
                    if (deviceState.getChild(j).hasType(te::IDs::INPUTDEVICEDESTINATION)
                        && te::EditItemID::fromVar(deviceState.getChild(j)[te::IDs::targetID])
                               == dying->itemID)
                        deviceState.removeChild(j, um);
            }
        }

        PluginHostManager::cleanupSidechainForDeletedTrack(*edit, dying->itemID);
    }

    auto& transport = edit->getTransport();
    const bool soundWasReady = transport.isPlayContextActive();
    edit->deleteTrack(&track);

    // The lead track of a stack or a kit takes the playback graph with it, and without one the
    // other tracks' live inputs are silent and look switched off.
    if (soundWasReady && ! transport.isPlayContextActive())
        transport.ensureContextAllocated();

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

    undo::beginTransaction(*edit, "Rename Track");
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

void ProjectController::resetToEmptyProject(PluginHostManager& host, FirstTracks firstTracks)
{
    if (edit == nullptr)
        return;

    keyboardTrack = {};
    followedMidiTrack = {};
    followedMidiTrackAddedByFollow = false;
    followedMidiMonitorSuppressed = false;
    edit->getTransport().stop(false, false);

    // Ensure all live input monitoring is safely turned off before resetting.
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr)
            instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
    }
    edit->playInStopEnabled = false;
    edit->clickTrackEnabled = true;
    edit->clickTrackRecordingOnly = true;
    edit->setCountInMode(te::Edit::CountIn::oneBar);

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

    // A new project keeps one tempo and one meter and no markers: nothing of the previous
    // song's tempo map or arrangement sections carries over.
    for (int i = edit->tempoSequence.getNumTempos() - 1; i >= 1; --i)
        edit->tempoSequence.removeTempo(i, false);
    for (int i = edit->tempoSequence.getNumTimeSigs() - 1; i >= 1; --i)
        edit->tempoSequence.removeTimeSig(i);
    for (const auto& marker : MarkerController::getMarkers(*edit))
        MarkerController::remove(*edit, marker.markerId);

    // The chords would steer the players of the new song, so they go too, and so does what
    // was kept about the old mix.
    if (auto* chordTrack = edit->getChordTrack()) {
        const auto chords = chordTrack->getClips();
        for (int i = chords.size() - 1; i >= 0; --i)
            chords.getUnchecked(i)->removeFromParent();
    }
    for (const auto* node : { "KANTUS_MIX_SNAPSHOTS", "KANTUS_PUNCH_SETTINGS" })
        edit->state.removeChild(edit->state.getChildWithName(node), nullptr);
    for (const auto& property : { juce::Identifier("kantusActiveMixSnapshot"), kDimSoloProp, kDimSoloDbProp })
        edit->state.removeProperty(property, nullptr);
    if (auto masterVolume = edit->getMasterVolumePlugin())
        for (auto* parameter : masterVolume->getAutomatableParameters())
            parameter->getCurve().clear(nullptr);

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

    if (firstTracks == FirstTracks::audioAndMidi)
        edit->ensureNumberOfAudioTracks(2);
    const auto audioTracks = te::getAudioTracks(*edit);

    if (audioTracks.size() >= 1) {
        if (auto* vocalTrack = audioTracks.getUnchecked(0)) {
            vocalTrack->setName("Vocals");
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
            midiTrack->setName("Electric Piano");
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
                PluginHostManager::tagSafetyLimiter(*dyn);
            }
        }
    }

    undo::clearHistory(*edit);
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

    undo::clearHistory(*edit);
}

te::InputDeviceInstance* ProjectController::findPreferredInputDeviceForTrack(const te::AudioTrack& track) const
{
    if (edit == nullptr || isAuxBusTrack(track))
        return nullptr;

    const bool wantMidi = isMidiTrack(track);
    if (wantMidi && preferredMidiInputForTestName.isNotEmpty()) {
        for (auto* instance : edit->getAllInputDevices())
            if (instance != nullptr && instance->getInputDevice().getName() == preferredMidiInputForTestName)
                return instance;
        return nullptr;
    }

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
    if (edit == nullptr || isAuxBusTrack(track) || komites::KomitesController::isPlayerTrack(track))
        return nullptr;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && ! isMusicalTypingDevice(instance->getInputDevice())
            && te::isOnTargetTrack(*instance, track, 0))
            return instance;
    }

    if (! isMidiTrack(track)) {
        // An audio track with no input gets Input 1, mono, like a new audio track in Logic.
        // Binding never takes the input away from another track (two tracks can share one).
        if (getTrackInput(track).isNone()) {
            track.state.setProperty(kTrackInputChannelProp, 0, &edit->getUndoManager());
            track.state.setProperty(kTrackInputStereoProp, false, &edit->getUndoManager());
        }
        requestInputLayout(getTrackInput(track));
        return applyTrackInput(track, &edit->getUndoManager());
    }

    if (auto* preferred = findPreferredInputDeviceForTrack(track)) {
        [[maybe_unused]] auto res = preferred->setTarget(track.itemID, true, &edit->getUndoManager(), 0);
        return preferred;
    }

    return nullptr;
}

bool ProjectController::hasLiveInputsFor(const te::AudioTrack& track) const
{
    if (edit == nullptr)
        return false;

    const bool wantMidi = isMidiTrack(track);
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance == nullptr)
            continue;
        const auto type = instance->getInputDevice().getDeviceType();
        if (wantMidi ? type == te::InputDevice::physicalMidiDevice : type == te::InputDevice::waveDevice)
            return true;
    }
    return false;
}

bool ProjectController::isTrackArmed(const te::AudioTrack& track) const
{
    if (edit == nullptr || isAuxBusTrack(track))
        return false;

    if (komites::KomitesController::isPlayerTrack(track))
        return static_cast<bool>(track.state.getProperty(kTrackArmedProp));

    // A kit records into its conductor, whichever kit track the UI asks about.
    const te::AudioTrack& target = resolveLiveMidiTarget(const_cast<te::AudioTrack&>(track));
    const bool resolvesToConductor = &target != &track;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && ! isMusicalTypingDevice(instance->getInputDevice())
            && te::isOnTargetTrack(*instance, target, 0))
            return instance->isRecordingEnabled(target.itemID);
    }

    // With live inputs of the track's kind, R tells the truth: no input bound means not armed,
    // whatever the stored property says (a stale property is what made Record refuse with
    // "Recording is only possible when at least one active input device is assigned").
    if (hasLiveInputsFor(target))
        return false;

    // Headless sessions have no input device instance, so the requested arm
    // state is kept on the track for agents and self-tests to read back.
    if (resolvesToConductor)
        return static_cast<bool>(target.state.getProperty(kTrackArmedProp))
               || static_cast<bool>(track.state.getProperty(kTrackArmedProp));

    return static_cast<bool>(track.state.getProperty(kTrackArmedProp));
}

void ProjectController::ensureLiveInputContext()
{
    if (edit == nullptr || ! liveHardwareOpen)
        return;

    auto& transport = edit->getTransport();
    if (! transport.isPlayContextActive())
        transport.ensureContextAllocated();
}

void ProjectController::applyWaveMonitorMode(te::InputDeviceInstance& instance)
{
    if (edit == nullptr || waveDeviceOf(&instance) == nullptr)
        return;

    bool explicitOn = false;
    for (auto* destination : instance.destinations) {
        if (destination == nullptr)
            continue;
        if (auto* bound = te::findAudioTrackForID(*edit, destination->targetID);
            bound != nullptr && static_cast<bool>(bound->state.getProperty(kTrackMonitoringProp, false))) {
            explicitOn = true;
            break;
        }
    }

    const auto mode = explicitOn ? te::InputDevice::MonitorMode::on
                      : (RecordController::isAutoInputMonitoringEnabled(*edit) && instance.isRecordingActive())
                          ? te::InputDevice::MonitorMode::automatic
                          : te::InputDevice::MonitorMode::off;
    if (instance.getInputDevice().getMonitorMode() != mode)
        instance.getInputDevice().setMonitorMode(mode);
}

void ProjectController::applyMidiMonitorMode(te::InputDeviceInstance& instance)
{
    if (edit == nullptr)
        return;

    bool explicitOn = false;
    bool recordingArmed = false;
    for (auto* destination : instance.destinations) {
        if (destination == nullptr)
            continue;

        if (auto* bound = te::findAudioTrackForID(*edit, destination->targetID);
            bound != nullptr
            && static_cast<bool>(bound->state.getProperty(kTrackMonitoringProp, false)))
            explicitOn = true;

        if (instance.isRecordingEnabled(destination->targetID))
            recordingArmed = true;
    }

    // Selecting a MIDI track follows it with the keyboard; its own I button can still
    // switch its live play off until it is selected again.
    if (followedMidiTrack.isValid() && ! followedMidiMonitorSuppressed
        && instance.getTargets().contains(followedMidiTrack))
        explicitOn = true;

    const auto mode = explicitOn ? te::InputDevice::MonitorMode::on
                      : (RecordController::isAutoInputMonitoringEnabled(*edit) && recordingArmed)
                          ? te::InputDevice::MonitorMode::automatic
                          : te::InputDevice::MonitorMode::off;
    if (instance.getInputDevice().getMonitorMode() != mode)
        instance.getInputDevice().setMonitorMode(mode);
}

te::InputDeviceInstance* ProjectController::findMidiInputCarrying(te::EditItemID trackId) const
{
    if (edit == nullptr || ! trackId.isValid())
        return nullptr;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance == nullptr || isMusicalTypingDevice(instance->getInputDevice()))
            continue;

        const auto type = instance->getInputDevice().getDeviceType();
        if (type != te::InputDevice::physicalMidiDevice && type != te::InputDevice::virtualMidiDevice)
            continue;

        if (instance->getTargets().contains(trackId))
            return instance;
    }

    return nullptr;
}

void ProjectController::setTrackArmed(te::AudioTrack& track, bool armed)
{
    if (edit == nullptr || isAuxBusTrack(track))
        return;

    if (komites::KomitesController::isPlayerTrack(track)) {
        track.state.setProperty(kTrackArmedProp, armed, &edit->getUndoManager());
        recalculatePlayInStopEnabled();
        return;
    }

    ensureLiveInputContext();

    // Arming a pad, the conductor or the kit folder arms the conductor; the notes are recorded
    // there, because the conductor is the track the pads take their MIDI from.
    te::AudioTrack& target = resolveLiveMidiTarget(track);

    target.state.setProperty(kTrackArmedProp, armed, &edit->getUndoManager());

    te::InputDeviceInstance* assigned = nullptr;
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && ! isMusicalTypingDevice(instance->getInputDevice())
            && te::isOnTargetTrack(*instance, target, 0)) {
            assigned = instance;
            break;
        }
    }

    if (armed && assigned == nullptr)
        assigned = ensureInputDeviceAssigned(target);

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, target, 0))
            instance->setRecordingEnabled(target.itemID, armed);
    }

    // Arming never turns monitoring on: the I button alone does (Doc, 2026-12-07). The device's
    // monitor mode follows the I buttons of the tracks on it, plus Auto Input Monitoring when
    // that option is turned on in the Record menu.
    for (auto* instance : edit->getAllInputDevices())
        if (instance != nullptr && te::isOnTargetTrack(*instance, target, 0))
            applyWaveMonitorMode(*instance);

    recalculatePlayInStopEnabled();
}

std::vector<ProjectController::InputRouteInfo> ProjectController::getTrackInputRoutes(const te::AudioTrack& track) const
{
    std::vector<InputRouteInfo> routes;
    if (edit == nullptr)
        return routes;

    for (auto* instance : edit->getAllInputDevices()) {
        auto* device = waveDeviceOf(instance);
        if (device == nullptr || destinationCountFor(*instance, track.itemID) == 0)
            continue;

        for (const auto& channel : device->getChannels())
            if (channel.indexInDevice >= 0)
                routes.push_back({ device->getName(), channel.indexInDevice });
    }

    std::sort(routes.begin(), routes.end(), [](const InputRouteInfo& a, const InputRouteInfo& b) {
        return a.channelIndex < b.channelIndex;
    });
    return routes;
}

bool ProjectController::setTrackInputRouting(te::AudioTrack& track,
                                             const juce::String& deviceName,
                                             int firstChannel,
                                             bool stereo)
{
    if (deviceName.isEmpty())
        return setTrackInput(track, {});

    // The old menu and the agent command named a Tracktion wave device and a channel inside it.
    // New Tracks passed the audio interface's own name, which matched nothing, so the new track
    // was left armed with no input. Both now land on a hardware channel.
    int channel = std::max(0, firstChannel);
    if (edit != nullptr) {
        for (auto* instance : edit->getAllInputDevices()) {
            if (auto* device = waveDeviceOf(instance); device != nullptr && device->getName() == deviceName) {
                channel += std::max(0, firstHardwareChannelOf(*device));
                break;
            }
        }
    }

    return setTrackInput(track, { channel, stereo });
}

ProjectController::TrackInput ProjectController::getTrackInput(const te::AudioTrack& track) const
{
    if (track.state.hasProperty(kTrackInputChannelProp)) {
        TrackInput input;
        input.channel = static_cast<int>(track.state.getProperty(kTrackInputChannelProp, -1));
        input.stereo = static_cast<bool>(track.state.getProperty(kTrackInputStereoProp, false));
        return input;
    }

    // Older projects: read the input from the live routes. The old routing misused Tracktion's
    // slot index as a channel inside the device and added a second slot for stereo.
    if (edit == nullptr)
        return {};

    for (auto* instance : edit->getAllInputDevices()) {
        auto* device = waveDeviceOf(instance);
        if (device == nullptr)
            continue;

        const int count = destinationCountFor(*instance, track.itemID);
        if (count == 0)
            continue;

        const int first = std::max(0, firstHardwareChannelOf(*device));
        const int width = device->getChannels().getNumChannels();
        if (width >= 2 && count >= 2)
            return { first, true };

        int slot = 0;
        for (auto* destination : instance->destinations)
            if (destination != nullptr && destination->targetID == track.itemID) {
                slot = destination->targetIndex;
                break;
            }
        return { first + juce::jlimit(0, std::max(0, width - 1), slot), false };
    }

    return {};
}

int ProjectController::getHardwareInputChannelCount() const
{
    if (edit == nullptr)
        return 0;

    auto& dm = edit->engine.getDeviceManager();
    int count = 0;
    for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
        if (auto* device = dm.getWaveInDevice(i))
            for (const auto& channel : device->getChannels())
                count = std::max(count, channel.indexInDevice + 1);
    return count;
}

juce::String ProjectController::describeTrackInput(TrackInput input)
{
    if (input.isNone())
        return "No Input";
    if (input.stereo)
        return "Input " + juce::String(input.channel + 1) + "-" + juce::String(input.channel + 2);
    return "Input " + juce::String(input.channel + 1);
}

void ProjectController::requestInputLayout(TrackInput input)
{
    if (edit == nullptr || input.isNone())
        return;

    auto& dm = edit->engine.getDeviceManager();
    for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
        if (auto* device = dm.getWaveInDevice(i); device != nullptr && waveDeviceMatches(*device, input.channel, input.stereo))
            return;

    for (int i = 0; i < dm.getNumWaveInDevices(); ++i) {
        if (auto* device = dm.getWaveInDevice(i); device != nullptr && waveDeviceCoversChannel(*device, input.channel)) {
            // Rebuilds the devices asynchronously; reapplyTrackInputs binds when it is announced.
            dm.setDeviceNumChannels(*device, input.stereo ? 2u : 1u);
            return;
        }
    }
}

te::InputDeviceInstance* ProjectController::applyTrackInput(te::AudioTrack& track, juce::UndoManager* um)
{
    if (edit == nullptr || isAuxBusTrack(track) || isMidiTrack(track)
        || komites::KomitesController::isPlayerTrack(track))
        return nullptr;

    const auto input = getTrackInput(track);
    te::InputDeviceInstance* match = nullptr;

    for (auto* instance : edit->getAllInputDevices()) {
        auto* device = waveDeviceOf(instance);
        if (device == nullptr)
            continue;

        if (! input.isNone() && match == nullptr && waveDeviceMatches(*device, input.channel, input.stereo)) {
            match = instance;
            continue;
        }

        if (destinationCountFor(*instance, track.itemID) > 0) {
            [[maybe_unused]] auto removed = instance->removeTarget(track.itemID, um);
            applyWaveMonitorMode(*instance);
        }
    }

    if (match == nullptr)
        return nullptr;

    // One destination at slot 0: Tracktion's slot is the track's input slot, not a channel.
    if (! te::isOnTargetTrack(*match, track, 0) || destinationCountFor(*match, track.itemID) != 1)
        [[maybe_unused]] auto res = match->setTarget(track.itemID, false, um, 0);

    if (! match->getInputDevice().isEnabled())
        match->getInputDevice().setEnabled(true);

    match->setRecordingEnabled(track.itemID, static_cast<bool>(track.state.getProperty(kTrackArmedProp, false)));
    applyWaveMonitorMode(*match);
    return match;
}

bool ProjectController::setTrackInput(te::AudioTrack& track, TrackInput input)
{
    if (edit == nullptr || isAuxBusTrack(track) || isMidiTrack(track)
        || komites::KomitesController::isPlayerTrack(track) || waitsForRecording(track))
        return false;

    if (! input.isNone()) {
        if (input.stereo)
            input.channel -= input.channel % 2;
        const int available = getHardwareInputChannelCount();
        if (available > 0 && input.channel + (input.stereo ? 1 : 0) >= available)
            return false;
    } else {
        input = {};
    }

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Change Audio Input");
    track.state.setProperty(kTrackInputChannelProp, input.channel, &um);
    track.state.setProperty(kTrackInputStereoProp, input.stereo, &um);

    ensureLiveInputContext();
    requestInputLayout(input);
    applyTrackInput(track, &um);
    recalculatePlayInStopEnabled();
    return true;
}

bool ProjectController::isTrackInputBound(const te::AudioTrack& track) const
{
    if (edit == nullptr)
        return false;

    const auto input = getTrackInput(track);
    if (input.isNone())
        return false;

    for (auto* instance : edit->getAllInputDevices())
        if (auto* device = waveDeviceOf(instance);
            device != nullptr && waveDeviceMatches(*device, input.channel, input.stereo)
            && te::isOnTargetTrack(*instance, track, 0))
            return true;
    return false;
}

void ProjectController::reapplyTrackInputs()
{
    if (edit == nullptr)
        return;

    ensureLiveInputContext();
    for (auto* track : te::getAudioTracks(*edit))
        if (track != nullptr && ! isAuxBusTrack(*track) && ! isMidiTrack(*track)
            && ! komites::KomitesController::isPlayerTrack(*track)
            && track->state.hasProperty(kTrackInputChannelProp))
            applyTrackInput(*track, nullptr);

    // A MIDI keyboard that is switched on later plays and records what one that was there all along would.
    if (! edit->getTransport().isRecording()) {
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track == nullptr || isAuxBusTrack(*track) || ! isMidiTrack(*track)
                || komites::KomitesController::isPlayerTrack(*track)
                || ! static_cast<bool>(track->state.getProperty(kTrackArmedProp))
                || findMidiInputCarrying(track->itemID) != nullptr)
                continue;
            if (auto* keyboard = findPreferredInputDeviceForTrack(*track)) {
                [[maybe_unused]] auto bound = keyboard->setTarget(track->itemID, false, nullptr, 0);
                keyboard->setRecordingEnabled(track->itemID, true);
            }
        }
        if (keyboardTrack.isValid())
            followSelectedTrackWithKeyboard(te::findAudioTrackForID(*edit, keyboardTrack));
    }
    recalculatePlayInStopEnabled();
}

void ProjectController::normaliseInputLayout()
{
    if (edit == nullptr)
        return;

    auto& dm = edit->engine.getDeviceManager();
    if (dm.getNumWaveInDevices() == 0)
        return;

    // Older projects keep their input: store what the live routes imply before the layout moves.
    juce::Array<int> stereoPairs;
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr || isAuxBusTrack(*track) || isMidiTrack(*track)
            || komites::KomitesController::isPlayerTrack(*track))
            continue;

        if (! track->state.hasProperty(kTrackInputChannelProp)) {
            const auto derived = getTrackInput(*track);
            track->state.setProperty(kTrackInputChannelProp, derived.channel, nullptr);
            track->state.setProperty(kTrackInputStereoProp, derived.stereo, nullptr);
        }

        const auto input = getTrackInput(*track);
        if (! input.isNone() && input.stereo)
            stereoPairs.addIfNotAlreadyThere(input.channel - input.channel % 2);
    }

    // Inputs are mono unless a track wants the pair as stereo (a mic is one channel; recording
    // it as a pair gave a silent right side and a quieter file).
    if (stereoPairs.isEmpty()) {
        dm.setAllWaveInputsToNumChannels(1);
        return;
    }

    // Decide per device from the layout as it is now. Each call rebuilds asynchronously, and
    // Tracktion finds the matching description by channel, so later calls on the old device
    // objects still land on the right group.
    juce::Array<te::WaveInputDevice*> devices;
    for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
        if (auto* device = dm.getWaveInDevice(i))
            devices.add(device);

    for (auto* device : devices) {
        const int first = firstHardwareChannelOf(*device);
        if (first < 0)
            continue;
        const bool isStereo = device->getChannels().getNumChannels() >= 2;
        const bool wantStereo = first % 2 == 0 && stereoPairs.contains(first);
        if (isStereo != wantStereo)
            dm.setDeviceNumChannels(*device, wantStereo ? 2u : 1u);
    }
}

bool ProjectController::isTrackMonitoring(const te::AudioTrack& track) const
{
    if (edit == nullptr || isAuxBusTrack(track))
        return false;

    const te::AudioTrack& target = resolveLiveMidiTarget(const_cast<te::AudioTrack&>(track));

    // An audio track's I shows its own button. Reading Tracktion's live-play state lit I
    // whenever the track was armed (automatic mode), and turning I off could not win.
    if (! isMidiTrack(target))
        return static_cast<bool>(target.state.getProperty(kTrackMonitoringProp, false));

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && ! isMusicalTypingDevice(instance->getInputDevice())
            && te::isOnTargetTrack(*instance, target, 0))
            return instance->isLivePlayEnabled(target);
    }

    return static_cast<bool>(target.state.getProperty(kTrackMonitoringProp));
}

void ProjectController::setTrackMonitoring(te::AudioTrack& track, bool monitoring)
{
    if (edit == nullptr || isAuxBusTrack(track))
        return;

    if (komites::KomitesController::isPlayerTrack(track)) {
        track.state.setProperty(kTrackMonitoringProp, monitoring, &edit->getUndoManager());
        recalculatePlayInStopEnabled();
        return;
    }

    ensureLiveInputContext();

    // Monitoring a kit track monitors the conductor, which is where the pads take MIDI from.
    te::AudioTrack& target = resolveLiveMidiTarget(track);

    target.state.setProperty(kTrackMonitoringProp, monitoring, &edit->getUndoManager());
    if (target.itemID == followedMidiTrack)
        followedMidiMonitorSuppressed = ! monitoring;

    te::InputDeviceInstance* targetInstance = nullptr;
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && ! isMusicalTypingDevice(instance->getInputDevice())
            && te::isOnTargetTrack(*instance, target, 0)) {
            targetInstance = instance;
            break;
        }
    }

    if (monitoring && targetInstance == nullptr)
        targetInstance = ensureInputDeviceAssigned(target);

    if (targetInstance != nullptr) {
        // Monitoring never takes the input away from another track: the old code removed every
        // other track from the device here, which left those tracks armed with no input.
        if (waveDeviceOf(targetInstance) != nullptr) {
            // Off means off, armed or not (unless another track on this input has its I on).
            applyWaveMonitorMode(*targetInstance);
        } else {
            applyMidiMonitorMode(*targetInstance);
        }
    }

    recalculatePlayInStopEnabled();
}

void ProjectController::prepareLiveMidiForTrack(te::AudioTrack& track)
{
    if (edit == nullptr || isAuxBusTrack(track))
        return;

    // A MIDI summing stack child sends the keyboard to the stack conductor, which copied
    // its MIDI to every child as a saved track-MIDI destination.
    if (auto* stack = TrackStacks::findMidiSummingStackForTrack(track)) {
        prepareLiveMidiForStack(*stack);
        return;
    }

    // Only kit tracks: selecting a pad or the conductor puts the keyboard on the conductor.
    if (&resolveLiveMidiTarget(track) == &track
        && DrumMachineKitController::findKitForTrack(track) == nullptr)
        return;

    te::AudioTrack& target = resolveLiveMidiTarget(track);

    // The pads copy the conductor's track MIDI device, which must be enabled for its live send.
    if (!target.getMidiInputDevice().isEnabled())
        target.getMidiInputDevice().setEnabled(true);

    // Add the conductor as one more destination of the preferred keyboard; other tracks keep
    // their input. Monitor mode stays with the monitor button, never with selecting a track.
    if (auto* keyboard = findPreferredInputDeviceForTrack(target))
        if (!keyboard->getTargets().contains(target.itemID))
            [[maybe_unused]] auto added = keyboard->setTarget(target.itemID, false, nullptr, 0);
}

void ProjectController::followSelectedTrackWithKeyboard(te::AudioTrack* selected)
{
    if (edit == nullptr)
        return;

    keyboardTrack = selected != nullptr ? selected->itemID : te::EditItemID();

    const bool wantFollow = selected != nullptr
                            && isMidiTrack(*selected)
                            && ! komites::KomitesController::isPlayerTrack(*selected)
                            && ! isAuxBusTrack(*selected);

    if (wantFollow) {
        ensureLiveInputContext();
        prepareLiveMidiForTrack(*selected);
        te::AudioTrack& target = resolveLiveMidiTarget(*selected);
        auto* keyboard = findPreferredInputDeviceForTrack(target);
        if (keyboard == nullptr)
            return;

        if (edit->getTransport().isRecording() || keyboard->isRecording())
            return;

        const te::EditItemID previous = followedMidiTrack;
        const bool previousAddedByFollow = followedMidiTrackAddedByFollow;
        const te::EditItemID targetId = target.itemID;
        const bool alreadyTarget = keyboard->getTargets().contains(targetId);

        if (previous.isValid() && previous != targetId && previousAddedByFollow) {
            bool keep = false;
            if (auto* previousTrack = te::findAudioTrackForID(*edit, previous))
                keep = isTrackArmed(*previousTrack)
                       || static_cast<bool>(previousTrack->state.getProperty(kTrackMonitoringProp, false));

            if (! keep)
                [[maybe_unused]] auto removed = keyboard->removeTarget(previous, nullptr);
        }

        bool addedByFollow = false;
        if (! alreadyTarget) {
            auto added = keyboard->setTarget(targetId, false, nullptr, 0);
            addedByFollow = added.has_value();
        }

        // Following turns the keyboard's monitor mode on, and Tracktion's mode is per device:
        // every destination would play live. A destination left from an earlier arm or monitor
        // (no R and no I now) did nothing before; drop it so only the selected track and the
        // tracks with R or I on sound. Arming one again binds the keyboard again.
        for (auto otherId : keyboard->getTargets()) {
            if (otherId == targetId)
                continue;

            auto* other = te::findAudioTrackForID(*edit, otherId);
            const bool inert = other == nullptr
                               || (! isTrackArmed(*other)
                                   && ! static_cast<bool>(other->state.getProperty(kTrackMonitoringProp, false)));
            if (inert)
                [[maybe_unused]] auto removed = keyboard->removeTarget(otherId, nullptr);
        }

        followedMidiTrack = targetId;
        followedMidiTrackAddedByFollow = addedByFollow;
        followedMidiMonitorSuppressed = false;
        applyMidiMonitorMode(*keyboard);
        recalculatePlayInStopEnabled();
        return;
    }

    // Anything else, or the setting is off: release the followed track and give the
    // keyboard back to the I buttons and Auto Input Monitoring.
    ensureLiveInputContext();
    auto* keyboard = findMidiInputCarrying(followedMidiTrack);

    if (keyboard == nullptr) {
        followedMidiTrack = {};
        followedMidiTrackAddedByFollow = false;
        followedMidiMonitorSuppressed = false;
        return;
    }

    if (edit->getTransport().isRecording() || keyboard->isRecording())
        return;

    if (followedMidiTrack.isValid() && followedMidiTrackAddedByFollow) {
        bool keep = false;
        if (auto* previousTrack = te::findAudioTrackForID(*edit, followedMidiTrack))
            keep = isTrackArmed(*previousTrack)
                   || static_cast<bool>(previousTrack->state.getProperty(kTrackMonitoringProp, false));

        if (! keep)
            [[maybe_unused]] auto removed = keyboard->removeTarget(followedMidiTrack, nullptr);
    }

    followedMidiTrack = {};
    followedMidiTrackAddedByFollow = false;
    followedMidiMonitorSuppressed = false;
    applyMidiMonitorMode(*keyboard);
    recalculatePlayInStopEnabled();
}

void ProjectController::prepareLiveMidiForStack(te::FolderTrack& stack)
{
    if (edit == nullptr || TrackStacks::kindOf(&stack) != TrackStacks::Kind::midiSumming)
        return;

    auto* conductor = TrackStacks::findConductor(stack);

    if (conductor == nullptr)
        return;

    if (! conductor->getMidiInputDevice().isEnabled())
        conductor->getMidiInputDevice().setEnabled(true);

    if (auto* keyboard = findPreferredInputDeviceForTrack(*conductor))
        if (! keyboard->getTargets().contains(conductor->itemID))
            [[maybe_unused]] auto added = keyboard->setTarget(conductor->itemID, false, nullptr, 0);
}

te::Track& ProjectController::getMuteSoloTarget(te::Track& track)
{
    return resolveKitMainTrack(track);
}

void ProjectController::clickTrackArmed(te::AudioTrack& track, bool armed)
{
    if (waitsForRecording(track))
        return;

    undo::beginTransaction(track.edit, armed ? "Ready to Record" : "Not Ready to Record");
    setTrackArmed(track, armed);
}

void ProjectController::clickTrackMonitoring(te::AudioTrack& track, bool monitoring)
{
    undo::beginTransaction(track.edit, komites::KomitesController::isPlayerTrack(track) ? (monitoring ? "Play Live" : "Play the Takes")
                                       : monitoring                                     ? "Hear the Input"
                                                                                        : "Mute the Input");
    setTrackMonitoring(track, monitoring);
}

void ProjectController::setTrackMuted(te::Track& track, bool muted)
{
    if (edit == nullptr)
        return;

    // The conductor's Mute button mutes the kit folder, and with it the whole kit.
    te::Track& target = resolveKitMainTrack(track);

    undo::beginTransaction(*edit, muted ? "Mute Track" : "Unmute Track");
    target.state.setProperty(te::IDs::mute, muted, &edit->getUndoManager());
}

void ProjectController::setTrackSoloed(te::Track& track, bool soloed)
{
    if (edit == nullptr)
        return;

    // The conductor's Solo button solos the kit folder, and with it the whole kit. Fanning solo
    // out to each pad would destroy the user's own pad solo states.
    te::Track& target = resolveKitMainTrack(track);

    undo::beginTransaction(*edit, soloed ? "Solo Track" : "Unsolo Track");

    if (isDimSoloEnabled()) {
        target.state.setProperty(kDimSoloTrackSoloProp, soloed, &edit->getUndoManager());
        refreshDimSoloGains(&edit->getUndoManager());
        return;
    }

    target.state.setProperty(te::IDs::solo, soloed, &edit->getUndoManager());
}

void ProjectController::setTrackPowered(te::Track& track, bool powered)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, powered ? "Power Track On" : "Power Track Off");
    track.state.setProperty(juce::Identifier("kantusTrackPower"), powered,
                            &edit->getUndoManager());
}

bool ProjectController::isTrackPowered(const te::Track& track) const
{
    return static_cast<bool>(track.state.getProperty(juce::Identifier("kantusTrackPower"), true));
}

void ProjectController::setTrackProtected(te::Track& track, bool protectedFlag)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, protectedFlag ? "Protect Track" : "Unprotect Track");
    track.state.setProperty(juce::Identifier("kantusTrackProtected"), protectedFlag,
                            &edit->getUndoManager());
}

bool ProjectController::isTrackProtected(const te::Track& track) const
{
    return static_cast<bool>(
        track.state.getProperty(juce::Identifier("kantusTrackProtected"), false));
}

void ProjectController::setTrackHidden(te::Track& track, bool hidden)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, hidden ? "Hide Track" : "Show Track");
    track.state.setProperty(juce::Identifier("kantusTrackHidden"), hidden,
                            &edit->getUndoManager());
}

bool ProjectController::isTrackHidden(const te::Track& track) const
{
    return static_cast<bool>(
        track.state.getProperty(juce::Identifier("kantusTrackHidden"), false));
}

void ProjectController::setShowHiddenTracks(bool show)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, show ? "Show Hidden Tracks" : "Hide Hidden Tracks");
    edit->state.setProperty(juce::Identifier("kantusShowHiddenTracks"), show,
                            &edit->getUndoManager());
}

bool ProjectController::areHiddenTracksShown() const
{
    return edit != nullptr
           && static_cast<bool>(
               edit->state.getProperty(juce::Identifier("kantusShowHiddenTracks"), false));
}

void ProjectController::setTrackColour(te::Track& track, juce::uint32 argb)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, "Set Track Colour");
    track.state.setProperty(juce::Identifier("kantusTrackColour"), static_cast<juce::int64>(argb),
                            &edit->getUndoManager());
}

juce::uint32 ProjectController::getTrackColour(const te::Track& track,
                                               juce::uint32 fallback) const
{
    const auto value = track.state.getProperty(juce::Identifier("kantusTrackColour"));
    return value.isVoid() ? fallback : static_cast<juce::uint32>(static_cast<juce::int64>(value));
}

void ProjectController::setTrackPan(te::Track& track, float pan)
{
    if (edit == nullptr)
        return;

    // The strip opens its own "Adjust Pan" transaction for a drag; single-shot callers
    // (commands and snapshot recall) open theirs before calling, as the audio track setter
    // relies on too.
    if (auto* volume = track.pluginList.findFirstPluginOfType<te::VolumeAndPanPlugin>())
        volume->setPan(juce::jlimit(-1.0f, 1.0f, pan));
}

float ProjectController::getTrackPan(const te::Track& track) const
{
    if (auto* volume =
            const_cast<te::Track&>(track).pluginList.findFirstPluginOfType<te::VolumeAndPanPlugin>())
        return volume->getPan();

    return 0.0f;
}

TrimPlugin* ProjectController::findTrackTrim(te::Track& track) const
{
    return TrimPlugin::findOnTrack(track);
}

TrimPlugin* ProjectController::getOrCreateTrackTrim(te::AudioTrack& track, juce::UndoManager* um)
{
    juce::ignoreUnused(um);

    if (edit == nullptr)
        return nullptr;

    if (auto* existing = TrimPlugin::findOnTrack(track))
        return existing;

    auto plugin = edit->getPluginCache().createNewPlugin(TrimPlugin::xmlTypeName, {});
    auto* trim = dynamic_cast<TrimPlugin*>(plugin.get());

    if (trim == nullptr)
        return nullptr;

    int insertIndex = track.pluginList.size();

    if (auto* volume = track.getVolumePlugin()) {
        const int volumeIndex = track.pluginList.indexOf(volume);
        if (volumeIndex >= 0)
            insertIndex = volumeIndex;
    }

    track.pluginList.insertPlugin(plugin, insertIndex, nullptr);
    return trim;
}

float ProjectController::getTrackTrimDb(const te::Track& track) const
{
    if (auto* trim = TrimPlugin::findOnTrack(track))
        return trim->getTrimDb();
    return 0.0f;
}

void ProjectController::setTrackTrimDb(te::Track& track, float db, juce::UndoManager* um)
{
    if (edit == nullptr)
        return;

    auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track);

    if (audioTrack == nullptr)
        return;

    if (um == nullptr) {
        undo::beginTransaction(*edit, "Set Trim");
        um = &edit->getUndoManager();
    }

    if (auto* trim = getOrCreateTrackTrim(*audioTrack, um))
        trim->setTrimDb(db, um);
}

TrimPlugin* ProjectController::findMasterTrim() const
{
    if (edit == nullptr)
        return nullptr;

    for (auto* plugin : edit->getMasterPluginList()) {
        if (auto* trim = dynamic_cast<TrimPlugin*>(plugin))
            return trim;
    }
    return nullptr;
}

TrimPlugin* ProjectController::getOrCreateMasterTrim(juce::UndoManager* um)
{
    juce::ignoreUnused(um);

    if (edit == nullptr)
        return nullptr;

    if (auto* existing = findMasterTrim())
        return existing;

    auto plugin = edit->getPluginCache().createNewPlugin(TrimPlugin::xmlTypeName, {});
    auto* trim = dynamic_cast<TrimPlugin*>(plugin.get());

    if (trim == nullptr)
        return nullptr;

    const int insertIndex = getMasterPreLimiterInsertIndex();
    edit->getMasterPluginList().insertPlugin(plugin, insertIndex, nullptr);
    return trim;
}

float ProjectController::getMasterTrimDb() const
{
    if (auto* trim = findMasterTrim())
        return trim->getTrimDb();
    return 0.0f;
}

void ProjectController::setMasterTrimDb(float db, juce::UndoManager* um)
{
    if (edit == nullptr)
        return;

    if (um == nullptr) {
        undo::beginTransaction(*edit, "Set Master Trim");
        um = &edit->getUndoManager();
    }

    if (auto* trim = getOrCreateMasterTrim(um))
        trim->setTrimDb(db, um);
}

bool ProjectController::isDimSoloEnabled() const
{
    return edit != nullptr && static_cast<bool>(edit->state.getProperty(kDimSoloProp, false));
}

float ProjectController::getDimSoloDb() const
{
    if (edit == nullptr)
        return -12.0f;

    const auto stored = static_cast<float>(edit->state.getProperty(kDimSoloDbProp, -12.0));
    return juce::jlimit(-24.0f, -3.0f, stored);
}

bool ProjectController::isTrackSoloed(const te::Track& track) const
{
    const te::Track& target = resolveKitMainTrack(const_cast<te::Track&>(track));

    if (isDimSoloEnabled())
        return static_cast<bool>(target.state.getProperty(kDimSoloTrackSoloProp, false));

    return static_cast<bool>(target.state.getProperty(te::IDs::solo, false));
}

bool ProjectController::isTrackMuted(const te::Track& track) const
{
    return resolveKitMainTrack(const_cast<te::Track&>(track)).isMuted(false);
}

void ProjectController::refreshDimSoloGains(juce::UndoManager* um)
{
    if (edit == nullptr)
        return;

    bool anySoloed = false;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track != nullptr && isTrackSoloed(*track)) {
            anySoloed = true;
            break;
        }
    }

    const float dimDb = getDimSoloDb();
    const bool enabled = isDimSoloEnabled();

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        auto* trim = getOrCreateTrackTrim(*track, um);

        if (trim == nullptr)
            continue;

        const bool attenuated = enabled && anySoloed && ! isTrackSoloed(*track);
        trim->setDimGainDb(attenuated ? dimDb : 0.0f);
    }
}

void ProjectController::setDimSolo(bool enabled, float dimDb)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, enabled ? "Enable Dim Solo" : "Disable Dim Solo");
    auto* um = &edit->getUndoManager();
    const float clamped = juce::jlimit(-24.0f, -3.0f, dimDb);

    edit->state.setProperty(kDimSoloDbProp, static_cast<double>(clamped), um);
    edit->state.setProperty(kDimSoloProp, enabled, um);

    if (enabled) {
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track == nullptr)
                continue;

            const bool wasSoloed = static_cast<bool>(track->state.getProperty(te::IDs::solo, false));

            if (wasSoloed) {
                track->state.setProperty(kDimSoloTrackSoloProp, true, um);
                track->state.setProperty(te::IDs::solo, false, um);
            }

            getOrCreateTrackTrim(*track, um);
        }
    } else {
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track == nullptr)
                continue;

            const bool kantusSoloed = static_cast<bool>(track->state.getProperty(kDimSoloTrackSoloProp, false));

            if (kantusSoloed) {
                track->state.setProperty(te::IDs::solo, true, um);
                track->state.setProperty(kDimSoloTrackSoloProp, false, um);
            }

            if (auto* trim = TrimPlugin::findOnTrack(*track))
                trim->setDimGainDb(0.0f);
        }
    }

    refreshDimSoloGains(um);
}

void ProjectController::setTrackVolumeNormalized(te::AudioTrack& track, float normalized)
{
    if (edit == nullptr)
        return;

    if (auto* vol = track.getVolumePlugin()) {
        const float clamped = juce::jlimit(0.0f, 1.0f, normalized);
        vol->state.setProperty(te::IDs::volume, clamped, &edit->getUndoManager());
        syncParamFromCachedValue(vol->volParam, vol->volume);
    }
}

void ProjectController::setTrackPan(te::AudioTrack& track, float pan)
{
    if (edit == nullptr)
        return;

    if (auto* vol = track.getVolumePlugin()) {
        const float clamped = juce::jlimit(-1.0f, 1.0f, pan);
        vol->state.setProperty(te::IDs::pan, clamped, &edit->getUndoManager());
        syncParamFromCachedValue(vol->panParam, vol->pan);
    }
}

void ProjectController::setMasterVolumeNormalized(float normalized)
{
    if (edit == nullptr)
        return;

    if (auto masterVol = edit->getMasterVolumePlugin()) {
        const float clamped = juce::jlimit(0.0f, 1.0f, normalized);
        masterVol->state.setProperty(te::IDs::volume, clamped, &edit->getUndoManager());
        syncParamFromCachedValue(masterVol->volParam, masterVol->volume);
    }
}

void ProjectController::setMasterPan(float pan)
{
    if (edit == nullptr)
        return;

    if (auto masterVol = edit->getMasterVolumePlugin()) {
        const float clamped = juce::jlimit(-1.0f, 1.0f, pan);
        masterVol->state.setProperty(te::IDs::pan, clamped, &edit->getUndoManager());
        syncParamFromCachedValue(masterVol->panParam, masterVol->pan);
    }
}

void ProjectController::setAuxSendGainDb(te::AuxSendPlugin& send, float db)
{
    if (edit == nullptr)
        return;

    const float position = te::decibelsToVolumeFaderPosition(juce::jlimit(-100.0f, 12.0f, db));
    send.state.setProperty(te::IDs::auxSendSliderPos, position, &edit->getUndoManager());
    syncParamFromCachedValue(send.gain, send.gainLevel);
}

te::AuxSendPlugin* ProjectController::addSend(te::AudioTrack& track, int busNumber, float db)
{
    if (edit == nullptr)
        return nullptr;

    auto* send = track.getAuxSendPlugin(busNumber, te::AuxPosition::byBus);
    if (send == nullptr) {
        auto plugin = edit->getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
        send = dynamic_cast<te::AuxSendPlugin*>(plugin.get());
        if (send == nullptr)
            return nullptr;

        auto* fader = track.getVolumePlugin();
        track.pluginList.insertPlugin(plugin, fader != nullptr ? track.pluginList.indexOf(fader) + 1
                                                               : track.pluginList.size(), nullptr);
        setAuxSendGainDb(*send, db);
        send->busNumber = busNumber;
    }
    return send;
}

juce::String ProjectController::freeTrackName(const juce::String& name, const te::Track* except) const
{
    juce::StringArray taken;
    if (edit != nullptr)
        for (auto* track : te::getAllTracks(*edit))
            if (track != nullptr && track != except)
                taken.add(track->getName());

    auto free = name;
    for (int number = 2; taken.contains(free, true); ++number)
        free = name + " " + juce::String(number);
    return free;
}

void ProjectController::nameTrackAfterSound(te::AudioTrack& track, const juce::String& sound)
{
    if (edit == nullptr || sound.isEmpty())
        return;

    const auto name = track.getName();
    const auto plain = name.trimCharactersAtEnd("0123456789").trimEnd();
    const bool numbered = plain == "Inst" || plain == "MIDI";
    if (name.isNotEmpty() && ! numbered && name != track.state.getProperty(kNamedAfterSoundProp).toString())
        return;

    const auto free = freeTrackName(sound, &track);
    track.setName(free);
    track.state.setProperty(kNamedAfterSoundProp, free, &edit->getUndoManager());
}

void ProjectController::recalculatePlayInStopEnabled()
{
    if (edit == nullptr)
        return;

    // An armed input keeps the playback context alive through Stop. Tracktion frees the context
    // on stop when this flag is off, and with no context it sees no inputs: Record from stop was
    // refused ("only possible when at least one active input device is assigned") while R was lit.
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && instance->isRecordingActive()) {
            edit->playInStopEnabled = true;
            return;
        }
    }

    bool anyMonitoring = false;
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr && ! isMusicalTypingDevice(instance->getInputDevice())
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

    const auto kind = track.state.getProperty(kTrackKindProp).toString();

    // Internal sidechain key buses are aux buses for routing and delete purposes, but the
    // mixer and aux menus filter them out with PluginHostManager::isSidechainKeyBus
    // (plan 22 item 2H-M02).
    return kind.equalsIgnoreCase("bus") || kind.equalsIgnoreCase("sidechainKey");
}

bool ProjectController::isMadeByMagenta(const te::AudioTrack& track)
{
    return static_cast<bool>(track.state[kMadeByMagentaProp]);
}

void ProjectController::setMadeByMagenta(te::AudioTrack& track)
{
    track.state.setProperty(kMadeByMagentaProp, true, &track.edit.getUndoManager());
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

bool ProjectController::saveProjectBundle(const juce::File& bundleDir)
{
    const ScopedMessageTask task("save project bundle");
    return writeProjectBundle(bundleDir, true);
}

void ProjectController::setRuntimeBypassHooks(std::function<void()> suspendBypass,
                                             std::function<void()> resumeBypass)
{
    suspendRuntimeBypass = std::move(suspendBypass);
    resumeRuntimeBypass = std::move(resumeBypass);
}

void ProjectController::setRenderClaimHooks(std::function<bool()> claimRender,
                                            std::function<void()> releaseRender)
{
    tryClaimRender = std::move(claimRender);
    releaseRenderClaim = std::move(releaseRender);
}

void ProjectController::setDurableStateChangeCallback(std::function<void()> callback)
{
    durableStateChangeCallback = std::move(callback);
}

void ProjectController::setRuntimeBypassedPluginIdsProvider(
    std::function<std::vector<te::EditItemID>()> provider)
{
    runtimeBypassedPluginIdsProvider = std::move(provider);
}

void ProjectController::setPendingAutosaveWaiter(std::function<void()> waiter)
{
    pendingAutosaveWaiter = std::move(waiter);
}

bool ProjectController::forcePluginEnabledInSnapshot(juce::ValueTree& snapshot, te::EditItemID pluginId)
{
    if (snapshot.hasType(te::IDs::PLUGIN) && te::EditItemID::fromID(snapshot) == pluginId) {
        // The runtime bypass only changed the live graph. The snapshot records the enabled
        // flag the project owns, exactly as a save after suspending the bypass would.
        snapshot.setProperty(te::IDs::enabled, true, nullptr);
        return true;
    }

    for (auto child : snapshot)
        if (forcePluginEnabledInSnapshot(child, pluginId))
            return true;

    return false;
}

juce::File ProjectController::prepareAutosaveTarget(const juce::File& target)
{
    if (edit == nullptr || target == juce::File{})
        return {};

    // A plain edit file needs no folder or assets next to it.
    if (target.hasFileExtension("tracktionedit"))
        return target;

    if (! target.exists() && ! target.createDirectory().wasOk())
        return {};

    const juce::File audioDir = target.getChildFile("Audio");
    if (! audioDir.exists() && ! audioDir.createDirectory().wasOk())
        return {};

    const juce::File stateFile = target.getChildFile("project.tracktionedit");

    // The copy keeps the file names, so relative clip paths resolve inside the copy
    // without touching the live references. Assets land before the state file is written;
    // the state file itself is never pre-created.
    const juce::File previousEditFile = edit->editFileRetriever ? edit->editFileRetriever() : juce::File{};
    if (! bundleAudioAssets(target, previousEditFile))
        return {};

    return stateFile;
}

std::unique_ptr<juce::XmlElement> ProjectController::createSaveSnapshotXml(const ManualSaveRepoint* repoint)
{
    const ScopedMessageTask task("save snapshot");
    if (edit == nullptr)
        return {};

    // Never lower a stored format version: a project loaded from a newer build keeps its
    // version when saved by this one.
    const int versionToWrite = std::max(kProjectFormatVersion, getLoadedFormatVersion());

    // Same document markers a save writes. They are not runtime bypass flags and do not
    // touch the audio graph.
    LowLatencyMigration::markFixed(*edit);
    edit->state.setProperty(kFormatVersionProp, versionToWrite, nullptr);

    // Third-party getStateInformation runs here, on the message thread. Only the finished
    // snapshot leaves this thread.
    edit->flushState();

    auto snapshot = edit->state.createCopy();
    snapshot.setProperty(kFormatVersionProp, versionToWrite, nullptr);

    if (runtimeBypassedPluginIdsProvider != nullptr) {
        for (auto pluginId : runtimeBypassedPluginIdsProvider())
            forcePluginEnabledInSnapshot(snapshot, pluginId);
    }
    FreezeController::switchOnAfterFreezing(snapshot);

    // Patch the snapshot copy only: the live Edit is repointed after the write succeeds.
    if (repoint != nullptr) {
        for (const auto& clipSource : repoint->clips) {
            if (auto clipNode = findStateNodeById(snapshot, clipSource.clipId); clipNode.isValid())
                clipNode.setProperty(te::IDs::source, clipSource.storedPath, nullptr);
        }

        for (const auto& takeSource : repoint->takes) {
            auto trackNode = findStateNodeById(snapshot, takeSource.trackId);
            if (! trackNode.isValid())
                continue;

            juce::ValueTree folderTree;
            if (takeSource.legacyFolder) {
                folderTree = trackNode.getChildWithName(kTakeFolderNode);
            } else if (auto foldersTree = trackNode.getChildWithName(kTakeFoldersNode); foldersTree.isValid()) {
                for (int i = 0; i < foldersTree.getNumChildren(); ++i) {
                    auto candidate = foldersTree.getChild(i);
                    if (candidate.getProperty(kFolderIdProp).toString() == takeSource.folderId) {
                        folderTree = candidate;
                        break;
                    }
                }
            }

            if (! folderTree.isValid())
                continue;

            auto takesTree = folderTree.getChildWithName(kTakesListNode);
            if (takeSource.takeIndex >= 0 && takeSource.takeIndex < takesTree.getNumChildren())
                takesTree.getChild(takeSource.takeIndex).setProperty(kTakeFileProp, takeSource.storedPath, nullptr);
        }

        for (const auto& samplerSource : repoint->samplers) {
            if (auto pluginNode = findStateNodeById(snapshot, samplerSource.pluginId); pluginNode.isValid())
                pluginNode.setProperty(juce::Identifier("samplePath"), samplerSource.storedPath, nullptr);
        }
    }

    return snapshot.createXml();
}

bool ProjectController::prepareAutosavePlan(const juce::File& target, AsyncSavePlan& plan)
{
    if (edit == nullptr || target == juce::File{})
        return false;

    plan = AsyncSavePlan {};

    if (target.hasFileExtension("tracktionedit")) {
        plan.stateFile = target;
        plan.snapshot = createSaveSnapshotXml();
        return plan.snapshot != nullptr;
    }

    plan.ensureAudioDir = target.getChildFile("Audio");
    plan.stateFile = target.getChildFile("project.tracktionedit");

    const juce::File previousEditFile = edit->editFileRetriever ? edit->editFileRetriever() : juce::File{};
    auto fromPreviousLocation = [&previousEditFile](const juce::File& resolved, const juce::String& stored) {
        if (resolved.existsAsFile() || stored.isEmpty() || juce::File::isAbsolutePath(stored)
            || previousEditFile == juce::File{})
            return resolved;

        const juce::File candidate = previousEditFile.getParentDirectory().getChildFile(stored);
        return candidate.existsAsFile() ? candidate : resolved;
    };

    auto queuePreserved = [&](const juce::File& src) {
        if (!src.existsAsFile())
            return;
        AutosaveWriter::AssetCopy copy;
        copy.source = src;
        copy.destination = plan.ensureAudioDir.getChildFile(src.getFileName());
        copy.skipIfSameSizeAndNewer = true;
        plan.assets.push_back(std::move(copy));
    };

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                queuePreserved(fromPreviousLocation(waveClip->getOriginalFile(),
                                                    waveClip->getSourceFileReference().source.get()));
            }
        }

        auto queueFolder = [&](juce::ValueTree folderTree) {
            if (!folderTree.isValid())
                return;
            auto takesTree = folderTree.getChildWithName(kTakesListNode);
            if (!takesTree.isValid())
                return;
            for (int i = 0; i < takesTree.getNumChildren(); ++i) {
                const juce::String stored = takesTree.getChild(i).getProperty(kTakeFileProp).toString();
                if (stored.isNotEmpty())
                    queuePreserved(fromPreviousLocation(resolveTakeFilePath(stored), stored));
            }
        };

        auto foldersTree = track->state.getChildWithName(kTakeFoldersNode);
        if (foldersTree.isValid()) {
            for (int f = 0; f < foldersTree.getNumChildren(); ++f)
                queueFolder(foldersTree.getChild(f));
        }
        queueFolder(track->state.getChildWithName(kTakeFolderNode));
    }

    for (auto* track : te::getAllTracks(*edit)) {
        if (track == nullptr)
            continue;
        for (auto* plugin : track->pluginList) {
            if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin)) {
                const juce::String stored = sampler->getSamplePath();
                queuePreserved(fromPreviousLocation(QuickSamplerPlugin::resolveSamplePath(*edit, stored), stored));
            }
        }
    }

    for (auto* plugin : edit->getMasterPluginList()) {
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin)) {
            const juce::String stored = sampler->getSamplePath();
            queuePreserved(fromPreviousLocation(QuickSamplerPlugin::resolveSamplePath(*edit, stored), stored));
        }
    }

    plan.snapshot = createSaveSnapshotXml();
    return plan.snapshot != nullptr;
}

void ProjectController::applyManualSaveRepoint(const ManualSaveRepoint& repoint)
{
    if (edit == nullptr)
        return;

    if (repoint.setRetriever && repoint.editFile != juce::File{}) {
        const auto editFile = repoint.editFile;
        edit->editFileRetriever = [editFile] { return editFile; };
    }

    if (repoint.alwaysUseRelativePaths)
        edit->alwaysUseRelativePaths = true;

    for (const auto& clipSource : repoint.clips) {
        if (auto* clip = te::findClipForID(*edit, clipSource.clipId)) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip))
                waveClip->getSourceFileReference().source.setValue(clipSource.storedPath, nullptr);
        }
    }

    for (const auto& takeSource : repoint.takes) {
        auto* track = te::findTrackForID(*edit, takeSource.trackId);
        if (track == nullptr)
            continue;

        juce::ValueTree folderTree;
        if (takeSource.legacyFolder) {
            folderTree = track->state.getChildWithName(kTakeFolderNode);
        } else if (auto foldersTree = track->state.getChildWithName(kTakeFoldersNode); foldersTree.isValid()) {
            for (int i = 0; i < foldersTree.getNumChildren(); ++i) {
                auto candidate = foldersTree.getChild(i);
                if (candidate.getProperty(kFolderIdProp).toString() == takeSource.folderId) {
                    folderTree = candidate;
                    break;
                }
            }
        }

        if (! folderTree.isValid())
            continue;

        auto takesTree = folderTree.getChildWithName(kTakesListNode);
        if (takeSource.takeIndex >= 0 && takeSource.takeIndex < takesTree.getNumChildren()) {
            takesTree.getChild(takeSource.takeIndex)
                .setProperty(kTakeFileProp, takeSource.storedPath, nullptr);
        }
    }

    for (const auto& samplerSource : repoint.samplers) {
        if (auto plugin = te::findPluginForID(*edit, samplerSource.pluginId)) {
            if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin.get()))
                sampler->setStoredSamplePath(samplerSource.storedPath);
        }
    }
}

bool ProjectController::prepareManualSavePlan(const juce::File& target,
                                              bool isPlainEdit,
                                              bool markSaved,
                                              AsyncSavePlan& plan,
                                              juce::File* outEditFileForMarkSaved)
{
    if (edit == nullptr || target == juce::File{})
        return false;

    if (pendingAutosaveWaiter)
        pendingAutosaveWaiter();

    plan = AsyncSavePlan {};

    if (isPlainEdit) {
        if (target.isDirectory())
            return false;
        plan.stateFile = target;
        if (markSaved) {
            plan.repoint.editFile = target;
            plan.repoint.setRetriever = true;
        }
        plan.snapshot = createSaveSnapshotXml();
        if (plan.snapshot == nullptr)
            return false;
        if (outEditFileForMarkSaved != nullptr)
            *outEditFileForMarkSaved = target;
        return true;
    }

    // X2-07: no suspendRuntimeBypass here; createSaveSnapshotXml patches the ValueTree copy.
    if (!target.exists() && !target.createDirectory().wasOk())
        return false;

    const juce::File audioDir = target.getChildFile("Audio");
    if (!audioDir.exists() && !audioDir.createDirectory().wasOk())
        return false;

    const juce::File editFile = target.getChildFile("project.tracktionedit");

    const juce::File previousEditFile = edit->editFileRetriever ? edit->editFileRetriever() : juce::File{};

    if (markSaved) {
        plan.repoint.editFile = editFile;
        plan.repoint.setRetriever = true;
        plan.repoint.alwaysUseRelativePaths = true;
    }

    auto fromPreviousLocation = [&previousEditFile](const juce::File& resolved, const juce::String& stored) {
        if (resolved.existsAsFile() || stored.isEmpty() || juce::File::isAbsolutePath(stored)
            || previousEditFile == juce::File{})
            return resolved;

        const juce::File candidate = previousEditFile.getParentDirectory().getChildFile(stored);
        return candidate.existsAsFile() ? candidate : resolved;
    };

    std::unordered_map<juce::String, juce::File> plannedByName;
    auto planBundleAsset = [&](const juce::File& src) -> juce::File {
        if (!src.existsAsFile())
            return src;
        if (src.isAChildOf(audioDir))
            return src;

        const juce::String baseName = src.getFileNameWithoutExtension();
        const juce::String ext = src.getFileExtension();
        juce::File candidate = audioDir.getChildFile(src.getFileName());
        int suffix = 1;
        while (candidate.existsAsFile() || plannedByName.count(candidate.getFileName()) > 0) {
            if (auto it = plannedByName.find(candidate.getFileName()); it != plannedByName.end() && it->second == src)
                return candidate;
            if (candidate.existsAsFile()
                && (candidate == src
                    || (candidate.getSize() == src.getSize() && candidate.hasIdenticalContentTo(src)))) {
                return candidate;
            }
            candidate = audioDir.getChildFile(baseName + "_" + juce::String(suffix++) + ext);
        }

        plannedByName[candidate.getFileName()] = src;
        plan.assets.push_back({ src, candidate, false });
        return candidate;
    };

    plan.ensureAudioDir = audioDir;
    plan.stateFile = editFile;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const juce::File src = fromPreviousLocation(waveClip->getOriginalFile(),
                                                            waveClip->getSourceFileReference().source.get());
                if (!src.existsAsFile())
                    continue;
                if (markSaved) {
                    const juce::File bundled = planBundleAsset(src);
                    plan.repoint.clips.push_back(
                        { waveClip->itemID, bundled.getRelativePathFrom(target) });
                } else {
                    plan.assets.push_back({ src, audioDir.getChildFile(src.getFileName()), true });
                }
            }
        }

        auto planFolderAssets = [&](juce::ValueTree folderTree, bool legacyFolder) {
            if (!folderTree.isValid())
                return;
            auto takesTree = folderTree.getChildWithName(kTakesListNode);
            if (!takesTree.isValid())
                return;
            const auto folderId = folderTree.getProperty(kFolderIdProp).toString();
            for (int i = 0; i < takesTree.getNumChildren(); ++i) {
                auto takeNode = takesTree.getChild(i);
                const juce::String stored = takeNode.getProperty(kTakeFileProp).toString();
                if (stored.isEmpty())
                    continue;
                const juce::File src = fromPreviousLocation(resolveTakeFilePath(stored), stored);
                if (!src.existsAsFile())
                    continue;
                if (markSaved) {
                    const juce::File bundled = planBundleAsset(src);
                    plan.repoint.takes.push_back(
                        { track->itemID, folderId, legacyFolder, i, encodeTakeFilePath(bundled, target) });
                } else {
                    plan.assets.push_back({ src, audioDir.getChildFile(src.getFileName()), true });
                }
            }
        };

        auto foldersTree = track->state.getChildWithName(kTakeFoldersNode);
        if (foldersTree.isValid()) {
            for (int f = 0; f < foldersTree.getNumChildren(); ++f)
                planFolderAssets(foldersTree.getChild(f), false);
        }
        planFolderAssets(track->state.getChildWithName(kTakeFolderNode), true);
    }

    auto planSampler = [&](QuickSamplerPlugin& sampler) {
        const juce::String stored = sampler.getSamplePath();
        const juce::File src = fromPreviousLocation(QuickSamplerPlugin::resolveSamplePath(*edit, stored), stored);
        if (!src.existsAsFile())
            return;
        if (markSaved) {
            const juce::File bundled = planBundleAsset(src);
            plan.repoint.samplers.push_back(
                { sampler.itemID, encodeTakeFilePath(bundled, target) });
        } else {
            plan.assets.push_back({ src, audioDir.getChildFile(src.getFileName()), true });
        }
    };

    for (auto* track : te::getAllTracks(*edit)) {
        if (track == nullptr)
            continue;
        for (auto* plugin : track->pluginList) {
            if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
                planSampler(*sampler);
        }
    }

    for (auto* plugin : edit->getMasterPluginList()) {
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
            planSampler(*sampler);
    }

    if (markSaved) {
        const auto commentsSource = CommentStore::pathForEdit(*edit);
        const auto commentsTarget = target.getFileName().endsWithIgnoreCase(".kantus")
                                        ? target.getChildFile("comments.jsonl")
                                        : editFile.getSiblingFile(editFile.getFileNameWithoutExtension()
                                                                  + ".comments.jsonl");
        if (commentsSource != juce::File{} && commentsSource.existsAsFile()
            && commentsSource != commentsTarget) {
            plan.assets.push_back({ commentsSource, commentsTarget, false });
        }
    }

    plan.snapshot = createSaveSnapshotXml(&plan.repoint);
    if (plan.snapshot == nullptr)
        return false;

    if (outEditFileForMarkSaved != nullptr)
        *outEditFileForMarkSaved = editFile;

    return true;
}

bool ProjectController::writeProjectBundle(const juce::File& bundleDir, bool markSaved)
{
    if (edit == nullptr || bundleDir == juce::File{})
        return false;

    // Prepare assets and the snapshot without touching the live Edit; repoint only after
    // every copy and the atomic XML write have succeeded.
    AsyncSavePlan plan;
    if (!prepareManualSavePlan(bundleDir, false, markSaved, plan))
        return false;

    if (plan.ensureAudioDir != juce::File{} && !plan.ensureAudioDir.exists()
        && !plan.ensureAudioDir.createDirectory().wasOk())
        return false;

    for (const auto& asset : plan.assets) {
        if (!asset.source.existsAsFile())
            continue;
        if (asset.skipIfSameSizeAndNewer
            && asset.destination.existsAsFile()
            && asset.destination.getSize() == asset.source.getSize()
            && asset.destination.getLastModificationTime() >= asset.source.getLastModificationTime())
            continue;
        if (!SessionSafety::copyFileAtomically(asset.source, asset.destination))
            return false;
    }

    if (plan.snapshot == nullptr || !SessionSafety::writeXmlAtomically(plan.stateFile, *plan.snapshot))
        return false;

    if (markSaved) {
        applyManualSaveRepoint(plan.repoint);
        edit->resetChangedStatus();
    }

    return true;
}

bool ProjectController::bundleAudioAssets(const juce::File& bundleDir,
                                          const juce::File& previousEditFile)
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

        return SessionSafety::copyFileAtomically(sourceFile, destination);
    };

    // Relative paths written by an earlier save resolve beside the previous Edit file
    // even though the live Edit has not been repointed yet.
    auto fromPreviousLocation = [&previousEditFile](const juce::File& resolved, const juce::String& stored) {
        if (resolved.existsAsFile() || stored.isEmpty() || juce::File::isAbsolutePath(stored)
            || previousEditFile == juce::File{})
            return resolved;

        const juce::File candidate = previousEditFile.getParentDirectory().getChildFile(stored);
        return candidate.existsAsFile() ? candidate : resolved;
    };

    // Bundle all audio clip assets and vocal take files into bundleDir/Audio.
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const juce::File src = fromPreviousLocation(waveClip->getOriginalFile(),
                                                            waveClip->getSourceFileReference().source.get());
                if (!src.existsAsFile())
                    continue;

                if (!copyPreservingName(src, audioDir))
                    return false;
            }
        }

        auto copyFolderAssets = [&](juce::ValueTree folderTree) -> bool {
            if (!folderTree.isValid())
                return true;

            auto takesTree = folderTree.getChildWithName(kTakesListNode);
            if (!takesTree.isValid())
                return true;

            for (int i = 0; i < takesTree.getNumChildren(); ++i) {
                auto takeNode = takesTree.getChild(i);
                const juce::String stored = takeNode.getProperty(kTakeFileProp).toString();
                if (stored.isEmpty())
                    continue;

                const juce::File src = fromPreviousLocation(resolveTakeFilePath(stored), stored);
                if (!src.existsAsFile())
                    continue;

                if (!copyPreservingName(src, audioDir))
                    return false;
            }
            return true;
        };

        auto foldersTree = track->state.getChildWithName(kTakeFoldersNode);
        if (foldersTree.isValid()) {
            for (int f = 0; f < foldersTree.getNumChildren(); ++f) {
                if (!copyFolderAssets(foldersTree.getChild(f)))
                    return false;
            }
        }

        if (!copyFolderAssets(track->state.getChildWithName(kTakeFolderNode)))
            return false;
    }

    // Quick Sampler keeps its sample as a path on the plugin, so it is bundled like a clip.
    // getAllTracks also reaches folder and return tracks; master plugins live in their own list.
    auto bundleSampler = [&](QuickSamplerPlugin& sampler) -> bool {
        const juce::String stored = sampler.getSamplePath();
        const juce::File src = fromPreviousLocation(QuickSamplerPlugin::resolveSamplePath(*edit, stored), stored);
        if (!src.existsAsFile())
            return true;

        return copyPreservingName(src, audioDir);
    };

    for (auto* track : te::getAllTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* plugin : track->pluginList) {
            if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin); sampler != nullptr && !bundleSampler(*sampler))
                return false;
        }
    }

    for (auto* plugin : edit->getMasterPluginList()) {
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin); sampler != nullptr && !bundleSampler(*sampler))
            return false;
    }

    return true;
}

bool ProjectController::writeEditStateAtomically(const juce::File& targetFile)
{
    if (edit == nullptr || targetFile == juce::File{})
        return false;

    // X2-07: createSaveSnapshotXml already patches runtime-bypassed plugins in the copy.
    const auto xml = createSaveSnapshotXml();
    if (xml == nullptr)
        return false;

    return SessionSafety::writeXmlAtomically(targetFile, *xml);
}

bool ProjectController::writeEditFile(const juce::File& editFile, bool markSaved)
{
    if (edit == nullptr || editFile == juce::File{} || editFile.isDirectory())
        return false;

    // A manual save never races a queued background autosave copy.
    if (pendingAutosaveWaiter)
        pendingAutosaveWaiter();

    if (!writeEditStateAtomically(editFile))
        return false;

    // The autosave copy must not repoint the live Edit: clip paths resolve against the
    // project file, and the next save would then treat the autosave folder as home.
    if (markSaved)
        edit->editFileRetriever = [editFile] { return editFile; };

    if (markSaved)
        edit->resetChangedStatus();

    return true;
}

std::unique_ptr<te::Edit> ProjectController::loadProjectBundle(const juce::File& bundleDir)
{
    const ScopedMessageTask task("open project");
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

    if (!editFile.existsAsFile() || editFile.getSize() <= 0)
        return nullptr;

    auto state = te::loadEditFromFile(*engine, editFile, te::ProjectItemRef(te::ProjectItemID {}));
    if (! state.isValid())
        return nullptr;

    const int putRight = song_repair::putRight(state);
    auto loaded = te::Edit::createEdit({ *engine, state, te::ProjectItemID::createNewID(te::ProjectID {}), te::Edit::EditRole::forEditing,
                                         nullptr, te::Edit::getDefaultNumUndoLevels(), [editFile] { return editFile; }, {} });
    if (loaded == nullptr)
        return nullptr;

    // Never auto-enable live monitoring on project load.
    loaded->playInStopEnabled = false;

   #if TRACKTION_ENABLE_ARA
    // Reconnect ARA clips to their plugin documents. The document holder is
    // created lazily, so a loaded edit needs an explicit first loadARAState().
    for (auto* track : te::getAudioTracks(*loaded)) {
        for (auto* clip : track->getClips()) {
            if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip)) {
                if (audio->isUsingARA())
                    audio->loadARAState();
            }
        }
    }
   #endif

    migrateLegacyTakeFolders(*loaded);
    PluginHostManager::tagLegacySafetyLimiter(*loaded);
    // Region automation used to live in a side tree and in projected track points.
    // Move it onto each clip's own automation curves, and drop the projected copies.
    AutomationController::migrateLegacyRegionAutomation(*loaded);
    // Track modes live on the track state, so the curve bypass is re-applied from them, region curves included.
    AutomationController(*loaded).refreshAllBypass();

    // Missing means the project predates versioning (0). See migrateProject for why that needs no data change.
    const int storedVersion = static_cast<int>(loaded->state.getProperty(kFormatVersionProp, 0));
    migrateProject(*loaded, storedVersion);

    // Old Session Player regions open as plain MIDI: their notes are kept and the player
    // state is removed. This runs on load, so it takes no undo step.
    const int convertedPlayers = LegacyPlayerRegions::convertToPlainMidi(*loaded);
    if (convertedPlayers != 0)
        juce::Logger::writeToLog("Converted " + juce::String(convertedPlayers)
                                 + " old player region(s) to plain MIDI");

    loadedFormatState = loaded->state;
    loadedFormatVersion = storedVersion;
    loadedFormatWarning = storedVersion > kProjectFormatVersion
                              ? juce::String("This project was saved by a newer Kantus (format ")
                                    + juce::String(storedVersion) + "). This build reads format "
                                    + juce::String(kProjectFormatVersion)
                                    + ", so some data may not load correctly."
                              : juce::String {};
    if (putRight > 0)
        loadedFormatWarning = juce::StringArray { loadedFormatWarning,
                                                  "This song's file is damaged. Kantus put " + juce::String(putRight)
                                                      + (putRight == 1 ? " value" : " values") + " right, so listen before you save it." }
                                  .joinIntoString("\n").trim();
    return loaded;
}

int ProjectController::getLoadedFormatVersion() const
{
    if (edit == nullptr || !(edit->state == loadedFormatState))
        return kProjectFormatVersion;

    return loadedFormatVersion;
}

juce::String ProjectController::getLoadedFormatWarning() const
{
    if (edit == nullptr || !(edit->state == loadedFormatState))
        return {};

    return loadedFormatWarning;
}

juce::StringArray ProjectController::collectMissingReferences(const te::Edit& editToScan)
{
    juce::StringArray missing;
    auto addUnique = [&missing](const juce::String& name) {
        if (name.isNotEmpty() && ! missing.contains(name))
            missing.add(name);
    };

    auto& editToUse = const_cast<te::Edit&>(editToScan);
    auto resolveStored = [&editToUse](const juce::String& stored) -> juce::File {
        if (stored.isEmpty())
            return {};
        if (juce::File::isAbsolutePath(stored))
            return juce::File(stored);
        if (editToUse.editFileRetriever) {
            const auto editFile = editToUse.editFileRetriever();
            if (editFile != juce::File{})
                return editFile.getParentDirectory().getChildFile(stored);
        }
        return juce::File::getCurrentWorkingDirectory().getChildFile(stored);
    };

    auto addMissingFile = [&](const juce::File& file, const juce::String& fallbackText) {
        if (file != juce::File{}) {
            if (! file.existsAsFile()) {
                auto name = file.getFileName();
                addUnique(name.isNotEmpty() ? name : file.getFullPathName());
            }
        } else if (fallbackText.isNotEmpty()) {
            addUnique(juce::File(fallbackText).getFileName());
        }
    };

    for (auto* track : te::getAudioTracks(editToScan)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const auto stored = waveClip->getSourceFileReference().source.get();
                auto resolved = waveClip->getOriginalFile();
                if (resolved == juce::File{} && stored.isNotEmpty())
                    resolved = resolveStored(stored);
                addMissingFile(resolved, stored);
            }
        }

        auto scanFolder = [&](juce::ValueTree folderTree) {
            if (! folderTree.isValid())
                return;
            auto takesTree = folderTree.getChildWithName(kTakesListNode);
            if (! takesTree.isValid())
                return;
            for (int i = 0; i < takesTree.getNumChildren(); ++i) {
                const auto stored = takesTree.getChild(i).getProperty(kTakeFileProp).toString();
                if (stored.isNotEmpty())
                    addMissingFile(resolveStored(stored), stored);
            }
        };

        auto foldersTree = track->state.getChildWithName(kTakeFoldersNode);
        if (foldersTree.isValid()) {
            for (int f = 0; f < foldersTree.getNumChildren(); ++f)
                scanFolder(foldersTree.getChild(f));
        }
        scanFolder(track->state.getChildWithName(kTakeFolderNode));
    }

    juce::Array<te::EditItemID> livePluginIds;
    auto scanPlugin = [&](te::Plugin* plugin) {
        if (plugin == nullptr)
            return;
        livePluginIds.add(plugin->itemID);
        if (plugin->isMissing()) {
            auto name = plugin->getName();
            if (name.isEmpty())
                name = plugin->getPluginType();
            addUnique(name.isNotEmpty() ? name : juce::String("Plugin"));
        }
    };

    auto scanSampler = [&](QuickSamplerPlugin& sampler) {
        const auto stored = sampler.getSamplePath();
        if (stored.isEmpty())
            return;
        const auto resolved = QuickSamplerPlugin::resolveSamplePath(editToScan, stored);
        addMissingFile(resolved, stored);
    };

    for (auto* track : te::getAllTracks(editToScan)) {
        if (track == nullptr)
            continue;

        for (auto* plugin : track->pluginList) {
            scanPlugin(plugin);
            if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
                scanSampler(*sampler);
        }
    }

    for (auto* plugin : editToUse.getMasterPluginList()) {
        scanPlugin(plugin);
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
            scanSampler(*sampler);
    }
    scanPlugin(editToUse.getMasterVolumePlugin().get()); // in no list

    // Plugin state nodes that never produced a live plugin are the ones Tracktion could
    // not create (unknown or unavailable plugin type).
    std::function<void(const juce::ValueTree&)> scanPluginState = [&](const juce::ValueTree& node) {
        if (! node.isValid())
            return;
        if (node.hasType(te::IDs::PLUGIN)) {
            const auto id = te::EditItemID::fromID(node);
            // A clip's effects are in no track's list either.
            if (! livePluginIds.contains(id) && editToUse.getPluginCache().getPluginFor(id) == nullptr) {
                auto name = node.getProperty(te::IDs::name).toString();
                if (name.isEmpty())
                    name = node.getProperty(te::IDs::type).toString();
                addUnique(name.isNotEmpty() ? name : juce::String("Plugin"));
            }
        }
        for (int i = 0; i < node.getNumChildren(); ++i)
            scanPluginState(node.getChild(i));
    };
    scanPluginState(editToScan.state);

    return missing;
}

juce::String ProjectController::formatMissingReferencesNotice(const juce::StringArray& names)
{
    if (names.isEmpty())
        return {};

    constexpr int kMaxNames = 5;
    juce::String list;
    const int shown = juce::jmin(kMaxNames, names.size());
    for (int i = 0; i < shown; ++i) {
        if (list.isNotEmpty())
            list << ", ";
        list << names[i];
    }

    juce::String message = "Some audio files or plugins could not be loaded: " + list;
    const int more = names.size() - shown;
    if (more > 0)
        message << " and " << juce::String(more) << " more";
    message << ".";
    return message;
}

juce::StringArray ProjectController::getMissingReferences() const
{
    return edit != nullptr ? collectMissingReferences(*edit) : juce::StringArray();
}

juce::String ProjectController::getMissingReferencesNotice() const
{
    return formatMissingReferencesNotice(getMissingReferences());
}

void ProjectController::migrateProject(te::Edit& editToMigrate, int fromVersion)
{
    // DS-M5 decision: automation curves store parameter units from version 1 on. The DeepSeek
    // pass already stores curve values in parameter units and migrates the old region automation
    // nodes on load (AutomationController::migrateLegacyRegionAutomation), so projects without a
    // version are read as version 1 data and version 0 needs no data change here.
    juce::ignoreUnused(editToMigrate);

    if (fromVersion >= kProjectFormatVersion)
        return;

    // Steps for versions above 0 go here, oldest first, each guarded by its version number.
}

bool ProjectController::exportWav(const juce::File& outWav, std::optional<te::TimeRange> range)
{
    return renderWavFile(outWav, range, nullptr);
}

bool ProjectController::renderWavFile(const juce::File& outWav,
                                      std::optional<te::TimeRange> range,
                                      std::atomic<bool>* cancelFlag)
{
    if (engine == nullptr || edit == nullptr || outWav == juce::File{})
        return false;

    if (edit->getTransport().isRecording())
        return false;

    if (suspendRuntimeBypass)
        suspendRuntimeBypass();
    ScopedRuntimeBypassGuard bypassGuard(resumeRuntimeBypass);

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

    const auto allTracks = te::getAllTracks(*edit);
    bool hasRenderableTrack = false;
    for (auto* track : allTracks) {
        if (track != nullptr && ! te::TrackList::isFixedTrack(track->state)) {
            hasRenderableTrack = true;
            break;
        }
    }
    if (! hasRenderableTrack)
        return false;

    const juce::File parentDir = outWav.getParentDirectory();
    if (parentDir != juce::File{} && !parentDir.exists() && !parentDir.createDirectory().wasOk())
        return false;

    // Render to a sibling temp file and publish only a complete render, so a failed or
    // cancelled render never destroys an existing target file.
    const auto tempWav = makeExportTempWav(outWav, "kantus-render-tmp");
    tempWav.deleteFile();

    auto publishTemp = [&]() {
        if (! tempWav.existsAsFile() || tempWav.getSize() <= 0) {
            tempWav.deleteFile();
            return false;
        }
        if (! tempWav.replaceFileIn(outWav)) {
            tempWav.deleteFile();
            return false;
        }
        return outWav.existsAsFile() && outWav.getSize() > 0;
    };

    // The engine's own renderToFile unmutes and solo-isolates the tracks it is given, so a mix made
    // with it has the muted ones in it. Every export takes the path below instead.
    if (juce::MessageManager::existsAndIsCurrentThread())
        te::TransportControl::stopAllTransports(*engine, false, true);

    bool rendered = false;
    try {
        const MessageThreadRenderStatus scopedRender(*edit);
        if (!scopedRender.isHeld()) {
            tempWav.deleteFile();
            return false;
        }

        te::Renderer::Parameters params(*edit);
        params.destFile = tempWav;
        params.audioFormat = engine->getAudioFileFormatManager().getWavFormat();
        params.bitDepth = kDefaultExportBitDepth;
        const double dmRate = engine->getDeviceManager().getSampleRate();
        const int dmBlock = engine->getDeviceManager().getBlockSize();
        params.sampleRateForAudio = (dmRate > 7000.0) ? dmRate : kDefaultFallbackSampleRate;
        params.blockSizeForAudio = (dmBlock > 0) ? dmBlock : kDefaultFallbackBlockSize;
        params.time = renderRange;
        params.usePlugins = true;
        params.useMasterPlugins = true;
        params.canRenderInMono = false;
        params.checkNodesForAudio = false;

        // Destroyed before the render status goes out of scope: a cancelled worker cannot hand
        // the graph back, so the task is parked for releaseOrphans() on the message thread.
        std::unique_ptr<te::Renderer::RenderTask> task;
        try {
            task = makeRenderTask("Export WAV", RenderTracks::wholeSong(), params, true);
            if (task == nullptr) {
                tempWav.deleteFile();
                return false;
            }

            // An async export can be cancelled from the message thread; the render job polls this
            // once per block and stops itself, leaving its graph for the message thread to release.
            if (cancelFlag != nullptr)
                task->setCancellationCheck([cancelFlag] {
                    return cancelFlag->load(std::memory_order_acquire);
                });

            while (task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
            }

            const bool cancelled = cancelFlag != nullptr
                                   && cancelFlag->load(std::memory_order_acquire);

            if (cancelled)
                tempWav.deleteFile();

            rendered = ! cancelled && tempWav.existsAsFile() && tempWav.getSize() > 0
                       && task->errorMessage.isEmpty();
        } catch (const std::exception&) {
            // The message thread refused the render because this thread is being asked to exit.
            rendered = false;
        }

        MessageThreadRenderStatus::orphanRenderTask(std::move(task));
    } catch (const std::exception&) {
        rendered = false;
    }

    if (! rendered) {
        tempWav.deleteFile();
        return false;
    }

    return publishTemp();
}

std::optional<te::TimeRange> ProjectController::getDefaultExportRange() const
{
    if (edit == nullptr)
        return std::nullopt;

    const auto& transport = edit->getTransport();
    if (!transport.looping.get())
        return std::nullopt;

    const auto loopRange = transport.getLoopRange();
    if (loopRange.getLength() <= te::TimeDuration::fromSeconds(0.0))
        return std::nullopt;

    return loopRange;
}

ProjectController::ExportResult ProjectController::exportWav(const juce::File& outWav, const ExportOptions& options)
{
    auto result = performExport(outWav, options, nullptr, nullptr);
    lastExportResult = result;
    return result;
}

ProjectController::ExportResult ProjectController::performExport(const juce::File& outWav,
                                                                 const ExportOptions& options,
                                                                 std::atomic<float>* progressOut,
                                                                 std::atomic<bool>* cancelFlag)
{
    ExportResult result;
    result.bitDepth = std::clamp(options.bitDepth, 16, 32);

    auto setProgress = [progressOut](float value) {
        if (progressOut != nullptr)
            progressOut->store(value, std::memory_order_release);
    };
    auto cancelled = [cancelFlag] {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
            return true;
        // Only the export worker holds an exit status. Other callers must not query it.
        return te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit();
    };

    if (engine == nullptr || edit == nullptr || outWav == juce::File{})
        return result;

    if (edit->getTransport().isRecording()) {
        result.error = "Stop recording before you bounce.";
        return result;
    }

    if (cancelled()) {
        result.error = "Cancelled";
        return result;
    }

    const int targetBitDepth = std::clamp(options.bitDepth, 16, 32);
    const auto exportRange = options.range.has_value()
                                 ? options.range
                                 : getDefaultExportRange();

    // Render a lossless intermediate, then apply gain and quantization once. This
    // keeps normalize and dither independent of the engine's built-in 24-bit path.
    const auto intermediate = outWav.getSiblingFile(outWav.getFileNameWithoutExtension()
                                                    + ".kantus-export-tmp.wav");
    intermediate.deleteFile();

    setProgress(0.05f);
    if (!renderWavFile(intermediate, exportRange, cancelFlag)) {
        intermediate.deleteFile();
        result.error = cancelled() ? "Cancelled" : "Render failed";
        return result;
    }
    setProgress(0.85f);

    if (cancelled()) {
        intermediate.deleteFile();
        result.error = "Cancelled";
        return result;
    }

    auto buffer = juce::AudioBuffer<float>();
    double sourceSampleRate = 44100.0;
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(intermediate));
        if (reader == nullptr || reader->lengthInSamples <= 0) {
            intermediate.deleteFile();
            result.error = "Could not read the rendered audio";
            return result;
        }

        sourceSampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
        buffer.setSize(static_cast<int>(reader->numChannels),
                       static_cast<int>(reader->lengthInSamples),
                       false, true, false);
        if (!reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true)) {
            intermediate.deleteFile();
            result.error = "Could not read the rendered audio";
            return result;
        }
    }

    intermediate.deleteFile();

    const float peakBefore = buffer.getMagnitude(0, buffer.getNumSamples());
    if (options.normalize && peakBefore > 1.0e-6f) {
        const float ceilingDb = static_cast<float>(std::clamp(options.normalizeCeilingDb, -30.0, 0.0));
        const float ceiling = juce::Decibels::decibelsToGain(ceilingDb);
        const float gain = ceiling / peakBefore;
        buffer.applyGain(gain);
        result.normalized = true;
    }

    // TPDF dither only matters when quantising down to 16 bit PCM.
    const bool reducedTo16 = targetBitDepth <= 16;
    if (options.dither && reducedTo16) {
        juce::Random random(0x4b616e74);
        constexpr float lsb = 1.0f / 32768.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            auto* samples = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i) {
                const float noise = (random.nextFloat() - random.nextFloat()) * lsb;
                samples[i] = std::clamp(samples[i] + noise, -1.0f, 1.0f);
            }
        }
        result.dithered = true;
    }

    result.peakDb = juce::Decibels::gainToDecibels(buffer.getMagnitude(0, buffer.getNumSamples()), -100.0f);

    // Write the final file to a sibling temp and publish it atomically only after the
    // writer succeeded, so a failure never destroys an existing target file.
    const auto finalTemp = makeExportTempWav(outWav, "kantus-export-out-tmp");
    finalTemp.deleteFile();

    auto fileStream = finalTemp.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk()) {
        finalTemp.deleteFile();
        result.error = "Could not open the target file";
        return result;
    }

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(sourceSampleRate)
                                          .withNumChannels(buffer.getNumChannels())
                                          .withBitsPerSample(targetBitDepth));
    if (writer == nullptr) {
        finalTemp.deleteFile();
        result.error = "Could not create the WAV writer";
        return result;
    }

    const bool written = writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    writer.reset();

    if (written && finalTemp.existsAsFile() && finalTemp.getSize() > 0) {
        if (! finalTemp.replaceFileIn(outWav)) {
            finalTemp.deleteFile();
            result.error = "Could not replace the target file";
            return result;
        }
        result.success = outWav.existsAsFile() && outWav.getSize() > 0;
    } else {
        finalTemp.deleteFile();
    }

    if (!result.success)
        result.error = "Could not write the target file";

    setProgress(1.0f);
    return result;
}

bool ProjectController::exportWavAsync(const juce::File& outWav,
                                       const ExportOptions& options,
                                       std::function<void(const ExportResult&)> callback)
{
    if (exportRunning.exchange(true, std::memory_order_acq_rel))
        return false;

    // One render at a time across the session, including the agent's render.export.
    if (tryClaimRender != nullptr && ! tryClaimRender()) {
        exportRunning.store(false, std::memory_order_release);
        return false;
    }

    exportClaimedRender = tryClaimRender != nullptr;

    // The previous worker has already delivered its result, so this only reaps it.
    stopExportThread();

    exportCancelRequested.store(false, std::memory_order_release);
    exportProgress.store(0.0f, std::memory_order_release);
    exportRanOffMessageThread.store(false, std::memory_order_release);

    // The worker waits on the gate until its exit status is registered, so a cancel that arrives
    // early is never lost.
    auto startGate = std::make_shared<juce::WaitableEvent>();
    auto alive = exportAliveToken;
    exportThread = std::thread([this, outWav, options, callback = std::move(callback), alive, startGate]() mutable {
        startGate->wait();

        exportRanOffMessageThread.store(
            !juce::MessageManager::existsAndIsCurrentThread(), std::memory_order_release);

        auto result = performExport(outWav, options, &exportProgress, &exportCancelRequested);

        auto deliver = [this, alive, result, callback = std::move(callback)]() mutable {
            if (!alive->load(std::memory_order_acquire))
                return;

            lastExportResult = result;
            exportRunning.store(false, std::memory_order_release);

            // The suspension was taken on the message thread, so it is released here too.
            // A cancel path that already resumed makes this a no-op in the host's counter.
            if (resumeRuntimeBypass)
                resumeRuntimeBypass();

            if (exportClaimedRender && releaseRenderClaim != nullptr) {
                releaseRenderClaim();
                exportClaimedRender = false;
            }

            if (callback)
                callback(result);
        };

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
            juce::MessageManager::callAsync(std::move(deliver));
        else
            deliver();
    });

    exportThreadExitStatus.emplace(exportThread.get_id());

    // The worker renders with the Low Latency bypass suspended, but the bypass writes plugin
    // state and walks the host's bypass list, which only the message thread may do. Suspend
    // here, around the whole worker lifetime, so the inner render guard only nests.
    if (suspendRuntimeBypass)
        suspendRuntimeBypass();

    startGate->signal();

    return true;
}

void ProjectController::cancelExport()
{
    exportCancelRequested.store(true, std::memory_order_release);
}

void ProjectController::stopExportThread()
{
    if (exportThread.joinable()) {
        // Without an exit status a worker blocked on the message thread would never return.
        if (exportThreadExitStatus.has_value())
            te::signalThreadShouldExit(exportThread.get_id());
        exportThread.join();
    }

    exportThreadExitStatus.reset();
}

void ProjectController::cancelAndWaitForExport()
{
    // Rotate the liveness token before joining. The cancelled worker keeps the old token, so a
    // delivery it posts after the join can no longer touch this controller or the next export.
    const auto cancelledToken = exportAliveToken;
    cancelledToken->store(false, std::memory_order_release);
    exportAliveToken = std::make_shared<std::atomic<bool>>(true);

    // Only an export that actually started took the Low Latency suspension, and a worker that
    // already delivered cleared this flag and resumed itself.
    const bool wasRunning = exportRunning.exchange(false, std::memory_order_acq_rel);

    exportCancelRequested.store(true, std::memory_order_release);
    stopExportThread();
    MessageThreadRenderStatus::releaseOrphans();

    if (wasRunning && resumeRuntimeBypass)
        resumeRuntimeBypass();

    if (wasRunning && exportClaimedRender && releaseRenderClaim != nullptr) {
        releaseRenderClaim();
        exportClaimedRender = false;
    }
}

bool ProjectController::undo()
{
    const ScopedMessageTask task("undo");
    if (! canUndo())
        return false;

    if (edit->getTransport().isRecording() && endRecording) {
        const auto before = undo::makeHistoryPositionSignature(edit->getUndoManager());
        endRecording();
        if (undo::makeHistoryPositionSignature(edit->getUndoManager()) == before)
            return true; // nothing was recorded, and what came before stays
    }

    undo::step(*edit, [this] { edit->undo(); return true; });
    return true;
}

bool ProjectController::redo()
{
    const ScopedMessageTask task("redo");
    if (! canRedo())
        return false;

    undo::step(*edit, [this] { edit->redo(); return true; });
    return true;
}

void ProjectController::undoCurrentTransactionOnly()
{
    if (edit == nullptr)
        return;

    undo::step(*edit, [this] { return edit->getUndoManager().undoCurrentTransactionOnly(); });
}

bool ProjectController::canUndo() const
{
    return edit != nullptr && (edit->getUndoManager().canUndo() || edit->getTransport().isRecording());
}

bool ProjectController::canRedo() const
{
    return edit != nullptr && edit->getUndoManager().canRedo() && ! edit->getTransport().isRecording();
}

juce::String ProjectController::getUndoDescription() const
{
    if (edit == nullptr)
        return {};

    return edit->getUndoManager().getUndoDescription();
}

namespace {

double clipBeatStart(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

double clipBeatEnd(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getEnd()).inBeats();
}

} // namespace

void ProjectController::splitClipsAtPlayhead(const juce::Array<te::Clip*>& clips)
{
    if (edit == nullptr || clips.isEmpty())
        return;

    splitClipsAt(clips, edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats(), "Split at Playhead");
}

bool ProjectController::splitClipsAt(const juce::Array<te::Clip*>& clips, double beat, const juce::String& undoName)
{
    if (edit == nullptr)
        return false;

    const auto splitTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
    const auto edgeMargin = te::TimeDuration::fromSeconds(kSplitEdgeMarginSec);

    struct SplitTarget {
        te::Clip::Ptr clip;
        te::Track* track = nullptr;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };

    std::vector<SplitTarget> targets;
    std::set<std::pair<te::AudioTrack*, juce::String>> folders;
    for (auto* clip : clips) {
        if (clip == nullptr)
            continue;
        // A clip that plays takes stands for its folder.
        if (isTakeCompClip(*clip)) {
            if (auto* track = dynamic_cast<te::AudioTrack*>(clip->getClipTrack()))
                if (const auto folder = getTakeFolder(*track, clip->state.getProperty(kTakeFolderIdProp).toString());
                    folder.has_value() && beat > folder->startBeat + kBeatEpsilon && beat < folder->endBeat - kBeatEpsilon)
                    folders.emplace(track, folder->id);
            continue;
        }
        const auto pos = clip->getPosition();
        if (splitTime > pos.getStart() + edgeMargin && splitTime < pos.getEnd() - edgeMargin) {
            targets.push_back({
                te::Clip::Ptr(clip),
                clip->getTrack(),
                clipBeatStart(*edit, *clip),
                clipBeatEnd(*edit, *clip)
            });
        }
    }

    if (targets.empty() && folders.empty())
        return false;

    undo::beginTransaction(*edit, undoName);
    undo::BatchScope batch;
    for (const auto& [track, id] : folders)
        splitTakeFolder(*track, id, beat);
    for (auto& entry : targets) {
        if (entry.clip == nullptr)
            continue;
        // Region automation is clip-local and Tracktion copies it on split.
        if (auto* track = entry.clip->getClipTrack())
            track->splitClip(*entry.clip, splitTime);
    }
    return true;
}

te::Clip* ProjectController::importAudioFile(te::AudioTrack& track, const juce::File& file, double startBeat)
{
    if (edit == nullptr || engine == nullptr || !file.existsAsFile())
        return nullptr;

    const te::AudioFile audioFile(*engine, file);
    const double lengthSeconds = audioFile.getLength();
    if (lengthSeconds <= 0.0)
        return nullptr;

    const auto startTime = edit->tempoSequence.toTime(
        te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat)));
    const auto range = te::TimeRange(startTime, startTime + te::TimeDuration::fromSeconds(lengthSeconds));

    undo::beginTransaction(*edit, "Import Audio");
    auto clip = te::insertWaveClip(track,
                                   file.getFileNameWithoutExtension(),
                                   file,
                                   te::ClipPosition { range, {} },
                                   te::DeleteExistingClips::no);
    if (clip == nullptr)
        return nullptr;

    clip->state.setProperty(juce::Identifier("kantusSourceFile"), file.getFullPathName(),
                            &edit->getUndoManager());

    return clip.get();
}

te::Clip* ProjectController::duplicateClip(te::Clip& clip)
{
    if (edit == nullptr)
        return nullptr;

    undo::beginTransaction(*edit, "Duplicate Region");
    auto dup = te::duplicateClip(clip);
    if (dup == nullptr)
        return nullptr;

    // te::duplicateClip copies the clip's automation curves with it, so region
    // automation needs no extra work here.
    RegionController::moveTo(*dup, clipBeatEnd(*edit, clip));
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

    undo::beginTransaction(*edit, "Set Region Fades");
    clip.setFadeIn(te::TimeDuration::fromSeconds(clampedIn));
    clip.setFadeOut(te::TimeDuration::fromSeconds(clampedOut));
}

void ProjectController::setClipLooping(te::Clip& clip, bool enabled, te::TimeDuration totalLength)
{
    if (edit == nullptr)
        return;

    undo::beginTransaction(*edit, enabled ? "Loop Region" : "Stop Looping");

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
                const auto startBeat = te::toPosition(midiClip->getOffsetInBeats());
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
        te::AudioTrack* track = nullptr;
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
        valid.push_back({ clip, ownerTrack, startBeat, safeTrackIdx });
    }

    if (valid.empty())
        return false;

    // A single clip keeps its exact start. A multi-clip section anchors on the bar that holds
    // its earliest clip, so a snare pickup on beat 4.5 stays on 4.5 when the chorus is pasted
    // at bar 33 instead of sliding to the bar line.
    double anchorBeat = earliestBeat;

    if (valid.size() > 1) {
        const auto earliestTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(earliestBeat));
        const auto barsBeats = edit->tempoSequence.toBarsAndBeats(earliestTime);
        anchorBeat = edit->tempoSequence.toBeats(te::tempo::BarsAndBeats { .bars = barsBeats.bars }).inBeats();
        anchorBeat = std::min(anchorBeat, earliestBeat);
    }

    clipClipboard.clear();
    clipClipboard.reserve(valid.size());

    for (const auto& item : valid) {
        CopiedClipEntry entry;
        entry.state = item.clip->state.createCopy();
        // What takes play is pasted as a region of its own.
        entry.state.removeProperty(kTakeCompClipProp, nullptr);
        entry.state.removeProperty(kTakeFolderIdProp, nullptr);
        entry.relativeStartBeats = item.startBeat - anchorBeat;
        entry.relativeTrackOffset = std::max(0, item.trackIndex - minTrackIndex);
        entry.sourceTrackId = item.track != nullptr ? item.track->itemID : te::EditItemID {};
        entry.sourceTrackOrderIndex = item.trackIndex;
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
    for (auto* clip : clips)
        if (clip != nullptr && &clip->edit == edit)
            toRemove.add(te::Clip::Ptr(clip));

    if (toRemove.isEmpty())
        return false;

    undo::beginTransaction(*edit, "Cut Regions");
    undo::BatchScope batch;
    for (auto& clipPtr : toRemove) {
        if (clipPtr == nullptr)
            continue;
        if (const auto [track, folderId] = takesPlayedBy(*clipPtr); folderId.isNotEmpty())
            deleteTakeFolder(*track, folderId);
        else if (clipPtr->getClipTrack() != nullptr)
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

    double baseBeat = std::max(0.0, playheadBeat);
    const auto allTracks = te::getAudioTracks(*edit);

    // From a bar line on, a section keeps its place in the bar. From anywhere else it has no bar to
    // keep to, and starts where the playhead is.
    const auto inBar = edit->tempoSequence.toBarsAndBeats(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(baseBeat))).beats.inBeats();
    if (inBar > 0.01 && inBar < edit->tempoSequence.getTimeSigAt(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(baseBeat))).numerator - 0.01) {
        double first = std::numeric_limits<double>::max();
        for (const auto& entry : clipClipboard)
            first = std::min(first, entry.relativeStartBeats);
        baseBeat -= first;
    }

    auto isCompatible = [](const te::AudioTrack& track, bool clipIsMidi) {
        if (isAuxBusTrack(track))
            return false;
        return isMidiTrack(track) == clipIsMidi;
    };

    auto findTrackById = [&allTracks](te::EditItemID id) -> te::AudioTrack* {
        for (auto* track : allTracks)
            if (track != nullptr && track->itemID == id)
                return track;
        return nullptr;
    };

    // Two or more source tracks means the clipboard holds a section, not a single-track block.
    std::vector<te::EditItemID> distinctSourceIds;
    for (const auto& entry : clipClipboard) {
        if (std::find(distinctSourceIds.begin(), distinctSourceIds.end(), entry.sourceTrackId)
            == distinctSourceIds.end())
            distinctSourceIds.push_back(entry.sourceTrackId);
    }

    const bool isMultiTrackSection = distinctSourceIds.size() >= 2;

    undo::beginTransaction(*edit, isMultiTrackSection ? "Paste Section" : "Paste Regions");

    for (const auto& entry : clipClipboard) {
        te::AudioTrack* destTrack = nullptr;

        if (isMultiTrackSection) {
            // A section always returns to the tracks it came from, whatever the selection is.
            destTrack = findTrackById(entry.sourceTrackId);

            if (destTrack == nullptr && entry.sourceTrackOrderIndex >= 0
                && entry.sourceTrackOrderIndex < allTracks.size())
                destTrack = allTracks.getUnchecked(entry.sourceTrackOrderIndex);

            if (destTrack == nullptr) {
                // The source track was deleted; land on the first compatible track instead of
                // losing the clip.
                for (auto* candidate : allTracks) {
                    if (candidate != nullptr && isCompatible(*candidate, entry.isMidi)) {
                        destTrack = candidate;
                        break;
                    }
                }
            }
        } else {
            // A single-track copy prefers the selected track but never drops MIDI clips just
            // because an audio track happens to be highlighted.
            if (isCompatible(targetTrack, entry.isMidi))
                destTrack = &targetTrack;
            else
                destTrack = findTrackById(entry.sourceTrackId);

            if (destTrack != nullptr && !isCompatible(*destTrack, entry.isMidi))
                destTrack = nullptr;
        }

        if (destTrack == nullptr)
            continue;

        const double pasteBeat = std::max(0.0, baseBeat + entry.relativeStartBeats);

        auto copy = te::ClipCopy::fromClipboardState(entry.state.createCopy(), false).withNewItemID(*edit);
        if (auto* pasted = te::insertClipCopy(*destTrack, copy)) {
            RegionController::moveTo(*pasted, pasteBeat);
            pastedIds.push_back(pasted->itemID);
        }
    }

    return pastedIds;
}

std::vector<te::EditItemID> ProjectController::repeatClips(const juce::Array<te::Clip*>& clips, const juce::String& undoName)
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

    undo::beginTransaction(*edit, undoName);
    undo::BatchScope batch;
    std::set<juce::String> foldersDone;

    for (const auto& src : targets) {
        if (const auto [track, folderId] = takesPlayedBy(*src.clip); folderId.isNotEmpty()) {
            if (! foldersDone.insert(folderId).second)
                continue;
            const auto copied = copyTakeFolder(*track, folderId, spanBeats);
            for (auto* clip : track->getClips())
                if (copied.isNotEmpty() && takesPlayedBy(*clip).second == copied)
                    createdIds.push_back(clip->itemID);
            continue;
        }
        const double newStartBeat = std::max(0.0, src.startBeat + spanBeats);
        auto copy = te::ClipCopy::fromClip(*src.clip).withNewItemID(*edit);
        if (auto* created = te::insertClipCopy(*src.track, copy)) {
            RegionController::moveTo(*created, newStartBeat);
            createdIds.push_back(created->itemID);
        }
    }

    return createdIds;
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

    undo::beginTransaction(*edit, "Mute Regions");
    for (auto& clipPtr : targets) {
        if (clipPtr != nullptr)
            clipPtr->setMuted(anyUnmuted);
    }
}

namespace {

/** The regions of one track that become one, first to last. */
struct RegionsToJoin {
    te::AudioTrack* track = nullptr;
    std::vector<te::Clip*> regions;
    juce::File audio; // the recordings played into one file

    te::TimeRange range() const
    {
        auto whole = regions.front()->getPosition().time;
        for (const auto* region : regions)
            whole = whole.getUnionWith(region->getPosition().time);
        return whole;
    }
};

juce::String whyNotJoined(const ProjectController& controller, const RegionsToJoin& join)
{
    const auto trackName = join.track->getName();
    if (FreezeController::isFrozen(*join.track))
        return trackName + " is frozen. Unfreeze it first.";

    for (auto* region : join.regions) {
        const auto name = region->getName();
        if (controller.takesPlayedBy(*region).second.isNotEmpty())
            return name + " still has its takes. Choose Flatten Takes into Regions first.";
        if (region->isMuted())
            return name + " is muted. Unmute it first, or leave it out.";
        for (const auto* curve : { "volume", "pan" })
            if (! AutomationController::getRegionPoints(*region, curve).empty())
                return name + " has a " + curve + " curve of its own, which joining would lose.";
        if (const auto* recording = dynamic_cast<te::WaveAudioClip*>(region);
            recording != nullptr && ! recording->getOriginalFile().existsAsFile())
            return "The recording of " + name + " is missing.";
    }

    if (! join.regions.front()->isMidi() && ! join.track->shouldBePlayed())
        return trackName + " is silent now. Let it sound first, so that Kantus can join its recordings.";
    return {};
}

/** Plays recordings into one file, as the regions sound before the track's effects and fader. */
bool renderJoined(te::Edit& edit, RegionsToJoin& join)
{
    join.audio = edit.engine.getEngineBehaviour().getFileForNewAudioRecording(*join.track, ".wav");
    const auto deviceRate = edit.engine.getDeviceManager().getSampleRate();

    te::Renderer::Parameters params(edit);
    params.destFile = join.audio;
    params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
    params.bitDepth = 32; // a region may go over 0 dB
    params.sampleRateForAudio = std::isfinite(deviceRate) && deviceRate >= 8000.0 ? deviceRate : 48000.0;
    params.blockSizeForAudio = 512;
    params.time = join.range();
    params.usePlugins = false;
    params.useMasterPlugins = false;
    params.canRenderInMono = true;
    params.checkNodesForAudio = false;
    for (auto* region : join.regions)
        params.allowedClips.add(region);

    bool rendered = false;
    try {
        const MessageThreadRenderStatus status(edit);
        const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
        if (const auto task = status.isHeld() ? makeRenderTask("Join Regions", { join.track }, params) : nullptr) {
            while (task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
            }
            rendered = task->errorMessage.isEmpty();
        }
    } catch (const std::exception&) {
    }

    if (rendered && te::AudioFile(edit.engine, join.audio).isValid())
        return true;
    join.audio.deleteFile();
    return false;
}

te::Clip::Ptr insertJoinedNotes(const RegionsToJoin& join)
{
    auto& edit = join.track->edit;
    const auto range = join.range();
    const double origin = edit.tempoSequence.toBeats(range.getStart()).inBeats();
    std::vector<MidiBatchNote> notes;
    std::vector<MidiBatchController> controllers;

    for (auto* region : join.regions) {
        auto& midi = static_cast<te::MidiClip&>(*region);
        te::MidiList played(playedSequence(midi), nullptr);
        const double at = midi.getStartBeat().inBeats() - origin;
        const double length = midi.getLengthInBeats().inBeats();

        for (auto* note : played.getNotes()) {
            const double start = note->getStartBeat().inBeats();
            if (start >= length - kBeatEpsilon)
                continue;
            MidiBatchNote out;
            out.pitch = note->getNoteNumber();
            out.startBeat = at + start;
            out.lengthBeats = std::min(note->getLengthBeats().inBeats(), length - start);
            out.velocity = note->getVelocity();
            out.colour = note->getColour();
            out.muted = note->isMute();
            notes.push_back(out);
        }

        for (auto* event : played.getControllerEvents()) {
            if (event->getBeatPosition().inBeats() >= length - kBeatEpsilon)
                continue;
            MidiBatchController out;
            out.beat = at + event->getBeatPosition().inBeats();
            out.type = event->getType();
            out.value = event->getControllerValue();
            out.metadata = event->getMetadata();
            out.hasMetadata = true;
            controllers.push_back(out);
        }
    }

    auto merged = join.track->insertMIDIClip(join.regions.front()->getName(), range, nullptr);
    if (merged == nullptr)
        return {};

    MidiBatchWriteOptions options;
    options.replaceNotes = true;
    options.replaceControllers = true;
    options.keepSysex = true;
    options.midiChannel = static_cast<te::MidiClip*>(join.regions.front())->getMidiChannel();
    writeMidiBatchToClip(*merged, notes, controllers, options, &edit.getUndoManager());
    return merged;
}

} // namespace

ProjectController::JoinResult ProjectController::joinClips(const juce::Array<te::Clip*>& clips)
{
    JoinResult result;
    if (edit == nullptr)
        return result;

    std::vector<RegionsToJoin> joins;
    for (auto* track : te::getAudioTracks(*edit)) {
        RegionsToJoin notes { track, {}, {} }, recordings { track, {}, {} };
        for (auto* clip : track->getClips()) {
            if (! clips.contains(clip))
                continue;
            if (clip->isMidi())
                notes.regions.push_back(clip);
            else if (dynamic_cast<te::WaveAudioClip*>(clip) != nullptr)
                recordings.regions.push_back(clip);
        }

        for (auto* join : { &notes, &recordings }) {
            if (join->regions.size() < 2)
                continue;
            std::stable_sort(join->regions.begin(), join->regions.end(), [](const te::Clip* a, const te::Clip* b) {
                return a->getPosition().getStart() < b->getPosition().getStart();
            });
            if (result.problem = whyNotJoined(*this, *join); result.problem.isNotEmpty())
                return result;
            joins.push_back(std::move(*join));
        }
    }

    if (joins.empty()) {
        result.problem = "Select two or more regions of one track to join them.";
        return result;
    }

    const auto isAudio = [](const RegionsToJoin& join) { return ! join.regions.front()->isMidi(); };
    if (std::any_of(joins.begin(), joins.end(), isAudio)) {
        auto& transport = edit->getTransport();
        if (transport.isRecording()) {
            result.problem = "Stop recording first.";
            return result;
        }
        if (transport.isPlaying())
            transport.stop(false, false);
    }

    for (auto& join : joins)
        if (isAudio(join) && ! renderJoined(*edit, join)) {
            for (auto& made : joins)
                if (made.audio != juce::File())
                    made.audio.deleteFile();
            result.problem = "The recordings of " + join.track->getName() + " could not be joined.";
            return result;
        }

    undo::beginTransaction(*edit, "Join Regions");
    undo::BatchScope batch;

    for (auto& join : joins) {
        auto* first = join.regions.front();
        const te::Clip::Ptr made = isAudio(join)
                                       ? te::Clip::Ptr(join.track->insertWaveClip(first->getName(), join.audio,
                                                                                te::ClipPosition { join.range(), {} }, false))
                                       : insertJoinedNotes(join);
        if (made == nullptr)
            continue;
        if (first->state.hasProperty(te::IDs::colour))
            made->setColour(first->getColour());
        for (auto* region : join.regions)
            region->removeFromParent();
        result.regions.push_back(made->itemID);
    }

    return result;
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

    undo::beginTransaction(*edit, "Nudge Regions");
    undo::BatchScope batch;
    std::set<juce::String> foldersDone;
    for (auto& clipPtr : targets) {
        if (clipPtr == nullptr || clipPtr->getClipTrack() == nullptr)
            continue;
        if (const auto [track, folderId] = takesPlayedBy(*clipPtr); folderId.isNotEmpty()) {
            if (const auto folder = getTakeFolder(*track, folderId); folder.has_value() && foldersDone.insert(folderId).second)
                shiftTakeFolder(*track, folderId, std::max(-folder->startBeat, beatDelta));
            continue;
        }
        RegionController::moveTo(*clipPtr, clipBeatStart(*edit, *clipPtr) + beatDelta);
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
    juce::String targetFolderId = findOverlappingTakeFolderId(
        track, clampedStart, clampedStart + resolvedLengthBeats, TakeFolderKind::audio);
    if (targetFolderId.isEmpty()) {
        const auto existing = getTakeFolders(track);
        for (const auto& folder : existing) {
            if (folder.kind == TakeFolderKind::audio) {
                targetFolderId = folder.id;
                break;
            }
        }
    }

    TakeInfo take;
    take.name = label.trim();
    take.audioFile = wavFile;
    take.startBeat = clampedStart;
    take.lengthBeats = resolvedLengthBeats;
    addTakeToRegionFolder(track, targetFolderId, take, TakeFolderKind::audio, true, true);
}

int ProjectController::getTakeCount(const te::AudioTrack& track) const
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return 0;

    return static_cast<int>(folders.front().takes.size());
}

std::vector<ProjectController::TakeInfo> ProjectController::getTakes(const te::AudioTrack& track) const
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return {};

    return folders.front().takes;
}

std::vector<ProjectController::CompSegment> ProjectController::getCompSegments(const te::AudioTrack& track) const
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return {};

    return folders.front().compSegments;
}

bool ProjectController::isTakeFolderExpanded(const te::AudioTrack& track) const
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return false;

    return folders.front().expanded;
}

void ProjectController::setTakeFolderExpanded(te::AudioTrack& track, bool expanded)
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return;

    setTakeFolderExpanded(track, folders.front().id, expanded);
}

void ProjectController::syncTakeFolderPlayableClips(te::AudioTrack& track,
                                                    const juce::String& folderId,
                                                    double crossfadeSeconds)
{
    if (edit == nullptr)
        return;

    const auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return;

    const auto folder = buildTakeFolderInfo(folderTree, folderId);
    const auto& takes = folder.takes;
    const auto& segments = folder.compSegments;
    const auto folders = getTakeFolders(track);

    bool hasValidContent = false;
    if (folder.kind == TakeFolderKind::midi) {
        for (const auto& seg : segments) {
            if (seg.takeIndex >= 0 && seg.takeIndex < static_cast<int>(takes.size())) {
                hasValidContent = true;
                break;
            }
        }
    } else {
        for (const auto& seg : segments) {
            if (seg.takeIndex >= 0 && seg.takeIndex < static_cast<int>(takes.size())) {
                if (takes[static_cast<std::size_t>(seg.takeIndex)].audioFile.existsAsFile()) {
                    hasValidContent = true;
                    break;
                }
            }
        }
    }

    if (!hasValidContent)
        return;

    // Remove previously synced comp preview clips belonging to this folder only.
    juce::Array<te::Clip::Ptr> oldPreviewClips;
    for (auto* clip : track.getClips()) {
        if (clip == nullptr || !static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false)))
            continue;

        const juce::String clipFolderId = clip->state.getProperty(kTakeFolderIdProp).toString();
        if (clipFolderId == folder.id || (clipFolderId.isEmpty() && folders.size() <= 1))
            oldPreviewClips.add(te::Clip::Ptr(clip));
    }
    // What was muted stays so, as long as the same take plays there.
    struct Silent {
        juce::String name;
        te::TimeRange range;
    };
    std::vector<Silent> silent;
    for (auto& oldClip : oldPreviewClips) {
        if (oldClip != nullptr) {
            if (oldClip->isMuted())
                silent.push_back({ oldClip->getName(), oldClip->getEditTimeRange() });
            oldClip->removeFromParent();
        }
    }
    const auto keepSilent = [&silent](te::Clip& clip) {
        const auto range = clip.getEditTimeRange();
        for (const auto& old : silent)
            if (old.name == clip.getName() && old.range.getIntersectionWith(range).getLength() * 2.0 > range.getLength())
                clip.setMuted(true);
    };

    const auto& ts = edit->tempoSequence;
    auto& um = edit->getUndoManager();
    const double safeCrossfade = std::max(0.0, crossfadeSeconds);

    for (const auto& seg : segments) {
        if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(takes.size()))
            continue;

        const auto& take = takes[static_cast<std::size_t>(seg.takeIndex)];
        const auto segStartTime = ts.toTime(te::BeatPosition::fromBeats(seg.startBeat));
        const auto segEndTime = ts.toTime(te::BeatPosition::fromBeats(seg.endBeat));
        const auto segLen = segEndTime - segStartTime;
        if (segLen <= te::Clip::minimumLength)
            continue;

        const juce::String clipName = take.name.isNotEmpty()
                                          ? (take.name + " (Comp)")
                                          : ("Take " + juce::String(seg.takeIndex + 1) + " (Comp)");

        if (folder.kind == TakeFolderKind::midi) {
            auto clip = track.insertMIDIClip(clipName, { segStartTime, segEndTime }, nullptr);
            if (clip != nullptr) {
                if (take.midiSequence.isValid()) {
                    const te::MidiList srcList(take.midiSequence, nullptr);
                    copyMidiSegmentIntoList(srcList, take.startBeat, seg.startBeat, seg.endBeat,
                                            clip->getSequence(), &um);
                }
                clip->state.setProperty(kTakeCompClipProp, true, &um);
                clip->state.setProperty(kTakeFolderIdProp, folder.id, &um);
                keepSilent(*clip);
            }
            continue;
        }

        if (!take.audioFile.existsAsFile())
            continue;

        const auto takeOriginTime = ts.toTime(te::BeatPosition::fromBeats(take.startBeat));
        const auto offset = te::TimeDuration::fromSeconds(take.sourceOffsetSeconds)
                            + std::max(te::TimeDuration::fromSeconds(0.0), segStartTime - takeOriginTime);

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
            if (take.gainDb != 0.0f)
                clip->setGainDB(take.gainDb);
            clip->state.setProperty(kTakeCompClipProp, true, &um);
            clip->state.setProperty(kTakeFolderIdProp, folder.id, &um);
            keepSilent(*clip);
        }
    }
}

void ProjectController::applyQuickSwipeComp(te::AudioTrack& track,
                                            int takeIndex,
                                            double startBeat,
                                            double endBeat)
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return;

    applyQuickSwipeComp(track, folders.front().id, takeIndex, startBeat, endBeat, true);
}

bool ProjectController::flattenTakeFolder(te::AudioTrack& track, double crossfadeSeconds)
{
    const auto folders = getTakeFolders(track);
    if (folders.empty())
        return false;

    return flattenTakeFolder(track, folders.front().id, crossfadeSeconds);
}

void ProjectController::playNewestLap(te::AudioTrack& track, const juce::String& folderId, int newTakes, double recordedSeconds)
{
    const auto folder = getTakeFolder(track, folderId);
    if (! folder.has_value() || folder->takes.empty())
        return;

    const auto& sequence = edit->tempoSequence;
    const int newest = static_cast<int>(folder->takes.size()) - 1;
    const auto& take = folder->takes.back();
    const double start = take.startBeat, end = take.startBeat + take.lengthBeats;
    const auto startTime = sequence.toTime(te::BeatPosition::fromBeats(start));
    const double stopped = sequence.toBeats(startTime + te::TimeDuration::fromSeconds(recordedSeconds)).inBeats();

    if (newTakes < 2 || stopped > end - 0.25) {
        applyQuickSwipeComp(track, folderId, newest, start, end, false);
        return;
    }

    // On a beat, so the hand reaching for the space bar isn't heard.
    const auto& meter = sequence.getTimeSigAt(startTime);
    const double bar = meter.numerator.get() * 4.0 / juce::jmax(1, meter.denominator.get());
    const double until = start + std::floor(stopped - start + 0.01);
    applyQuickSwipeComp(track, folderId, newest - 1, start, end, false);
    if (until - start >= bar - kBeatEpsilon)
        applyQuickSwipeComp(track, folderId, newest, start, until, false);
}

bool ProjectController::ingestRecordedClips(te::AudioTrack& track,
                                            const juce::Array<te::Clip*>& recordedClips,
                                            bool wasCycleRecording,
                                            bool openTransaction)
{
    if (edit == nullptr || isAuxBusTrack(track) || recordedClips.isEmpty())
        return false;

    auto& um = edit->getUndoManager();
    auto beginTxn = [this, &um, openTransaction](const juce::String& label) {
        if (openTransaction || um.getCurrentTransactionName().isEmpty())
            undo::beginTransaction(*edit, label);
        else
            undo::nameTransaction(*edit, label);
    };

    auto getBeatRange = [this](const te::Clip& clip) -> std::pair<double, double> {
        const auto pos = clip.getPosition();
        const double startBeat = std::max(0.0, edit->tempoSequence.toBeats(pos.getStart()).inBeats());
        const double endBeat = edit->tempoSequence.toBeats(pos.getEnd()).inBeats();
        return { startBeat, std::max(startBeat + 0.25, endBeat) };
    };

    // A recording ends a hair after Stop, and MIDI 10 ms after that. One that goes on where the last one
    // stopped, or fills the room up to the next region, touches its neighbour: that makes no take.
    constexpr double kHair = 0.06;
    const auto hairAt = [&](double beat) {
        const auto time = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
        return edit->tempoSequence.toBeats(time + te::TimeDuration::fromSeconds(kHair)).inBeats() - beat;
    };
    const auto parkBesideNeighbours = [&](te::Clip& recorded) {
        if (recorded.getEditTimeRange().getLength().inSeconds() < 4.0 * kHair)
            return;
        for (const auto& folder : getTakeFolders(track)) {
            const auto start = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(folder.startBeat));
            const auto end = recorded.getEditTimeRange().getEnd();
            if (start > recorded.getEditTimeRange().getStart() && end > start && (end - start).inSeconds() < kHair)
                recorded.setEnd(start, true);
        }
        for (auto* clip : track.getClips()) {
            if (clip == nullptr || recordedClips.contains(clip) || static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false)))
                continue;
            const auto here = recorded.getEditTimeRange(), other = clip->getEditTimeRange();
            if (other.getStart() < here.getStart() && other.getEnd() > here.getStart() && (other.getEnd() - here.getStart()).inSeconds() < kHair)
                clip->setEnd(here.getStart(), true);
            else if (other.getStart() > here.getStart() && here.getEnd() > other.getStart() && (here.getEnd() - other.getStart()).inSeconds() < kHair)
                recorded.setEnd(other.getStart(), true);
        }
    };

    const auto cutRegionsUnder = [&](double startBeat, double endBeat) {
        const te::TimeRange range(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)),
                                  edit->tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat)));
        juce::Array<te::Clip::Ptr> regions;
        for (auto* clip : track.getClips())
            if (clip != nullptr && ! recordedClips.contains(clip)
                && ! static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false)))
                regions.add(te::Clip::Ptr(clip));
        for (const auto& region : regions)
            trimClipAwayRange(track, *region, range);
    };

    // MIDI track ingestion (cycle multi-take and cycle-off overlap policy)
    if (isMidiTrack(track)) {
        const auto midiMode = RecordController::isReplaceEnabled(*edit) ? OverlapRecordingMode::replace
                                                                        : getOverlapMidiMode();
        std::vector<te::MidiClip*> multiTakeMidi;
        std::vector<te::MidiClip*> singleMidi;
        for (auto* clip : recordedClips) {
            if (auto* mc = dynamic_cast<te::MidiClip*>(clip)) {
                if (mc->getClipTrack() != &track
                    || static_cast<bool>(mc->state.getProperty(kTakeCompClipProp, false))) {
                    continue;
                }
                int nonCompCount = 0;
                if (mc->hasAnyTakes()) {
                    const int total = mc->getNumTakes(true);
                    for (int i = 0; i < total; ++i) {
                        if (auto* seq = mc->getTakeSequence(i); seq != nullptr && !seq->isCompList())
                            ++nonCompCount;
                    }
                }
                if (nonCompCount > 1)
                    multiTakeMidi.push_back(mc);
                else
                    singleMidi.push_back(mc);
            }
        }

        if (!multiTakeMidi.empty()) {
            struct PendingMidiTake {
                juce::ValueTree seq;
                int noteCount = 0;
                double startBeat = 0.0;
                double lengthBeats = 4.0;
            };
            std::vector<PendingMidiTake> pending;

            for (auto* mc : multiTakeMidi) {
                const auto [startBeat, endBeat] = getBeatRange(*mc);
                const double lengthBeats = std::max(0.25, endBeat - startBeat);
                const double trimmedBeats = startBeat - mc->getContentStartBeat().inBeats();
                const int totalTakes = mc->getNumTakes(true);
                for (int i = 0; i < totalTakes; ++i) {
                    if (auto* seq = mc->getTakeSequence(i); seq != nullptr && !seq->isCompList()) {
                        juce::ValueTree copy = seq->state.createCopy();
                        if (trimmedBeats > kBeatEpsilon) { // punched in: only what lies in the region
                            te::MidiList kept(te::MidiList::createMidiList(), nullptr);
                            kept.setMidiChannel(seq->getMidiChannel());
                            copyMidiSegmentIntoList(*seq, startBeat - trimmedBeats, startBeat, startBeat + lengthBeats,
                                                    kept, nullptr, false);
                            for (const auto* lap : { "kantusLap", "kantusLapSeconds" })
                                if (copy.hasProperty(lap))
                                    kept.state.setProperty(lap, copy[lap], nullptr);
                            copy = kept.state.createCopy();
                        }
                        pending.push_back({ copy, countMidiNotesInTree(copy), startBeat, lengthBeats });
                    }
                }
            }

            if (pending.empty())
                return false;

            const int numNew = static_cast<int>(pending.size());
            beginTxn("Record " + juce::String(numNew) + (numNew == 1 ? " Take" : " Takes"));

            const double newStart = pending.front().startBeat;
            const double newEnd = newStart + pending.front().lengthBeats;
            if (midiMode == OverlapRecordingMode::replace)
                cutRegionsUnder(newStart, newEnd);
            juce::String targetFolderId = takeRegionsIntoFolder(
                track, findOverlappingTakeFolderId(track, newStart, newEnd, TakeFolderKind::midi),
                newStart, newEnd, TakeFolderKind::midi, recordedClips);

            for (const auto& entry : pending) {
                TakeInfo info;
                info.midiSequence = entry.seq;
                info.midiNoteCount = entry.noteCount;
                info.startBeat = entry.startBeat;
                info.lengthBeats = entry.lengthBeats;

                // Set by Tracktion's recorder (tracktion-midi-take-lap.patch).
                if (const auto lap = entry.seq["kantusLap"]; ! lap.isVoid())
                    info.metadataJson = "{\"lap\": " + juce::String(static_cast<int>(lap)) + "}";

                targetFolderId = addTakeToRegionFolder(track, targetFolderId, info, TakeFolderKind::midi, false, false);
            }

            playNewestLap(track, targetFolderId, numNew,
                          pending.back().seq.getProperty("kantusLapSeconds", 1.0e6));

            for (auto* mc : multiTakeMidi) {
                if (mc != nullptr)
                    mc->removeFromParent();
            }

            syncTakeFolderPlayableClips(track, targetFolderId, 0.010);
            silenceTakeFolders(track, newStart, newEnd, TakeFolderKind::midi, targetFolderId);
            return true;
        }

        if (singleMidi.empty())
            return false;
        for (auto* mc : singleMidi)
            parkBesideNeighbours(*mc);

        double minNewStart = std::numeric_limits<double>::max();
        double maxNewEnd = 0.0;
        for (auto* mc : singleMidi) {
            const auto [sb, eb] = getBeatRange(*mc);
            minNewStart = std::min(minNewStart, sb);
            maxNewEnd = std::max(maxNewEnd, eb);
        }

        auto isInNewMidi = [&](const te::MidiClip* candidate) {
            return std::find(singleMidi.begin(), singleMidi.end(), candidate) != singleMidi.end();
        };

        std::vector<te::MidiClip*> overlappingExisting;
        for (auto* clip : track.getClips()) {
            if (auto* mc = dynamic_cast<te::MidiClip*>(clip)) {
                if (mc == nullptr || isInNewMidi(mc)
                    || static_cast<bool>(mc->state.getProperty(kTakeCompClipProp, false))) {
                    continue;
                }
                const auto [ebStart, ebEnd] = getBeatRange(*mc);
                if (ebEnd > minNewStart + kBeatEpsilon && ebStart < maxNewEnd - kBeatEpsilon)
                    overlappingExisting.push_back(mc);
            }
        }

        std::sort(overlappingExisting.begin(), overlappingExisting.end(), [&](const te::MidiClip* a, const te::MidiClip* b) {
            return getBeatRange(*a).first < getBeatRange(*b).first;
        });

        const auto folderUnder = findOverlappingTakeFolderId(track, minNewStart + hairAt(minNewStart), maxNewEnd, TakeFolderKind::midi);
        if (midiMode == OverlapRecordingMode::takeFolder
            || (midiMode == OverlapRecordingMode::replace && folderUnder.isNotEmpty())) {
            juce::String targetFolderId = folderUnder;
            if (targetFolderId.isEmpty() && overlappingExisting.empty())
                return false;

            beginTxn("Record Overlapping MIDI Takes");
            if (midiMode == OverlapRecordingMode::replace)
                cutRegionsUnder(minNewStart, maxNewEnd);

            targetFolderId = takeRegionsIntoFolder(track, targetFolderId, minNewStart, maxNewEnd,
                                                   TakeFolderKind::midi, recordedClips);

            auto addMidiClipAsTake = [&](te::MidiClip* mc) {
                const auto [sb, eb] = getBeatRange(*mc);
                TakeInfo info;
                info.midiSequence = playedSequence(*mc);
                info.midiNoteCount = countMidiNotesInTree(info.midiSequence);
                info.startBeat = sb;
                info.lengthBeats = std::max(0.25, eb - sb);
                targetFolderId = addTakeToRegionFolder(track, targetFolderId, info, TakeFolderKind::midi, false, false);
            };

            for (auto* mc : singleMidi)
                addMidiClipAsTake(mc);

            if (const auto folderInfo = getTakeFolder(track, targetFolderId); folderInfo.has_value() && !folderInfo->takes.empty()) {
                const int lastIdx = static_cast<int>(folderInfo->takes.size()) - 1;
                const auto& lastTake = folderInfo->takes.back();
                applyQuickSwipeComp(track, targetFolderId, lastIdx,
                                    lastTake.startBeat, lastTake.startBeat + lastTake.lengthBeats, false);
            }

            for (auto* mc : singleMidi) {
                if (mc != nullptr)
                    mc->removeFromParent();
            }

            syncTakeFolderPlayableClips(track, targetFolderId, 0.010);
            silenceTakeFolders(track, minNewStart, maxNewEnd, TakeFolderKind::midi, targetFolderId);
            return true;
        }

        if (midiMode == OverlapRecordingMode::merge) {
            std::erase_if(overlappingExisting, [](te::MidiClip* mc) { return mc->isMuted(); });
            if (overlappingExisting.empty() && singleMidi.size() <= 1)
                return false;

            double unionMin = minNewStart;
            double unionMax = maxNewEnd;
            for (auto* mc : overlappingExisting) {
                const auto [sb, eb] = getBeatRange(*mc);
                unionMin = std::min(unionMin, sb);
                unionMax = std::max(unionMax, eb);
            }

            beginTxn("Merge MIDI Recording");
            const auto tStart = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(unionMin));
            const auto tEnd = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(unionMax));
            auto mergedClip = track.insertMIDIClip("Merged MIDI", { tStart, tEnd }, nullptr);
            if (mergedClip == nullptr)
                return false;

            const auto addPlayed = [&](te::MidiClip& mc) {
                const auto [sb, eb] = getBeatRange(mc);
                copyMidiSegmentIntoList(te::MidiList(playedSequence(mc), nullptr), sb, unionMin, std::min(eb, unionMax),
                                        mergedClip->getSequence(), &um, false);
            };
            for (auto* mc : overlappingExisting) {
                addPlayed(*mc);
            }
            for (auto* mc : singleMidi)
                addPlayed(*mc);

            for (auto* mc : overlappingExisting) {
                if (mc != nullptr)
                    mc->removeFromParent();
            }
            for (auto* mc : singleMidi) {
                if (mc != nullptr)
                    mc->removeFromParent();
            }
            return true;
        }

        if (midiMode == OverlapRecordingMode::replace) {
            if (overlappingExisting.empty())
                return false;

            beginTxn("Replace Overlapping MIDI");
            const auto replaceRange = te::TimeRange(
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(minNewStart)),
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(maxNewEnd)));
            for (auto* mc : overlappingExisting) {
                if (mc != nullptr)
                    trimClipAwayRange(track, *mc, replaceRange);
            }
            return true;
        }

        if (midiMode == OverlapRecordingMode::newTrack) {
            if (overlappingExisting.empty() && folderUnder.isEmpty())
                return false;

            beginTxn("Record Overlapping MIDI to New Track");
            const undo::BatchScope oneStep;
            if (auto* destTrack = duplicateTrack(track, false)) { // it sounds as it did while you played
                destTrack->setName(track.getName() + " Takes");
                for (auto* mc : singleMidi) {
                    const auto [sb, eb] = getBeatRange(*mc);
                    const auto tStart = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(sb));
                    const auto tEnd = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(eb));
                    if (auto copied = destTrack->insertMIDIClip(mc->getName(), { tStart, tEnd }, nullptr)) {
                        copied->getSequence().copyFrom(mc->getSequence(), &um);
                        copied->setOffset(mc->getPosition().getOffset());
                    }
                    mc->removeFromParent();
                }
            }
            return true;
        }

        return false;
    }

    // Audio track ingestion (cycle multi-take and cycle-off overlap policy)
    struct PendingWaveTake {
        juce::File file;
        double startBeat = 0.0;
        double lengthBeats = 4.0;
        double sourceOffsetSeconds = 0.0;
        int lap = 0;
    };
    const auto audioMode = RecordController::isReplaceEnabled(*edit) ? OverlapRecordingMode::replace
                                                                     : getOverlapAudioMode();

    std::vector<te::WaveAudioClip*> multiTakeClips;
    std::vector<te::WaveAudioClip*> singleWaveClips;
    for (auto* clip : recordedClips) {
        if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
            if (waveClip->getClipTrack() != &track
                || static_cast<bool>(waveClip->state.getProperty(kTakeCompClipProp, false))) {
                continue;
            }
            if (waveClip->getTakes().size() > 1)
                multiTakeClips.push_back(waveClip);
            else if (waveClip->getOriginalFile().existsAsFile())
                singleWaveClips.push_back(waveClip);
        }
    }

    if (!multiTakeClips.empty()) {
        std::vector<juce::File> seenFiles;
        for (const auto& folder : getTakeFolders(track)) {
            for (const auto& existingTake : folder.takes)
                seenFiles.push_back(existingTake.audioFile);
        }

        auto hasSeenFile = [&](const juce::File& f) {
            return std::find(seenFiles.begin(), seenFiles.end(), f) != seenFiles.end();
        };

        std::vector<PendingWaveTake> pending;
        for (auto* waveClip : multiTakeClips) {
            const auto takes = waveClip->getTakes();
            const auto [startBeat, endBeat] = getBeatRange(*waveClip);
            const double lengthBeats = std::max(0.25, endBeat - startBeat);

            for (int i = 0; i < takes.size(); ++i) {
                const juce::File takeFile = te::SourceFileReference::findFileFromString(
                    *edit, takes.getUnchecked(i).toString());
                if (takeFile.existsAsFile() && !hasSeenFile(takeFile)) {
                    seenFiles.push_back(takeFile);
                    if (isEmptyLap && isEmptyLap(track, takeFile))
                        continue;
                    pending.push_back({ takeFile, startBeat, lengthBeats,
                                        std::max(0.0, waveClip->getPosition().getOffset().inSeconds()), i });
                }
            }
        }

        const int numNew = static_cast<int>(pending.size());
        if (numNew == 0) {
            beginTxn("Clean Up Recorded Takes");
            for (auto* waveClip : multiTakeClips) {
                if (waveClip != nullptr)
                    waveClip->removeFromParent();
            }
            return false;
        }

        beginTxn("Record " + juce::String(numNew) + (numNew == 1 ? " Take" : " Takes"));

        const double newStart = pending.front().startBeat;
        const double newEnd = newStart + pending.front().lengthBeats;
        if (audioMode == OverlapRecordingMode::replace)
            cutRegionsUnder(newStart, newEnd);
        juce::String targetFolderId = takeRegionsIntoFolder(
            track, findOverlappingTakeFolderId(track, newStart, newEnd, TakeFolderKind::audio),
            newStart, newEnd, TakeFolderKind::audio, recordedClips);

        for (const auto& entry : pending) {
            TakeInfo info;
            info.audioFile = entry.file;
            info.startBeat = entry.startBeat;
            info.lengthBeats = entry.lengthBeats;
            info.sourceOffsetSeconds = entry.sourceOffsetSeconds;
            info.metadataJson = "{\"lap\": " + juce::String(entry.lap) + "}"; // as MIDI takes say it
            targetFolderId = addTakeToRegionFolder(track, targetFolderId, info, TakeFolderKind::audio, false, false);
        }

        playNewestLap(track, targetFolderId, numNew,
                      te::AudioFile(edit->engine, pending.back().file).getLength() - pending.back().sourceOffsetSeconds);

        for (auto* waveClip : multiTakeClips) {
            if (waveClip != nullptr)
                waveClip->removeFromParent();
        }

        syncTakeFolderPlayableClips(track, targetFolderId, 0.010);
        silenceTakeFolders(track, newStart, newEnd, TakeFolderKind::audio, targetFolderId);
        return true;
    }

    if (isEmptyLap && ! singleWaveClips.empty()
        && std::all_of(singleWaveClips.begin(), singleWaveClips.end(),
                       [&](const te::WaveAudioClip* wave) { return isEmptyLap(track, wave->getOriginalFile()); })) {
        beginTxn("Clean Up Recorded Takes");
        for (auto* wave : singleWaveClips)
            wave->removeFromParent();
        return false;
    }

    if (singleWaveClips.empty())
        return false;
    for (auto* wc : singleWaveClips)
        parkBesideNeighbours(*wc);

    double minNewStart = std::numeric_limits<double>::max();
    double maxNewEnd = 0.0;
    for (auto* wc : singleWaveClips) {
        const auto [sb, eb] = getBeatRange(*wc);
        minNewStart = std::min(minNewStart, sb);
        maxNewEnd = std::max(maxNewEnd, eb);
    }

    auto isInNewWave = [&](const te::WaveAudioClip* candidate) {
        return std::find(singleWaveClips.begin(), singleWaveClips.end(), candidate) != singleWaveClips.end();
    };

    std::vector<te::WaveAudioClip*> overlappingExisting;
    for (auto* clip : track.getClips()) {
        if (auto* wc = dynamic_cast<te::WaveAudioClip*>(clip)) {
            if (wc == nullptr || isInNewWave(wc)
                || static_cast<bool>(wc->state.getProperty(kTakeCompClipProp, false))) {
                continue;
            }
            const auto [ebStart, ebEnd] = getBeatRange(*wc);
            if (ebEnd > minNewStart + kBeatEpsilon && ebStart < maxNewEnd - kBeatEpsilon)
                overlappingExisting.push_back(wc);
        }
    }

    std::sort(overlappingExisting.begin(), overlappingExisting.end(), [&](const te::WaveAudioClip* a, const te::WaveAudioClip* b) {
        return getBeatRange(*a).first < getBeatRange(*b).first;
    });

    // Replacing where takes lie, the recording joins them: they stay, silent under it.
    const auto folderUnder = findOverlappingTakeFolderId(track, minNewStart + hairAt(minNewStart), maxNewEnd, TakeFolderKind::audio);
    if (audioMode == OverlapRecordingMode::takeFolder
        || (audioMode == OverlapRecordingMode::replace && folderUnder.isNotEmpty())) {
        juce::String targetFolderId = folderUnder;
        if (targetFolderId.isEmpty() && overlappingExisting.empty())
            return false;

        beginTxn("Record Overlapping Takes");
        if (audioMode == OverlapRecordingMode::replace)
            cutRegionsUnder(minNewStart, maxNewEnd);
        targetFolderId = takeRegionsIntoFolder(track, targetFolderId, minNewStart, maxNewEnd,
                                               TakeFolderKind::audio, recordedClips);
        if (targetFolderId.isEmpty())
            return true; // what lay there was cut away, and the recording stays a region

        auto addWaveClipAsTake = [&](te::WaveAudioClip* wc) {
            const auto [sb, eb] = getBeatRange(*wc);
            TakeInfo info;
            info.audioFile = wc->getOriginalFile();
            info.startBeat = sb;
            info.lengthBeats = std::max(0.25, eb - sb);
            info.sourceOffsetSeconds = std::max(0.0, wc->getPosition().getOffset().inSeconds());
            info.gainDb = wc->getGainDB();
            if (wasCycleRecording)
                info.metadataJson = "{\"lap\": 0}"; // it ended before the cycle came round
            targetFolderId = addTakeToRegionFolder(track, targetFolderId, info, TakeFolderKind::audio, false, false);
        };

        for (auto* wc : singleWaveClips)
            addWaveClipAsTake(wc);

        if (const auto folderInfo = getTakeFolder(track, targetFolderId); folderInfo.has_value() && !folderInfo->takes.empty()) {
            const int lastIdx = static_cast<int>(folderInfo->takes.size()) - 1;
            const auto& lastTake = folderInfo->takes.back();
            applyQuickSwipeComp(track, targetFolderId, lastIdx,
                                lastTake.startBeat, lastTake.startBeat + lastTake.lengthBeats, false);
        }

        for (auto* wc : singleWaveClips) {
            if (wc != nullptr)
                wc->removeFromParent();
        }

        syncTakeFolderPlayableClips(track, targetFolderId, 0.010);
        silenceTakeFolders(track, minNewStart, maxNewEnd, TakeFolderKind::audio, targetFolderId);
        return true;
    }

    if (audioMode == OverlapRecordingMode::replace) {
        if (overlappingExisting.empty())
            return false;

        beginTxn("Replace Overlapping Audio");
        const auto replaceRange = te::TimeRange(
            edit->tempoSequence.toTime(te::BeatPosition::fromBeats(minNewStart)),
            edit->tempoSequence.toTime(te::BeatPosition::fromBeats(maxNewEnd)));
        for (auto* wc : overlappingExisting) {
            if (wc != nullptr)
                trimClipAwayRange(track, *wc, replaceRange);
        }
        return true;
    }

    if (audioMode == OverlapRecordingMode::newTrack) {
        if (overlappingExisting.empty() && folderUnder.isEmpty())
            return false;

        beginTxn("Record Overlapping Audio to New Track");
        const undo::BatchScope oneStep;
        if (auto* destTrack = duplicateTrack(track, false)) {
            destTrack->setName(track.getName() + " Takes");
            for (auto* wc : singleWaveClips) {
                destTrack->insertWaveClip(wc->getName(), wc->getOriginalFile(), wc->getPosition(), false);
                wc->removeFromParent();
            }
        }
        return true;
    }

    return false;
}

void ProjectController::migrateLegacyTakeFolders(te::Edit& targetEdit)
{
    for (auto* track : te::getAudioTracks(targetEdit)) {
        if (track == nullptr)
            continue;

        auto legacy = track->state.getChildWithName(kTakeFolderNode);
        while (legacy.isValid()) {
            auto foldersTree = track->state.getOrCreateChildWithName(kTakeFoldersNode, nullptr);
            const juce::String newId = generateNextTakeFolderId(foldersTree);

            juce::ValueTree migrated = legacy.createCopy();
            migrated.setProperty(kFolderIdProp, newId, nullptr);

            if (!migrated.hasProperty(kFolderKindProp)) {
                bool hasMidiSeq = false;
                if (const auto takesTree = migrated.getChildWithName(kTakesListNode); takesTree.isValid()) {
                    for (int i = 0; i < takesTree.getNumChildren(); ++i) {
                        if (takesTree.getChild(i).getChildWithName(te::IDs::SEQUENCE).isValid()) {
                            hasMidiSeq = true;
                            break;
                        }
                    }
                }
                migrated.setProperty(kFolderKindProp, hasMidiSeq ? "midi" : "audio", nullptr);
            }

            if (!migrated.hasProperty(kActiveTakeProp)) {
                const auto segs = readCompSegments(migrated);
                migrated.setProperty(kActiveTakeProp, computeActiveTakeIndex(segs), nullptr);
            }

            foldersTree.addChild(migrated, -1, nullptr);
            track->state.removeChild(legacy, nullptr);

            for (auto* clip : track->getClips()) {
                if (clip != nullptr
                    && static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false))
                    && clip->state.getProperty(kTakeFolderIdProp).toString().isEmpty()) {
                    clip->state.setProperty(kTakeFolderIdProp, newId, nullptr);
                }
            }

            legacy = track->state.getChildWithName(kTakeFolderNode);
        }
    }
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
    if (edit == nullptr)
        return OverlapRecordingMode::takeFolder;

    if (const auto settings = edit->state.getChildWithName(kRecordSettingsNode); settings.isValid()) {
        if (const auto parsed = overlapModeFromString(settings.getProperty(kOverlapAudioProp).toString()))
            return *parsed;
    }

    if (const auto legacy = edit->state.getChildWithName(kLegacyRecordSettingsNode); legacy.isValid()) {
        if (const auto parsed = overlapModeFromString(legacy.getProperty(kOverlapAudioProp).toString()))
            return *parsed;
    }

    return OverlapRecordingMode::takeFolder;
}

bool ProjectController::setOverlapAudioMode(OverlapRecordingMode mode)
{
    if (edit == nullptr || mode == OverlapRecordingMode::merge)
        return false;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "When Recording over Audio");

    auto settings = edit->state.getOrCreateChildWithName(kRecordSettingsNode, &um);
    if (auto legacy = edit->state.getChildWithName(kLegacyRecordSettingsNode); legacy.isValid()) {
        for (int i = 0; i < legacy.getNumProperties(); ++i) {
            const auto propName = legacy.getPropertyName(i);
            if (!settings.hasProperty(propName))
                settings.setProperty(propName, legacy.getProperty(propName), &um);
        }
        edit->state.removeChild(legacy, &um);
    }

    settings.setProperty(kOverlapAudioProp, overlapModeToString(mode), &um);
    if (durableStateChangeCallback)
        durableStateChangeCallback();
    return true;
}

ProjectController::OverlapRecordingMode ProjectController::getOverlapMidiMode() const
{
    if (edit == nullptr)
        return OverlapRecordingMode::takeFolder;

    if (const auto settings = edit->state.getChildWithName(kRecordSettingsNode); settings.isValid()) {
        if (const auto parsed = overlapModeFromString(settings.getProperty(kOverlapMidiProp).toString()))
            return *parsed;
    }

    if (const auto legacy = edit->state.getChildWithName(kLegacyRecordSettingsNode); legacy.isValid()) {
        if (const auto parsed = overlapModeFromString(legacy.getProperty(kOverlapMidiProp).toString()))
            return *parsed;
    }

    return OverlapRecordingMode::takeFolder;
}

bool ProjectController::setOverlapMidiMode(OverlapRecordingMode mode)
{
    if (edit == nullptr)
        return false;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "When Recording over MIDI");

    auto settings = edit->state.getOrCreateChildWithName(kRecordSettingsNode, &um);
    if (auto legacy = edit->state.getChildWithName(kLegacyRecordSettingsNode); legacy.isValid()) {
        for (int i = 0; i < legacy.getNumProperties(); ++i) {
            const auto propName = legacy.getPropertyName(i);
            if (!settings.hasProperty(propName))
                settings.setProperty(propName, legacy.getProperty(propName), &um);
        }
        edit->state.removeChild(legacy, &um);
    }

    settings.setProperty(kOverlapMidiProp, overlapModeToString(mode), &um);
    if (durableStateChangeCallback)
        durableStateChangeCallback();
    return true;
}

std::vector<ProjectController::TakeInfo> ProjectController::readTakesFromFolderTree(const juce::ValueTree& folderTree) const
{
    std::vector<TakeInfo> result;
    const auto takesTree = folderTree.getChildWithName(kTakesListNode);
    if (!takesTree.isValid())
        return result;

    result.reserve(static_cast<std::size_t>(takesTree.getNumChildren()));
    for (int i = 0; i < takesTree.getNumChildren(); ++i) {
        const auto node = takesTree.getChild(i);
        TakeInfo info;
        info.name = node.getProperty(kTakeNameProp).toString();
        info.audioFile = resolveTakeFilePath(node.getProperty(kTakeFileProp).toString());
        info.midiSequence = node.getChildWithName(te::IDs::SEQUENCE).createCopy();
        info.midiNoteCount = info.midiSequence.isValid()
                                 ? countMidiNotesInTree(info.midiSequence)
                                 : static_cast<int>(node.getProperty(kMidiNoteCountProp, 0));
        info.startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
        info.lengthBeats = static_cast<double>(node.getProperty(kLengthBeatsProp, 4.0));
        info.metadataJson = node.getProperty(kTakeMetadataProp).toString();
        info.sourceOffsetSeconds = std::max(0.0, static_cast<double>(node.getProperty(kTakeOffsetProp, 0.0)));
        info.gainDb = static_cast<float>(static_cast<double>(node.getProperty(kTakeGainProp, 0.0)));
        result.push_back(std::move(info));
    }

    return result;
}

ProjectController::TakeFolderInfo ProjectController::buildTakeFolderInfo(const juce::ValueTree& folderTree,
                                                                           const juce::String& fallbackId) const
{
    auto& perf = perf_ui::trackInfoCounters();
    if (perf.enabled)
        ++perf.takeFolderInfoBuilds;

    TakeFolderInfo info;
    if (!folderTree.isValid())
        return info;

    const juce::String storedId = folderTree.getProperty(kFolderIdProp).toString();
    info.id = storedId.isNotEmpty() ? storedId : fallbackId;
    info.expanded = static_cast<bool>(folderTree.getProperty(kExpandedProp, false));
    info.takes = readTakesFromFolderTree(folderTree);
    info.compSegments = readCompSegments(folderTree);

    const juce::String kindStr = folderTree.getProperty(kFolderKindProp).toString();
    if (kindStr == "midi") {
        info.kind = TakeFolderKind::midi;
    } else if (kindStr == "audio") {
        info.kind = TakeFolderKind::audio;
    } else {
        bool hasMidi = false;
        for (const auto& t : info.takes) {
            if (t.midiSequence.isValid()) {
                hasMidi = true;
                break;
            }
        }
        info.kind = hasMidi ? TakeFolderKind::midi : TakeFolderKind::audio;
    }

    if (folderTree.hasProperty(kActiveTakeProp)) {
        info.activeTakeIndex = static_cast<int>(folderTree.getProperty(kActiveTakeProp, -1));
    } else {
        info.activeTakeIndex = computeActiveTakeIndex(info.compSegments);
    }

    if (!info.takes.empty()) {
        double minStart = info.takes.front().startBeat;
        double maxEnd = info.takes.front().startBeat + info.takes.front().lengthBeats;
        for (const auto& t : info.takes) {
            minStart = std::min(minStart, t.startBeat);
            maxEnd = std::max(maxEnd, t.startBeat + t.lengthBeats);
        }
        info.startBeat = minStart;
        info.endBeat = maxEnd;
    }

    return info;
}

juce::ValueTree ProjectController::findTakeFolderTree(const te::AudioTrack& track,
                                                      const juce::String& folderId)
{
    if (const auto foldersTree = track.state.getChildWithName(kTakeFoldersNode); foldersTree.isValid()) {
        if (folderId.isEmpty() && foldersTree.getNumChildren() > 0)
            return foldersTree.getChild(0);

        for (int i = 0; i < foldersTree.getNumChildren(); ++i) {
            auto child = foldersTree.getChild(i);
            if (child.getProperty(kFolderIdProp).toString() == folderId)
                return child;
        }
    }

    if (const auto legacy = track.state.getChildWithName(kTakeFolderNode); legacy.isValid()) {
        const juce::String legacyId = legacy.getProperty(kFolderIdProp).toString();
        if (folderId.isEmpty() || folderId == "tf_legacy" || folderId == legacyId)
            return legacy;
    }

    return {};
}

juce::String ProjectController::generateNextTakeFolderId(const juce::ValueTree& foldersTree)
{
    int maxNum = 0;
    if (foldersTree.isValid()) {
        for (int i = 0; i < foldersTree.getNumChildren(); ++i) {
            const juce::String id = foldersTree.getChild(i).getProperty(kFolderIdProp).toString();
            if (id.startsWith("tf_"))
                maxNum = std::max(maxNum, id.fromFirstOccurrenceOf("tf_", false, false).getIntValue());
        }
    }
    return "tf_" + juce::String(maxNum + 1);
}

int ProjectController::computeActiveTakeIndex(const std::vector<CompSegment>& segments)
{
    if (segments.empty())
        return -1;

    const int firstTake = segments.front().takeIndex;
    for (const auto& seg : segments) {
        if (seg.takeIndex != firstTake)
            return -1;
    }
    return firstTake;
}

bool ProjectController::hasTakeFolders(const te::AudioTrack& track) const
{
    if (const auto foldersTree = track.state.getChildWithName(kTakeFoldersNode); foldersTree.isValid()) {
        if (foldersTree.getNumChildren() > 0)
            return true;
    }

    return track.state.getChildWithName(kTakeFolderNode).isValid();
}

std::vector<ProjectController::TakeFolderInfo> ProjectController::getTakeFolders(const te::AudioTrack& track) const
{
    auto& perf = perf_ui::trackInfoCounters();

    // The full info is rebuilt only when the edit state changed since the last build
    // (plan 22 item E-05).
    if (takeFolderCacheRevision != editStateRevision) {
        takeFolderCache.clear();
        takeFolderCacheRevision = editStateRevision;
    }

    const auto trackKey = track.itemID.getRawID();
    if (const auto it = takeFolderCache.find(trackKey); it != takeFolderCache.end()) {
        if (perf.enabled)
            ++perf.takeFolderCacheHits;
        return it->second;
    }

    if (perf.enabled)
        ++perf.takeFolderCacheMisses;

    std::vector<TakeFolderInfo> result;

    if (const auto foldersTree = track.state.getChildWithName(kTakeFoldersNode); foldersTree.isValid()) {
        result.reserve(static_cast<std::size_t>(foldersTree.getNumChildren()));
        for (int i = 0; i < foldersTree.getNumChildren(); ++i)
            result.push_back(buildTakeFolderInfo(foldersTree.getChild(i), "tf_" + juce::String(i + 1)));
    }

    if (const auto legacy = track.state.getChildWithName(kTakeFolderNode); legacy.isValid())
        result.push_back(buildTakeFolderInfo(legacy, "tf_legacy"));

    takeFolderCache[trackKey] = result;
    return result;
}

std::optional<ProjectController::TakeFolderInfo> ProjectController::getTakeFolder(const te::AudioTrack& track,
                                                                                  const juce::String& folderId) const
{
    const auto folders = getTakeFolders(track);
    for (const auto& folder : folders) {
        if (folder.id == folderId)
            return folder;
    }
    return std::nullopt;
}

juce::String ProjectController::findOverlappingTakeFolderId(const te::AudioTrack& track,
                                                            double startBeat,
                                                            double endBeat,
                                                            std::optional<TakeFolderKind> kindFilter) const
{
    if (endBeat <= startBeat + kBeatEpsilon)
        return {};

    for (const auto& folder : getTakeFolders(track)) {
        if (kindFilter.has_value() && folder.kind != *kindFilter)
            continue;
        if (folder.startBeat < endBeat - kBeatEpsilon && folder.endBeat > startBeat + kBeatEpsilon)
            return folder.id;
    }
    return {};
}

juce::String ProjectController::addTakeToRegionFolder(te::AudioTrack& track,
                                                      const juce::String& folderId,
                                                      const TakeInfo& take,
                                                      TakeFolderKind kind,
                                                      bool openTransaction,
                                                      bool activateAndSync)
{
    if (edit == nullptr)
        return {};

    auto& um = edit->getUndoManager();
    if (openTransaction)
        undo::beginTransaction(*edit, kind == TakeFolderKind::midi ? "Add MIDI Take" : "Add Vocal Take");

    auto foldersTree = track.state.getOrCreateChildWithName(kTakeFoldersNode, &um);
    juce::ValueTree folderTree;
    juce::String resolvedId = folderId.trim();

    if (resolvedId.isNotEmpty()) {
        for (int i = 0; i < foldersTree.getNumChildren(); ++i) {
            auto candidate = foldersTree.getChild(i);
            if (candidate.getProperty(kFolderIdProp).toString() == resolvedId) {
                folderTree = candidate;
                break;
            }
        }
    }

    if (!folderTree.isValid()) {
        if (resolvedId.isEmpty())
            resolvedId = generateNextTakeFolderId(foldersTree);

        folderTree = juce::ValueTree(kTakeFolderNode);
        folderTree.setProperty(kFolderIdProp, resolvedId, nullptr);
        folderTree.setProperty(kFolderKindProp, kind == TakeFolderKind::midi ? "midi" : "audio", nullptr);
        folderTree.setProperty(kExpandedProp, false, nullptr);
        folderTree.setProperty(kActiveTakeProp, -1, nullptr);
        foldersTree.addChild(folderTree, -1, &um);
    }

    auto takesTree = folderTree.getOrCreateChildWithName(kTakesListNode, &um);
    const int newTakeIndex = takesTree.getNumChildren();

    const juce::String takeLabel = take.name.trim().isNotEmpty()
                                       ? take.name.trim()
                                       : ("Take " + juce::String(newTakeIndex + 1));

    const double clampedStart = std::max(0.0, take.startBeat);
    const double resolvedLength = std::max(0.25, take.lengthBeats);

    const juce::File editFile = edit->editFileRetriever ? edit->editFileRetriever() : juce::File{};
    const juce::File baseDir = editFile != juce::File{} ? editFile.getParentDirectory() : juce::File{};

    juce::ValueTree takeNode(kTakeItemNode);
    takeNode.setProperty(kTakeNameProp, takeLabel, nullptr);
    takeNode.setProperty(kTakeFileProp, encodeTakeFilePath(take.audioFile, baseDir), nullptr);
    takeNode.setProperty(kStartBeatProp, clampedStart, nullptr);
    takeNode.setProperty(kLengthBeatsProp, resolvedLength, nullptr);
    if (take.metadataJson.isNotEmpty())
        takeNode.setProperty(kTakeMetadataProp, take.metadataJson, nullptr);
    if (take.sourceOffsetSeconds > 0.0)
        takeNode.setProperty(kTakeOffsetProp, take.sourceOffsetSeconds, nullptr);
    if (take.gainDb != 0.0f)
        takeNode.setProperty(kTakeGainProp, take.gainDb, nullptr);

    if (take.midiSequence.isValid()) {
        takeNode.addChild(take.midiSequence.createCopy(), -1, nullptr);
        takeNode.setProperty(kMidiNoteCountProp, countMidiNotesInTree(take.midiSequence), nullptr);
    } else if (take.midiNoteCount > 0) {
        takeNode.setProperty(kMidiNoteCountProp, take.midiNoteCount, nullptr);
    }

    takesTree.addChild(takeNode, -1, &um);

    if (activateAndSync)
        applyQuickSwipeComp(track, resolvedId, newTakeIndex, clampedStart, clampedStart + resolvedLength, false);

    return resolvedId;
}

juce::String ProjectController::takeRegionsIntoFolder(te::AudioTrack& track, juce::String folderId,
                                                      double startBeat, double endBeat, TakeFolderKind kind,
                                                      const juce::Array<te::Clip*>& recorded)
{
    if (edit == nullptr)
        return folderId;

    juce::Array<te::Clip::Ptr> regions;
    for (auto* clip : track.getClips()) {
        if (clip == nullptr || recorded.contains(clip)
            || static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false)))
            continue;
        const bool sameKind = kind == TakeFolderKind::midi ? dynamic_cast<te::MidiClip*>(clip) != nullptr
                                                           : dynamic_cast<te::WaveAudioClip*>(clip) != nullptr;
        if (sameKind && clip->getEndBeat().inBeats() > startBeat + kBeatEpsilon
            && clip->getStartBeat().inBeats() < endBeat - kBeatEpsilon)
            regions.add(te::Clip::Ptr(clip));
    }

    std::sort(regions.begin(), regions.end(), [](const te::Clip::Ptr& a, const te::Clip::Ptr& b) {
        return a->getPosition().getStart() < b->getPosition().getStart();
    });

    const auto& ts = edit->tempoSequence;
    const te::TimeRange range(ts.toTime(te::BeatPosition::fromBeats(startBeat)),
                              ts.toTime(te::BeatPosition::fromBeats(endBeat)));

    for (const auto& region : regions) {
        TakeInfo info;
        info.name = region->getName().upToLastOccurrenceOf(" (Comp)", false, false).trim();
        info.startBeat = std::max(0.0, region->getStartBeat().inBeats());
        info.lengthBeats = std::max(0.25, region->getEndBeat().inBeats() - info.startBeat);

        if (auto* midi = dynamic_cast<te::MidiClip*>(region.get())) {
            info.midiSequence = playedSequence(*midi);
            info.midiNoteCount = countMidiNotesInTree(info.midiSequence);
        } else if (auto* wave = dynamic_cast<te::WaveAudioClip*>(region.get())) {
            if (! canBeTake(*wave)) {
                if (! wave->isMuted()) {
                    cutRegionName = wave->getName();
                    trimClipAwayRange(track, *wave, range);
                }
                continue;
            }
            info.audioFile = wave->getOriginalFile();
            info.sourceOffsetSeconds = std::max(0.0, wave->getPosition().getOffset().inSeconds());
            info.gainDb = wave->getGainDB();
        }

        folderId = addTakeToRegionFolder(track, folderId, info, kind, false, false);
        if (! region->isMuted())
            if (const auto folder = getTakeFolder(track, folderId); folder.has_value())
                applyQuickSwipeComp(track, folderId, static_cast<int>(folder->takes.size()) - 1,
                                    info.startBeat, info.startBeat + info.lengthBeats, false);
        region->removeFromParent();
    }

    return folderId;
}

juce::String ProjectController::addTakeInPlace(te::AudioTrack& track, const TakeInfo& take, TakeFolderKind kind)
{
    if (edit == nullptr)
        return {};

    const double startBeat = std::max(0.0, take.startBeat);
    const double endBeat = startBeat + std::max(0.25, take.lengthBeats);
    const auto under = takeRegionsIntoFolder(track, findOverlappingTakeFolderId(track, startBeat, endBeat, kind),
                                             startBeat, endBeat, kind);
    const auto joined = addTakeToRegionFolder(track, under, take, kind, false, true);
    if (joined.isNotEmpty())
        silenceTakeFolders(track, startBeat, endBeat, kind, joined);
    return joined;
}

bool ProjectController::silenceTakes(te::AudioTrack& track, double startBeat, double endBeat, TakeFolderKind kind)
{
    if (edit == nullptr || endBeat <= startBeat)
        return false;

    undo::beginTransaction(*edit, "Silence Part");
    return silenceTakeFolders(track, startBeat, endBeat, kind, {});
}

bool ProjectController::clearTakes(te::AudioTrack& track, double startBeat, double endBeat)
{
    if (edit == nullptr || endBeat <= startBeat)
        return false;

    undo::beginTransaction(*edit, "Delete Takes");
    undo::BatchScope batch;
    bool any = false;
    for (const auto& folder : getTakeFolders(track))
        if (folder.startBeat >= startBeat - kBeatEpsilon && folder.endBeat <= endBeat + kBeatEpsilon)
            any = deleteTakeFolder(track, folder.id) || any;
    for (const auto kind : { TakeFolderKind::audio, TakeFolderKind::midi })
        any = silenceTakeFolders(track, startBeat, endBeat, kind, {}) || any;
    return any;
}

std::pair<te::AudioTrack*, juce::String> ProjectController::takesPlayedBy(const te::Clip& clip) const
{
    auto* track = dynamic_cast<te::AudioTrack*>(clip.getClipTrack());
    if (track == nullptr || ! isTakeCompClip(clip))
        return { track, {} };
    const auto folder = getTakeFolder(*track, clip.state.getProperty(kTakeFolderIdProp).toString());
    return { track, folder.has_value() ? folder->id : juce::String() };
}

bool ProjectController::setTakeMetadata(te::AudioTrack& track, const juce::String& folderId, int takeIndex,
                                        const juce::String& json)
{
    if (edit == nullptr)
        return false;

    auto take = findTakeFolderTree(track, folderId).getChildWithName(kTakesListNode).getChild(takeIndex);
    if (! take.isValid())
        return false;

    undo::beginTransaction(*edit, "Change Take");
    take.setProperty(kTakeMetadataProp, json, &edit->getUndoManager());
    return true;
}

bool ProjectController::silenceTakeFolders(te::AudioTrack& track, double startBeat, double endBeat,
                                           TakeFolderKind kind, const juce::String& exceptFolderId)
{
    auto& um = edit->getUndoManager();
    bool any = false;
    for (const auto& folder : getTakeFolders(track)) {
        if (folder.id == exceptFolderId || folder.kind != kind)
            continue;

        std::vector<CompSegment> left;
        bool changed = false;
        for (const auto& seg : folder.compSegments) {
            if (seg.endBeat <= startBeat + kBeatEpsilon || seg.startBeat >= endBeat - kBeatEpsilon) {
                left.push_back(seg);
                continue;
            }
            changed = true;
            if (seg.startBeat < startBeat - kBeatEpsilon)
                left.push_back({ seg.takeIndex, seg.startBeat, startBeat });
            if (seg.endBeat > endBeat + kBeatEpsilon)
                left.push_back({ seg.takeIndex, endBeat, seg.endBeat });
        }

        if (!changed)
            continue;

        any = true;
        auto folderTree = findTakeFolderTree(track, folder.id);
        writeCompSegments(folderTree, left, &um);
        folderTree.setProperty(kActiveTakeProp, computeActiveTakeIndex(left), &um);

        // An empty comp has nothing to sync to, so its clips go here.
        if (left.empty()) {
            removeTakeCompClips(track, folder.id);
        } else {
            syncTakeFolderPlayableClips(track, folder.id, 0.010);
        }
    }

    return any;
}

bool ProjectController::isTakeFolderExpanded(const te::AudioTrack& track, const juce::String& folderId) const
{
    const auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return false;

    return static_cast<bool>(folderTree.getProperty(kExpandedProp, false));
}

void ProjectController::setTakeFolderExpanded(te::AudioTrack& track, const juce::String& folderId, bool expanded)
{
    if (edit == nullptr)
        return;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return;

    undo::beginTransaction(*edit, expanded ? "Expand Take Folder" : "Collapse Take Folder");
    folderTree.setProperty(kExpandedProp, expanded, &edit->getUndoManager());
}

void ProjectController::applyQuickSwipeComp(te::AudioTrack& track,
                                            const juce::String& folderId,
                                            int takeIndex,
                                            double startBeat,
                                            double endBeat,
                                            bool openTransaction)
{
    if (edit == nullptr)
        return;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return;

    const auto takes = readTakesFromFolderTree(folderTree);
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
    if (openTransaction)
        undo::beginTransaction(*edit, "Quick Swipe Comp");

    const auto existing = readCompSegments(folderTree);
    const auto coalesced = spliceAndCoalesceCompSegments(existing, takeIndex, swipeStart, swipeEnd);
    writeCompSegments(folderTree, coalesced, &um);
    folderTree.setProperty(kActiveTakeProp, computeActiveTakeIndex(coalesced), &um);

    const juce::String resolvedId = folderTree.getProperty(kFolderIdProp).toString();
    syncTakeFolderPlayableClips(track, resolvedId, 0.010);
}

bool ProjectController::selectActiveTake(te::AudioTrack& track, const juce::String& folderId, int takeIndex)
{
    if (edit == nullptr)
        return false;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return false;

    const auto takes = readTakesFromFolderTree(folderTree);
    if (takeIndex < 0 || takeIndex >= static_cast<int>(takes.size()))
        return false;

    const auto& targetTake = takes[static_cast<std::size_t>(takeIndex)];
    const std::vector<CompSegment> singleSeg = {
        { takeIndex, targetTake.startBeat, targetTake.startBeat + targetTake.lengthBeats }
    };

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Select Take " + juce::String(takeIndex + 1));

    writeCompSegments(folderTree, singleSeg, &um);
    folderTree.setProperty(kActiveTakeProp, takeIndex, &um);

    const juce::String resolvedId = folderTree.getProperty(kFolderIdProp).toString();
    syncTakeFolderPlayableClips(track, resolvedId, 0.010);
    return true;
}

bool ProjectController::selectAdjacentTake(te::AudioTrack& track, const juce::String& folderId, int delta)
{
    std::optional<TakeFolderInfo> target;
    if (folderId.isNotEmpty()) {
        target = getTakeFolder(track, folderId);
    } else {
        const auto folders = getTakeFolders(track);
        if (!folders.empty())
            target = folders.front();
    }

    if (!target.has_value() || target->takes.empty())
        return false;

    const int n = static_cast<int>(target->takes.size());
    int nextIndex = (delta >= 0) ? 0 : (n - 1);
    if (target->activeTakeIndex >= 0 && target->activeTakeIndex < n)
        nextIndex = ((target->activeTakeIndex + delta) % n + n) % n;

    return selectActiveTake(track, target->id, nextIndex);
}

bool ProjectController::flattenTakeFolder(te::AudioTrack& track,
                                          const juce::String& folderId,
                                          double crossfadeSeconds)
{
    if (edit == nullptr)
        return false;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return false;

    const auto folderInfo = buildTakeFolderInfo(folderTree, folderId);
    const auto& takes = folderInfo.takes;
    const auto& segments = folderInfo.compSegments;
    if (takes.empty() || segments.empty())
        return false;

    const auto& ts = edit->tempoSequence;

    struct PlannedClip {
        juce::String name;
        juce::File file;
        juce::ValueTree midiSequence;
        double takeStartBeat = 0.0;
        double segStartBeat = 0.0;
        double segEndBeat = 0.0;
        te::TimePosition startTime;
        te::TimePosition endTime;
        te::TimeDuration offset;
        float gainDb = 0.0f;
    };

    std::vector<PlannedClip> planned;
    planned.reserve(segments.size());

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;

    for (const auto& seg : segments) {
        if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(takes.size()))
            continue;

        const auto& take = takes[static_cast<std::size_t>(seg.takeIndex)];
        if (folderInfo.kind == TakeFolderKind::audio && !take.audioFile.existsAsFile())
            continue;

        const auto segStartTime = ts.toTime(te::BeatPosition::fromBeats(seg.startBeat));
        const auto segEndTime = ts.toTime(te::BeatPosition::fromBeats(seg.endBeat));
        if (segEndTime - segStartTime <= te::Clip::minimumLength)
            continue;

        const auto takeOriginTime = ts.toTime(te::BeatPosition::fromBeats(take.startBeat));
        const auto offset = te::TimeDuration::fromSeconds(take.sourceOffsetSeconds)
                            + std::max(te::TimeDuration::fromSeconds(0.0), segStartTime - takeOriginTime);
        const juce::String clipName = take.name.isNotEmpty()
                                          ? (take.name + " (Comp)")
                                          : ("Take " + juce::String(seg.takeIndex + 1) + " (Comp)");

        planned.push_back({ clipName,
                            take.audioFile,
                            take.midiSequence,
                            take.startBeat,
                            seg.startBeat,
                            seg.endBeat,
                            segStartTime,
                            segEndTime,
                            offset,
                            take.gainDb });
        minBeat = std::min(minBeat, seg.startBeat);
        maxBeat = std::max(maxBeat, seg.endBeat);
    }

    if (planned.empty())
        return false;

    const auto totalStart = ts.toTime(te::BeatPosition::fromBeats(minBeat));
    const auto totalEnd = ts.toTime(te::BeatPosition::fromBeats(maxBeat));
    if (totalEnd <= totalStart)
        return false;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Flatten Takes into Regions");

    const auto totalFolders = getTakeFolders(track).size();
    const auto margin = te::TimeDuration::fromSeconds(kSplitEdgeMarginSec);
    juce::Array<te::Clip::Ptr> priorClips;
    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;

        const bool isPreview = static_cast<bool>(clip->state.getProperty(kTakeCompClipProp, false));
        const juce::String clipFolderId = clip->state.getProperty(kTakeFolderIdProp).toString();
        const bool matchesThisPreview = isPreview
                                        && (clipFolderId == folderInfo.id
                                            || (clipFolderId.isEmpty() && totalFolders <= 1));
        const auto pos = clip->getPosition();
        const bool contained = !isPreview && pos.getStart() >= totalStart - margin && pos.getEnd() <= totalEnd + margin;
        if (matchesThisPreview || contained)
            priorClips.add(te::Clip::Ptr(clip));
    }

    const double safeCrossfade = std::max(0.0, crossfadeSeconds);
    juce::Array<te::Clip::Ptr> createdClips;

    for (const auto& plan : planned) {
        if (folderInfo.kind == TakeFolderKind::midi) {
            auto clip = track.insertMIDIClip(plan.name, { plan.startTime, plan.endTime }, nullptr);
            if (clip != nullptr) {
                if (plan.midiSequence.isValid()) {
                    const te::MidiList srcList(plan.midiSequence, nullptr);
                    copyMidiSegmentIntoList(srcList, plan.takeStartBeat, plan.segStartBeat, plan.segEndBeat,
                                            clip->getSequence(), &um);
                }
                createdClips.add(te::Clip::Ptr(clip.get()));
            }
            continue;
        }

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
            if (plan.gainDb != 0.0f)
                clip->setGainDB(plan.gainDb);
            createdClips.add(te::Clip::Ptr(clip.get()));
        }
    }

    if (createdClips.isEmpty())
        return false;

    for (auto& oldClip : priorClips) {
        if (oldClip != nullptr)
            oldClip->removeFromParent();
    }

    auto parentTree = folderTree.getParent();
    if (parentTree.isValid()) {
        parentTree.removeChild(folderTree, &um);
        if (parentTree.hasType(kTakeFoldersNode) && parentTree.getNumChildren() == 0)
            track.state.removeChild(parentTree, &um);
    }

    return true;
}

bool ProjectController::deleteTakeFolder(te::AudioTrack& track, const juce::String& folderId)
{
    if (edit == nullptr)
        return false;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return false;

    const juce::String resolvedId = folderTree.getProperty(kFolderIdProp).toString();
    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Delete All Takes");

    // The folder plays through comp clips tagged with its id (older projects: untagged, when
    // the track has a single folder). They go with the folder. The take files stay on disk, so
    // Undo brings the folder back whole.
    removeTakeCompClips(track, resolvedId);

    auto parentTree = folderTree.getParent();
    if (parentTree.isValid()) {
        parentTree.removeChild(folderTree, &um);
        if (parentTree.hasType(kTakeFoldersNode) && parentTree.getNumChildren() == 0)
            track.state.removeChild(parentTree, &um);
    }

    return true;
}

bool ProjectController::deleteTake(te::AudioTrack& track, const juce::String& folderId, int takeIndex)
{
    if (edit == nullptr)
        return false;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return false;

    auto takesTree = folderTree.getChildWithName(kTakesListNode);
    if (!takesTree.isValid() || takeIndex < 0 || takeIndex >= takesTree.getNumChildren())
        return false;

    // The last take: deleting it deletes the folder, as in Logic.
    if (takesTree.getNumChildren() == 1)
        return deleteTakeFolder(track, folderId);

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Delete Take " + juce::String(takeIndex + 1));
    takesTree.removeChild(takeIndex, &um);

    // The comp drops the deleted take's sections; later takes move down one index.
    std::vector<CompSegment> segments;
    for (auto seg : readCompSegments(folderTree)) {
        if (seg.takeIndex == takeIndex)
            continue;
        if (seg.takeIndex > takeIndex)
            --seg.takeIndex;
        segments.push_back(seg);
    }

    // Nothing left in the comp: play the newest remaining take, whole.
    if (segments.empty()) {
        const auto takes = readTakesFromFolderTree(folderTree);
        if (!takes.empty()) {
            const int newest = static_cast<int>(takes.size()) - 1;
            const auto& take = takes[static_cast<std::size_t>(newest)];
            segments.push_back({ newest, take.startBeat, take.startBeat + take.lengthBeats });
        }
    }

    writeCompSegments(folderTree, segments, &um);
    folderTree.setProperty(kActiveTakeProp, computeActiveTakeIndex(segments), &um);
    syncTakeFolderPlayableClips(track, folderTree.getProperty(kFolderIdProp).toString(), 0.010);
    return true;
}

int ProjectController::deleteUnusedTakes(te::AudioTrack& track, const juce::String& folderId)
{
    if (edit == nullptr)
        return 0;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return 0;

    auto takesTree = folderTree.getChildWithName(kTakesListNode);
    if (!takesTree.isValid())
        return 0;

    const auto segments = readCompSegments(folderTree);
    std::vector<bool> used(static_cast<std::size_t>(takesTree.getNumChildren()), false);
    for (const auto& seg : segments)
        if (seg.takeIndex >= 0 && seg.takeIndex < static_cast<int>(used.size()))
            used[static_cast<std::size_t>(seg.takeIndex)] = true;

    std::vector<int> newIndex(used.size(), -1);
    int kept = 0;
    for (std::size_t i = 0; i < used.size(); ++i)
        if (used[i])
            newIndex[i] = kept++;

    const int removed = static_cast<int>(used.size()) - kept;
    if (removed == 0 || kept == 0)
        return 0;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Delete Unused Takes");
    for (int i = static_cast<int>(used.size()); --i >= 0;)
        if (!used[static_cast<std::size_t>(i)])
            takesTree.removeChild(i, &um);

    std::vector<CompSegment> remapped;
    for (auto seg : segments) {
        seg.takeIndex = newIndex[static_cast<std::size_t>(seg.takeIndex)];
        remapped.push_back(seg);
    }
    writeCompSegments(folderTree, remapped, &um);
    folderTree.setProperty(kActiveTakeProp, computeActiveTakeIndex(remapped), &um);
    syncTakeFolderPlayableClips(track, folderTree.getProperty(kFolderIdProp).toString(), 0.010);
    return removed;
}

void ProjectController::removeTakeCompClips(te::AudioTrack& track, const juce::String& folderId)
{
    const bool onlyFolder = getTakeFolders(track).size() <= 1;
    juce::Array<te::Clip::Ptr> compClips;
    for (auto* clip : track.getClips()) {
        if (clip == nullptr || !isTakeCompClip(*clip))
            continue;
        const auto clipFolderId = clip->state.getProperty(kTakeFolderIdProp).toString();
        if (clipFolderId == folderId || (clipFolderId.isEmpty() && onlyFolder))
            compClips.add(te::Clip::Ptr(clip));
    }
    for (auto& clip : compClips)
        clip->removeFromParent();
}

juce::ValueTree ProjectController::takeFolderBetween(const juce::ValueTree& folderTree, double fromBeat, double toBeat) const
{
    // What a cut leaves over is dropped below this: a take that ends a hair late makes no folder.
    constexpr double shortestBeats = 1.0 / 16.0;

    auto part = folderTree.createCopy();
    auto takesTree = part.getChildWithName(kTakesListNode);
    const auto secondsAt = [this](double beat) { return edit->tempoSequence.toTime(te::BeatPosition::fromBeats(beat)).inSeconds(); };
    std::vector<int> newIndex(static_cast<std::size_t>(takesTree.getNumChildren()), -1);
    int kept = 0;

    for (int i = 0; i < takesTree.getNumChildren(); ++i) {
        auto take = takesTree.getChild(i);
        const double start = take.getProperty(kStartBeatProp, 0.0);
        const double end = start + static_cast<double>(take.getProperty(kLengthBeatsProp, 4.0));
        const double from = std::max(start, fromBeat), to = std::min(end, toBeat);
        const bool isCut = from > start + kBeatEpsilon || to < end - kBeatEpsilon;

        if (isCut && to - from < shortestBeats)
            continue;

        newIndex[static_cast<std::size_t>(i)] = kept++;
        if (!isCut)
            continue;

        take.setProperty(kStartBeatProp, from, nullptr);
        take.setProperty(kLengthBeatsProp, to - from, nullptr);

        if (const auto sequence = take.getChildWithName(te::IDs::SEQUENCE); sequence.isValid()) {
            const te::MidiList whole(sequence.createCopy(), nullptr);
            te::MidiList cut;
            copyMidiSegmentIntoList(whole, start, from, to, cut, nullptr);
            take.removeChild(sequence, nullptr);
            take.addChild(cut.state.createCopy(), -1, nullptr);
            take.setProperty(kMidiNoteCountProp, cut.getNumNotes(), nullptr);
        } else if (from > start) {
            const double offset = take.getProperty(kTakeOffsetProp, 0.0);
            take.setProperty(kTakeOffsetProp, offset + secondsAt(from) - secondsAt(start), nullptr);
        }

        if (from > start && take.hasProperty(kTakeMetadataProp))
            take.setProperty(kTakeMetadataProp,
                             komites::PartFit::startingLater(take.getProperty(kTakeMetadataProp).toString(), from - start), nullptr);
    }

    for (int i = takesTree.getNumChildren(); --i >= 0;)
        if (newIndex[static_cast<std::size_t>(i)] < 0)
            takesTree.removeChild(i, nullptr);

    std::vector<CompSegment> segments;
    for (auto segment : readCompSegments(folderTree)) {
        segment.startBeat = std::max(segment.startBeat, fromBeat);
        segment.endBeat = std::min(segment.endBeat, toBeat);
        const auto old = static_cast<std::size_t>(segment.takeIndex);
        if (segment.takeIndex < 0 || old >= newIndex.size() || newIndex[old] < 0 || segment.endBeat <= segment.startBeat + kBeatEpsilon)
            continue;
        segment.takeIndex = newIndex[old];
        segments.push_back(segment);
    }
    writeCompSegments(part, segments, nullptr);
    part.setProperty(kActiveTakeProp, computeActiveTakeIndex(segments), nullptr);
    return part;
}

bool ProjectController::splitTakeFolder(te::AudioTrack& track, const juce::String& folderId, double beat)
{
    if (edit == nullptr)
        return false;

    auto folderTree = findTakeFolderTree(track, folderId);
    const auto folder = buildTakeFolderInfo(folderTree, folderId);
    if (folder.takes.empty() || beat <= folder.startBeat + kBeatEpsilon || beat >= folder.endBeat - kBeatEpsilon)
        return false;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Split Takes");

    auto foldersTree = track.state.getOrCreateChildWithName(kTakeFoldersNode, &um);
    auto left = takeFolderBetween(folderTree, 0.0, beat);
    auto right = takeFolderBetween(folderTree, beat, std::numeric_limits<double>::infinity());
    left.setProperty(kFolderIdProp, folder.id, nullptr);
    right.setProperty(kFolderIdProp, generateNextTakeFolderId(foldersTree), nullptr);

    removeTakeCompClips(track, folder.id);
    auto parent = folderTree.getParent();
    int place = parent == foldersTree ? parent.indexOf(folderTree) : -1;
    parent.removeChild(folderTree, &um);

    for (auto& part : { left, right })
        if (part.getChildWithName(kTakesListNode).getNumChildren() > 0)
            foldersTree.addChild(part, place < 0 ? -1 : place++, &um);
    for (const auto& part : { left, right })
        if (part.getParent().isValid())
            syncTakeFolderPlayableClips(track, part.getProperty(kFolderIdProp).toString(), 0.010);
    return true;
}

bool ProjectController::isTakeCompClip(const te::Clip& clip)
{
    return static_cast<bool>(clip.state.getProperty(kTakeCompClipProp, false));
}

bool ProjectController::shiftTakeFolder(te::AudioTrack& track, const juce::String& folderId, double deltaBeats)
{
    if (edit == nullptr)
        return false;

    auto folderTree = findTakeFolderTree(track, folderId);
    if (!folderTree.isValid())
        return false;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Move Takes");

    if (auto takesTree = folderTree.getChildWithName(kTakesListNode); takesTree.isValid()) {
        for (int i = 0; i < takesTree.getNumChildren(); ++i) {
            auto node = takesTree.getChild(i);
            const double startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
            node.setProperty(kStartBeatProp, startBeat + deltaBeats, &um);
        }
    }

    if (auto compTree = folderTree.getChildWithName(kCompListNode); compTree.isValid()) {
        for (int i = 0; i < compTree.getNumChildren(); ++i) {
            auto node = compTree.getChild(i);
            const double startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
            const double endBeat = static_cast<double>(node.getProperty(kEndBeatProp, 0.0));
            node.setProperty(kStartBeatProp, startBeat + deltaBeats, &um);
            node.setProperty(kEndBeatProp, endBeat + deltaBeats, &um);
        }
    }

    const juce::String resolvedId = folderTree.getProperty(kFolderIdProp).toString();
    syncTakeFolderPlayableClips(track, resolvedId.isNotEmpty() ? resolvedId : folderId, 0.010);
    return true;
}

juce::String ProjectController::copyTakeFolder(te::AudioTrack& track, const juce::String& folderId, double deltaBeats,
                                                double fromBeat, double toBeat, te::AudioTrack* onto)
{
    if (edit == nullptr)
        return {};

    const auto sourceTree = findTakeFolderTree(track, folderId);
    if (!sourceTree.isValid())
        return {};

    auto clone = takeFolderBetween(sourceTree, fromBeat, toBeat);
    if (clone.getChildWithName(kTakesListNode).getNumChildren() == 0)
        return {};

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Copy Takes");

    auto& target = onto != nullptr ? *onto : track;
    auto foldersTree = target.state.getOrCreateChildWithName(kTakeFoldersNode, &um);
    const juce::String newId = generateNextTakeFolderId(foldersTree);
    clone.setProperty(kFolderIdProp, newId, nullptr);

    if (auto takesTree = clone.getChildWithName(kTakesListNode); takesTree.isValid()) {
        for (int i = 0; i < takesTree.getNumChildren(); ++i) {
            auto node = takesTree.getChild(i);
            const double startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
            node.setProperty(kStartBeatProp, startBeat + deltaBeats, nullptr);
        }
    }

    if (auto compTree = clone.getChildWithName(kCompListNode); compTree.isValid()) {
        for (int i = 0; i < compTree.getNumChildren(); ++i) {
            auto node = compTree.getChild(i);
            const double startBeat = static_cast<double>(node.getProperty(kStartBeatProp, 0.0));
            const double endBeat = static_cast<double>(node.getProperty(kEndBeatProp, 0.0));
            node.setProperty(kStartBeatProp, startBeat + deltaBeats, nullptr);
            node.setProperty(kEndBeatProp, endBeat + deltaBeats, nullptr);
        }
    }

    foldersTree.addChild(clone, -1, &um);
    syncTakeFolderPlayableClips(target, newId, 0.010);
    return newId;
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

std::vector<ProjectController::CompSegment> ProjectController::readCompSegments(const juce::ValueTree& folderTree)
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

void ProjectController::setDragModePolicy(DragModePolicy policy)
{
    if (edit == nullptr)
        return;

    auto preferences = loadArrangePreferences(*edit);
    preferences.dragMode = policy;
    saveArrangePreferences(*edit, preferences);
}

DragModePolicy ProjectController::getDragModePolicy() const
{
    return edit != nullptr ? loadArrangePreferences(*edit).dragMode : DragModePolicy::overlap;
}

bool ProjectController::moveClipByPolicy(te::Clip& clip, double newStartBeat)
{
    if (edit == nullptr)
        return false;

    auto* track = clip.getClipTrack();

    if (track == nullptr)
        return false;

    const auto policy = getDragModePolicy();
    const auto newStart = edit->tempoSequence.toTime(
        te::BeatPosition::fromBeats(std::max(0.0, newStartBeat)));

    undo::beginTransaction(*edit, "Move Region");
    RegionController::moveTo(clip, newStartBeat);
    const auto newEnd = clip.getPosition().getEnd();

    std::vector<te::Clip*> overlapping;
    std::vector<te::Clip*> later;

    for (auto* other : track->getClips()) {
        if (other == nullptr || other == &clip)
            continue;

        const auto otherStart = other->getPosition().getStart();
        const auto otherEnd = other->getPosition().getEnd();

        if (otherEnd <= newStart || otherStart >= newEnd)
            continue;

        overlapping.push_back(other);

        if (otherStart >= newStart)
            later.push_back(other);
    }

    std::sort(later.begin(), later.end(), [](const te::Clip* a, const te::Clip* b) {
        return a->getPosition().getStart() < b->getPosition().getStart();
    });

    for (auto* other : overlapping) {
        const auto otherStart = other->getPosition().getStart();
        const auto otherEnd = other->getPosition().getEnd();

        switch (policy) {
            case DragModePolicy::overlap:
                break;

            case DragModePolicy::noOverlap:
                if (otherStart < newStart) {
                    other->setEnd(newStart, true);
                } else if (otherEnd > newEnd) {
                    other->setStart(newEnd, false, false);
                } else {
                    other->removeFromParent();
                }
                break;

            case DragModePolicy::xFade: {
                auto* movedAudio = dynamic_cast<te::AudioClipBase*>(&clip);
                auto* otherAudio = dynamic_cast<te::AudioClipBase*>(other);

                if (movedAudio == nullptr || otherAudio == nullptr)
                    break;

                const auto overlapStart = std::max(newStart, otherStart);
                const auto overlapEnd = std::min(newEnd, otherEnd);
                const double seconds = (overlapEnd - overlapStart).inSeconds();

                if (seconds <= 0.0)
                    break;

                const auto duration = te::TimeDuration::fromSeconds(seconds);

                if (newStart <= otherStart) {
                    movedAudio->setFadeOut(duration);
                    otherAudio->setFadeIn(duration);
                } else {
                    movedAudio->setFadeIn(duration);
                    otherAudio->setFadeOut(duration);
                }
                break;
            }

            case DragModePolicy::shuffleLeft:
                break;

            case DragModePolicy::shuffleRight:
                break;
        }
    }

    if (policy == DragModePolicy::shuffleRight) {
        auto cursor = newEnd;

        for (auto* other : later) {
            RegionController::moveTo(*other, edit->tempoSequence.toBeats(cursor).inBeats());
            cursor = other->getPosition().getEnd();
        }
    }

    return true;
}

bool ProjectController::deleteClipByPolicy(te::Clip& clip)
{
    if (edit == nullptr)
        return false;

    auto* track = clip.getClipTrack();

    if (track == nullptr)
        return false;

    const auto [takesTrack, folderId] = takesPlayedBy(clip);
    const auto folder = folderId.isNotEmpty() ? getTakeFolder(*takesTrack, folderId) : std::nullopt;
    const auto policy = getDragModePolicy();
    const auto& sequence = edit->tempoSequence;
    const double removedStart = folder.has_value() ? folder->startBeat : clipBeatStart(*edit, clip);
    const auto removedEnd = folder.has_value() ? sequence.toTime(te::BeatPosition::fromBeats(folder->endBeat)) : clip.getPosition().getEnd();
    const double removedEndBeat = sequence.toBeats(removedEnd).inBeats();

    undo::beginTransaction(*edit, "Delete Region");
    undo::BatchScope batch;
    if (folder.has_value())
        deleteTakeFolder(*takesTrack, folderId);
    else
        clip.removeFromParent();

    if (policy == DragModePolicy::shuffleLeft) {
        for (auto* other : track->getClips()) {
            if (other == nullptr || isTakeCompClip(*other))
                continue;

            if (other->getPosition().getStart() >= removedEnd)
                RegionController::moveTo(*other, clipBeatStart(*edit, *other) - (removedEndBeat - removedStart));
        }
        // Takes move with their folder, or they would come back where they were.
        if (auto* owner = dynamic_cast<te::AudioTrack*>(track))
            for (const auto& later : getTakeFolders(*owner))
                if (later.startBeat >= removedEndBeat - kBeatEpsilon)
                    shiftTakeFolder(*owner, later.id, removedStart - removedEndBeat);
    }

    return true;
}

bool ProjectController::isAliasClip(const te::Clip& clip)
{
    return clip.state.hasProperty(kAliasGroupProp);
}

te::MidiClip* ProjectController::createAliasClip(te::MidiClip& source, double startBeat)
{
    if (edit == nullptr)
        return nullptr;

    auto* track = source.getAudioTrack();

    if (track == nullptr)
        return nullptr;

    auto& um = edit->getUndoManager();
    undo::beginTransaction(*edit, "Make a Linked Copy");

    auto groupId = source.state.getProperty(kAliasGroupProp).toString();

    if (groupId.isEmpty()) {
        groupId = source.itemID.toString();
        source.state.setProperty(kAliasGroupProp, groupId, &um);
    }

    const auto start = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, startBeat)));
    const auto end = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, startBeat)) + source.getLengthInBeats());
    auto alias = track->insertMIDIClip(source.getName(), { start, end }, nullptr);

    if (alias == nullptr)
        return nullptr;

    copyClipNotes(source, *alias, &um);
    alias->state.setProperty(kAliasGroupProp, groupId, &um);
    return alias.get();
}

bool ProjectController::convertAliasToReal(te::MidiClip& clip)
{
    if (edit == nullptr || ! isAliasClip(clip))
        return false;

    undo::beginTransaction(*edit, "Unlink Copy");
    clip.state.removeProperty(kAliasGroupProp, &edit->getUndoManager());
    return true;
}

void ProjectController::syncAliasGroup(te::MidiClip& source, juce::UndoManager* um)
{
    if (edit == nullptr)
        return;

    const auto groupId = source.state.getProperty(kAliasGroupProp).toString();

    if (groupId.isEmpty())
        return;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            auto* midi = dynamic_cast<te::MidiClip*>(clip);

            if (midi == nullptr || midi == &source)
                continue;

            if (midi->state.getProperty(kAliasGroupProp).toString() == groupId)
                copyClipNotes(source, *midi, um);
        }
    }
}

} // namespace kantus
