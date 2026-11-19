#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs the W0 hotfix wave self-tests. */
void runW0SelfTests(AudioSession& session,
                    const juce::File& testRoot,
                    const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
