#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless craft checks for the main window: arrange minimums, the bottom dock splitter, the
    control bar More menu, hit targets, keyboard order and the bounce notices. Returns the number
    of failed checks; every result is reported through the supplied callback. */
int runUxAuditCraftMainSelfTests(AudioSession& session,
                                 const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
