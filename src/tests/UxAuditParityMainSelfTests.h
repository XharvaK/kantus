#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the Logic parity pass on the main window and mixer: in-place strip rename,
    Search FX without a modal window, and Record Settings as a call-out that applies at once.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditParityMainSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
