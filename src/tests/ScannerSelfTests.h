#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Out-of-process VST3 scanner: missing executable, timeout kill, blacklist
    round-trip and the per-plugin result file name. Needs no installed VST3. */
void runScannerSelfTests(const CheckFn& check);

} // namespace kantus::tests
