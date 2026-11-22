#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless craft checks for the arrange view: hit targets at least 24 px, middle-cut names,
    the automation mode pill width and zoom steps that return to the start. Returns the number of
    failed checks; every result is reported through the supplied callback. */
int runUxAuditCraftArrangeSelfTests(AudioSession& session,
                                    const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
