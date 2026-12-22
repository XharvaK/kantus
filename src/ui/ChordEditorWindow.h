#pragma once

#include "engine/ChordController.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>
#include <functional>
#include <vector>

namespace kantus {

class AudioSession;

/** Lists and edits the chord track that the Drummer and the future players follow. */
class ChordEditorWindow final : public juce::Component,
                                private juce::ListBoxModel,
                                private juce::Timer {
public:
    ChordEditorWindow(AudioSession& session, NormaLookAndFeel& laf,
                      std::function<void()> onChanged = {});

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Adds one chord, or several one after another ("C Am F G"), in one undo step. */
    bool addChord(const juce::String& names, double startBeat, double lengthBeats);
    /** Renames, moves and resizes the selected chord in one undo step. */
    bool updateSelectedChord(const juce::String& name, double startBeat, double lengthBeats);
    bool removeChordAt(int index);

    void refreshList();
    int getChordCount() const noexcept { return static_cast<int>(chords.size()); }
    bool selectChordRowForTest(int row);
    juce::String getNameEditorTextForTest() const { return nameEditor.getText(); }
    double getStartSliderValueForTest() const { return startSlider.getValue(); }
    double getLengthSliderValueForTest() const { return lengthSlider.getValue(); }
    int getSelectedRowForTest() const noexcept { return list.getSelectedRow(); }
    te::EditItemID getSelectedChordIdForTest() const;
    void timerTickForTest() { timerCallback(); }

private:
public:
    /** Puts the keyboard in the chord field. */
    void focusName() { nameEditor.grabKeyboardFocus(); }

private:
    void applyThemeColours();
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height,
                          bool rowIsSelected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void timerCallback() override;
    void loadSelectedChordIntoEditors();
    void clearEditors();
    /** The end of the last chord, where the next one goes. */
    double nextFreeBeat() const;

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    std::vector<ChordController::ChordInfo> chords;
    const te::Edit* observedEdit = nullptr;
    std::uint64_t chordSignature = 0;

    juce::Label nameLabel;
    juce::Label startLabel;
    juce::Label lengthLabel;
    juce::Label status;
    juce::TextEditor nameEditor;
    juce::Slider startSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Slider lengthSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::TextButton addButton { "Add" };
    juce::TextButton updateButton { "Change" };
    juce::TextButton removeButton { "Delete" };
    juce::ListBox list { "Chords", this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordEditorWindow)
};

} // namespace kantus
