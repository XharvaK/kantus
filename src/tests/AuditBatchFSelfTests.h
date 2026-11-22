#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit Latch and Write: Latch holds the released value until Stop, Write overwrites automated
    parameters across a play pass, and a record pass keeps its identity. */
void runAuditBatchFSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
