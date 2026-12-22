#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the buttons beside the ask line: what they offer after which work, and when
    they stay away. Returns the number of failed checks. */
int runNextStepsSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
