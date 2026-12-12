#include "engine/KomitesListenHub.h"

// L1 contract stub: worker job A fills this in (see the header).

namespace kantus::komites {

struct KomitesListenHub::Impl {
    double sampleRate = 48000.0;
    LoopRange loop;
};

KomitesListenHub::KomitesListenHub() : impl (std::make_unique<Impl>()) {}
KomitesListenHub::~KomitesListenHub() = default;

void KomitesListenHub::setSampleRate (double deviceRate) { impl->sampleRate = deviceRate; }
double KomitesListenHub::getSampleRate() const noexcept { return impl->sampleRate; }
void KomitesListenHub::setLoop (LoopRange loop) noexcept { impl->loop = loop; }
KomitesListenHub::LoopRange KomitesListenHub::getLoop() const noexcept { return impl->loop; }

KomitesListenHub::SourceId KomitesListenHub::addSource (const juce::String&, bool) { return -1; }
void KomitesListenHub::removeSource (SourceId) {}
void KomitesListenHub::setSourceLive (SourceId, bool) noexcept {}
bool KomitesListenHub::isSourceLive (SourceId) const noexcept { return false; }
KomitesListenHub::SourceId KomitesListenHub::findSource (const juce::String&) const { return -1; }
juce::StringArray KomitesListenHub::getSourceTrackIds() const { return {}; }

KomitesListenHub::Stamp KomitesListenHub::stamp (std::int64_t timelineStart, int, bool) noexcept
{
    Stamp s;
    s.timelineSample = timelineStart;
    return s;
}

void KomitesListenHub::write (SourceId, std::int64_t, const float* const*, int, int) noexcept {}
int KomitesListenHub::readAdd (SourceId, std::int64_t, int, float, float*, float*) const noexcept { return 0; }
std::int64_t KomitesListenHub::writtenUpTo (SourceId) const noexcept { return -1; }
float KomitesListenHub::getPeak (SourceId) const noexcept { return 0.0f; }
KomitesListenHub::Stamp KomitesListenHub::lastStampForTesting() const noexcept { return {}; }

void KomitesAutoLeveller::prepare (double rate) noexcept { sampleRate = rate; }
void KomitesAutoLeveller::reset() noexcept { meanSquare = 0.0; gainDb = 0.0f; }
void KomitesAutoLeveller::process (float*, float*, int) noexcept {}
float KomitesAutoLeveller::currentGainDb() const noexcept { return gainDb; }

} // namespace kantus::komites
