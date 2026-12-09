#include "tests/LiveProtocolSelfTests.h"

#include "engine/KomitesShm.h"

namespace kantus::tests {

void runLiveProtocolSelfTests (const CheckFn& check)
{
    using namespace kantus::komites;
    check ("live-protocol layout: the shared block is protocol v1's size",
           sizeof (SharedBlock) == 4096 + 4 * 987456 && kProtocolVersion == 1);
}

} // namespace kantus::tests
