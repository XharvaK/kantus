#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Overnight audit 2026-12-17: the arrange timeline, the audio editor and the list editors (U2 findings). Suite `night-arrange`. */
void runNightArrangeSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
