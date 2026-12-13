#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** P4: repaint and rebuild checks for the arrange area and timeline (P4 findings U-*). Suite `p4-arrange`. */
void runP4ArrangeSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
