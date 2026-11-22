#pragma once

#include "engine/ChordController.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace kantus {

class AudioSession;

/** Lists and edits the chord track that the Drummer and the future players follow. */
class ChordEditorWindow final : public juce::Component,
                                private juce::ListBoxModel {
public:
    ChordEditorWindow(AudioSession& session, NormaLookAndFeel& laf,
                      std::function<void()> onChanged = {});

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Adds a chord through the same path the Add button uses. */
    bool addChord(const juce::String& name, double startBeat, double lengthBeats);
    /** Renames, moves and resizes the selected chord in one undo step. */
    bool updateSelectedChord(const juce::String& name, double startBeat, double lengthBeats);
    bool removeChordAt(int index);

    void refreshList();
    int getChordCount() const noexcept { return static_cast<int>(chords.size()); }
    bool selectChordRowForTest(int row);

private:
    void applyThemeColours();
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height,
                          bool rowIsSelected) override;
    void selectedRowsChanged(int lastRowSelected) override;

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    std::vector<ChordController::ChordInfo> chords;

    juce::Label title;
    juce::Label nameLabel;
    juce::Label startLabel;
    juce::Label lengthLabel;
    juce::Label status;
    juce::TextEditor nameEditor;
    juce::Slider startSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Slider lengthSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::TextButton addButton { "Add" };
    juce::TextButton updateButton { "Update" };
    juce::TextButton removeButton { "Remove" };
    juce::ListBox list { "Chords", this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordEditorWindow)
};

} // namespace kantus
