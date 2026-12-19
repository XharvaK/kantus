#pragma once

#include "dsp/BypassCrossfade.h"

#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Studio Filter: stereo zero-delay TPT state-variable filter with
    12/24 dB slopes, Low-Pass, High-Pass, Band-Pass and Notch modes, pre-filter
    soft saturation drive, dry/wet blend and analytical curve evaluation.
*/
class StudioFilterPlugin final : public te::Plugin {
public:
    static constexpr int kNumModes = 4;
    static constexpr int kModeLowPass = 0;
    static constexpr int kModeHighPass = 1;
    static constexpr int kModeBandPass = 2;
    static constexpr int kModeNotch = 3;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Studio Filter"; }
    static juce::ValueTree create();
    static juce::StringArray getModeNames();
    static juce::StringArray getSlopeNames();

    explicit StudioFilterPlugin(te::PluginCreationInfo info);
    ~StudioFilterPlugin() override;

    juce::String getName() const override { return "Studio Filter"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Filter"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Studio Filter"; }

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

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    int getCurrentMode() const noexcept;
    int getCurrentSlope() const noexcept;

    /** Analytical magnitude response in dB at `freqHz` (20..20000 Hz) for UI plotting. */
    float evaluateMagnitudeDb(float freqHz) const noexcept;

private:
    struct SvfStage {
        float ic1eq = 0.0f;
        float ic2eq = 0.0f;

        void reset() noexcept
        {
            ic1eq = 0.0f;
            ic2eq = 0.0f;
        }
    };

    struct SvfCoeffs {
        float a1 = 0.0f;
        float a2 = 0.0f;
        float a3 = 0.0f;
    };

    static SvfCoeffs makeSvfCoeffs(float g, float k) noexcept
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        return { a1, a2, g * a2 };
    }

    float processStage(SvfStage& stage, float input, const SvfCoeffs& coeffs, float k, int mode) noexcept;
    float driveSample(int channel, float input, double driveGain, double driveScale) noexcept;

    te::AutomatableParameter::Ptr modeParam;
    te::AutomatableParameter::Ptr slopeParam;
    te::AutomatableParameter::Ptr cutoffParam;
    te::AutomatableParameter::Ptr resonanceParam;
    te::AutomatableParameter::Ptr driveParam;
    te::AutomatableParameter::Ptr mixParam;

    juce::CachedValue<float> modeValue;
    juce::CachedValue<float> slopeValue;
    juce::CachedValue<float> cutoffValue;
    juce::CachedValue<float> resonanceValue;
    juce::CachedValue<float> driveValue;
    juce::CachedValue<float> mixValue;

    double audioSampleRate = 48000.0;
    float smoothAlpha = 0.0f;
    float smoothedCutoffHz = 2400.0f;
    float smoothedResonance = 0.18f;
    float smoothedDrive = 0.0f;
    float smoothedMix = 1.0f;

    // The cutoff tan depends only on the cutoff, which is recomputed only when
    // it changes bit for bit, which keeps a static setting free of it.
    float cachedTanCutoffHz = 0.0f;
    float cachedTan = 0.0f;
    bool tanCacheValid = false;

    // Drive: the on/off gate crossfades over 10 ms, and the ADAA1 history is per channel.
    double driveGate = 0.0;
    double driveGateStep = 0.0;
    std::array<double, 2> adaaPrevU {};
    std::array<double, 2> adaaPrevF {};
    std::array<bool, 2> adaaValid { false, false };

    std::array<std::array<SvfStage, 2>, 2> stages {};
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioFilterPlugin)
};

} // namespace kantus
