#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for hold to talk: the key, what is written down, and that nothing said to Auris
    ends up in the song. Returns the number of failed checks. */
int runSpokenRequestSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
