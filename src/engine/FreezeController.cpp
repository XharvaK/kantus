#include "engine/FreezeController.h"

#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/KomitesPlugins.h"
#include "engine/RenderThreading.h"
#include "engine/UndoScope.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/UtilityTunerProcessor.h"

#include <juce_events/juce_events.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <memory>

namespace kantus {
namespace {

const juce::Identifier kFreezeNode("KANTUSFREEZE");
const juce::Identifier kSavedStateNode("KANTUSFREEZESTATE");
const juce::Identifier kSavedClipNode("CLIP");
const juce::Identifier kSavedPluginNode("PLUGIN");
const juce::Identifier kSavedItemIdProp("id");
const juce::Identifier kSavedMutedProp("muted");
const juce::Identifier kSavedEnabledProp("enabled");
const juce::Identifier kFrozenProp("frozen");
const juce::Identifier kOffWhileFreezingProp("kantusOffWhileFreezing");
const juce::Identifier kFileProp("file");
const juce::Identifier kStartProp("startBeat");
const juce::Identifier kLengthProp("lengthBeats");
const juce::Identifier kPreFaderProp("preFader");
const juce::Identifier kSourceOnlyProp("sourceOnly");
const juce::Identifier kHashProp("sourceHash");
const juce::Identifier kClipIdProp("frozenClipId");

constexpr double kFallbackBeats = 8.0;

juce::ValueTree findFreezeNode(const te::AudioTrack& track)
{
    return track.state.getChildWithName(kFreezeNode);
}

juce::ValueTree ensureFreezeNode(te::AudioTrack& track)
{
    auto node = findFreezeNode(track);
    if (!node.isValid()) {
        node = juce::ValueTree(kFreezeNode);
        track.state.appendChild(node, &track.edit.getUndoManager());
    }
    return node;
}

/** Start and length of the unmuted, non-frozen content on a track. */
te::TimeRange contentRange(te::Edit& edit, const te::AudioTrack& track)
{
    te::TimePosition first = te::TimePosition::fromSeconds(std::numeric_limits<double>::max());
    te::TimePosition last = te::TimePosition::fromSeconds(0.0);

    const auto state = FreezeController::getState(track);

    for (auto* clip : track.getClips()) {
        if (clip == nullptr || clip->isMuted() || clip->itemID == state.frozenClipId)
            continue;
        first = juce::jmin(first, clip->getPosition().getStart());
        last = juce::jmax(last, clip->getPosition().getEnd());
    }

    if (last <= first) {
        const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kFallbackBeats));
        return { te::TimePosition::fromSeconds(0.0), end };
    }

    return { first, last };
}

double resolveSessionSampleRate(te::Edit& edit)
{
    const double sr = edit.engine.getDeviceManager().getSampleRate();
    return (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
}

/** Temporarily bypasses plugins that must stay post-freeze (post-source chain for sourceOnly,
    or VolumeAndPan/post-fader sends for preFader) during render, then restores them. */
struct ScopedRenderBypass final {
    ScopedRenderBypass(te::AudioTrack& track, bool preFader, bool sourceOnly)
    {
        if (!preFader && !sourceOnly)
            return;

        int sourceEndIndex = -1;
        if (sourceOnly) {
            for (int i = 0; i < track.pluginList.size(); ++i) {
                if (auto* p = track.pluginList[i]; p != nullptr && p->isSynth()) {
                    sourceEndIndex = i;
                    break;
                }
            }
        }

        bool seenVolume = false;
        for (int i = 0; i < track.pluginList.size(); ++i) {
            auto* plugin = track.pluginList[i];
            if (plugin == nullptr || !plugin->isEnabled())
                continue;

            bool shouldBypass = false;
            if (sourceOnly) {
                shouldBypass = (sourceEndIndex < 0) || (i > sourceEndIndex);
            } else if (preFader) {
                if (dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr) {
                    shouldBypass = true;
                    seenVolume = true;
                } else if (seenVolume && dynamic_cast<te::AuxSendPlugin*>(plugin) != nullptr) {
                    shouldBypass = true;
                }
            }

            if (shouldBypass) {
                bypassed.add(plugin);
                plugin->state.setProperty(kOffWhileFreezingProp, true, nullptr);
                plugin->state.setProperty(te::IDs::enabled, false, nullptr);
            }
        }
    }

    ~ScopedRenderBypass()
    {
        restore();
    }

    void restore()
    {
        for (int i = 0; i < bypassed.size(); ++i)
            if (auto* p = bypassed[i].get())
                FreezeController::switchOnAfterFreezing(p->state);
        bypassed.clear();
    }

    juce::Array<te::SafeSelectable<te::Plugin>> bypassed;
};

} // namespace

void FreezeController::switchOnAfterFreezing(juce::ValueTree node)
{
    if (node.hasProperty(kOffWhileFreezingProp)) {
        node.removeProperty(kOffWhileFreezingProp, nullptr);
        node.setProperty(te::IDs::enabled, true, nullptr);
    }
    for (auto child : node)
        switchOnAfterFreezing(child);
}

struct FreezeController::Work final : public juce::Thread {
    Work(FreezeController& ownerRef, te::EditItemID trackIdIn, bool preFaderIn, bool sourceOnlyIn,
         std::function<void(bool, juce::String)> callbackIn)
        : juce::Thread("Kantus Freeze"),
          owner(ownerRef),
          trackId(trackIdIn),
          preFader(preFaderIn),
          sourceOnly(sourceOnlyIn),
          callback(std::move(callbackIn))
    {
    }

    ~Work() override
    {
        alive->store(false, std::memory_order_release);
        // Never kill the thread. Its render is cancelled through the exit signal and returns on its own.
        signalThreadShouldExit();
        waitForThreadToExit(-1);
        renderBypass.reset();
        MessageThreadRenderStatus::releaseOrphans();
    }

    void cancel() noexcept
    {
        cancelled.store(true, std::memory_order_release);
        signalThreadShouldExit();
    }

    /** Puts the bypassed plugins back on the message thread, whatever path ended the work. */
    void restoreBypassOnMessageThread()
    {
        auto aliveToken = alive;
        auto restore = [this, aliveToken = std::move(aliveToken)] {
            if (aliveToken->load(std::memory_order_acquire))
                renderBypass.reset();
        };

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync(std::move(restore));
        } else {
            restore();
        }
    }

    void run() override;

    FreezeController& owner;
    te::EditItemID trackId;
    bool preFader = true;
    bool sourceOnly = false;
    std::function<void(bool, juce::String)> callback;

    std::atomic<bool> cancelled { false };
    std::atomic<float> progress { 0.0f };
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    /** Resolved on the message thread before the worker starts (plan 22 item 2H-B03). */
    te::TimeRange range;
    double sampleRate = 48000.0;
    std::unique_ptr<ScopedRenderBypass> renderBypass;
    State result;
    juce::String error;
};

FreezeController::FreezeController(te::Edit& editToUse)
    : edit(editToUse)
{
}

FreezeController::~FreezeController()
{
    cancelFreeze();
}

juce::File FreezeController::getFreezeFolder()
{
    return AppPaths::roamingDir().getChildFile("Freeze");
}

bool FreezeController::isFrozen(const te::AudioTrack& track)
{
    return getState(track).frozen;
}

FreezeController::State FreezeController::getState(const te::AudioTrack& track)
{
    State state;
    const auto node = findFreezeNode(track);
    if (!node.isValid())
        return state;

    state.frozen = static_cast<bool>(node.getProperty(kFrozenProp, false));
    state.preFader = static_cast<bool>(node.getProperty(kPreFaderProp, true));
    state.sourceOnly = static_cast<bool>(node.getProperty(kSourceOnlyProp, false));
    state.file = juce::File(node.getProperty(kFileProp).toString());
    state.startBeat = static_cast<double>(node.getProperty(kStartProp, 0.0));
    state.lengthBeats = static_cast<double>(node.getProperty(kLengthProp, 0.0));
    state.sourceHash = static_cast<juce::int64>(node.getProperty(kHashProp, 0));
    state.frozenClipId = te::EditItemID::fromVar(node.getProperty(kClipIdProp));
    return state;
}

namespace {

class StreamingFnv1a64 final {
public:
    void feedByte(std::uint8_t b) noexcept
    {
        state ^= b;
        state *= 1099511628211ull;
    }

    void feedBytes(const void* data, std::size_t size) noexcept
    {
        const auto* bytes = static_cast<const std::uint8_t*>(data);
        for (std::size_t i = 0; i < size; ++i)
            feedByte(bytes[i]);
    }

    void feedInt64(juce::int64 v) noexcept
    {
        feedBytes(&v, sizeof(v));
    }

    void feedDouble(double v) noexcept
    {
        const double normalized = (v == 0.0) ? 0.0 : v;
        feedBytes(&normalized, sizeof(normalized));
    }

    void feedString(const juce::String& s) noexcept
    {
        const auto* utf8 = s.toRawUTF8();
        const auto len = s.getNumBytesAsUTF8();
        feedInt64(static_cast<juce::int64>(len));
        if (len > 0)
            feedBytes(utf8, static_cast<std::size_t>(len));
    }

    void feedVar(const juce::var& v) noexcept
    {
        if (v.isVoid() || v.isUndefined()) {
            feedByte(0);
        } else if (v.isBool()) {
            feedByte(1);
            feedByte(static_cast<bool>(v) ? 1u : 0u);
        } else if (v.isInt()) {
            feedByte(2);
            feedInt64(static_cast<int>(v));
        } else if (v.isInt64()) {
            feedByte(3);
            feedInt64(static_cast<juce::int64>(v));
        } else if (v.isDouble()) {
            feedByte(4);
            feedDouble(static_cast<double>(v));
        } else {
            feedByte(5);
            feedString(v.toString());
        }
    }

    void feedTree(const juce::ValueTree& tree, bool skipEnabledProp = false) noexcept
    {
        if (!tree.isValid()) {
            feedByte(0xfeu);
            return;
        }
        feedByte(0xa1u);
        feedString(tree.getType().toString());
        const int numProps = tree.getNumProperties();
        feedInt64(numProps);
        for (int i = 0; i < numProps; ++i) {
            const auto name = tree.getPropertyName(i);
            if (skipEnabledProp && name == te::IDs::enabled)
                continue;
            feedByte(0xb2u);
            feedString(name.toString());
            feedVar(tree.getProperty(name));
        }
        const int numChildren = tree.getNumChildren();
        feedInt64(numChildren);
        for (int i = 0; i < numChildren; ++i)
            feedTree(tree.getChild(i), false);
    }

    juce::int64 digest() const noexcept { return static_cast<juce::int64>(state); }

private:
    std::uint64_t state = 14695981039346656037ull;
};

/** The name an effect goes by in a frozen track's fingerprint: the one it had before the effects
    got plainer names, so a track that was frozen back then isn't taken for a changed one. */
juce::String fingerprintName(te::Plugin& plugin)
{
    static const std::map<juce::String, juce::String> names {
        { ChannelEqPlugin::xmlTypeName, "Channel EQ" },
        { ChannelDynamicsPlugin::xmlTypeName, "Channel Dynamics" },
        { MasterLimiterPlugin::xmlTypeName, "Master Limiter" },
        { KantusChordTriggerPlugin::xmlTypeName, "Chord Trigger" },
        { KantusMidiTransposerPlugin::xmlTypeName, "MIDI Transposer" },
        { KantusNoteRepeaterPlugin::xmlTypeName, "Note Repeater" },
        { KantusRandomizerPlugin::xmlTypeName, "Randomizer" },
        { KantusVelocityProcessorPlugin::xmlTypeName, "Velocity Processor" },
        { KantusModifierPlugin::xmlTypeName, "Modifier" },
        { KantusModulatorPlugin::xmlTypeName, "Modulator" },
        { StudioDrivePlugin::xmlTypeName, "Studio Drive" },
        { StudioFilterPlugin::xmlTypeName, "Studio Filter" },
        { StudioMeterPlugin::xmlTypeName, "Studio Meter" },
        { StudioModulationPlugin::xmlTypeName, "Studio Modulation" },
        { StudioOscillatorPlugin::xmlTypeName, "Test Oscillator" },
        { StudioReverbPlugin::xmlTypeName, "Studio Reverb" },
        { UtilityTunerPlugin::xmlTypeName, "Utility & Tuner" },
        { te::ImpulseResponsePlugin::xmlTypeName, "Impulse Response" },
        { te::LowPassPlugin::xmlTypeName, "LPF/HPF" },
        { te::PitchShiftPlugin::xmlTypeName, "Pitch Shifter" },
        { "airwindows_debess", "De Bess" }
    };

    const auto found = names.find(plugin.getPluginType());
    return found != names.end() ? found->second : plugin.getName();
}

} // namespace

juce::int64 FreezeController::computeSourceHash(te::Edit& edit, const te::AudioTrack& track,
                                                bool preFader, bool flushPluginState)
{
    const auto state = getState(track);

    StreamingFnv1a64 hasher;
    hasher.feedTree(edit.tempoSequence.getState());
    hasher.feedDouble(std::round(edit.engine.getDeviceManager().getSampleRate() * 1000.0));

    for (auto* plugin : track.pluginList) {
        // Magenta's listener comes and goes with the engine and never changes the sound.
        if (plugin == nullptr || komites::isListenerPlugin(plugin))
            continue;

        // The fader and the level meter sit after the pre-fader point, so their settings
        // are not part of a pre-fader render (plan 22 item 2H-B03).
        if (preFader
            && (dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr))
            continue;

        if (flushPluginState && juce::MessageManager::existsAndIsCurrentThread())
            plugin->flushPluginStateToValueTree();

        hasher.feedByte(0xc1u);
        hasher.feedString(plugin->getPluginType());
        hasher.feedString(fingerprintName(*plugin));

        // The explicit value is the user's value and never the playhead's automation
        // output. The curve tree covers the automated shape, so moving the playhead does
        // not change the hash while editing a point does (plan 22 item 2H-B03).
        for (auto* param : plugin->getAutomatableParameters()) {
            if (param == nullptr)
                continue;

            hasher.feedString(param->paramID);
            hasher.feedDouble(static_cast<double>(param->getCurrentExplicitValue()));
            hasher.feedTree(param->getCurve().state);
        }

        // The plugin state hash covers the rest of the plugin state (sample paths and so on).
        // The enabled flag is runtime state: Low Latency Mode and freeze itself toggle it,
        // so leaving it in would make a fresh freeze look stale at once.
        hasher.feedTree(plugin->state, true);
    }

    for (auto* clip : track.getClips()) {
        if (clip == nullptr || clip->itemID == state.frozenClipId)
            continue;

        // The full clip tree covers MIDI notes and audio source, offset, gain, fades and
        // mute, not only the clip position (plan 22 item 2H-B03).
        hasher.feedByte(0xd1u);
        hasher.feedString(clip->itemID.toString());
        hasher.feedTree(clip->state);
    }

    return hasher.digest();
}

bool FreezeController::freezeTrack(te::AudioTrack& track,
                                   bool preFader,
                                   bool sourceOnly,
                                   juce::String* error)
{
    if (edit.getTransport().isRecording()) {
        if (error != nullptr)
            *error = "Stop recording first.";
        return false;
    }

    if (isFrozen(track)) {
        if (error != nullptr)
            *error = "Track is already frozen";
        return false;
    }

    const auto range = contentRange(edit, track);
    if (range.getLength() <= te::TimeDuration::fromSeconds(0.0)) {
        if (error != nullptr)
            *error = "Track has no content to freeze";
        return false;
    }

    const auto folder = getFreezeFolder();
    folder.createDirectory();
    const auto file = folder.getChildFile(track.itemID.toString() + "-"
                                          + juce::String(juce::Time::currentTimeMillis()) + ".wav");

    // Render before any state changes, so the frozen audio is the live sound.
    {
        ScopedRenderBypass scopedBypass(track, preFader, sourceOnly);

        const MessageThreadRenderStatus scopedRender(edit);
        if (!scopedRender.isHeld()) {
            if (error != nullptr)
                *error = "Freeze cancelled";
            return false;
        }

        te::Renderer::Parameters params(edit);
        params.destFile = file;
        params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
        params.bitDepth = 32; // float: a track may go over 0 dB, and a frozen one sounds the same
        params.sampleRateForAudio = resolveSessionSampleRate(edit);
        params.blockSizeForAudio = 512;
        params.time = range;
        params.usePlugins = true;
        params.useMasterPlugins = false;
        params.canRenderInMono = false;
        params.checkNodesForAudio = false;

        file.deleteFile();
        const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
        juce::String taskError;
        try {
            // With what ducks it: the frozen track sounds the same.
            if (const auto task = makeRenderTask("Freeze Track", { &track }, params)) {
                while (task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
                }
                taskError = task->errorMessage;
            }
        } catch (const std::exception&) {
            if (error != nullptr)
                *error = "Freeze cancelled";
            file.deleteFile();
            return false;
        }

        if (!file.existsAsFile() || file.getSize() <= 44) {
            if (error != nullptr)
                *error = taskError.isNotEmpty() ? taskError : "Freeze render produced no audio";
            file.deleteFile();
            return false;
        }
    }

    State state;
    state.frozen = true;
    state.preFader = preFader;
    state.sourceOnly = sourceOnly;
    state.file = file;
    state.startBeat = edit.tempoSequence.toBeats(range.getStart()).inBeats();
    state.lengthBeats = edit.tempoSequence.toBeats(range.getEnd()).inBeats() - state.startBeat;

    undo::beginTransaction(edit, "Freeze Track");
    applyFrozenState(track, state);
    return true;
}

void FreezeController::applyFrozenState(te::AudioTrack& track, const State& stateIn)
{
    State state = stateIn;
    auto& um = edit.getUndoManager();

    // Remember the states freeze is about to change. Unfreeze restores these
    // instead of blindly unmuting every clip and enabling every plugin.
    juce::ValueTree savedState(kSavedStateNode);

    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;

        juce::ValueTree savedClip(kSavedClipNode);
        savedClip.setProperty(kSavedItemIdProp, clip->itemID.toString(), nullptr);
        savedClip.setProperty(kSavedMutedProp, clip->isMuted(), nullptr);
        savedState.appendChild(savedClip, nullptr);
    }

    for (auto* plugin : track.pluginList) {
        if (plugin == nullptr)
            continue;

        juce::ValueTree savedPlugin(kSavedPluginNode);
        savedPlugin.setProperty(kSavedItemIdProp, plugin->itemID.toString(), nullptr);
        savedPlugin.setProperty(kSavedEnabledProp, plugin->isEnabled(), nullptr);
        savedState.appendChild(savedPlugin, nullptr);
    }

    // Remember the original clips and mute them.
    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;
        clip->setMuted(true);
    }

    // The fader and the meter stay live: the frozen clip must still be audible through the
    // strip at its current level, and the Magenta players must still hear it. A sourceOnly freeze keeps the whole chain live because
    // only the source was replaced (plan 22 item 2H-B03).
    auto staysLive = [](const te::Plugin& plugin) {
        return dynamic_cast<const te::VolumeAndPanPlugin*>(&plugin) != nullptr
               || dynamic_cast<const te::LevelMeterPlugin*>(&plugin) != nullptr
               || komites::isListenerPlugin(&plugin);
    };

    if (! state.sourceOnly) {
        for (auto* plugin : track.pluginList) {
            if (plugin != nullptr && ! staysLive(*plugin))
                plugin->setEnabled(false);
        }
    }

    auto frozen = te::insertWaveClip(track,
                                     "Frozen " + track.getName(),
                                     state.file,
                                     te::ClipPosition { te::TimeRange(
                                                            edit.tempoSequence.toTime(
                                                                te::BeatPosition::fromBeats(state.startBeat)),
                                                            edit.tempoSequence.toTime(
                                                                te::BeatPosition::fromBeats(state.startBeat + state.lengthBeats))),
                                                        {} },
                                     te::DeleteExistingClips::no);
    if (frozen != nullptr)
        state.frozenClipId = frozen->itemID;

    auto node = ensureFreezeNode(track);
    node.appendChild(savedState, &um);
    node.setProperty(kFrozenProp, true, &um);
    node.setProperty(kPreFaderProp, state.preFader, &um);
    node.setProperty(kSourceOnlyProp, state.sourceOnly, &um);
    node.setProperty(kFileProp, state.file.getFullPathName(), &um);
    node.setProperty(kStartProp, state.startBeat, &um);
    node.setProperty(kLengthProp, state.lengthBeats, &um);
    node.setProperty(kClipIdProp, state.frozenClipId.toString(), &um);

    // The hash is taken after the freeze changed the track, so the newly muted source clips
    // and the frozen clip are what later comparisons see; otherwise a fresh freeze would
    // look stale at once (plan 22 item 2H-B03). The plugin state flush is part of the same
    // undo step, and computeSourceHash only flushes on the message thread.
    state.sourceHash = computeSourceHash(edit, track, state.preFader, true);
    node.setProperty(kHashProp, state.sourceHash, &um);
}

bool FreezeController::unfreezeTrack(te::AudioTrack& track)
{
    const auto state = getState(track);
    if (!state.frozen)
        return false;

    auto& um = edit.getUndoManager();
    undo::beginTransaction(edit, "Unfreeze Track");

    if (auto* frozen = te::findClipForID(edit, state.frozenClipId))
        frozen->removeFromParent();

    auto node = findFreezeNode(track);
    const auto savedState = node.getChildWithName(kSavedStateNode);
    const bool hasSavedState = savedState.isValid();

    if (hasSavedState) {
        for (const auto& savedClip : savedState) {
            if (!savedClip.hasType(kSavedClipNode))
                continue;

            const auto clipId = te::EditItemID::fromString(
                savedClip.getProperty(kSavedItemIdProp).toString());
            if (auto* clip = te::findClipForID(edit, clipId))
                clip->setMuted(static_cast<bool>(savedClip.getProperty(kSavedMutedProp, false)));
        }

        for (const auto& savedPlugin : savedState) {
            if (!savedPlugin.hasType(kSavedPluginNode))
                continue;

            const auto pluginId = te::EditItemID::fromString(
                savedPlugin.getProperty(kSavedItemIdProp).toString());

            for (auto* plugin : track.pluginList) {
                if (plugin != nullptr && plugin->itemID == pluginId) {
                    plugin->setEnabled(static_cast<bool>(
                        savedPlugin.getProperty(kSavedEnabledProp, true)));
                    break;
                }
            }
        }
    } else {
        // Projects frozen by the older build have no saved state. Keep the old
        // behaviour for them rather than leaving the track muted.
        for (auto* clip : track.getClips()) {
            if (clip != nullptr)
                clip->setMuted(false);
        }

        for (auto* plugin : track.pluginList) {
            if (plugin != nullptr)
                plugin->setEnabled(true);
        }
    }

    if (node.isValid())
        track.state.removeChild(node, &um);

    return true;
}

bool FreezeController::isStale(const te::AudioTrack& track) const
{
    const auto state = getState(track);
    if (!state.frozen)
        return false;

    return computeSourceHash(edit, track, state.preFader, false) != state.sourceHash;
}

bool FreezeController::isRunning() const noexcept
{
    return work != nullptr && work->isThreadRunning();
}

float FreezeController::getProgress() const noexcept
{
    return work != nullptr ? work->progress.load(std::memory_order_acquire) : 0.0f;
}

void FreezeController::cancelFreeze()
{
    if (work != nullptr)
        work->cancel();
}

bool FreezeController::freezeAsync(te::AudioTrack& track,
                                   bool preFader,
                                   bool sourceOnly,
                                   std::function<void(bool, juce::String)> callback)
{
    if (isRunning() || isFrozen(track))
        return false;

    // Resolve the range, target bitset, sample rate, bypass state and source hash on the
    // message thread so Work::run() never touches ValueTrees or edit helpers off-thread.
    const auto range = contentRange(edit, track);
    if (range.getLength() <= te::TimeDuration::fromSeconds(0.0))
        return false;

    const auto folder = getFreezeFolder();
    folder.createDirectory();
    const auto file = folder.getChildFile(track.itemID.toString() + "-"
                                          + juce::String(juce::Time::currentTimeMillis()) + ".wav");

    work = std::make_unique<Work>(*this, track.itemID, preFader, sourceOnly, std::move(callback));
    work->range = range;
    work->sampleRate = resolveSessionSampleRate(edit);
    work->result.frozen = true;
    work->result.preFader = preFader;
    work->result.sourceOnly = sourceOnly;
    work->result.file = file;
    work->result.startBeat = edit.tempoSequence.toBeats(range.getStart()).inBeats();
    work->result.lengthBeats = edit.tempoSequence.toBeats(range.getEnd()).inBeats() - work->result.startBeat;
    work->result.sourceHash = computeSourceHash(edit, track, preFader, false);
    work->renderBypass = std::make_unique<ScopedRenderBypass>(track, preFader, sourceOnly);
    work->startThread(juce::Thread::Priority::normal);
    return true;
}

void FreezeController::Work::run()
{
    const auto file = result.file;

    {
        const MessageThreadRenderStatus scopedRender(owner.edit);
        bool aborted = !scopedRender.isHeld();
        juce::String taskError;

        if (!aborted) {
            te::Renderer::Parameters params(owner.edit);
            params.destFile = file;
            params.audioFormat = owner.edit.engine.getAudioFileFormatManager().getWavFormat();
            params.bitDepth = 32; // as in the blocking freeze above
            params.sampleRateForAudio = sampleRate;
            params.blockSizeForAudio = 512;
            params.time = range;
            params.usePlugins = true;
            params.useMasterPlugins = false;
            params.checkNodesForAudio = false;

            file.deleteFile();
            const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
            std::unique_ptr<te::Renderer::RenderTask> task;
            try {
                task = makeRenderTask("Freeze Track", juce::Array<te::EditItemID> { trackId }, params);

                while (task != nullptr && !threadShouldExit() && task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
                    const auto taskProgress = static_cast<float>(task->getCurrentTaskProgress());
                    progress.store(juce::jlimit(0.0f, 0.95f, taskProgress), std::memory_order_release);
                }

                taskError = task != nullptr ? task->errorMessage : juce::String("The track is no longer in the song.");
            } catch (const std::exception&) {
                // The message thread could not be reached because this thread is being asked to exit.
                aborted = true;
            }

            // This thread is exiting, so it cannot destroy the render graph: the node player
            // has to go back to the message thread, which signalThreadShouldExit() has now
            // made unreachable. ~Work joins this thread and releases the task there.
            MessageThreadRenderStatus::orphanRenderTask(std::move(task));
        }

        if (aborted || cancelled.load(std::memory_order_acquire) || threadShouldExit()) {
            file.deleteFile();
            restoreBypassOnMessageThread();
            return;
        }

        if (!file.existsAsFile() || file.getSize() <= 44) {
            error = taskError.isNotEmpty() ? taskError : "Freeze render produced no audio";
            file.deleteFile();
            auto aliveToken = alive;
            auto finish = [this, aliveToken = std::move(aliveToken), cb = callback, error = error] {
                if (aliveToken->load(std::memory_order_acquire)) {
                    renderBypass.reset();
                    if (cb)
                        cb(false, error);
                }
            };

            if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
                juce::MessageManager::callAsync(std::move(finish));
            else
                finish();
            return;
        }
    }

    progress.store(1.0f, std::memory_order_release);

    auto deliver = [this, trackId = trackId, alive = alive] {
        if (! alive->load(std::memory_order_acquire))
            return;

        renderBypass.reset();

        if (cancelled.load(std::memory_order_acquire))
            return;

        auto* track = te::findTrackForID(owner.edit, trackId);
        auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);

        if (audioTrack == nullptr) {
            if (callback)
                callback(false, "The track was deleted before the freeze finished.");
            return;
        }

        undo::beginTransaction(owner.edit, "Freeze Track");
        owner.applyFrozenState(*audioTrack, result);

        if (callback)
            callback(true, {});
    };

    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
        juce::MessageManager::callAsync(deliver);
    else
        deliver();
}

void FreezeController::cleanOrphanedFiles(te::Edit& editToUse, const juce::File& folderOverride)
{
    const auto folder = folderOverride != juce::File{} ? folderOverride : getFreezeFolder();
    if (!folder.isDirectory())
        return;

    juce::StringArray keep;
    for (auto* track : te::getAudioTracks(editToUse)) {
        if (track == nullptr)
            continue;
        const auto state = getState(*track);
        if (state.frozen && state.file.existsAsFile())
            keep.add(state.file.getFullPathName());
    }

    for (const auto& file : folder.findChildFiles(juce::File::findFiles, false, "*.wav"))
        if (!keep.contains(file.getFullPathName()))
            file.deleteFile();
}

} // namespace kantus
