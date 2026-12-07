#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Report 58 wave S2: the note segmenter (vibrato, legato, repeated notes, scoops), input
    conditioning, mode suggestions, diagnosis, live re-segmenting, the note F1 scorer and
    placement on the project's own tempo. */
void runAudioToMidiNotesSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
