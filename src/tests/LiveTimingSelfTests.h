#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Komites Live L1: player placement, framing, transport events and the render guard, driven
    block by block against the fake engine (no GPU, no Python). See KomitesPlayerCore.h. */
void runLiveTimingSelfTests (const CheckFn& check);

} // namespace kantus::tests
