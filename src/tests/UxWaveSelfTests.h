#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** UX wave: the Session Player editor's sliders and pattern strip, the grouped Regenerate
    menu, Extract Chords on drummers, the patch display name, Convert This Bar to MIDI, and
    the arrangement lane. */
void runUxWaveSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
