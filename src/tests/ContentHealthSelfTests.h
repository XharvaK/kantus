#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

// Content health checks. Owned by stream F (Phases 1 to 2).
void runContentHealthSelfTests(const CheckFn& check);

} // namespace kantus::tests
