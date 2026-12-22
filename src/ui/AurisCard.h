#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/** The card above the ask line: what was asked, and what Auris said. It stays until it is closed
    or the next request starts. */
class AurisCard final : public juce::Component {
public:
    struct Answer {
        juce::String question;
        juce::String reply; // plain text
        bool failed = false;
    };

    explicit AurisCard(NormaLookAndFeel& laf);
    ~AurisCard() override;

    void show(Answer newAnswer);
    void dismiss();
    const Answer& getAnswer() const noexcept { return answer; }

    /** Height for this width. A long answer is cut at maxHeight; the conversation has all of it. */
    int preferredHeight(int width, int maxHeight) const;

    std::function<void()> onWholeConversation;
    std::function<void()> onAskAgain;
    std::function<void()> onClosed;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    juce::TextLayout layoutFor(const juce::String& text, juce::Font font, std::uint32_t argb, float width) const;
    juce::TextLayout questionLayout(float width) const;
    juce::TextLayout replyLayout(float width) const;
    void applyColours();

    NormaLookAndFeel& laf;
    Answer answer;
    juce::TextButton closeButton { "Close" };
    juce::TextButton againButton { "Ask again" };
    juce::TextButton conversationButton { "Whole conversation" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AurisCard)
};

} // namespace kantus
