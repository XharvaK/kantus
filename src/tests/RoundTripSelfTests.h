#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Someone plays exactly to what comes out of a sound card with a known delay. Whatever puts that in the
    song, a recording or Shift+R, has to put it on the beat. Measures time: run it alone. */
void runRoundTripSelfTests(const CheckFn& check);

} // namespace kantus::tests
