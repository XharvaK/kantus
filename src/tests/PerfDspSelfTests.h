#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Performance DSP measurements. Owned by stream D (Phase 1).
void runPerfDspSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
