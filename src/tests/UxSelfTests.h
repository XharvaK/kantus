#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the discoverability and theme pass (menu bar, tooltips, focus, contrast).
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxSelfTests(AudioSession& session,
                   const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
