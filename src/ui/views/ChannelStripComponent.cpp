#include "ui/views/ChannelStripComponent.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <algorithm>
#include <cmath>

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
constexpr int kNumAuxBuses = 4;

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

float dbToMeterNormalized(float db) noexcept
{
    if (db <= -60.0f)
        return 0.0f;
    // Map -60 dB .. +6 dB to 0.0 .. 1.0 smoothly
    return std::clamp((db + 60.0f) / 66.0f, 0.0f, 1.0f);
}

bool isInternalUtilityPlugin(const te::Plugin* plugin) noexcept
{
    if (plugin == nullptr)
        return true;

    return dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::LevelMeterPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxSendPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxReturnPlugin*>(plugin) != nullptr;
}

} // namespace

//==============================================================================
// SemanticToggleButton (R / I / M / S with guaranteed Norma contrast & >=24px)
//==============================================================================

class ChannelStripComponent::SemanticToggleButton final : public juce::Button {
public:
    SemanticToggleButton(const juce::String& glyph,
                         NormaLookAndFeel& lookAndFeel,
                         std::uint32_t activeBgToken,
                         std::uint32_t activeFgToken)
        : juce::Button(glyph),
          laf(lookAndFeel),
          activeBg(activeBgToken),
          activeFg(activeFgToken)
    {
        setClickingTogglesState(true);
        setWantsKeyboardFocus(false);
    }

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto& t = laf.theme();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float r = norma::core::radius::xs;
        const bool toggledOn = getToggleState();

        g.setColour(NormaLookAndFeel::colour(toggledOn ? activeBg : t.surface_raised));
        g.fillRoundedRectangle(bounds, r);

        if (shouldDrawButtonAsDown) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(bounds, r);
        } else if (shouldDrawButtonAsHighlighted) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(bounds, r);
        }

        const auto borderCol = hasKeyboardFocus(true)
                                   ? NormaLookAndFeel::colour(t.line_ring)
                                   : NormaLookAndFeel::colour(t.line_edge).withAlpha(toggledOn ? 0.90f : 0.45f);
        g.setColour(borderCol);
        g.drawRoundedRectangle(bounds, r, hasKeyboardFocus(true) ? norma::core::focus::width : norma::core::border::width);

        const std::uint32_t fgToken = !isEnabled()
                                          ? t.text_disabled
                                          : (toggledOn ? activeFg
                                                       : (shouldDrawButtonAsHighlighted ? t.text_primary : t.text_secondary));
        g.setColour(NormaLookAndFeel::colour(fgToken));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText(getName(), getLocalBounds(), juce::Justification::centred, 1);
    }

private:
    NormaLookAndFeel& laf;
    std::uint32_t activeBg = 0;
    std::uint32_t activeFg = 0;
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
      masterStrip(isMasterStrip)
{
    setLookAndFeel(&laf);

    const auto& t = laf.theme();
    const auto& d = laf.daw();

    recordBtn = std::make_unique<SemanticToggleButton>("R", laf, d.record, t.accent_onFill);
    monitorBtn = std::make_unique<SemanticToggleButton>("I", laf, d.monitor, t.solid_onFill);
    muteBtn = std::make_unique<SemanticToggleButton>("M", laf, d.mute, t.accent_onFill);
    soloBtn = std::make_unique<SemanticToggleButton>("S", laf, d.solo, t.solid_onFill);

    recordBtn->setTooltip("Record Arm");
    monitorBtn->setTooltip("Input Monitoring");
    muteBtn->setTooltip("Mute Track");
    soloBtn->setTooltip("Solo Track");

    recordBtn->onClick = [this] { toggleRecordArm(); };
    monitorBtn->onClick = [this] { toggleInputMonitor(); };
    muteBtn->onClick = [this] { toggleMute(); };
    soloBtn->onClick = [this] { toggleSolo(); };

    for (auto* btn : { recordBtn.get(), monitorBtn.get(), muteBtn.get(), soloBtn.get() }) {
        if (masterStrip)
            addChildComponent(btn);
        else
            addAndMakeVisible(btn);
    }

    panSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    panSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    panSlider.setRange(-1.0, 1.0, 0.01);
    panSlider.setDoubleClickReturnValue(true, 0.0);
    panSlider.setWantsKeyboardFocus(false);
    panSlider.setTooltip("Stereo Pan (-64 to +64, double-click for Center)");
    panSlider.onValueChange = [this] {
        if (updatingControls)
            return;
        const float panVal = static_cast<float>(panSlider.getValue());
        if (masterStrip) {
            if (edit != nullptr)
                edit->setMasterPanPos(panVal);
        } else if (auto* vol = getActiveVolumePlugin()) {
            vol->setPan(panVal);
        }
        if (onTrackStateChanged)
            onTrackStateChanged();
        repaint(layout.panRowRect);
    };
    addAndMakeVisible(panSlider);

    volumeSlider.setSliderStyle(juce::Slider::LinearVertical);
    volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.setRange(0.0, 1.0, 0.002);
    volumeSlider.setDoubleClickReturnValue(true, static_cast<double>(te::decibelsToVolumeFaderPosition(0.0f)));
    volumeSlider.setWantsKeyboardFocus(false);
    volumeSlider.setTooltip("Channel Volume Fader (double-click for 0.0 dB)");
    volumeSlider.onValueChange = [this] {
        if (updatingControls)
            return;
        const float pos = std::clamp(static_cast<float>(volumeSlider.getValue()), 0.0f, 1.0f);
        if (masterStrip) {
            if (edit != nullptr)
                edit->setMasterVolumeSliderPos(pos);
        } else if (auto* vol = getActiveVolumePlugin()) {
            vol->setSliderPos(pos);
        }
        if (onTrackStateChanged)
            onTrackStateChanged();
        repaint(layout.dbRect);
    };
    addAndMakeVisible(volumeSlider);

    refreshFromTrack();
}

ChannelStripComponent::~ChannelStripComponent()
{
    detachLevelMeasurer();
    setLookAndFeel(nullptr);
}

ChannelStripComponent::TrackKind ChannelStripComponent::classifyTrack(const te::AudioTrack& track)
{
    if (ProjectController::isAuxBusTrack(track))
        return TrackKind::bus;
    if (ProjectController::isMidiTrack(track))
        return TrackKind::midi;
    return TrackKind::audio;
}

void ChannelStripComponent::setTrack(te::AudioTrack* track)
{
    if (masterStrip)
        return;

    if (audioTrack != track) {
        detachLevelMeasurer();
        audioTrack = track;
        attachLevelMeasurer();
    }

    refreshFromTrack();
}

void ChannelStripComponent::setEdit(te::Edit& newEdit)
{
    detachLevelMeasurer();
    edit = &newEdit;
    if (!masterStrip)
        audioTrack = nullptr;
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
    if (masterStrip || audioTrack == nullptr)
        return;

    if (auto* meterPlugin = audioTrack->getLevelMeterPlugin()) {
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

void ChannelStripComponent::setMeterLevels(float peakL, float peakR, float gainReductionDb)
{
    float liveL = std::clamp(peakL, 0.0f, 1.0f);
    float liveR = std::clamp(peakR, 0.0f, 1.0f);

    if (!masterStrip && attachedMeasurer != nullptr) {
        const auto ch0 = measurerClient.getAndClearAudioLevel(0);
        const auto ch1 = measurerClient.getAndClearAudioLevel(1);
        const float trackL = dbToMeterNormalized(ch0.dB);
        const float trackR = (measurerClient.getNumChannelsUsed() > 1)
                                 ? dbToMeterNormalized(ch1.dB)
                                 : trackL;
        liveL = std::max(liveL, trackL);
        liveR = std::max(liveR, trackR);
    }

    float liveGr = std::abs(gainReductionDb);
    if (auto* dyn = findChannelDynamics()) {
        if (dyn->isEnabled())
            liveGr = std::max(liveGr, std::abs(dyn->getGainReductionDb()));
    }

    const bool changed = (std::abs(liveL - meterPeakL) > 0.004f)
                         || (std::abs(liveR - meterPeakR) > 0.004f)
                         || (std::abs(liveGr - meterGainReductionDb) > 0.05f);

    meterPeakL = liveL;
    meterPeakR = liveR;
    meterGainReductionDb = liveGr;

    if (changed) {
        repaint(layout.stereoMeterRect.getUnion(layout.grBarRect));
    }
}

void ChannelStripComponent::refreshFromTrack()
{
    updatingControls = true;

    if (auto* vol = getActiveVolumePlugin()) {
        volumeSlider.setValue(std::clamp(vol->getSliderPos(), 0.0f, 1.0f), juce::dontSendNotification);
        panSlider.setValue(std::clamp(vol->getPan(), -1.0f, 1.0f), juce::dontSendNotification);
    } else {
        volumeSlider.setValue(te::decibelsToVolumeFaderPosition(0.0f), juce::dontSendNotification);
        panSlider.setValue(0.0, juce::dontSendNotification);
    }

    if (!masterStrip) {
        const bool hasTrack = (audioTrack != nullptr);
        const bool isBus = hasTrack && ProjectController::isAuxBusTrack(*audioTrack);

        recordBtn->setEnabled(hasTrack && !isBus);
        monitorBtn->setEnabled(hasTrack && !isBus);
        muteBtn->setEnabled(hasTrack);
        soloBtn->setEnabled(hasTrack);

        recordBtn->setToggleState(hasTrack && !isBus && isTrackArmed(), juce::dontSendNotification);
        monitorBtn->setToggleState(hasTrack && !isBus && isTrackMonitoring(), juce::dontSendNotification);
        muteBtn->setToggleState(hasTrack && audioTrack->isMuted(false), juce::dontSendNotification);
        soloBtn->setToggleState(hasTrack && audioTrack->isSolo(false), juce::dontSendNotification);
    }

    updatingControls = false;
    repaint();
}

te::PluginList* ChannelStripComponent::getActivePluginList() const noexcept
{
    if (masterStrip)
        return (edit != nullptr) ? &edit->getMasterPluginList() : nullptr;

    return (audioTrack != nullptr) ? &audioTrack->pluginList : nullptr;
}

te::VolumeAndPanPlugin* ChannelStripComponent::getActiveVolumePlugin() const noexcept
{
    if (masterStrip) {
        if (edit == nullptr)
            return nullptr;
        return edit->getMasterVolumePlugin().get();
    }

    return (audioTrack != nullptr) ? audioTrack->getVolumePlugin() : nullptr;
}

ChannelEqPlugin* ChannelStripComponent::findChannelEq() const noexcept
{
    if (auto* list = getActivePluginList())
        return list->findFirstPluginOfType<ChannelEqPlugin>();
    return nullptr;
}

ChannelDynamicsPlugin* ChannelStripComponent::findChannelDynamics() const noexcept
{
    if (auto* list = getActivePluginList())
        return list->findFirstPluginOfType<ChannelDynamicsPlugin>();
    return nullptr;
}

te::Plugin* ChannelStripComponent::findTrackInstrument() const noexcept
{
    if (masterStrip || audioTrack == nullptr)
        return nullptr;

    for (auto* p : audioTrack->pluginList) {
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

te::AuxSendPlugin* ChannelStripComponent::findPrimaryAuxSend() const noexcept
{
    if (masterStrip || audioTrack == nullptr)
        return nullptr;

    return audioTrack->getAuxSendPlugin(-1, te::AuxPosition::byBus);
}

bool ChannelStripComponent::isAuxSendPreFader(const te::AuxSendPlugin& send) const noexcept
{
    if (audioTrack == nullptr)
        return false;

    const auto* vol = audioTrack->getVolumePlugin();
    if (vol == nullptr)
        return false;

    const int sendIdx = audioTrack->pluginList.indexOf(&send);
    const int volIdx = audioTrack->pluginList.indexOf(vol);
    return (sendIdx >= 0 && volIdx >= 0 && sendIdx < volIdx);
}

int ChannelStripComponent::getPreFaderInsertIndex() const
{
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

ChannelStripComponent::StripLayout ChannelStripComponent::computeLayout(juce::Rectangle<int> area) const
{
    StripLayout out;
    const int gap2 = px(norma::core::space::s2);
    const int gap4 = px(norma::core::space::s4);
    const int gap6 = px(norma::core::space::s6);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int titleH = px(norma::core::font::lineHeight::md);
    const int fullHeightThreshold = px(norma::core::space::s48 * 10.0f);
    const int medHeightThreshold = px(norma::core::space::s48 * 8.0f);

    const int totalH = area.getHeight();
    const bool isFullMode = (totalH >= fullHeightThreshold);
    const bool isMedMode = (!isFullMode && totalH >= medHeightThreshold);

    const int horizPad = (area.getWidth() < px(norma::core::space::s48 * 2.0f + norma::core::space::s12)) ? gap2 : gap4;
    const int vertGap = isFullMode ? gap4 : gap2;
    auto body = area.reduced(horizPad, vertGap);
    body.removeFromTop(gap4); // Top classification stripe clearance

    out.titleRect = body.removeFromTop(titleH);
    body.removeFromTop(vertGap);

    // Inline EQ Thumbnail (>= 24px tall in every mode)
    const int eqH = isFullMode
                        ? px(norma::core::size::bar)
                        : (isMedMode ? px(norma::core::size::controlLg) : ctrlSm);
    out.eqRect = body.removeFromTop(eqH);
    body.removeFromTop(vertGap);

    // Input / Instrument slot
    out.inputRect = body.removeFromTop(ctrlSm);
    body.removeFromTop(gap2);

    // FX Insert slots (4 + "+ FX" in full mode; 2 + "+ FX" in medium; 1 combined in compact)
    if (isFullMode) {
        out.visibleFxSlots = kMaxVisibleFxSlots;
        out.showSeparateAddFx = true;
        out.showOutputSlot = true;
    } else if (isMedMode) {
        out.visibleFxSlots = 2;
        out.showSeparateAddFx = true;
        out.showOutputSlot = true;
    } else {
        out.visibleFxSlots = 1;
        out.showSeparateAddFx = false;
        out.showOutputSlot = false;
    }

    for (int i = 0; i < out.visibleFxSlots; ++i) {
        out.fxRects[static_cast<std::size_t>(i)] = body.removeFromTop(ctrlSm);
        body.removeFromTop(gap2);
    }

    if (out.showSeparateAddFx) {
        out.addFxRect = body.removeFromTop(ctrlSm);
        body.removeFromTop(vertGap);
    }

    // Aux Sends row (Send slot + Pre/Post toggle button)
    auto sendRow = body.removeFromTop(ctrlSm);
    if (!masterStrip) {
        const int prePostW = px(norma::core::size::controlLg);
        if (sendRow.getWidth() >= prePostW + ctrlSm + gap2) {
            out.sendPrePostRect = sendRow.removeFromRight(prePostW);
            sendRow.removeFromRight(gap2);
        }
        out.sendRect = sendRow;
    } else {
        out.sendRect = sendRow;
    }
    body.removeFromTop(gap2);

    // Output routing slot
    if (out.showOutputSlot) {
        out.outputRect = body.removeFromTop(ctrlSm);
        body.removeFromTop(isFullMode ? gap6 : gap4);
    }

    // R / I / M / S row (guarantees >= 24x24px buttons at any strip width)
    const int minSingleRowW = ctrlSm * 4;
    out.twoRowRims = (!masterStrip && body.getWidth() < minSingleRowW);
    out.rimsRect = body.removeFromTop(out.twoRowRims ? (ctrlSm * 2 + gap2) : ctrlSm);
    body.removeFromTop(vertGap);

    // Horizontal Pan slider + tabular readout
    out.panRowRect = body.removeFromTop(ctrlSm);
    auto panLine = out.panRowRect;
    const int panTextW = px(norma::core::size::controlMd);
    out.panReadoutRect = panLine.removeFromRight(panTextW);
    panLine.removeFromRight(gap2);
    out.panSliderRect = panLine;
    body.removeFromTop(vertGap);

    // Bottom tabular dB readout
    out.dbRect = body.removeFromBottom(titleH);
    body.removeFromBottom(gap2);

    // Remaining space: Vertical Fader + Stereo Meter Well + Slim Gain Reduction bar
    auto faderZone = body.reduced(gap2, 0);
    const int grW = px(norma::core::space::s6);
    const int meterW = px(norma::core::space::s12 + norma::core::space::s4);

    out.grBarRect = faderZone.removeFromRight(grW);
    faderZone.removeFromRight(gap2);
    out.stereoMeterRect = faderZone.removeFromRight(meterW);
    faderZone.removeFromRight(gap4);
    out.faderRect = faderZone;

    return out;
}

void ChannelStripComponent::resized()
{
    layout = computeLayout(getLocalBounds());

    if (!masterStrip) {
        const int gap2 = px(norma::core::space::s2);
        const int ctrlSm = px(norma::core::size::controlSm);

        if (layout.twoRowRims) {
            auto topRow = layout.rimsRect.withHeight(ctrlSm);
            auto botRow = layout.rimsRect.withTrimmedTop(ctrlSm + gap2);
            const int halfW = (topRow.getWidth() - gap2) / 2;
            recordBtn->setBounds(topRow.removeFromLeft(halfW));
            topRow.removeFromLeft(gap2);
            monitorBtn->setBounds(topRow);
            muteBtn->setBounds(botRow.removeFromLeft(halfW));
            botRow.removeFromLeft(gap2);
            soloBtn->setBounds(botRow);
        } else {
            auto row = layout.rimsRect;
            const int gap = (row.getWidth() >= ctrlSm * 4 + gap2 * 3) ? gap2 : 0;
            const int btnW = std::max(ctrlSm, (row.getWidth() - gap * 3) / 4);
            recordBtn->setBounds(row.removeFromLeft(btnW));
            row.removeFromLeft(gap);
            monitorBtn->setBounds(row.removeFromLeft(btnW));
            row.removeFromLeft(gap);
            muteBtn->setBounds(row.removeFromLeft(btnW));
            row.removeFromLeft(gap);
            soloBtn->setBounds(row);
        }
    }

    panSlider.setBounds(layout.panSliderRect);
    volumeSlider.setBounds(layout.faderRect);
}

ChannelStripComponent::HoverZone ChannelStripComponent::hitTestZone(juce::Point<int> pos) const noexcept
{
    if (layout.eqRect.contains(pos))
        return HoverZone::eqThumb;
    if (layout.inputRect.contains(pos))
        return HoverZone::inputSlot;

    for (int i = 0; i < layout.visibleFxSlots; ++i) {
        if (layout.fxRects[static_cast<std::size_t>(i)].contains(pos))
            return static_cast<HoverZone>(static_cast<int>(HoverZone::fxSlot0) + i);
    }

    if (layout.showSeparateAddFx && layout.addFxRect.contains(pos))
        return HoverZone::addFx;
    if (!masterStrip && layout.sendPrePostRect.contains(pos))
        return HoverZone::sendPrePost;
    if (layout.sendRect.contains(pos))
        return HoverZone::sendSlot;
    if (layout.showOutputSlot && layout.outputRect.contains(pos))
        return HoverZone::outputSlot;

    return HoverZone::none;
}

void ChannelStripComponent::updateHoverZone(juce::Point<int> pos)
{
    const auto next = hitTestZone(pos);
    if (next != hoverZone) {
        hoverZone = next;
        const bool isClickable = (hoverZone != HoverZone::none)
                                 && !(masterStrip && (hoverZone == HoverZone::inputSlot
                                                      || hoverZone == HoverZone::sendSlot
                                                      || hoverZone == HoverZone::outputSlot));
        setMouseCursor(isClickable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void ChannelStripComponent::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto card = getLocalBounds().toFloat();

    // Card background
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(card, norma::core::radius::md);

    if (selected) {
        g.setColour(NormaLookAndFeel::colour(t.state_selected));
        g.fillRoundedRectangle(card, norma::core::radius::md);
    }

    g.setColour(NormaLookAndFeel::colour(selected ? t.line_ring : t.line_divider));
    g.drawRoundedRectangle(card.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md,
                           selected ? norma::core::focus::width : norma::core::border::width);

    // Track classification stripe along top edge
    const TrackKind kind = masterStrip
                               ? TrackKind::master
                               : (audioTrack != nullptr ? classifyTrack(*audioTrack) : TrackKind::audio);

    std::uint32_t stripeColor = d.track_audio;
    switch (kind) {
        case TrackKind::audio:  stripeColor = d.track_audio; break;
        case TrackKind::midi:   stripeColor = d.track_midi;  break;
        case TrackKind::bus:    stripeColor = d.track_bus;   break;
        case TrackKind::master: stripeColor = d.track_stack; break;
    }

    const float stripeInset = norma::core::border::width;
    const float stripeH = norma::core::space::s4;
    g.setColour(NormaLookAndFeel::colour(stripeColor));
    g.fillRoundedRectangle(card.getX() + stripeInset,
                           card.getY() + stripeInset,
                           card.getWidth() - stripeInset * 2.0f,
                           stripeH,
                           norma::core::radius::xs * 0.5f);

    // Strip title
    const juce::String title = masterStrip
                                   ? "Stereo Out"
                                   : (audioTrack != nullptr ? audioTrack->getName() : "No Track");
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(title, layout.titleRect, juce::Justification::centred, 1);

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
                   eqF.getWidth() - norma::core::space::s4,
                   norma::core::border::width);

        if (auto* eq = findChannelEq()) {
            const bool eqActive = eq->isEnabled();
            const int steps = std::max(24, layout.eqRect.getWidth() / 2);
            const float padX = norma::core::space::s4;
            const float plotW = std::max(1.0f, eqF.getWidth() - padX * 2.0f);
            const float plotHalfH = std::max(1.0f, (eqF.getHeight() - norma::core::space::s6) * 0.5f);
            const float midY = eqF.getCentreY();

            juce::Path curve;
            juce::Path fill;
            for (int i = 0; i <= steps; ++i) {
                const float frac = static_cast<float>(i) / static_cast<float>(steps);
                const float hz = kMinEqFreqHz * std::pow(kMaxEqFreqHz / kMinEqFreqHz, frac);
                const float db = eqActive ? std::clamp(eq->evaluateMagnitudeDb(hz), -kThumbEqRangeDb, kThumbEqRangeDb) : 0.0f;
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

            g.setColour(NormaLookAndFeel::colour(eqActive ? t.accent_fill : t.text_disabled).withAlpha(0.22f));
            g.fillPath(fill);
            g.setColour(NormaLookAndFeel::colour(eqActive ? t.accent_text : t.text_disabled));
            g.strokePath(curve, juce::PathStrokeType(norma::core::border::width * 1.4f));

            if (!eqActive) {
                g.setColour(NormaLookAndFeel::colour(t.text_disabled));
                g.setFont(laf.makeFont(norma::core::text::meta));
                g.drawFittedText(juce::String::fromUTF8("EQ \xc2\xb7 Off"), layout.eqRect, juce::Justification::centred, 1);
            }
        } else {
            g.setColour(NormaLookAndFeel::colour(hoverZone == HoverZone::eqThumb ? t.accent_text : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::meta));
            g.drawFittedText(hoverZone == HoverZone::eqThumb ? "+ EQ" : "EQ",
                             layout.eqRect, juce::Justification::centred, 1);
        }
    }

    // Slot drawing helper
    auto paintSlot = [&](juce::Rectangle<int> rect,
                         const juce::String& text,
                         bool active,
                         bool hovered,
                         bool hasStatusDot,
                         std::uint32_t dotColor,
                         bool bypassed) {
        if (rect.isEmpty())
            return;
        const auto rf = rect.toFloat();
        g.setColour(NormaLookAndFeel::colour(active ? t.surface_raised : t.surface_sunken));
        g.fillRoundedRectangle(rf, norma::core::radius::xs);

        if (hovered) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(rf, norma::core::radius::xs);
        }

        g.setColour(NormaLookAndFeel::colour(hovered ? t.line_edge : t.line_divider));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        auto textRect = rect.reduced(px(norma::core::space::s4), 0);
        if (hasStatusDot) {
            const float dotSz = norma::core::space::s6;
            const auto dotRect = juce::Rectangle<float>(
                static_cast<float>(textRect.getX()),
                rf.getCentreY() - dotSz * 0.5f,
                dotSz,
                dotSz);
            if (bypassed) {
                g.setColour(NormaLookAndFeel::colour(t.text_disabled));
                g.drawEllipse(dotRect, norma::core::border::width);
            } else {
                g.setColour(NormaLookAndFeel::colour(dotColor));
                g.fillEllipse(dotRect);
            }
            textRect.removeFromLeft(px(norma::core::space::s8));
        }

        const std::uint32_t fgToken = bypassed
                                          ? t.text_disabled
                                          : (hovered ? t.text_primary
                                                     : (active ? t.text_primary : t.text_tertiary));
        g.setColour(NormaLookAndFeel::colour(fgToken));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText(text, textRect, juce::Justification::centredLeft, 1);
    };

    // Input / Instrument slot
    const bool hasInst = (kind == TrackKind::midi && findTrackInstrument() != nullptr);
    paintSlot(layout.inputRect,
              getInputOrInstrumentLabel(),
              hasInst || (!masterStrip && kind == TrackKind::bus),
              !masterStrip && hoverZone == HoverZone::inputSlot,
              kind == TrackKind::midi,
              hasInst ? d.track_midi : t.text_disabled,
              kind == TrackKind::midi && !hasInst);

    // Interactive FX Insert slots
    const auto fxPlugins = collectInsertEffects();
    for (int i = 0; i < layout.visibleFxSlots; ++i) {
        const auto zone = static_cast<HoverZone>(static_cast<int>(HoverZone::fxSlot0) + i);
        const bool isHovered = (hoverZone == zone);
        const auto& rect = layout.fxRects[static_cast<std::size_t>(i)];

        if (!layout.showSeparateAddFx && i == 0) {
            // Compact docked mode: single FX summary / + FX slot
            if (fxPlugins.empty()) {
                paintSlot(rect, "+ FX", false, isHovered, false, 0, false);
            } else if (fxPlugins.size() == 1) {
                auto* p = fxPlugins[0];
                paintSlot(rect, p->getShortName(14), true, isHovered, true, d.meterSafe, !p->isEnabled());
            } else {
                const juce::String summary = "FX (" + juce::String(static_cast<int>(fxPlugins.size())) + ") +";
                paintSlot(rect, summary, true, isHovered, true, t.accent_text, false);
            }
            continue;
        }

        if (i < static_cast<int>(fxPlugins.size())) {
            auto* p = fxPlugins[static_cast<std::size_t>(i)];
            paintSlot(rect,
                      p->getShortName(14),
                      true,
                      isHovered,
                      true,
                      d.meterSafe,
                      !p->isEnabled());
        } else {
            paintSlot(rect,
                      juce::String::fromUTF8("\xe2\x80\x94"),
                      false,
                      isHovered,
                      false,
                      0,
                      false);
        }
    }

    if (layout.showSeparateAddFx) {
        const int extraCount = std::max(0, static_cast<int>(fxPlugins.size()) - layout.visibleFxSlots);
        const juce::String addLabel = (extraCount > 0)
                                          ? ("+ FX (+" + juce::String(extraCount) + ")")
                                          : "+ FX";
        paintSlot(layout.addFxRect, addLabel, false, hoverZone == HoverZone::addFx, false, 0, false);
    }

    // Aux Sends row
    if (masterStrip) {
        paintSlot(layout.sendRect, "Master Bus", false, false, false, 0, false);
    } else {
        auto* send = findPrimaryAuxSend();
        const bool hasSend = (send != nullptr);
        const bool sendHovered = (hoverZone == HoverZone::sendSlot);

        const auto sendF = layout.sendRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(hasSend ? t.surface_raised : t.surface_sunken));
        g.fillRoundedRectangle(sendF, norma::core::radius::xs);
        if (sendHovered) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(sendF, norma::core::radius::xs);
        }

        // Send level bar along bottom edge of send slot
        if (hasSend && send->gain != nullptr) {
            const float normLevel = std::clamp(send->gain->getCurrentValue(), 0.0f, 1.0f);
            const float barH = norma::core::space::s2;
            const float barW = std::max(0.0f, (sendF.getWidth() - norma::core::space::s4) * normLevel);
            g.setColour(NormaLookAndFeel::colour(send->isMute() ? t.text_disabled : d.track_bus));
            g.fillRoundedRectangle(sendF.getX() + norma::core::space::s2,
                                   sendF.getBottom() - barH - norma::core::border::width,
                                   barW,
                                   barH,
                                   norma::core::radius::xs * 0.25f);
        }

        g.setColour(NormaLookAndFeel::colour(sendHovered ? t.line_edge : t.line_divider));
        g.drawRoundedRectangle(sendF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(hasSend ? t.text_primary : t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText(getAuxSendLabel(),
                         layout.sendRect.reduced(px(norma::core::space::s4), 0),
                         juce::Justification::centredLeft, 1);

        // Pre / Post toggle button
        if (!layout.sendPrePostRect.isEmpty()) {
            const bool isPre = hasSend && isAuxSendPreFader(*send);
            const bool ppHovered = hasSend && (hoverZone == HoverZone::sendPrePost);
            const auto ppF = layout.sendPrePostRect.toFloat();

            g.setColour(NormaLookAndFeel::colour(hasSend ? (isPre ? d.track_bus : t.surface_raised) : t.surface_sunken));
            g.fillRoundedRectangle(ppF, norma::core::radius::xs);
            if (ppHovered) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(ppF, norma::core::radius::xs);
            }
            g.setColour(NormaLookAndFeel::colour(ppHovered ? t.line_edge : t.line_divider));
            g.drawRoundedRectangle(ppF.reduced(norma::core::border::width * 0.5f),
                                   norma::core::radius::xs, norma::core::border::width);

            g.setColour(NormaLookAndFeel::colour(hasSend ? (isPre ? t.accent_onFill : t.text_secondary) : t.text_disabled));
            g.setFont(laf.makeFont(norma::core::text::meta));
            g.drawFittedText(isPre ? "Pre" : "Post", layout.sendPrePostRect, juce::Justification::centred, 1);
        }
    }

    // Output routing slot
    if (layout.showOutputSlot) {
        paintSlot(layout.outputRect,
                  getOutputLabel(),
                  false,
                  !masterStrip && hoverZone == HoverZone::outputSlot,
                  false,
                  0,
                  false);
    }

    // Master badge in R/I/M/S slot on Stereo Out
    if (masterStrip) {
        const auto badgeF = layout.rimsRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(badgeF, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(badgeF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText("Master", layout.rimsRect, juce::Justification::centred, 1);
    }

    // Pan tabular readout
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::meta, true));
    g.drawFittedText(formatPanValue(static_cast<float>(panSlider.getValue())),
                     layout.panReadoutRect, juce::Justification::centredRight, 1);

    // Stereo Peak Meter Well (L & R bars)
    if (!layout.stereoMeterRect.isEmpty()) {
        const auto wellF = layout.stereoMeterRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(wellF, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(wellF.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs, norma::core::border::width);

        const auto inner = wellF.reduced(norma::core::space::s2);
        const float chGap = norma::core::border::width;
        const float chW = std::max(norma::core::border::width, (inner.getWidth() - chGap) * 0.5f);

        auto paintMeterChannel = [&](float x, float level) {
            const float clamped = std::clamp(level, 0.0f, 1.0f);
            if (clamped <= 0.004f)
                return;

            const float h = inner.getHeight() * clamped;
            const auto fillCol = clamped > 0.88f
                                     ? NormaLookAndFeel::colour(d.meterClip)
                                     : (clamped > 0.65f ? NormaLookAndFeel::colour(d.meterWarn)
                                                        : NormaLookAndFeel::colour(d.meterSafe));
            g.setColour(fillCol);
            g.fillRoundedRectangle(x, inner.getBottom() - h, chW, h, norma::core::radius::xs * 0.25f);
        };

        paintMeterChannel(inner.getX(), meterPeakL);
        paintMeterChannel(inner.getX() + chW + chGap, meterPeakR);
    }

    // Slim Gain Reduction Bar (top-down amber indicator)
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
            g.fillRoundedRectangle(inner.withHeight(inner.getHeight() * grNorm), norma::core::radius::xs * 0.25f);
        }
    }

    // Bottom tabular dB readout
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::meta, true));
    g.drawFittedText(formatFaderDb(static_cast<float>(volumeSlider.getValue())),
                     layout.dbRect, juce::Justification::centred, 1);
}

void ChannelStripComponent::mouseMove(const juce::MouseEvent& event)
{
    updateHoverZone(event.getPosition());
}

void ChannelStripComponent::mouseExit(const juce::MouseEvent&)
{
    if (hoverZone != HoverZone::none) {
        hoverZone = HoverZone::none;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void ChannelStripComponent::mouseDown(const juce::MouseEvent& event)
{
    if (!masterStrip && audioTrack != nullptr && onSelectTrack)
        onSelectTrack(audioTrack);

    const auto zone = hitTestZone(event.getPosition());
    if (zone == HoverZone::eqThumb) {
        handleEqThumbnailClick();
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

        if (!layout.showSeparateAddFx && slotIdx == 0) {
            if (fx.size() == 1 && !event.mods.isRightButtonDown()) {
                if (onOpenPluginEditor)
                    onOpenPluginEditor(*fx[0]);
            } else {
                showAddFxMenu();
            }
            return;
        }

        if (slotIdx < static_cast<int>(fx.size())) {
            auto* plugin = fx[static_cast<std::size_t>(slotIdx)];
            if (event.mods.isRightButtonDown())
                showFxContextMenu(*plugin);
            else if (onOpenPluginEditor)
                onOpenPluginEditor(*plugin);
        } else {
            showAddFxMenu();
        }
        return;
    }

    if (zone == HoverZone::sendPrePost && !masterStrip) {
        toggleAuxSendPrePost();
        return;
    }

    if (zone == HoverZone::sendSlot && !masterStrip) {
        if (event.mods.isRightButtonDown() || findPrimaryAuxSend() == nullptr) {
            showAuxSendMenu();
        } else {
            auto* send = findPrimaryAuxSend();
            draggingSendLevel = true;
            sendDidDrag = false;
            sendDragStartX = event.x;
            sendDragStartPos = (send != nullptr && send->gain != nullptr) ? send->gain->getCurrentValue() : 0.75f;
        }
        return;
    }

    if (zone == HoverZone::outputSlot && !masterStrip) {
        showOutputRoutingMenu();
        return;
    }
}

void ChannelStripComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (!draggingSendLevel)
        return;

    const int deltaX = event.x - sendDragStartX;
    if (std::abs(deltaX) >= px(norma::core::space::s4))
        sendDidDrag = true;

    if (sendDidDrag) {
        if (auto* send = findPrimaryAuxSend()) {
            const float width = std::max(1.0f, static_cast<float>(layout.sendRect.getWidth()));
            const float newPos = std::clamp(sendDragStartPos + static_cast<float>(deltaX) / width, 0.0f, 1.0f);
            send->setGainDb(te::volumeFaderPositionToDB(newPos));
            repaint(layout.sendRect);
        }
    }
}

void ChannelStripComponent::mouseUp(const juce::MouseEvent&)
{
    if (draggingSendLevel) {
        const bool wasClick = !sendDidDrag;
        draggingSendLevel = false;
        sendDidDrag = false;
        if (wasClick)
            showAuxSendMenu();
        else if (onTrackStateChanged)
            onTrackStateChanged();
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

    te::Plugin* inserted = nullptr;
    if (masterStrip) {
        if (auto plugin = edit->getPluginCache().createNewPlugin(ChannelEqPlugin::xmlTypeName, {})) {
            edit->getMasterPluginList().insertPlugin(plugin, 0, nullptr);
            inserted = plugin.get();
        }
    } else if (audioTrack != nullptr) {
        inserted = pluginHost.insertBuiltInOnTrack(*audioTrack, ChannelEqPlugin::xmlTypeName, getPreFaderInsertIndex()).get();
    }

    refreshFromTrack();
    if (onTrackStateChanged)
        onTrackStateChanged();
    if (inserted != nullptr && onOpenPluginEditor)
        onOpenPluginEditor(*inserted);
}

void ChannelStripComponent::showInputOrInstrumentMenu()
{
    if (edit == nullptr || audioTrack == nullptr)
        return;

    const auto kind = classifyTrack(*audioTrack);
    juce::PopupMenu menu;

    if (kind == TrackKind::bus) {
        menu.addSectionHeader("Aux Return Bus");
        auto* auxRet = audioTrack->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>();
        const int currentBus = (auxRet != nullptr) ? auxRet->busNumber.get() : 0;

        for (int b = 0; b < kNumAuxBuses; ++b) {
            const juce::String customName = edit->getAuxBusName(b);
            const juce::String label = customName.isNotEmpty()
                                           ? ("Bus " + juce::String(b + 1) + juce::String::fromUTF8(" \xc2\xb7 ") + customName)
                                           : ("Bus " + juce::String(b + 1));
            menu.addItem(100 + b, label, true, b == currentBus);
        }

        juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis](int result) {
                               if (safeThis == nullptr)
                                   return;
                               if (result >= 100 && result < 100 + kNumAuxBuses && safeThis->audioTrack != nullptr && safeThis->edit != nullptr) {
                                   const int busIdx = result - 100;
                                   auto* ret = safeThis->audioTrack->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>();
                                   if (ret == nullptr) {
                                       if (auto p = safeThis->edit->getPluginCache().createNewPlugin(te::AuxReturnPlugin::xmlTypeName, {})) {
                                           safeThis->audioTrack->pluginList.insertPlugin(p, 0, nullptr);
                                           ret = dynamic_cast<te::AuxReturnPlugin*>(p.get());
                                       }
                                   }
                                   if (ret != nullptr)
                                       ret->busNumber = busIdx;
                                   safeThis->refreshFromTrack();
                                   if (safeThis->onTrackStateChanged)
                                       safeThis->onTrackStateChanged();
                               }
                           });
        return;
    }

    if (kind == TrackKind::midi) {
        auto* existingInst = findTrackInstrument();
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(existingInst);

        menu.addSectionHeader("Starter Instrument Presets");
        const auto presets = StarterInstrumentPlugin::getPresetNames();
        for (int i = 0; i < presets.size(); ++i) {
            const bool isCurrent = (starter != nullptr && !starter->isSfzLoaded() && starter->getPreset() == i);
            menu.addItem(100 + i, presets[i], true, isCurrent);
        }
        menu.addItem(199, "Load SFZ Instrument...", true, starter != nullptr && starter->isSfzLoaded());

        menu.addSeparator();
        menu.addSectionHeader("VST3 Instruments");
        const auto vstInsts = pluginHost.getAvailableInstruments();
        if (vstInsts.isEmpty()) {
            menu.addItem(299, pluginHost.isScanning() ? "Scanning VST3..." : "Scan VST3 Plugins...", !pluginHost.isScanning());
        } else {
            for (int idx = 0; idx < vstInsts.size(); ++idx)
                menu.addItem(300 + idx, vstInsts.getReference(idx).name, true, false);
        }

        if (existingInst != nullptr) {
            menu.addSeparator();
            if (starter == nullptr)
                menu.addItem(901, "Open Instrument Editor");
            menu.addItem(902, "Remove Instrument");
        }

        juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis, presets, vstInsts](int result) {
                               if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr || safeThis->audioTrack == nullptr)
                                   return;

                               if (result >= 100 && result < 100 + presets.size()) {
                                   const int presetIdx = result - 100;
                                   auto* cur = safeThis->findTrackInstrument();
                                   auto* starterInst = dynamic_cast<StarterInstrumentPlugin*>(cur);
                                   if (starterInst == nullptr) {
                                       if (cur != nullptr)
                                           cur->deleteFromParent();
                                       if (auto p = safeThis->edit->getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {})) {
                                           safeThis->audioTrack->pluginList.insertPlugin(p, 0, nullptr);
                                           starterInst = dynamic_cast<StarterInstrumentPlugin*>(p.get());
                                       }
                                   }
                                   if (starterInst != nullptr) {
                                       starterInst->clearSfz();
                                       starterInst->setPreset(presetIdx);
                                   }
                                   safeThis->refreshFromTrack();
                                   if (safeThis->onTrackStateChanged)
                                       safeThis->onTrackStateChanged();
                                   return;
                               }

                               if (result == 199) {
                                   safeThis->sfzFileChooser = std::make_unique<juce::FileChooser>(
                                       "Load SFZ Instrument", juce::File{}, "*.sfz");
                                   safeThis->sfzFileChooser->launchAsync(
                                       juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                       [safeThis](const juce::FileChooser& chooser) {
                                           if (safeThis == nullptr)
                                               return;
                                           const auto file = chooser.getResult();
                                           if (!file.existsAsFile() || safeThis->edit == nullptr || safeThis->audioTrack == nullptr)
                                               return;
                                           auto* cur = safeThis->findTrackInstrument();
                                           auto* starterInst = dynamic_cast<StarterInstrumentPlugin*>(cur);
                                           if (starterInst == nullptr) {
                                               if (cur != nullptr)
                                                   cur->deleteFromParent();
                                               if (auto p = safeThis->edit->getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {})) {
                                                   safeThis->audioTrack->pluginList.insertPlugin(p, 0, nullptr);
                                                   starterInst = dynamic_cast<StarterInstrumentPlugin*>(p.get());
                                               }
                                           }
                                           if (starterInst != nullptr)
                                               starterInst->loadSfzFile(file);
                                           safeThis->refreshFromTrack();
                                           if (safeThis->onTrackStateChanged)
                                               safeThis->onTrackStateChanged();
                                       });
                                   return;
                               }

                               if (result == 299) {
                                   safeThis->pluginHost.startAsyncScan({});
                                   return;
                               }

                               if (result >= 300 && result < 300 + vstInsts.size()) {
                                   if (auto* cur = safeThis->findTrackInstrument())
                                       cur->deleteFromParent();
                                   const auto& desc = vstInsts.getReference(result - 300);
                                   auto inserted = safeThis->pluginHost.insertVst3OnTrack(*safeThis->audioTrack, desc, 0);
                                   safeThis->refreshFromTrack();
                                   if (safeThis->onTrackStateChanged)
                                       safeThis->onTrackStateChanged();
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
                                   if (auto* cur = safeThis->findTrackInstrument())
                                       cur->deleteFromParent();
                                   safeThis->refreshFromTrack();
                                   if (safeThis->onTrackStateChanged)
                                       safeThis->onTrackStateChanged();
                               }
                           });
        return;
    }

    // Audio Input Routing menu
    menu.addSectionHeader("Audio Input");
    std::vector<te::InputDeviceInstance*> waveInputs;
    bool hasAnyAssigned = false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance == nullptr)
            continue;
        if (instance->getInputDevice().getDeviceType() == te::InputDevice::waveDevice) {
            const bool assigned = te::isOnTargetTrack(*instance, *audioTrack, 0);
            if (assigned)
                hasAnyAssigned = true;
            const int idx = static_cast<int>(waveInputs.size());
            waveInputs.push_back(instance);
            menu.addItem(100 + idx, instance->getInputDevice().getName(), true, assigned);
        }
    }

    menu.addItem(1, "No Input", true, !hasAnyAssigned);

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    const te::Edit* expectedEdit = edit;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, expectedEdit, waveInputs](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr
                               || safeThis->edit != expectedEdit || safeThis->audioTrack == nullptr)
                               return;

                           // Clear existing wave inputs on this track
                           for (auto* inst : waveInputs) {
                               if (te::isOnTargetTrack(*inst, *safeThis->audioTrack, 0))
                                   [[maybe_unused]] auto r = inst->removeTarget(safeThis->audioTrack->itemID, &safeThis->edit->getUndoManager());
                           }

                           if (result >= 100 && result < 100 + static_cast<int>(waveInputs.size())) {
                               auto* chosen = waveInputs[static_cast<std::size_t>(result - 100)];
                               [[maybe_unused]] auto r = chosen->setTarget(safeThis->audioTrack->itemID, false, &safeThis->edit->getUndoManager(), 0);
                           }

                           safeThis->refreshFromTrack();
                           if (safeThis->onTrackStateChanged)
                               safeThis->onTrackStateChanged();
                       });
}

void ChannelStripComponent::showAddFxMenu()
{
    if (edit == nullptr)
        return;

    juce::PopupMenu menu;

    // In compact docked mode, also list currently inserted FX so every plugin is reachable
    if (!layout.showSeparateAddFx) {
        const auto existing = collectInsertEffects();
        if (!existing.empty()) {
            menu.addSectionHeader("Inserted FX");
            for (std::size_t i = 0; i < existing.size(); ++i) {
                auto* p = existing[i];
                const juce::String label = p->getDisplayName() + (p->isEnabled() ? "" : " (Bypassed)");
                menu.addItem(500 + static_cast<int>(i), label, true, p->isEnabled());
            }
            menu.addSeparator();
        }
    }

    menu.addSectionHeader("Built-in DSP");
    menu.addItem(10, "Channel EQ");
    menu.addItem(11, "Compressor / Gate");
    menu.addItem(12, "Utility & Tuner");

    menu.addSeparator();
    menu.addSectionHeader("VST3 Effects");
    const auto vstFx = pluginHost.getAvailableEffects();
    if (vstFx.isEmpty()) {
        menu.addItem(99, pluginHost.isScanning() ? "Scanning VST3..." : "Scan VST3 Plugins...", !pluginHost.isScanning());
    } else {
        for (int idx = 0; idx < vstFx.size(); ++idx)
            menu.addItem(200 + idx, vstFx.getReference(idx).name);
        menu.addSeparator();
        menu.addItem(99, pluginHost.isScanning() ? "Scanning VST3..." : "Rescan VST3 Plugins...", !pluginHost.isScanning());
    }

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, vstFx](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr)
                               return;

                           if (result >= 500) {
                               const auto existing = safeThis->collectInsertEffects();
                               const std::size_t idx = static_cast<std::size_t>(result - 500);
                               if (idx < existing.size() && safeThis->onOpenPluginEditor)
                                   safeThis->onOpenPluginEditor(*existing[idx]);
                               return;
                           }

                           if (result == 99) {
                               safeThis->pluginHost.startAsyncScan({});
                               return;
                           }

                           te::Plugin* inserted = nullptr;
                           const int insertIdx = safeThis->getPreFaderInsertIndex();

                           auto insertBuiltIn = [&](const char* xmlType) {
                               if (safeThis->masterStrip) {
                                   if (auto p = safeThis->edit->getPluginCache().createNewPlugin(xmlType, {})) {
                                       safeThis->edit->getMasterPluginList().insertPlugin(p, insertIdx, nullptr);
                                       inserted = p.get();
                                   }
                               } else if (safeThis->audioTrack != nullptr) {
                                   inserted = safeThis->pluginHost.insertBuiltInOnTrack(*safeThis->audioTrack, xmlType, insertIdx).get();
                               }
                           };

                           if (result == 10)
                               insertBuiltIn(ChannelEqPlugin::xmlTypeName);
                           else if (result == 11)
                               insertBuiltIn(ChannelDynamicsPlugin::xmlTypeName);
                           else if (result == 12)
                               insertBuiltIn(UtilityTunerPlugin::xmlTypeName);
                           else if (result >= 200 && result < 200 + vstFx.size()) {
                               const auto& desc = vstFx.getReference(result - 200);
                               if (safeThis->masterStrip) {
                                   if (auto p = safeThis->edit->getPluginCache().createNewPlugin(te::ExternalPlugin::xmlTypeName, desc)) {
                                       safeThis->edit->getMasterPluginList().insertPlugin(p, insertIdx, nullptr);
                                       inserted = p.get();
                                   }
                               } else if (safeThis->audioTrack != nullptr) {
                                   inserted = safeThis->pluginHost.insertVst3OnTrack(*safeThis->audioTrack, desc, insertIdx).get();
                               }
                           }

                           safeThis->refreshFromTrack();
                           if (safeThis->onTrackStateChanged)
                               safeThis->onTrackStateChanged();
                           if (inserted != nullptr && safeThis->onOpenPluginEditor)
                               safeThis->onOpenPluginEditor(*inserted);
                       });
}

void ChannelStripComponent::showFxContextMenu(te::Plugin& plugin)
{
    te::Plugin::Ptr pluginRef(&plugin);

    juce::PopupMenu menu;
    menu.addSectionHeader(plugin.getDisplayName());
    menu.addItem(1, "Open Editor");
    menu.addItem(2, "Bypass", true, !plugin.isEnabled());
    menu.addSeparator();
    menu.addItem(3, "Remove");

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, pluginRef](int result) {
                           if (safeThis == nullptr || pluginRef == nullptr)
                               return;

                           if (result == 1) {
                               if (safeThis->onOpenPluginEditor)
                                   safeThis->onOpenPluginEditor(*pluginRef);
                           } else if (result == 2) {
                               pluginRef->setEnabled(!pluginRef->isEnabled());
                               safeThis->refreshFromTrack();
                               if (safeThis->onTrackStateChanged)
                                   safeThis->onTrackStateChanged();
                           } else if (result == 3) {
                               pluginRef->deleteFromParent();
                               safeThis->refreshFromTrack();
                               if (safeThis->onTrackStateChanged)
                                   safeThis->onTrackStateChanged();
                           }
                       });
}

void ChannelStripComponent::showAuxSendMenu()
{
    if (edit == nullptr || audioTrack == nullptr)
        return;

    auto* send = findPrimaryAuxSend();
    const int currentBus = (send != nullptr) ? send->getBusNumber() : -1;

    juce::PopupMenu menu;
    menu.addSectionHeader("Aux Send Target");
    for (int b = 0; b < kNumAuxBuses; ++b) {
        const juce::String customName = edit->getAuxBusName(b);
        const juce::String label = customName.isNotEmpty()
                                       ? ("Bus " + juce::String(b + 1) + juce::String::fromUTF8(" \xc2\xb7 ") + customName)
                                       : ("Bus " + juce::String(b + 1));
        menu.addItem(100 + b, label, true, b == currentBus);
    }

    if (send != nullptr) {
        menu.addSeparator();
        menu.addSectionHeader("Send Level");
        menu.addItem(201, "0.0 dB");
        menu.addItem(202, "-3.0 dB");
        menu.addItem(203, "-6.0 dB");
        menu.addItem(204, "-12.0 dB");
        menu.addItem(205, "-24.0 dB");
        menu.addItem(206, "Mute Send", true, send->isMute());

        menu.addSeparator();
        const bool isPre = isAuxSendPreFader(*send);
        menu.addItem(301, "Pre-Fader", true, isPre);
        menu.addItem(302, "Post-Fader", true, !isPre);
        menu.addSeparator();
        menu.addItem(400, "Remove Send");
    }

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr || safeThis->audioTrack == nullptr)
                               return;

                           if (result >= 100 && result < 100 + kNumAuxBuses) {
                               const int busIdx = result - 100;
                               auto* existing = safeThis->findPrimaryAuxSend();
                               if (existing == nullptr) {
                                   if (auto p = safeThis->edit->getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {})) {
                                       // Default Post-Fader: insert right after VolumeAndPanPlugin
                                       int insertIdx = safeThis->audioTrack->pluginList.size();
                                       if (auto* vol = safeThis->audioTrack->getVolumePlugin()) {
                                           const int vIdx = safeThis->audioTrack->pluginList.indexOf(vol);
                                           if (vIdx >= 0)
                                               insertIdx = vIdx + 1;
                                       }
                                       safeThis->audioTrack->pluginList.insertPlugin(p, insertIdx, nullptr);
                                       existing = dynamic_cast<te::AuxSendPlugin*>(p.get());
                                       if (existing != nullptr)
                                           existing->setGainDb(-6.0f);
                                   }
                               }
                               if (existing != nullptr)
                                   existing->busNumber = busIdx;

                               safeThis->refreshFromTrack();
                               if (safeThis->onTrackStateChanged)
                                   safeThis->onTrackStateChanged();
                               return;
                           }

                           auto* existing = safeThis->findPrimaryAuxSend();
                           if (existing == nullptr)
                               return;

                           if (result == 201) {
                               existing->setGainDb(0.0f);
                           } else if (result == 202) {
                               existing->setGainDb(-3.0f);
                           } else if (result == 203) {
                               existing->setGainDb(-6.0f);
                           } else if (result == 204) {
                               existing->setGainDb(-12.0f);
                           } else if (result == 205) {
                               existing->setGainDb(-24.0f);
                           } else if (result == 206) {
                               existing->setMute(!existing->isMute());
                           } else if (result == 301 && !safeThis->isAuxSendPreFader(*existing)) {
                               safeThis->toggleAuxSendPrePost();
                               return;
                           } else if (result == 302 && safeThis->isAuxSendPreFader(*existing)) {
                               safeThis->toggleAuxSendPrePost();
                               return;
                           } else if (result == 400) {
                               existing->deleteFromParent();
                           }

                           safeThis->refreshFromTrack();
                           if (safeThis->onTrackStateChanged)
                               safeThis->onTrackStateChanged();
                       });
}

void ChannelStripComponent::toggleAuxSendPrePost()
{
    if (audioTrack == nullptr)
        return;

    auto* send = findPrimaryAuxSend();
    auto* vol = audioTrack->getVolumePlugin();
    if (send == nullptr || vol == nullptr)
        return;

    const bool currentlyPre = isAuxSendPreFader(*send);
    te::Plugin::Ptr sendRef(send);
    sendRef->removeFromParent();

    const int volIdx = audioTrack->pluginList.indexOf(vol);
    if (volIdx >= 0) {
        const int targetIdx = currentlyPre ? (volIdx + 1) : volIdx;
        audioTrack->pluginList.insertPlugin(sendRef, targetIdx, nullptr);
    } else {
        audioTrack->pluginList.insertPlugin(sendRef, -1, nullptr);
    }

    refreshFromTrack();
    if (onTrackStateChanged)
        onTrackStateChanged();
}

void ChannelStripComponent::showOutputRoutingMenu()
{
    if (edit == nullptr || audioTrack == nullptr)
        return;

    juce::PopupMenu menu;
    menu.addSectionHeader("Output Destination");

    auto& out = audioTrack->getOutput();
    auto* currentDestTrack = out.getDestinationTrack();
    menu.addItem(1, "Stereo Out", true, currentDestTrack == nullptr && out.usesDefaultAudioOut());

    std::vector<te::AudioTrack*> busTracks;
    for (auto* candidate : te::getAudioTracks(*edit)) {
        if (candidate == nullptr || candidate == audioTrack)
            continue;
        if (!ProjectController::isAuxBusTrack(*candidate))
            continue;
        if (candidate->getOutput().feedsInto(audioTrack))
            continue;
        const int idx = static_cast<int>(busTracks.size());
        busTracks.push_back(candidate);
        menu.addItem(100 + idx, candidate->getName(), true, candidate == currentDestTrack);
    }

    menu.addSeparator();
    menu.addSectionHeader("Create & Route to Bus");
    for (int b = 0; b < kNumAuxBuses; ++b)
        menu.addItem(200 + b, "New Bus " + juce::String(b + 1));

    juce::Component::SafePointer<ChannelStripComponent> safeThis(this);
    const te::Edit* expectedEdit = edit;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, expectedEdit, busTracks](int result) {
                           if (safeThis == nullptr || result == 0 || safeThis->edit == nullptr
                               || safeThis->edit != expectedEdit || safeThis->audioTrack == nullptr)
                               return;

                           if (result == 1) {
                               safeThis->audioTrack->getOutput().setOutputToDefaultDevice(false);
                           } else if (result >= 100 && result < 100 + static_cast<int>(busTracks.size())) {
                               safeThis->audioTrack->getOutput().setOutputToTrack(busTracks[static_cast<std::size_t>(result - 100)]);
                           } else if (result >= 200 && result < 200 + kNumAuxBuses) {
                               const int busIdx = result - 200;
                               if (auto* bus = safeThis->projectController.addAuxBusTrack("Bus " + juce::String(busIdx + 1), busIdx))
                                   safeThis->audioTrack->getOutput().setOutputToTrack(bus);
                           }

                           safeThis->refreshFromTrack();
                           if (safeThis->onTrackStateChanged)
                               safeThis->onTrackStateChanged();
                       });
}

bool ChannelStripComponent::isTrackArmed() const
{
    if (edit == nullptr || audioTrack == nullptr)
        return false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0))
            return instance->isRecordingEnabled(audioTrack->itemID);
    }
    return false;
}

bool ChannelStripComponent::isTrackMonitoring() const
{
    if (edit == nullptr || audioTrack == nullptr)
        return false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0))
            return instance->isLivePlayEnabled(*audioTrack);
    }
    return false;
}

void ChannelStripComponent::toggleRecordArm()
{
    if (updatingControls || edit == nullptr || audioTrack == nullptr)
        return;

    const bool armed = recordBtn->getToggleState();
    bool foundAssigned = false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0)) {
            instance->setRecordingEnabled(audioTrack->itemID, armed);
            foundAssigned = true;
        }
    }

    if (!foundAssigned && armed) {
        const bool isMidi = ProjectController::isMidiTrack(*audioTrack);
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance == nullptr)
                continue;
            const auto devType = instance->getInputDevice().getDeviceType();
            const bool matches = isMidi ? (devType == te::InputDevice::physicalMidiDevice)
                                        : (devType == te::InputDevice::waveDevice);
            if (matches) {
                [[maybe_unused]] auto r = instance->setTarget(audioTrack->itemID, false, &edit->getUndoManager(), 0);
                instance->setRecordingEnabled(audioTrack->itemID, true);
                break;
            }
        }
    }

    refreshFromTrack();
    if (onTrackStateChanged)
        onTrackStateChanged();
}

void ChannelStripComponent::toggleInputMonitor()
{
    if (updatingControls || edit == nullptr || audioTrack == nullptr)
        return;

    const bool monitoring = monitorBtn->getToggleState();

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0)) {
            instance->getInputDevice().setMonitorMode(
                monitoring ? te::InputDevice::MonitorMode::on : te::InputDevice::MonitorMode::off);
        }
    }

    bool anyMonitoring = false;
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr && te::isOnTargetTrack(*instance, *track, 0) && instance->isLivePlayEnabled(*track)) {
                anyMonitoring = true;
                break;
            }
        }
        if (anyMonitoring)
            break;
    }
    edit->playInStopEnabled = anyMonitoring;

    refreshFromTrack();
    if (onTrackStateChanged)
        onTrackStateChanged();
}

void ChannelStripComponent::toggleMute()
{
    if (updatingControls || audioTrack == nullptr)
        return;

    audioTrack->setMute(muteBtn->getToggleState());
    refreshFromTrack();
    if (onTrackStateChanged)
        onTrackStateChanged();
}

void ChannelStripComponent::toggleSolo()
{
    if (updatingControls || audioTrack == nullptr)
        return;

    audioTrack->setSolo(soloBtn->getToggleState());
    refreshFromTrack();
    if (onTrackStateChanged)
        onTrackStateChanged();
}

juce::String ChannelStripComponent::getInputOrInstrumentLabel() const
{
    if (masterStrip)
        return "Bus 1-2";
    if (audioTrack == nullptr || edit == nullptr)
        return "No Input";

    const auto kind = classifyTrack(*audioTrack);
    if (kind == TrackKind::bus) {
        if (auto* ret = audioTrack->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>())
            return "Bus " + juce::String(ret->busNumber.get() + 1);
        return "Aux In";
    }

    if (kind == TrackKind::midi) {
        if (auto* inst = findTrackInstrument()) {
            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(inst)) {
                if (starter->isSfzLoaded())
                    return starter->getLoadedSfzFile().getFileNameWithoutExtension();
                const auto presets = StarterInstrumentPlugin::getPresetNames();
                const int idx = starter->getPreset();
                if (idx >= 0 && idx < presets.size())
                    return presets[idx];
            }
            return inst->getShortName(14);
        }
        return "+ Instrument";
    }

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, *audioTrack, 0))
            return instance->getInputDevice().getName();
    }
    return "No Input";
}

juce::String ChannelStripComponent::getOutputLabel() const
{
    if (masterStrip)
        return "Out 1-2";
    if (audioTrack == nullptr)
        return "Stereo Out";

    auto& out = audioTrack->getOutput();
    if (auto* dest = out.getDestinationTrack())
        return dest->getName();
    if (out.usesDefaultAudioOut())
        return "Stereo Out";
    return out.getOutputName().isNotEmpty() ? out.getOutputName() : "Stereo Out";
}

juce::String ChannelStripComponent::getAuxSendLabel() const
{
    auto* send = findPrimaryAuxSend();
    if (send == nullptr)
        return "+ Send";

    const juce::String busLabel = "Bus " + juce::String(send->getBusNumber() + 1);
    if (send->isMute())
        return busLabel + juce::String::fromUTF8(" \xc2\xb7 Mute");

    const float db = send->getGainDb();
    const juce::String dbStr = (db <= -90.0f)
                                   ? juce::String::fromUTF8("-\xe2\x88\x9e")
                                   : juce::String(db, 0);
    return busLabel + juce::String::fromUTF8(" \xc2\xb7 ") + dbStr;
}

} // namespace kantus
