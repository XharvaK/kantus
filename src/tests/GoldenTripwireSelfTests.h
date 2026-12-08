#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Wave K1.5: two or three pinned render goldens that trip on any change in player output. Suite "golden-tripwire".
void runGoldenTripwireSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
