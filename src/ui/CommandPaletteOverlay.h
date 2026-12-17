#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

class AudioSession;

namespace commands {
class CommandRegistry;
}

/**
    Ctrl+Shift+P command palette over commands, tracks, markers and plug-ins.

    The overlay never runs model logic itself, it invokes the same CommandRegistry
    callbacks the menus and shortcuts use. Single-key shortcuts stay disabled while
    the search field owns the keyboard. Disabled commands stay listed but dimmed, and
    choosing one keeps the palette open with a status line.
*/
class CommandPaletteOverlay final : public juce::Component,
                                    private juce::KeyListener {
public:
    enum class Kind { command, track, marker, plugin };

    struct Item {
        Kind kind = Kind::command;
        juce::String id;
        juce::String label;
        juce::String detail;
        juce::String shortcut;
        int trackIndex = -1;
        double markerBeat = 0.0;
    };

    CommandPaletteOverlay(AudioSession& session,
                          commands::CommandRegistry& registry,
                          Appearance appearance = Appearance::dark);
    ~CommandPaletteOverlay() override;

    void open();
    void close();
    bool isOpen() const noexcept { return isVisible(); }

    /** Rebuilds the searchable item list from the live session. */
    void rebuildItems();

    /** Switches the palette to another Norma appearance and repaints. */
    void setAppearance(Appearance newAppearance);

    /** Fuzzy score: -1 means no subsequence match, higher is better. */
    static int fuzzyScore(const juce::String& query, const juce::String& text);

    const std::vector<Item>& filteredItems() const noexcept;
    const std::vector<Item>& allItems() const noexcept { return items; }

    void setQueryForTest(const juce::String& query);
    juce::String getQuery() const;
    int getSelectedIndex() const noexcept { return selectedIndex; }
    void moveSelection(int delta);
    void activateSelectedForTest();
    const Item* getSelectedItem() const;

    juce::String getStatusTextForTest() const { return statusText; }
    int getFirstVisibleRowForTest() const noexcept { return firstVisibleRow; }
    int getVisibleRowCountForTest() const { return getVisibleRowCount(); }

    /** True when the detail text drawn for the filtered row at index is not cut, such as the reason an
        unavailable command gives. */
    bool detailTextFitsForTest(int index) const;

    /** True while the palette owns the keyboard, so global single keys must not fire. */
    bool shouldBlockSingleKeyShortcuts() const noexcept { return isOpen(); }

    juce::Component* getPreviousFocus() const noexcept { return previousFocus; }
    void setPreviousFocusForTest(juce::Component* component) noexcept { previousFocus = component; }

    std::function<void(int)> onTrackChosen;
    std::function<void(const juce::String&)> onPluginChosen;

    void paint(juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    class OutsideClickWatcher;

    void refreshFilter();
    void activateCurrent();
    void setStatus(const juce::String& text);
    void ensureSelectedRowVisible();
    void clampFirstVisibleRow();
    void applyQueryEditorColours();
    void startWatchingOutsideClicks();
    void stopWatchingOutsideClicks();
    juce::Rectangle<int> rowsArea() const;
    int getVisibleRowCount() const;
    int rowAtPosition(juce::Point<int> position) const;
    bool isItemAvailable(const Item& item) const;
    juce::Colour colour(std::uint32_t argb) const { return juce::Colour(argb); }

    AudioSession& session;
    commands::CommandRegistry& registry;
    Appearance appearance;
    NormaLookAndFeel laf;
    juce::TextEditor queryEditor;
    std::vector<Item> items;
    std::vector<Item> filtered;
    int totalMatchCount = 0;
    int selectedIndex = 0;
    int firstVisibleRow = 0;
    juce::String statusText;
    std::unique_ptr<OutsideClickWatcher> outsideClickWatcher;
    juce::Component::SafePointer<juce::Component> watchedParent;
    juce::Component::SafePointer<juce::Component> previousFocus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandPaletteOverlay)
};

} // namespace kantus
