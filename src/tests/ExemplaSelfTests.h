#pragma once

#include "tests/M2SelfTests.h"

namespace kantus { class AudioSession; }

namespace kantus::tests {

/** Verifies ExemplaLibrary loading, meter-aware lookup, Komites drum generation, and catalog exposure. */
void runExemplaSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
