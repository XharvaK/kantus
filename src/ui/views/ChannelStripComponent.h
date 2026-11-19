#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;
class ProjectController;
class ChannelEqPlugin;
class ChannelDynamicsPlugin;

/**
 * Reusable Logic-style Channel Strip card for both the Inspector dual-strip
 * and the scrollable MixerViewComponent (plus pinned Stereo Out master strip).
 */
class ChannelStripComponent final : public juce::Component {
public:
    enum class TrackKind {
        audio,
        midi,
        bus,
        master
    };

    ChannelStripComponent(te::Edit& edit,
                          PluginHostManager& pluginHost,
                          ProjectController& projectController,
                          NormaLookAndFeel& laf,
                          bool isMasterStrip = false);
    ~ChannelStripComponent() override;

    void setTrack(te::AudioTrack* track);
    te::AudioTrack* getTrack() const noexcept { return audioTrack; }
    void setEdit(te::Edit& newEdit);
    void setSelected(bool shouldBeSelected);
    bool isSelected() const noexcept { return selected; }
    bool isMaster() const noexcept { return masterStrip; }

    void setMeterLevels(float peakL, float peakR, float gainReductionDb = 0.0f);
    void refreshFromTrack();

    static TrackKind classifyTrack(const te::AudioTrack& track);

    // Callbacks wired by Inspector / MixerViewComponent
    std::function<void(te::AudioTrack*)> onSelectTrack;
    std::function<void(te::Plugin&)> onOpenPluginEditor;
    std::function<void()> onTrackStateChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    static constexpr int kMaxVisibleFxSlots = 4;

    enum class HoverZone {
        none,
        eqThumb,
        inputSlot,
        fxSlot0,
        fxSlot1,
        fxSlot2,
        fxSlot3,
        addFx,
        sendSlot,
        sendPrePost,
        outputSlot
    };

    struct StripLayout {
        int visibleFxSlots = kMaxVisibleFxSlots;
        bool showSeparateAddFx = true;
        bool showOutputSlot = true;
        bool twoRowRims = false;

        juce::Rectangle<int> titleRect;
        juce::Rectangle<int> eqRect;
        juce::Rectangle<int> inputRect;
        std::array<juce::Rectangle<int>, kMaxVisibleFxSlots> fxRects {};
        juce::Rectangle<int> addFxRect;
        juce::Rectangle<int> sendRect;
        juce::Rectangle<int> sendPrePostRect;
        juce::Rectangle<int> outputRect;
        juce::Rectangle<int> rimsRect;
        juce::Rectangle<int> panRowRect;
        juce::Rectangle<int> panSliderRect;
        juce::Rectangle<int> panReadoutRect;
        juce::Rectangle<int> faderRect;
        juce::Rectangle<int> stereoMeterRect;
        juce::Rectangle<int> grBarRect;
        juce::Rectangle<int> dbRect;
    };

    class SemanticToggleButton;

    StripLayout computeLayout(juce::Rectangle<int> area) const;
    HoverZone hitTestZone(juce::Point<int> pos) const noexcept;
    void updateHoverZone(juce::Point<int> pos);

    te::PluginList* getActivePluginList() const noexcept;
    te::VolumeAndPanPlugin* getActiveVolumePlugin() const noexcept;
    ChannelEqPlugin* findChannelEq() const noexcept;
    ChannelDynamicsPlugin* findChannelDynamics() const noexcept;
    te::Plugin* findTrackInstrument() const noexcept;
    std::vector<te::Plugin*> collectInsertEffects() const;
    te::AuxSendPlugin* findPrimaryAuxSend() const noexcept;
    bool isAuxSendPreFader(const te::AuxSendPlugin& send) const noexcept;

    void attachLevelMeasurer();
    void detachLevelMeasurer();

    void handleEqThumbnailClick();
    void showInputOrInstrumentMenu();
    void showAddFxMenu();
    void showFxContextMenu(te::Plugin& plugin);
    void showAuxSendMenu();
    void toggleAuxSendPrePost();
    void showOutputRoutingMenu();

    void toggleRecordArm();
    void toggleInputMonitor();
    void toggleMute();
    void toggleSolo();

    bool isTrackArmed() const;
    bool isTrackMonitoring() const;
    juce::String getInputOrInstrumentLabel() const;
    juce::String getOutputLabel() const;
    juce::String getAuxSendLabel() const;
    int getPreFaderInsertIndex() const;

    te::Edit* edit = nullptr;
    PluginHostManager& pluginHost;
    ProjectController& projectController;
    NormaLookAndFeel& laf;
    bool masterStrip = false;
    te::AudioTrack* audioTrack = nullptr;
    bool selected = false;
    bool updatingControls = false;

    StripLayout layout;
    HoverZone hoverZone = HoverZone::none;

    bool draggingSendLevel = false;
    int sendDragStartX = 0;
    float sendDragStartPos = 0.0f;
    bool sendDidDrag = false;

    float meterPeakL = 0.0f;
    float meterPeakR = 0.0f;
    float meterGainReductionDb = 0.0f;

    juce::WeakReference<te::LevelMeasurer> attachedMeasurer;
    te::LevelMeasurer::Client measurerClient;

    std::unique_ptr<SemanticToggleButton> recordBtn;
    std::unique_ptr<SemanticToggleButton> monitorBtn;
    std::unique_ptr<SemanticToggleButton> muteBtn;
    std::unique_ptr<SemanticToggleButton> soloBtn;
    juce::Slider panSlider;
    juce::Slider volumeSlider;

    std::unique_ptr<juce::FileChooser> sfzFileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStripComponent)
};

} // namespace kantus
