#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Write This Part: what a player hears and is told for a section, where the take lands, the
    queue, and takes sharing the same bars. A fake engine; no GPU, no Python. */
void runLiveWriteSelfTests (const CheckFn& check);

} // namespace kantus::tests
