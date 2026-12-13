#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L3: the jam clock, placement with the transport stopped, keep-jam regions and
    the live.jam commands, against the fake engine (no GPU, no Python). */
void runLiveJamSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
