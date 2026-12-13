#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Old Session Player regions open as plain MIDI, and Hum to Band creates Komites players. */
void runRetireLoadSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
