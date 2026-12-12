#pragma once

#include <functional>

#include <juce_core/juce_core.h>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L2 (part of the live-ui suite): the main window: the dock's Player tab on a Komites
    player, the Komites Live pill, Shift+R, the Launchkey knobs and the settings page. No window opens. */
void runLiveUiMainSelfTests (AudioSession& session, const std::function<void (const juce::String&, bool)>& check);

} // namespace kantus::tests
