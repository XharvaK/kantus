#pragma once

#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <limits>
#include <memory>

/** Komites Live L1: the two Tracktion plugins. Both are thin: the logic lives in
    KomitesListenHub and KomitesPlayerCore. Registered in PluginHostManager::registerBuiltInPluginTypes.

    They find their session's hub and core through KomitesEngineService::forEngine(edit.engine)
    when initialised (message thread), and keep shared pointers; the audio thread reads plain
    atomics. With no service (a bare engine in a test), they pass audio through and do nothing. */
namespace kantus::komites {

namespace te = tracktion;

/** The block's device stream position: one atomic load, the same for every plugin in the
    callback. Keys jam blocks while the transport is stopped. */
std::int64_t komitesBlockStreamKey (te::Engine& engine, double sampleRate) noexcept;

/** A running offset into one device callback's raw input, for a tap that Tracktion may call in
    several graph blocks per callback (at a cycle wrap). Audio thread only. */
struct KomitesTapInputOffset
{
    std::int64_t key = std::numeric_limits<std::int64_t>::min();
    int next = 0;

    /** Where this graph block starts inside the callback's input: 0 when the key differs from the
        last one (and remembers the key), else the running total; then adds numSamples. */
    int take (std::int64_t callbackKey, int numSamples) noexcept;
};

/** When a graph block starts in the song. Tracktion calls an effect with the time of the sound it
    hands over, which is earlier than the block by the delay of the effects before it on the track.
    The hub's clock is shared by all tracks, so it needs the block itself. Audio thread only. */
class KomitesBlockStart
{
public:
    struct Times
    {
        std::int64_t block = 0; ///< the block's start, device samples
        int delay = 0;          ///< how much earlier the sound it carries belongs
    };

    /** From Plugin::prepareForNextBlock, which has the block's own time. */
    void prepare (te::TimePosition start) noexcept;

    /** For the block prepare() announced; without one, the time in `fc` is taken as it is. */
    Times take (const te::PluginRenderContext& fc, double sampleRate) noexcept;

private:
    te::TimePosition prepared;
    bool known = false;
};

/** Last on every listened track (after volume and pan, so post-fader). Each block it stamps the
    hub's clock and writes its audio into its source ring. Never alters the audio. Does nothing
    while Tracktion renders offline (an offline render must never move the live clock).
    KomitesEngineService keeps it last in the list ("re-pin on plugin-list changes"). */
class KomitesTapPlugin final : public te::Plugin {
public:
    explicit KomitesTapPlugin (te::PluginCreationInfo info);
    ~KomitesTapPlugin() override;

    static const char* xmlTypeName; ///< "kantusKomitesTap"
    static const char* getPluginName() noexcept { return "Magenta Listener"; }

    juce::String getName() const override { return getPluginName(); }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName (int) override { return "Tap"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Lets the Magenta players hear this track"; }
    bool canBeAddedToFolderTrack() override { return false; }
    bool canBeAddedToClip() override { return false; }
    bool canBeMoved() override { return false; }

    int getNumOutputChannelsGivenInputs (int numInputChannels) override { return juce::jlimit (1, 2, numInputChannels); }
    double getLatencySeconds() override { return 0.0; }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool shouldSanitiseOutput() const noexcept override { return false; }

    void initialise (const te::PluginInitialisationInfo&) override;
    void deinitialise() override;
    void reset() override {}
    void prepareForNextBlock (te::TimePosition start) override { blockStart.prepare (start); }
    void applyToBuffer (const te::PluginRenderContext&) override;

    /** The source id in the hub, -1 when unregistered. */
    KomitesListenHub::SourceId getSourceId() const noexcept;

    /** Writes track audio plus the callback's raw input (when the feed is on) into the ring, in
        chunks of at most 512 frames. Never modifies `channels`. */
    static void writeWithInput (KomitesListenHub& hub, KomitesListenHub::SourceId id,
                                std::int64_t stream, std::int64_t callbackKey, int inputOffset,
                                const float* const* channels, int numChannels,
                                int numSamples) noexcept;

    /** Test seam: use this hub instead of the service's, as source `id`. */
    void attachForTesting (std::shared_ptr<KomitesListenHub> hub, KomitesListenHub::SourceId id);

private:
    std::shared_ptr<KomitesListenHub> hub;
    std::shared_ptr<KomitesListenHub> previousHub; ///< kept until the next initialise: the old graph may still run
    std::atomic<KomitesListenHub*> hubForAudio { nullptr };
    std::atomic<int> sourceId { -1 };
    double sampleRate = 48000.0;
    KomitesTapInputOffset inputOffset; ///< audio thread only
    KomitesBlockStart blockStart;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KomitesTapPlugin)
};

/** The tap is plumbing, like the level meter: no list of a track's effects shows or counts it. */
bool isListenerPlugin (const te::Plugin* plugin) noexcept;

/** Listens to one wave input device instance on the device callback thread and pushes its raw
    input into a hub source for a track that Kantus does not monitor. Its source id is set from
    the message thread; an invalid id pushes nothing. No allocation, lock or logging on the
    device callback thread. */
class KomitesInputConsumer final : public te::InputDeviceInstance::Consumer
{
public:
    KomitesInputConsumer (std::shared_ptr<KomitesListenHub> hub, te::Engine& engine);

    void setSourceId (KomitesListenHub::SourceId id) noexcept;
    KomitesListenHub::SourceId getSourceId() const noexcept;

    void acceptInputBuffer (choc::buffer::ChannelArrayView<float> buffer) override;

private:
    std::shared_ptr<KomitesListenHub> hub;
    te::Engine& engine;
    std::atomic<KomitesListenHub::SourceId> sourceId { -1 };
};

/** First on a Komites player track. Produces audio with no input (so a clip-less player track
    renders), reports zero latency, and hands each block to its KomitesPlayerCore: pass-through
    when not live or rendering, the engine's answer when live (see KomitesPlayerCore).

    The track is a normal audio track with the property kantusKomitesPlayer="1"; its per-player
    state (preset, role, style, feel, listened sources) lives on the track state under
    KomitesController's identifiers, not on this plugin. */
class KomitesPlayerPlugin final : public te::Plugin {
public:
    explicit KomitesPlayerPlugin (te::PluginCreationInfo info);
    ~KomitesPlayerPlugin() override;

    static const char* xmlTypeName; ///< "kantusKomitesPlayer"
    static const char* getPluginName() noexcept { return "Magenta Player"; }

    juce::String getName() const override { return getPluginName(); }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName (int) override { return "Magenta"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "A Magenta player"; }
    bool canBeAddedToFolderTrack() override { return false; }
    bool canBeAddedToClip() override { return false; }

    bool producesAudioWhenNoAudioInput() override { return true; }
    int getNumOutputChannelsGivenInputs (int) override { return 2; }
    double getLatencySeconds() override { return 0.0; }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool shouldSanitiseOutput() const noexcept override { return false; }

    void initialise (const te::PluginInitialisationInfo&) override;
    void deinitialise() override;
    void reset() override {}
    void prepareForNextBlock (te::TimePosition start) override { blockStart.prepare (start); }
    void applyToBuffer (const te::PluginRenderContext&) override;

    /** The core, shared with KomitesEngineService (which sets its client, voice and live state).
        Null until initialise() found a service, or attachForTesting(). */
    std::shared_ptr<KomitesPlayerCore> getCore() const;

    /** Test seam: use this core instead of asking the service. */
    void attachForTesting (std::shared_ptr<KomitesPlayerCore> core);

private:
    std::shared_ptr<KomitesPlayerCore> core;
    std::shared_ptr<KomitesPlayerCore> previousCore; ///< kept until the next initialise: the old graph may still run
    std::atomic<KomitesPlayerCore*> coreForAudio { nullptr };
    std::shared_ptr<KomitesListenHub> hub;         ///< for other players that listen to this one
    std::shared_ptr<KomitesListenHub> previousHub; ///< kept until the next initialise
    std::atomic<KomitesListenHub*> hubForAudio { nullptr };
    std::atomic<int> sourceId { -1 };
    double sampleRate = 48000.0;
    KomitesBlockStart blockStart;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KomitesPlayerPlugin)
};

} // namespace kantus::komites
