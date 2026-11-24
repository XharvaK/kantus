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
class StudioReverbPlugin;
class TapeDelayPlugin;
class StudioModulationPlugin;

/** Tempo sync controls for Tracktion's stock Delay: a division picker that follows the edit tempo. */
class DelaySyncBar final : public juce::Component,
                           private juce::Timer {
public:
    DelaySyncBar(te::DelayPlugin& plugin, NormaLookAndFeel& laf);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    bool isSyncEnabled() const noexcept { return syncButton.getToggleState(); }
    juce::String getDivision() const { return activeDivision; }
    juce::String getDivisionBoxTextForTests() const { return divisionBox.getText(); }

    /** Sets the division and applies it when sync is on. Returns false for an unknown division. */
    bool setDivision(const juce::String& division);
    /** Turns tempo sync on or off. Applying is one undo step. */
    void setSyncEnabled(bool enabled);
    /** Writes the current division at the current tempo. */
    bool applyToPlugin();

    /** Test seam: the readout text, such as "Sync off" or "N ms at X BPM". */
    juce::String getReadoutTextForTests() const { return readout.getText(); }

private:
    void applyThemeColours();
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
    void lookAndFeelChanged() override;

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
    /** Test seam: the text of the tempo sync readout, or an empty string when there is no sync bar. */
    juce::String getDelayReadoutTextForTests() const;
    /** Test seam: the tooltip of a generic parameter row's slider. */
    juce::String getParameterRowTooltipForTests(int rowIndex) const;

private:
    struct ParameterRow;
    void applyThemeColours();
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
    juce::Label emptyLabel;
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
    void lookAndFeelChanged() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    bool keyPressed(const juce::KeyPress& key) override;

    /** Test seam: presses the Flat button. */
    void pressResetForTests()
    {
        if (resetButton.onClick)
            resetButton.onClick();
    }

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
    bool wheelGestureOpen = false;
    double lastWheelTickMs = 0.0;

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
    void lookAndFeelChanged() override;

    /** Test seam: re-reads the plugin state into the controls, labels and tooltips. */
    void refreshForTests() { syncFromPlugin(); }
    /** Test seam: the tooltip of the gate toggle. */
    juce::String getGateToggleTooltipForTests() { return gateEnableButton.getTooltip(); }
    /** Test seam: the tooltip of a parameter row slider. Rows are gate threshold, compressor threshold,
        ratio, attack, release, makeup, then limiter ceiling. Returns an empty string for an unknown index. */
    juce::String getRowTooltipForTests(int rowIndex)
    {
        const std::array<ParamRow*, 7> rowsInOrder {
            &gateThresholdRow, &compThresholdRow, &compRatioRow, &compAttackRow,
            &compReleaseRow, &compMakeupRow, &limiterCeilingRow
        };
        if (rowIndex < 0 || rowIndex >= static_cast<int>(rowsInOrder.size()))
            return {};
        return rowsInOrder[static_cast<std::size_t>(rowIndex)]->slider.getTooltip();
    }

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
                      const juce::String& tooltipText,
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
    void lookAndFeelChanged() override;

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

/** Shared reusable rotary knob slot with title, rotary slider, and tabular readout. */
struct StudioKnobControl {
    juce::String paramId;
    juce::String shortLabel;
    juce::Label title;
    juce::Slider slider;
    juce::Label readout;
    te::AutomatableParameter::Ptr parameter;
    juce::Rectangle<int> cellBounds;
};

/** Dedicated Norma editor for Kantus Studio Reverb. */
class StudioReverbEditorView final : public juce::Component,
                                     private juce::Timer {
public:
    StudioReverbEditorView(StudioReverbPlugin& plugin, NormaLookAndFeel& laf);
    ~StudioReverbEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioReverbPlugin> reverbPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

    juce::TextButton bypassButton { "Active" };
    juce::ComboBox presetBox;
    std::array<juce::TextButton, 6> modeButtons;
    std::array<StudioKnobControl, 10> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioReverbEditorView)
};

/** Dedicated Norma editor for Kantus Tape Delay. */
class TapeDelayEditorView final : public juce::Component,
                                  private juce::Timer {
public:
    TapeDelayEditorView(TapeDelayPlugin& plugin, NormaLookAndFeel& laf);
    ~TapeDelayEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<TapeDelayPlugin> delayPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> syncRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

    juce::TextButton bypassButton { "Active" };
    juce::ComboBox presetBox;
    juce::ComboBox syncDivisionBox;
    juce::TextButton pingPongButton { "Ping-Pong" };
    std::array<StudioKnobControl, 8> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeDelayEditorView)
};

/** Dedicated Norma editor for Kantus Studio Modulation. */
class StudioModulationEditorView final : public juce::Component,
                                         private juce::Timer {
public:
    StudioModulationEditorView(StudioModulationPlugin& plugin, NormaLookAndFeel& laf);
    ~StudioModulationEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioModulationPlugin> modPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    float visualPhase = 0.0f;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

    juce::TextButton bypassButton { "Active" };
    juce::ComboBox presetBox;
    std::array<juce::TextButton, 4> modeButtons;
    juce::ToggleButton syncButton { "Sync" };
    juce::ComboBox syncDivisionBox;
    std::array<StudioKnobControl, 6> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioModulationEditorView)
};

/**
 * Opens a Norma-styled DialogWindow for Kantus built-in DSP plugins.
 * Auto-closes safely if the plugin or its track is deleted/undone, applies
 * Windows 11 native dark titlebar chrome + Kantus icon, and forwards global
 * transport/undo shortcuts via globalKeyListener.
 * Returns nullptr if plugin is not one of the 3 built-in DSP plugins so callers
 * can fall back to PluginEditorWindowManager for VST3 plugins.
 */
/**
 * Builds the Norma editor component for a built-in DSP plugin without opening a window.
 * Returns nullptr when the plugin has no editor (for example a zero parameter utility).
 * The returned component owns no plugin state; the plugin must outlive it.
 */
std::unique_ptr<juce::Component> createBuiltInEditorComponent(
    te::Plugin& plugin,
    NormaLookAndFeel& laf);

std::unique_ptr<juce::DialogWindow> createBuiltInEditorWindow(
    te::Plugin& plugin,
    NormaLookAndFeel& laf,
    juce::Component* anchor,
    std::function<void()> onClose,
    juce::KeyListener* globalKeyListener = nullptr);

} // namespace kantus
