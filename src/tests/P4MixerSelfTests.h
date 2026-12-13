#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** P4: repaint and rebuild checks for the mixer, channel strips and meters (P4 findings). Suite `p4-mixer`. */
void runP4MixerSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
