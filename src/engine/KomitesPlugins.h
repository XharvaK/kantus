#pragma once

#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <memory>

/** Komites Live L1: the two Tracktion plugins. Both are thin: the logic lives in
    KomitesListenHub and KomitesPlayerCore. Registered in PluginHostManager::registerBuiltInPluginTypes.

    They find their session's hub and core through KomitesEngineService::forEngine(edit.engine)
    when initialised (message thread), and keep shared pointers; the audio thread reads plain
    atomics. With no service (a bare engine in a test), they pass audio through and do nothing. */
namespace kantus::komites {

namespace te = tracktion;

/** Last on every listened track (after volume and pan, so post-fader). Each block it stamps the
    hub's clock and writes its audio into its source ring. Never alters the audio. Does nothing
    while Tracktion renders offline (an offline render must never move the live clock).
    KomitesEngineService keeps it last in the list ("re-pin on plugin-list changes"). */
class KomitesTapPlugin final : public te::Plugin {
public:
    explicit KomitesTapPlugin (te::PluginCreationInfo info);
    ~KomitesTapPlugin() override;

    static const char* xmlTypeName; ///< "kantusKomitesTap"
    static const char* getPluginName() noexcept { return "Komites Tap"; }

    juce::String getName() const override { return getPluginName(); }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName (int) override { return "Tap"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Komites Live listen tap"; }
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
    void applyToBuffer (const te::PluginRenderContext&) override;

    /** The source id in the hub, -1 when unregistered. */
    KomitesListenHub::SourceId getSourceId() const noexcept;

    /** Test seam: use this hub instead of the service's, as source `id`. */
    void attachForTesting (std::shared_ptr<KomitesListenHub> hub, KomitesListenHub::SourceId id);

private:
    std::shared_ptr<KomitesListenHub> hub;
    std::shared_ptr<KomitesListenHub> previousHub; ///< kept until the next initialise: the old graph may still run
    std::atomic<KomitesListenHub*> hubForAudio { nullptr };
    std::atomic<int> sourceId { -1 };
    double sampleRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KomitesTapPlugin)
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
    static const char* getPluginName() noexcept { return "Komites Player"; }

    juce::String getName() const override { return getPluginName(); }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName (int) override { return "Komites"; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getSelectableDescription() override { return "Komites Live player"; }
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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KomitesPlayerPlugin)
};

} // namespace kantus::komites
