#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L1: KomitesEngineService (settings, start against the fake engine, voice slots,
    controls, embedding, restarts, taps) and the two plugins in a real edit. No GPU, no Python. */
void runLiveServiceSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
