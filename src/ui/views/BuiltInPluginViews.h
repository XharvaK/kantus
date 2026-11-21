#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <functional>
#include <memory>

namespace kantus {

namespace te = tracktion;

class ChannelEqPlugin;
class ChannelDynamicsPlugin;
class UtilityTunerPlugin;

/** Tempo sync controls for Tracktion's stock Delay: a division picker that follows the edit tempo. */
class DelaySyncBar final : public juce::Component,
                           private juce::Timer {
public:
    DelaySyncBar(te::DelayPlugin& plugin, NormaLookAndFeel& laf);

    void paint(juce::Graphics& g) override;
    void resized() override;

    bool isSyncEnabled() const noexcept { return syncButton.getToggleState(); }
    juce::String getDivision() const { return activeDivision; }
    juce::String getDivisionBoxTextForTests() const { return divisionBox.getText(); }

    /** Sets the division and applies it when sync is on. Returns false for an unknown division. */
    bool setDivision(const juce::String& division);
    /** Turns tempo sync on or off. Applying is one undo step. */
    void setSyncEnabled(bool enabled);
    /** Writes the current division at the current tempo. */
    bool applyToPlugin();

private:
    void timerCallback() override;
    double currentBpm() const;
    void refreshReadout();

    te::SafeSelectable<te::DelayPlugin> delayPlugin;
    NormaLookAndFeel& laf;

    juce::ToggleButton syncButton { "Sync" };
    juce::ComboBox divisionBox;
    juce::Label readout;

    bool updating = false;
    double lastBpm = 0.0;
    juce::String activeDivision = "1/4";
    juce::String lastDivision;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DelaySyncBar)
};

/** Generic parameter panel for any plugin without a custom view (stock effects, Airwindows, VST3 fallback). */
class GenericPluginEditorView final : public juce::Component,
                                      private juce::Timer {
public:
    GenericPluginEditorView(te::Plugin& plugin, NormaLookAndFeel& laf, juce::UndoManager* undoManager);
    ~GenericPluginEditorView() override;

    void resized() override;

    /** Number of parameter rows the panel built for this plugin. */
    int getParameterRowCount() const noexcept { return static_cast<int>(rows.size()); }

    /** True when the plugin is Tracktion's Delay and the tempo sync bar was built. */
    bool hasDelaySyncControls() const noexcept { return delaySync != nullptr; }

    /** Test seam: selects a division through the real control. */
    bool setDelayDivisionForTests(const juce::String& division);
    /** Test seam: turns the tempo sync control on or off. */
    void setDelaySyncEnabledForTests(bool enabled);
    /** Test seam: the text the division picker actually shows. */
    juce::String getDelayDivisionBoxTextForTests() const;
    int getDelayLengthMsForTests() const;

private:
    struct ParameterRow;
    void timerCallback() override;
    void refreshValues();

    te::Plugin& plugin;
    NormaLookAndFeel& laf;
    juce::UndoManager* undoManager = nullptr;
    juce::Viewport viewport;
    juce::Component content;
    juce::Label titleLabel;
    std::unique_ptr<DelaySyncBar> delaySync;
    std::vector<std::unique_ptr<ParameterRow>> rows;
    int rowHeight = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GenericPluginEditorView)
};

/** Interactive 8-band parametric EQ editor with live 64-bin FFT spectrum overlay. */
class ChannelEqEditorView final : public juce::Component,
                                  private juce::Timer {
public:
    ChannelEqEditorView(ChannelEqPlugin& plugin, NormaLookAndFeel& laf);
    ~ChannelEqEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    static constexpr int kNumBands = 8;
    static constexpr int kNumSpectrumBins = 64;

    void timerCallback() override;
    void syncControlsFromSelectedBand();
    void applyControlsToSelectedBand();
    void selectBand(int bandIndex);

    float freqToX(float freqHz) const noexcept;
    float xToFreq(float x) const noexcept;
    float dbToY(float db) const noexcept;
    float yToDb(float y) const noexcept;
    int hitTestBandNode(juce::Point<float> pos) const noexcept;

    te::SafeSelectable<ChannelEqPlugin> eqPlugin;
    NormaLookAndFeel& laf;

    int selectedBand = 0;
    int draggingBand = -1;
    bool updatingControls = false;

    std::array<float, kNumSpectrumBins> smoothedSpectrumDb {};

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> graphBounds;
    juce::Rectangle<int> inspectorCardBounds;
    juce::Rectangle<int> freqReadoutBounds;
    juce::Rectangle<int> gainReadoutBounds;
    juce::Rectangle<int> qReadoutBounds;

    juce::TextButton bypassButton { "Active" };
    juce::TextButton resetButton { "Flat" };
    std::array<juce::TextButton, kNumBands> bandButtons;
    juce::TextButton bandEnableButton { "Band On" };
    juce::ComboBox bandTypeBox;

    juce::Slider freqSlider;
    juce::Slider gainSlider;
    juce::Slider qSlider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelEqEditorView)
};

/** Gate, Compressor, Safety Limiter, and live Gain Reduction dB meter editor. */
class ChannelDynamicsEditorView final : public juce::Component,
                                        private juce::Timer {
public:
    ChannelDynamicsEditorView(ChannelDynamicsPlugin& plugin, NormaLookAndFeel& laf);
    ~ChannelDynamicsEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct ParamRow {
        juce::String label;
        juce::Slider slider;
        juce::Rectangle<int> labelRect;
        juce::Rectangle<int> valueRect;
    };

    void timerCallback() override;
    void syncFromPlugin();
    void configureRow(ParamRow& row,
                      const juce::String& labelText,
                      double minVal,
                      double maxVal,
                      double step,
                      double defaultVal,
                      std::function<void(double)> onChange);

    te::SafeSelectable<ChannelDynamicsPlugin> dynamicsPlugin;
    NormaLookAndFeel& laf;

    bool updatingControls = false;
    float smoothedGainReductionDb = 0.0f;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> gateCardBounds;
    juce::Rectangle<int> compCardBounds;
    juce::Rectangle<int> limiterCardBounds;
    juce::Rectangle<int> meterCardBounds;
    juce::Rectangle<int> grWellBounds;
    juce::Rectangle<int> grValueBounds;

    juce::TextButton bypassButton { "Active" };
    juce::TextButton gateEnableButton { "Gate On" };
    juce::TextButton compEnableButton { "Comp On" };
    juce::TextButton limiterEnableButton { "Limiter On" };

    ParamRow gateThresholdRow;
    ParamRow compThresholdRow;
    ParamRow compRatioRow;
    ParamRow compAttackRow;
    ParamRow compReleaseRow;
    ParamRow compMakeupRow;
    ParamRow limiterCeilingRow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelDynamicsEditorView)
};

/** Gain, Polarity, Width, Mono controls + large legible Vocal Tuner display. */
class UtilityTunerEditorView final : public juce::Component,
                                     private juce::Timer {
public:
    UtilityTunerEditorView(UtilityTunerPlugin& plugin, NormaLookAndFeel& laf);
    ~UtilityTunerEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void syncFromPlugin();

    te::SafeSelectable<UtilityTunerPlugin> utilityPlugin;
    NormaLookAndFeel& laf;

    bool updatingControls = false;
    bool tunerValid = false;
    float tunerFreqHz = 0.0f;
    int tunerMidiNote = 69;
    float smoothedCents = 0.0f;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> tunerPanelBounds;
    juce::Rectangle<int> controlsCardBounds;
    juce::Rectangle<int> gainLabelBounds;
    juce::Rectangle<int> gainValueBounds;
    juce::Rectangle<int> widthLabelBounds;
    juce::Rectangle<int> widthValueBounds;

    juce::TextButton bypassButton { "Active" };
    juce::TextButton polarityButton;
    juce::TextButton monoButton { "Stereo" };

    juce::Slider gainSlider;
    juce::Slider widthSlider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UtilityTunerEditorView)
};

/**
 * Opens a Norma-styled DialogWindow for Kantus built-in DSP plugins.
 * Auto-closes safely if the plugin or its track is deleted/undone, applies
 * Windows 11 native dark titlebar chrome + Kantus icon, and forwards global
 * transport/undo shortcuts via globalKeyListener.
 * Returns nullptr if plugin is not one of the 3 built-in DSP plugins so callers
 * can fall back to PluginEditorWindowManager for VST3 plugins.
 */
std::unique_ptr<juce::DialogWindow> createBuiltInEditorWindow(
    te::Plugin& plugin,
    NormaLookAndFeel& laf,
    juce::Component* anchor,
    std::function<void()> onClose,
    juce::KeyListener* globalKeyListener = nullptr);

} // namespace kantus
