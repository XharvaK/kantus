#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the main window audit: shortcut map, Edit menu focus, notices,
    the keyboard shortcut sheet, master volume and command enable states.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditMainSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
