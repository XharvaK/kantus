#pragma once

#include "engine/PerfUiCounters.h"
#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

// Performance UI counters. Owned by stream E (Phase 1).
void runPerfUiSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
