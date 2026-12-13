#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** P4: repaint and rebuild checks for the Composer pane's streamed transcript (P4 findings U1-01, U1-02, U-02). Suite `p4-composer`. */
void runP4ComposerSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
