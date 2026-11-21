#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit render and lifetime checks: render status on the message thread, cancellation of
    render jobs and freezes on Edit replacement, and ordering of background work before a swap. */
void runAuditRenderSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
