#include "ui/BounceDialog.h"

#include "engine/TempoGrid.h"
#include "engine/UserSettingsStore.h"
#include "ui/UiSettingsFile.h"

#include <algorithm>
#include <cmath>

namespace kantus {
namespace {

const char* const kRangeError = "Type the first bar and the last one.";
const char* const kBounceSettingsTag = "Bounce";

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

/** Reads a bar number, 1 or more. 0 for anything else. */
int parseBar(const juce::String& text)
{
    const auto trimmed = text.trim();
    return trimmed.isNotEmpty() && trimmed.containsOnly("0123456789") ? trimmed.getIntValue() : 0;
}

enum RangeChoice { wholeSongChoice = 1, cycleChoice, regionChoice, barsChoice };
constexpr int kNoDither = 1;
constexpr int kLastDitheredDepth = 2; // 8 and 16 bit

} // namespace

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
      settingsFile(std::move(settingsFileToUse))
{
    auto setupLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(label);
    };

    setupLabel(formatLabel, "Format");
    setupLabel(depthLabel, "Bit depth");
    setupLabel(rateLabel, "Sample rate");
    setupLabel(rangeLabel, "Range");
    setupLabel(normalizeLabel, "Loudness");
    setupLabel(bitrateLabel, "Quality");
    setupLabel(ditherLabel, "Dither");
    setupLabel(customRangeLabel, "From bar");
    setupLabel(customRangeTo, "to bar");
    customRangeTo.setJustificationType(juce::Justification::centred);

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

    rangeBox.addItem("The whole song", wholeSongChoice);
    if (cycleAvailable)
        rangeBox.addItem("The cycle", cycleChoice);
    rangeBox.addItem("The selected region", regionChoice);
    rangeBox.addItem("Some bars", barsChoice);
    rangeBox.setSelectedId(wholeSongChoice);
    rangeBox.onChange = [this] { updateControlStates(); };
    addAndMakeVisible(rangeBox);

    normalizeBox.addItem("As it is", 1);
    normalizeBox.addItem("Peaks at -1 dB", 2);
    normalizeBox.addItem("As loud as streaming (-14 LUFS)", 3);
    normalizeBox.addItem("A little quieter (-16 LUFS)", 4);
    normalizeBox.setSelectedId(1);
    addAndMakeVisible(normalizeBox);

    ditherBox.addItem("None", kNoDither);
    ditherBox.addItem("Standard (TPDF)", 2);
    ditherBox.addItem("Shaped, light (POW-r 1)", 3);
    ditherBox.addItem("Shaped, medium (POW-r 2)", 4);
    ditherBox.addItem("Shaped, strong (POW-r 3)", 5);
    ditherBox.setSelectedId(2);
    ditherBox.setTooltip("Hides the rounding when you save in 8 or 16 bit");
    addAndMakeVisible(ditherBox);

    bitrateBox.addItem("128 kbps", 1);
    bitrateBox.addItem("192 kbps", 2);
    bitrateBox.addItem("256 kbps", 3);
    bitrateBox.addItem("320 kbps, the best", 4);
    bitrateBox.addItem("As much as the music needs (VBR)", 5);
    bitrateBox.setSelectedId(4);
    addAndMakeVisible(bitrateBox);

    rangeStart.setTitle("First bar");
    rangeEnd.setTitle("Last bar");
    for (auto* field : { &rangeStart, &rangeEnd }) {
        NormaLookAndFeel::makeField(*field);
        field->setInputRestrictions(5, "0123456789");
        addChildComponent(field);
    }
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
            dialog->closeButtonPressed(); // deletes this window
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
    rangeBox.setSelectedId(useCycle && cycleAvailable ? cycleChoice : wholeSongChoice, juce::dontSendNotification);
    updateControlStates();
}

void BounceDialog::setCustomRange(const juce::String& startText, const juce::String& endText)
{
    rangeBox.setSelectedId(barsChoice, juce::dontSendNotification);
    rangeStart.setText(startText, false);
    rangeEnd.setText(endText, false);
    updateControlStates();
}

bool BounceDialog::customRangeIsValid() const
{
    const int first = parseBar(rangeStart.getText());
    return first > 0 && parseBar(rangeEnd.getText()) >= first;
}

void BounceDialog::updateControlStates()
{
    const bool customRange = rangeBox.getSelectedId() == barsChoice;
    const bool cycleHint = rangeBox.getSelectedId() == cycleChoice && cycleHintLabel.getText().isNotEmpty();

    // A range without two sensible bars cannot bounce.
    const bool customValid = ! customRange || customRangeIsValid();
    bounce.setEnabled(customValid);

    // Only what counts for this format shows: a quality for MP3 and M4A, a bit depth for the
    // others, and dither where the bit depth loses something.
    const auto rows = visibleRows();
    for (auto* label : { &rangeLabel, &customRangeLabel, &formatLabel, &depthLabel, &ditherLabel, &bitrateLabel,
                         &rateLabel, &normalizeLabel })
        label->setVisible(std::any_of(rows.begin(), rows.end(), [label](const auto& row) { return row.first == label; }));
    for (juce::Component* control : std::initializer_list<juce::Component*> { &depthBox, &ditherBox, &bitrateBox })
        control->setVisible(std::any_of(rows.begin(), rows.end(), [control](const auto& row) { return row.second == control; }));

    rangeStart.setVisible(customRange);
    rangeEnd.setVisible(customRange);
    customRangeTo.setVisible(customRange);
    rangeErrorLabel.setVisible(customRange && ! customValid);
    cycleHintLabel.setVisible(cycleHint);

    const int notes = rangeErrorLabel.isVisible() || cycleHint ? 1 : 0;
    const int rowStep = px(norma::core::size::controlMd + norma::core::space::s8);
    const int height = 2 * px(norma::core::space::s16) + (static_cast<int>(rows.size()) + 2) * rowStep
                       + notes * px(norma::core::space::s20) + px(norma::core::space::s8);
    setSize(px(norma::core::space::s48 * 9.0f), height);
    resized();
}

std::vector<std::pair<juce::Label*, juce::Component*>> BounceDialog::visibleRows()
{
    const int formatId = formatBox.getSelectedId();
    const bool lossy = formatId == 4 || formatId == 5;

    std::vector<std::pair<juce::Label*, juce::Component*>> rows { { &rangeLabel, &rangeBox } };
    if (rangeBox.getSelectedId() == barsChoice)
        rows.push_back({ &customRangeLabel, nullptr });
    rows.push_back({ &formatLabel, &formatBox });
    if (lossy)
        rows.push_back({ &bitrateLabel, &bitrateBox });
    else
        rows.push_back({ &depthLabel, &depthBox });
    if (! lossy && depthBox.getSelectedId() <= kLastDitheredDepth)
        rows.push_back({ &ditherLabel, &ditherBox });
    rows.push_back({ &rateLabel, &rateBox });
    rows.push_back({ &normalizeLabel, &normalizeBox });
    return rows;
}

void BounceDialog::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void BounceDialog::applyThemeColours()
{
    const auto& theme = laf.theme();

    for (auto* label : { &formatLabel, &depthLabel, &rateLabel, &rangeLabel, &normalizeLabel,
                         &bitrateLabel, &ditherLabel, &customRangeLabel, &customRangeTo, &cycleHintLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    rangeErrorLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.status_failed));

    laf.makeMain(bounce);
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

    // The other formats and depths round nothing away, whatever the hidden box says.
    const bool lossy = settings.format == ExportSettings::Format::mp3 || settings.format == ExportSettings::Format::aacM4a;
    if (lossy || settings.bitDepth > 16)
        settings.ditherMode = ExportSettings::DitherMode::none;
    settings.dither = settings.ditherMode != ExportSettings::DitherMode::none;
    settings.stems = stems.getToggleState();
    switch (rangeBox.getSelectedId()) {
        case wholeSongChoice: settings.rangeMode = ExportSettings::RangeMode::wholeSong; break;
        case cycleChoice: settings.rangeMode = ExportSettings::RangeMode::cycle; break;
        case regionChoice: settings.rangeMode = ExportSettings::RangeMode::selection; break;
        case barsChoice: settings.rangeMode = ExportSettings::RangeMode::selection; break;
        default: settings.rangeMode = ExportSettings::RangeMode::autoDetect; break;
    }

    // The bars count only while "Some bars" is chosen; numbers left in the fields must not
    // override the whole song or the cycle.
    if (rangeBox.getSelectedId() == barsChoice && customRangeIsValid()) {
        const auto start = [this](int bar) { return beatAtBar ? beatAtBar(bar) : (bar - 1) * 4.0; };
        settings.useNumericRange = true;
        settings.rangeStartBeat = start(parseBar(rangeStart.getText()));
        settings.rangeEndBeat = start(parseBar(rangeEnd.getText()) + 1);
    }

    return settings;
}

void BounceDialog::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void BounceDialog::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    const int rowH = px(norma::core::size::controlMd);
    const int gap = px(norma::core::space::s8);
    const int labelW = px(norma::core::space::s48 * 2.0f);

    laf.placeButtons(area.removeFromBottom(rowH), { &bounce, &cancel });

    for (const auto& [label, control] : visibleRows()) {
        auto row = area.removeFromTop(rowH);
        label->setBounds(row.removeFromLeft(labelW));

        if (control != nullptr) {
            control->setBounds(row);
        } else {
            const int field = px(norma::core::space::s48 * 1.5f);
            rangeStart.setBounds(row.removeFromLeft(field));
            customRangeTo.setBounds(row.removeFromLeft(px(norma::core::space::s48 * 1.25f)));
            rangeEnd.setBounds(row.removeFromLeft(field));
        }

        // What the choice means, right under it.
        auto& note = rangeErrorLabel.isVisible() ? rangeErrorLabel : cycleHintLabel;
        const auto* noteRow = rangeErrorLabel.isVisible() ? &customRangeLabel : &rangeLabel;
        if (note.isVisible() && label == noteRow)
            note.setBounds(area.removeFromTop(px(norma::core::space::s20)).withTrimmedLeft(labelW));
        area.removeFromTop(gap);
    }

    stems.setBounds(area.removeFromTop(rowH).withTrimmedLeft(labelW));
}

} // namespace kantus
