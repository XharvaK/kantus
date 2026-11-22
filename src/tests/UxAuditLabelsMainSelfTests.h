#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the main window labels and discoverability: LCD captions that are words,
    registry shortcut hints and the Bounce label, glossary wording across the window, the Library
    Preview, filters, keyboard reach and Clear search, file drop interest, and the agent Allow Write
    confirmation and Revoke and Stop. Returns the number of failed checks; every result is reported
    through the supplied callback. */
int runUxAuditLabelsMainSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
