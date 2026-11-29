#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** W1-FIX3: every Kantus plugin that attaches its automatable parameters to CachedValues
    must survive repeated create and destroy cycles in a fresh Edit. */
void runPluginDetachSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
