#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Null-test harness for the built-in DSP: renders every plugin over a fixed
    sample-rate and block-size matrix and compares the float output bytes with
    the golden hashes in RenderHashGolden.inc. */
void runRenderHashSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
