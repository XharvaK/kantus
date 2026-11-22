#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Runs the Session Player editor self-tests (the view's controls, undo steps and the app menu). */
void runSessionPlayerEditorSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
