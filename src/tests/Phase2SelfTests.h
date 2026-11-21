#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Phase 2 loopback, batch and command spine self-tests. */
void runPhase2SelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
