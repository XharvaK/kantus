#include "tests/FakeKomitesEngine.h"

// Stub: the implementation lands in L0 (docs/komites-live-protocol.md).
namespace kantus::tests {

struct FakeKomitesEngine::Impl {};

FakeKomitesEngine::FakeKomitesEngine() : impl (std::make_unique<Impl>()) {}
FakeKomitesEngine::~FakeKomitesEngine() { stop(); }

bool FakeKomitesEngine::start (const juce::String&, const juce::String&, const juce::String&, const Options&, juce::String& error)
{
    error = "not implemented";
    return false;
}

void FakeKomitesEngine::stop() {}
int FakeKomitesEngine::framesProcessed (int) const { return 0; }
int FakeKomitesEngine::resetsSeen (int) const { return 0; }
juce::Array<juce::var> FakeKomitesEngine::controlsApplied (int) const { return {}; }
bool FakeKomitesEngine::sawQuit() const { return false; }

} // namespace kantus::tests
