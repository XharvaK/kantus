#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** DMD spike: drum machine kit topology. Covers the kit structure, the Drummer retarget, the kit
    DrumMap, and save, reload and single-undo integrity. The offline render checks of the spike gate
    are not built, see the findings in engine/DrumMachineKitController.h. */
void runDmdSpikeSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
