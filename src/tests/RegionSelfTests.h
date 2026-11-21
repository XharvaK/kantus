#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs the region parameter (Region inspector) self-tests. */
void runRegionSelfTests(AudioSession& session,
                        const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
