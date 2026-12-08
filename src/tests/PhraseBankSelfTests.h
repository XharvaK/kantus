#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** K3a: the phrase bank loader and catalogue, the phrase planner's form and timing rules, and
    the bass, keys, guitar and drum renderers. */
void runPhraseBankSelfTests (const CheckFn& check);

} // namespace kantus::tests
