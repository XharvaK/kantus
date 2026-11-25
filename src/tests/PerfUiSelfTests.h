#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Performance UI counters. Owned by stream E (Phase 1).
void runPerfUiSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
