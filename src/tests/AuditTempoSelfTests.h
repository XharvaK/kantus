#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit H4: automation stays on the beat for every tempo edit path, and one undo covers both. */
void runAuditTempoSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
