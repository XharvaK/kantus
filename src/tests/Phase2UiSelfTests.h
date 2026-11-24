#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/**
    Phase 2 UI self-tests: the New Tracks sheet's four kinds and its Create gate, the Musical
    Typing palette's note pair, octave shift, velocity clamp and sustain, and the audio region
    editor's gain and fades against a real inserted wave clip.

    Everything runs headlessly: no component is added to the desktop and no dialog is opened.
*/
void runPhase2UiSelfTests(AudioSession& session,
                          const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
