#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the confirmations on actions that cannot be undone: Install Free Plugins in
    Essentials, Delete in the Notes pane, and the Essentials button labels.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditSafetySelfTests(AudioSession& session,
                              const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
