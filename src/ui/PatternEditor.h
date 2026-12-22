#pragma once

#include "engine/PatternKit.h"
#include "ui/views/StepSequencerView.h"

#include <map>

namespace kantus {

class AudioSession;

/**
    The window of one pattern region: the step grid, a beat or a key to start from, how many bars it
    has, and what the chosen step does.

    Every change goes into the song at once, as one undo step. Changes from elsewhere, such as Undo or
    Auris, show here too.
*/
class PatternEditor final : public juce::Component,
                            private juce::Timer {
public:
    PatternEditor(AudioSession& session, NormaLookAndFeel& lookAndFeel, const juce::String& clipId);
    ~PatternEditor() override;

    /** The song changed. */
    std::function<void()> onSongChanged;
    std::function<void(te::AudioTrack& track, int note, int velocity)> onHear;
    /** Turn the region into plain notes. */
    std::function<void(const juce::String& clipId)> onTurnIntoNotes;
    /** The region is gone or has no pattern any more. */
    std::function<void()> onGone;

    const juce::String& getClipId() const noexcept { return clipId; }
    /** Reads the region again. False when it is gone. */
    bool refresh();

    void startBeat(const juce::String& beatId);
    void setBars(int bars);
    void setKey(const PatternKit::Key& key);
    void clearSteps();
    void playOrStop();

    StepSequencerView& getGrid() noexcept { return grid; }
    juce::PopupMenu makeRowMenu(int row);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    te::MidiClip* clip() const;
    te::AudioTrack* track() const;
    double beatsPerBar() const;
    void write(const PatternRegion::Pattern& pattern, const juce::String& undoName);
    void showStep();
    void showTopRow();
    void backToGrid();
    /** The pattern with what the sliders say, on the chosen step or on its whole row. */
    PatternRegion::Pattern withSliders(const juce::Slider& moved) const;
    void addSlider(juce::Label& label, juce::Slider& slider, const juce::String& name, const juce::String& undoName);

    AudioSession& session;
    NormaLookAndFeel& laf;
    juce::String clipId;
    bool isDrums = false;
    int ticks = 0;
    std::map<int, juce::String> names;

    StepSequencerView grid;
    juce::ComboBox beatBox, rootBox, scaleBox, barsBox;
    juce::Label lengthLabel, keyLabel, hint;
    juce::TextButton clearButton { "Clear" }, playButton { "Play" }, notesButton { "Turn into notes" };
    juce::ToggleButton wholeRow { "Whole row" };
    juce::Label loudnessLabel, lengthOfNoteLabel, chanceLabel, notesLabel;
    juce::Slider loudness, noteLength, chance, notesInStep;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternEditor)
};

} // namespace kantus
