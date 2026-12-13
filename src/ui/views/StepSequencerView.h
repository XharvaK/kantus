#pragma once

#include "engine/PatternRegion.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/**
    Norma step sequencer for one PatternRegion::Pattern: 16 rows by up to 64 steps.

    A click toggles a step and reports the edited step through the callback; the host
    re-renders the clip on the message thread. Velocity drives the cell brightness,
    gate draws the cell fill height, and probability, ratchet and repeat draw small
    markers so the whole step state is visible at a glance.
*/
class StepSequencerView final : public juce::Component {
public:
    using StepChanged = std::function<void(int row, int step, const PatternRegion::Step&)>;
    using StepSelected = std::function<void(int row, int step)>;
    using RowChanged = std::function<void(int row, int length, const juce::String& rate)>;

    explicit StepSequencerView(NormaLookAndFeel& lookAndFeel);
    ~StepSequencerView() override;

    void setPattern(const PatternRegion::Pattern& pattern);
    const PatternRegion::Pattern& getPattern() const noexcept { return pattern; }
    void setStepChangedCallback(StepChanged callback);
    void setStepSelectedCallback(StepSelected callback);
    void setRowChangedCallback(RowChanged callback);

    void setSelectedCell(int row, int step);
    int getSelectedRow() const noexcept { return selectedRow; }
    int getSelectedStep() const noexcept { return selectedStep; }

    /** Optional playback cursor: the step being played, or -1 for none. */
    void setPlayheadStep(int step);
    int getPlayheadStep() const noexcept { return playheadStep; }

    /** Test hook: the cell rectangle for one row and step, in component coordinates. */
    juce::Rectangle<int> getStepBoundsForTest(int row, int step) const;
    /** Test hook: runs the same toggle a click performs. */
    void toggleStepForTest(int row, int step);
    /** P4: the step cell a velocity drag last repainted, and how many such repaints it asked for. */
    juce::Rectangle<int> getVelocityRepaintAreaForTest() const noexcept
    {
        return lastVelocityRepaintArea;
    }
    int getVelocityRepaintCountForTest() const noexcept { return velocityRepaintCount; }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    struct Layout {
        juce::Rectangle<int> gutter;
        juce::Rectangle<int> grid;
        int rowHeight = 0;
        int stepWidth = 0;
    };

    Layout computeLayout() const;
    void setStep(int row, int step, PatternRegion::Step next);
    void showRowMenu(int row, juce::Point<int> screenPos);

    NormaLookAndFeel& laf;
    PatternRegion::Pattern pattern;
    StepChanged stepChanged;
    StepSelected stepSelected;
    RowChanged rowChanged;
    int selectedRow = 0;
    int selectedStep = 0;
    int playheadStep = -1;
    bool draggingVelocity = false;
    int dragStartY = 0;
    int dragStartVelocity = 100;
    int dragRow = 0;
    int dragStep = 0;
    bool velocityCommitPending = false;
    juce::Rectangle<int> lastVelocityRepaintArea;
    int velocityRepaintCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepSequencerView)
};

} // namespace kantus
