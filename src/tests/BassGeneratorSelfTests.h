#pragma once
#include "tests/M2SelfTests.h"
namespace kantus::tests {
/** Bass Player generator self-tests. Needs no AudioSession. */
void runBassGeneratorSelfTests (const CheckFn& check);
}
