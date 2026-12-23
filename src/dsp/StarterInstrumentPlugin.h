#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Velocity tables of one SFZ region, built when the bank is decoded and read on the audio thread.
    `curve` is the amp_velcurve shape (SFZ default: velocity squared) and `fade` the velocity crossfade
    factor (1 when the region is not faded). Both are indexed by MIDI velocity 0 to 127. */
struct SfzVelocityTables {
    std::array<float, 128> curve {};
    std::array<float, 128> fade {};
};

/** The shared default table: velocity squared, no crossfade. */
std::shared_ptr<const SfzVelocityTables> sfzDefaultVelocityTables();

/**
 * Built-in 64-voice polyphonic starter instrument and lightweight SFZ player.
 * Real-time audio safe: zero allocations, zero locks, finite samples, exact silence when idle.
 */
class StarterInstrumentPlugin final : public te::Plugin {
public:
    static constexpr int kMaxVoices = 64;
    /** Spare slots that hold a stolen or choked voice while it fades out. They are not counted as
        sounding notes, so polyphony stays at kMaxVoices. */
    static constexpr int kFadeVoices = 8;
    /** Events one block can hold. Past this, note-offs are still applied, never dropped (dsp-spec 4). */
    static constexpr int kMaxBlockEvents = 4096;
    /** Kantus choke: CC 119 with value 127 fades every sounding voice out over 5 ms. The MIDI spec leaves
        controller 119 undefined. KitPadFilterPlugin sends it for a sibling pad's choke; CC 120 and All
        Sound Off stay hard clears. */
    static constexpr int kChokeController = 119;
    static constexpr int kNumBuiltInPresets = 14;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Starter Instrument"; }
    static juce::ValueTree create();

    explicit StarterInstrumentPlugin(te::PluginCreationInfo info);
    ~StarterInstrumentPlugin() override;

    bool shouldSanitiseOutput() const noexcept override { return false; }

    // Built-in musical presets (persisted to ValueTree)
    void setPreset(int presetIndex);
    int getPreset() const noexcept;
    static juce::StringArray getPresetNames();

    /** Test hook for dsp-spec T6: voices started while it is on play their oscillator core alone, with the
        envelope held at 1, the voice filters passed through and the noise silent. Off in normal use. */
    void setOscillatorCoreTest(bool on) noexcept { oscillatorCoreTest.store(on, std::memory_order_relaxed); }

    // Lightweight SFZ sample loader (off-audio-thread load, lock-free swap onto audio thread)
    bool loadSfzFile(const juce::File& sfzFile);
    /** Decodes an SFZ bank on a background thread, then publishes it on the message
        thread. The callback runs on the message thread with the load result. */
    bool loadSfzFileAsync(const juce::File& sfzFile, std::function<void(bool)> callback = {});

    // Native SoundFont 2 loader. presetIndex indexes readSf2PresetNames().
    /** Reads the preset list without decoding samples (cheap enough for a picker). */
    static juce::StringArray readSf2PresetNames(const juce::File& sf2File,
                                               juce::String* error = nullptr);
    /** Preset index (for loadSf2File) of the first preset with this bank and program, or -1. */
    static int findSf2Preset(const juce::File& sf2File, int bank, int program);
    /** True when the SFZ has at least one region whose sample file exists. A bank of only generator
        regions (`sample=*sine`) or of missing samples has nothing to play, so the loaders refuse it. */
    static bool sfzFileHasSampleRegions(const juce::File& sfzFile);

    /** The key layout of an SFZ bank, read from its file and cached per file version (N6d). A player
        uses it off the audio thread to write only notes the bank can sound. `sampleKeys` holds every key
        covered by a sounding sample region, `swLow`/`swHigh` the keyswitch range (-1 when absent), and
        `noteOffset` the bank's own `<control>` note_offset + 12 * octave_offset. */
    struct SfzKeyLayout {
        bool valid = false;
        int lowKey = -1;
        int highKey = -1;
        std::array<bool, 128> sampleKeys {};
        int swLow = -1;
        int swHigh = -1;
        int noteOffset = 0;

        /** True when the bank sounds a note on this key, the key it sees after both offsets: a sample key
            that is not a keyswitch. */
        bool soundsAt(int key) const noexcept
        {
            if (key < 0 || key > 127 || !sampleKeys[static_cast<std::size_t>(key)])
                return false;
            return !(swLow >= 0 && key >= swLow && key <= swHigh);
        }
    };
    static SfzKeyLayout sfzFileKeyLayout(const juce::File& sfzFile);

    /** Semitones added to every incoming note of a loaded SFZ bank, on top of the bank's own
        `<control>` offset (N6d, kpatch `instrument.preferred.noteOffset`). Saved with the plugin state. */
    void setSfzNoteOffset(int semitones);
    int getSfzNoteOffset() const noexcept;

    /** The patch level of a loaded SFZ or SF2 bank in dB (kpatch `instrument.preferred.gainDb`), applied to
        every note as it starts, so a change never steps a sounding note. 0 dB by default: the
        instrument plays a 0 dBFS sample at 0 dBFS (spec section 2). Saved with the plugin state. */
    void setSfzGainDb(float gainDb);
    float getSfzGainDb() const noexcept;

    bool loadSf2File(const juce::File& sf2File, int presetIndex = 0);
    /** Decodes one SF2 preset on a background thread and publishes it on the
        message thread; the callback runs there with the load result. */
    bool loadSf2FileAsync(const juce::File& sf2File, int presetIndex,
                          std::function<void(bool)> callback = {});
    bool isSf2Loaded() const noexcept;
    /** The SF2 file and preset this plays, or will once it is read. The index is -1 for anything else. */
    std::pair<juce::File, int> getChosenSf2Preset() const;
    int getLoadedSf2Preset() const;
    juce::String getLoadedSf2PresetName() const;
    bool isSfzLoadInProgress() const noexcept { return sfzLoadInProgress.load(std::memory_order_acquire); }
    /** True while the loader thread decodes a bank or its publish is still queued.
        This is the value the track state exposes as bankLoading. */
    bool isBankLoading() const noexcept { return sfzLoadInProgress.load(std::memory_order_acquire); }
    /** Waits for a sound that is loading and puts it to use at once, for a render that starts on the
        message thread. The load's own end does the same again, with the same sound. */
    void finishLoading(int timeoutMs);
    juce::String getPendingBankDisplayName() const;
    float getSfzLoadProgress() const noexcept { return sfzAsyncState->progress.load(std::memory_order_acquire); }
    /** True when the last decode actually ran off the message thread. */
    bool getLastSfzDecodeRanOffMessageThread() const noexcept
    {
        return sfzAsyncState->decodeOffMessageThread.load(std::memory_order_acquire);
    }
    void clearSfz();
    bool isSfzLoaded() const noexcept;
    juce::File getLoadedSfzFile() const;

    /** Test hooks: decoded bank sharing, process cache size and real decode count. */
    int getLoadedBankUseCountForTest() const;
    static std::size_t getBankCacheSizeForTest();
    static void clearBankCacheForTest();
    static std::uint64_t getBankDecodeCountForTest();
    /** Test hooks: how many SFZ sample-region checks ran and whether the last one ran on the message thread. */
    static std::uint64_t getSfzHasSamplesScanCountForTest();
    static bool wasLastSfzHasSamplesScanOnMessageThreadForTest();
    static void resetSfzHasSamplesScanRecordForTest();
    /** W1-FIX2 test hook: the loader thread waits this many milliseconds before it decodes, so a
        test can destroy the plugin while a load is still in flight. Zero, the default, adds no wait. */
    static void setLoadDelayForTest(int milliseconds);
    /** Test hooks: decoded 16-bit SFZ storage, its bank byte count and the region's stored format. */
    static void setForceFloatSfzSamplesForTest(bool force);
    std::size_t getLoadedBankBytesForTest() const;
    bool isLoadedRegionPcm16ForTest(int regionIndex) const;
    /** True when the region's 16-bit samples carry a scale for each block. */
    bool isLoadedRegionScaledForTest(int regionIndex) const;

    struct SfzLoadStatus {
        bool success = false;
        bool missing = false;
        juce::String error;
        juce::String path;
    };

    /** Result of the last load attempt, including a missing-content flag. */
    SfzLoadStatus getLastSfzLoadStatus() const;
    /** Error text of the last failed bank load, empty after a successful load. */
    juce::String getLastSfzError() const;
    /** The remembered SFZ path, kept even when the file is missing. */
    juce::String getSfzPath() const;
    bool isSfzMissing() const;

    /** Number of currently active voices (message-thread test and UI readout). */
    int getActiveVoiceCount() const noexcept { return liveVoiceCount.load(std::memory_order_relaxed); }
    /** Region candidates examined for the last SFZ note-on. */
    int getLastNoteOnRegionCandidates() const noexcept { return lastNoteOnCandidates.load(std::memory_order_relaxed); }

    /** Alchemy-inspired Perform / Shape controls & lock-free UI audition queue. */
    struct TransformCell {
        const char* name = "";
        float cutoffOctaves = 0.0f;
        float resonanceDelta = 0.0f;
        float brightnessDelta = 0.0f;
        float driveDelta = 0.0f;
        float widthDelta = 0.0f;
        float lfoDepthDelta = 0.0f;
        float layerBMixDelta = 0.0f;
        float spaceMixDelta = 0.0f;
    };

    static juce::StringArray getFilterTypeNames();
    static juce::StringArray getLfoTargetNames();
    static juce::StringArray getLayerBModeNames();
    static const std::array<TransformCell, 8>& getTransformCells() noexcept;

    void setTransformPad(float x, float y);
    void resetSynthControls();
    void triggerAuditionNote(int midiNote, float velocity, bool noteOn) noexcept;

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
    /** The built-in kit, or a loaded bank from a folder of drums. Its notes have the names of drums. */
    bool isDrumKit() const;

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

private:
    enum class VoiceMode : int {
        electricPiano = 0,
        acousticKeys = 1,
        analogPad = 2,
        drumKit = 3,
        electricBass = 4,   // built-in preset 4; the value matches the preset index
        wurliReed = 5,
        drawbarOrgan = 6,
        funkyClav = 7,
        polySawPad = 8,
        junoBrass = 9,
        subSynthBass = 10,
        pluckedNylon = 11,
        ensembleStrings = 12,
        brassSection = 13,
        sfzSample = 14      // runtime only, never saved
    };

    /** A `locc`/`hicc` region gate: the region plays only while CC `cc` is in [lo, hi]. */
    struct CcGate {
        int cc = 0;
        int lo = 0;
        int hi = 127;
    };

    /** A `volume_oncc` (dB), `pan_oncc` (percent), or `amplitude_oncc` modulation. */
    struct CcMod {
        int cc = 0;
        float amount = 0.0f;
        int curve = 0; // SFZ *_curvecc number: 0 linear, 1 bipolar, 2 inverted, 3 inverted bipolar, 4 x*x, 5 sqrt, 6 1 - sqrt(1 - x)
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
        bool bypass = false; ///< the T6 core test: low = input, band = high = 0

        void reset() noexcept
        {
            ic1eq = 0.0f;
            ic2eq = 0.0f;
            coefficientsValid = false;
        }

        void process(float input, float cutoffHz, float q, float sr,
                     float& outLow, float& outBand, float& outHigh) noexcept;

        static void processStereo(TptSvf& left, TptSvf& right,
                                  float inL, float inR, float cutoffHz, float q, float sr,
                                  float& outLowL, float& outBandL, float& outHighL,
                                  float& outLowR, float& outBandR, float& outHighR) noexcept;

    private:
        // The coefficients depend only on the cutoff, the q and the sample rate, so
        // they are recomputed only when one of those changes bit for bit. A voice
        // filter with a static cutoff then costs no tan at all.
        float cachedCutoff = 0.0f;
        float cachedQ = 0.0f;
        float cachedSr = 0.0f;
        float cachedK = 0.0f;
        float cachedA1 = 0.0f;
        float cachedA2 = 0.0f;
        float cachedA3 = 0.0f;
        bool coefficientsValid = false;
    };

    /** A sample held as 16-bit integers: exactly, when its file has up to 16 bits, or with one scale
        for each short block when it has more. The rounding of a scaled block stays 96 dB below the
        loudest moment of those 64 frames, and a 24-bit piano takes 1.3 GB instead of 2.5.
        Channel c starts at c * numFrames, its scales at c * blocksPerChannel(). */
    struct SfzPcm16 {
        static constexpr int kBlockShift = 6;
        int numChannels = 0;
        int numFrames = 0;
        std::vector<std::int16_t> samples;
        std::vector<float> scales; ///< empty for an exact 16-bit sample

        static int blocksFor(int frames) noexcept { return (frames + (1 << kBlockShift) - 1) >> kBlockShift; }
        int blocksPerChannel() const noexcept { return blocksFor(numFrames); }
    };

    static std::shared_ptr<const SfzPcm16> packScaled(const juce::AudioBuffer<float>& audio);

    /** Uniform read access to a region's sample data, either float or packed 16-bit.
        Pointers stay valid for the life of the bank; the audio thread only reads them. */
    struct SfzSampleView {
        const float* f[2] {};
        const std::int16_t* s[2] {};
        const float* scale[2] {}; ///< one for each block of a scaled sample, else null
        int frames = 0;
        int channels = 0;
        bool pcm16 = false;

        float at(int ch, int i) const noexcept
        {
            if (! pcm16)
                return f[ch][i];
            return static_cast<float>(s[ch][i])
                   * (scale[ch] != nullptr ? scale[ch][i >> SfzPcm16::kBlockShift] : 1.0f / 32768.0f);
        }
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
        float decaySec = 0.0f;
        float sustainGain = 1.0f;
        float releaseSec = 0.25f;
        float ampVeltrack = 100.0f;
        bool loopContinuous = false;
        bool releaseTrigger = false;
        bool rtDead = false;
        /** Inclusive loop frames inside audioData; loopEndFrame <= loopStartFrame
            means "whole sample", which keeps old SFZ behaviour. */
        int loopStartFrame = 0;
        int loopEndFrame = -1;
        float tuneCents = 0.0f;
        double sampleRate = 44100.0;
        /** K2 SFZ opcodes: ampeg_delay and ampeg_hold (seconds), offset (sample frames into the
            sample), a per-voice filter (fil_type 1 low pass, 2 high pass, 3 band pass; cutoff Hz,
            resonance dB, fil_veltrack cents at full velocity) and note_polyphony (0 = no limit). */
        float delaySec = 0.0f;
        float holdSec = 0.0f;
        int offsetFrames = 0;
        int filterType = 0;
        float cutoffHz = 0.0f;
        float resonanceDb = 0.0f;
        float filVeltrackCents = 0.0f;
        int notePolyphony = 0;
        /** SFZ exclusive groups: `group` is this region's group, `offBy` the group it fades. */
        int group = 0;
        int offBy = 0;
        /** Fade time when this voice is turned off by an `off_by` group (off_mode fast or normal). */
        float offFadeSec = 0.005f;
        /** `lorand` / `hirand` range checked against one random draw per note on. */
        float loRand = 0.0f;
        float hiRand = 1.0f;
        /** `seq_length` / `seq_position` round robin. A length of 1 means no sequence. */
        int seqLength = 1;
        int seqPosition = 1;
        /** `sw_last` keyswitch note this region needs, or -1 for any. */
        int swLast = -1;
        /** `loop_mode=one_shot`: ignores note off, released only by choke or steal. */
        bool oneShot = false;
        std::vector<CcGate> ccGates;
        std::vector<CcMod> ccVolume;
        std::vector<CcMod> ccPan;
        std::vector<CcMod> ccAmplitude;
        std::vector<CcMod> ccVeltrack;
        std::vector<CcMod> ccRelease;
        /** K2: `tune_onccN` (cents), fixed at note on like the other CC modulations. */
        std::vector<CcMod> ccTune;
        /** `cutoff_onccN` / `cutoff_ccN` (cents per full CC), applied to the region filter at note on. */
        std::vector<CcMod> ccCutoff;
        /** Velocity curve and crossfade tables. SF2 zones and SFZ regions without velocity opcodes share
            the default table, so their velocity response is the SFZ default (squared). */
        std::shared_ptr<const SfzVelocityTables> velTables = sfzDefaultVelocityTables();
        /** SF2 zones and float SFZ samples share one decoded buffer per sample. */
        std::shared_ptr<const juce::AudioBuffer<float>> sharedAudioData;
        /** SFZ regions over a 16-bit integer PCM file share the packed copy instead of a float buffer. */
        std::shared_ptr<const SfzPcm16> sharedPcm16;
        juce::AudioBuffer<float> audioData;
    };

    static SfzSampleView viewOf(const SfzRegion& region) noexcept;

    struct SfzBank {
        enum class Kind { sfz, sf2 };

        Kind kind = Kind::sfz;
        int sf2PresetIndex = -1;
        juce::String presetName;
        juce::File sourceFile;
        std::vector<SfzRegion> regions;
        std::array<std::vector<int>, 128> keyRegions;
        /** `set_ccN` initial controller values, copied to the instance when the bank is switched in. */
        std::array<std::uint8_t, 128> ccDefaults {};
        /** Seed of the per-instance random draw for `lorand` / `hirand`, reset at each bank switch. */
        std::uint32_t randomSeed = 0x2545F491u;
        /** Keyswitch key range (`sw_lokey` / `sw_hikey`); -1 when the bank has no keyswitches. */
        int swLow = -1;
        int swHigh = -1;
        /** `sw_default`: the keyswitch active when the bank is loaded, or -1. */
        int swDefault = -1;
        /** The `<control>` note_offset + 12 * octave_offset, added to every incoming note (N6d). */
        int controlNoteOffset = 0;
        /** K2: `bend_up` of the bank in semitones, applied when the bank is switched in; 0 keeps 2. */
        float bendRangeSemitones = 0.0f;
    };

    struct Voice {
        bool active = false;
        bool coreTest = false; ///< started under setOscillatorCoreTest
        bool sustainedByPedal = false;
        bool oneShot = false;
        VoiceMode mode = VoiceMode::electricPiano;
        EnvStage envStage = EnvStage::idle;

        int midiNote = 60;
        int drumType = 0;
        float velocity = 0.0f;
        std::uint64_t age = 0;

        /** A voice in a spare slot (`spare`) or one that is choked or stolen (`fading`) scales its output by
            fadeGain, which falls by fadeStep per sample to zero, and then it is deactivated. fadeGain falls
            linearly over 5 ms and the output follows its smoothstep curve (chokeFadeCurve). A spare is not counted in the active-voice count. */
        bool spare = false;
        bool fading = false;
        float fadeGain = 1.0f;
        float fadeStep = 0.0f;

        // Oscillator & envelope state
        double phase1 = 0.0;
        double phase2 = 0.0;
        double phase3 = 0.0;
        double phase4 = 0.0;
        double phase5 = 0.0;
        double phase6 = 0.0;
        double phaseB = 0.0;
        double samplePos = 0.0;
        bool sampleLooped = false; ///< the read head came back to the loop start, so the loop end is before it
        double elapsedSeconds = 0.0;

        /** midiNoteToHz(midiNote), fixed at note on so the sample loop never calls pow. */
        double baseHz = 440.0;
        /** midiNoteToHz(midiNote + layerBOctave * 12) for the octave that built it. A
            sentinel that matches no octave forces the first render to build it, so the
            default octave 0 never plays the fallback (plan 22 item 2H-B02). */
        double baseHzB = 440.0;
        int baseHzBOctave = std::numeric_limits<int>::min();
        /** (region.sampleRate * invSr) * pow(2, semitoneShift / 12), fixed at note on. */
        double sfzRateBase = 1.0;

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
        /** K2: SFZ envelope delay and hold left, in samples, and the voice's filter. */
        int envDelaySamples = 0;
        int envHoldSamples = 0;
        int sfzFilterType = 0;
        float sfzCutoffHz = 0.0f;
        float sfzFilterQ = 0.707f;
        /** Region gain (dB from volume and volume_oncc, linear) fixed at note on. */
        float sfzGain = 1.0f;
        std::uint32_t rngState = 0x12345678u;
        /** ADAA1 tanh history for the Wurlitzer and kick saturators. */
        double satPrevInput = 0.0;
        double satPrevF = 0.0;
        bool satValid = false;

        TptSvf filterL;
        TptSvf filterR;

        void clear() noexcept;
        float nextNoise() noexcept;
    };

    // Audio-thread helpers (strictly lock-free & allocation-free)

    /** Parameter values that are constant for a whole block.

        Every automatable parameter is read once per block in applyToBuffer and passed
        down here. Tracktion updates the parameter value at block boundaries, so a
        per-sample read returns what a per-block read returned. The exception is the layer B
        mix, which is smoothed per sample (dsp-spec 3) and rewritten before each sample. */
    struct BlockParams {
        int layerBMode = 0;
        int layerBOctave = 0;
        float layerBMix = 0.0f;
    };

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
    /** Records a note-on velocity under the incoming key and, for a loaded SFZ/SF2 bank, under
        the sounding key too, so the stop and release-trigger paths read it with note offsets. */
    void recordNoteVelocityAudioThread(int midiNote, float velocity, const SfzBank* bank) noexcept;
    void startSfzNoteAudioThread(int midiNote, float velocity, const SfzBank* bank) noexcept;
    /** The key an incoming note plays on this bank after the bank's and the plugin's offsets, or -1
        when it falls outside 0 to 127 (N6d). Reads only the bank and an atomic. */
    int sfzSoundingNoteAudioThread(int incomingNote, const SfzBank& bank) const noexcept;
    /** maxAge: only voices started at or before this age count toward note_polyphony, so the other
        layers of the same note on sparing each other (dsp-spec 4). */
    void startSfzRegionVoiceAudioThread(int midiNote,
                                        float velocity,
                                        int regionIndex,
                                        const SfzBank* bank,
                                        std::uint64_t maxAge) noexcept;
    void fadeOutAllVoicesAudioThread() noexcept;
    void chokeSfzGroupAudioThread(int group, std::uint64_t maxAge, const SfzBank* bank) noexcept;
    void startElectricBassVoiceAudioThread(int midiNote, float velocity) noexcept;
    float nextRandomUnitAudioThread() noexcept;
    void startReleaseVoicesAudioThread(int midiNote, const SfzBank* bank) noexcept;
    void markVoiceActive(Voice& voice) noexcept;
    void deactivateVoice(Voice& voice) noexcept;
    int allocateVoiceIndex() noexcept;
    /** Frees a slot for a new note. A ringing victim is not cut: it moves to a spare slot and fades out
        over 5 ms while the new note takes its slot (dsp-spec 4). Returns an inactive, cleared slot. */
    int claimVoiceSlotAudioThread() noexcept;
    int claimFadeSlotAudioThread() noexcept;
    /** Starts the 5 ms fade of a voice, unless it is already fading. */
    /** Fades a voice out linearly over fadeSec (at least 5 ms, dsp-spec 4), then frees it. */
    void fadeOutVoiceAudioThread(Voice& voice, double fadeSec = 0.005) noexcept;
    void renderVoiceSample(Voice& voice,
                           const SfzBank* bank,
                           std::uint32_t bankGeneration,
                           const BlockParams& params,
                           float pitchBendRatio,
                           float modWheelAmount,
                           float vibratoSin,
                           float tremoloLfo,
                           float& outL,
                           float& outR) noexcept;

    // Message-thread sample-bank lifecycle
    bool decodeSfzBank(const juce::File& sfzFile,
                       std::shared_ptr<SfzBank>& outBank,
                       juce::String& error,
                       std::atomic<float>* progress,
                       const std::function<bool()>& shouldCancel = {});
    bool decodeSf2Bank(const juce::File& sf2File,
                       int presetIndex,
                       std::shared_ptr<SfzBank>& outBank,
                       juce::String& error,
                       std::atomic<float>* progress,
                       const std::function<bool()>& shouldCancel = {});
    /** Decoded sample bytes owned by `bank`, counting each shared sample buffer once. */
    static std::size_t estimateBankBytes(const SfzBank& bank);
    bool loadBankSync(const juce::File& file, bool isSf2, int presetIndex);
    bool startAsyncBankLoad(const juce::File& file, bool isSf2, int presetIndex,
                            std::function<void(bool)> callback);
    bool recordBankFailure(const juce::File& file, bool isSf2, int presetIndex,
                           const juce::String& message);
    void publishBankFromCache(const juce::File& file, bool isSf2,
                              std::shared_ptr<const SfzBank> bank);
    void publishSfzBank(std::shared_ptr<SfzBank> newBank);
    void reclaimRetiredSfzBanks();
    void scheduleRetiredBankReclaim();

    // Persistent ValueTree state
    juce::CachedValue<int> presetIndexValue;
    juce::CachedValue<juce::String> sfzPathValue;
    juce::CachedValue<int> sfzNoteOffsetValue;
    juce::CachedValue<float> sfzGainDbValue;

    // Lock-free cross-thread atomics
    std::atomic<int> activePreset { 0 };
    std::atomic<bool> sfzActive { false };
    std::atomic<bool> oscillatorCoreTest { false };
    std::atomic<const SfzBank*> activeSfzBank { nullptr };
    std::atomic<std::uint32_t> sfzGeneration { 0 };
    /** Per-instance publication generation. Banks can be shared through the cache,
        so the bank object cannot carry a generation that another instance bumps. */
    std::atomic<std::uint32_t> publishedBankGeneration { 0 };
    std::atomic<int> audioInFlight { 0 };
    std::atomic<bool> panicRequested { false };
    std::atomic<int> liveVoiceCount { 0 };
    std::atomic<int> lastNoteOnCandidates { 0 };
    std::atomic<bool> sfzLoadInProgress { false };
    /** Shared state for detached async decode workers (`D-10`): workers touch only this block,
        never `this`, so destroying or superseding never joins on the message thread. */
    struct SfzAsyncState {
        std::atomic<bool> alive { true };
        std::atomic<std::uint32_t> requestId { 0 };
        std::atomic<float> progress { 0.0f };
        std::atomic<bool> decodeOffMessageThread { false };
    };
    std::shared_ptr<SfzAsyncState> sfzAsyncState { std::make_shared<SfzAsyncState>() };
    /** Plugin-level SFZ note offset (N6d), mirrored from sfzNoteOffsetValue for the audio thread. */
    std::atomic<int> sfzNoteOffsetSemitones { 0 };
    /** Linear form of sfzGainDbValue for the audio thread. */
    std::atomic<float> sfzGainLinear { 1.0f };
    std::array<std::uint8_t, 128> lastNoteVelocity {};

    // Message-thread-only SFZ ownership (never locked on audio thread)
    mutable std::mutex sfzManageMutex;
    std::shared_ptr<SfzBank> ownedCurrentBank;
    std::vector<std::shared_ptr<SfzBank>> retiredBanks;
    juce::String lastSfzError;
    juce::String pendingBankDisplayName;
    bool sfzMissing = false;

    // Audio-thread synthesis state. The first kMaxVoices slots take notes; the rest are the fade spares.
    std::array<Voice, kMaxVoices + kFadeVoices> voices {};
    double currentSampleRate = 48000.0;
    /** 1 / currentSampleRate, so the sample loop never divides. Set in initialise,
        which also clears every voice, so no cached voice value survives a rate change. */
    double invSampleRate = 1.0 / 48000.0;
    std::uint64_t voiceAgeCounter = 0;
    int lastAudioPreset = 0;
    const SfzBank* lastAudioSfzBank = nullptr;
    /** Current value of every controller (CC0..127), initialised from `set_ccN` on bank switch. */
    std::array<std::uint8_t, 128> ccState {};
    /** Per key round robin counter, advanced once per note on that has a `seq_length` region. */
    std::array<std::uint32_t, 128> roundRobinCounter {};
    std::uint32_t randomState = 0x2545F491u;
    int activeKeyswitch = -1;
    bool sustainPedalDown = false;
    float pitchBendTarget = 0.0f;
    float pitchBendSmoothed = 0.0f;
    float pitchBendRangeSemitones = 2.0f;
    /** K2: the active bank's bend_up range, or 2; a voice reset returns to it, not to 2. */
    float bankBendRangeSemitones = 2.0f;
    int rpnMsb = 127;
    int rpnLsb = 127;

    // Per-sample smoothing of the block parameters (dsp-spec 3). Each has one smoothing stage. The
    // values snap to their targets on prepare, on reset and while the instrument is silent.
    double smoothCutoffOct = 0.0;   // filter cutoff in octaves (log2 of Hz), 20 ms
    float smoothResonance = 0.0f;   // 20 ms
    float smoothDrive = 0.0f;       // 10 ms
    float smoothWidth = 1.0f;       // 10 ms
    float smoothLfoDepth = 0.0f;    // 10 ms
    float smoothLayerBMix = 0.0f;   // 10 ms
    float smoothSpaceMix = 0.0f;    // 10 ms
    bool smoothersNeedSnap = true;

    // Gate crossfades (dsp-spec 3): 0 is stage off, 1 is stage on, moved linearly over 10 ms. A gated
    // stage that is off passes the dry signal through exactly.
    float driveGateMix = 0.0f;
    float filterGateMix = 0.0f;

    // Drive stage state, per channel: the ADAA1 previous input and the DC blocker (dsp-spec 2).
    double drivePrevInL = 0.0;
    double drivePrevInR = 0.0;
    double drivePrevFL = 0.0;
    double drivePrevFR = 0.0;
    double drivePrevFGain = -1.0;
    double driveDcInL = 0.0;
    double driveDcOutL = 0.0;
    double driveDcInR = 0.0;
    double driveDcOutR = 0.0;
    double driveDcCoeff = 0.0; // exp(-2 pi 7 / fs)
    double cutoffAlpha = 0.0;
    float alpha20 = 0.0f;
    float alpha10 = 0.0f;
    float gateStep = 0.0f;
    float smoothAlpha = 0.0f;

    /** One MIDI event of the current block, with its sample position. */
    struct BlockEvent {
        int sampleOffset = 0;
        int msgIndex = 0;
    };
    std::array<BlockEvent, kMaxBlockEvents> blockEvents {};

    float modWheelTarget = 0.0f;
    float modWheelSmoothed = 0.0f;
    float expressionTarget = 1.0f;
    float expressionSmoothed = 1.0f;
    float cc74Target = 0.0f;
    float cc74Smoothed = 0.0f;
    double lfoPhase = 0.0;

    // Alchemy-inspired synthesis & modulation parameters (all neutral at defaults)
    te::AutomatableParameter::Ptr cutoffParam;
    te::AutomatableParameter::Ptr resonanceParam;
    te::AutomatableParameter::Ptr filterTypeParam;
    te::AutomatableParameter::Ptr filterEnvParam;
    te::AutomatableParameter::Ptr brightnessParam;
    te::AutomatableParameter::Ptr driveParam;
    te::AutomatableParameter::Ptr widthParam;
    te::AutomatableParameter::Ptr lfoRateParam;
    te::AutomatableParameter::Ptr lfoDepthParam;
    te::AutomatableParameter::Ptr lfoTargetParam;
    te::AutomatableParameter::Ptr envAttackParam;
    te::AutomatableParameter::Ptr envDecayParam;
    te::AutomatableParameter::Ptr envSustainParam;
    te::AutomatableParameter::Ptr envReleaseParam;
    te::AutomatableParameter::Ptr layerBModeParam;
    te::AutomatableParameter::Ptr layerBMixParam;
    te::AutomatableParameter::Ptr layerBOctaveParam;
    te::AutomatableParameter::Ptr spaceMixParam;
    te::AutomatableParameter::Ptr morphXParam;
    te::AutomatableParameter::Ptr morphYParam;

    juce::CachedValue<float> cutoffValue;
    juce::CachedValue<float> resonanceValue;
    juce::CachedValue<float> filterTypeValue;
    juce::CachedValue<float> filterEnvValue;
    juce::CachedValue<float> brightnessValue;
    juce::CachedValue<float> driveValue;
    juce::CachedValue<float> widthValue;
    juce::CachedValue<float> lfoRateValue;
    juce::CachedValue<float> lfoDepthValue;
    juce::CachedValue<float> lfoTargetValue;
    juce::CachedValue<float> envAttackValue;
    juce::CachedValue<float> envDecayValue;
    juce::CachedValue<float> envSustainValue;
    juce::CachedValue<float> envReleaseValue;
    juce::CachedValue<float> layerBModeValue;
    juce::CachedValue<float> layerBMixValue;
    juce::CachedValue<float> layerBOctaveValue;
    juce::CachedValue<float> spaceMixValue;
    juce::CachedValue<float> morphXValue;
    juce::CachedValue<float> morphYValue;

    // Pre-allocated master voice-bus filter & stereo shimmer/space delay (zero audio allocations)
    TptSvf masterFilterL;
    TptSvf masterFilterR;
    // 32768 samples hold the 87 ms right tap at 192 kHz (16704 samples) with room to spare.
    static constexpr int kSpaceBufSize = 32768;
    std::array<float, kSpaceBufSize> spaceBufL {};
    std::array<float, kSpaceBufSize> spaceBufR {};
    int spaceWritePos = 0;
    float spaceLpL = 0.0f;
    float spaceLpR = 0.0f;
    /** Samples the post chain still runs after the last voice stops, counted per sample so the point where
        the instrument goes idle doesn't depend on block boundaries (T2). */
    int tailSamplesLeft = 0;
    /** Echo taps at 59.2 ms (left) and 87.0 ms (right), and the 3.3 kHz tap low-pass, from the sample rate. */
    float spaceDelayLSamples = 0.0f;
    float spaceDelayRSamples = 0.0f;
    float spaceTapLpCoeff = 0.0f;
    bool spaceBufActive = false;
    bool masterFilterWasActive = false;

    // Lock-free SPSC queue for UI keyboard note auditioning
    struct AuditionEvent {
        int note = 60;
        float velocity = 0.8f;
        bool noteOn = true;
    };
    static constexpr std::uint32_t kAuditionQueueCap = 64u;
    std::array<AuditionEvent, kAuditionQueueCap> auditionQueue {};
    std::atomic<std::uint32_t> auditionWrite { 0u };
    std::atomic<std::uint32_t> auditionRead { 0u };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StarterInstrumentPlugin)
};

} // namespace kantus
