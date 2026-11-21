#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the arrange audit: drag modes, marker and region selection, automation
    scope, marquee copy and tool names. Returns the number of failed checks; every result is
    reported through the supplied callback. */
int runUxAuditArrangeSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
