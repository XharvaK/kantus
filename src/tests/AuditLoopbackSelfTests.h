#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit loopback fixes: SSE writes never stall the accept loop or the
    client count, and transport state in events comes from the message thread. */
void runAuditLoopbackSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
