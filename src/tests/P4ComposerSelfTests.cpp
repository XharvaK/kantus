#include "tests/P4ComposerSelfTests.h"

#include "engine/AudioSession.h"

namespace kantus::tests {

void runP4ComposerSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session, check);
}

} // namespace kantus::tests
