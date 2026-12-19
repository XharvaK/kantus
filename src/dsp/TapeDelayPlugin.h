#pragma once

#include "dsp/BypassCrossfade.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Tape Delay: a four second stereo tape echo.

    Fractional delay reads (linear interpolation) with a smoothed delay time so
    time changes glide like tape speed, a 12 dB/oct band pass in the feedback
    path, optional ping-pong crossfeed, wow and flutter modulation of the read
    position, input ducking of the repeats and tanh saturation in the loop.
    Tempo sync follows the edit tempo, read once per block through a tempo position.

    Real-time contract: the delay line, filter states and LFOs are allocated in
    initialise(); applyToBuffer allocates nothing, takes no locks, does no file
    I/O and builds no strings.
*/
class TapeDelayPlugin final : public te::Plugin {
public:
    static constexpr int kNumDivisions = 9;
    static constexpr int kFreeDivision = 0;
    static constexpr float kMaxDelaySeconds = 4.0f;
    static constexpr float kMaxFeedback = 0.96f;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Tape Delay"; }
    static juce::ValueTree create();
    static juce::StringArray getSyncDivisionNames();

    explicit TapeDelayPlugin(te::PluginCreationInfo info);
    ~TapeDelayPlugin() override;

    //==============================================================================
    // te::Plugin overrides

    juce::String getName() const override { return "Tape Delay"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Delay"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Tape Delay"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool shouldSanitiseOutput() const noexcept override { return false; }
    bool canProcessBypassedInternally() const noexcept override { return true; }

    bool noTail() override { return false; }
    double getTailLength() const override;

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    //==============================================================================
    /** Called by the host or editor when the edit tempo changes. */
    void setTempoBpm(double bpm) noexcept;
    double getTempoBpm() const noexcept { return tempoBpm.load(std::memory_order_relaxed); }

    /** Delay length in seconds for a sync division index at a tempo. */
    static double divisionSeconds(int division, double bpm) noexcept;

    /** Test hook: runs the feedback saturator over a block with a fresh channel state. */
    static void runSaturatorForTest(const float* input, float* output, int numSamples, float amount) noexcept;

private:
    struct ChannelState {
        float highPass1 = 0.0f;
        float highPass2 = 0.0f;
        float lowPass1 = 0.0f;
        float lowPass2 = 0.0f;
        float wowPhase = 0.0f;
        float flutterPhase = 0.0f;
        // ADAA1 tanh history for the feedback saturator.
        float satPrevInput = 0.0f;
        double satPrevF = 0.0;
        bool satPrevValid = false;
        bool satPrevFValid = false;
    };

    void prepareBuffers();
    void resetState() noexcept;

    float readDelay(const std::vector<float>& buffer, float delaySamples) const noexcept;
    void writeDelay(std::vector<float>& buffer, float value) noexcept;
    static float processSaturator(ChannelState& state, float value, float amount) noexcept;

    float targetDelaySamples() const noexcept;

    /** Block targets for the gain-like values. applyToBuffer glides smoothedGains toward them per sample. */
    struct GainValues {
        float feedback = 0.0f;
        float ducking = 0.0f;
        float saturation = 0.0f;
        float mix = 0.0f;
    };

    GainValues readGainTargets() const noexcept;

    //==============================================================================
    te::AutomatableParameter::Ptr syncDivisionParam;
    te::AutomatableParameter::Ptr timeParam;
    te::AutomatableParameter::Ptr feedbackParam;
    te::AutomatableParameter::Ptr lowCutParam;
    te::AutomatableParameter::Ptr highCutParam;
    te::AutomatableParameter::Ptr pingPongParam;
    te::AutomatableParameter::Ptr wowParam;
    te::AutomatableParameter::Ptr duckingParam;
    te::AutomatableParameter::Ptr saturationParam;
    te::AutomatableParameter::Ptr mixParam;

    juce::CachedValue<float> syncDivisionValue;
    juce::CachedValue<float> timeValue;
    juce::CachedValue<float> feedbackValue;
    juce::CachedValue<float> lowCutValue;
    juce::CachedValue<float> highCutValue;
    juce::CachedValue<float> pingPongValue;
    juce::CachedValue<float> wowValue;
    juce::CachedValue<float> duckingValue;
    juce::CachedValue<float> saturationValue;
    juce::CachedValue<float> mixValue;

    double audioSampleRate = 48000.0;
    int preparedBlockSize = 512;

    std::array<std::vector<float>, 2> delayLine;
    int delayMask = 0;
    int writePos = 0;

    std::array<ChannelState, 2> channelState;
    float smoothedDelaySamples = 4800.0f;
    float duckGain = 1.0f;
    float envelopeFollower = 0.0f;
    GainValues smoothedGains;
    float smoothedLowCutOctave = 0.0f;
    float smoothedHighCutOctave = 0.0f;
    float highPassCoeff = 0.0f;
    float lowPassCoeff = 0.0f;
    float cutoffSmoothingCoeff = 0.0f;
    float delaySmoothingCoeff = 0.0f;
    float gainSmoothingCoeff = 0.0f;
    float envelopeAttackCoeff = 0.0f;
    float envelopeReleaseCoeff = 0.0f;
    float duckSmoothingCoeff = 0.0f;
    float lastLowCutHz = -1.0f;
    float lastHighCutHz = -1.0f;
    float cachedLowCutTargetOctave = 0.0f;
    float cachedHighCutTargetOctave = 0.0f;
    double wowC = 1.0;
    double wowS = 0.0;
    double flutterC = 1.0;
    double flutterS = 0.0;
    double wowStepC = 1.0;
    double wowStepS = 0.0;
    double flutterStepC = 1.0;
    double flutterStepS = 0.0;
    float wowOffC = 0.0f;
    float wowOffS = 0.0f;
    float flutterOffC = 0.0f;
    float flutterOffS = 0.0f;
    unsigned int oscRenormCounter = 0u;

    std::atomic<double> tempoBpm { 120.0 };
    te::tempo::Sequence::Position tempoPosition { te::createPosition (edit.tempoSequence) };
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeDelayPlugin)
};

} // namespace kantus
