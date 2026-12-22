#pragma once

#include "dsp/MasteringChain.h"

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <array>
#include <cstdint>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Kantus master bus limiter: lookahead, 4x true-peak estimate, release and
    reported latency so Tracktion's delay compensation stays aligned. */
class MasterLimiterPlugin final : public te::Plugin {
public:
    struct Params {
        float ceilingDb = -1.0f;
        float lookaheadMs = 2.0f;
        float releaseMs = 80.0f;
    };

    explicit MasterLimiterPlugin(te::PluginCreationInfo info);
    ~MasterLimiterPlugin() override;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Master Limiter"; }

    juce::String getName() const override { return "Master Limiter"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Limit"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Master Limiter Plugin"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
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
    double getLatencySeconds() override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    Params getParams() const noexcept;
    void setParams(const Params& params);

    float getCeilingDb() const noexcept { return ceilingDb.load(std::memory_order_relaxed); }
    void setCeilingDb(float db);
    float getLookaheadMs() const noexcept { return lookaheadMs.load(std::memory_order_relaxed); }
    void setLookaheadMs(float ms);
    float getReleaseMs() const noexcept { return releaseMs.load(std::memory_order_relaxed); }
    void setReleaseMs(float ms);

    float getGainReductionDb() const noexcept { return gainReductionDb.load(std::memory_order_relaxed); }

    /** The reported latency is always this much, so changing the Lookahead setting never moves
        the stream against the graph or the other aligned paths. The setting chooses only the
        detector window inside this fixed delay. */
    static constexpr float kMaxLookaheadMs = 5.0f;

    /** Test hooks: the buffers are sized once per sample-rate change, never on the audio thread. */
    std::array<const float*, 3> getBufferPointersForTest() const noexcept
    {
        return { delayLeft.data(), delayRight.data(), monotonicValues.data() };
    }
    std::size_t getBufferCapacityForTest() const noexcept { return delayLeft.size(); }

    /** Estimates the 4x true peak of a stereo block with the same windowed-sinc interpolator
        the limiter uses for detection. Public so the headless tests can verify the ceiling
        the same way the DSP does. Samples outside the block hold the nearest edge sample. */
    static float estimateTruePeak4x(const float* left, const float* right, int numSamples);

    /** The detector reads the newest kInterpTaps input samples, and it reports each sample's
        required gain kDetectDelay samples after the sample arrives. */
    static constexpr int kInterpTaps = 12;
    static constexpr int kDetectDelay = 5;

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop) override;

private:
    void writeAllToValueTree(juce::UndoManager* um);
    void loadFromValueTree(const juce::ValueTree& sourceTree);
    void setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um);
    void resizeForSampleRate();
    void clearAudioState() noexcept;
    float segmentPeak(int writePos, float safeCeiling) const noexcept;

    std::atomic<float> ceilingDb { -1.0f };
    std::atomic<float> lookaheadMs { 2.0f };
    std::atomic<float> releaseMs { 80.0f };
    std::atomic<float> gainReductionDb { 0.0f };

    double audioSampleRate = 48000.0;
    int delayWritePos = 0;
    float currentGain = 1.0f;
    float releaseCoeff = 0.0f;

    // Bypass crossfade: 1 while the limiter is on, 0 while it is off (10 ms ramp).
    double bypassFade = 1.0;

    std::vector<float> delayLeft;
    std::vector<float> delayRight;

    // Second fixed delay after the limiter stage: lookaheadSamples is the detection window and
    // the read offset of the limiter itself, and this ring makes the total delay always
    // kMaxLookaheadMs, so the reported latency stays constant while Lookahead moves.
    std::vector<float> outputLeft;
    std::vector<float> outputRight;
    int outputWritePos = 0;

    // Windowed-sinc 4x interpolator for the detector: three phases (1/4, 1/2, 3/4 of a
    // base-rate sample), kInterpTaps taps each, built in initialise.
    std::array<std::array<float, kInterpTaps>, 3> interpolatorTaps {};
    float truePeakKernelL1 = 1.0f;

    // Monotonic deque over the lookahead window of required gains. The largest
    // element is dropped on push, so the front is always the window minimum and
    // the shared O(lookahead) rescan per sample disappears. Both arrays are
    // allocated in resizeForSampleRate (message thread only).
    std::vector<float> monotonicValues;
    std::vector<std::int64_t> monotonicIndices;
    int monotonicCapacity = 0;
    int monotonicHead = 0;
    int monotonicTail = 0;
    std::int64_t processedSamples = 0;

    // Moving average of the window minimum, over the same number of samples as the window
    // (lookahead - kDetectDelay + 1). The ring holds one minimum per input sample.
    std::vector<float> averageValues;
    double averageSum = 0.0;
    int averageLength = 0;
    int appliedLookahead = -1;

    juce::UndoManager* undoManager = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterLimiterPlugin)
};

} // namespace kantus
