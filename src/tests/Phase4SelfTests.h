#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Phase 4 automation, trim and mix snapshot self-tests. */
void runPhase4SelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
