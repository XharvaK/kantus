#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** Code audit: low findings. Quick Sampler samples travel with the project, an agent stop can
    leave the playhead alone, the project format version is saved, and an agent undo only steps
    back over its own steps. */
void runAuditLowSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests
