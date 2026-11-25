#pragma once

#include <juce_dsp/juce_dsp.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace kantus {

namespace te = tracktion;

/** 8-band stereo parametric Channel EQ built-in Tracktion Engine plugin with lock-free spectrum readout. */
class ChannelEqPlugin final : public te::Plugin {
public:
    static constexpr int numBands = 8;
    static constexpr int defaultSpectrumBins = 64;
    static constexpr int maxChannels = 2;

    enum BandType : int {
        Peak = 0,
        LowCut = 1,
        HighCut = 2,
        LowShelf = 3,
        HighShelf = 4
    };

    struct Band {
        bool enabled = true;
        int type = 0; // 0=Peak, 1=LowCut, 2=HighCut, 3=LowShelf, 4=HighShelf
        float freqHz = 1000.0f;
        float gainDb = 0.0f;
        float q = 1.0f;
    };

    explicit ChannelEqPlugin(te::PluginCreationInfo info);
    ~ChannelEqPlugin() override;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Channel EQ"; }

    // te::Plugin overrides
    juce::String getName() const override { return "Channel EQ"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "EQ"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Channel EQ Plugin"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, maxChannels, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    // Thread-safe band accessors & frequency-response evaluation
    Band getBand(int index) const;
    void setBand(int index, const Band& band);
    std::array<Band, numBands> getBands() const;
    void resetBands();

    /** Evaluates the combined magnitude response in dB at freqHz (20..20000 Hz). */
    float evaluateMagnitudeDb(float freqHz) const;

    /** Evaluates a single band's magnitude response in dB at freqHz (0 dB when disabled). */
    float evaluateBandMagnitudeDb(int index, float freqHz) const;

    /** Lock-free readout of numBins log-spaced (20 Hz .. 20 kHz) spectrum magnitudes in dB. */
    void getSpectrumDb(float* outBins, int numBins) const;

    /** The spectrum ring is written only while a view is reading it. The editor
        sets this false when its spectrum is not visible; it defaults true so the
        current editor and headless use keep their behaviour until the integration
        request in BuiltInPluginViews.cpp is applied. */
    void setAnalyzerActive(bool active) noexcept
    {
        analyzerActive.store(active, std::memory_order_relaxed);
    }

    bool isAnalyzerActive() const noexcept
    {
        return analyzerActive.load(std::memory_order_relaxed);
    }

    static Band makeDefaultBand(int index) noexcept;

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop) override;

private:
    static constexpr int kFftOrder = 11; // 2048-point FFT (~23.4 Hz resolution @ 48 kHz)
    static constexpr int kFftSize = 1 << kFftOrder;

    struct AtomicBand {
        std::atomic<bool> enabled { true };
        std::atomic<int> type { 0 };
        std::atomic<float> freqHz { 1000.0f };
        std::atomic<float> gainDb { 0.0f };
        std::atomic<float> q { 1.0f };
        std::atomic<std::uint32_t> revision { 1 };
    };

    static Band sanitizeBand(const Band& band) noexcept;
    static std::array<float, 6> computeCoefficients(const Band& band, double sr) noexcept;

    void storeBandAtomic(int index, const Band& band) noexcept;
    void writeBandToValueTree(int index, const Band& band, juce::UndoManager* um);
    void loadBandsFromValueTree(const juce::ValueTree& sourceTree);
    void clearSpectrumBuffer() noexcept;

    std::array<AtomicBand, numBands> atomicBands;
    std::array<std::uint32_t, numBands> appliedRevisions {};
    std::array<bool, numBands> appliedEnabled {};
    double audioSampleRate = 48000.0;
    std::atomic<double> activeSampleRate { 48000.0 };

    std::array<std::array<juce::dsp::IIR::Filter<float>, numBands>, maxChannels> filters;

    // Lock-free post-EQ audio ring buffer for spectrum readout
    std::array<std::atomic<float>, kFftSize> spectrumRing;
    std::atomic<std::uint32_t> spectrumWritePos { 0 };
    std::atomic<bool> analyzerActive { true };
    std::array<float, kFftSize> hannWindow {};
    juce::dsp::FFT fft { kFftOrder };

    bool updatingValueTree = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelEqPlugin)
};

} // namespace kantus
