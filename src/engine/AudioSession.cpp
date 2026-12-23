#include "engine/AudioSession.h"

#include "engine/AurisRequests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AppPaths.h"
#include "engine/AutomationController.h"
#include "engine/CycleController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/EngineMessages.h"
#include "engine/KomitesController.h"
#include "engine/PartWriter.h"
#include "engine/PlayAsQueue.h"
#include "engine/KomitesEngineService.h"
#include "engine/LeadInPlayback.h"
#include "engine/LowLatencyMigration.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/RehearsalController.h"
#include "engine/SketchController.h"
#include "engine/SketchPreviewPlayer.h"
#include "engine/RecordController.h"
#include "engine/RenderThreading.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "engine/SessionSafety.h"
#include "engine/UserSettingsStore.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX 1
 #endif
 #include <windows.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <thread>
#include <utility>
#include <vector>

namespace kantus {

namespace {

constexpr double kQuickPunchSampleRate = 48000.0;
constexpr double kQuickPunchMaxSeconds = 10.0;
// The ring keeps rolling this long after a punch index, so the take's first samples are in it
// for the seam match. A punch whose take stops earlier freezes the ring itself.
constexpr double kQuickPunchFreezeSeconds = 0.25;
// The ring holds the retained window plus the samples written before the freeze, so a full
// pre-roll is not overwritten by the post-punch blocks. Slack covers one large device block.
constexpr double kQuickPunchRingSeconds = kQuickPunchMaxSeconds + kQuickPunchFreezeSeconds + 0.25;
// Seam matching (findQuickPunchSeam): take head length, silence limit, and the accepted error.
constexpr int kSeamHeadSamples = 1024;
constexpr double kSeamMinRms = 1.0e-4;
constexpr double kSeamMaxError = 1.0e-3;
// Errors within this tolerance tie. It must stay far below the error of a one-sample shift on a
// slow ramp (about 1e-11 normalised), or the tie-break could pick a shifted seam. Exact ties, such
// as constant or silent-free flat signals, still tie at zero error.
constexpr double kSeamTieTolerance = 1.0e-12;
// The 30 Hz punch gate opens and closes this much early and late; takes are trimmed back after.
constexpr double kPunchLeadSeconds = 0.15;
constexpr int kQuickPunchChannels = 2;
constexpr double kRetrospectiveMaxSeconds = 60.0;
constexpr const char* kMusicalTypingMidiDeviceName = "Musical Typing";

// Capture ring helpers. Slots are written by one producer and read racily by readers;
// every reader validates its copy against the producer's reserved count afterwards
// (see the ring notes above the capture code).

// Copies `count` slots starting at absolute sample index `first`, wrapping at `capacity`.
void copyRingOut(const std::vector<float>& ring, std::int64_t capacity, std::int64_t first,
                 std::int64_t count, float* destination)
{
    if (count <= 0 || capacity <= 0)
        return;

    const auto size = static_cast<std::size_t>(capacity);
    const auto slot = static_cast<std::size_t>(first % capacity);
    const auto remaining = static_cast<std::size_t>(count);
    const auto firstPart = std::min(remaining, size - slot);

    std::memcpy(destination, ring.data() + slot, firstPart * sizeof(float));
    if (remaining > firstPart)
        std::memcpy(destination + firstPart, ring.data(), (remaining - firstPart) * sizeof(float));
}

// Copies `count` samples into the slots starting at absolute sample index `first`.
void copyRingIn(std::vector<float>& ring, std::int64_t capacity, std::int64_t first,
                const float* source, std::int64_t count)
{
    if (count <= 0 || capacity <= 0)
        return;

    const auto size = static_cast<std::size_t>(capacity);
    const auto slot = static_cast<std::size_t>(first % capacity);
    const auto remaining = static_cast<std::size_t>(count);
    const auto firstPart = std::min(remaining, size - slot);

    std::memcpy(ring.data() + slot, source, firstPart * sizeof(float));
    if (remaining > firstPart)
        std::memcpy(ring.data(), source + firstPart, (remaining - firstPart) * sizeof(float));
}

// For a copy of `count` samples starting at absolute index `first`, returns how many
// leading samples are still valid once the producer has reserved up to `reserved`.
// Anything older than reserved - capacity may have been overwritten during the copy.
std::int64_t leadingValidSamples(std::int64_t first, std::int64_t count,
                                 std::int64_t reserved, std::int64_t capacity)
{
    const auto oldestValid = std::max<std::int64_t>(0, reserved - capacity);
    const auto dropped = std::clamp<std::int64_t>(oldestValid - first, 0, count);
    return count - dropped;
}

// Appends one block to a stereo ring. The producer stores `reserved` before the slots change
// and `total` after, which is the order the readers rely on.
void writeStereoRing(std::array<std::vector<float>, 2>& ring,
                     std::atomic<std::int64_t>& reserved,
                     std::atomic<std::int64_t>& total,
                     const float* const* channels, int numChannels, int numSamples)
{
    const auto capacity = static_cast<std::int64_t>(ring[0].size());

    if (capacity <= 0 || numSamples <= 0 || channels == nullptr)
        return;

    // Only the producer stores to `reserved`, so a relaxed read sees its own last store.
    const auto first = reserved.load(std::memory_order_relaxed);
    const auto end = first + numSamples;

    // A block longer than the ring keeps only its newest `capacity` samples.
    const auto skip = std::max<std::int64_t>(0, numSamples - capacity);
    const int channelCount = juce::jmin(numChannels, 2);

    reserved.store(end, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);

    for (int channel = 0; channel < channelCount; ++channel) {
        if (channels[channel] == nullptr)
            continue;

        copyRingIn(ring[static_cast<std::size_t>(channel)], capacity, first + skip,
                   channels[channel] + skip, numSamples - skip);
    }

    // A mono device delivers one channel. Mirror it into the second ring channel so the seam
    // match and a mono merge read the same signal at full level instead of half of it.
    if (channelCount == 1 && channels[0] != nullptr)
        copyRingIn(ring[1], capacity, first + skip, channels[0] + skip, numSamples - skip);

    total.store(end, std::memory_order_release);
}

// Copies `count` ring samples from absolute index `first` into `out`, which gets two channels.
// The producer may overwrite the oldest slots during the copy, so the copy is checked against the
// reserved total afterwards and the overwritten front is dropped. Returns the absolute index of the
// first kept sample, or -1 when nothing is left.
std::int64_t copyValidRingWindow(const std::array<std::vector<float>, 2>& ring,
                                 const std::atomic<std::int64_t>& reserved,
                                 std::int64_t first, std::int64_t count,
                                 juce::AudioBuffer<float>& out)
{
    const auto capacity = static_cast<std::int64_t>(ring[0].size());

    if (capacity <= 0 || count <= 0 || count > capacity) {
        out.setSize(2, 0);
        return -1;
    }

    out.setSize(2, static_cast<int>(count));

    for (int channel = 0; channel < 2; ++channel)
        copyRingOut(ring[static_cast<std::size_t>(channel)], capacity, first, count,
                    out.getWritePointer(channel));

    std::atomic_thread_fence(std::memory_order_acquire);
    const auto kept = leadingValidSamples(first, count,
                                          reserved.load(std::memory_order_relaxed), capacity);

    if (kept <= 0) {
        out.setSize(2, 0);
        return -1;
    }

    const auto dropped = count - kept;

    if (dropped > 0) {
        for (int channel = 0; channel < 2; ++channel) {
            auto* samples = out.getWritePointer(channel);
            std::copy(samples + dropped, samples + count, samples);
        }
    }

    out.setSize(2, static_cast<int>(kept), true, false, true);
    return first + dropped;
}

// The same window copy against a plain snapshot of the ring and its reserved count.
std::int64_t copyValidRingWindow(const std::array<std::vector<float>, 2>& ring,
                                 std::int64_t reserved,
                                 std::int64_t first, std::int64_t count,
                                 juce::AudioBuffer<float>& out)
{
    const auto capacity = static_cast<std::int64_t>(ring[0].size());

    if (capacity <= 0 || count <= 0 || count > capacity) {
        out.setSize(2, 0);
        return -1;
    }

    out.setSize(2, static_cast<int>(count));

    for (int channel = 0; channel < 2; ++channel)
        copyRingOut(ring[static_cast<std::size_t>(channel)], capacity, first, count,
                    out.getWritePointer(channel));

    const auto kept = leadingValidSamples(first, count, reserved, capacity);

    if (kept <= 0) {
        out.setSize(2, 0);
        return -1;
    }

    const auto dropped = count - kept;

    if (dropped > 0) {
        for (int channel = 0; channel < 2; ++channel) {
            auto* samples = out.getWritePointer(channel);
            std::copy(samples + dropped, samples + count, samples);
        }
    }

    out.setSize(2, static_cast<int>(kept), true, false, true);
    return first + dropped;
}

double bufferEnergy(const juce::AudioBuffer<float>& buffer)
{
    double energy = 0.0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
        const auto* samples = buffer.getReadPointer(channel);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
            energy += static_cast<double>(samples[i]) * samples[i];
    }

    return energy;
}

bool isSilentHead(const juce::AudioBuffer<float>& head)
{
    const double count = static_cast<double>(head.getNumChannels()) * head.getNumSamples();
    return count <= 0.0 || std::sqrt(bufferEnergy(head) / count) <= kSeamMinRms;
}

// Sum of squared differences between ring channel `ringChannel` from `offset` and take channel
// `takeChannel`. Returns as soon as the sum passes `limit`, because such a candidate cannot win.
double headSquaredError(const juce::AudioBuffer<float>& ringWindow, int ringChannel, int offset,
                        const juce::AudioBuffer<float>& takeHead, int takeChannel, int headLength,
                        double limit)
{
    const float* ring = ringWindow.getReadPointer(ringChannel) + offset;
    const float* take = takeHead.getReadPointer(takeChannel);
    double sum = 0.0;

    for (int i = 0; i < headLength; ++i) {
        const double difference = static_cast<double>(ring[i]) - take[i];
        sum += difference * difference;

        if (sum > limit)
            break;
    }

    return sum;
}

std::atomic<int> gOfflineRenderDepth { 0 };

namespace {

juce::File recordingFolderForEdit(te::Edit& edit, const juce::File& unsavedRoot)
{
    if (edit.editFileRetriever) {
        const auto editFile = edit.editFileRetriever();
        if (editFile != juce::File{} && editFile.getParentDirectory().isDirectory())
            return editFile.getParentDirectory().getChildFile("Audio");
    }

    const auto editName = juce::File::createLegalFileName(edit.getName().trim());
    const auto root = unsavedRoot != juce::File{}
                          ? unsavedRoot
                          : AppPaths::documentsDir().getChildFile("Unsaved Recordings");
    return root.getChildFile(editName.isNotEmpty() ? editName : juce::String("Untitled"));
}

} // namespace

class KantusEngineBehaviour final : public te::EngineBehaviour {
public:
    /** The engine stops at 4 plugins on the master and 16 on a track, without a word. The
        master strip starts with an EQ, and "Master the song" adds three more. */
    te::EditLimits getEditLimits() override
    {
        te::EditLimits limits;
        limits.maxNumMasterPlugins = 16;
        limits.maxPluginsOnTrack = 32;
        return limits;
    }

    KantusEngineBehaviour(const std::atomic<int>& threadOverride,
                          const std::atomic<bool>& lowLatencyGraphFlag,
                          bool openDeviceManager,
                          juce::File unsavedRoot = {})
        : overrideThreads(threadOverride),
          removeBypassedInGraph(lowLatencyGraphFlag),
          openDeviceManagerOnStart(openDeviceManager),
          unsavedRecordingsRoot(std::move(unsavedRoot))
    {
    }

    bool autoInitialiseDeviceManager() override { return openDeviceManagerOnStart; }

    bool shouldBypassedPluginsBeRemovedFromPlaybackGraph() override
    {
        return gOfflineRenderDepth.load(std::memory_order_acquire) == 0
               && removeBypassedInGraph.load(std::memory_order_acquire);
    }

    // H-03 (R21 P21): the node player asks for this count when it builds a playback
    // context. 0 in the setting means every CPU, which is today's behaviour; the thread
    // pool strategy stays Tracktion's default (lightweightSemHybrid). Change the default
    // only after the Owner's measurement shows equal or fewer xruns and lower CPU.
    int getNumberOfCPUsToUseForAudio() override
    {
        if (gOfflineRenderDepth.load(std::memory_order_acquire) > 0)
            return 1;

        const int allCpus = juce::jmax(1, juce::SystemStats::getNumCpus());
        const int wanted = overrideThreads.load(std::memory_order_relaxed);

        return wanted > 0 ? juce::jmin(wanted, allCpus) : allCpus;
    }

    // Recordings go into the project's Audio folder (the bundle's own media folder). An unsaved
    // session records into Documents/Kantus/Unsaved Recordings, and saving the project copies
    // the files into its bundle. Tracktion's default was the working directory, which put the
    // takes next to Kantus.exe, where a rebuild could lose them. A headless session (self-tests,
    // the offline MCP child) records into its own temp folder instead: the self-tests had put
    // thousands of takes into the owner's Documents, which OneDrive syncs.
    juce::File getFileForNewAudioRecording(te::Track& track, const juce::String& fileExtension) override
    {
        auto& edit = track.edit;
        const juce::File folder = recordingFolderForEdit(edit, unsavedRecordingsRoot);

        auto trackName = juce::File::createLegalFileName(track.getName().trim());
        if (trackName.isEmpty())
            trackName = "Audio";

        const auto extension = fileExtension.startsWithChar('.') ? fileExtension : "." + fileExtension;
        for (int take = 1; take < 100000; ++take) {
            const auto file = folder.getChildFile(trackName + " Take " + juce::String(take) + extension);
            if (! file.exists())
                return file;
        }
        return {};
    }

    te::TimeRange getRangeToMuteWhilstRecording(te::Edit&, te::TimeRange punchRange) override
    {
        return rangeToMute != nullptr ? rangeToMute(punchRange) : te::TimeRange();
    }

    std::function<te::TimeRange(te::TimeRange)> rangeToMute;

private:
    const std::atomic<int>& overrideThreads;
    const std::atomic<bool>& removeBypassedInGraph;
    bool openDeviceManagerOnStart = true;
    juce::File unsavedRecordingsRoot;
};

te::AudioTrack* audioTrackAt(te::Edit& edit, int index)
{
    auto tracks = te::getAudioTracks(edit);
    if (index >= 0 && index < tracks.size())
        return tracks.getUnchecked(index);
    return nullptr;
}

const te::AudioTrack* audioTrackAt(const te::Edit& edit, int index)
{
    auto tracks = te::getAudioTracks(edit);
    if (index >= 0 && index < tracks.size())
        return tracks.getUnchecked(index);
    return nullptr;
}

float levelDbToLinear(float db) noexcept
{
    if (!std::isfinite(db) || db <= -99.5f)
        return 0.0f;
    return std::max(0.0f, te::dbToGain(db));
}

int currentProcessId()
{
#if JUCE_WINDOWS
    return static_cast<int>(GetCurrentProcessId());
#else
    return 0;
#endif
}

/** The stored worker count, read before the engine behaviour is built (plan 22 item 2H-B11). */
int readPersistedAudioThreads()
{
    const auto child = UserSettingsStore::readChildCopy(UserSettingsStore::getDefaultFile(), "AUDIO");
    if (child == nullptr)
        return 0;

    const int stored = child->getIntAttribute("audioThreads", 0);
    return stored <= 0 ? 0 : juce::jlimit(1, 256, stored);
}

} // namespace

AudioSession::AudioSession(bool openHardwareDevices)
    : hardwareDevicesOpened(openHardwareDevices)
{
    LeadInPlayback::install();

    // The saved worker count must be in place before the engine is built, because the
    // engine behaviour reads it when a playback context is created (plan 22 item 2H-B11).
    audioThreadsOverride.store(readPersistedAudioThreads(), std::memory_order_relaxed);
    // The capture rings exist before any callback can run. The device start only grows them.
    retrospectiveMidi = std::make_unique<std::array<RetrospectiveMidiEvent, kRetrospectiveMidiCapacity>>();
    midiLearnQueue = std::make_unique<std::array<MidiLearnSlot, kMidiLearnQueueCapacity>>();
    for (std::size_t i = 0; i < kMidiLearnQueueCapacity; ++i)
        (*midiLearnQueue)[i].sequence.store(static_cast<std::uint64_t>(i), std::memory_order_relaxed);
    growCaptureRings(quickPunchSampleRate);

    // Headless sessions (the offline MCP child and self-tests) get a unique per-instance
    // folder under tempDirectory/KantusHeadless so exit never deletes another session's
    // temp files or nests pid- paths inside persisted Tracktion tempDirectory settings.
    // Their unsaved recordings go there too, never into the owner's Documents.
    if (! openHardwareDevices) {
        static std::atomic<int> headlessSessionCounter { 0 };
        const int seq = headlessSessionCounter.fetch_add(1, std::memory_order_relaxed) + 1;
        const auto base = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusHeadless");
        base.createDirectory();
        headlessTempDirectory = base.getChildFile("pid-" + juce::String(currentProcessId())
                                                  + "-" + juce::String(seq));
        headlessTempDirectory.createDirectory();
        unsavedRecordingsRoot = headlessTempDirectory.getChildFile("Unsaved Recordings");
    }

    const auto passOn = [this](const juce::String& message) {
        lastEngineMessage = message;
        if (onProblem)
            onProblem(message);
    };

    if (openHardwareDevices) {
        engine = std::make_unique<te::Engine>(
            AppPaths::createPropertyStorage("Kantus"),
            std::make_unique<EngineMessages>(passOn),
            std::make_unique<KantusEngineBehaviour>(audioThreadsOverride, lowLatencyGraphRemoval, true));
    } else {
        engine = std::make_unique<te::Engine>(
            AppPaths::createPropertyStorage("Kantus"),
            std::make_unique<EngineMessages>(passOn),
            std::make_unique<KantusEngineBehaviour>(
                audioThreadsOverride, lowLatencyGraphRemoval, false, unsavedRecordingsRoot));
    }

    if (auto* behaviour = dynamic_cast<KantusEngineBehaviour*>(&engine->getEngineBehaviour()))
        behaviour->rangeToMute = [this](te::TimeRange recorded) { return rangeSilentWhileRecording(recorded); };

    te::EditPlaybackContext::enableNodeMemorySharing(true);
    engine->getPropertyStorage().setProperty(te::SettingID::retrospectiveRecord, 0);
    engine->getPluginManager().createBuiltInType<StarterInstrumentPlugin>();

    pluginHost = std::make_unique<PluginHostManager>(*engine);
    pluginHost->setLowLatencyGraphListener([this](bool active) {
        lowLatencyGraphRemoval.store(active, std::memory_order_release);
    });
    builtInRegistrationCountAtStartup = PluginHostManager::getBuiltInRegistrationCountForTest(*engine);

    if (headlessTempDirectory != juce::File{})
        engine->getTemporaryFileManager().setTempDirectory(headlessTempDirectory);

    edit = te::Edit::createSingleTrackEdit(*engine);
    edit->getTransport().addListener(this);
    projectController = std::make_unique<ProjectController>(*engine, *edit);
    projectController->isEmptyLap = [this](const te::AudioTrack& track, const juce::File& file) {
        return rehearsalController != nullptr && rehearsalController->playsOn(track)
               && RecordController::measureFilePeak(file) < RecordController::soundPeak;
    };
    projectController->setRuntimeBypassHooks(
        [this] {
            if (pluginHost != nullptr && edit != nullptr)
                pluginHost->suspendLowLatencyBypass(*edit);
        },
        [this] {
            if (pluginHost != nullptr)
                pluginHost->resumeLowLatencyBypass();
        });
    projectController->endRecording = [this] {
        const auto start = recordReturnTime;
        stop(false);
        edit->getTransport().setPosition(start);
    };
    projectController->setRenderClaimHooks(
        [this] { return tryClaimRender(); },
        [this] { releaseRenderClaim(); });
    // The host's own list: right however Low Latency Mode was switched on.
    projectController->setRuntimeBypassedPluginIdsProvider([this] {
        return pluginHost != nullptr ? pluginHost->getLowLatencyBypassedPluginIds()
                                     : std::vector<te::EditItemID> {};
    });
    projectController->setDurableStateChangeCallback([this] {
        stateRevision.fetch_add(1, std::memory_order_acq_rel);
        listeners.call([](Listener& l) { l.onSessionMutated(); });
    });

    seedStarterProject();

    if (openHardwareDevices) {
        projectController->setLiveHardwareOpen(true);
        configurePreferredHardware();
        auto& juceDm = getJuceDeviceManager();
        inputLevelMeter = juceDm.getInputLevelGetter();
        outputLevelMeter = juceDm.getOutputLevelGetter();
        juceDm.addMidiInputDeviceCallback({}, this);
        midiCallbackRegistered = true;
        juceDm.addChangeListener(this);
        engine->getDeviceManager().addChangeListener(this);
        deviceManagerListenerRegistered = true;

        bindDefaultHardwareInputs();
        attachMasterLevelClient();
    }

    komitesService = std::make_unique<komites::KomitesEngineService>(*engine,
                                                                    UserSettingsStore::getDefaultFile());
    komitesController = std::make_unique<komites::KomitesController>(*this, *komitesService);
    komitesService->setEdit(*edit, *projectController);
    komitesController->setEdit(*edit, *projectController);
    {
        auto* device = getJuceDeviceManager().getCurrentAudioDevice();
        komitesService->setDeviceFormat(device != nullptr ? device->getCurrentSampleRate() : 48000.0,
                                        device != nullptr ? device->getCurrentBufferSizeSamples() : 512);
    }

    // Session safety is created last so the seed and device setup do not count as
    // unsaved work. It also applies the 100 action undo history limit.
    undo::clearHistory(*edit);
    sessionSafety = std::make_unique<SessionSafety>(*projectController, *edit);
    sessionSafety->loadSettingsFromStore();
    aurisRequests = std::make_unique<AurisRequests>(*this);
    partWriter = std::make_unique<komites::PartWriter>(*this);
    playAsQueue = std::make_unique<PlayAsQueue>(*this);
    rehearsalController = std::make_unique<RehearsalController>(*this);
    sketchPreviewPlayer = std::make_unique<SketchPreviewPlayer>(*this);
    sketchController = std::make_unique<SketchController>(*this);
    attachUndoRevisionListener();

    if (hardwareDevicesOpened && engine != nullptr) {
        auto& juceDm = getJuceDeviceManager();

        if (juceDm.getCurrentAudioDevice() != nullptr && ! quickPunchInputCallbackAttached) {
            juceDm.addAudioCallback(this);
            quickPunchInputCallbackAttached = true;
        }
    }

    updateQuickPunchRollingState();
}

juce::File AudioSession::getImportedAudioFolder() const
{
    if (edit == nullptr)
        return {};
    return recordingFolderForEdit(*edit, unsavedRecordingsRoot);
}

void AudioSession::prepareForShutdown()
{
    asyncWorkAlive->store(false, std::memory_order_release);
    // Background renders and freezes still use the Edit, so stop them before anything is torn down.
    cancelAllBackgroundWork();

    // A scan blocked in a child process holds the worker lock; cancel it before engine teardown.
    if (pluginHost != nullptr)
        pluginHost->cancelScan();

    if (shutdownPrepared)
        return;

    shutdownPrepared = true;

    stopHostedAudio();
    if (sketchPreviewPlayer != nullptr)
        sketchPreviewPlayer->shutdown();

    // No playback context may be allocated for input changes once teardown starts.
    if (projectController != nullptr)
        projectController->setLiveHardwareOpen(false);

    cancelRecordGates();
    detachMasterLevelClient();
    detachMusicalTypingVirtualDevice(false);
    musicalTypingWindowOpen = false;
    musicalTypingTargetTrackId = {};

    if (engine != nullptr) {
        auto& juceDm = getJuceDeviceManager();
        if (midiCallbackRegistered)
            juceDm.removeMidiInputDeviceCallback({}, this);
        if (deviceManagerListenerRegistered) {
            juceDm.removeChangeListener(this);
            engine->getDeviceManager().removeChangeListener(this);
        }
        if (quickPunchInputCallbackAttached) {
            juceDm.removeAudioCallback(this);
            quickPunchInputCallbackAttached = false;
        }
    }

    inputLevelMeter = nullptr;
    outputLevelMeter = nullptr;

    detachUndoRevisionListener();

    if (pluginHost != nullptr)
        pluginHost->stopDeferredCapabilityWork();

    if (edit != nullptr) {
        edit->getTransport().removeListener(this);
        edit->getTransport().stop(false, false);
    }

    playAsQueue.reset();
    partWriter.reset();
    komitesController.reset();
    komitesService.reset();
    sessionSafety.reset();
    projectController.reset();
    edit.reset();

    // ARA-bound plugin instances are deleted asynchronously; the ARA module
    // must not be uninitialised while any instance is still alive.
    if (engine != nullptr) {
        std::atomic<bool> ready { false };
        engine->prepareForShutdown([&ready] {
            ready.store(true, std::memory_order_release);
        });

        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating()) {
            const auto deadline = juce::Time::getMillisecondCounter() + 15000;
            while (! ready.load(std::memory_order_acquire)
                   && juce::Time::getMillisecondCounter() < deadline) {
                mm->runDispatchLoopUntil(10);
            }
        }
    }

}

AudioSession::~AudioSession()
{
    prepareForShutdown();

    pluginHost.reset();
    if (engine != nullptr) {
        if (headlessTempDirectory != juce::File{})
            headlessTempDirectory.deleteRecursively();
        else
            engine->getTemporaryFileManager().getTempDirectory().deleteRecursively();
    }
    engine.reset();
}

void AudioSession::addListener(Listener* listener)
{
    if (listener != nullptr)
        listeners.add(listener);
}

void AudioSession::removeListener(Listener* listener)
{
    if (listener != nullptr)
        listeners.remove(listener);
}

void AudioSession::addBackgroundWork(BackgroundWork* work)
{
    if (work == nullptr)
        return;

    const juce::ScopedLock lock(backgroundWorkLock);
    backgroundWork.addIfNotAlreadyThere(work);
}

void AudioSession::removeBackgroundWork(BackgroundWork* work)
{
    const juce::ScopedLock lock(backgroundWorkLock);
    backgroundWork.removeAllInstancesOf(work);
}

void AudioSession::cancelAllBackgroundWork()
{
    juce::Array<BackgroundWork*> pending;
    {
        const juce::ScopedLock lock(backgroundWorkLock);
        pending = backgroundWork;
    }

    // Called outside the lock: a cancel may wait for a worker, and a worker must not need this lock.
    for (auto* work : pending)
        if (work != nullptr)
            work->cancelAndWaitForEditWork();

    if (projectController != nullptr)
        projectController->cancelAndWaitForExport();

    MessageThreadRenderStatus::releaseOrphans();
}

void AudioSession::flushPendingDocumentChanges()
{
    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();

    if (edit == nullptr || messageManager == nullptr || ! messageManager->isThisTheMessageThread())
        return;

    // The undo listener runs from this call, so changeListenerCallback has bumped the revision on return.
    edit->getUndoManager().dispatchPendingMessages();
}

void AudioSession::notifySessionMutated()
{
    stateRevision.fetch_add(1, std::memory_order_acq_rel);
    updateQuickPunchRollingState();

    if (sessionSafety != nullptr)
        sessionSafety->noteStateChanged();

    listeners.call([](Listener& l) { l.onSessionMutated(); });
}

void AudioSession::setUiHighlight(juce::String trackId, double startBeat, double endBeat,
                                  juce::String label, int ttlMs)
{
    uiHighlight.active = true;
    uiHighlight.trackId = std::move(trackId);
    uiHighlight.startBeat = std::min(startBeat, endBeat);
    uiHighlight.endBeat = std::max(startBeat, endBeat);
    uiHighlight.label = std::move(label);
    uiHighlight.expiresAtMs = ttlMs > 0 ? juce::Time::currentTimeMillis() + ttlMs : 0;
    listeners.call([](Listener& l) { l.onUiHighlightChanged(); });
}

void AudioSession::clearUiHighlight()
{
    if (! uiHighlight.active)
        return;

    uiHighlight = {};
    listeners.call([](Listener& l) { l.onUiHighlightChanged(); });
}

void AudioSession::setScreenshotProvider(ScreenshotProvider provider)
{
    screenshotProvider = std::move(provider);
}

bool AudioSession::captureScreenshot(const juce::File& file, int width, int height, float scale) const
{
    if (screenshotProvider == nullptr)
        return false;

    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();

    if (messageManager == nullptr || ! messageManager->isThisTheMessageThread())
        return false;

    return screenshotProvider(file, width, height, scale);
}

juce::String AudioSession::makeUndoSignature() const
{
    if (edit == nullptr)
        return {};

    auto signature = undo::makeHistoryPositionSignature(edit->getUndoManager());

    // An action that still sits in an open transaction is a document change even when the
    // label and the time match a saved step, so the marker travels with the position
    // (plan 22 item 2H-B04).
    if (edit->getUndoManager().canUndo() && undo::hasOpenTransaction(edit->getUndoManager()))
        signature << "|open";

    return signature;
}

void AudioSession::attachUndoRevisionListener()
{
    if (edit == nullptr)
        return;

    edit->getUndoManager().addChangeListener(this);
    lastUndoSignature = makeUndoSignature();
}

void AudioSession::detachUndoRevisionListener()
{
    if (edit != nullptr)
        edit->getUndoManager().removeChangeListener(this);

    lastUndoSignature.clear();
}

void AudioSession::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    if (source != nullptr && engine != nullptr && source == &getJuceDeviceManager()) {
        // A change made in Audio & MIDI Settings is the owner's choice; a device that matches
        // the saved setup is saved as it is. Anything else is a fallback: never save it.
        if (audioSettingsWindowOpen || getAudioDeviceState() == AudioDeviceState::ok) {
            persistAudioDeviceSetup();
        } else {
            // A device came or went (plugging the MOTU in makes Windows Audio report it). Allow
            // a few reconnect tries on the 2-second poll, which also gives the driver a moment.
            // A reconnect try makes JUCE send change messages of its own, after it returns:
            // those must not start another round, or a missing device is probed forever.
            const bool echoOfReconnect = audioReconnectInProgress
                                         || juce::Time::currentTimeMillis() < ignoreDeviceChangesUntilMs;
            if (! echoOfReconnect)
                audioReconnectTriesLeft = kAudioReconnectTries;
        }

        if (komitesService != nullptr) {
            auto* device = getJuceDeviceManager().getCurrentAudioDevice();
            komitesService->setDeviceFormat(device != nullptr ? device->getCurrentSampleRate() : 48000.0,
                                            device != nullptr ? device->getCurrentBufferSizeSamples() : 512);
        }
        return;
    }

    // Tracktion rebuilt its wave devices (layout change, driver change, endpoint change) and
    // dropped the bindings of devices that no longer exist: bind every track to its input again.
    if (source != nullptr && engine != nullptr && source == &engine->getDeviceManager()) {
        if (projectController != nullptr && edit != nullptr) {
            projectController->reapplyTrackInputs();
            if (hardwareDevicesOpened && musicalTypingWindowOpen)
                attachMusicalTypingVirtualDevice();
            // Refresh the input labels and R buttons; this is not an edit, so no unsaved mark.
            stateRevision.fetch_add(1, std::memory_order_acq_rel);
            listeners.call([](Listener& l) { l.onSessionMutated(); });
        }
        return;
    }

    // One bump per change of undo history position. The undo history is the document
    // model, so undo and redo both change this signature, and so does a new transaction
    // that reuses an earlier label (its time stamp and depth differ).
    const auto signature = makeUndoSignature();
    if (signature == lastUndoSignature)
        return;

    lastUndoSignature = signature;
    documentRevision.fetch_add(1, std::memory_order_acq_rel);
    stateRevision.fetch_add(1, std::memory_order_acq_rel);
    listeners.call([](Listener& l) { l.onSessionMutated(); });
}

void AudioSession::attachMasterLevelClient()
{
    detachMasterLevelClient();
    if (edit == nullptr)
        return;

    if (auto* ctx = edit->getTransport().getCurrentPlaybackContext()) {
        ctx->masterLevels.addClient(masterLevelClient);
        attachedMasterLevels = &ctx->masterLevels;
    }
}

void AudioSession::detachMasterLevelClient()
{
    if (auto* lm = attachedMasterLevels.get())
        lm->removeClient(masterLevelClient);
    attachedMasterLevels = nullptr;
    masterLevelClient.reset();
    lastMasterPeakL.store(0.0f, std::memory_order_relaxed);
    lastMasterPeakR.store(0.0f, std::memory_order_relaxed);
}

void AudioSession::bindDefaultHardwareInputs()
{
    if (!hardwareDevicesOpened || engine == nullptr || edit == nullptr)
        return;

    // Hardware inputs are mono unless a track wants a pair as stereo. The old code set a mono
    // channel configuration on the stereo device in memory only, so the PodMic still recorded
    // as a pair with a silent right side. The layout change is saved by Tracktion and rebuilds
    // the devices asynchronously; onTracktionDevicesRebuilt binds the tracks again.
    projectController->normaliseInputLayout();

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr)
            instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
    }

    edit->playInStopEnabled = false;
    edit->getTransport().ensureContextAllocated();

    // Track 0 (Vocals): Input 1, mono, disarmed, monitoring off.
    if (auto* vocalTrack = audioTrackAt(*edit, 0)) {
        if (projectController->getTrackInput(*vocalTrack).isNone()
            && ! ProjectController::isMidiTrack(*vocalTrack))
            projectController->setTrackInput(*vocalTrack, { 0, false });
    }
    projectController->reapplyTrackInputs();

    // Track 1 (MIDI): prioritize Launchkey / Novation physical MIDI device, else first physical MIDI device.
    if (auto* midiTrack = audioTrackAt(*edit, 1)) {
        te::InputDeviceInstance* preferredMidi = nullptr;
        te::InputDeviceInstance* fallbackMidi = nullptr;

        for (auto* instance : edit->getAllInputDevices()) {
            if (instance == nullptr)
                continue;
            if (instance->getInputDevice().getDeviceType() != te::InputDevice::physicalMidiDevice)
                continue;

            const auto devName = instance->getInputDevice().getName();
            if (devName.containsIgnoreCase("Launchkey") || devName.containsIgnoreCase("Novation")) {
                preferredMidi = instance;
                break;
            }
            if (fallbackMidi == nullptr)
                fallbackMidi = instance;
        }

        if (auto* chosenMidi = (preferredMidi != nullptr) ? preferredMidi : fallbackMidi) {
            [[maybe_unused]] auto res = chosenMidi->setTarget(midiTrack->itemID, true, &edit->getUndoManager(), 0);
            chosenMidi->setRecordingEnabled(midiTrack->itemID, false);
            chosenMidi->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
        }
    }
}

void AudioSession::seedStarterProject()
{
    if (edit == nullptr || pluginHost == nullptr)
        return;

    edit->ensureNumberOfAudioTracks(2);

    // Master volume at unity 0.0 dB
    edit->setMasterVolumeSliderPos(te::decibelsToVolumeFaderPosition(0.0f));

    if (auto* tempoSetting = edit->tempoSequence.getTempo(0))
        tempoSetting->setBpm(120.0);

    const auto loopStart = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 0, te::BeatDuration::fromBeats(0.0) });
    const auto loopEnd = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 4, te::BeatDuration::fromBeats(0.0) });
    edit->getTransport().setLoopRange({ loopStart, loopEnd });
    edit->clickTrackEnabled = true;
    edit->clickTrackRecordingOnly = true;
    edit->playInStopEnabled = false;
    edit->setCountInMode(te::Edit::CountIn::oneBar);

    // Track 0: Lead Vocal Audio Track (clean and ready to record immediately, with no placeholder empty takes!)
    if (auto* vocalTrack = audioTrackAt(*edit, 0)) {
        vocalTrack->setName("Vocals");
        vocalTrack->state.setProperty("kantusTrackKind", "audio", nullptr);
        ProjectController::seedTrackInput(*vocalTrack, { 0, false });

        auto* eq = vocalTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
        if (eq == nullptr) {
            if (auto eqPtr = pluginHost->insertBuiltInOnTrack(*vocalTrack, ChannelEqPlugin::xmlTypeName))
                eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());
        }
        if (eq != nullptr) {
            ChannelEqPlugin::Band lowCut;
            lowCut.enabled = true;
            lowCut.type = ChannelEqPlugin::LowCut;
            lowCut.freqHz = 85.0f;
            lowCut.gainDb = 0.0f;
            lowCut.q = 0.707f;
            eq->setBand(0, lowCut);

            ChannelEqPlugin::Band mudDip;
            mudDip.enabled = true;
            mudDip.type = ChannelEqPlugin::Peak;
            mudDip.freqHz = 260.0f;
            mudDip.gainDb = -2.2f;
            mudDip.q = 1.4f;
            eq->setBand(2, mudDip);

            ChannelEqPlugin::Band presence;
            presence.enabled = true;
            presence.type = ChannelEqPlugin::Peak;
            presence.freqHz = 3400.0f;
            presence.gainDb = 2.0f;
            presence.q = 1.1f;
            eq->setBand(5, presence);

            ChannelEqPlugin::Band airShelf;
            airShelf.enabled = true;
            airShelf.type = ChannelEqPlugin::HighShelf;
            airShelf.freqHz = 9800.0f;
            airShelf.gainDb = 2.6f;
            airShelf.q = 0.707f;
            eq->setBand(7, airShelf);
        }

        if (vocalTrack->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr)
            if (auto dynPtr = pluginHost->insertBuiltInOnTrack(*vocalTrack, ChannelDynamicsPlugin::xmlTypeName))
                if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(dynPtr.get()))
                    dyn->setLimiterEnabled(true); // K2: the vocal chain opts in to its safety ceiling

        if (vocalTrack->pluginList.findFirstPluginOfType<UtilityTunerPlugin>() == nullptr)
            pluginHost->insertBuiltInOnTrack(*vocalTrack, UtilityTunerPlugin::xmlTypeName);
    }

    // Track 1: Starter Instrument MIDI Track with 4-bar chord & melody clip
    if (auto* midiTrack = audioTrackAt(*edit, 1)) {
        midiTrack->setName("Electric Piano");
        midiTrack->state.setProperty("kantusTrackKind", "midi", nullptr);

        auto* starter = midiTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
        if (starter == nullptr) {
            if (auto instPtr = pluginHost->insertBuiltInOnTrack(*midiTrack, StarterInstrumentPlugin::xmlTypeName, 0))
                starter = dynamic_cast<StarterInstrumentPlugin*>(instPtr.get());
        }
        if (starter != nullptr)
            starter->setPreset(0); // Warm Electric Piano

        auto* eq = midiTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
        if (eq == nullptr) {
            if (auto eqPtr = pluginHost->insertBuiltInOnTrack(*midiTrack, ChannelEqPlugin::xmlTypeName))
                eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());
        }
        if (eq != nullptr) {
            ChannelEqPlugin::Band warmShelf;
            warmShelf.enabled = true;
            warmShelf.type = ChannelEqPlugin::LowShelf;
            warmShelf.freqHz = 140.0f;
            warmShelf.gainDb = 1.5f;
            warmShelf.q = 0.707f;
            eq->setBand(1, warmShelf);

            ChannelEqPlugin::Band tineBell;
            tineBell.enabled = true;
            tineBell.type = ChannelEqPlugin::Peak;
            tineBell.freqHz = 3200.0f;
            tineBell.gainDb = 1.4f;
            tineBell.q = 1.2f;
            eq->setBand(5, tineBell);
        }

        if (midiTrack->getClips().isEmpty()) {
            const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto endTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
            if (auto clip = midiTrack->insertMIDIClip("Electric Piano Chords",
                                                      te::TimeRange(startTime, endTime),
                                                      nullptr)) {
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
        }
    }

    // Master Bus: Channel EQ + Brickwall Safety Limiter (inserted via ValueTree + initialiseFully)
    auto& masterList = edit->getMasterPluginList();
    if (masterList.findFirstPluginOfType<ChannelEqPlugin>() == nullptr) {
        if (auto masterEq = pluginHost->insertBuiltInOnMaster(*edit, ChannelEqPlugin::xmlTypeName)) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(masterEq.get())) {
                ChannelEqPlugin::Band masterAir;
                masterAir.enabled = true;
                masterAir.type = ChannelEqPlugin::HighShelf;
                masterAir.freqHz = 11500.0f;
                masterAir.gainDb = 1.0f;
                masterAir.q = 0.707f;
                eq->setBand(7, masterAir);
            }
        }
    }
    if (masterList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr) {
        if (auto masterDyn = pluginHost->insertBuiltInOnMaster(*edit, ChannelDynamicsPlugin::xmlTypeName)) {
            if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(masterDyn.get())) {
                dyn->setGateEnabled(false);
                dyn->setCompEnabled(false);
                dyn->setLimiterEnabled(true);
                dyn->setCeilingDb(-0.3f);
                PluginHostManager::tagSafetyLimiter(*dyn);
            }
        }
    }
}

std::unique_ptr<te::Edit> AudioSession::replaceEdit(std::unique_ptr<te::Edit> newEdit)
{
    if (newEdit == nullptr)
        return {};

    // Old drum machine kits keep their sampler and become filter plus input routing.
    DrumMachineKitController::migrateLegacyKits(*newEdit);

    // Background work reads the outgoing Edit, so it must stop before the swap.
    cancelAllBackgroundWork();

    detachMasterLevelClient();

    if (pluginHost != nullptr && edit != nullptr && lowLatencyEnabled.load(std::memory_order_relaxed)) {
        pluginHost->setLowLatencyMode(*edit, false);
    }

    detachMusicalTypingVirtualDevice(false);
    musicalTypingWindowOpen = false;
    musicalTypingTargetTrackId = {};

    detachUndoRevisionListener();

    if (edit != nullptr) {
        edit->getTransport().removeListener(this);
        edit->getTransport().stop(false, false);
        // The stop above is not synced, because the listener is gone. Drop the outgoing Edit's
        // pass state and forget that playback was running, so the new Edit starts stopped.
        AutomationController::forgetTransportPass(*edit);
    }

    automationTransportPlaying = false;

    newEdit->playInStopEnabled = false;
    // The click setting is the project's own (new projects: on while recording only).

    // Re-point the helpers while both edits are alive: SessionSafety detaches its
    // undo listener from the outgoing edit inside setEdit.
    if (projectController != nullptr)
        projectController->setEdit(*newEdit);

    if (sessionSafety != nullptr)
        sessionSafety->setEdit(*newEdit);

    auto outgoing = std::exchange(edit, std::move(newEdit));
    if (outgoing != nullptr)
        outgoing->getTransport().freePlaybackContext();
    edit->getTransport().addListener(this);
    lowLatencyEnabled.store(false, std::memory_order_relaxed);
    legacyLowLatencyNotice = LowLatencyMigration::scan(*edit);
    attachUndoRevisionListener();

    if (komitesService != nullptr)
        komitesService->setEdit(*edit, *projectController);
    if (komitesController != nullptr)
        komitesController->setEdit(*edit, *projectController);

    if (hardwareDevicesOpened) {
        auto& dm = engine->getDeviceManager();
        if (auto* wip = dm.getWaveInDevice(0))
            wip->setMonitorMode(te::InputDevice::MonitorMode::off);
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr)
                instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
        }
        edit->playInStopEnabled = false;
        edit->getTransport().ensureContextAllocated();
        attachMasterLevelClient();

        // The loaded project's tracks get the inputs they were saved with (older projects:
        // the inputs their routes imply), on a mono-first layout.
        if (projectController != nullptr) {
            projectController->normaliseInputLayout();
            projectController->reapplyTrackInputs();
        }
    }

    applyRecordingOverlapPolicyToDevices();
    forgetWhatWasPlayed();

    documentRevision.fetch_add(1, std::memory_order_acq_rel);
    stateRevision.fetch_add(1, std::memory_order_acq_rel);
    if (aurisRequests != nullptr)
        aurisRequests->reset();

    listeners.call([this](Listener& l) { l.onEditReplaced(*edit); });
    return outgoing;
}

bool AudioSession::isRehearsing() const
{
    return rehearsalController != nullptr && rehearsalController->isActive();
}

bool AudioSession::mergesMidiRecordings() const
{
    return ! isRehearsing()
           && projectController->getOverlapMidiMode() == ProjectController::OverlapRecordingMode::merge;
}

te::TimeRange AudioSession::rangeSilentWhileRecording(te::TimeRange recorded) const
{
    if (edit == nullptr || projectController == nullptr)
        return {};

    // A recording on a new track plays along with the old one. A cycle makes takes in every mode.
    if (projectController->getOverlapAudioMode() == ProjectController::OverlapRecordingMode::newTrack
        && ! RecordController::isReplaceEnabled(*edit) && ! edit->getTransport().looping.get())
        return {};

    // The band rehearses to what is on the selected track.
    if (rehearsalController != nullptr && rehearsalController->getStatus().playsOnTrackId.isNotEmpty())
        return {};

    if (! autopunchPassTrim)
        return recorded;

    const auto& ts = edit->tempoSequence;
    return recorded.getIntersectionWith({ ts.toTime(te::BeatPosition::fromBeats(autopunchPassStartBeat)),
                                          ts.toTime(te::BeatPosition::fromBeats(std::max(autopunchPassStartBeat, autopunchPassEndBeat))) });
}

void AudioSession::applyRecordingOverlapPolicyToDevices()
{
    if (engine == nullptr || projectController == nullptr)
        return;

    const bool merge = mergesMidiRecordings();
    const bool replace = ! isRehearsing()
                         && projectController->getOverlapMidiMode() == ProjectController::OverlapRecordingMode::replace;

    for (const auto& midiDev : engine->getDeviceManager().getMidiInDevices()) {
        if (midiDev != nullptr) {
            midiDev->mergeRecordings = merge;
            midiDev->replaceExistingClips = replace;
        }
    }
}

void AudioSession::configurePreferredHardware()
{
    auto& juceDm = getJuceDeviceManager();
    const auto inventory = AudioDeviceSettings::inventoryFromManager(juceDm);
    AudioDeviceSettings store(AudioDeviceSettings::getDefaultFile());

    AudioDeviceSnapshot desired;
    bool usedSavedSetup = false;
    bool preserveSavedSetup = false;
    AudioDeviceSnapshot saved;
    if (store.load(saved)) {
        const auto reason = AudioDeviceSettings::unavailableReason(saved, inventory);
        if (reason.isEmpty()) {
            desired = saved;
            usedSavedSetup = true;
        } else {
            audioFallbackNoticePending.store(true, std::memory_order_release);
            preserveSavedSetup = true;
        }
    } else if (AudioDeviceSettings::hasMotuDevice(inventory)) {
        desired = AudioDeviceSettings::motuQuickPreset(inventory);
    }

    // Prefer the interface's own ASIO driver (lower latency, true per-channel inputs, no Windows
    // processing). A setup saved on Windows Audio or DirectSound moves to it once; if Doc picks
    // another driver later, that choice sticks. Wrapper drivers are never picked.
    bool switchingToAsio = false;
    if (! AudioDeviceSettings::isAsioType(desired.deviceType) && ! store.asioPreferenceApplied()) {
        const auto asio = AudioDeviceSettings::vendorAsioPreset(juceDm);
        store.markAsioPreferenceApplied();
        if (asio.isValid()) {
            desired = asio;
            usedSavedSetup = false;
            switchingToAsio = true;
        }
    }

    if (desired.isValid()) {
        // Capture the pre-apply state: applyAudioDeviceSnapshot switches type
        // before setAudioDeviceSetup, so a failure must restore the setup from
        // before the call, not the half-switched one.
        const auto previous = juceDm.getAudioDeviceSetup();
        const auto previousType = juceDm.getCurrentAudioDeviceType();

        juce::String error;
        if (!applyAudioDeviceSnapshot(desired, &error)) {
            // The ASIO driver would not open (busy in another app, unplugged): stay on the
            // setup that was saved before, quietly apart from one notice.
            if (switchingToAsio && saved.isValid() && applyAudioDeviceSnapshot(saved, nullptr)) {
                pendingAudioNotice = "Kantus tried the " + desired.inputDevice
                                     + " ASIO driver but could not open it (" + error
                                     + "). It stays on " + saved.deviceType + ".";
            } else {
                restoreAudioDeviceSetup(previous, previousType);

                if (switchingToAsio)
                    pendingAudioNotice = "Kantus tried the " + desired.inputDevice
                                         + " ASIO driver but could not open it (" + error
                                         + "). It uses " + juceDm.getCurrentAudioDeviceType() + " instead.";
                else
                    audioFallbackNoticePending.store(true, std::memory_order_release);

                if (saved.isValid())
                    preserveSavedSetup = true;
            }
            audioDeviceReport = error;
        } else if (switchingToAsio) {
            pendingAudioNotice = "Audio now runs on the " + desired.inputDevice
                                 + " ASIO driver (48 kHz, 128 samples): lower latency and true mono inputs."
                                   " You can change it in Audio Settings.";
            preserveSavedSetup = false;
        }
    } else {
        // No saved setup and no MOTU preset: open the system default so the
        // transport still has a clock.
        juceDm.initialise(2, 2, nullptr, true);
    }

    if (juceDm.getCurrentAudioDevice() != nullptr) {
        const auto actual = AudioDeviceSettings::snapshotFromManager(juceDm);
        if (actual.isValid() && ! preserveSavedSetup) {
            store.save(actual);
            invalidateAudioDeviceCache();
        }
        if (!usedSavedSetup)
            audioDeviceReport = AudioDeviceSettings::formatRequestedVersusActual(
                desired.bufferSize, actual.bufferSize, desired.sampleRate, actual.sampleRate);
    }

    // Enable available MIDI inputs, prioritizing Launchkey/Novation.
    const auto midiInputs = juce::MidiInput::getAvailableDevices();
    for (const auto& info : midiInputs) {
        if (info.name.containsIgnoreCase("Launchkey") || info.name.containsIgnoreCase("Novation"))
            juceDm.setMidiInputDeviceEnabled(info.identifier, true);
    }
    for (const auto& info : midiInputs)
        juceDm.setMidiInputDeviceEnabled(info.identifier, true);
}

void AudioSession::restoreAudioDeviceSetup(const juce::AudioDeviceManager::AudioDeviceSetup& previous,
                                           const juce::String& previousType)
{
    auto& juceDm = getJuceDeviceManager();
    if (previousType.isNotEmpty())
        juceDm.setCurrentAudioDeviceType(previousType, true);
    juceDm.setAudioDeviceSetup(previous, true);

    // If there was nothing to fall back to, open the system default.
    if (juceDm.getCurrentAudioDevice() == nullptr)
        juceDm.initialise(2, 2, nullptr, true);
}

bool AudioSession::loadSavedAudioDeviceCached(AudioDeviceSnapshot& out) const
{
    const auto file = AudioDeviceSettings::getDefaultFile();
    const auto modTime = file.getLastModificationTime();
    if (! audioDeviceCacheValid || modTime != audioDeviceFileModTime) {
        AudioDeviceSnapshot loaded;
        audioDeviceHasSaved = AudioDeviceSettings(file).load(loaded);
        cachedAudioDeviceSnapshot = loaded;
        audioDeviceFileModTime = modTime;
        audioDeviceCacheValid = true;
    }
    if (audioDeviceHasSaved)
        out = cachedAudioDeviceSnapshot;
    return audioDeviceHasSaved;
}

AudioDeviceState AudioSession::getAudioDeviceState() const
{
    if (engine == nullptr)
        return AudioDeviceState::missing;

    AudioDeviceSnapshot saved;
    const bool hasSaved = loadSavedAudioDeviceCached(saved);
    auto& juceDm = const_cast<juce::AudioDeviceManager&>(getJuceDeviceManager());
    const auto actual = AudioDeviceSettings::snapshotFromManager(juceDm);
    auto* device = juceDm.getCurrentAudioDevice();
    return describeAudioDeviceState(saved, hasSaved, actual, device != nullptr && device->isPlaying());
}

bool AudioSession::tryReconnectSavedDevice(juce::String& error)
{
    error.clear();

    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();
    if (messageManager == nullptr || ! messageManager->isThisTheMessageThread()) {
        error = "Audio device changes must run on the message thread";
        return false;
    }

    if (engine == nullptr || edit == nullptr) {
        error = "Audio session is not ready";
        return false;
    }

    auto& transport = edit->getTransport();
    if (transport.isPlaying() || transport.isRecording()) {
        error = "The transport is running";
        return false;
    }

    AudioDeviceSnapshot saved;
    if (! AudioDeviceSettings(AudioDeviceSettings::getDefaultFile()).load(saved) || ! saved.isValid()) {
        error = "No saved audio device setup";
        return false;
    }

    auto& juceDm = getJuceDeviceManager();
    const auto previous = juceDm.getAudioDeviceSetup();
    const auto previousType = juceDm.getCurrentAudioDeviceType();

    struct ReconnectGuard {
        bool& flag;
        explicit ReconnectGuard(bool& f) : flag(f) { flag = true; }
        ~ReconnectGuard() { flag = false; }
    } guard(audioReconnectInProgress);

    juce::String applyError;
    if (! applyAudioDeviceSnapshot(saved, &applyError)) {
        restoreAudioDeviceSetup(previous, previousType);
        error = applyError.isNotEmpty() ? applyError : juce::String("Audio device could not be opened");
        return false;
    }

    pendingAudioNotice = "Reconnected to " + saved.outputDevice + ".";
    if (komitesService != nullptr) {
        auto* device = juceDm.getCurrentAudioDevice();
        komitesService->setDeviceFormat(device != nullptr ? device->getCurrentSampleRate() : 48000.0,
                                        device != nullptr ? device->getCurrentBufferSizeSamples() : 512);
    }
    return true;
}

void AudioSession::attemptSavedAudioDeviceReconnect()
{
    if (engine == nullptr || edit == nullptr || audioReconnectInProgress)
        return;

    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();
    if (messageManager == nullptr || ! messageManager->isThisTheMessageThread())
        return;

    AudioDeviceSnapshot saved;
    const bool hasSaved = loadSavedAudioDeviceCached(saved);
    auto& juceDm = getJuceDeviceManager();
    const auto actual = AudioDeviceSettings::snapshotFromManager(juceDm);
    auto* device = juceDm.getCurrentAudioDevice();
    const auto state = describeAudioDeviceState(saved, hasSaved, actual, device != nullptr && device->isPlaying());
    auto& transport = edit->getTransport();
    const bool transportStopped = ! transport.isPlaying() && ! transport.isRecording();
    const auto nowMs = juce::Time::currentTimeMillis();

    if (! shouldTryReconnect(state, hasSaved, transportStopped, nowMs - lastAudioReconnectTryMs))
        return;

    lastAudioReconnectTryMs = nowMs;
    --audioReconnectTriesLeft;
    juce::String error;
    if (tryReconnectSavedDevice(error))
        audioReconnectTriesLeft = 0;
    ignoreDeviceChangesUntilMs = juce::Time::currentTimeMillis() + 1500;
}

void AudioSession::pollAudioDeviceReconnect()
{
    // Only after a device change: trying to open a missing ASIO driver on a timer would
    // interrupt the fallback device (and a Jam on it) every few seconds.
    if (audioSettingsWindowOpen || audioReconnectTriesLeft <= 0)
        return;

    attemptSavedAudioDeviceReconnect();
}

bool AudioSession::applyAudioDeviceSnapshot(const AudioDeviceSnapshot& snapshot, juce::String* error)
{
    auto& juceDm = getJuceDeviceManager();

    if (snapshot.deviceType.isNotEmpty())
        juceDm.setCurrentAudioDeviceType(snapshot.deviceType, true);

    auto setup = AudioDeviceSettings::buildSetup(juceDm.getAudioDeviceSetup(), snapshot);

    const auto setupError = juceDm.setAudioDeviceSetup(setup, true);
    if (setupError.isNotEmpty() || juceDm.getCurrentAudioDevice() == nullptr) {
        if (error != nullptr)
            *error = setupError.isNotEmpty() ? setupError : "Audio device could not be opened";
        return false;
    }

    const auto actual = AudioDeviceSettings::snapshotFromManager(juceDm);
    audioDeviceReport = AudioDeviceSettings::formatRequestedVersusActual(
        setup.bufferSize, actual.bufferSize, setup.sampleRate, actual.sampleRate);
    AudioDeviceSettings(AudioDeviceSettings::getDefaultFile()).save(actual);
    invalidateAudioDeviceCache();

    if (! quickPunchInputCallbackAttached) {
        juceDm.addAudioCallback(this);
        quickPunchInputCallbackAttached = true;
    }

    return true;
}

void AudioSession::persistAudioDeviceSetup()
{
    if (!hardwareDevicesOpened || engine == nullptr)
        return;

    auto& juceDm = getJuceDeviceManager();
    if (juceDm.getCurrentAudioDevice() == nullptr)
        return;

    const auto actual = AudioDeviceSettings::snapshotFromManager(juceDm);
    if (actual.isValid()) {
        AudioDeviceSettings(AudioDeviceSettings::getDefaultFile()).save(actual);
        invalidateAudioDeviceCache();
    }
}

bool AudioSession::applyAudioCommand(const juce::String& commandId,
                                     const juce::StringPairArray& arguments,
                                     juce::String* error)
{
    if (!hardwareDevicesOpened || engine == nullptr) {
        if (error != nullptr)
            *error = "Audio hardware is not open";
        return false;
    }

    auto& juceDm = getJuceDeviceManager();
    auto setup = juceDm.getAudioDeviceSetup();

    if (commandId == "kantus.audio.setDevice") {
        const auto type = arguments.getValue("type", {});
        const auto input = arguments.getValue("input", {});
        const auto output = arguments.getValue("output", {});
        if (type.isNotEmpty()) {
            juceDm.setCurrentAudioDeviceType(type, true);
            setup = juceDm.getAudioDeviceSetup();
        }
        if (input.isNotEmpty())
            setup.inputDeviceName = input;
        if (output.isNotEmpty())
            setup.outputDeviceName = output;
    } else if (commandId == "kantus.audio.setSampleRate") {
        const double rate = arguments.getValue("sampleRate", "0").getDoubleValue();
        if (rate > 0.0)
            setup.sampleRate = rate;
    } else if (commandId == "kantus.audio.setBufferSize") {
        const int size = arguments.getValue("bufferSize", "0").getIntValue();
        if (size > 0)
            setup.bufferSize = size;
    } else {
        if (error != nullptr)
            *error = "Unknown audio command";
        return false;
    }

    const auto setupError = juceDm.setAudioDeviceSetup(setup, true);
    if (setupError.isNotEmpty()) {
        if (error != nullptr)
            *error = setupError;
        audioFallbackNoticePending.store(true, std::memory_order_release);
        return false;
    }

    persistAudioDeviceSetup();
    notifySessionMutated();
    return true;
}

bool AudioSession::startHostedAudio(double sampleRate, int blockSize, juce::String* error, int outputDelay)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (hardwareDevicesOpened || engine == nullptr || edit == nullptr)
        return fail("hosted audio needs a headless session");

    if (hostedAudioRunning.load(std::memory_order_acquire))
        stopHostedAudio();

    auto& dm = engine->getDeviceManager();
    // Blocks may arrive faster or slower than real time; the CPU guard must not mute them.
    dm.setCpuLimitBeforeMuting(1000.0);

    // Every Komites player core and the listen hub must know the hosted format before the
    // graph is built at that rate; the device manager's later change callback is then a no-op.
    if (komitesService != nullptr)
        komitesService->setDeviceFormat(sampleRate, blockSize);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = sampleRate;
    params.blockSize = blockSize;
    params.inputChannels = 2;
    params.outputChannels = 2;
    params.outputLatencyNumSamples = outputDelay;

    auto& hosted = dm.getHostedAudioDeviceInterface();
    hosted.initialise(params);
    hosted.prepareToPlay(sampleRate, blockSize);
    dm.dispatchPendingUpdates();

    auto& juceDm = getJuceDeviceManager();
    if (juceDm.getCurrentAudioDevice() == nullptr)
        return fail("the hosted device did not open");

    // Set before the callback is attached: a block arriving between the attachment and the
    // flag would otherwise take the hardware branch and read the shared hosted buffer.
    hostedAudioRunning.store(true, std::memory_order_release);
    if (! quickPunchInputCallbackAttached) {
        juceDm.addAudioCallback(this);
        quickPunchInputCallbackAttached = true;
    }

    if (projectController != nullptr) {
        projectController->normaliseInputLayout();
        dm.dispatchPendingUpdates();
        if (auto* track0 = audioTrackAt(*edit, 0);
            track0 != nullptr && ! ProjectController::isMidiTrack(*track0)
            && ! ProjectController::isAuxBusTrack(*track0)
            && ! ProjectController::hasExplicitTrackInput(*track0))
        {
            ProjectController::seedTrackInput(*track0, { 0, false });
        }
        projectController->setLiveHardwareOpen(true);
        projectController->reapplyTrackInputs();
    }

    edit->dispatchPendingUpdatesSynchronously();
    edit->getTransport().ensureContextAllocated(true);
    return true;
}

void AudioSession::processHostedBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (! hostedAudioRunning.load(std::memory_order_acquire) || engine == nullptr)
        return;

    takeInput(buffer.getArrayOfReadPointers(), buffer.getNumChannels(), buffer.getNumSamples());
    engine->getDeviceManager().getHostedAudioDeviceInterface().processBlock(buffer, midi);
}

void AudioSession::stopHostedAudio()
{
    if (! hostedAudioRunning.load(std::memory_order_acquire) || engine == nullptr)
        return;

    hostedAudioRunning.store(false, std::memory_order_release);

    if (edit != nullptr)
        edit->getTransport().stop(false, true);

    if (projectController != nullptr)
        projectController->setLiveHardwareOpen(false);

    auto& juceDm = getJuceDeviceManager();
    if (quickPunchInputCallbackAttached) {
        juceDm.removeAudioCallback(this);
        quickPunchInputCallbackAttached = false;
    }

    juceDm.closeAudioDevice();
    engine->getDeviceManager().removeHostedAudioDeviceInterface();
    engine->getDeviceManager().dispatchPendingUpdates();
    if (edit != nullptr) {
        edit->getTransport().freePlaybackContext();
        edit->dispatchPendingUpdatesSynchronously();
    }
}

juce::AudioDeviceManager& AudioSession::getJuceDeviceManager() noexcept
{
    return engine->getDeviceManager().deviceManager;
}

const juce::AudioDeviceManager& AudioSession::getJuceDeviceManager() const noexcept
{
    return engine->getDeviceManager().deviceManager;
}

namespace {
juce::String formatDeviceInventory(juce::AudioDeviceManager& juceDm, bool includeActiveState)
{
    juce::StringArray lines;

    lines.add("Kantus Audio & MIDI Device Inventory");
    lines.add("====================================");

    if (includeActiveState) {
        if (auto* current = juceDm.getCurrentAudioDevice()) {
            lines.add("Active Audio Type:   " + juceDm.getCurrentAudioDeviceType());
            lines.add("Active Audio Device: " + current->getName());
            lines.add("Sample Rate:         " + juce::String(current->getCurrentSampleRate(), 0) + " Hz");
            lines.add("Buffer Size:         " + juce::String(current->getCurrentBufferSizeSamples()) + " samples");
            lines.add("Input Channels:      " + juce::String(current->getInputChannelNames().size()));
            lines.add("Output Channels:     " + juce::String(current->getOutputChannelNames().size()));
        } else {
            lines.add("Active Audio Device: (none open)");
        }
        lines.add("");
    } else {
        lines.add("Probe Mode:          Silent (no audio streams opened)");
        lines.add("");
    }

    lines.add("Audio Device Types:");
    for (auto* type : juceDm.getAvailableDeviceTypes()) {
        if (type == nullptr)
            continue;
        type->scanForDevices();
        lines.add("  [" + type->getTypeName() + "]");

        const auto inputs = type->getDeviceNames(true);
        lines.add("    Inputs (" + juce::String(inputs.size()) + "):");
        for (const auto& name : inputs) {
            const juce::String tag = name.containsIgnoreCase("MOTU") ? " [MOTU match]" : "";
            lines.add("      - " + name + tag);
        }

        const auto outputs = type->getDeviceNames(false);
        lines.add("    Outputs (" + juce::String(outputs.size()) + "):");
        for (const auto& name : outputs) {
            const juce::String tag = name.containsIgnoreCase("MOTU") ? " [MOTU match]" : "";
            lines.add("      - " + name + tag);
        }
    }

    lines.add("");
    const auto midiInputs = juce::MidiInput::getAvailableDevices();
    lines.add("MIDI Inputs (" + juce::String(midiInputs.size()) + "):");
    for (const auto& info : midiInputs) {
        const juce::String tag = (info.name.containsIgnoreCase("Launchkey") || info.name.containsIgnoreCase("Novation"))
                                     ? " [Launchkey/Novation match]"
                                     : "";
        const juce::String enabled = (includeActiveState && juceDm.isMidiInputDeviceEnabled(info.identifier))
                                         ? " (enabled)"
                                         : "";
        lines.add("  - " + info.name + enabled + tag);
    }

    const auto midiOutputs = juce::MidiOutput::getAvailableDevices();
    lines.add("MIDI Outputs (" + juce::String(midiOutputs.size()) + "):");
    for (const auto& info : midiOutputs) {
        const juce::String tag = (info.name.containsIgnoreCase("Launchkey") || info.name.containsIgnoreCase("Novation"))
                                     ? " [Launchkey/Novation match]"
                                     : "";
        lines.add("  - " + info.name + tag);
    }

    return lines.joinIntoString("\n") + "\n";
}
} // namespace

juce::String AudioSession::probeDevicesSilently()
{
    juce::AudioDeviceManager passiveDm;
    return formatDeviceInventory(passiveDm, false);
}

juce::String AudioSession::listDevicesReport()
{
    return formatDeviceInventory(getJuceDeviceManager(), true);
}

juce::String AudioSession::getActiveDeviceSummary() const
{
    const auto& juceDm = getJuceDeviceManager();
    if (auto* current = juceDm.getCurrentAudioDevice()) {
        auto typeLabel = juceDm.getCurrentAudioDeviceType();
        if (typeLabel.containsIgnoreCase("Windows Audio"))
            typeLabel = "WASAPI";
        else if (typeLabel.containsIgnoreCase("ASIO"))
            typeLabel = "ASIO";

        const double kHz = current->getCurrentSampleRate() / 1000.0;
        const int buf = current->getCurrentBufferSizeSamples();
        const auto sep = juce::String::fromUTF8(" \xc2\xb7 ");
        return typeLabel + sep + current->getName() + sep
               + juce::String(kHz, (std::abs(kHz - std::round(kHz)) < 0.05 ? 0 : 1))
               + " kHz / " + juce::String(buf);
    }
    return juce::String::fromUTF8("Audio Standby \xc2\xb7 ASIO Ready");
}

bool AudioSession::isUsingAsio() const noexcept
{
    return getJuceDeviceManager().getCurrentAudioDeviceType().containsIgnoreCase("ASIO");
}

void AudioSession::recordingAboutToStop(te::InputDeviceInstance&, te::EditItemID)
{
    // Whatever was changed since Record was pressed, or the engine's own pause between steps, has
    // ended the step that toggleRecord opened. What is recorded lands in one of its own, whoever
    // ends the recording: the engine does it too, when the playhead is moved for one.
    if (edit != nullptr && ! std::exchange(recordingHasItsStep, true)
        && ! (undo::hasOpenTransaction(edit->getUndoManager()) && RecordController::isInsideRecordPass(*edit)))
        RecordController::beginRecordPass(*edit);
}

void AudioSession::togglePlay()
{
    auto& transport = edit->getTransport();
    // Read before stopping: the transport can move the playhead back when it stops.
    const double beatBeforeChange = edit->tempoSequence.toBeats(transport.getPosition()).inBeats();
    getLastRoll(); // the last look before a stop
    // While a part is being mixed playback only rests, so this press means stop.
    const bool wasResting = partWriter != nullptr && partWriter->forgetPlayback();
    if (transport.isPlaying())
        transport.stop(false, false);
    else if (! wasResting) {
        if (sketchPreviewPlayer != nullptr)
            sketchPreviewPlayer->stop();
        transport.play(false);
    }

    syncAutomationTransport(beatBeforeChange);
    updateQuickPunchRollingState();
}

void AudioSession::finishActiveRecording(bool stopPlayback)
{
    if (edit == nullptr)
        return;

    cancelRecordGates();
    endQuickPunchCapture();

    auto& transport = edit->getTransport();
    const bool wasLooping = wasLoopingOnRecordStart || transport.looping.get();
    if (stopPlayback)
        transport.stop(false, false);
    else
        transport.stopRecording(false);

    // The take now exists: start merging the pre-punch ring into it off the message thread
    // while playback is still parked, so the user hears the run-up to the punch.
    applyQuickPunchPreRollAsync();

    if (wasLooping && projectController != nullptr) {
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track == nullptr
                || ProjectController::isAuxBusTrack(*track)
                || !projectController->isTrackArmed(*track)) {
                continue;
            }

            juce::Array<te::Clip*> remainingMultiTakes;
            for (auto* clip : track->getClips()) {
                if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                    if (waveClip->getTakes().size() > 1)
                        remainingMultiTakes.add(waveClip);
                } else if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip)) {
                    if (midiClip->hasAnyTakes() && midiClip->getNumTakes(true) > 1)
                        remainingMultiTakes.add(midiClip);
                }
            }
            if (!remainingMultiTakes.isEmpty())
                RecordController::finishRecordPass(*edit, *projectController, *track, remainingMultiTakes, true);
        }
    }
}

void AudioSession::stop()
{
    stop(true);
}

void AudioSession::stop(bool returnToStartWhenStopped)
{
    if (edit == nullptr)
        return;

    cancelRecordGates();

    auto& transport = edit->getTransport();
    // Read before stopping: the transport can move the playhead back when it stops.
    const double beatBeforeStop = edit->tempoSequence.toBeats(transport.getPosition()).inBeats();
    getLastRoll();
    const bool wasResting = partWriter != nullptr && partWriter->forgetPlayback();
    if (transport.isRecording())
        finishActiveRecording(true);
    else if (transport.isPlaying())
        transport.stop(false, false);
    else if (returnToStartWhenStopped && ! wasResting)
        rewindToStart();

    syncAutomationTransport(beatBeforeStop);
    updateQuickPunchRollingState();
    notifySessionMutated();
}

void AudioSession::playbackContextChanged()
{
    // Engine driven starts and stops reach here as the playback graph is allocated and freed.
    syncAutomationTransport();
}

void AudioSession::syncAutomationTransport(std::optional<double> stopBeat)
{
    if (edit == nullptr || edit->isRendering())
        return;

    auto& transport = edit->getTransport();
    const bool playing = transport.isPlaying();

    if (playing == automationTransportPlaying)
        return;

    automationTransportPlaying = playing;
    getLastRoll();

    // A start reads the playhead it starts from. A stop uses the beat read before the transport
    // stopped when the caller has one, because stopping can move the playhead back.
    const double beat = edit->tempoSequence.toBeats(transport.getPosition()).inBeats();
    AutomationController automation(*edit);

    if (playing)
        automation.transportStarted(beat);
    else
        automation.transportStopped(stopBeat.value_or(beat));
}

std::optional<PlaybackRoll> AudioSession::getLastRoll()
{
    if (edit == nullptr || edit->isRendering())
        return roll;

    auto& transport = edit->getTransport();

    if (! transport.isPlaying()) {
        recordingSeen = false;
        if (roll.has_value())
            roll->playing = false;
        return roll;
    }

    const double now = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    const double position = getExactSongPosition(now).value_or(transport.getPosition().inSeconds());
    const auto cycle = transport.looping ? std::optional<te::TimeRange>(transport.getLoopRange()) : std::nullopt;

    // The same roll while the playhead is where time alone would have brought it. A still
    // playhead is a device that has not started.
    const bool carriesOn = roll.has_value() && roll->playing
                           && (cycle == roll->cycle || ! roll->hasWrapped())
                           && (juce::exactlyEqual(position, roll->position)
                               || std::abs(roll->positionAt(now) - position) < 0.25);

    if (! carriesOn)
        roll = PlaybackRoll { now, now, position, position, cycle, true, false };

    roll->endedAt = now;
    roll->position = position;
    roll->cycle = cycle;
    if (auto* context = transport.getCurrentPlaybackContext())
        if (const double rate = context->getSampleRate(); rate > 0.0)
            roll->effectsDelay = context->getLatencySamples() / rate;
    roll->recorded = roll->recorded || transport.isRecording();
    noteWhatRecordingTakes(now);
    return roll;
}

void AudioSession::noteWhatRecordingTakes(double now)
{
    if (! edit->getTransport().isRecording() || projectController == nullptr) {
        recordingSeen = false;
        return;
    }

    if (! std::exchange(recordingSeen, true))
        beforeRecording = recorded;

    // Only what an armed track of yours takes. A Magenta track records its own playing.
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr || komites::KomitesController::isPlayerTrack(*track)
            || ! projectController->isTrackArmed(*track))
            continue;

        if (ProjectController::isMidiTrack(*track))
            recorded.notesUntil = now;
        else
            recorded.audioUntil = retrospectiveTotalSamples.load(std::memory_order_acquire);
    }
}

void AudioSession::setRollForTest(std::optional<PlaybackRoll> newRoll)
{
    roll = std::move(newRoll);

    if (roll.has_value() && roll->recorded) {
        const double ago = juce::Time::getMillisecondCounterHiRes() / 1000.0 - roll->endedAt;
        beforeRecording = recorded;
        recorded = { roll->endedAt, retrospectiveTotalSamples.load() - std::llround(ago * retrospectiveSampleRate) };
    }
}

void AudioSession::forgetWhatWasPlayed()
{
    roll.reset();
    keptNotes = {};
    keptAudio = {};
    clearRetrospectiveCapture();
}

void AudioSession::noteBlockClock(int numSamples)
{
    auto& device = engine->getDeviceManager();
    const double rate = device.getSampleRate();
    if (rate <= 0.0)
        return;

    // A sound card calls the engine first and then this session. A hosted block comes here first.
    const double block = numSamples / rate;
    const double stream = device.getCurrentStreamTime()
                          - (hostedAudioRunning.load(std::memory_order_relaxed) ? 0.0 : block);
    const double ahead = juce::Time::getMillisecondCounterHiRes() / 1000.0 - stream;

    // The earliest call is the true one: a busy block calls late. A drifting clock is followed slowly.
    auto clock = blockClock.load();
    const bool follows = juce::exactlyEqual(clock.rate, rate) && ahead >= clock.wallAhead && ahead < clock.wallAhead + 0.1;
    clock.wallAhead = follows ? std::min(ahead, clock.wallAhead + 0.0002 * block) : ahead;
    clock.stream = stream;
    clock.rate = rate;
    clock.blockSeconds = block;
    clock.input = retrospectiveTotalSamples.load(std::memory_order_relaxed) - numSamples;
    blockClock.store(clock);
}

std::optional<double> AudioSession::getExactSongPosition(double wallSeconds) const
{
    const auto clock = blockClock.load();
    auto* context = edit != nullptr ? edit->getTransport().getCurrentPlaybackContext() : nullptr;
    if (clock.rate <= 0.0 || context == nullptr)
        return {};

    // Between two blocks the song goes on; when no more come it stands still.
    const double most = clock.stream + std::max(0.05, 2.0 * clock.blockSeconds);
    const double stream = std::min(wallSeconds - clock.wallAhead, most);

    // The engine's playhead counts from one block after the stream (EditPlaybackContext moves on
    // before it plays), which its own recordings allow for as well.
    return context->globalStreamTimeToEditTime(stream + engine->getDeviceManager().getBlockLength().inSeconds()).inSeconds();
}

std::optional<double> AudioSession::getInputTime(std::int64_t inputSample) const
{
    const auto clock = blockClock.load();
    if (clock.rate <= 0.0)
        return {};
    return clock.stream + static_cast<double>(inputSample - clock.input) / clock.rate + clock.wallAhead;
}

double AudioSession::getRoundTripSeconds() const
{
    if ((hardwareDevicesOpened || hostedAudioRunning.load(std::memory_order_acquire)) && engine != nullptr)
        if (auto* device = engine->getDeviceManager().deviceManager.getCurrentAudioDevice())
            if (const double rate = device->getCurrentSampleRate(); rate > 0.0)
                return (device->getInputLatencyInSamples() + device->getOutputLatencyInSamples()) / rate;

    return 0.0;
}

double AudioSession::getNotesInSongUntil() const
{
    const bool kept = edit != nullptr && te::findClipForID(*edit, keptNotes.clipId) != nullptr;
    return std::max(recorded.notesUntil, kept ? keptNotes.until : 0.0);
}

std::int64_t AudioSession::getAudioInSongUntil() const
{
    const bool kept = edit != nullptr && te::findClipForID(*edit, keptAudio.clipId) != nullptr;
    return std::max(recorded.audioUntil, kept ? keptAudio.until : std::int64_t { 0 });
}

int AudioSession::getRetrospectiveChannel(int hardwareChannel) const
{
    int captured = hardwareChannel;

    // The device hands over only its active inputs, one after the other.
    if (hardwareDevicesOpened && engine != nullptr)
        if (auto* device = engine->getDeviceManager().deviceManager.getCurrentAudioDevice()) {
            const auto active = device->getActiveInputChannels();

            if (! active[hardwareChannel])
                return -1;

            captured = 0;
            for (int i = 0; i < hardwareChannel; ++i)
                captured += active[i] ? 1 : 0;
        }

    return juce::isPositiveAndBelow(captured, static_cast<int>(retrospectiveRing.size())) ? captured : -1;
}

void AudioSession::rewindToStart()
{
    if (edit == nullptr)
        return;

    // Return safety while recording: never leave the engine recording into a
    // track while the playhead jumps. Stop the pass first, then return.
    if (edit->getTransport().isRecording())
        finishActiveRecording(true);

    edit->getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
}

void AudioSession::toggleRecord(int preferredTrackIndex)
{
    if (edit == nullptr)
        return;

    auto& transport = edit->getTransport();
    if (transport.isRecording()) {
        cancelRecordGates();
        finishActiveRecording(false);
        notifySessionMutated();
        return;
    }

    // A pending count-in or punch-in is cancelled by pressing Record again.
    if (manualCountInActive || punchGateActive) {
        cancelRecordGates();
        transport.stop(false, false);
        notifySessionMutated();
        return;
    }

    wasLoopingOnRecordStart = transport.looping.get();
    const bool wasPlayingBefore = transport.isPlaying();

    ProjectController* controller = projectController.get();
    const auto resolution = RecordController::resolveRecordTarget(*edit, *controller, preferredTrackIndex);
    te::AudioTrack* targetTrack = resolution.ok() ? audioTrackAt(*edit, resolution.trackIndex) : nullptr;
    if (targetTrack == nullptr || ProjectController::isAuxBusTrack(*targetTrack)) {
        // Never roll into an arbitrary track. The UI shows this reason.
        refuseToRecord("Select or arm an audio or MIDI track before recording.");
        return;
    }

    if (wasLoopingOnRecordStart
        && transport.getLoopRange().getLength().inSeconds() < CycleController::kShortestRecordedLapSeconds) {
        refuseToRecord("The cycle is too short to record in. Make it longer, or turn Cycle off.");
        return;
    }

    lastRecordStartError.clear();
    recordTargetTrackIndex = resolution.trackIndex;

    // Stopped, Tracktion may have freed its playback context, and without one it sees no inputs:
    // it refused Record from stop even with R lit, while Record during playback worked. Build the
    // context and bind every track to its input before arming and starting.
    if (hardwareDevicesOpened || hostedAudioRunning.load(std::memory_order_acquire)) {
        transport.ensureContextAllocated();
        controller->reapplyTrackInputs();
    }

    // Arm the chosen track when needed. Arming never turns monitoring on.
    if (!controller->isTrackArmed(*targetTrack)) {
        controller->clickTrackArmed(*targetTrack, true);
    }

    // Arming binds the track's input. If it still is not armed, the input is missing: say which,
    // instead of letting the engine refuse with its generic message.
    if (!controller->isTrackArmed(*targetTrack)) {
        refuseToRecord(ProjectController::isMidiTrack(*targetTrack)
                           ? juce::String("No MIDI input is connected for this track. Connect the keyboard, then press Record again.")
                           : ProjectController::describeTrackInput(controller->getTrackInput(*targetTrack))
                                 + " is not available on the current audio device. Choose an input in the track's Input menu.");
        return;
    }

    // Remember where this pass started, before any count-in moves the playhead, so a
    // discarded take can return there. During playback the pass returns to where
    // playback started; otherwise to the playhead as it was when Record was pressed.
    recordReturnTime = wasPlayingBefore ? transport.getTimeWhenStarted()
                                        : transport.getPosition();

    // One record pass is one undo transaction that starts before the engine
    // inserts the recorded clip and ends after the take ingestion path.
    if (sketchPreviewPlayer != nullptr)
        sketchPreviewPlayer->stop();
    RecordController::beginRecordPass(*edit);

    const auto positionBeat = edit->tempoSequence.toBeats(transport.getPosition()).inBeats();
    const auto countIn = RecordController::getCountInMode(*edit);
    if (RecordController::needsManualPreroll(countIn)) {
        const int beats = RecordController::countInBeats(*edit, countIn, positionBeat);
        if (beats > 0) {
            const double targetBeat = std::max(0.0, positionBeat);
            if (targetBeat + 1.0e-4 >= static_cast<double>(beats)) {
                const double preRollStartBeat = targetBeat - static_cast<double>(beats);
                manualCountInActive = true;
                manualCountInTargetBeat = targetBeat;
                manualCountInStartBeat = preRollStartBeat;
                manualCountInSavedClickEnabled = edit->clickTrackEnabled.get();
                manualCountInRestoredClick = true;
                if (!manualCountInSavedClickEnabled)
                    edit->clickTrackEnabled.setValue(true, nullptr);
                const auto preRollStartTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(preRollStartBeat));
                const auto preRollEndTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(targetBeat))
                                            - te::TimeDuration::fromSeconds(0.02);
                edit->setClickTrackRange({ preRollStartTime, std::max(preRollStartTime, preRollEndTime) });
                transport.setPosition(preRollStartTime);
                transport.play(false);
                startTimerHz(30);
                notifySessionMutated();
                return;
            }
            // At Bar 1 (or earlier than `beats` into the edit), Tracktion's negative pre-roll
            // handles pre-Beat-0 count-in with click cleanly.
            edit->setCountInMode(te::Edit::CountIn::twoBar);
        }
    }

    beginRecordAtPlayhead(wasPlayingBefore);
    notifySessionMutated();
}

bool AudioSession::isDiscardableRecordActive() const
{
    return edit != nullptr
           && (edit->getTransport().isRecording() || manualCountInActive || punchGateActive);
}

bool AudioSession::discardRecording()
{
    if (edit == nullptr || ! isDiscardableRecordActive())
        return false;

    auto& transport = edit->getTransport();
    getLastRoll(); // the last look before the stop

    // Restores the click and count-in state a manual count-in changed.
    cancelRecordGates();

    // End a Quick Punch capture without merging its pre-roll. The merge path ends
    // by consuming the pass and thawing the ring; do the same here so no stale
    // ring audio is left frozen.
    endQuickPunchCapture();
    quickPunchPassArmed = false;
    thawQuickPunchRing();
    autopunchPassTrim = false;

    // Discard the engine's recordings for this pass. recordingFinished gets an
    // empty clip list on discard, so no clip, take or Undo action is ingested.
    transport.stop(true, false);
    transport.setPosition(recordReturnTime);

    // Thrown away, so what you played is not in the song: Shift+R still brings it back.
    if (roll.has_value() && std::exchange(roll->recorded, false))
        recorded = beforeRecording;

    syncAutomationTransport();
    updateQuickPunchRollingState();
    notifySessionMutated();
    return true;
}

bool AudioSession::retryRecording()
{
    const int savedTargetTrackIndex = recordTargetTrackIndex;

    if (! discardRecording())
        return false;

    toggleRecord(savedTargetTrackIndex);
    return isDiscardableRecordActive();
}

void AudioSession::settleArming()
{
    for (auto* instance : edit->getAllInputDevices())
        if (instance != nullptr)
            instance->applyPendingRecordingStatus();
}

void AudioSession::refuseToRecord(const juce::String& why)
{
    lastRecordStartError = why;
    if (onProblem)
        onProblem(why);
    notifySessionMutated();
}

void AudioSession::startTransportRecording()
{
    lastEngineMessage.clear();
    edit->getTransport().record(false, false);

    // The engine has said why, or nobody has.
    if (! edit->getTransport().isRecording())
        refuseToRecord(lastEngineMessage.isNotEmpty() ? lastEngineMessage : juce::String("Recording could not start."));
}

void AudioSession::beginRecordAtPlayhead(bool quickPunch)
{
    if (edit == nullptr)
        return;

    // A normal record pass must never inherit a stale punch pre-roll.
    if (! quickPunch)
        quickPunchPassArmed = false;

    auto& transport = edit->getTransport();
    const auto punch = PunchController::getSettings(*edit);
    const double beat = edit->tempoSequence.toBeats(transport.getPosition()).inBeats();
    constexpr double kEpsilon = 1.0e-4;

    // A pass only trims to the punch range when it is an autopunch pass. Quick Punch is untouched.
    autopunchPassTrim = false;

    if (punch.enabled && !quickPunch && beat < punch.startBeat - kEpsilon) {
        // Autopunch while stopped: roll playback now and let the gate punch in.
        punchGateActive = true;
        if (!transport.isPlaying())
            transport.play(false);
        startTimerHz(30);
        return;
    }

    if (punch.enabled && beat >= punch.endBeat - kEpsilon) {
        // The playhead is outside the punch range: roll from just before the punch in, so
        // the gate opens its lead early and the take covers the punch-in point.
        punchGateActive = true;
        const auto punchInTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, punch.startBeat)));
        transport.setPosition(te::TimePosition::fromSeconds(
            std::max(0.0, punchInTime.inSeconds() - kPunchLeadSeconds)));
        transport.play(false);
        startTimerHz(30);
        return;
    }

    applyRecordingOverlapPolicyToDevices();
    autopunchPassTrim = punch.enabled && !quickPunch;
    autopunchPassStartBeat = punch.startBeat;
    autopunchPassEndBeat = punch.endBeat;
    settleArming();
    startTransportRecording();

    if (quickPunch && PunchController::getAllowQuickPunchIn(*edit))
        beginQuickPunchCapture(beat);

    punchGateActive = punch.enabled;
    if (punchGateActive)
        startTimerHz(30);
}

void AudioSession::cancelRecordGates()
{
    if (! midiLearnCaptureEnabled.load(std::memory_order_relaxed)
        && !(rehearsalController != nullptr && rehearsalController->isActive())
        && !(sketchController != nullptr && sketchController->isActive()))
        stopTimer();
    if (edit != nullptr && manualCountInRestoredClick) {
        edit->clickTrackEnabled.setValue(manualCountInSavedClickEnabled, nullptr);
        edit->setClickTrackRange({});
        edit->setCountInMode(RecordController::engineCountInMode(RecordController::getCountInMode(*edit)));
    } else if (edit != nullptr) {
        edit->setCountInMode(RecordController::engineCountInMode(RecordController::getCountInMode(*edit)));
    }
    manualCountInRestoredClick = false;
    manualCountInActive = false;
    punchGateActive = false;
    manualCountInTargetBeat = 0.0;
    manualCountInStartBeat = 0.0;
}

void AudioSession::timerCallback()
{
    processMidiLearnQueue();

    if (uiHighlight.active && uiHighlight.expiresAtMs > 0
        && juce::Time::currentTimeMillis() >= uiHighlight.expiresAtMs)
        clearUiHighlight();

    if (edit == nullptr || projectController == nullptr) {
        cancelRecordGates();
        return;
    }

    if (rehearsalController != nullptr)
        rehearsalController->tick();
    if (sketchController != nullptr)
        sketchController->tick();
    if (sketchPreviewPlayer != nullptr)
        sketchPreviewPlayer->releaseRetiredBuffers();

    updateQuickPunchRollingState();
    auto& transport = edit->getTransport();
    const double beat = edit->tempoSequence.toBeats(transport.getPosition()).inBeats();
    constexpr double kEpsilon = 1.0e-4;

    if (manualCountInActive) {
        if (!transport.isPlaying()) {
            cancelRecordGates();
            return;
        }

        if (beat + kEpsilon < manualCountInTargetBeat)
            return;

        if (manualCountInRestoredClick) {
            edit->clickTrackEnabled.setValue(manualCountInSavedClickEnabled, nullptr);
            edit->setClickTrackRange({});
            manualCountInRestoredClick = false;
        }
        manualCountInActive = false;
        beginRecordAtPlayhead();
        return;
    }

    if (!punchGateActive) {
        if (! midiLearnCaptureEnabled.load(std::memory_order_relaxed)
            && !(rehearsalController != nullptr && rehearsalController->isActive())
            && !(sketchController != nullptr && sketchController->isActive()))
            stopTimer();
        return;
    }

    if (!transport.isPlaying()) {
        cancelRecordGates();
        return;
    }

    // The timer runs at 30 Hz, so the gate opens and closes a lead early. The take is then
    // trimmed to the punch range when the pass finishes (see recordingFinished).
    const auto punch = PunchController::getSettings(*edit);
    const double leadBeats = edit->tempoSequence.toBeats(transport.getPosition()
                                                         + te::TimeDuration::fromSeconds(kPunchLeadSeconds)).inBeats()
                             - beat;
    const auto action = PunchController::gate(beat, punch, transport.isRecording(), 1.0e-4, leadBeats);
    if (action == PunchController::GateAction::beginRecording && !transport.isRecording()) {
        autopunchPassTrim = true;
        autopunchPassStartBeat = punch.startBeat;
        autopunchPassEndBeat = punch.endBeat;
        applyRecordingOverlapPolicyToDevices();
        settleArming();
        startTransportRecording();
    } else if (action == PunchController::GateAction::stopRecording && transport.isRecording()) {
        transport.stopRecording(false);
        endQuickPunchCapture();
        applyQuickPunchPreRollAsync();
        punchGateActive = false;

        if (! midiLearnCaptureEnabled.load(std::memory_order_relaxed))
            stopTimer();
    }
}

void AudioSession::tickRecordingGatesForTest()
{
    if (manualCountInActive || punchGateActive)
        timerCallback();
}

bool AudioSession::toggleCycle()
{
    return edit != nullptr && setCycleEnabled(! edit->getTransport().looping.get());
}

void AudioSession::toggleMetronome()
{
    edit->clickTrackEnabled = !edit->clickTrackEnabled.get();
    notifySessionMutated();
}

void AudioSession::setMetronomeEmphasiseBars(bool enabled)
{
    if (edit == nullptr)
        return;
    edit->clickTrackEmphasiseBars = enabled;
    notifySessionMutated();
}

bool AudioSession::isMetronomeEmphasisingBars() const
{
    return edit != nullptr && edit->clickTrackEmphasiseBars.get();
}

void AudioSession::setMetronomeRecordingOnly(bool enabled)
{
    if (edit == nullptr)
        return;
    edit->clickTrackRecordingOnly = enabled;
    notifySessionMutated();
}

bool AudioSession::isMetronomeRecordingOnly() const
{
    return edit != nullptr && edit->clickTrackRecordingOnly.get();
}

void AudioSession::toggleCountIn()
{
    if (edit == nullptr)
        return;

    setCountInMode(RecordController::toggleCountIn(*edit));
}

void AudioSession::setCountInMode(const RecordController::CountInMode& mode)
{
    if (edit == nullptr)
        return;

    RecordController::setCountInMode(*edit, mode);
    notifySessionMutated();
}

RecordController::CountInMode AudioSession::getCountInMode() const
{
    if (edit == nullptr)
        return RecordController::CountInMode::off();
    return RecordController::getCountInMode(*edit);
}

void AudioSession::toggleReplaceRecording()
{
    if (edit == nullptr)
        return;
    RecordController::setReplaceEnabled(*edit, !RecordController::isReplaceEnabled(*edit));
    notifySessionMutated();
}

bool AudioSession::isReplaceRecording() const
{
    return edit != nullptr && RecordController::isReplaceEnabled(*edit);
}

void AudioSession::setPunchEnabled(bool enabled)
{
    if (edit == nullptr)
        return;
    PunchController::setEnabled(*edit, sessionSafety.get(), enabled);
    notifySessionMutated();
}

bool AudioSession::isPunchEnabled() const
{
    return edit != nullptr && PunchController::getSettings(*edit).enabled;
}

void AudioSession::toggleLowLatencyMode()
{
    // kantus-freeze-guard: never call te::AudioTrack::freezeTrackAsync or
    // te::Track::setFrozen from Kantus code. Tracktion's freeze renders
    // synchronously on the message thread and its frozen state has a null undo
    // manager. The real freeze lands in M2 on EditRenderer with a background job.
    const bool next = !lowLatencyEnabled.load(std::memory_order_relaxed);
    lowLatencyEnabled.store(next, std::memory_order_relaxed);

    if (pluginHost != nullptr && edit != nullptr) {
        // A save patches the plugins the host bypassed (its own list) in its snapshot instead
        // of toggling the live graph.
        pluginHost->setLowLatencyMode(*edit, next);
    }

    notifySessionMutated();
}

void AudioSession::setAudioThreadCount(int count)
{
    const int clamped = count <= 0 ? 0 : juce::jlimit(1, 256, count);
    const int previous = audioThreadsOverride.load(std::memory_order_relaxed);
    audioThreadsOverride.store(clamped, std::memory_order_relaxed);

    // Persist next to the audio device settings, so the next session opens with the same
    // worker count (plan 22 item 2H-B11).
    UserSettingsStore::updateChild(
        UserSettingsStore::getDefaultFile(), "AUDIO",
        [clamped](juce::XmlElement& audio) { audio.setAttribute("audioThreads", clamped); });

    // A playback context keeps the worker count it was built with, so rebuild it when the
    // setting changed while one exists (plan 22 item 2H-B11).
    if (clamped != previous && edit != nullptr
        && edit->getTransport().getCurrentPlaybackContext() != nullptr
        && juce::MessageManager::existsAndIsCurrentThread()) {
        edit->getTransport().ensureContextAllocated(true);
        playbackContextRebuilds.fetch_add(1, std::memory_order_relaxed);
    }

    notifySessionMutated();
}

int AudioSession::getAudioThreadCountSetting() const noexcept
{
    return audioThreadsOverride.load(std::memory_order_relaxed);
}

int AudioSession::getAudioThreadCount() const noexcept
{
    const int wanted = audioThreadsOverride.load(std::memory_order_relaxed);
    const int allCpus = juce::jmax(1, juce::SystemStats::getNumCpus());
    return wanted > 0 ? juce::jmin(wanted, allCpus) : allCpus;
}

bool AudioSession::reEnableLegacyLowLatencyPlugins()
{
    if (edit == nullptr || !legacyLowLatencyNotice.shouldShow())
        return false;

    const bool changed = LowLatencyMigration::reEnableAll(*edit, legacyLowLatencyNotice);
    LowLatencyMigration::markFixed(*edit);
    legacyLowLatencyNotice = {};
    notifySessionMutated();
    return changed;
}

void AudioSession::dismissLegacyLowLatencyNotice()
{
    if (edit == nullptr)
        return;

    LowLatencyMigration::markFixed(*edit);
    legacyLowLatencyNotice = {};
    notifySessionMutated();
}

void AudioSession::panicSilence()
{
    if (edit == nullptr)
        return;

    edit->getTransport().stop(false, false);

    // Silence all active voices across every synth plugin in the edit.
    for (auto* plugin : te::getAllPlugins(*edit, false)) {
        if (plugin != nullptr && plugin->isSynth())
            plugin->midiPanic();
    }

    // Turn off all track input monitoring and hardware monitor modes.
    if (projectController != nullptr) {
        undo::beginTransaction(*edit, "Silence Everything");
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track != nullptr && projectController->isTrackMonitoring(*track))
                projectController->setTrackMonitoring(*track, false);
        }
    }
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr)
            instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
    }
    if (hardwareDevicesOpened && engine != nullptr) {
        if (auto* wip = engine->getDeviceManager().getWaveInDevice(0))
            wip->setMonitorMode(te::InputDevice::MonitorMode::off);
    }

    // Every monitor is off now; an armed track still keeps the context so Record from stop works.
    if (projectController != nullptr)
        projectController->recalculatePlayInStopEnabled();
    else
        edit->playInStopEnabled = false;
    notifySessionMutated();
}

bool AudioSession::setBpm(double bpm)
{
    if (edit == nullptr)
        return false;

    TempoMapController map(*edit);
    const bool done = map.setTempoAtIndex(0, bpm).ok;
    notifySessionMutated();
    return done;
}

void AudioSession::setTimeSignature(int numerator, int denominator)
{
    if (edit == nullptr)
        return;

    TempoMapController map(*edit);
    map.setSignatureAtIndex(0, numerator, denominator);
    notifySessionMutated();
}

bool AudioSession::setPositionBeats(double beats)
{
    return projectController != nullptr && projectController->movePlayheadToBeat(beats);
}

bool AudioSession::setCycleEnabled(bool enabled)
{
    if (edit == nullptr || edit->getTransport().isRecording())
        return false;

    edit->getTransport().looping = enabled;
    if (sessionSafety != nullptr)
        sessionSafety->markEdited();
    notifySessionMutated();
    return true;
}

void AudioSession::setCycleRangeBeats(double startBeat, double endBeat)
{
    if (edit == nullptr)
        return;

    if (endBeat < startBeat)
        std::swap(startBeat, endBeat);

    const double clampedStart = std::max(0.0, startBeat);
    const double clampedEnd = std::max(clampedStart + CycleController::kMinRangeBeats, endBeat);
    if (CycleController::setRange(*edit, sessionSafety.get(), clampedStart, clampedEnd).ok)
        notifySessionMutated();
}

void AudioSession::moveCycleRangeBeats(double deltaBeats)
{
    if (edit == nullptr)
        return;

    if (CycleController::moveRange(*edit, sessionSafety.get(), deltaBeats).ok)
        notifySessionMutated();
}

bool AudioSession::isPlaying() const
{
    return edit->getTransport().isPlaying();
}

bool AudioSession::isRecording() const
{
    return edit->getTransport().isRecording() || manualCountInActive;
}

bool AudioSession::isCycleEnabled() const
{
    return edit->getTransport().looping.get();
}

bool AudioSession::isMetronomeEnabled() const
{
    return edit->clickTrackEnabled.get();
}

bool AudioSession::isCountInEnabled() const
{
    return !getCountInMode().isOff();
}

double AudioSession::getBpm() const
{
    return edit->tempoSequence.getBpmAt(edit->getTransport().getPosition());
}

void AudioSession::getTimeSignature(int& numerator, int& denominator) const
{
    const auto& ts = edit->tempoSequence.getTimeSigAt(edit->getTransport().getPosition());
    numerator = ts.numerator;
    denominator = ts.denominator;
}

juce::String AudioSession::getBarsBeatsTicksString() const
{
    const auto pos = edit->getTransport().getPosition();
    const double beat = edit->tempoSequence.toBeats(pos).inBeats();
    return tempoGrid::formatBarsBeatsTicks(edit->tempoSequence, beat);
}

double AudioSession::getPositionSeconds() const
{
    return edit->getTransport().getPosition().inSeconds();
}

bool AudioSession::isTrackArmed(int trackIndex) const
{
    if (projectController == nullptr)
        return false;
    if (const auto* t = audioTrackAt(*edit, trackIndex))
        return projectController->isTrackArmed(*t);
    return false;
}

void AudioSession::setTrackArmed(int trackIndex, bool armed)
{
    if (projectController == nullptr)
        return;
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackArmed(*t, armed);
        notifySessionMutated();
    }
}

bool AudioSession::isTrackMonitoring(int trackIndex) const
{
    if (projectController == nullptr)
        return false;
    if (const auto* t = audioTrackAt(*edit, trackIndex))
        return projectController->isTrackMonitoring(*t);
    return false;
}

void AudioSession::setTrackMonitoring(int trackIndex, bool monitoring)
{
    if (projectController == nullptr)
        return;
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackMonitoring(*t, monitoring);
        notifySessionMutated();
    }
}

bool AudioSession::isTrackMuted(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return projectController != nullptr ? projectController->isTrackMuted(*t)
                                            : t->isMuted(false);
    return false;
}

void AudioSession::setTrackMuted(int trackIndex, bool muted)
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackMuted(*t, muted);
        notifySessionMutated();
    }
}

bool AudioSession::isTrackSoloed(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return projectController->isTrackSoloed(*t);
    return false;
}

void AudioSession::setTrackSoloed(int trackIndex, bool soloed)
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackSoloed(*t, soloed);
        notifySessionMutated();
    }
}

float AudioSession::getTrackVolumeNormalized(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        if (auto* vol = t->getVolumePlugin())
            return vol->getSliderPos();
    return 0.78f;
}

void AudioSession::setTrackVolumeNormalized(int trackIndex, float normalized)
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        projectController->setTrackVolumeNormalized(*t, normalized);
}

juce::String AudioSession::getTrackName(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return t->getName();
    return {};
}

void AudioSession::consumeHardwareInputPeaks(std::array<float, kMaxInputMeterChannels>& peaksOut,
                                             std::array<bool, kMaxInputMeterChannels>& clippedOut) const noexcept
{
    for (int ch = 0; ch < kMaxInputMeterChannels; ++ch) {
        const auto idx = static_cast<std::size_t>(ch);
        peaksOut[idx] = inputChannelPeaks[idx].exchange(0.0f, std::memory_order_acq_rel);
        clippedOut[idx] = inputChannelClipped[idx].exchange(false, std::memory_order_acq_rel);
    }
}

AudioSession::InputChannelReading AudioSession::readTrackInputLevel(
    const te::AudioTrack& track,
    const std::array<float, kMaxInputMeterChannels>& peaks,
    const std::array<bool, kMaxInputMeterChannels>& clipped) const noexcept
{
    InputChannelReading reading;
    if (projectController == nullptr)
        return reading;

    if (ProjectController::isAuxBusTrack(track) || ProjectController::isMidiTrack(track))
        return reading;

    if (! projectController->isTrackArmed(track) && ! projectController->isTrackMonitoring(track))
        return reading;

    const auto input = projectController->getTrackInput(track);
    if (input.isNone() || input.channel < 0 || input.channel >= kMaxInputMeterChannels)
        return reading;

    const auto idx = static_cast<std::size_t>(input.channel);
    reading.active = true;
    reading.stereo = input.stereo;
    if (input.stereo) {
        reading.peakL = peaks[idx];
        reading.peakR = (input.channel + 1 < kMaxInputMeterChannels) ? peaks[idx + 1] : 0.0f;
        reading.clipped = clipped[idx]
                          || (input.channel + 1 < kMaxInputMeterChannels && clipped[idx + 1]);
    } else {
        reading.peakL = peaks[idx];
        reading.peakR = peaks[idx];
        reading.clipped = clipped[idx];
    }
    return reading;
}

float AudioSession::consumeInputPeak() const noexcept
{
    if (inputLevelMeter != nullptr)
        return static_cast<float>(inputLevelMeter->getCurrentLevel());
    float peak = 0.0f;
    for (const auto& p : inputChannelPeaks)
        peak = std::max(peak, p.load(std::memory_order_relaxed));
    return peak;
}

void AudioSession::setTunerInput(int inputChannel, bool stereo) noexcept
{
    tunerIsStereo.store(stereo, std::memory_order_relaxed);
    tunerChannel.store(inputChannel, std::memory_order_release);
}

PitchTracker::Reading AudioSession::readTuner() noexcept
{
    if (tunerChannel.load(std::memory_order_relaxed) < 0)
        return {};

    if (engine != nullptr)
        tunerPitch.setSampleRate(engine->getDeviceManager().getSampleRate());

    return tunerPitch.read();
}

std::pair<float, float> AudioSession::getMasterPeaks() noexcept
{
    // Tracktion makes a new playback context when the graph or the sound card changes.
    if (edit != nullptr)
        if (auto* context = edit->getTransport().getCurrentPlaybackContext();
            context != nullptr && attachedMasterLevels.get() != &context->masterLevels)
            attachMasterLevelClient();

    float left = 0.0f, right = 0.0f;
    if (attachedMasterLevels != nullptr) {
        left = levelDbToLinear(masterLevelClient.getAndClearAudioLevel(0).dB);
        right = masterLevelClient.getNumChannelsUsed() > 1
                    ? levelDbToLinear(masterLevelClient.getAndClearAudioLevel(1).dB)
                    : left;
    } else if (outputLevelMeter != nullptr) {
        left = right = static_cast<float>(outputLevelMeter->getCurrentLevel());
    }

    // Reading clears the measurer, and more than one meter reads it: what each of them sees is the
    // last peak, falling at the meters' own speed.
    const double now = juce::Time::getMillisecondCounterHiRes();
    const auto fall = static_cast<float>(std::pow(0.82, std::max(0.0, now - masterPeaksReadAt) * 0.03));
    masterPeaksReadAt = now;
    left = std::max(left, lastMasterPeakL.load(std::memory_order_relaxed) * fall);
    right = std::max(right, lastMasterPeakR.load(std::memory_order_relaxed) * fall);
    lastMasterPeakL.store(left < 0.001f ? 0.0f : left, std::memory_order_relaxed);
    lastMasterPeakR.store(right < 0.001f ? 0.0f : right, std::memory_order_relaxed);
    return { left, right };
}

float AudioSession::getOutputPeak() const noexcept
{
    if (outputLevelMeter != nullptr)
        return static_cast<float>(outputLevelMeter->getCurrentLevel());
    return std::max(lastMasterPeakL.load(std::memory_order_relaxed),
                    lastMasterPeakR.load(std::memory_order_relaxed));
}

juce::String AudioSession::getLastMidiActivity() const
{
    const int note = lastMidiNote.load(std::memory_order_relaxed);
    const std::int64_t ts = lastMidiTimestampMs.load(std::memory_order_relaxed);
    if (note < 0)
        return {};
    const auto age = juce::Time::currentTimeMillis() - ts;
    if (age > 2500)
        return {};

    // Middle C is C3 everywhere in Kantus.
    return juce::MidiMessage::getMidiNoteName(note, true, true, 3)
           + juce::String::fromUTF8(" \xc2\xb7 ")
           + juce::String(lastMidiVelocity.load(std::memory_order_relaxed));
}

//==============================================================================
// Capture rings (Quick Punch pre-roll and retrospective Shift+R capture)
//
// The audio callback and the MIDI callback never wait for anything. Each ring has
// exactly one producer: the audio callback for the two sample rings, and the MIDI
// callback for the event ring. JUCE's AudioDeviceManager runs MIDI callbacks under
// its midiCallbackLock, so only one MIDI producer runs at a time. Readers run on
// the message thread.
//
// A producer publishes progress in two steps. It stores `reserved` before it
// writes a block into the slots, and `total` (committed) after the write. A reader
// copies the newest window that ends at `total`, issues an acquire fence, reads
// `reserved` again, and drops from the front of its copy every sample that a write
// in flight could have overwritten. Slots are therefore read racily by design.
// This is the seqlock-style pattern used for audio rings, and the validation step
// is what makes the copy usable.
//
// Clearing never touches the slots. A clear stores the committed total in a
// `clearedAt` marker, and readers ignore anything older than that marker.
//
// The sample vectors are sized in the constructor and may grow in
// audioDeviceAboutToStart, which runs before any callback. Nothing else resizes them.

void AudioSession::growCaptureRings(double sampleRate)
{
    // Grow only. Called from the constructor and from audioDeviceAboutToStart,
    // where no callback can be running.
    const auto punchSlots = static_cast<std::size_t>(
        std::max(1LL, std::llround(sampleRate * kQuickPunchRingSeconds)));
    const auto retroSlots = static_cast<std::size_t>(
        std::max(1LL, std::llround(sampleRate * kRetrospectiveMaxSeconds)));

    for (auto& ring : quickPunchRing)
        if (ring.size() < punchSlots)
            ring.resize(punchSlots, 0.0f);

    for (auto& ring : retrospectiveRing)
        if (ring.size() < retroSlots)
            ring.resize(retroSlots, 0.0f);
}

void AudioSession::appendQuickPunchInputBlock(const float* const* channels,
                                              int numChannels,
                                              int numSamples)
{
    // Message-thread entry point used by the headless hook. The audio callback writes
    // through writeQuickPunchBlock directly, because the armed and playing checks below
    // read the edit and are not safe to run on the device thread.
    if (edit == nullptr || channels == nullptr || numSamples <= 0)
        return;

    if (! edit->getTransport().isPlaying())
        return;

    if (! PunchController::getAllowQuickPunchIn(*edit) || projectController == nullptr)
        return;

    bool anyArmed = false;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track != nullptr && projectController->isTrackArmed(*track)) {
            anyArmed = true;
            break;
        }
    }

    if (! anyArmed)
        return;

    writeQuickPunchBlock(channels, numChannels, numSamples);
}

void AudioSession::writeQuickPunchBlock(const float* const* channels,
                                        int numChannels,
                                        int numSamples)
{
    if (numSamples <= 0)
        return;

    // While a punch is captured the ring keeps its contents, so the pre-roll survives
    // any take length. The samples are only counted, for the capture info.
    if (quickPunchFrozen.load(std::memory_order_acquire)) {
        if (quickPunchCaptureActive.load(std::memory_order_acquire))
            quickPunchSamplesWhileFrozen.fetch_add(numSamples, std::memory_order_relaxed);

        return;
    }

    // Still rolling. A punch that is armed counts its post-punch samples, and this producer
    // freezes the ring once the total reaches the freeze point. This is the only producer, so
    // it is the only one that sets quickPunchFrozen here.
    const auto freezeAt = quickPunchFreezeAtSample.load(std::memory_order_acquire);
    const bool armed = freezeAt >= 0;
    const auto punchAt = quickPunchPunchSample.load(std::memory_order_relaxed);
    const bool counting = armed && punchAt >= 0 && quickPunchCaptureActive.load(std::memory_order_acquire);
    const auto first = quickPunchTotalSamples.load(std::memory_order_relaxed);

    writeStereoRing(quickPunchRing, quickPunchReservedSamples, quickPunchTotalSamples,
                    channels, numChannels, numSamples);

    if (! armed)
        return;

    const auto end = first + numSamples;

    if (counting) {
        const auto counted = end - std::max(first, punchAt);

        if (counted > 0)
            quickPunchSamplesWhileFrozen.fetch_add(counted, std::memory_order_relaxed);
    }

    if (end >= freezeAt) {
        // The seq_cst store and the re-check pair with the disarm in thawQuickPunchRing. If a
        // disarm or a new capture changed the arm after the store, the freeze is withdrawn.
        quickPunchFrozen.store(true, std::memory_order_seq_cst);

        if (quickPunchFreezeAtSample.load(std::memory_order_seq_cst) != freezeAt)
            quickPunchFrozen.store(false, std::memory_order_seq_cst);
    }
}

void AudioSession::writeRetrospectiveBlock(const float* const* channels,
                                           int numChannels,
                                           int numSamples)
{
    writeStereoRing(retrospectiveRing, retrospectiveReservedSamples, retrospectiveTotalSamples,
                    channels, numChannels, numSamples);
}

void AudioSession::appendRetrospectiveAudioBlock(const float* const* channels,
                                                 int numChannels,
                                                 int numSamples)
{
    if (channels == nullptr || numSamples <= 0)
        return;

    writeRetrospectiveBlock(channels, numChannels, numSamples);
}

void AudioSession::writeRetrospectiveMidiEvent(const RetrospectiveMidiEvent& event)
{
    // The MIDI callback is the only producer (see the ring notes), so a relaxed read
    // of `reserved` sees this thread's own last store.
    const auto index = retrospectiveMidiReserved.load(std::memory_order_relaxed);
    retrospectiveMidiReserved.store(index + 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);

    (*retrospectiveMidi)[static_cast<std::size_t>(index % kRetrospectiveMidiCapacity)] = event;
    retrospectiveMidiTotal.store(index + 1, std::memory_order_release);
}

void AudioSession::appendRetrospectiveMidi(const juce::MidiMessage& message)
{
    RetrospectiveMidiEvent event;
    event.seconds = juce::Time::getMillisecondCounterHiRes() / 1000.0;

    if (message.isNoteOn()) {
        event.pitch = message.getNoteNumber();
        event.velocity = message.getVelocity();
        event.noteOn = true;
    } else if (message.isNoteOff()) {
        event.pitch = message.getNoteNumber();
        event.velocity = message.getVelocity();
        event.noteOn = false;
    } else {
        return;
    }

    writeRetrospectiveMidiEvent(event);
}

void AudioSession::markSpoken(int channel, std::int64_t from, std::int64_t to)
{
    // What the ring no longer holds needs no mark.
    const auto oldest = getInputSampleCount() - static_cast<std::int64_t>(retrospectiveRing[0].size());
    std::erase_if(spoken, [oldest](const Spoken& range) { return range.to <= oldest; });

    if (to > from)
        spoken.push_back({ channel, from, to });
}

void AudioSession::muteSpoken(juce::AudioBuffer<float>& heard, std::int64_t firstSample) const
{
    const auto length = static_cast<std::int64_t>(heard.getNumSamples());

    for (const auto& range : spoken) {
        const auto from = juce::jlimit<std::int64_t>(0, length, range.from - firstSample);
        const auto to = juce::jlimit<std::int64_t>(from, length, range.to - firstSample);

        for (int channel = 0; channel < heard.getNumChannels(); ++channel)
            if (range.channel < 0 || range.channel == channel)
                heard.clear(channel, static_cast<int>(from), static_cast<int>(to - from));
    }
}

bool AudioSession::captureRetrospectiveAudio(juce::AudioBuffer<float>& out, double& sampleRateOut,
                                             std::int64_t* firstSampleOut, std::int64_t notBefore)
{
    const auto capacity = static_cast<std::int64_t>(retrospectiveRing[0].size());

    // The cleared marker is read before the total, so total >= cleared always holds.
    const auto cleared = retrospectiveClearedAt.load(std::memory_order_acquire);
    const auto total = retrospectiveTotalSamples.load(std::memory_order_acquire);
    const auto count = std::min(total - std::max(cleared, notBefore), capacity);

    if (capacity <= 0 || count <= 0)
        return false;

    const auto first = total - count;
    out.setSize(2, static_cast<int>(count));

    for (int channel = 0; channel < 2; ++channel)
        copyRingOut(retrospectiveRing[static_cast<std::size_t>(channel)], capacity, first, count,
                    out.getWritePointer(channel));

    std::atomic_thread_fence(std::memory_order_acquire);
    const auto kept = leadingValidSamples(first, count,
                                          retrospectiveReservedSamples.load(std::memory_order_relaxed),
                                          capacity);

    if (kept <= 0)
        return false;

    const auto dropped = count - kept;

    if (dropped > 0) {
        for (int channel = 0; channel < 2; ++channel) {
            auto* samples = out.getWritePointer(channel);
            std::copy(samples + dropped, samples + count, samples);
        }
    }

    out.setSize(2, static_cast<int>(kept), true, false, true);
    sampleRateOut = retrospectiveSampleRate;

    if (firstSampleOut != nullptr)
        *firstSampleOut = total - kept;

    return true;
}

std::vector<AudioSession::RetrospectiveMidiEvent>
AudioSession::captureRetrospectiveMidi(double maxSeconds)
{
    constexpr auto capacity = static_cast<std::uint64_t>(kRetrospectiveMidiCapacity);

    const auto cleared = retrospectiveMidiClearedAt.load(std::memory_order_acquire);
    const auto total = retrospectiveMidiTotal.load(std::memory_order_acquire);
    const auto count = std::min(total - cleared, capacity);
    const auto first = total - count;

    std::vector<RetrospectiveMidiEvent> copied;
    copied.reserve(static_cast<std::size_t>(count));

    for (std::uint64_t i = 0; i < count; ++i)
        copied.push_back((*retrospectiveMidi)[static_cast<std::size_t>((first + i) % capacity)]);

    std::atomic_thread_fence(std::memory_order_acquire);
    const auto reserved = retrospectiveMidiReserved.load(std::memory_order_relaxed);
    const std::uint64_t oldestValid = reserved > capacity ? reserved - capacity : std::uint64_t { 0 };
    const std::uint64_t dropped = oldestValid > first
                                      ? std::min(oldestValid - first, count)
                                      : std::uint64_t { 0 };

    const double now = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    std::vector<RetrospectiveMidiEvent> events;
    events.reserve(copied.size());

    for (auto i = static_cast<std::size_t>(dropped); i < copied.size(); ++i)
        if (now - copied[i].seconds <= maxSeconds)
            events.push_back(copied[i]);

    // A stable sort keeps arrival order for events stamped in the same clock tick.
    std::stable_sort(events.begin(), events.end(), [](const RetrospectiveMidiEvent& a,
                                                      const RetrospectiveMidiEvent& b) {
        return a.seconds < b.seconds;
    });
    return events;
}

void AudioSession::clearRetrospectiveCapture()
{
    // Only the markers move. The slots are never written here, so a clear cannot race a writer.
    retrospectiveClearedAt.store(retrospectiveTotalSamples.load(std::memory_order_acquire),
                                 std::memory_order_release);
    retrospectiveMidiClearedAt.store(retrospectiveMidiTotal.load(std::memory_order_acquire),
                                     std::memory_order_release);
}

void AudioSession::pushRetrospectiveAudioForTest(int numSamples, float value)
{
    if (numSamples <= 0)
        return;

    std::vector<float> data(static_cast<std::size_t>(numSamples), value);
    const float* channels[2] { data.data(), data.data() };
    blockClock.store({}); // it comes from no sound card, and is heard now
    writeRetrospectiveBlock(channels, 2, numSamples);
}

void AudioSession::pushRetrospectiveMidiForTest(int pitch, int velocity, bool noteOn,
                                                double secondsAgo)
{
    RetrospectiveMidiEvent event;
    event.seconds = juce::Time::getMillisecondCounterHiRes() / 1000.0 - secondsAgo;
    event.pitch = pitch;
    event.velocity = velocity;
    event.noteOn = noteOn;
    writeRetrospectiveMidiEvent(event);
}

void AudioSession::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    const auto rate = device != nullptr ? device->getCurrentSampleRate() : 0.0;
    quickPunchSampleRate = (std::isfinite(rate) && rate >= 8000.0) ? rate : kQuickPunchSampleRate;
    retrospectiveSampleRate = quickPunchSampleRate;

    // No callback runs until the device starts, so the rings may grow here.
    growCaptureRings(quickPunchSampleRate);
    resetQuickPunchCapture();
    clearRetrospectiveCapture();
    blockClock.store({});
}

void AudioSession::audioDeviceStopped()
{
    blockClock.store({});
    quickPunchCaptureActive.store(false, std::memory_order_release);
    quickPunchRollingArmed.store(false, std::memory_order_release);
    quickPunchPlaybackActive.store(false, std::memory_order_release);
    for (auto& peak : inputChannelPeaks)
        peak.store(0.0f, std::memory_order_release);
    for (auto& clipped : inputChannelClipped)
        clipped.store(false, std::memory_order_release);
}

void AudioSession::recordInputMeterPeaks(
    const float* const* inputChannelData,
    int numInputChannels,
    int numSamples) noexcept
{
    if (inputChannelData == nullptr || numSamples <= 0)
        return;

    if (const int first = tunerChannel.load(std::memory_order_acquire); first >= 0 && first < numInputChannels) {
        const bool pair = tunerIsStereo.load(std::memory_order_relaxed) && first + 1 < numInputChannels;
        tunerPitch.write(inputChannelData[first], pair ? inputChannelData[first + 1] : nullptr, numSamples);
    }

    const int meterChannels = std::min(numInputChannels, kMaxInputMeterChannels);
    for (int ch = 0; ch < meterChannels; ++ch) {
        const float* src = inputChannelData[ch];
        if (src == nullptr)
            continue;
        float blockPeak = 0.0f;
        for (int i = 0; i < numSamples; ++i) {
            const float s = src[i];
            if (std::isfinite(s)) {
                const float a = std::abs(s);
                if (a > blockPeak)
                    blockPeak = a;
            }
        }
        if (blockPeak > 0.0f) {
            const auto idx = static_cast<std::size_t>(ch);
            float prev = inputChannelPeaks[idx].load(std::memory_order_relaxed);
            while (blockPeak > prev
                   && ! inputChannelPeaks[idx].compare_exchange_weak(
                       prev, blockPeak, std::memory_order_acq_rel, std::memory_order_relaxed))
            {}
            if (blockPeak >= 0.9999f)
                inputChannelClipped[idx].store(true, std::memory_order_release);
        }
    }
}

void AudioSession::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext&)
{
    for (int channel = 0; channel < numOutputChannels; ++channel) {
        if (outputChannelData[channel] != nullptr)
            juce::zeromem(outputChannelData[channel],
                          static_cast<std::size_t>(numSamples) * sizeof(float));
    }

    // On HostedAudioDevice the input and output share the same buffer in place, so Tracktion's
    // callback overwrites the input before this callback runs; processHostedBlock takes it first.
    if (inputChannelData != nullptr && ! hostedAudioRunning.load(std::memory_order_acquire))
        takeInput(inputChannelData, numInputChannels, numSamples);
}

void AudioSession::takeInput(const float* const* inputChannelData, int numInputChannels, int numSamples)
{
    recordInputMeterPeaks(inputChannelData, numInputChannels, numSamples);

    // The retrospective ring runs whenever the device delivers input, even
    // with the transport stopped, so Record > Capture Last Take can recover
    // the last minute at any time.
    appendRetrospectiveAudioBlock(inputChannelData, numInputChannels, numSamples);
    noteBlockClock(numSamples);

    if (! quickPunchRollingArmed.load(std::memory_order_acquire)
        || ! quickPunchPlaybackActive.load(std::memory_order_acquire))
        return;

    writeQuickPunchBlock(inputChannelData, numInputChannels, numSamples);
}

void AudioSession::updateQuickPunchRollingState()
{
    if (edit == nullptr || projectController == nullptr) {
        quickPunchRollingArmed.store(false, std::memory_order_release);
        quickPunchPlaybackActive.store(false, std::memory_order_release);
        return;
    }

    bool armed = false;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track != nullptr && projectController->isTrackArmed(*track)) {
            armed = true;
            break;
        }
    }

    quickPunchRollingArmed.store(PunchController::getAllowQuickPunchIn(*edit) && armed,
                                 std::memory_order_release);

    const bool playing = edit->getTransport().isPlaying();
    const bool wasPlaying = quickPunchPlaybackActive.exchange(playing, std::memory_order_acq_rel);

    // A punch that ended without applying its pre-roll (for example Stop on the
    // transport in mid-take) leaves the ring frozen. The next playback start
    // releases it, so the next pre-roll cannot reuse stale audio.
    if (playing && ! wasPlaying && quickPunchFrozen.load(std::memory_order_acquire)) {
        quickPunchPassArmed = false;
        thawQuickPunchRing();
    }
}

void AudioSession::beginQuickPunchCapture(double punchInBeat)
{
    if (edit == nullptr)
        return;

    // Nothing freezes here. The ring keeps rolling until the producer reaches the freeze point,
    // a short time after the punch index, so the take's first samples are in the ring for the
    // seam match. A take that stops sooner freezes the ring in applyQuickPunchPreRoll.
    quickPunchSamplesWhileFrozen.store(0, std::memory_order_relaxed);

    const auto capacity = static_cast<std::int64_t>(quickPunchRing[0].size());
    const auto cleared = quickPunchClearedAt.load(std::memory_order_acquire);
    const auto preRollEnd = quickPunchTotalSamples.load(std::memory_order_acquire);
    const auto maxRetained = static_cast<std::int64_t>(std::llround(kQuickPunchMaxSeconds * quickPunchSampleRate));
    const auto available = std::clamp<std::int64_t>(preRollEnd - cleared, 0, std::min(capacity, maxRetained));
    const auto freezeDelay = static_cast<std::int64_t>(
        std::llround(kQuickPunchFreezeSeconds * quickPunchSampleRate));

    quickPunchRetainedSeconds = static_cast<double>(available) / quickPunchSampleRate;
    quickPunchPunchInBeat = std::max(0.0, punchInBeat);
    quickPunchPreRollEndIndex = preRollEnd;
    quickPunchPreRollSamples = available;
    quickPunchPreRollApplied = false;
    quickPunchPassArmed = true;
    quickPunchPunchSample.store(preRollEnd, std::memory_order_relaxed);
    quickPunchCaptureActive.store(true, std::memory_order_release);
    // Armed last, so the producer that sees the freeze point also sees the punch index.
    quickPunchFreezeAtSample.store(preRollEnd + freezeDelay, std::memory_order_seq_cst);

    const auto punchTime = edit->tempoSequence.toTime(
        te::BeatPosition::fromBeats(quickPunchPunchInBeat));
    const double startSeconds = std::max(0.0, punchTime.inSeconds() - quickPunchRetainedSeconds);
    quickPunchCaptureStartBeat = edit->tempoSequence.toBeats(
        te::TimePosition::fromSeconds(startSeconds)).inBeats();
}

void AudioSession::endQuickPunchCapture()
{
    // The ring stays frozen, so applyQuickPunchPreRoll can still read the pre-roll.
    quickPunchCaptureActive.store(false, std::memory_order_release);
}

void AudioSession::thawQuickPunchRing()
{
    // Everything written so far is stale for the next punch: it belongs to a take that
    // is already recorded. The marker moves before the ring unfreezes, so the callback
    // never resumes writing into a window that a reader could still see as valid.
    quickPunchClearedAt.store(quickPunchTotalSamples.load(std::memory_order_acquire),
                              std::memory_order_release);
    quickPunchCaptureActive.store(false, std::memory_order_release);
    // Disarm before unfreezing. The producer re-checks the arm after it sets the freeze.
    quickPunchFreezeAtSample.store(-1, std::memory_order_seq_cst);
    quickPunchPunchSample.store(-1, std::memory_order_relaxed);
    quickPunchFrozen.store(false, std::memory_order_seq_cst);
    quickPunchPassClipIds.clear();
    quickPunchRecordPassTime = -1;
}

//==============================================================================
// Quick Punch pre-roll merge
//
// The pre-roll is the ring up to the seam, and the take starts at the seam. The take is written by
// Tracktion a few blocks after the punch index, and may be shifted for latency, so the seam is
// found by matching the take head against the ring (findQuickPunchSeam) rather than taken from the
// punch index. When the ring is at another sample rate, or the take head is silent, the punch index
// stands in for the seam.
//
// The merge runs off the message thread when a pass finishes: the ring and the take file paths
// are snapshotted on the message thread, then the seam search, decoding and WAV write run on a
// worker, and the clip replacement is posted back to the message thread. applyQuickPunchPreRoll
// keeps the synchronous path for direct callers and tests. Tracktion's own retrospective buffer
// is a future source of per-input pre-roll, so a take from an input the ring does not hold could
// get its pre-roll from there.

bool AudioSession::prepareQuickPunchPreRollSnapshot(QuickPunchRingSnapshot& snapshot,
                                                    std::vector<QuickPunchTakeSnapshot>& takes,
                                                    std::int64_t& recordPassTime)
{
    // The pass clips belong to this pass only, so they are consumed even when the merge does nothing.
    std::vector<te::EditItemID> clipIds;
    clipIds.swap(quickPunchPassClipIds);

    if (edit == nullptr || projectController == nullptr || quickPunchPreRollApplied
        || ! quickPunchPassArmed)
        return false;

    // Consume the pass even if the merge fails, so stale ring audio can never
    // be attached to a later, unrelated take.
    quickPunchPassArmed = false;

    // Releases the ring on every exit. The snapshot copies every sample the worker needs
    // before the thaw, so the ring can roll again while the merge writes its files.
    struct PreRollThaw {
        AudioSession& session;
        bool pending = true;

        void thaw()
        {
            if (pending) {
                pending = false;
                session.thawQuickPunchRing();
            }
        }

        ~PreRollThaw() { thaw(); }
    } thawGuard { *this };

    // Freeze the ring at its current end. A take that stops before the producer reached its freeze
    // point is frozen here, exactly as the producer would have frozen it.
    quickPunchFrozen.store(true, std::memory_order_seq_cst);

    if (quickPunchRetainedSeconds <= 0.05 || quickPunchPreRollSamples <= 0)
        return false;

    recordPassTime = quickPunchRecordPassTime;
    quickPunchRecordPassTime = -1;

    for (const auto& clipId : clipIds) {
        auto* wave = dynamic_cast<te::WaveAudioClip*>(te::findClipForID(*edit, clipId));

        // A take that is gone, or sits in a multi-take clip, has no single file to merge into.
        if (wave == nullptr || wave->getTakes().size() > 1)
            continue;

        takes.push_back({ clipId, wave->getOriginalFile() });
    }

    snapshot.committed = quickPunchTotalSamples.load(std::memory_order_acquire);
    snapshot.clearedAt = quickPunchClearedAt.load(std::memory_order_acquire);
    snapshot.preRollEndIndex = quickPunchPreRollEndIndex;
    snapshot.preRollSamples = quickPunchPreRollSamples;
    snapshot.ringRate = quickPunchSampleRate;

    if (! takes.empty()) {
        snapshot.ring = quickPunchRing;
        std::atomic_thread_fence(std::memory_order_acquire);
        snapshot.reserved = quickPunchReservedSamples.load(std::memory_order_relaxed);
    }

    quickPunchPreRollApplied = true;
    thawGuard.thaw();
    return true;
}

AudioSession::QuickPunchMergeResult AudioSession::mergeQuickPunchTakeFromSnapshot(
    const QuickPunchRingSnapshot& snapshot, const QuickPunchTakeSnapshot& takeSnapshot)
{
    QuickPunchMergeResult result;
    result.clipId = takeSnapshot.clipId;
    result.sourceFile = takeSnapshot.sourceFile;

    if (! takeSnapshot.sourceFile.existsAsFile())
        return result;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(takeSnapshot.sourceFile));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return result;

    const int sourceChannels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
    const int sourceSamples = static_cast<int>(reader->lengthInSamples);
    juce::AudioBuffer<float> take(sourceChannels, sourceSamples);

    if (! reader->read(&take, 0, sourceSamples, 0, true, true))
        return result;

    const double sourceRate = reader->sampleRate > 8000.0 ? reader->sampleRate : 48000.0;
    const double ringRate = snapshot.ringRate > 8000.0 ? snapshot.ringRate : sourceRate;
    const bool sameRate = std::abs(sourceRate - ringRate) < 0.5;

    const auto committed = snapshot.committed;
    const auto cleared = snapshot.clearedAt;
    const std::int64_t expectedSeam = snapshot.preRollEndIndex;
    std::int64_t seam = expectedSeam;
    int matchedChannel = 0;

    if (sameRate) {
        const int headSamples = juce::jmin(kSeamHeadSamples, sourceSamples);
        juce::AudioBuffer<float> takeHead(sourceChannels, headSamples);

        for (int channel = 0; channel < sourceChannels; ++channel)
            takeHead.copyFrom(channel, 0, take, channel, 0, headSamples);

        const auto margin = static_cast<std::int64_t>(std::llround(kQuickPunchFreezeSeconds * ringRate));
        const auto searchFirst = std::max(cleared, expectedSeam - margin);
        juce::AudioBuffer<float> window;
        const auto windowFirst = copyValidRingWindow(snapshot.ring, snapshot.reserved,
                                                     searchFirst, committed - searchFirst, window);
        const auto found = windowFirst >= 0
                               ? findQuickPunchSeam(window, windowFirst, expectedSeam, takeHead)
                               : std::nullopt;

        if (found.has_value()) {
            seam = found->seam;
            matchedChannel = found->channel;
        } else if (! isSilentHead(takeHead)) {
            // The ring did not capture this take's input, so the take gets no pre-roll.
            DBG("Quick Punch: no pre-roll for " + takeSnapshot.sourceFile.getFileName()
                + ", its head does not match the ring (another input?)");
            return result;
        }
    }

    if (seam > committed)
        return result;

    // The pre-roll is the ring up to the seam, at most as long as the punch's retained window.
    const auto retained = static_cast<std::int64_t>(snapshot.preRollSamples);
    const std::int64_t windowStart = std::max({ cleared, seam - retained, std::int64_t { 0 } });
    juce::AudioBuffer<float> preRoll;

    if (copyValidRingWindow(snapshot.ring, snapshot.reserved,
                            windowStart, seam - windowStart, preRoll) < 0)
        return result;

    const int preRollOut = static_cast<int>(std::llround(
        static_cast<double>(preRoll.getNumSamples()) * sourceRate / ringRate));

    if (preRollOut <= 0)
        return result;

    juce::AudioBuffer<float> merged(sourceChannels, preRollOut + sourceSamples);

    for (int channel = 0; channel < sourceChannels; ++channel) {
        auto* destination = merged.getWritePointer(channel);

        for (int sample = 0; sample < preRollOut; ++sample) {
            const double sourcePos = static_cast<double>(sample) * ringRate / sourceRate;
            const int i0 = juce::jlimit(0, preRoll.getNumSamples() - 1,
                                        static_cast<int>(sourcePos));
            const int i1 = juce::jmin(preRoll.getNumSamples() - 1, i0 + 1);
            const double frac = sourcePos - static_cast<double>(i0);
            const int ringChannel = sourceChannels == 1 ? matchedChannel : channel;
            const float a = preRoll.getSample(ringChannel, i0);
            const float b = preRoll.getSample(ringChannel, i1);
            destination[sample] = static_cast<float>(a + (b - a) * frac);
        }

        merged.copyFrom(channel, preRollOut, take, channel, 0, sourceSamples);
    }

    // The merged file sits next to the take and is named after it. An existing file is never deleted.
    const auto mergedFile = takeSnapshot.sourceFile
                                .getSiblingFile(takeSnapshot.sourceFile.getFileNameWithoutExtension() + "_qp.wav")
                                .getNonexistentSibling();
    juce::WavAudioFormat wav;
    auto fileStream = std::make_unique<juce::FileOutputStream>(mergedFile);

    if (! fileStream->openedOk())
        return result;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));

    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(sourceRate)
                                .withNumChannels(sourceChannels)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return result;

    const bool written = writer->writeFromAudioSampleBuffer(merged, 0, merged.getNumSamples());
    writer.reset();

    if (! written) {
        mergedFile.deleteFile();
        return result;
    }

    result.mergedFile = mergedFile;
    result.preRollSeconds = static_cast<double>(preRollOut) / sourceRate;
    result.merged = true;
    return result;
}

bool AudioSession::applyQuickPunchMergeResults(std::vector<QuickPunchMergeResult>& results,
                                               std::int64_t recordPassTime)
{
    if (edit == nullptr) {
        for (auto& result : results)
            if (result.merged && result.mergedFile.existsAsFile())
                result.mergedFile.deleteFile();
        return false;
    }

    // The record pass joins the Record transaction, so one undo removes the take and its pre-roll.
    // The pass is the open transaction when its name still starts with "Record", or when ingestion
    // renamed it but it is still the transaction recordingFinished saw. Otherwise (headless tests)
    // the merge opens its own transaction.
    {
        auto& um = edit->getUndoManager();
        const bool renamedPassStillOpen = recordPassTime >= 0 && um.canUndo()
                                          && um.getTimeOfUndoTransaction().toMilliseconds() == recordPassTime;

        if (! RecordController::isInsideRecordPass(*edit) && ! renamedPassStillOpen)
            undo::beginTransaction(*edit, "Apply Quick Punch Pre-Roll");
    }

    bool anyMerged = false;

    for (auto& result : results) {
        if (! result.merged)
            continue;

        // A take that is gone or changed since the snapshot, or sits in a multi-take clip,
        // cannot take the merged file.
        auto* wave = dynamic_cast<te::WaveAudioClip*>(te::findClipForID(*edit, result.clipId));
        auto* owner = wave != nullptr ? dynamic_cast<te::AudioTrack*>(wave->getClipTrack()) : nullptr;

        if (wave == nullptr || owner == nullptr || wave->getTakes().size() > 1
            || wave->getOriginalFile() != result.sourceFile) {
            result.mergedFile.deleteFile();
            result.merged = false;
            continue;
        }

        // The merged file holds the pre-roll ahead of the take, so the take keeps its own start
        // and end. The pre-roll is hidden behind the left edge: the clip offset moves back by the
        // pre-roll length, and nothing before the punch point is overwritten.
        const auto oldStart = wave->getPosition().getStart();
        const auto oldEnd = wave->getPosition().getEnd();
        const auto oldOffset = wave->getPosition().getOffset();
        const auto clipName = wave->getName();

        auto inserted = owner->insertWaveClip(
            clipName, result.mergedFile,
            te::ClipPosition { { oldStart, oldEnd },
                               oldOffset + te::TimeDuration::fromSeconds(result.preRollSeconds) },
            false);

        if (inserted == nullptr) {
            result.mergedFile.deleteFile();
            result.merged = false;
            continue;
        }

        wave->removeFromParent();
        inserted->setName(clipName);
        anyMerged = true;
    }

    return anyMerged;
}

bool AudioSession::applyQuickPunchPreRoll()
{
    QuickPunchRingSnapshot snapshot;
    std::vector<QuickPunchTakeSnapshot> takes;
    std::int64_t recordPassTime = -1;

    if (! prepareQuickPunchPreRollSnapshot(snapshot, takes, recordPassTime))
        return false;

    std::vector<QuickPunchMergeResult> results;
    results.reserve(takes.size());

    for (const auto& take : takes)
        results.push_back(mergeQuickPunchTakeFromSnapshot(snapshot, take));

    return applyQuickPunchMergeResults(results, recordPassTime);
}

bool AudioSession::applyQuickPunchPreRollAsync()
{
    QuickPunchRingSnapshot snapshot;
    std::vector<QuickPunchTakeSnapshot> takes;
    std::int64_t recordPassTime = -1;

    if (! prepareQuickPunchPreRollSnapshot(snapshot, takes, recordPassTime))
        return false;

    if (takes.empty()) {
        std::vector<QuickPunchMergeResult> none;
        applyQuickPunchMergeResults(none, recordPassTime);
        return false;
    }

    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr) {
        std::vector<QuickPunchMergeResult> results;
        results.reserve(takes.size());

        for (const auto& take : takes)
            results.push_back(mergeQuickPunchTakeFromSnapshot(snapshot, take));

        return applyQuickPunchMergeResults(results, recordPassTime);
    }

    auto alive = asyncWorkAlive;
    auto pending = pendingAsyncJobs;
    auto sharedSnapshot = std::make_shared<QuickPunchRingSnapshot>(std::move(snapshot));
    auto sharedTakes = std::make_shared<std::vector<QuickPunchTakeSnapshot>>(std::move(takes));
    pending->fetch_add(1, std::memory_order_acq_rel);

    AudioSession* self = this;
    te::Edit* editAtStart = edit.get();

    std::thread([self, alive, pending, editAtStart, sharedSnapshot, sharedTakes, recordPassTime] {
        auto results = std::make_shared<std::vector<QuickPunchMergeResult>>();
        results->reserve(sharedTakes->size());

        for (const auto& take : *sharedTakes)
            results->push_back(mergeQuickPunchTakeFromSnapshot(*sharedSnapshot, take));

        auto finish = [self, alive, pending, editAtStart, results, recordPassTime] {
            const bool aliveNow = alive->load(std::memory_order_acquire);

            if (aliveNow && ! self->shutdownPrepared && self->edit != nullptr
                && self->edit.get() == editAtStart) {
                self->applyQuickPunchMergeResults(*results, recordPassTime);
            } else {
                for (auto& result : *results)
                    if (result.merged && result.mergedFile.existsAsFile())
                        result.mergedFile.deleteFile();
            }

            pending->fetch_sub(1, std::memory_order_acq_rel);
        };

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync(finish);
        } else {
            for (auto& result : *results)
                if (result.merged && result.mergedFile.existsAsFile())
                    result.mergedFile.deleteFile();
            pending->fetch_sub(1, std::memory_order_acq_rel);
        }
    }).detach();

    return true;
}

std::optional<AudioSession::QuickPunchSeamMatch> AudioSession::findQuickPunchSeam(const juce::AudioBuffer<float>& ringWindow,
                                                             std::int64_t ringWindowStart,
                                                             std::int64_t expectedSeam,
                                                             const juce::AudioBuffer<float>& takeHead)
{
    const int takeChannels = takeHead.getNumChannels();
    const int headLength = takeHead.getNumSamples();
    const int windowLength = ringWindow.getNumSamples();

    if (takeChannels < 1 || takeChannels > 2 || headLength <= 0
        || ringWindow.getNumChannels() < 2 || windowLength < headLength)
        return std::nullopt;

    if (isSilentHead(takeHead))
        return std::nullopt;

    const double takeEnergy = bufferEnergy(takeHead);

    // Errors are normalised by the take head energy. Candidates within the tolerance of the best
    // one tie, and the tie goes to the candidate closest to the expected seam.
    double bestError = std::numeric_limits<double>::infinity();
    std::int64_t bestSeam = -1;
    int bestChannel = 0;

    for (int offset = 0; offset + headLength <= windowLength; ++offset) {
        // A candidate that passes this limit cannot win or tie, so its sums stop early.
        const double limit = (bestError + kSeamTieTolerance) * takeEnergy;
        double sum = 0.0;
        int matchedChannel = 0;

        if (takeChannels == 2) {
            sum = headSquaredError(ringWindow, 0, offset, takeHead, 0, headLength, limit);

            if (sum <= limit)
                sum += headSquaredError(ringWindow, 1, offset, takeHead, 1, headLength, limit - sum);
        } else {
            // A mono take may come from either ring channel. Keep which one matched, so the
            // merge copies that channel instead of mixing the two.
            const double leftError = headSquaredError(ringWindow, 0, offset, takeHead, 0, headLength, limit);
            const double rightError = headSquaredError(ringWindow, 1, offset, takeHead, 0, headLength, limit);

            if (rightError < leftError) {
                sum = rightError;
                matchedChannel = 1;
            } else {
                sum = leftError;
            }
        }

        const double error = sum / takeEnergy;

        if (error > bestError + kSeamTieTolerance)
            continue;

        const std::int64_t seam = ringWindowStart + offset;

        if (bestSeam < 0 || error < bestError - kSeamTieTolerance) {
            bestError = error;
            bestSeam = seam;
            bestChannel = matchedChannel;
        } else if (std::abs(seam - expectedSeam) < std::abs(bestSeam - expectedSeam)) {
            bestSeam = seam;
            bestError = std::min(bestError, error);
            bestChannel = matchedChannel;
        }
    }

    if (bestSeam < 0 || bestError >= kSeamMaxError)
        return std::nullopt;

    return QuickPunchSeamMatch { bestSeam, bestChannel };
}

void AudioSession::addQuickPunchPassClipForTest(te::Clip& clip)
{
    quickPunchPassClipIds.push_back(clip.itemID);
}

void AudioSession::resetQuickPunchCapture()
{
    thawQuickPunchRing();
    quickPunchSamplesWhileFrozen.store(0, std::memory_order_relaxed);
    quickPunchRetainedSeconds = 0.0;
    quickPunchCaptureStartBeat = 0.0;
    quickPunchPunchInBeat = 0.0;
    quickPunchPreRollEndIndex = 0;
    quickPunchPreRollSamples = 0;
    quickPunchPreRollApplied = false;
    quickPunchPassArmed = false;
}

AudioSession::QuickPunchCaptureInfo AudioSession::getQuickPunchCaptureInfo() const
{
    QuickPunchCaptureInfo info;
    info.enabled = edit != nullptr && PunchController::getAllowQuickPunchIn(*edit);
    info.captureActive = quickPunchCaptureActive.load(std::memory_order_acquire);
    info.sampleRate = quickPunchSampleRate;
    info.retainedSeconds = quickPunchRetainedSeconds;
    info.captureStartBeat = quickPunchCaptureStartBeat;
    info.punchInBeat = quickPunchPunchInBeat;
    info.capturedSamples = quickPunchSamplesWhileFrozen.load(std::memory_order_relaxed);
    info.numChannels = kQuickPunchChannels;
    return info;
}

void AudioSession::pushQuickPunchBlockForTest(int numSamples, float value)
{
    if (numSamples <= 0)
        return;

    std::array<std::vector<float>, kQuickPunchChannels> block;

    for (auto& channel : block)
        channel.assign(static_cast<std::size_t>(numSamples), value);

    const float* pointers[kQuickPunchChannels] { block[0].data(), block[1].data() };
    appendQuickPunchInputBlock(pointers, kQuickPunchChannels, numSamples);
}

void AudioSession::simulateAudioCallbackForTest(const float* const* input, int numInputChannels,
                                                float* const* output, int numOutputChannels,
                                                int numSamples)
{
    audioDeviceIOCallbackWithContext(input, numInputChannels, output, numOutputChannels,
                                     numSamples, juce::AudioIODeviceCallbackContext {});
}

void AudioSession::simulateMidiMessageForTest(const juce::MidiMessage& message)
{
    handleIncomingMidiMessage(nullptr, message);
}

void AudioSession::ensureMusicalTypingMidiDevice()
{
    if (! hardwareDevicesOpened || engine == nullptr)
        return;

    auto& dm = engine->getDeviceManager();

    if (dm.findInputDeviceWithName(kMusicalTypingMidiDeviceName) == nullptr) {
        auto result = dm.createVirtualMidiDevice(kMusicalTypingMidiDeviceName);
        juce::ignoreUnused(result);
    }

    dm.rescanMidiDeviceList();
}

te::MidiInputDevice* AudioSession::getMusicalTypingMidiDevice()
{
    if (! hardwareDevicesOpened || engine == nullptr)
        return nullptr;

    for (auto& device : engine->getDeviceManager().getMidiInDevices())
        if (device != nullptr && device->getName() == kMusicalTypingMidiDeviceName) {
            if (! device->isEnabled())
                device->setEnabled(true);
            return device.get();
        }

    return nullptr;
}

void AudioSession::attachMusicalTypingVirtualDevice()
{
    if (! hardwareDevicesOpened || engine == nullptr || edit == nullptr || projectController == nullptr)
        return;

    auto* target = te::findAudioTrackForID(*edit, musicalTypingTargetTrackId);
    const bool targetIsMidi = target != nullptr && ProjectController::isMidiTrack(*target);

    if (! musicalTypingWindowOpen || ! targetIsMidi) {
        detachMusicalTypingVirtualDevice(false);
        return;
    }

    auto* device = getMusicalTypingMidiDevice();
    if (device == nullptr)
        return;

    te::InputDeviceInstance* instance = nullptr;

    for (auto* candidate : edit->getAllInputDevices())
        if (candidate != nullptr && &candidate->getInputDevice() == device) {
            instance = candidate;
            break;
        }

    if (instance == nullptr)
        return;

    if (instance->isRecording())
        return;

    const bool armed = projectController->isTrackArmed(*target);

    if (! te::isOnTargetTrack(*instance, *target, 0) || instance->getTargets().size() != 1)
        [[maybe_unused]] auto routed = instance->setTarget(target->itemID, true, nullptr, 0);

    instance->setRecordingEnabled(target->itemID, armed);
}

void AudioSession::detachMusicalTypingVirtualDevice(bool removePersistedDevice)
{
    if (engine == nullptr)
        return;

    te::MidiInputDevice* device = nullptr;
    for (auto& candidate : engine->getDeviceManager().getMidiInDevices())
        if (candidate != nullptr && candidate->getName() == kMusicalTypingMidiDeviceName) {
            device = candidate.get();
            break;
        }

    if (edit != nullptr && device != nullptr) {
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr && &instance->getInputDevice() == device) {
                if (! instance->isRecording()) {
                    for (auto targetId : instance->getTargets())
                        [[maybe_unused]] auto removed = instance->removeTarget(targetId, nullptr);

                    auto inputDevicesState = instance->state.getParent();
                    if (inputDevicesState.isValid() && instance->state.getNumChildren() == 0)
                        inputDevicesState.removeChild(instance->state, nullptr);
                }
                break;
            }
        }
    }

    if (removePersistedDevice) {
        if (auto* vmi = dynamic_cast<te::VirtualMidiInputDevice*>(device))
            engine->getDeviceManager().deleteVirtualMidiDevice(*vmi);
    }
}

void AudioSession::sendMusicalTypingMidiMessage(const juce::MidiMessage& message)
{
    // Keep the hardware callback's bookkeeping (retrospective ring, MIDI Learn, activity).
    handleIncomingMidiMessage(nullptr, message);

    te::AudioTrack* targetTrack = nullptr;
    if (edit != nullptr && musicalTypingTargetTrackId.isValid()) {
        if (auto* track = te::findAudioTrackForID(*edit, musicalTypingTargetTrackId)) {
            if (ProjectController::isMidiTrack(*track))
                targetTrack = track;
        }
    }

    // Recording capture uses Tracktion's virtual MIDI device in interactive sessions only while open
    // and actively recording, avoiding double-triggered live playback.
    bool forwardedWithLivePlay = false;
    if (hardwareDevicesOpened && musicalTypingWindowOpen && edit != nullptr) {
        if (auto* device = dynamic_cast<te::VirtualMidiInputDevice*>(getMusicalTypingMidiDevice())) {
            for (auto* instance : edit->getAllInputDevices()) {
                if (instance != nullptr && &instance->getInputDevice() == device
                    && instance->isRecording()) {
                    auto forwarded = message;
                    device->handleIncomingMidiMessage(forwarded, device->getMPESourceID());
                    if (targetTrack != nullptr && instance->isLivePlayEnabled(*targetTrack))
                        forwardedWithLivePlay = true;
                    break;
                }
            }
        }
    }

    if (targetTrack != nullptr && ! forwardedWithLivePlay) {
        te::AudioTrack* liveTarget = targetTrack;
        if (auto* conductor = DrumMachineKitController::resolveDrummerTarget(*targetTrack))
            liveTarget = conductor;
        liveTarget->injectLiveMidiMessage(message, {});
    }
}

void AudioSession::setMusicalTypingActive(bool active, const te::AudioTrack* track)
{
    musicalTypingWindowOpen = active;
    setMusicalTypingTargetTrack(active ? track : nullptr);

    if (! active && projectController != nullptr) {
        detachMusicalTypingVirtualDevice(hardwareDevicesOpened);
        projectController->recalculatePlayInStopEnabled();
    }
}

void AudioSession::setMusicalTypingTargetTrack(const te::AudioTrack* track)
{
    auto* target = const_cast<te::AudioTrack*>(track);
    const bool targetIsMidi = target != nullptr && ProjectController::isMidiTrack(*target);
    musicalTypingTargetTrackId = targetIsMidi ? target->itemID : te::EditItemID {};

    if (! hardwareDevicesOpened || edit == nullptr || projectController == nullptr)
        return;

    if (! musicalTypingWindowOpen || ! targetIsMidi) {
        detachMusicalTypingVirtualDevice(false);
        projectController->recalculatePlayInStopEnabled();
        return;
    }

    ensureMusicalTypingMidiDevice();
    edit->playInStopEnabled = true;
    edit->getTransport().ensureContextAllocated();
    attachMusicalTypingVirtualDevice();
}

AudioSession::RingStorageForTest AudioSession::getQuickPunchRingStorageForTest() const
{
    RingStorageForTest storage;

    for (std::size_t channel = 0; channel < quickPunchRing.size(); ++channel)
        storage.channel[channel] = quickPunchRing[channel].data();

    storage.capacity = quickPunchRing[0].size();
    return storage;
}

void AudioSession::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    appendRetrospectiveMidi(message);

    if (midiLearnCaptureEnabled.load(std::memory_order_relaxed))
        writeMidiLearnEvent(message);

    if (message.isNoteOn()) {
        lastMidiNote.store(message.getNoteNumber(), std::memory_order_relaxed);
        lastMidiVelocity.store(message.getVelocity(), std::memory_order_relaxed);
        lastMidiTimestampMs.store(juce::Time::currentTimeMillis(), std::memory_order_relaxed);
    }
}

AudioSession::ScopedOfflineRenderGuard::ScopedOfflineRenderGuard() noexcept
{
    gOfflineRenderDepth.fetch_add(1, std::memory_order_acq_rel);
}

AudioSession::ScopedOfflineRenderGuard::~ScopedOfflineRenderGuard()
{
    gOfflineRenderDepth.fetch_sub(1, std::memory_order_acq_rel);
}

void AudioSession::startRehearsalTicking()
{
    startTimerHz(30);
}

void AudioSession::startSketchTicking()
{
    startTimerHz(30);
}

SketchPreviewPlayer& AudioSession::getSketchPreviewPlayer() noexcept
{
    return *sketchPreviewPlayer;
}

SketchController& AudioSession::getSketchController() noexcept
{
    return *sketchController;
}

void AudioSession::setMidiLearnCaptureEnabled(bool enabled)
{
    midiLearnCaptureEnabled.store(enabled, std::memory_order_release);

    if (enabled)
        startTimerHz(30);
    else if (! punchGateActive && ! manualCountInActive
             && !(rehearsalController != nullptr && rehearsalController->isActive())
             && !(sketchController != nullptr && sketchController->isActive()))
        stopTimer();
}

bool AudioSession::isMidiLearnCaptureEnabled() const noexcept
{
    return midiLearnCaptureEnabled.load(std::memory_order_acquire);
}

void AudioSession::writeMidiLearnEvent(const juce::MidiMessage& message)
{
    if (midiLearnQueue == nullptr)
        return;

    MidiLearnEvent event;

    if (message.isController()) {
        event.isNote = false;
        event.channel = message.getChannel();
        event.number = message.getControllerNumber();
        event.value = message.getControllerValue();
    } else if (message.isNoteOnOrOff()) {
        event.isNote = true;
        event.channel = message.getChannel();
        event.number = message.getNoteNumber();
        event.value = message.isNoteOn() ? message.getVelocity() : 0;
    } else {
        return;
    }

    // Bounded MPSC Vyukov ring: supports multiple concurrent WinMM/WinRT producer threads
    // with zero heap allocations, zero mutexes, and clean full-ring drop without UB.
    constexpr std::uint64_t mask = kMidiLearnQueueCapacity - 1;
    std::uint64_t pos = midiLearnTail.load(std::memory_order_relaxed);

    for (;;) {
        auto& slot = (*midiLearnQueue)[static_cast<std::size_t>(pos & mask)];
        const auto seq = slot.sequence.load(std::memory_order_acquire);
        const auto diff = static_cast<std::int64_t>(seq - pos);

        if (diff == 0) {
            if (midiLearnTail.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                slot.event = event;
                slot.sequence.store(pos + 1, std::memory_order_release);
                return;
            }
        } else if (diff < 0) {
            return;
        } else {
            pos = midiLearnTail.load(std::memory_order_relaxed);
        }
    }
}

std::size_t AudioSession::drainMidiLearnEvents(std::vector<MidiLearnEvent>& out,
                                                std::size_t maxEvents)
{
    out.clear();

    if (midiLearnQueue == nullptr || maxEvents == 0)
        return 0;

    constexpr std::uint64_t mask = kMidiLearnQueueCapacity - 1;
    const auto limit = std::min<std::size_t>(maxEvents, kMidiLearnQueueCapacity);
    out.reserve(limit);

    std::uint64_t pos = midiLearnHead.load(std::memory_order_relaxed);

    for (std::size_t i = 0; i < limit; ++i) {
        auto& slot = (*midiLearnQueue)[static_cast<std::size_t>(pos & mask)];
        const auto seq = slot.sequence.load(std::memory_order_acquire);
        if (seq != pos + 1)
            break;

        out.push_back(slot.event);
        slot.sequence.store(pos + kMidiLearnQueueCapacity, std::memory_order_release);
        ++pos;
    }

    midiLearnHead.store(pos, std::memory_order_release);
    return out.size();
}

void AudioSession::setMidiLearnEventSink(MidiLearnSink sink)
{
    midiLearnSink = std::move(sink);
}

void AudioSession::setKnobOverride(KnobOverride overrideFn)
{
    knobOverride = std::move(overrideFn);
}

std::size_t AudioSession::getMidiLearnQueuePendingForTest() const noexcept
{
    const auto tail = midiLearnTail.load(std::memory_order_acquire);
    const auto head = midiLearnHead.load(std::memory_order_acquire);
    const auto available = tail >= head ? tail - head : 0;
    return std::min<std::size_t>(static_cast<std::size_t>(available), kMidiLearnQueueCapacity);
}

std::size_t AudioSession::getMidiLearnQueueCapacityForTest() const noexcept
{
    return midiLearnQueue != nullptr ? kMidiLearnQueueCapacity : 0;
}

int AudioSession::processMidiLearnQueueForTest()
{
    return processMidiLearnQueue();
}

int AudioSession::processMidiLearnQueue()
{
    if (midiLearnSink == nullptr)
        return 0;

    std::vector<MidiLearnEvent> events;
    const auto count = drainMidiLearnEvents(events, kMidiLearnQueueCapacity);

    for (const auto& event : events)
        midiLearnSink(event);

    return static_cast<int>(count);
}

void AudioSession::simulateRecordingFinishedForTest(te::EditItemID targetID,
                                                    const juce::ReferenceCountedArray<te::Clip>& recordedClips)
{
    handleRecordedClips(targetID, recordedClips);
}

void AudioSession::recordingFinished(te::InputDeviceInstance&,
                                     te::EditItemID targetID,
                                     const juce::ReferenceCountedArray<te::Clip>& recordedClips)
{
    handleRecordedClips(targetID, recordedClips);
}

void AudioSession::handleRecordedClips(te::EditItemID targetID,
                                       const juce::ReferenceCountedArray<te::Clip>& recordedClips)
{
    if (ingestingRecording || edit == nullptr || projectController == nullptr || recordedClips.isEmpty())
        return;

    auto* track = te::findAudioTrackForID(*edit, targetID);
    if (track == nullptr || ProjectController::isAuxBusTrack(*track))
        return;

    juce::Array<te::Clip*> rawClips;
    rawClips.ensureStorageAllocated(recordedClips.size());
    for (auto* clip : recordedClips) {
        if (clip != nullptr)
            rawClips.add(clip);
    }
    if (rawClips.isEmpty())
        return;

    // A Quick Punch pass remembers its wave takes by id, taken before ingestion can rename or
    // move them. applyQuickPunchPreRoll looks each id up again. recordingFinished runs on the
    // message thread, inside the stopRecording call that ends the take.
    if (quickPunchPassArmed) {
        for (auto* clip : rawClips)
            if (dynamic_cast<te::WaveAudioClip*>(clip) != nullptr)
                quickPunchPassClipIds.push_back(clip->itemID);

        // Ingestion may rename the record pass transaction ("Replace Overlapping Audio" and
        // others), so the pass is also remembered by its start time for the pre-roll swap.
        auto& um = edit->getUndoManager();
        if (RecordController::isInsideRecordPass(*edit) && um.canUndo())
            quickPunchRecordPassTime = um.getTimeOfUndoTransaction().toMilliseconds();
    }

    struct ScopedIngestGuard {
        bool& flag;
        ~ScopedIngestGuard() { flag = false; }
    } guard { ingestingRecording };
    ingestingRecording = true;

    // Take level check runs off the message thread: the files are complete here, before
    // ingestion may move them. A dynamic mic like the PodMic needs a lot of preamp gain, and
    // a quiet take is the usual cause of "the recording is low"; Kantus says so plainly, once
    // per take, when the background read finishes.
    {
        std::vector<juce::File> takeFiles;
        for (auto* clip : rawClips)
            if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const auto file = wave->getOriginalFile();
                if (file.existsAsFile())
                    takeFiles.push_back(file);
            }

        if (! takeFiles.empty()) {
            auto alive = asyncWorkAlive;
            auto pending = pendingAsyncJobs;
            AudioSession* self = this;
            te::Edit* editAtStart = edit.get();
            const bool mayBeSilent = rehearsalController != nullptr && rehearsalController->playsOn(*track);
            pending->fetch_add(1, std::memory_order_acq_rel);

            std::thread([self, alive, pending, editAtStart, mayBeSilent, files = std::move(takeFiles)] {
                float takePeak = -1.0f;
                for (const auto& file : files)
                    takePeak = std::max(takePeak, RecordController::measureFilePeak(file));

                const auto hint = mayBeSilent && takePeak < RecordController::soundPeak
                                      ? juce::String() : RecordController::describeTakeLevel(takePeak);
                auto finish = [self, alive, pending, editAtStart, hint] {
                    const bool aliveNow = alive->load(std::memory_order_acquire);
                    if (aliveNow && ! self->shutdownPrepared && self->edit != nullptr
                        && self->edit.get() == editAtStart && hint.isNotEmpty())
                        self->pendingAudioNotice = hint;
                    pending->fetch_sub(1, std::memory_order_acq_rel);
                };

                if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
                    juce::MessageManager::callAsync(finish);
                else
                    pending->fetch_sub(1, std::memory_order_acq_rel);
            }).detach();
        }
    }

    // Trim inside the record pass transaction, before the take is ingested, so one undo
    // still removes the whole take.
    if (autopunchPassTrim) {
        autopunchPassTrim = false;
        PunchController::trimPassClips(*edit, rawClips, autopunchPassStartBeat, autopunchPassEndBeat);
    }

    const bool cycleActive = wasLoopingOnRecordStart || edit->getTransport().looping.get();
    projectController->consumeCutRegionName();
    if (RecordController::finishRecordPass(*edit, *projectController, *track, rawClips, cycleActive))
        notifySessionMutated();
    if (const auto cut = projectController->consumeCutRegionName(); cut.isNotEmpty())
        pendingAudioNotice = "\"" + cut + "\" repeats or is stretched, so it was cut where you recorded. Undo brings it back.";
}

} // namespace kantus
