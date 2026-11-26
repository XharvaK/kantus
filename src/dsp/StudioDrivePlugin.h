#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Studio Drive: unified multi-mode saturation and color processor
    (Tube, Tape, Console, Bitcrush) with pre-drive low cut, post-drive tone
    filter, output trim, mix, and lock-free activity readout.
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

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    int getCurrentMode() const noexcept;
    float getDriveActivity() const noexcept { return activity.load(std::memory_order_relaxed); }

    /** Pure waveshaper transfer curve for DSP & UI transfer plot. */
    static float transferSample(int mode, float driveNorm, float x) noexcept;
    static float transferSample(int mode, float driveNorm, float x, float crushLevels) noexcept;

private:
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
    std::array<float, 2> hpState {};
    std::array<float, 2> lpState {};
    std::array<float, 2> holdSample {};
    float holdCounter = 0.0f;
    float dcL = 0.0f;
    float dcR = 0.0f;

    std::atomic<float> activity { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioDrivePlugin)
};

} // namespace kantus
