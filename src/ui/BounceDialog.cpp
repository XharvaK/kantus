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
    setSize(px(norma::core::space::s48 * 9.0f), px(norma::core::space::s48 * 7.2f));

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

    formatBox.addItem("WAV", 1);
    formatBox.addItem("AIFF", 2);
    formatBox.addItem("FLAC", 3);
    formatBox.addItem("MP3", 4);
    formatBox.setSelectedId(1);
    formatBox.onChange = [this] {
        const bool mp3 = formatBox.getSelectedId() == 4;
        depthBox.setEnabled(!mp3);
        dither.setEnabled(!mp3 && depthBox.getSelectedId() == 1);
    };
    addAndMakeVisible(formatBox);

    depthBox.addItem("16 bit", 1);
    depthBox.addItem("24 bit", 2);
    depthBox.addItem("32 bit float", 3);
    depthBox.setSelectedId(2);
    depthBox.onChange = [this] { dither.setEnabled(depthBox.getSelectedId() == 1); };
    addAndMakeVisible(depthBox);

    rateBox.addItem("Project", 1);
    rateBox.addItem("44.1 kHz", 2);
    rateBox.addItem("48 kHz", 3);
    rateBox.addItem("96 kHz", 4);
    rateBox.setSelectedId(1);
    addAndMakeVisible(rateBox);

    rangeBox.addItem("Whole song", 1);
    if (cycleAvailable)
        rangeBox.addItem("Cycle", 2);
    rangeBox.setSelectedId(cycleAvailable ? 2 : 1);
    addAndMakeVisible(rangeBox);

    normalizeBox.addItem("None", 1);
    normalizeBox.addItem("Peak, -1 dBTP", 2);
    normalizeBox.addItem("LUFS, -14", 3);
    normalizeBox.addItem("LUFS, -16", 4);
    normalizeBox.setSelectedId(1);
    addAndMakeVisible(normalizeBox);

    dither.setTooltip("TPDF dither when reducing to 16 bit");
    dither.setToggleState(true, juce::dontSendNotification);
    addAndMakeVisible(dither);

    stems.setTooltip("Write one file per track, before master plugins");
    addAndMakeVisible(stems);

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

ExportSettings BounceDialog::getSettings() const
{
    ExportSettings settings;

    switch (formatBox.getSelectedId()) {
        case 2: settings.format = ExportSettings::Format::aiff; break;
        case 3: settings.format = ExportSettings::Format::flac; break;
        case 4: settings.format = ExportSettings::Format::mp3; break;
        default: settings.format = ExportSettings::Format::wav; break;
    }

    switch (depthBox.getSelectedId()) {
        case 1: settings.bitDepth = 16; break;
        case 3: settings.bitDepth = 32; break;
        default: settings.bitDepth = 24; break;
    }

    switch (rateBox.getSelectedId()) {
        case 2: settings.sampleRate = 44100.0; break;
        case 3: settings.sampleRate = 48000.0; break;
        case 4: settings.sampleRate = 96000.0; break;
        default: settings.sampleRate = 0.0; break;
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

    settings.dither = dither.getToggleState() && settings.bitDepth == 16;
    settings.stems = stems.getToggleState();
    switch (rangeBox.getSelectedId()) {
        case 1: settings.rangeMode = ExportSettings::RangeMode::wholeSong; break;
        case 2: settings.rangeMode = ExportSettings::RangeMode::cycle; break;
        default: settings.rangeMode = ExportSettings::RangeMode::autoDetect; break;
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
    place(rangeLabel, rangeBox);
    place(normalizeLabel, normalizeBox);

    dither.setBounds(area.removeFromTop(rowH));
    stems.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(px(norma::core::space::s8));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    bounce.setBounds(buttons.removeFromRight(px(norma::core::space::s48 * 2.2f)));
    buttons.removeFromRight(px(norma::core::space::s8));
    cancel.setBounds(buttons.removeFromRight(px(norma::core::space::s48 * 1.8f)));
}

} // namespace kantus
