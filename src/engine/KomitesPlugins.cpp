#include "engine/KomitesPlugins.h"

#include "engine/KomitesEngineService.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace kantus::komites {

void KomitesBlockStart::prepare (te::TimePosition start) noexcept
{
    prepared = start;
    known = true;
}

KomitesBlockStart::Times KomitesBlockStart::take (const te::PluginRenderContext& fc,
                                                  double sampleRate) noexcept
{
    const auto samplesAt = [sampleRate] (te::TimePosition time)
    {
        return (std::int64_t) std::llround (time.inSeconds() * sampleRate);
    };

    const auto sound = samplesAt (fc.editTime.getStart());
    const auto block = std::exchange (known, false) ? samplesAt (prepared) : sound;
    return { block, (int) std::clamp<std::int64_t> (block - sound, 0, std::numeric_limits<int>::max()) };
}

std::int64_t komitesBlockStreamKey (te::Engine& engine, double sampleRate) noexcept
{
    return (std::int64_t) std::llround (engine.getDeviceManager().getCurrentStreamTime()
                                        * sampleRate);
}

int KomitesTapInputOffset::take (std::int64_t callbackKey, int numSamples) noexcept
{
    if (callbackKey != key)
    {
        key = callbackKey;
        next = 0;
    }

    const int result = next;
    next += numSamples;
    return result;
}

const char* KomitesTapPlugin::xmlTypeName = "kantusKomitesTap";
const char* KomitesPlayerPlugin::xmlTypeName = "kantusKomitesPlayer";

bool isListenerPlugin (const te::Plugin* plugin) noexcept
{
    return dynamic_cast<const KomitesTapPlugin*> (plugin) != nullptr;
}

//==============================================================================
KomitesTapPlugin::KomitesTapPlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
KomitesTapPlugin::~KomitesTapPlugin() { notifyListenersOfDeletion(); }

void KomitesTapPlugin::initialise (const te::PluginInitialisationInfo& info)
{
    sampleRate = info.sampleRate > 0.0 ? info.sampleRate : 48000.0;
    inputOffset = KomitesTapInputOffset {};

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

    const int start = juce::jlimit (0, fc.destBuffer->getNumSamples(), fc.bufferStartSample);
    const int numSamples = juce::jmin (fc.bufferNumSamples, fc.destBuffer->getNumSamples() - start);
    const auto key = komitesBlockStreamKey (edit.engine, sampleRate);
    const int inputStart = inputOffset.take (key, numSamples);

    // Stopped blocks are written too while the hub is in Jam: they carry the monitored inputs.
    if (! fc.isPlaying && ! h->isJam())
        return;

    const int numChannels = juce::jmin (2, fc.destBuffer->getNumChannels());

    if (numChannels <= 0)
        return;

    if (numSamples <= 0)
        return;

    const auto time = blockStart.take (fc, sampleRate);
    const auto stamp = h->stamp (time.block, numSamples, fc.isPlaying, key);
    const float* channels[2] { fc.destBuffer->getReadPointer (0) + start,
                               fc.destBuffer->getReadPointer (numChannels > 1 ? 1 : 0) + start };
    const auto id = sourceId.load (std::memory_order_acquire);

    // The raw input is of this very moment, so with it the block stays where it is.
    const bool withInput = h->isInputFeedOn (id);
    h->setSourceDelay (id, withInput ? 0 : time.delay);

    if (withInput)
        writeWithInput (*h, id, stamp.stream, key, inputStart, channels, numChannels, numSamples);
    else
        h->write (id, stamp.stream - h->getSourceDelay (id), channels, numChannels, numSamples);
}

void KomitesTapPlugin::writeWithInput (KomitesListenHub& hub, KomitesListenHub::SourceId id,
                                       std::int64_t stream, std::int64_t callbackKey,
                                       int inputOffset, const float* const* channels,
                                       int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const float* sourceLeft = channels[0];
    const float* sourceRight = numChannels > 1 ? channels[1] : sourceLeft;

    if (sourceLeft == nullptr)
        return;

    if (sourceRight == nullptr)
        sourceRight = sourceLeft;

    std::array<float, 512> left {};
    std::array<float, 512> right {};

    for (int done = 0; done < numSamples;)
    {
        const int chunk = std::min (512, numSamples - done);

        for (int i = 0; i < chunk; ++i)
        {
            left[(std::size_t) i] = sourceLeft[done + i];
            right[(std::size_t) i] = sourceRight[done + i];
        }

        const float* scratch[2] { left.data(), right.data() };
        hub.readInputAdd (id, callbackKey, inputOffset + done, chunk, left.data(), right.data());
        hub.write (id, stream + done, scratch, 2, chunk);
        done += chunk;
    }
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
    block.timelineStart = blockStart.take (fc, sampleRate).block;
    block.numSamples = numSamples;
    block.playing = fc.isPlaying;
    block.rendering = fc.isRendering;
    block.blockKey = komitesBlockStreamKey (edit.engine, sampleRate);

    c->process (channels, numChannels, block);

    if (fc.isRendering)
        return;

    auto* h = hubForAudio.load (std::memory_order_acquire);

    if (h == nullptr)
        return;

    if (! fc.isPlaying && ! h->isJam())
        return;

    const auto stamp = h->stamp (block.timelineStart, numSamples, fc.isPlaying, block.blockKey);
    const float* readChannels[2] { channels[0], numChannels > 1 ? channels[1] : channels[0] };
    h->write (sourceId.load (std::memory_order_acquire), stamp.stream, readChannels, numChannels,
              numSamples);
}

std::shared_ptr<KomitesPlayerCore> KomitesPlayerPlugin::getCore() const { return core; }

//==============================================================================
KomitesInputConsumer::KomitesInputConsumer (std::shared_ptr<KomitesListenHub> h, te::Engine& e)
    : hub (std::move (h)), engine (e)
{
}

void KomitesInputConsumer::setSourceId (KomitesListenHub::SourceId id) noexcept
{
    sourceId.store (id, std::memory_order_release);
}

KomitesListenHub::SourceId KomitesInputConsumer::getSourceId() const noexcept
{
    return sourceId.load (std::memory_order_acquire);
}

void KomitesInputConsumer::acceptInputBuffer (choc::buffer::ChannelArrayView<float> buffer)
{
    const auto id = sourceId.load (std::memory_order_acquire);

    if (id < 0 || hub == nullptr)
        return;

    const int numChannels = (int) buffer.getNumChannels();
    const int numSamples = (int) buffer.getNumFrames();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    const int channelsToPush = juce::jmin (2, numChannels);
    const float* channels[2] { buffer.getChannel (0).data.data,
                               channelsToPush > 1 ? buffer.getChannel (1).data.data
                                                  : buffer.getChannel (0).data.data };

    hub->pushInput (id, komitesBlockStreamKey (engine, engine.getDeviceManager().getSampleRate()),
                    channels, channelsToPush, numSamples);
}

void KomitesPlayerPlugin::attachForTesting (std::shared_ptr<KomitesPlayerCore> c)
{
    core = std::move (c);
    coreForAudio.store (core.get(), std::memory_order_release);
}

} // namespace kantus::komites
