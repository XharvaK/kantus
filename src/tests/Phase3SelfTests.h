#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Phase 3 marker, comment and punch self-tests. */
void runPhase3SelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
