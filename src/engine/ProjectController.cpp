#include "engine/ProjectController.h"

#include <algorithm>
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

namespace {

constexpr double kBeatEpsilon = 1.0e-4;
constexpr double kSplitEdgeMarginSec = 1.0e-3;
constexpr double kDefaultFallbackSampleRate = 48000.0;
constexpr int kDefaultFallbackBlockSize = 512;
constexpr int kDefaultExportBitDepth = 24;
constexpr double kDefaultBounceFallbackBeats = 16.0;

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
        if (candidate == sourceFile || candidate.getSize() == sourceFile.getSize())
            return candidate;

        candidate = audioDir.getChildFile(baseName + "_" + juce::String(suffix++) + ext);
    }

    if (sourceFile.copyFileTo(candidate))
        return candidate;

    return sourceFile;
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

    const int clampedBus = std::max(0, busNumber);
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

    if (auto plugin = edit->getPluginCache().createNewPlugin(te::AuxReturnPlugin::xmlTypeName, {})) {
        if (auto* auxReturn = dynamic_cast<te::AuxReturnPlugin*>(plugin.get())) {
            auxReturn->busNumber = clampedBus;
        }
        newTrack->pluginList.insertPlugin(plugin, 0, nullptr);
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

bool ProjectController::deleteTrack(te::Track& track)
{
    if (edit == nullptr)
        return false;

    if (!te::containsTrack(*edit, track) || te::TrackList::isFixedTrack(track.state))
        return false;

    edit->getUndoManager().beginNewTransaction("Delete Track");
    edit->deleteTrack(&track);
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

bool ProjectController::saveProjectBundle(const juce::File& bundleDir)
{
    if (edit == nullptr || bundleDir == juce::File{})
        return false;

    if (!bundleDir.exists() && !bundleDir.createDirectory().wasOk())
        return false;

    const juce::File audioDir = bundleDir.getChildFile("Audio");
    if (!audioDir.exists() && !audioDir.createDirectory().wasOk())
        return false;

    const juce::File editFile = bundleDir.getChildFile("project.tracktionedit");
    edit->editFileRetriever = [editFile] { return editFile; };
    edit->alwaysUseRelativePaths = true;

    // Bundle all audio clip assets and vocal take files into bundleDir/Audio.
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const juce::File src = waveClip->getOriginalFile();
                if (src.existsAsFile()) {
                    const juce::File bundled = copyAudioAssetIntoDirectory(src, audioDir);
                    if (bundled.existsAsFile()) {
                        waveClip->getSourceFileReference().setToFile(
                            bundled,
                            te::SourceFileReference::PathStyle::alwaysRelative,
                            false);
                    }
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
                    if (src.existsAsFile()) {
                        const juce::File bundled = copyAudioAssetIntoDirectory(src, audioDir);
                        if (bundled.existsAsFile()) {
                            takeNode.setProperty(kTakeFileProp, encodeTakeFilePath(bundled, bundleDir), nullptr);
                        }
                    }
                }
            }
        }
    }

    edit->flushState();
    te::EditFileOperations ops(*edit);
    const bool written = ops.writeToFile(editFile, false);
    if (written)
        edit->resetChangedStatus();
    return written && editFile.existsAsFile();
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

    // First attempt Tracktion's high-level offline Renderer::renderToFile synchronously (useThread = false
    // avoids UIBehaviour::runTaskWithProgressBar and does not touch hardware when no playback context is active).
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

    // Fallback for projects with no active audio clips yet (where default checkNodesForAudio = true skips output):
    // render silence cleanly through Renderer::RenderTask with checkNodesForAudio = false.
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

    // Snapshot valid targets first because splitting mutates ClipTrack clip lists.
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
    auto folderTree = track.state.getChildWithName(kTakeFolderNode);
    if (!folderTree.isValid())
        return;

    folderTree.setProperty(kExpandedProp, expanded, nullptr);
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

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Flatten Take Folder");

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;
    for (const auto& seg : segments) {
        minBeat = std::min(minBeat, seg.startBeat);
        maxBeat = std::max(maxBeat, seg.endBeat);
    }

    const auto& ts = edit->tempoSequence;
    const auto totalStart = ts.toTime(te::BeatPosition::fromBeats(minBeat));
    const auto totalEnd = ts.toTime(te::BeatPosition::fromBeats(maxBeat));
    if (totalEnd <= totalStart)
        return false;

    // Clear existing clips inside the flattened comp range so rebuilt comp clips stay clean.
    track.deleteRegion({ totalStart, totalEnd }, nullptr);

    const double safeCrossfade = std::max(0.0, crossfadeSeconds);
    int createdCount = 0;

    for (std::size_t i = 0; i < segments.size(); ++i) {
        const auto& seg = segments[i];
        if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(takes.size()))
            continue;

        const auto& take = takes[static_cast<std::size_t>(seg.takeIndex)];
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
            ++createdCount;
        }
    }

    if (createdCount == 0)
        return false;

    track.state.removeChild(folderTree, &um);
    return true;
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
