#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Wave K1.5: rules every .kpatch must keep (no gate outside drums, capabilities, sections). Suite "patch-rules".
void runPatchRulesSelfTests(const CheckFn& check);

} // namespace kantus::tests
