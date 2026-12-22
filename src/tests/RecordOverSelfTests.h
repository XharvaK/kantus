#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Recording where something already plays: the old region becomes a take that sounds as it did, is
    silent while you record over it, and nothing plays twice. */
void runRecordOverSelfTests(const CheckFn& check);

} // namespace kantus::tests
