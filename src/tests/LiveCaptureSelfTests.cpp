#include "tests/LiveCaptureSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPresets.h"

// L1 contract: worker job B writes the numbered tests (report 85, L1 "live-capture" 1-5).

namespace kantus::tests {

void runLiveCaptureSelfTests (AudioSession&, const CheckFn& check)
{
    using namespace kantus::komites;
    check ("live-capture: contract builds (presets present)", KomitesPresets::count() > 20
                                                               && KomitesPresets::find ("bass_slap") != nullptr);
}

} // namespace kantus::tests
