#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks that surfaces follow a live Dark to Light appearance switch. Each component is
    built with Dark, switched in place to Light, rendered, and compared with a fresh Light instance.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditAppearanceSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
