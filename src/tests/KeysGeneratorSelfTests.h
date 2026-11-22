#pragma once
#include "tests/M2SelfTests.h"
namespace kantus::tests {
/** Keyboard Player generator self-tests. Needs no AudioSession. */
void runKeysGeneratorSelfTests (const CheckFn& check);
}
