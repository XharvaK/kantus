#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Quick Sampler voice, loop, slice, polyphony and missing-sample checks. */
void runQuickSamplerSelfTests(const CheckFn& check);

} // namespace kantus::tests
