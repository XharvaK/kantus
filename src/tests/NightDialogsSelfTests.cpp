#include "tests/NightDialogsSelfTests.h"

#include "engine/AudioSession.h"

namespace kantus::tests {

void runNightDialogsSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session, check);
}

} // namespace kantus::tests
