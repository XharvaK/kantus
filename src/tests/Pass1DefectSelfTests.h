#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs regression self-tests covering the 12 defects identified in Parity Pass 2. */
void runPass1DefectSelfTests(AudioSession& session,
                             const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
