#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Hosting, multi-output and plugin manager checks. Owned by stream G (Phases 1 to 4).
void runHostingSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
