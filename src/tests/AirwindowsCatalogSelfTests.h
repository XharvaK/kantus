#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Airwindows catalogue checks. Owned by stream F (Phases 1 to 2).
void runAirwindowsCatalogSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
