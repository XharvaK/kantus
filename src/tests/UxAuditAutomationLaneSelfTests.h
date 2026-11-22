#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the automation lane audit: plugin parameter identity, the parameter menu,
    live appearance switching in the arrange view and the catch button tooltip. Returns the number
    of failed checks; every result is reported through the supplied callback. */
int runUxAuditAutomationLaneSelfTests(AudioSession& session,
                                      const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
