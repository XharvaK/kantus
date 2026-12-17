#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Overnight audit 2026-12-17: the composer, stem separation and Hum to Band (U4 and A6 findings). Suite `night-composer`. */
void runNightComposerSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
