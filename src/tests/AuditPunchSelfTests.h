#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit DS-M2 and DS-M6: Quick Punch pre-roll seam matching, every armed take, one undo step. */
void runAuditPunchSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
