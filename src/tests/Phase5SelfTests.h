#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Phase 5 compose, lint, sheet, analysis and screenshot self-tests. */
void runPhase5SelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
