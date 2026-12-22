#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Which bars of the parts Magenta wrote no longer fit the song, what the timeline says about them,
    and what the buttons for them do. No engine. */
void runPartFitSelfTests (const CheckFn& check);

} // namespace kantus::tests
