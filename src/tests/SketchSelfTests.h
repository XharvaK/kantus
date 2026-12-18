#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Phase 5 S1: the Song Sketch engine, trimming, sections, M4A import and the command. */
void runSketchSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
