#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** M4c stem separation sidecar and import checks. No Python, torch or GPU needed. */
void runStemSelfTests (const CheckFn& check);

} // namespace kantus::tests
