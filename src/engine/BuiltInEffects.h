#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** One selectable built-in effect in the zero-duplication Logic-style Kantus catalog. */
struct BuiltInEffectInfo {
    juce::String displayName;
    juce::String xmlTypeName;
    juce::String category;
    juce::String shortHint;
    /** Optional initial parameter override on menu/search insert (e.g., Studio Modulation mode). */
    juce::String initialParamId;
    float initialParamValue = 0.0f;
};

/** All 13 curated native audio effects (EQ, Dynamics, Filter, Reverb, Delay, Modulation,
    Saturation, Pitch, Imaging, Metering, Utility). Zero legacy duplicates. */
const std::vector<BuiltInEffectInfo>& kantusEffects();

/** All 8 MIDI effects (Arpeggiator, Chord Trigger, MIDI Transposer, Note Repeater,
    Randomizer, Velocity Processor, Modifier, Modulator). */
const std::vector<BuiltInEffectInfo>& kantusMidiEffects();

/** Combined 21-plugin native audio + MIDI effect suite. */
const std::vector<BuiltInEffectInfo>& allNativeEffects();

/** The four Tracktion built-in effects exposed under the Tracktion group (plan 22, F-06).
    Tracktion Reverb, Delay, Compressor and Equaliser stay out: Studio Reverb, Tape Delay,
    Channel Dynamics and Channel EQ cover them. */
const std::vector<BuiltInEffectInfo>& tracktionEffects();

/** Everything the effect picker offers: the native suite, the Tracktion group and the
    approved Airwindows rows. Unapproved Airwindows rows never appear here. */
const std::vector<BuiltInEffectInfo>& effectPickerCatalog();

/** Resolves an id from the native audio/MIDI catalog. Returns nullptr for unknown ids. */
const BuiltInEffectInfo* findBuiltInEffect(const juce::String& xmlTypeName);

/** Creates a Kantus MIDI effect by type name without going through the plugin cache.
    This is the shared creation point for the MIDI FX picker, patches and headless callers,
    so a new MIDI effect is reachable even before the host registers its type.
    Returns nullptr for an unknown or non-MIDI type. */
te::Plugin::Ptr createKantusMidiEffect(te::Edit& edit, const juce::String& xmlTypeName);

/** Native FX chain presets, inserted in order on one track. */
struct StockChainPreset {
    juce::String name;
    juce::String description;
    std::vector<juce::String> xmlTypeNames;
};

const std::vector<StockChainPreset>& stockChainPresets();

/** Loads a WAV or FLAC impulse response into a Tracktion Impulse Response plugin as one
    undo step labelled "Load Impulse Response". Returns false with a reason in error. */
bool loadImpulseResponseFile(te::Plugin& plugin, const juce::File& file, juce::String* error);

} // namespace kantus
