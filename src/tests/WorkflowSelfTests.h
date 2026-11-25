#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Workflow checks. Owned by stream I (Phase 3).
void runWorkflowSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
