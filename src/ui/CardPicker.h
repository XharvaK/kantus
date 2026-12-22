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
};

/**
    A grid of cards with one chosen, and a row of pills above it that narrows it to one group.

    The grid scrolls. Arrow keys move the choice, a double click also accepts it. Cards and pills
    keep the order they were given in.
*/
class CardPicker final : public juce::Component {
public:
    explicit CardPicker(NormaLookAndFeel& laf);
    ~CardPicker() override;

    void setChoices(std::vector<CardChoice> choices);

    /** Chooses a card and brings it into sight, without a callback. False for an unknown id. */
    bool choose(const juce::String& id);
    const juce::String& getChosen() const noexcept { return chosen; }

    /** Shows one group's cards; an empty name or "All" shows every card. */
    void showGroup(const juce::String& group);
    const juce::String& getShownGroup() const noexcept { return shownGroup; }
    const juce::StringArray& getGroups() const noexcept { return groups; }

    std::function<void(const juce::String& id)> onChoose;
    std::function<void()> onAccept;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void focusGained(FocusChangeType) override { grid.repaint(); }
    void focusLost(FocusChangeType) override { grid.repaint(); }

private:
    class Card;
    class Pill;

    int columns() const;
    std::vector<Card*> shownCards() const;
    void layoutCards();
    void bringIntoSight();
    void pick(const juce::String& id);

    NormaLookAndFeel& laf;
    juce::StringArray groups;
    juce::String shownGroup { "All" };
    juce::String chosen;
    std::vector<std::unique_ptr<Pill>> pills;
    std::vector<std::unique_ptr<Card>> cards;
    juce::Component grid;
    juce::Viewport viewport;
};

} // namespace kantus
