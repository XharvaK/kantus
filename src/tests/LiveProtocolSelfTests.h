#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Komites Live L0: the engine client against the fake engine (docs/komites-live-protocol.md). */
void runLiveProtocolSelfTests (const CheckFn& check);

} // namespace kantus::tests
