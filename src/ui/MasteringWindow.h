#pragma once

#include "engine/MasteringAssistant.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

class AudioSession;

/** Measure, preview and apply the modest mastering plan. */
class MasteringWindow final : public juce::Component {
public:
    MasteringWindow(AudioSession& session, NormaLookAndFeel& laf,
                    std::function<void()> onChanged = {});

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void analyse();
    void apply();
    void remove();

    bool hasPlan() const noexcept { return plan.valid; }

private:
    void applyThemeColours();
    void refreshLabels();

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    MasteringPlan plan;

    juce::Label title;
    juce::Label inputLabel;
    juce::Label predictedLabel;
    juce::Label status;
    juce::TextButton analyseButton { "Analyse" };
    juce::TextButton applyButton { "Apply" };
    juce::TextButton removeButton { "Remove" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasteringWindow)
};

} // namespace kantus
