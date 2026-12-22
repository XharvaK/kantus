#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** What Kantus hears in a sung line: the key, the tempo and the bar lines of old tunes, from their
    notes alone. */
void runSungRhythmSelfTests(const CheckFn& check);

/** The first things someone does in a new song: make a track, a bus or a band, and keep a jam. */
void runFirstStepsSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
