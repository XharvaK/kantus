#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/** One step of a stock effect chain, in insertion order.
    parameters holds descriptive values keyed by name, not Tracktion parameter ids;
    they document the intended setting and nothing applies them automatically.
    Insertion stays in ChannelStripComponent and PluginHostManager. */
struct EffectChainStep {
    juce::String xmlTypeName;
    juce::String purpose;
    juce::var parameters;
};

/** The M2a "Vocal" stock chain: EQ, compressor, reverb send, delay send.
    The type names match the "Vocal" entry in stockChainPresets(). */
const std::vector<EffectChainStep>& vocalChainSteps();

} // namespace kantus
