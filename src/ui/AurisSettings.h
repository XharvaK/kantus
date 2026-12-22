#pragma once

#include <juce_core/juce_core.h>

namespace kantus::auris_settings {

/** Auris may change the song. On until the owner turns it off: one Undo takes a request back. */
bool mayChange(const juce::File& settingsFile);
bool setMayChange(const juce::File& settingsFile, bool shouldAllow);

} // namespace kantus::auris_settings
