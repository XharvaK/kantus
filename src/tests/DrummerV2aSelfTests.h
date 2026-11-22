#pragma once
#include "tests/M2SelfTests.h"
namespace kantus::tests {
/** Drummer v2a generator and drum map self-tests. Needs no AudioSession. */
void runDrummerV2aSelfTests (const CheckFn& check);
}
