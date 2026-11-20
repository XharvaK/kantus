#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the M3 Drummer generator and drum map self-tests. Needs no AudioSession. */
void runDrummerSelfTests (const CheckFn& check);

} // namespace kantus::tests
