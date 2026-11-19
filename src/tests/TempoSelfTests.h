#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>

namespace kantus::tests {

namespace te = tracktion;

/** Runs the tempo and time signature self-tests against a private Edit. */
void runTempoSelfTests(te::Engine& engine, const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
