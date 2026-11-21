#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the command palette, Undo History, Notes, Bounce and Chord Editor fixes.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditDialogsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
