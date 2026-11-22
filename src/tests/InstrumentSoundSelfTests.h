#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** SFZ engine (choke groups, round robin, one-shot, CC gating, voice pool),
    SoundFont preset lookup and the built-in electric bass. */
void runInstrumentSoundSelfTests(AudioSession& session,
                                 const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
