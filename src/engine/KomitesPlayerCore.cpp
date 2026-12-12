#include "engine/KomitesPlayerCore.h"

#include "engine/KomitesEngineClient.h"

// L1 contract stub: worker job A fills this in (see the header). Until then the core passes
// everything through and never touches the client.

namespace kantus::komites {

struct KomitesResampler::Impl {};
KomitesResampler::KomitesResampler() : impl (std::make_unique<Impl>()) {}
KomitesResampler::~KomitesResampler() = default;
void KomitesResampler::prepare (double, double, int) {}
void KomitesResampler::reset() noexcept {}
bool KomitesResampler::isPassThrough() const noexcept { return true; }
double KomitesResampler::getLatencyOutputSamples() const noexcept { return 0.0; }
int KomitesResampler::process (const float*, const float*, int, float*, float*, int) noexcept { return 0; }

struct KomitesCaptureRing::Impl { int overruns = 0; };
KomitesCaptureRing::KomitesCaptureRing() : impl (std::make_unique<Impl>()) {}
KomitesCaptureRing::~KomitesCaptureRing() = default;
void KomitesCaptureRing::prepare (double, int) {}
bool KomitesCaptureRing::write (const BlockInfo&, const float*, const float*) noexcept { return false; }
bool KomitesCaptureRing::read (BlockInfo&, float*, float*, int) noexcept { return false; }
int KomitesCaptureRing::getOverruns() const noexcept { return impl->overruns; }
void KomitesCaptureRing::clear() noexcept {}

struct KomitesPlayerCore::Impl {
    explicit Impl (KomitesListenHub& h) : hub (h) {}
    KomitesListenHub& hub;
    Counters counters;
    KomitesCaptureRing capture;
    std::atomic<bool> live { false };
    std::atomic<int> voice { -1 };
};

KomitesPlayerCore::KomitesPlayerCore (KomitesListenHub& hub) : impl (std::make_unique<Impl> (hub)) {}
KomitesPlayerCore::~KomitesPlayerCore() = default;

void KomitesPlayerCore::prepare (double, int) {}
void KomitesPlayerCore::setClient (KomitesEngineClient*, int voice) { impl->voice.store (voice); }
int KomitesPlayerCore::getVoice() const noexcept { return impl->voice.load(); }
void KomitesPlayerCore::setLive (bool live) noexcept { impl->live.store (live); }
bool KomitesPlayerCore::isLive() const noexcept { return impl->live.load(); }
void KomitesPlayerCore::setSources (const Selection&) noexcept {}
void KomitesPlayerCore::setRtSamples (std::int64_t) noexcept {}
void KomitesPlayerCore::setAutoLevel (bool) noexcept {}
KomitesCaptureRing& KomitesPlayerCore::getCaptureRing() noexcept { return impl->capture; }
const KomitesPlayerCore::Counters& KomitesPlayerCore::getCounters() const noexcept { return impl->counters; }
std::uint32_t KomitesPlayerCore::getEngineEpoch() const noexcept { return 0; }
void KomitesPlayerCore::process (float* const*, int, const Block&) noexcept {}

} // namespace kantus::komites
