#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the player metrics library self-tests (hand-built note lists with known answers). */
void runPlayerMetricsSelfTests (const CheckFn& check);

} // namespace kantus::tests
