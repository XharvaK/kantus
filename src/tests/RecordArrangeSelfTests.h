#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Runs the M1 record and arrange self-tests. */
void runRecordArrangeSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
