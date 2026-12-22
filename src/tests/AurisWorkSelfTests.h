#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** What a request of Auris's does to the song and how it is told: one Undo, the card, the marks in
    the timeline, "Hear it before", deletions that ask first, and the Undo History window. */
int runAurisWorkSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
