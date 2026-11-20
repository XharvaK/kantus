#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** M2c Library manifest: JSON round trip, ids, content root scan, missing content, relink. */
void runLibrarySelfTests(const CheckFn& check);

} // namespace kantus::tests
