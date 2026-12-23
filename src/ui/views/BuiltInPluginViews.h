#pragma once

#include "ui/KantusKnob.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

class ChannelEqPlugin;
class ChannelDynamicsPlugin;
class MasterLimiterPlugin;
class UtilityTunerPlugin;
class StudioReverbPlugin;
class TapeDelayPlugin;
class StudioModulationPlugin;
class StudioFilterPlugin;
class StudioDrivePlugin;
class StudioMeterPlugin;
class StudioOscillatorPlugin;
class KantusArpeggiatorPlugin;
class KantusChordTriggerPlugin;
class KantusMidiTransposerPlugin;

/** Message-thread counters for the plugin-view paint caches. Compiled in always (a few
    integers) so the P4 self-tests can prove a cached path or string was not rebuilt. */
struct PluginViewCounters {
    int eqPaintCalls = 0;
    int eqSpectrumPathBuilds = 0;
    int eqBandPathBuilds = 0;
    int eqResponsePathBuilds = 0;
    int eqResponseEvaluations = 0;
    int eqReadoutStringBuilds = 0;
    int eqModelWrites = 0;
    int dynamicsPaintCalls = 0;
    int dynamicsCardPaints = 0;
    int dynamicsParamStringBuilds = 0;
    int dynamicsGrStringBuilds = 0;
    int limiterGrStringBuilds = 0;
    int reverbPathBuilds = 0;
    int reverbStringBuilds = 0;
    int modulationPathBuilds = 0;
    int filterPathBuilds = 0;
    int filterEvaluations = 0;
    int drivePathBuilds = 0;
    int driveStringBuilds = 0;
    int deEsserPathBuilds = 0;
    int meterStringBuilds = 0;
    int genericValueStrings = 0;
    int fxPanelSyncCalls = 0;

    void reset() noexcept;
};

PluginViewCounters& pluginViewCounters();

/** Unified Norma Studio Plugin Header: title + preset picker (< > steppers) + A/B compare + Reset + Active/Bypass. */
class PluginHeaderBar final : public juce::Component {
public:
    PluginHeaderBar(te::Plugin& plugin,
                    NormaLookAndFeel& laf,
                    const juce::String& displayTitle,
                    std::function<void()> onStateChanged,
                    std::function<void()> onResetOverride = {},
                    const juce::String& resetButtonText = "Reset");
    ~PluginHeaderBar() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void refreshFromPlugin();
    void applyThemeColours();
    void triggerResetForTests();

private:
    void stepPreset(int delta);
    void toggleABCompare();
    juce::ValueTree captureSnapshot() const;
    void restoreSnapshot(const juce::ValueTree& snap);

    te::SafeSelectable<te::Plugin> pluginRef;
    NormaLookAndFeel& laf;
    juce::String titleText;
    juce::String subtitleText;
    std::function<void()> onStateChanged;
    std::function<void()> onResetOverride;

    juce::Rectangle<int> titleArea;
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton abButton { "A" };
    juce::TextButton resetButton { "Reset" };
    juce::TextButton bypassButton { "On" };

    bool showingB = false;
    bool hasSnapshotA = false;
    bool hasSnapshotB = false;
    juce::ValueTree snapshotA;
    juce::ValueTree snapshotB;
    bool updatingPresetBox = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginHeaderBar)
};

/** Shared reusable rotary KantusKnob slot with title, rotary slider, and tabular readout. */
struct StudioKnobControl {
    juce::String paramId;
    juce::String shortLabel;
    juce::Label title;
    std::unique_ptr<KantusKnob> slider;
    juce::Label readout;
    te::AutomatableParameter::Ptr parameter;
    juce::Rectangle<int> cellBounds;
};

namespace studio_ui {

int px(float v) noexcept;
juce::String formatFrequencyHz(float hz);
juce::String formatSignedDb(float db);
void beginGestureTransaction(te::Plugin* plugin, const juce::String& label);
/** Joined buttons in one row. Each gets the width of its word, and they share what is left. */
template <typename Buttons>
void layoutJoinedButtons(Buttons& buttons, juce::Rectangle<int> row, NormaLookAndFeel& laf)
{
    const auto font = laf.makeFont(norma::core::text::label);
    std::vector<float> words;
    for (auto& button : buttons)
        words.push_back(juce::GlyphArrangement::getStringWidth(font, button.getButtonText()));

    const float spare = static_cast<float>(row.getWidth()) - std::accumulate(words.begin(), words.end(), 0.0f);
    const float each = spare / static_cast<float>(words.size());
    float right = static_cast<float>(row.getX());
    std::size_t i = 0;
    for (auto& button : buttons) {
        const float left = right;
        right += words[i++] + each;
        button.setBounds(row.withLeft(juce::roundToInt(left)).withRight(juce::roundToInt(right)));
    }
}

void styleTogglePill(juce::TextButton& button,
                     const NormaLookAndFeel& laf,
                     bool isActive,
                     std::uint32_t activeBg,
                     std::uint32_t activeFg);
te::AutomatableParameter::Ptr findParamById(te::Plugin& plugin, const juce::String& paramId);

void setupStudioKnob(juce::Component& owner,
                     NormaLookAndFeel& laf,
                     te::Plugin& plugin,
                     StudioKnobControl& slot,
                     const juce::String& paramId,
                     const juce::String& shortLabel,
                     bool& updatingFlag,
                     std::function<void()> onUpdated);
void syncStudioKnob(StudioKnobControl& slot);
void applyStudioKnobTheme(StudioKnobControl& slot, const NormaLookAndFeel& laf);

template <std::size_t N>
void layoutKnobGrid(std::array<StudioKnobControl, N>& knobs,
                    juce::Rectangle<int> bounds,
                    int cols,
                    int rowsCount)
{
    if (cols <= 0 || rowsCount <= 0)
        return;
    const int gap = px(norma::core::space::s6);
    const int labelH = px(norma::core::font::lineHeight::xs);
    const int cellW = std::max(1, (bounds.getWidth() - gap * (cols - 1)) / cols);
    const int cellH = std::max(1, (bounds.getHeight() - gap * (rowsCount - 1)) / rowsCount);

    for (std::size_t i = 0; i < N; ++i) {
        const int r = static_cast<int>(i) / cols;
        const int c = static_cast<int>(i) % cols;
        auto cell = juce::Rectangle<int>(bounds.getX() + c * (cellW + gap),
                                         bounds.getY() + r * (cellH + gap),
                                         cellW,
                                         cellH);
        knobs[i].cellBounds = cell;
        knobs[i].title.setBounds(cell.removeFromTop(labelH));
        knobs[i].readout.setBounds(cell.removeFromBottom(labelH));
        if (knobs[i].slider != nullptr)
            knobs[i].slider->setBounds(cell.reduced(px(norma::core::space::s4), 0));
    }
}

void paintEditorChromeSurface(juce::Graphics& g,
                              const NormaLookAndFeel& laf,
                              juce::Rectangle<int> displayBounds,
                              juce::Rectangle<int> controlsCardBounds);

} // namespace studio_ui

/** Tempo sync controls for Tracktion's stock Delay fallback. */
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

    bool setDivision(const juce::String& division);
    void setSyncEnabled(bool enabled);
    bool applyToPlugin();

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

/** Generic parameter panel for VST3 fallbacks without a custom view. */
class GenericPluginEditorView final : public juce::Component,
                                      private juce::Timer {
public:
    GenericPluginEditorView(te::Plugin& plugin, NormaLookAndFeel& laf, juce::UndoManager* undoManager);
    ~GenericPluginEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    int getParameterRowCount() const noexcept { return static_cast<int>(rows.size()); }
    bool hasDelaySyncControls() const noexcept { return delaySync != nullptr; }
    bool setDelayDivisionForTests(const juce::String& division);
    void setDelaySyncEnabledForTests(bool enabled);
    juce::String getDelayDivisionBoxTextForTests() const;
    int getDelayLengthMsForTests() const;
    juce::String getDelayReadoutTextForTests() const;
    juce::String getParameterRowTooltipForTests(int rowIndex) const;
    void runTimerTickForTests() { timerCallback(); }

private:
    struct ParameterRow;
    void applyThemeColours();
    void timerCallback() override;
    void refreshValues();

    te::Plugin& plugin;
    NormaLookAndFeel& laf;
    juce::UndoManager* undoManager = nullptr;
    std::unique_ptr<PluginHeaderBar> headerBar;
    juce::Viewport viewport;
    juce::Component content;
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
    void visibilityChanged() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    bool keyPressed(const juce::KeyPress& key) override;

    void pressResetForTests() { headerBar.triggerResetForTests(); }

    // Test seams: geometry, the preview band and the shown readouts of the P4 cache checks.
    juce::Rectangle<int> getGraphBoundsForTests() const noexcept { return graphBounds; }
    juce::Point<float> getBandNodePointForTests(int bandIndex) const;
    float getDisplayBandFreqForTests(int bandIndex) const;
    float getDisplayBandGainForTests(int bandIndex) const;
    float getGainSliderValueForTests() const noexcept { return static_cast<float>(gainSlider.getValue()); }
    float getQSliderValueForTests() const noexcept { return static_cast<float>(qSlider.getValue()); }
    float getGainSliderMinimumForTests() const noexcept { return static_cast<float>(gainSlider.getMinimum()); }
    float getGainSliderMaximumForTests() const noexcept { return static_cast<float>(gainSlider.getMaximum()); }
    float getQSliderMinimumForTests() const noexcept { return static_cast<float>(qSlider.getMinimum()); }
    float getQSliderMaximumForTests() const noexcept { return static_cast<float>(qSlider.getMaximum()); }
    void clickBandToggleForTests()
    {
        bandEnableButton.setToggleState(!bandEnableButton.getToggleState(), juce::sendNotification);
    }
    float xToFreqForTests(float x) const noexcept { return xToFreq(x); }
    float yToDbForTests(float y) const noexcept { return yToDb(y); }

private:
    static constexpr int kNumBands = 8;
    static constexpr int kNumSpectrumBins = 64;

    void timerCallback() override;
    void syncControlsFromSelectedBand();
    void applyControlsToSelectedBand();
    void selectBand(int bandIndex);
    bool commitDragPreview(); ///< true when it wrote the band
    void beginDragPreview(int bandIndex);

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
    std::uint64_t lastDisplayKey = 0;

    // Cached paint geometry: rebuilt only when the shown values or the rect change.
    juce::Path spectrumFillPath;
    juce::Path spectrumStrokePath;
    juce::Path bandCurvePath;
    juce::Path responseCurvePath;
    juce::Path responseFillPath;
    std::uint64_t spectrumPathKey = 0;
    std::uint64_t responsePathKey = 0;
    bool hasCachedSpectrumPath = false;
    bool hasCachedResponsePath = false;
    bool spectrumHasVisible = false;

    // Local drag preview: written to the plugin at most every 66 ms and on mouse-up.
    int dragPreviewBand = -1;
    bool dragPreviewEnabled = false;
    int dragPreviewType = 0;
    float dragPreviewFreqHz = 1000.0f;
    float dragPreviewGainDb = 0.0f;
    float dragPreviewQ = 1.0f;
    double lastDragWriteMs = 0.0;

    juce::String freqReadoutText;
    juce::String gainReadoutText;
    juce::String qReadoutText;
    std::uint64_t readoutKey = 0;
    bool hasCachedReadouts = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> graphBounds;
    juce::Rectangle<int> inspectorCardBounds;
    juce::Rectangle<int> freqReadoutBounds;
    juce::Rectangle<int> gainReadoutBounds;
    juce::Rectangle<int> qReadoutBounds;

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

    void refreshForTests() { syncFromPlugin(); }
    void runTimerTickForTests() { timerCallback(); }
    juce::Rectangle<int> getMeterCardBoundsForTests() const noexcept { return meterCardBounds; }
    juce::String getGateToggleTooltipForTests() { return gateEnableButton.getTooltip(); }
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
    double getRowSliderValueForTests(int rowIndex) const
    {
        const auto* slider = rowSliderForTests(rowIndex);
        return slider != nullptr ? slider->getValue() : 0.0;
    }
    double getRowSliderMinimumForTests(int rowIndex) const
    {
        const auto* slider = rowSliderForTests(rowIndex);
        return slider != nullptr ? slider->getMinimum() : 0.0;
    }
    double getRowSliderMaximumForTests(int rowIndex) const
    {
        const auto* slider = rowSliderForTests(rowIndex);
        return slider != nullptr ? slider->getMaximum() : 0.0;
    }
    double getRowDoubleClickDefaultForTests(int rowIndex) const
    {
        const auto* slider = rowSliderForTests(rowIndex);
        return slider != nullptr ? slider->getDoubleClickReturnValue() : 0.0;
    }
    void doubleClickRowForTests(int rowIndex)
    {
        auto* slider = const_cast<juce::Slider*>(rowSliderForTests(rowIndex));
        if (slider != nullptr)
            slider->setValue(slider->getDoubleClickReturnValue(), juce::sendNotificationSync);
    }
    void clickGateToggleForTests()
    {
        gateEnableButton.setToggleState(!gateEnableButton.getToggleState(), juce::sendNotification);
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
    void refreshParamValueTexts();
    void refreshGrText();
    const juce::Slider* rowSliderForTests(int rowIndex) const
    {
        const std::array<const ParamRow*, 7> rowsInOrder {
            &gateThresholdRow, &compThresholdRow, &compRatioRow, &compAttackRow,
            &compReleaseRow, &compMakeupRow, &limiterCeilingRow
        };
        if (rowIndex < 0 || rowIndex >= static_cast<int>(rowsInOrder.size()))
            return nullptr;
        return &rowsInOrder[static_cast<std::size_t>(rowIndex)]->slider;
    }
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
    std::uint64_t lastDisplayKey = 0;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> gateCardBounds;
    juce::Rectangle<int> compCardBounds;
    juce::Rectangle<int> limiterCardBounds;
    juce::Rectangle<int> meterCardBounds;
    juce::Rectangle<int> grWellBounds;
    juce::Rectangle<int> grValueBounds;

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

    std::array<juce::String, 7> paramValueTexts;
    std::array<int, 7> paramValueKeys {};
    std::array<bool, 7> paramValueValid {};
    juce::String grText { "0.0 dB" };
    int lastGrTenths = 0;
    bool grTextValid = false;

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
    std::uint64_t lastDisplayKey = 0;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> tunerPanelBounds;
    juce::Rectangle<int> controlsCardBounds;
    juce::Rectangle<int> gainLabelBounds;
    juce::Rectangle<int> gainValueBounds;
    juce::Rectangle<int> widthLabelBounds;
    juce::Rectangle<int> widthValueBounds;

    juce::TextButton polarityButton;
    juce::TextButton monoButton { "Stereo" };

    juce::Slider gainSlider;
    juce::Slider widthSlider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UtilityTunerEditorView)
};

/** Dedicated Norma editor for Kantus Studio Reverb. */
class StudioReverbEditorView final : public juce::Component,
                                     private juce::Timer {
public:
    StudioReverbEditorView(StudioReverbPlugin& plugin, NormaLookAndFeel& laf);
    ~StudioReverbEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioReverbPlugin> reverbPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    juce::Path decayPath;
    std::uint64_t decayPathKey = 0;
    bool hasCachedDecayPath = false;
    juce::String reverbBadgeText;
    juce::String reverbBandText;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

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
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<TapeDelayPlugin> delayPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> syncRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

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

    /** Freezes the animated LFO display so a screenshot capture renders one stable frame.
        The display also freezes by itself while the plugin processes no audio. */
    static void setAnimationFrozenForScreenshots(bool frozen);
    static bool isAnimationFrozenForScreenshots();
    void setVisualPhaseForTests(float phase) { visualPhase = phase; }

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioModulationPlugin> modPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    float visualPhase = 0.0f;
    std::uint64_t lastProcessedBlocks = 0;
    std::uint64_t lastDisplayKey = 0;

    juce::Path lfoPathL;
    juce::Path lfoPathR;
    std::uint64_t lfoPathKey = 0;
    bool hasCachedLfoPaths = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

    std::array<juce::TextButton, 4> modeButtons;
    juce::ToggleButton syncButton { "Sync" };
    juce::ComboBox syncDivisionBox;
    std::array<StudioKnobControl, 6> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioModulationEditorView)
};

/** Dedicated Norma editor for Kantus Studio Filter. */
class StudioFilterEditorView final : public juce::Component,
                                     private juce::Timer {
public:
    StudioFilterEditorView(StudioFilterPlugin& plugin, NormaLookAndFeel& laf);
    ~StudioFilterEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioFilterPlugin> filterPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    juce::Path filterCurvePath;
    juce::Path filterFillPath;
    std::uint64_t filterCurveKey = 0;
    bool hasCachedFilterCurve = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;

    std::array<juce::TextButton, 4> modeButtons;
    std::array<juce::TextButton, 2> slopeButtons;
    std::array<StudioKnobControl, 4> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioFilterEditorView)
};

/** Dedicated Norma editor for Kantus Studio Drive. */
class StudioDriveEditorView final : public juce::Component,
                                    private juce::Timer {
public:
    StudioDriveEditorView(StudioDrivePlugin& plugin, NormaLookAndFeel& laf);
    ~StudioDriveEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioDrivePlugin> drivePlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    float smoothedActivity = 0.0f;
    std::uint64_t lastDisplayKey = 0;

    juce::Path shaperPath;
    std::uint64_t shaperPathKey = 0;
    bool hasCachedShaperPath = false;
    juce::String driveModeText;
    juce::String drivePercentText;
    std::uint64_t driveTextKey = 0;
    bool hasCachedDriveText = false;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> driveMeterBounds;
    juce::Rectangle<int> controlsCardBounds;

    std::array<juce::TextButton, 4> modeButtons;
    std::array<StudioKnobControl, 5> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioDriveEditorView)
};

/** Dedicated Norma editor for Master Limiter. */
class MasterLimiterEditorView final : public juce::Component,
                                      private juce::Timer {
public:
    MasterLimiterEditorView(MasterLimiterPlugin& plugin, NormaLookAndFeel& laf);
    ~MasterLimiterEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<MasterLimiterPlugin> limiterPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    float smoothedGrDb = 0.0f;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    juce::String grText { "-0.0 dB" };
    int lastGrTenths = 0;
    bool grTextValid = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> meterCardBounds;
    juce::Rectangle<int> controlsCardBounds;

    struct LimiterKnob {
        juce::Label title;
        std::unique_ptr<KantusKnob> slider;
        juce::Label readout;
    };
    std::array<LimiterKnob, 3> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterLimiterEditorView)
};

/** Dedicated Norma editor for De-Esser (AirWindows DeBess engine). */
class DeEsserEditorView final : public juce::Component,
                                private juce::Timer {
public:
    DeEsserEditorView(te::Plugin& plugin, NormaLookAndFeel& laf);
    ~DeEsserEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<te::Plugin> pluginRef;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    juce::Path sibilancePath;
    std::uint64_t sibilancePathKey = 0;
    bool hasCachedSibilancePath = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> displayBounds;
    juce::Rectangle<int> controlsCardBounds;
    juce::TextButton essVoxButton { "Softens only the s" };
    std::array<StudioKnobControl, 4> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeEsserEditorView)
};

/** Dedicated Norma editor for Pitch Shift. */
class PitchShiftEditorView final : public juce::Component,
                                   private juce::Timer {
public:
    PitchShiftEditorView(te::PitchShiftPlugin& plugin, NormaLookAndFeel& laf);
    ~PitchShiftEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();
    void setSemitones(float value);

    te::SafeSelectable<te::PitchShiftPlugin> pitchPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> readoutBounds;
    juce::Rectangle<int> controlsCardBounds;
    std::array<juce::TextButton, 5> stepButtons;
    std::array<StudioKnobControl, 1> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PitchShiftEditorView)
};

/** Dedicated Norma editor for Studio Meter. */
class StudioMeterEditorView final : public juce::Component,
                                    private juce::Timer {
public:
    StudioMeterEditorView(StudioMeterPlugin& plugin, NormaLookAndFeel& laf);
    ~StudioMeterEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

    void runTimerTickForTests() { timerCallback(); }

private:
    void timerCallback() override;
    void syncFromPlugin();
    bool refreshDisplayStrings(float momentaryLufs, float shortTermLufs,
                               float maxPeakDb, float correlation);

    te::SafeSelectable<StudioMeterPlugin> meterPlugin;
    NormaLookAndFeel& laf;
    std::uint64_t lastDisplayKey = 0;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    juce::String momentaryLufsText { "--.- LUFS" };
    juce::String shortTermLufsText { "--.- LUFS" };
    juce::String truePeakText { "--.- dBFS" };
    juce::String correlationText { "0.00" };
    std::array<int, 4> meterTextKeys {};
    std::array<bool, 4> meterTextValid {};
    juce::Rectangle<int> meterBarsBounds;
    juce::Rectangle<int> meterCardsBounds;
    std::array<float, 4> lastMeterLevels {};
    bool meterLevelsValid = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> targetRowBounds;
    juce::Rectangle<int> displayBounds;
    std::array<juce::TextButton, 3> targetButtons;
    juce::TextButton resetPeakBtn { "Reset peak" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioMeterEditorView)
};

/** Dedicated Norma editor for safe Test Oscillator (starts muted). */
class TestOscillatorEditorView final : public juce::Component,
                                       private juce::Timer {
public:
    TestOscillatorEditorView(StudioOscillatorPlugin& plugin, NormaLookAndFeel& laf);
    ~TestOscillatorEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<StudioOscillatorPlugin> oscPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> safetyRowBounds;
    juce::Rectangle<int> waveRowBounds;
    juce::Rectangle<int> quickFreqRowBounds;
    juce::Rectangle<int> controlsCardBounds;

    juce::TextButton tonePowerButton { "The tone is off" };
    std::array<juce::TextButton, 6> waveButtons;
    std::array<juce::TextButton, 4> quickFreqButtons;
    std::array<StudioKnobControl, 2> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TestOscillatorEditorView)
};

/** Dedicated Norma editor for Arpeggiator MIDI FX. */
class ArpeggiatorEditorView final : public juce::Component,
                                    private juce::Timer {
public:
    ArpeggiatorEditorView(KantusArpeggiatorPlugin& plugin, NormaLookAndFeel& laf);
    ~ArpeggiatorEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<KantusArpeggiatorPlugin> arpPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> modeRowBounds;
    juce::Rectangle<int> controlsCardBounds;
    juce::Rectangle<int> velocityRowBounds;

    std::array<juce::TextButton, 6> modeButtons;
    juce::ComboBox rateBox;
    juce::ComboBox velocityModeBox;
    juce::TextButton latchButton { "Hold" };
    juce::TextButton panicButton { "Stop notes" };
    std::array<StudioKnobControl, 4> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArpeggiatorEditorView)
};

/** Dedicated Norma editor for Chord Trigger MIDI FX. */
class ChordTriggerEditorView final : public juce::Component,
                                     private juce::Timer {
public:
    ChordTriggerEditorView(KantusChordTriggerPlugin& plugin, NormaLookAndFeel& laf);
    ~ChordTriggerEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<KantusChordTriggerPlugin> chordPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> topCardBounds;
    juce::Rectangle<int> controlsCardBounds;

    juce::ComboBox voicingBox;
    juce::ComboBox rootKeyBox;
    juce::ComboBox spreadBox;
    juce::TextButton smartDiatonicButton { "Stay in the key" };
    std::array<StudioKnobControl, 1> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordTriggerEditorView)
};

/** Dedicated Norma editor for MIDI Transposer MIDI FX. */
class MidiTransposerEditorView final : public juce::Component,
                                       private juce::Timer {
public:
    MidiTransposerEditorView(KantusMidiTransposerPlugin& plugin, NormaLookAndFeel& laf);
    ~MidiTransposerEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<KantusMidiTransposerPlugin> transPlugin;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;

    PluginHeaderBar headerBar;
    juce::Rectangle<int> topCardBounds;
    juce::Rectangle<int> controlsCardBounds;

    juce::ComboBox scaleBox;
    juce::ComboBox rootKeyBox;
    std::array<StudioKnobControl, 3> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiTransposerEditorView)
};

/** Shared Norma panel for the five utility MIDI effects: header, a one line summary,
    up to two labelled combo boxes and up to five parameter knobs. */
class MidiUtilityPanelView final : public juce::Component,
                                   private juce::Timer {
public:
    struct KnobSpec {
        juce::String paramId;
        juce::String label;
    };

    struct ComboSpec {
        juce::String paramId;
        juce::String label;
        juce::StringArray items;
    };

    MidiUtilityPanelView(te::Plugin& plugin,
                         NormaLookAndFeel& laf,
                         juce::String summary,
                         std::vector<ComboSpec> combos,
                         std::vector<KnobSpec> knobs);
    ~MidiUtilityPanelView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

    static constexpr int kMaxKnobs = 5;
    static constexpr int kMaxCombos = 2;

private:
    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();

    te::SafeSelectable<te::Plugin> pluginRef;
    NormaLookAndFeel& laf;
    bool updatingControls = false;
    std::uint64_t lastParamKey = 0;
    bool hasParamKey = false;
    juce::String summaryText;
    int knobCount = 0;
    int comboCount = 0;

    PluginHeaderBar headerBar;
    juce::Label summaryLabel;
    juce::Rectangle<int> combosRowBounds;
    juce::Rectangle<int> controlsCardBounds;

    std::array<juce::Label, kMaxCombos> comboTitles;
    std::array<juce::ComboBox, kMaxCombos> comboBoxes;
    std::array<juce::String, kMaxCombos> comboParamIds;
    std::array<StudioKnobControl, kMaxKnobs> knobs;
    std::array<juce::String, kMaxKnobs> knobParamIds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiUtilityPanelView)
};

/** Shared native Norma panel for the exposed Tracktion effects whose controls are plain
    state values (Chorus, Phaser), with an optional impulse response loader row. */
class TracktionFxPanelView final : public juce::Component,
                                   private juce::Timer
{public:
    struct SliderSpec {
        juce::String name;
        double minValue = 0.0;
        double maxValue = 1.0;
        double interval = 0.0;
        juce::String suffix;
        std::function<double()> get;
        std::function<void(double)> set;
        std::function<juce::String()> readout;
        std::function<void()> onGestureBegin;
        std::function<void()> onGestureEnd;
    };

    TracktionFxPanelView(te::Plugin& plugin,
                         NormaLookAndFeel& laf,
                         std::vector<SliderSpec> specs,
                         bool withImpulseResponseLoader);

    ~TracktionFxPanelView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    int getControlCountForTests() const noexcept { return static_cast<int>(rows.size()); }
    void setControlValueForTests(int index, double value);
    double getControlValueForTests(int index) const;
    void runTimerTickForTests() { timerCallback(); }

private:
    struct Row {
        SliderSpec spec;
        juce::Label title;
        juce::Label readout;
        juce::Slider slider;
        juce::Rectangle<int> cellBounds;
    };

    void timerCallback() override;
    void syncFromPlugin();
    void applyThemeColours();
    void chooseImpulseResponse();
    void setImpulseFile(const juce::File& file);
    std::uint64_t computeDisplayKey() const;

    te::SafeSelectable<te::Plugin> pluginRef;
    NormaLookAndFeel& laf;
    PluginHeaderBar headerBar;
    juce::Rectangle<int> cardBounds;
    juce::Rectangle<int> impulseBounds;
    std::vector<std::unique_ptr<Row>> rows;
    bool withImpulseLoader = false;
    std::uint64_t lastDisplayKey = 0;
    bool hasDisplayKey = false;
    juce::TextButton loadIrButton { "Load..." };
    juce::Label impulseName;
    std::unique_ptr<juce::FileChooser> chooser;
};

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
