#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Arrangement section edits that carry the music: move, copy, delete and undo. */
void runArrangementSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
