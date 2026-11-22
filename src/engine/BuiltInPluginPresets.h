#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/** One parameter value inside a built-in preset, in the parameter's own units (not normalised). */
struct BuiltInPresetValue {
    const char* paramID = "";
    float value = 0.0f;
};

/** A named set of parameter values for a Tracktion built-in effect. */
struct BuiltInPluginPreset {
    const char* name = "";
    const char* category = "";
    std::vector<BuiltInPresetValue> values;
};

/** Code-defined presets for Tracktion built-in effects, keyed by plugin xmlTypeName. */
class BuiltInPluginPresets final {
public:
    /** Returns the presets for an xmlTypeName, or an empty list when the effect has none. */
    static const std::vector<BuiltInPluginPreset>& getPresets(const juce::String& xmlTypeName);
};

} // namespace kantus
