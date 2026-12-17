#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Overnight audit 2026-12-17: audio to MIDI, chord detection, tempo and analysis threading (A6 findings). Suite `night-a2m`. */
void runNightA2mSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
