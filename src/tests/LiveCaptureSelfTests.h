#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L1: capture, takes per lap, Keep last pass, take metadata and undo, against the
    fake engine (no GPU, no Python). See KomitesController.h. */
void runLiveCaptureSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
