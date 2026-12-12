#pragma once

#include <functional>

#include <juce_core/juce_core.h>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L2 (part of the live-ui suite): the arrange area: Komites track headers
    (role glyphs, style line, state word), the capturing pass and kept takes, and the New Tracks
    Komites tile with its preset picker. No window opens. */
void runLiveUiArrangeSelfTests (AudioSession& session, const std::function<void (const juce::String&, bool)>& check);

} // namespace kantus::tests
