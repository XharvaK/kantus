#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace kantus {

class AudioSession;

namespace commands {
class CommandRegistry;
}

/**
    Ctrl+K command palette over commands, tracks, markers and plug-ins.

    The overlay is a keyboard surface only: it never runs model logic itself,
    it invokes the same CommandRegistry callbacks the menus and shortcuts use.
    Single-key shortcuts stay disabled while the search field owns the keyboard.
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

    /** Fuzzy score: -1 means no subsequence match, higher is better. */
    static int fuzzyScore(const juce::String& query, const juce::String& text);

    std::vector<Item> filteredItems() const;
    const std::vector<Item>& allItems() const noexcept { return items; }

    void setQueryForTest(const juce::String& query);
    juce::String getQuery() const;
    int getSelectedIndex() const noexcept { return selectedIndex; }
    void moveSelection(int delta);
    void activateSelectedForTest();
    const Item* getSelectedItem() const;

    /** True while the palette owns the keyboard, so global single keys must not fire. */
    bool shouldBlockSingleKeyShortcuts() const noexcept { return isOpen(); }

    juce::Component* getPreviousFocus() const noexcept { return previousFocus; }
    void setPreviousFocusForTest(juce::Component* component) noexcept { previousFocus = component; }

    std::function<void(int)> onTrackChosen;
    std::function<void(const juce::String&)> onPluginChosen;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

private:
    void refreshFilter();
    void activateCurrent();
    juce::Colour colour(std::uint32_t argb) const { return juce::Colour(argb); }

    AudioSession& session;
    commands::CommandRegistry& registry;
    Appearance appearance;
    NormaLookAndFeel laf;
    juce::TextEditor queryEditor;
    std::vector<Item> items;
    std::vector<Item> filtered;
    int selectedIndex = 0;
    juce::Component::SafePointer<juce::Component> previousFocus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandPaletteOverlay)
};

} // namespace kantus
