#pragma once
#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Human groove engine self-tests. Needs no AudioSession; uses GrooveLibrary::shared(). */
void runDrumGrooveEngineSelfTests (const CheckFn& check);

} // namespace kantus::tests
