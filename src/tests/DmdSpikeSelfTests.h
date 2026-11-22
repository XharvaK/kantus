#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** DMD spike: drum machine kit topology. Covers the kit structure, the Drummer retarget, the kit
    DrumMap, save, reload and single-undo integrity, and (round 2) offline renders of the pad source
    plugin: the conductor's notes split between pads, the choke group, per-pad fader, mute and solo,
    and the full kit plus per-pad stems. See engine/DrumMachineKitController.h for the round 1 findings. */
void runDmdSpikeSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
