#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the look and feel craft audit: the default text scale, tooltip and alert
    sizing and colours, the command palette after a live switch and for a disabled row, and the
    Channel EQ keyboard and undo steps. Returns the number of failed checks; every result is
    reported through the supplied callback. */
int runUxAuditCraftLafSelfTests(AudioSession& session,
                                const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
