#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** RT-01 real-time callback safety: zero-allocation capture paths, wrap-around,
    concurrent readers, stopped-transport capture and no logging on the callbacks. */
void runRtSafetySelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
