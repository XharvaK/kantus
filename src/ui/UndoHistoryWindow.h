#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    A compact undo history list with click-to-jump, matching Logic's history window: the oldest
    change on top, the newest at the bottom, and what Redo would bring back dimmed below.

    The window listens to the edit's UndoManager, so a change made while it is open
    appears at once. Up and Down move the highlighted row and Enter jumps to it.
*/
class UndoHistoryWindow final : public juce::Component,
                                private juce::ChangeListener {
public:
    UndoHistoryWindow(te::Edit& editToUse, NormaLookAndFeel& lookAndFeel);
    ~UndoHistoryWindow() override;

    /** Stops following the edit. Call this before the edit is replaced or destroyed. */
    void detachFromEdit();

    void refresh();
    int getRowCount() const noexcept { return static_cast<int>(entries.size()); }
    juce::String getRowText(int row) const;
    /** Goes to the state of the song after this row's change. Row 0 is the song before the oldest
        change that can still be undone; the newest change is the last row. */
    bool jumpToIndex(int index);
    /** The song changed by a jump: the other views have to follow. */
    std::function<void()> onJumped;
    /** True, after it has said why, when nothing can be undone now. */
    std::function<bool()> refuses;
    int getCurrentRow() const noexcept { return currentRow; }
    int getSelectedRow() const noexcept { return selectedRow; }

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void visibilityChanged() override;

private:
    struct Entry {
        juce::String text;
        /** How many undo steps are done at this row. A request of Auris's is one row, however many
            steps it took. */
        int depth = 0;
        bool redo = false;
    };

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    juce::Rectangle<int> getRowBounds(int row) const;
    int getRowAt(int y) const;
    int getVisibleRowCount() const;
    void clampFirstVisibleRow();
    void ensureSelectedRowVisible();

    te::Edit* edit = nullptr;
    juce::UndoManager* attachedUndoManager = nullptr;
    NormaLookAndFeel& laf;
    std::vector<Entry> entries;
    int currentRow = 0;
    int selectedRow = 0;
    int hoverRow = -1;
    int firstVisibleRow = 0;
    int rowHeight = static_cast<int>(norma::core::space::s24);
    bool ignoreChanges = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UndoHistoryWindow)
};

} // namespace kantus
