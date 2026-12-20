#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

/** Shift+R for your own playing: what was played lands where it was heard. */
void runLastTakeSelfTests (const std::function<void (const juce::String&, bool)>& check);

} // namespace kantus::tests
