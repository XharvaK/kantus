#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the Composer and its bridge: the default entity name and the
    handshake, message growth, the mode pill, the ask card's Enter gate and the folding
    of a tool group. Returns the number of failed checks. */
int runComposerSelfTests (AudioSession& session,
                          const std::function<void (const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
