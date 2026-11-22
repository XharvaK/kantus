#pragma once
#include "tests/M2SelfTests.h"
namespace kantus::tests {
/** Groove library reader self-tests. Needs no AudioSession. */
void runGrooveLibrarySelfTests (const CheckFn& check);
}
