#include "engine/KomitesPlugins.h"

#include "engine/KomitesEngineService.h"

#include <cmath>

namespace kantus::komites {

namespace {

std::int64_t blockTimelineStart (const te::PluginRenderContext& fc, double sampleRate) noexcept
{
    return (std::int64_t) std::llround (fc.editTime.getStart().inSeconds() * sampleRate);
}

/** The block's device stream position: one atomic load, the same for every plugin in the
    callback. Keys jam blocks while the transport is stopped. */
std::int64_t blockStreamKey (te::Engine& engine, double sampleRate) noexcept
{
    return (std::int64_t) std::llround (engine.getDeviceManager().getCurrentStreamTime()
                                        * sampleRate);
}

} // namespace

const char* KomitesTapPlugin::xmlTypeName = "kantusKomitesTap";
const char* KomitesPlayerPlugin::xmlTypeName = "kantusKomitesPlayer";

//==============================================================================
KomitesTapPlugin::KomitesTapPlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
KomitesTapPlugin::~KomitesTapPlugin() { notifyListenersOfDeletion(); }

void KomitesTapPlugin::initialise (const te::PluginInitialisationInfo& info)
{
    sampleRate = info.sampleRate > 0.0 ? info.sampleRate : 48000.0;

    auto* service = KomitesEngineService::forEngine (edit.engine);
    auto* track = getOwnerTrack();

    // Tracktion initialises a plugin for a new graph while the old graph may still be calling
    // applyToBuffer on it, so the hub we replace stays alive until the next initialise.
    if (service == nullptr || track == nullptr)
    {
        hubForAudio.store (nullptr, std::memory_order_release);
        previousHub = std::move (hub);
        sourceId.store (-1, std::memory_order_release);
        return;
    }

    const auto trackId = track->itemID.toString();
    auto newHub = service->getHub();
    const auto newSourceId = service->sourceForTrack (trackId);

    previousHub = hub;
    hub = std::move (newHub);
    sourceId.store (newSourceId, std::memory_order_release);
    hubForAudio.store (hub.get(), std::memory_order_release);
}

void KomitesTapPlugin::deinitialise() {}

void KomitesTapPlugin::applyToBuffer (const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumSamples() == 0)
        return;

    if (fc.isRendering)
        return;

    auto* h = hubForAudio.load (std::memory_order_acquire);

    if (h == nullptr)
        return;

    // Stopped blocks are written too while the hub is in Jam: they carry the monitored inputs.
    if (! fc.isPlaying && ! h->isJam())
        return;

    const int numChannels = juce::jmin (2, fc.destBuffer->getNumChannels());

    if (numChannels <= 0)
        return;

    const int start = juce::jlimit (0, fc.destBuffer->getNumSamples(), fc.bufferStartSample);
    const int numSamples = juce::jmin (fc.bufferNumSamples, fc.destBuffer->getNumSamples() - start);

    if (numSamples <= 0)
        return;

    const auto stamp = h->stamp (blockTimelineStart (fc, sampleRate), numSamples, fc.isPlaying,
                                 blockStreamKey (edit.engine, sampleRate));
    const float* channels[2] { fc.destBuffer->getReadPointer (0) + start,
                               fc.destBuffer->getReadPointer (numChannels > 1 ? 1 : 0) + start };

    h->write (sourceId.load (std::memory_order_acquire), stamp.stream, channels, numChannels, numSamples);
}

KomitesListenHub::SourceId KomitesTapPlugin::getSourceId() const noexcept { return sourceId.load(); }

void KomitesTapPlugin::attachForTesting (std::shared_ptr<KomitesListenHub> h, KomitesListenHub::SourceId id)
{
    hub = std::move (h);
    sourceId.store (id, std::memory_order_release);
    hubForAudio.store (hub.get(), std::memory_order_release);
}

//==============================================================================
KomitesPlayerPlugin::KomitesPlayerPlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
KomitesPlayerPlugin::~KomitesPlayerPlugin() { notifyListenersOfDeletion(); }

void KomitesPlayerPlugin::initialise (const te::PluginInitialisationInfo& info)
{
    sampleRate = info.sampleRate > 0.0 ? info.sampleRate : 48000.0;

    auto* service = KomitesEngineService::forEngine (edit.engine);
    auto* track = getOwnerTrack();

    // As for the tap: the core we replace stays alive until the next initialise.
    if (service == nullptr || track == nullptr)
    {
        coreForAudio.store (nullptr, std::memory_order_release);
        previousCore = std::move (core);
        hubForAudio.store (nullptr, std::memory_order_release);
        previousHub = std::move (hub);
        sourceId.store (-1, std::memory_order_release);
        return;
    }

    auto newCore = service->coreForTrack (track->itemID.toString());
    previousCore = core;
    core = std::move (newCore);
    coreForAudio.store (core.get(), std::memory_order_release);

    // A player's output is a listen source too: other players may list it in "Listens to".
    // The plugin itself writes that source after the player plugin produced its block.
    auto newHub = service->getHub();
    const auto newSourceId = service->sourceForTrack (track->itemID.toString());
    previousHub = hub;
    hub = std::move (newHub);
    sourceId.store (newSourceId, std::memory_order_release);
    hubForAudio.store (hub.get(), std::memory_order_release);
}

void KomitesPlayerPlugin::deinitialise() {}

void KomitesPlayerPlugin::applyToBuffer (const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumSamples() == 0)
        return;

    auto* c = coreForAudio.load (std::memory_order_acquire);

    if (c == nullptr)
        return;

    const int numChannels = juce::jmin (2, fc.destBuffer->getNumChannels());

    if (numChannels <= 0)
        return;

    const int start = juce::jlimit (0, fc.destBuffer->getNumSamples(), fc.bufferStartSample);
    const int numSamples = juce::jmin (fc.bufferNumSamples, fc.destBuffer->getNumSamples() - start);

    if (numSamples <= 0)
        return;

    // Live blocks never exceed the device block, which the service's cores are prepared for
    // (at least 4096); a rendering block returns from the core before touching any buffer.
    float* channels[2] { fc.destBuffer->getWritePointer (0) + start, nullptr };

    if (numChannels > 1)
        channels[1] = fc.destBuffer->getWritePointer (1) + start;

    KomitesPlayerCore::Block block;
    block.timelineStart = blockTimelineStart (fc, sampleRate);
    block.numSamples = numSamples;
    block.playing = fc.isPlaying;
    block.rendering = fc.isRendering;
    block.blockKey = blockStreamKey (edit.engine, sampleRate);

    c->process (channels, numChannels, block);

    if (fc.isRendering)
        return;

    auto* h = hubForAudio.load (std::memory_order_acquire);

    if (h == nullptr)
        return;

    if (! fc.isPlaying && ! h->isJam())
        return;

    const auto stamp = h->stamp (blockTimelineStart (fc, sampleRate), numSamples, fc.isPlaying,
                                 block.blockKey);
    const float* readChannels[2] { channels[0], numChannels > 1 ? channels[1] : channels[0] };
    h->write (sourceId.load (std::memory_order_acquire), stamp.stream, readChannels, numChannels,
              numSamples);
}

std::shared_ptr<KomitesPlayerCore> KomitesPlayerPlugin::getCore() const { return core; }

void KomitesPlayerPlugin::attachForTesting (std::shared_ptr<KomitesPlayerCore> c)
{
    core = std::move (c);
    coreForAudio.store (core.get(), std::memory_order_release);
}

} // namespace kantus::komites
