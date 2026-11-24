#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Studio Reverb: an algorithmic stereo reverb with five hand-tuned
    spaces and one convolution mode.

    Modes 0..4 run a Dattorro-style tank: pre-delay, four Schroeder diffusers,
    an eight line feedback delay network with a fast Walsh-Hadamard mixing
    matrix, per-line damping/low-cut/high-cut filtering and modulated reads.
    Mode 4 adds a granular +1 octave shifter into the network for shimmer.
    Mode 5 convolves the input with the IR bundled in resources/impulses/ and
    falls back to the Studio Room algorithm while that file is missing.

    Real-time contract: every buffer and filter state is allocated in
    initialise(), so applyToBuffer allocates nothing, takes no locks, does no
    file I/O and builds no strings. Mode changes glide the delay line lengths
    instead of reallocating, so switching is click free. The IR is loaded on
    the message thread only.
*/
class StudioReverbPlugin final : public te::Plugin {
public:
    static constexpr int kNumModes = 6;
    static constexpr int kStudioRoomMode = 0;
    static constexpr int kShimmerMode = 4;
    static constexpr int kIrStudioMode = 5;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Studio Reverb"; }
    static juce::ValueTree create();
    static juce::StringArray getModeNames();

    explicit StudioReverbPlugin(te::PluginCreationInfo info);
    ~StudioReverbPlugin() override;

    //==============================================================================
    // te::Plugin overrides

    juce::String getName() const override { return "Studio Reverb"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Reverb"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus Studio Reverb"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }

    bool noTail() override { return false; }
    double getTailLength() const override;

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    //==============================================================================
    // Message-thread helpers (editor / tests)

    /** Harmlessly looks for the bundled impulse response and loads it if found. */
    bool loadBundledImpulseResponse();
    bool hasImpulseResponse() const noexcept { return impulseReady.load(std::memory_order_relaxed); }

    /** The file the IR mode looks for, empty when none of the names exist. */
    static juce::File findBundledImpulseFile();

    /** Current mode after sanitising the parameter value. */
    int getCurrentMode() const;

private:
    //==============================================================================
    static constexpr int kNumLines = 8;
    static constexpr int kNumDiffusers = 4;
    static constexpr float kMaxLineSeconds = 0.20f;
    static constexpr float kMaxPreDelaySeconds = 0.15f;
    static constexpr float kMaxDiffuserSeconds = 0.040f;

    struct Line {
        std::vector<float> buffer;
        int mask = 0;
        int writePos = 0;
        float length = 100.0f;
        float targetLength = 100.0f;
        float lfoPhase = 0.0f;
        float lfoIncrement = 0.0f;
        float dampState = 0.0f;
        float dcState = 0.0f;
        float highCutState = 0.0f;
    };

    struct Diffuser {
        std::vector<float> buffer;
        int mask = 0;
        int writePos = 0;
        int length = 1;
        float gain = 0.6f;
    };

    struct PreDelay {
        std::vector<float> left;
        std::vector<float> right;
        int mask = 0;
        int writePos = 0;
    };

    /** Read head for the +1 octave shimmer feedback. */
    struct Octaver {
        std::vector<float> buffer;
        int mask = 0;
        int writePos = 0;
        float phase = 0.0f;
        float grainSamples = 1024.0f;
    };

    struct RuntimeParams {
        int mode = kStudioRoomMode;
        int algorithmicMode = kStudioRoomMode;
        float preDelaySamples = 0.0f;
        float decaySeconds = 2.0f;
        float sizeNorm = 0.5f;
        float dampingCoeff = 0.5f;
        float lowCutCoeff = 0.0f;
        float highCutCoeff = 1.0f;
        float modDepthSamples = 0.0f;
        float width = 1.0f;
        float dryGain = 1.0f;
        float wetGain = 0.2f;
        bool shimmer = false;
    };

    //==============================================================================
    void prepareBuffers();
    void releaseBuffers();
    void resetState() noexcept;

    void fillRuntimeParams(RuntimeParams& params) const noexcept;
    void updateLineTargets(const RuntimeParams& params) noexcept;

    void processAlgorithmic(float* left, float* right, int numSamples,
                            const RuntimeParams& params) noexcept;
    void processConvolution(float* left, float* right, int numSamples) noexcept;

    static float readInterpolated(const Line& line, float delaySamples) noexcept;
    static void writeLine(Line& line, float value) noexcept;
    static float processAllpass(Diffuser& diffuser, float input) noexcept;
    static float softLimit(float value) noexcept;

    float readPreDelay(const std::vector<float>& buffer, float delaySamples) const noexcept;
    void writePreDelay(std::vector<float>& buffer, float value) noexcept;
    float processOctaver(float input) noexcept;

    void prepareConvolution();
    bool loadImpulseFile(const juce::File& file);

    //==============================================================================
    te::AutomatableParameter::Ptr modeParam;
    te::AutomatableParameter::Ptr preDelayParam;
    te::AutomatableParameter::Ptr decayParam;
    te::AutomatableParameter::Ptr sizeParam;
    te::AutomatableParameter::Ptr dampingParam;
    te::AutomatableParameter::Ptr lowCutParam;
    te::AutomatableParameter::Ptr highCutParam;
    te::AutomatableParameter::Ptr modDepthParam;
    te::AutomatableParameter::Ptr widthParam;
    te::AutomatableParameter::Ptr dryParam;
    te::AutomatableParameter::Ptr wetParam;

    juce::CachedValue<float> modeValue;
    juce::CachedValue<float> preDelayValue;
    juce::CachedValue<float> decayValue;
    juce::CachedValue<float> sizeValue;
    juce::CachedValue<float> dampingValue;
    juce::CachedValue<float> lowCutValue;
    juce::CachedValue<float> highCutValue;
    juce::CachedValue<float> modDepthValue;
    juce::CachedValue<float> widthValue;
    juce::CachedValue<float> dryValue;
    juce::CachedValue<float> wetValue;

    double audioSampleRate = 48000.0;
    int preparedBlockSize = 512;

    std::array<Line, kNumLines> lines;
    std::array<Diffuser, kNumDiffusers> diffusersLeft;
    std::array<Diffuser, kNumDiffusers> diffusersRight;
    PreDelay preDelay;
    Octaver octaver;

    // Scratch wet signal, allocated once in prepareBuffers().
    std::array<std::vector<float>, 2> wetBuffer;
    int wetBufferSize = 0;

    std::array<float, kNumLines> hadamardScratch {};

    juce::dsp::Convolution convolution;
    juce::dsp::ProcessSpec convolutionSpec { 48000.0, 512, 2 };
    std::array<std::vector<float>, 2> convolutionScratch;
    int convolutionScratchSize = 0;

    bool convolutionPrepared = false;
    std::atomic<bool> impulseReady { false };
    bool impulseLoadAttempted = false;
    bool lineLengthsPrimed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioReverbPlugin)
};

} // namespace kantus
