#pragma once

#include <juce_core/juce_core.h>

namespace kantus::auris_settings {

/** Auris may change the song. On until the owner turns it off: one Undo takes a request back. */
bool mayChange(const juce::File& settingsFile);
bool setMayChange(const juce::File& settingsFile, bool shouldAllow);

/** Buttons beside the ask line for what to do next. On until the owner turns them off. */
bool suggestsNext(const juce::File& settingsFile);
bool setSuggestsNext(const juce::File& settingsFile, bool shouldSuggest);

} // namespace kantus::auris_settings
