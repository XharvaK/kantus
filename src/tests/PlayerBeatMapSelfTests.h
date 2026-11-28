#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** W1-X8: Session Player regions in x/8 meters play at the written speed. Pins the engine beat to
    quarter beat helper, a 6/8 Drummer and a 7/8 Bass region, a Keys region that straddles a meter
    change, a followed 6/8 kick read back at quarter beats, and 4/4 golden note lists. */
void runPlayerBeatMapSelfTests (const CheckFn& check);

} // namespace kantus::tests
