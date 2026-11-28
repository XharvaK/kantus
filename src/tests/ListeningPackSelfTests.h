#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the W1-5 listening pack checks: every song builds headless and every player lane has notes in every bar. */
void runListeningPackSelfTests (const CheckFn& check);

} // namespace kantus::tests
