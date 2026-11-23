#include "ui/RegionInspectorComponent.h"

#include "engine/RegionController.h"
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
    return (semitones > 0 ? "+" : "") + juce::String(semitones) + " st";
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
    headerLabel.setText("REGION", juce::dontSendNotification);
    headerLabel.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(headerLabel);

    typeLabel.setFont(laf.makeFont(norma::core::text::meta));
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
    loopButton.setTooltip("Repeat the region content when the region is lengthened");
    loopButton.onClick = [this] { applyLoop(); };
    loopHitPad = std::make_unique<HitPad>(loopButton);
    loopHitPad->setTooltip(loopButton.getTooltip());
    addAndMakeVisible(*loopHitPad);
    addAndMakeVisible(loopButton);

    auto setupRowLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::meta));
        label.setMinimumHorizontalScale(1.0f); // Cut with an ellipsis, never squeezed
        addAndMakeVisible(label);
    };

    setupRowLabel(gainLabel, "Gain");
    setupRowLabel(transposeLabel, "Transpose");
    transposeLabel.setTooltip("Transpose (semitones)");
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

    setupSlider(gainSlider, "Region gain in dB", RegionController::minGainDb,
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
    setupSlider(transposeSlider, "Region transpose in semitones",
                -RegionController::maxTransposeSemitones,
                RegionController::maxTransposeSemitones, 1.0, norma::core::space::s48 * 1.25f);
    transposeSlider.textFromValueFunction = [](double value) { return formatSemitones(value); };
    transposeSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };
    transposeSlider.onDragStart = [this] { beginGesture("Transpose Region"); };
    transposeSlider.onDragEnd = [this] { finishEdit(); };
    transposeSlider.onValueChange = [this] {
        if (!updating)
            applyTranspose();
    };

    setupSlider(fadeInSlider, "Fade in length in seconds", 0.0, 10.0, 0.01,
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

    setupSlider(fadeOutSlider, "Fade out length in seconds", 0.0, 10.0, 0.01,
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

    timingLabel.setFont(laf.makeFont(norma::core::text::meta));
    timingLabel.setMinimumHorizontalScale(1.0f); // Cut with an ellipsis, never squeezed
    addAndMakeVisible(timingLabel);

    emptyLabel.setText("MIDI region. Notes, velocity and controllers are in the Piano Roll.",
                       juce::dontSendNotification);
    emptyLabel.setFont(laf.makeFont(norma::core::text::meta));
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

    for (auto* slider : { &gainSlider, &transposeSlider, &fadeInSlider, &fadeOutSlider })
        slider->setColour(juce::Slider::textBoxTextColourId,
                          NormaLookAndFeel::colour(theme.text_primary));

    timingLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
    emptyLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
}

juce::StringArray RegionInspectorComponent::getRowCaptionsForTest() const
{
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
                          + norma::core::font::lineHeight::md + norma::core::space::s6
                          + norma::core::border::width + norma::core::space::s8);
    const int footer = px(norma::core::space::s6 + norma::core::font::lineHeight::xs);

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
           || fadeInSlider.isMouseButtonDown() || fadeOutSlider.isMouseButtonDown();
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
    typeLabel.setText(count > 1 ? juce::String(count) + " REGIONS"
                                : (info.isMidi ? "MIDI" : "AUDIO"),
                     juce::dontSendNotification);
    nameLabel.setText(info.name, juce::dontSendNotification);
    nameLabel.setEditable(count == 1, count == 1, false);

    loopButton.setToggleState(info.loopEnabled, juce::dontSendNotification);
    loopButton.setEnabled(info.canLoop);

    const double maxFade = std::max(0.01, primary->getPosition().getLength().inSeconds());
    fadeInSlider.setRange(0.0, maxFade, 0.01);
    fadeOutSlider.setRange(0.0, maxFade, 0.01);

    gainSlider.setValue(info.gainDb, juce::dontSendNotification);
    transposeSlider.setValue(info.transposeSemitones, juce::dontSendNotification);
    fadeInSlider.setValue(info.fadeInSeconds, juce::dontSendNotification);
    fadeOutSlider.setValue(info.fadeOutSeconds, juce::dontSendNotification);

    // The text functions are assigned after the text boxes are built, and a
    // setValue with an unchanged value does not rebuild the text.
    gainSlider.updateText();
    transposeSlider.updateText();
    fadeInSlider.updateText();
    fadeOutSlider.updateText();

    const bool audio = info.canGain;
    gainLabel.setVisible(audio);
    transposeLabel.setVisible(audio);
    fadeInLabel.setVisible(audio);
    fadeOutLabel.setVisible(audio);
    gainSlider.setVisible(audio);
    transposeSlider.setVisible(audio);
    fadeInSlider.setVisible(audio);
    fadeOutSlider.setVisible(audio);
    emptyLabel.setVisible(!audio);

    auto lengthText = juce::String(info.lengthBeats, 2);
    lengthText = lengthText.trimCharactersAtEnd("0").trimCharactersAtEnd(".");

    timingLabel.setText(ListEditorModel::formatBarBeat(*edit, info.startBeat)
                            + "   " + lengthText + " beats",
                        juce::dontSendNotification);

    updating = false;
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

void RegionInspectorComponent::applyLoop()
{
    const auto result = RegionController::setLoop(resolveClips(), loopButton.getToggleState());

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
                                                + norma::core::font::lineHeight::md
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

    auto nameRow = area.removeFromTop(px(norma::core::font::lineHeight::md));
    const auto loopBounds = nameRow.removeFromRight(px(kLoopWidth)).reduced(0, 1);
    loopButton.setBounds(loopBounds);
    loopHitPad->setBounds(loopBounds.withSizeKeepingCentre(loopBounds.getWidth(), px(norma::core::size::controlSm)));
    nameRow.removeFromRight(px(norma::core::space::s4));
    nameLabel.setBounds(nameRow);

    area.removeFromTop(px(norma::core::space::s6 + norma::core::border::width
                          + norma::core::space::s8));

    auto layoutRow = [this](juce::Rectangle<int> row, juce::Label& label, juce::Slider& slider) {
        label.setBounds(row.removeFromLeft(px(kRowLabelWidth)));
        slider.setBounds(row);
    };

    if (gainSlider.isVisible()) {
        layoutRow(area.removeFromTop(px(kRowHeight)), gainLabel, gainSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), transposeLabel, transposeSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), fadeInLabel, fadeInSlider);
        area.removeFromTop(px(kGap));
        layoutRow(area.removeFromTop(px(kRowHeight)), fadeOutLabel, fadeOutSlider);
        emptyLabel.setBounds({});
    } else {
        emptyLabel.setBounds(area.removeFromTop(px(norma::core::font::lineHeight::xs) * 3));
    }

    area.removeFromTop(px(norma::core::space::s6));
    timingLabel.setBounds(area.removeFromTop(px(norma::core::font::lineHeight::xs)));
}

} // namespace kantus


