#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

// Wave K1 (report 58): Follow by role, default progression and chordal sources, chord
// parser fixes, per-marker insert without markers, pocket centring. Suite "komites-k1".
void runKomitesTruthSelfTests(const CheckFn& check);

} // namespace kantus::tests
