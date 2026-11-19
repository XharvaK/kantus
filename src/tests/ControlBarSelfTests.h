#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs the Logic-faithful control bar rework self-tests (layout, centring, LCD, customize). */
void runControlBarSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
