#pragma once

#include "tests/M2SelfTests.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

// Wave DSP1: the T1-T6 contract tests from docs/dsp-spec.md section 7. Suite "dsp-contract".
void runDspContractSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
