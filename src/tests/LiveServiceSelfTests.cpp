#include "tests/LiveServiceSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesEngineService.h"

// L1 contract: worker job B1 writes the numbered tests.

namespace kantus::tests {

void runLiveServiceSelfTests (AudioSession&, const CheckFn& check)
{
    using namespace kantus::komites;
    KomitesEngineService::Settings settings;
    check ("live-service: contract builds (one voice by default)", settings.voices == 1 && settings.rows == 1);
}

} // namespace kantus::tests
