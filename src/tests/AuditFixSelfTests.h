#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Fixes from the 21 November 2026 code audit (batch A onward). */
void runAuditFixSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
