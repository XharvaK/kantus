#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

using CheckFn = std::function<void(const juce::String&, bool)>;

void runM2SelfTests(AudioSession& session,
                    const juce::File& testRoot,
                    const CheckFn& check);

} // namespace kantus::tests
