#pragma once

#include <functional>
#include <juce_core/juce_core.h>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Phase 1 studio polish: plugin editor layout, region mute, and multi-track section arranging. */
void runStudioPolishSelfTests(AudioSession& session,
                              const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
