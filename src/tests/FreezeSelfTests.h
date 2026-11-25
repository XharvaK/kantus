#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Freeze staleness checks. Owned by stream H (Phase 2).
void runFreezeSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
