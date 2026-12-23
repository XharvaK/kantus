#pragma once

#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <functional>
#include <memory>
#include <unordered_set>
#include <vector>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class PluginHostManager;
class ProjectController;

/**
 * Full DAW Mixer console: filterable scrollable track/bus ChannelStripComponent cards
 * with a pinned right-hand Stereo Out master ChannelStripComponent.
 */
class MixerViewComponent final : public juce::Component {
public:
    enum class TrackFilter {
        all,
        audio,
        midi,
        buses
    };

    MixerViewComponent(te::Edit& edit,
                       PluginHostManager& pluginHost,
                       ProjectController& projectController,
                       NormaLookAndFeel& laf);
    ~MixerViewComponent() override;

    void setEdit(te::Edit& newEdit);
    void refreshTracks();
    /** Lightweight value sync across existing strips without destroying/recreating them. */
    void syncControlValuesFromEdit();
    void setSelectedTrackIndex(int trackIndex);

    /** Embeds [Mixer | Piano Roll] in the left side of the single 32px header bar when docked. */
    void setDockedTabBar(bool docked, std::function<void()> onSwitchToPianoRoll);
    /** Reserves left pixels inside the unified 34 px dock header for host pane tabs. */
    void setEmbeddedLeftInset(int leftInsetPx);

    void setPopOutCallback(std::function<void()> callback);
    /** In its own window the button puts it back. */
    void setInOwnWindow(bool inOwnWindow);
    void setOpenPluginEditorCallback(std::function<void(te::Plugin&)> callback);
    void setTrackSelectedCallback(std::function<void(int)> callback);
    void setMixerStateChangedCallback(std::function<void(bool structural)> callback);

    /** Shows a short message from a strip, such as a Quick Add with no match. Forwarded to every strip. */
    std::function<void(const juce::String&)> onNotice;
    /** The master strip's button: Balance and master. */
    std::function<void()> onOpenMaster;
    /** Shortcut text for a command id, such as "kantus.view.toggleMixer", shown in tooltips. Empty hides the hint. */
    void setShortcutTextProvider(std::function<juce::String(const juce::String&)> provider);

    /** Test hook: the caption and tooltip of each header and filter control, in order. */
    juce::StringArray getVisibleStringsForTests();

    /** Test hook: the diffed strip order and state (plan 22 item E-08). */
    juce::StringArray getStripStatesForTest() const;
    /** Test hook: forces the mixer to count as shown (1) or hidden (0) for meter work. -1 uses
        the real component visibility. */
    void setMeterVisibleForTest(int state) noexcept { meterVisibleOverride = state; }
    /** Test hooks for the Edit swap and deferred rebuild (plan 22 item 2H-B01). */
    int getStripCountForTest() const noexcept { return static_cast<int>(trackStrips.size()); }
    const te::Edit* getStripEditForTest(int index) const;
    bool hasCachedFirstAudioTrackForTest() const noexcept { return cachedFirstAudioTrackId.isValid(); }
    bool isTracksDirtyForTest() const noexcept { return tracksDirty; }

    void updateMeters(float inputPeak, float masterPeakL, float masterPeakR);
    void updateMeters(float inputPeak, float masterPeak);
    void updateMeters(const AudioSession& session,
                      const std::array<float, 32>& hwInPeaks,
                      const std::array<bool, 32>& hwInClipped,
                      float masterPeakL,
                      float masterPeakR);
    ChannelStripComponent* getStripForAudioTrackForTest(const te::AudioTrack* track) const noexcept;
    float getMasterMeterPeakLForTest() const noexcept
    {
        return masterStrip != nullptr ? masterStrip->getMeterPeakLForTest() : -1.0f;
    }
    /** True when the mixer has pixels on screen, so the meter and refresh work is needed. */
    bool metersVisible() const noexcept;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    class StripRackComponent;

    void setActiveFilter(TrackFilter filter);
    void updateFilterButtonStates();
    void updateDockTabStyles();
    void refreshShortcutTooltips();
    juce::String shortcutHint(const juce::String& commandId) const;
    void layoutStripRack();
    void showNewBusMenu();
    void addAuxBusTrack(int effect);
    bool matchesFilter(const te::Track& track) const;
    int findAudioTrackIndex(const te::AudioTrack* track) const;

    te::Edit* edit = nullptr;
    PluginHostManager& pluginHost;
    ProjectController& projectController;
    NormaLookAndFeel& laf;

    TrackFilter activeFilter = TrackFilter::all;
    int selectedTrackIndex = 0;
    int lastTrackCount = 0;
    /** First audio track in the edit, resolved by refreshTracks so updateMeters never walks
        the edit; the track list is cached this way (plan 22 items E-07 and E-08). */
    te::EditItemID cachedFirstAudioTrackId;
    int cachedAudioTrackCount = 0;
    /** Tracks with a live wave input, resolved once per rebuild (plan 22 item 2H-B01). */
    std::unordered_set<std::uint64_t> cachedWaveInputTrackIds;
    /** -1 follows the real visibility; 0 and 1 are the headless test override. */
    int meterVisibleOverride = -1;
    /** True when the track list changed while the mixer was hidden (plan 22 item E-08). */
    bool tracksDirty = false;
    bool dockedTabBarVisible = false;
    int embeddedLeftInset = 0;

    void visibilityChanged() override;

    std::function<void()> switchToPianoRollCallback;
    std::function<void()> popOutCallback;
    std::function<void(te::Plugin&)> openPluginEditorCallback;
    std::function<void(int)> trackSelectedCallback;
    std::function<void(bool structural)> mixerStateChangedCallback;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> dockTabDividerBounds;
    juce::Rectangle<int> stripsViewportBounds;
    juce::Rectangle<int> masterDividerBounds;
    juce::Rectangle<int> masterStripBounds;

    juce::TextButton dockMixerTabBtn { "Mixer" };
    juce::TextButton dockPianoRollTabBtn { "Piano Roll" };

    juce::TextButton filterAllBtn { "All" };
    juce::TextButton filterAudioBtn { "Audio" };
    juce::TextButton filterMidiBtn { "MIDI" };
    juce::TextButton filterBusesBtn { "Buses" };
    juce::TextButton addAuxBusBtn { "+ Bus" };
    juce::TextButton popOutBtn { "Own window" };
    bool isInOwnWindow = false;

    juce::Viewport stripsViewport;
    std::unique_ptr<StripRackComponent> stripRack;
    std::vector<std::unique_ptr<ChannelStripComponent>> trackStrips;
    std::unique_ptr<ChannelStripComponent> masterStrip;
    std::function<juce::String(const juce::String&)> shortcutTextProvider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerViewComponent)
};

} // namespace kantus
