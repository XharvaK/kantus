#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** UX wave, arrange view: Convert This Bar to MIDI and the arrangement lane. */
void runUxArrangeSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
