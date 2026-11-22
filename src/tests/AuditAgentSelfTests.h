#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit: agent contract. One document revision, read-only file writes confined to
    the agent output root, session.commit needs a checkout revision, and bounded requestId replay. */
void runAuditAgentSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
