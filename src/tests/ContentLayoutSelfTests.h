#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Content layout and legacy aliases (Z6). Owned by stream F from Phase 1.
void runContentLayoutSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
