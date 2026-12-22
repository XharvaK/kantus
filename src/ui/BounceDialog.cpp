#include "ui/BounceDialog.h"

#include "engine/TempoGrid.h"
#include "engine/UserSettingsStore.h"
#include "ui/UiSettingsFile.h"

#include <cmath>

namespace kantus {
namespace {

const char* const kRangeError = "Type where it starts and ends. The end comes after the start.";
const char* const kBounceSettingsTag = "Bounce";

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

/** Reads a plain beat number such as "4" or "12.5". Empty, partial and malformed text is rejected. */
bool parseBeat(const juce::String& text, double& beat)
{
    const auto trimmed = text.trim();

    if (! trimmed.containsAnyOf("0123456789") || ! trimmed.containsOnly("0123456789.")
        || trimmed.removeCharacters("0123456789").length() > 1)
        return false;

    beat = trimmed.getDoubleValue();
    return true;
}

} // namespace

BounceDialog::PrimaryButton::PrimaryButton(NormaLookAndFeel& lookAndFeel, const juce::String& text)
    : juce::TextButton(text),
      laf(lookAndFeel)
{
}

void BounceDialog::PrimaryButton::paintButton(juce::Graphics& g,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    const auto& t = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
    const float radius = norma::core::radius::sm;

    g.setColour(isEnabled() ? findColour(juce::TextButton::buttonColourId)
                            : NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRoundedRectangle(bounds, radius);

    if (shouldDrawButtonAsDown) {
        g.setColour(NormaLookAndFeel::colour(t.state_selected));
        g.fillRoundedRectangle(bounds, radius);
    } else if (shouldDrawButtonAsHighlighted) {
        g.setColour(NormaLookAndFeel::colour(t.state_hover));
        g.fillRoundedRectangle(bounds, radius);
    }

    const bool focused = hasKeyboardFocus(true);
    if (focused) {
        g.setColour(NormaLookAndFeel::colour(t.line_ring));
        g.drawRoundedRectangle(bounds, radius, norma::core::focus::width);
    }

    g.setColour(isEnabled() ? findColour(juce::TextButton::textColourOffId)
                            : NormaLookAndFeel::colour(t.text_disabled));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(getButtonText(),
                     getLocalBounds().reduced(static_cast<int>(norma::core::space::s6), 0),
                     juce::Justification::centred, 1);
}

BounceDialog::BounceDialog(NormaLookAndFeel& lookAndFeel,
                           bool cycleIsAvailable,
                           BounceCallback callback)
    : BounceDialog(lookAndFeel, cycleIsAvailable, {}, std::move(callback), {})
{
}

BounceDialog::BounceDialog(NormaLookAndFeel& lookAndFeel,
                           bool cycleIsAvailable,
                           const juce::String& cycleRangeText,
                           BounceCallback callback,
                           juce::File settingsFileToUse)
    : laf(lookAndFeel),
      onBounce(std::move(callback)),
      cycleAvailable(cycleIsAvailable),
      settingsFile(std::move(settingsFileToUse)),
      bounce(lookAndFeel, "Bounce...")
{
    setSize(px(norma::core::space::s48 * 9.0f), px(norma::core::space::s48 * 8.0f));

    title.setText("Bounce", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(label);
    };

    setupLabel(formatLabel, "Format");
    setupLabel(depthLabel, "Bit depth");
    setupLabel(rateLabel, "Sample rate");
    setupLabel(rangeLabel, "What");
    setupLabel(normalizeLabel, "Loudness");
    setupLabel(bitrateLabel, "Quality");
    setupLabel(ditherLabel, "Dither");
    setupLabel(customRangeLabel, "Beats");

    formatBox.addItem("WAV", 1);
    formatBox.addItem("AIFF", 2);
    formatBox.addItem("FLAC", 3);
    formatBox.addItem("MP3", 4);
    formatBox.addItem("M4A (AAC)", 5);
    formatBox.setSelectedId(1);
    formatBox.onChange = [this] {
        updateControlStates();
    };
    addAndMakeVisible(formatBox);

    depthBox.addItem("8 bit", 1);
    depthBox.addItem("16 bit", 2);
    depthBox.addItem("24 bit", 3);
    depthBox.addItem("32 bit float", 4);
    depthBox.setSelectedId(3);
    depthBox.onChange = [this] { updateControlStates(); };
    addAndMakeVisible(depthBox);

    rateBox.addItem("Same as the song", 1);
    rateBox.addItem("44.1 kHz", 2);
    rateBox.addItem("48 kHz", 3);
    rateBox.addItem("88.2 kHz", 4);
    rateBox.addItem("96 kHz", 5);
    rateBox.addItem("192 kHz", 6);
    rateBox.setSelectedId(1);
    addAndMakeVisible(rateBox);

    rangeBox.addItem("The whole song", 1);
    if (cycleAvailable)
        rangeBox.addItem("The cycle", 2);
    rangeBox.addItem("The selected region", 3);
    rangeBox.addItem("From beat to beat", 4);
    rangeBox.setSelectedId(1);
    rangeBox.onChange = [this] { updateControlStates(); };
    addAndMakeVisible(rangeBox);

    normalizeBox.addItem("As it is", 1);
    normalizeBox.addItem("Peaks at -1 dB", 2);
    normalizeBox.addItem("As loud as streaming (-14 LUFS)", 3);
    normalizeBox.addItem("A little quieter (-16 LUFS)", 4);
    normalizeBox.setSelectedId(1);
    addAndMakeVisible(normalizeBox);

    ditherBox.addItem("None", 1);
    ditherBox.addItem("TPDF", 2);
    ditherBox.addItem("POW-r 1", 3);
    ditherBox.addItem("POW-r 2", 4);
    ditherBox.addItem("POW-r 3", 5);
    ditherBox.setSelectedId(2);
    ditherBox.setEnabled(false);
    ditherBox.setTooltip("Hides the rounding when you save in 8 or 16 bit");
    addAndMakeVisible(ditherBox);

    bitrateBox.addItem("128 kbps", 1);
    bitrateBox.addItem("192 kbps", 2);
    bitrateBox.addItem("256 kbps", 3);
    bitrateBox.addItem("320 kbps", 4);
    bitrateBox.addItem("VBR", 5);
    bitrateBox.setSelectedId(4);
    bitrateBox.setEnabled(false);
    addAndMakeVisible(bitrateBox);

    rangeStart.setTextToShowWhenEmpty("start beat", NormaLookAndFeel::colour(
                                                       laf.theme().text_tertiary));
    rangeEnd.setTextToShowWhenEmpty("end beat", NormaLookAndFeel::colour(
                                                   laf.theme().text_tertiary));
    NormaLookAndFeel::makeField(rangeStart);
    NormaLookAndFeel::makeField(rangeEnd);
    rangeStart.setInputRestrictions(10, "0123456789.");
    rangeEnd.setInputRestrictions(10, "0123456789.");
    addChildComponent(rangeStart);
    addChildComponent(rangeEnd);
    customRangeLabel.setVisible(false);
    rangeStart.onTextChange = [this] { updateControlStates(); };
    rangeEnd.onTextChange = [this] { updateControlStates(); };
    rangeStart.onReturnKey = [this] { if (bounce.isEnabled()) bounce.triggerClick(); };
    rangeEnd.onReturnKey = [this] { if (bounce.isEnabled()) bounce.triggerClick(); };

    rangeErrorLabel.setText(kRangeError, juce::dontSendNotification);
    rangeErrorLabel.setFont(laf.makeFont(norma::core::text::label));
    rangeErrorLabel.setVisible(false);
    addChildComponent(rangeErrorLabel);

    cycleHintLabel.setFont(laf.makeFont(norma::core::text::label));
    if (cycleRangeText.isNotEmpty())
        cycleHintLabel.setText("Only the cycle: " + cycleRangeText + ".",
                               juce::dontSendNotification);
    cycleHintLabel.setVisible(false);
    addChildComponent(cycleHintLabel);

    stems.setTooltip("One file per track, before the effects on the Stereo Out");
    addAndMakeVisible(stems);

    restoreChoices();
    applyThemeColours();
    updateControlStates();

    bounce.onClick = [this] {
        saveChoices();
        if (onBounce)
            onBounce(getSettings(), stems.getToggleState());
    };
    // Enter bounces and Escape cancels, as in the other dialogs.
    bounce.addShortcut(juce::KeyPress(juce::KeyPress::returnKey));
    addAndMakeVisible(bounce);

    cancel.onClick = [this] {
        if (auto* dialog = findParentComponentOfClass<juce::DialogWindow>())
            dialog->closeButtonPressed();
    };
    cancel.addShortcut(juce::KeyPress(juce::KeyPress::escapeKey));
    addAndMakeVisible(cancel);
}

juce::String BounceDialog::cycleBarSpanText(const te::Edit& edit)
{
    const auto loop = edit.getTransport().getLoopRange();

    if (loop.getLength() <= te::TimeDuration::fromSeconds(0.0))
        return {};

    const auto& sequence = edit.tempoSequence;
    const double startBeat = sequence.toBeats(loop.getStart()).inBeats();
    const double endBeat = sequence.toBeats(loop.getEnd()).inBeats();

    if (endBeat <= startBeat)
        return {};

    const int firstBar = tempoGrid::barNumberForBeat(sequence, startBeat);
    int lastBar = tempoGrid::barNumberForBeat(sequence, endBeat);

    // A loop ending exactly on a bar line stops before that bar.
    if (std::abs(endBeat - tempoGrid::barStartBeatForBeat(sequence, endBeat)) < 1.0e-6)
        --lastBar;

    lastBar = std::max(firstBar, lastBar);
    return "bars " + juce::String(firstBar) + " to " + juce::String(lastBar);
}

juce::File BounceDialog::resolvedSettingsFile() const
{
    return settingsFile != juce::File{} ? settingsFile : ui_settings::file();
}

void BounceDialog::saveChoices() const
{
    const bool stemsOn = stems.getToggleState();
    UserSettingsStore::updateChild(resolvedSettingsFile(), kBounceSettingsTag,
                                   [this, stemsOn](juce::XmlElement& section) {
                                       section.setAttribute("format", formatBox.getSelectedId());
                                       section.setAttribute("depth", depthBox.getSelectedId());
                                       section.setAttribute("rate", rateBox.getSelectedId());
                                       section.setAttribute("normalize", normalizeBox.getSelectedId());
                                       section.setAttribute("dither", ditherBox.getSelectedId());
                                       section.setAttribute("bitrate", bitrateBox.getSelectedId());
                                       section.setAttribute("stems", stemsOn ? 1 : 0);
                                   });
}

void BounceDialog::restoreChoices()
{
    const auto section = UserSettingsStore::readChildCopy(resolvedSettingsFile(), kBounceSettingsTag);

    if (section == nullptr)
        return;

    auto restoreChoice = [](juce::ComboBox& box, const juce::XmlElement& xml, const char* attribute) {
        const int id = xml.getIntAttribute(attribute, 0);
        if (id > 0 && box.indexOfItemId(id) >= 0)
            box.setSelectedId(id, juce::dontSendNotification);
    };

    restoreChoice(formatBox, *section, "format");
    restoreChoice(depthBox, *section, "depth");
    restoreChoice(rateBox, *section, "rate");
    restoreChoice(normalizeBox, *section, "normalize");
    restoreChoice(ditherBox, *section, "dither");
    restoreChoice(bitrateBox, *section, "bitrate");

    if (section->hasAttribute("stems"))
        stems.setToggleState(section->getBoolAttribute("stems", false), juce::dontSendNotification);
}

void BounceDialog::pressBounceForTest()
{
    if (bounce.onClick)
        bounce.onClick();
}

void BounceDialog::selectFormatChoiceForTest(const juce::String& itemText)
{
    for (int i = 0; i < formatBox.getNumItems(); ++i) {
        if (formatBox.getItemText(i) == itemText) {
            formatBox.setSelectedId(formatBox.getItemId(i), juce::sendNotificationSync);
            return;
        }
    }
}

void BounceDialog::selectNormalizeChoiceForTest(const juce::String& itemText)
{
    for (int i = 0; i < normalizeBox.getNumItems(); ++i) {
        if (normalizeBox.getItemText(i) == itemText) {
            normalizeBox.setSelectedId(normalizeBox.getItemId(i), juce::sendNotificationSync);
            return;
        }
    }
}

void BounceDialog::setRangeSelection(bool useCycle)
{
    rangeBox.setSelectedId(useCycle && cycleAvailable ? 2 : 1, juce::dontSendNotification);
    updateControlStates();
}

void BounceDialog::setCustomRange(const juce::String& startText, const juce::String& endText)
{
    rangeBox.setSelectedId(4, juce::dontSendNotification);
    rangeStart.setText(startText, false);
    rangeEnd.setText(endText, false);
    updateControlStates();
}

bool BounceDialog::customRangeIsValid() const
{
    double startBeat = 0.0;
    double endBeat = 0.0;
    return parseBeat(rangeStart.getText(), startBeat)
           && parseBeat(rangeEnd.getText(), endBeat)
           && endBeat > startBeat;
}

void BounceDialog::updateControlStates()
{
    const int formatId = formatBox.getSelectedId();
    const bool lossy = formatId == 4 || formatId == 5;
    const int depthId = depthBox.getSelectedId();
    const bool canDither = ! lossy && depthId <= 2;
    const bool customRange = rangeBox.getSelectedId() == 4;

    depthBox.setEnabled(! lossy);
    bitrateBox.setEnabled(lossy);
    ditherBox.setEnabled(canDither);

    // A 24-bit or float bounce never dithers, even after switching back from
    // MP3, where the control was disabled.
    if (! canDither)
        ditherBox.setSelectedId(1, juce::dontSendNotification);

    rangeStart.setVisible(customRange);
    rangeEnd.setVisible(customRange);
    customRangeLabel.setVisible(customRange);
    cycleHintLabel.setVisible(rangeBox.getSelectedId() == 2 && cycleHintLabel.getText().isNotEmpty());

    // A Custom range with unreadable or reversed beats cannot bounce.
    const bool customValid = ! customRange || customRangeIsValid();
    rangeErrorLabel.setVisible(customRange && ! customValid);
    bounce.setEnabled(customValid);
    resized();
}

void BounceDialog::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void BounceDialog::applyThemeColours()
{
    const auto& theme = laf.theme();

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));

    for (auto* label : { &formatLabel, &depthLabel, &rateLabel, &rangeLabel, &normalizeLabel,
                         &bitrateLabel, &ditherLabel, &customRangeLabel, &cycleHintLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    rangeErrorLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.status_failed));

    // The primary action carries the accent fill; Cancel keeps the theme's neutral button.
    bounce.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(theme.accent_fill));
    bounce.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(theme.accent_fill));
    bounce.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(theme.accent_onFill));
    bounce.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(theme.accent_onFill));
}

ExportSettings BounceDialog::getSettings() const
{
    ExportSettings settings;

    switch (formatBox.getSelectedId()) {
        case 2: settings.format = ExportSettings::Format::aiff; break;
        case 3: settings.format = ExportSettings::Format::flac; break;
        case 4: settings.format = ExportSettings::Format::mp3; break;
        case 5: settings.format = ExportSettings::Format::aacM4a; break;
        default: settings.format = ExportSettings::Format::wav; break;
    }

    switch (depthBox.getSelectedId()) {
        case 1: settings.bitDepth = 8; break;
        case 2: settings.bitDepth = 16; break;
        case 4: settings.bitDepth = 32; break;
        default: settings.bitDepth = 24; break;
    }

    switch (rateBox.getSelectedId()) {
        case 2: settings.sampleRate = 44100.0; break;
        case 3: settings.sampleRate = 48000.0; break;
        case 4: settings.sampleRate = 88200.0; break;
        case 5: settings.sampleRate = 96000.0; break;
        case 6: settings.sampleRate = 192000.0; break;
        default: settings.sampleRate = 0.0; break;
    }

    switch (ditherBox.getSelectedId()) {
        case 2: settings.ditherMode = ExportSettings::DitherMode::tpdf; break;
        case 3: settings.ditherMode = ExportSettings::DitherMode::powr1; break;
        case 4: settings.ditherMode = ExportSettings::DitherMode::powr2; break;
        case 5: settings.ditherMode = ExportSettings::DitherMode::powr3; break;
        default: settings.ditherMode = ExportSettings::DitherMode::none; break;
    }

    switch (bitrateBox.getSelectedId()) {
        case 1: settings.mp3BitrateKbps = 128; break;
        case 2: settings.mp3BitrateKbps = 192; break;
        case 3: settings.mp3BitrateKbps = 256; break;
        case 5: settings.vbr = true; break;
        default: settings.mp3BitrateKbps = 320; break;
    }

    if (normalizeBox.getSelectedId() == 2) {
        settings.normalizePeak = true;
        settings.peakCeilingDb = -1.0;
    } else if (normalizeBox.getSelectedId() == 3) {
        settings.loudnessTargetLufs = -14.0;
        settings.peakCeilingDb = -1.0;
    } else if (normalizeBox.getSelectedId() == 4) {
        settings.loudnessTargetLufs = -16.0;
        settings.peakCeilingDb = -1.0;
    }

    settings.dither = settings.ditherMode != ExportSettings::DitherMode::none
                      && settings.bitDepth <= 16;
    settings.stems = stems.getToggleState();
    switch (rangeBox.getSelectedId()) {
        case 1: settings.rangeMode = ExportSettings::RangeMode::wholeSong; break;
        case 2: settings.rangeMode = ExportSettings::RangeMode::cycle; break;
        case 3: settings.rangeMode = ExportSettings::RangeMode::selection; break;
        case 4: settings.rangeMode = ExportSettings::RangeMode::selection; break;
        default: settings.rangeMode = ExportSettings::RangeMode::autoDetect; break;
    }

    const double startBeat = rangeStart.getText().getDoubleValue();
    const double endBeat = rangeEnd.getText().getDoubleValue();

    // Custom beats only apply to Custom range; leaving values in the fields
    // must not silently override Whole song or Cycle.
    if (rangeBox.getSelectedId() == 4 && endBeat > startBeat) {
        settings.useNumericRange = true;
        settings.rangeStartBeat = startBeat;
        settings.rangeEndBeat = endBeat;
    }

    return settings;
}

void BounceDialog::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(NormaLookAndFeel::colour(laf.theme().surface_chrome));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    // A visible outline matters against the light canvas where the window
    // shadow alone does not separate the dialog.
    g.setColour(NormaLookAndFeel::colour(laf.theme().line_edge));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md, norma::core::border::width);
}

void BounceDialog::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));

    const int rowH = px(norma::core::space::s24);
    const int labelW = px(norma::core::space::s48 * 2.4f);

    auto place = [&](juce::Label& label, juce::Component& control) {
        auto row = area.removeFromTop(rowH);
        label.setBounds(row.removeFromLeft(labelW));
        control.setBounds(row.removeFromLeft(px(norma::core::space::s48 * 3.4f)));
        area.removeFromTop(px(norma::core::space::s4));
    };

    place(formatLabel, formatBox);
    place(depthLabel, depthBox);
    place(rateLabel, rateBox);
    place(bitrateLabel, bitrateBox);
    place(rangeLabel, rangeBox);

    if (cycleHintLabel.isVisible()) {
        cycleHintLabel.setBounds(area.removeFromTop(rowH));
        area.removeFromTop(px(norma::core::space::s4));
    }

    if (rangeBox.getSelectedId() == 4) {
        auto rangeRow = area.removeFromTop(rowH);
        customRangeLabel.setBounds(rangeRow.removeFromLeft(labelW));
        rangeStart.setBounds(rangeRow.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
        rangeRow.removeFromLeft(px(norma::core::space::s4));
        rangeEnd.setBounds(rangeRow.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
        area.removeFromTop(px(norma::core::space::s4));

        if (rangeErrorLabel.isVisible()) {
            rangeErrorLabel.setBounds(area.removeFromTop(rowH));
            area.removeFromTop(px(norma::core::space::s4));
        }
    }

    place(normalizeLabel, normalizeBox);
    place(ditherLabel, ditherBox);
    stems.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(px(norma::core::space::s8));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    bounce.setBounds(buttons.removeFromRight(px(norma::core::space::s48 * 2.2f)));
    buttons.removeFromRight(px(norma::core::space::s8));
    cancel.setBounds(buttons.removeFromRight(px(norma::core::space::s48 * 1.8f)));
}

} // namespace kantus
