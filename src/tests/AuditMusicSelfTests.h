#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit musical correctness: automation keys for identical plugins, gesture rewrite and
    touch return, the autopunch gate lead and take trim, and Automation Off on region curves. */
void runAuditMusicSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
