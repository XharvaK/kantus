#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for piano roll gesture parity with Logic: right-click menus, Escape during a drag,
    double-click, Shift-click and Shift-drag selection, and undo steps for cancelled and committed gestures.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditParityPianoSelfTests(AudioSession& session,
                                   const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
