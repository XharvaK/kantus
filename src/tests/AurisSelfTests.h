#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Auris agent commands: background jobs, track colour and MIDI clean-up. */
void runAurisSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
