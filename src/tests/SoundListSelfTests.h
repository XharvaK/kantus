#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

/** Magenta's sounds: the list, the saved ones, listening to one, and giving a player another. */
void runSoundListSelfTests (const std::function<void (const juce::String&, bool)>& check);

} // namespace kantus::tests
