#pragma once

#include "dsp/BypassCrossfade.h"
#include "dsp/MasteringChain.h"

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

    /** Band parameter ranges and type range, shared by the processor's clamps and the editors. */
    struct Limits {
        static constexpr float minFreqHz = 20.0f;
        static constexpr float maxFreqHz = 20000.0f;
        static constexpr float minGainDb = -24.0f;
        static constexpr float maxGainDb = 24.0f;
        static constexpr float minQ = 0.1f;
        static constexpr float maxQ = 18.0f;
        static constexpr int minType = Peak;
        static constexpr int maxType = HighShelf;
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
    bool shouldSanitiseOutput() const noexcept override { return false; }
    bool canProcessBypassedInternally() const noexcept override { return true; }
    /** Left out only of a render that measures the song without its mastering. */
    bool isDisabled() override { return mastering_chain::ScopedLeaveOut::leavesOut(*this); }

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    // Thread-safe band accessors & frequency-response evaluation
    Band getBand(int index) const;
    void setBand(int index, const Band& band);

    /** Read-only snapshot of every band for the mixer's EQ thumbnail (U3-14): each band's
        type, frequency, gain, Q and enabled state. Reads the band atomics with relaxed ordering,
        so it is message-thread only and never blocks the audio thread. */
    std::array<Band, numBands> getBands() const noexcept;

    void resetBands();

    /** Evaluates the combined magnitude response in dB at freqHz (20..20000 Hz). */
    float evaluateMagnitudeDb(float freqHz) const;

    /** Batch-evaluates the combined magnitude response in dB, computing each band's biquad once. */
    void evaluateMagnitudeDbBatch(const float* freqsHz, float* outDb, int count) const;

    /** Evaluates a single band's magnitude response in dB at freqHz (0 dB when disabled). */
    float evaluateBandMagnitudeDb(int index, float freqHz) const;

    /** Lock-free readout of numBins log-spaced (20 Hz .. 20 kHz) spectrum magnitudes in dB. */
    void getSpectrumDb(float* outBins, int numBins) const;

    /** The spectrum ring is written only while a view is reading it. It is off by
        default and the editor enables it while its spectrum is visible, so a closed
        view costs no FFT work on the audio thread (plan 22 item 2H-B10). */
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

    /** One band in the Cytomic (Andrew Simper) trapezoidal SVF form: g = tan(pi f / fs), damping k,
        and the mix of input, band and low outputs. Its magnitude matches the RBJ cookbook biquads the
        band used before within 0.05 dB, and it stays well behaved while its coefficients move. */
    struct SvfCoeffs {
        double g = 0.0;
        double k = 1.0;
        double m0 = 1.0;
        double m1 = 0.0;
        double m2 = 0.0;
    };
    struct SvfState {
        double ic1 = 0.0;
        double ic2 = 0.0;
    };
    static SvfCoeffs computeSvf(const Band& band, double sr) noexcept;
    void snapBandCoefficients(int band, int type) noexcept;

    void storeBandAtomic(int index, const Band& band) noexcept;
    void writeBandToValueTree(int index, const Band& band, juce::UndoManager* um);
    void loadBandsFromValueTree(const juce::ValueTree& sourceTree);
    void clearSpectrumBuffer() noexcept;
    /** Each band's gain, frequency and width as parameters, for automation, knobs and Auris. */
    void addBandParameters();

    /** Per-band glide state for frequency (in octaves), gain (dB) and Q, advanced once per
        sample on the audio thread. dirty means the values moved since the coefficients were
        last computed. */
    struct BandGlide {
        double freqOct = 0.0;
        double gainDb = 0.0;
        double q = 1.0;
        double targetFreqOct = 0.0;
        double targetGainDb = 0.0;
        double targetQ = 1.0;
        float lastInputFreqHz = -1.0f;
        bool dirty = true;

        void setTargets(const Band& target) noexcept;
        void snapToTargets() noexcept;
        void advance(double coeff) noexcept;
        bool isSettled() const noexcept
        {
            return !dirty && freqOct == targetFreqOct && gainDb == targetGainDb && q == targetQ;
        }
        Band toBand(int type) const noexcept;
    };

    std::array<AtomicBand, numBands> atomicBands;
    std::array<std::uint32_t, numBands> appliedBandRevisions {};
    std::array<Band, numBands> cachedTargetBands {};
    std::array<bool, numBands> appliedEnabled {};
    std::array<int, numBands> appliedTypes {};
    /** Per-band wet blend for the 10 ms enable/disable crossfade (1 = fully filtered). */
    std::array<float, numBands> enableBlend {};
    float enableRampStep = 0.0f;
    std::array<BandGlide, numBands> glides {};
    double glideCoeff = 0.0;
    double audioSampleRate = 48000.0;
    std::atomic<double> activeSampleRate { 48000.0 };

    // The coefficients are recomputed on a fixed grid of kCoefficientInterval samples that runs on
    // across blocks (coeffPhase), and each new set is reached by a linear ramp over one interval, so
    // the output never depends on where the blocks split.
    std::array<std::array<SvfState, numBands>, maxChannels> svfState {};
    std::array<SvfCoeffs, numBands> coeffNow {};
    std::array<SvfCoeffs, numBands> coeffTarget {};
    std::array<SvfCoeffs, numBands> coeffStep {};
    std::array<int, numBands> rampLeft {};
    int coeffPhase = 0;

    // Lock-free post-EQ audio ring buffer for spectrum readout
    std::array<std::atomic<float>, kFftSize> spectrumRing;
    std::atomic<std::uint32_t> spectrumWritePos { 0 };
    std::atomic<bool> analyzerActive { false };
    std::array<float, kFftSize> hannWindow {};
    juce::dsp::FFT fft { kFftOrder };

    bool updatingValueTree = false;
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelEqPlugin)
};

} // namespace kantus
