#pragma once

#include "dsp/BypassCrossfade.h"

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
    runs the Studio Room tank until that impulse response is in the convolution.

    Real-time contract: every buffer is allocated in initialise(), so
    applyToBuffer allocates nothing, takes no locks, does no file I/O and builds
    no strings. Two complete tanks exist so a mode change, or the switch to the
    impulse response, crossfades over 20 ms: the outgoing path keeps running
    until the fade ends, then it is dropped. Delay lengths glide per sample and
    are read at fractional positions. Gains and widths are smoothed per sample.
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

    bool shouldSanitiseOutput() const noexcept override { return false; }
    bool canProcessBypassedInternally() const noexcept override { return true; }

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
    double getLatencySeconds() override;

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

    //==============================================================================
    // Impulse response (mode 5)

    /** Queues the bundled impulse response for the convolution, once. The load runs on JUCE's
        background thread, so this is safe on the audio thread too. Returns false when no file was
        found at initialise() or the convolution is not prepared yet. */
    bool loadBundledImpulseResponse();

    /** True once the convolution has installed the impulse response on the audio thread. */
    bool hasImpulseResponse() const noexcept { return impulseReady.load(std::memory_order_relaxed); }
    bool isImpulseResponseReady() const noexcept { return impulseReady.load(std::memory_order_acquire); }

    /** For headless renders only: call from the message thread after initialise() and before
        the first block, while no block is rendering this instance. JUCE's prepare() installs a
        finished background load, so this polls until the convolution holds the impulse response
        or the timeout passes. Returns true when it does. */
    bool waitForImpulseResponse(int timeoutMs);

    /** The file the IR mode looks for, empty when none of the names exist. */
    static juce::File findBundledImpulseFile();

    /** Current mode after sanitising the parameter value. */
    int getCurrentMode() const;

    /** Test hook: runs the Shimmer +1 octave granulator over a mono block with a fresh buffer,
        writing one output sample per input sample. Allocates on the calling thread. */
    static void runOctaverForTest(const float* input, float* output, int numSamples, double sampleRate) noexcept;

private:
    //==============================================================================
    static constexpr int kNumLines = 8;
    static constexpr int kNumDiffusers = 4;
    static constexpr int kNumTanks = 2;
    static constexpr float kMaxLineSeconds = 0.20f;
    static constexpr float kMaxPreDelaySeconds = 0.15f;
    static constexpr float kMaxDiffuserSeconds = 0.040f;
    static constexpr float kLengthGlideSeconds = 0.05f;   ///< delay lines and diffusers
    static constexpr float kGainSmoothSeconds = 0.01f;    ///< mix, width, decay and mod depth
    static constexpr float kCutoffSmoothSeconds = 0.02f;  ///< damping, low cut and high cut (octaves)
    static constexpr float kCrossfadeSeconds = 0.02f;     ///< mode and IR switches
    /// The convolution's default impulse is one sample, so one sample means "nothing loaded".
    static constexpr int kIdentityIrSize = 1;
    /** How long an offline render's initialise waits for the impulse response. */
    static constexpr int kOfflineRenderIrWaitMs = 2000;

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
        /** The feedback gain and the inputs it was computed from. A slope of 1 never occurs (it is negative). */
        float gain = 0.0f;
        float gainSlope = 1.0f;
        float gainLength = -1.0f;
    };

    struct Diffuser {
        std::vector<float> buffer;
        int mask = 0;
        int writePos = 0;
        float length = 1.0f;
        float targetLength = 1.0f;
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
        float invGrainSamples = 1.0f / 1024.0f;
    };

    /** One complete algorithmic reverb, fixed to one mode. */
    struct Tank {
        std::array<Line, kNumLines> lines;
        std::array<Diffuser, kNumDiffusers> diffusersLeft;
        std::array<Diffuser, kNumDiffusers> diffusersRight;
        PreDelay preDelay;
        Octaver octaver;
        std::array<float, kNumLines> hadamardScratch {};
        int mode = kStudioRoomMode;
        /// False after a reset or a start: the first block snaps the lengths to their targets.
        bool primed = false;
        /// An incoming tank starts empty. Its input fades in on the smoothstep curve over
        /// inputFadeLength samples, so the input's abrupt start is not echoed after the crossfade.
        int inputFadeDone = 0;
        int inputFadeLength = 0;
    };

    struct RuntimeParams {
        int mode = kStudioRoomMode;
        float preDelaySamples = 0.0f;
        float decaySeconds = 2.0f;
        float sizeNorm = 0.5f;
        float dampingHz = 9000.0f;
        float lowCutHz = 30.0f;
        float highCutHz = 18000.0f;
        float dampingCoeff = 0.5f;
        float lowCutCoeff = 0.0f;
        float highCutCoeff = 1.0f;
        float modDepthSamples = 0.0f;
        float width = 1.0f;
        float dryGain = 1.0f;
        float wetGain = 0.2f;
    };

    /** What one block renders: the convolution, or the algorithmic tank in a given mode. */
    struct Path {
        bool convolution = false;
        int mode = kStudioRoomMode;

        bool operator== (const Path& other) const noexcept
        {
            return convolution == other.convolution && (convolution || mode == other.mode);
        }

        bool operator!= (const Path& other) const noexcept { return ! (*this == other); }
    };

    /** One-pole smoother. fillGains advances it once per sample. */
    struct Smoothed {
        float current = 0.0f;
        float target = 0.0f;
        float coefficient = 1.0f;
    };

    //==============================================================================
    void prepareBuffers();
    void resetTank(Tank& tank) noexcept;
    void resetState() noexcept;
    void prepareConvolution();

    void fillRuntimeParams(RuntimeParams& params) const noexcept;
    void setSmoothingTargets(RuntimeParams& params) noexcept;
    void updateTankTargets(Tank& tank, const RuntimeParams& params) noexcept;
    void choosePath(const RuntimeParams& params) noexcept;
    void switchPath(Path desired, bool fade) noexcept;
    bool updateImpulseReadiness() noexcept;
    void fillGains(int numSamples, const RuntimeParams& params) noexcept;

    void renderBlock(float* left, float* right, int numSamples, const RuntimeParams& params) noexcept;
    void renderPath(const Path& path, int tankIndex, float* left, float* right,
                    int numSamples, const RuntimeParams& params) noexcept;
    void processAlgorithmic(Tank& tank, float* left, float* right, int numSamples,
                            const RuntimeParams& params) noexcept;
    void processConvolution(float* left, float* right, int numSamples) noexcept;
    void feedConvolutionSilence(int numSamples) noexcept;

    /** Hermite read `delaySamples` behind writePos; the delay must be at least 3. */
    static float readHermite(const float* buffer, int mask, int writePos, float delaySamples) noexcept;
    /** Linear read `delaySamples` behind writePos, for delays of at most mask - 1. */
    static float readLinear(const float* buffer, int mask, int writePos, float delaySamples) noexcept;
    static float processAllpass(Diffuser& diffuser, float input, float glide) noexcept;
    static float softLimit(float value) noexcept;
    static float processOctaver(Octaver& octaver, float input) noexcept;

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

    float lengthCoefficient = 1.0f;     ///< 50 ms one-pole, for line and diffuser lengths
    int crossfadeLength = 960;          ///< 20 ms in samples
    int convolutionInputFadeDone = 0;   ///< the convolution's input fade-in after a switch to IR mode
    int convolutionInputFadeLength = 0;
    int crossfadeDone = 0;
    bool crossfading = false;
    bool hasActivePath = false;
    bool smoothersPrimed = false;

    std::array<Tank, kNumTanks> tanks;
    int activeTank = 0;
    int outgoingTank = 1;
    Path activePath;
    Path outgoingPath;

    Smoothed dryGainSmooth;
    Smoothed wetGainSmooth;
    Smoothed widthSmooth;
    Smoothed decaySmooth;
    Smoothed dampingOctSmooth;
    Smoothed lowCutOctSmooth;
    Smoothed highCutOctSmooth;
    Smoothed modDepthSmooth;
    Smoothed preDelaySmooth;

    float lastDampingTargetHz = -1.0f;
    float lastLowCutTargetHz = -1.0f;
    float lastHighCutTargetHz = -1.0f;
    float lastDampingCoeff = 0.5f;
    float lastLowCutCoeff = 0.0f;
    float lastHighCutCoeff = 1.0f;

    // Chunk scratch, allocated once in prepareBuffers().
    int wetBufferSize = 0;
    std::vector<float> gainDry;
    std::vector<float> gainWet;
    std::vector<float> gainWidth;
    std::vector<float> gainDecay;
    std::vector<float> coeffDamping;
    std::vector<float> coeffLowCut;
    std::vector<float> coeffHighCut;
    std::vector<float> gainModDepth;
    std::vector<float> preDelayValues;
    std::vector<float> monoRight;
    std::array<std::vector<float>, 2> fadeScratch;

    juce::dsp::Convolution convolution;
    juce::dsp::ProcessSpec convolutionSpec { 48000.0, 512, 2 };
    std::array<std::vector<float>, 2> convolutionScratch;
    int convolutionScratchSize = 0;

    bool convolutionPrepared = false;
    std::atomic<bool> impulseReady { false };
    std::atomic<bool> irLoadIssued { false };
    std::atomic<int> convolutionLatencySamples { 0 };
    bool irFileAvailable = false;
    juce::File irFile;
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioReverbPlugin)
};

} // namespace kantus
