#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** One parameter value inside a built-in preset, in the parameter's own units (not normalised). */
struct BuiltInPresetValue {
    const char* paramID = "";
    float value = 0.0f;
};

/** A named set of parameter values for an automatable built-in plugin. */
struct BuiltInPluginPreset {
    const char* name = "";
    const char* category = "";
    std::vector<BuiltInPresetValue> values;
};

/** Named preset metadata usable across both automatable and direct-API Kantus DSP plugins. */
struct NamedPresetMeta {
    juce::String name;
    juce::String category;
};

/** Code-defined presets for all 16 native Kantus built-in effects, keyed by plugin xmlTypeName. */
class BuiltInPluginPresets final {
public:
    /** Returns the parameter presets for an automatable plugin xmlTypeName. */
    static const std::vector<BuiltInPluginPreset>& getPresets(const juce::String& xmlTypeName);

    /** Returns every preset name + category for ANY built-in plugin (including Channel EQ,
        Channel Dynamics, Master Limiter, Utility & Tuner, and all automatable plugins). */
    static std::vector<NamedPresetMeta> listPresetMeta(const juce::String& xmlTypeName);

    /** Applies a named preset to any built-in plugin inside one undo step (optional). */
    static bool applyPreset(te::Plugin& plugin, const juce::String& presetName, bool createUndoTransaction = true);

    /** Whether the named Channel Dynamics preset turns its gate on. False when no preset has that name. */
    static bool channelDynamicsPresetGate(const juce::String& presetName, bool& gateEnabled);
};

} // namespace kantus
