#pragma once

#include "engine/PatternRegion.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/**
    The step grid of one pattern: a row for each drum or note, time from left to right.

    A click turns a step on or off, and dragging paints. Shift and drag up or down sets how loud a
    step is. Rows lie on one time line, so a row of eighths has wider steps, and a row that starts
    again earlier shows its repeats dimmed; a click there changes the step they repeat.
*/
class StepSequencerView final : public juce::Component,
                                public juce::SettableTooltipClient {
public:
    using StepChanged = std::function<void(int row, int step, const PatternRegion::Step&)>;
    using StepSelected = std::function<void(int row, int step)>;

    explicit StepSequencerView(NormaLookAndFeel& lookAndFeel);
    ~StepSequencerView() override;

    void setPattern(const PatternRegion::Pattern& pattern);
    const PatternRegion::Pattern& getPattern() const noexcept { return pattern; }
    void setStepChangedCallback(StepChanged callback);
    void setStepSelectedCallback(StepSelected callback);

    /** The whole pattern after one gesture: a click, a painted line, a drag of the loudness. */
    std::function<void(const PatternRegion::Pattern& pattern, const juce::String& undoName)> onPatternEdited;
    /** A row's name was clicked, or a step was turned on. */
    std::function<void(int note, int velocity)> onHear;
    /** The menu of a row, by its name. */
    std::function<void(int row, juce::Point<int> screenPosition)> onRowMenu;
    /** What a row is called. Without it, rows have the names of their notes. */
    std::function<juce::String(int note)> nameForNote;

    void setBeatsPerBar(double beats);

    void setSelectedCell(int row, int step);
    int getSelectedRow() const noexcept { return selectedRow; }
    int getSelectedStep() const noexcept { return selectedStep; }

    /** Where the song plays, in beats from the start of the region, or -1. */
    void setPlayheadBeat(double beat);

    /** The beats one screen of the grid covers: whole bars, as long as the longest row. */
    double getShownBeats() const;

    /** Test hook: the cell rectangle for one row and step, in component coordinates. */
    juce::Rectangle<int> getStepBoundsForTest(int row, int step) const;
    /** Test hook: the area of a row's name. */
    juce::Rectangle<int> getRowNameBoundsForTest(int row) const;
    /** Test hook: runs the same toggle a click performs. */
    void toggleStepForTest(int row, int step);
    /** P4: the step cell a velocity drag last repainted, and how many such repaints it asked for. */
    juce::Rectangle<int> getVelocityRepaintAreaForTest() const noexcept { return lastVelocityRepaintArea; }
    int getVelocityRepaintCountForTest() const noexcept { return velocityRepaintCount; }

    /** The size at which every row and every step of one bar is comfortable to hit. */
    static juce::Point<int> preferredSize() noexcept;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

private:
    struct Layout {
        juce::Rectangle<int> names;
        juce::Rectangle<int> ruler;
        juce::Rectangle<int> grid;
        int rowHeight = 0;
        double pixelsPerBeat = 0.0;
        double beats = 4.0;
    };
    struct Cell {
        int row = -1;
        int step = -1;
        /** Which repeat of the row, 0 for the steps themselves. */
        int repeat = 0;
        bool operator==(const Cell&) const = default;
    };

    Layout computeLayout() const;
    /** Rows that are there, from the top. */
    std::vector<int> shownRows() const;
    int lineOf(int row) const;
    juce::Rectangle<int> boundsOf(const Layout& layout, const Cell& cell) const;
    Cell cellAt(const Layout& layout, juce::Point<int> position) const;
    void paintCell(juce::Graphics& g, const Layout& layout, const Cell& cell) const;
    void paintUpTo(const Cell& cell);
    void commit(const juce::String& undoName);
    PatternRegion::Step& stepAt(int row, int step);
    juce::String nameOf(int row) const;

    NormaLookAndFeel& laf;
    PatternRegion::Pattern pattern;
    StepChanged stepChanged;
    StepSelected stepSelected;
    double beatsPerBar = 4.0;
    int selectedRow = 0;
    int selectedStep = 0;
    double playheadBeat = -1.0;
    Cell hovered;

    enum class Gesture { none, paint, loudness };
    Gesture gesture = Gesture::none;
    bool paintsOn = false;
    bool changed = false;
    Cell lastPainted;
    int dragStartY = 0;
    int dragStartVelocity = 100;
    juce::Rectangle<int> lastVelocityRepaintArea;
    int velocityRepaintCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepSequencerView)
};

} // namespace kantus
