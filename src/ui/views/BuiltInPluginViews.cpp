#include "ui/views/BuiltInPluginViews.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/BuiltInEffects.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/AutomationController.h"
#include "engine/UndoScope.h"
#include "ui/views/KantusSynthEditorView.h"
#include "ui/views/QuickSamplerView.h"
#include "ui/WindowChromeUtils.h"
#include "engine/PerfUiCounters.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace kantus {

namespace studio_ui {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

juce::String formatFrequencyHz(float hz)
{
    if (hz >= 1000.0f)
        return juce::String(hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String(hz, hz < 100.0f ? 1 : 0) + " Hz";
}

juce::String formatSignedDb(float db)
{
    if (std::abs(db) < 0.05f)
        return "0.0 dB";
    return (db > 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
}

void beginGestureTransaction(te::Plugin* plugin, const juce::String& label)
{
    if (plugin == nullptr)
        return;

    if (auto* um = plugin->getUndoManager())
        um->beginNewTransaction(label);
}

void styleTogglePill(juce::TextButton& button,
                     const NormaLookAndFeel& laf,
                     bool isActive,
                     std::uint32_t activeBg,
                     std::uint32_t activeFg)
{
    const auto& t = laf.theme();
    button.setToggleState(isActive, juce::dontSendNotification);
    button.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(activeBg));
    button.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(activeFg));
    button.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
}

te::AutomatableParameter::Ptr findParamById(te::Plugin& plugin, const juce::String& paramId)
{
    if (auto p = plugin.getAutomatableParameterByID(paramId))
        return p;
    for (auto* candidate : plugin.getAutomatableParameters()) {
        if (candidate != nullptr && candidate->paramID == paramId)
            return candidate;
    }
    return {};
}

void setupStudioKnob(juce::Component& owner,
                     NormaLookAndFeel& laf,
                     te::Plugin& plugin,
                     StudioKnobControl& slot,
                     const juce::String& paramId,
                     const juce::String& shortLabel,
                     bool& updatingFlag,
                     std::function<void()> onUpdated)
{
    slot.paramId = paramId;
    slot.shortLabel = shortLabel;
    slot.parameter = findParamById(plugin, paramId);

    slot.title.setText(shortLabel, juce::dontSendNotification);
    slot.title.setFont(laf.makeFont(norma::core::text::label));
    slot.title.setJustificationType(juce::Justification::centred);
    owner.addAndMakeVisible(slot.title);

    slot.readout.setFont(laf.makeFont(norma::core::text::label, true));
    slot.readout.setJustificationType(juce::Justification::centred);
    owner.addAndMakeVisible(slot.readout);

    slot.slider = std::make_unique<KantusKnob>(laf);
    slot.slider->setRange(0.0, 1.0, 0.0);
    slot.slider->setWantsKeyboardFocus(true);
    if (slot.parameter != nullptr) {
        if (const auto def = slot.parameter->getDefaultValue())
            slot.slider->setDoubleClickReturnValue(true, slot.parameter->valueRange.convertTo0to1(*def));
        slot.slider->setTooltip(slot.parameter->getParameterName());
        slot.slider->setValueFormatter([param = slot.parameter](double norm) {
            if (param == nullptr)
                return juce::String(norm, 2);
            const float val = param->valueRange.convertFrom0to1(static_cast<float>(norm));
            return param->valueToString(val);
        });
    }

    te::SafeSelectable<te::Plugin> safePlugin(&plugin);
    slot.slider->onDragStart = [safePlugin, &slot] {
        auto* p = safePlugin.get();
        if (p == nullptr || slot.parameter == nullptr)
            return;
        beginGestureTransaction(p, "Adjust " + slot.parameter->getParameterName());
        slot.parameter->parameterChangeGestureBegin();
    };
    slot.slider->onDragEnd = [&slot] {
        if (slot.parameter != nullptr)
            slot.parameter->parameterChangeGestureEnd();
    };
    slot.slider->onValueChange = [&slot, &updatingFlag, onUpdated = std::move(onUpdated)] {
        if (updatingFlag || slot.parameter == nullptr || slot.slider == nullptr)
            return;
        slot.parameter->setNormalisedParameter(static_cast<float>(slot.slider->getValue()),
                                               juce::sendNotificationSync);
        slot.readout.setText(slot.parameter->getCurrentValueAsString(), juce::dontSendNotification);
        if (onUpdated)
            onUpdated();
    };
    owner.addAndMakeVisible(*slot.slider);
}

void syncStudioKnob(StudioKnobControl& slot)
{
    if (slot.parameter == nullptr || slot.slider == nullptr)
        return;
    if (!slot.slider->isMouseButtonDown())
        slot.slider->setValue(slot.parameter->getCurrentNormalisedValue(), juce::dontSendNotification);
    slot.readout.setText(slot.parameter->getCurrentValueAsString(), juce::dontSendNotification);
}

void applyStudioKnobTheme(StudioKnobControl& slot, const NormaLookAndFeel& laf)
{
    const auto& t = laf.theme();
    slot.title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    slot.readout.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    if (slot.slider != nullptr) {
        slot.slider->setColour(juce::Slider::rotarySliderFillColourId, NormaLookAndFeel::colour(t.accent_fill));
        slot.slider->setColour(juce::Slider::rotarySliderOutlineColourId, NormaLookAndFeel::colour(t.surface_sunken));
        slot.slider->setColour(juce::Slider::thumbColourId, NormaLookAndFeel::colour(t.accent_text));
    }
}

void paintEditorChromeSurface(juce::Graphics& g,
                              const NormaLookAndFeel& laf,
                              juce::Rectangle<int> displayBounds,
                              juce::Rectangle<int> controlsCardBounds)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    if (!displayBounds.isEmpty()) {
        const auto dF = displayBounds.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(dF, norma::core::radius::md);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(dF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::md, norma::core::border::width);
    }

    if (!controlsCardBounds.isEmpty()) {
        const auto cF = controlsCardBounds.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRoundedRectangle(cF, norma::core::radius::md);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(cF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::md, norma::core::border::width);
    }
}

} // namespace studio_ui

//==============================================================================
// PluginHeaderBar
//==============================================================================

PluginHeaderBar::PluginHeaderBar(te::Plugin& plugin,
                                 NormaLookAndFeel& lookAndFeel,
                                 const juce::String& displayTitle,
                                 std::function<void()> onStateChangedIn,
                                 std::function<void()> onResetOverrideIn,
                                 const juce::String& resetButtonText)
    : pluginRef(&plugin),
      laf(lookAndFeel),
      titleText(displayTitle),
      onStateChanged(std::move(onStateChangedIn)),
      onResetOverride(std::move(onResetOverrideIn))
{
    setLookAndFeel(&laf);
    if (auto* ownerTrack = plugin.getOwnerTrack())
        subtitleText = ownerTrack->getName();

    const auto presets = BuiltInPluginPresets::listPresetMeta(plugin.getPluginType());
    const bool hasPresets = !presets.empty();
    int itemId = 1;
    for (const auto& meta : presets)
        presetBox.addItem(meta.name, itemId++);
    presetBox.setTextWhenNothingSelected(hasPresets ? "Factory Presets..." : "No Presets");
    presetBox.setEnabled(hasPresets);
    presetBox.setWantsKeyboardFocus(true);
    presetBox.onChange = [this] {
        if (updatingPresetBox)
            return;
        auto* p = pluginRef.get();
        const int idx = presetBox.getSelectedId() - 1;
        if (p == nullptr || idx < 0)
            return;
        const auto list = BuiltInPluginPresets::listPresetMeta(p->getPluginType());
        if (idx >= static_cast<int>(list.size()))
            return;
        BuiltInPluginPresets::applyPreset(*p, list[static_cast<std::size_t>(idx)].name, true);
        if (showingB)
            hasSnapshotB = false;
        else
            hasSnapshotA = false;
        refreshFromPlugin();
        if (onStateChanged)
            onStateChanged();
    };
    addAndMakeVisible(presetBox);

    prevPresetBtn.setWantsKeyboardFocus(true);
    prevPresetBtn.setEnabled(hasPresets);
    prevPresetBtn.setTooltip("Previous factory preset");
    prevPresetBtn.onClick = [this] { stepPreset(-1); };
    addAndMakeVisible(prevPresetBtn);

    nextPresetBtn.setWantsKeyboardFocus(true);
    nextPresetBtn.setEnabled(hasPresets);
    nextPresetBtn.setTooltip("Next factory preset");
    nextPresetBtn.onClick = [this] { stepPreset(1); };
    addAndMakeVisible(nextPresetBtn);

    abButton.setWantsKeyboardFocus(true);
    abButton.setTooltip("Compare A / B parameter snapshots");
    abButton.onClick = [this] { toggleABCompare(); };
    addAndMakeVisible(abButton);

    resetButton.setButtonText(resetButtonText);
    resetButton.setWantsKeyboardFocus(true);
    resetButton.setTooltip("Reset " + titleText + " to default settings");
    resetButton.onClick = [this] { triggerResetForTests(); };
    addAndMakeVisible(resetButton);

    bypassButton.setClickingTogglesState(true);
    bypassButton.setWantsKeyboardFocus(true);
    bypassButton.setTooltip("Enable or bypass " + titleText);
    bypassButton.onClick = [this] {
        if (auto* p = pluginRef.get()) {
            studio_ui::beginGestureTransaction(p, "Toggle Plugin Bypass");
            p->setEnabled(bypassButton.getToggleState());
            refreshFromPlugin();
            if (onStateChanged)
                onStateChanged();
        }
    };
    addAndMakeVisible(bypassButton);

    applyThemeColours();
    refreshFromPlugin();
}

PluginHeaderBar::~PluginHeaderBar()
{
    setLookAndFeel(nullptr);
}

void PluginHeaderBar::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void PluginHeaderBar::applyThemeColours()
{
    const auto& t = laf.theme();
    for (auto* btn : { &prevPresetBtn, &nextPresetBtn, &resetButton }) {
        btn->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
        btn->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
    }
    refreshFromPlugin();
}

void PluginHeaderBar::refreshFromPlugin()
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const bool active = p->isEnabled();
    bypassButton.setButtonText(active ? "Active" : "Bypassed");
    studio_ui::styleTogglePill(bypassButton, laf, active, t.accent_fill, t.accent_onFill);

    abButton.setButtonText(showingB ? "B" : "A");
    studio_ui::styleTogglePill(abButton, laf, showingB, t.accent_fill, t.accent_onFill);
}

void PluginHeaderBar::stepPreset(int delta)
{
    const int count = presetBox.getNumItems();
    if (count <= 0)
        return;
    int current = presetBox.getSelectedId() - 1;
    if (current < 0)
        current = delta > 0 ? 0 : count - 1;
    else
        current = (current + delta + count) % count;
    presetBox.setSelectedId(current + 1, juce::sendNotificationSync);
}

juce::ValueTree PluginHeaderBar::captureSnapshot() const
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return {};
    p->flushPluginStateToValueTree();
    auto snap = p->state.createCopy();
    juce::ValueTree params("StudioABParams");
    params.setProperty("enabled", p->isEnabled(), nullptr);
    for (auto* param : p->getAutomatableParameters()) {
        if (param != nullptr && param->paramID.isNotEmpty())
            params.setProperty(param->paramID, param->getCurrentNormalisedValue(), nullptr);
    }
    snap.removeChild(snap.getChildWithName("StudioABParams"), nullptr);
    snap.addChild(params, -1, nullptr);
    return snap;
}

void PluginHeaderBar::restoreSnapshot(const juce::ValueTree& snap)
{
    auto* p = pluginRef.get();
    if (p == nullptr || !snap.isValid())
        return;
    auto copy = snap.createCopy();
    auto params = copy.getChildWithName("StudioABParams");
    if (params.isValid())
        copy.removeChild(params, nullptr);
    p->restorePluginStateFromValueTree(copy);
    if (params.isValid()) {
        p->setEnabled(static_cast<bool>(params.getProperty("enabled", true)));
        for (auto* param : p->getAutomatableParameters()) {
            if (param != nullptr && params.hasProperty(param->paramID))
                param->setNormalisedParameter(static_cast<float>(params.getProperty(param->paramID)),
                                              juce::sendNotificationSync);
        }
    }
}

void PluginHeaderBar::toggleABCompare()
{
    if (auto* p = pluginRef.get())
        studio_ui::beginGestureTransaction(p, "Compare A/B");

    if (showingB) {
        snapshotB = captureSnapshot();
        hasSnapshotB = true;
        showingB = false;
        if (hasSnapshotA)
            restoreSnapshot(snapshotA);
    } else {
        snapshotA = captureSnapshot();
        hasSnapshotA = true;
        showingB = true;
        if (hasSnapshotB)
            restoreSnapshot(snapshotB);
        else {
            snapshotB = snapshotA.createCopy();
            hasSnapshotB = true;
        }
    }
    refreshFromPlugin();
    if (onStateChanged)
        onStateChanged();
}

void PluginHeaderBar::triggerResetForTests()
{
    if (onResetOverride) {
        onResetOverride();
        refreshFromPlugin();
        if (onStateChanged)
            onStateChanged();
        return;
    }

    auto* p = pluginRef.get();
    if (p == nullptr)
        return;
    studio_ui::beginGestureTransaction(p, "Reset " + titleText);
    for (auto* param : p->getAutomatableParameters()) {
        if (param == nullptr)
            continue;
        if (const auto def = param->getDefaultValue())
            param->setParameter(*def, juce::sendNotificationSync);
    }
    p->reset();
    updatingPresetBox = true;
    presetBox.setSelectedId(0, juce::dontSendNotification);
    updatingPresetBox = false;
    refreshFromPlugin();
    if (onStateChanged)
        onStateChanged();
}

void PluginHeaderBar::resized()
{
    const int gap4 = studio_ui::px(norma::core::space::s4);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);

    auto hdr = getLocalBounds();
    const int bypassW = studio_ui::px(norma::core::space::s48 + norma::core::space::s24);
    const int resetW = studio_ui::px(norma::core::space::s48 + norma::core::space::s8);
    const int abW = studio_ui::px(norma::core::space::s32);
    const int stepW = studio_ui::px(norma::core::space::s24);
    const int presetW = std::min(studio_ui::px(norma::core::space::s48 * 3.1f),
                                 std::max(studio_ui::px(norma::core::space::s48 * 2.0f), hdr.getWidth() / 4));

    bypassButton.setBounds(hdr.removeFromRight(bypassW).withSizeKeepingCentre(bypassW, ctrlSm));
    hdr.removeFromRight(gap6);
    resetButton.setBounds(hdr.removeFromRight(resetW).withSizeKeepingCentre(resetW, ctrlSm));
    hdr.removeFromRight(gap4);
    abButton.setBounds(hdr.removeFromRight(abW).withSizeKeepingCentre(abW, ctrlSm));
    hdr.removeFromRight(gap6);
    nextPresetBtn.setBounds(hdr.removeFromRight(stepW).withSizeKeepingCentre(stepW, ctrlSm));
    hdr.removeFromRight(gap4);
    presetBox.setBounds(hdr.removeFromRight(presetW).withSizeKeepingCentre(presetW, ctrlSm));
    hdr.removeFromRight(gap4);
    prevPresetBtn.setBounds(hdr.removeFromRight(stepW).withSizeKeepingCentre(stepW, ctrlSm));
}

void PluginHeaderBar::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    auto area = getLocalBounds();
    const int rightReserve = prevPresetBtn.getWidth() + presetBox.getWidth() + nextPresetBtn.getWidth()
                             + abButton.getWidth() + resetButton.getWidth() + bypassButton.getWidth()
                             + studio_ui::px(norma::core::space::s32);
    auto titleArea = area.withTrimmedRight(std::min(area.getWidth() - 40, rightReserve));

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::heading));
    g.drawFittedText(titleText, titleArea, juce::Justification::centredLeft, 1);

    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.fillRect(0, getHeight() - studio_ui::px(norma::core::border::width),
               getWidth(), studio_ui::px(norma::core::border::width));
}

namespace {

using studio_ui::px;
using studio_ui::formatFrequencyHz;
using studio_ui::formatSignedDb;
using studio_ui::beginGestureTransaction;
using studio_ui::styleTogglePill;
using studio_ui::findParamById;
using studio_ui::setupStudioKnob;
using studio_ui::syncStudioKnob;
using studio_ui::applyStudioKnobTheme;
using studio_ui::layoutKnobGrid;

constexpr float kMinFreqHz = ChannelEqPlugin::Limits::minFreqHz;
constexpr float kMaxFreqHz = ChannelEqPlugin::Limits::maxFreqHz;
constexpr float kMinGainDb = ChannelEqPlugin::Limits::minGainDb;
constexpr float kMaxGainDb = ChannelEqPlugin::Limits::maxGainDb;
constexpr float kMinQ = ChannelEqPlugin::Limits::minQ;
constexpr float kMaxQ = ChannelEqPlugin::Limits::maxQ;
constexpr float kMinSpectrumDb = -90.0f;
constexpr float kMaxSpectrumDb = 0.0f;
constexpr float kMaxGrDb = 24.0f;
constexpr float kMaxTunerCents = 50.0f;
constexpr float kInTuneThresholdCents = 5.0f;
constexpr float kNearTuneThresholdCents = 20.0f;
constexpr int kUiRefreshHz = 30;
constexpr double kWheelGestureGapMs = 500.0;
/** The EQ drag writes its preview band at most this often, mirroring the clip drag
    throttle, plus once on mouse-up. */
constexpr double kEqDragWriteIntervalMs = 66.0;

/** Message-thread only: the animated modulation display freezes for screenshot capture. */
bool& modulationAnimationFrozenForScreenshots()
{
    static bool frozen = false;
    return frozen;
}

/** Test-only counters for the built-in editor paint path (plan 23 item 2F-06). */
void noteBuiltInEditorPaint()
{
    auto& counters = perf_ui::builtInEditorCounters();

    if (counters.enabled)
        ++counters.paintCalls;
}

void requestBuiltInEditorRepaint(juce::Component& component, juce::Rectangle<int> area = {})
{
    auto& counters = perf_ui::builtInEditorCounters();

    if (counters.enabled)
        ++counters.repaintRequests;

    if (area.isEmpty())
        component.repaint();
    else
        component.repaint(area);
}

/** A cheap 64-bit fingerprint of the values a display actually paints. Equal keys mean
    the next frame would be identical, so the timer can skip its repaint. */
std::uint64_t displayKey(const float* values, int count, std::uint64_t seed = 0)
{
    std::uint64_t hash = 1469598103934665603ull ^ seed;

    for (int i = 0; i < count; ++i) {
        std::uint32_t bits = 0;
        const float value = values[i];
        std::memcpy(&bits, &value, sizeof(bits));
        hash = (hash ^ bits) * 1099511628211ull;
    }

    return hash;
}

std::uint64_t foldPluginParamsIntoKey(const te::Plugin* plugin, std::uint64_t key)
{
    if (plugin == nullptr)
        return key;

    key = (key ^ (plugin->isEnabled() ? 1ull : 0ull)) * 1099511628211ull;
    for (const auto* param : plugin->getAutomatableParameters()) {
        if (param == nullptr)
            continue;
        std::uint32_t bits = 0;
        const float value = param->getCurrentValue();
        std::memcpy(&bits, &value, sizeof(bits));
        key = (key ^ bits) * 1099511628211ull;
    }

    return key;
}
/** Keyboard gain steps for the EQ graph: a plain arrow press and a Shift arrow press. */
constexpr float kKeyboardGainStepDb = 0.5f;
constexpr float kKeyboardFineGainStepDb = 0.1f;
/** Page Up and Page Down move the band frequency by one semitone. */
constexpr float kSemitonesPerOctave = 12.0f;
/** Size of the generic plugin panel that lists every parameter. */
constexpr int kGenericPanelWidth = 540;
constexpr int kGenericPanelHeight = 560;

class BuiltInPluginDialogWindow final : public juce::DialogWindow,
                                        private te::SelectableListener {
public:
    BuiltInPluginDialogWindow(te::Plugin& plugin,
                              const juce::String& title,
                              NormaLookAndFeel& lookAndFeel,
                              std::function<void()> onCloseCallback,
                              juce::KeyListener* globalKeyListener)
        : juce::DialogWindow(title, NormaLookAndFeel::colour(lookAndFeel.theme().surface_chrome), true, true),
          pluginRef(&plugin),
          attachedKeyListener(globalKeyListener),
          onClose(std::move(onCloseCallback)),
          laf(lookAndFeel)
    {
        if (attachedKeyListener != nullptr)
            addKeyListener(attachedKeyListener);

        plugin.addSelectableListener(this);
        listening = true;
    }

    ~BuiltInPluginDialogWindow() override
    {
        detachListeners();
        clearContentComponent();
        setLookAndFeel(nullptr);
    }

    void lookAndFeelChanged() override
    {
        // Destruction and construction both pass through here; only a window using this look is refreshed.
        if (&getLookAndFeel() != &laf)
            return;

        setBackgroundColour(NormaLookAndFeel::colour(laf.theme().surface_chrome));
        applyKantusWindowChrome(*this, laf);
    }

    void closeButtonPressed() override
    {
        triggerClose(false);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        return juce::DialogWindow::keyPressed(key);
    }

private:
    void detachListeners()
    {
        if (attachedKeyListener != nullptr) {
            removeKeyListener(attachedKeyListener);
            attachedKeyListener = nullptr;
        }

        if (listening) {
            if (auto* p = pluginRef.get())
                p->removeSelectableListener(this);
            listening = false;
        }
    }

    void triggerClose(bool asyncOnly)
    {
        if (closeRequested)
            return;
        closeRequested = true;

        auto cb = onClose;
        if (!cb)
            return;

        if (asyncOnly && juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([cb = std::move(cb)]() { cb(); });
        } else {
            cb();
        }
    }

    void selectableObjectChanged(te::Selectable*) override {}

    void selectableObjectAboutToBeDeleted(te::Selectable*) override
    {
        detachListeners();
        clearContentComponent();
        setVisible(false);
        triggerClose(true);
    }

    te::SafeSelectable<te::Plugin> pluginRef;
    juce::KeyListener* attachedKeyListener = nullptr;
    std::function<void()> onClose;
    NormaLookAndFeel& laf;
    bool listening = false;
    bool closeRequested = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BuiltInPluginDialogWindow)
};

} // namespace

void PluginViewCounters::reset() noexcept
{
    *this = PluginViewCounters {};
}

PluginViewCounters& pluginViewCounters()
{
    static PluginViewCounters counters;
    return counters;
}

//==============================================================================
// ChannelEqEditorView
//==============================================================================

ChannelEqEditorView::ChannelEqEditorView(ChannelEqPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : eqPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(
          plugin,
          lookAndFeel,
          "Channel EQ",
          [this] { syncControlsFromSelectedBand(); repaint(); },
          [this] {
              if (auto* p = eqPlugin.get()) {
                  beginGestureTransaction(p, "Flatten EQ");
                  p->resetBands();
                  syncControlsFromSelectedBand();
                  repaint();
              }
          },
          "Flat")
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    plugin.setAnalyzerActive(true);
    smoothedSpectrumDb.fill(kMinSpectrumDb);
    addAndMakeVisible(headerBar);

    for (int i = 0; i < kNumBands; ++i) {
        auto& btn = bandButtons[static_cast<std::size_t>(i)];
        btn.setButtonText(juce::String(i + 1));
        btn.setClickingTogglesState(false);
        btn.setWantsKeyboardFocus(true);
        btn.setTooltip("Select EQ Band " + juce::String(i + 1));
        btn.onClick = [this, i] { selectBand(i); };
        addAndMakeVisible(btn);
    }

    bandEnableButton.setClickingTogglesState(true);
    bandEnableButton.setWantsKeyboardFocus(true);
    bandEnableButton.setTooltip("Toggle selected band on or off");
    bandEnableButton.onClick = [this] {
        studio_ui::beginGestureTransaction(eqPlugin.get(), "Toggle EQ Band");
        applyControlsToSelectedBand();
    };
    addAndMakeVisible(bandEnableButton);

    bandTypeBox.addItem("Peak", 1);
    bandTypeBox.addItem("Low Cut", 2);
    bandTypeBox.addItem("High Cut", 3);
    bandTypeBox.addItem("Low Shelf", 4);
    bandTypeBox.addItem("High Shelf", 5);
    bandTypeBox.setWantsKeyboardFocus(true);
    bandTypeBox.setTooltip("Filter curve type");
    bandTypeBox.onChange = [this] {
        studio_ui::beginGestureTransaction(eqPlugin.get(), "Change EQ Band Type");
        applyControlsToSelectedBand();
    };
    addAndMakeVisible(bandTypeBox);

    auto configureSlider = [this](juce::Slider& s,
                                  double minVal,
                                  double maxVal,
                                  double step,
                                  double defaultVal,
                                  double skewMid,
                                  const juce::String& tip) {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setRange(minVal, maxVal, step);
        if (skewMid > minVal && skewMid < maxVal)
            s.setSkewFactorFromMidPoint(skewMid);
        s.setDoubleClickReturnValue(true, defaultVal);
        s.setWantsKeyboardFocus(true);
        s.setTooltip(tip);
        s.onDragStart = [this] { beginGestureTransaction(eqPlugin.get(), "Adjust EQ Band"); };
        s.onValueChange = [this] { applyControlsToSelectedBand(); };
        addAndMakeVisible(s);
    };

    configureSlider(freqSlider, kMinFreqHz, kMaxFreqHz, 0.5, 1000.0, 1000.0, "Band center or cutoff frequency (Hz)");
    configureSlider(gainSlider, kMinGainDb, kMaxGainDb, 0.1, 0.0, 0.0, "Band boost or cut (dB)");
    configureSlider(qSlider, kMinQ, kMaxQ, 0.01, 1.0, 1.4, "Band Q factor (scroll wheel on graph also adjusts Q)");

    // Tab order follows the reading order: header, band row, then the band controls.
    int focusOrder = 0;
    headerBar.setExplicitFocusOrder(++focusOrder);
    for (auto& btn : bandButtons)
        btn.setExplicitFocusOrder(++focusOrder);
    bandEnableButton.setExplicitFocusOrder(++focusOrder);
    bandTypeBox.setExplicitFocusOrder(++focusOrder);
    freqSlider.setExplicitFocusOrder(++focusOrder);
    gainSlider.setExplicitFocusOrder(++focusOrder);
    qSlider.setExplicitFocusOrder(++focusOrder);

    syncControlsFromSelectedBand();
    setSize(px(norma::core::space::s48 * 14.0f), px(norma::core::space::s48 * 9.0f));
    startTimerHz(kUiRefreshHz);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

ChannelEqEditorView::~ChannelEqEditorView()
{
    stopTimer();
    if (auto* p = eqPlugin.get())
        p->setAnalyzerActive(false);
    setLookAndFeel(nullptr);
}

void ChannelEqEditorView::visibilityChanged()
{
    if (auto* p = eqPlugin.get())
        p->setAnalyzerActive(isShowing());
}

void ChannelEqEditorView::lookAndFeelChanged()
{
    headerBar.applyThemeColours();
    // The pill and band button colours are set while syncing the controls from the plugin.
    syncControlsFromSelectedBand();
    repaint();
}

void ChannelEqEditorView::selectBand(int bandIndex)
{
    selectedBand = std::clamp(bandIndex, 0, kNumBands - 1);
    syncControlsFromSelectedBand();
    repaint();
}

void ChannelEqEditorView::syncControlsFromSelectedBand()
{
    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const auto& t = laf.theme();
    const auto& d = laf.daw();


    for (int i = 0; i < kNumBands; ++i) {
        auto& btn = bandButtons[static_cast<std::size_t>(i)];
        const bool isSel = (i == selectedBand);
        const auto band = p->getBand(i);
        btn.setToggleState(isSel, juce::dontSendNotification);
        btn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
        btn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
        btn.setColour(juce::TextButton::textColourOffId,
                      NormaLookAndFeel::colour(band.enabled ? t.text_primary : t.text_disabled));
    }

    const auto band = p->getBand(selectedBand);
    bandEnableButton.setButtonText(band.enabled ? "Band On" : "Band Off");
    bandEnableButton.setTooltip(band.enabled ? "Selected band is on. Click to turn it off."
                                             : "Selected band is off. Click to turn it on.");
    styleTogglePill(bandEnableButton, laf, band.enabled, t.accent_fill, t.accent_onFill);

    bandTypeBox.setSelectedId(std::clamp(band.type, 0, 4) + 1, juce::dontSendNotification);
    freqSlider.setValue(std::clamp(band.freqHz, kMinFreqHz, kMaxFreqHz), juce::dontSendNotification);
    gainSlider.setValue(std::clamp(band.gainDb, kMinGainDb, kMaxGainDb), juce::dontSendNotification);
    qSlider.setValue(std::clamp(band.q, kMinQ, kMaxQ), juce::dontSendNotification);

    const bool isCutFilter = (band.type == 1 || band.type == 2);
    gainSlider.setEnabled(!isCutFilter);

    updatingControls = false;
}

void ChannelEqEditorView::applyControlsToSelectedBand()
{
    if (updatingControls)
        return;

    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    auto band = p->getBand(selectedBand);
    band.enabled = bandEnableButton.getToggleState();
    band.type = std::clamp(bandTypeBox.getSelectedId() - 1, 0, 4);
    band.freqHz = std::clamp(static_cast<float>(freqSlider.getValue()), kMinFreqHz, kMaxFreqHz);
    band.gainDb = std::clamp(static_cast<float>(gainSlider.getValue()), kMinGainDb, kMaxGainDb);
    band.q = std::clamp(static_cast<float>(qSlider.getValue()), kMinQ, kMaxQ);

    p->setBand(selectedBand, band);
    syncControlsFromSelectedBand();
    repaint();
}

float ChannelEqEditorView::freqToX(float freqHz) const noexcept
{
    const float clamped = std::clamp(freqHz, kMinFreqHz, kMaxFreqHz);
    const float norm = std::log10(clamped / kMinFreqHz) / std::log10(kMaxFreqHz / kMinFreqHz);
    const float inset = norma::core::space::s12;
    const float left = static_cast<float>(graphBounds.getX()) + inset;
    const float width = std::max(norma::core::border::width, static_cast<float>(graphBounds.getWidth()) - inset * 2.0f);
    return left + norm * width;
}

float ChannelEqEditorView::xToFreq(float x) const noexcept
{
    const float inset = norma::core::space::s12;
    const float left = static_cast<float>(graphBounds.getX()) + inset;
    const float width = std::max(norma::core::border::width, static_cast<float>(graphBounds.getWidth()) - inset * 2.0f);
    const float norm = std::clamp((x - left) / width, 0.0f, 1.0f);
    return kMinFreqHz * std::pow(kMaxFreqHz / kMinFreqHz, norm);
}

float ChannelEqEditorView::dbToY(float db) const noexcept
{
    const float clamped = std::clamp(db, kMinGainDb, kMaxGainDb);
    const float norm = (clamped - kMinGainDb) / (kMaxGainDb - kMinGainDb);
    const float topInset = norma::core::space::s12;
    const float bottomInset = norma::core::space::s20;
    const float top = static_cast<float>(graphBounds.getY()) + topInset;
    const float height = std::max(norma::core::border::width, static_cast<float>(graphBounds.getHeight()) - topInset - bottomInset);
    return top + (1.0f - norm) * height;
}

float ChannelEqEditorView::yToDb(float y) const noexcept
{
    const float topInset = norma::core::space::s12;
    const float bottomInset = norma::core::space::s20;
    const float top = static_cast<float>(graphBounds.getY()) + topInset;
    const float height = std::max(norma::core::border::width, static_cast<float>(graphBounds.getHeight()) - topInset - bottomInset);
    const float norm = 1.0f - std::clamp((y - top) / height, 0.0f, 1.0f);
    return kMinGainDb + norm * (kMaxGainDb - kMinGainDb);
}

int ChannelEqEditorView::hitTestBandNode(juce::Point<float> pos) const noexcept
{
    auto* p = eqPlugin.get();
    if (p == nullptr)
        return -1;

    const float hitRadius = norma::core::size::controlSm * 0.5f;
    int closestBand = -1;
    float closestDistSq = hitRadius * hitRadius;

    for (int i = 0; i < kNumBands; ++i) {
        const auto band = p->getBand(i);
        const bool isCut = (band.type == 1 || band.type == 2);
        const float nx = freqToX(band.freqHz);
        const float ny = dbToY(isCut ? 0.0f : band.gainDb);
        const float dx = pos.x - nx;
        const float dy = pos.y - ny;
        const float distSq = dx * dx + dy * dy;
        if (distSq <= closestDistSq) {
            closestDistSq = distSq;
            closestBand = i;
        }
    }
    return closestBand;
}

void ChannelEqEditorView::resized()
{
    const int pad12 = px(norma::core::space::s12);
    const int gap8 = px(norma::core::space::s8);
    const int gap6 = px(norma::core::space::s6);
    const int gap4 = px(norma::core::space::s4);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad12, gap8);

    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap8);

    const int inspectorH = ctrlSm * 2 + gap8 * 3 + gap4;
    inspectorCardBounds = area.removeFromBottom(inspectorH);
    area.removeFromBottom(gap8);
    graphBounds = area;

    // Band Inspector card layout
    auto insp = inspectorCardBounds.reduced(gap8, gap8);

    auto bandRow = insp.removeFromTop(ctrlSm);
    const int bandBtnW = std::max(ctrlSm, (bandRow.getWidth() - gap4 * (kNumBands - 1)) / kNumBands);
    for (int i = 0; i < kNumBands; ++i) {
        bandButtons[static_cast<std::size_t>(i)].setBounds(bandRow.removeFromLeft(bandBtnW));
        if (i + 1 < kNumBands)
            bandRow.removeFromLeft(gap4);
    }

    insp.removeFromTop(gap8);
    auto paramRow = insp.removeFromTop(ctrlSm);

    const int enableW = px(norma::core::space::s48 + norma::core::space::s24);
    bandEnableButton.setBounds(paramRow.removeFromLeft(enableW));
    paramRow.removeFromLeft(gap6);

    const int typeW = px(norma::core::space::s48 * 2.0f + norma::core::space::s8);
    bandTypeBox.setBounds(paramRow.removeFromLeft(typeW));
    paramRow.removeFromLeft(gap8);

    const int readoutW = px(norma::core::space::s48 + norma::core::space::s16);
    const int remaining = std::max(0, paramRow.getWidth() - gap8 * 2);
    const int colW = remaining / 3;

    auto freqCol = paramRow.removeFromLeft(colW);
    freqReadoutBounds = freqCol.removeFromRight(readoutW);
    freqSlider.setBounds(freqCol);
    paramRow.removeFromLeft(gap8);

    auto gainCol = paramRow.removeFromLeft(colW);
    gainReadoutBounds = gainCol.removeFromRight(readoutW);
    gainSlider.setBounds(gainCol);
    paramRow.removeFromLeft(gap8);

    auto qCol = paramRow;
    qReadoutBounds = qCol.removeFromRight(px(norma::core::space::s48));
    qSlider.setBounds(qCol);

    // The cached paths and readouts are keyed by the rect; a resize invalidates them.
    hasCachedSpectrumPath = false;
    hasCachedResponsePath = false;
    hasCachedReadouts = false;
}

void ChannelEqEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    ++pluginViewCounters().eqPaintCalls;
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    const auto clip = g.getClipBounds();
    const auto clipTouches = [&clip](juce::Rectangle<int> area) {
        return clip.isEmpty() || area.isEmpty() || clip.intersects(area);
    };

    // Graph Surface
    const auto gf = graphBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(gf, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(gf.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md, norma::core::border::width);

    if (clipTouches(graphBounds)) {
        juce::Graphics::ScopedSaveState clipState(g);
        g.reduceClipRegion(graphBounds.reduced(px(norma::core::border::width)));

        // Frequency grid lines
        static constexpr float kGridFreqs[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
        static constexpr const char* kGridLabels[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };

        g.setFont(laf.makeFont(norma::core::text::label, true));
        for (int i = 0; i < 8; ++i) {
            const float x = freqToX(kGridFreqs[i]);
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(x, gf.getY() + norma::core::space::s4, norma::core::border::width,
                       gf.getHeight() - norma::core::space::s20);

            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            const auto lblRect = juce::Rectangle<int>(
                px(x - norma::core::space::s16),
                graphBounds.getBottom() - px(norma::core::font::lineHeight::xs + norma::core::space::s4),
                px(norma::core::space::s32),
                px(norma::core::font::lineHeight::xs));
            g.drawFittedText(kGridLabels[i], lblRect, juce::Justification::centred, 1);
        }

        // Gain dB grid lines
        static constexpr float kGridDbs[] = { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f };
        for (float db : kGridDbs) {
            const float y = dbToY(db);
            const bool isZero = (std::abs(db) < 0.01f);
            g.setColour(isZero ? NormaLookAndFeel::colour(t.line_edge).withAlpha(0.45f)
                               : NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(gf.getX() + norma::core::space::s4, y,
                       gf.getWidth() - norma::core::space::s8, norma::core::border::width);

            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            const auto dbLbl = juce::Rectangle<int>(
                graphBounds.getX() + px(norma::core::space::s4),
                px(y - norma::core::font::lineHeight::xs * 0.5f),
                px(norma::core::space::s32),
                px(norma::core::font::lineHeight::xs));
            g.drawFittedText((db > 0.0f ? "+" : "") + juce::String(static_cast<int>(db)),
                             dbLbl, juce::Justification::centredLeft, 1);
        }

        // 64-bin FFT spectrum analyzer: cached by the bins and the graph rect.
        const float specBottomY = gf.getBottom() - norma::core::space::s16;
        const float specTopY = gf.getY() + norma::core::space::s8;
        const float specH = std::max(norma::core::border::width, specBottomY - specTopY);

        const float graphRectValues[] {
            static_cast<float>(graphBounds.getX()), static_cast<float>(graphBounds.getY()),
            static_cast<float>(graphBounds.getWidth()), static_cast<float>(graphBounds.getHeight())
        };
        std::uint64_t spectrumKey = displayKey(smoothedSpectrumDb.data(), kNumSpectrumBins, 21u);
        spectrumKey = displayKey(graphRectValues, 4, spectrumKey);

        if (! hasCachedSpectrumPath || spectrumKey != spectrumPathKey) {
            spectrumFillPath.clear();
            spectrumStrokePath.clear();
            bool hasVisibleSpectrum = false;

            for (int bin = 0; bin < kNumSpectrumBins; ++bin) {
                const float frac = static_cast<float>(bin) / static_cast<float>(kNumSpectrumBins - 1);
                const float hz = kMinFreqHz * std::pow(kMaxFreqHz / kMinFreqHz, frac);
                const float x = freqToX(hz);
                const float db = std::clamp(smoothedSpectrumDb[static_cast<std::size_t>(bin)], kMinSpectrumDb, kMaxSpectrumDb);
                if (db > kMinSpectrumDb + 1.0f)
                    hasVisibleSpectrum = true;
                const float norm = (db - kMinSpectrumDb) / (kMaxSpectrumDb - kMinSpectrumDb);
                const float y = specBottomY - norm * specH;

                if (bin == 0) {
                    spectrumFillPath.startNewSubPath(x, specBottomY);
                    spectrumFillPath.lineTo(x, y);
                    spectrumStrokePath.startNewSubPath(x, y);
                } else {
                    spectrumFillPath.lineTo(x, y);
                    spectrumStrokePath.lineTo(x, y);
                }
            }

            if (hasVisibleSpectrum) {
                spectrumFillPath.lineTo(freqToX(kMaxFreqHz), specBottomY);
                spectrumFillPath.closeSubPath();
            }

            spectrumHasVisible = hasVisibleSpectrum;
            spectrumPathKey = spectrumKey;
            hasCachedSpectrumPath = true;
            ++pluginViewCounters().eqSpectrumPathBuilds;
        }

        if (spectrumHasVisible) {
            g.setColour(NormaLookAndFeel::colour(t.accent_text).withAlpha(0.14f));
            g.fillPath(spectrumFillPath);
            g.setColour(NormaLookAndFeel::colour(t.accent_text).withAlpha(0.35f));
            g.strokePath(spectrumStrokePath, juce::PathStrokeType(norma::core::border::width));
        }

        const bool eqActive = p->isEnabled();
        const float zeroY = dbToY(0.0f);
        const int numSamples = std::max(48, graphBounds.getWidth() / 3);
        const auto bands = p->getBands();

        // Band and combined response curves: cached by all band values and the graph rect,
        // so a spectrum-only tick or an unchanged repaint does not re-evaluate them.
        const float selectedBandValue[] { static_cast<float>(selectedBand) };
        std::uint64_t responseKey = displayKey(graphRectValues, 4, 23u);
        for (const auto& band : bands) {
            const float bandValues[] {
                band.enabled ? 1.0f : 0.0f, static_cast<float>(band.type),
                band.freqHz, band.gainDb, band.q
            };
            responseKey = displayKey(bandValues, 5, responseKey);
        }
        responseKey = displayKey(selectedBandValue, 1, responseKey);

        if (! hasCachedResponsePath || responseKey != responsePathKey) {
            bandCurvePath.clear();
            responseCurvePath.clear();
            responseFillPath.clear();

            if (eqActive && bands[static_cast<std::size_t>(selectedBand)].enabled) {
                for (int s = 0; s <= numSamples; ++s) {
                    const float frac = static_cast<float>(s) / static_cast<float>(numSamples);
                    const float hz = kMinFreqHz * std::pow(kMaxFreqHz / kMinFreqHz, frac);
                    const float x = freqToX(hz);
                    const float y = dbToY(p->evaluateBandMagnitudeDb(selectedBand, hz));
                    if (s == 0)
                        bandCurvePath.startNewSubPath(x, y);
                    else
                        bandCurvePath.lineTo(x, y);
                }
                ++pluginViewCounters().eqBandPathBuilds;
            }

            const int count = numSamples + 1;
            std::vector<float> freqs(static_cast<std::size_t>(count));
            std::vector<float> mags(static_cast<std::size_t>(count), 0.0f);
            for (int s = 0; s < count; ++s) {
                const float frac = static_cast<float>(s) / static_cast<float>(numSamples);
                freqs[static_cast<std::size_t>(s)] = kMinFreqHz * std::pow(kMaxFreqHz / kMinFreqHz, frac);
            }
            if (eqActive)
                p->evaluateMagnitudeDbBatch(freqs.data(), mags.data(), count);

            for (int s = 0; s < count; ++s) {
                const float hz = freqs[static_cast<std::size_t>(s)];
                const float x = freqToX(hz);
                const float y = dbToY(mags[static_cast<std::size_t>(s)]);

                if (s == 0) {
                    responseCurvePath.startNewSubPath(x, y);
                    responseFillPath.startNewSubPath(x, zeroY);
                    responseFillPath.lineTo(x, y);
                } else {
                    responseCurvePath.lineTo(x, y);
                    responseFillPath.lineTo(x, y);
                }
            }
            responseFillPath.lineTo(freqToX(kMaxFreqHz), zeroY);
            responseFillPath.closeSubPath();
            ++pluginViewCounters().eqResponsePathBuilds;
            pluginViewCounters().eqResponseEvaluations += numSamples + 1;

            responsePathKey = responseKey;
            hasCachedResponsePath = true;
        }

        if (eqActive && bands[static_cast<std::size_t>(selectedBand)].enabled) {
            g.setColour(NormaLookAndFeel::colour(t.line_ring).withAlpha(0.45f));
            g.strokePath(bandCurvePath, juce::PathStrokeType(norma::core::border::width));
        }

        const auto curveCol = NormaLookAndFeel::colour(eqActive ? t.accent_text : t.text_disabled);
        g.setColour(NormaLookAndFeel::colour(eqActive ? t.accent_fill : t.text_disabled).withAlpha(0.20f));
        g.fillPath(responseFillPath);
        g.setColour(curveCol);
        g.strokePath(responseCurvePath, juce::PathStrokeType(norma::core::focus::width,
                                                             juce::PathStrokeType::curved,
                                                             juce::PathStrokeType::rounded));

        // Draggable 8-band nodes
        const float nodeDia = norma::core::size::iconLg;
        const float nodeRadius = nodeDia * 0.5f;
        g.setFont(laf.makeFont(norma::core::text::label, true));

        for (int i = 0; i < kNumBands; ++i) {
            auto band = p->getBand(i);
            if (dragPreviewBand == i) {
                band.enabled = dragPreviewEnabled;
                band.type = dragPreviewType;
                band.freqHz = dragPreviewFreqHz;
                band.gainDb = dragPreviewGainDb;
                band.q = dragPreviewQ;
            }
            const bool isSel = (i == selectedBand);
            const bool isCut = (band.type == 1 || band.type == 2);
            const float nx = freqToX(band.freqHz);
            const float ny = dbToY(isCut ? 0.0f : band.gainDb);

            const auto nodeRect = juce::Rectangle<float>(nx - nodeRadius, ny - nodeRadius, nodeDia, nodeDia);

            if (isSel) {
                const auto ringRect = nodeRect.expanded(norma::core::space::s2);
                g.setColour(NormaLookAndFeel::colour(t.line_ring).withAlpha(0.45f));
                g.drawEllipse(ringRect, norma::core::focus::width);
            }

            const std::uint32_t fillToken = !band.enabled
                                                ? t.surface_sunken
                                                : (isSel ? t.accent_fill : t.surface_raised);
            const std::uint32_t edgeToken = !band.enabled
                                                ? t.line_edge
                                                : (isSel ? t.accent_text : (eqActive ? d.track_audio : t.line_edge));
            const std::uint32_t textToken = !band.enabled
                                                ? t.text_disabled
                                                : (isSel ? t.accent_onFill : t.text_primary);

            g.setColour(NormaLookAndFeel::colour(fillToken));
            g.fillEllipse(nodeRect);
            g.setColour(NormaLookAndFeel::colour(edgeToken));
            g.drawEllipse(nodeRect, isSel ? norma::core::focus::width : norma::core::border::width);

            g.setColour(NormaLookAndFeel::colour(textToken));
            g.drawFittedText(juce::String(i + 1), nodeRect.toNearestInt(), juce::Justification::centred, 1);
        }
    }

    // Bottom Inspector Card: a graph-only tick skips it entirely.
    if (! clipTouches(inspectorCardBounds))
        return;

    const auto cardF = inspectorCardBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(cardF, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(cardF.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md, norma::core::border::width);

    // Tabular readouts for selected band, cached by the shown values and the rect.
    const auto readoutArea = freqReadoutBounds.getUnion(gainReadoutBounds).getUnion(qReadoutBounds);
    if (! clipTouches(readoutArea))
        return;

    auto band = p->getBand(selectedBand);
    if (dragPreviewBand == selectedBand) {
        band.enabled = dragPreviewEnabled;
        band.type = dragPreviewType;
        band.freqHz = dragPreviewFreqHz;
        band.gainDb = dragPreviewGainDb;
        band.q = dragPreviewQ;
    }

    const float readoutValues[] {
        band.enabled ? 1.0f : 0.0f, static_cast<float>(band.type), band.freqHz, band.gainDb, band.q
    };
    const auto readoutKeyNow = displayKey(readoutValues, 5, 24u);

    if (! hasCachedReadouts || readoutKeyNow != readoutKey) {
        freqReadoutText = "F " + formatFrequencyHz(band.freqHz);
        gainReadoutText = (band.type == 1 || band.type == 2)
                              ? juce::String("G -")
                              : "G " + formatSignedDb(band.gainDb);
        qReadoutText = "Q " + juce::String(band.q, 2);
        readoutKey = readoutKeyNow;
        hasCachedReadouts = true;
        pluginViewCounters().eqReadoutStringBuilds += 3;
    }

    const bool isCut = (band.type == 1 || band.type == 2);
    g.setFont(laf.makeFont(norma::core::text::label, true));

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.drawFittedText(freqReadoutText, freqReadoutBounds, juce::Justification::centredRight, 1);

    g.setColour(NormaLookAndFeel::colour(isCut ? t.text_tertiary : t.text_primary));
    g.drawFittedText(gainReadoutText, gainReadoutBounds, juce::Justification::centredRight, 1);

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.drawFittedText(qReadoutText, qReadoutBounds, juce::Justification::centredRight, 1);
}

juce::Point<float> ChannelEqEditorView::getBandNodePointForTests(int bandIndex) const
{
    auto* p = eqPlugin.get();
    if (p == nullptr || bandIndex < 0 || bandIndex >= kNumBands)
        return {};

    const auto band = p->getBand(bandIndex);
    const bool isCut = (band.type == 1 || band.type == 2);
    return { freqToX(band.freqHz), dbToY(isCut ? 0.0f : band.gainDb) };
}

float ChannelEqEditorView::getDisplayBandFreqForTests(int bandIndex) const
{
    if (dragPreviewBand == bandIndex)
        return dragPreviewFreqHz;

    if (auto* p = eqPlugin.get(); p != nullptr && bandIndex >= 0 && bandIndex < kNumBands)
        return p->getBand(bandIndex).freqHz;

    return 0.0f;
}

float ChannelEqEditorView::getDisplayBandGainForTests(int bandIndex) const
{
    if (dragPreviewBand == bandIndex)
        return dragPreviewGainDb;

    if (auto* p = eqPlugin.get(); p != nullptr && bandIndex >= 0 && bandIndex < kNumBands)
        return p->getBand(bandIndex).gainDb;

    return 0.0f;
}

void ChannelEqEditorView::beginDragPreview(int bandIndex)
{
    auto* p = eqPlugin.get();
    if (p == nullptr || bandIndex < 0 || bandIndex >= kNumBands)
        return;

    const auto band = p->getBand(bandIndex);
    dragPreviewBand = bandIndex;
    dragPreviewEnabled = band.enabled;
    dragPreviewType = band.type;
    dragPreviewFreqHz = band.freqHz;
    dragPreviewGainDb = band.gainDb;
    dragPreviewQ = band.q;
    lastDragWriteMs = 0.0;
}

bool ChannelEqEditorView::commitDragPreview()
{
    auto* p = eqPlugin.get();
    if (p == nullptr || dragPreviewBand < 0)
        return false;

    auto band = p->getBand(dragPreviewBand);
    const bool same = band.enabled == dragPreviewEnabled
                      && band.type == dragPreviewType
                      && band.freqHz == dragPreviewFreqHz
                      && band.gainDb == dragPreviewGainDb
                      && band.q == dragPreviewQ;
    if (same)
        return false;

    band.enabled = dragPreviewEnabled;
    band.type = dragPreviewType;
    band.freqHz = dragPreviewFreqHz;
    band.gainDb = dragPreviewGainDb;
    band.q = dragPreviewQ;
    p->setBand(dragPreviewBand, band);
    ++pluginViewCounters().eqModelWrites;
    return true;
}

void ChannelEqEditorView::mouseDown(const juce::MouseEvent& event)
{
    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    if (!graphBounds.contains(event.getPosition()))
        return;

    const int hit = hitTestBandNode(event.position);
    if (hit >= 0) {
        selectBand(hit);
        draggingBand = hit;
        beginDragPreview(hit);
        beginGestureTransaction(p, "Adjust EQ Band");
        if (event.mods.isRightButtonDown()) {
            auto band = p->getBand(hit);
            band.enabled = !band.enabled;
            p->setBand(hit, band);
            dragPreviewBand = -1;
            syncControlsFromSelectedBand();
            draggingBand = -1;
            repaint();
        }
        return;
    }

    // Clicking empty graph area moves currently selected band smoothly
    draggingBand = selectedBand;
    beginDragPreview(selectedBand);
    beginGestureTransaction(p, "Adjust EQ Band");
    mouseDrag(event);
}

void ChannelEqEditorView::mouseDrag(const juce::MouseEvent& event)
{
    if (draggingBand < 0)
        return;

    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    if (dragPreviewBand != draggingBand)
        beginDragPreview(draggingBand);

    dragPreviewEnabled = true;
    dragPreviewFreqHz = std::clamp(xToFreq(event.position.x), kMinFreqHz, kMaxFreqHz);
    if (dragPreviewType != 1 && dragPreviewType != 2)
        dragPreviewGainDb = std::clamp(yToDb(event.position.y), kMinGainDb, kMaxGainDb);

    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (nowMs - lastDragWriteMs >= kEqDragWriteIntervalMs) {
        commitDragPreview();
        lastDragWriteMs = nowMs;
        syncControlsFromSelectedBand();
        const auto readoutArea = freqReadoutBounds.getUnion(gainReadoutBounds).getUnion(qReadoutBounds);
        requestBuiltInEditorRepaint(*this, readoutArea);
    }

    requestBuiltInEditorRepaint(*this, graphBounds);
}

void ChannelEqEditorView::mouseUp(const juce::MouseEvent&)
{
    if (draggingBand >= 0) {
        commitDragPreview();
        dragPreviewBand = -1;
        syncControlsFromSelectedBand();
        repaint();
    }

    draggingBand = -1;
}

void ChannelEqEditorView::mouseDoubleClick(const juce::MouseEvent& event)
{
    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    if (!graphBounds.contains(event.getPosition()))
        return;

    const int hit = hitTestBandNode(event.position);
    const int target = (hit >= 0) ? hit : selectedBand;
    selectBand(target);

    auto band = p->getBand(target);
    if (band.type == 1 || band.type == 2)
        band.enabled = !band.enabled;
    else
        band.gainDb = 0.0f;

    p->setBand(target, band);
    syncControlsFromSelectedBand();
    repaint();
}

void ChannelEqEditorView::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    auto* p = eqPlugin.get();
    if (p == nullptr)
        return;

    if (!graphBounds.contains(event.getPosition()))
        return;

    const int hit = hitTestBandNode(event.position);
    const int target = (hit >= 0) ? hit : selectedBand;
    selectBand(target);

    // A wheel gesture is one undo step: the first tick, or a tick after a pause, opens it.
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (!wheelGestureOpen || nowMs - lastWheelTickMs > kWheelGestureGapMs)
        beginGestureTransaction(p, "Change EQ Q");
    wheelGestureOpen = true;
    lastWheelTickMs = nowMs;

    auto band = p->getBand(target);
    const float factor = std::pow(1.18f, wheel.deltaY * 4.0f);
    band.q = std::clamp(band.q * factor, kMinQ, kMaxQ);
    p->setBand(target, band);
    syncControlsFromSelectedBand();
    repaint();
}

bool ChannelEqEditorView::keyPressed(const juce::KeyPress& key)
{
    auto* p = eqPlugin.get();
    if (p == nullptr)
        return false;

    const int code = key.getKeyCode();

    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey) {
        selectBand(selectedBand + (code == juce::KeyPress::rightKey ? 1 : -1));
        return true;
    }

    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey) {
        auto band = p->getBand(selectedBand);

        // Cut filters have no gain to change.
        if (band.type == 1 || band.type == 2)
            return true;

        const float stepDb = key.getModifiers().isShiftDown() ? kKeyboardFineGainStepDb : kKeyboardGainStepDb;
        band.enabled = true;
        band.gainDb = std::clamp(band.gainDb + (code == juce::KeyPress::upKey ? stepDb : -stepDb),
                                 kMinGainDb, kMaxGainDb);

        beginGestureTransaction(p, "Adjust EQ Band");
        p->setBand(selectedBand, band);
        syncControlsFromSelectedBand();
        repaint();
        return true;
    }

    if (code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey) {
        auto band = p->getBand(selectedBand);
        const float octavesPerPress = (code == juce::KeyPress::pageUpKey ? 1.0f : -1.0f) / kSemitonesPerOctave;
        band.enabled = true;
        band.freqHz = std::clamp(band.freqHz * std::pow(2.0f, octavesPerPress), kMinFreqHz, kMaxFreqHz);

        beginGestureTransaction(p, "Adjust EQ Band");
        p->setBand(selectedBand, band);
        syncControlsFromSelectedBand();
        repaint();
        return true;
    }

    return false;
}

void ChannelEqEditorView::timerCallback()
{
    auto* p = eqPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    // A drag that stops moving still reaches the plugin: once the write interval has passed,
    // the held preview is written (commitDragPreview skips an unchanged band).
    if (draggingBand >= 0 && dragPreviewBand == draggingBand) {
        const double nowMs = juce::Time::getMillisecondCounterHiRes();
        if (nowMs - lastDragWriteMs >= kEqDragWriteIntervalMs && commitDragPreview()) {
            lastDragWriteMs = nowMs;
            syncControlsFromSelectedBand();
            requestBuiltInEditorRepaint(*this, freqReadoutBounds.getUnion(gainReadoutBounds).getUnion(qReadoutBounds));
        }
    }

    std::array<float, kNumSpectrumBins> fresh {};
    fresh.fill(kMinSpectrumDb);
    p->getSpectrumDb(fresh.data(), kNumSpectrumBins);

    for (std::size_t i = 0; i < kNumSpectrumBins; ++i) {
        const float clamped = std::clamp(fresh[i], kMinSpectrumDb, kMaxSpectrumDb);
        if (clamped >= smoothedSpectrumDb[i])
            smoothedSpectrumDb[i] = clamped;
        else
            smoothedSpectrumDb[i] = std::max(kMinSpectrumDb, smoothedSpectrumDb[i] - 2.4f);
    }

    const auto spectrumKey = displayKey(smoothedSpectrumDb.data(), static_cast<int>(smoothedSpectrumDb.size()), 1u);
    auto key = foldPluginParamsIntoKey(eqPlugin.get(), spectrumKey);
    for (const auto& band : p->getBands()) {
        const float bandValues[] { band.enabled ? 1.0f : 0.0f, static_cast<float>(band.type), band.freqHz, band.gainDb, band.q };
        key = displayKey(bandValues, 5, key);
    }

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    syncControlsFromSelectedBand();
    requestBuiltInEditorRepaint(*this, graphBounds);
}

//==============================================================================
// ChannelDynamicsEditorView
//==============================================================================

ChannelDynamicsEditorView::ChannelDynamicsEditorView(ChannelDynamicsPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : dynamicsPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Channel Dynamics", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    addAndMakeVisible(headerBar);

    auto setupToggle = [this](juce::TextButton& btn, const juce::String& tip, std::function<void()> onClick) {
        btn.setClickingTogglesState(true);
        btn.setWantsKeyboardFocus(true);
        btn.setTooltip(tip);
        btn.onClick = std::move(onClick);
        addAndMakeVisible(btn);
    };

    setupToggle(gateEnableButton, "Gate is off. Click to turn it on.", [this] {
        auto* p = dynamicsPlugin.get();
        if (p == nullptr)
            return;
        studio_ui::beginGestureTransaction(p, "Toggle Gate");
        p->setGateEnabled(gateEnableButton.getToggleState());
        syncFromPlugin();
    });
    setupToggle(compEnableButton, "Compressor is off. Click to turn it on.", [this] {
        auto* p = dynamicsPlugin.get();
        if (p == nullptr)
            return;
        studio_ui::beginGestureTransaction(p, "Toggle Compressor");
        p->setCompEnabled(compEnableButton.getToggleState());
        syncFromPlugin();
    });
    setupToggle(limiterEnableButton, "Limiter is off. Click to turn it on.", [this] {
        auto* p = dynamicsPlugin.get();
        if (p == nullptr)
            return;
        studio_ui::beginGestureTransaction(p, "Toggle Limiter");
        p->setLimiterEnabled(limiterEnableButton.getToggleState());
        syncFromPlugin();
    });

    using DynLimits = ChannelDynamicsPlugin::Limits;
    configureRow(gateThresholdRow, "Threshold", DynLimits::minGateThresholdDb, DynLimits::maxGateThresholdDb,
                  0.5, DynLimits::defaultGateThresholdDb,
                  "Gate threshold. Signal below this level is muted. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setGateThresholdDb(static_cast<float>(v));
    });
    configureRow(compThresholdRow, "Threshold", DynLimits::minThresholdDb, DynLimits::maxThresholdDb,
                  0.5, DynLimits::defaultThresholdDb,
                  "Compressor threshold. Gain reduction starts above this level. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setThresholdDb(static_cast<float>(v));
    });
    configureRow(compRatioRow, "Ratio", DynLimits::minRatio, DynLimits::maxRatio, 0.1,
                  DynLimits::defaultRatio,
                  "Compressor ratio. How strongly levels above the threshold are reduced. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setRatio(static_cast<float>(v));
    });
    configureRow(compAttackRow, "Attack", DynLimits::minAttackMs, DynLimits::maxAttackMs, 0.1,
                  DynLimits::defaultAttackMs,
                  "Compressor attack. How fast gain reduction starts, in milliseconds. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setAttackMs(static_cast<float>(v));
    });
    configureRow(compReleaseRow, "Release", DynLimits::minReleaseMs, DynLimits::maxReleaseMs, 1.0,
                  DynLimits::defaultReleaseMs,
                  "Compressor release. How fast gain returns after the signal drops, in milliseconds. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setReleaseMs(static_cast<float>(v));
    });
    configureRow(compMakeupRow, "Makeup", DynLimits::minMakeupDb, DynLimits::maxMakeupDb, 0.1,
                  DynLimits::defaultMakeupDb,
                  "Compressor makeup gain. Raises the output level after compression, in dB. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setMakeupDb(static_cast<float>(v));
    });
    configureRow(limiterCeilingRow, "Ceiling", DynLimits::minCeilingDb, DynLimits::maxCeilingDb, 0.1,
                  DynLimits::defaultCeilingDb,
                  "Limiter ceiling. The highest output level the limiter allows, in dB. Double-click to reset.", [this](double v) {
        if (auto* p = dynamicsPlugin.get())
            p->setCeilingDb(static_cast<float>(v));
    });

    syncFromPlugin();
    setSize(px(norma::core::space::s48 * 12.0f), px(norma::core::space::s48 * 7.0f));
    startTimerHz(kUiRefreshHz);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

ChannelDynamicsEditorView::~ChannelDynamicsEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ChannelDynamicsEditorView::configureRow(ParamRow& row,
                                             const juce::String& labelText,
                                             double minVal,
                                             double maxVal,
                                             double step,
                                             double defaultVal,
                                             const juce::String& tooltipText,
                                             std::function<void(double)> onChange)
{
    row.label = labelText;
    row.slider.setSliderStyle(juce::Slider::LinearHorizontal);
    row.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    row.slider.setRange(minVal, maxVal, step);
    row.slider.setDoubleClickReturnValue(true, defaultVal);
    row.slider.setWantsKeyboardFocus(true);
    row.slider.setTooltip(tooltipText);
    row.slider.onDragStart = [this] { beginGestureTransaction(dynamicsPlugin.get(), "Adjust Channel Dynamics"); };
    row.slider.onValueChange = [this, &row, cb = std::move(onChange)] {
        if (updatingControls)
            return;
        cb(row.slider.getValue());
        refreshParamValueTexts();
        repaint();
    };
    addAndMakeVisible(row.slider);
}

void ChannelDynamicsEditorView::syncFromPlugin()
{
    auto* p = dynamicsPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const auto& t = laf.theme();
    const auto& d = laf.daw();

    const bool gateOn = p->isGateEnabled();
    gateEnableButton.setButtonText(gateOn ? "On" : "Off");
    gateEnableButton.setTooltip(gateOn ? "Gate is on. Click to turn it off." : "Gate is off. Click to turn it on.");
    styleTogglePill(gateEnableButton, laf, gateOn, t.accent_fill, t.accent_onFill);

    const bool compOn = p->isCompEnabled();
    compEnableButton.setButtonText(compOn ? "On" : "Off");
    compEnableButton.setTooltip(compOn ? "Compressor is on. Click to turn it off." : "Compressor is off. Click to turn it on.");
    styleTogglePill(compEnableButton, laf, compOn, t.accent_fill, t.accent_onFill);

    const bool limOn = p->isLimiterEnabled();
    limiterEnableButton.setButtonText(limOn ? "On" : "Off");
    limiterEnableButton.setTooltip(limOn ? "Limiter is on. Click to turn it off." : "Limiter is off. Click to turn it on.");
    styleTogglePill(limiterEnableButton, laf, limOn, t.accent_fill, t.accent_onFill);

    gateThresholdRow.slider.setValue(p->getGateThresholdDb(), juce::dontSendNotification);
    compThresholdRow.slider.setValue(p->getThresholdDb(), juce::dontSendNotification);
    compRatioRow.slider.setValue(p->getRatio(), juce::dontSendNotification);
    compAttackRow.slider.setValue(p->getAttackMs(), juce::dontSendNotification);
    compReleaseRow.slider.setValue(p->getReleaseMs(), juce::dontSendNotification);
    compMakeupRow.slider.setValue(p->getMakeupDb(), juce::dontSendNotification);
    limiterCeilingRow.slider.setValue(p->getCeilingDb(), juce::dontSendNotification);

    gateThresholdRow.slider.setEnabled(gateOn);
    compThresholdRow.slider.setEnabled(compOn);
    compRatioRow.slider.setEnabled(compOn);
    compAttackRow.slider.setEnabled(compOn);
    compReleaseRow.slider.setEnabled(compOn);
    compMakeupRow.slider.setEnabled(compOn);
    limiterCeilingRow.slider.setEnabled(limOn);

    updatingControls = false;
    refreshParamValueTexts();
    repaint();
}

void ChannelDynamicsEditorView::refreshParamValueTexts()
{
    const std::array<ParamRow*, 7> rowsInOrder {
        &gateThresholdRow, &compThresholdRow, &compRatioRow, &compAttackRow,
        &compReleaseRow, &compMakeupRow, &limiterCeilingRow
    };

    for (std::size_t i = 0; i < rowsInOrder.size(); ++i) {
        const double value = rowsInOrder[i]->slider.getValue();
        const int decimals = (i == 4) ? 0 : 1;
        const int key = static_cast<int>(std::lround(value * (decimals == 0 ? 1.0 : 10.0)));
        if (paramValueValid[i] && paramValueKeys[i] == key)
            continue;

        juce::String text;
        switch (i) {
            case 0:
            case 1:
            case 5:
            case 6:
                text = formatSignedDb(static_cast<float>(value));
                break;
            case 2:
                text = juce::String(value, 1) + ":1";
                break;
            case 3:
                text = juce::String(value, 1) + " ms";
                break;
            case 4:
            default:
                text = juce::String(static_cast<int>(std::lround(value))) + " ms";
                break;
        }

        paramValueTexts[i] = text;
        paramValueKeys[i] = key;
        paramValueValid[i] = true;
        ++pluginViewCounters().dynamicsParamStringBuilds;
    }
}

void ChannelDynamicsEditorView::refreshGrText()
{
    const float grMagnitude = std::clamp(std::abs(smoothedGainReductionDb), 0.0f, kMaxGrDb);
    const int tenths = static_cast<int>(std::lround(grMagnitude * 10.0f));
    if (grTextValid && tenths == lastGrTenths)
        return;

    grText = (grMagnitude < 0.05f) ? juce::String("0.0 dB")
                                   : ("-" + juce::String(grMagnitude, 1) + " dB");
    lastGrTenths = tenths;
    grTextValid = true;
    ++pluginViewCounters().dynamicsGrStringBuilds;
}

void ChannelDynamicsEditorView::lookAndFeelChanged()
{
    headerBar.applyThemeColours();
    // The pill colours are set while syncing the controls from the plugin.
    syncFromPlugin();
    repaint();
}

void ChannelDynamicsEditorView::resized()
{
    const int pad12 = px(norma::core::space::s12);
    const int gap8 = px(norma::core::space::s8);
    const int gap6 = px(norma::core::space::s6);
    const int gap4 = px(norma::core::space::s4);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad12, gap8);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap8);

    // Right-hand Gain Reduction Meter card
    const int meterCardW = px(norma::core::space::s48 + norma::core::space::s32);
    meterCardBounds = area.removeFromRight(meterCardW);
    area.removeFromRight(gap8);

    // Left column: Gate (top) + Limiter (bottom); Right column: Compressor
    const int leftColW = (area.getWidth() - gap8) * 44 / 100;
    auto leftCol = area.removeFromLeft(leftColW);
    area.removeFromLeft(gap8);
    compCardBounds = area;

    gateCardBounds = leftCol.removeFromTop((leftCol.getHeight() - gap8) / 2);
    leftCol.removeFromTop(gap8);
    limiterCardBounds = leftCol;

    auto layoutParamRow = [&](juce::Rectangle<int> rowBounds, ParamRow& row) {
        const int labelW = px(norma::core::space::s48 + norma::core::space::s16);
        const int valueW = px(norma::core::space::s48 + norma::core::space::s12);
        row.labelRect = rowBounds.removeFromLeft(labelW);
        rowBounds.removeFromLeft(gap4);
        row.valueRect = rowBounds.removeFromRight(valueW);
        rowBounds.removeFromRight(gap4);
        row.slider.setBounds(rowBounds);
    };

    // Gate card
    {
        auto inner = gateCardBounds.reduced(gap8, gap8);
        auto hdr = inner.removeFromTop(ctrlSm);
        gateEnableButton.setBounds(hdr.removeFromRight(px(norma::core::space::s48 + norma::core::space::s24)));
        inner.removeFromTop(gap8);
        layoutParamRow(inner.removeFromTop(ctrlSm), gateThresholdRow);
    }

    // Limiter card
    {
        auto inner = limiterCardBounds.reduced(gap8, gap8);
        auto hdr = inner.removeFromTop(ctrlSm);
        limiterEnableButton.setBounds(hdr.removeFromRight(px(norma::core::space::s48 + norma::core::space::s32)));
        inner.removeFromTop(gap8);
        layoutParamRow(inner.removeFromTop(ctrlSm), limiterCeilingRow);
    }

    // Compressor card
    {
        auto inner = compCardBounds.reduced(gap8, gap8);
        auto hdr = inner.removeFromTop(ctrlSm);
        compEnableButton.setBounds(hdr.removeFromRight(px(norma::core::space::s48 + norma::core::space::s24)));
        inner.removeFromTop(gap8);

        ParamRow* compRows[5] = {
            &compThresholdRow, &compRatioRow, &compAttackRow, &compReleaseRow, &compMakeupRow
        };
        for (int i = 0; i < 5; ++i) {
            layoutParamRow(inner.removeFromTop(ctrlSm), *compRows[i]);
            if (i < 4)
                inner.removeFromTop(gap6);
        }
    }

    // Meter card
    {
        auto inner = meterCardBounds.reduced(gap8, gap8);
        inner.removeFromTop(px(norma::core::font::lineHeight::md) + gap4);
        grValueBounds = inner.removeFromBottom(px(norma::core::font::lineHeight::md));
        inner.removeFromBottom(gap4);
        grWellBounds = inner.withSizeKeepingCentre(px(norma::core::space::s20), inner.getHeight());
    }
}

void ChannelDynamicsEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    ++pluginViewCounters().dynamicsPaintCalls;
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto* p = dynamicsPlugin.get();
    if (p == nullptr)
        return;

    const auto clip = g.getClipBounds();
    const auto clipTouches = [&clip](juce::Rectangle<int> area) {
        return clip.isEmpty() || area.isEmpty() || clip.intersects(area);
    };

    const bool gateVisible = clipTouches(gateCardBounds);
    const bool compVisible = clipTouches(compCardBounds);
    const bool limiterVisible = clipTouches(limiterCardBounds);
    const bool meterVisible = clipTouches(meterCardBounds);

    if (gateVisible || compVisible || limiterVisible)
        refreshParamValueTexts();
    if (meterVisible)
        refreshGrText();

    auto paintCard = [&](juce::Rectangle<int> bounds, const juce::String& heading) {
        ++pluginViewCounters().dynamicsCardPaints;
        const auto rf = bounds.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRoundedRectangle(rf, norma::core::radius::md);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::md, norma::core::border::width);

        auto hdr = bounds.reduced(px(norma::core::space::s8), px(norma::core::space::s8))
                         .removeFromTop(px(norma::core::size::controlSm));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawText(heading, hdr, juce::Justification::centredLeft);
    };

    if (gateVisible)
        paintCard(gateCardBounds, "Noise Gate");
    if (limiterVisible)
        paintCard(limiterCardBounds, "Safety Limiter");
    if (compVisible)
        paintCard(compCardBounds, "Compressor");
    if (meterVisible)
        paintCard(meterCardBounds, "Reduction");

    auto paintParamRow = [&](const ParamRow& row, const juce::String& valueText, bool enabled) {
        g.setColour(NormaLookAndFeel::colour(enabled ? t.text_secondary : t.text_disabled));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(row.label, row.labelRect, juce::Justification::centredLeft, 1);

        g.setColour(NormaLookAndFeel::colour(enabled ? t.text_primary : t.text_disabled));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawFittedText(valueText, row.valueRect, juce::Justification::centredRight, 1);
    };

    const bool gateOn = p->isGateEnabled();
    const bool compOn = p->isCompEnabled();
    const bool limOn = p->isLimiterEnabled();

    if (gateVisible)
        paintParamRow(gateThresholdRow, paramValueTexts[0], gateOn);
    if (compVisible) {
        paintParamRow(compThresholdRow, paramValueTexts[1], compOn);
        paintParamRow(compRatioRow, paramValueTexts[2], compOn);
        paintParamRow(compAttackRow, paramValueTexts[3], compOn);
        paintParamRow(compReleaseRow, paramValueTexts[4], compOn);
        paintParamRow(compMakeupRow, paramValueTexts[5], compOn);
    }
    if (limiterVisible)
        paintParamRow(limiterCeilingRow, paramValueTexts[6], limOn);

    if (! meterVisible)
        return;

    // Gain Reduction Meter Well (top-down yellow reduction bar)
    const auto wellF = grWellBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(wellF, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(wellF.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::xs, norma::core::border::width);

    const float grMagnitude = std::clamp(std::abs(smoothedGainReductionDb), 0.0f, kMaxGrDb);
    const float grNorm = grMagnitude / kMaxGrDb;
    if (grNorm > 0.004f) {
        const auto barCol = NormaLookAndFeel::colour(grMagnitude > 12.0f ? d.meterClip : d.meterWarn);
        const auto inner = wellF.reduced(norma::core::border::width);
        g.setColour(barCol);
        g.fillRoundedRectangle(inner.withHeight(inner.getHeight() * grNorm), norma::core::radius::xs);
    }

    // Subtle dB ticks along meter well
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    for (int step = 1; step < 4; ++step) {
        const float y = wellF.getY() + wellF.getHeight() * (static_cast<float>(step) / 4.0f);
        g.fillRect(wellF.getX(), y, wellF.getWidth(), norma::core::border::width);
    }

    // Tabular GR readout
    g.setColour(NormaLookAndFeel::colour(grMagnitude > 0.1f ? d.meterWarn : t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawFittedText(grText, grValueBounds, juce::Justification::centred, 1);
}

void ChannelDynamicsEditorView::timerCallback()
{
    auto* p = dynamicsPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const float rawGr = std::abs(p->getGainReductionDb());
    smoothedGainReductionDb = std::max(rawGr, smoothedGainReductionDb * 0.80f);
    if (smoothedGainReductionDb < 0.02f)
        smoothedGainReductionDb = 0.0f;

    const float values[] { smoothedGainReductionDb };
    const auto key = foldPluginParamsIntoKey(p, displayKey(values, 1, 2u));

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    syncFromPlugin();
    requestBuiltInEditorRepaint(*this, meterCardBounds);
}

//==============================================================================
// UtilityTunerEditorView
//==============================================================================

UtilityTunerEditorView::UtilityTunerEditorView(UtilityTunerPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : utilityPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Utility & Vocal Tuner", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    addAndMakeVisible(headerBar);

    polarityButton.setClickingTogglesState(true);
    polarityButton.setWantsKeyboardFocus(true);
    polarityButton.setTooltip("Invert signal polarity (180 degrees)");
    polarityButton.onClick = [this] {
        auto* p = utilityPlugin.get();
        if (p == nullptr)
            return;
        studio_ui::beginGestureTransaction(p, "Invert Polarity");
        p->setPolarityInvert(polarityButton.getToggleState());
        syncFromPlugin();
    };
    addAndMakeVisible(polarityButton);

    monoButton.setClickingTogglesState(true);
    monoButton.setWantsKeyboardFocus(true);
    monoButton.setTooltip("Sum left and right channels to mono");
    monoButton.onClick = [this] {
        auto* p = utilityPlugin.get();
        if (p == nullptr)
            return;
        studio_ui::beginGestureTransaction(p, "Change Mono Sum");
        p->setMonoSum(monoButton.getToggleState());
        syncFromPlugin();
    };
    addAndMakeVisible(monoButton);

    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.setRange(-36.0, 24.0, 0.1);
    gainSlider.setDoubleClickReturnValue(true, 0.0);
    gainSlider.setWantsKeyboardFocus(true);
    gainSlider.setTooltip("Output trim gain (-36 to +24 dB)");
    gainSlider.onDragStart = [this] { beginGestureTransaction(utilityPlugin.get(), "Adjust Utility Gain"); };
    gainSlider.onValueChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = utilityPlugin.get())
            p->setGainDb(static_cast<float>(gainSlider.getValue()));
        repaint(controlsCardBounds);
    };
    addAndMakeVisible(gainSlider);

    widthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    widthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    widthSlider.setRange(0.0, 2.0, 0.01);
    widthSlider.setDoubleClickReturnValue(true, 1.0);
    widthSlider.setWantsKeyboardFocus(true);
    widthSlider.setTooltip("Stereo image width (0% mono to 200% wide)");
    widthSlider.onDragStart = [this] { beginGestureTransaction(utilityPlugin.get(), "Adjust Stereo Width"); };
    widthSlider.onValueChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = utilityPlugin.get())
            p->setWidth(static_cast<float>(widthSlider.getValue()));
        repaint(controlsCardBounds);
    };
    addAndMakeVisible(widthSlider);

    syncFromPlugin();
    setSize(px(norma::core::space::s48 * 10.0f), px(norma::core::space::s48 * 7.0f));
    if (auto* p = utilityPlugin.get())
        p->acquireTunerReader();
    startTimerHz(kUiRefreshHz);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

UtilityTunerEditorView::~UtilityTunerEditorView()
{
    stopTimer();
    if (auto* p = utilityPlugin.get())
        p->releaseTunerReader();
    setLookAndFeel(nullptr);
}

void UtilityTunerEditorView::syncFromPlugin()
{
    auto* p = utilityPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const auto& t = laf.theme();
    const auto& d = laf.daw();

    const bool inverted = p->getPolarityInvert();
    polarityButton.setButtonText(inverted
                                     ? juce::String::fromUTF8("\xc3\x98" " Inverted")
                                     : juce::String::fromUTF8("\xc3\x98" " Normal"));
    polarityButton.setTooltip(inverted ? "Polarity is inverted. Click to restore normal polarity."
                                       : "Polarity is normal. Click to invert it.");
    styleTogglePill(polarityButton, laf, inverted, t.accent_fill, t.accent_onFill);

    const bool mono = p->getMonoSum();
    monoButton.setButtonText(mono ? "Mono Sum" : "Stereo");
    monoButton.setTooltip(mono ? "Output is summed to mono. Click to return to stereo."
                               : "Output is stereo. Click to sum it to mono.");
    styleTogglePill(monoButton, laf, mono, t.accent_fill, t.accent_onFill);

    gainSlider.setValue(p->getGainDb(), juce::dontSendNotification);
    widthSlider.setValue(p->getWidth(), juce::dontSendNotification);
    widthSlider.setEnabled(!mono);

    updatingControls = false;
    repaint();
}

void UtilityTunerEditorView::lookAndFeelChanged()
{
    headerBar.applyThemeColours();
    // The pill colours are set while syncing the controls from the plugin.
    syncFromPlugin();
    repaint();
}

void UtilityTunerEditorView::resized()
{
    const int pad12 = px(norma::core::space::s12);
    const int gap8 = px(norma::core::space::s8);
    const int gap6 = px(norma::core::space::s6);
    const int gap4 = px(norma::core::space::s4);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad12, gap8);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap8);

    const int controlsH = ctrlSm * 3 + gap8 * 2 + gap6 * 2;
    controlsCardBounds = area.removeFromBottom(controlsH);
    area.removeFromBottom(gap8);
    tunerPanelBounds = area;

    // Controls card
    auto ctrl = controlsCardBounds.reduced(gap8, gap8);
    const int labelW = px(norma::core::space::s48 + norma::core::space::s32);
    const int valueW = px(norma::core::space::s48 + norma::core::space::s16);

    auto gainRow = ctrl.removeFromTop(ctrlSm);
    gainLabelBounds = gainRow.removeFromLeft(labelW);
    gainRow.removeFromLeft(gap4);
    gainValueBounds = gainRow.removeFromRight(valueW);
    gainRow.removeFromRight(gap4);
    gainSlider.setBounds(gainRow);

    ctrl.removeFromTop(gap6);

    auto widthRow = ctrl.removeFromTop(ctrlSm);
    widthLabelBounds = widthRow.removeFromLeft(labelW);
    widthRow.removeFromLeft(gap4);
    widthValueBounds = widthRow.removeFromRight(valueW);
    widthRow.removeFromRight(gap4);
    widthSlider.setBounds(widthRow);

    ctrl.removeFromTop(gap6);

    auto toggleRow = ctrl.removeFromTop(ctrlSm);
    const int halfW = (toggleRow.getWidth() - gap8) / 2;
    polarityButton.setBounds(toggleRow.removeFromLeft(halfW));
    toggleRow.removeFromLeft(gap8);
    monoButton.setBounds(toggleRow);
}

void UtilityTunerEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto* p = utilityPlugin.get();
    if (p == nullptr)
        return;

    // Vocal Tuner Display Panel
    const auto tunerF = tunerPanelBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(tunerF, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(tunerF.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md, norma::core::border::width);

    auto inner = tunerPanelBounds.reduced(px(norma::core::space::s16), px(norma::core::space::s12));

    const bool inTune = tunerValid && (std::abs(smoothedCents) <= kInTuneThresholdCents);
    const bool nearTune = tunerValid && (std::abs(smoothedCents) <= kNearTuneThresholdCents);

    const std::uint32_t tuneStateColor = !tunerValid
                                             ? t.text_tertiary
                                             : (inTune ? t.status_done : (nearTune ? d.meterWarn : d.meterClip));

    const juce::String tuneWord = !tunerValid
                                      ? "Listening"
                                      : (inTune ? "In Tune" : (smoothedCents < 0.0f ? "Flat" : "Sharp"));

    // Status row: word + color indicator (NRM-COL-002)
    auto statusRow = inner.removeFromTop(px(norma::core::font::lineHeight::md));
    g.setColour(NormaLookAndFeel::colour(tuneStateColor));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(tuneWord, statusRow, juce::Justification::centred, 1);

    // Large Note Readout
    auto noteRow = inner.removeFromTop(px(norma::core::font::lineHeight::size3xl + norma::core::space::s6));
    g.setColour(NormaLookAndFeel::colour(tunerValid ? (inTune ? t.status_done : t.text_primary) : t.text_disabled));
    g.setFont(laf.makeFont(norma::core::text::display));
    const juce::String noteStr = tunerValid
                                     ? UtilityTunerPlugin::midiNoteToName(tunerMidiNote)
                                     : juce::String("--");
    g.drawFittedText(noteStr, noteRow, juce::Justification::centred, 1);

    // Frequency & Cents tabular readout
    auto readoutRow = inner.removeFromTop(px(norma::core::font::lineHeight::md));
    g.setColour(NormaLookAndFeel::colour(tunerValid ? t.text_secondary : t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::strong, true));
    const juce::String sep = juce::String::fromUTF8("  \xc2\xb7  ");
    const juce::String centsStr = tunerValid
                                      ? ((smoothedCents >= 0.0f ? "+" : "") + juce::String(smoothedCents, 1) + " cents")
                                      : juce::String::fromUTF8("\xc2\xb1" "0.0 cents");
    const juce::String freqStr = tunerValid
                                     ? (juce::String(tunerFreqHz, 1) + " Hz")
                                     : (juce::String("--") + " Hz");
    g.drawFittedText(freqStr + sep + centsStr, readoutRow, juce::Justification::centred, 1);

    inner.removeFromTop(px(norma::core::space::s8));

    // Centered -50 .. +50 cents gauge bar
    auto gaugeTrack = inner.removeFromTop(px(norma::core::space::s12)).toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(gaugeTrack, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(gaugeTrack.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::xs, norma::core::border::width);

    // In-tune center zone hint
    const float centerX = gaugeTrack.getCentreX();
    const float halfTrackW = gaugeTrack.getWidth() * 0.5f;
    const float safeZoneHalfW = halfTrackW * (kInTuneThresholdCents / kMaxTunerCents);
    g.setColour(NormaLookAndFeel::colour(t.status_done).withAlpha(0.18f));
    g.fillRect(centerX - safeZoneHalfW, gaugeTrack.getY() + norma::core::border::width,
               safeZoneHalfW * 2.0f, gaugeTrack.getHeight() - norma::core::border::width * 2.0f);

    // Live cents bar
    if (tunerValid) {
        const float normCents = std::clamp(smoothedCents / kMaxTunerCents, -1.0f, 1.0f);
        const float offsetPx = normCents * (halfTrackW - norma::core::space::s2);
        const float barLeft = std::min(centerX, centerX + offsetPx);
        const float barWidth = std::max(norma::core::space::s4, std::abs(offsetPx));
        g.setColour(NormaLookAndFeel::colour(tuneStateColor));
        g.fillRoundedRectangle(barLeft, gaugeTrack.getY() + norma::core::space::s2,
                               barWidth, gaugeTrack.getHeight() - norma::core::space::s4,
                               norma::core::radius::xs);
    }

    // Center 0-cent hairline
    g.setColour(NormaLookAndFeel::colour(inTune ? t.status_done : t.line_edge));
    g.fillRect(centerX - norma::core::border::width * 0.5f,
               gaugeTrack.getY() - norma::core::space::s2,
               norma::core::border::width,
               gaugeTrack.getHeight() + norma::core::space::s4);

    // Scale labels (-50 cents, 0, +50 cents)
    auto scaleRow = inner.removeFromTop(px(norma::core::font::lineHeight::xs + norma::core::space::s4));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.drawFittedText("-50 cents", scaleRow, juce::Justification::centredLeft, 1);
    g.drawFittedText("0", scaleRow, juce::Justification::centred, 1);
    g.drawFittedText("+50 cents", scaleRow, juce::Justification::centredRight, 1);

    // Controls card
    const auto cardF = controlsCardBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(cardF, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(cardF.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md, norma::core::border::width);

    const bool isMono = p->getMonoSum();

    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.drawFittedText("Output Gain", gainLabelBounds, juce::Justification::centredLeft, 1);
    g.setColour(NormaLookAndFeel::colour(isMono ? t.text_disabled : t.text_secondary));
    g.drawFittedText("Stereo Width", widthLabelBounds, juce::Justification::centredLeft, 1);

    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.drawFittedText(formatSignedDb(static_cast<float>(gainSlider.getValue())),
                     gainValueBounds, juce::Justification::centredRight, 1);

    const int widthPct = static_cast<int>(std::lround(widthSlider.getValue() * 100.0));
    g.setColour(NormaLookAndFeel::colour(isMono ? t.text_disabled : t.text_primary));
    g.drawFittedText(juce::String(widthPct) + "%", widthValueBounds, juce::Justification::centredRight, 1);
}

void UtilityTunerEditorView::timerCallback()
{
    auto* p = utilityPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto reading = p->getTunerReading();
    tunerValid = reading.valid;
    if (reading.valid) {
        tunerFreqHz = reading.freqHz;
        tunerMidiNote = reading.midiNote;
        const float targetCents = std::clamp(reading.centsOffset, -kMaxTunerCents, kMaxTunerCents);
        smoothedCents = smoothedCents * 0.65f + targetCents * 0.35f;
    } else {
        tunerFreqHz = 0.0f;
        smoothedCents *= 0.75f;
        if (std::abs(smoothedCents) < 0.05f)
            smoothedCents = 0.0f;
    }

    const float values[] { tunerValid ? 1.0f : 0.0f, tunerFreqHz,
                           static_cast<float>(tunerMidiNote), smoothedCents };
    const auto key = displayKey(values, 4, 3u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, tunerPanelBounds);
}

//==============================================================================
// createBuiltInEditorWindow
//==============================================================================

//==============================================================================
// DelaySyncBar
//==============================================================================

namespace {

const juce::Identifier kDelaySyncProperty("kantusDelaySync");
const juce::Identifier kDelaySyncDivisionProperty("kantusDelaySyncDivision");

} // namespace

DelaySyncBar::DelaySyncBar(te::DelayPlugin& pluginIn, NormaLookAndFeel& lafIn)
    : delayPlugin(&pluginIn),
      laf(lafIn)
{
    syncButton.setClickingTogglesState(true);
    syncButton.setToggleState(static_cast<bool>(pluginIn.state.getProperty(kDelaySyncProperty, false)),
                              juce::dontSendNotification);
    syncButton.setTooltip("Keep the delay in time with the song's tempo.");
    syncButton.onClick = [this] { setSyncEnabled(syncButton.getToggleState()); };
    addAndMakeVisible(syncButton);

    for (auto* division : { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32",
                            "1/4T", "1/8T", "1/16T", "1/4.", "1/8.", "1/16." })
        divisionBox.addItem(division, divisionBox.getNumItems() + 1);

    const auto saved = pluginIn.state.getProperty(kDelaySyncDivisionProperty, "1/4").toString();

    // ComboBox item text and item id are different lookups: text is 0-based,
    // ids are the values passed to addItem.
    for (int i = 0; i < divisionBox.getNumItems(); ++i) {
        if (divisionBox.getItemText(i) == saved) {
            divisionBox.setSelectedId(divisionBox.getItemId(i), juce::dontSendNotification);
            break;
        }
    }

    if (divisionBox.getSelectedId() == 0)
        divisionBox.setSelectedId(3, juce::dontSendNotification); // 1/4

    activeDivision = divisionBox.getText().isNotEmpty() ? divisionBox.getText()
                                                        : juce::String("1/4");

    divisionBox.setTooltip("Delay time as a note value. T is a triplet, a dot is dotted.");
    divisionBox.onChange = [this] {
        if (! updating)
            setDivision(divisionBox.getText());
    };
    addAndMakeVisible(divisionBox);

    readout.setFont(laf.makeFont(norma::core::text::label));
    readout.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(readout);

    lastDivision = divisionBox.getText();
    applyThemeColours();
    refreshReadout();
    startTimerHz(4);
}

void DelaySyncBar::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void DelaySyncBar::applyThemeColours()
{
    const auto& theme = laf.theme();

    syncButton.setColour(juce::ToggleButton::textColourId,
                         NormaLookAndFeel::colour(theme.text_primary));
    syncButton.setColour(juce::ToggleButton::tickColourId,
                         NormaLookAndFeel::colour(theme.accent_fill));
    readout.setColour(juce::Label::textColourId,
                      NormaLookAndFeel::colour(theme.text_tertiary));
}

void DelaySyncBar::paint(juce::Graphics& g)
{
    g.setColour(NormaLookAndFeel::colour(laf.theme().surface_sunken));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), norma::core::radius::md);
}

void DelaySyncBar::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s8), px(norma::core::space::s4));
    syncButton.setBounds(area.removeFromLeft(px(norma::core::space::s48 * 1.15f)));
    area.removeFromLeft(px(norma::core::space::s8));
    divisionBox.setBounds(area.removeFromLeft(px(norma::core::space::s48 * 1.35f)));
    area.removeFromLeft(px(norma::core::space::s8));
    readout.setBounds(area);
}

double DelaySyncBar::currentBpm() const
{
    auto* delay = delayPlugin.get();

    if (delay == nullptr)
        return 120.0;

    const auto beat = delay->edit.tempoSequence.toBeats(
        delay->edit.getTransport().getPosition());
    return delay->edit.tempoSequence.getTempoAt(beat).getBpm();
}

namespace {

double computeDelayMsForDivision(double bpm, const juce::String& division)
{
    const double safeBpm = std::max(20.0, bpm);
    const double beatMs = 60000.0 / safeBpm;

    juce::String text = division.trim();
    double multiplier = 1.0;
    const auto suffix = text.isNotEmpty() ? text.getLastCharacter() : 0;
    if (suffix == 'T' || suffix == 't') {
        multiplier = 2.0 / 3.0;
        text = text.dropLastCharacters(1);
    } else if (suffix == '.') {
        multiplier = 1.5;
        text = text.dropLastCharacters(1);
    }

    const int slash = text.indexOfChar('/');
    if (slash <= 0 || slash >= text.length() - 1)
        return beatMs;

    const double numerator = text.substring(0, slash).getDoubleValue();
    const double denominator = text.substring(slash + 1).getDoubleValue();
    if (numerator <= 0.0 || denominator <= 0.0)
        return beatMs;

    return beatMs * (4.0 * numerator / denominator) * multiplier;
}

} // namespace

void DelaySyncBar::refreshReadout()
{
    auto* delay = delayPlugin.get();

    if (delay == nullptr) {
        readout.setText("Delay unavailable", juce::dontSendNotification);
        return;
    }

    if (! syncButton.getToggleState()) {
        readout.setText("Sync off", juce::dontSendNotification);
        return;
    }

    const auto division = getDivision().isNotEmpty() ? getDivision() : juce::String("1/4");
    const int ms = static_cast<int>(std::lround(computeDelayMsForDivision(currentBpm(), division)));

    readout.setText(juce::String(ms) + " ms at " + juce::String(currentBpm(), 1) + " BPM",
                    juce::dontSendNotification);
}

bool DelaySyncBar::applyToPlugin()
{
    auto* delay = delayPlugin.get();

    if (delay == nullptr)
        return false;

    const auto division = getDivision();
    if (division.isEmpty())
        return false;

    const int ms = std::clamp(static_cast<int>(std::lround(computeDelayMsForDivision(currentBpm(), division))),
                              1, 2000);
    delay->lengthMs = ms;

    lastBpm = currentBpm();
    lastDivision = division;
    refreshReadout();
    return true;
}

bool DelaySyncBar::setDivision(const juce::String& division)
{
    int id = 0;

    for (int i = 0; i < divisionBox.getNumItems(); ++i) {
        if (divisionBox.getItemText(i) == division) {
            id = divisionBox.getItemId(i);
            break;
        }
    }

    if (id == 0)
        return false;

    updating = true;
    divisionBox.setSelectedId(id, juce::dontSendNotification);
    updating = false;
    activeDivision = division;

    auto* delay = delayPlugin.get();

    if (delay == nullptr)
        return true;

    if (syncButton.getToggleState()) {
        auto& um = delay->edit.getUndoManager();
        um.beginNewTransaction("Sync Delay to Tempo");
        delay->state.setProperty(kDelaySyncDivisionProperty, division, &um);
        applyToPlugin();
    } else {
        delay->state.setProperty(kDelaySyncDivisionProperty, division, nullptr);
        lastDivision = division;
        refreshReadout();
    }

    return true;
}

void DelaySyncBar::setSyncEnabled(bool enabled)
{
    auto* delay = delayPlugin.get();

    if (delay == nullptr)
        return;

    auto& um = delay->edit.getUndoManager();
    um.beginNewTransaction(enabled ? "Enable Delay Tempo Sync"
                                   : "Disable Delay Tempo Sync");
    delay->state.setProperty(kDelaySyncProperty, enabled, &um);

    if (syncButton.getToggleState() != enabled) {
        updating = true;
        syncButton.setToggleState(enabled, juce::dontSendNotification);
        updating = false;
    }

    if (enabled)
        applyToPlugin();

    refreshReadout();
}

void DelaySyncBar::timerCallback()
{
    if (! syncButton.getToggleState())
        return;

    // Follow tempo and expression changes without touching the DSP.
    if (std::abs(currentBpm() - lastBpm) > 0.001
        || getDivision() != lastDivision)
        applyToPlugin();
}

bool GenericPluginEditorView::setDelayDivisionForTests(const juce::String& division)
{
    if (delaySync == nullptr)
        return false;

    delaySync->setDivision(division);
    return delaySync->getDivision() == division;
}

void GenericPluginEditorView::setDelaySyncEnabledForTests(bool enabled)
{
    if (delaySync != nullptr)
        delaySync->setSyncEnabled(enabled);
}

juce::String GenericPluginEditorView::getDelayDivisionBoxTextForTests() const
{
    return delaySync != nullptr ? delaySync->getDivisionBoxTextForTests() : juce::String();
}

int GenericPluginEditorView::getDelayLengthMsForTests() const
{
    if (auto* delay = dynamic_cast<te::DelayPlugin*>(&plugin))
        return delay->lengthMs.get();

    return -1;
}

juce::String GenericPluginEditorView::getDelayReadoutTextForTests() const
{
    return delaySync != nullptr ? delaySync->getReadoutTextForTests() : juce::String();
}

struct GenericPluginEditorView::ParameterRow
{
    te::AutomatableParameter* parameter = nullptr;
    juce::Label name;
    juce::Label value;
    juce::Slider slider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    /** True while a drag opened an automation gesture on this parameter. */
    bool automationGestureActive = false;
    /** The normalised value whose string is already shown, so an idle tick formats nothing. */
    float lastNormalisedValue = 0.0f;
    bool lastValueValid = false;
};

juce::String GenericPluginEditorView::getParameterRowTooltipForTests(int rowIndex) const
{
    if (rowIndex < 0 || rowIndex >= static_cast<int>(rows.size()) || rows[static_cast<std::size_t>(rowIndex)] == nullptr)
        return {};

    return rows[static_cast<std::size_t>(rowIndex)]->slider.getTooltip();
}

GenericPluginEditorView::GenericPluginEditorView(te::Plugin& pluginIn,
                                                 NormaLookAndFeel& lafIn,
                                                 juce::UndoManager* undoManagerIn)
    : plugin(pluginIn),
      laf(lafIn),
      undoManager(undoManagerIn)
{
    setLookAndFeel(&laf);
    headerBar = std::make_unique<PluginHeaderBar>(plugin, laf, plugin.getName(), [this] {
        refreshValues();
        repaint();
    });
    addAndMakeVisible(*headerBar);

    if (auto* delay = dynamic_cast<te::DelayPlugin*>(&pluginIn)) {
        delaySync = std::make_unique<DelaySyncBar>(*delay, laf);
        addAndMakeVisible(*delaySync);
    }

    rowHeight = juce::jmax(juce::roundToInt(norma::core::size::controlMd), juce::roundToInt(norma::core::space::s24));
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&content, false);
    viewport.setScrollBarsShown(true, false);

    for (auto* parameter : plugin.getAutomatableParameters()) {
        if (parameter == nullptr)
            continue;

        auto row = std::make_unique<ParameterRow>();
        row->parameter = parameter;

        juce::String name = parameter->getParameterName();
        if (parameter->hasAutomationPoints())
            name << " (auto)";

        const bool automated = parameter->hasAutomationPoints();
        const auto defaultValue = parameter->getDefaultValue();
        const juce::String rowTooltip = parameter->getParameterName() + ". "
                                        + (automated ? "Automated. " : "")
                                        + (defaultValue ? "Double-click to reset." : juce::String());

        row->name.setText(name, juce::dontSendNotification);
        row->name.setTooltip(rowTooltip.trimEnd());
        row->name.setFont(laf.makeFont(norma::core::text::body));
        row->name.setJustificationType(juce::Justification::centredLeft);
        content.addAndMakeVisible(row->name);

        row->value.setText(parameter->getCurrentValueAsString(), juce::dontSendNotification);
        row->lastNormalisedValue = parameter->getCurrentNormalisedValue();
        row->lastValueValid = true;
        row->value.setFont(laf.makeFont(norma::core::text::label));
        row->value.setJustificationType(juce::Justification::centredRight);
        content.addAndMakeVisible(row->value);

        row->slider.setRange(0.0, 1.0, 0.0);
        row->slider.setValue(parameter->getCurrentNormalisedValue(), juce::dontSendNotification);
        row->slider.setTooltip(rowTooltip.trimEnd());
        if (defaultValue)
            row->slider.setDoubleClickReturnValue(true, parameter->valueRange.convertTo0to1(*defaultValue));
        row->slider.onDragStart = [this, rowPtr = row.get(), parameter] {
            if (auto* track = plugin.getOwnerTrack()) {
                AutomationController automation(plugin.edit);
                const auto mode = automation.getTrackMode(*track);

                if (mode != AutomationController::Mode::off && mode != AutomationController::Mode::read) {
                    const double beat = te::toBeats(plugin.edit.getTransport().getPosition(),
                                                     plugin.edit.tempoSequence).inBeats();
                    automation.beginGesture(*parameter, beat);
                    rowPtr->automationGestureActive = true;
                    return;
                }
            }

            if (undoManager != nullptr)
                undoManager->beginNewTransaction("Adjust " + parameter->getParameterName());
            parameter->parameterChangeGestureBegin();
        };
        row->slider.onDragEnd = [this, rowPtr = row.get(), parameter] {
            // End the gesture the drag actually opened, even when the track mode changed mid-drag.
            if (rowPtr->automationGestureActive) {
                rowPtr->automationGestureActive = false;
                const double beat = te::toBeats(plugin.edit.getTransport().getPosition(),
                                                 plugin.edit.tempoSequence).inBeats();
                AutomationController(plugin.edit).endGesture(*parameter, beat);
                return;
            }

            parameter->parameterChangeGestureEnd();
        };
        row->slider.onValueChange = [this, rowPtr = row.get()] {
            if (rowPtr->parameter == nullptr)
                return;
            rowPtr->parameter->setNormalisedParameter(static_cast<float>(rowPtr->slider.getValue()),
                                                      juce::sendNotificationSync);
            rowPtr->value.setText(rowPtr->parameter->getCurrentValueAsString(),
                                  juce::dontSendNotification);
            rowPtr->lastNormalisedValue = rowPtr->parameter->getCurrentNormalisedValue();
            rowPtr->lastValueValid = true;

            // Touch, Latch and Write record every step of a drag, not only its end points.
            if (rowPtr->automationGestureActive) {
                const double beat = te::toBeats(plugin.edit.getTransport().getPosition(),
                                                 plugin.edit.tempoSequence).inBeats();
                AutomationController(plugin.edit).noteGestureValue(*rowPtr->parameter, beat);
            }
        };
        content.addAndMakeVisible(row->slider);

        rows.push_back(std::move(row));
    }

    content.setSize(juce::jmax(10, getWidth() - juce::roundToInt(norma::core::space::s24)),
                    static_cast<int>(rows.size()) * rowHeight + juce::roundToInt(norma::core::space::s8));

    if (rows.empty()) {
        emptyLabel.setText("This processor has no adjustable parameters.",
                           juce::dontSendNotification);
        emptyLabel.setFont(laf.makeFont(norma::core::text::body));
        emptyLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(emptyLabel);
        viewport.setVisible(false);
    }

    applyThemeColours();

    // Set the size only after the rows exist and the content is populated, then lay out once
    // explicitly: createBuiltInEditorWindow assigns the same size afterwards, and JUCE skips
    // resized() when the bounds do not change, which used to leave every row at zero.
    const int headerH = juce::roundToInt(norma::core::size::row)
                        + juce::roundToInt(norma::core::space::s8);
    const int delayH = delaySync != nullptr ? juce::roundToInt(norma::core::space::s48)
                                                  + juce::roundToInt(norma::core::space::s8)
                                            : 0;
    const int padding = juce::roundToInt(norma::core::space::s12) * 2;
    const int wantedH = rows.empty()
                            ? 260
                            : juce::jlimit(260, 640,
                                           padding + headerH + delayH
                                               + static_cast<int>(rows.size()) * rowHeight
                                               + juce::roundToInt(norma::core::space::s8));
    setSize(kGenericPanelWidth, wantedH);
    resized();

    startTimerHz(15);
}

GenericPluginEditorView::~GenericPluginEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void GenericPluginEditorView::lookAndFeelChanged()
{
    if (headerBar != nullptr)
        headerBar->applyThemeColours();
    applyThemeColours();
    repaint();
}

void GenericPluginEditorView::applyThemeColours()
{
    const auto& theme = laf.theme();

    emptyLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));

    for (auto& row : rows) {
        const bool automated = row->parameter != nullptr && row->parameter->hasAutomationPoints();

        row->name.setColour(juce::Label::textColourId,
                            NormaLookAndFeel::colour(automated ? theme.text_secondary : theme.text_primary));
        row->value.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
        row->slider.setColour(juce::Slider::trackColourId, NormaLookAndFeel::colour(theme.accent_fill));
        row->slider.setColour(juce::Slider::backgroundColourId, NormaLookAndFeel::colour(theme.surface_sunken));
    }
}

void GenericPluginEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void GenericPluginEditorView::resized()
{
    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s12));
    if (headerBar != nullptr)
        headerBar->setBounds(area.removeFromTop(juce::roundToInt(norma::core::size::row)));

    if (rows.empty()) {
        emptyLabel.setBounds(area.reduced(juce::roundToInt(norma::core::space::s12)));
        return;
    }

    area.removeFromTop(juce::roundToInt(norma::core::space::s8));

    if (delaySync != nullptr) {
        delaySync->setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s48)));
        area.removeFromTop(juce::roundToInt(norma::core::space::s8));
    }

    viewport.setBounds(area);

    const int nameW = juce::roundToInt(norma::core::space::s48 * 3.4f);
    const int valueW = juce::roundToInt(norma::core::space::s48 * 1.4f);
    const int gap = juce::roundToInt(norma::core::space::s8);
    // The viewport keeps a scrollbar gutter, so the rows stop short of its full width.
    const int totalW = juce::jmax(10, viewport.getMaximumVisibleWidth() - juce::roundToInt(norma::core::space::s12));

    for (std::size_t i = 0; i < rows.size(); ++i) {
        auto rowArea = juce::Rectangle<int>(0,
                                            static_cast<int>(i) * rowHeight,
                                            totalW,
                                            rowHeight).reduced(0, 2);
        auto& row = *rows[i];
        row.name.setBounds(rowArea.removeFromLeft(nameW));
        rowArea.removeFromLeft(gap);
        row.value.setBounds(rowArea.removeFromRight(valueW));
        rowArea.removeFromRight(gap);
        row.slider.setBounds(rowArea);
    }

    content.setSize(totalW, static_cast<int>(rows.size()) * rowHeight + juce::roundToInt(norma::core::space::s8));
}

void GenericPluginEditorView::timerCallback()
{
    refreshValues();
}

void GenericPluginEditorView::refreshValues()
{
    for (auto& row : rows) {
        if (row == nullptr || row->parameter == nullptr)
            continue;

        const float normalised = row->parameter->getCurrentNormalisedValue();
        if (row->lastValueValid && normalised == row->lastNormalisedValue)
            continue;

        row->lastNormalisedValue = normalised;
        row->lastValueValid = true;
        if (!row->slider.isMouseButtonDown())
            row->slider.setValue(normalised, juce::dontSendNotification);
        row->value.setText(row->parameter->getCurrentValueAsString(), juce::dontSendNotification);
        ++pluginViewCounters().genericValueStrings;
    }
}

//==============================================================================
// StudioReverbEditorView
//==============================================================================

StudioReverbEditorView::StudioReverbEditorView(StudioReverbPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : reverbPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Studio Reverb", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    static constexpr const char* kModeLabels[6] { "Room", "Plate", "Hall", "Chamber", "Shimmer", "IR Studio" };
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto& btn = modeButtons[i];
        btn.setButtonText(kModeLabels[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < modeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = reverbPlugin.get()) {
                beginGestureTransaction(p, "Change Reverb Mode");
                if (auto modeParam = findParamById(*p, "mode"))
                    modeParam->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    auto refresh = [this] { repaint(displayBounds); };
    setupStudioKnob(*this, laf, plugin, knobs[0], "preDelayMs", "Pre-Delay", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[1], "decaySec", "Decay", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[2], "size", "Size", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[3], "dampingHz", "Damping", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[4], "modDepth", "Modulation", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[5], "lowCutHz", "Low Cut", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[6], "highCutHz", "High Cut", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[7], "width", "Width", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[8], "dryPct", "Dry", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[9], "wetPct", "Wet", updatingControls, refresh);

    setSize(px(norma::core::space::s48 * 12.0f + norma::core::space::s4),
            px(norma::core::space::s48 * 8.0f + norma::core::space::s6));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

StudioReverbEditorView::~StudioReverbEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void StudioReverbEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void StudioReverbEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& knob : knobs)
        applyStudioKnobTheme(knob, laf);
    syncFromPlugin();
}

void StudioReverbEditorView::syncFromPlugin()
{
    auto* p = reverbPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    const int mode = p->getCurrentMode();
    for (std::size_t i = 0; i < modeButtons.size(); ++i)
        styleTogglePill(modeButtons[i], laf, static_cast<int>(i) == mode,
                        laf.theme().accent_fill, laf.theme().accent_onFill);

    updatingControls = true;
    for (auto& knob : knobs)
        syncStudioKnob(knob);
    updatingControls = false;
}

void StudioReverbEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void StudioReverbEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = reverbPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const float modeAndIr[] {
        static_cast<float>(p->getCurrentMode()),
        p->hasImpulseResponse() ? 1.0f : 0.0f
    };
    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(modeAndIr, 2, 40u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] {
        static_cast<float>(p->getCurrentMode()),
        p->hasImpulseResponse() ? 1.0f : 0.0f,
        knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 12.0f,
        knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 2.0f,
        knobs[5].parameter != nullptr ? knobs[5].parameter->getCurrentValue() : 60.0f,
        knobs[6].parameter != nullptr ? knobs[6].parameter->getCurrentValue() : 12000.0f
    };
    const auto key = displayKey(values, 6, 4u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, displayBounds);
}

void StudioReverbEditorView::resized()
{
    const int pad = px(norma::core::space::s12);
    const int gap6 = px(norma::core::space::s6);
    const int gap8 = px(norma::core::space::s8);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));

    area.removeFromTop(gap6);
    modeRowBounds = area.removeFromTop(ctrlSm);
    const int btnW = std::max(1, modeRowBounds.getWidth() / static_cast<int>(modeButtons.size()));
    auto mRow = modeRowBounds;
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto cell = (i + 1 == modeButtons.size()) ? mRow : mRow.removeFromLeft(btnW);
        modeButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    const int displayH = px(norma::core::space::s48 * 2.0f + norma::core::space::s16);
    displayBounds = area.removeFromTop(displayH);
    area.removeFromTop(gap8);
    controlsCardBounds = area;
    layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 5, 2);
}

void StudioReverbEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, controlsCardBounds);
    auto* p = reverbPlugin.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    auto plot = displayBounds.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    auto topText = plot.removeFromTop(px(norma::core::font::lineHeight::xs));

    const int mode = p->getCurrentMode();

    const float preDelayMs = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 12.0f;
    const float decaySec = knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 2.0f;
    const float lowCutHz = knobs[5].parameter != nullptr ? knobs[5].parameter->getCurrentValue() : 60.0f;
    const float highCutHz = knobs[6].parameter != nullptr ? knobs[6].parameter->getCurrentValue() : 12000.0f;

    plot.removeFromTop(px(norma::core::space::s4));
    const float x0 = static_cast<float>(plot.getX());
    const float yBase = static_cast<float>(plot.getBottom());
    const float w = static_cast<float>(plot.getWidth());
    const float h = static_cast<float>(plot.getHeight());

    // The decay path and its strings are rebuilt only when the knobs, mode or rect change.
    const float decayValues[] {
        static_cast<float>(mode), p->hasImpulseResponse() ? 1.0f : 0.0f,
        preDelayMs, decaySec, lowCutHz, highCutHz,
        x0, yBase, w, h
    };
    const auto decayKey = displayKey(decayValues, 10, 25u);

    if (! hasCachedDecayPath || decayKey != decayPathKey) {
        reverbBadgeText = (mode == StudioReverbPlugin::kIrStudioMode)
                              ? (p->hasImpulseResponse() ? "IR Studio Ready" : "IR Fallback (Room)")
                              : StudioReverbPlugin::getModeNames()[mode];
        reverbBandText = "Band " + formatFrequencyHz(lowCutHz) + " - " + formatFrequencyHz(highCutHz);

        const float preFrac = std::clamp(preDelayMs / 150.0f, 0.0f, 0.30f) * 0.6f;
        const float startX = x0 + w * preFrac;

        decayPath.clear();
        decayPath.startNewSubPath(startX, yBase);
        decayPath.lineTo(startX, yBase - h * 0.88f);
        const int steps = 40;
        const float normDecay = std::clamp(decaySec / 10.0f, 0.08f, 1.0f);
        for (int s = 1; s <= steps; ++s) {
            const float frac = static_cast<float>(s) / static_cast<float>(steps);
            const float env = std::exp(-frac * (3.6f / normDecay));
            const float pxX = startX + frac * std::max(1.0f, (x0 + w) - startX);
            const float pxY = yBase - h * 0.88f * env;
            decayPath.lineTo(pxX, pxY);
        }
        decayPath.lineTo(x0 + w, yBase);
        decayPath.closeSubPath();

        decayPathKey = decayKey;
        hasCachedDecayPath = true;
        ++pluginViewCounters().reverbPathBuilds;
        pluginViewCounters().reverbStringBuilds += 2;
    }

    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawText(reverbBadgeText, topText, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.drawText(reverbBandText, topText, juce::Justification::centredRight);

    // Pre-delay onset bar + exponential decay tail
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.fillRect(x0, yBase - h * 0.85f, norma::core::focus::width, h * 0.85f);

    g.setColour(NormaLookAndFeel::colour(d.fxPill).withAlpha(0.28f));
    g.fillPath(decayPath);
    g.setColour(NormaLookAndFeel::colour(t.accent_fill));
    g.strokePath(decayPath, juce::PathStrokeType(norma::core::border::width * 1.5f));
}

//==============================================================================
// TapeDelayEditorView
//==============================================================================

TapeDelayEditorView::TapeDelayEditorView(TapeDelayPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : delayPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Tape Delay", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    const auto divisions = TapeDelayPlugin::getSyncDivisionNames();
    for (int i = 0; i < divisions.size(); ++i)
        syncDivisionBox.addItem(divisions[i], i + 1);
    syncDivisionBox.setWantsKeyboardFocus(true);
    syncDivisionBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = delayPlugin.get()) {
            const int idx = syncDivisionBox.getSelectedId() - 1;
            if (idx >= 0) {
                beginGestureTransaction(p, "Change Delay Sync");
                if (auto param = findParamById(*p, "syncDivision"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        }
    };
    addAndMakeVisible(syncDivisionBox);

    pingPongButton.setClickingTogglesState(true);
    pingPongButton.setWantsKeyboardFocus(true);
    pingPongButton.onClick = [this] {
        if (auto* p = delayPlugin.get()) {
            beginGestureTransaction(p, "Toggle Ping-Pong");
            if (auto param = findParamById(*p, "pingPong"))
                param->setParameter(pingPongButton.getToggleState() ? 1.0f : 0.0f, juce::sendNotificationSync);
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(pingPongButton);

    auto refresh = [this] { repaint(displayBounds); };
    setupStudioKnob(*this, laf, plugin, knobs[0], "timeMs", "Time", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[1], "feedback", "Feedback", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[2], "lowCutHz", "Low Cut", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[3], "highCutHz", "High Cut", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[4], "wowFlutter", "Flutter", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[5], "saturation", "Drive", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[6], "ducking", "Ducking", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[7], "mix", "Mix", updatingControls, refresh);

    setSize(px(norma::core::space::s48 * 12.0f + norma::core::space::s4),
            px(norma::core::space::s48 * 7.5f + norma::core::space::s12));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

TapeDelayEditorView::~TapeDelayEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapeDelayEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void TapeDelayEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& knob : knobs)
        applyStudioKnobTheme(knob, laf);
    syncFromPlugin();
}

void TapeDelayEditorView::syncFromPlugin()
{
    auto* p = delayPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    if (auto syncParam = findParamById(*p, "syncDivision")) {
        const int idx = std::clamp(static_cast<int>(std::lround(syncParam->getCurrentValue())),
                                   0, TapeDelayPlugin::kNumDivisions - 1);
        syncDivisionBox.setSelectedId(idx + 1, juce::dontSendNotification);
        if (knobs[0].slider != nullptr)
            knobs[0].slider->setEnabled(idx == TapeDelayPlugin::kFreeDivision);
    }

    bool pp = false;
    if (auto ppParam = findParamById(*p, "pingPong"))
        pp = ppParam->getCurrentValue() >= 0.5f;
    styleTogglePill(pingPongButton, laf, pp, laf.theme().accent_fill, laf.theme().accent_onFill);

    for (auto& knob : knobs)
        syncStudioKnob(knob);
    updatingControls = false;
}

void TapeDelayEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void TapeDelayEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = delayPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 50u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] {
        knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 35.0f,
        knobs[2].parameter != nullptr ? knobs[2].parameter->getCurrentValue() : 120.0f,
        knobs[3].parameter != nullptr ? knobs[3].parameter->getCurrentValue() : 8500.0f,
        pingPongButton.getToggleState() ? 1.0f : 0.0f,
        static_cast<float>(syncDivisionBox.getSelectedId())
    };
    const auto key = displayKey(values, 5, 5u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, displayBounds);
}

void TapeDelayEditorView::resized()
{
    const int pad = px(norma::core::space::s12);
    const int gap6 = px(norma::core::space::s6);
    const int gap8 = px(norma::core::space::s8);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));

    area.removeFromTop(gap6);
    syncRowBounds = area.removeFromTop(ctrlSm);
    auto sRow = syncRowBounds;
    syncDivisionBox.setBounds(sRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    sRow.removeFromLeft(gap8);
    pingPongButton.setBounds(sRow.removeFromLeft(px(norma::core::space::s48 * 2.0f)));

    area.removeFromTop(gap8);
    displayBounds = area.removeFromTop(px(norma::core::space::s48 * 2.0f + norma::core::space::s8));
    area.removeFromTop(gap8);
    controlsCardBounds = area;
    layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 4, 2);
}

void TapeDelayEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, controlsCardBounds);
    auto* p = delayPlugin.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    auto plot = displayBounds.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    auto topText = plot.removeFromTop(px(norma::core::font::lineHeight::xs));

    const float fb = (knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 35.0f) * 0.01f;
    const float lowCut = knobs[2].parameter != nullptr ? knobs[2].parameter->getCurrentValue() : 120.0f;
    const float highCut = knobs[3].parameter != nullptr ? knobs[3].parameter->getCurrentValue() : 8500.0f;
    const bool pp = pingPongButton.getToggleState();

    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawText((pp ? "Ping-Pong" : "Stereo") + juce::String("  |  ") + syncDivisionBox.getText(),
               topText, juce::Justification::centredLeft);
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.drawText("Tone " + formatFrequencyHz(lowCut) + " - " + formatFrequencyHz(highCut),
               topText, juce::Justification::centredRight);

    plot.removeFromTop(px(norma::core::space::s4));
    const float x0 = static_cast<float>(plot.getX());
    const float w = static_cast<float>(plot.getWidth());
    const float h = static_cast<float>(plot.getHeight());
    const float midY = static_cast<float>(plot.getCentreY());
    const int taps = 8;
    const float stepX = w / static_cast<float>(taps);
    const float barW = std::max(norma::core::space::s6, stepX * 0.38f);

    float level = 0.92f;
    for (int i = 0; i < taps; ++i) {
        const float cx = x0 + (static_cast<float>(i) + 0.3f) * stepX;
        const float ampH = std::max(norma::core::space::s4, h * 0.44f * level);
        g.setColour(NormaLookAndFeel::colour(i == 0 ? t.text_secondary : t.accent_fill)
                        .withAlpha(std::clamp(level, 0.25f, 0.95f)));
        if (!pp || (i % 2 == 0))
            g.fillRoundedRectangle(cx, midY - ampH, barW, pp ? ampH : ampH * 1.9f, norma::core::radius::xs);
        else
            g.fillRoundedRectangle(cx, midY, barW, ampH, norma::core::radius::xs);
        level *= std::clamp(fb, 0.08f, 0.96f);
    }
}

//==============================================================================
// StudioModulationEditorView
//==============================================================================

StudioModulationEditorView::StudioModulationEditorView(StudioModulationPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : modPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Studio Modulation", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    static constexpr const char* kModLabels[4] { "Chorus", "Ensemble", "Phaser", "Tremolo" };
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto& btn = modeButtons[i];
        btn.setButtonText(kModLabels[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < modeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = modPlugin.get()) {
                beginGestureTransaction(p, "Change Modulation Mode");
                if (auto modeParam = findParamById(*p, "mode"))
                    modeParam->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    syncButton.setWantsKeyboardFocus(true);
    syncButton.onClick = [this] {
        if (auto* p = modPlugin.get()) {
            beginGestureTransaction(p, "Toggle Mod Sync");
            if (auto param = findParamById(*p, "sync"))
                param->setParameter(syncButton.getToggleState() ? 1.0f : 0.0f, juce::sendNotificationSync);
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(syncButton);

    const auto divs = StudioModulationPlugin::getSyncDivisionNames();
    for (int i = 0; i < divs.size(); ++i)
        syncDivisionBox.addItem(divs[i], i + 1);
    syncDivisionBox.setWantsKeyboardFocus(true);
    syncDivisionBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = modPlugin.get()) {
            const int idx = syncDivisionBox.getSelectedId() - 1;
            if (idx >= 0) {
                beginGestureTransaction(p, "Change Mod Division");
                if (auto param = findParamById(*p, "syncDivision"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        }
    };
    addAndMakeVisible(syncDivisionBox);

    auto refresh = [this] { repaint(displayBounds); };
    setupStudioKnob(*this, laf, plugin, knobs[0], "rateHz", "Rate", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[1], "depth", "Depth", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[2], "feedback", "Feedback", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[3], "warmth", "Warmth", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[4], "stereoPhase", "Phase", updatingControls, refresh);
    setupStudioKnob(*this, laf, plugin, knobs[5], "mix", "Mix", updatingControls, refresh);

    setSize(px(norma::core::space::s48 * 11.5f + norma::core::space::s8),
            px(norma::core::space::s48 * 7.0f + norma::core::space::s16));
    applyThemeColours();
    syncFromPlugin();
    resized();
    timerCallback();
    startTimerHz(15);
}

StudioModulationEditorView::~StudioModulationEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void StudioModulationEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void StudioModulationEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    const auto& t = laf.theme();
    syncButton.setColour(juce::ToggleButton::textColourId, NormaLookAndFeel::colour(t.text_primary));
    for (auto& knob : knobs)
        applyStudioKnobTheme(knob, laf);
    syncFromPlugin();
}

void StudioModulationEditorView::syncFromPlugin()
{
    auto* p = modPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    int mode = 0;
    if (auto modeParam = findParamById(*p, "mode"))
        mode = std::clamp(static_cast<int>(std::lround(modeParam->getCurrentValue())), 0, 3);
    for (std::size_t i = 0; i < modeButtons.size(); ++i)
        styleTogglePill(modeButtons[i], laf, static_cast<int>(i) == mode,
                        laf.theme().accent_fill, laf.theme().accent_onFill);

    bool synced = false;
    if (auto syncParam = findParamById(*p, "sync"))
        synced = syncParam->getCurrentValue() >= 0.5f;
    syncButton.setToggleState(synced, juce::dontSendNotification);
    syncDivisionBox.setEnabled(synced);
    if (knobs[0].slider != nullptr)
        knobs[0].slider->setEnabled(!synced);
    if (auto divParam = findParamById(*p, "syncDivision")) {
        const int idx = std::clamp(static_cast<int>(std::lround(divParam->getCurrentValue())),
                                   0, StudioModulationPlugin::kNumSyncDivisions - 1);
        syncDivisionBox.setSelectedId(idx + 1, juce::dontSendNotification);
    }

    for (auto& knob : knobs)
        syncStudioKnob(knob);
    updatingControls = false;
}

void StudioModulationEditorView::timerCallback()
{
    auto* p = modPlugin.get();
    bool processedAudio = false;

    if (p != nullptr) {
        const auto blocks = p->getProcessedBlockCount();
        processedAudio = blocks != lastProcessedBlocks;
        lastProcessedBlocks = blocks;
    }

    // No audio means no moving LFO: an idle editor paints one stable frame, and a
    // screenshot of it is deterministic.
    const bool animate = processedAudio && ! isAnimationFrozenForScreenshots();

    if (animate) {
        const float rateHz = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 0.8f;
        visualPhase = std::fmod(visualPhase + rateHz * (1.0f / 15.0f), 1.0f);
    }

    const auto paramKey = foldPluginParamsIntoKey(p, 3u);
    const bool paramsChanged = (paramKey != lastDisplayKey);
    if (paramsChanged) {
        lastDisplayKey = paramKey;
        syncFromPlugin();
    }

    if (animate || paramsChanged)
        requestBuiltInEditorRepaint(*this, displayBounds);
}

void StudioModulationEditorView::setAnimationFrozenForScreenshots(bool frozen)
{
    modulationAnimationFrozenForScreenshots() = frozen;
}

bool StudioModulationEditorView::isAnimationFrozenForScreenshots()
{
    return modulationAnimationFrozenForScreenshots();
}

void StudioModulationEditorView::resized()
{
    const int pad = px(norma::core::space::s12);
    const int gap6 = px(norma::core::space::s6);
    const int gap8 = px(norma::core::space::s8);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));

    area.removeFromTop(gap6);
    modeRowBounds = area.removeFromTop(ctrlSm);
    auto mRow = modeRowBounds;
    syncDivisionBox.setBounds(mRow.removeFromRight(px(norma::core::space::s48 * 2.0f)));
    mRow.removeFromRight(gap6);
    syncButton.setBounds(mRow.removeFromRight(px(norma::core::space::s48 + norma::core::space::s16)));
    mRow.removeFromRight(gap8);

    const int btnW = std::max(1, mRow.getWidth() / static_cast<int>(modeButtons.size()));
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto cell = (i + 1 == modeButtons.size()) ? mRow : mRow.removeFromLeft(btnW);
        modeButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    displayBounds = area.removeFromTop(px(norma::core::space::s48 * 2.0f));
    area.removeFromTop(gap8);
    controlsCardBounds = area;
    layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 6, 1);
}

void StudioModulationEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, controlsCardBounds);
    auto* p = modPlugin.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    auto plot = displayBounds.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    auto topText = plot.removeFromTop(px(norma::core::font::lineHeight::xs));

    const float depth = (knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 45.0f) * 0.01f;
    const float phaseDeg = knobs[4].parameter != nullptr ? knobs[4].parameter->getCurrentValue() : 90.0f;
    const int modeIdx = findParamById(*p, "mode") != nullptr
                            ? std::clamp(static_cast<int>(std::lround(findParamById(*p, "mode")->getCurrentValue())), 0, 3)
                            : 0;

    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawText(StudioModulationPlugin::getModeNames()[modeIdx], topText, juce::Justification::centredLeft);
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.drawText("Stereo offset " + juce::String(std::lround(phaseDeg)) + " deg",
               topText, juce::Justification::centredRight);

    plot.removeFromTop(px(norma::core::space::s4));
    const float x0 = static_cast<float>(plot.getX());
    const float w = static_cast<float>(plot.getWidth());
    const float amp = static_cast<float>(plot.getHeight()) * 0.40f * std::max(0.15f, depth);
    const float midY = static_cast<float>(plot.getCentreY());
    const float radOffset = juce::degreesToRadians(phaseDeg);
    const float baseAngle = visualPhase * juce::MathConstants<float>::twoPi;

    // Two reusable LFO paths, rebuilt only when the phase, depth, offset or plot changes.
    const float lfoValues[] { visualPhase, depth, phaseDeg, x0, w, midY, amp };
    const auto lfoKey = displayKey(lfoValues, 7, 26u);

    if (! hasCachedLfoPaths || lfoKey != lfoPathKey) {
        lfoPathL.clear();
        lfoPathR.clear();
        const int pts = 48;
        for (int i = 0; i <= pts; ++i) {
            const float frac = static_cast<float>(i) / static_cast<float>(pts);
            const float pxX = x0 + frac * w;
            const float angle = baseAngle + frac * juce::MathConstants<float>::twoPi * 2.0f;
            const float pyL = midY - std::sin(angle) * amp;
            const float pyR = midY - std::sin(angle + radOffset) * amp;
            if (i == 0) {
                lfoPathL.startNewSubPath(pxX, pyL);
                lfoPathR.startNewSubPath(pxX, pyR);
            } else {
                lfoPathL.lineTo(pxX, pyL);
                lfoPathR.lineTo(pxX, pyR);
            }
        }

        lfoPathKey = lfoKey;
        hasCachedLfoPaths = true;
        ++pluginViewCounters().modulationPathBuilds;
    }

    g.setColour(NormaLookAndFeel::colour(d.track_midi));
    g.strokePath(lfoPathR, juce::PathStrokeType(norma::core::border::width * 1.4f));
    g.setColour(NormaLookAndFeel::colour(t.accent_fill));
    g.strokePath(lfoPathL, juce::PathStrokeType(norma::core::border::width * 1.8f));
}

TracktionFxPanelView::TracktionFxPanelView(te::Plugin& plugin,
                                           NormaLookAndFeel& lookAndFeel,
                                           std::vector<SliderSpec> specs,
                                           bool withImpulseResponseLoader)
    : pluginRef(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, plugin.getName(), [this] { syncFromPlugin(); repaint(); }),
      withImpulseLoader(withImpulseResponseLoader)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    rows.reserve(specs.size());

    for (auto& spec : specs) {
        auto row = std::make_unique<Row>();
        row->spec = std::move(spec);
        rows.push_back(std::move(row));
    }

    for (std::size_t index = 0; index < rows.size(); ++index) {
        auto& row = *rows[index];

        row.title.setText(row.spec.name, juce::dontSendNotification);
        row.title.setFont(laf.makeFont(norma::core::text::label));
        row.title.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(row.title);

        row.readout.setFont(laf.makeFont(norma::core::text::label));
        row.readout.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(row.readout);

        row.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        row.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        row.slider.setRange(row.spec.minValue, row.spec.maxValue, row.spec.interval);
        row.slider.setValue(row.spec.get ? row.spec.get() : row.spec.minValue,
                            juce::dontSendNotification);
        row.slider.setWantsKeyboardFocus(true);
        row.slider.setTooltip(row.spec.name);
        row.slider.onDragStart = [this, index] {
            if (auto* p = pluginRef.get()) {
                undo::beginTransaction(p->edit, "Adjust " + rows[index]->spec.name);
                if (rows[index]->spec.onGestureBegin)
                    rows[index]->spec.onGestureBegin();
            }
        };
        row.slider.onDragEnd = [this, index] {
            if (pluginRef.get() != nullptr && rows[index]->spec.onGestureEnd)
                rows[index]->spec.onGestureEnd();
        };
        row.slider.onValueChange = [this, index] {
            if (pluginRef.get() == nullptr)
                return;

            auto& changed = *rows[index];

            if (! changed.spec.set)
                return;

            changed.spec.set(changed.slider.getValue());
            changed.readout.setText(changed.spec.readout
                                        ? changed.spec.readout()
                                        : juce::String(changed.slider.getValue(), 2)
                                              + changed.spec.suffix,
                                    juce::dontSendNotification);
            repaint();
        };
        addAndMakeVisible(row.slider);
    }

    if (withImpulseLoader) {
        loadIrButton.setWantsKeyboardFocus(true);
        loadIrButton.setTooltip("Load a WAV or FLAC impulse response");
        loadIrButton.onClick = [this] { chooseImpulseResponse(); };
        addAndMakeVisible(loadIrButton);

        impulseName.setFont(laf.makeFont(norma::core::text::label));
        impulseName.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(impulseName);
    }

    setSize(studio_ui::px(norma::core::space::s48 * 10.5f),
            studio_ui::px(norma::core::space::s48 * 7.0f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    lastDisplayKey = computeDisplayKey();
    hasDisplayKey = true;
    startTimerHz(15);
}

TracktionFxPanelView::~TracktionFxPanelView()
{
    // An open file window lets messages through while it closes, so it goes while everything is there.
    chooser.reset();
    stopTimer();
    setLookAndFeel(nullptr);
}

void TracktionFxPanelView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void TracktionFxPanelView::applyThemeColours()
{
    const auto& t = laf.theme();
    headerBar.applyThemeColours();

    for (auto& row : rows) {
        row->title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
        row->readout.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));
        row->slider.setColour(juce::Slider::rotarySliderFillColourId,
                              NormaLookAndFeel::colour(t.accent_fill));
        row->slider.setColour(juce::Slider::rotarySliderOutlineColourId,
                              NormaLookAndFeel::colour(t.surface_sunken));
        row->slider.setColour(juce::Slider::thumbColourId,
                              NormaLookAndFeel::colour(t.text_primary));
    }

    loadIrButton.setColour(juce::TextButton::buttonColourId,
                           NormaLookAndFeel::colour(t.surface_raised));
    loadIrButton.setColour(juce::TextButton::textColourOffId,
                           NormaLookAndFeel::colour(t.text_primary));
    impulseName.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
}

void TracktionFxPanelView::syncFromPlugin()
{
    auto* plugin = pluginRef.get();

    if (plugin == nullptr)
        return;

    headerBar.refreshFromPlugin();

    for (auto& rowPtr : rows) {
        auto& row = *rowPtr;

        if (! row.slider.isMouseButtonDown()) {
            if (row.spec.get)
                row.slider.setValue(row.spec.get(), juce::dontSendNotification);

            row.readout.setText(row.spec.readout
                                    ? row.spec.readout()
                                    : juce::String(row.slider.getValue(), 2) + row.spec.suffix,
                                juce::dontSendNotification);
        }
    }

    if (withImpulseLoader) {
        juce::String name;

        if (auto* ir = dynamic_cast<te::ImpulseResponsePlugin*>(plugin))
            name = ir->name.get();

        impulseName.setText(name.isNotEmpty() ? name
                                              : juce::String("No impulse response loaded"),
                            juce::dontSendNotification);
    }
}

std::uint64_t TracktionFxPanelView::computeDisplayKey() const
{
    auto* plugin = pluginRef.get();
    if (plugin == nullptr)
        return 0;

    auto key = foldPluginParamsIntoKey(plugin, 1469598103934665603ull);

    auto mixDouble = [&key](double value) {
        std::uint64_t bits = 0;
        static_assert(sizeof(bits) >= sizeof(double), "double must fit the hash word");
        std::memcpy(&bits, &value, sizeof(double));
        key = (key ^ bits) * 1099511628211ull;
    };

    for (const auto& rowPtr : rows) {
        const auto& row = *rowPtr;
        mixDouble(row.spec.get ? row.spec.get() : row.slider.getValue());
    }

    if (withImpulseLoader) {
        if (auto* ir = dynamic_cast<te::ImpulseResponsePlugin*>(plugin))
            mixDouble(static_cast<double>(ir->name.get().hashCode()));
    }

    return key;
}

void TracktionFxPanelView::timerCallback()
{
    const auto key = computeDisplayKey();
    if (hasDisplayKey && key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    hasDisplayKey = true;
    ++pluginViewCounters().fxPanelSyncCalls;
    syncFromPlugin();
}

void TracktionFxPanelView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    g.setColour(NormaLookAndFeel::colour(t.surface_raised));
    g.fillRoundedRectangle(cardBounds.toFloat(), norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(cardBounds.toFloat(), norma::core::radius::md,
                           norma::core::border::width);

    if (withImpulseLoader) {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(impulseBounds.getX(),
                   impulseBounds.getBottom() - studio_ui::px(norma::core::border::width),
                   impulseBounds.getWidth(), studio_ui::px(norma::core::border::width));
    }
}

void TracktionFxPanelView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap = studio_ui::px(norma::core::space::s8);
    const int rowH = studio_ui::px(norma::core::size::row);
    const int controlH = studio_ui::px(norma::core::size::controlMd);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));

    area.removeFromTop(gap);

    if (withImpulseLoader)
        impulseBounds = area.removeFromTop(controlH + gap * 2);

    cardBounds = area;

    auto card = area.reduced(pad);
    const int count = juce::jmax(1, static_cast<int>(rows.size()));
    const int cellWidth = juce::jmax(studio_ui::px(norma::core::space::s48),
                                     (card.getWidth() - gap * (count - 1)) / count);

    for (int i = 0; i < count && i < static_cast<int>(rows.size()); ++i) {
        auto& row = *rows[static_cast<std::size_t>(i)];
        auto cell = card.removeFromLeft(cellWidth);

        if (i + 1 < count)
            cell.removeFromRight(gap);

        row.cellBounds = cell;
        row.title.setBounds(cell.removeFromTop(studio_ui::px(norma::core::text::label.lineHeight)));
        row.readout.setBounds(cell.removeFromBottom(studio_ui::px(norma::core::text::label.lineHeight)));
        row.slider.setBounds(cell.reduced(gap / 2));
    }

    if (withImpulseLoader) {
        auto impulseArea = impulseBounds.reduced(pad, gap);
        impulseName.setBounds(impulseArea.removeFromLeft(impulseArea.getWidth() * 2 / 3));
        loadIrButton.setBounds(impulseArea.removeFromRight(studio_ui::px(norma::core::space::s48 * 2.0f))
                                   .withSizeKeepingCentre(studio_ui::px(norma::core::space::s48 * 2.0f),
                                                          controlH));
    }
}

void TracktionFxPanelView::chooseImpulseResponse()
{
    chooser = std::make_unique<juce::FileChooser>("Load Impulse Response", juce::File(),
                                                 "*.wav;*.flac");

    juce::Component::SafePointer<TracktionFxPanelView> safeThis(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectFiles,
                         [safeThis](const juce::FileChooser& fc) {
                             if (safeThis == nullptr)
                                 return;

                             const auto file = fc.getResult();

                             if (file.existsAsFile())
                                 safeThis->setImpulseFile(file);
                         });
}

void TracktionFxPanelView::setImpulseFile(const juce::File& file)
{
    auto* plugin = pluginRef.get();

    if (plugin == nullptr)
        return;

    juce::String error;

    if (! loadImpulseResponseFile(*plugin, file, &error)) {
        impulseName.setText(error.isNotEmpty() ? error
                                               : juce::String("The impulse could not be loaded"),
                            juce::dontSendNotification);
        return;
    }

    syncFromPlugin();
    repaint();
}

void TracktionFxPanelView::setControlValueForTests(int index, double value)
{
    if (index < 0 || index >= static_cast<int>(rows.size()))
        return;

    rows[static_cast<std::size_t>(index)]->slider.setValue(value, juce::sendNotificationSync);
}

double TracktionFxPanelView::getControlValueForTests(int index) const
{
    if (index < 0 || index >= static_cast<int>(rows.size()))
        return 0.0;

    return rows[static_cast<std::size_t>(index)]->slider.getValue();
}

std::unique_ptr<juce::Component> createBuiltInEditorComponent(
    te::Plugin& plugin,
    NormaLookAndFeel& laf)
{
    if (auto* eq = dynamic_cast<ChannelEqPlugin*>(&plugin))
        return std::make_unique<ChannelEqEditorView>(*eq, laf);
    if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(&plugin))
        return std::make_unique<ChannelDynamicsEditorView>(*dyn, laf);

    if (auto* lim = dynamic_cast<MasterLimiterPlugin*>(&plugin))
        return std::make_unique<MasterLimiterEditorView>(*lim, laf);

    if (auto* util = dynamic_cast<UtilityTunerPlugin*>(&plugin))
        return std::make_unique<UtilityTunerEditorView>(*util, laf);

    if (auto* quick = dynamic_cast<QuickSamplerPlugin*>(&plugin))
        return std::make_unique<QuickSamplerView>(*quick, laf);

    if (auto* synth = dynamic_cast<StarterInstrumentPlugin*>(&plugin))
        return std::make_unique<KantusSynthEditorView>(*synth, laf);

    if (auto* rev = dynamic_cast<StudioReverbPlugin*>(&plugin))
        return std::make_unique<StudioReverbEditorView>(*rev, laf);

    if (auto* del = dynamic_cast<TapeDelayPlugin*>(&plugin))
        return std::make_unique<TapeDelayEditorView>(*del, laf);

    if (auto* mod = dynamic_cast<StudioModulationPlugin*>(&plugin))
        return std::make_unique<StudioModulationEditorView>(*mod, laf);

    if (auto* flt = dynamic_cast<StudioFilterPlugin*>(&plugin))
        return std::make_unique<StudioFilterEditorView>(*flt, laf);

    if (auto* drv = dynamic_cast<StudioDrivePlugin*>(&plugin))
        return std::make_unique<StudioDriveEditorView>(*drv, laf);

    if (auto* mtr = dynamic_cast<StudioMeterPlugin*>(&plugin))
        return std::make_unique<StudioMeterEditorView>(*mtr, laf);

    if (auto* osc = dynamic_cast<StudioOscillatorPlugin*>(&plugin))
        return std::make_unique<TestOscillatorEditorView>(*osc, laf);

    if (auto* pitch = dynamic_cast<te::PitchShiftPlugin*>(&plugin))
        return std::make_unique<PitchShiftEditorView>(*pitch, laf);

    if (auto* arp = dynamic_cast<KantusArpeggiatorPlugin*>(&plugin))
        return std::make_unique<ArpeggiatorEditorView>(*arp, laf);

    if (auto* chord = dynamic_cast<KantusChordTriggerPlugin*>(&plugin))
        return std::make_unique<ChordTriggerEditorView>(*chord, laf);

    if (auto* trans = dynamic_cast<KantusMidiTransposerPlugin*>(&plugin))
        return std::make_unique<MidiTransposerEditorView>(*trans, laf);

    if (auto* repeater = dynamic_cast<KantusNoteRepeaterPlugin*>(&plugin)) {
        std::vector<MidiUtilityPanelView::ComboSpec> combos;
        combos.push_back({ "rate", "Rate", KantusNoteRepeaterPlugin::getRateNames() });
        std::vector<MidiUtilityPanelView::KnobSpec> knobs {
            { "repeats", "Repeats" }, { "gate", "Gate" }, { "decay", "Decay" }
        };
        return std::make_unique<MidiUtilityPanelView>(*repeater, laf,
                                                      "Tempo-synced repeats with gate and velocity decay",
                                                      std::move(combos), std::move(knobs));
    }

    if (auto* randomizer = dynamic_cast<KantusRandomizerPlugin*>(&plugin)) {
        std::vector<MidiUtilityPanelView::ComboSpec> combos;
        std::vector<MidiUtilityPanelView::KnobSpec> knobs {
            { "pitchRange", "Pitch Range" }, { "velocityRange", "Velocity Range" },
            { "probability", "Chance" }, { "seed", "Seed" }
        };
        return std::make_unique<MidiUtilityPanelView>(*randomizer, laf,
                                                      "Coordinate-keyed variation, identical on every render",
                                                      std::move(combos), std::move(knobs));
    }

    if (auto* velocity = dynamic_cast<KantusVelocityProcessorPlugin*>(&plugin)) {
        std::vector<MidiUtilityPanelView::ComboSpec> combos;
        std::vector<MidiUtilityPanelView::KnobSpec> knobs {
            { "inLow", "Input Low" }, { "inHigh", "Input High" }, { "outLow", "Output Low" },
            { "outHigh", "Output High" }, { "curve", "Curve" }
        };
        return std::make_unique<MidiUtilityPanelView>(*velocity, laf,
                                                      "Input window to output window with an exponential curve",
                                                      std::move(combos), std::move(knobs));
    }

    if (auto* modifier = dynamic_cast<KantusModifierPlugin*>(&plugin)) {
        std::vector<MidiUtilityPanelView::ComboSpec> combos;
        std::vector<MidiUtilityPanelView::KnobSpec> knobs {
            { "sourceCC", "Source CC" }, { "targetCC", "Target CC" },
            { "scale", "Scale" }, { "invert", "Polarity" }
        };
        return std::make_unique<MidiUtilityPanelView>(*modifier, laf,
                                                      "Remap one CC number with scale and polarity",
                                                      std::move(combos), std::move(knobs));
    }

    if (auto* modulator = dynamic_cast<KantusModulatorPlugin*>(&plugin)) {
        std::vector<MidiUtilityPanelView::ComboSpec> combos;
        combos.push_back({ "rate", "Rate", KantusModulatorPlugin::getRateNames() });
        combos.push_back({ "shape", "Shape", KantusModulatorPlugin::getShapeNames() });
        std::vector<MidiUtilityPanelView::KnobSpec> knobs {
            { "ccNumber", "CC" }, { "depth", "Depth" }
        };
        return std::make_unique<MidiUtilityPanelView>(*modulator, laf,
                                                      "Tempo-synced LFO written as MIDI CC",
                                                      std::move(combos), std::move(knobs));
    }

    if (auto* chorus = dynamic_cast<te::ChorusPlugin*>(&plugin)) {
        // UNVERIFIED: the depth and speed ranges are UI ranges around the engine defaults.
        std::vector<TracktionFxPanelView::SliderSpec> specs;

        specs.push_back({ "Depth", 0.0, 20.0, 0.1, " ms",
                          [chorus] { return static_cast<double>(chorus->depthMs.get()); },
                          [chorus](double v) { chorus->depthMs = static_cast<float>(v); },
                          {} });
        specs.push_back({ "Speed", 0.05, 10.0, 0.01, " Hz",
                          [chorus] { return static_cast<double>(chorus->speedHz.get()); },
                          [chorus](double v) { chorus->speedHz = static_cast<float>(v); },
                          {} });
        specs.push_back({ "Width", 0.0, 1.0, 0.01, "",
                          [chorus] { return static_cast<double>(chorus->width.get()); },
                          [chorus](double v) { chorus->width = static_cast<float>(v); },
                          {} });
        specs.push_back({ "Mix", 0.0, 1.0, 0.01, "",
                          [chorus] { return static_cast<double>(chorus->mixProportion.get()); },
                          [chorus](double v) { chorus->mixProportion = static_cast<float>(v); },
                          {} });

        return std::make_unique<TracktionFxPanelView>(plugin, laf, std::move(specs), false);
    }

    if (auto* phaser = dynamic_cast<te::PhaserPlugin*>(&plugin)) {
        // UNVERIFIED: the UI ranges around the engine defaults for depth, rate and feedback.
        std::vector<TracktionFxPanelView::SliderSpec> specs;

        specs.push_back({ "Depth", 0.0, 8.0, 0.05, "",
                          [phaser] { return static_cast<double>(phaser->depth.get()); },
                          [phaser](double v) { phaser->depth = static_cast<float>(v); },
                          {} });
        specs.push_back({ "Rate", 0.01, 10.0, 0.01, " Hz",
                          [phaser] { return static_cast<double>(phaser->rate.get()); },
                          [phaser](double v) { phaser->rate = static_cast<float>(v); },
                          {} });
        specs.push_back({ "Feedback", 0.0, 0.95, 0.01, "",
                          [phaser] { return static_cast<double>(phaser->feedbackGain.get()); },
                          [phaser](double v) { phaser->feedbackGain = static_cast<float>(v); },
                          {} });

        return std::make_unique<TracktionFxPanelView>(plugin, laf, std::move(specs), false);
    }

    if (auto* ir = dynamic_cast<te::ImpulseResponsePlugin*>(&plugin)) {
        std::vector<TracktionFxPanelView::SliderSpec> specs;

        for (auto* parameter : ir->getAutomatableParameters()) {
            if (parameter == nullptr)
                continue;

            te::AutomatableParameter::Ptr param(parameter);
            TracktionFxPanelView::SliderSpec spec;
            spec.name = param->getParameterName();
            spec.minValue = 0.0;
            spec.maxValue = 1.0;
            spec.get = [param] { return static_cast<double>(param->getCurrentNormalisedValue()); };
            spec.set = [param](double v) {
                param->setNormalisedParameter(static_cast<float>(v), juce::sendNotificationSync);
            };
            spec.onGestureBegin = [param] { param->parameterChangeGestureBegin(); };
            spec.onGestureEnd = [param] { param->parameterChangeGestureEnd(); };
            spec.readout = [param] { return param->getCurrentValueAsString(); };
            specs.push_back(std::move(spec));
        }

        return std::make_unique<TracktionFxPanelView>(plugin, laf, std::move(specs), true);
    }

    if (plugin.getPluginType() == "airwindows_debess")
        return std::make_unique<DeEsserEditorView>(plugin, laf);

    // The generic panel also covers a plugin with no automatable parameters (Tracktion
    // Chorus and Phaser): it shows the header bar and an empty state line instead of nothing.
    return std::make_unique<GenericPluginEditorView>(plugin, laf, &plugin.edit.getUndoManager());
}

std::unique_ptr<juce::DialogWindow> createBuiltInEditorWindow(
    te::Plugin& plugin,
    NormaLookAndFeel& laf,
    juce::Component* anchor,
    std::function<void()> onClose,
    juce::KeyListener* globalKeyListener)
{
    auto content = createBuiltInEditorComponent(plugin, laf);

    if (content == nullptr)
        return nullptr;

    juce::String title = plugin.getName();

    if (dynamic_cast<ChannelEqPlugin*>(&plugin) != nullptr)
        title = "Channel EQ";
    else if (dynamic_cast<ChannelDynamicsPlugin*>(&plugin) != nullptr)
        title = "Channel Dynamics";
    else if (dynamic_cast<MasterLimiterPlugin*>(&plugin) != nullptr)
        title = "Master Limiter";
    else if (dynamic_cast<UtilityTunerPlugin*>(&plugin) != nullptr)
        title = "Utility & Vocal Tuner";
    else if (dynamic_cast<QuickSamplerPlugin*>(&plugin) != nullptr)
        title = "Quick Sampler";
    else if (dynamic_cast<StarterInstrumentPlugin*>(&plugin) != nullptr)
        title = "Kantus Synth";
    else if (dynamic_cast<StudioReverbPlugin*>(&plugin) != nullptr)
        title = "Studio Reverb";
    else if (dynamic_cast<TapeDelayPlugin*>(&plugin) != nullptr)
        title = "Tape Delay";
    else if (dynamic_cast<StudioModulationPlugin*>(&plugin) != nullptr)
        title = "Studio Modulation";
    else if (dynamic_cast<StudioFilterPlugin*>(&plugin) != nullptr)
        title = "Studio Filter";
    else if (dynamic_cast<StudioDrivePlugin*>(&plugin) != nullptr)
        title = "Studio Drive";
    else if (dynamic_cast<StudioMeterPlugin*>(&plugin) != nullptr)
        title = "Studio Meter";
    else if (dynamic_cast<StudioOscillatorPlugin*>(&plugin) != nullptr)
        title = "Test Oscillator";
    else if (dynamic_cast<te::PitchShiftPlugin*>(&plugin) != nullptr)
        title = "Pitch Shift";
    else if (dynamic_cast<KantusArpeggiatorPlugin*>(&plugin) != nullptr)
        title = "Arpeggiator";
    else if (dynamic_cast<KantusChordTriggerPlugin*>(&plugin) != nullptr)
        title = "Chord Trigger";
    else if (dynamic_cast<KantusMidiTransposerPlugin*>(&plugin) != nullptr)
        title = "MIDI Transposer";
    else if (plugin.getPluginType() == "airwindows_debess")
        title = "De-Esser";

    if (auto* ownerTrack = plugin.getOwnerTrack())
        title += juce::String::fromUTF8(" \xc2\xb7 ") + ownerTrack->getName();

    auto window = std::make_unique<BuiltInPluginDialogWindow>(
        plugin,
        title,
        laf,
        std::move(onClose),
        globalKeyListener);

    window->setLookAndFeel(&laf);
    window->setUsingNativeTitleBar(true);
    auto* editorComp = content.get();
    const int contentW = content->getWidth();
    const int contentH = content->getHeight();
    window->setContentOwned(content.release(), true);
    // setContentOwned assigns the same bounds the editor already holds, so JUCE can skip
    // resized(). Run it once so a freshly built editor always lays its children out.
    if (editorComp != nullptr)
        editorComp->resized();
    window->setResizable(true, false);

    if (anchor != nullptr)
        window->centreAroundComponent(anchor, contentW, contentH);
    else
        window->centreWithSize(contentW, contentH);

    window->setVisible(true);
    applyKantusWindowChrome(*window, laf);
    return window;
}

} // namespace kantus
