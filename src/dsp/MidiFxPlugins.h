#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace te = tracktion;

/** Shared plumbing for the Kantus MIDI effects: they edit the MIDI buffer in
    place, pass audio through untouched and keep every note table preallocated. */
class KantusMidiFxBase : public te::Plugin {
public:
    explicit KantusMidiFxBase(te::PluginCreationInfo info)
        : te::Plugin(info)
    {
    }

    bool takesMidiInput() override { return true; }
    bool takesAudioInput() override { return true; }
    bool isSynth() override { return false; }
    bool noTail() override { return true; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    //==============================================================================
    /** Called from applyToBuffer (audio thread) and from reset/midiPanic. */
    virtual void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) = 0;

protected:
    /** Called by applyToBuffer before the base MIDI processing. Implementations
        must consume or rewrite note events and leave other messages alone. */
    virtual void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) = 0;

    /** Reads a parameter in its own units, falling back when unregistered. */
    static float parameterValue(const te::AutomatableParameter::Ptr& parameter, float fallback) noexcept
    {
        return parameter != nullptr ? parameter->getCurrentValue() : fallback;
    }

    /** Requests a lock-free MIDI panic handled at the top of the next audio block. */
    void requestMidiPanic() noexcept { panicRequested.store(true, std::memory_order_release); }

    /** The edit tempo at the start of the block, read without allocation or locks.
        A tempo change between blocks is picked up on the next block. */
    double editTempoBpmAt(const te::PluginRenderContext& fc) const noexcept
    {
        const double bpm = edit.tempoSequence.getInternalSequence().getBpmAt(fc.editTime.getStart());
        return std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0;
    }

    double midiSampleRate = 48000.0;
    int midiBlockSize = 512;
    double currentBlockEditTimeSeconds = 0.0;
    std::atomic<bool> panicRequested { false };
    te::MidiMessageArray inputScratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusMidiFxBase)
};

//==============================================================================
/**
    Kantus Arpeggiator: Up, Down, Up & Down, Played Order, Random and Chord
    Repeat modes with per-step octave cycling, gate, swing, velocity modes and
    note latch. Steps run from a sample counter derived from the edit tempo, so
    the arp stays locked to the bar.
*/
class KantusArpeggiatorPlugin final : public KantusMidiFxBase {
public:
    static constexpr int kNumModes = 6;
    static constexpr int kNumRates = 11;
    static constexpr int kMaxHeldNotes = 32;
    static constexpr int kMaxPendingOffs = 32;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Arpeggiator"; }
    static juce::ValueTree create();
    static juce::StringArray getModeNames();
    static juce::StringArray getRateNames();
    static juce::StringArray getVelocityModeNames();

    explicit KantusArpeggiatorPlugin(te::PluginCreationInfo info);
    ~KantusArpeggiatorPlugin() override;

    juce::String getName() const override { return "Arpeggiator"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Arp"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Arpeggiator"; }

    void setTempoBpm(double bpm) noexcept;
    double getTempoBpm() const noexcept { return tempoBpm.load(std::memory_order_relaxed); }

    /** Steps are tempo-synced: every block re-reads the edit tempo at its start. */
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    /** Drops every latched note (editor button / panic). */
    void clearHeldNotes() noexcept { heldCount = 0; physicalHeldCount = 0; }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    struct HeldNote {
        int note = -1;
        float velocity = 0.0f;
        int channel = 1;
        int order = 0;
    };

    struct PendingOff {
        int note = -1;
        int channel = 1;
        double samplesUntil = 0.0;
    };

    void addHeldNote(int note, float velocity, int channel) noexcept;
    void removeHeldNote(int note, int channel) noexcept;
    bool isHeld(int note, int channel) const noexcept;
    int findHeldIndex(int note, int channel) const noexcept;

    void scheduleNoteOff(te::MidiMessageArray& midi, int note, int velocity, int channel,
                         double timeSeconds, double gateSamples) noexcept;
    void triggerStep(te::MidiMessageArray& midi, double timeSeconds, int mode, int octaveRange,
                     double stepSamples, float gatePct, int velocityMode, int fixedVelocity) noexcept;
    void releasePending(te::MidiMessageArray& midi, int index, double timeSeconds) noexcept;
    void advanceCounters(double samples) noexcept;
    int pickSequenceIndex(int mode, int sequence, int heldTotal) const noexcept;

    std::array<HeldNote, kMaxHeldNotes> held {};
    int heldCount = 0;
    int physicalHeldCount = 0;
    int orderCounter = 0;

    int stepIndex = 0;
    int octaveStep = 0;
    bool bounceForward = true;
    double samplesToNextStep = 0.0;
    int swingStepParity = 0;

    std::array<PendingOff, kMaxPendingOffs> pendingOffs {};
    int pendingCount = 0;

    bool wasLatched = false;
    std::uint32_t randomState = 0x9E3779B9u;

    te::AutomatableParameter::Ptr modeParam;
    te::AutomatableParameter::Ptr rateParam;
    te::AutomatableParameter::Ptr octaveRangeParam;
    te::AutomatableParameter::Ptr gateParam;
    te::AutomatableParameter::Ptr swingParam;
    te::AutomatableParameter::Ptr velocityModeParam;
    te::AutomatableParameter::Ptr fixedVelocityParam;
    te::AutomatableParameter::Ptr latchParam;

    juce::CachedValue<float> modeValue;
    juce::CachedValue<float> rateValue;
    juce::CachedValue<float> octaveRangeValue;
    juce::CachedValue<float> gateValue;
    juce::CachedValue<float> swingValue;
    juce::CachedValue<float> velocityModeValue;
    juce::CachedValue<float> fixedVelocityValue;
    juce::CachedValue<float> latchValue;

    std::atomic<double> tempoBpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusArpeggiatorPlugin)
};

//==============================================================================
/**
    Kantus Chord Trigger: turns single notes into a voiced chord. The voicing
    table covers triads through neo-soul and gospel spreads, smart diatonic
    snaps chord tones to the major scale of rootKey, Drop-2/Open spreads the
    voices and strumMs rolls the notes. Off is a clean pass-through.
*/
class KantusChordTriggerPlugin final : public KantusMidiFxBase {
public:
    static constexpr int kNumVoicings = 13;
    static constexpr int kMaxChordNotes = 8;
    static constexpr int kMaxActiveNotes = 32;
    static constexpr int kMaxStrumNotes = kMaxActiveNotes * kMaxChordNotes;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Chord Trigger"; }
    static juce::ValueTree create();
    static juce::StringArray getVoicingNames();
    static juce::StringArray getSpreadNames();

    explicit KantusChordTriggerPlugin(te::PluginCreationInfo info);
    ~KantusChordTriggerPlugin() override;

    juce::String getName() const override { return "Chord Trigger"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Chords"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Chord Trigger"; }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    struct ActiveChord {
        int inputNote = -1;
        int channel = 1;
        int count = 0;
        std::array<int, kMaxChordNotes> notes {};
    };

    /** One strummed note that starts after this block ends. The queue is a fixed member
        buffer, so a strum longer than the block never allocates or truncates. */
    struct PendingStrum {
        int inputNote = -1;
        int channel = 1;
        int note = -1;
        int velocity = 100;
        double samplesUntil = 0.0;
    };

    static int snapToMajorScale(int note, int rootKey) noexcept;
    int buildChord(int inputNote, int voicing, int rootKey, bool smartDiatonic, int spread,
                   std::array<int, kMaxChordNotes>& notes) const noexcept;

    void flushStrumQueue(te::MidiMessageArray& midi, int numSamples, double blockSeconds) noexcept;
    void cancelStrumFor(int inputNote, int channel) noexcept;

    void releaseChord(te::MidiMessageArray& midi, int index, double timeSeconds, int velocity) noexcept;
    int findChord(int inputNote, int channel) const noexcept;

    std::array<ActiveChord, kMaxActiveNotes> activeChords {};
    int activeCount = 0;

    std::array<PendingStrum, kMaxStrumNotes> pendingStrum {};
    int pendingStrumCount = 0;

    te::AutomatableParameter::Ptr voicingParam;
    te::AutomatableParameter::Ptr rootKeyParam;
    te::AutomatableParameter::Ptr smartDiatonicParam;
    te::AutomatableParameter::Ptr spreadParam;
    te::AutomatableParameter::Ptr strumParam;

    juce::CachedValue<float> voicingValue;
    juce::CachedValue<float> rootKeyValue;
    juce::CachedValue<float> smartDiatonicValue;
    juce::CachedValue<float> spreadValue;
    juce::CachedValue<float> strumValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusChordTriggerPlugin)
};

//==============================================================================
/**
    Kantus MIDI Transposer: semitone shift with an optional scale snap, root
    key and a velocity window. Note-ons and matching note-offs are shifted
    identically, so nothing hangs.
*/
class KantusMidiTransposerPlugin final : public KantusMidiFxBase {
public:
    static constexpr int kNumScales = 7;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "MIDI Transposer"; }
    static juce::ValueTree create();
    static juce::StringArray getScaleNames();

    explicit KantusMidiTransposerPlugin(te::PluginCreationInfo info);
    ~KantusMidiTransposerPlugin() override;

    juce::String getName() const override { return "MIDI Transposer"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Transpose"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus MIDI Transposer"; }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    static int snapToScale(int note, int rootKey, int scale) noexcept;

    /** The note this plugin actually sent for each (channel, input note), so a note-off
        still reaches it after semitones or scale change mid-hold. -1 means not held. */
    std::array<std::array<int, 128>, 16> activeOutNote {};

    te::AutomatableParameter::Ptr semitonesParam;
    te::AutomatableParameter::Ptr rootKeyParam;
    te::AutomatableParameter::Ptr scaleSnapParam;
    te::AutomatableParameter::Ptr velMinParam;
    te::AutomatableParameter::Ptr velMaxParam;

    juce::CachedValue<float> semitonesValue;
    juce::CachedValue<float> rootKeyValue;
    juce::CachedValue<float> scaleSnapValue;
    juce::CachedValue<float> velMinValue;
    juce::CachedValue<float> velMaxValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusMidiTransposerPlugin)
};

//==============================================================================
/**
    Kantus Note Repeater: every held key plays a fixed number of repeats at a
    tempo-synced division with an independent gate and a per-repeat velocity
    decay. Future repeats are cancelled when the key is released.
*/
class KantusNoteRepeaterPlugin final : public KantusMidiFxBase {
public:
    static constexpr int kNumRates = 6;
    static constexpr int kMaxEvents = 512;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Note Repeater"; }
    static juce::ValueTree create();
    static juce::StringArray getRateNames();

    explicit KantusNoteRepeaterPlugin(te::PluginCreationInfo info);
    ~KantusNoteRepeaterPlugin() override;

    juce::String getName() const override { return "Note Repeater"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Repeat"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Note Repeater"; }

    /** The repeat rate is always tempo-synced, so the edit tempo is read per block. */
    void applyToBuffer(const te::PluginRenderContext& fc) override;
    void setTempoBpm(double bpm) noexcept;
    double getTempoBpm() const noexcept { return tempoBpm.load(std::memory_order_relaxed); }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    struct Event {
        std::uint64_t pairId = 0;
        int inputNote = -1;
        int channel = 1;
        int note = -1;
        int velocity = 100;
        double samplesUntil = 0.0;
        bool isNoteOn = false;
    };

    void scheduleEvent(const Event& event) noexcept;
    void cancelFutureOns(int inputNote, int channel) noexcept;
    void flushEvents(te::MidiMessageArray& midi, int numSamples, double blockSeconds) noexcept;

    std::array<Event, kMaxEvents> events {};
    int eventCount = 0;
    std::uint64_t nextPairId = 1;

    std::atomic<double> tempoBpm { 120.0 };

    te::AutomatableParameter::Ptr rateParam;
    te::AutomatableParameter::Ptr repeatsParam;
    te::AutomatableParameter::Ptr gateParam;
    te::AutomatableParameter::Ptr decayParam;

    juce::CachedValue<float> rateValue;
    juce::CachedValue<float> repeatsValue;
    juce::CachedValue<float> gateValue;
    juce::CachedValue<float> decayValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusNoteRepeaterPlugin)
};

//==============================================================================
/**
    Kantus Randomizer: coordinate-keyed deterministic pitch and velocity variation.
    The random value is derived from the absolute sample position, the note and the
    seed, so the same performance renders identically at any block size.
*/
class KantusRandomizerPlugin final : public KantusMidiFxBase {
public:
    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Randomizer"; }
    static juce::ValueTree create();

    explicit KantusRandomizerPlugin(te::PluginCreationInfo info);
    ~KantusRandomizerPlugin() override;

    juce::String getName() const override { return "Randomizer"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Random"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Randomizer"; }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    static std::uint64_t hash(std::uint64_t value) noexcept;

    std::array<std::array<int, 128>, 16> activeOutNote {};

    te::AutomatableParameter::Ptr pitchRangeParam;
    te::AutomatableParameter::Ptr velocityRangeParam;
    te::AutomatableParameter::Ptr probabilityParam;
    te::AutomatableParameter::Ptr seedParam;

    juce::CachedValue<float> pitchRangeValue;
    juce::CachedValue<float> velocityRangeValue;
    juce::CachedValue<float> probabilityValue;
    juce::CachedValue<float> seedValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusRandomizerPlugin)
};

//==============================================================================
/**
    Kantus Velocity Processor: maps an input velocity window onto an output window
    with an exponential curve. Note-offs pass through untouched.
*/
class KantusVelocityProcessorPlugin final : public KantusMidiFxBase {
public:
    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Velocity Processor"; }
    static juce::ValueTree create();

    explicit KantusVelocityProcessorPlugin(te::PluginCreationInfo info);
    ~KantusVelocityProcessorPlugin() override;

    juce::String getName() const override { return "Velocity Processor"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Velocity"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Velocity Processor"; }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    te::AutomatableParameter::Ptr inLowParam;
    te::AutomatableParameter::Ptr inHighParam;
    te::AutomatableParameter::Ptr outLowParam;
    te::AutomatableParameter::Ptr outHighParam;
    te::AutomatableParameter::Ptr curveParam;

    juce::CachedValue<float> inLowValue;
    juce::CachedValue<float> inHighValue;
    juce::CachedValue<float> outLowValue;
    juce::CachedValue<float> outHighValue;
    juce::CachedValue<float> curveValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusVelocityProcessorPlugin)
};

//==============================================================================
/**
    Kantus Modifier: remaps one CC number to another with a scale and optional invert.
    Every other message passes through unchanged.
*/
class KantusModifierPlugin final : public KantusMidiFxBase {
public:
    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Modifier"; }
    static juce::ValueTree create();

    explicit KantusModifierPlugin(te::PluginCreationInfo info);
    ~KantusModifierPlugin() override;

    juce::String getName() const override { return "Modifier"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "CC Map"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Modifier"; }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    te::AutomatableParameter::Ptr sourceCCParam;
    te::AutomatableParameter::Ptr targetCCParam;
    te::AutomatableParameter::Ptr scaleParam;
    te::AutomatableParameter::Ptr invertParam;

    juce::CachedValue<float> sourceCCValue;
    juce::CachedValue<float> targetCCValue;
    juce::CachedValue<float> scaleValue;
    juce::CachedValue<float> invertValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusModifierPlugin)
};

//==============================================================================
/**
    Kantus Modulator: a tempo-synced LFO written as one CC message per block. The
    rate follows the edit tempo, so the modulation stays locked to the bar.
*/
class KantusModulatorPlugin final : public KantusMidiFxBase {
public:
    static constexpr int kNumRates = 5;
    static constexpr int kNumShapes = 4;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Modulator"; }
    static juce::ValueTree create();
    static juce::StringArray getRateNames();
    static juce::StringArray getShapeNames();

    explicit KantusModulatorPlugin(te::PluginCreationInfo info);
    ~KantusModulatorPlugin() override;

    juce::String getName() const override { return "Modulator"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Mod LFO"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Modulator"; }

    /** The LFO rate follows the edit tempo, read per block. */
    void applyToBuffer(const te::PluginRenderContext& fc) override;
    void setTempoBpm(double bpm) noexcept;
    double getTempoBpm() const noexcept { return tempoBpm.load(std::memory_order_relaxed); }

    void reset() override;
    void midiPanic() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    void releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds) override;

protected:
    void processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds) override;

private:
    static float shapeValue(int shape, float phase) noexcept;

    float phase = 0.0f;
    std::atomic<double> tempoBpm { 120.0 };

    te::AutomatableParameter::Ptr ccNumberParam;
    te::AutomatableParameter::Ptr rateParam;
    te::AutomatableParameter::Ptr shapeParam;
    te::AutomatableParameter::Ptr depthParam;

    juce::CachedValue<float> ccNumberValue;
    juce::CachedValue<float> rateValue;
    juce::CachedValue<float> shapeValueCache;
    juce::CachedValue<float> depthValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusModulatorPlugin)
};

} // namespace kantus
