#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the arrange parity audit: take lane clicks and menu, scissors hover, narrow
    region moves, fade snapping, marker presses, track name tooltips, notices and failed file drops.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditParityArrangeSelfTests(AudioSession& session,
                                     const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
