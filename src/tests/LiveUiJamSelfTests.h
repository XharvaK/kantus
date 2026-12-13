#pragma once

#include "tests/M2SelfTests.h"

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Komites Live L3b: the Jam tab, its Keep row and tempo toggle, the Control Bar's Jam button
    and the Launchkey pads, against a headless session (no window, no real engine). */
void runLiveUiJamSelfTests (AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
