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
    /** The empty line has the keyboard: a few sentences that work in this song, unless Auris is busy. */
    void showExamples();
    /** Clears the line, closes the list and gives the keyboard back. */
    void leave();
    bool isListOpen() const noexcept { return list.isOpen(); }

    void setAurisState(const AurisState& newState);

    /** Buttons for what to do next, to the right of the line. Those that don't fit are left out. */
    void setNextSteps(const juce::StringArray& labels);
    int getNumNextStepsShown() const noexcept;
    juce::TextButton& getNextStepButton(int index) { return *nextButtons[index]; }
    std::function<void(int index)> onNextStep;

    enum class Talk {
        unavailable, ///< nothing here turns speech into text
        ready,
        listening,
        writing      ///< the words are being written down
    };
    /** Holding the key that calls the line talks. `level` is how loud the voice is, 0 to 1. */
    void setTalk(Talk newTalk, float level = 0.0f);
    Talk getTalk() const noexcept { return talk; }
    /** What the user said. Kantus does it at once when it is plain, else it goes to Auris, or waits
        in the line when it can't. */
    void takeSpokenWords(const juce::String& words);
    const AurisState& getAurisState() const noexcept { return state; }

    /** Where the line stands, without the logo, so a card can line up with it. */
    juce::Rectangle<int> getPillBounds() const noexcept { return pillBounds; }

    std::function<void(const juce::String& words)> onAsk;
    /** The list above the line opened, closed or changed its height. */
    std::function<void()> onListPlaced;
    /** Escape in the empty line. */
    std::function<void()> onEscape;
    std::function<void()> onStop;
    /** Escape while the words are being written down. */
    std::function<void()> onForgetSpoken;
    /** The microphone button went down. It talks for as long as it is held. */
    std::function<void()> onMicrophonePressed;
    bool isMicrophoneHeld() const;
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
    class MicrophoneButton;

    void timerCallback() override;
    void textEditorTextChanged(juce::TextEditor&) override;
    void textEditorFocusLost(juce::TextEditor&) override;

    bool handleKey(const juce::KeyPress& key);
    void inputGotKeyboard();
    void applyColours();
    void refreshAskRow();
    void refreshButtons();
    int keyHintWidth() const;
    void layoutNextSteps(juce::Rectangle<int>& area);
    void paintKeyHint(juce::Graphics& g) const;
    void paintVoiceLevel(juce::Graphics& g) const;

    NormaLookAndFeel& laf;
    CommandSearchList list;
    std::unique_ptr<Input> input;
    std::unique_ptr<MarkButton> markButton;
    std::unique_ptr<MicrophoneButton> microphoneButton;
    juce::OwnedArray<juce::TextButton> nextButtons;
    juce::Rectangle<int> nextWordBounds;
    juce::TextButton stopButton { "Stop" };
    juce::TextButton answerButton { "Answer" };

    AurisState state;
    Talk talk = Talk::unavailable;
    float voiceLevel = 0.0f;
    double workingSinceMs = 0.0;
    bool browsing = false;
    juce::String lastWords;
    juce::Rectangle<int> pillBounds;
    juce::Rectangle<int> keyHintBounds;
    juce::Component::SafePointer<juce::Component> previousFocus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AskLineComponent)
};

} // namespace kantus
