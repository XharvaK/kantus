#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** A compact undo history list with click-to-jump, matching Logic's history window. */
class UndoHistoryWindow final : public juce::Component {
public:
    UndoHistoryWindow(te::Edit& editToUse, NormaLookAndFeel& lookAndFeel);

    void refresh();
    int getRowCount() const noexcept { return static_cast<int>(entries.size()); }
    juce::String getRowText(int row) const;
    /** Jumps to a history index: 0 is the oldest entry, rowCount is the present. */
    bool jumpToIndex(int index);
    int getCurrentRow() const noexcept { return currentRow; }

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    struct Entry {
        juce::String text;
        bool redo = false;
    };

    juce::Rectangle<int> getRowBounds(int row) const;

    te::Edit& edit;
    NormaLookAndFeel& laf;
    std::vector<Entry> entries;
    int currentRow = 0;
    int firstVisibleRow = 0;
    int rowHeight = 24;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UndoHistoryWindow)
};

} // namespace kantus
