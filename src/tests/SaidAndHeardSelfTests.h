#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Plain words go in, and the mix that comes out is measured: fades, levels in a section, tone, effects,
    keys, bars, copies of tracks. */
void runSaidAndHeardSelfTests(const CheckFn& check);

} // namespace kantus::tests
