#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** The suite "damaged-files": SoundFonts, SFZ kits, WAV and MIDI files with a few things broken in
    them, hundreds of times. They may load or not, but Kantus goes on and no sound is broken. */
void runDamagedFilesSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
