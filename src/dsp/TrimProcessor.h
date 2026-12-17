#pragma once

#include "dsp/BypassCrossfade.h"

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>

namespace kantus {

namespace te = tracktion;

/**
    Internal pre-fader static Trim stage.

    The plugin carries one automatable Trim parameter (-24 .. +24 dB). Project
    code inserts it directly before the VolumeAndPanPlugin, so it never consumes
    a user FX slot and never shifts the FX indices the mixer shows. It is hidden
    from the insert list and from plugin.list, and its state is persisted inside
    the normal plugin ValueTree.

    A second, runtime-only Dim Solo gain is applied on top of Trim. Dim Solo
    writes it on the message thread; the audio thread only reads an atomic, so
    the mute/solo graph is never rewritten by hand.
*/
class TrimPlugin final : public te::Plugin {
public:
    static constexpr float kMinTrimDb = -24.0f;
    static constexpr float kMaxTrimDb = 24.0f;

    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Trim"; }

    explicit TrimPlugin(te::PluginCreationInfo info);
    ~TrimPlugin() override;

    juce::String getName() const override { return "Trim"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "Trim"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Kantus pre-fader Trim"; }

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

    /** Static trim in dB, written through the edit undo manager. */
    float getTrimDb() const noexcept { return trimDbAtomic.load(std::memory_order_relaxed); }
    void setTrimDb(float db, juce::UndoManager* um);

    /** Runtime-only Dim Solo attenuation, never persisted and never undoable. */
    float getDimGainDb() const noexcept { return dimGainDb.load(std::memory_order_relaxed); }
    void setDimGainDb(float db) noexcept { dimGainDb.store(juce::jlimit(-60.0f, 0.0f, db), std::memory_order_relaxed); }

    /** Trim in dB including live automation, plus the runtime Dim Solo gain. */
    float getEffectiveGainDb() const noexcept
    {
        const float trim = trimParam != nullptr
                               ? trimParam->getCurrentValue()
                               : trimDbAtomic.load(std::memory_order_relaxed);

        return trim + dimGainDb.load(std::memory_order_relaxed);
    }

    te::AutomatableParameter::Ptr trimParam;

    /** Finds the hidden Trim stage on a track, if one was inserted. */
    static TrimPlugin* findOnTrack(te::Track& track);
    static const TrimPlugin* findOnTrack(const te::Track& track);

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop) override;

private:
    static float sanitizeDb(float value) noexcept;

    juce::CachedValue<float> trimDbValue;
    std::atomic<float> trimDbAtomic { 0.0f };
    std::atomic<float> dimGainDb { 0.0f };

    double audioSampleRate = 48000.0;
    float smoothAlpha = 0.002081f;
    float smoothedGain = 1.0f;
    BypassCrossfade bypassCrossfade;
};

} // namespace kantus
