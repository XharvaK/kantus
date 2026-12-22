#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

/** The step grid: drum rows, keys, starting beats, painting, the pattern window and its commands. */
void runStepGridSelfTests(const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
