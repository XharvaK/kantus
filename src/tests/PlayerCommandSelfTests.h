#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Session Player command surface self-tests (player.* commands, jam, auto patch, chords). */
void runPlayerCommandSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
