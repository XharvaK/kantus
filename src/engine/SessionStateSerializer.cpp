#include "engine/SessionStateSerializer.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AudioSession.h"
#include "engine/ComposeEngine.h"
#include "engine/FreezeController.h"
#include "engine/KomitesPlugins.h"
#include "engine/MarkerController.h"
#include "engine/MultiOutRouting.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/RecordController.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "engine/TrackStacks.h"
#include "engine/SessionSafety.h"
#include "ui/RightPaneHost.h"

#include <algorithm>

namespace kantus {

namespace {

juce::String trackKindString(const te::AudioTrack& track)
{
    if (ProjectController::isAuxBusTrack(track))
        return "bus";
    if (ProjectController::isMidiTrack(track))
        return "midi";
    return "audio";
}

/** The nearest enclosing user stack kind, so agents can see that a track belongs to a
    folder, an audio summing stack or a MIDI summing stack. */
std::optional<TrackStacks::Kind> enclosingStackKind(const te::Track& track)
{
    for (auto* parent = track.getParentFolderTrack(); parent != nullptr;
         parent = parent->getParentFolderTrack())
        if (const auto kind = TrackStacks::kindOf(parent))
            return kind;

    return std::nullopt;
}

/** Writes stackKind and stackRole onto a per-track report object. */
void addStackMetadata(juce::DynamicObject& object, const te::AudioTrack& track)
{
    if (const auto kind = enclosingStackKind(track))
        object.setProperty("stackKind", TrackStacks::kindToString(*kind));

    if (TrackStacks::isConductorTrack(&track))
        object.setProperty("stackRole", TrackStacks::conductorRole());
}

juce::var serializePluginSummary(te::Plugin& plugin, int slotIndex)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("id", plugin.itemID.toString());
    obj->setProperty("slotIndex", slotIndex);
    obj->setProperty("name", plugin.getDisplayName());
    obj->setProperty("type", plugin.getPluginType());
    obj->setProperty("shortName", plugin.getShortName(8));
    obj->setProperty("enabled", plugin.isEnabled());
    obj->setProperty("isSynth", plugin.isSynth());
    obj->setProperty("latencySeconds", plugin.getLatencySeconds());
    const auto role = plugin.state.getProperty(PluginHostManager::getRoleProperty()).toString();
    if (role.isNotEmpty())
        obj->setProperty("role", role);

    // 2M-05: sidechain assignments are part of agent-readable state, not only Edit XML.
    const auto sidechainSourceId = PluginHostManager::getPluginSidechainSourceId(plugin);

    obj->setProperty("canSidechain", PluginHostManager::canPluginUseSidechain(plugin));

    if (sidechainSourceId.isNotEmpty()) {
        obj->setProperty("sidechainSourceId", sidechainSourceId);
        obj->setProperty("sidechainSource",
                         PluginHostManager::getPluginSidechainSourceName(plugin));
        obj->setProperty("sidechainPreFader", PluginHostManager::isPluginSidechainPreFader(plugin));
    }

    if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(&plugin)) {
        const int presetIdx = starter->getPreset();
        const auto presetNames = StarterInstrumentPlugin::getPresetNames();
        obj->setProperty("presetIndex", presetIdx);
        if (presetIdx >= 0 && presetIdx < presetNames.size())
            obj->setProperty("presetName", presetNames[presetIdx]);
        obj->setProperty("sfzLoaded", starter->isSfzLoaded());
        obj->setProperty("sfzPath", starter->getSfzPath());
        obj->setProperty("sfzMissing", starter->isSfzMissing());
        obj->setProperty("bankLoading", starter->isBankLoading());
    } else if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(&plugin)) {
        obj->setProperty("gateEnabled", dyn->isGateEnabled());
        obj->setProperty("compEnabled", dyn->isCompEnabled());
        obj->setProperty("limiterEnabled", dyn->isLimiterEnabled());
        obj->setProperty("ceilingDb", static_cast<double>(dyn->getCeilingDb()));
        obj->setProperty("gainReductionDb", static_cast<double>(dyn->getGainReductionDb()));
    } else if (auto* limiter = dynamic_cast<MasterLimiterPlugin*>(&plugin)) {
        obj->setProperty("ceilingDb", static_cast<double>(limiter->getCeilingDb()));
        obj->setProperty("lookaheadMs", static_cast<double>(limiter->getLookaheadMs()));
        obj->setProperty("releaseMs", static_cast<double>(limiter->getReleaseMs()));
        obj->setProperty("gainReductionDb", static_cast<double>(limiter->getGainReductionDb()));
    } else if (auto* util = dynamic_cast<UtilityTunerPlugin*>(&plugin)) {
        obj->setProperty("gainDb", static_cast<double>(util->getGainDb()));
        obj->setProperty("width", static_cast<double>(util->getWidth()));
        obj->setProperty("monoSum", util->isMonoSum());
        obj->setProperty("polarityInvert", util->isPolarityInverted());
    }

    return juce::var(obj.release());
}

juce::var serializeClipSummary(const te::Edit& edit, te::Clip& clip)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    const auto pos = clip.getPosition();
    const double startBeat = edit.tempoSequence.toBeats(pos.getStart()).inBeats();
    const double endBeat = edit.tempoSequence.toBeats(pos.getEnd()).inBeats();

    obj->setProperty("id", clip.itemID.toString());
    obj->setProperty("name", clip.getName());
    obj->setProperty("startBeat", startBeat);
    obj->setProperty("endBeat", endBeat);
    obj->setProperty("lengthBeats", std::max(0.0, endBeat - startBeat));
    obj->setProperty("startSeconds", pos.getStart().inSeconds());
    obj->setProperty("lengthSeconds", pos.getLength().inSeconds());
    obj->setProperty("muted", clip.isMuted());
    obj->setProperty("looping", clip.isLooping());

    if (auto* midiClip = dynamic_cast<te::MidiClip*>(&clip)) {
        obj->setProperty("type", "midi");
        obj->setProperty("midiChannel", midiClip->getMidiChannel().getChannelNumber());
        obj->setProperty("noteCount", midiClip->getSequence().getNumNotes());
        const auto recipe = ComposeEngine::getRecipe(*midiClip);
        obj->setProperty("hasRecipe", recipe.hasRecipe);

        if (recipe.hasRecipe)
            obj->setProperty("recipeKind", recipe.kind);
    } else if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(&clip)) {
        obj->setProperty("type", "wave");
        obj->setProperty("sourceFile", waveClip->getOriginalFile().getFullPathName());
        obj->setProperty("fadeInSeconds", waveClip->getFadeIn().inSeconds());
        obj->setProperty("fadeOutSeconds", waveClip->getFadeOut().inSeconds());
        obj->setProperty("takeCount", waveClip->getTakes().size());
    } else if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(&clip)) {
        obj->setProperty("type", "audio");
        obj->setProperty("fadeInSeconds", audioClip->getFadeIn().inSeconds());
        obj->setProperty("fadeOutSeconds", audioClip->getFadeOut().inSeconds());
    } else {
        obj->setProperty("type", "other");
    }

    return juce::var(obj.release());
}

juce::var serializePluginDescription(const juce::PluginDescription& desc)
{
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("name", desc.name);
    obj->setProperty("descriptiveName", desc.descriptiveName);
    obj->setProperty("manufacturer", desc.manufacturerName);
    obj->setProperty("category", desc.category);
    obj->setProperty("format", desc.pluginFormatName);
    obj->setProperty("fileOrIdentifier", desc.fileOrIdentifier);
    obj->setProperty("uniqueId", desc.uniqueId);
    obj->setProperty("isInstrument", desc.isInstrument);
    return juce::var(obj.release());
}

} // namespace

juce::var SessionStateSerializer::serializeSessionState(const AudioSession& session)
{
    const auto& edit = session.getEdit();
    const auto& controller = session.getProjectController();
    const auto& transport = edit.getTransport();

    int timeSigNum = 4;
    int timeSigDen = 4;
    session.getTimeSignature(timeSigNum, timeSigDen);

    const auto posTime = transport.getPosition();
    const double posBeats = edit.tempoSequence.toBeats(posTime).inBeats();
    const auto loopRange = transport.getLoopRange();
    const double cycleStartBeat = edit.tempoSequence.toBeats(loopRange.getStart()).inBeats();
    const double cycleEndBeat = edit.tempoSequence.toBeats(loopRange.getEnd()).inBeats();

    auto timeSigObj = std::make_unique<juce::DynamicObject>();
    timeSigObj->setProperty("numerator", timeSigNum);
    timeSigObj->setProperty("denominator", timeSigDen);

    auto transportObj = std::make_unique<juce::DynamicObject>();
    transportObj->setProperty("playing", session.isPlaying());
    transportObj->setProperty("recording", session.isRecording());
    transportObj->setProperty("cycleEnabled", session.isCycleEnabled());
    transportObj->setProperty("metronomeEnabled", session.isMetronomeEnabled());
    transportObj->setProperty("metronomeEmphasiseBars", session.isMetronomeEmphasisingBars());
    transportObj->setProperty("metronomeRecordingOnly", session.isMetronomeRecordingOnly());
    transportObj->setProperty("countInEnabled", session.isCountInEnabled());
    transportObj->setProperty("lowLatencyEnabled", session.isLowLatencyEnabled());
    transportObj->setProperty("bpm", session.getBpm());
    transportObj->setProperty("timeSignature", juce::var(timeSigObj.release()));
    transportObj->setProperty("positionSeconds", posTime.inSeconds());
    transportObj->setProperty("positionBeats", posBeats);
    transportObj->setProperty("barsBeatsTicks", session.getBarsBeatsTicksString());
    transportObj->setProperty("cycleStartBeat", cycleStartBeat);
    transportObj->setProperty("cycleEndBeat", cycleEndBeat);
    transportObj->setProperty("cycleStartBar", tempoGrid::barNumberForBeat(edit.tempoSequence, cycleStartBeat));
    transportObj->setProperty("cycleEndBar", tempoGrid::barNumberForBeat(edit.tempoSequence, cycleEndBeat));

    auto audioObj = std::make_unique<juce::DynamicObject>();
    audioObj->setProperty("deviceSummary", session.getActiveDeviceSummary());
    audioObj->setProperty("usingAsio", session.isUsingAsio());
    audioObj->setProperty("playInStopEnabled", edit.playInStopEnabled.get());
    audioObj->setProperty("inputPeak", static_cast<double>(session.consumeInputPeak()));
    audioObj->setProperty("outputPeak", static_cast<double>(session.getOutputPeak()));
    audioObj->setProperty("lastMidiActivity", session.getLastMidiActivity());

    auto undoObj = std::make_unique<juce::DynamicObject>();
    undoObj->setProperty("canUndo", controller.canUndo());
    undoObj->setProperty("canRedo", controller.canRedo());
    undoObj->setProperty("undoDescription", controller.getUndoDescription());

    // Reading the undo history is logically const; Tracktion only exposes a mutable accessor.
    auto& undoManager = const_cast<te::Edit&>(edit).getUndoManager();
    undoObj->setProperty("redoDescription", undoManager.getRedoDescription());
    undoObj->setProperty("undoHistorySize", undoManager.getUndoDescriptions().size());
    undoObj->setProperty("redoHistorySize", undoManager.getRedoDescriptions().size());

    auto recordObj = std::make_unique<juce::DynamicObject>();
    recordObj->setProperty("overlapAudio", ProjectController::overlapModeToString(controller.getOverlapAudioMode()));
    recordObj->setProperty("overlapMidi", ProjectController::overlapModeToString(controller.getOverlapMidiMode()));
    recordObj->setProperty("replaceEnabled", RecordController::isReplaceEnabled(edit));
    recordObj->setProperty("countIn", RecordController::getCountInMode(edit).toString());
    recordObj->setProperty("autoInputMonitoring", RecordController::isAutoInputMonitoringEnabled(edit));

    const auto punch = PunchController::getSettings(edit);
    auto punchObj = std::make_unique<juce::DynamicObject>();
    punchObj->setProperty("enabled", punch.enabled);
    punchObj->setProperty("startBeat", punch.startBeat);
    punchObj->setProperty("endBeat", punch.endBeat);
    recordObj->setProperty("punch", juce::var(punchObj.release()));

    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("schemaVersion", 2);
    root->setProperty("stateRevision", static_cast<juce::int64>(session.getDocumentRevision()));
    root->setProperty("transport", juce::var(transportObj.release()));
    root->setProperty("tempoMap", serializeTempoMap(edit));
    root->setProperty("record", juce::var(recordObj.release()));
    root->setProperty("markers", MarkerController::toJson(edit));
    root->setProperty("rightPane", RightPaneHost::StateStore::toJson(edit));
    root->setProperty("audio", juce::var(audioObj.release()));
    root->setProperty("undo", juce::var(undoObj.release()));
    // The project section carries the loaded format version; the other keys stay as they were.
    auto sessionJson = session.getSessionSafety().toJson();
    if (auto* sessionObj = sessionJson.getDynamicObject()) {
        sessionObj->setProperty("formatVersion", controller.getLoadedFormatVersion());
        sessionObj->setProperty("formatWarning", controller.getLoadedFormatWarning());
    }
    root->setProperty("session", sessionJson);
    root->setProperty("tracks", serializeTracks(edit, controller));
    root->setProperty("mixer", serializeMixer(edit, controller));

    return juce::var(root.release());
}

juce::var SessionStateSerializer::serializeTempoMap(const te::Edit& edit)
{
    const auto& sequence = edit.tempoSequence;
    const bool denominatorDrivesBeat = edit.engine.getEngineBehaviour().lengthOfOneBeatDependsOnTimeSignature();

    juce::Array<juce::var> tempoPoints;
    for (int i = 0; i < sequence.getNumTempos(); ++i) {
        auto* tempo = sequence.getTempo(i);
        if (tempo == nullptr)
            continue;

        const double startBeat = tempo->getStartBeat().inBeats();
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("index", i);
        obj->setProperty("startBeat", startBeat);
        obj->setProperty("startSeconds", sequence.toTime(te::BeatPosition::fromBeats(startBeat)).inSeconds());
        obj->setProperty("bar", sequence.toBarsAndBeats(sequence.toTime(te::BeatPosition::fromBeats(startBeat))).bars
                                   + 1);
        obj->setProperty("bpm", tempo->getBpm());
        obj->setProperty("curve", static_cast<double>(tempo->getCurve()));
        tempoPoints.add(juce::var(obj.release()));
    }

    juce::Array<juce::var> signaturePoints;
    for (int i = 0; i < sequence.getNumTimeSigs(); ++i) {
        auto* sig = sequence.getTimeSig(i);
        if (sig == nullptr)
            continue;

        const double startBeat = sig->getStartBeat().inBeats();
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("index", i);
        obj->setProperty("startBeat", startBeat);
        obj->setProperty("bar", sequence.toBarsAndBeats(sequence.toTime(te::BeatPosition::fromBeats(startBeat))).bars
                                   + 1);
        obj->setProperty("numerator", sig->numerator.get());
        obj->setProperty("denominator", sig->denominator.get());
        signaturePoints.add(juce::var(obj.release()));
    }

    juce::Array<juce::var> denominators;
    for (int value : TempoMapController::getSupportedDenominators())
        denominators.add(value);

    juce::Array<juce::var> bpmRange;
    bpmRange.add(TempoMapController::kMinBpm);
    bpmRange.add(TempoMapController::kMaxBpm);

    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("tempoPointCount", sequence.getNumTempos());
    root->setProperty("timeSignaturePointCount", sequence.getNumTimeSigs());
    root->setProperty("tempoPoints", tempoPoints);
    root->setProperty("timeSignaturePoints", signaturePoints);
    root->setProperty("bpmRange", bpmRange);
    root->setProperty("allowedDenominators", denominators);
    root->setProperty("beatLengthDependsOnTimeSignature", denominatorDrivesBeat);
    root->setProperty("musicalClipsKeepBeats", true);
    root->setProperty("audioClipsKeepTimeUnlessAutoTempo", true);
    return juce::var(root.release());
}

namespace {

void populateStackCommon(const te::FolderTrack& folder, juce::DynamicObject& obj)
{
    obj.setProperty("id", folder.itemID.toString());
    obj.setProperty("name", folder.getName());
    obj.setProperty("kind", "stack");
    if (const auto kind = TrackStacks::kindOf(&folder))
        obj.setProperty("stackKind", TrackStacks::kindToString(*kind));
    if (auto* conductor = TrackStacks::findConductor(folder))
        obj.setProperty("conductorTrackId", conductor->itemID.toString());

    juce::Array<juce::var> childIds;
    for (auto* child : const_cast<te::FolderTrack&>(folder).getAllSubTracks(false)) {
        if (child != nullptr && !TrackStacks::isConductorTrack(child))
            childIds.add(child->itemID.toString());
    }
    obj.setProperty("childTrackIds", childIds);
    obj.setProperty("muted", const_cast<te::FolderTrack&>(folder).isMuted(false));
    obj.setProperty("soloed", const_cast<te::FolderTrack&>(folder).isSolo(false));

    auto& mutableFolder = const_cast<te::FolderTrack&>(folder);
    if (auto* vol = mutableFolder.getVolumePlugin()) {
        obj.setProperty("volumeDb", static_cast<double>(vol->getVolumeDb()));
        obj.setProperty("volumeNormalized", static_cast<double>(vol->getSliderPos()));
        obj.setProperty("pan", static_cast<double>(vol->getPan()));
    } else if (auto* vca = mutableFolder.getVCAPlugin()) {
        obj.setProperty("volumeDb", static_cast<double>(vca->getVolumeDb()));
        obj.setProperty("volumeNormalized", static_cast<double>(vca->getSliderPos()));
    }
}

} // namespace

juce::var SessionStateSerializer::serializeTracks(const te::Edit& edit, const ProjectController& controller)
{
    auto tracksById = std::make_unique<juce::DynamicObject>();
    juce::Array<juce::var> trackOrder;

    const auto audioTracks = te::getAudioTracks(edit);
    FreezeController freezeController(const_cast<te::Edit&>(edit));
    for (int trackIdx = 0; trackIdx < audioTracks.size(); ++trackIdx) {
        auto* track = audioTracks.getUnchecked(trackIdx);
        if (track == nullptr)
            continue;

        const juce::String trackId = track->itemID.toString();
        trackOrder.add(trackId);

        auto trackObj = std::make_unique<juce::DynamicObject>();
        trackObj->setProperty("id", trackId);
        trackObj->setProperty("index", trackIdx);
        trackObj->setProperty("name", track->getName());
        trackObj->setProperty("kind", trackKindString(*track));
        addStackMetadata(*trackObj, *track);

        // G-02 multi-out routes carry their source plugin and return bus index on the track
        // state; expose them so agents can rebuild or reason about the pairing
        // (plan 22 item 2H-M03).
        const auto multiOutSource = track->state.getProperty(MultiOutRouting::sourceProperty()).toString();
        const auto multiOutBus = track->state.getProperty(MultiOutRouting::busProperty());
        if (multiOutSource.isNotEmpty()) {
            trackObj->setProperty("multiOutSource", multiOutSource);

            if (! multiOutBus.isVoid())
                trackObj->setProperty("multiOutBus", static_cast<int>(multiOutBus));
        }

        trackObj->setProperty("armed", controller.isTrackArmed(*track));
        trackObj->setProperty("monitoring", controller.isTrackMonitoring(*track));

        juce::Array<juce::var> inputRoutesArr;
        for (const auto& route : controller.getTrackInputRoutes(*track)) {
            auto routeObj = std::make_unique<juce::DynamicObject>();
            routeObj->setProperty("device", route.deviceName);
            routeObj->setProperty("channel", route.channelIndex);
            inputRoutesArr.add(juce::var(routeObj.release()));
        }
        trackObj->setProperty("inputRoutes", inputRoutesArr);
        trackObj->setProperty("muted", track->isMuted(false));
        trackObj->setProperty("soloed", track->isSolo(false));
        const bool frozen = FreezeController::isFrozen(*track);
        trackObj->setProperty("frozen", frozen);
        trackObj->setProperty("freezeStale", frozen && freezeController.isStale(*track));

        if (auto* vol = track->pluginList.findFirstPluginOfType<te::VolumeAndPanPlugin>()) {
            trackObj->setProperty("volumeDb", static_cast<double>(vol->getVolumeDb()));
            trackObj->setProperty("volumeNormalized", static_cast<double>(vol->getSliderPos()));
            trackObj->setProperty("pan", static_cast<double>(vol->getPan()));
        }

        // Plugins keyed by itemID + ordered list
        auto pluginsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> pluginOrder;
        int slotIdx = 0;
        for (auto* plugin : track->pluginList) {
            if (plugin == nullptr
                || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr
                || komites::isListenerPlugin(plugin)) {
                continue;
            }
            const juce::String pluginId = plugin->itemID.toString();
            pluginOrder.add(pluginId);
            pluginsById->setProperty(pluginId, serializePluginSummary(*plugin, slotIdx));
            ++slotIdx;
        }
        trackObj->setProperty("pluginOrder", pluginOrder);
        trackObj->setProperty("plugins", juce::var(pluginsById.release()));

        // Clips keyed by itemID + ordered list
        auto clipsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> clipOrder;
        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;
            const juce::String clipId = clip->itemID.toString();
            clipOrder.add(clipId);
            clipsById->setProperty(clipId, serializeClipSummary(edit, *clip));
        }
        trackObj->setProperty("clipOrder", clipOrder);
        trackObj->setProperty("clips", juce::var(clipsById.release()));

        // Take folders array (per-region audio/MIDI) plus legacy takeFolder alias for folder 0
        juce::Array<juce::var> takeFoldersArr;
        const auto folders = controller.getTakeFolders(*track);
        auto makeFolderJson = [track](const ProjectController::TakeFolderInfo& f) {
            auto folderObj = std::make_unique<juce::DynamicObject>();
            folderObj->setProperty("id", f.id);
            folderObj->setProperty("kind", f.kind == ProjectController::TakeFolderKind::midi ? "midi" : "audio");
            folderObj->setProperty("startBeat", f.startBeat);
            folderObj->setProperty("endBeat", f.endBeat);
            folderObj->setProperty("expanded", f.expanded);
            folderObj->setProperty("activeTakeIndex", f.activeTakeIndex);

            juce::Array<juce::var> storedCompNames;
            const auto foldersTree = track->state.getChildWithName("KANTUS_TAKE_FOLDERS");
            for (const auto& ft : foldersTree) {
                if (ft.hasType("KANTUS_TAKE_FOLDER") && ft.getProperty("id").toString() == f.id) {
                    if (auto* arr = ft.getProperty("kantusCompNames").getArray())
                        storedCompNames = *arr;
                    break;
                }
            }
            juce::Array<juce::var> compNamesArr;
            for (int i = 0; i < static_cast<int>(f.compSegments.size()); ++i) {
                const auto candidate = i < storedCompNames.size() ? storedCompNames[i].toString().trim()
                                                                  : juce::String{};
                compNamesArr.add(candidate.isNotEmpty() ? candidate : ("Comp " + juce::String(i + 1)));
            }
            folderObj->setProperty("compNames", compNamesArr);

            juce::Array<juce::var> takesArr;
            for (int i = 0; i < static_cast<int>(f.takes.size()); ++i) {
                const auto& t = f.takes[static_cast<std::size_t>(i)];
                auto tObj = std::make_unique<juce::DynamicObject>();
                tObj->setProperty("index", i);
                tObj->setProperty("name", t.name);
                tObj->setProperty("file", t.audioFile.getFullPathName());
                tObj->setProperty("midiNoteCount", t.midiNoteCount);
                tObj->setProperty("startBeat", t.startBeat);
                tObj->setProperty("lengthBeats", t.lengthBeats);
                if (t.sourceOffsetSeconds > 0.0)
                    tObj->setProperty("sourceOffsetSeconds", t.sourceOffsetSeconds);
                takesArr.add(juce::var(tObj.release()));
            }
            folderObj->setProperty("takes", takesArr);

            juce::Array<juce::var> segsArr;
            for (const auto& seg : f.compSegments) {
                auto sObj = std::make_unique<juce::DynamicObject>();
                sObj->setProperty("takeIndex", seg.takeIndex);
                sObj->setProperty("startBeat", seg.startBeat);
                sObj->setProperty("endBeat", seg.endBeat);
                segsArr.add(juce::var(sObj.release()));
            }
            folderObj->setProperty("compSegments", segsArr);
            return juce::var(folderObj.release());
        };

        for (const auto& folder : folders)
            takeFoldersArr.add(makeFolderJson(folder));

        trackObj->setProperty("takeFolders", takeFoldersArr);
        if (!folders.empty())
            trackObj->setProperty("takeFolder", makeFolderJson(folders.front()));

        tracksById->setProperty(trackId, juce::var(trackObj.release()));
    }

    int stackTrackIdx = audioTracks.size();
    for (auto* t : te::getAllTracks(edit)) {
        auto* folder = dynamic_cast<te::FolderTrack*>(t);
        if (folder == nullptr || !TrackStacks::isStackFolder(folder))
            continue;

        const juce::String stackId = folder->itemID.toString();
        trackOrder.add(stackId);

        auto stackObj = std::make_unique<juce::DynamicObject>();
        stackObj->setProperty("index", stackTrackIdx++);
        populateStackCommon(*folder, *stackObj);

        auto pluginsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> pluginOrder;
        int pluginSlot = 0;
        for (auto* plugin : folder->pluginList) {
            if (plugin == nullptr
                || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                || dynamic_cast<te::VCAPlugin*>(plugin) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr
                || komites::isListenerPlugin(plugin)) {
                continue;
            }
            const juce::String pluginId = plugin->itemID.toString();
            pluginOrder.add(pluginId);
            pluginsById->setProperty(pluginId, serializePluginSummary(*plugin, pluginSlot++));
        }
        stackObj->setProperty("pluginOrder", pluginOrder);
        stackObj->setProperty("plugins", juce::var(pluginsById.release()));

        tracksById->setProperty(stackId, juce::var(stackObj.release()));
    }

    auto result = std::make_unique<juce::DynamicObject>();
    result->setProperty("order", trackOrder);
    result->setProperty("byId", juce::var(tracksById.release()));
    return juce::var(result.release());
}

juce::var SessionStateSerializer::serializeMixer(const te::Edit& edit, const ProjectController& controller)
{
    auto channelsById = std::make_unique<juce::DynamicObject>();
    juce::Array<juce::var> channelOrder;

    const auto audioTracks = te::getAudioTracks(edit);
    for (int trackIdx = 0; trackIdx < audioTracks.size(); ++trackIdx) {
        auto* track = audioTracks.getUnchecked(trackIdx);
        if (track == nullptr)
            continue;

        const juce::String trackId = track->itemID.toString();
        channelOrder.add(trackId);

        auto stripObj = std::make_unique<juce::DynamicObject>();
        stripObj->setProperty("id", trackId);
        stripObj->setProperty("index", trackIdx);
        stripObj->setProperty("name", track->getName());
        stripObj->setProperty("kind", trackKindString(*track));
        addStackMetadata(*stripObj, *track);
        stripObj->setProperty("muted", track->isMuted(false));
        stripObj->setProperty("soloed", track->isSolo(false));
        stripObj->setProperty("armed", controller.isTrackArmed(*track));
        stripObj->setProperty("monitoring", controller.isTrackMonitoring(*track));

        if (auto* vol = track->pluginList.findFirstPluginOfType<te::VolumeAndPanPlugin>()) {
            stripObj->setProperty("volumeDb", static_cast<double>(vol->getVolumeDb()));
            stripObj->setProperty("volumeNormalized", static_cast<double>(vol->getSliderPos()));
            stripObj->setProperty("pan", static_cast<double>(vol->getPan()));
        }

        if (auto* auxRet = track->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>())
            stripObj->setProperty("auxBusNumber", auxRet->busNumber.get());

        auto insertsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> insertOrder;
        auto sendsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> sendOrder;

        int insertSlot = 0;
        for (auto* plugin : track->pluginList) {
            if (plugin == nullptr
                || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr
                || komites::isListenerPlugin(plugin)
                || dynamic_cast<te::AuxReturnPlugin*>(plugin) != nullptr) {
                continue;
            }

            if (auto* auxSend = dynamic_cast<te::AuxSendPlugin*>(plugin)) {
                const juce::String sendId = auxSend->itemID.toString();
                sendOrder.add(sendId);
                auto sObj = std::make_unique<juce::DynamicObject>();
                sObj->setProperty("id", sendId);
                sObj->setProperty("busNumber", auxSend->getBusNumber());
                sObj->setProperty("busName", edit.getAuxBusName(auxSend->getBusNumber()));
                sObj->setProperty("gainDb", static_cast<double>(auxSend->getGainDb()));
                sObj->setProperty("enabled", auxSend->isEnabled());
                sendsById->setProperty(sendId, juce::var(sObj.release()));
            } else {
                const juce::String pluginId = plugin->itemID.toString();
                insertOrder.add(pluginId);
                insertsById->setProperty(pluginId, serializePluginSummary(*plugin, insertSlot));
                ++insertSlot;
            }
        }

        stripObj->setProperty("insertOrder", insertOrder);
        stripObj->setProperty("inserts", juce::var(insertsById.release()));
        stripObj->setProperty("sendOrder", sendOrder);
        stripObj->setProperty("sends", juce::var(sendsById.release()));

        channelsById->setProperty(trackId, juce::var(stripObj.release()));
    }

    int stackMixerIdx = audioTracks.size();
    for (auto* t : te::getAllTracks(edit)) {
        auto* folder = dynamic_cast<te::FolderTrack*>(t);
        if (folder == nullptr || !TrackStacks::isStackFolder(folder))
            continue;

        const juce::String stackId = folder->itemID.toString();
        channelOrder.add(stackId);

        auto stripObj = std::make_unique<juce::DynamicObject>();
        stripObj->setProperty("index", stackMixerIdx++);
        populateStackCommon(*folder, *stripObj);
        stripObj->setProperty("armed", false);
        stripObj->setProperty("monitoring", false);

        auto insertsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> insertOrder;
        auto sendsById = std::make_unique<juce::DynamicObject>();
        juce::Array<juce::var> sendOrder;

        int insertSlot = 0;
        for (auto* plugin : folder->pluginList) {
            if (plugin == nullptr
                || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                || dynamic_cast<te::VCAPlugin*>(plugin) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr
                || komites::isListenerPlugin(plugin)
                || dynamic_cast<te::AuxReturnPlugin*>(plugin) != nullptr) {
                continue;
            }
            if (auto* auxSend = dynamic_cast<te::AuxSendPlugin*>(plugin)) {
                const juce::String sendId = auxSend->itemID.toString();
                sendOrder.add(sendId);
                auto sObj = std::make_unique<juce::DynamicObject>();
                sObj->setProperty("id", sendId);
                sObj->setProperty("busNumber", auxSend->getBusNumber());
                sObj->setProperty("busName", edit.getAuxBusName(auxSend->getBusNumber()));
                sObj->setProperty("gainDb", static_cast<double>(auxSend->getGainDb()));
                sObj->setProperty("enabled", auxSend->isEnabled());
                sendsById->setProperty(sendId, juce::var(sObj.release()));
            } else {
                const juce::String pluginId = plugin->itemID.toString();
                insertOrder.add(pluginId);
                insertsById->setProperty(pluginId, serializePluginSummary(*plugin, insertSlot++));
            }
        }

        stripObj->setProperty("insertOrder", insertOrder);
        stripObj->setProperty("inserts", juce::var(insertsById.release()));
        stripObj->setProperty("sendOrder", sendOrder);
        stripObj->setProperty("sends", juce::var(sendsById.release()));

        channelsById->setProperty(stackId, juce::var(stripObj.release()));
    }

    // Master bus serialization
    auto masterObj = std::make_unique<juce::DynamicObject>();
    if (auto masterVol = edit.getMasterVolumePlugin()) {
        masterObj->setProperty("volumeDb", static_cast<double>(masterVol->getVolumeDb()));
        masterObj->setProperty("volumeNormalized", static_cast<double>(masterVol->getSliderPos()));
        masterObj->setProperty("pan", static_cast<double>(masterVol->getPan()));
    }

    auto masterPluginsById = std::make_unique<juce::DynamicObject>();
    juce::Array<juce::var> masterPluginOrder;
    int masterSlot = 0;
    for (auto* plugin : edit.getMasterPluginList()) {
        if (plugin == nullptr)
            continue;
        const juce::String pluginId = plugin->itemID.toString();
        masterPluginOrder.add(pluginId);
        masterPluginsById->setProperty(pluginId, serializePluginSummary(*plugin, masterSlot));
        ++masterSlot;
    }
    masterObj->setProperty("pluginOrder", masterPluginOrder);
    masterObj->setProperty("plugins", juce::var(masterPluginsById.release()));

    auto result = std::make_unique<juce::DynamicObject>();
    result->setProperty("channelOrder", channelOrder);
    result->setProperty("channels", juce::var(channelsById.release()));
    result->setProperty("master", juce::var(masterObj.release()));
    return juce::var(result.release());
}

juce::var SessionStateSerializer::serializeTrackMidi(const te::AudioTrack& track)
{
    auto clipsById = std::make_unique<juce::DynamicObject>();
    juce::Array<juce::var> clipOrder;

    for (auto* clip : track.getClips()) {
        auto* midiClip = dynamic_cast<te::MidiClip*>(clip);
        if (midiClip == nullptr)
            continue;

        const juce::String clipId = midiClip->itemID.toString();
        clipOrder.add(clipId);

        const auto pos = midiClip->getPosition();
        const double startBeat = track.edit.tempoSequence.toBeats(pos.getStart()).inBeats();
        const double endBeat = track.edit.tempoSequence.toBeats(pos.getEnd()).inBeats();

        auto clipObj = std::make_unique<juce::DynamicObject>();
        clipObj->setProperty("id", clipId);
        clipObj->setProperty("name", midiClip->getName());
        clipObj->setProperty("startBeat", startBeat);
        clipObj->setProperty("endBeat", endBeat);
        clipObj->setProperty("lengthBeats", std::max(0.0, endBeat - startBeat));
        clipObj->setProperty("muted", midiClip->isMuted());
        clipObj->setProperty("looping", midiClip->isLooping());
        clipObj->setProperty("midiChannel", midiClip->getMidiChannel().getChannelNumber());

        juce::Array<juce::var> notesArr;
        for (auto* note : midiClip->getSequence().getNotes()) {
            if (note == nullptr)
                continue;
            auto nObj = std::make_unique<juce::DynamicObject>();
            nObj->setProperty("pitch", note->getNoteNumber());
            nObj->setProperty("noteName", juce::MidiMessage::getMidiNoteName(note->getNoteNumber(), true, true, 4));
            nObj->setProperty("startBeat", note->getStartBeat().inBeats());
            nObj->setProperty("lengthBeats", note->getLengthBeats().inBeats());
            nObj->setProperty("velocity", note->getVelocity());
            nObj->setProperty("muted", note->isMute());
            notesArr.add(juce::var(nObj.release()));
        }
        clipObj->setProperty("notes", notesArr);
        clipsById->setProperty(clipId, juce::var(clipObj.release()));
    }

    auto result = std::make_unique<juce::DynamicObject>();
    result->setProperty("trackId", track.itemID.toString());
    result->setProperty("trackName", track.getName());
    result->setProperty("clipOrder", clipOrder);
    result->setProperty("clips", juce::var(clipsById.release()));
    return juce::var(result.release());
}

juce::var SessionStateSerializer::serializeAvailablePlugins(const PluginHostManager& host)
{
    auto makeBuiltIn = [](const char* xmlType, const char* name, bool isInstrument) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("xmlTypeName", juce::String(xmlType));
        obj->setProperty("name", juce::String(name));
        obj->setProperty("isInstrument", isInstrument);
        obj->setProperty("vendor", "Kantus");
        return juce::var(obj.release());
    };

    juce::Array<juce::var> builtIns;
    builtIns.add(makeBuiltIn(ChannelEqPlugin::xmlTypeName, ChannelEqPlugin::getPluginName(), false));
    builtIns.add(makeBuiltIn(ChannelDynamicsPlugin::xmlTypeName, ChannelDynamicsPlugin::getPluginName(), false));
    builtIns.add(makeBuiltIn(UtilityTunerPlugin::xmlTypeName, UtilityTunerPlugin::getPluginName(), false));
    builtIns.add(makeBuiltIn(StarterInstrumentPlugin::xmlTypeName, StarterInstrumentPlugin::getPluginName(), true));

    juce::Array<juce::var> effects;
    for (const auto& desc : host.getAvailableEffects())
        effects.add(serializePluginDescription(desc));

    juce::Array<juce::var> instruments;
    for (const auto& desc : host.getAvailableInstruments())
        instruments.add(serializePluginDescription(desc));

    auto result = std::make_unique<juce::DynamicObject>();
    result->setProperty("scanning", host.isScanning());
    result->setProperty("lowLatencyMode", host.isLowLatencyModeEnabled());
    result->setProperty("bypassedPluginCount", host.getBypassedPluginCount());
    result->setProperty("builtIns", builtIns);
    result->setProperty("effects", effects);
    result->setProperty("instruments", instruments);
    return juce::var(result.release());
}

juce::String SessionStateSerializer::toJsonString(const juce::var& data, bool pretty)
{
    return juce::JSON::toString(data, !pretty);
}

} // namespace kantus
