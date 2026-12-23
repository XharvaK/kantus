#pragma once

#include "engine/RecordController.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include "engine/LastTake.h"
#include "engine/LowLatencyMigration.h"
#include "engine/AudioDeviceSettings.h"
#include "dsp/PitchTracker.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;
class ProjectController;
class AurisRequests;
class PlayAsQueue;
class RehearsalController;
class SketchController;
class SketchPreviewPlayer;
class SessionSafety;

namespace komites {
class KomitesEngineService;
class KomitesController;
class PartWriter;
}

/** Owns the Tracktion Engine, active Edit, PluginHostManager, ProjectController, device selection, and live telemetry. */
class AudioSession final : private juce::MidiInputCallback,
                           private te::TransportControl::Listener,
                           private juce::ChangeListener,
                           private juce::AudioIODeviceCallback,
                           private juce::Timer {
public:
    class Listener {
    public:
        virtual ~Listener() = default;
        virtual void onEditReplaced(te::Edit&) {}
        virtual void onSessionMutated() {}
        virtual void onUiHighlightChanged() {}
    };

    /** Work that runs on a background thread against the current Edit (freeze, render, export). */
    class BackgroundWork {
    public:
        virtual ~BackgroundWork() = default;

        /** Called on the message thread before the Edit is replaced or the session shuts down.
            Cancel anything that uses the current Edit and wait until it has stopped. */
        virtual void cancelAndWaitForEditWork() = 0;
    };

    explicit AudioSession(bool openHardwareDevices = true);
    ~AudioSession() override;

    /** Tears down the edit and waits for Tracktion's asynchronous plugin
        deletion while the engine is still alive. Call before session
        destruction when an ARA plugin (Melodyne) was used. Safe to repeat. */
    void prepareForShutdown();

    AudioSession(const AudioSession&) = delete;
    AudioSession& operator=(const AudioSession&) = delete;

    void addListener(Listener* listener);
    void removeListener(Listener* listener);
    void notifySessionMutated();
    /** Bumped by every session mutation (UI refresh, runtime and document). Transport events follow it. */
    std::uint64_t getStateRevision() const noexcept { return stateRevision.load(std::memory_order_acquire); }

    /** Revision of the document: one bump per undo step and per document change made without one.
        Commands stamp it on every result and check expectedRevision against it. */
    std::uint64_t getDocumentRevision() const noexcept { return documentRevision.load(std::memory_order_acquire); }

    /** Bumps the document revision for a document change that made no undo step. Message thread only. */
    void bumpDocumentRevision() noexcept { documentRevision.fetch_add(1, std::memory_order_acq_rel); }

    /** Sets the document revision back to one it had before. Only batch.apply uses it, after a
        rollback that returned the undo history to where the batch began: the document is then
        the one that revision named, so a rejected batch leaves the revision unchanged. */
    void rewindDocumentRevision(std::uint64_t revision) noexcept { documentRevision.store(revision, std::memory_order_release); }

    /** Delivers pending undo-history notifications now, so getDocumentRevision() includes the last
        undoable change. Does nothing off the message thread. */
    void flushPendingDocumentChanges();

    te::Engine& getEngine() noexcept { return *engine; }
    bool isHeadlessSession() const noexcept { return ! hardwareDevicesOpened; }

    /** The folder a new recording or an imported converted file goes into: the project's Audio
        folder, the unsaved-recordings folder, or a headless session's temp folder. */
    juce::File getImportedAudioFolder() const;

    /** P0: runs the live engine from Tracktion's hosted device instead of a sound card, so a
        headless session can be played block by block (--perf-bench, live-path tests). The
        session's own callback is attached as it is on hardware. Headless sessions only. What it
        plays comes out outputDelay samples late, and it reports that delay as a sound card does. */
    bool startHostedAudio(double sampleRate, int blockSize, juce::String* error = nullptr, int outputDelay = 0);
    /** One device callback: buffer carries the input in and the output out. Call it from one
        thread at a time, as a device would. */
    void processHostedBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);
    void stopHostedAudio();
    bool isHostedAudioRunning() const noexcept
    {
        return hostedAudioRunning.load(std::memory_order_acquire);
    }
    /** Test hook: the document position signature the revision listener compares
        (plan 22 item 2H-B04). */
    juce::String getUndoSignatureForTest() const { return makeUndoSignature(); }
    /** Test hook: how often a thread count change rebuilt a live playback context
        (plan 22 item 2H-B11). */
    int getPlaybackContextRebuildCountForTest() const noexcept
    {
        return playbackContextRebuilds.load(std::memory_order_relaxed);
    }

    //==============================================================================
    // One render at a time across every entry point (UI bounce, freeze, render.export,
    // async WAV export and analysis renders). The claim lives on the session so the two
    // CommandService instances and the UI agree.
    bool tryClaimRender() noexcept
    {
        bool expected = false;
        return renderClaim.compare_exchange_strong(expected, true, std::memory_order_acq_rel);
    }
    void releaseRenderClaim() noexcept { renderClaim.store(false, std::memory_order_release); }
    bool isRenderClaimed() const noexcept { return renderClaim.load(std::memory_order_acquire); }
    te::Edit& getEdit() noexcept { return *edit; }
    const te::Edit& getEdit() const noexcept { return *edit; }

    PluginHostManager& getPluginHostManager() noexcept { return *pluginHost; }
    const PluginHostManager& getPluginHostManager() const noexcept { return *pluginHost; }

    ProjectController& getProjectController() noexcept { return *projectController; }
    const ProjectController& getProjectController() const noexcept { return *projectController; }

    /** Komites Live: the session's engine service (may be null before construction ends). */
    komites::KomitesEngineService* getKomitesService() noexcept { return komitesService.get(); }
    komites::KomitesController* getKomitesController() noexcept { return komitesController.get(); }

    /** Write This Part: players writing their parts in the background. */
    komites::PartWriter* getPartWriter() noexcept { return partWriter.get(); }
    /** Magenta playing parts of the song as other instruments, in the background. */
    PlayAsQueue& getPlayAsQueue() noexcept { return *playAsQueue; }
    /** What Auris was asked in this song, and what that changed. */
    AurisRequests& getAurisRequests() noexcept { return *aurisRequests; }
    RehearsalController* getRehearsalController() noexcept { return rehearsalController.get(); }
    /** Keeps the session's 30 Hz timer running while a rehearsal is active. */
    void startRehearsalTicking();

    SketchPreviewPlayer& getSketchPreviewPlayer() noexcept;
    SketchController& getSketchController() noexcept;
    /** Keeps the session's 30 Hz timer running while a sketch capture is active. */
    void startSketchTicking();

    SessionSafety& getSessionSafety() noexcept { return *sessionSafety; }
    const SessionSafety& getSessionSafety() const noexcept { return *sessionSafety; }

    /** Replaces the active Edit (e.g. when loading a .kantus project bundle). Returns the one before,
        out of use: whoever still shows it keeps it alive until they show the new one. */
    std::unique_ptr<te::Edit> replaceEdit(std::unique_ptr<te::Edit> newEdit);

    /** Registers work that must be cancelled before the Edit is replaced or the session shuts down. */
    void addBackgroundWork(BackgroundWork*);
    void removeBackgroundWork(BackgroundWork*);

    /** Cancels and waits for all registered work and the project export. Message thread only. */
    void cancelAllBackgroundWork();

    /** Syncs Tracktion MIDI input device overlap flags to the active Edit policy. */
    void applyRecordingOverlapPolicyToDevices();
    /** Where a track's old audio is silent while a recording goes over it. */
    te::TimeRange rangeSilentWhileRecording(te::TimeRange recorded) const;
    /** A rehearsal chooses between laps, so each is a take, whatever the project's overlap setting. */
    bool mergesMidiRecordings() const;
    bool isRehearsing() const;

    juce::AudioDeviceManager& getJuceDeviceManager() noexcept;
    const juce::AudioDeviceManager& getJuceDeviceManager() const noexcept;

    /** Enumerates ASIO, WASAPI, and MIDI devices into a human-readable report. */
    juce::String listDevicesReport();

    /** Enumerates all audio/MIDI devices without opening any live audio stream. */
    static juce::String probeDevicesSilently();

    /** Consumes the one-time notice that the saved audio device was unavailable. */
    bool consumeAudioFallbackNotice() noexcept
    {
        return audioFallbackNoticePending.exchange(false, std::memory_order_acq_rel);
    }

    /** Requested versus actual buffer and sample rate from the last device open. */
    juce::String getAudioDeviceReport() const { return audioDeviceReport; }

    /** The visible audio device state against the saved setup. Message thread only. */
    AudioDeviceState getAudioDeviceState() const;
    /** Tries to open the saved audio device setup again. On failure restores the setup that
        was open before and returns false. Message thread only, and only while the transport
        is stopped. */
    bool tryReconnectSavedDevice(juce::String& error);
    /** Checks for a reconnect on the 2-second message-thread poll. */
    void pollAudioDeviceReconnect();
    /** While Audio Settings is open, device changes are the owner's choice and are saved. */
    void setAudioSettingsWindowOpen(bool open) noexcept { audioSettingsWindowOpen = open; }

    /** A one-time message about the audio driver (the move to ASIO, or why it failed); empty
        once taken. Message thread only. */
    juce::String consumeAudioNotice() { return std::exchange(pendingAudioNotice, {}); }

    /** Argument-bearing audio commands used by agents and tests. */
    bool applyAudioCommand(const juce::String& commandId,
                           const juce::StringPairArray& arguments,
                           juce::String* error = nullptr);

    /** Concise single-line hardware status for the Control Bar pill. */
    juce::String getActiveDeviceSummary() const;

    /** Returns true when an ASIO device is currently active. */
    bool isUsingAsio() const noexcept;

    // Transport and session controls
    void togglePlay();
    /** Stop for the UI: a second Stop while stopped returns the playhead to the start. */
    void stop();
    /** With returnToStartWhenStopped false a Stop while already stopped leaves the playhead
        where it is. Agents use this so a repeated stop does not move the playhead. */
    void stop(bool returnToStartWhenStopped);
    void rewindToStart();
    void toggleRecord(int preferredTrackIndex = -1);
    /** True while the transport is recording, or while a manual count-in or punch gate is pending. */
    bool isDiscardableRecordActive() const;
    /** Stops the pass, throws away the take and returns to where the pass started. */
    bool discardRecording();
    /** Discards the active pass and starts a new one on the same track from the same place. */
    bool retryRecording();
    /** False, with nothing changed, while recording: the laps of a take are cut by the cycle it was played to. */
    bool toggleCycle();
    void toggleMetronome();
    void toggleCountIn();
    void setCountInMode(const RecordController::CountInMode& mode);
    RecordController::CountInMode getCountInMode() const;
    void toggleReplaceRecording();
    bool isReplaceRecording() const;
    void setPunchEnabled(bool enabled);
    bool isPunchEnabled() const;
    void toggleLowLatencyMode();
    void panicSilence();

    /** Last reason Record did not start, empty when the last attempt was valid. */
    juce::String getLastRecordStartError() const { return lastRecordStartError; }

    /** Something could not be done, such as a recording that didn't start, or the engine has
        something to say. The window shows it. */
    std::function<void(const juce::String&)> onProblem;

    /** Test hook: the track index the current or last record pass is targeting. */
    int getRecordTargetTrackIndexForTest() const noexcept { return recordTargetTrackIndex; }

    /** Test hook: registerBuiltInPluginTypes calls for this engine during construction. */
    int getBuiltInRegistrationCountAtStartupForTest() const noexcept
    {
        return builtInRegistrationCountAtStartup;
    }

    /** Drives the count-in and punch gates once; tests call this with a seeded playhead. */
    void tickRecordingGatesForTest();

    bool setBpm(double bpm); // false while recording
    void setTimeSignature(int numerator, int denominator);
    /** False while recording: moving the playhead would end the recording. */
    bool setPositionBeats(double beats);
    bool setCycleEnabled(bool enabled); // false while recording
    void setCycleRangeBeats(double startBeat, double endBeat);
    void moveCycleRangeBeats(double deltaBeats);

    bool isPlaying() const;
    bool isRecording() const;
    bool isCycleEnabled() const;
    bool isMetronomeEnabled() const;
    void setMetronomeEmphasiseBars(bool enabled);
    bool isMetronomeEmphasisingBars() const;
    void setMetronomeRecordingOnly(bool enabled);
    bool isMetronomeRecordingOnly() const;
    bool isCountInEnabled() const;
    bool isLowLatencyEnabled() const noexcept { return lowLatencyEnabled.load(std::memory_order_relaxed); }

    /** Audio worker threads for the Tracktion node player. 0 means every CPU, which is the
        default and today's behaviour. The value is read when a playback context is built, so
        a change applies at the next playback start. */
    void setAudioThreadCount(int count);
    /** The requested value, 0 when every CPU is used. */
    int getAudioThreadCountSetting() const noexcept;
    /** The count the engine behaviour reports: every CPU when no override is set. */
    int getAudioThreadCount() const noexcept;

    /** A one-time migration notice for projects saved with Low Latency bypasses. */
    const LowLatencyMigration::Notice& getLegacyLowLatencyNotice() const noexcept { return legacyLowLatencyNotice; }    bool hasLegacyLowLatencyNotice() const noexcept { return legacyLowLatencyNotice.shouldShow(); }
    /** Re-enables every plugin in the migration notice as one undo step and marks the project fixed. */
    bool reEnableLegacyLowLatencyPlugins();
    /** Keeps the current plugin states and remembers that the notice was handled. */
    void dismissLegacyLowLatencyNotice();

    double getBpm() const;
    void getTimeSignature(int& numerator, int& denominator) const;
    juce::String getBarsBeatsTicksString() const;
    /** Playhead position in seconds, for the LCD Time display. */
    double getPositionSeconds() const;

    // Track state helpers (canonical arm/monitor delegated to ProjectController)
    bool isTrackArmed(int trackIndex) const;
    void setTrackArmed(int trackIndex, bool armed);
    bool isTrackMonitoring(int trackIndex) const;
    void setTrackMonitoring(int trackIndex, bool monitoring);
    bool isTrackMuted(int trackIndex) const;
    void setTrackMuted(int trackIndex, bool muted);
    bool isTrackSoloed(int trackIndex) const;
    void setTrackSoloed(int trackIndex, bool soloed);
    float getTrackVolumeNormalized(int trackIndex) const;
    void setTrackVolumeNormalized(int trackIndex, float normalized);
    juce::String getTrackName(int trackIndex) const;

    /** Per-channel lock-free input metering (P1 X1-05 RT-safe design, S1.5). */
    static constexpr int kMaxInputMeterChannels = 32;

    struct InputChannelReading {
        float peakL = 0.0f;
        float peakR = 0.0f;
        bool clipped = false;
        bool stereo = false;
        bool active = false;
    };

    /** Atomically drains per-channel hardware input peaks and clip flags since the last UI tick. */
    void consumeHardwareInputPeaks(std::array<float, kMaxInputMeterChannels>& peaksOut,
                                   std::array<bool, kMaxInputMeterChannels>& clippedOut) const noexcept;

    /** The tuner listens to this hardware input itself, so it works with monitoring off and adds
        nothing to the song. Channel -1 turns it off. */
    void setTunerInput(int inputChannel, bool stereo) noexcept;
    PitchTracker::Reading readTuner() noexcept;

    /** Maps hardware input peaks/clips to a track's input intent when R or I is enabled. */
    InputChannelReading readTrackInputLevel(
        const te::AudioTrack& track,
        const std::array<float, kMaxInputMeterChannels>& peaks,
        const std::array<bool, kMaxInputMeterChannels>& clipped) const noexcept;

    /** Reads the live input level (0.0 .. 1.0+). */
    float consumeInputPeak() const noexcept;

    /** The master bus's peaks, left and right (0.0 .. 1.0+), falling the way a meter falls.
        Message thread. Any number of meters can read them. */
    std::pair<float, float> getMasterPeaks() noexcept;

    /** Reads the live hardware output level (0.0 .. 1.0+). */
    float getOutputPeak() const noexcept;

    /** Returns a recent MIDI activity string (e.g. "C4 · 96") or empty if idle. */
    juce::String getLastMidiActivity() const;

    /** A non-mutating highlight rectangle requested by an external agent. */
    struct UiHighlight {
        bool active = false;
        juce::String trackId;
        double startBeat = 0.0;
        double endBeat = 0.0;
        juce::String label;
        juce::int64 expiresAtMs = 0;
    };

    /** Shows the agent highlight overlay. Never adds an undo step or moves focus. */
    void setUiHighlight(juce::String trackId, double startBeat, double endBeat,
                        juce::String label, int ttlMs);
    void clearUiHighlight();
    const UiHighlight& getUiHighlight() const noexcept { return uiHighlight; }

    /** The UI installs a screenshot provider so agents can capture the window headlessly. */
    using ScreenshotProvider = std::function<bool(const juce::File&, int width, int height, float scale)>;
    void setScreenshotProvider(ScreenshotProvider provider);
    bool hasScreenshotProvider() const noexcept { return screenshotProvider != nullptr; }
    bool captureScreenshot(const juce::File& file, int width, int height, float scale) const;

    //==============================================================================
    // Quick Punch-In pre-capture

    struct QuickPunchCaptureInfo {
        bool enabled = false;
        bool captureActive = false;
        double sampleRate = 48000.0;
        double retainedSeconds = 0.0;
        double captureStartBeat = 0.0;
        double punchInBeat = 0.0;
        juce::int64 capturedSamples = 0;
        int numChannels = 2;
    };

    /** Writes one live input block into the rolling Quick Punch-In ring. */
    void appendQuickPunchInputBlock(const float* const* channels, int numChannels, int numSamples);

    /** Keeps the ring contents as pre-roll when Record punches in mid-playback. */
    void beginQuickPunchCapture(double punchInBeat);

    /** Freezes the retained pre-roll when the punch ends. */
    void endQuickPunchCapture();

    void resetQuickPunchCapture();

    QuickPunchCaptureInfo getQuickPunchCaptureInfo() const;

    /** Prepends the retained pre-punch audio to each wave take recorded in the Quick Punch pass.
        Returns true when at least one take got its pre-roll. */
    bool applyQuickPunchPreRoll();

    /** Starts the same merge off the message thread: the frozen ring and take files are
        snapshotted on the message thread, the seam search and file write run on a worker,
        and the clip replacement is posted back to the message thread. */
    bool applyQuickPunchPreRollAsync();

    /** Finds the ring index where take sample 0 sits, and which ring channel the head matched.
        The ring window holds ring samples from ringWindowStart on, for channels 0 and 1. takeHead
        holds the first samples of the take, mono or stereo. Returns nullopt when the take head is
        silent or nothing in the window matches it. Ties go to the candidate closest to expectedSeam
        and, for a mono take, to channel 0. */
    struct QuickPunchSeamMatch {
        std::int64_t seam = -1;
        int channel = 0;
    };

    static std::optional<QuickPunchSeamMatch> findQuickPunchSeam(const juce::AudioBuffer<float>& ringWindow,
                                                                 std::int64_t ringWindowStart,
                                                                 std::int64_t expectedSeam,
                                                                 const juce::AudioBuffer<float>& takeHead);

    /** Headless hook: adds a clip to the Quick Punch pass, as recordingFinished does for a take. */
    void addQuickPunchPassClipForTest(te::Clip& clip);

    /** Headless hook: pushes one synthetic input block while playback rolls. */
    void pushQuickPunchBlockForTest(int numSamples, float value);

    /** Headless hook: runs the real audio device callback on caller-owned buffers. */
    void simulateAudioCallbackForTest(const float* const* input, int numInputChannels,
                                      float* const* output, int numOutputChannels, int numSamples);

    /** Headless hook: runs the real MIDI input callback for one message. */
    void simulateMidiMessageForTest(const juce::MidiMessage& message);

    /** The Tracktion virtual MIDI input device used only for interactive Musical Typing recording. */
    te::MidiInputDevice* getMusicalTypingMidiDevice();
    /** Sends one Musical Typing message live to the targeted track via injectLiveMidiMessage(),
        keeping retrospective capture, MIDI Learn and activity readout fed, and forwarding to the
        interactive virtual MIDI device only while Musical Typing is open. */
    void sendMusicalTypingMidiMessage(const juce::MidiMessage& message);
    /** Opens or closes Musical Typing routing on `track` (detaches on close and in headless runs). */
    void setMusicalTypingActive(bool active, const te::AudioTrack* track);
    /** Updates the Musical Typing target MIDI/instrument track while preserving current open state. */
    void setMusicalTypingTargetTrack(const te::AudioTrack* track);
    bool isMusicalTypingActive() const noexcept { return musicalTypingWindowOpen; }
    te::EditItemID getMusicalTypingTargetTrackId() const noexcept { return musicalTypingTargetTrackId; }

    /** Storage of the Quick Punch ring, so the self-tests can prove it is never reallocated. */
    struct RingStorageForTest {
        std::array<const float*, 2> channel {};
        std::size_t capacity = 0;
    };
    RingStorageForTest getQuickPunchRingStorageForTest() const;

    /** Headless hook: runs recordingFinished's recorded-clip handling for `clips`. */
    void simulateRecordingFinishedForTest(te::EditItemID targetID,
                                          const juce::ReferenceCountedArray<te::Clip>& recordedClips);

    /** Test hook: true while a background Quick Punch merge or take level read is running. */
    bool isAsyncSessionWorkPendingForTest() const noexcept
    {
        return pendingAsyncJobs != nullptr
               && pendingAsyncJobs->load(std::memory_order_acquire) > 0;
    }

    //==============================================================================
    // Rolling retrospective capture (last 60 seconds, audio and MIDI)

    struct RetrospectiveMidiEvent {
        double seconds = 0.0;
        int pitch = 60;
        int velocity = 100;
        bool noteOn = true;
    };

    /** Feeds one live input block into the rolling capture ring. */
    void appendRetrospectiveAudioBlock(const float* const* channels, int numChannels, int numSamples);
    void appendRetrospectiveMidi(const juce::MidiMessage& message);

    /** Copies the retained audio, newest last. False when there is none. `firstSampleOut` counts
        every input sample since launch, so it still names the same moment at the next copy.
        `notBefore`, counted the same way, asks for less than all of it. */
    bool captureRetrospectiveAudio(juce::AudioBuffer<float>& out, double& sampleRateOut,
                                   std::int64_t* firstSampleOut = nullptr, std::int64_t notBefore = 0);
    /** How many input samples came in since launch. */
    std::int64_t getInputSampleCount() const noexcept { return retrospectiveTotalSamples.load(std::memory_order_acquire); }
    double getInputSampleRate() const noexcept { return retrospectiveSampleRate; }

    /** The user spoke to Auris here, so it is no music. `channel` is a captured one, or -1 for both. */
    void markSpoken(int channel, std::int64_t from, std::int64_t to);
    /** Mutes what was spoken to Auris in a copy that starts at `firstSample`. */
    void muteSpoken(juce::AudioBuffer<float>& heard, std::int64_t firstSample) const;
    /** Which captured channel holds a hardware input: 0, 1, or -1 when it is not captured. */
    int getRetrospectiveChannel(int hardwareChannel) const;
    std::vector<RetrospectiveMidiEvent> captureRetrospectiveMidi(double maxSeconds = 60.0);
    void clearRetrospectiveCapture();

    /** The last stretch of playback, looked at now; none before the first Play. The main window
        looks often, so a jump of the playhead is noticed while it plays. */
    std::optional<PlaybackRoll> getLastRoll();
    /** When an input sample came in, in the same seconds as a roll. Empty without a device. */
    std::optional<double> getInputTime(std::int64_t inputSample) const;
    /** How long the music takes to come out plus the playing to come in. 0 without a device. */
    double getRoundTripSeconds() const;
    /** Everything you played up to here is in the song: a recording took it, or Shift+R kept it
        and that clip is still there. Notes count in the roll's seconds, audio in input samples. */
    double getNotesInSongUntil() const;
    std::int64_t getAudioInSongUntil() const;
    void setKeptNotes(te::EditItemID clipId, double until) { keptNotes = { clipId, until }; }
    void setKeptAudio(te::EditItemID clipId, std::int64_t until) { keptAudio = { clipId, until }; }
    /** Another song: nothing has been played in it yet. */
    void forgetWhatWasPlayed();
    void setRollForTest(std::optional<PlaybackRoll> newRoll);

    /** Headless hooks for the record.captureLastTake checks. */
    void pushRetrospectiveAudioForTest(int numSamples, float value);
    void pushRetrospectiveMidiForTest(int pitch, int velocity, bool noteOn, double secondsAgo);

    //==============================================================================
    // MIDI Learn input FIFO.

    /** One controller or note event as the MIDI callback saw it. */
    struct MidiLearnEvent {
        bool isNote = false;
        int channel = 1;
        int number = 0;
        int value = 0;
    };

    static constexpr std::size_t kMidiLearnQueueCapacity = 4096;

    /** RAII guard that keeps offline renders single-threaded on the render thread, eliminating
        worker-thread spawn/teardown contention during cold-graph offline bounces. */
    class ScopedOfflineRenderGuard final {
    public:
        ScopedOfflineRenderGuard() noexcept;
        ~ScopedOfflineRenderGuard();
        ScopedOfflineRenderGuard(const ScopedOfflineRenderGuard&) = delete;
        ScopedOfflineRenderGuard& operator=(const ScopedOfflineRenderGuard&) = delete;
    };

    /** True when the MIDI callback writes the learn queue. */
    void setMidiLearnCaptureEnabled(bool enabled);
    bool isMidiLearnCaptureEnabled() const noexcept;

    /** Copies at most maxEvents pending events. Message thread only. */
    std::size_t drainMidiLearnEvents(std::vector<MidiLearnEvent>& out, std::size_t maxEvents);

    /** The message-thread consumer of the queue, installed by the MIDI Learn controller. */
    using MidiLearnSink = std::function<void(const MidiLearnEvent&)>;
    void setMidiLearnEventSink(MidiLearnSink sink);

    /** Komites Live: runs before MIDI Learn for every event; true consumes it (message thread). */
    using KnobOverride = std::function<bool(const MidiLearnEvent&)>;
    void setKnobOverride(KnobOverride overrideFn);
    const KnobOverride& getKnobOverride() const noexcept { return knobOverride; }

    /** Test hooks: events written but not drained, and the queue capacity. */
    std::size_t getMidiLearnQueuePendingForTest() const noexcept;
    std::size_t getMidiLearnQueueCapacityForTest() const noexcept;
    /** Runs the real message-thread drain and sink, as the session timer does. */
    int processMidiLearnQueueForTest();

private:
    void configurePreferredHardware();
    void restoreAudioDeviceSetup(const juce::AudioDeviceManager::AudioDeviceSetup& previous,
                                 const juce::String& previousType);
    void attemptSavedAudioDeviceReconnect();
    void bindDefaultHardwareInputs();
    void ensureMusicalTypingMidiDevice();
    void attachMusicalTypingVirtualDevice();
    void detachMusicalTypingVirtualDevice(bool removePersistedDevice);
    bool applyAudioDeviceSnapshot(const AudioDeviceSnapshot& snapshot, juce::String* error);
    void persistAudioDeviceSetup();
    void seedStarterProject();
    void attachMasterLevelClient();
    void detachMasterLevelClient();
    void finishActiveRecording(bool stopPlayback);
    bool recordingHasItsStep = false; // one undo step for all tracks of a recording
    void beginRecordAtPlayhead(bool quickPunch = false);
    void startTransportRecording();
    void refuseToRecord(const juce::String& why);
    /** Lets the engine deal with tracks that were armed just now, before recording starts. */
    void settleArming();
    void cancelRecordGates();
    void timerCallback() override;

    void handleIncomingMidiMessage(juce::MidiInput* source,
                                   const juce::MidiMessage& message) override;

    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    void updateQuickPunchRollingState();
    void growCaptureRings(double sampleRate);
    void thawQuickPunchRing();
    void writeQuickPunchBlock(const float* const* channels, int numChannels, int numSamples);

    struct QuickPunchRingSnapshot {
        std::array<std::vector<float>, 2> ring;
        std::int64_t reserved = 0;
        std::int64_t committed = 0;
        std::int64_t clearedAt = 0;
        std::int64_t preRollEndIndex = 0;
        std::int64_t preRollSamples = 0;
        double ringRate = 48000.0;
    };
    struct QuickPunchTakeSnapshot {
        te::EditItemID clipId;
        juce::File sourceFile;
    };
    struct QuickPunchMergeResult {
        te::EditItemID clipId;
        juce::File sourceFile;
        juce::File mergedFile;
        double preRollSeconds = 0.0;
        bool merged = false;
    };
    bool prepareQuickPunchPreRollSnapshot(QuickPunchRingSnapshot& snapshot,
                                          std::vector<QuickPunchTakeSnapshot>& takes,
                                          std::int64_t& recordPassTime);
    static QuickPunchMergeResult mergeQuickPunchTakeFromSnapshot(
        const QuickPunchRingSnapshot& snapshot, const QuickPunchTakeSnapshot& take);
    bool applyQuickPunchMergeResults(std::vector<QuickPunchMergeResult>& results,
                                     std::int64_t recordPassTime);
    void handleRecordedClips(te::EditItemID targetID,
                             const juce::ReferenceCountedArray<te::Clip>& recordedClips);
    void recordingAboutToStart(te::InputDeviceInstance&, te::EditItemID) override { recordingHasItsStep = false; }
    void recordingAboutToStop(te::InputDeviceInstance&, te::EditItemID) override;
    void recordingFinished(te::InputDeviceInstance& instance,
                           te::EditItemID targetID,
                           const juce::ReferenceCountedArray<te::Clip>& recordedClips) override;
    void playbackContextChanged() override;

    /** Tells the automation controller when playback starts or stops, once per change. */
    void syncAutomationTransport(std::optional<double> stopBeat = {});

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void attachUndoRevisionListener();
    void detachUndoRevisionListener();
    juce::String makeUndoSignature() const;

    bool shutdownPrepared = false;
    std::shared_ptr<std::atomic<bool>> asyncWorkAlive = std::make_shared<std::atomic<bool>>(true);
    std::shared_ptr<std::atomic<int>> pendingAsyncJobs = std::make_shared<std::atomic<int>>(0);
    // Declared before the engine so it outlives the engine behaviour that reads it.
    std::atomic<int> audioThreadsOverride { 0 };
    std::atomic<bool> lowLatencyGraphRemoval { false };
    std::atomic<int> playbackContextRebuilds { 0 };
    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<te::Edit> edit;
    std::unique_ptr<PluginHostManager> pluginHost;
    std::unique_ptr<ProjectController> projectController;
    std::unique_ptr<SessionSafety> sessionSafety;
    // Created after the edit (so they can bind to it) and declared after it, so they are
    // destroyed before it; the controller before the service.
    std::unique_ptr<komites::KomitesEngineService> komitesService;
    std::unique_ptr<komites::KomitesController> komitesController;
    std::unique_ptr<AurisRequests> aurisRequests;
    std::unique_ptr<komites::PartWriter> partWriter;
    std::unique_ptr<PlayAsQueue> playAsQueue;
    std::unique_ptr<RehearsalController> rehearsalController;
    std::unique_ptr<SketchPreviewPlayer> sketchPreviewPlayer;
    std::unique_ptr<SketchController> sketchController;

    juce::ListenerList<Listener> listeners;
    juce::CriticalSection backgroundWorkLock;
    juce::Array<BackgroundWork*> backgroundWork;
    std::atomic<std::uint64_t> stateRevision { 1 };
    std::atomic<std::uint64_t> documentRevision { 1 };
    mutable bool audioDeviceCacheValid = false;
    mutable bool audioDeviceHasSaved = false;
    mutable juce::Time audioDeviceFileModTime;
    mutable AudioDeviceSnapshot cachedAudioDeviceSnapshot;
    void invalidateAudioDeviceCache() const noexcept { audioDeviceCacheValid = false; }
    bool loadSavedAudioDeviceCached(AudioDeviceSnapshot& out) const;

    juce::File headlessTempDirectory;
    juce::File unsavedRecordingsRoot;
    bool hardwareDevicesOpened = false;
    int builtInRegistrationCountAtStartup = 0;
    std::atomic<bool> renderClaim { false };
    bool midiCallbackRegistered = false;
    bool deviceManagerListenerRegistered = false;
    bool wasLoopingOnRecordStart = false;
    bool ingestingRecording = false;
    bool manualCountInActive = false;
    bool manualCountInSavedClickEnabled = false;
    bool manualCountInRestoredClick = false;
    bool punchGateActive = false;
    // The autopunch pass in progress: its range, and whether its takes are trimmed to it on finish.
    bool autopunchPassTrim = false;
    double autopunchPassStartBeat = 0.0;
    double autopunchPassEndBeat = 0.0;
    bool quickPunchInputCallbackAttached = false;
    std::atomic<bool> hostedAudioRunning { false };
    std::atomic<bool> quickPunchRollingArmed { false };
    std::atomic<bool> quickPunchPlaybackActive { false };

    // Quick Punch ring. The audio callback is the only writer; see the ring notes
    // above the capture code. The vectors are never resized on a callback.
    std::array<std::vector<float>, 2> quickPunchRing;
    std::atomic<std::int64_t> quickPunchReservedSamples { 0 };  // published before a block is written
    std::atomic<std::int64_t> quickPunchTotalSamples { 0 };     // published after a block is written
    std::atomic<std::int64_t> quickPunchClearedAt { 0 };        // samples before this are stale
    std::atomic<bool> quickPunchCaptureActive { false };
    std::atomic<bool> quickPunchFrozen { false };               // true while a punch keeps its pre-roll
    std::atomic<std::int64_t> quickPunchSamplesWhileFrozen { 0 };
    // A punch freezes the ring a short time after its punch index, so the take's first
    // samples are in the ring for seam matching. The producer sets quickPunchFrozen itself
    // once the total reaches freezeAt. -1 means no freeze is pending.
    std::atomic<std::int64_t> quickPunchPunchSample { -1 };
    std::atomic<std::int64_t> quickPunchFreezeAtSample { -1 };
    double quickPunchSampleRate = 48000.0;
    double quickPunchRetainedSeconds = 0.0;
    double quickPunchCaptureStartBeat = 0.0;
    double quickPunchPunchInBeat = 0.0;
    juce::int64 quickPunchPreRollEndIndex = 0;
    juce::int64 quickPunchPreRollSamples = 0;
    bool quickPunchPreRollApplied = false;
    bool quickPunchPassArmed = false;
    // Wave clips recorded while the Quick Punch pass is armed, filled by recordingFinished.
    std::vector<te::EditItemID> quickPunchPassClipIds;
    // Start time (ms) of the record pass transaction recordingFinished saw, -1 when none.
    juce::int64 quickPunchRecordPassTime = -1;

    // Rolling 60 second retrospective capture. Audio and MIDI are separate
    // single-producer rings with the same reserved/committed/cleared protocol.
    static constexpr std::size_t kRetrospectiveMidiCapacity = 16384;
    void writeRetrospectiveBlock(const float* const* channels, int numChannels, int numSamples);
    void writeRetrospectiveMidiEvent(const RetrospectiveMidiEvent& event);

    // MIDI Learn FIFO: bounded multi-producer / single-consumer lock-free ring.
    struct MidiLearnSlot {
        std::atomic<std::uint64_t> sequence { 0 };
        MidiLearnEvent event;
    };
    void writeMidiLearnEvent(const juce::MidiMessage& message);
    int processMidiLearnQueue();
    std::unique_ptr<std::array<MidiLearnSlot, kMidiLearnQueueCapacity>> midiLearnQueue;
    std::atomic<bool> midiLearnCaptureEnabled { false };
    alignas(64) std::atomic<std::uint64_t> midiLearnTail { 0 };
    alignas(64) std::atomic<std::uint64_t> midiLearnHead { 0 };
    MidiLearnSink midiLearnSink;
    KnobOverride knobOverride;
    std::array<std::vector<float>, 2> retrospectiveRing;
    std::atomic<std::int64_t> retrospectiveReservedSamples { 0 };
    std::atomic<std::int64_t> retrospectiveTotalSamples { 0 };

    /** The start of the last block on three clocks: the engine's stream, the input samples, and
        how far the wall clock is ahead of the stream. The transport's own position is for the
        eye: it is up to 30 ms old. */
    struct BlockClock {
        double stream = 0.0;
        double wallAhead = 0.0;
        double rate = 0.0; // 0: no device runs
        double blockSeconds = 0.0;
        std::int64_t input = 0;
    };
    crill::seqlock_object<BlockClock> blockClock { BlockClock() };
    void noteBlockClock(int numSamples);
    /** Where the song stands at a moment close to now. */
    std::optional<double> getExactSongPosition(double wallSeconds) const;
    std::atomic<std::int64_t> retrospectiveClearedAt { 0 };
    // Heap allocated so the 16384 slots never sit on a thread stack.
    std::unique_ptr<std::array<RetrospectiveMidiEvent, kRetrospectiveMidiCapacity>> retrospectiveMidi;
    std::atomic<std::uint64_t> retrospectiveMidiReserved { 0 };
    std::atomic<std::uint64_t> retrospectiveMidiTotal { 0 };
    std::atomic<std::uint64_t> retrospectiveMidiClearedAt { 0 };
    double retrospectiveSampleRate = 48000.0;
    double manualCountInTargetBeat = 0.0;
    double manualCountInStartBeat = 0.0;
    int recordTargetTrackIndex = -1;
    te::TimePosition recordReturnTime {};
    juce::String lastRecordStartError;
    juce::String lastEngineMessage;
    juce::AudioDeviceManager::LevelMeter::Ptr inputLevelMeter;
    juce::AudioDeviceManager::LevelMeter::Ptr outputLevelMeter;
    mutable std::array<std::atomic<float>, kMaxInputMeterChannels> inputChannelPeaks {};
    PitchTracker tunerPitch;
    std::atomic<int> tunerChannel { -1 };
    std::atomic<bool> tunerIsStereo { false };
    mutable std::array<std::atomic<bool>, kMaxInputMeterChannels> inputChannelClipped {};
    void recordInputMeterPeaks(const float* const* inputChannelData, int numInputChannels, int numSamples) noexcept;
    /** What came in, before anything is played: the meters, Capture Last Take and Quick Punch. */
    void takeInput(const float* const* inputChannelData, int numInputChannels, int numSamples);

    te::LevelMeasurer::Client masterLevelClient;
    juce::WeakReference<te::LevelMeasurer> attachedMasterLevels;
    std::atomic<float> lastMasterPeakL { 0.0f };
    std::atomic<float> lastMasterPeakR { 0.0f };
    double masterPeaksReadAt = 0.0;

    std::atomic<bool> lowLatencyEnabled { false };
    LowLatencyMigration::Notice legacyLowLatencyNotice;
    juce::String lastUndoSignature;
    // Playback as last reported to the automation controller (Latch holds and Write passes).
    bool automationTransportPlaying = false;

    struct KeptNotes {
        te::EditItemID clipId;
        double until = 0.0;
    };
    struct KeptAudio {
        te::EditItemID clipId;
        std::int64_t until = 0;
    };
    /** Up to where recordings took your notes and your audio. */
    struct Recorded {
        double notesUntil = 0.0;
        std::int64_t audioUntil = 0;
    };
    void noteWhatRecordingTakes(double now);
    std::optional<PlaybackRoll> roll;
    KeptNotes keptNotes;
    KeptAudio keptAudio;
    struct Spoken {
        int channel = -1;
        std::int64_t from = 0, to = 0;
    };
    std::vector<Spoken> spoken;
    Recorded recorded, beforeRecording;
    bool recordingSeen = false;
    juce::String audioDeviceReport;
    juce::String pendingAudioNotice;
    std::atomic<bool> audioFallbackNoticePending { false };
    bool audioReconnectInProgress = false;
    bool audioSettingsWindowOpen = false;
    juce::int64 lastAudioReconnectTryMs = 0;
    static constexpr int kAudioReconnectTries = 3;
    int audioReconnectTriesLeft = 0;
    juce::int64 ignoreDeviceChangesUntilMs = 0;
    UiHighlight uiHighlight;
    ScreenshotProvider screenshotProvider;
    std::atomic<int> lastMidiNote { -1 };
    std::atomic<int> lastMidiVelocity { 0 };
    std::atomic<std::int64_t> lastMidiTimestampMs { 0 };
    bool musicalTypingWindowOpen = false;
    te::EditItemID musicalTypingTargetTrackId;
};

} // namespace kantus
