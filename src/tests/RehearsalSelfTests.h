#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Rehearsal Loop engine and its agent commands. */
void runRehearsalSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
