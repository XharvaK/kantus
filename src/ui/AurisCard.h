#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace kantus {

/** The card above the ask line: what was asked, what changed, and what Auris said. It stays until
    it is closed or the next request starts. */
class AurisCard final : public juce::Component {
public:
    enum class Kind {
        talk,      ///< an answer in words
        done,      ///< the song changed
        takenBack, ///< the change was undone
        question   ///< may these recordings go?
    };

    struct Row {
        juce::String place; ///< "Bars 21 to 28"
        juce::String text;  ///< "Another take for Bass"
        juce::String tag;   ///< "Magenta"
        double beat = -1.0; ///< where a click goes; negative stays put
        juce::String trackId;
    };

    struct Answer {
        juce::String question;
        juce::String reply; // plain text
        bool failed = false;
        Kind kind = Kind::talk;
        juce::String headline;
        std::vector<Row> rows;
        juce::String note;
        bool asksAboutOne = false; ///< a question about one recording, not several
        juce::String undoLabel { "Undo" };
        bool undoKeyWorks = false;  ///< Ctrl+Z does the same right now
        bool canHearBefore = false;
        bool canBringBack = false;
        bool conversationOpen = false;
    };

    /** The most rows shown; the rest is counted in one line. */
    static constexpr int maxRows = 6;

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
    std::function<void()> onSoundsGood;
    std::function<void()> onUndo;
    std::function<void()> onBringBack;
    std::function<void()> onHearBefore;
    std::function<void(bool shouldDelete)> onDecided;
    std::function<void(const Row&)> onRowClicked;

    enum class Action { close, again, conversation, soundsGood, undo, bringBack, hearBefore, deleteThem, keepThem };
    juce::TextButton& getButton(Action action);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    juce::TextLayout layoutFor(const juce::String& text, juce::Font font, std::uint32_t argb, float width) const;
    /** Draws the body into `area`, or only measures it without a Graphics. Returns its height. */
    float layoutBody(juce::Graphics* g, juce::Rectangle<float> area, std::vector<juce::Rectangle<int>>* rowBounds) const;
    juce::Rectangle<int> bodyArea() const;
    int rowAt(juce::Point<int> position) const;
    void setHoveredRow(int row);
    void applyColours();

    NormaLookAndFeel& laf;
    Answer answer;
    std::vector<juce::Rectangle<int>> rowRects;
    int hoveredRow = -1;
    juce::Rectangle<int> undoKeyBounds;

    juce::TextButton closeButton { "Close" };
    juce::TextButton againButton { "Ask again" };
    juce::TextButton conversationButton { "Whole conversation" };
    juce::TextButton goodButton { "Sounds good" };
    juce::TextButton undoButton { "Undo" };
    juce::TextButton bringBackButton { "Bring it back" };
    juce::TextButton beforeButton { "Hear it before" };
    juce::TextButton deleteButton { "Delete them" };
    juce::TextButton keepButton { "Keep them" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AurisCard)
};

} // namespace kantus
