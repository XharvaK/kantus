#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

using CheckFn = std::function<void(const juce::String&, bool)>;

/** Command registry, menu model, contrast and token-discipline tests. */
void runUiSelfTests(const CheckFn& check);

} // namespace kantus::tests
