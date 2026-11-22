#include "ui/MasteringWindow.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"

#include <cmath>

namespace kantus {

MasteringWindow::MasteringWindow(AudioSession& sessionToUse,
                                 NormaLookAndFeel& lookAndFeel,
                                 std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 10.5f),
            juce::roundToInt(norma::core::space::s48 * 7.5f));

    title.setText("Mastering Assistant", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label) {
        label.setFont(laf.makeFont(norma::core::text::body));
        label.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(label);
    };
    setupLabel(inputLabel);
    setupLabel(predictedLabel);

    status.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(status);

    analyseButton.onClick = [this] { analyse(); };
    applyButton.onClick = [this] { apply(); };
    removeButton.onClick = [this] { remove(); };
    applyButton.setEnabled(false);
    addAndMakeVisible(analyseButton);
    addAndMakeVisible(applyButton);
    addAndMakeVisible(removeButton);

    applyThemeColours();
    refreshLabels();
}

void MasteringWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void MasteringWindow::applyThemeColours()
{
    const auto& theme = laf.theme();

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));

    for (auto* label : { &inputLabel, &predictedLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
}

void MasteringWindow::analyse()
{
    const auto range = session.getProjectController().getDefaultExportRange();
    const auto actualRange = range.has_value()
                                 ? *range
                                 : te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                 te::TimePosition::fromSeconds(0.0)
                                                     + session.getEdit().getLength());
    plan = MasteringAssistant::buildPlan(session.getEdit(), actualRange, "clean", -14.0);
    applyButton.setEnabled(plan.valid);
    refreshLabels();
}

void MasteringWindow::apply()
{
    if (!plan.valid)
        return;

    juce::String error;
    if (MasteringAssistant::applyPlan(session.getEdit(), session.getPluginHostManager(), plan, &error)) {
        // refreshLabels() rewrites the status line, so the result text comes after it.
        refreshLabels();
        status.setText("Applied. " + juce::String(plan.predictedLufs, 1) + " LUFS predicted.",
                       juce::dontSendNotification);
        if (onChanged)
            onChanged();
    } else {
        status.setText(error.isNotEmpty() ? error : "Could not apply the plan",
                       juce::dontSendNotification);
    }
}

void MasteringWindow::remove()
{
    session.getEdit().getUndoManager().beginNewTransaction("Remove Mastering Assistant");
    const bool removed = MasteringAssistant::removePlan(session.getEdit());
    plan = {};
    refreshLabels();
    status.setText(removed ? "Mastering plugins and gain removed." : "Nothing to remove.",
                   juce::dontSendNotification);

    if (removed && onChanged)
        onChanged();
}

void MasteringWindow::refreshLabels()
{
    if (plan.valid) {
        inputLabel.setText("Input  " + juce::String(plan.inputLufs, 1) + " LUFS, true peak "
                               + juce::String(plan.inputTruePeak, 1) + " dBTP, LRA "
                               + juce::String(plan.loudnessRange, 1) + " LU",
                           juce::dontSendNotification);
        predictedLabel.setText("Plan  gain " + juce::String(plan.gainDb, 1) + " dB, tilt "
                                   + juce::String(plan.tiltDb, 1) + " dB, ratio "
                                   + juce::String(plan.compressRatio, 1) + ", ceiling "
                                   + juce::String(plan.ceilingDb, 1) + " dBTP\nPredicted "
                                   + juce::String(plan.predictedLufs, 1) + " LUFS, "
                                   + juce::String(plan.predictedTruePeak, 1) + " dBTP",
                               juce::dontSendNotification);
        status.setText("Plan ready. Nothing has changed yet.", juce::dontSendNotification);
    } else {
        inputLabel.setText("No measurement yet.", juce::dontSendNotification);
        predictedLabel.setText("Analyse the cycle or the whole song to build a plan.",
                               juce::dontSendNotification);
        status.setText("No AI, no cloud. Measurement plus rules.", juce::dontSendNotification);
    }

    applyButton.setEnabled(plan.valid);
    removeButton.setEnabled(MasteringAssistant::isApplied(session.getEdit()));
}

void MasteringWindow::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void MasteringWindow::resized()
{
    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s16));
    title.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s32)));
    area.removeFromTop(juce::roundToInt(norma::core::space::s8));
    inputLabel.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s24)));
    predictedLabel.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s48)));
    status.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s24)));

    auto buttons = area.removeFromBottom(juce::roundToInt(norma::core::size::controlMd));
    analyseButton.setBounds(buttons.removeFromLeft(juce::roundToInt(norma::core::space::s48 * 2.0f)));
    buttons.removeFromLeft(juce::roundToInt(norma::core::space::s8));
    applyButton.setBounds(buttons.removeFromLeft(juce::roundToInt(norma::core::space::s48 * 1.5f)));
    buttons.removeFromLeft(juce::roundToInt(norma::core::space::s8));
    removeButton.setBounds(buttons.removeFromLeft(juce::roundToInt(norma::core::space::s48 * 1.7f)));
}

} // namespace kantus
