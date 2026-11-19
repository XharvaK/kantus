#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
 * Built-in 16-voice polyphonic starter instrument and lightweight SFZ player.
 * Real-time audio safe: zero allocations, zero locks, finite samples, exact silence when idle.
 */
class StarterInstrumentPlugin final : public te::Plugin {
public:
    static constexpr int kMaxVoices = 16;
    static constexpr int kNumBuiltInPresets = 4;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Starter Instrument"; }
    static juce::ValueTree create();

    explicit StarterInstrumentPlugin(te::PluginCreationInfo info);
    ~StarterInstrumentPlugin() override;

    // Built-in musical presets (persisted to ValueTree)
    void setPreset(int presetIndex);
    int getPreset() const noexcept;
    static juce::StringArray getPresetNames();

    // Lightweight SFZ sample loader (off-audio-thread load, lock-free swap onto audio thread)
    bool loadSfzFile(const juce::File& sfzFile);
    /** Decodes an SFZ bank on a background thread, then publishes it on the message
        thread. The callback runs on the message thread with the load result. */
    bool loadSfzFileAsync(const juce::File& sfzFile, std::function<void(bool)> callback = {});
    bool isSfzLoadInProgress() const noexcept { return sfzLoadInProgress.load(std::memory_order_acquire); }
    float getSfzLoadProgress() const noexcept { return sfzLoadProgress.load(std::memory_order_acquire); }
    /** True when the last decode actually ran off the message thread. */
    bool getLastSfzDecodeRanOffMessageThread() const noexcept
    {
        return sfzDecodeOffMessageThread.load(std::memory_order_acquire);
    }
    void clearSfz();
    bool isSfzLoaded() const noexcept;
    juce::File getLoadedSfzFile() const;

    struct SfzLoadStatus {
        bool success = false;
        bool missing = false;
        juce::String error;
        juce::String path;
    };

    /** Result of the last load attempt, including a missing-content flag. */
    SfzLoadStatus getLastSfzLoadStatus() const;
    /** The remembered SFZ path, kept even when the file is missing. */
    juce::String getSfzPath() const;
    bool isSfzMissing() const;

    /** Number of currently active voices (message-thread test and UI readout). */
    int getActiveVoiceCount() const noexcept { return liveVoiceCount.load(std::memory_order_relaxed); }
    /** Region candidates examined for the last SFZ note-on. */
    int getLastNoteOnRegionCandidates() const noexcept { return lastNoteOnCandidates.load(std::memory_order_relaxed); }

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
    double getTailLength() const override { return 1.5; }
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
    enum class VoiceMode : int {
        electricPiano = 0,
        acousticKeys = 1,
        analogPad = 2,
        drumKit = 3,
        sfzSample = 4
    };

    enum class EnvStage : int {
        idle = 0,
        attack,
        decay,
        sustain,
        release
    };

    struct TptSvf {
        float ic1eq = 0.0f;
        float ic2eq = 0.0f;

        void reset() noexcept
        {
            ic1eq = 0.0f;
            ic2eq = 0.0f;
        }

        void process(float input, float cutoffHz, float q, float sr,
                     float& outLow, float& outBand, float& outHigh) noexcept;
    };

    struct SfzRegion {
        int loKey = 0;
        int hiKey = 127;
        int pitchKeycenter = 60;
        int loVel = 0;
        int hiVel = 127;
        float gainLinear = 1.0f;
        float pan = 0.0f;
        float attackSec = 0.004f;
        float releaseSec = 0.25f;
        bool loopContinuous = false;
        bool releaseTrigger = false;
        double sampleRate = 44100.0;
        juce::AudioBuffer<float> audioData;
    };

    struct SfzBank {
        std::uint32_t generation = 0;
        juce::File sourceFile;
        std::vector<SfzRegion> regions;
        std::array<std::vector<int>, 128> keyRegions;
    };

    struct Voice {
        bool active = false;
        bool sustainedByPedal = false;
        bool oneShot = false;
        VoiceMode mode = VoiceMode::electricPiano;
        EnvStage envStage = EnvStage::idle;

        int midiNote = 60;
        int drumType = 0;
        float velocity = 0.0f;
        std::uint64_t age = 0;

        // Oscillator & envelope state
        double phase1 = 0.0;
        double phase2 = 0.0;
        double phase3 = 0.0;
        double phase4 = 0.0;
        double phase5 = 0.0;
        double phase6 = 0.0;
        double samplePos = 0.0;
        double elapsedSeconds = 0.0;

        float envLevel = 0.0f;
        float attackRate = 0.0f;
        float decayCoeff = 0.0f;
        float sustainLevel = 0.0f;
        float releaseCoeff = 0.0f;
        float filterEnv = 1.0f;
        float panLeft = 0.7071f;
        float panRight = 0.7071f;

        std::uint32_t sfzBankGen = 0;
        int sfzRegionIndex = -1;
        std::uint32_t rngState = 0x12345678u;

        TptSvf filterL;
        TptSvf filterR;

        void clear() noexcept;
        float nextNoise() noexcept;
    };

    // Audio-thread helpers (strictly lock-free & allocation-free)
    void resetVoicesAudioThread() noexcept;
    void releaseAllVoicesAudioThread(bool fastRelease) noexcept;
    void handleMidiMessageAudioThread(const juce::MidiMessage& msg,
                                      int preset,
                                      const SfzBank* bank) noexcept;
    void startVoiceAudioThread(int midiNote,
                               float velocity,
                               int preset,
                               const SfzBank* bank) noexcept;
    void stopNoteAudioThread(int midiNote, const SfzBank* bank = nullptr) noexcept;
    void startSfzRegionVoiceAudioThread(int midiNote,
                                        float velocity,
                                        int regionIndex,
                                        const SfzBank* bank) noexcept;
    void startReleaseVoicesAudioThread(int midiNote, const SfzBank* bank) noexcept;
    void markVoiceActive(Voice& voice) noexcept;
    void deactivateVoice(Voice& voice) noexcept;
    int allocateVoiceIndex(int midiNote, VoiceMode mode) noexcept;
    void renderVoiceSample(Voice& voice,
                           const SfzBank* bank,
                           float pitchBendRatio,
                           float modWheelAmount,
                           float vibratoSin,
                           float tremoloLfo,
                           float& outL,
                           float& outR) noexcept;

    // Message-thread SFZ bank lifecycle
    bool decodeSfzBank(const juce::File& sfzFile,
                       std::shared_ptr<SfzBank>& outBank,
                       juce::String& error,
                       std::atomic<float>* progress);
    bool recordSfzFailure(const juce::File& sfzFile, const juce::String& message);
    void publishSfzBank(std::shared_ptr<SfzBank> newBank);
    void reclaimRetiredSfzBanks();

    // Persistent ValueTree state
    juce::CachedValue<int> presetIndexValue;
    juce::CachedValue<juce::String> sfzPathValue;

    // Lock-free cross-thread atomics
    std::atomic<int> activePreset { 0 };
    std::atomic<bool> sfzActive { false };
    std::atomic<const SfzBank*> activeSfzBank { nullptr };
    std::atomic<std::uint32_t> sfzGeneration { 0 };
    std::atomic<int> audioInFlight { 0 };
    std::atomic<bool> panicRequested { false };
    std::atomic<int> liveVoiceCount { 0 };
    std::atomic<int> lastNoteOnCandidates { 0 };
    std::atomic<bool> sfzLoadInProgress { false };
    std::atomic<float> sfzLoadProgress { 0.0f };
    std::atomic<bool> sfzDecodeOffMessageThread { false };
    std::atomic<std::uint32_t> sfzLoadRequestId { 0 };
    std::array<std::uint8_t, 128> lastNoteVelocity {};

    // Message-thread-only SFZ ownership (never locked on audio thread)
    mutable std::mutex sfzManageMutex;
    std::shared_ptr<SfzBank> ownedCurrentBank;
    std::vector<std::shared_ptr<SfzBank>> retiredBanks;
    juce::String lastSfzError;
    bool sfzMissing = false;
    std::thread sfzLoadThread;
    std::shared_ptr<std::atomic<bool>> sfzAliveToken { std::make_shared<std::atomic<bool>>(true) };

    // Audio-thread synthesis state
    std::array<Voice, kMaxVoices> voices {};
    double currentSampleRate = 48000.0;
    std::uint64_t voiceAgeCounter = 0;
    int lastAudioPreset = 0;
    const SfzBank* lastAudioSfzBank = nullptr;
    bool sustainPedalDown = false;
    float pitchBendTarget = 0.0f;
    float pitchBendSmoothed = 0.0f;
    float modWheelTarget = 0.0f;
    float modWheelSmoothed = 0.0f;
    double lfoPhase = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StarterInstrumentPlugin)
};

} // namespace kantus
