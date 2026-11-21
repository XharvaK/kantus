#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit H3: batch.apply is atomic, so a failed batch rolls back every step. */
void runAuditBatchSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
