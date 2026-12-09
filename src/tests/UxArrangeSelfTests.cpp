#include "tests/UxArrangeSelfTests.h"

#include "engine/AudioSession.h"

namespace kantus::tests {

void runUxArrangeSelfTests (AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused (session, check);
}

} // namespace kantus::tests
