#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Overnight audit 2026-12-17: analysis and AI tools (A6 findings). Suite `night-analysis`. */
void runNightAnalysisSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
