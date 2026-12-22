#pragma once

#include "engine/AudioSession.h"
#include "engine/GainStaging.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/** Measures every track and applies the suggested fader moves as one undo step. */
class GainStagingWindow final : public juce::Component,
                                private AudioSession::BackgroundWork {
public:
    GainStagingWindow(AudioSession& session, NormaLookAndFeel& laf,
                      std::function<void()> onChanged = {});
    ~GainStagingWindow() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    void analyse();
    void apply();
    bool isAnalysing() const noexcept { return analysing; }
    void waitForAnalysisForTest(int timeoutMs = 30000);

    int getProposalCount() const noexcept { return static_cast<int>(proposals.size()); }
    bool hasProposals() const noexcept { return ! proposals.empty(); }
    int getFirstVisibleProposal() const noexcept { return firstVisibleProposal; }

private:
    class WorkerThread;
    void cancelAndWaitForEditWork() override;
    void applyThemeColours();
    void refreshLabels();
    void clampFirstVisibleProposal();
    /** As tall as its rows, up to a dozen; more rows scroll. */
    void fitHeight();

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    std::vector<TrackGainProposal> proposals;
    int firstVisibleProposal = 0;
    std::shared_ptr<std::atomic<bool>> aliveToken = std::make_shared<std::atomic<bool>>(true);
    std::shared_ptr<std::atomic<std::uint64_t>> activeRequestId = std::make_shared<std::atomic<std::uint64_t>>(0);
    std::shared_ptr<std::atomic<bool>> cancelRequested = std::make_shared<std::atomic<bool>>(false);
    std::shared_ptr<std::atomic<bool>> workerDone = std::make_shared<std::atomic<bool>>(true);
    std::unique_ptr<WorkerThread> workerThread;
    bool analysing = false;

    juce::Label summary;
    juce::Label status;
    juce::TextButton analyseButton { "Listen" };
    juce::TextButton applyButton { "Use these" };

    juce::Rectangle<int> rowsBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainStagingWindow)
};

} // namespace kantus
