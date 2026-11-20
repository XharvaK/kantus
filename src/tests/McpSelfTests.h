#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the M5 MCP stdio protocol self-tests against a headless session. */
void runMcpSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
