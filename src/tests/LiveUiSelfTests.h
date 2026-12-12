#pragma once

#include <functional>

#include <juce_core/juce_core.h>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L2: the live-ui suite. The UI model (words, glyphs, percentages, role toggles,
    listen rows, take rows, preset groups, knob map, Shift+R, settings fields) and the dock
    editor view driven through its test seams against the fake engine. No window opens. */
void runLiveUiSelfTests (AudioSession& session, const std::function<void (const juce::String&, bool)>& check);

} // namespace kantus::tests
