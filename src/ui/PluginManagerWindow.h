#pragma once

#include "engine/PluginHostManager.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace kantus {

/** The VST3 plugin manager window.

    Lists every scanned VST3 type with its vendor, category, latency, enabled state and,
    for a blacklisted file, the reason it was refused. Each row offers a rescan, a
    re-enable and a hide action. A hidden plugin stays available to commands by id but
    leaves the browser lists.

    Drawn with Norma tokens only. The window is a plain Component; the shell hosts it.
*/
class PluginManagerWindow final : public juce::Component
{
public:
    enum class RowAction {
        rescan,
        enable,
        hide
    };

    PluginManagerWindow(PluginHostManager& hostToUse, NormaLookAndFeel& lookAndFeelToUse);
    ~PluginManagerWindow() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void visibilityChanged() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;

    /** Reads the host again and repaints. Message thread only. */
    void refresh();

    int getRowCount() const noexcept { return static_cast<int>(entries.size()); }
    juce::String getRowText(int row) const;

    /** Runs one row action. Returns true when the host accepted it. */
    bool triggerRowAction(int row, RowAction action);

    /** Test seam: replaces the host rows with fixed entries until refresh() is called. */
    void setEntriesForTest(std::vector<PluginHostManager::ManagedPlugin> newEntries);

    /** Renders the window off screen at the given size. Message thread only. */
    juce::Image renderPreview(int width, int height);

private:
    struct Columns {
        int name = 0;
        int vendor = 0;
        int category = 0;
        int latency = 0;
        int status = 0;
        int actions = 0;
    };

    Columns getColumns(int width) const;
    juce::Rectangle<int> getRowBounds(int row) const;
    juce::Rectangle<int> getActionBounds(int row, RowAction action) const;
    int getRowAt(int y) const;
    int getVisibleRowCount() const;
    void clampFirstVisibleRow();
    void rescanAll();
    void setStatus(juce::String message);

    PluginHostManager& host;
    NormaLookAndFeel& laf;

    std::vector<PluginHostManager::ManagedPlugin> entries;
    bool useTestEntries = false;
    bool showHidden = false;
    int firstVisibleRow = 0;
    int hoverRow = -1;
    int selectedRow = 0;
    juce::String statusMessage;

    juce::TextButton rescanAllButton { "Look for plugins" };
    juce::TextButton showHiddenButton { "Show the hidden ones" };
    juce::Rectangle<int> rowsBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginManagerWindow)
};

} // namespace kantus
