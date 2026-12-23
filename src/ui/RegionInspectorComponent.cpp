#include "ui/RegionInspectorComponent.h"

#include "engine/RegionController.h"
#include "engine/TempoGrid.h"
#include "ui/ListEditorModel.h"
#include "ui/NormaLookAndFeel.h"

#include <array>
#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

constexpr float kRowHeight = norma::core::size::controlSm;
constexpr float kGap = norma::core::space::s4;
// The name row is editable (double-click renames), so it is at least a 24 px hit target.
constexpr float kNameRowHeight = std::max(norma::core::font::lineHeight::md,
                                          norma::core::size::controlSm);
// Wide enough for "Transpose", "Fade In" and "Fade Out" at the meta font (at least 72 px).
constexpr float kRowLabelWidth = norma::core::space::s48 * 1.5f;
constexpr float kLoopWidth = norma::core::space::s48 * 0.95f;

juce::String formatSeconds(double value)
{
    return juce::String(value, 2) + " s";
}

juce::String formatGain(double value)
{
    return juce::String(value, 1) + " dB";
}

juce::String formatSemitones(double value)
{
    const int semitones = static_cast<int>(std::lround(value));
    return (semitones > 0 ? "+" : "") + juce::String(semitones);
}

} // namespace

// A transparent hit zone behind a control drawn smaller than the 24 px minimum target.
// A click in its padding clicks the control.
class RegionInspectorComponent::HitPad final : public juce::Component,
                                              public juce::SettableTooltipClient {
public:
    explicit HitPad(juce::Button& buttonToClick)
        : target(buttonToClick)
    {
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (target.isEnabled() && getLocalBounds().contains(event.getPosition()))
            target.triggerClick();
    }

private:
    juce::Button& target;
};

RegionInspectorComponent::~RegionInspectorComponent() = default;

RegionInspectorComponent::RegionInspectorComponent(AudioSession& sessionToUse,
                                                   NormaLookAndFeel& lookAndFeel,
                                                   std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    headerLabel.setText("Region", juce::dontSendNotification);
    headerLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(headerLabel);

    typeLabel.setFont(laf.makeFont(norma::core::text::label));
    typeLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(typeLabel);

    nameLabel.setFont(laf.makeFont(norma::core::text::strong));
    nameLabel.setMinimumHorizontalScale(1.0f); // Cut with an ellipsis, never squeezed
    nameLabel.setEditable(false, true, false);
    nameLabel.setTooltip("Double-click to rename the region");
    nameLabel.onTextChange = [this] { applyRename(); };
    addAndMakeVisible(nameLabel);

    loopButton.setButtonText("Loop");
    loopButton.setClickingTogglesState(true);
    loopButton.setTooltip("Repeat the region when you make it longer");
    loopButton.onClick = [this] { applyLoop(); };
    loopHitPad = std::make_unique<HitPad>(loopButton);
    loopHitPad->setTooltip(loopButton.getTooltip());
    addAndMakeVisible(*loopHitPad);
    addAndMakeVisible(loopButton);

    auto setupRowLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        label.setMinimumHorizontalScale(1.0f); // Cut with an ellipsis, never squeezed
        addAndMakeVisible(label);
    };

    setupRowLabel(gainLabel, "Gain");
    setupRowLabel(transposeLabel, "Transpose");
    transposeLabel.setTooltip("Higher or lower, in semitones");
    setupRowLabel(fadeInLabel, "Fade In");
    setupRowLabel(fadeOutLabel, "Fade Out");

    auto setupSlider = [this](juce::Slider& slider,
                                      const juce::String& tooltip,
                                      double minValue,
                                      double maxValue,
                                      double interval,
                                      float textBoxWidth) {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        // The value box is as tall as its row (24 px, the minimum target); its background is transparent.
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, px(textBoxWidth), px(kRowHeight));
        slider.setRange(minValue, maxValue, interval);
        slider.setTooltip(tooltip);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour());
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour());
        addAndMakeVisible(slider);
    };

    setupSlider(gainSlider, "Louder or softer, in dB", RegionController::minGainDb,
                RegionController::maxGainDb, 0.1, norma::core::space::s48 * 1.25f);
    gainSlider.textFromValueFunction = [](double value) { return formatGain(value); };
    gainSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    gainSlider.onDragStart = [this] { beginGesture("Set Region Gain"); };
    gainSlider.onDragEnd = [this] { finishEdit(); };
    gainSlider.onValueChange = [this] {
        if (!updating)
            applyGain(!gestureActive);
    };

    // Wide enough for the longest value, "-24 st", at the label font; narrower boxes squeeze it.
    setupSlider(transposeSlider, "Higher or lower, in semitones",
                -RegionController::maxTransposeSemitones,
                RegionController::maxTransposeSemitones, 1.0, norma::core::space::s48 * 1.25f);
    transposeSlider.textFromValueFunction = [this](double value) {
        return midiMixed[2] ? juce::String("*") : formatSemitones(value);
    };
    transposeSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    transposeSlider.onDragStart = [this] { beginGesture("Transpose Region"); };
    transposeSlider.onDragEnd = [this] { finishEdit(); };
    transposeSlider.onValueChange = [this] {
        if (!updating)
            applyTranspose();
    };

    setupSlider(fadeInSlider, "Fade in, in seconds", 0.0, 10.0, 0.01,
                norma::core::space::s48 * 1.1f);
    fadeInSlider.textFromValueFunction = [](double value) { return formatSeconds(value); };
    fadeInSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    fadeInSlider.onDragStart = [this] { beginGesture("Set Region Fades"); };
    fadeInSlider.onDragEnd = [this] { finishEdit(); };
    fadeInSlider.onValueChange = [this] {
        if (!updating)
            applyFades(!gestureActive);
    };

    setupSlider(fadeOutSlider, "Fade out, in seconds", 0.0, 10.0, 0.01,
                norma::core::space::s48 * 1.1f);
    fadeOutSlider.textFromValueFunction = [](double value) { return formatSeconds(value); };
    fadeOutSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    fadeOutSlider.onDragStart = [this] { beginGesture("Set Region Fades"); };
    fadeOutSlider.onDragEnd = [this] { finishEdit(); };
    fadeOutSlider.onValueChange = [this] {
        if (!updating)
            applyFades(!gestureActive);
    };

    // MIDI region rows, in Logic's order: Quantize, Q-Strength, Transpose, Velocity, Delay.
    setupRowLabel(quantizeLabel, "Quantize");
    setupRowLabel(strengthLabel, "Strength");
    setupRowLabel(velocityLabel, "Velocity");
    setupRowLabel(delayLabel, "Delay");

    quantizeBox.addItemList(RegionController::midiQuantizeChoices(), 1);
    quantizeBox.addItem("*", quantizeMixedId);
    quantizeBox.setTooltip("Plays the notes on the grid. The notes themselves stay as they are");
    quantizeBox.onChange = [this] {
        if (!updating && quantizeBox.getSelectedId() != quantizeMixedId)
            applyMidiParams(0, true);
    };
    addAndMakeVisible(quantizeBox);

    setupSlider(strengthSlider, "How far the notes move to the grid", 0.0, 100.0, 1.0,
                norma::core::space::s48 * 1.1f);
    strengthSlider.textFromValueFunction = [this](double value) {
        return midiMixed[1] ? juce::String("*") : juce::String(juce::roundToInt(value)) + "%";
    };
    strengthSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    strengthSlider.onDragStart = [this] { beginGesture("Set MIDI Region Parameters"); };
    strengthSlider.onDragEnd = [this] { finishEdit(); };
    strengthSlider.onValueChange = [this] {
        if (!updating)
            applyMidiParams(1, !gestureActive);
    };

    setupSlider(velocitySlider, "Louder or softer", -RegionController::maxMidiVelocityOffset,
                RegionController::maxMidiVelocityOffset, 1.0, norma::core::space::s48 * 1.1f);
    velocitySlider.textFromValueFunction = [this](double value) {
        return midiMixed[3] ? juce::String("*")
                            : (value >= 0.0 ? "+" : "") + juce::String(juce::roundToInt(value));
    };
    velocitySlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    velocitySlider.onDragStart = [this] { beginGesture("Set MIDI Region Parameters"); };
    velocitySlider.onDragEnd = [this] { finishEdit(); };
    velocitySlider.onValueChange = [this] {
        if (!updating)
            applyMidiParams(3, !gestureActive);
    };

    setupSlider(delaySlider, "Earlier or later, in ticks (960 in a quarter note)",
                -RegionController::maxMidiDelayTicks, RegionController::maxMidiDelayTicks, 1.0,
                norma::core::space::s48 * 1.35f);
    delaySlider.textFromValueFunction = [this](double value) {
        return midiMixed[4] ? juce::String("*")
                            : (value >= 0.0 ? "+" : "") + juce::String(juce::roundToInt(value));
    };
    delaySlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    delaySlider.onDragStart = [this] { beginGesture("Set MIDI Region Parameters"); };
    delaySlider.onDragEnd = [this] { finishEdit(); };
    delaySlider.onValueChange = [this] {
        if (!updating)
            applyMidiParams(4, !gestureActive);
    };

    loopRowLabel.setText("Loop", juce::dontSendNotification);
    loopRowLabel.setFont(laf.makeFont(norma::core::text::label));
    loopRowLabel.setMinimumHorizontalScale(1.0f);
    addChildComponent(loopRowLabel);
    addChildComponent(loopButton);

    timingLabel.setFont(laf.makeFont(norma::core::text::label));
    timingLabel.setMinimumHorizontalScale(1.0f); // Cut with an ellipsis, never squeezed
    addAndMakeVisible(timingLabel);

    emptyLabel.setText("MIDI region. Notes, velocity and controllers are in the Piano Roll.",
                       juce::dontSendNotification);
    emptyLabel.setFont(laf.makeFont(norma::core::text::label));
    emptyLabel.setJustificationType(juce::Justification::topLeft);
    emptyLabel.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(emptyLabel);

    applyThemeColours();
    setVisible(false);
}

void RegionInspectorComponent::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void RegionInspectorComponent::applyThemeColours()
{
    const auto& theme = laf.theme();

    headerLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
    typeLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));

    nameLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    nameLabel.setColour(juce::Label::backgroundWhenEditingColourId,
                        NormaLookAndFeel::colour(theme.surface_sunken));
    nameLabel.setColour(juce::Label::textWhenEditingColourId,
                        NormaLookAndFeel::colour(theme.text_primary));

    loopButton.setColour(juce::TextButton::buttonOnColourId,
                         NormaLookAndFeel::colour(theme.accent_fill));
    loopButton.setColour(juce::TextButton::textColourOnId,
                         NormaLookAndFeel::colour(theme.accent_onFill));
    loopButton.setColour(juce::TextButton::textColourOffId,
                         NormaLookAndFeel::colour(theme.text_secondary));

    for (auto* label : { &gainLabel, &transposeLabel, &fadeInLabel, &fadeOutLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    // Audio and MIDI rows share one path, so every value box follows the appearance.
    for (auto* slider : { &gainSlider, &transposeSlider, &fadeInSlider, &fadeOutSlider,
                          &strengthSlider, &velocitySlider, &delaySlider }) {
        slider->setColour(juce::Slider::textBoxTextColourId,
                          NormaLookAndFeel::colour(theme.text_primary));
        // Editable boxes; the selection tint comes from the accent token, not a literal.
        slider->setColour(juce::Slider::textBoxHighlightColourId,
                          NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.35f));
    }

    timingLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
    emptyLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
}

juce::StringArray RegionInspectorComponent::getRowCaptionsForTest() const
{
    if (midiCard)
        return { quantizeLabel.getText(), strengthLabel.getText(), transposeLabel.getText(),
                 velocityLabel.getText(), delayLabel.getText(), loopRowLabel.getText() };

    return { gainLabel.getText(), transposeLabel.getText(), fadeInLabel.getText(), fadeOutLabel.getText() };
}

juce::Rectangle<int> RegionInspectorComponent::getLoopToggleHitBoundsForTest() const
{
    return loopHitPad->getBounds();
}

juce::Rectangle<int> RegionInspectorComponent::getValueBoxSizeForTest(int index) const
{
    const std::array<const juce::Slider*, 4> sliders { &gainSlider, &transposeSlider, &fadeInSlider, &fadeOutSlider };
    if (index < 0 || index >= static_cast<int>(sliders.size()))
        return {};
    return { sliders[index]->getTextBoxWidth(), sliders[index]->getTextBoxHeight() };
}

juce::String RegionInspectorComponent::getTransposeValueTextForTest() const
{
    return formatSemitones(-static_cast<double>(RegionController::maxTransposeSemitones));
}

int RegionInspectorComponent::preferredHeight() const
{
    const auto clips = resolveClips();
    const auto info = clips.empty() ? RegionController::Info {} : RegionController::read(*clips.front());

    const int padding = px(norma::core::space::s8) * 2;
    const int header = px(norma::core::font::lineHeight::sm + norma::core::space::s6
                          + kNameRowHeight + norma::core::space::s6
                          + norma::core::border::width + norma::core::space::s8);
    const int footer = px(norma::core::space::s6 + norma::core::font::lineHeight::xs);

    if (info.canMidiParams) {
        // Quantize combo (28) + four 24 px sliders + the Loop row, with four gaps.
        return padding + header
               + px(norma::core::size::controlMd + kRowHeight * 5.0f + kGap * 5.0f)
               + footer;
    }

    if (!info.canGain) {
        // MIDI: the note hint replaces the three parameter rows.
        const int hint = px(norma::core::font::lineHeight::xs) * 3;
        return padding + header + hint + footer;
    }

    return padding + header + px(kRowHeight * 4.0f + kGap * 3.0f) + footer;
}

void RegionInspectorComponent::setClips(const juce::Array<te::Clip*>& clips)
{
    edit = &session.getEdit();

    std::vector<te::EditItemID> newIds;
    newIds.reserve(static_cast<std::size_t>(clips.size()));

    for (auto* clip : clips)
        if (clip != nullptr)
            newIds.push_back(clip->itemID);

    if (newIds == clipIds) {
        if (!newIds.empty())
            refreshValues();

        return;
    }

    clipIds = std::move(newIds);

    if (clipIds.empty()) {
        clearClips();
        return;
    }

    refreshValues();
    setVisible(true);
}

void RegionInspectorComponent::clearClips()
{
    clipIds.clear();
    updating = false;
    gestureActive = false;
    setVisible(false);
}

std::vector<te::Clip*> RegionInspectorComponent::resolveClips() const
{
    std::vector<te::Clip*> clips;

    if (edit == nullptr)
        return clips;

    clips.reserve(clipIds.size());

    for (const auto& id : clipIds)
        if (auto* clip = te::findClipForID(*edit, id))
            clips.push_back(clip);

    return clips;
}

bool RegionInspectorComponent::isEditing() const noexcept
{
    return gestureActive || nameLabel.isBeingEdited()
           || gainSlider.isMouseButtonDown() || transposeSlider.isMouseButtonDown()
           || fadeInSlider.isMouseButtonDown() || fadeOutSlider.isMouseButtonDown()
           || strengthSlider.isMouseButtonDown() || velocitySlider.isMouseButtonDown()
           || delaySlider.isMouseButtonDown();
}

bool RegionInspectorComponent::isMidiCardForTest() const noexcept
{
    return midiCard;
}

juce::String RegionInspectorComponent::getMidiRowTextForTest(int row)
{
    switch (row) {
        case 0:
            if (quantizeBox.getSelectedId() == quantizeMixedId)
                return "*";
            return quantizeBox.getText();
        case 1: return strengthSlider.getTextFromValue(strengthSlider.getValue());
        case 2: return transposeSlider.getTextFromValue(transposeSlider.getValue());
        case 3: return velocitySlider.getTextFromValue(velocitySlider.getValue());
        case 4: return delaySlider.getTextFromValue(delaySlider.getValue());
        default: return {};
    }
}

bool RegionInspectorComponent::isMidiRowMixedForTest(int row) const
{
    return row >= 0 && row < 5 && midiMixed[row];
}

void RegionInspectorComponent::setTransposeSemitonesForTest(int value)
{
    transposeSlider.setValue(value, juce::sendNotificationSync);
}

void RegionInspectorComponent::refreshValues()
{
    if (isEditing())
        return;

    if (edit == nullptr || clipIds.empty()) {
        clearClips();
        return;
    }

    const auto clips = resolveClips();

    if (clips.empty()) {
        clearClips();
        return;
    }

    auto* primary = clips.front();
    const auto info = RegionController::read(*primary);

    updating = true;

    const int count = static_cast<int>(clips.size());
    typeLabel.setText(count > 1 ? juce::String(count) + " regions"
                                : (info.isMidi ? "MIDI" : "Audio"),
                     juce::dontSendNotification);
    nameLabel.setText(info.name, juce::dontSendNotification);
    nameLabel.setEditable(count == 1, count == 1, false);

    loopButton.setToggleState(info.loopEnabled, juce::dontSendNotification);
    loopButton.setEnabled(info.canLoop);

    midiCard = info.canMidiParams;

    for (bool& mixed : midiMixed)
        mixed = false;

    if (midiCard) {
        auto quantize = info.quantize;
        int strength = info.quantizeStrength;
        int transpose = info.transposeSemitones;
        int velocity = info.velocityOffset;
        int delay = info.delayTicks;

        for (auto* clip : clips) {
            const auto other = RegionController::read(*clip);

            if (! other.quantize.equalsIgnoreCase(quantize))
                midiMixed[0] = true;
            if (other.quantizeStrength != strength)
                midiMixed[1] = true;
            if (other.transposeSemitones != transpose)
                midiMixed[2] = true;
            if (other.velocityOffset != velocity)
                midiMixed[3] = true;
            if (other.delayTicks != delay)
                midiMixed[4] = true;
        }

        const auto choices = RegionController::midiQuantizeChoices();
        const int index = choices.indexOf(quantize, true);
        quantizeBox.setSelectedId(midiMixed[0] ? quantizeMixedId : index + 1,
                                  juce::dontSendNotification);

        strengthSlider.setRange(0.0, 100.0, 1.0);
        strengthSlider.setValue(strength, juce::dontSendNotification);

        transposeSlider.setRange(-RegionController::maxMidiTransposeSemitones,
                                 RegionController::maxMidiTransposeSemitones, 1.0);
        transposeSlider.setValue(transpose, juce::dontSendNotification);

        velocitySlider.setValue(velocity, juce::dontSendNotification);
        delaySlider.setValue(delay, juce::dontSendNotification);

        quantizeLabel.setVisible(true);
        quantizeBox.setVisible(true);
        strengthLabel.setVisible(true);
        strengthSlider.setVisible(true);
        velocityLabel.setVisible(true);
        velocitySlider.setVisible(true);
        delayLabel.setVisible(true);
        delaySlider.setVisible(true);
        loopRowLabel.setVisible(true);
        transposeLabel.setVisible(true);
        transposeSlider.setVisible(true);

        gainLabel.setVisible(false);
        gainSlider.setVisible(false);
        fadeInLabel.setVisible(false);
        fadeInSlider.setVisible(false);
        fadeOutLabel.setVisible(false);
        fadeOutSlider.setVisible(false);
        emptyLabel.setVisible(false);
    } else {
        const double maxFade = std::max(0.01, primary->getPosition().getLength().inSeconds());
        fadeInSlider.setRange(0.0, maxFade, 0.01);
        fadeOutSlider.setRange(0.0, maxFade, 0.01);

        gainSlider.setValue(info.gainDb, juce::dontSendNotification);
        transposeSlider.setRange(-RegionController::maxTransposeSemitones,
                                 RegionController::maxTransposeSemitones, 1.0);
        transposeSlider.setValue(info.transposeSemitones, juce::dontSendNotification);
        fadeInSlider.setValue(info.fadeInSeconds, juce::dontSendNotification);
        fadeOutSlider.setValue(info.fadeOutSeconds, juce::dontSendNotification);

        gainLabel.setVisible(true);
        transposeLabel.setVisible(true);
        fadeInLabel.setVisible(true);
        fadeOutLabel.setVisible(true);
        gainSlider.setVisible(true);
        transposeSlider.setVisible(true);
        fadeInSlider.setVisible(true);
        fadeOutSlider.setVisible(true);
        emptyLabel.setVisible(false);

        quantizeLabel.setVisible(false);
        quantizeBox.setVisible(false);
        strengthLabel.setVisible(false);
        strengthSlider.setVisible(false);
        velocityLabel.setVisible(false);
        velocitySlider.setVisible(false);
        delayLabel.setVisible(false);
        delaySlider.setVisible(false);
        loopRowLabel.setVisible(false);
    }

    loopButton.setVisible(true);
    // Beside a label of its own the button only has to say the state.
    loopButton.setButtonText(! loopRowLabel.isVisible() ? "Loop" : info.loopEnabled ? "On" : "Off");

    // The text functions are assigned after the text boxes are built, and a
    // setValue with an unchanged value does not rebuild the text.
    gainSlider.updateText();
    transposeSlider.updateText();
    fadeInSlider.updateText();
    fadeOutSlider.updateText();
    strengthSlider.updateText();
    velocitySlider.updateText();
    delaySlider.updateText();

    timingLabel.setText(tempoGrid::describeBeat(edit->tempoSequence, info.startBeat)
                            + juce::String::fromUTF8(" \xc2\xb7 ") + tempoGrid::describeLength(info.lengthBeats),
                        juce::dontSendNotification);

    updating = false;
    resized();
    repaint();
}

void RegionInspectorComponent::beginGesture(const juce::String& label)
{
    gestureActive = true;

    if (edit != nullptr)
        edit->getUndoManager().beginNewTransaction(label);
}

void RegionInspectorComponent::finishEdit()
{
    gestureActive = false;
    refreshValues();

    if (onChanged)
        onChanged();
}

void RegionInspectorComponent::applyGain(bool startTransaction)
{
    const auto result = RegionController::setGainDb(resolveClips(),
                                                    static_cast<float>(gainSlider.getValue()),
                                                    startTransaction);

    if (result.ok && onChanged)
        onChanged();

    if (!result.ok)
        refreshValues();
}

void RegionInspectorComponent::applyFades(bool startTransaction)
{
    const auto result = RegionController::setFades(resolveClips(),
                                                   fadeInSlider.getValue(),
                                                   fadeOutSlider.getValue(),
                                                   startTransaction);

    if (result.ok && onChanged)
        onChanged();

    if (!result.ok)
        refreshValues();
}

void RegionInspectorComponent::applyTranspose()
{
    const auto result = RegionController::setTranspose(resolveClips(),
                                                       static_cast<int>(
                                                           std::lround(transposeSlider.getValue())));

    if (result.ok && onChanged)
        onChanged();

    if (!result.ok)
        refreshValues();
}

void RegionInspectorComponent::applyMidiParams(int row, bool startTransaction)
{
    if (updating)
        return;

    if (row == 2) {
        applyTranspose();
        return;
    }

    std::optional<juce::String> quantize;
    std::optional<int> strength;
    std::optional<int> velocity;
    std::optional<int> delay;

    if (row == 0) {
        if (quantizeBox.getSelectedId() == quantizeMixedId)
            return;

        quantize = quantizeBox.getText();
    } else if (row == 1) {
        strength = juce::roundToInt(strengthSlider.getValue());
    } else if (row == 3) {
        velocity = juce::roundToInt(velocitySlider.getValue());
    } else if (row == 4) {
        delay = juce::roundToInt(delaySlider.getValue());
    } else {
        return;
    }

    const auto result = RegionController::setMidiParams(resolveClips(), quantize, strength,
                                                        velocity, delay, startTransaction);

    if (result.ok && onChanged)
        onChanged();
    else if (!result.ok)
        refreshValues();
}

void RegionInspectorComponent::applyLoop()
{
    const auto result = RegionController::setLoop(resolveClips(), loopButton.getToggleState());

    if (result.message.isNotEmpty() && onNotice)
        onNotice(result.message);
    if (result.ok && onChanged)
        onChanged();

    refreshValues();
}

void RegionInspectorComponent::applyRename()
{
    if (updating || clipIds.size() != 1)
        return;

    const auto clips = resolveClips();

    if (clips.empty())
        return;

    const auto result = RegionController::rename(*clips.front(), nameLabel.getText());

    if (result.ok && onChanged)
        onChanged();

    if (!result.ok)
        refreshValues();
}

void RegionInspectorComponent::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    const float radius = norma::core::radius::md;

    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
    g.fillRoundedRectangle(bounds, radius);
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.drawRoundedRectangle(bounds, radius, norma::core::border::width);

    const auto dividerY = static_cast<float>(px(norma::core::space::s8
                                                + norma::core::font::lineHeight::sm
                                                + norma::core::space::s6
                                                + kNameRowHeight
                                                + norma::core::space::s6))
                          + 0.5f;
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(static_cast<float>(px(norma::core::space::s8)), dividerY,
               static_cast<float>(getWidth() - px(norma::core::space::s16)), 1.0f);
}

void RegionInspectorComponent::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s8),
                                         px(norma::core::space::s8));

    auto header = area.removeFromTop(px(norma::core::font::lineHeight::sm));
    typeLabel.setBounds(header.removeFromRight(px(norma::core::space::s48 * 1.6f)));
    headerLabel.setBounds(header);

    area.removeFromTop(px(norma::core::space::s6));

    auto nameRow = area.removeFromTop(px(kNameRowHeight));
    juce::Rectangle<int> loopBounds;

    if (! midiCard) {
        loopBounds = nameRow.removeFromRight(px(kLoopWidth));
        nameRow.removeFromRight(px(norma::core::space::s4));
    }

    nameLabel.setBounds(nameRow);

    area.removeFromTop(px(norma::core::space::s6 + norma::core::border::width
                          + norma::core::space::s8));

    auto layoutRow = [this](juce::Rectangle<int> row, juce::Label& label, juce::Slider& slider) {
        label.setBounds(row.removeFromLeft(px(kRowLabelWidth)));
        slider.setBounds(row);
    };

    if (midiCard) {
        auto row = area.removeFromTop(px(norma::core::size::controlMd));
        quantizeLabel.setBounds(row.removeFromLeft(px(kRowLabelWidth)));
        quantizeBox.setBounds(row);
        area.removeFromTop(px(kGap));

        layoutRow(area.removeFromTop(px(kRowHeight)), strengthLabel, strengthSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), transposeLabel, transposeSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), velocityLabel, velocitySlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), delayLabel, delaySlider);
        area.removeFromTop(px(kGap));

        auto loopRow = area.removeFromTop(px(kRowHeight));
        loopRowLabel.setBounds(loopRow.removeFromLeft(px(kRowLabelWidth)));
        loopBounds = loopRow.removeFromLeft(px(kLoopWidth));

        gainLabel.setBounds({});
        gainSlider.setBounds({});
        fadeInLabel.setBounds({});
        fadeInSlider.setBounds({});
        fadeOutLabel.setBounds({});
        fadeOutSlider.setBounds({});
    } else if (gainSlider.isVisible()) {
        layoutRow(area.removeFromTop(px(kRowHeight)), gainLabel, gainSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), transposeLabel, transposeSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), fadeInLabel, fadeInSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), fadeOutLabel, fadeOutSlider);
        emptyLabel.setBounds({});
    } else {
        emptyLabel.setBounds({});
    }

    if (! loopBounds.isEmpty()) {
        loopButton.setBounds(loopBounds);
        loopHitPad->setBounds(loopBounds.withSizeKeepingCentre(loopBounds.getWidth(),
                                                               px(norma::core::size::controlSm)));
    } else {
        loopButton.setBounds({});
        loopHitPad->setBounds({});
    }

    area.removeFromTop(px(norma::core::space::s6));
    timingLabel.setBounds(area.removeFromTop(px(norma::core::font::lineHeight::xs)));
}

} // namespace kantus


