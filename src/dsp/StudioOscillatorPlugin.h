#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Test Oscillator: safe calibration tone & noise generator.
    IMPORTANT SAFETY DESIGN:
      * Defaults to OFF (toneEnabled = 0) when inserted so it NEVER blasts audio unasked.
      * isSynth() returns false so it always appears in FX insert slots and can always
        be bypassed or deleted cleanly.
      * Click-free gain smoothing ramp and exact zero output when OFF or bypassed.
*/
class StudioOscillatorPlugin final : public te::Plugin {
public:
    static constexpr int kNumWaveforms = 6;
    static constexpr int kWaveSine = 0;
    static constexpr int kWaveTriangle = 1;
    static constexpr int kWaveSaw = 2;
    static constexpr int kWaveSquare = 3;
    static constexpr int kWavePink = 4;
    static constexpr int kWaveWhite = 5;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Test Oscillator"; }
    static juce::ValueTree create();
    static juce::StringArray getWaveformNames();

    explicit StudioOscillatorPlugin(te::PluginCreationInfo info);
    ~StudioOscillatorPlugin() override;

    juce::String getName() const override { return "Test Oscillator"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Osc"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Test Oscillator"; }

    // Kept false so channel insert lists never hide it from bypass/removal.
    bool isSynth() override { return false; }
    bool producesAudioWhenNoAudioInput() override { return isToneGenerating(); }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, std::max(2, numInputChannels));
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool noTail() override { return true; }
    bool shouldSanitiseOutput() const noexcept override { return false; }

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    bool isToneGenerating() const noexcept;
    int getCurrentWaveform() const noexcept;

private:
    float nextWhite() noexcept;
    float nextPink() noexcept;
    void preparePinkFilter() noexcept;

    te::AutomatableParameter::Ptr toneEnabledParam;
    te::AutomatableParameter::Ptr waveformParam;
    te::AutomatableParameter::Ptr frequencyParam;
    te::AutomatableParameter::Ptr levelParam;

    juce::CachedValue<float> toneEnabledValue;
    juce::CachedValue<float> waveformValue;
    juce::CachedValue<float> frequencyValue;
    juce::CachedValue<float> levelValue;

    double audioSampleRate = 48000.0;
    double phase = 0.0;
    float smoothedGain = 0.0f;
    std::uint32_t rng = 0x6A09E667u;
    std::array<float, 7> pinkB {};
    std::array<float, 6> pinkPole {};
    std::array<float, 6> pinkInput {};
    float pinkInputScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioOscillatorPlugin)
};

} // namespace kantus
