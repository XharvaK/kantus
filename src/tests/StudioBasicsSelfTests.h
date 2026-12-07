#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Report 58 wave S1: track input intent (mono/stereo hardware channel), take and take folder
    delete with one undo step, and the take level hint. Headless; no audio device needed. */
void runStudioBasicsSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
