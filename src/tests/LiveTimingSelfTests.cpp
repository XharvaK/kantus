#include "tests/LiveTimingSelfTests.h"

#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"

// L1 contract: worker job A writes the numbered tests (report 85, L1 "live-timing" 1-9).

namespace kantus::tests {

void runLiveTimingSelfTests (const CheckFn& check)
{
    using namespace kantus::komites;
    KomitesListenHub hub;
    KomitesPlayerCore core (hub);
    check ("live-timing: contract builds (core starts not live)", ! core.isLive());
}

} // namespace kantus::tests
