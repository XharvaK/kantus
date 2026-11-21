#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs the craft check self-tests. Returns the number of failed checks. */
int runCraftCheckSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
