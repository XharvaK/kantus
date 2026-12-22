#pragma once

#include "dsp/BypassCrossfade.h"
#include "dsp/MasteringChain.h"

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>

namespace kantus {

namespace te = tracktion;

/** Built-in Channel Dynamics Tracktion Engine plugin: Noise Gate + Soft-Knee Compressor + Brickwall Safety Limiter.

    The plugin has a stereo key input (input channels 2 and 3) when another track or aux is wired
    to it as a sidechain source. The key drives the gate and compressor detectors; the limiter
    always protects the program output. With no key input the plugin runs exactly the original
    two-channel path, so the D-05 render-hash goldens stay bit-identical.
*/
class ChannelDynamicsPlugin final : public te::Plugin {
public:
    /** Parameter ranges and defaults, shared by the processor's own clamps and the editors. */
    struct Limits {
        static constexpr float minGateThresholdDb = -80.0f;
        static constexpr float maxGateThresholdDb = 0.0f;
        static constexpr float defaultGateThresholdDb = -48.0f;

        static constexpr float minThresholdDb = -60.0f;
        static constexpr float maxThresholdDb = 0.0f;
        static constexpr float defaultThresholdDb = -18.0f;

        static constexpr float minRatio = 1.0f;
        static constexpr float maxRatio = 20.0f;
        static constexpr float defaultRatio = 3.0f;

        static constexpr float minAttackMs = 0.1f;
        static constexpr float maxAttackMs = 200.0f;
        static constexpr float defaultAttackMs = 10.0f;

        static constexpr float minReleaseMs = 10.0f;
        static constexpr float maxReleaseMs = 1000.0f;
        static constexpr float defaultReleaseMs = 120.0f;

        static constexpr float minMakeupDb = -12.0f;
        static constexpr float maxMakeupDb = 24.0f;
        static constexpr float defaultMakeupDb = 0.0f;

        static constexpr float minCeilingDb = -12.0f;
        static constexpr float maxCeilingDb = 0.0f;
        static constexpr float defaultCeilingDb = -1.0f;

        static constexpr bool defaultGateEnabled = false;
        static constexpr bool defaultCompEnabled = true;
        static constexpr bool defaultLimiterEnabled = false;
    };

    struct Params {
        bool gateEnabled = Limits::defaultGateEnabled;
        float gateThresholdDb = Limits::defaultGateThresholdDb;

        bool compEnabled = Limits::defaultCompEnabled;
        float thresholdDb = Limits::defaultThresholdDb;
        float ratio = Limits::defaultRatio;
        float attackMs = Limits::defaultAttackMs;
        float releaseMs = Limits::defaultReleaseMs;
        float makeupDb = Limits::defaultMakeupDb;

        // K2 (report 58): off by default. Every Komites lane carried this brickwall at -1 dB
        // behind a -5 dB lane trim, so 20 of 92 audit stems peaked at exactly -6.000 dBFS with
        // their transients shaved. The master keeps its own safety limiter; a patch opts in.
        bool limiterEnabled = Limits::defaultLimiterEnabled;
        float ceilingDb = Limits::defaultCeilingDb;
    };

    explicit ChannelDynamicsPlugin(te::PluginCreationInfo info);
    ~ChannelDynamicsPlugin() override;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Channel Dynamics"; }

    // te::Plugin overrides
    juce::String getName() const override { return "Channel Dynamics"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Dynamics"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Channel Dynamics Plugin"; }

    int getNumOutputChannelsGivenInputs(int numInputChannels) override
    {
        return juce::jlimit(1, 2, numInputChannels);
    }

    /** One stereo input bus plus the two key channels a sidechain source feeds. The key is
        declared here (as the engine's own Compressor does) so the graph builder routes the
        source track into channels 2 and 3. */
    void getChannelNames(juce::StringArray* ins, juce::StringArray* outs) override;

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

    // Thread-safe parameter accessors
    Params getParams() const noexcept;
    void setParams(const Params& params);

    bool getGateEnabled() const noexcept { return gateEnabled.load(std::memory_order_relaxed); }
    bool isGateEnabled() const noexcept { return getGateEnabled(); }
    void setGateEnabled(bool shouldEnable);

    float getGateThresholdDb() const noexcept { return gateThresholdDb.load(std::memory_order_relaxed); }
    void setGateThresholdDb(float db);

    bool getCompEnabled() const noexcept { return compEnabled.load(std::memory_order_relaxed); }
    bool isCompEnabled() const noexcept { return getCompEnabled(); }
    void setCompEnabled(bool shouldEnable);

    float getThresholdDb() const noexcept { return thresholdDb.load(std::memory_order_relaxed); }
    void setThresholdDb(float db);

    float getRatio() const noexcept { return ratio.load(std::memory_order_relaxed); }
    void setRatio(float r);

    float getAttackMs() const noexcept { return attackMs.load(std::memory_order_relaxed); }
    void setAttackMs(float ms);

    float getReleaseMs() const noexcept { return releaseMs.load(std::memory_order_relaxed); }
    void setReleaseMs(float ms);

    float getMakeupDb() const noexcept { return makeupDb.load(std::memory_order_relaxed); }
    void setMakeupDb(float db);

    bool getLimiterEnabled() const noexcept { return limiterEnabled.load(std::memory_order_relaxed); }
    bool isLimiterEnabled() const noexcept { return getLimiterEnabled(); }
    void setLimiterEnabled(bool shouldEnable);

    float getCeilingDb() const noexcept { return ceilingDb.load(std::memory_order_relaxed); }
    void setCeilingDb(float db);

    /** Returns current combined compressor + limiter gain reduction in dB (>= 0.0f; e.g. 6.0f = 6 dB reduction). */
    float getGainReductionDb() const noexcept { return gainReductionDb.load(std::memory_order_relaxed); }

    /** Test-only switch for the P08 tolerance test: run the pre-P08 per-sample
        dB path so the new linear-threshold path can be compared sample by sample.
        The application always runs the new path. */
    void setLegacyMeteringPathForTest(bool useLegacy) noexcept
    {
        legacyMeteringPathForTest.store(useLegacy, std::memory_order_relaxed);
    }

    bool isLegacyMeteringPathForTest() const noexcept
    {
        return legacyMeteringPathForTest.load(std::memory_order_relaxed);
    }

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop) override;

private:
    void writeAllToValueTree(juce::UndoManager* um);
    void loadFromValueTree(const juce::ValueTree& sourceTree);
    void setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um);

    // Atomic parameters
    std::atomic<bool> gateEnabled { Limits::defaultGateEnabled };
    std::atomic<float> gateThresholdDb { Limits::defaultGateThresholdDb };

    std::atomic<bool> compEnabled { Limits::defaultCompEnabled };
    std::atomic<float> thresholdDb { Limits::defaultThresholdDb };
    std::atomic<float> ratio { Limits::defaultRatio };
    std::atomic<float> attackMs { Limits::defaultAttackMs };
    std::atomic<float> releaseMs { Limits::defaultReleaseMs };
    std::atomic<float> makeupDb { Limits::defaultMakeupDb };

    std::atomic<bool> limiterEnabled { Limits::defaultLimiterEnabled };
    std::atomic<float> ceilingDb { Limits::defaultCeilingDb };

    std::atomic<float> gainReductionDb { 0.0f };

    // Audio-thread DSP state (never accessed from other threads while processing)
    double audioSampleRate = 48000.0;
    float cachedLimReleaseCoeff = 0.0f;
    float cachedGateAttackCoeff = 0.0f;
    float cachedGateReleaseCoeff = 0.0f;
    float cachedSmoothCoeff = 0.0f;
    int cachedGateHoldSamples = 1;

    // Cached parameter-derived coefficients (recomputed only when raw atomics change).
    bool paramCacheValid = false;
    float lastGateThreshDb = 0.0f;
    float lastCompThreshDb = 0.0f;
    float lastCompRatio = 1.0f;
    float lastCompAttackMs = 10.0f;
    float lastCompReleaseMs = 100.0f;
    float lastMakeupDb = 0.0f;
    float lastCeilingDb = 0.0f;
    float cachedGateOpenLinear = 0.0f;
    float cachedGateCloseLinear = 0.0f;
    float cachedCompSlope = 0.0f;
    float cachedCompAttackCoeff = 0.0f;
    float cachedCompReleaseCoeff = 0.0f;
    float cachedMakeupLinear = 1.0f;
    float cachedCompKneeStartLinear = 0.0f;
    float cachedLimCeilingLin = 1.0f;
    float cachedLimAttackCoeff = 0.0f;

    float gateGain = 1.0f;
    bool gateIsOpen = false;
    int gateHoldCounter = 0;

    float compGrDb = 0.0f;
    float compHoldGrDb = 0.0f; // the held peak reduction, before the attack smoothing
    float limiterEnv = 0.0f;

    // Per-sample parameter and enable smoothing (10 ms, primed to the current values in reset).
    float compEnableMix = Limits::defaultCompEnabled ? 1.0f : 0.0f;
    float makeupGainSmoothed = 1.0f;
    float compThreshDbSmoothed = Limits::defaultThresholdDb;
    float compSlopeSmoothed = 1.0f - (1.0f / Limits::defaultRatio);
    float compKneeStartLinearSmoothed = 0.0f;
    float gateOpenDbSmoothed = Limits::defaultGateThresholdDb;
    float gateCloseDbSmoothed = Limits::defaultGateThresholdDb - 3.0f;
    float gateOpenLinearSmoothed = 0.0f;
    float gateCloseLinearSmoothed = 0.0f;
    float limiterCeilingSmoothed = 0.0f;

    /** Test-only: see setLegacyMeteringPathForTest. Read once per block. */
    std::atomic<bool> legacyMeteringPathForTest { false };

    bool updatingValueTree = false;
    BypassCrossfade bypassCrossfade;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelDynamicsPlugin)
};

} // namespace kantus
