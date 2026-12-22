#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the ask line, its list, the answer card, the words for what Auris does,
    and the first screen of an empty song. Returns the number of failed checks. */
int runAskLineSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
