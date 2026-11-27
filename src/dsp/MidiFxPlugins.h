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

    /** The edit tempo at the start of the block, read without allocation or locks.
        A tempo change between blocks is picked up on the next block. */
    double editTempoBpmAt(const te::PluginRenderContext& fc) const noexcept
    {
        const double bpm = edit.tempoSequence.getTempoAt(fc.editTime.getStart()).getBpm();
        return std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0;
    }

    double midiSampleRate = 48000.0;
    int midiBlockSize = 512;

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

    /** The note this plugin actually sent for each input note, so a note-off still
        reaches it after semitones or scale change mid-hold. -1 means not held. */
    std::array<int, 128> activeOutNote {};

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

} // namespace kantus
