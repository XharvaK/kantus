#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Native SoundFont 2 loader tests: parser, preset decoding, loop playback. */
void runSoundFontSelfTests(AudioSession& session,
                           const juce::File& testRoot,
                           const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
