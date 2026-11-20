#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the M5 engine command service self-tests against a headless session. */
void runCommandServiceSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
