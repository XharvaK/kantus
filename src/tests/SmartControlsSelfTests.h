#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Smart Controls checks. Owned by stream J (Phase 3).
void runSmartControlsSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
