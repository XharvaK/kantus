#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** N0: the MIDI export is a standard file other apps read at the written speed. Pins the conductor
    (quarter BPM tempo and the meters), one track per MIDI track with drums on channel 10, the song
    length in seconds, and a meter change inside the edit. */
void runMidiExportSelfTests (const CheckFn& check);

} // namespace kantus::tests
