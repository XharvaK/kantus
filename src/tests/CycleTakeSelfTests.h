#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs the W4 cycle strip and take folder self-tests. */
void runCycleTakeSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
