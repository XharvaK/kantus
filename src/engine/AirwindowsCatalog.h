#pragma once

#include "engine/BuiltInEffects.h"

#include <vector>

namespace kantus {

/**
    One curated Airwindows effect.

    id is the Tracktion plugin type, so a row can create its plugin directly. category is a
    Logic-style group. approved stays false until the Owner approves the row; the effect
    picker and the capability export show approved rows only.
*/
struct AirwindowsEffectInfo {
    juce::String id;
    juce::String displayName;
    juce::String category;
    bool approved = false;
    juce::String shortHint;
};

/** The thirty effects proposed in plan 22 section 5.1, in that order. Static storage. */
const std::vector<AirwindowsEffectInfo>& airwindowsCatalog();

/** The row for an id (a Tracktion xml type name), or nullptr. */
const AirwindowsEffectInfo* findAirwindowsEffect(const juce::String& id);

/** Picker entries for the approved rows only. Empty until the Owner approves the catalogue. */
std::vector<BuiltInEffectInfo> approvedAirwindowsEffects();

} // namespace kantus
