#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/** One thing to pick: a Magenta player, an instrument's sound, a set of effects. */
struct CardChoice {
    juce::String id;
    juce::String group;
    juce::String title;
    juce::String detail;
    bool canListen = false; ///< a small button on the card plays it
    bool own = false;       ///< made by the user: a right click offers to rename or delete it
};

/**
    A grid of cards with one chosen, and a row of pills above it that narrows it to one group.

    The grid scrolls. Arrow keys move the choice, a double click also accepts it. Cards and pills
    keep the order they were given in. With a search field, every word typed has to be on the card.
*/
class CardPicker final : public juce::Component {
public:
    explicit CardPicker(NormaLookAndFeel& laf);
    ~CardPicker() override;

    /** Keeps the choice and the shown group when they are still there. */
    void setChoices(std::vector<CardChoice> choices);

    /** Puts a search field above the groups. */
    void addSearch(const juce::String& placeholder);
    void search(const juce::String& words);
    juce::TextEditor* getSearchField() const noexcept { return searchField.get(); }

    /** What the listen buttons show: the card being made ready or playing. An empty id clears it. */
    enum class Listening { no, making, playing };
    void setListening(const juce::String& id, Listening state);

    /** Chooses a card and brings it into sight, without a callback. False for an unknown id. */
    bool choose(const juce::String& id);
    const juce::String& getChosen() const noexcept { return chosen; }

    /** Shows one group's cards; an empty name or "All" shows every card. */
    void showGroup(const juce::String& group);
    bool fitsSearch(const CardChoice& choice) const;
    const juce::String& getShownGroup() const noexcept { return shownGroup; }
    const juce::StringArray& getGroups() const noexcept { return groups; }

    std::function<void(const juce::String& id)> onChoose;
    std::function<void()> onAccept;
    std::function<void(const juce::String& id)> onListen;
    std::function<void(const juce::String& id)> onOwnMenu;

    juce::StringArray getShownForTest() const;
    void pressListenForTest(const juce::String& id) { if (onListen) onListen(id); }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void focusGained(FocusChangeType) override { grid.repaint(); }
    void focusLost(FocusChangeType) override { grid.repaint(); }

private:
    class Card;
    class ListenButton;
    class Pill;
    class SearchKeys;

    int columns() const;
    std::vector<Card*> shownCards() const;
    void layoutCards();
    void bringIntoSight();
    void pick(const juce::String& id);

    NormaLookAndFeel& laf;
    juce::StringArray groups;
    juce::String shownGroup { "All" };
    juce::String chosen;
    juce::StringArray searchWords;
    juce::String listeningId;
    Listening listening = Listening::no;
    std::unique_ptr<SearchKeys> searchKeys; // outlives the field it listens to
    std::unique_ptr<juce::TextEditor> searchField;
    std::vector<std::unique_ptr<Pill>> pills;
    std::vector<std::unique_ptr<Card>> cards;
    juce::Component grid;
    juce::Viewport viewport;
};

} // namespace kantus
