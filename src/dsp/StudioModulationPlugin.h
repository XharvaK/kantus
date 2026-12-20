#pragma once

#include "dsp/BypassCrossfade.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Studio Modulation: the modulation block of the studio channel.

    Mode 0 BBD Stereo Chorus and mode 1 Warm String Ensemble read preallocated
    short delay lines (well under 50 ms) with linear interpolation and a
    triangular stereo LFO set. Mode 2 is a six stage warm phaser built from
    first-order allpass sections; mode 3 is a harmonic/optical stereo tremolo.
    Warmth is a tone filter on the wet path, stereoPhase offsets the right
    channel LFO and sync locks the rate to the edit tempo, read once per block.

    Real-time contract: every delay line and filter state is allocated in
    initialise(); applyToBuffer allocates nothing, takes no locks, does no file
    I/O and builds no strings.
*/
class StudioModulationPlugin final : public te::Plugin {
public:
    static constexpr int kNumModes = 4;
    static constexpr int kNumSyncDivisions = 5;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Studio Modulation"; }
    static juce::ValueTree create();
    static juce::StringArray getModeNames();
    static juce::StringArray getSyncDivisionNames();

    explicit StudioModulationPlugin(te::PluginCreationInfo info);
    ~StudioModulationPlugin() override;

    //==============================================================================
    // te::Plugin overrides

    juce::String getName() const override { return "Studio Modulation"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Mod"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Studio Modulation"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool shouldSanitiseOutput() const noexcept override { return false; }
    bool canProcessBypassedInternally() const noexcept override { return true; }

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    //==============================================================================
    void setTempoBpm(double bpm) noexcept;
    double getTempoBpm() const noexcept { return tempoBpm.load(std::memory_order_relaxed); }

    /** Monotonic count of rendered blocks. An editor uses it to tell whether audio is
        flowing, so its LFO display only animates while the plugin processes. */
    std::uint64_t getProcessedBlockCount() const noexcept
    {
        return processedBlocks.load(std::memory_order_relaxed);
    }

    /** Rate in Hz for a sync division index at a tempo. */
    static double syncRateHz(int division, double bpm) noexcept;

    struct PhaserRamp {
        float start = 0.0f;
        float step = 0.0f;
    };
    static PhaserRamp makePhaserRamp(float phase, float increment, float sweepOctaves,
                                     double sampleRate) noexcept;

private:
    static constexpr int kNumPhaserStages = 6;
    static constexpr float kMaxModDelaySeconds = 0.050f;

    /** Gain-like values: block targets, and the per-sample smoothed copies that follow them. */
    struct GainValues {
        float depth = 0.0f;
        float feedback = 0.0f;
        float mix = 0.0f;
    };

    void prepareBuffers();
    void resetState() noexcept;

    GainValues readGainTargets() const noexcept;
    GainValues stepGains(const GainValues& targets) noexcept;
    float stepWarmth(float targetOctave) noexcept;
    float warmthTargetOctave() const noexcept;

    float readModLine(int channel, float delaySamples) const noexcept;
    void writeModLine(int channel, float value) noexcept;
    float processWarmth(float value, float coefficient) noexcept;

    float effectiveRateHz(float rateHz, float syncValue, float divisionValue) const noexcept;
    static float coefficientForCutoff(float cutoffHz, double sampleRate) noexcept;

    void processChorus(float* left, float* right, int numSamples, int mode, float rateHz,
                       const GainValues& targets, float stereoPhase, float warmthOctave) noexcept;
    void processPhaser(float* left, float* right, int numSamples, float rateHz,
                       const GainValues& targets, float stereoPhase, float warmthOctave) noexcept;
    void processTremolo(float* left, float* right, int numSamples, float rateHz,
                        const GainValues& targets, float stereoPhase, float warmthOctave) noexcept;

    //==============================================================================
    te::AutomatableParameter::Ptr modeParam;
    te::AutomatableParameter::Ptr rateParam;
    te::AutomatableParameter::Ptr depthParam;
    te::AutomatableParameter::Ptr feedbackParam;
    te::AutomatableParameter::Ptr warmthParam;
    te::AutomatableParameter::Ptr stereoPhaseParam;
    te::AutomatableParameter::Ptr mixParam;
    te::AutomatableParameter::Ptr syncParam;
    te::AutomatableParameter::Ptr syncDivisionParam;

    juce::CachedValue<float> modeValue;
    juce::CachedValue<float> rateValue;
    juce::CachedValue<float> depthValue;
    juce::CachedValue<float> feedbackValue;
    juce::CachedValue<float> warmthValue;
    juce::CachedValue<float> stereoPhaseValue;
    juce::CachedValue<float> mixValue;
    juce::CachedValue<float> syncValue;
    juce::CachedValue<float> syncDivisionValue;

    double audioSampleRate = 48000.0;
    int preparedBlockSize = 512;

    std::array<std::vector<float>, 2> modLine;
    int modMask = 0;
    int modWritePos = 0;

    std::array<float, 2> lfoPhase { 0.0f, 0.0f };
    std::array<float, 2> warmthState { 0.0f, 0.0f };
    std::array<float, 2> feedbackState { 0.0f, 0.0f };
    std::array<std::array<float, kNumPhaserStages>, 2> phaserState {};
    std::array<float, 2> phaserFeedback { 0.0f, 0.0f };
    float tremoloPhase = 0.0f;

    std::array<double, 2> lfoOscC { 1.0, 1.0 };
    std::array<double, 2> lfoOscS { 0.0, 0.0 };
    double tremoloOscC = 1.0;
    double tremoloOscS = 0.0;
    unsigned int oscRenormCounter = 0u;
    float lastLfoRateHz = -1.0f;
    double cachedStepC = 1.0;
    double cachedStepS = 0.0;
    float lastStereoPhaseDeg = -9999.0f;
    float cachedCosOff = 1.0f;
    float cachedSinOff = 0.0f;
    std::array<float, 2> phaserCoeffCurrent { 0.0f, 0.0f };
    std::array<float, 2> phaserCoeffStep { 0.0f, 0.0f };
    int phaserSamplesUntilUpdate = 0;
    int lastMode = -1;

    GainValues smoothedGains;
    float gainSmoothing = 0.0f;
    float cutoffSmoothing = 0.0f;
    float smoothedWarmthOctave = 0.0f;
    float warmthCoefficient = 0.0f;

    std::atomic<double> tempoBpm { 120.0 };
    te::tempo::Sequence::Position tempoPosition { te::createPosition (edit.tempoSequence) };
    std::atomic<std::uint64_t> processedBlocks { 0 };
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioModulationPlugin)
};

} // namespace kantus
