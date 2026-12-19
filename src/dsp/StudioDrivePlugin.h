#pragma once

#include <tracktion_engine/tracktion_engine.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Studio Drive: unified multi-mode saturation and color processor
    (Tube, Tape, Console, Bitcrush) with pre-drive low cut, post-drive tone
    filter, output trim, mix, and lock-free activity readout.

    The saturating modes run at 8x through juce::dsp::Oversampling and use first-order
    antiderivative anti-aliasing (ADAA1) on the shaper. The 8x round trip runs in every
    mode, so the reported latency is the same whatever the mode, the drive or the bypass.
*/
class StudioDrivePlugin final : public te::Plugin {
public:
    static constexpr int kNumModes = 4;
    static constexpr int kModeTube = 0;
    static constexpr int kModeTape = 1;
    static constexpr int kModeConsole = 2;
    static constexpr int kModeBitcrush = 3;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Studio Drive"; }
    static juce::ValueTree create();
    static juce::StringArray getModeNames();

    explicit StudioDrivePlugin(te::PluginCreationInfo info);
    ~StudioDrivePlugin() override;

    juce::String getName() const override { return "Studio Drive"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Drive"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Studio Drive"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool noTail() override { return true; }
    bool shouldSanitiseOutput() const noexcept override { return false; }
    bool canProcessBypassedInternally() const noexcept override { return true; }

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    /** Latency of the 8x oversampling round trip, the same in every mode and when bypassed. */
    double getLatencySeconds() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    int getCurrentMode() const noexcept;
    float getDriveActivity() const noexcept { return activity.load(std::memory_order_relaxed); }

    /** Pure waveshaper transfer curve for DSP & UI transfer plot (no ADAA). */
    static float transferSample(int mode, float driveNorm, float x) noexcept;
    static float transferSample(int mode, float driveNorm, float x, float crushLevels) noexcept;

private:
    /** Block-rate targets, read from the parameters once per applyToBuffer call. */
    struct Targets {
        int mode = 0;
        double drive = 0.0;      // 0..1
        double toneOct = 0.0;    // log2 of the tone frequency in Hz
        double lowCutOct = 0.0;  // log2 of the low-cut frequency in Hz
        double outGain = 1.0;    // linear
        double mix = 1.0;        // 0..1
        double crushLevels = 1.0;
        double enabled = 1.0;    // 1 while the plugin is enabled, 0 while bypassed
    };

    /** Per-sample values for one base-rate sample, shared by both channels. */
    struct SampleParams {
        double drive = 0.0;
        double gain = 1.0;       // g of the drive law
        double bias = 0.0;       // tube bias b
        double biasTanh = 0.0;   // tanh(b)
        double outScale = 1.0;   // T(g) / (g f'(0)), dsp-spec 2
        double gate = 0.0;       // drive on/off crossfade, 0..1
        double enable = 0.0;     // plugin enable crossfade, 0..1
        double hpAlpha = 0.0;
        double lpAlpha = 0.0;
        double outGain = 1.0;
        double mix = 1.0;
        double crushHold = 1.0;  // hold length in base-rate samples
    };

    Targets readTargets() const;
    void processChunk(float* left, float* right, int numSamples, const Targets& targets);

    te::AutomatableParameter::Ptr modeParam;
    te::AutomatableParameter::Ptr driveParam;
    te::AutomatableParameter::Ptr toneParam;
    te::AutomatableParameter::Ptr lowCutParam;
    te::AutomatableParameter::Ptr outputParam;
    te::AutomatableParameter::Ptr mixParam;

    juce::CachedValue<float> modeValue;
    juce::CachedValue<float> driveValue;
    juce::CachedValue<float> toneValue;
    juce::CachedValue<float> lowCutValue;
    juce::CachedValue<float> outputValue;
    juce::CachedValue<float> mixValue;

    double audioSampleRate = 48000.0;

    // Constants derived from the sample rate in initialise.
    double smoothCoeff10ms = 0.0;
    double smoothCoeff20ms = 0.0;
    double gateStep = 0.0;
    double dcR = 0.0;

    // One-pole smoothers and fades, all per base-rate sample.
    double smoothDrive = 0.0;
    double smoothToneOct = 0.0;
    double smoothLowCutOct = 0.0;
    double smoothOutGain = 1.0;
    double smoothMix = 1.0;
    double gateLevel = 0.0;
    double enableLevel = 1.0;

    // Cached tone/low-cut filter coefficients to skip exp/exp2 while settled.
    double cachedToneOct = -1.0;
    double cachedLpAlpha = 0.0;
    double cachedLowCutOct = -1.0;
    double cachedHpAlpha = 0.0;

    // Audio-thread filter and shaper state, per channel.
    std::array<double, 2> hpState {};
    std::array<double, 2> lpState {};
    std::array<double, 2> dcInput {};
    std::array<double, 2> dcOutput {};
    std::array<double, 2> holdSample {};
    double holdCounter = 0.0;
    bool holdEngaged = false; // the hold ran on the previous sample, so holdSample is current

    // ADAA1 history per channel. The cached antiderivative is recomputed when the mode or the
    // tube bias changes, so the difference quotient never mixes two curves.
    std::array<double, 2> adaaPrevU {};
    std::array<double, 2> adaaPrevF {};
    std::array<bool, 2> adaaValid { false, false };
    int adaaMode = -1;
    double adaaBias = -1.0;
    bool skippedBypass = false;
    int bypassWarmupRemaining = 0;

    // 8x oversampling and the latency-matched dry path.
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    int maxBlockSamples = 0;
    int latencySamples = 0;
    std::array<std::vector<float>, 2> dryRing;
    int dryMask = 0;
    int dryPos = 0;

    std::array<std::vector<float>, 2> hpBuffer;
    std::array<std::vector<float>, 2> dryBuffer;
    std::array<std::vector<float>, 2> wetBuffer;
    std::vector<SampleParams> sampleParams;

    std::atomic<float> activity { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioDrivePlugin)
};

} // namespace kantus
