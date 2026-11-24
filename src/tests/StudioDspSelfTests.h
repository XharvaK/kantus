#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Phase 3 studio DSP: studio reverb, tape delay, studio modulation and the
    arpeggiator / chord trigger / transposer MIDI effects, plus a real-time
    allocation probe over the audio effects. */
void runStudioDspSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
