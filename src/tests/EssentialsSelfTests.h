#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Kantus Essentials: the item list, VST3 detection, the headless window, and the
    installer script dry run. The script tests never touch the network. */
void runEssentialsSelfTests(const CheckFn& check);

} // namespace kantus::tests
