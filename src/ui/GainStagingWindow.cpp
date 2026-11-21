#include "ui/GainStagingWindow.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

} // namespace

GainStagingWindow::GainStagingWindow(AudioSession& sessionToUse,
                                     NormaLookAndFeel& lookAndFeel,
                                     std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 10.5f),
            juce::roundToInt(norma::core::space::s48 * 8.0f));

    title.setText("Gain Staging", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    title.setColour(juce::Label::textColourId,
                    NormaLookAndFeel::colour(laf.theme().text_primary));
    addAndMakeVisible(title);

    summary.setFont(laf.makeFont(norma::core::text::body));
    summary.setColour(juce::Label::textColourId,
                      NormaLookAndFeel::colour(laf.theme().text_secondary));
    summary.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(summary);

    status.setFont(laf.makeFont(norma::core::text::meta));
    status.setColour(juce::Label::textColourId,
                     NormaLookAndFeel::colour(laf.theme().text_tertiary));
    addAndMakeVisible(status);

    analyseButton.onClick = [this] { analyse(); };
    applyButton.onClick = [this] { apply(); };
    applyButton.setEnabled(false);
    addAndMakeVisible(analyseButton);
    addAndMakeVisible(applyButton);

    refreshLabels();
}

void GainStagingWindow::analyse()
{
    const auto range = session.getProjectController().getDefaultExportRange();
    const auto actualRange = range.has_value()
                                 ? *range
                                 : te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                 te::TimePosition::fromSeconds(0.0)
                                                     + session.getEdit().getLength());

    proposals = GainStaging::propose(session.getEdit(), actualRange, -18.0, -1.0);
    applyButton.setEnabled(! proposals.empty());
    refreshLabels();
}

void GainStagingWindow::apply()
{
    if (proposals.empty())
        return;

    const int count = static_cast<int>(proposals.size());

    if (GainStaging::apply(session.getEdit(), proposals)) {
        status.setText("Applied " + juce::String(count)
                           + (count == 1 ? " track" : " tracks")
                           + " in one undo step.",
                       juce::dontSendNotification);
        proposals.clear();
        applyButton.setEnabled(false);

        if (onChanged)
            onChanged();
    } else {
        status.setText("Could not apply the gain proposals.", juce::dontSendNotification);
    }
}

void GainStagingWindow::refreshLabels()
{
    if (proposals.empty()) {
        summary.setText("Measure the cycle range or the whole song to see a fader move per track.",
                        juce::dontSendNotification);
        status.setText("Target -18 LUFS, ceiling -1 dBTP. Nothing has changed yet.",
                       juce::dontSendNotification);
    } else {
        summary.setText(juce::String(static_cast<int>(proposals.size()))
                            + (proposals.size() == 1 ? " track measured." : " tracks measured.")
                            + " Target -18 LUFS, ceiling -1 dBTP.",
                        juce::dontSendNotification);
        status.setText("Proposals only. Apply commits every move as one undo step.",
                       juce::dontSendNotification);
    }

    repaint();
}

void GainStagingWindow::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));

    if (proposals.empty() || rowsBounds.isEmpty())
        return;

    const int rowHeight = px(norma::core::space::s24);
    const auto nameFont = laf.makeFont(norma::core::text::body);
    const auto detailFont = laf.makeFont(norma::core::text::meta);

    auto area = rowsBounds;
    int shown = 0;

    for (const auto& proposal : proposals) {
        if (area.getHeight() < rowHeight)
            break;

        auto row = area.removeFromTop(rowHeight).reduced(0, 2);
        g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
        g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);

        auto textArea = row.reduced(px(norma::core::space::s8), 0);
        g.setFont(nameFont);
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        g.drawText(proposal.name.isNotEmpty() ? proposal.name : juce::String("Track"),
                   textArea, juce::Justification::centredLeft, true);

        const auto detail = juce::String(proposal.integratedLufs, 1) + " -> "
                            + juce::String(proposal.predictedLufs, 1) + " LUFS  "
                            + (proposal.deltaDb >= 0.0 ? "+" : "")
                            + juce::String(proposal.deltaDb, 1) + " dB"
                            + (proposal.clipped ? "  (ceiling)" : "");

        g.setFont(detailFont);
        g.setColour(NormaLookAndFeel::colour(proposal.clipped ? theme.accent_fill
                                                              : theme.text_secondary));
        g.drawText(detail, textArea, juce::Justification::centredRight, true);

        ++shown;
    }

    if (shown < static_cast<int>(proposals.size()) && area.getHeight() >= rowHeight) {
        g.setFont(detailFont);
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.drawText("+" + juce::String(static_cast<int>(proposals.size()) - shown) + " more",
                   area.removeFromTop(rowHeight), juce::Justification::centredLeft, false);
    }
}

void GainStagingWindow::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));
    summary.setBounds(area.removeFromTop(px(norma::core::space::s24)));
    area.removeFromTop(px(norma::core::space::s8));
    status.setBounds(area.removeFromBottom(px(norma::core::space::s24)));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    area.removeFromBottom(px(norma::core::space::s8));
    analyseButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    applyButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.5f)));

    rowsBounds = area;
}

} // namespace kantus
