#include "ui/BounceDialog.h"

#include <cmath>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

} // namespace

BounceDialog::BounceDialog(NormaLookAndFeel& lookAndFeel,
                           bool cycleIsAvailable,
                           BounceCallback callback)
    : laf(lookAndFeel),
      onBounce(std::move(callback)),
      cycleAvailable(cycleIsAvailable)
{
    setSize(px(norma::core::space::s48 * 9.0f), px(norma::core::space::s48 * 8.0f));

    title.setText("Bounce", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_primary));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        label.setColour(juce::Label::textColourId,
                        NormaLookAndFeel::colour(laf.theme().text_secondary));
        addAndMakeVisible(label);
    };

    setupLabel(formatLabel, "Format");
    setupLabel(depthLabel, "Bit depth");
    setupLabel(rateLabel, "Sample rate");
    setupLabel(rangeLabel, "Range");
    setupLabel(normalizeLabel, "Normalize");
    setupLabel(bitrateLabel, "Bitrate");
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

    rateBox.addItem("Project", 1);
    rateBox.addItem("44.1 kHz", 2);
    rateBox.addItem("48 kHz", 3);
    rateBox.addItem("88.2 kHz", 4);
    rateBox.addItem("96 kHz", 5);
    rateBox.addItem("192 kHz", 6);
    rateBox.setSelectedId(1);
    addAndMakeVisible(rateBox);

    rangeBox.addItem("Whole song", 1);
    if (cycleAvailable)
        rangeBox.addItem("Cycle", 2);
    rangeBox.addItem("Selected region", 3);
    rangeBox.addItem("Custom range", 4);
    rangeBox.setSelectedId(cycleAvailable ? 2 : 1);
    rangeBox.onChange = [this] { updateControlStates(); };
    addAndMakeVisible(rangeBox);

    normalizeBox.addItem("None", 1);
    normalizeBox.addItem("Peak, -1 dBTP", 2);
    normalizeBox.addItem("LUFS, -14", 3);
    normalizeBox.addItem("LUFS, -16", 4);
    normalizeBox.setSelectedId(1);
    addAndMakeVisible(normalizeBox);

    ditherBox.addItem("None", 1);
    ditherBox.addItem("TPDF", 2);
    ditherBox.addItem("POW-r 1", 3);
    ditherBox.addItem("POW-r 2", 4);
    ditherBox.addItem("POW-r 3", 5);
    ditherBox.setSelectedId(2);
    ditherBox.setEnabled(false);
    ditherBox.setTooltip("Noise shaping when reducing to 8 or 16 bit");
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
    rangeStart.setInputRestrictions(10, "0123456789.");
    rangeEnd.setInputRestrictions(10, "0123456789.");
    addChildComponent(rangeStart);
    addChildComponent(rangeEnd);
    customRangeLabel.setVisible(false);

    stems.setTooltip("Write one file per track, before master plugins");
    addAndMakeVisible(stems);

    updateControlStates();

    bounce.onClick = [this] {
        if (onBounce)
            onBounce(getSettings(), stems.getToggleState());
    };
    addAndMakeVisible(bounce);

    cancel.onClick = [this] {
        if (auto* dialog = findParentComponentOfClass<juce::DialogWindow>())
            dialog->closeButtonPressed();
    };
    addAndMakeVisible(cancel);
}

void BounceDialog::setRangeSelection(bool useCycle)
{
    rangeBox.setSelectedId(useCycle && cycleAvailable ? 2 : 1, juce::dontSendNotification);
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
    customRangeLabel.setColour(juce::Label::textColourId,
                               NormaLookAndFeel::colour(laf.theme().text_secondary));
    resized();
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
    g.fillRoundedRectangle(bounds, norma::core::radius::sm);
    // A visible outline matters against the light canvas where the window
    // shadow alone does not separate the dialog.
    g.setColour(NormaLookAndFeel::colour(laf.theme().line_edge));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::sm, norma::core::border::width);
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

    if (rangeBox.getSelectedId() == 4) {
        auto rangeRow = area.removeFromTop(rowH);
        customRangeLabel.setBounds(rangeRow.removeFromLeft(labelW));
        rangeStart.setBounds(rangeRow.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
        rangeRow.removeFromLeft(px(norma::core::space::s4));
        rangeEnd.setBounds(rangeRow.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
        area.removeFromTop(px(norma::core::space::s4));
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
