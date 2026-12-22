#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/** The one question about a Magenta track, asked the same way in the track header, the strip and
    the player's card: does it play live with you, or does it play its takes? */
class LiveSwitch final : public juce::Component {
public:
    explicit LiveSwitch(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
    {
        liveButton.setConnectedEdges(juce::Button::ConnectedOnRight);
        takesButton.setConnectedEdges(juce::Button::ConnectedOnLeft);

        for (auto* button : { &liveButton, &takesButton }) {
            button->setWantsKeyboardFocus(true);
            addAndMakeVisible(*button);
        }

        liveButton.onClick = [this] { choose(true); };
        takesButton.onClick = [this] { choose(false); };
        show(false);
        applyThemeColours();
    }

    std::function<void(bool live)> onChange;

    /** Shows what is true; tells nobody. */
    void show(bool playsLive)
    {
        live = playsLive;
        liveButton.setToggleState(live, juce::dontSendNotification);
        takesButton.setToggleState(! live, juce::dontSendNotification);
    }

    /** Why it can't be live now, or empty. */
    void setBlocked(const juce::String& reason)
    {
        liveButton.setEnabled(reason.isEmpty());
        takesButton.setEnabled(reason.isEmpty());
        liveButton.setTooltip(reason.isEmpty() ? "It plays along now, with what it hears. Where it has a take, the take plays" : reason);
        takesButton.setTooltip(reason.isEmpty() ? "It plays what it wrote or recorded" : reason);
    }

    bool isLive() const noexcept { return live; }
    bool isBlocked() const noexcept { return ! liveButton.isEnabled(); }
    juce::String getLiveTooltip() const { return const_cast<juce::TextButton&>(liveButton).getTooltip(); }
    void choose(bool playsLive)
    {
        const bool changed = playsLive != live;
        show(playsLive);

        if (changed && onChange)
            onChange(playsLive);
    }

    int getPreferredWidth() const { return laf.fittedWidth(liveButton) + laf.fittedWidth(takesButton); }

    void applyThemeColours()
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();

        for (auto* button : { &liveButton, &takesButton }) {
            button->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_base));
            button->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_tertiary));
        }

        liveButton.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.ai_fill));
        liveButton.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(d.ai_onFill));
        takesButton.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.surface_raised));
        takesButton.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
    }

    void resized() override
    {
        auto area = getLocalBounds();
        const int first = laf.fittedWidth(liveButton), both = getPreferredWidth();
        liveButton.setBounds(area.removeFromLeft(both > 0 ? area.getWidth() * first / both : 0));
        takesButton.setBounds(area);
    }

    void lookAndFeelChanged() override { applyThemeColours(); }

private:
    NormaLookAndFeel& laf;
    juce::TextButton liveButton { "Live" }, takesButton { "Takes" };
    bool live = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiveSwitch)
};

} // namespace kantus
