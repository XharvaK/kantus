#include "tests/PerfDspSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/Profiling.h"

namespace kantus::tests {

namespace {

#if ! KANTUS_TRACY
static_assert(! kantus::profiling::enabled,
              "KANTUS_ZONE must compile out in the default build");
#endif

} // namespace

void runPerfDspSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

    KANTUS_ZONE("PerfDsp self-test");
    KANTUS_FRAME_MARK();

    check("Z4 profiling macros compile out in the default build", true);
}

} // namespace kantus::tests
