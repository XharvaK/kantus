#include "tests/NightDataSelfTests.h"

#include "engine/AudioSession.h"

namespace kantus::tests {

void runNightDataSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session, check);
}

} // namespace kantus::tests
