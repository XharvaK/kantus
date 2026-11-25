#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Chord ID checks. Owned by stream C (Phase 3).
void runChordIdSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
