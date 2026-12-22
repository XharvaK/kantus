#pragma once

#include "ui/KantusIcons.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/** The ways into an empty song, in the owner's order. */
enum class StartAction { hum, describe, record, jam, open };

/**
    What the timeline shows while the song has no tracks: five ways to start, each a card with one
    button. With less room the cards become rows, and with very little room only the buttons stay.
    Clicks beside the buttons reach the timeline underneath.
*/
class StartScreen final : public juce::Component {
public:
    enum class Mode { cards, rows, buttons };

    explicit StartScreen(NormaLookAndFeel& laf);
    ~StartScreen() override;

    /** Describing a song needs Auris; without them that card says so. */
    void setAurisHere(bool isHere);
    /** The keys shown beside the buttons, read from the owner's shortcuts. */
    void setKeyFor(StartAction action, const juce::String& key);

    Mode getMode() const noexcept { return mode; }
    juce::Button& getButton(StartAction action) const;
    juce::String getWordsFor(StartAction action) const;

    std::function<void(StartAction action, juce::Component& source)> onStart;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    class Card;

    Card& cardFor(StartAction action) const;
    void applyColours();

    NormaLookAndFeel& laf;
    std::vector<std::unique_ptr<Card>> cards;
    Mode mode = Mode::cards;
    juce::Rectangle<int> titleBounds;
    juce::Rectangle<int> subtitleBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StartScreen)
};

} // namespace kantus
