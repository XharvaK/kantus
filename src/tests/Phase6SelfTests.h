#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Phase 6 arrange tools, drag modes, capture, headers and delivery self-tests. */
void runPhase6SelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
