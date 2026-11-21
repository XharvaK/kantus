#include "ui/UndoHistoryWindow.h"

namespace kantus {

UndoHistoryWindow::UndoHistoryWindow(te::Edit& editToUse, NormaLookAndFeel& lookAndFeel)
    : edit(editToUse),
      laf(lookAndFeel)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    refresh();
    setSize(420, 360);
}

void UndoHistoryWindow::refresh()
{
    const auto undo = edit.getUndoManager().getUndoDescriptions();
    const auto redo = edit.getUndoManager().getRedoDescriptions();
    entries.clear();

    for (const auto& description : undo)
        entries.push_back({ description, false });

    currentRow = static_cast<int>(entries.size());

    for (int i = redo.size() - 1; i >= 0; --i)
        entries.push_back({ redo[i], true });

    firstVisibleRow = juce::jlimit(0, juce::jmax(0, static_cast<int>(entries.size()) - 1),
                                   firstVisibleRow);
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
    return { 0, (row - firstVisibleRow) * rowHeight, getWidth(), rowHeight };
}

bool UndoHistoryWindow::jumpToIndex(int index)
{
    index = juce::jlimit(0, static_cast<int>(entries.size()), index);

    while (currentRow > index) {
        if (! edit.getUndoManager().undo())
            break;
        --currentRow;
    }

    while (currentRow < index) {
        if (! edit.getUndoManager().redo())
            break;
        ++currentRow;
    }

    refresh();
    return currentRow == index;
}

void UndoHistoryWindow::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));
    g.setFont(laf.makeFont(norma::core::text::label));

    const int visibleRows = juce::jmax(1, getHeight() / juce::jmax(1, rowHeight));

    for (int row = firstVisibleRow;
         row < static_cast<int>(entries.size()) && row < firstVisibleRow + visibleRows; ++row) {
        const auto bounds = getRowBounds(row);

        if (row == currentRow) {
            g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
            g.fillRect(bounds);
        }

        if (entries[static_cast<std::size_t>(row)].redo)
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        else
            g.setColour(NormaLookAndFeel::colour(row == currentRow ? t.text_primary
                                                                   : t.text_secondary));

        g.drawText(getRowText(row), bounds.reduced(8, 0), juce::Justification::centredLeft, true);
    }
}

void UndoHistoryWindow::resized()
{
}

void UndoHistoryWindow::mouseDown(const juce::MouseEvent& event)
{
    const int row = firstVisibleRow + event.getPosition().y / juce::jmax(1, rowHeight);

    if (row >= 0 && row < static_cast<int>(entries.size()))
        jumpToIndex(row);
}

void UndoHistoryWindow::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const int visibleRows = juce::jmax(1, getHeight() / juce::jmax(1, rowHeight));
    const int maxFirst = juce::jmax(0, static_cast<int>(entries.size()) - visibleRows);
    firstVisibleRow = juce::jlimit(0, maxFirst,
                                   firstVisibleRow + (wheel.deltaY > 0.0f ? -2 : 2));
    repaint();
}

} // namespace kantus
