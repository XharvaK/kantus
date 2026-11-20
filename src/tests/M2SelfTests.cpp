#include "tests/M2SelfTests.h"

#include "engine/AudioSession.h"

namespace kantus::tests {

void runM2SelfTests(AudioSession& session,
                    const juce::File& testRoot,
                    const CheckFn& check)
{
    juce::ignoreUnused(session, testRoot, check);
}

} // namespace kantus::tests
