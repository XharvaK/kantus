#pragma once

#include "dsp/BypassCrossfade.h"

#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace kantus {

namespace te = tracktion;

/** Built-in Utility & Vocal Pitch Tuner Tracktion Engine plugin. */
class UtilityTunerPlugin final : public te::Plugin {
public:
    struct TunerReading {
        bool valid = false;
        float freqHz = 0.0f;
        int midiNote = 69;
        float centsOffset = 0.0f;
    };

    explicit UtilityTunerPlugin(te::PluginCreationInfo info);
    ~UtilityTunerPlugin() override;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Utility & Tuner"; }

    // te::Plugin overrides
    juce::String getName() const override { return "Utility & Tuner"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Util"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Utility & Tuner Plugin"; }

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

    // Thread-safe Utility parameter accessors
    float getGainDb() const noexcept { return gainDb.load(std::memory_order_relaxed); }
    void setGainDb(float db);

    bool getPolarityInvert() const noexcept { return polarityInvert.load(std::memory_order_relaxed); }
    bool isPolarityInverted() const noexcept { return getPolarityInvert(); }
    void setPolarityInvert(bool invert);

    float getWidth() const noexcept { return width.load(std::memory_order_relaxed); }
    void setWidth(float stereoWidth);

    bool getMonoSum() const noexcept { return monoSum.load(std::memory_order_relaxed); }
    bool isMonoSum() const noexcept { return getMonoSum(); }
    void setMonoSum(bool mono);

    /** Lock-free vocal pitch tracker readout using YIN autocorrelation + parabolic refinement. */
    TunerReading getTunerReading() const noexcept;

    /** The pitch ring is written only while at least one tuner view or test reader is active (P1 D-17). */
    void acquireTunerReader() noexcept { tunerReaders.fetch_add(1, std::memory_order_relaxed); }
    void releaseTunerReader() noexcept { tunerReaders.fetch_sub(1, std::memory_order_relaxed); }
    bool isTunerActive() const noexcept { return tunerReaders.load(std::memory_order_relaxed) > 0; }
    std::uint32_t getPitchWritePosForTest() const noexcept { return pitchWritePos.load(std::memory_order_relaxed); }

    /** Formats a MIDI note number (0..127) as scientific pitch name (e.g. 69 -> "A4"). */
    static juce::String midiNoteToName(int midiNote);

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop) override;

private:
    static constexpr int kPitchBufferSize = 4096;

    void writeAllToValueTree(juce::UndoManager* um);
    void loadFromValueTree(const juce::ValueTree& sourceTree);
    void setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um);
    void clearPitchBuffer() noexcept;

    std::atomic<float> gainDb { 0.0f };
    std::atomic<bool> polarityInvert { false };
    std::atomic<float> width { 1.0f };
    std::atomic<bool> monoSum { false };

    // Audio-thread smoothing state
    double audioSampleRate = 48000.0;
    std::atomic<double> activeSampleRate { 48000.0 };
    float smoothAlpha = 0.004158f;
    float smoothedGainLinear = 1.0f;
    float smoothedWidth = 1.0f;

    // Lock-free mono analysis ring buffer for autocorrelation pitch tracker
    std::array<std::atomic<float>, kPitchBufferSize> pitchRing;
    std::atomic<std::uint32_t> pitchWritePos { 0 };
    std::atomic<int> tunerReaders { 0 };

    bool updatingValueTree = false;
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UtilityTunerPlugin)
};

} // namespace kantus
