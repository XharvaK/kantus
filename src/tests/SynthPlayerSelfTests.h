#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

// Synth Player checks. Owned by stream C (Phase 3).
void runSynthPlayerSelfTests(const CheckFn& check);

} // namespace kantus::tests
