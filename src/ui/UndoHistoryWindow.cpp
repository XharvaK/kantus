#include "ui/UndoHistoryWindow.h"

#include <cmath>

namespace kantus {

namespace {

constexpr float kRowsPerWheelUnit = 8.0f;

/** Height of the title strip above the rows. */
int titleStripHeight() noexcept
{
    return static_cast<int>(norma::core::space::s32);
}

} // namespace

UndoHistoryWindow::UndoHistoryWindow(te::Edit& editToUse, NormaLookAndFeel& lookAndFeel)
    : edit(&editToUse),
      laf(lookAndFeel)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    attachedUndoManager = &editToUse.getUndoManager();
    attachedUndoManager->addChangeListener(this);
    refresh();
    selectedRow = currentRow;
    setSize(420, 360);
}

UndoHistoryWindow::~UndoHistoryWindow()
{
    if (attachedUndoManager != nullptr)
        attachedUndoManager->removeChangeListener(this);
}

void UndoHistoryWindow::detachFromEdit()
{
    if (attachedUndoManager != nullptr)
        attachedUndoManager->removeChangeListener(this);

    attachedUndoManager = nullptr;
    edit = nullptr;
    refresh();
}

void UndoHistoryWindow::changeListenerCallback(juce::ChangeBroadcaster*)
{
    if (! ignoreChanges)
        refresh();
}

void UndoHistoryWindow::visibilityChanged()
{
    if (isVisible())
        refresh();
}

void UndoHistoryWindow::refresh()
{
    entries.clear();
    currentRow = 0;

    if (edit != nullptr)
    {
        const auto undo = edit->getUndoManager().getUndoDescriptions();
        const auto redo = edit->getUndoManager().getRedoDescriptions();

        for (const auto& description : undo)
            entries.push_back({ description, false });

        currentRow = static_cast<int>(entries.size());

        for (int i = redo.size() - 1; i >= 0; --i)
            entries.push_back({ redo[i], true });
    }

    selectedRow = juce::jlimit(0, static_cast<int>(entries.size()), selectedRow);
    clampFirstVisibleRow();
    repaint();
}

juce::String UndoHistoryWindow::getRowText(int row) const
{
    if (row < 0 || row >= static_cast<int>(entries.size()))
        return {};

    const auto& entry = entries[static_cast<std::size_t>(row)];
    return juce::String(row + 1) + "  " + entry.text + (entry.redo ? "  (redo)" : "");
}

juce::Rectangle<int> UndoHistoryWindow::getRowBounds(int row) const
{
    return { 0, titleStripHeight() + (row - firstVisibleRow) * rowHeight, getWidth(), rowHeight };
}

int UndoHistoryWindow::getRowAt(int y) const
{
    if (y < titleStripHeight())
        return -1;

    const int row = firstVisibleRow + (y - titleStripHeight()) / juce::jmax(1, rowHeight);
    return (row >= 0 && row < static_cast<int>(entries.size())) ? row : -1;
}

int UndoHistoryWindow::getVisibleRowCount() const
{
    return juce::jmax(1, (getHeight() - titleStripHeight()) / juce::jmax(1, rowHeight));
}

void UndoHistoryWindow::clampFirstVisibleRow()
{
    const int maxFirst = juce::jmax(0, static_cast<int>(entries.size()) - getVisibleRowCount());
    firstVisibleRow = juce::jlimit(0, maxFirst, firstVisibleRow);
}

void UndoHistoryWindow::ensureSelectedRowVisible()
{
    const int visibleRows = getVisibleRowCount();

    if (selectedRow < firstVisibleRow)
        firstVisibleRow = selectedRow;
    else if (selectedRow >= firstVisibleRow + visibleRows)
        firstVisibleRow = selectedRow - visibleRows + 1;

    clampFirstVisibleRow();
}

bool UndoHistoryWindow::jumpToIndex(int index)
{
    if (edit == nullptr)
        return false;

    auto& undoManager = edit->getUndoManager();
    index = juce::jlimit(0, static_cast<int>(entries.size()), index);

    {
        // Each undo or redo sends a change message; the loop tracks the row itself
        // and refresh() below reads the final state once.
        juce::ScopedValueSetter<bool> ignore(ignoreChanges, true);

        while (currentRow > index) {
            if (! undoManager.undo())
                break;
            --currentRow;
        }

        while (currentRow < index) {
            if (! undoManager.redo())
                break;
            ++currentRow;
        }
    }

    refresh();
    return currentRow == index;
}

void UndoHistoryWindow::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    auto content = getLocalBounds();
    const auto titleStrip = content.removeFromTop(titleStripHeight());

    // The content component carries the window's own chrome: a title strip and a frame.
    g.setColour(NormaLookAndFeel::colour(t.surface_raised));
    g.fillRect(titleStrip);
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::heading));
    g.drawText("Undo History",
               titleStrip.reduced(static_cast<int>(norma::core::space::s8), 0),
               juce::Justification::centredLeft, true);

    if (entries.empty()) {
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText("No changes yet.", content, juce::Justification::centred, true);
    } else {
        g.setFont(laf.makeFont(norma::core::text::label));
        const int visibleRows = getVisibleRowCount();

        for (int row = firstVisibleRow;
             row < static_cast<int>(entries.size()) && row < firstVisibleRow + visibleRows; ++row) {
            const auto bounds = getRowBounds(row);

            if (row == currentRow) {
                g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                g.fillRect(bounds);
            }

            if (row == hoverRow) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRect(bounds);
            }

            if (row == selectedRow) {
                g.setColour(NormaLookAndFeel::colour(t.state_selected));
                g.fillRect(bounds);
            }

            if (entries[static_cast<std::size_t>(row)].redo)
                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            else
                g.setColour(NormaLookAndFeel::colour(row == currentRow || row == selectedRow
                                                         ? t.text_primary
                                                         : t.text_secondary));

            g.drawText(getRowText(row), bounds.reduced(static_cast<int>(norma::core::space::s8), 0),
                       juce::Justification::centredLeft, true);
        }
    }

    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRect(getLocalBounds(), static_cast<int>(norma::core::border::width));
}

void UndoHistoryWindow::resized()
{
    clampFirstVisibleRow();
}

void UndoHistoryWindow::mouseDown(const juce::MouseEvent& event)
{
    // Only a left click jumps; a right click (context menu) must leave the history alone.
    if (! event.mods.isLeftButtonDown() || event.mods.isPopupMenu())
        return;

    const int row = getRowAt(event.getPosition().y);

    if (row >= 0) {
        selectedRow = row;
        jumpToIndex(row);
    }
}

void UndoHistoryWindow::mouseMove(const juce::MouseEvent& event)
{
    const int row = getRowAt(event.getPosition().y);

    if (row != hoverRow) {
        hoverRow = row;
        repaint();
    }
}

void UndoHistoryWindow::mouseExit(const juce::MouseEvent&)
{
    if (hoverRow != -1) {
        hoverRow = -1;
        repaint();
    }
}

void UndoHistoryWindow::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    const int rows = juce::jmax(1, juce::roundToInt(std::abs(wheel.deltaY) * kRowsPerWheelUnit));
    firstVisibleRow += wheel.deltaY > 0.0f ? -rows : rows;
    clampFirstVisibleRow();
    repaint();
}

bool UndoHistoryWindow::keyPressed(const juce::KeyPress& key)
{
    if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey) {
        const int step = key.getKeyCode() == juce::KeyPress::upKey ? -1 : 1;
        selectedRow = juce::jlimit(0, static_cast<int>(entries.size()), selectedRow + step);
        ensureSelectedRowVisible();
        repaint();
        return true;
    }

    if (key == juce::KeyPress::returnKey) {
        jumpToIndex(selectedRow);
        return true;
    }

    return false;
}

} // namespace kantus
