#include "ui/views/ChannelStripComponent.h"

#include "engine/PerfUiCounters.h"
#include "engine/Profiling.h"
#include "ui/AutomationModeMenu.h"
#include "ui/KantusKnob.h"
#include "ui/TextFit.h"
#include "ui/TrackColours.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/TrimProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/BuiltInEffects.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPlugins.h"
#include "engine/AutomationController.h"
#include "engine/AudioSession.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"
#include "engine/UndoScope.h"
#include "ui/KantusIcons.h"

#include <algorithm>
#include <array>
#include <limits>
#include <cmath>
#include <cstring>
#include <utility>

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

constexpr float kMinEqFreqHz = 20.0f;
constexpr float kMaxEqFreqHz = 20000.0f;
constexpr float kThumbEqRangeDb = 18.0f;
constexpr float kMaxGrDb = 24.0f;
// Buses 1 to 4 always appear in the aux bus menus; higher buses appear once they are in use.
constexpr int kLegacyAuxBusMenuCount = 4;
constexpr int kAuxBusMenuBaseId = 100;
constexpr int kNewBusMenuBaseId = 500;
constexpr int kFurtherBusMenuBaseId = 600;
constexpr int kFurtherNewBusMenuBaseId = 700;
/** What concerns one send: its row plus one, times this, plus one of these. */
constexpr int kSendMenuRowStep = 1000;
constexpr int kSendMenuMute = 20;
constexpr int kSendMenuPre = 30;
constexpr int kSendMenuPost = 31;
constexpr int kSendMenuDelete = 40;
constexpr std::array<double, 5> kSendLevels { 0.0, -3.0, -6.0, -12.0, -24.0 };
constexpr int kCompactFxMenuIdBase = 500;
constexpr int kCompactFxMenuStride = 10;
/** VST3 effect menu item IDs start above every built-in and action menu range. */
constexpr int kVstEffectMenuIdBase = 10000;
constexpr int kNewAuxBusMenuId = 199;
constexpr int kSidechainNoneMenuId = 700;
constexpr int kSidechainPostMenuId = 701;
constexpr int kSidechainPreMenuId = 702;
constexpr int kSidechainSourceMenuBaseId = 710;
constexpr int kPeakHoldFrames = 24;
constexpr float kPeakDecayPerFrame = 0.014f;
// A send-level drag writes the model at most 15 times a second; mouse-up writes the final
// value into the same undo transaction (P4 finding U3-05).
constexpr double kSendDragWriteIntervalMs = 1000.0 / 15.0;
constexpr int kSettledProbeEvery = 8; // about 4 Hz from the 30 Hz meter tick

// Meter levels are kept as 0..1, linear in dB from the floor to the ceiling. Only the painting
// follows the fader's scale.
constexpr float kMeterFloorDb = -60.0f;
constexpr float kMeterCeilingDb = 6.0f;
constexpr float kMeterSpanDb = kMeterCeilingDb - kMeterFloorDb; // 66 dB
constexpr float kMeterWarnDb = -12.0f;                          // Cyan below this, yellow above
constexpr float kTrackOverDb = 0.05f;                          // A track has room above 0 dB; the lamp says it went there
constexpr float kLimiterWorksHardDb = 3.0f;                    // The master's lamp: this much is held down
constexpr float kMeterClipDb = -3.0f;                           // Yellow below this, red above
constexpr float kMeterWarnThreshold = (kMeterWarnDb - kMeterFloorDb) / kMeterSpanDb; // 48 / 66
constexpr float kMeterClipThreshold = (kMeterClipDb - kMeterFloorDb) / kMeterSpanDb; // 57 / 66

bool isCompactFxMenuChoice(int result) noexcept
{
    return result >= kCompactFxMenuIdBase && result < kVstEffectMenuIdBase;
}

int vstEffectIndexForChoice(int result, int vstCount) noexcept
{
    const int index = result - kVstEffectMenuIdBase;
    return index >= 0 && index < vstCount ? index : -1;
}

juce::String formatFaderDb(float sliderPos)
{
    if (sliderPos <= 0.001f)
        return juce::String::fromUTF8("-\xe2\x88\x9e dB");

    const float db = te::volumeFaderPositionToDB(sliderPos);
    if (db <= -95.0f)
        return juce::String::fromUTF8("-\xe2\x88\x9e dB");
    if (std::abs(db) < 0.05f)
        return "0.0 dB";

    return (db > 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
}

juce::String formatPanValue(float pan)
{
    const int scaled = static_cast<int>(std::lround(std::clamp(pan, -1.0f, 1.0f) * 64.0f));
    if (scaled == 0)
        return "C";
    return (scaled > 0 ? "+" : "") + juce::String(scaled);
}

// Hit zone of the FX power button: the left 24 px of a slot (the drawn button is 20 px).
juce::Rectangle<int> fxPowerHitRect(const juce::Rectangle<int>& slotRect)
{
    const int w = std::min(slotRect.getWidth(), px(norma::core::space::s24));
    return slotRect.withWidth(w);
}

// Hit zone of the FX chevron: the right 24 px of a slot (the drawn chevron box is 16 px).
juce::Rectangle<int> fxChevronHitRect(const juce::Rectangle<int>& slotRect)
{
    const int w = std::min(slotRect.getWidth(), px(norma::core::space::s24));
    return slotRect.withLeft(slotRect.getRight() - w);
}

float dbToMeterNormalized(float db) noexcept
{
    if (db <= kMeterFloorDb)
        return 0.0f;
    // Map the floor .. ceiling dB range to 0.0 .. 1.0 smoothly
    return std::clamp((db - kMeterFloorDb) / kMeterSpanDb, 0.0f, 1.0f);
}

juce::String formatSendLevelDb(float db)
{
    if (db <= -90.0f)
        return juce::String::fromUTF8("-\xe2\x88\x9e dB");
    return juce::String(db, 0) + " dB";
}

// Matches ProjectController::kBusNumberProp, which is private to the controller.
const juce::Identifier kBusNumberStateProp { "kantusBusNumber" };

// Every aux bus number a track claims, from its aux return plugins and its bus number property.
std::vector<int> auxBusNumbersOf(te::AudioTrack& track)
{
    std::vector<int> numbers;
    for (auto* auxRet : track.pluginList.getPluginsOfType<te::AuxReturnPlugin>())
        numbers.push_back(auxRet->busNumber.get());
    if (track.state.hasProperty(kBusNumberStateProp))
        numbers.push_back(static_cast<int>(track.state.getProperty(kBusNumberStateProp, -1)));
    return numbers;
}

// "Bus N", or "Bus N · name" once the aux strip has been renamed. The strip itself is named "Aux N".
juce::String auxBusLabelFor(int busIndex, const juce::String& name)
{
    const juce::String busName = "Bus " + juce::String(busIndex + 1);
    const juce::String stripName = "Bus " + juce::String(busIndex + 1);
    const juce::String trimmed = name.trim();
    if (trimmed.isEmpty() || trimmed == busName || trimmed == stripName)
        return busName;
    return busName + juce::String::fromUTF8(" \xc2\xb7 ") + trimmed;
}

// Creates the next free aux bus through the controller. Returns nullptr, with busIndex -1,
// when every bus is in use or the controller declines.
te::AudioTrack* createNextAuxBus(te::Edit& edit, ProjectController& controller, int& busIndex)
{
    busIndex = -1;
    if (ChannelStripComponent::countAuxBusesInUse(edit) >= ChannelStripComponent::kMaxAuxBusCount)
        return nullptr;

    const int nextBus = controller.allocateNextAuxBusNumber();
    auto* bus = controller.addAuxBusTrack("Bus " + juce::String(nextBus + 1), nextBus);
    if (bus != nullptr)
        busIndex = nextBus;
    return bus;
}

bool isInternalUtilityPlugin(const te::Plugin* plugin) noexcept
{
    if (plugin == nullptr)
        return true;

    // The master safety limiter is owned by the engine, not by the user's insert chain.
    if (PluginHostManager::isSafetyLimiter(*plugin))
        return true;

    return dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::LevelMeterPlugin*>(plugin) != nullptr
           || dynamic_cast<const TrimPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxSendPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxReturnPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::VCAPlugin*>(plugin) != nullptr
           || komites::isListenerPlugin(plugin);
}

/** Where a Magenta player plays in its track. Kantus puts it there and back again, so it can't be
    replaced or removed, only turned off. */
bool isPlaceOfMagenta(const te::Plugin& plugin) noexcept
{
    return dynamic_cast<const komites::KomitesPlayerPlugin*>(&plugin) != nullptr;
}

} // namespace

//==============================================================================
// SemanticToggleButton (R / I / M / S with guaranteed Norma contrast & >=24px)
//==============================================================================

class ChannelStripComponent::SemanticToggleButton final : public juce::Button {
public:
    enum class Role {
        record,
        monitor,
        mute,
        solo
    };

    SemanticToggleButton(const juce::String& glyph,
                         NormaLookAndFeel& lookAndFeel,
                         Role buttonRole)
        : juce::Button(glyph),
          laf(lookAndFeel),
          role(buttonRole)
    {
        setClickingTogglesState(true);
        setWantsKeyboardFocus(true);
    }

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float r = norma::core::radius::xs;
        const bool toggledOn = getToggleState();

        std::uint32_t activeBg = d.record;
        switch (role) {
            case Role::record:  activeBg = d.record;  break;
            case Role::monitor: activeBg = d.monitor; break;
            case Role::mute:    activeBg = d.mute;    break;
            case Role::solo:    activeBg = d.solo;    break;
        }

        g.setColour(NormaLookAndFeel::colour(toggledOn ? activeBg : t.surface_raised));
        g.fillRoundedRectangle(bounds, r);

        if (shouldDrawButtonAsDown) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(bounds, r);
        } else if (shouldDrawButtonAsHighlighted) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(bounds, r);
        }

        if (hasKeyboardFocus(true)) {
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(bounds, r, norma::core::focus::width);
        }

        // NRM-COL-001: solid_onFill guarantees >=4.5:1 on bright active semantic colors in both dark & light themes
        const std::uint32_t fgToken = !isEnabled()
                                          ? t.text_disabled
                                          : (toggledOn ? t.solid_onFill
                                                       : (shouldDrawButtonAsHighlighted ? t.text_primary : t.text_secondary));
        g.setColour(NormaLookAndFeel::colour(fgToken));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(getName(), getLocalBounds(), juce::Justification::centred, 1);
    }

private:
    NormaLookAndFeel& laf;
    Role role = Role::record;
};

//==============================================================================
// FocusStop: an invisible keyboard stop over a strip zone (the name, an FX slot)
//==============================================================================

class ChannelStripComponent::FocusStop final : public juce::Component {
public:
    explicit FocusStop(std::function<void()> onReturnPressed)
        : onReturn(std::move(onReturnPressed))
    {
        // Clicks and hover pass through to the strip, which owns the mouse behaviour of each zone.
        setInterceptsMouseClicks(false, false);
        setWantsKeyboardFocus(true);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (!key.isKeyCode(juce::KeyPress::returnKey))
            return false;

        if (onReturn)
            onReturn();
        return true;
    }

private:
    std::function<void()> onReturn;
};

//==============================================================================
// The stereo meter and the gain reduction bar paint themselves, so a meter tick repaints
// only these children and never the strip card, its slots or its text (plan 22 item E-04).
// The child draws in the strip's own coordinates, so the pixels are exactly the ones the
// strip paint produced before.
class ChannelStripComponent::MeterChild final : public juce::Component {
public:
    MeterChild(ChannelStripComponent& ownerRef, bool gainReductionRef)
        : owner(ownerRef), gainReduction(gainReductionRef)
    {
        // Clicks and hover belong to the strip, which owns the meter reset and the tooltip.
        setInterceptsMouseClicks(false, false);
        setWantsKeyboardFocus(false);
        // The child paints the card pixels under itself, so a meter-only repaint never has
        // to run the strip paint (plan 22 item 2H-B07).
        setOpaque(true);
    }

    void paint(juce::Graphics& g) override
    {
        auto& perf = perf_ui::channelStripCounters();
        if (perf.enabled)
            ++perf.meterChildPaints;

        juce::Graphics::ScopedSaveState state(g);
        g.setOrigin(-getX(), -getY());

        // Card pixels under the child, so the skipped parent paint leaves no stale pixels.
        const auto& theme = owner.laf.theme();
        const auto card = juce::Rectangle<float>(0.0f, 0.0f,
                                                 static_cast<float>(owner.getWidth()),
                                                 static_cast<float>(owner.getHeight()));
        g.setColour(NormaLookAndFeel::colour(owner.selected ? theme.surface_overlay : theme.surface_chrome));
        g.fillRoundedRectangle(card, norma::core::radius::md);

        if (gainReduction)
            owner.paintGainReductionBar(g);
        else
            owner.paintStereoMeter(g);
    }

private:
    ChannelStripComponent& owner;
    bool gainReduction = false;
};

//==============================================================================
// ChannelStripComponent
//==============================================================================

ChannelStripComponent::ChannelStripComponent(te::Edit& editRef,
                                             PluginHostManager& host,
                                             ProjectController& controller,
                                             NormaLookAndFeel& lookAndFeel,
                                             bool isMasterStrip)
    : edit(&editRef),
      pluginHost(host),
      projectController(controller),
      laf(lookAndFeel),
      masterStrip(isMasterStrip),
      panSlider(lookAndFeel)
{
    setLookAndFeel(&laf);

    recordBtn = std::make_unique<SemanticToggleButton>("R", laf, SemanticToggleButton::Role::record);
    monitorBtn = std::make_unique<SemanticToggleButton>("I", laf, SemanticToggleButton::Role::monitor);
    muteBtn = std::make_unique<SemanticToggleButton>("M", laf, SemanticToggleButton::Role::mute);
    soloBtn = std::make_unique<SemanticToggleButton>("S", laf, SemanticToggleButton::Role::solo);

    recordBtn->setTooltip("Ready to record");
    monitorBtn->setTooltip("Hear the input");
    muteBtn->setTooltip("Mute");
    soloBtn->setTooltip("Solo");

    recordBtn->onClick = [this] { toggleRecordArm(); };
    monitorBtn->onClick = [this] { toggleInputMonitor(); };
    muteBtn->onClick = [this] { toggleMute(); };
    soloBtn->onClick = [this] { toggleSolo(); };

    liveSwitch = std::make_unique<LiveSwitch>(laf);
    liveSwitch->onChange = [this](bool live) {
        monitorBtn->setToggleState(live, juce::dontSendNotification);
        toggleInputMonitor();
    };
    addChildComponent(*liveSwitch);

    masterBtn.setTooltip("Balance the tracks and make the song loud enough.");
    masterBtn.setWantsKeyboardFocus(true);
    masterBtn.onClick = [this] {
        if (onOpenMaster)
            onOpenMaster();
    };
    addChildComponent(masterBtn);
    masterBtn.setVisible(masterStrip);

    for (auto* btn : { recordBtn.get(), monitorBtn.get(), muteBtn.get(), soloBtn.get() }) {
        if (masterStrip)
            addChildComponent(btn);
        else
            addAndMakeVisible(btn);
    }

    // Logic-style circular bipolar rotary pan knob (KantusKnob adds the value popup and fine drag)
    panSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    panSlider.setRange(-1.0, 1.0, 0.01);
    panSlider.setDoubleClickReturnValue(true, 0.0);
    panSlider.setValueFormatter([](double value) { return formatPanValue(static_cast<float>(value)); });
    panSlider.setTooltip("Left or right (double-click for the middle, Shift for fine steps)");
    panSlider.onDragStart = [this] {
        if (edit == nullptr)
            return;

        if (! masterStrip) {
            if (auto* track = audioTrack.get()) {
                AutomationController automation(*edit);
                const auto mode = automation.getTrackMode(*track);

                if (mode != AutomationController::Mode::off && mode != AutomationController::Mode::read) {
                    if (auto* volume = track->getVolumePlugin()) {
                        if (volume->panParam != nullptr) {
                            const double beat = te::toBeats(edit->getTransport().getPosition(),
                                                             edit->tempoSequence).inBeats();
                            automation.beginGesture(*volume->panParam, beat);
                            automationGestureActive = true;
                            return;
                        }
                    }
                }
            }
        }

        edit->getUndoManager().beginNewTransaction("Adjust Pan");
    };
    panSlider.onValueChange = [this] {
        if (updatingControls)
            return;
        const float panVal = static_cast<float>(panSlider.getValue());
        if (masterStrip) {
            projectController.setMasterPan(panVal);
        } else if (auto* track = audioTrack.get()) {
            projectController.setTrackPan(*track, panVal);
        } else if (auto* folder = folderTrack.get()) {
            if (folder->getVolumePlugin() != nullptr)
                projectController.setTrackPan(*folder, panVal);
        }

        // Touch, Latch and Write record every step of a drag, not only its end points.
        if (automationGestureActive && edit != nullptr && ! masterStrip) {
            if (auto* track = audioTrack.get()) {
                if (auto* volume = track->getVolumePlugin()) {
                    if (volume->panParam != nullptr) {
                        const double beat = te::toBeats(edit->getTransport().getPosition(),
                                                         edit->tempoSequence).inBeats();
                        AutomationController(*edit).noteGestureValue(*volume->panParam, beat);
                    }
                }
            }
        }

        notifyValueChanged();
        repaint(layout.panRowRect);
    };
    panSlider.onDragEnd = [this] {
        if (edit == nullptr || masterStrip || ! automationGestureActive)
            return;

        automationGestureActive = false;

        if (auto* track = audioTrack.get()) {
            if (auto* volume = track->getVolumePlugin()) {
                if (volume->panParam != nullptr) {
                    const double beat = te::toBeats(edit->getTransport().getPosition(),
                                                     edit->tempoSequence).inBeats();
                    AutomationController(*edit).endGesture(*volume->panParam, beat);
                }
            }
        }
    };
    addAndMakeVisible(panSlider);

    volumeSlider.setSliderStyle(juce::Slider::LinearVertical);
    volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.setRange(0.0, 1.0, 0.002);
    volumeSlider.setDoubleClickReturnValue(true, static_cast<double>(te::decibelsToVolumeFaderPosition(0.0f)));
    volumeSlider.setScrollWheelEnabled(false);
    volumeSlider.setWantsKeyboardFocus(true);
    volumeSlider.setTooltip("Volume (double-click for 0.0 dB)");
    volumeSlider.onDragStart = [this] {
        if (edit == nullptr)
            return;

        if (! masterStrip) {
            if (auto* track = audioTrack.get()) {
                AutomationController automation(*edit);
                const auto mode = automation.getTrackMode(*track);

                if (mode != AutomationController::Mode::off && mode != AutomationController::Mode::read) {
                    if (auto* volume = track->getVolumePlugin()) {
                        if (volume->volParam != nullptr) {
                            const double beat = te::toBeats(edit->getTransport().getPosition(),
                                                             edit->tempoSequence).inBeats();
                            automation.beginGesture(*volume->volParam, beat);
                            automationGestureActive = true;
                            return;
                        }
                    }
                }
            }
        }

        edit->getUndoManager().beginNewTransaction("Adjust Volume");
    };
    volumeSlider.onValueChange = [this] {
        if (updatingControls)
            return;
        const float pos = std::clamp(static_cast<float>(volumeSlider.getValue()), 0.0f, 1.0f);
        if (masterStrip) {
            projectController.setMasterVolumeNormalized(pos);
        } else if (auto* track = audioTrack.get()) {
            projectController.setTrackVolumeNormalized(*track, pos);
        } else if (auto* folder = folderTrack.get()) {
            projectController.setStackVolumeNormalized(*folder, pos);
        }

        // Touch, Latch and Write record every step of a drag, not only its end points.
        if (automationGestureActive && edit != nullptr && ! masterStrip) {
            if (auto* track = audioTrack.get()) {
                if (auto* volume = track->getVolumePlugin()) {
                    if (volume->volParam != nullptr) {
                        const double beat = te::toBeats(edit->getTransport().getPosition(),
                                                         edit->tempoSequence).inBeats();
                        AutomationController(*edit).noteGestureValue(*volume->volParam, beat);
                    }
                }
            }
        }

        notifyValueChanged();
        repaint(layout.dbRect);
    };
    volumeSlider.onDragEnd = [this] {
        if (edit == nullptr || masterStrip || ! automationGestureActive)
            return;

        automationGestureActive = false;

        if (auto* track = audioTrack.get()) {
            if (auto* volume = track->getVolumePlugin()) {
                if (volume->volParam != nullptr) {
                    const double beat = te::toBeats(edit->getTransport().getPosition(),
                                                     edit->tempoSequence).inBeats();
                    AutomationController(*edit).endGesture(*volume->volParam, beat);
                }
            }
        }
    };
    addAndMakeVisible(volumeSlider);

    // Keyboard stops: Return on the name renames it, Return on an FX slot opens its menu
    nameFocusStop = std::make_unique<FocusStop>([this] { beginRename(); });
    addAndMakeVisible(*nameFocusStop);
    nameFocusStop->setExplicitFocusOrder(1);
    for (std::size_t i = 0; i < fxFocusStops.size(); ++i) {
        const int slotIdx = static_cast<int>(i);
        fxFocusStops[i] = std::make_unique<FocusStop>([this, slotIdx] { activateFxSlotFromKeyboard(slotIdx); });
        addAndMakeVisible(*fxFocusStops[i]);
        fxFocusStops[i]->setExplicitFocusOrder(2 + slotIdx);
    }

    meterWellChild = std::make_unique<MeterChild>(*this, false);
    grBarChild = std::make_unique<MeterChild>(*this, true);
    addChildComponent(*meterWellChild);
    addChildComponent(*grBarChild);

    refreshFromTrack();
}

ChannelStripComponent::~ChannelStripComponent()
{
    // An open file window lets messages through while it closes, so it goes while everything is there.
    sfzFileChooser.reset();
    inputFormatTimer.stopTimer();
    detachTrackColourListener();
    // Drop an open rename first, so its focus loss finds nothing left to commit.
    renameEditor.reset();
    detachLevelMeasurer();
    setLookAndFeel(nullptr);
}

void ChannelStripComponent::notifyValueChanged()
{
    if (onTrackValueChanged)
        onTrackValueChanged();
    else if (onTrackStateChanged)
        onTrackStateChanged();
}

void ChannelStripComponent::notifyListChanged()
{
    if (onTrackListChanged)
        onTrackListChanged();
    else if (onTrackStateChanged)
        onTrackStateChanged();
}

juce::Rectangle<int> ChannelStripComponent::getNameEditorBounds() const
{
    auto bounds = layout.titleRect;
    if (!layout.automationPillRect.isEmpty())
        bounds.setRight(layout.automationPillRect.getX());
    return bounds;
}

void ChannelStripComponent::beginRename()
{
    te::Track* target = getRepresentedTrack();
    if (masterStrip || target == nullptr || renameEditor != nullptr)
        return;

    const auto& t = laf.theme();
    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);

    renameEditor = std::make_unique<juce::TextEditor>("trackName");
    renameEditor->setFont(laf.makeFont(norma::core::text::label));
    renameEditor->setJustification(juce::Justification::centred);
    renameEditor->setColour(juce::TextEditor::backgroundColourId, NormaLookAndFeel::colour(t.surface_raised));
    renameEditor->setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(t.text_primary));
    renameEditor->setColour(juce::TextEditor::outlineColourId, NormaLookAndFeel::colour(t.line_edge));
    renameEditor->setColour(juce::TextEditor::focusedOutlineColourId, NormaLookAndFeel::colour(t.accent_fill));
    renameEditor->setText(target->getName(), juce::dontSendNotification);
    renameEditor->selectAll();
    renameEditor->setBounds(getNameEditorBounds());
    renameEditor->onReturnKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitRename(true);
    };
    renameEditor->onEscapeKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitRename(false);
    };
    renameEditor->onFocusLost = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitRename(true);
    };
    addAndMakeVisible(*renameEditor);
    renameEditor->grabKeyboardFocus();
}

void ChannelStripComponent::commitRename(bool apply)
{
    if (renameEditor == nullptr)
        return;

    auto editorToClose = std::move(renameEditor);
    const juce::String newName = editorToClose->getText().trim();
    removeChildComponent(editorToClose.get());
    editorToClose.reset();

    // Empty or unchanged text leaves the track alone, so no undo step is added.
    te::Track* track = getRepresentedTrack();
    const bool renamed = apply && !masterStrip && track != nullptr && newName.isNotEmpty()
                         && newName != track->getName();
    repaint(layout.titleRect);
    if (renamed) {
        projectController.renameTrack(*track, newName);
        invalidateLabels();
        repaint(layout.titleRect);
        notifyListChanged();
    }
}

void ChannelStripComponent::setRenameTextForTest(const juce::String& text)
{
    if (renameEditor != nullptr)
        renameEditor->setText(text, juce::dontSendNotification);
}

ChannelStripComponent::TrackKind ChannelStripComponent::classifyTrack(const te::AudioTrack& track)
{
    if (ProjectController::isAuxBusTrack(track))
        return TrackKind::bus;
    if (ProjectController::isMidiTrack(track))
        return TrackKind::midi;
    return TrackKind::audio;
}

int ChannelStripComponent::countAuxBusesInUse(te::Edit& editRef)
{
    std::array<bool, kMaxAuxBusCount> inUse {};
    for (auto* track : te::getAudioTracks(editRef)) {
        if (track == nullptr)
            continue;
        if (PluginHostManager::isSidechainKeyBus(*track))
            continue;
        for (const int busNumber : auxBusNumbersOf(*track)) {
            if (busNumber >= 0 && busNumber < kMaxAuxBusCount)
                inUse[static_cast<std::size_t>(busNumber)] = true;
        }
    }
    return static_cast<int>(std::count(inUse.begin(), inUse.end(), true));
}

std::vector<ChannelStripComponent::AuxBusMenuEntry> ChannelStripComponent::getAuxBusMenuEntries() const
{
    std::vector<AuxBusMenuEntry> entries;
    if (edit == nullptr)
        return entries;

    std::array<bool, kMaxAuxBusCount> inUse {};
    std::array<juce::String, kMaxAuxBusCount> busTrackNames {};
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;
        if (PluginHostManager::isSidechainKeyBus(*track))
            continue;

        const bool isBusTrack = ProjectController::isAuxBusTrack(*track);
        for (const int busNumber : auxBusNumbersOf(*track)) {
            if (busNumber < 0 || busNumber >= kMaxAuxBusCount)
                continue;

            const auto slot = static_cast<std::size_t>(busNumber);
            inUse[slot] = true;
            if (isBusTrack && busTrackNames[slot].isEmpty())
                busTrackNames[slot] = track->getName();
        }
    }

    for (int busIndex = 0; busIndex < kMaxAuxBusCount; ++busIndex) {
        const auto slot = static_cast<std::size_t>(busIndex);
        if (busIndex >= kLegacyAuxBusMenuCount && !inUse[slot])
            continue;

        const juce::String name = busTrackNames[slot].isNotEmpty() ? busTrackNames[slot]
                                                                   : edit->getAuxBusName(busIndex);
        AuxBusMenuEntry entry;
        entry.busIndex = busIndex;
        entry.label = auxBusLabelFor(busIndex, name);
        entry.hasStrip = busTrackNames[slot].isNotEmpty();
        entries.push_back(entry);
    }

    AuxBusMenuEntry newBus;
    newBus.label = "New Bus";
    newBus.isNewBus = true;
    newBus.enabled = countAuxBusesInUse(*edit) < kMaxAuxBusCount;
    entries.push_back(newBus);
    return entries;
}

juce::String ChannelStripComponent::getAuxBusLabel(int busIndex) const
{
    for (const auto& entry : getAuxBusMenuEntries()) {
        if (!entry.isNewBus && entry.busIndex == busIndex)
            return entry.label;
    }
    return auxBusLabelFor(busIndex, {});
}

void ChannelStripComponent::setTrack(te::AudioTrack* track)
{
    if (masterStrip)
        return;

    if (audioTrack.get() != track || folderTrack.get() != nullptr) {
        detachLevelMeasurer();
        audioTrack = track;
        folderTrack = nullptr;
        cachedDynamicsPlugin = nullptr;
        dynamicsPluginCacheValid = false;
        selectedSidechainTargetId = {};
        inputMeterActive = false;
        inputMeterStereo = false;
        inputMeterLinearL = 0.0f;
        inputMeterLinearR = 0.0f;
        inputMeterClippedNow = false;
        resetMeterClip();
        attachLevelMeasurer();
    }

    refreshFromTrack();
}

void ChannelStripComponent::setFolderTrack(te::FolderTrack* track)
{
    if (masterStrip)
        return;

    if (folderTrack.get() != track || audioTrack.get() != nullptr) {
        detachLevelMeasurer();
        folderTrack = track;
        audioTrack = nullptr;
        cachedDynamicsPlugin = nullptr;
        dynamicsPluginCacheValid = false;
        selectedSidechainTargetId = {};
        inputMeterActive = false;
        inputMeterStereo = false;
        inputMeterLinearL = 0.0f;
        inputMeterLinearR = 0.0f;
        inputMeterClippedNow = false;
        resetMeterClip();
        attachLevelMeasurer();
    }

    refreshFromTrack();
}

te::Track* ChannelStripComponent::getRepresentedTrack() const noexcept
{
    if (auto* track = audioTrack.get())
        return track;

    return folderTrack.get();
}

void ChannelStripComponent::setEdit(te::Edit& newEdit)
{
    detachLevelMeasurer();
    edit = &newEdit;
    if (!masterStrip) {
        audioTrack = nullptr;
        folderTrack = nullptr;
    }
    cachedDynamicsPlugin = nullptr;
    dynamicsPluginCacheValid = false;
    selectedSidechainTargetId = {};
    resetMeterClip();
    refreshFromTrack();
}

void ChannelStripComponent::setSelected(bool shouldBeSelected)
{
    if (selected != shouldBeSelected) {
        selected = shouldBeSelected;
        repaint();
    }
}

void ChannelStripComponent::attachLevelMeasurer()
{
    detachLevelMeasurer();

    if (masterStrip)
        return;

    te::LevelMeterPlugin* meterPlugin = nullptr;

    if (auto* folder = folderTrack.get())
        meterPlugin = folder->pluginList.findFirstPluginOfType<te::LevelMeterPlugin>();
    else if (auto* track = audioTrack.get())
        meterPlugin = track->getLevelMeterPlugin();

    if (meterPlugin != nullptr) {
        attachedMeasurer = &meterPlugin->measurer;
        if (attachedMeasurer != nullptr) {
            measurerClient.reset();
            attachedMeasurer->addClient(measurerClient);
        }
    }
}

void ChannelStripComponent::detachLevelMeasurer()
{
    if (attachedMeasurer != nullptr) {
        attachedMeasurer->removeClient(measurerClient);
        attachedMeasurer = nullptr;
    }
    measurerClient.reset();
}

void ChannelStripComponent::resetMeterClip()
{
    clipLatched = false;
    inputMeterClippedNow = false;
    peakHoldL = 0.0f;
    peakHoldR = 0.0f;
    peakHoldTicksL = 0;
    peakHoldTicksR = 0;
    if (meterWellChild != nullptr)
        meterWellChild->repaint();
    else
        repaint(layout.stereoMeterRect);
}

void ChannelStripComponent::setInputMeterLevels(float linearPeakL, float linearPeakR, bool clippedNow,
                                                bool active, bool stereo)
{
    inputMeterActive = active;
    inputMeterStereo = stereo;

    const float rawL = active ? std::max(0.0f, linearPeakL) : 0.0f;
    const float rawR = active ? std::max(0.0f, stereo ? linearPeakR : linearPeakL) : 0.0f;

    inputMeterLinearL = std::max(rawL, inputMeterLinearL * 0.82f);
    inputMeterLinearR = std::max(rawR, inputMeterLinearR * 0.82f);

    if (inputMeterLinearL < 0.001f)
        inputMeterLinearL = 0.0f;
    if (inputMeterLinearR < 0.001f)
        inputMeterLinearR = 0.0f;

    inputMeterClippedNow = active && (clippedNow || rawL >= 0.9999f || rawR >= 0.9999f);
    updateMeterLevelsInternal(lastExternalPeakL, lastExternalPeakR, lastExternalGrDb);
}

void ChannelStripComponent::setMeterLevels(float peakL, float peakR, float gainReductionDb)
{
    lastExternalPeakL = peakL;
    lastExternalPeakR = peakR;
    lastExternalGrDb = gainReductionDb;
    updateMeterLevelsInternal(peakL, peakR, gainReductionDb);
}

void ChannelStripComponent::updateMeterLevelsInternal(float peakL, float peakR, float gainReductionDb)
{
    auto& perf = perf_ui::channelStripCounters();
    if (perf.enabled)
        ++perf.meterTicks;

    // This runs all the time, so it is also what notices that the samples have arrived.
    if (instrumentSamplesState() != labelSamplesState)
        repaint();

    const float rawL = std::max(0.0f, peakL);
    const float rawR = std::max(0.0f, peakR);
    const float rawDbL = rawL > 0.0f ? juce::Decibels::gainToDecibels(rawL, kMeterFloorDb) : kMeterFloorDb;
    const float rawDbR = rawR > 0.0f ? juce::Decibels::gainToDecibels(rawR, kMeterFloorDb) : kMeterFloorDb;
    float liveL = dbToMeterNormalized(rawDbL);
    float liveR = dbToMeterNormalized(rawDbR);
    bool clippedNow = (rawL >= 0.99f || rawR >= 0.99f) || inputMeterClippedNow;

    if (inputMeterLinearL > 0.0f || inputMeterLinearR > 0.0f) {
        const float inDbL = inputMeterLinearL > 0.0f
                                ? juce::Decibels::gainToDecibels(inputMeterLinearL, kMeterFloorDb)
                                : kMeterFloorDb;
        const float inDbR = inputMeterLinearR > 0.0f
                                ? juce::Decibels::gainToDecibels(inputMeterLinearR, kMeterFloorDb)
                                : kMeterFloorDb;
        liveL = std::max(liveL, dbToMeterNormalized(inDbL));
        liveR = std::max(liveR, dbToMeterNormalized(inDbR));
    }

    if (!masterStrip && attachedMeasurer != nullptr) {
        const auto ch0 = measurerClient.getAndClearAudioLevel(0);
        const auto ch1 = measurerClient.getAndClearAudioLevel(1);
        const bool stereo = (measurerClient.getNumChannelsUsed() > 1);
        const float dbL = ch0.dB;
        const float dbR = stereo ? ch1.dB : dbL;
        if (dbL > kTrackOverDb || dbR > kTrackOverDb)
            clippedNow = true;

        const float trackL = dbToMeterNormalized(dbL);
        const float trackR = dbToMeterNormalized(dbR);
        liveL = std::max(liveL, trackL);
        liveR = std::max(liveR, trackR);
    }

    float liveGr = std::abs(gainReductionDb);
    if (auto* dyn = findChannelDynamics()) {
        if (dyn->isEnabled())
            liveGr = std::max(liveGr, std::abs(dyn->getGainReductionDb()));
    }

    // The limiter keeps the output under 0 dB, so a mix that is too loud shows only here.
    if (masterStrip && safetyLimiterReductionDb() >= kLimiterWorksHardDb)
        clippedNow = true;

    const float prevHoldL = peakHoldL;
    const float prevHoldR = peakHoldR;
    const bool prevClip = clipLatched;

    if (liveL >= peakHoldL) {
        peakHoldL = liveL;
        peakHoldTicksL = kPeakHoldFrames;
    } else if (peakHoldTicksL > 0) {
        --peakHoldTicksL;
    } else if (peakHoldL > 0.0f) {
        peakHoldL = std::max(liveL, peakHoldL - kPeakDecayPerFrame);
    }

    if (liveR >= peakHoldR) {
        peakHoldR = liveR;
        peakHoldTicksR = kPeakHoldFrames;
    } else if (peakHoldTicksR > 0) {
        --peakHoldTicksR;
    } else if (peakHoldR > 0.0f) {
        peakHoldR = std::max(liveR, peakHoldR - kPeakDecayPerFrame);
    }

    if (clippedNow)
        clipLatched = true;

    const bool changed = (std::abs(liveL - meterPeakL) > 0.004f)
                         || (std::abs(liveR - meterPeakR) > 0.004f)
                         || (std::abs(peakHoldL - prevHoldL) > 0.004f)
                         || (std::abs(peakHoldR - prevHoldR) > 0.004f)
                         || (clipLatched != prevClip)
                         || (std::abs(liveGr - meterGainReductionDb) > 0.05f);

    meterPeakL = liveL;
    meterPeakR = liveR;
    meterGainReductionDb = liveGr;

    if (changed) {
        if (perf.enabled)
            ++perf.meterChildRepaints;

        // The wells are children now, so a meter tick repaints them alone (plan 22 item E-04).
        if (meterWellChild != nullptr) {
            meterWellChild->repaint();
            if (grBarChild != nullptr)
                grBarChild->repaint();
        } else {
            if (perf.enabled)
                ++perf.stripRepaintsForMeter;
            repaint(layout.stereoMeterRect.getUnion(layout.grBarRect));
        }
    }
}

ChannelStripComponent::PaintCounters& ChannelStripComponent::paintCountersForTest() noexcept
{
    static PaintCounters counters;
    return counters;
}

ChannelStripComponent::SamplesState ChannelStripComponent::instrumentSamplesState() const
{
    const auto* starter = dynamic_cast<StarterInstrumentPlugin*>(findTrackInstrument());
    if (starter == nullptr)
        return SamplesState::none;
    if (starter->isSfzLoaded())
        return SamplesState::ready;
    return starter->isBankLoading() ? SamplesState::loading : starter->isSfzMissing() ? SamplesState::missing : SamplesState::none;
}

const ChannelStripComponent::LabelCache& ChannelStripComponent::labels() const
{
    // The automation mode is a single track property that can change from the arrange
    // header without refreshing this strip; checking it per paint is cheap and keeps the
    // pill exact, while the label strings stay cached.
    int modeValue = -1;
    if (! masterStrip && edit != nullptr) {
        if (auto* track = audioTrack.get())
            modeValue = static_cast<int>(AutomationController(*edit).getTrackMode(*track));
    }

    if (modeValue != automationModeValue) {
        automationModeValue = modeValue;
        labelCache.valid = false;
    }

    // The input label gains an "(n/a)" suffix once the transport has a playback context;
    // that flag flips with play/stop, so keep the cached text in step with it.
    const bool playContextActive = (edit != nullptr)
                                   && edit->getTransport().isPlayContextActive();
    if (playContextActive != labelPlayContextActive) {
        labelPlayContextActive = playContextActive;
        labelCache.valid = false;
    }

    if (const auto samples = instrumentSamplesState(); samples != labelSamplesState) {
        labelSamplesState = samples;
        labelCache.valid = false;
    }

    // The send readout follows the send's own gain, mute and bus, which automation can move
    // without refreshing the strip; compare those cheap primitives.
    if (! masterStrip)
        if (const auto key = computeSendsKey(); std::exchange(sendsLabelKey, key) != key)
            labelCache.valid = false;

    if (!labelCache.valid)
        rebuildLabels();

    return labelCache;
}

void ChannelStripComponent::rebuildLabels() const
{
    labelCache.title = getStripTitle();
    labelCache.automation = automationModeLabel();
    labelCache.inputOrInstrument = getInputOrInstrumentLabel();
    labelCache.output = getOutputLabel();
    for (int row = 0; row < kMaxVisibleSends; ++row)
        labelCache.sends[static_cast<std::size_t>(row)] = getSendLabel(row);
    labelCache.hasInstrument = findTrackInstrument() != nullptr;

    if (auto* target = findSidechainTarget()) {
        const auto sourceName = PluginHostManager::getPluginSidechainSourceName(*target);
        labelCache.sidechainKeyed = sourceName.isNotEmpty();
        labelCache.sidechain = sourceName.isEmpty()
                                   ? juce::String("Key: None")
                                   : "Key: " + sourceName
                                         + (PluginHostManager::isPluginSidechainPreFader(*target) ? " (pre)"
                                                                                                  : "");
    } else {
        labelCache.sidechainKeyed = false;
        labelCache.sidechain = {};
    }

    const int effectCount = static_cast<int>(insertEffects().size());
    labelCache.fxSummary = "FX (" + juce::String(effectCount) + ") +";
    const int extraCount = std::max(0, effectCount - layout.visibleFxSlots);
    labelCache.extraFxSummary = extraCount > 0 ? juce::String(extraCount) + " more" : juce::String("+");

    labelCache.valid = true;
    ++paintCountersForTest().labelRebuilds;
}

const std::vector<te::Plugin*>& ChannelStripComponent::insertEffects() const
{
    auto* list = getActivePluginList();
    bool matches = insertEffectsCache.valid;

    if (matches) {
        if (list == nullptr) {
            matches = insertEffectsCache.snapshot.empty();
        } else if (insertEffectsCache.snapshot.size() != static_cast<std::size_t>(list->size())) {
            matches = false;
        } else {
            std::size_t index = 0;
            for (auto* plugin : *list) {
                if (insertEffectsCache.snapshot[index++] != plugin) {
                    matches = false;
                    break;
                }
            }
        }
    }

    if (!matches) {
        auto& cache = insertEffectsCache;
        cache.snapshot.clear();
        cache.effects.clear();
        cache.names.clear();

        if (list != nullptr) {
            for (auto* plugin : *list) {
                cache.snapshot.push_back(plugin);
                if (plugin == nullptr || isInternalUtilityPlugin(plugin) || plugin->isSynth())
                    continue;

                cache.effects.push_back(plugin);
                cache.names.push_back(plugin->getShortName(14));
            }
        }

        cache.valid = true;
        // The FX summary mirrors this list, so a list change also invalidates the labels.
        labelCache.valid = false;
        ++paintCountersForTest().insertListRebuilds;
    }

    return insertEffectsCache.effects;
}

const juce::String& ChannelStripComponent::panReadoutText() const
{
    const float value = static_cast<float>(panSlider.getValue());

    if (!panReadoutCache.valid || panReadoutCache.value != value) {
        panReadoutCache.value = value;
        panReadoutCache.text = formatPanValue(value);
        panReadoutCache.valid = true;
        ++paintCountersForTest().panLabelBuilds;
    }

    return panReadoutCache.text;
}

const juce::String& ChannelStripComponent::faderReadoutText() const
{
    const float value = static_cast<float>(volumeSlider.getValue());

    if (!faderReadoutCache.valid || faderReadoutCache.value != value) {
        faderReadoutCache.value = value;
        faderReadoutCache.text = formatFaderDb(value);
        faderReadoutCache.valid = true;
        ++paintCountersForTest().faderLabelBuilds;
    }

    return faderReadoutCache.text;
}

std::uint64_t ChannelStripComponent::computeSendsKey() const noexcept
{
    std::uint64_t key = 1469598103934665603ull;
    const auto mix = [&key](std::uint64_t value) { key = (key ^ value) * 1099511628211ull; };
    if (auto* track = audioTrack.get())
        for (auto* plugin : track->pluginList)
            if (auto* send = dynamic_cast<te::AuxSendPlugin*>(plugin)) {
                mix(static_cast<std::uint64_t>(send->getBusNumber()) + 1);
                mix(send->isMute() ? 1u : 2u);
                mix(static_cast<std::uint64_t>(std::lround((send->gain != nullptr ? send->gain->getCurrentValue() : 0.0f) * 1.0e6f)));
            }
    return key;
}

const juce::String& ChannelStripComponent::sendReadout(int row) const
{
    if (!draggingSendLevel || row != draggedSend)
        return labels().sends[static_cast<std::size_t>(row)];

    if (!sendPreviewLabelCache.valid || sendPreviewLabelCache.value != sendDragPreviewPos) {
        auto* send = findSend(row);
        juce::String text;

        if (send == nullptr) {
            text = "+ Send";
        } else {
            text = formatSendLevelDb(te::volumeFaderPositionToDB(sendDragPreviewPos));
        }

        sendPreviewLabelCache.value = sendDragPreviewPos;
        sendPreviewLabelCache.text = text;
        sendPreviewLabelCache.valid = true;
        ++paintCountersForTest().labelRebuilds;
    }

    return sendPreviewLabelCache.text;
}

bool ChannelStripComponent::isInputMeterIdle() const noexcept
{
    return !inputMeterActive && !inputMeterClippedNow
           && inputMeterLinearL <= 0.0f && inputMeterLinearR <= 0.0f
           && meterPeakL <= 0.0f && meterPeakR <= 0.0f
           && peakHoldL <= 0.0f && peakHoldR <= 0.0f
           && meterGainReductionDb <= 0.0f;
}

bool ChannelStripComponent::updateInputMeterFromSession(const AudioSession& session,
                                                        const std::array<float, 32>& hwInPeaks,
                                                        const std::array<bool, 32>& hwInClipped)
{
    // The meter also shows the track's own level through the attached measurer, so a
    // settled strip must resume as soon as the transport runs or live input returns.
    const bool transportRunning = edit != nullptr
                                  && (edit->getTransport().isPlaying()
                                      || edit->getTransport().isRecording());

    if (transportRunning)
        inputMeterProbeSettled = false;

    if (inputMeterProbeSettled) {
        if (isInputMeterIdle() && ++inputMeterSettledTicks < kSettledProbeEvery)
            return false;

        inputMeterProbeSettled = false;
    }

    inputMeterSettledTicks = 0;

    auto* track = audioTrack.get();
    if (track == nullptr)
        return false;

    ++paintCountersForTest().inputMeterReads;
    const auto reading = session.readTrackInputLevel(*track, hwInPeaks, hwInClipped);
    setInputMeterLevels(reading.peakL, reading.peakR, reading.clipped, reading.active, reading.stereo);

    // An inactive reading that leaves every meter value at rest cannot change again until
    // the track, its input, its arm state or the transport changes.
    if (! reading.active && ! transportRunning && isInputMeterIdle())
        inputMeterProbeSettled = true;

    return true;
}

void ChannelStripComponent::rebuildPaintPaths()
{
    auto& counters = paintCountersForTest();

    for (std::size_t i = 0; i < fxPowerIconPaths.size(); ++i) {
        fxPowerIconPaths[i].clear();
        fxChevronIconPaths[i].clear();

        const auto& slot = layout.fxRects[i];
        if (slot.isEmpty())
            continue;

        const int powerZoneW = px(norma::core::space::s20);
        const auto powerBox = slot.withWidth(powerZoneW);
        const float powerSz = norma::core::space::s12;
        fxPowerIconPaths[i] = makeKantusIconPath(KantusIcon::power,
                                                 powerBox.toFloat().withSizeKeepingCentre(powerSz, powerSz));
        ++counters.iconPathBuilds;

        const int chevronZoneW = px(norma::core::space::s16);
        const auto chevronBox = slot.withLeft(slot.getRight() - chevronZoneW);
        const float chevronSz = norma::core::space::s8;
        fxChevronIconPaths[i] = makeKantusIconPath(KantusIcon::chevronDown,
                                                   chevronBox.toFloat().withSizeKeepingCentre(chevronSz,
                                                                                              chevronSz));
        ++counters.iconPathBuilds;
    }

    for (int row = 0; row < kMaxVisibleSends; ++row) {
        auto& arc = sendRingBackgroundArcs[static_cast<std::size_t>(row)];
        arc.path.clear();
        arc.rect = layout.sends[static_cast<std::size_t>(row)].ring;
        if (arc.rect.isEmpty())
            continue;

        const auto ringF = arc.rect.toFloat().reduced(norma::core::space::s2);
        const float radius = std::max(norma::core::space::s4, ringF.getWidth() * 0.5f);
        arc.path.addCentredArc(ringF.getCentreX(), ringF.getCentreY(), radius, radius, 0.0f,
                               juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        ++counters.sendArcBuilds;
    }
}

juce::Rectangle<int> ChannelStripComponent::hoverZoneBounds(HoverZone zone, int sendRow) const noexcept
{
    const auto& send = layout.sends[static_cast<std::size_t>(std::clamp(sendRow, 0, kMaxVisibleSends - 1))];
    switch (zone) {
        case HoverZone::eqThumb:      return layout.eqRect;
        case HoverZone::inputFormat:  return layout.inputFormatRect;
        case HoverZone::inputSlot:    return layout.inputRect;
        case HoverZone::fxSlot0:      return layout.fxRects[0];
        case HoverZone::fxSlot1:      return layout.fxRects[1];
        case HoverZone::fxSlot2:      return layout.fxRects[2];
        case HoverZone::fxSlot3:      return layout.fxRects[3];
        case HoverZone::addFx:        return layout.addFxRect;
        case HoverZone::sendSlot:
        case HoverZone::sendRing:     return isSendSummary(sendRow) ? send.rect.getUnion(send.prePost) : send.rect;
        case HoverZone::sendPrePost:  return send.prePost;
        case HoverZone::outputSlot:   return layout.outputRect;
        case HoverZone::meterWell:    return layout.stereoMeterRect.getUnion(layout.grBarRect);
        case HoverZone::sidechainSlot: return layout.keyRect;
        case HoverZone::none:         break;
    }

    return {};
}

void ChannelStripComponent::repaintHoverZones(HoverZone oldZone, int oldSendRow, HoverZone newZone, int newSendRow)
{
    const auto dirty = hoverZoneBounds(oldZone, oldSendRow).getUnion(hoverZoneBounds(newZone, newSendRow));
    if (dirty.isEmpty())
        return;

    auto& counters = paintCountersForTest();
    ++counters.hoverRepaints;
    counters.hoverRepaintAreaPx += static_cast<std::int64_t>(dirty.getWidth()) * dirty.getHeight();
    repaint(dirty);
}

void ChannelStripComponent::writeSendDragValue(te::AuxSendPlugin& send, float pos)
{
    projectController.setAuxSendGainDb(send, te::volumeFaderPositionToDB(pos));
    lastSendDragWrittenPos = pos;
    ++paintCountersForTest().sendDragModelWrites;
}

void ChannelStripComponent::refreshFromTrack()
{
    // Every model input behind the painted labels and insert slots passes through here.
    attachTrackColourListener();
    invalidateLabels();
    invalidateInsertEffects();
    if (auto* list = getActivePluginList())
        cachedDynamicsPlugin = list->findFirstPluginOfType<ChannelDynamicsPlugin>();
    else
        cachedDynamicsPlugin = nullptr;
    dynamicsPluginCacheValid = true;
    sendPreviewLabelCache.valid = false;
    inputMeterProbeSettled = false;

    updatingControls = true;

    const bool draggingVol = volumeSlider.isMouseButtonDown();
    const bool draggingPan = panSlider.isMouseButtonDown();

    float volumePosition = te::decibelsToVolumeFaderPosition(0.0f);
    float panPosition = 0.0f;

    if (auto* vol = getActiveVolumePlugin()) {
        volumePosition = std::clamp(vol->getSliderPos(), 0.0f, 1.0f);
        panPosition = std::clamp(vol->getPan(), -1.0f, 1.0f);
    } else if (auto* folder = folderTrack.get()) {
        if (auto* vca = folder->getVCAPlugin())
            volumePosition = std::clamp(vca->getSliderPos(), 0.0f, 1.0f);
    }

    if (!draggingVol)
        volumeSlider.setValue(volumePosition, juce::dontSendNotification);
    if (!draggingPan)
        panSlider.setValue(panPosition, juce::dontSendNotification);

    if (!masterStrip) {
        auto* track = audioTrack.get();
        auto* folder = folderTrack.get();
        const bool hasTrack = (track != nullptr);
        const bool hasFolder = (folder != nullptr);
        const bool isBus = hasTrack && ProjectController::isAuxBusTrack(*track);

        recordBtn->setEnabled(hasTrack && !isBus);
        monitorBtn->setEnabled(hasTrack && !isBus);
        recordBtn->setTooltip(isBus ? "A bus gets its sound from other tracks, so it cannot record." : "Ready to record");
        monitorBtn->setTooltip(isBus ? "A bus gets its sound from other tracks, so it has no input." : "Hear the input");
        muteBtn->setEnabled(hasTrack || hasFolder);
        soloBtn->setEnabled(hasTrack || hasFolder);

        // A plain folder stack has no pan stage; its VCA only moves the level.
        panSlider.setEnabled(!(hasFolder && folder->getVolumePlugin() == nullptr));

        recordBtn->setToggleState(hasTrack && !isBus && isTrackArmed(), juce::dontSendNotification);
        monitorBtn->setToggleState(hasTrack && !isBus && isTrackMonitoring(), juce::dontSendNotification);
        monitorBtn->setVisible(!isPlayerStrip());
        liveSwitch->setVisible(isPlayerStrip());
        if (isPlayerStrip()) {
            liveSwitch->show(isTrackMonitoring());
            liveSwitch->setBlocked(FreezeController::isFrozen(*track) ? "Frozen. Unfreeze it to play live" : "");
        }
        muteBtn->setToggleState(hasFolder ? folder->isMuted(false)
                                          : (hasTrack && track->isMuted(false)),
                                juce::dontSendNotification);
        soloBtn->setToggleState(hasFolder ? folder->isSolo(false)
                                          : (hasTrack && track->isSolo(false)),
                                juce::dontSendNotification);
    }

    updatingControls = false;

    // The insert rows follow the current plugin list, so a track change or a plugin edit
    // must re-run the layout before the next paint.
    resized();
    repaint();
}

void ChannelStripComponent::attachTrackColourListener()
{
    auto* represented = getRepresentedTrack();
    const auto state = represented != nullptr ? represented->state : juce::ValueTree();

    if (state == listenedTrackState)
        return;

    detachTrackColourListener();
    listenedTrackState = state;

    if (listenedTrackState.isValid())
        listenedTrackState.addListener(&trackColourListener);
}

void ChannelStripComponent::detachTrackColourListener()
{
    if (listenedTrackState.isValid())
        listenedTrackState.removeListener(&trackColourListener);

    listenedTrackState = juce::ValueTree();
}

void ChannelStripComponent::TrackColourListener::valueTreePropertyChanged(
    juce::ValueTree&, const juce::Identifier& property)
{
    if (property != juce::Identifier("kantusTrackColour"))
        return;

    if (juce::MessageManager::existsAndIsCurrentThread()) {
        owner.repaint();
        return;
    }

    if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating()) {
        juce::Component::SafePointer<ChannelStripComponent> safeOwner(&owner);
        messageManager->callAsync([safeOwner] {
            if (safeOwner != nullptr)
                safeOwner->repaint();
        });
    }
}

std::uint32_t ChannelStripComponent::stripeColour() const
{
    const auto& d = laf.daw();

    if (! masterStrip) {
        if (auto* represented = getRepresentedTrack()) {
            const auto customColour = projectController.getTrackColour(*represented, 0);

            if (customColour != 0)
                return customColour;
        }
    }

    auto* track = audioTrack.get();
    const TrackKind kind = (masterStrip || folderTrack.get() != nullptr)
                               ? TrackKind::master
                               : (track != nullptr ? classifyTrack(*track) : TrackKind::audio);

    switch (kind) {
        case TrackKind::audio:
            return track != nullptr ? recordingColour(*track, d) : d.track_audio;
        case TrackKind::midi:   return d.track_midi;
        case TrackKind::bus:    return d.track_bus;
        case TrackKind::master: return d.track_stack;
    }

    return d.track_audio;
}

std::uint32_t ChannelStripComponent::getStripeColourForTest() const
{
    return stripeColour();
}

te::PluginList* ChannelStripComponent::getActivePluginList() const noexcept
{
    if (masterStrip)
        return (edit != nullptr) ? &edit->getMasterPluginList() : nullptr;

    if (auto* folder = folderTrack.get())
        return &folder->pluginList;

    auto* track = audioTrack.get();
    return (track != nullptr) ? &track->pluginList : nullptr;
}

te::VolumeAndPanPlugin* ChannelStripComponent::getActiveVolumePlugin() const noexcept
{
    if (masterStrip) {
        if (edit == nullptr)
            return nullptr;
        return edit->getMasterVolumePlugin().get();
    }

    if (auto* folder = folderTrack.get())
        return folder->getVolumePlugin();

    auto* track = audioTrack.get();
    return (track != nullptr) ? track->getVolumePlugin() : nullptr;
}

ChannelEqPlugin* ChannelStripComponent::findChannelEq() const noexcept
{
    if (auto* list = getActivePluginList())
        return list->findFirstPluginOfType<ChannelEqPlugin>();
    return nullptr;
}

ChannelDynamicsPlugin* ChannelStripComponent::findChannelDynamics() const noexcept
{
    if (! dynamicsPluginCacheValid) {
        if (auto* list = getActivePluginList())
            cachedDynamicsPlugin = list->findFirstPluginOfType<ChannelDynamicsPlugin>();
        else
            cachedDynamicsPlugin = nullptr;
        dynamicsPluginCacheValid = true;
    }
    return cachedDynamicsPlugin.get();
}

te::Plugin* ChannelStripComponent::findSidechainTarget() const
{
    if (masterStrip)
        return nullptr;

    // An explicit choice wins over Channel Dynamics, so a hosted VST3 with a key input can
    // own the row even when the strip also has its own dynamics unit (plan 22 item 2H-M02).
    if (! selectedSidechainTargetId.isInvalid()) {
        if (auto* list = getActivePluginList())
            for (auto* plugin : *list)
                if (plugin != nullptr && plugin->itemID == selectedSidechainTargetId
                    && plugin->canSidechain())
                    return plugin;
    }

    // Channel Dynamics is the strip's own dynamics unit, so it stays the default target when
    // present. Otherwise the first insert that reports a key input (for example a hosted VST3
    // with a second input bus) owns the key row.
    if (auto* dynamics = findChannelDynamics())
        return dynamics;

    if (auto* list = getActivePluginList())
        for (auto* plugin : *list)
            if (plugin != nullptr && plugin->canSidechain())
                return plugin;

    return nullptr;
}

bool ChannelStripComponent::hasSidechainTarget() const
{
    return findSidechainTarget() != nullptr;
}

bool ChannelStripComponent::hasAssignedSidechainKey() const
{
    auto* target = findSidechainTarget();
    return target != nullptr && PluginHostManager::getPluginSidechainSourceName(*target).isNotEmpty();
}

juce::String ChannelStripComponent::getSidechainLabel() const
{
    auto* target = findSidechainTarget();

    if (target == nullptr)
        return {};

    const auto sourceName = PluginHostManager::getPluginSidechainSourceName(*target);

    if (sourceName.isEmpty())
        return "Key: None";

    return "Key: " + sourceName + (PluginHostManager::isPluginSidechainPreFader(*target) ? " (pre)" : "");
}

UtilityTunerPlugin* ChannelStripComponent::findUtilityTuner() const noexcept
{
    if (auto* list = getActivePluginList())
        return list->findFirstPluginOfType<UtilityTunerPlugin>();
    return nullptr;
}

te::Plugin* ChannelStripComponent::findTrackInstrument() const noexcept
{
    auto* track = audioTrack.get();
    if (masterStrip || track == nullptr)
        return nullptr;

    for (auto* p : track->pluginList) {
        if (p != nullptr && p->isSynth())
            return p;
    }
    return nullptr;
}

std::vector<te::Plugin*> ChannelStripComponent::collectInsertEffects() const
{
    std::vector<te::Plugin*> effects;
    auto* list = getActivePluginList();
    if (list == nullptr)
        return effects;

    for (auto* p : *list) {
        if (isInternalUtilityPlugin(p))
            continue;
        if (p->isSynth())
            continue;
        effects.push_back(p);
    }
    return effects;
}

int ChannelStripComponent::countSends() const noexcept
{
    int count = 0;
    if (auto* track = audioTrack.get(); track != nullptr && ! masterStrip)
        for (auto* plugin : track->pluginList)
            count += dynamic_cast<te::AuxSendPlugin*>(plugin) != nullptr ? 1 : 0;
    return count;
}

te::AuxSendPlugin* ChannelStripComponent::findSend(int row) const noexcept
{
    auto* track = audioTrack.get();
    if (masterStrip || track == nullptr)
        return nullptr;

    // By bus number, and by their place on the strip for two to one bus.
    te::AuxSendPlugin* found = nullptr;
    int after = std::numeric_limits<int>::min(), afterIndex = -1;
    for (int n = 0; n <= row; ++n) {
        found = nullptr;
        int foundIndex = -1, index = -1;
        for (auto* plugin : track->pluginList) {
            ++index;
            auto* send = dynamic_cast<te::AuxSendPlugin*>(plugin);
            if (send == nullptr)
                continue;
            const int bus = send->getBusNumber();
            if (bus < after || (bus == after && index <= afterIndex))
                continue;
            if (found == nullptr || bus < found->getBusNumber()) {
                found = send;
                foundIndex = index;
            }
        }
        if (found == nullptr)
            return nullptr;
        after = found->getBusNumber();
        afterIndex = foundIndex;
    }
    return found;
}

bool ChannelStripComponent::isSendSummary(int row) const noexcept
{
    return row == layout.visibleSends - 1 && countSends() > layout.visibleSends;
}

int ChannelStripComponent::sendRowAt(juce::Point<int> pos) const noexcept
{
    if (! masterStrip)
        for (int row = 0; row < layout.visibleSends; ++row)
            if (const auto& send = layout.sends[static_cast<std::size_t>(row)];
                send.rect.contains(pos) || send.prePost.contains(pos))
                return row;
    return -1;
}

bool ChannelStripComponent::isAuxSendPreFader(const te::AuxSendPlugin& send) const noexcept
{
    auto* track = audioTrack.get();
    if (track == nullptr)
        return false;

    const auto* vol = track->getVolumePlugin();
    if (vol == nullptr)
        return false;

    const int sendIdx = track->pluginList.indexOf(&send);
    const int volIdx = track->pluginList.indexOf(vol);
    return (sendIdx >= 0 && volIdx >= 0 && sendIdx < volIdx);
}

int ChannelStripComponent::getPreFaderInsertIndex() const
{
    if (masterStrip)
        return projectController.getMasterPreLimiterInsertIndex();

    auto* list = getActivePluginList();
    if (list == nullptr)
        return 0;

    if (auto* vol = getActiveVolumePlugin()) {
        const int volIdx = list->indexOf(vol);
        if (volIdx >= 0)
            return volIdx;
    }
    return list->size();
}

float ChannelStripComponent::safetyLimiterReductionDb() const
{
    if (edit != nullptr)
        for (auto* plugin : edit->getMasterPluginList())
            if (plugin != nullptr && plugin->isEnabled() && PluginHostManager::isSafetyLimiter(*plugin)) {
                if (const auto* limiter = dynamic_cast<const MasterLimiterPlugin*>(plugin))
                    return std::abs(limiter->getGainReductionDb());
                if (const auto* dynamics = dynamic_cast<const ChannelDynamicsPlugin*>(plugin))
                    return std::abs(dynamics->getGainReductionDb());
            }

    return 0.0f;
}

bool ChannelStripComponent::hasSafetyLimiter() const
{
    if (edit == nullptr)
        return false;

    for (auto* plugin : edit->getMasterPluginList()) {
        if (plugin != nullptr && PluginHostManager::isSafetyLimiter(*plugin))
            return true;
    }
    return false;
}

// The engine's track and VST3 inserts each open their own undo transaction, which would split a replace.
// This inserts into the strip's plugin list directly so the caller's transaction covers the whole change.
te::Plugin::Ptr ChannelStripComponent::insertPluginWithoutTransaction(const juce::ValueTree& state, int insertIndex)
{
    if (edit == nullptr || !state.isValid())
        return {};

    auto plugin = edit->getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    te::PluginList* list = nullptr;
    if (masterStrip)
        list = &edit->getMasterPluginList();
    else if (auto* track = audioTrack.get())
        list = &track->pluginList;
    else if (auto* folder = folderTrack.get(); folder != nullptr && folder->isSubmixFolder())
        list = &folder->pluginList;
    if (list == nullptr)
        return {};

    const int index = std::clamp(insertIndex, 0, list->size());
    auto inserted = list->insertPlugin(plugin->state, index);
    if (inserted == nullptr || !list->contains(inserted.get()))
        return {};

    return inserted;
}

juce::String ChannelStripComponent::getFxSlotTooltip(int slotIdx) const
{
    const auto fx = collectInsertEffects();
    const bool compactSummary = !layout.showSeparateAddFx && slotIdx == 0;

    // Compact summary with several effects, or an empty slot, both open the add menu.
    if (compactSummary ? fx.size() != 1 : slotIdx >= static_cast<int>(fx.size()))
        return "Add an effect.";

    te::Plugin& plugin = *fx[static_cast<std::size_t>(compactSummary ? 0 : slotIdx)];
    juce::String text = plugin.getDisplayName() + ". Click to open, right-click for options.";
    if (!plugin.isEnabled())
        text += " It is off.";
    return text;
}

ChannelStripComponent::StripLayout ChannelStripComponent::computeLayout(juce::Rectangle<int> area) const
{
    StripLayout out;
    const int gap2 = px(norma::core::space::s2);
    const int gap4 = px(norma::core::space::s4);
    const int gap6 = px(norma::core::space::s6);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int titleH = px(norma::core::font::lineHeight::md);

    // Lower medium threshold (312px) so ~340-400px docked Mixer shows individual FX pills
    const int fullHeightThreshold = px(norma::core::space::s48 * 10.0f);
    const int medHeightThreshold = px(norma::core::space::s48 * 6.5f);

    const int totalH = area.getHeight();
    const bool isFullMode = (totalH >= fullHeightThreshold);
    const bool isMedMode = (!isFullMode && totalH >= medHeightThreshold);

    const int horizPad = (area.getWidth() < px(norma::core::space::s48 * 2.0f + norma::core::space::s12)) ? gap2 : gap4;
    const int vertGap = isFullMode ? gap4 : gap2;
    auto body = area.reduced(horizPad, vertGap);
    body.removeFromTop(gap4); // Top classification stripe clearance

    // The fader zone owns at least 40 percent of the strip; rows above it compact until they fit.
    const int minFaderH = (totalH * 2 + 4) / 5;
    const auto dbRect = body.removeFromBottom(titleH);
    body.removeFromBottom(gap2);

    // FX rows follow the inserts: every insert plus one empty "+" slot, up to the mode's
    // slot limit. Both `capacitySlots` and `rimsSectionH` stay fixed for a given strip geometry
    // so Pan knobs and Volume faders stay horizontally aligned between adjacent strips
    // (including Selected Track vs Stereo Out in the Inspector) regardless of FX count.
    const int fxCount = static_cast<int>(insertEffects().size());
    int maxFxSlots = 1;
    bool separateSlots = false;
    bool showOutput = false;

    if (isFullMode) {
        maxFxSlots = kMaxVisibleFxSlots;
        separateSlots = true;
        showOutput = true;
    } else if (isMedMode) {
        maxFxSlots = (totalH >= px(norma::core::space::s48 * 8.0f)) ? 3 : 2;
        separateSlots = true;
        showOutput = (totalH >= px(norma::core::space::s48 * 7.5f));
    }

    const int fullEqH = isFullMode
                            ? px(norma::core::size::bar)
                            : (isMedMode ? px(norma::core::size::controlMd) : ctrlSm);
    int eqH = fullEqH;
    int capacitySlots = maxFxSlots;

    // Every send shows, as long as two effects still do.
    const int furtherSends = separateSlots ? std::clamp(countSends() - 1, 0, std::min(kMaxVisibleSends - 1, maxFxSlots - 1)) : 0;

    auto layoutRows = [&](StripLayout& o,
                          juce::Rectangle<int> b,
                          int eqHeight,
                          int reservedRows,
                          bool outputSlot,
                          bool includeKeyRow) {
        o = StripLayout{};
        const int moreSends = std::min(furtherSends, reservedRows - 1);
        const int reservedFxSlots = reservedRows - moreSends;
        o.showSeparateAddFx = separateSlots;
        o.showOutputSlot = outputSlot;
        o.dbRect = dbRect;

        int slotCount = 1;
        bool more = false;
        if (separateSlots) {
            if (fxCount > reservedFxSlots && reservedFxSlots >= 2) {
                slotCount = reservedFxSlots - 1;
                more = true;
            } else {
                slotCount = std::clamp(fxCount + 1, 1, reservedFxSlots);
            }
        }
        o.visibleFxSlots = slotCount;

        o.titleRect = b.removeFromTop(titleH);
        if (!masterStrip) {
            const int pillW = px(norma::core::space::s32 + norma::core::space::s8);
            o.automationPillRect = o.titleRect.withLeft(o.titleRect.getRight() - pillW).reduced(0, gap2);
        }
        b.removeFromTop(vertGap);

        // Inline EQ Thumbnail (>= 24px tall in every mode)
        o.eqRect = b.removeFromTop(eqHeight);

        // Subtle rhythm separator between EQ and Input/Instrument
        b.removeFromTop(gap2);
        o.eqToInputDividerY = b.getY();
        b.removeFromTop(vertGap);

        // Input / Instrument slot
        auto inputRow = b.removeFromTop(ctrlSm);
        if (!masterStrip && audioTrack != nullptr && classifyTrack(*audioTrack) == TrackKind::audio
            && inputRow.getWidth() >= ctrlSm * 2 + gap2 && !isPlayerStrip()) {
            o.inputFormatRect = inputRow.removeFromLeft(ctrlSm);
            inputRow.removeFromLeft(gap2);
        }
        o.inputRect = inputRow;
        b.removeFromTop(gap2);
        o.inputToFxDividerY = b.getY();
        b.removeFromTop(gap2);

        int fxRowsPlaced = 0;
        for (int i = 0; i < slotCount; ++i) {
            o.fxRects[static_cast<std::size_t>(i)] = b.removeFromTop(ctrlSm);
            b.removeFromTop(gap2);
            ++fxRowsPlaced;
        }

        // Only one row fits: the first insert shares it with "N more", or with "+".
        if (separateSlots && reservedFxSlots == 1 && fxCount > 0) {
            auto& row = o.fxRects[0];
            o.addFxRect = row.removeFromRight(fxCount > 1 ? px(norma::core::space::s48 + norma::core::space::s4) : ctrlSm);
            row.removeFromRight(gap2);
        }

        if (more && separateSlots) {
            o.addFxRect = b.removeFromTop(ctrlSm);
            b.removeFromTop(gap2);
            ++fxRowsPlaced;
        }

        if (separateSlots && fxRowsPlaced < reservedFxSlots) {
            const int unusedRows = reservedFxSlots - fxRowsPlaced;
            b.removeFromTop(unusedRows * (ctrlSm + gap2));
        }

        o.fxToSendDividerY = b.getY();
        b.removeFromTop(gap2);

        // Sends (slot + circular level ring + Pre/Post toggle button), one row each
        o.visibleSends = 1 + moreSends;
        for (int row = 0; row < o.visibleSends; ++row) {
            auto& send = o.sends[static_cast<std::size_t>(row)];
            auto sendRow = b.removeFromTop(ctrlSm);
            const int prePostW = px(norma::core::size::controlLg);
            if (sendRow.getWidth() >= prePostW + ctrlSm + gap2) {
                send.prePost = sendRow.removeFromRight(prePostW);
                sendRow.removeFromRight(gap2);
            }
            send.rect = sendRow;
            const int ringSize = px(norma::core::space::s20);
            if (send.rect.getWidth() >= ringSize + px(norma::core::space::s24)) {
                send.ring = send.rect.withLeft(send.rect.getRight() - ringSize - gap2)
                                .withWidth(ringSize)
                                .withSizeKeepingCentre(ringSize, ringSize);
                // The drawn ring stays at 20 px; its hit zone is the 24 px minimum target around it.
                send.ringHit = send.ring.withSizeKeepingCentre(px(norma::core::space::s24), px(norma::core::space::s24));
            }
            b.removeFromTop(gap2);
        }

        // Sidechain key row: only when the strip hosts a plugin with a key input and the
        // height budget leaves the fader its share, so a compact strip keeps its fader well
        // (plan 22 items G-05 and 2H-B07).
        if (includeKeyRow && hasAssignedSidechainKey()) {
            o.keyRect = b.removeFromTop(ctrlSm);
            b.removeFromTop(gap2);
        }

        // Output routing slot
        if (outputSlot) {
            o.outputRect = b.removeFromTop(ctrlSm);
            b.removeFromTop(gap2);
        }

        // Everything goes to Stereo Out and it goes nowhere else, so its effects have all those rows.
        if (masterStrip) {
            o.inputRect = o.outputRect = {};
            o.sends = {};
            o.inputToFxDividerY = o.fxToSendDividerY = -1;
            o.showOutputSlot = false;
            if (separateSlots) {
                const int rowH = ctrlSm + gap2;
                const int rows = std::clamp((b.getY() - inputRow.getY()) / rowH, 1, kMaxVisibleFxSlots);
                const bool tooMany = fxCount > rows;
                o.visibleFxSlots = tooMany ? rows - 1 : std::min(fxCount + 1, rows);
                o.addFxRect = {};
                o.fxRects = {};
                for (int i = 0; i < rows; ++i) {
                    const auto row = inputRow.withY(inputRow.getY() + i * rowH);
                    if (i < o.visibleFxSlots)
                        o.fxRects[static_cast<std::size_t>(i)] = row;
                    else if (tooMany)
                        o.addFxRect = row;
                }
            } else {
                o.fxRects[0] = inputRow;
            }
        }

        o.routingToControlsDividerY = b.getY();
        b.removeFromTop(isFullMode ? gap6 : gap4);

        // R / I / M / S row (guarantees >= 24x24px buttons at any strip width).
        // Reserve identical vertical space on Master so Pan knobs & Faders align across Inspector/Mixer.
        const int minSingleRowW = ctrlSm * 4 + gap2 * 3;
        const bool narrowRims = (b.getWidth() < minSingleRowW);
        o.twoRowRims = (!masterStrip && narrowRims);
        const int rimsSectionH = narrowRims ? (ctrlSm * 2 + gap2) : ctrlSm;
        auto rimsBlock = b.removeFromTop(rimsSectionH);
        o.rimsRect = o.twoRowRims ? rimsBlock
                                  : rimsBlock.withSizeKeepingCentre(rimsBlock.getWidth(), ctrlSm);
        b.removeFromTop(vertGap);

        // Circular Rotary Pan Knob + Tabular Readout (-64..C..+64)
        const int panRowH = isFullMode ? px(norma::core::size::controlLg) : px(norma::core::size::controlMd);
        o.panRowRect = b.removeFromTop(panRowH);
        {
            const int knobSz = panRowH;
            const int panTextW = px(norma::core::size::controlMd);
            const int groupW = knobSz + gap4 + panTextW;
            if (o.panRowRect.getWidth() >= groupW) {
                auto centered = o.panRowRect.withSizeKeepingCentre(groupW, panRowH);
                o.panSliderRect = centered.removeFromLeft(knobSz);
                centered.removeFromLeft(gap4);
                o.panReadoutRect = centered;
            } else {
                auto panLine = o.panRowRect;
                o.panReadoutRect = panLine.removeFromRight(panTextW);
                panLine.removeFromRight(gap2);
                const int fitKnob = std::min(panLine.getWidth(), panRowH);
                o.panSliderRect = panLine.withSizeKeepingCentre(fitKnob, fitKnob);
            }
        }
        b.removeFromTop(vertGap);

        // Remaining space: Vertical Fader + dB Scale Ticks + Stereo Meter Well + Slim Gain Reduction bar
        auto faderZone = b.reduced(gap2, 0);
        const int grW = px(norma::core::space::s6);
        const int meterW = px(norma::core::space::s12 + norma::core::space::s4);
        const int scaleW = px(norma::core::space::s24 + norma::core::space::s4);

        o.grBarRect = faderZone.removeFromRight(grW);
        faderZone.removeFromRight(gap2);
        o.stereoMeterRect = faderZone.removeFromRight(meterW);
        if (!o.stereoMeterRect.isEmpty()) {
            o.clipCapRect = o.stereoMeterRect.withHeight(
                std::min(px(norma::core::space::s6), std::max(0, o.stereoMeterRect.getHeight() / 4)));
        }
        faderZone.removeFromRight(gap2);
        o.dbScaleRect = faderZone.removeFromRight(scaleW);
        faderZone.removeFromRight(gap2);
        o.faderRect = faderZone;
    };

    StripLayout best;
    for (int attempt = 0; attempt < 12; ++attempt) {
        layoutRows(best, body, eqH, capacitySlots, showOutput, true);
        if (best.faderRect.getHeight() >= minFaderH)
            break;

        // The key row is optional: drop it before the fader falls below its budget
        // (plan 22 item 2H-B07).
        if (hasAssignedSidechainKey()) {
            layoutRows(best, body, eqH, capacitySlots, showOutput, false);
            if (best.faderRect.getHeight() >= minFaderH)
                break;
        }

        // Compact in height-invariant order so all strips of equal height stay aligned.
        if (eqH > ctrlSm) {
            eqH = ctrlSm;
            continue;
        }
        if (capacitySlots > 1) {
            --capacitySlots;
            continue;
        }
        break;
    }

    return best;
}

void ChannelStripComponent::resized()
{
    layout = computeLayout(getLocalBounds());
    rebuildPaintPaths();
    invalidateLabels();

    if (renameEditor != nullptr)
        renameEditor->setBounds(getNameEditorBounds());

    if (!masterStrip) {
        const int gap2 = px(norma::core::space::s2);
        const int ctrlSm = px(norma::core::size::controlSm);

        if (layout.twoRowRims) {
            auto topRow = layout.rimsRect.withHeight(ctrlSm);
            auto botRow = layout.rimsRect.withTrimmedTop(ctrlSm + gap2);
            const int halfW = (topRow.getWidth() - gap2) / 2;
            if (isPlayerStrip()) {
                recordBtn->setBounds(topRow);
            } else {
                recordBtn->setBounds(topRow.removeFromLeft(halfW));
                topRow.removeFromLeft(gap2);
                monitorBtn->setBounds(topRow);
            }
            muteBtn->setBounds(botRow.removeFromLeft(halfW));
            botRow.removeFromLeft(gap2);
            soloBtn->setBounds(botRow);
        } else {
            auto row = layout.rimsRect;
            const int count = isPlayerStrip() ? 3 : 4;
            const int gap = (row.getWidth() >= ctrlSm * count + gap2 * (count - 1)) ? gap2 : 0;
            const int btnW = std::max(ctrlSm, (row.getWidth() - gap * (count - 1)) / count);
            recordBtn->setBounds(row.removeFromLeft(btnW));
            row.removeFromLeft(gap);
            if (!isPlayerStrip()) {
                monitorBtn->setBounds(row.removeFromLeft(btnW));
                row.removeFromLeft(gap);
            }
            muteBtn->setBounds(row.removeFromLeft(btnW));
            row.removeFromLeft(gap);
            soloBtn->setBounds(row);
        }
    }

    masterBtn.setBounds(masterStrip ? layout.rimsRect : juce::Rectangle<int>());
    liveSwitch->setBounds(isPlayerStrip() ? layout.inputRect : juce::Rectangle<int>());
    panSlider.setBounds(layout.panSliderRect);
    volumeSlider.setBounds(layout.faderRect);

    // The meter wells are children now; a tick repaints them alone (plan 22 item E-04).
    if (meterWellChild != nullptr) {
        meterWellChild->setBounds(layout.stereoMeterRect);
        meterWellChild->setVisible(!layout.stereoMeterRect.isEmpty());
    }
    if (grBarChild != nullptr) {
        grBarChild->setBounds(layout.grBarRect);
        grBarChild->setVisible(!layout.grBarRect.isEmpty());
    }

    if (nameFocusStop != nullptr) {
        nameFocusStop->setBounds(getNameEditorBounds());
        nameFocusStop->setVisible(!masterStrip);
    }
    for (std::size_t i = 0; i < fxFocusStops.size(); ++i) {
        auto& stop = fxFocusStops[i];
        if (stop == nullptr)
            continue;
        const bool shown = static_cast<int>(i) < layout.visibleFxSlots && !layout.fxRects[i].isEmpty();
        stop->setVisible(shown);
        if (shown)
            stop->setBounds(layout.fxRects[i]);
    }
}

ChannelStripComponent::HoverZone ChannelStripComponent::hitTestZone(juce::Point<int> pos) const noexcept
{
    if (layout.eqRect.contains(pos))
        return HoverZone::eqThumb;
    if (!layout.inputFormatRect.isEmpty() && layout.inputFormatRect.contains(pos))
        return HoverZone::inputFormat;
    if (layout.inputRect.contains(pos))
        return HoverZone::inputSlot;

    for (int i = 0; i < layout.visibleFxSlots; ++i) {
        if (layout.fxRects[static_cast<std::size_t>(i)].contains(pos))
            return static_cast<HoverZone>(static_cast<int>(HoverZone::fxSlot0) + i);
    }

    if (layout.showSeparateAddFx && layout.addFxRect.contains(pos))
        return HoverZone::addFx;
    if (const int row = sendRowAt(pos); row >= 0) {
        const auto& send = layout.sends[static_cast<std::size_t>(row)];
        if (isSendSummary(row))
            return HoverZone::sendSlot;
        if (send.prePost.contains(pos))
            return HoverZone::sendPrePost;
        return send.ringHit.contains(pos) && findSend(row) != nullptr ? HoverZone::sendRing : HoverZone::sendSlot;
    }
    if (!masterStrip && !layout.keyRect.isEmpty() && layout.keyRect.contains(pos))
        return HoverZone::sidechainSlot;
    if (layout.showOutputSlot && layout.outputRect.contains(pos))
        return HoverZone::outputSlot;
    if (layout.stereoMeterRect.contains(pos))
        return HoverZone::meterWell;

    return HoverZone::none;
}

ChannelStripComponent::FxSubZone ChannelStripComponent::hitTestFxSubZone(
    const juce::Rectangle<int>& slotRect, juce::Point<int> pos) const noexcept
{
    if (!slotRect.contains(pos))
        return FxSubZone::none;

    const auto powerHit = fxPowerHitRect(slotRect);
    const auto chevronHit = fxChevronHitRect(slotRect);

    if (slotRect.getWidth() >= powerHit.getWidth() + chevronHit.getWidth() + px(norma::core::space::s24)) {
        if (powerHit.contains(pos))
            return FxSubZone::power;
        if (chevronHit.contains(pos))
            return FxSubZone::menu;
    }
    return FxSubZone::label;
}

juce::Rectangle<int> ChannelStripComponent::getFxPowerHitBoundsForTest(int slotIdx) const
{
    return fxPowerHitRect(layout.fxRects[static_cast<std::size_t>(slotIdx)]);
}

juce::Rectangle<int> ChannelStripComponent::getFxChevronHitBoundsForTest(int slotIdx) const
{
    return fxChevronHitRect(layout.fxRects[static_cast<std::size_t>(slotIdx)]);
}

void ChannelStripComponent::activateFxSlotFromKeyboard(int slotIdx)
{
    const auto fx = collectInsertEffects();

    // Compact single-slot mode: one effect is the slot, several effects open the add menu.
    if (!layout.showSeparateAddFx && slotIdx == 0) {
        if (fx.size() == 1)
            showFxContextMenu(*fx[0]);
        else
            showAddFxMenu();
        return;
    }

    if (slotIdx < static_cast<int>(fx.size()))
        showFxContextMenu(*fx[static_cast<std::size_t>(slotIdx)]);
    else
        showAddFxMenu();
}

void ChannelStripComponent::updateHoverZone(juce::Point<int> pos)
{
    const auto nextZone = hitTestZone(pos);
    const int nextSend = sendRowAt(pos);
    FxSubZone nextSub = FxSubZone::none;

    if (nextZone >= HoverZone::fxSlot0 && nextZone <= HoverZone::fxSlot3) {
        const int slotIdx = static_cast<int>(nextZone) - static_cast<int>(HoverZone::fxSlot0);
        const auto& fx = insertEffects();
        const bool isPopulatedSingle = (layout.showSeparateAddFx && slotIdx < static_cast<int>(fx.size()))
                                       || (!layout.showSeparateAddFx && slotIdx == 0 && fx.size() == 1);
        if (isPopulatedSingle)
            nextSub = hitTestFxSubZone(layout.fxRects[static_cast<std::size_t>(slotIdx)], pos);
    }

    if (nextZone != hoverZone || nextSub != hoveredFxSubZone || nextSend != hoverSend) {
        const auto oldZone = hoverZone;
        const int oldSend = std::exchange(hoverSend, nextSend);
        hoverZone = nextZone;
        hoveredFxSubZone = nextSub;

        if (hoverZone == HoverZone::sendRing) {
            setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        } else {
            const bool isClickable = (hoverZone != HoverZone::none)
                                     && !(hoverZone == HoverZone::meterWell && !clipLatched)
                                     && !(masterStrip && (hoverZone == HoverZone::inputSlot
                                                          || hoverZone == HoverZone::sendSlot
                                                          || hoverZone == HoverZone::sendRing
                                                          || hoverZone == HoverZone::outputSlot));
            setMouseCursor(isClickable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        }

        // Only the zones whose pixels belong to the old and new hover state are dirty.
        repaintHoverZones(oldZone, oldSend, nextZone, nextSend);
        // The meter well's border follows the hover state, so its child repaints too.
        if (meterWellChild != nullptr
            && (oldZone == HoverZone::meterWell || nextZone == HoverZone::meterWell))
            meterWellChild->repaint();
    }
}

void ChannelStripComponent::paint(juce::Graphics& g)
{
    KANTUS_ZONE("Channel strip paint");
    auto& perf = perf_ui::channelStripCounters();
    if (perf.enabled)
        ++perf.paintCalls;

    auto& paintCounters = paintCountersForTest();
    ++paintCounters.paints;

    // The labels and insert list are reused across paints and rebuilt only after a model
    // change (P4 findings U3-25 and U4-05). The insert list is fetched first: a list change
    // invalidates the labels, and the labels' own validation cannot reallocate it.
    const auto& fxPlugins = insertEffects();
    const auto& stripLabels = labels();

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto card = getLocalBounds().toFloat();

    // Card background, one step up when selected so the raised slots still show on it. The thin
    // neutral line marks the selection; the ring is reserved for keyboard focus (UX-12).
    g.setColour(NormaLookAndFeel::colour(selected ? t.surface_overlay : t.surface_chrome));
    g.fillRoundedRectangle(card, norma::core::radius::md);

    const bool focusWithin = hasKeyboardFocus(true);
    g.setColour(NormaLookAndFeel::colour(focusWithin ? t.line_ring : (selected ? t.line_edge : t.line_divider)));
    g.drawRoundedRectangle(card.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md,
                           focusWithin ? norma::core::focus::width : norma::core::border::width);

    // Track classification stripe along top edge (or the track's own colour)
    auto* track = audioTrack.get();
    const TrackKind kind = (masterStrip || folderTrack.get() != nullptr)
                               ? TrackKind::master
                               : (track != nullptr ? classifyTrack(*track) : TrackKind::audio);
    const std::uint32_t stripeColor = stripeColour();

    const float stripeInset = norma::core::space::s4;
    const float stripeH = norma::core::space::s4;
    g.setColour(NormaLookAndFeel::colour(stripeColor));
    g.fillRoundedRectangle(card.getX() + stripeInset,
                           card.getY() + norma::core::border::width,
                           std::max(0.0f, card.getWidth() - stripeInset * 2.0f),
                           stripeH,
                           norma::core::radius::xs);

    // Strip title, cut in the middle so both ends of a long name stay readable
    auto titleTextRect = layout.titleRect;
    if (!layout.automationPillRect.isEmpty())
        titleTextRect.setRight(layout.automationPillRect.getX());
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, stripLabels.title, titleTextRect, juce::Justification::centred, true);

    // Track automation mode as a small pill; nothing is drawn when the mode is Off
    const auto& automationText = stripLabels.automation;
    if (automationText.isNotEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(layout.automationPillRect.toFloat(), norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(automationText, layout.automationPillRect, juce::Justification::centred, 1);
    }

    // Subtle section rhythm hairlines
    auto drawSectionDivider = [&](int yPos) {
        if (yPos > 0) {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(layout.titleRect.getX(),
                       yPos,
                       layout.titleRect.getWidth(),
                       px(norma::core::border::width));
        }
    };
    drawSectionDivider(layout.eqToInputDividerY);
    drawSectionDivider(layout.inputToFxDividerY);
    drawSectionDivider(layout.fxToSendDividerY);
    drawSectionDivider(layout.routingToControlsDividerY);

    // Inline Channel EQ Thumbnail
    {
        const auto eqF = layout.eqRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(eqF, norma::core::radius::xs);

        if (hoverZone == HoverZone::eqThumb) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(eqF, norma::core::radius::xs);
        }

        g.setColour(NormaLookAndFeel::colour(hoverZone == HoverZone::eqThumb ? t.line_edge : t.line_divider));
        g.drawRoundedRectangle(eqF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        // 0 dB center hairline
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(eqF.getX() + norma::core::space::s2,
                   eqF.getCentreY(),
                   std::max(0.0f, eqF.getWidth() - norma::core::space::s4),
                   norma::core::border::width);

        if (auto* eq = findChannelEq()) {
            const bool eqActive = eq->isEnabled();
            const auto signature = eqThumbnailSignature(*eq);

            // The curve depends only on the band values, the plugin's enabled state and the
            // thumbnail rectangle, so an unchanged EQ repaints without any frequency maths
            // (plan 22 item E-04).
            if (!eqThumbnailCache.valid
                || eqThumbnailCache.signature != signature
                || eqThumbnailCache.rect != layout.eqRect
                || eqThumbnailCache.active != eqActive) {
                buildEqThumbnailPaths(*eq, eqActive);
                eqThumbnailCache.signature = signature;
                eqThumbnailCache.rect = layout.eqRect;
                eqThumbnailCache.active = eqActive;
                eqThumbnailCache.valid = true;

                auto& eqPerf = perf_ui::channelStripCounters();
                if (eqPerf.enabled)
                    ++eqPerf.eqPathBuilds;
            }

            g.setColour(NormaLookAndFeel::colour(eqActive ? t.accent_fill : t.text_disabled).withAlpha(0.24f));
            g.fillPath(eqThumbnailCache.fill);
            g.setColour(NormaLookAndFeel::colour(eqActive ? t.accent_text : t.text_disabled));
            g.strokePath(eqThumbnailCache.curve, juce::PathStrokeType(norma::core::focus::width));

            if (!eqActive) {
                g.setColour(NormaLookAndFeel::colour(t.text_secondary));
                g.setFont(laf.makeFont(norma::core::text::label));
                g.drawFittedText("EQ is off", layout.eqRect, juce::Justification::centred, 1);
            }
        } else {
            g.setColour(NormaLookAndFeel::colour(hoverZone == HoverZone::eqThumb ? t.accent_text : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(hoverZone == HoverZone::eqThumb ? "+ EQ" : "EQ",
                             layout.eqRect, juce::Justification::centred, 1);
        }
    }

    // One slot style for Input, insert, send and output: a flat raised capsule with the
    // name centred. The ring belongs to keyboard focus alone.
    auto paintSlot = [&](juce::Rectangle<int> rect,
                         const juce::String& text,
                         bool active,
                         bool hovered,
                         bool hasStatusDot,
                         std::uint32_t dotColor,
                         bool bypassed,
                         bool focused) {
        if (rect.isEmpty())
            return;
        const auto rf = rect.toFloat();

        // Empty slots read as recessed wells; populated slots keep the raised capsule and the
        // semantic accent fills, so an active chain stands out at a glance.
        g.setColour(NormaLookAndFeel::colour(active ? t.surface_raised : d.slot_empty));
        g.fillRoundedRectangle(rf, norma::core::radius::xs);

        if (hovered) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(rf, norma::core::radius::xs);
        }

        // A filled slot shows by its fill; an empty one keeps the quiet outline.
        g.setColour(NormaLookAndFeel::colour(focused ? t.line_ring
                                                     : (hovered ? t.line_edge
                                                                : (active ? t.line_divider : d.slot_border))));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs,
                               focused ? norma::core::focus::width : norma::core::border::width);

        auto textRect = rect.reduced(px(norma::core::space::s4), 0);
        if (hasStatusDot) {
            const float dotSz = norma::core::space::s6;
            const auto dotRect = juce::Rectangle<float>(
                static_cast<float>(textRect.getX()),
                rf.getCentreY() - dotSz * 0.5f,
                dotSz,
                dotSz);
            if (bypassed) {
                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                g.drawEllipse(dotRect, norma::core::border::width);
            } else {
                g.setColour(NormaLookAndFeel::colour(dotColor));
                g.fillEllipse(dotRect);
            }
            textRect.removeFromLeft(px(norma::core::space::s8));
        }

        const std::uint32_t fgToken = bypassed
                                          ? t.text_tertiary
                                          : (active ? t.text_primary : t.text_tertiary);
        g.setColour(NormaLookAndFeel::colour(fgToken));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, text, textRect, juce::Justification::centred, true);
    };

    // Logic-style populated FX pill with 3-zone hover (Power | Name | Chevron)
    auto paintFxPill = [&](juce::Rectangle<int> rect, te::Plugin& plugin,
                           const juce::String& displayName, int slotIdx,
                           bool isHovered, bool focused) {
        if (rect.isEmpty())
            return;
        const bool bypassed = !plugin.isEnabled();
        const auto rf = rect.toFloat();

        // Flat raised capsule, like every other slot; a bypassed insert keeps its name quiet.
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(rf, norma::core::radius::xs);

        if (isHovered) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(rf, norma::core::radius::xs);
        }

        g.setColour(NormaLookAndFeel::colour(focused ? t.line_ring
                                                     : (isHovered ? t.line_edge : t.line_divider)));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs,
                               focused ? norma::core::focus::width : norma::core::border::width);

        auto textRect = rect.reduced(px(norma::core::space::s4), 0);

        // Left sub-zone: status dot at rest, crisp IEC power toggle button on hover
        if (isHovered) {
            const int powerZoneW = px(norma::core::space::s20);
            const auto powerBox = rect.withWidth(powerZoneW);
            const bool powerHot = (hoveredFxSubZone == FxSubZone::power);
            if (powerHot) {
                g.setColour(NormaLookAndFeel::colour(t.state_selected));
                g.fillRoundedRectangle(powerBox.toFloat().reduced(norma::core::space::s2), norma::core::radius::xs);
            }
            const float iconSz = norma::core::space::s12;
            const auto iconBounds = powerBox.toFloat().withSizeKeepingCentre(iconSz, iconSz);
            // The icon path depends only on the slot rectangle, so resized() built it once
            // (P4 finding U3-23).
            if (fxPowerIconPaths[static_cast<std::size_t>(slotIdx)].isEmpty())
            {
                fxPowerIconPaths[static_cast<std::size_t>(slotIdx)]
                    = makeKantusIconPath(KantusIcon::power, iconBounds);
                ++paintCountersForTest().iconPathBuilds;
            }
            const auto& powerPath = fxPowerIconPaths[static_cast<std::size_t>(slotIdx)];
            const std::uint32_t powerCol = powerHot
                                               ? t.text_primary
                                               : (bypassed ? t.text_tertiary : d.meterSafe);
            g.setColour(NormaLookAndFeel::colour(powerCol));
            g.strokePath(powerPath, juce::PathStrokeType(norma::core::border::width,
                                                         juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
            textRect.setLeft(powerBox.getRight());
        } else {
            const float dotSz = norma::core::space::s6;
            const auto dotRect = juce::Rectangle<float>(
                static_cast<float>(textRect.getX()),
                rf.getCentreY() - dotSz * 0.5f,
                dotSz,
                dotSz);
            if (bypassed) {
                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                g.drawEllipse(dotRect, norma::core::border::width);
            } else {
                // Magenta where the AI plays, cyan for the effects the user added.
                const bool isPlayer = dynamic_cast<const komites::KomitesPlayerPlugin*>(&plugin) != nullptr;
                g.setColour(NormaLookAndFeel::colour(isPlayer ? d.track_player : d.track_audio));
                g.fillEllipse(dotRect);
            }
            textRect.removeFromLeft(px(norma::core::space::s8));
        }

        // Right sub-zone on hover: chevron context menu button
        if (isHovered) {
            const int chevZoneW = px(norma::core::space::s16);
            const auto chevBox = rect.withLeft(rect.getRight() - chevZoneW);
            const bool chevHot = (hoveredFxSubZone == FxSubZone::menu);
            if (chevHot) {
                g.setColour(NormaLookAndFeel::colour(t.state_selected));
                g.fillRoundedRectangle(chevBox.toFloat().reduced(norma::core::space::s2), norma::core::radius::xs);
            }
            const float chevSz = norma::core::space::s8;
            const auto chevBounds = chevBox.toFloat().withSizeKeepingCentre(chevSz, chevSz);
            if (fxChevronIconPaths[static_cast<std::size_t>(slotIdx)].isEmpty())
            {
                fxChevronIconPaths[static_cast<std::size_t>(slotIdx)]
                    = makeKantusIconPath(KantusIcon::chevronDown, chevBounds);
                ++paintCountersForTest().iconPathBuilds;
            }
            const auto& chevPath = fxChevronIconPaths[static_cast<std::size_t>(slotIdx)];
            g.setColour(NormaLookAndFeel::colour(chevHot ? t.text_primary : t.text_secondary));
            g.strokePath(chevPath, juce::PathStrokeType(norma::core::border::width,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
            textRect.setRight(chevBox.getX());
        }

        // Center sub-zone: plugin name
        g.setColour(NormaLookAndFeel::colour(bypassed ? t.text_tertiary : t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, displayName, textRect, juce::Justification::centredLeft, true);
    };

    // Input / Instrument slot
    const bool hasInst = stripLabels.hasInstrument;
    if (!masterStrip) {
        if (!layout.inputFormatRect.isEmpty() && kind == TrackKind::audio && audioTrack != nullptr) {
            const auto inputIntent = projectController.getTrackInput(*audioTrack);
            const bool hasInput = !inputIntent.isNone();
            const bool isStereo = hasInput && inputIntent.stereo;
            const bool isHovered = (hoverZone == HoverZone::inputFormat);
            const auto fmtF = layout.inputFormatRect.toFloat();

            g.setColour(NormaLookAndFeel::colour(t.surface_raised));
            g.fillRoundedRectangle(fmtF, norma::core::radius::xs);
            if (isHovered) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(fmtF, norma::core::radius::xs);
            }
            g.setColour(NormaLookAndFeel::colour(isHovered ? t.line_edge : t.line_divider));
            g.drawRoundedRectangle(fmtF.reduced(norma::core::border::width * 0.5f),
                                   norma::core::radius::xs, norma::core::border::width);

            g.setColour(NormaLookAndFeel::colour(hasInput ? t.text_primary : t.text_disabled));
            const float ringD = norma::core::space::s8;
            const float ringStroke = norma::core::border::width * 1.4f;
            const float cy = fmtF.getCentreY();
            if (isStereo) {
                const float offset = norma::core::space::s4 * 0.65f;
                g.drawEllipse(fmtF.getCentreX() - offset - ringD * 0.5f, cy - ringD * 0.5f,
                              ringD, ringD, ringStroke);
                g.drawEllipse(fmtF.getCentreX() + offset - ringD * 0.5f, cy - ringD * 0.5f,
                              ringD, ringD, ringStroke);
            } else {
                g.drawEllipse(fmtF.getCentreX() - ringD * 0.5f, cy - ringD * 0.5f,
                              ringD, ringD, ringStroke);
            }
        }

        if (!isPlayerStrip())
            paintSlot(layout.inputRect,
                  stripLabels.inputOrInstrument,
                  hasInst || (kind == TrackKind::bus),
                  hoverZone == HoverZone::inputSlot,
                  kind == TrackKind::midi,
                  hasInst ? d.track_midi : t.text_disabled,
                  kind == TrackKind::midi && !hasInst,
                  false);
    }

    // Interactive FX Insert slots (the validated cached list from the top of paint)
    auto slotHasFocus = [this](int slotIdx) {
        return slotIdx >= 0 && slotIdx < static_cast<int>(fxFocusStops.size())
               && fxFocusStops[static_cast<std::size_t>(slotIdx)] != nullptr
               && fxFocusStops[static_cast<std::size_t>(slotIdx)]->hasKeyboardFocus(true);
    };

    for (int i = 0; i < layout.visibleFxSlots; ++i) {
        const auto zone = static_cast<HoverZone>(static_cast<int>(HoverZone::fxSlot0) + i);
        const bool isHovered = (hoverZone == zone);
        const bool focused = slotHasFocus(i);
        const auto& rect = layout.fxRects[static_cast<std::size_t>(i)];

        if (!layout.showSeparateAddFx && i == 0) {
            // Compact mode: single FX summary / empty slot
            if (fxPlugins.empty()) {
                paintSlot(rect, "+", false, isHovered, false, 0, false, focused);
            } else if (fxPlugins.size() == 1) {
                paintFxPill(rect, *fxPlugins[0], insertEffectsCache.names[0], 0, isHovered, focused);
            } else {
                const auto rf = rect.toFloat();
                g.setColour(NormaLookAndFeel::colour(t.surface_raised));
                g.fillRoundedRectangle(rf, norma::core::radius::xs);
                if (isHovered) {
                    g.setColour(NormaLookAndFeel::colour(t.state_hover));
                    g.fillRoundedRectangle(rf, norma::core::radius::xs);
                }
                g.setColour(NormaLookAndFeel::colour(focused ? t.line_ring
                                                             : (isHovered ? t.line_edge : t.line_divider)));
                g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                                       norma::core::radius::xs,
                                       focused ? norma::core::focus::width : norma::core::border::width);
                g.setColour(NormaLookAndFeel::colour(t.text_primary));
                g.setFont(laf.makeFont(norma::core::text::label));
                text_fit::drawSingleLine(g, stripLabels.fxSummary,
                                         rect.reduced(px(norma::core::space::s4), 0),
                                         juce::Justification::centred, true);
            }
            continue;
        }

        if (i < static_cast<int>(fxPlugins.size())) {
            paintFxPill(rect, *fxPlugins[static_cast<std::size_t>(i)],
                        insertEffectsCache.names[static_cast<std::size_t>(i)],
                        i, isHovered, focused);
        } else {
            // Exactly one empty slot follows the last insert.
            paintSlot(rect, "+", false, isHovered, false, 0, false, focused);
        }
    }

    if (layout.showSeparateAddFx && ! layout.addFxRect.isEmpty()) {
        // Inserts that do not fit collapse into one faint "N more" slot; with none hidden it adds one.
        paintSlot(layout.addFxRect,
                  stripLabels.extraFxSummary,
                  false,
                  hoverZone == HoverZone::addFx,
                  false,
                  0,
                  false,
                  false);
    }

    // Sends
    for (int row = 0; ! masterStrip && row < layout.visibleSends; ++row) {
        const auto& rects = layout.sends[static_cast<std::size_t>(row)];
        const bool summary = isSendSummary(row);
        auto* send = findSend(row);
        const bool hasSend = (send != nullptr);
        const bool dragged = draggingSendLevel && row == draggedSend;
        const bool hovered = row == hoverSend;
        const bool sendHovered = hovered && (hoverZone == HoverZone::sendSlot || hoverZone == HoverZone::sendRing);
        const bool ringHovered = (hovered && hoverZone == HoverZone::sendRing) || dragged;

        const auto slot = summary ? rects.rect.getUnion(rects.prePost) : rects.rect;
        const auto sendF = slot.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(sendF, norma::core::radius::xs);
        if (sendHovered) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(sendF, norma::core::radius::xs);
        }

        g.setColour(NormaLookAndFeel::colour(sendHovered ? t.line_edge : t.line_divider));
        g.drawRoundedRectangle(sendF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        auto sendTextRect = slot.reduced(px(norma::core::space::s4), 0);

        // Visible circular Send Level Ring (daw.send) on right side of active send slot
        if (hasSend && ! summary && send->gain != nullptr && !rects.ring.isEmpty()) {
            sendTextRect.setRight(rects.ring.getX() - px(norma::core::space::s2));

            // The drag preview is authoritative while the gesture runs; the model catches up
            // at most 15 times a second and once on mouse-up (P4 finding U3-05).
            const float normLevel = std::clamp(dragged ? sendDragPreviewPos : send->gain->getCurrentValue(), 0.0f, 1.0f);
            const auto ringF = rects.ring.toFloat().reduced(norma::core::space::s2);
            const float cx = ringF.getCentreX();
            const float cy = ringF.getCentreY();
            const float rad = std::max(norma::core::space::s4, ringF.getWidth() * 0.5f);

            const float startAngle = juce::MathConstants<float>::pi * 1.25f;
            const float endAngle = juce::MathConstants<float>::pi * 2.75f;
            const float valueAngle = startAngle + normLevel * (endAngle - startAngle);

            // Recessed dial well
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillEllipse(ringF);

            // Background arc track: built once for this ring rectangle (P4 finding U3-23).
            const auto& arc = sendRingBackgroundArcs[static_cast<std::size_t>(row)];
            if (arc.rect != rects.ring)
                rebuildPaintPaths();

            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.strokePath(arc.path, juce::PathStrokeType(norma::core::focus::width,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));

            // Active sweep arc: the path is reused, only its sweep changes.
            if (normLevel > 0.01f) {
                sendRingValueArc.clear();
                sendRingValueArc.addCentredArc(cx, cy, rad, rad, 0.0f, startAngle, valueAngle, true);
                g.setColour(NormaLookAndFeel::colour(send->isMute() ? t.text_disabled : d.send));
                g.strokePath(sendRingValueArc, juce::PathStrokeType(norma::core::focus::width,
                                                                    juce::PathStrokeType::curved,
                                                                    juce::PathStrokeType::rounded));
            }

            // Crisp pointer needle from center toward rim
            const float needleLen = std::max(norma::core::space::s2, rad - norma::core::space::s2);
            const float nx = cx + std::sin(valueAngle) * needleLen;
            const float ny = cy - std::cos(valueAngle) * needleLen;
            g.setColour(NormaLookAndFeel::colour(ringHovered ? t.text_primary
                                                             : (send->isMute() ? t.text_disabled : t.text_secondary)));
            g.drawLine(cx, cy, nx, ny, norma::core::border::width);
        }

        g.setColour(NormaLookAndFeel::colour(hasSend ? (send->isMute() && ! summary ? t.text_disabled : t.text_primary) : t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, sendReadout(row), sendTextRect, juce::Justification::centred, true);

        // Pre / Post toggle button
        if (! summary && !rects.prePost.isEmpty()) {
            const bool isPre = hasSend && isAuxSendPreFader(*send);
            const bool ppHovered = hasSend && hovered && (hoverZone == HoverZone::sendPrePost);
            const auto ppF = rects.prePost.toFloat();

            g.setColour(NormaLookAndFeel::colour(hasSend ? (isPre ? d.track_bus : t.surface_raised) : t.surface_sunken));
            g.fillRoundedRectangle(ppF, norma::core::radius::xs);
            if (ppHovered) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(ppF, norma::core::radius::xs);
            }
            g.setColour(NormaLookAndFeel::colour(ppHovered ? t.line_edge : t.line_divider));
            g.drawRoundedRectangle(ppF.reduced(norma::core::border::width * 0.5f),
                                   norma::core::radius::xs, norma::core::border::width);

            g.setColour(NormaLookAndFeel::colour(hasSend ? (isPre ? t.accent_onFill : t.text_secondary) : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(isPre ? "Pre" : "Post", rects.prePost, juce::Justification::centred, 1);
        }
    }

    // Sidechain key slot (plan 22 G-05)
    if (!layout.keyRect.isEmpty()) {
        const bool keyHovered = (hoverZone == HoverZone::sidechainSlot);
        const auto keyF = layout.keyRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(keyF, norma::core::radius::xs);
        if (keyHovered) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(keyF, norma::core::radius::xs);
        }
        g.setColour(NormaLookAndFeel::colour(keyHovered ? t.line_edge : t.line_divider));
        g.drawRoundedRectangle(keyF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        const bool keyed = stripLabels.sidechainKeyed;
        g.setColour(NormaLookAndFeel::colour(keyed ? t.text_primary : t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, stripLabels.sidechain,
                                 layout.keyRect.reduced(px(norma::core::space::s4), 0),
                                 juce::Justification::centred, true);
    }

    // Output routing slot
    if (layout.showOutputSlot)
        paintSlot(layout.outputRect,
                  stripLabels.output,
                  true,
                  hoverZone == HoverZone::outputSlot,
                  false,
                  0,
                  false,
                  false);

    // Pan tabular readout beside rotary knob
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawFittedText(panReadoutText(),
                     layout.panReadoutRect, juce::Justification::centredLeft, 1);

    // Fader dB scale: ticks and tabular labels (+6, 0, -6, -12, -24, -48).
    if (!layout.dbScaleRect.isEmpty() && !layout.faderRect.isEmpty()) {
        static constexpr std::array<float, 6> kScaleDbMarks { 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
        static const std::array<juce::String, 6> kScaleLabels { "+6", "0", "-6", "-12", "-24", "-48" };
        const float scaleX = static_cast<float>(layout.dbScaleRect.getX());
        const float scaleW = static_cast<float>(layout.dbScaleRect.getWidth());
        const float tickW = norma::core::space::s4;
        const float tickX = scaleX + scaleW - tickW;
        const int labelH = px(norma::core::font::lineHeight::xs);
        float lastLabelY = -1000.0f;

        for (std::size_t markIndex = 0; markIndex < kScaleDbMarks.size(); ++markIndex) {
            const float db = kScaleDbMarks[markIndex];
            const float faderPos = std::clamp(te::decibelsToVolumeFaderPosition(db), 0.0f, 1.0f);
            const float tickY = static_cast<float>(layout.faderRect.getY())
                                + volumeSlider.getPositionOfValue(static_cast<double>(faderPos));
            const bool isUnity = (std::abs(db) < 0.05f);

            g.setColour(NormaLookAndFeel::colour(isUnity ? t.line_edge : t.line_divider));
            g.fillRect(tickX,
                       tickY - norma::core::border::width * 0.5f,
                       tickW,
                       norma::core::border::width);

            if (std::abs(tickY - lastLabelY) < static_cast<float>(labelH + px(norma::core::space::s2)))
                continue;

            // The scale column reserves 28 px, so the whole label fits without truncation.
            const int labelW = std::max(px(norma::core::space::s12),
                                        static_cast<int>(tickX - scaleX - norma::core::space::s2));
            const int labelRight = static_cast<int>(tickX) - px(norma::core::space::s2);
            const auto labelRect = juce::Rectangle<int>(std::max(px(scaleX), labelRight - labelW),
                                                        px(tickY) - labelH / 2,
                                                        labelW,
                                                        labelH);
            g.setColour(NormaLookAndFeel::colour(isUnity ? t.text_secondary : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label, true));
            g.drawFittedText(kScaleLabels[markIndex], labelRect, juce::Justification::centredRight, 1);
            lastLabelY = tickY;
        }
    }

    // The two meter wells paint as child components, so a meter tick repaints only them
    // (plan 22 item E-04). With no child (a zero-size layout) they are drawn here.
    if (meterWellChild == nullptr || !meterWellChild->isVisible())
        paintStereoMeter(g);
    if (grBarChild == nullptr || !grBarChild->isVisible())
        paintGainReductionBar(g);
    // Bottom tabular dB readout
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawFittedText(faderReadoutText(),
                     layout.dbRect, juce::Justification::centred, 1);
}

void ChannelStripComponent::setMeterChildrenVisibleForTest(bool visible)
{
    if (meterWellChild != nullptr)
        meterWellChild->setVisible(visible);
    if (grBarChild != nullptr)
        grBarChild->setVisible(visible);
}

void ChannelStripComponent::paintStereoMeter(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    // Stereo Peak Meter Well (Click-to-reset CLIP cap + segmented bands + decaying peak-hold ticks)
    if (!layout.stereoMeterRect.isEmpty()) {
        const auto wellF = layout.stereoMeterRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(wellF, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(hoverZone == HoverZone::meterWell && clipLatched ? d.meterClip : t.line_divider));
        g.drawRoundedRectangle(wellF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        // Unlit LED segments give the silent well a visible scale.
        {
            const float segPitch = norma::core::space::s8;
            const auto barArea = layout.stereoMeterRect.withTop(layout.clipCapRect.getBottom()).toFloat().reduced(norma::core::space::s2);
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            for (float sy = barArea.getBottom() - segPitch; sy > barArea.getY(); sy -= segPitch)
                g.fillRect(barArea.getX(), sy, barArea.getWidth(), norma::core::border::width);
        }

        // Top CLIP latch cap
        const auto clipF = layout.clipCapRect.toFloat().reduced(norma::core::space::s2, norma::core::border::width);
        if (!clipF.isEmpty()) {
            g.setColour(NormaLookAndFeel::colour(clipLatched ? d.meterClip : t.surface_chrome));
            g.fillRect(clipF);
        }

        const auto barRegion = layout.stereoMeterRect.withTop(layout.clipCapRect.getBottom())
                                                     .toFloat()
                                                     .reduced(norma::core::space::s2);
        if (barRegion.getHeight() > norma::core::space::s4) {
            const float chGap = norma::core::border::width;
            const float chW = std::max(norma::core::border::width, (barRegion.getWidth() - chGap) * 0.5f);

            // The meter reads against the fader's own scale beside it, so a peak of -6 dB stands
            // at the -6 mark. The fader's scale ends above the well's floor: the last stretch is even.
            const float bottomY = barRegion.getBottom();
            const auto markHeight = [&](float db) {
                const float faderPos = std::clamp(te::decibelsToVolumeFaderPosition(db), 0.0f, 1.0f);
                return bottomY - static_cast<float>(layout.faderRect.getY())
                       - volumeSlider.getPositionOfValue(static_cast<double>(faderPos));
            };
            const auto heightOf = [&](float level) {
                const float db = kMeterFloorDb + std::clamp(level, 0.0f, 1.0f) * kMeterSpanDb;
                constexpr float kLowestMarkDb = -48.0f;
                const float height = db >= kLowestMarkDb
                                         ? markHeight(db)
                                         : markHeight(kLowestMarkDb) * (db - kMeterFloorDb) / (kLowestMarkDb - kMeterFloorDb);
                return std::clamp(height, 0.0f, barRegion.getHeight());
            };
            const float warnHeight = heightOf(kMeterWarnThreshold);
            const float clipHeight = heightOf(kMeterClipThreshold);

            auto paintSegmentedChannel = [&](float x, float level, float hold, float width) {
                const float clamped = std::clamp(level, 0.0f, 1.0f);
                const float litHeight = heightOf(clamped);

                if (clamped > 0.004f) {
                    // Band 1: Safe green (0.0 .. -12 dB)
                    const float safeHeight = std::min(litHeight, warnHeight);
                    g.setColour(NormaLookAndFeel::colour(d.meterSafe));
                    g.fillRect(x, bottomY - safeHeight, width, safeHeight);

                    // Band 2: Warn yellow (-12 dB .. -3 dB)
                    if (clamped > kMeterWarnThreshold) {
                        const float y0 = bottomY - std::min(litHeight, clipHeight);
                        const float y1 = bottomY - warnHeight;
                        g.setColour(NormaLookAndFeel::colour(d.meterWarn));
                        g.fillRect(x, y0, width, std::max(norma::core::border::width, y1 - y0));
                    }

                    // Band 3: Clip red (> -3 dB)
                    if (clamped > kMeterClipThreshold) {
                        const float y0 = bottomY - litHeight;
                        const float y1 = bottomY - clipHeight;
                        g.setColour(NormaLookAndFeel::colour(d.meterClip));
                        g.fillRect(x, y0, width, std::max(norma::core::border::width, y1 - y0));
                    }

                    // Subtle LED segment dividers across lit region
                    const float segPitch = norma::core::space::s4;
                    g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(0.55f));
                    for (float sy = bottomY - segPitch; sy > bottomY - litHeight; sy -= segPitch) {
                        g.fillRect(x, sy, width, norma::core::border::width);
                    }
                }

                // Decaying peak-hold tick (daw.meterPeak)
                const float clampedHold = std::clamp(hold, 0.0f, 1.0f);
                if (clampedHold > 0.01f) {
                    const float holdY = std::clamp(bottomY - heightOf(clampedHold),
                                                   barRegion.getY(),
                                                   bottomY - norma::core::space::s2);
                    g.setColour(NormaLookAndFeel::colour(d.meterPeak));
                    g.fillRect(x, holdY, width, norma::core::space::s2);
                }
            };

            if (inputMeterActive && !inputMeterStereo) {
                paintSegmentedChannel(barRegion.getX(), meterPeakL, peakHoldL, barRegion.getWidth());
            } else {
                paintSegmentedChannel(barRegion.getX(), meterPeakL, peakHoldL, chW);
                paintSegmentedChannel(barRegion.getX() + chW + chGap, meterPeakR, peakHoldR, chW);
            }
        }
    }
}

void ChannelStripComponent::paintGainReductionBar(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    // Slim Gain Reduction Bar (top-down yellow indicator)
    if (!layout.grBarRect.isEmpty()) {
        const auto grF = layout.grBarRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(grF, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(grF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        const float grNorm = std::clamp(meterGainReductionDb / kMaxGrDb, 0.0f, 1.0f);
        if (grNorm > 0.005f) {
            const auto inner = grF.reduced(norma::core::border::width);
            g.setColour(NormaLookAndFeel::colour(meterGainReductionDb > 12.0f ? d.meterClip : d.meterWarn));
            g.fillRect(inner.withHeight(inner.getHeight() * grNorm));
        }
    }
}
std::uint64_t ChannelStripComponent::eqThumbnailSignature(const ChannelEqPlugin& eq)
{
    // FNV-1a over the plugin's band values and its enabled state. The plugin has no public
    // revision counter, so the signature is derived from the values it publishes; the
    // integration request asks for a revision counter on ChannelEqPlugin.
    std::uint64_t hash = 1469598103934665603ull;
    auto mix = [&hash](std::uint32_t bits) {
        hash ^= bits;
        hash *= 1099511628211ull;
    };
    auto mixFloat = [&mix](float value) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        mix(bits);
    };

    mix(eq.isEnabled() ? 1u : 0u);

    for (int i = 0; i < ChannelEqPlugin::numBands; ++i) {
        const auto band = eq.getBand(i);
        mix(band.enabled ? 1u : 0u);
        mix(static_cast<std::uint32_t>(band.type));
        mixFloat(band.freqHz);
        mixFloat(band.gainDb);
        mixFloat(band.q);
    }

    return hash;
}

void ChannelStripComponent::buildEqThumbnailPaths(const ChannelEqPlugin& eq, bool active)
{
    const auto eqF = layout.eqRect.toFloat();
    const int steps = std::max(24, layout.eqRect.getWidth() / 2);
    const float padX = norma::core::space::s4;
    const float plotW = std::max(1.0f, eqF.getWidth() - padX * 2.0f);
    const float plotHalfH = std::max(1.0f, (eqF.getHeight() - norma::core::space::s6) * 0.5f);
    const float midY = eqF.getCentreY();

    juce::Path curve;
    juce::Path fill;

    const int count = steps + 1;
    std::vector<float> freqs(static_cast<std::size_t>(count));
    std::vector<float> mags(static_cast<std::size_t>(count), 0.0f);
    for (int i = 0; i < count; ++i) {
        const float frac = static_cast<float>(i) / static_cast<float>(steps);
        freqs[static_cast<std::size_t>(i)] = kMinEqFreqHz * std::pow(kMaxEqFreqHz / kMinEqFreqHz, frac);
    }
    if (active)
        eq.evaluateMagnitudeDbBatch(freqs.data(), mags.data(), count);

    for (int i = 0; i < count; ++i) {
        const float frac = static_cast<float>(i) / static_cast<float>(steps);
        const float db = active ? std::clamp(mags[static_cast<std::size_t>(i)], -kThumbEqRangeDb, kThumbEqRangeDb) : 0.0f;
        const float x = eqF.getX() + padX + frac * plotW;
        const float y = midY - (db / kThumbEqRangeDb) * plotHalfH;

        if (i == 0) {
            curve.startNewSubPath(x, y);
            fill.startNewSubPath(x, midY);
            fill.lineTo(x, y);
        } else {
            curve.lineTo(x, y);
            fill.lineTo(x, y);
        }
    }

    fill.lineTo(eqF.getRight() - padX, midY);
    fill.closeSubPath();

    eqThumbnailCache.curve = std::move(curve);
    eqThumbnailCache.fill = std::move(fill);
}

void ChannelStripComponent::mouseMove(const juce::MouseEvent& event)
{
    updateHoverZone(event.getPosition());
}

void ChannelStripComponent::mouseExit(const juce::MouseEvent&)
{
    if (inputFormatPressActive) {
        inputFormatTimer.stopTimer();
        inputFormatPressActive = false;
    }
    if (hoverZone != HoverZone::none || hoveredFxSubZone != FxSubZone::none) {
        const auto oldZone = hoverZone;
        hoverZone = HoverZone::none;
        hoveredFxSubZone = FxSubZone::none;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        repaintHoverZones(oldZone, std::exchange(hoverSend, -1), HoverZone::none, -1);
        if (meterWellChild != nullptr && oldZone == HoverZone::meterWell)
            meterWellChild->repaint();
    }
}

void ChannelStripComponent::mouseDown(const juce::MouseEvent& event)
{
    if (!masterStrip) {
        if (auto* track = audioTrack.get(); track != nullptr && onSelectTrack)
            onSelectTrack(track);
    }

    const auto pos = event.getPosition();
    const auto zone = hitTestZone(pos);

    if (layout.automationPillRect.contains(pos) && edit != nullptr && labels().automation.isNotEmpty()) {
        if (auto* track = audioTrack.get())
            showAutomationModeMenu(*edit, *track, localAreaToGlobal(layout.automationPillRect), {});
        return;
    }

    if (zone == HoverZone::meterWell) {
        resetMeterClip();
        return;
    }

    if (zone == HoverZone::eqThumb) {
        handleEqThumbnailClick();
        return;
    }

    if (zone == HoverZone::inputFormat && !masterStrip) {
        if (event.mods.isPopupMenu()) {
            showInputFormatMenu();
        } else {
            inputFormatPressActive = true;
            inputFormatMenuShown = false;
            inputFormatTimer.startTimer(350);
        }
        return;
    }

    if (zone == HoverZone::inputSlot && !masterStrip) {
        showInputOrInstrumentMenu();
        return;
    }

    if (zone == HoverZone::addFx) {
        showAddFxMenu();
        return;
    }

    if (zone >= HoverZone::fxSlot0 && zone <= HoverZone::fxSlot3) {
        const int slotIdx = static_cast<int>(zone) - static_cast<int>(HoverZone::fxSlot0);
        const auto fx = collectInsertEffects();

        // Compact single-slot mode
        if (!layout.showSeparateAddFx && slotIdx == 0) {
            if (fx.size() == 1) {
                auto* plugin = fx[0];
                if (event.mods.isRightButtonDown()) {
                    showFxContextMenu(*plugin);
                    return;
                }
                const auto sub = hitTestFxSubZone(layout.fxRects[0], pos);
                if (sub == FxSubZone::power) {
                    if (edit != nullptr)
                        edit->getUndoManager().beginNewTransaction("Turn Effect On or Off");
                    plugin->setEnabled(!plugin->isEnabled());
                    refreshFromTrack();
                    notifyListChanged();
                } else if (sub == FxSubZone::menu) {
                    showFxContextMenu(*plugin);
                } else if (onOpenPluginEditor) {
                    onOpenPluginEditor(*plugin);
                }
            } else {
                showAddFxMenu();
            }
            return;
        }

        if (slotIdx < static_cast<int>(fx.size())) {
            auto* plugin = fx[static_cast<std::size_t>(slotIdx)];
            if (event.mods.isRightButtonDown()) {
                showFxContextMenu(*plugin);
                return;
            }

            const auto sub = hitTestFxSubZone(layout.fxRects[static_cast<std::size_t>(slotIdx)], pos);
            if (sub == FxSubZone::power) {
                if (edit != nullptr)
                    edit->getUndoManager().beginNewTransaction("Turn Effect On or Off");
                plugin->setEnabled(!plugin->isEnabled());
                refreshFromTrack();
                notifyListChanged();
            } else if (sub == FxSubZone::menu) {
                showFxContextMenu(*plugin);
            } else if (onOpenPluginEditor) {
                onOpenPluginEditor(*plugin);
            }
        } else {
            showAddFxMenu();
        }
        return;
    }

    const int sendRow = sendRowAt(event.getPosition());

    if (zone == HoverZone::sendPrePost) {
        toggleSendPrePost(sendRow);
        return;
    }

    if (zone == HoverZone::sendRing) {
        if (event.mods.isRightButtonDown()) {
            showSendMenu(sendRow);
            return;
        }
        if (auto* send = findSend(sendRow)) {
            draggingSendLevel = true;
            draggedSend = sendRow;
            sendDidDrag = false;
            sendDragStartX = event.x;
            sendDragStartY = event.y;
            sendDragStartPos = (send->gain != nullptr) ? send->gain->getCurrentValue() : 0.75f;
            sendDragPreviewPos = sendDragStartPos;
            lastSendDragWrittenPos = -1.0f;
            lastSendDragWriteMs = juce::Time::getMillisecondCounterHiRes();
            sendPreviewLabelCache.valid = false;
            if (edit != nullptr) {
                edit->getUndoManager().beginNewTransaction("Adjust Send Level");
                ++paintCountersForTest().sendDragUndoSteps;
            }
        }
        return;
    }

    if (zone == HoverZone::sendSlot) {
        showSendMenu(sendRow);
        return;
    }

    if (zone == HoverZone::sidechainSlot && !masterStrip) {
        showSidechainMenu();
        return;
    }

    if (zone == HoverZone::outputSlot && !masterStrip) {
        showOutputRoutingMenu();
        return;
    }
}

void ChannelStripComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (!masterStrip && hitTestZone(event.getPosition()) == HoverZone::sendRing) {
        if (auto* send = findSend(sendRowAt(event.getPosition()))) {
            if (edit != nullptr)
                edit->getUndoManager().beginNewTransaction("Reset Send Level");
            projectController.setAuxSendGainDb(*send, -6.0f);
            repaint(hoverZoneBounds(HoverZone::sendSlot, sendRowAt(event.getPosition())));
            notifyValueChanged();
        }
    }

    if (!masterStrip && getNameEditorBounds().contains(event.getPosition()))
        beginRename();
}

void ChannelStripComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (inputFormatPressActive && !layout.inputFormatRect.contains(event.getPosition())) {
        inputFormatTimer.stopTimer();
        inputFormatPressActive = false;
    }

    if (!draggingSendLevel)
        return;

    const int deltaX = event.x - sendDragStartX;
    const int deltaY = sendDragStartY - event.y; // Drag up increases send level
    const int dominantDelta = (std::abs(deltaY) >= std::abs(deltaX)) ? deltaY : deltaX;
    if (std::abs(dominantDelta) >= px(norma::core::space::s2))
        sendDidDrag = true;

    if (sendDidDrag) {
        if (auto* send = findSend(draggedSend)) {
            const float dragRange = norma::core::space::s48 * 2.0f;
            const float newPos = std::clamp(sendDragStartPos + static_cast<float>(dominantDelta) / dragRange, 0.0f, 1.0f);
            sendDragPreviewPos = newPos;

            // The ring previews the pointer at once; the model is written at most 15 times
            // a second inside the gesture's one transaction (P4 finding U3-05).
            const double nowMs = juce::Time::getMillisecondCounterHiRes();
            if (nowMs - lastSendDragWriteMs >= kSendDragWriteIntervalMs) {
                lastSendDragWriteMs = nowMs;
                sendDragFlushTimer.stopTimer();
                writeSendDragValue(*send, newPos);
                notifyValueChanged();
            } else if (! sendDragFlushTimer.isTimerRunning()) {
                const auto waitMs = kSendDragWriteIntervalMs - (nowMs - lastSendDragWriteMs);
                sendDragFlushTimer.startTimer(juce::jmax(1, static_cast<int>(std::ceil(waitMs))));
            }

            repaint(hoverZoneBounds(HoverZone::sendSlot, draggedSend));
        }
    }
}

void ChannelStripComponent::mouseUp(const juce::MouseEvent&)
{
    if (inputFormatPressActive) {
        inputFormatTimer.stopTimer();
        const bool shouldToggle = !inputFormatMenuShown;
        inputFormatPressActive = false;
        inputFormatMenuShown = false;
        if (shouldToggle)
            toggleInputMonoStereo();
    }

    if (draggingSendLevel) {
        sendDragFlushTimer.stopTimer();
        const bool wasClick = !sendDidDrag;
        const float previewPos = sendDragPreviewPos;
        draggingSendLevel = false;
        sendDidDrag = false;
        sendPreviewLabelCache.valid = false;

        if (wasClick) {
            showSendMenu(draggedSend);
        } else {
            if (auto* send = findSend(draggedSend)) {
                if (std::abs(previewPos - lastSendDragWrittenPos) > 1e-6f)
                    writeSendDragValue(*send, previewPos);
            }
            invalidateLabels();
            notifyValueChanged();
            repaint(hoverZoneBounds(HoverZone::sendSlot, draggedSend));
        }
    }
}

void ChannelStripComponent::handleEqThumbnailClick()
{
    if (auto* existing = findChannelEq()) {
        if (onOpenPluginEditor)
            onOpenPluginEditor(*existing);
        return;
    }

    if (edit == nullptr)
        return;

    edit->getUndoManager().beginNewTransaction("Add EQ");

    te::Plugin* inserted = nullptr;
    if (masterStrip) {
        inserted = pluginHost.insertBuiltInOnMaster(*edit, ChannelEqPlugin::xmlTypeName).get();
    } else if (auto* track = audioTrack.get()) {
        inserted = pluginHost.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName, getPreFaderInsertIndex()).get();
    } else if (auto* folder = folderTrack.get(); folder != nullptr && folder->isSubmixFolder()) {
        inserted = pluginHost.insertBuiltInOnTrack(*folder, ChannelEqPlugin::xmlTypeName, getPreFaderInsertIndex()).get();
    }

    refreshFromTrack();
    notifyListChanged();
    if (inserted != nullptr && onOpenPluginEditor)
        onOpenPluginEditor(*inserted);
}

void ChannelStripComponent::showInputOrInstrumentMenu()
{
    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr)
        return;

    const auto kind = classifyTrack(*track);
    juce::PopupMenu menu;

    if (kind == TrackKind::bus) {
        menu.addSectionHeader("Input");
        auto* auxRet = track->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>();
        const int currentBus = (auxRet != nullptr) ? auxRet->busNumber.get() : 0;

        // A bus return picks an existing bus number; creating a new bus track here would give two
        // returns the same number, so the New Bus row is left out of this menu.
        for (const auto& entry : getAuxBusMenuEntries()) {
            if (!entry.isNewBus)
                menu.addItem(kAuxBusMenuBaseId + entry.busIndex, entry.label, true, entry.busIndex == currentBus);
        }

        juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis](int result) {
                               if (safeThis == nullptr || safeThis->edit == nullptr)
                                   return;
                               auto* safeTrack = safeThis->audioTrack.get();
                               if (safeTrack == nullptr)
                                   return;

                               int busIdx = -1;
                               if (result == kNewAuxBusMenuId) {
                                   if (createNextAuxBus(*safeThis->edit, safeThis->projectController, busIdx) == nullptr)
                                       return;
                               } else if (result >= kAuxBusMenuBaseId && result < kAuxBusMenuBaseId + kMaxAuxBusCount) {
                                   busIdx = result - kAuxBusMenuBaseId;
                               }

                               if (busIdx >= 0) {
                                   safeThis->edit->getUndoManager().beginNewTransaction("Change Bus Input");
                                   auto* ret = safeTrack->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>();
                                   if (ret == nullptr) {
                                       if (auto p = safeThis->edit->getPluginCache().createNewPlugin(te::AuxReturnPlugin::xmlTypeName, {})) {
                                           safeTrack->pluginList.insertPlugin(p, 0, nullptr);
                                           ret = dynamic_cast<te::AuxReturnPlugin*>(p.get());
                                       }
                                   }
                                   if (ret != nullptr)
                                       ret->busNumber = busIdx;
                                   safeThis->refreshFromTrack();
                                   safeThis->notifyListChanged();
                               }
                           });
        return;
    }

    if (kind == TrackKind::midi) {
        auto* existingInst = findTrackInstrument();
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(existingInst);

        menu.addSectionHeader("Built-in sounds");
        const auto presets = StarterInstrumentPlugin::getPresetNames();
        for (int i = 0; i < presets.size(); ++i) {
            const bool isCurrent = (starter != nullptr && !starter->isSfzLoaded() && starter->getPreset() == i);
            menu.addItem(100 + i, presets[i], true, isCurrent);
        }
        // One from the Library or from a file is none of these, so it stands above them.
        if (starter != nullptr && (starter->isSfzLoaded() || starter->isSfzMissing()))
            menu.addItem(198, getInputOrInstrumentLabel(), false, true);
        menu.addItem(199, "Load an SFZ File...");

        menu.addSeparator();
        menu.addSectionHeader("Your instruments");
        const auto vstInsts = pluginHost.getAvailableInstruments();
        if (vstInsts.isEmpty()) {
            menu.addItem(299, pluginHost.isScanning() ? "Looking for plugins..." : "Look for Plugins...", !pluginHost.isScanning());
        } else {
            for (int idx = 0; idx < vstInsts.size(); ++idx)
                menu.addItem(300 + idx, vstInsts.getReference(idx).name, true, false);
        }

        if (existingInst != nullptr) {
            menu.addSeparator();
            if (starter == nullptr)
                menu.addItem(901, "Open the Instrument");
            menu.addItem(902, "Remove Instrument");
        }

        juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis, presets, vstInsts](int result) {
                               if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr)
                                   return;
                               auto* safeTrack = safeThis->audioTrack.get();
                               if (safeTrack == nullptr)
                                   return;

                               if (result >= 100 && result < 100 + presets.size()) {
                                   const int presetIdx = result - 100;
                                   safeThis->edit->getUndoManager().beginNewTransaction("Choose Instrument");
                                   auto* cur = safeThis->findTrackInstrument();
                                   auto* starterInst = dynamic_cast<StarterInstrumentPlugin*>(cur);
                                   if (starterInst == nullptr) {
                                       if (cur != nullptr) {
                                           if (safeThis->edit != nullptr)
                                               PluginHostManager::cleanupSidechainForDeletedPlugin(*safeThis->edit, *cur);
                                           cur->deleteFromParent();
                                       }
                                       auto inserted = safeThis->pluginHost.insertBuiltInOnTrack(*safeTrack, StarterInstrumentPlugin::xmlTypeName, 0);
                                       starterInst = dynamic_cast<StarterInstrumentPlugin*>(inserted.get());
                                   }
                                   if (starterInst != nullptr) {
                                       starterInst->clearSfz();
                                       starterInst->setPreset(presetIdx);
                                   }
                                   safeThis->refreshFromTrack();
                                   safeThis->notifyListChanged();
                                   return;
                               }

                               if (result == 199) {
                                   safeThis->sfzFileChooser = std::make_unique<juce::FileChooser>(
                                       "Load an SFZ file", juce::File{}, "*.sfz");
                                   safeThis->sfzFileChooser->launchAsync(
                                       juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                       [safeThis](const juce::FileChooser& chooser) {
                                           if (safeThis == nullptr || safeThis->edit == nullptr)
                                               return;
                                           auto* cbTrack = safeThis->audioTrack.get();
                                           const auto file = chooser.getResult();
                                           if (!file.existsAsFile() || cbTrack == nullptr)
                                               return;

                                           auto* cur = safeThis->findTrackInstrument();
                                           auto* starterInst = dynamic_cast<StarterInstrumentPlugin*>(cur);
                                           bool insertedInstrument = false;
                                           if (starterInst == nullptr) {
                                               if (cur != nullptr)
                                                   cur->deleteFromParent();
                                               auto inserted = safeThis->pluginHost.insertBuiltInOnTrack(*cbTrack, StarterInstrumentPlugin::xmlTypeName, 0);
                                               starterInst = dynamic_cast<StarterInstrumentPlugin*>(inserted.get());
                                               insertedInstrument = starterInst != nullptr;
                                           }

                                           if (starterInst != nullptr) {
                                               juce::Component::SafePointer<ChannelStripComponent> asyncSafe(safeThis);
                                               const bool started = starterInst->loadSfzFileAsync(
                                                   file,
                                                   [asyncSafe, insertedInstrument](bool loaded) {
                                                       if (asyncSafe == nullptr)
                                                           return;

                                                       if (!loaded) {
                                                           juce::String error = "This SFZ file could not be loaded.";
                                                           if (auto* inst = dynamic_cast<StarterInstrumentPlugin*>(asyncSafe->findTrackInstrument()))
                                                               error = inst->getLastSfzLoadStatus().error;
                                                           if (insertedInstrument) {
                                                               if (auto* inst = asyncSafe->findTrackInstrument()) {
                                                                   if (asyncSafe->edit != nullptr)
                                                                       PluginHostManager::cleanupSidechainForDeletedPlugin(*asyncSafe->edit, *inst);
                                                                   inst->deleteFromParent();
                                                               }
                                                           }
                                                           juce::AlertWindow::showAsync(
                                                               juce::MessageBoxOptions()
                                                                   .withIconType(juce::MessageBoxIconType::WarningIcon)
                                                                   .withTitle("Some sounds are missing")
                                                                   .withMessage(error)
                                                                   .withButton("OK", 1),
                                                               nullptr);
                                                       }

                                                       asyncSafe->refreshFromTrack();
                                                       asyncSafe->notifyListChanged();
                                                   });
                                               juce::ignoreUnused(started);
                                           } else {
                                               safeThis->refreshFromTrack();
                                               safeThis->notifyListChanged();
                                           }
                                       });
                                   return;
                               }

                               if (result == 299) {
                                   safeThis->pluginHost.startAsyncScan({});
                                   return;
                               }

                               if (result >= 300 && result < 300 + vstInsts.size()) {
                                   safeThis->edit->getUndoManager().beginNewTransaction("Add Instrument");
                                   if (auto* cur = safeThis->findTrackInstrument()) {
                                       if (safeThis->edit != nullptr)
                                           PluginHostManager::cleanupSidechainForDeletedPlugin(*safeThis->edit, *cur);
                                       cur->deleteFromParent();
                                   }
                                   const auto& desc = vstInsts.getReference(result - 300);
                                   auto inserted = safeThis->pluginHost.insertVst3OnTrack(*safeTrack, desc, 0);
                                   safeThis->refreshFromTrack();
                                   safeThis->notifyListChanged();
                                   if (inserted != nullptr && safeThis->onOpenPluginEditor)
                                       safeThis->onOpenPluginEditor(*inserted);
                                   return;
                               }

                               if (result == 901) {
                                   if (auto* cur = safeThis->findTrackInstrument(); cur != nullptr && safeThis->onOpenPluginEditor)
                                       safeThis->onOpenPluginEditor(*cur);
                                   return;
                               }

                               if (result == 902) {
                                   safeThis->edit->getUndoManager().beginNewTransaction("Remove Instrument");
                                   if (auto* cur = safeThis->findTrackInstrument()) {
                                       if (safeThis->edit != nullptr)
                                           PluginHostManager::cleanupSidechainForDeletedPlugin(*safeThis->edit, *cur);
                                       cur->deleteFromParent();
                                   }
                                   safeThis->refreshFromTrack();
                                   safeThis->notifyListChanged();
                               }
                           });
        return;
    }

    // Audio Input menu, like Logic's: No Input, the mono inputs, then the stereo pairs.
    menu.addSectionHeader("Input");

    struct InputChoice {
        int id = 0;
        ProjectController::TrackInput input;
    };
    std::vector<InputChoice> choices;
    int choiceId = 100;

    const auto currentInput = projectController.getTrackInput(*track);
    menu.addItem(1, "No Input", true, currentInput.isNone());

    std::vector<RecordController::InputRoute> allRoutes;
    const auto allTracks = te::getAudioTracks(*edit);
    for (int trackIdx = 0; trackIdx < allTracks.size(); ++trackIdx) {
        auto* routeTrack = allTracks.getUnchecked(trackIdx);
        if (routeTrack == nullptr)
            continue;
        const auto routes = projectController.getTrackInputRoutes(*routeTrack);
        int firstChannel = 0;
        int channels = 0;
        if (!routes.empty()) {
            firstChannel = routes.front().channelIndex;
            channels = static_cast<int>(routes.size());
        }
        allRoutes.push_back({ trackIdx, routes.empty() ? juce::String{} : routes.front().deviceName,
                              firstChannel, std::max(1, channels) });
    }
    const auto conflicts = RecordController::findInputConflicts(allRoutes);
    if (!conflicts.empty()) {
        menu.addSeparator();
        menu.addSectionHeader("Two tracks use the same input");
        for (int conflictIndex = 0; conflictIndex < static_cast<int>(conflicts.size()); ++conflictIndex)
            menu.addItem(9000 + conflictIndex, conflicts[static_cast<std::size_t>(conflictIndex)].message, false, false);
    }

    const int hardwareInputs = projectController.getHardwareInputChannelCount();
    if (hardwareInputs == 0) {
        menu.addSeparator();
        menu.addItem(9500, "Your audio interface has no inputs", false, false);
    }

    if (hardwareInputs > 0) {
        menu.addSeparator();
        for (int channel = 0; channel < hardwareInputs; ++channel) {
            const ProjectController::TrackInput input { channel, false };
            const bool isCurrent = !currentInput.isNone() && !currentInput.stereo && currentInput.channel == channel;
            menu.addItem(choiceId, ProjectController::describeTrackInput(input), true, isCurrent);
            choices.push_back({ choiceId, input });
            ++choiceId;
        }
    }

    if (hardwareInputs > 1) {
        menu.addSeparator();
        for (int channel = 0; channel + 1 < hardwareInputs; channel += 2) {
            const ProjectController::TrackInput input { channel, true };
            const bool isCurrent = !currentInput.isNone() && currentInput.stereo && currentInput.channel == channel;
            menu.addItem(choiceId, ProjectController::describeTrackInput(input), true, isCurrent);
            choices.push_back({ choiceId, input });
            ++choiceId;
        }
    }

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    const te::Edit* expectedEdit = edit;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, expectedEdit, choices](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr
                               || safeThis->edit != expectedEdit)
                               return;
                           auto* safeTrack = safeThis->audioTrack.get();
                           if (safeTrack == nullptr)
                               return;

                           if (result == 1) {
                               safeThis->projectController.setTrackInput(*safeTrack, {});
                           } else {
                               for (const auto& choice : choices) {
                                   if (choice.id != result)
                                       continue;
                                   safeThis->projectController.setTrackInput(*safeTrack, choice.input);
                                   break;
                               }
                           }

                           safeThis->refreshFromTrack();
                           safeThis->notifyListChanged();
                       });
}

void ChannelStripComponent::SendDragFlushTimer::timerCallback()
{
    stopTimer();
    if (!owner.draggingSendLevel || !owner.sendDidDrag)
        return;
    if (std::abs(owner.sendDragPreviewPos - owner.lastSendDragWrittenPos) <= 1e-6f)
        return;
    if (auto* send = owner.findSend(owner.draggedSend)) {
        owner.lastSendDragWriteMs = juce::Time::getMillisecondCounterHiRes();
        owner.writeSendDragValue(*send, owner.sendDragPreviewPos);
        owner.notifyValueChanged();
    }
}

void ChannelStripComponent::InputFormatTimer::timerCallback()
{
    stopTimer();
    if (!owner.inputFormatPressActive)
        return;
    owner.inputFormatMenuShown = true;
    owner.inputFormatPressActive = false;
    owner.showInputFormatMenu();
}

void ChannelStripComponent::toggleInputMonoStereoForTest()
{
    toggleInputMonoStereo();
}

void ChannelStripComponent::applyInputFormatChoiceForTest(int choice)
{
    applyInputFormatChoice(choice);
}

void ChannelStripComponent::toggleInputMonoStereo()
{
    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr || classifyTrack(*track) != TrackKind::audio)
        return;

    const auto current = projectController.getTrackInput(*track);
    if (current.isNone()) {
        projectController.setTrackInput(*track, { 0, false });
    } else if (current.stereo) {
        projectController.setTrackInput(*track, { current.channel, false });
    } else {
        const int pairBase = current.channel - (current.channel % 2);
        projectController.setTrackInput(*track, { pairBase, true });
    }

    refreshFromTrack();
    notifyListChanged();
}

void ChannelStripComponent::applyInputFormatChoice(int choice)
{
    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr || classifyTrack(*track) != TrackKind::audio)
        return;

    const auto current = projectController.getTrackInput(*track);
    const int pairBase = current.isNone() ? 0 : (current.channel - (current.channel % 2));

    ProjectController::TrackInput next;
    switch (choice) {
        case 1: next = { current.isNone() ? 0 : current.channel, false }; break; // Mono
        case 2: next = { pairBase, true }; break;                                // Stereo
        case 3: next = { pairBase, false }; break;                               // Left
        case 4: next = { pairBase + 1, false }; break;                           // Right
        default: return;
    }

    projectController.setTrackInput(*track, next);
    refreshFromTrack();
    notifyListChanged();
}

void ChannelStripComponent::showInputFormatMenu()
{
    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr || classifyTrack(*track) != TrackKind::audio)
        return;

    const auto current = projectController.getTrackInput(*track);
    const int pairBase = current.isNone() ? 0 : (current.channel - (current.channel % 2));
    const int hwInputs = projectController.getHardwareInputChannelCount();
    const bool hasPair = (hwInputs == 0 || pairBase + 1 < hwInputs);

    juce::PopupMenu menu;
    menu.addSectionHeader("Mono or stereo");
    menu.addItem(1, "Mono", true, !current.isNone() && !current.stereo);
    menu.addItem(2, "Stereo", hasPair, !current.isNone() && current.stereo);
    menu.addSeparator();
    menu.addItem(3, "Left", true, !current.isNone() && !current.stereo && current.channel == pairBase);
    menu.addItem(4, "Right", hasPair, !current.isNone() && !current.stereo && current.channel == pairBase + 1);

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    const te::Edit* expectedEdit = edit;
    const auto targetBounds = layout.inputFormatRect.isEmpty() ? getLocalBounds() : layout.inputFormatRect;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this)
                                                 .withTargetScreenArea(localAreaToGlobal(targetBounds)),
                       [safeThis, expectedEdit](int result) {
                           if (safeThis == nullptr || result <= 0 || safeThis->edit != expectedEdit)
                               return;
                           safeThis->applyInputFormatChoice(result);
                       });
}

namespace {

// A native Kantus effect, Modulation mode entry, or VST3 effect whose name contains the query.
struct QuickFxMatch {
    juce::String name;
    juce::String xmlType;
    int vstIndex = -1;
    juce::String initialParamId;
    float initialParamValue = 0.0f;
};

constexpr int kMaxSearchFxRows = 8;

const std::vector<QuickFxMatch>& nativeQuickFxEntries()
{
    static const std::vector<QuickFxMatch> entries = [] {
        std::vector<QuickFxMatch> out;
        for (const auto& effect : effectPickerCatalog())
            out.push_back({ effect.displayName, effect.xmlTypeName, -1, effect.initialParamId, effect.initialParamValue });

        // Logic-style Modulation aliases pointing to StudioModulation mode 0..3.
        out.push_back({ "Chorus (Studio Modulation)",   StudioModulationPlugin::xmlTypeName, -1, "mode", 0.0f });
        out.push_back({ "Ensemble (Studio Modulation)", StudioModulationPlugin::xmlTypeName, -1, "mode", 1.0f });
        out.push_back({ "Phaser (Studio Modulation)",   StudioModulationPlugin::xmlTypeName, -1, "mode", 2.0f });
        out.push_back({ "Tremolo (Studio Modulation)",  StudioModulationPlugin::xmlTypeName, -1, "mode", 3.0f });
        return out;
    }();
    return entries;
}

void applyQuickMatchInitialParam(te::Plugin* plugin, const QuickFxMatch& match)
{
    if (plugin == nullptr || match.initialParamId.isEmpty())
        return;

    if (auto param = plugin->getAutomatableParameterByID(match.initialParamId))
        param->setParameter(match.initialParamValue, juce::sendNotificationSync);
}

// Matches in menu order: native Kantus effects + modulation modes, then VST3 effects. Stops at maxMatches.
std::vector<QuickFxMatch> findQuickFxMatches(const juce::String& query,
                                             const juce::Array<juce::PluginDescription>& vst,
                                             int maxMatches)
{
    std::vector<QuickFxMatch> matches;
    const auto needle = query.trim().toLowerCase();
    if (needle.isEmpty())
        return matches;

    const auto full = [&matches, maxMatches] { return static_cast<int>(matches.size()) >= maxMatches; };

    for (const auto& entry : nativeQuickFxEntries()) {
        if (!full() && entry.name.toLowerCase().contains(needle))
            matches.push_back(entry);
    }

    for (int i = 0; i < vst.size() && !full(); ++i) {
        const auto& description = vst.getReference(i);
        if (description.name.toLowerCase().contains(needle))
            matches.push_back({ description.name, {}, i, {}, 0.0f });
    }

    return matches;
}

QuickFxMatch findQuickFxMatch(const juce::String& query, const juce::Array<juce::PluginDescription>& vst)
{
    const auto trimmed = query.trim();

    for (const auto& entry : nativeQuickFxEntries()) {
        if (entry.name.equalsIgnoreCase(trimmed))
            return entry;
    }

    // Friendly direct keywords for Logic muscle memory ("Reverb", "Phaser", "Chorus", "Compressor", "EQ", "Delay", "Filter", "Tone Generator").
    if (trimmed.equalsIgnoreCase("reverb"))
        return { "Studio Reverb", StudioReverbPlugin::xmlTypeName, -1, {}, 0.0f };
    if (trimmed.equalsIgnoreCase("delay"))
        return { "Tape Delay", TapeDelayPlugin::xmlTypeName, -1, {}, 0.0f };
    if (trimmed.equalsIgnoreCase("chorus"))
        return { "Chorus (Studio Modulation)", StudioModulationPlugin::xmlTypeName, -1, "mode", 0.0f };
    if (trimmed.equalsIgnoreCase("ensemble"))
        return { "Ensemble (Studio Modulation)", StudioModulationPlugin::xmlTypeName, -1, "mode", 1.0f };
    if (trimmed.equalsIgnoreCase("phaser"))
        return { "Phaser (Studio Modulation)", StudioModulationPlugin::xmlTypeName, -1, "mode", 2.0f };
    if (trimmed.equalsIgnoreCase("tremolo"))
        return { "Tremolo (Studio Modulation)", StudioModulationPlugin::xmlTypeName, -1, "mode", 3.0f };
    if (trimmed.equalsIgnoreCase("compressor"))
        return { "Channel Dynamics", ChannelDynamicsPlugin::xmlTypeName, -1, {}, 0.0f };
    if (trimmed.equalsIgnoreCase("eq"))
        return { "Channel EQ", ChannelEqPlugin::xmlTypeName, -1, {}, 0.0f };
    if (trimmed.equalsIgnoreCase("filter") || trimmed.equalsIgnoreCase("low pass"))
        return { "Studio Filter", StudioFilterPlugin::xmlTypeName, -1, {}, 0.0f };
    if (trimmed.equalsIgnoreCase("tone generator") || trimmed.equalsIgnoreCase("oscillator"))
        return { "Test Oscillator", StudioOscillatorPlugin::xmlTypeName, -1, {}, 0.0f };

    for (int i = 0; i < vst.size(); ++i) {
        if (vst.getReference(i).name == trimmed)
            return { vst.getReference(i).name, {}, i, {}, 0.0f };
    }

    const auto matches = findQuickFxMatches(query, vst, 1);
    return matches.empty() ? QuickFxMatch{} : matches.front();
}

// Search FX: a text field over a live list of the effects it matches. Up and Down move the
// highlighted row, Return inserts it, a click inserts the row under the mouse, and Escape closes
// the call-out. The list keeps its height so the call-out does not jump while typing.
class QuickFxSearchPanel final : public juce::Component,
                                 public juce::KeyListener {
public:
    QuickFxSearchPanel(NormaLookAndFeel& lookAndFeel,
                       juce::Array<juce::PluginDescription> vstFx,
                       std::function<void(const juce::String&)> chooseName)
        : laf(lookAndFeel),
          vst(std::move(vstFx)),
          onChoose(std::move(chooseName))
    {
        const auto& t = laf.theme();
        editor.setFont(laf.makeFont(norma::core::text::body));
        editor.setTextToShowWhenEmpty("Type the name of an effect", NormaLookAndFeel::colour(t.text_secondary));
        editor.setColour(juce::TextEditor::backgroundColourId, NormaLookAndFeel::colour(t.surface_raised));
        editor.setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(t.text_primary));
        editor.setColour(juce::TextEditor::outlineColourId, NormaLookAndFeel::colour(t.line_edge));
        editor.setColour(juce::TextEditor::focusedOutlineColourId, NormaLookAndFeel::colour(t.accent_fill));
        editor.onTextChange = [this] { refreshMatches(); };
        editor.onReturnKey = [this] { chooseHighlightedRow(); };
        editor.onEscapeKey = [this] { closeCallOut(); };
        editor.addKeyListener(this);
        addAndMakeVisible(editor);

        setSize(px(norma::core::space::s48 * 5.0f),
                px(norma::core::space::s8) * 2 + px(norma::core::size::controlMd)
                    + px(norma::core::space::s4) + kMaxSearchFxRows * px(norma::core::size::controlSm));
    }

    ~QuickFxSearchPanel() override
    {
        editor.removeKeyListener(this);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_overlay));

        const int rowH = px(norma::core::size::controlSm);
        const int inset = px(norma::core::space::s6);
        auto rows = listArea;
        g.setFont(laf.makeFont(norma::core::text::label));

        for (int i = 0; i < static_cast<int>(matches.size()) && !rows.isEmpty(); ++i) {
            const auto row = rows.removeFromTop(rowH);

            if (i == highlightedRow) {
                g.setColour(NormaLookAndFeel::colour(t.state_selected));
                g.fillRect(row);
            } else if (i == hoveredRow) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRect(row);
            }

            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.drawText(matches[static_cast<std::size_t>(i)].name, row.reduced(inset, 0),
                       juce::Justification::centredLeft, true);
        }

        if (matches.empty() && editor.getText().trim().isNotEmpty() && !rows.isEmpty()) {
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.drawText("Nothing matches.", rows.removeFromTop(rowH).reduced(inset, 0),
                       juce::Justification::centredLeft, true);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(px(norma::core::space::s8));
        editor.setBounds(area.removeFromTop(px(norma::core::size::controlMd)));
        listArea = area.withTrimmedTop(px(norma::core::space::s4));
    }

    void visibilityChanged() override
    {
        if (isShowing())
            editor.grabKeyboardFocus();
    }

    void mouseMove(const juce::MouseEvent& event) override
    {
        setHoveredRow(rowAtPosition(event.getPosition()));
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        setHoveredRow(-1);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        const int row = rowAtPosition(event.getPosition());

        if (row < 0)
            return;

        highlightedRow = row;
        repaint();
        chooseRow(row);
    }

    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override
    {
        if (originatingComponent != &editor)
            return false;

        if (key.isKeyCode(juce::KeyPress::upKey) || key.isKeyCode(juce::KeyPress::downKey)) {
            moveHighlight(key.isKeyCode(juce::KeyPress::downKey) ? 1 : -1);
            return true;
        }

        if (key.isKeyCode(juce::KeyPress::returnKey)) {
            chooseHighlightedRow();
            return true;
        }

        return false;
    }

private:
    int rowAtPosition(juce::Point<int> position) const
    {
        const int rowH = px(norma::core::size::controlSm);

        if (rowH <= 0 || !listArea.contains(position))
            return -1;

        const int row = (position.y - listArea.getY()) / rowH;
        return row >= 0 && row < static_cast<int>(matches.size()) ? row : -1;
    }

    void setHoveredRow(int row)
    {
        if (hoveredRow == row)
            return;

        hoveredRow = row;
        repaint();
    }

    void moveHighlight(int delta)
    {
        if (matches.empty())
            return;

        highlightedRow = juce::jlimit(0, static_cast<int>(matches.size()) - 1,
                                      highlightedRow + delta);
        repaint();
    }

    void refreshMatches()
    {
        matches = findQuickFxMatches(editor.getText(), vst, kMaxSearchFxRows);
        highlightedRow = matches.empty()
                             ? -1
                             : juce::jlimit(0, static_cast<int>(matches.size()) - 1, highlightedRow);
        repaint();
    }

    void chooseHighlightedRow()
    {
        chooseRow(highlightedRow);
    }

    void chooseRow(int row)
    {
        if (row < 0 || row >= static_cast<int>(matches.size()))
            return;

        onChoose(matches[static_cast<std::size_t>(row)].name);
        closeCallOut();
    }

    void closeCallOut()
    {
        if (auto* callOut = findParentComponentOfClass<juce::CallOutBox>())
            callOut->dismiss();
    }

    NormaLookAndFeel& laf;
    juce::Array<juce::PluginDescription> vst;
    std::function<void(const juce::String&)> onChoose;
    juce::TextEditor editor;
    std::vector<QuickFxMatch> matches;
    juce::Rectangle<int> listArea;
    int highlightedRow = -1;
    int hoveredRow = -1;
};

} // namespace

void ChannelStripComponent::showQuickFxSearch(te::Plugin::Ptr pluginToReplace)
{
    if (edit == nullptr)
        return;

    if (dialogsSuppressed) {
        ++suppressedSearchFxCount;
        return;
    }

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    auto panel = std::make_unique<QuickFxSearchPanel>(
        laf,
        pluginHost.getAvailableEffects(),
        [safeThis, pluginToReplace](const juce::String& name) {
            if (safeThis == nullptr)
                return;

            if (pluginToReplace != nullptr)
                safeThis->replaceFxWithQuickMatch(pluginToReplace, name);
            else
                safeThis->insertQuickAddFx(name);
        });

    juce::CallOutBox::launchAsynchronously(std::move(panel), *this, nullptr);
}

std::unique_ptr<juce::Component> ChannelStripComponent::createSearchFxPanelForTest()
{
    if (edit == nullptr)
        return {};

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);

    return std::make_unique<QuickFxSearchPanel>(
        laf,
        pluginHost.getAvailableEffects(),
        [safeThis](const juce::String& name) {
            if (safeThis != nullptr)
                safeThis->insertQuickAddFx(name);
        });
}

void ChannelStripComponent::insertQuickAddFx(const juce::String& query)
{
    if (edit == nullptr || query.trim().isEmpty())
        return;

    const auto vst = pluginHost.getAvailableEffects();
    const auto match = findQuickFxMatch(query, vst);
    const auto& xmlType = match.xmlType;
    const int vstIndex = match.vstIndex;

    if (xmlType.isEmpty() && vstIndex < 0) {
        const auto message = "There is no effect named \"" + query.trim() + "\".";
        if (onNotice)
            onNotice(message);
        else
            juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                             .withIconType(juce::MessageBoxIconType::InfoIcon)
                                             .withTitle("No effect found")
                                             .withMessage(message)
                                             .withButton("OK", 1),
                                         nullptr);
        return;
    }

    te::Plugin* inserted = nullptr;
    edit->getUndoManager().beginNewTransaction("Add Effect");

    if (xmlType.isNotEmpty()) {
        if (masterStrip)
            inserted = pluginHost.insertBuiltInOnMaster(*edit, xmlType).get();
        else if (auto* track = audioTrack.get())
            inserted = pluginHost.insertBuiltInOnTrack(*track, xmlType,
                                                       getPreFaderInsertIndex()).get();
        else if (auto* folder = folderTrack.get(); folder != nullptr && folder->isSubmixFolder())
            inserted = pluginHost.insertBuiltInOnTrack(*folder, xmlType,
                                                       getPreFaderInsertIndex()).get();
        applyQuickMatchInitialParam(inserted, match);
    } else {
        const auto& description = vst.getReference(vstIndex);
        if (masterStrip)
            inserted = pluginHost.insertVst3OnMaster(*edit, description).get();
        else if (auto* track = audioTrack.get())
            inserted = pluginHost.insertVst3OnTrack(*track, description,
                                                    getPreFaderInsertIndex()).get();
        else if (auto* folder = folderTrack.get(); folder != nullptr && folder->isSubmixFolder())
            inserted = pluginHost.insertVst3OnTrack(*folder, description,
                                                    getPreFaderInsertIndex()).get();
    }

    refreshFromTrack();
    notifyListChanged();

    if (inserted != nullptr && onOpenPluginEditor)
        onOpenPluginEditor(*inserted);
}

void ChannelStripComponent::showAddFxMenu()
{
    if (edit == nullptr)
        return;

    const auto vstFx = pluginHost.getAvailableEffects();

    // With inserts out of sight it opens the list of all of them, with Add at the bottom
    const int inserted = static_cast<int>(collectInsertEffects().size());
    if (layout.showSeparateAddFx ? inserted > layout.visibleFxSlots : inserted > 0)
        showFxMenu(buildFxListMenu(vstFx), vstFx);
    else
        showFxMenu(buildAddFxMenu(vstFx), vstFx);
}

juce::PopupMenu ChannelStripComponent::buildFxListMenu(const juce::Array<juce::PluginDescription>& vstFx)
{
    juce::PopupMenu menu;

    // Compact docked mode: every inserted FX with Open Editor / Enabled / Remove submenus
    const auto existing = collectInsertEffects();
    if (!existing.empty()) {
        menu.addSectionHeader("Effects on this track");
        for (std::size_t i = 0; i < existing.size(); ++i) {
            auto* p = existing[i];
            const juce::String label = p->getDisplayName() + (p->isEnabled() ? "" : " (off)");
            juce::PopupMenu fxSub;
            const int baseId = kCompactFxMenuIdBase + static_cast<int>(i) * kCompactFxMenuStride;
            fxSub.addItem(baseId + 1, "Open");
            // Ticked means enabled everywhere; one that is off says "(off)" on its label instead.
            fxSub.addItem(baseId + 2, "On", true, p->isEnabled());
            if (! isPlaceOfMagenta(*p)) {
                fxSub.addSeparator();
                fxSub.addItem(baseId + 3, "Remove");
            }
            menu.addSubMenu(label, fxSub, true, nullptr, false, baseId + 1);
        }
        menu.addSeparator();
    }

    menu.addSubMenu("Add", buildAddFxMenu(vstFx));
    return menu;
}

namespace {

void populateCategorizedFxMenu(juce::PopupMenu& menu,
                               bool includeSmartSingletonChecks,
                               ChannelEqPlugin* existingEq,
                               ChannelDynamicsPlugin* existingDyn,
                               UtilityTunerPlugin* existingUtil,
                               bool isMasterStrip,
                               bool isMidiTrack,
                               const juce::Array<juce::PluginDescription>& vstFx,
                               bool includeVstScanItem,
                               bool isScanning)
{
    menu.addItem(98, "Search Effects...");
    menu.addSeparator();

    // Clean Logic Pro categories: one best native plugin per purpose, zero duplicates.
    menu.addSectionHeader("EQ and filter");
    menu.addItem(10, "Channel EQ", true, includeSmartSingletonChecks && existingEq != nullptr);
    menu.addItem(304, "Studio Filter");

    menu.addSectionHeader("Dynamics");
    menu.addItem(11, "Channel Dynamics (Gate, Compressor, Limiter)", true, includeSmartSingletonChecks && existingDyn != nullptr);
    menu.addItem(302, "Master Limiter");
    menu.addItem(303, "De-Esser");

    menu.addSectionHeader("Echo and space");
    menu.addItem(305, "Studio Reverb");
    menu.addItem(306, "Tape Delay");

    juce::PopupMenu modMenu;
    modMenu.addItem(350, "Chorus (BBD Stereo)");
    modMenu.addItem(351, "Ensemble (Warm Strings)");
    modMenu.addItem(352, "Phaser (6-Stage)");
    modMenu.addItem(353, "Tremolo (Harmonic Stereo)");
    menu.addSubMenu("Modulation", modMenu);

    menu.addSectionHeader("Colour and pitch");
    menu.addItem(308, "Studio Drive (Tube, Tape, Console, Bitcrush)");
    menu.addItem(309, "Pitch Shift");

    menu.addSectionHeader("Meters and tools");
    menu.addItem(12, "Utility and Tuner", true, includeSmartSingletonChecks && existingUtil != nullptr);
    menu.addItem(311, "Studio Meter (Peak, RMS, LUFS)");
    menu.addItem(312, "Test Oscillator");

    if (includeSmartSingletonChecks && (existingEq != nullptr || existingDyn != nullptr || existingUtil != nullptr)) {
        juce::PopupMenu anotherMenu;
        anotherMenu.addItem(20, "Channel EQ");
        anotherMenu.addItem(21, "Channel Dynamics");
        anotherMenu.addItem(22, "Utility and Tuner");
        if (isMasterStrip)
            anotherMenu.addItem(23, "Master Limiter");
        menu.addSubMenu("Add Another...", anotherMenu);
    }

    if (isMidiTrack) {
        juce::PopupMenu midiFxMenu;
        juce::PopupMenu moreMidiFxMenu;
        const auto& midiFx = kantusMidiEffects();
        const auto isMoreMidiFx = [](const BuiltInEffectInfo& effect) {
            return effect.xmlTypeName == KantusMidiTransposerPlugin::xmlTypeName
                   || effect.xmlTypeName == KantusNoteRepeaterPlugin::xmlTypeName
                   || effect.xmlTypeName == KantusRandomizerPlugin::xmlTypeName;
        };
        for (int i = 0; i < static_cast<int>(midiFx.size()); ++i) {
            const auto& effect = midiFx[static_cast<size_t>(i)];
            if (! isMoreMidiFx(effect))
                midiFxMenu.addItem(470 + i, effect.displayName);
        }
        midiFxMenu.addSeparator();
        const auto addMoreMidiFx = [&](const juce::String& xmlTypeName) {
            for (int i = 0; i < static_cast<int>(midiFx.size()); ++i) {
                const auto& effect = midiFx[static_cast<size_t>(i)];
                if (effect.xmlTypeName == xmlTypeName) {
                    moreMidiFxMenu.addItem(470 + i, effect.displayName);
                    return;
                }
            }
        };
        addMoreMidiFx(KantusMidiTransposerPlugin::xmlTypeName);
        addMoreMidiFx(KantusNoteRepeaterPlugin::xmlTypeName);
        addMoreMidiFx(KantusRandomizerPlugin::xmlTypeName);
        midiFxMenu.addSubMenu("More MIDI Effects", moreMidiFxMenu);
        menu.addSubMenu("MIDI Effects", midiFxMenu);
    }

    if (includeSmartSingletonChecks && !isMasterStrip) {
        juce::PopupMenu chainMenu;
        const auto& chains = stockChainPresets();
        for (int i = 0; i < static_cast<int>(chains.size()); ++i)
            chainMenu.addItem(450 + i, chains[static_cast<size_t>(i)].name);
        menu.addSubMenu("Effect Chains", chainMenu);
    }

    menu.addSeparator();
    menu.addSectionHeader("Your effects");
    if (vstFx.isEmpty()) {
        if (includeVstScanItem)
            menu.addItem(99, isScanning ? "Looking for plugins..." : "Look for Plugins...", !isScanning);
    } else {
        for (int idx = 0; idx < vstFx.size(); ++idx)
            menu.addItem(kVstEffectMenuIdBase + idx, vstFx.getReference(idx).name);
        if (includeVstScanItem) {
            menu.addSeparator();
            menu.addItem(99, isScanning ? "Looking for plugins..." : "Look for New Plugins...", !isScanning);
        }
    }
}

bool resolveMenuEffectChoice(int result, juce::String& outXmlType, int& outModMode)
{
    outModMode = -1;
    switch (result) {
        case 10:  case 20: case 100: outXmlType = ChannelEqPlugin::xmlTypeName; return true;
        case 11:  case 21: case 101: outXmlType = ChannelDynamicsPlugin::xmlTypeName; return true;
        case 12:  case 22: case 102: outXmlType = UtilityTunerPlugin::xmlTypeName; return true;
        case 13:  case 23: case 302: outXmlType = MasterLimiterPlugin::xmlTypeName; return true;
        case 303: outXmlType = "airwindows_debess"; return true;
        case 304: outXmlType = StudioFilterPlugin::xmlTypeName; return true;
        case 305: outXmlType = StudioReverbPlugin::xmlTypeName; return true;
        case 306: outXmlType = TapeDelayPlugin::xmlTypeName; return true;
        case 308: outXmlType = StudioDrivePlugin::xmlTypeName; return true;
        case 309: outXmlType = te::PitchShiftPlugin::xmlTypeName; return true;
        case 311: outXmlType = StudioMeterPlugin::xmlTypeName; return true;
        case 312: outXmlType = StudioOscillatorPlugin::xmlTypeName; return true;
        case 350: outXmlType = StudioModulationPlugin::xmlTypeName; outModMode = 0; return true;
        case 351: outXmlType = StudioModulationPlugin::xmlTypeName; outModMode = 1; return true;
        case 352: outXmlType = StudioModulationPlugin::xmlTypeName; outModMode = 2; return true;
        case 353: outXmlType = StudioModulationPlugin::xmlTypeName; outModMode = 3; return true;
        default: break;
    }
    if (result >= 470 && result < 470 + static_cast<int>(kantusMidiEffects().size())) {
        outXmlType = kantusMidiEffects()[static_cast<size_t>(result - 470)].xmlTypeName;
        return true;
    }
    return false;
}

} // namespace

juce::PopupMenu ChannelStripComponent::buildAddFxMenu(const juce::Array<juce::PluginDescription>& vstFx)
{
    juce::PopupMenu menu;
    const bool isMidi = (!masterStrip && audioTrack != nullptr && classifyTrack(*audioTrack) == TrackKind::midi);
    populateCategorizedFxMenu(menu,
                              true,
                              findChannelEq(),
                              findChannelDynamics(),
                              findUtilityTuner(),
                              masterStrip,
                              isMidi,
                              vstFx,
                              true,
                              pluginHost.isScanning());
    return menu;
}

void ChannelStripComponent::showFxMenu(juce::PopupMenu menu, const juce::Array<juce::PluginDescription>& vstFx)
{
    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, vstFx](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr)
                               return;

                           // Compact-mode inserted FX submenu actions
                           if (isCompactFxMenuChoice(result)) {
                               const auto existing = safeThis->collectInsertEffects();
                               const std::size_t idx = static_cast<std::size_t>((result - kCompactFxMenuIdBase)
                                                                               / kCompactFxMenuStride);
                               const int action = (result - kCompactFxMenuIdBase) % kCompactFxMenuStride;
                               if (idx < existing.size()) {
                                   auto* plugin = existing[idx];
                                   if (action == 1) {
                                       if (safeThis->onOpenPluginEditor)
                                           safeThis->onOpenPluginEditor(*plugin);
                                   } else if (action == 2) {
                                       safeThis->edit->getUndoManager().beginNewTransaction("Turn Effect On or Off");
                                       plugin->setEnabled(!plugin->isEnabled());
                                       safeThis->refreshFromTrack();
                                       safeThis->notifyListChanged();
                                   } else if (action == 3) {
                                       safeThis->edit->getUndoManager().beginNewTransaction("Remove Effect");
                                       if (safeThis->edit != nullptr)
                                           PluginHostManager::cleanupSidechainForDeletedPlugin(*safeThis->edit, *plugin);
                                       plugin->deleteFromParent();
                                       safeThis->refreshFromTrack();
                                       safeThis->notifyListChanged();
                                   }
                               }
                               return;
                           }

                           if (result == 98) {
                               safeThis->showQuickFxSearch({});
                               return;
                           }

                           if (result == 99) {
                               safeThis->pluginHost.startAsyncScan({});
                               return;
                           }

                           // Prevent silent duplicate EQ / Dynamics / Utility on primary menu items
                           if (result == 10) {
                               if (auto* eq = safeThis->findChannelEq()) {
                                   if (safeThis->onOpenPluginEditor)
                                       safeThis->onOpenPluginEditor(*eq);
                                   return;
                               }
                           } else if (result == 11) {
                               if (auto* dyn = safeThis->findChannelDynamics()) {
                                   if (safeThis->onOpenPluginEditor)
                                       safeThis->onOpenPluginEditor(*dyn);
                                   return;
                               }
                           } else if (result == 12) {
                               if (auto* util = safeThis->findUtilityTuner()) {
                                   if (safeThis->onOpenPluginEditor)
                                       safeThis->onOpenPluginEditor(*util);
                                   return;
                               }
                           }

                           safeThis->edit->getUndoManager().beginNewTransaction("Add Effect");
                           te::Plugin* inserted = nullptr;

                           auto insertBuiltIn = [&](const juce::String& xmlType) {
                               if (safeThis->masterStrip) {
                                   inserted = safeThis->pluginHost.insertBuiltInOnMaster(*safeThis->edit, xmlType).get();
                               } else if (auto* safeTrack = safeThis->audioTrack.get()) {
                                   inserted = safeThis->pluginHost.insertBuiltInOnTrack(
                                       *safeTrack, xmlType, safeThis->getPreFaderInsertIndex()).get();
                               } else if (auto* safeFolder = safeThis->folderTrack.get();
                                          safeFolder != nullptr && safeFolder->isSubmixFolder()) {
                                   inserted = safeThis->pluginHost.insertBuiltInOnTrack(
                                       *safeFolder, xmlType, safeThis->getPreFaderInsertIndex()).get();
                               }
                           };

                           juce::String resolvedXml;
                           int modMode = -1;
                           const int vstIndex = vstEffectIndexForChoice(result, vstFx.size());
                           if (vstIndex >= 0) {
                               const auto& desc = vstFx.getReference(vstIndex);
                               if (safeThis->masterStrip) {
                                   inserted = safeThis->pluginHost.insertVst3OnMaster(*safeThis->edit, desc).get();
                               } else if (auto* safeTrack = safeThis->audioTrack.get()) {
                                   inserted = safeThis->pluginHost.insertVst3OnTrack(
                                       *safeTrack, desc, safeThis->getPreFaderInsertIndex()).get();
                               } else if (auto* safeFolder = safeThis->folderTrack.get();
                                          safeFolder != nullptr && safeFolder->isSubmixFolder()) {
                                   inserted = safeThis->pluginHost.insertVst3OnTrack(
                                       *safeFolder, desc, safeThis->getPreFaderInsertIndex()).get();
                               }
                           } else if (resolveMenuEffectChoice(result, resolvedXml, modMode)) {
                               insertBuiltIn(resolvedXml);
                               if (inserted != nullptr && modMode >= 0) {
                                   if (auto p = inserted->getAutomatableParameterByID("mode"))
                                       p->setParameter(static_cast<float>(modMode), juce::sendNotificationSync);
                               }
                           } else if (result >= 450 && result < 450 + static_cast<int>(stockChainPresets().size())) {
                               const auto& preset = stockChainPresets()[static_cast<size_t>(result - 450)];
                               if (auto* safeTrack = safeThis->audioTrack.get()) {
                                   safeThis->pluginHost.insertEffectsOnTrack(*safeTrack,
                                                                             preset.xmlTypeNames,
                                                                             "Insert " + preset.name + " Chain",
                                                                             safeThis->getPreFaderInsertIndex());
                               } else if (auto* safeFolder = safeThis->folderTrack.get();
                                          safeFolder != nullptr && safeFolder->isSubmixFolder()) {
                                   safeThis->pluginHost.insertEffectsOnTrack(*safeFolder,
                                                                             preset.xmlTypeNames,
                                                                             "Insert " + preset.name + " Chain",
                                                                             safeThis->getPreFaderInsertIndex());
                               }
                           }

                           if (inserted != nullptr && safeThis->masterStrip
                               && dynamic_cast<MasterLimiterPlugin*>(inserted) != nullptr) {
                               PluginHostManager::tagSafetyLimiter(*inserted);
                           }

                           safeThis->refreshFromTrack();
                           safeThis->notifyListChanged();
                           if (inserted != nullptr && safeThis->onOpenPluginEditor)
                               safeThis->onOpenPluginEditor(*inserted);
                       });
}

juce::PopupMenu ChannelStripComponent::buildFxContextMenu(te::Plugin& plugin,
                                                         const juce::Array<juce::PluginDescription>& vstFx)
{
    juce::PopupMenu menu;
    menu.addSectionHeader(plugin.getDisplayName() + (plugin.isEnabled() ? "" : " (off)"));
    menu.addItem(1, "Open");
    menu.addItem(2, "On", true, plugin.isEnabled());
    if (isPlaceOfMagenta(plugin))
        return menu;

    const auto xmlType = plugin.state.getProperty(te::IDs::type).toString();
    const auto presets = BuiltInPluginPresets::listPresetMeta(xmlType);
    if (!presets.empty()) {
        juce::PopupMenu presetMenu;
        for (int i = 0; i < static_cast<int>(presets.size()) && i < 60; ++i)
            presetMenu.addItem(1000 + i, presets[static_cast<std::size_t>(i)].name);
        menu.addSubMenu("Presets", presetMenu);
    }

    menu.addSubMenu("Replace", buildReplaceFxMenu(vstFx));
    menu.addSeparator();

    // A hosted VST3 with a key input can own the sidechain row even when Channel Dynamics is
    // also present, so every sidechain capable insert is individually selectable
    // (plan 22 item 2H-M02).
    if (PluginHostManager::canPluginUseSidechain(plugin) && plugin.canSidechain()) {
        if (selectedSidechainTargetId == plugin.itemID)
            menu.addItem(5, "Stop Listening to Another Track");
        else
            menu.addItem(4, "Listen to Another Track (Sidechain)");

        // The key submenu acts on the strip's key target, so it shows only on that plugin;
        // another plugin is made the target first with "Listen to Another Track (Sidechain)".
        if (findSidechainTarget() == &plugin)
            menu.addSubMenu("Sidechain", buildSidechainMenu());
        menu.addSeparator();
    }

    menu.addItem(3, "Remove");
    return menu;
}

juce::PopupMenu ChannelStripComponent::buildReplaceFxMenu(const juce::Array<juce::PluginDescription>& vstFx)
{
    juce::PopupMenu replaceMenu;
    const bool isMidi = (!masterStrip && audioTrack != nullptr && classifyTrack(*audioTrack) == TrackKind::midi);
    populateCategorizedFxMenu(replaceMenu,
                              false,
                              nullptr,
                              nullptr,
                              nullptr,
                              masterStrip,
                              isMidi,
                              vstFx,
                              false,
                              false);
    return replaceMenu;
}

void ChannelStripComponent::showFxContextMenu(te::Plugin& plugin)
{
    te::Plugin::Ptr pluginRef(&plugin);
    const auto vstFx = pluginHost.getAvailableEffects();
    auto menu = buildFxContextMenu(plugin, vstFx);

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, pluginRef, vstFx](int result) {
                           if (safeThis == nullptr || result == 0 || pluginRef == nullptr)
                               return;

                           if (safeThis->handleSidechainMenuResult(result))
                               return;

                           if (result == 1) {
                               if (safeThis->onOpenPluginEditor)
                                   safeThis->onOpenPluginEditor(*pluginRef);
                               return;
                           }

                           if (result == 2) {
                               if (safeThis->edit != nullptr)
                                   safeThis->edit->getUndoManager().beginNewTransaction("Turn Effect On or Off");
                               pluginRef->setEnabled(!pluginRef->isEnabled());
                               safeThis->refreshFromTrack();
                               safeThis->notifyListChanged();
                               return;
                           }

                           if (result == 3) {
                               if (safeThis->edit != nullptr)
                                   safeThis->edit->getUndoManager().beginNewTransaction("Remove Effect");
                               if (safeThis->edit != nullptr)
                                   PluginHostManager::cleanupSidechainForDeletedPlugin(*safeThis->edit,
                                                                                       *pluginRef);
                               pluginRef->deleteFromParent();
                               safeThis->refreshFromTrack();
                               safeThis->notifyListChanged();
                               return;
                           }

                           if (result == 4) {
                               safeThis->selectedSidechainTargetId = pluginRef->itemID;
                               safeThis->refreshFromTrack();
                               safeThis->notifyListChanged();
                               return;
                           }

                           if (result == 5) {
                               safeThis->selectedSidechainTargetId = {};
                               safeThis->refreshFromTrack();
                               safeThis->notifyListChanged();
                               return;
                           }

                           if (result >= 1000 && result < kVstEffectMenuIdBase) {
                               const auto xmlType = pluginRef->state.getProperty(te::IDs::type).toString();
                               const auto presets = BuiltInPluginPresets::listPresetMeta(xmlType);
                               const int pIdx = result - 1000;
                               if (juce::isPositiveAndBelow(pIdx, static_cast<int>(presets.size()))) {
                                   BuiltInPluginPresets::applyPreset(*pluginRef, presets[static_cast<std::size_t>(pIdx)].name, true);
                                   safeThis->refreshFromTrack();
                                   safeThis->notifyListChanged();
                               }
                               return;
                           }

                           if (result == 98) {
                               safeThis->showQuickFxSearch(pluginRef);
                               return;
                           }

                           if (safeThis->edit == nullptr)
                               return;

                           // In-place Replace: insert the new plugin at the old slot first, and remove the
                           // old one only when the insert succeeded. Both steps share one undo transaction.
                           auto* list = safeThis->getActivePluginList();
                           const int existingIdx = (list != nullptr) ? list->indexOf(pluginRef.get()) : -1;
                           safeThis->edit->getUndoManager().beginNewTransaction("Replace Effect");

                           const int targetIdx = (existingIdx >= 0) ? existingIdx : safeThis->getPreFaderInsertIndex();
                           te::Plugin::Ptr replacement;

                           auto insertBuiltIn = [&](const juce::String& xmlType) {
                               const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlType);
                               replacement = safeThis->insertPluginWithoutTransaction(state, targetIdx);
                           };

                           juce::String resolvedXml;
                           int modMode = -1;
                           const int vstIndex = vstEffectIndexForChoice(result, vstFx.size());
                           if (vstIndex >= 0) {
                               const auto& desc = vstFx.getReference(vstIndex);
                               const bool blocked = (desc.isInstrument && safeThis->masterStrip)
                                                    || (desc.fileOrIdentifier.isNotEmpty()
                                                        && safeThis->pluginHost.isFileBlacklisted(juce::File(desc.fileOrIdentifier)));
                               if (!blocked) {
                                   const auto state = te::ExternalPlugin::create(safeThis->edit->engine, desc);
                                   replacement = safeThis->insertPluginWithoutTransaction(state, targetIdx);
                               }
                           } else if (resolveMenuEffectChoice(result, resolvedXml, modMode)) {
                               insertBuiltIn(resolvedXml);
                               if (replacement != nullptr && modMode >= 0) {
                                   if (auto p = replacement->getAutomatableParameterByID("mode"))
                                       p->setParameter(static_cast<float>(modMode), juce::sendNotificationSync);
                               }
                           }

                           if (replacement != nullptr) {
                               if (safeThis->edit != nullptr)
                                   PluginHostManager::cleanupSidechainForDeletedPlugin(*safeThis->edit, *pluginRef);
                               pluginRef->deleteFromParent();
                           }

                           safeThis->refreshFromTrack();
                           safeThis->notifyListChanged();
                           if (replacement != nullptr && safeThis->onOpenPluginEditor)
                               safeThis->onOpenPluginEditor(*replacement);
                       });
}

void ChannelStripComponent::replaceFxWithQuickMatch(te::Plugin::Ptr plugin, const juce::String& query)
{
    if (edit == nullptr || plugin == nullptr || query.trim().isEmpty())
        return;

    const auto vst = pluginHost.getAvailableEffects();
    const auto match = findQuickFxMatch(query, vst);
    if (match.xmlType.isEmpty() && match.vstIndex < 0) {
        const auto message = "There is no effect named \"" + query.trim() + "\".";
        if (onNotice)
            onNotice(message);
        else
            juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                             .withIconType(juce::MessageBoxIconType::InfoIcon)
                                             .withTitle("No effect found")
                                             .withMessage(message)
                                             .withButton("OK", 1),
                                         nullptr);
        return;
    }

    // In-place swap at the old slot, sharing one undo transaction, as the Replace submenu does
    auto* list = getActivePluginList();
    const int existingIdx = (list != nullptr) ? list->indexOf(plugin.get()) : -1;
    edit->getUndoManager().beginNewTransaction("Replace Effect");

    const int targetIdx = (existingIdx >= 0) ? existingIdx : getPreFaderInsertIndex();
    te::Plugin::Ptr replacement;
    if (match.xmlType.isNotEmpty()) {
        const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, match.xmlType);
        replacement = insertPluginWithoutTransaction(state, targetIdx);
        applyQuickMatchInitialParam(replacement.get(), match);
    } else {
        const auto& desc = vst.getReference(match.vstIndex);
        const bool blocked = (desc.isInstrument && masterStrip)
                             || (desc.fileOrIdentifier.isNotEmpty()
                                 && pluginHost.isFileBlacklisted(juce::File(desc.fileOrIdentifier)));
        if (!blocked) {
            const auto state = te::ExternalPlugin::create(edit->engine, desc);
            replacement = insertPluginWithoutTransaction(state, targetIdx);
        }
    }

    if (replacement != nullptr) {
        if (edit != nullptr)
            PluginHostManager::cleanupSidechainForDeletedPlugin(*edit, *plugin);
        plugin->deleteFromParent();
    }

    refreshFromTrack();
    notifyListChanged();
    if (replacement != nullptr && onOpenPluginEditor)
        onOpenPluginEditor(*replacement);
}

namespace {

struct BusEffectSpec {
    const char* name;
    const char* menuName;
    const char* pluginXmlType;
    const char* presetName;
    bool isReverb;
};

const std::array<BusEffectSpec, ChannelStripComponent::kBusEffectCount> kBusEffects { {
    { "Room", "Room Reverb", StudioReverbPlugin::xmlTypeName, "Room for a Bus", true },
    { "Plate", "Plate Reverb", StudioReverbPlugin::xmlTypeName, "Plate for a Bus", true },
    { "Tape Delay", "Tape Delay", TapeDelayPlugin::xmlTypeName, "Delay for a Bus", false }
} };

/** Which of those a bus was made with, so a menu offers it once, whatever it is called by now. */
const juce::Identifier kBusEffectProp { "kantusBusEffect" };

} // namespace

te::AudioTrack* ChannelStripComponent::findEffectBus(te::Edit& edit, int effect)
{
    if (juce::isPositiveAndBelow(effect, kBusEffectCount))
        for (auto* track : te::getAudioTracks(edit))
            if (track != nullptr && ProjectController::isAuxBusTrack(*track)
                && static_cast<int>(track->state.getProperty(kBusEffectProp, -1)) == effect)
                for (auto* plugin : track->pluginList)
                    if (plugin != nullptr && plugin->getPluginType() == kBusEffects[static_cast<std::size_t>(effect)].pluginXmlType)
                        return track;
    return nullptr;
}

te::AudioTrack* ChannelStripComponent::addBus(te::Edit& edit, ProjectController& controller, int effect)
{
    if (countAuxBusesInUse(edit) >= kMaxAuxBusCount)
        return nullptr;

    const int number = controller.allocateNextAuxBusNumber();
    const bool hasEffect = juce::isPositiveAndBelow(effect, kBusEffectCount);
    const juce::String name = hasEffect ? juce::String(kBusEffects[static_cast<std::size_t>(effect)].name)
                                        : "Bus " + juce::String(number + 1);
    auto* bus = controller.addAuxBusTrack(controller.freeTrackName(name), number);
    if (bus != nullptr && hasEffect)
        addBusEffect(edit, *bus, effect);
    return bus;
}

int ChannelStripComponent::busNumberOf(te::AudioTrack& bus)
{
    const auto numbers = auxBusNumbersOf(bus);
    return numbers.empty() ? -1 : numbers.front();
}

void ChannelStripComponent::addNewBusItems(juce::PopupMenu& menu, te::Edit& edit, int firstId, bool offerExisting)
{
    const bool room = countAuxBusesInUse(edit) < kMaxAuxBusCount;
    for (int effect = 0; effect < kBusEffectCount; ++effect)
        if (offerExisting || findEffectBus(edit, effect) == nullptr)
            menu.addItem(firstId + effect, kBusEffects[static_cast<std::size_t>(effect)].menuName, room);
    menu.addItem(firstId + kBusEffectCount, "Empty Bus", room);
}

void ChannelStripComponent::addBusEffect(te::Edit& edit, te::AudioTrack& bus, int effect)
{
    const auto& spec = kBusEffects[static_cast<std::size_t>(effect)];
    auto* busTrack = &bus;
    bus.state.setProperty(kBusEffectProp, effect, &edit.getUndoManager());
    if (auto plugin = edit.getPluginCache().createNewPlugin(spec.pluginXmlType, {})) {
        int insertIdx = busTrack->pluginList.size();
        if (auto* ret = busTrack->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>()) {
            const int rIdx = busTrack->pluginList.indexOf(ret);
            if (rIdx >= 0)
                insertIdx = rIdx + 1;
        } else if (auto* vol = busTrack->getVolumePlugin()) {
            const int vIdx = busTrack->pluginList.indexOf(vol);
            if (vIdx >= 0)
                insertIdx = vIdx;
        }
        busTrack->pluginList.insertPlugin(plugin, insertIdx, nullptr);

        const auto& presets = BuiltInPluginPresets::getPresets(spec.pluginXmlType);
        for (const auto& preset : presets) {
            if (juce::String(preset.name) == spec.presetName) {
                for (const auto& pv : preset.values) {
                    if (auto param = plugin->getAutomatableParameterByID(pv.paramID))
                        param->setParameter(pv.value, juce::sendNotificationSync);
                }
                break;
            }
        }
        if (spec.isReverb) {
            if (auto dry = plugin->getAutomatableParameterByID("dryPct"))
                dry->setParameter(0.0f, juce::sendNotificationSync);
            if (auto wet = plugin->getAutomatableParameterByID("wetPct"))
                wet->setParameter(100.0f, juce::sendNotificationSync);
        } else {
            if (auto mix = plugin->getAutomatableParameterByID("mix"))
                mix->setParameter(100.0f, juce::sendNotificationSync);
        }
    }
}

juce::PopupMenu ChannelStripComponent::buildSendMenu(int row) const
{
    juce::PopupMenu menu;
    if (edit == nullptr || audioTrack == nullptr)
        return menu;

    const bool summary = isSendSummary(row);
    auto* send = findSend(row);
    const int currentBus = send != nullptr && ! summary ? send->getBusNumber() : -1;
    const auto isTaken = [this, currentBus](int bus) {
        return bus != currentBus && audioTrack->getAuxSendPlugin(bus, te::AuxPosition::byBus) != nullptr;
    };

    // Only buses that are there: a send to one without a strip is heard nowhere.
    const auto addBuses = [&](juce::PopupMenu& target, int firstId, int current) {
        bool any = false;
        for (const auto& entry : getAuxBusMenuEntries()) {
            if (entry.isNewBus || isTaken(entry.busIndex) || ! (entry.hasStrip || entry.busIndex == current)
                || (current < 0 && entry.busIndex == currentBus))
                continue; // a send of its own goes there already
            if (! std::exchange(any, true))
                target.addSectionHeader("Send to");
            target.addItem(firstId + entry.busIndex, entry.hasStrip ? entry.label : entry.label + " (deleted)",
                           entry.hasStrip, entry.busIndex == current);
        }
        target.addSectionHeader("Send to a new bus");
    };
    if (summary) {
        for (int each = row; each < countSends(); ++each)
            menu.addSubMenu(getAuxBusLabel(findSend(each)->getBusNumber()), buildOneSendMenu(each));
    } else {
        addBuses(menu, kAuxBusMenuBaseId, currentBus);
        addNewBusItems(menu, *edit, kNewBusMenuBaseId, false);
    }
    if (send == nullptr)
        return menu;

    juce::PopupMenu another;
    addBuses(another, kFurtherBusMenuBaseId, -1);
    addNewBusItems(another, *edit, kFurtherNewBusMenuBaseId, false);
    menu.addSeparator();
    menu.addSubMenu("Another Send", another);
    if (summary)
        return menu;

    menu.addSeparator();
    const auto own = buildOneSendMenu(row);
    juce::PopupMenu::MenuItemIterator items(own);
    while (items.next())
        menu.addItem(items.getItem());
    return menu;
}

/** How much, where on the strip, and away with it. */
juce::PopupMenu ChannelStripComponent::buildOneSendMenu(int row) const
{
    juce::PopupMenu menu;
    auto* send = findSend(row);
    if (send == nullptr)
        return menu;

    const int base = kSendMenuRowStep * (row + 1);
    menu.addSectionHeader("How much");
    for (int i = 0; i < static_cast<int>(kSendLevels.size()); ++i)
        menu.addItem(base + 1 + i, juce::String(kSendLevels[static_cast<std::size_t>(i)], 1) + " dB");
    menu.addItem(base + kSendMenuMute, "Mute Send", true, send->isMute());
    menu.addSeparator();
    const bool isPre = isAuxSendPreFader(*send);
    menu.addItem(base + kSendMenuPre, "Before the Fader", true, isPre);
    menu.addItem(base + kSendMenuPost, "After the Fader", true, !isPre);
    menu.addSeparator();
    menu.addItem(base + kSendMenuDelete, "Delete Send");
    return menu;
}

void ChannelStripComponent::showSendMenu(int row)
{
    if (edit == nullptr || audioTrack == nullptr)
        return;

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    buildSendMenu(row).showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                                     [safeThis, row, track = audioTrack->itemID](int result) {
                                         // The strip may show another track by now.
                                         if (safeThis != nullptr && result != 0 && safeThis->audioTrack != nullptr
                                             && safeThis->audioTrack->itemID == track)
                                             safeThis->applySendMenu(row, result);
                                     });
}

void ChannelStripComponent::applySendMenu(int row, int result)
{
    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr)
        return;

    if (result >= kSendMenuRowStep) {
        row = result / kSendMenuRowStep - 1;
        const int item = result % kSendMenuRowStep;
        auto* send = findSend(row);
        if (send == nullptr)
            return;

        if (item == kSendMenuPre || item == kSendMenuPost) {
            if ((item == kSendMenuPre) != isAuxSendPreFader(*send))
                toggleSendPrePost(row);
            return;
        }
        if (item == kSendMenuDelete) {
            edit->getUndoManager().beginNewTransaction("Delete Send");
            PluginHostManager::cleanupSidechainForDeletedPlugin(*edit, *send);
            send->deleteFromParent();
            refreshFromTrack();
            notifyListChanged();
            return;
        }
        if (item == kSendMenuMute) {
            edit->getUndoManager().beginNewTransaction("Mute Send");
            send->setMute(! send->isMute());
        } else if (juce::isPositiveAndBelow(item - 1, static_cast<int>(kSendLevels.size()))) {
            edit->getUndoManager().beginNewTransaction("Set Send Level");
            projectController.setAuxSendGainDb(*send, static_cast<float>(kSendLevels[static_cast<std::size_t>(item - 1)]));
        }
        refreshFromTrack();
        notifyValueChanged();
        return;
    }

    const auto isIn = [result](int first, int count) { return result >= first && result < first + count; };
    if (isIn(kNewBusMenuBaseId, kBusEffectCount + 1)) {
        sendToNewBus(result - kNewBusMenuBaseId, row);
        return;
    }
    if (isIn(kFurtherNewBusMenuBaseId, kBusEffectCount + 1)) {
        sendToNewBus(result - kFurtherNewBusMenuBaseId);
        return;
    }

    const bool further = isIn(kFurtherBusMenuBaseId, kMaxAuxBusCount);
    if (! further && ! isIn(kAuxBusMenuBaseId, kMaxAuxBusCount))
        return;
    edit->getUndoManager().beginNewTransaction("Send to Bus");
    if (auto* send = further ? nullptr : findSend(row))
        send->busNumber = result - kAuxBusMenuBaseId;
    else
        projectController.addSend(*track, result - (further ? kFurtherBusMenuBaseId : kAuxBusMenuBaseId), -6.0f);
    refreshFromTrack();
    notifyListChanged();
}

void ChannelStripComponent::sendToNewBus(int effect, int row)
{
    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr)
        return;

    {
        undo::beginBatchTransaction(*edit, "Send to Bus");
        undo::BatchScope batch; // the bus, its effect and the send are one step
        auto* bus = addBus(*edit, projectController, effect);
        if (bus == nullptr)
            return;
        if (auto* send = row >= 0 ? findSend(row) : nullptr)
            send->busNumber = busNumberOf(*bus);
        else
            projectController.addSend(*track, busNumberOf(*bus), effect < kBusEffectCount ? -12.0f : -6.0f);
    }
    refreshFromTrack();
    notifyListChanged();
}

void ChannelStripComponent::toggleSendPrePost(int row)
{
    auto* track = audioTrack.get();
    if (track == nullptr)
        return;

    auto* send = findSend(row);
    auto* vol = track->getVolumePlugin();
    if (send == nullptr || vol == nullptr)
        return;

    if (edit != nullptr)
        edit->getUndoManager().beginNewTransaction("Send Before or After the Fader");

    const bool currentlyPre = isAuxSendPreFader(*send);
    te::Plugin::Ptr sendRef(send);
    sendRef->removeFromParent();

    const int volIdx = track->pluginList.indexOf(vol);
    if (volIdx >= 0) {
        const int targetIdx = currentlyPre ? (volIdx + 1) : volIdx;
        track->pluginList.insertPlugin(sendRef, targetIdx, nullptr);
    } else {
        track->pluginList.insertPlugin(sendRef, -1, nullptr);
    }

    refreshFromTrack();
    notifyListChanged();
}

juce::PopupMenu ChannelStripComponent::buildSidechainMenu() const
{
    juce::PopupMenu menu;
    auto* target = findSidechainTarget();

    if (edit == nullptr || target == nullptr)
        return menu;

    const auto currentId = PluginHostManager::getPluginSidechainSourceId(*target);
    const bool pre = PluginHostManager::isPluginSidechainPreFader(*target);

    menu.addSectionHeader("Sidechain");
    menu.addItem(kSidechainNoneMenuId, "None", true, currentId.isEmpty());
    menu.addSeparator();

    const auto sources = PluginHostManager::getSidechainSources(*edit, *target);

    for (std::size_t i = 0; i < sources.size(); ++i)
        menu.addItem(kSidechainSourceMenuBaseId + static_cast<int>(i), sources[i].name, true,
                     sources[i].trackId == currentId);

    if (! currentId.isEmpty()) {
        menu.addSeparator();
        menu.addSectionHeader("Take the sound");
        menu.addItem(kSidechainPostMenuId, "After the Fader", true, ! pre);
        menu.addItem(kSidechainPreMenuId, "Before the Fader", true, pre);
    }

    return menu;
}

juce::PopupMenu ChannelStripComponent::buildSidechainMenuForTests()
{
    return buildSidechainMenu();
}

void ChannelStripComponent::showSidechainMenu()
{
    auto* target = findSidechainTarget();

    if (edit == nullptr || target == nullptr)
        return;

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);

    buildSidechainMenu().showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                                       [safeThis](int result) {
                                           if (safeThis == nullptr || result == 0)
                                               return;
                                           safeThis->handleSidechainMenuResult(result);
                                       });
}

bool ChannelStripComponent::handleSidechainMenuResult(int result)
{
    auto* target = findSidechainTarget();

    if (edit == nullptr || target == nullptr)
        return false;

    if (result == kSidechainNoneMenuId) {
        clearSidechainSource();
        return true;
    }

    if (result == kSidechainPostMenuId) {
        applySidechainSource(juce::String(), false);
        return true;
    }

    if (result == kSidechainPreMenuId) {
        applySidechainSource(juce::String(), true);
        return true;
    }

    const auto sources = PluginHostManager::getSidechainSources(*edit, *target);
    const int index = result - kSidechainSourceMenuBaseId;

    if (index >= 0 && index < static_cast<int>(sources.size())) {
        applySidechainSource(sources[static_cast<std::size_t>(index)].trackId,
                             PluginHostManager::isPluginSidechainPreFader(*target));
        return true;
    }

    return false;
}

void ChannelStripComponent::applySidechainSource(const juce::String& idOrName, bool preFader)
{
    auto* target = findSidechainTarget();

    if (edit == nullptr || target == nullptr)
        return;

    auto sourceId = idOrName;

    if (sourceId.isEmpty())
        sourceId = PluginHostManager::getPluginSidechainSourceId(*target);

    if (sourceId.isEmpty())
        return;

    juce::String error;

    if (! PluginHostManager::setPluginSidechainSource(*edit, *target, sourceId, preFader, &error)) {
        if (onNotice)
            onNotice(error.isNotEmpty() ? error : juce::String("The sidechain could not be set."));
        return;
    }

    refreshFromTrack();
    notifyValueChanged();
}

void ChannelStripComponent::clearSidechainSource()
{
    auto* target = findSidechainTarget();

    if (edit == nullptr || target == nullptr)
        return;

    PluginHostManager::clearPluginSidechainSource(*edit, *target);
    refreshFromTrack();
    notifyValueChanged();
}

void ChannelStripComponent::selectSidechainSourceForTest(const juce::String& idOrName, bool preFader)
{
    applySidechainSource(idOrName, preFader);
}

void ChannelStripComponent::clearSidechainSourceForTest()
{
    clearSidechainSource();
}

void ChannelStripComponent::showOutputRoutingMenu()
{    auto* track = audioTrack.get();
    if (edit == nullptr || track == nullptr)
        return;

    juce::PopupMenu menu;
    menu.addSectionHeader("Goes to");

    auto& out = track->getOutput();
    auto* currentDestTrack = out.getDestinationTrack();
    menu.addItem(1, "Stereo Out", true, currentDestTrack == nullptr && out.usesDefaultAudioOut());

    std::vector<te::SafeSelectable<te::AudioTrack>> busTracks;
    for (auto* candidate : te::getAudioTracks(*edit)) {
        if (candidate == nullptr || candidate == track)
            continue;
        if (PluginHostManager::isSidechainKeyBus(*candidate))
            continue;
        if (!ProjectController::isAuxBusTrack(*candidate))
            continue;
        if (candidate->getOutput().feedsInto(track))
            continue;
        const int idx = static_cast<int>(busTracks.size());
        busTracks.emplace_back(candidate);
        const auto busNumbers = auxBusNumbersOf(*candidate);
        const juce::String busLabel = (busNumbers.empty() || busNumbers.front() < 0)
                                          ? candidate->getName()
                                          : auxBusLabelFor(busNumbers.front(), candidate->getName());
        menu.addItem(kAuxBusMenuBaseId + idx, busLabel, true, candidate == currentDestTrack);
    }

    menu.addSeparator();
    menu.addSectionHeader("To a new bus");
    menu.addItem(kNewAuxBusMenuId, "New Bus", countAuxBusesInUse(*edit) < kMaxAuxBusCount);

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    const te::Edit* expectedEdit = edit;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, expectedEdit, busTracks](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr
                               || safeThis->edit != expectedEdit)
                               return;
                           auto* safeTrack = safeThis->audioTrack.get();
                           if (safeTrack == nullptr)
                               return;

                           undo::beginBatchTransaction(*safeThis->edit, "Change Output");
                           undo::BatchScope batch;

                           if (result == 1) {
                               safeTrack->getOutput().setOutputToDefaultDevice(false);
                           } else if (result >= 100 && result < 100 + static_cast<int>(busTracks.size())) {
                               if (auto* dest = busTracks[static_cast<std::size_t>(result - 100)].get())
                                   safeTrack->getOutput().setOutputToTrack(dest);
                           } else if (result == kNewAuxBusMenuId) {
                               int busIdx = -1;
                               if (auto* bus = createNextAuxBus(*safeThis->edit, safeThis->projectController, busIdx))
                                   safeTrack->getOutput().setOutputToTrack(bus);
                           }

                           safeThis->refreshFromTrack();
                           safeThis->notifyListChanged();
                       });
}

bool ChannelStripComponent::isTrackArmed() const
{
    auto* track = audioTrack.get();
    if (track == nullptr)
        return false;
    return projectController.isTrackArmed(*track);
}

bool ChannelStripComponent::isPlayerStrip() const
{
    auto* track = masterStrip ? nullptr : audioTrack.get();
    return track != nullptr && komites::KomitesController::isPlayerTrack(*track);
}

bool ChannelStripComponent::isTrackMonitoring() const
{
    auto* track = audioTrack.get();
    if (track == nullptr)
        return false;
    return projectController.isTrackMonitoring(*track);
}

void ChannelStripComponent::toggleRecordArm()
{
    auto* track = audioTrack.get();
    if (updatingControls || edit == nullptr || track == nullptr)
        return;

    edit->getUndoManager().beginNewTransaction("Ready to Record");
    projectController.setTrackArmed(*track, recordBtn->getToggleState());
    refreshFromTrack();
    notifyValueChanged();
}

void ChannelStripComponent::toggleInputMonitor()
{
    auto* track = audioTrack.get();
    if (updatingControls || edit == nullptr || track == nullptr)
        return;

    edit->getUndoManager().beginNewTransaction(isPlayerStrip() ? (monitorBtn->getToggleState() ? "Play Live" : "Play the Takes")
                                                             : "Hear the Input");
    projectController.setTrackMonitoring(*track, monitorBtn->getToggleState());
    refreshFromTrack();
    notifyValueChanged();
}

void ChannelStripComponent::toggleMute()
{
    te::Track* target = getRepresentedTrack();
    if (updatingControls || target == nullptr)
        return;

    // Requested by ProjectController so the change lands in the undo history with a label.
    projectController.setTrackMuted(*target, muteBtn->getToggleState());
    refreshFromTrack();
    notifyValueChanged();
}

void ChannelStripComponent::toggleSolo()
{
    te::Track* target = getRepresentedTrack();
    if (updatingControls || target == nullptr)
        return;

    projectController.setTrackSoloed(*target, soloBtn->getToggleState());
    refreshFromTrack();
    notifyValueChanged();
}

juce::String ChannelStripComponent::patchDisplayNameForSfz(const juce::File& sfzFile) const
{
    const auto key = sfzFile.getFullPathName();
    if (sfzDisplayNameCache.contains (key))
        return sfzDisplayNameCache[key];

    juce::String displayName = sfzFile.getFileNameWithoutExtension();
    auto& library = PatchLibrary::shared();
    library.refresh();

    for (const auto& patch : library.allPatches()) {
        if (patch.preferredKind != "sfz" || patch.preferredRelPath.isEmpty())
            continue;

        // Through the alias table, as loading does: a kit can sit at a legacy path.
        const auto preferred = PatchLibrary::resolvePreferredInstrument(patch);
        if (preferred == sfzFile) {
            displayName = patch.name;
            break;
        }
    }

    sfzDisplayNameCache.set (key, displayName);
    return displayName;
}

juce::String ChannelStripComponent::getInputOrInstrumentLabel() const
{
    if (masterStrip)
        return {};

    if (folderTrack.get() != nullptr)
        return "Group";

    auto* track = audioTrack.get();
    if (track == nullptr || edit == nullptr)
        return "No Input";

    const auto kind = classifyTrack(*track);
    if (kind == TrackKind::bus) {
        if (auto* ret = track->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>())
            return "Bus " + juce::String(ret->busNumber.get() + 1);
        return "Bus in";
    }

    if (kind == TrackKind::midi) {
        if (auto* inst = findTrackInstrument()) {
            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(inst)) {
                if (const auto preset = starter->getLoadedSf2PresetName(); preset.isNotEmpty())
                    return preset;
                if (starter->isSfzLoaded()) {
                    const auto samples = starter->getLoadedSfzFile();
                    const auto name = PatchLibrary::soundNameOnTrack(*track, samples);
                    return name.isNotEmpty() ? name : patchDisplayNameForSfz(samples);
                }
                if (starter->isSfzMissing()) {
                    const juce::File missing(starter->getSfzPath());
                    return "Missing: " + missing.getFileName();
                }
                if (starter->isBankLoading())
                    return "Loading...";
                const auto presets = StarterInstrumentPlugin::getPresetNames();
                const int idx = starter->getPreset();
                if (idx >= 0 && idx < presets.size())
                    return presets[idx];
            }
            return inst->getShortName(14);
        }
        return "+ Instrument";
    }

    // Audio tracks show their hardware input the way Logic does. "(n/a)" marks an input the
    // current device layout cannot give this track (missing channel, or the pair is in use the
    // other way by another track).
    // Bindings only exist while Tracktion has a playback context (stopped with nothing armed or
    // monitored, it has none); without one there is nothing to judge, and Record rebinds first.
    const auto input = projectController.getTrackInput(*track);
    auto label = ProjectController::describeTrackInput(input);
    if (! input.isNone() && edit->getTransport().isPlayContextActive()
        && ! projectController.isTrackInputBound(*track)
        && projectController.getHardwareInputChannelCount() > 0)
        label << " (n/a)";
    return label;
}

juce::String ChannelStripComponent::getOutputLabel() const
{
    if (masterStrip)
        return {};
    auto* track = audioTrack.get();
    if (track == nullptr)
        return "Stereo Out";

    auto& out = track->getOutput();
    if (auto* dest = out.getDestinationTrack()) {
        return dest->getName();
    }
    if (out.usesDefaultAudioOut())
        return "Stereo Out";
    return out.getOutputName().isNotEmpty() ? out.getOutputName() : "Stereo Out";
}

juce::String ChannelStripComponent::getSendLabel(int row) const
{
    auto* send = findSend(row);
    if (send == nullptr)
        return "+ Send";
    // No room for the rest: the last row says how many there are, and its menu has them.
    if (isSendSummary(row))
        return juce::String(countSends() - row) + " sends";

    // The ring beside it shows how much; the level itself is there while it is dragged and in the tooltip.
    for (auto* bus : te::getAudioTracks(*edit))
        if (bus != nullptr && ProjectController::isAuxBusTrack(*bus) && busNumberOf(*bus) == send->getBusNumber())
            return bus->getName();
    return "Bus " + juce::String(send->getBusNumber() + 1);
}

juce::String ChannelStripComponent::automationModeLabel() const
{
    auto* track = audioTrack.get();
    if (masterStrip || edit == nullptr || track == nullptr)
        return {};

    switch (AutomationController(*edit).getTrackMode(*track)) {
        case AutomationController::Mode::off: return {};
        case AutomationController::Mode::read: return "Read";
        case AutomationController::Mode::touch: return "Touch";
        case AutomationController::Mode::latch: return "Latch";
        case AutomationController::Mode::write: return "Write";
    }
    return {};
}

juce::String ChannelStripComponent::getTooltip()
{
    return getTooltipAt(getMouseXYRelative());
}

juce::String ChannelStripComponent::getTooltipAt(juce::Point<int> position) const
{
    if (!layout.automationPillRect.isEmpty() && layout.automationPillRect.contains(position)) {
        const auto modeText = automationModeLabel();
        if (modeText.isNotEmpty())
            return "Automation: " + modeText + ". Click to change.";
    }

    // A name cut to fit shows its full text here
    if (getNameEditorBounds().contains(position) && isStripTitleCut())
        return getStripTitle();

    const auto zone = hitTestZone(position);

    if (zone == HoverZone::inputFormat) {
        const auto* track = audioTrack.get();
        if (track == nullptr)
            return {};
        const auto input = projectController.getTrackInput(*track);
        if (input.isNone())
            return "No input. Click for Input 1; hold to choose mono or stereo.";
        return "Input: " + juce::String(input.stereo ? "Stereo" : "Mono")
               + " (" + ProjectController::describeTrackInput(input)
               + "). Click for mono or stereo; hold to choose left or right.";
    }

    if (zone == HoverZone::inputSlot) {
        return "Input: " + getInputOrInstrumentLabel() + ". Click to choose another.";
    }

    if (zone == HoverZone::eqThumb)
        return "EQ. Click to open it.";

    if (zone >= HoverZone::fxSlot0 && zone <= HoverZone::fxSlot3)
        return getFxSlotTooltip(static_cast<int>(zone) - static_cast<int>(HoverZone::fxSlot0));

    if (zone == HoverZone::addFx)
        return static_cast<int>(collectInsertEffects().size()) > layout.visibleFxSlots
                   ? "Show every effect on this track." : "Add an effect.";

    const int sendRow = sendRowAt(position);
    if (zone == HoverZone::sendPrePost) {
        auto* send = findSend(sendRow);
        if (send == nullptr)
            return {};
        return isAuxSendPreFader(*send) ? "The fader does not change this send. Click so it does."
                                        : "This send follows the fader. Click so it does not.";
    }

    if (zone == HoverZone::sendSlot || zone == HoverZone::sendRing) {
        auto* send = findSend(sendRow);
        if (send == nullptr)
            return "Send some of this track to a bus with a reverb or an echo, which several tracks can share.";
        if (isSendSummary(sendRow)) {
            juce::StringArray all;
            for (int each = sendRow; each < countSends(); ++each)
                all.add(getAuxBusLabel(findSend(each)->getBusNumber()) + " " + formatSendLevelDb(findSend(each)->getGainDb()));
            return "Sends to " + all.joinIntoString(", ") + ". Click to change them. A taller strip shows each.";
        }

        return "Send to " + getAuxBusLabel(send->getBusNumber()) + ": "
               + formatSendLevelDb(send->getGainDb()) + (send->isMute() ? ", muted" : "")
               + ". Drag to change it, double-click for -6 dB.";
    }

    if (zone == HoverZone::sidechainSlot) {
        auto* target = findSidechainTarget();

        if (target == nullptr)
            return {};

        if (PluginHostManager::getPluginSidechainSourceName(*target).isEmpty())
            return "Click to let this effect listen to another track.";

        return "This effect listens to " + PluginHostManager::getPluginSidechainSourceName(*target)
               + (PluginHostManager::isPluginSidechainPreFader(*target) ? ", before the fader."
                                                                         : ", after the fader.")
               + " Click to change.";
    }

    if (zone == HoverZone::outputSlot) {
        return "Output: " + getOutputLabel() + ".";
    }

    if (zone == HoverZone::meterWell) {
        if (clipLatched && masterStrip && hasSafetyLimiter())
            return "Too loud: the safety limiter is holding the peaks down. Turn some tracks down. Click to clear.";
        if (clipLatched && ! masterStrip)
            return "It went over 0 dB. That is fine as long as Stereo Out stays clear. Click to clear.";
        return clipLatched ? "It went over 0 dB. Click to clear." : "The loudest peak. Click to clear it.";
    }

    return {};
}

juce::String ChannelStripComponent::getStripTitle() const
{
    if (masterStrip)
        return "Stereo Out";

    if (auto* folder = folderTrack.get())
        return folder->getName();

    auto* track = audioTrack.get();
    return track != nullptr ? track->getName() : juce::String("No track");
}

bool ChannelStripComponent::isStripTitleCut() const
{
    const auto font = laf.makeFont(norma::core::text::label);
    return text_fit::isCut(getStripTitle(), font, static_cast<float>(getNameEditorBounds().getWidth()));
}

juce::String ChannelStripComponent::getStripTitleDrawnForTest() const
{
    const auto font = laf.makeFont(norma::core::text::label);
    return text_fit::middleEllipsis(getStripTitle(), font, static_cast<float>(getNameEditorBounds().getWidth()));
}

bool ChannelStripComponent::isNameKeyboardStopForTest() const
{
    return nameFocusStop != nullptr && nameFocusStop->isVisible() && nameFocusStop->getWantsKeyboardFocus();
}

bool ChannelStripComponent::isFxSlotKeyboardStopForTest(int slotIdx) const
{
    const auto& stop = fxFocusStops[static_cast<std::size_t>(slotIdx)];
    return stop != nullptr && stop->isVisible() && stop->getWantsKeyboardFocus();
}

int ChannelStripComponent::meterBandForTest(float db) noexcept
{
    const float level = dbToMeterNormalized(db);
    if (level > kMeterClipThreshold)
        return 2;
    if (level > kMeterWarnThreshold)
        return 1;
    return 0;
}

juce::PopupMenu ChannelStripComponent::buildFxListMenuForTests()
{
    return buildFxListMenu(pluginHost.getAvailableEffects());
}

juce::PopupMenu ChannelStripComponent::buildFxContextMenuForTests(te::Plugin& plugin)
{
    return buildFxContextMenu(plugin, pluginHost.getAvailableEffects());
}

juce::PopupMenu ChannelStripComponent::buildReplaceFxMenuForTests()
{
    return buildReplaceFxMenu(pluginHost.getAvailableEffects());
}

juce::PopupMenu ChannelStripComponent::buildFxListMenuForTests(const juce::Array<juce::PluginDescription>& vstFx)
{
    return buildFxListMenu(vstFx);
}

juce::PopupMenu ChannelStripComponent::buildReplaceFxMenuForTests(const juce::Array<juce::PluginDescription>& vstFx)
{
    return buildReplaceFxMenu(vstFx);
}

int ChannelStripComponent::resolveVstEffectChoiceForTest(int menuId, int vstCount) const noexcept
{
    return vstEffectIndexForChoice(menuId, vstCount);
}

bool ChannelStripComponent::isCompactFxMenuChoiceForTest(int menuId) const noexcept
{
    return isCompactFxMenuChoice(menuId);
}

void ChannelStripComponent::beginPanDragForTest()
{
    if (panSlider.onDragStart)
        panSlider.onDragStart();
}

void ChannelStripComponent::setPanValueForTest(float value)
{
    panSlider.setValue(static_cast<double>(value), juce::sendNotificationSync);
}

void ChannelStripComponent::endPanDragForTest()
{
    if (panSlider.onDragEnd)
        panSlider.onDragEnd();
}

juce::StringArray ChannelStripComponent::buildSearchFxMatchesForTest(const juce::String& query)
{
    juce::StringArray names;
    for (const auto& match : findQuickFxMatches(query, pluginHost.getAvailableEffects(), kMaxSearchFxRows))
        names.add(match.name);
    return names;
}

} // namespace kantus
