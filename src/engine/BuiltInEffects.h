#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

/** One selectable built-in effect. */
struct BuiltInEffectInfo {
    juce::String displayName;
    juce::String xmlTypeName;
    juce::String category;
    juce::String shortHint;
};

/** Tracktion Engine's own effects, always available, no third party install. */
const std::vector<BuiltInEffectInfo>& stockEffects();

/** A curated Airwindows subset with clean display names. */
const std::vector<BuiltInEffectInfo>& airwindowsEffects();

/** Kantus studio effects: reverb, tape delay and modulation. */
const std::vector<BuiltInEffectInfo>& kantusEffects();

/** Kantus MIDI effects: arpeggiator, chord trigger and transposer. */
const std::vector<BuiltInEffectInfo>& kantusMidiEffects();

/** Resolves an id from either list. Returns nullptr for an unknown id. */
const BuiltInEffectInfo* findBuiltInEffect(const juce::String& xmlTypeName);

/** Stock chain presets, inserted in order on one track. */
struct StockChainPreset {
    juce::String name;
    juce::String description;
    std::vector<juce::String> xmlTypeNames;
};

const std::vector<StockChainPreset>& stockChainPresets();

namespace effects {

/** Delay length in milliseconds for a note division at a tempo. Supports 1/1 to 1/32, T and . suffixes. */
double delayLengthMsForDivision(double bpm, const juce::String& division);

/** Applies tempo sync to a Tracktion Delay by writing its length in ms, without touching its DSP. */
bool applyDelaySync(tracktion::DelayPlugin& delay, double bpm, const juce::String& division);

} // namespace effects

} // namespace kantus
