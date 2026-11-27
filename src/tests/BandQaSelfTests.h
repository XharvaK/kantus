#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Phase 4 headless band and routing QA: a four player band across every supported meter,
// then the routing and stack renders with save and reload. No mocks: every check drives
// the real player controllers, the real command service, the real mixer and offline renders.
void runBandQaSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
