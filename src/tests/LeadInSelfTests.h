#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** What leads into a section: the sound of each part, how it belongs to its section, and how the song
    plays it live, in exports, in stems and with frozen tracks. */
void runLeadInSelfTests(const CheckFn& check);

} // namespace kantus::tests
