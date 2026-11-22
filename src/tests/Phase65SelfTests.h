#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Phase 6.5A plugin preset discovery and loading self-tests. */
void runPhase65SelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
