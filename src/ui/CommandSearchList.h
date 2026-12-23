#pragma once

#include "engine/PlainRequest.h"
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
    What opens above the ask line while something is typed: Auris first, then every command,
    track, marker and plugin whose words match.

    The list runs no model logic itself. It invokes the same CommandRegistry callbacks the menus
    and shortcuts use. It has no text field and never takes the keyboard: the ask line owns both
    and drives the list. Commands that cannot run now stay listed but dimmed, and choosing one
    keeps the list open with a line that says so.
*/
class CommandSearchList final : public juce::Component {
public:
    enum class Kind { ask, request, command, track, marker, plugin, example, everything };

    struct Item {
        Kind kind = Kind::command;
        juce::String id;
        juce::String label;
        /** A command's own name when the label says more: "Undo" for "Undo Mute Bass". */
        juce::String name;
        juce::String detail;
        /** The menu a command belongs to. It can be typed, and shows when there is no detail. */
        juce::String group;
        juce::String shortcut;
        int trackIndex = -1;
        double markerBeat = 0.0;
        /** It goes to Auris, or Magenta plays it. */
        bool magenta = false;
    };

    /** What the first row offers. */
    enum class AskRow {
        none,  // Auris isn't there: only commands are listed.
        ready, // Enter sends the words to Auris.
        busy   // Auris is still working, so the row is shown but cannot run.
    };

    CommandSearchList(AudioSession& session, commands::CommandRegistry& registry, NormaLookAndFeel& laf);

    /** Shows the list for the words. Without words it has what ran last, then everything that can run now. */
    void open(const juce::String& query);
    /** Shows a few sentences that work in this song, for someone who has typed nothing. False when
        there are none. No row is marked, so Enter does nothing yet. */
    bool openExamples();
    bool isShowingExamples() const noexcept { return isVisible() && ! exampleItems.empty(); }
    void close();
    bool isOpen() const noexcept { return isVisible(); }

    void setQuery(const juce::String& query);
    const juce::String& getQuery() const noexcept { return query; }
    void setAskRow(AskRow newState);
    AskRow getAskRow() const noexcept { return askRow; }

    /** Rebuilds the searchable item list from the live session. */
    void rebuildItems();

    /** How well text matches the words typed: -1 means no match, higher is better. Every word
        must begin a word of the name, or of the name and its description. */
    static int matchScore(const juce::String& query, const Item& item);
    /** Letters in order, for one short word such as "bnc" for Bounce. -1 means no match. */
    static int fuzzyScore(const juce::String& query, const juce::String& text);

    const std::vector<Item>& filteredItems() const noexcept { return filtered; }
    const std::vector<Item>& allItems() const noexcept { return items; }

    int getSelectedIndex() const noexcept { return selectedIndex; }
    const Item* getSelectedItem() const;
    void moveSelection(int delta);
    /** Runs the marked row. False when it cannot run now; the list then stays open. */
    bool activateSelected();

    /** The height the rows on offer need, never more than maxHeight. */
    int preferredHeight(int maxHeight) const;
    int getVisibleRowCount() const;
    int getFirstVisibleRow() const noexcept { return firstVisibleRow; }
    const juce::String& getStatusText() const noexcept { return statusText; }
    /** The words were a question, or change nothing: the answer is all there is. */
    bool isOnlyAnswer() const noexcept { return reason.isNotEmpty() && filtered.empty(); }

    /** The line under the rows: how many there are, or why there are none. */
    juce::String footerText() const;

    /** True when the detail text drawn for the row at index is not cut, such as the reason an
        unavailable command gives. */
    bool detailTextFits(int index) const;

    std::function<void(const juce::String& words)> onAsk;
    /** Reads words that Kantus can carry out without Auris, such as "tempo 92". */
    std::function<std::optional<PlainRequest>(const juce::String& words)> understand;
    std::function<void(const PlainRequest& request)> onRequest;
    struct Example {
        juce::String words;
        bool magenta = false;
    };
    std::function<std::vector<Example>()> examples;
    /** Someone picked an example: its words go into the line. */
    std::function<void(const juce::String& words)> onExample;
    /** The last row under the examples: every command. */
    std::function<void()> onEverything;
    std::function<void(const juce::String& id)> onCommandRun; ///< after a command did its work
    std::function<void(int trackIndex)> onTrackChosen;
    std::function<void(const juce::String& pluginId)> onPluginChosen;
    /** A row ran. The ask line clears itself and gives the keyboard back. */
    std::function<void()> onDone;
    /** The number of rows changed, so the list wants another height. */
    std::function<void()> onHeightChanged;

    void paint(juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override { repaint(); }
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    void refreshFilter();
    void setStatus(const juce::String& text);
    void ensureSelectedRowVisible();
    void clampFirstVisibleRow();
    juce::Rectangle<int> rowsArea() const;
    int rowAtPosition(juce::Point<int> position) const;
    bool isItemAvailable(const Item& item) const;
    int labelColumnWidth() const;
    static juce::StringArray recentCommands();
    static void rememberCommand(const juce::String& id);

    AudioSession& session;
    commands::CommandRegistry& registry;
    NormaLookAndFeel& laf;
    juce::String query;
    std::vector<Item> items;
    std::vector<Item> filtered;
    std::vector<Item> exampleItems; ///< while they are shown
    AskRow askRow = AskRow::none;
    std::optional<PlainRequest> request;
    juce::String reason; ///< why what was typed changes nothing
    int totalMatchCount = 0;
    int selectedIndex = 0;
    int firstVisibleRow = 0;
    juce::String statusText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandSearchList)
};

} // namespace kantus
