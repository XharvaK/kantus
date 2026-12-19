#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Audio to generated audio: the service's "imitate" job against the fake engine, the workflow
    that places the result, and the Convert Audio window. No GPU, no Python. */
void runLiveImitateSelfTests (const CheckFn& check);

} // namespace kantus::tests
