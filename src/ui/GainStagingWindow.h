#pragma once

#include "engine/GainStaging.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace kantus {

class AudioSession;

/** Measures every track and applies the suggested fader moves as one undo step. */
class GainStagingWindow final : public juce::Component {
public:
    GainStagingWindow(AudioSession& session, NormaLookAndFeel& laf,
                      std::function<void()> onChanged = {});

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    void analyse();
    void apply();

    int getProposalCount() const noexcept { return static_cast<int>(proposals.size()); }
    bool hasProposals() const noexcept { return ! proposals.empty(); }
    int getFirstVisibleProposal() const noexcept { return firstVisibleProposal; }

private:
    void applyThemeColours();
    void refreshLabels();
    void clampFirstVisibleProposal();

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    std::vector<TrackGainProposal> proposals;
    int firstVisibleProposal = 0;

    juce::Label title;
    juce::Label summary;
    juce::Label status;
    juce::TextButton analyseButton { "Analyse" };
    juce::TextButton applyButton { "Apply" };

    juce::Rectangle<int> rowsBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainStagingWindow)
};

} // namespace kantus
