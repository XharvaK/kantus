#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

void runAudioToMidiSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
