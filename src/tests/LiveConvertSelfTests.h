#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L5: a take to MIDI, and freezing a player. See KomitesController.h. */
void runLiveConvertSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
