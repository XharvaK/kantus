#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** P4: repaint and rebuild checks for the Komites player tab, the Komites settings panel and the Control Bar (P4 findings U4-13 to U4-16, U3-12, U4-20). Suite `p4-dock`. */
void runP4DockSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
