#pragma once

#include "tests/M2SelfTests.h"

namespace kantus::tests {

/** A five-minute song with 32 tracks and hundreds of takes: what one does all the time must not
    make anybody wait. The limits are far above what a free computer needs. */
void runBigSongSelfTests (const CheckFn& check);

} // namespace kantus::tests
