#pragma once

#include "engine/SoundPreviews.h"
#include "ui/CardPicker.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace kantus {

class AudioSession;

/** Magenta's sounds: every one on a card you can listen to, a search field, the saved ones first.
    Under the cards one line says what is going on, and takes a name when a sound is saved or renamed. */
class SoundPicker final : public juce::Component {
public:
    /** Without a session (some tests) there is nothing to listen with, so no listen buttons. */
    SoundPicker(AudioSession* session, NormaLookAndFeel& laf);
    ~SoundPicker() override;

    void refresh();
    bool choose(const juce::String& id) { return cards.choose(id); }
    const juce::String& getChosen() const noexcept { return cards.getChosen(); }
    CardPicker& getCards() noexcept { return cards; }

    /** Asks for a name and saves the sound under it, which it then chooses. */
    void save(komites::KomitesPreset sound);

    std::function<void(const juce::String& id)> onChoose;
    std::function<void()> onAccept;
    /** A saved sound came, went or got another name. */
    std::function<void()> onListChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void renameForTest(const juce::String& id) { startRename(id); }
    void removeForTest(const juce::String& id) { startRemove(id); }
    void answerForTest(const juce::String& name) { nameField.setText(name, false); yesButton.onClick(); }
    juce::String getLineForTest() const { return line; }
    SoundPreviews* getPreviewsForTest() const noexcept { return previews.get(); }

private:
    void ask(const juce::String& question, const juce::String& yes, bool withName, const juce::String& name,
             std::function<bool(const juce::String&)> onYes);
    void endAsking();
    void startRename(const juce::String& id);
    void startRemove(const juce::String& id);
    void showOwnMenu(const juce::String& id);
    void showListening();
    void say(const juce::String& text);
    juce::Rectangle<int> lineBounds() const;

    NormaLookAndFeel& laf;
    CardPicker cards;
    std::unique_ptr<SoundPreviews> previews;

    juce::String line;
    std::function<bool(const juce::String&)> answer;
    juce::TextEditor nameField;
    juce::TextButton yesButton, noButton { "Cancel" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundPicker)
};

//==============================================================================
/** The sounds in a window of their own, to give a player another one. */
class SoundWindow final : public juce::Component {
public:
    SoundWindow(AudioSession& session, NormaLookAndFeel& laf, const juce::String& playerName,
                const juce::String& currentSound);

    std::function<void(const juce::String& id)> onUse;
    /** The player's sound as it is now, to save it. */
    std::function<komites::KomitesPreset()> onAskForSound;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

    SoundPicker& getPicker() noexcept { return picker; }
    void useForTest() { use(); }

private:
    void use();
    void close();

    NormaLookAndFeel& laf;
    SoundPicker picker;
    juce::TextButton useButton { "Use this sound" }, closeButton { "Close" }, saveButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundWindow)
};

} // namespace kantus
