#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/**
    Headless checks for the W3b command wiring: every required action is a named
    registry command with a stable id, a default key and a headless invocation path.
    Dialogs are observed through the request harness, never opened as modals.
*/
void runCommandWiringSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
