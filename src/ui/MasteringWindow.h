#pragma once

#include "engine/AudioSession.h"
#include "engine/MasteringAssistant.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

namespace kantus {

/** Measure, preview and apply the modest mastering plan. */
class MasteringWindow final : public juce::Component,
                              private AudioSession::BackgroundWork {
public:
    MasteringWindow(AudioSession& session, NormaLookAndFeel& laf,
                    std::function<void()> onChanged = {});
    ~MasteringWindow() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void analyse();
    void apply();
    void remove();
    bool isAnalysing() const noexcept { return analysing; }
    void waitForAnalysisForTest(int timeoutMs = 30000);

    bool hasPlan() const noexcept { return plan.valid; }
    bool isRemoveButtonEnabledForTest() const noexcept { return removeButton.isEnabled(); }

private:
    class WorkerThread;
    void cancelAndWaitForEditWork() override;
    void applyThemeColours();
    void refreshLabels();

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    MasteringPlan plan;
    std::shared_ptr<std::atomic<bool>> aliveToken = std::make_shared<std::atomic<bool>>(true);
    std::shared_ptr<std::atomic<std::uint64_t>> activeRequestId = std::make_shared<std::atomic<std::uint64_t>>(0);
    std::shared_ptr<std::atomic<bool>> cancelRequested = std::make_shared<std::atomic<bool>>(false);
    std::shared_ptr<std::atomic<bool>> workerDone = std::make_shared<std::atomic<bool>>(true);
    std::unique_ptr<WorkerThread> workerThread;
    bool analysing = false;

    juce::Label loudnessLabel;
    juce::ComboBox loudnessBox;
    juce::Label summary;
    juce::Label details;
    juce::Label status;
    juce::TextButton analyseButton { "Listen" };
    juce::TextButton applyButton { "Use this" };
    juce::TextButton removeButton { "Take it off" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasteringWindow)
};

} // namespace kantus
