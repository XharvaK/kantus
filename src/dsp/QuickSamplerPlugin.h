#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Quick Sampler (M2b item 3): one sample, 32 voices, Classic, One Shot
    and Slice modes, loop points and transient slicing.

    Real-time audio safe: applyToBuffer allocates nothing, takes no locks,
    performs no file IO and never logs. The decoded sample and its slice table
    live in an immutable snapshot that is published on the message thread and
    swapped onto the audio thread through an atomic pointer.

    Sample files are decoded on the message thread only. Nothing in the decode
    path touches audio-thread state; the finished snapshot is published in one
    atomic store.
*/
class QuickSamplerPlugin final : public te::Plugin {
public:
    static constexpr int kMaxVoices = 32;
    /** Spare slots that hold a stolen voice while it fades out over 5 ms. They are not counted as sounding
        notes, so polyphony stays at kMaxVoices. */
    static constexpr int kFadeVoices = 8;
    /** Kantus choke: CC 119 with value 127 fades every sounding voice out over 5 ms. KitPadFilterPlugin sends
        it for a sibling pad's choke, and the kit's pad samplers answer it. CC 120 keeps its fast choke. */
    static constexpr int kChokeController = 119;
    static constexpr int kMaxSlices = 64;
    /** 5 minutes at 48 kHz. Quick Sampler is for short samples, not full songs. */
    static constexpr int kMaxSampleFrames = 48000 * 60 * 5;
    /** Same 5 minute ceiling, kept below 2^24 so every sample index is exact in a float parameter. */
    static constexpr int kMaxLoopSamples = 48000 * 60 * 5;

    enum class PlayMode : int {
        classic = 0,
        oneShot = 1,
        slice = 2
    };

    enum class LoopMode : int {
        off = 0,
        forward = 1,
        pingPong = 2
    };

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Quick Sampler"; }
    static juce::ValueTree create();
    static juce::StringArray getPlayModeNames();
    static juce::StringArray getLoopModeNames();

    explicit QuickSamplerPlugin(te::PluginCreationInfo info);
    ~QuickSamplerPlugin() override;

    bool shouldSanitiseOutput() const noexcept override { return false; }

    //==============================================================================
    // Sample loading (message thread only)

    /** Loads a WAV, AIFF, FLAC or MP3 file. Keeps the path when the file is
        missing or cannot be decoded, marks sampleMissing and stays silent. */
    bool loadSampleFile(const juce::File& file);
    void clearSample();

    /** Test-only: waits for any asynchronous constructor sample load to finish publishing. */
    void waitForPendingLoadForTest(int timeoutMs = 5000);

    /** Resolves the stored sample path. Absolute paths are returned as they are; a
        relative path (written by a project bundle save) is resolved against the folder
        of the Edit's file. Returns an empty File when a relative path has no Edit file. */
    static juce::File resolveSamplePath(const te::Edit& edit, const juce::String& stored);

    /** Replaces the stored path text without touching the loaded sample. Bundle saves use
        this to point the stored path at the copy inside <bundle>/Audio. */
    void setStoredSamplePath(const juce::String& storedPath);

    /** Test-only: installs an in-memory sample so tests need no file on disk.
        The buffer is copied, so the caller may release it immediately. */
    void setSampleForTest(const juce::AudioBuffer<float>& buffer,
                          double bufferSampleRate,
                          int rootNote);

    /** Message-thread transient analysis over the loaded sample. Fills the
        slice table and sets the Slice Count parameter. Returns the slice count
        (0 when no sample is loaded, otherwise at least 1). */
    int detectTransients(float thresholdDb = 9.0f, double minGapMs = 35.0);

    //==============================================================================
    // Readouts for the UI and the tests
    bool hasSample() const noexcept;
    bool isSampleMissing() const noexcept;
    juce::String getSamplePath() const;
    juce::String getSampleName() const;
    std::uint32_t getSampleRevision() const noexcept;
    double getLoadedSampleRate() const;
    int getDetectedSliceCount() const;
    int getSliceStartSample(int sliceIndex) const;
    int getActiveSliceCount() const;
    /** Message-thread only. Valid until the next load; do not cache it. */
    const juce::AudioBuffer<float>* getLoadedSampleBuffer() const;

    int getPlayMode() const noexcept;
    void setPlayMode(int mode);
    int getLoopMode() const noexcept;
    void setLoopMode(int mode);
    int getLoopStartSample() const;
    int getLoopEndSample() const;
    int getActiveVoiceCount() const noexcept { return liveVoiceCount.load(std::memory_order_relaxed); }

    //==============================================================================
    // te::Plugin overrides
    juce::String getName() const override;
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getShortName(int suggestedLength) override;
    juce::String getSelectableDescription() override { return getName(); }

    bool isSynth() override { return true; }
    bool takesMidiInput() override { return true; }
    bool producesAudioWhenNoAudioInput() override { return true; }
    bool noTail() override { return false; }
    double getTailLength() const override;
    int getNumOutputChannelsGivenInputs(int numInputChannels) override;
    BusLayout getBusses() const override;

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void midiPanic() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;
    bool hasNameForMidiNoteNumber(int note, int midiChannel, juce::String& name) override;

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

private:
    //==============================================================================
    struct SampleBuffer {
        juce::AudioBuffer<float> audio; // always 2 channels, mono files are duplicated
        double sampleRate = 44100.0;
    };

    struct SampleSnapshot {
        std::uint32_t revision = 0;
        std::shared_ptr<const SampleBuffer> buffer;
        std::array<int, kMaxSlices> sliceStarts {};
        int sliceCount = 0;
    };

    struct Voice {
        bool active = false;
        bool sustainedByPedal = false;
        bool ignoresNoteOff = false; // One Shot and Slice voices play to the end
        bool releasing = false;
        bool looping = false;
        bool pingPong = false;
        bool loopBackward = false;

        int midiNote = 60;
        float velocity = 0.0f;
        double samplePos = 0.0;
        double fadeProgress = 0.0;
        double pitchRatio = 1.0;

        int playStart = 0;
        int playEnd = 0;
        int loopStart = 0;
        int loopEnd = 0;

        float envLevel = 1.0f;
        float releaseCoeff = 0.0f;
        std::uint64_t age = 0;

        /** A spare-slot copy of a stolen voice, or a voice choked by CC 119, scales its output by fadeGain,
            which falls by fadeStep per sample. At zero the voice is deactivated. fadeGain falls linearly over 5 ms
            and the output follows its smoothstep curve (chokeFadeCurve). */
        bool spare = false;
        bool fading = false;
        float fadeGain = 1.0f;
        float fadeStep = 0.0f;
    };

    struct TimedEvent {
        int sampleOffset = 0;
        int messageIndex = 0;
    };

    static constexpr int kMaxEventsPerBlock = 2048;

    //==============================================================================
    void createParameters();
    bool decodeFileToBuffer(const juce::File& file, std::shared_ptr<SampleBuffer>& outBuffer);
    /** storedText, when not empty, is the path text to keep (a relative bundle path); otherwise the absolute path is stored. */
    bool loadSampleInternal(const juce::File& file, const juce::String& savedSlices,
                            const juce::String& storedText = {});
    void startAsyncSampleLoad(const juce::File& file, const juce::String& savedSlices,
                              const juce::String& storedText);
    bool markSampleMissing(const juce::File& file, const juce::String& storedText = {});

    std::shared_ptr<SampleSnapshot> makeSingleSliceSnapshot(std::shared_ptr<SampleBuffer> buffer) const;
    int parseSliceStarts(const juce::String& text,
                         const SampleBuffer& buffer,
                         std::array<int, kMaxSlices>& starts) const;
    juce::String encodeSliceStarts(const SampleSnapshot& snapshot) const;
    void publishSnapshot(std::shared_ptr<SampleSnapshot> snapshot, bool keepSlicesInState = true);
    /** Undo and Redo change the stored path and slices behind the sound that is loaded. This brings
        the sound after them, without writing anything Undo would see. */
    void followState();
    void reclaimRetiredSnapshotsLocked();
    void scheduleRetiredSnapshotReclaim();

    //==============================================================================
    // Audio-thread helpers (no allocation, no locks, no logging)
    void resetVoicesAudioThread() noexcept;
    void releaseAllVoicesAudioThread(bool fastRelease, float releaseCoeff) noexcept;
    void chokeAllVoicesAudioThread() noexcept;
    int allocateVoiceIndex() noexcept;
    /** Frees a slot for a new note. A ringing victim is not cut: it moves to a spare slot and fades out over
        5 ms while the new note takes its slot. Returns an inactive, cleared slot. */
    int claimVoiceSlotAudioThread() noexcept;
    int claimFadeSlotAudioThread() noexcept;
    /** Starts the 5 ms fade of a voice, unless it is already fading. */
    void fadeOutVoiceAudioThread(Voice& voice) noexcept;
    void fadeOutAllVoicesAudioThread() noexcept;
    void deactivateVoice(Voice& voice) noexcept;
    void startVoiceAudioThread(int midiNote,
                               float velocity,
                               const SampleSnapshot* snapshot,
                               int playMode,
                               int loopMode,
                               int rootNote,
                               int loopStartParam,
                               int loopEndParam,
                               int sliceLimit,
                               float releaseCoeff) noexcept;
    void stopNoteAudioThread(int midiNote) noexcept;
    void handleMidiMessageAudioThread(const juce::MidiMessage& msg,
                                      const SampleSnapshot* snapshot,
                                      int playMode,
                                      int loopMode,
                                      int rootNote,
                                      int loopStartParam,
                                      int loopEndParam,
                                      int sliceLimit,
                                      float releaseCoeff) noexcept;
    void renderVoiceSample(Voice& voice,
                           const SampleBuffer& buffer,
                           double sampleRateRatio,
                           float tuneRatio,
                           float gainLinear,
                           float* outL,
                           float* outR) noexcept;

    //==============================================================================
    // Persistent state
    juce::CachedValue<juce::String> samplePathValue;
    juce::CachedValue<juce::String> slicesValue;
    juce::String heldPath; ///< the stored path whose sound is loaded, on its way or missing
    bool followPending = false;
    juce::CachedValue<int> rootNoteValue;
    juce::CachedValue<float> tuneValue;
    juce::CachedValue<float> gainValue;
    juce::CachedValue<int> loopModeValue;
    juce::CachedValue<int> loopStartValue;
    juce::CachedValue<int> loopEndValue;
    juce::CachedValue<float> releaseValue;
    juce::CachedValue<int> sliceCountValue;
    juce::CachedValue<int> playModeValue;

    te::AutomatableParameter::Ptr rootNoteParam;
    te::AutomatableParameter::Ptr tuneParam;
    te::AutomatableParameter::Ptr gainParam;
    te::AutomatableParameter::Ptr loopModeParam;
    te::AutomatableParameter::Ptr loopStartParam;
    te::AutomatableParameter::Ptr loopEndParam;
    te::AutomatableParameter::Ptr releaseParam;
    te::AutomatableParameter::Ptr sliceCountParam;

    //==============================================================================
    // Cross-thread snapshot ownership (message thread locks, audio thread never does)
    std::atomic<const SampleSnapshot*> activeSnapshot { nullptr };
    std::atomic<std::uint32_t> sampleRevision { 0 };
    std::atomic<bool> sampleMissingFlag { false };
    std::atomic<bool> panicRequested { false };
    std::atomic<int> audioInFlight { 0 };
    std::atomic<int> liveVoiceCount { 0 };
    std::atomic<int> playModeAtomic { 0 };

    mutable std::mutex sampleManageMutex;
    std::shared_ptr<SampleSnapshot> ownedSnapshot;
    std::vector<std::shared_ptr<SampleSnapshot>> retiredSnapshots;
    std::shared_ptr<std::atomic<bool>> aliveToken { std::make_shared<std::atomic<bool>>(true) };
    struct AsyncLoadState {
        std::atomic<bool> alive { true };
        std::atomic<std::uint32_t> requestId { 0 };
        std::atomic<bool> loading { false };
        juce::WaitableEvent done { true };
    };
    std::shared_ptr<AsyncLoadState> asyncLoadState { std::make_shared<AsyncLoadState>() };

    //==============================================================================
    // Audio-thread state
    // The first kMaxVoices slots take notes; the rest are the fade spares.
    std::array<Voice, kMaxVoices + kFadeVoices> voices {};
    std::array<TimedEvent, kMaxEventsPerBlock> timedEventQueue {};
    double currentSampleRate = 48000.0;
    int currentFadeSamples = 64;
    std::uint64_t voiceAgeCounter = 0;
    std::uint32_t lastAudioRevision = 0;
    bool sustainPedalDown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuickSamplerPlugin)
};

} // namespace kantus
