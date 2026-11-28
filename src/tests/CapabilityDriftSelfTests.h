#pragma once
#include "tests/M2SelfTests.h"
namespace kantus::tests {
/** Capability drift guard. Every command and recipe parameter named in resources/capabilities
    must exist in McpToolCatalog, the CommandService specs or the Session Player recipe keys.
    Needs no AudioSession. */
void runCapabilityDriftSelfTests (const CheckFn& check);
}
