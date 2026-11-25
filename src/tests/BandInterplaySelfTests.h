#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

// Band interplay decisions. Owned by stream A (Phase 3).
void runBandInterplaySelfTests(const CheckFn& check);

} // namespace kantus::tests
