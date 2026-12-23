#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Studio Meter: transparent pass-through loudness, peak, RMS, and phase
    correlation meter insert for any audio/bus/master strip. Zero audio mutation,
    zero allocations on the audio thread.
*/
class StudioMeterPlugin final : public te::Plugin {
public:
    struct MeterSnapshot {
        float peakLeftDb = -100.0f;
        float peakRightDb = -100.0f;
        float rmsLeftDb = -100.0f;
        float rmsRightDb = -100.0f;
        float momentaryLufs = -100.0f;
        float shortTermLufs = -100.0f;
        float correlation = 1.0f;
        float maxPeakDb = -100.0f;
    };

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Loudness Meter"; }
    static juce::ValueTree create();
    static juce::StringArray getTargetNames();

    explicit StudioMeterPlugin(te::PluginCreationInfo info);
    ~StudioMeterPlugin() override;

    juce::String getName() const override { return "Loudness Meter"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Meter"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Studio Meter"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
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

    int getTargetPresetIndex() const noexcept;
    float getTargetLufsDb() const noexcept;
    void resetHold() noexcept;
    MeterSnapshot getSnapshot() const noexcept;

private:
    te::AutomatableParameter::Ptr targetParam;
    juce::CachedValue<float> targetValue;

    double audioSampleRate = 48000.0;
    float alphaRms = 0.0f;
    float alphaMom = 0.0f;
    float alphaShort = 0.0f;
    float envRmsL = 0.0f;
    float envRmsR = 0.0f;
    float envMomentary = 0.0f;
    float envShortTerm = 0.0f;
    float corrNum = 0.0f;

    std::atomic<float> peakLeftDb { -100.0f };
    std::atomic<float> peakRightDb { -100.0f };
    std::atomic<float> rmsLeftDb { -100.0f };
    std::atomic<float> rmsRightDb { -100.0f };
    std::atomic<float> momentaryLufs { -100.0f };
    std::atomic<float> shortTermLufs { -100.0f };
    std::atomic<float> correlation { 1.0f };
    std::atomic<float> maxPeakDb { -100.0f };
    std::atomic<bool> holdResetRequested { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioMeterPlugin)
};

} // namespace kantus
