#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Overnight audit 2026-12-17, wave F4: audio session, recording and freeze (A1 findings). Suite `night-session`. */
void runNightSessionSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
