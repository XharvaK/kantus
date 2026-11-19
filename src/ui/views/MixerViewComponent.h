#pragma once

#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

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
        busses
    };

    MixerViewComponent(te::Edit& edit,
                       PluginHostManager& pluginHost,
                       ProjectController& projectController,
                       NormaLookAndFeel& laf);
    ~MixerViewComponent() override;

    void setEdit(te::Edit& newEdit);
    void refreshTracks();
    void setSelectedTrackIndex(int trackIndex);

    void setPopOutCallback(std::function<void()> callback);
    void setOpenPluginEditorCallback(std::function<void(te::Plugin&)> callback);
    void setTrackSelectedCallback(std::function<void(int)> callback);

    void updateMeters(float inputPeak, float masterPeak);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class StripRackComponent;

    void setActiveFilter(TrackFilter filter);
    void updateFilterButtonStates();
    void layoutStripRack();
    void addAuxBusTrack();
    bool matchesFilter(const te::AudioTrack& track) const;
    int findAudioTrackIndex(const te::AudioTrack* track) const;

    te::Edit* edit = nullptr;
    PluginHostManager& pluginHost;
    ProjectController& projectController;
    NormaLookAndFeel& laf;

    TrackFilter activeFilter = TrackFilter::all;
    int selectedTrackIndex = 0;
    int lastTrackCount = 0;

    std::function<void()> popOutCallback;
    std::function<void(te::Plugin&)> openPluginEditorCallback;
    std::function<void(int)> trackSelectedCallback;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> stripsViewportBounds;
    juce::Rectangle<int> masterDividerBounds;
    juce::Rectangle<int> masterStripBounds;

    juce::TextButton filterAllBtn { "All" };
    juce::TextButton filterAudioBtn { "Audio" };
    juce::TextButton filterMidiBtn { "MIDI" };
    juce::TextButton filterBussesBtn { "Busses" };
    juce::TextButton addAuxBusBtn { "+ Aux Bus" };
    juce::TextButton popOutBtn { "Pop Out (Ctrl+2)" };

    juce::Viewport stripsViewport;
    std::unique_ptr<StripRackComponent> stripRack;
    std::vector<std::unique_ptr<ChannelStripComponent>> trackStrips;
    std::unique_ptr<ChannelStripComponent> masterStrip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerViewComponent)
};

} // namespace kantus
