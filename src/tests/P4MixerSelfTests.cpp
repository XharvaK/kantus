#include "tests/P4MixerSelfTests.h"

#include "engine/AudioSession.h"

namespace kantus::tests {

void runP4MixerSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session, check);
}

} // namespace kantus::tests
