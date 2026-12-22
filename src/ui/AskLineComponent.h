#pragma once

#include "ui/AurisState.h"
#include "ui/CommandSearchList.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace kantus {

/**
    The line at the bottom of the window. It is always there.

    Typing lists matching commands above it at once, also while Auris is offline. The marked row
    says what Enter does: it asks Auris, or runs the command whose name was typed. While Auris
    works the line says at what, for how long, and offers Stop.
*/
class AskLineComponent final : public juce::Component,
                               private juce::Timer,
                               private juce::TextEditor::Listener {
public:
    AskLineComponent(AudioSession& session, commands::CommandRegistry& registry, NormaLookAndFeel& laf);
    ~AskLineComponent() override;

    /** Height of the strip the window leaves for the line. */
    static int preferredHeight() noexcept;

    /** The list that opens above the line. The window adds it, so it can cover the timeline. */
    CommandSearchList& getList() noexcept { return list; }
    /** Puts the open list above the line, inside its parent. */
    void placeList();

    /** Puts the keyboard in the line. */
    void focusInput();
    /** The same, with every command listed. */
    void browseCommands();
    /** Clears the line, closes the list and gives the keyboard back. */
    void leave();
    bool isListOpen() const noexcept { return list.isOpen(); }

    void setAurisState(const AurisState& newState);
    const AurisState& getAurisState() const noexcept { return state; }

    /** Where the line stands, without the logo, so a card can line up with it. */
    juce::Rectangle<int> getPillBounds() const noexcept { return pillBounds; }

    std::function<void(const juce::String& words)> onAsk;
    std::function<void()> onStop;
    /** The question Auris asked waits in the conversation. */
    std::function<void()> onAnswer;
    std::function<void(juce::Component& source)> onSettings;
    /** The line is done and nothing had the keyboard before it. */
    std::function<void()> onKeyboardFree;

    void setTextForTest(const juce::String& text);
    juce::String getText() const;
    /** What the empty line says: the invitation, or what Auris is doing. */
    juce::String getPromptText() const;
    bool pressKeyForTest(const juce::KeyPress& key) { return handleKey(key); }
    bool isStopShown() const { return stopButton.isVisible(); }
    bool isAnswerShown() const { return answerButton.isVisible(); }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void moved() override { placeList(); }

private:
    class Input;
    class MarkButton;

    void timerCallback() override;
    void textEditorTextChanged(juce::TextEditor&) override;
    void textEditorFocusLost(juce::TextEditor&) override;

    bool handleKey(const juce::KeyPress& key);
    void inputGotKeyboard();
    void applyColours();
    void refreshAskRow();
    void refreshButtons();
    int keyHintWidth() const;

    NormaLookAndFeel& laf;
    CommandSearchList list;
    std::unique_ptr<Input> input;
    std::unique_ptr<MarkButton> markButton;
    juce::TextButton stopButton { "Stop" };
    juce::TextButton answerButton { "Answer" };

    AurisState state;
    double workingSinceMs = 0.0;
    bool browsing = false;
    juce::String lastWords;
    juce::Rectangle<int> pillBounds;
    juce::Rectangle<int> keyHintBounds;
    juce::Component::SafePointer<juce::Component> previousFocus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AskLineComponent)
};

} // namespace kantus
