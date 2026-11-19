#pragma once

#include "engine/AudioSession.h"

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

/** Session safety self-tests: autosave, atomic writes, recovery, dirty state,
    undo depth and redo behaviour. Runs headless on the message thread. */
void runSessionSafetySelfTests(AudioSession& session,
                               const juce::File& testRoot,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
