#pragma once

#include "engine/AudioImitation.h"
#include "engine/AudioToMidiEngine.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>

namespace kantus {

class AudioSession;
class HumToBandDialog;
namespace te = tracktion;

/** "As a new instrument": Magenta plays the recording again as the instrument you describe. With a
    MIDI region it plays those notes. */
class GeneratedAudioPanel final : public juce::Component,
                                  private juce::Timer
{
public:
    GeneratedAudioPanel (AudioSession& session, te::EditItemID clipId, NormaLookAndFeel& laf,
                         std::function<void()> onChanged);
    ~GeneratedAudioPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Height the panel needs at its fixed width. */
    static int preferredHeight();
    /** The region holds notes, not a recording. */
    bool isForNotes() const noexcept { return notes; }

    std::function<void()> onClose;
    void takeFocus() { promptEditor.grabKeyboardFocus(); }

    AudioImitation::Settings getSettings() const;
    AudioImitation& getImitation() noexcept { return imitation; }
    void setSourceForTest (AudioImitation::Source source) { chooseSource (source); }
    void setPromptForTest (const juce::String& text) { promptEditor.setText (text, true); }
    void pressGenerateForTest() { generate(); }
    juce::String getStatusTextForTest() const { return statusLabel.getText(); }
    juce::String getGenerateTextForTest() const { return generateButton.getButtonText(); }
    /** Screenshots: the panel part-way through a render. */
    void showProgressForScreenshot (double progress);

private:
    void timerCallback() override;
    void applyThemeColours();
    void chooseSource (AudioImitation::Source source);
    void fillIdeas();
    void generate();
    void finished (const juce::String& error);
    void updateRunning();
    void setStatus (const juce::String& text, bool isError);
    juce::String thing() const { return notes ? "your part" : "your recording"; }

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    AudioImitation imitation;
    AudioImitation::Source source = AudioImitation::Source::beatbox;
    bool notes = false;
    AudioImitation::Suggestion suggestion; ///< for notes
    bool statusIsError = false;
    bool shownRunning = false;
    bool shownHeld = false;
    double shownProgress = -1.0;
    juce::uint32 startedAt = 0; ///< when the render was asked for
    juce::Rectangle<int> progressBounds;

    juce::Label sourceLabel, promptLabel, closenessLabel, freerLabel, closerLabel, statusLabel;
    juce::TextButton beatboxButton { "Beatbox or taps" };
    juce::TextButton melodyButton { "Hum or singing" };
    juce::TextEditor promptEditor;
    juce::OwnedArray<juce::TextButton> ideaButtons;
    juce::Slider closenessSlider;
    juce::ToggleButton muteToggle { "Silence my recording afterwards" };
    juce::TextButton closeButton { "Close" };
    juce::TextButton generateButton { "Play it" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GeneratedAudioPanel)
};

/** What to make from a recording, in two sections. Generated Audio comes first: Magenta plays it
    as a real instrument. MIDI is the transcription (HumToBandDialog), built when first opened.
    A MIDI region has the first section only. */
class RecordingDialog final : public juce::Component
{
public:
    enum class Section { generatedAudio, midi };

    RecordingDialog (AudioSession& session, te::EditItemID clipId, Section section,
                     AudioToMidiMode midiMode, NormaLookAndFeel& laf,
                     std::function<void()> onChanged = {}, bool runAnalysisOnOpen = true);
    ~RecordingDialog() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void showSection (Section section);
    /** What to play it as can be typed at once, and Enter plays it. */
    void takeFocus();
    Section getSection() const noexcept { return section; }
    GeneratedAudioPanel& getGeneratedPanel() noexcept { return generated; }
    /** Null until the MIDI section was opened. */
    HumToBandDialog* getMidiPanel() noexcept { return midi.get(); }

private:
    void applyThemeColours();

    AudioSession& session;
    te::EditItemID clipId;
    AudioToMidiMode midiMode;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    bool runAnalysisOnOpen;
    Section section = Section::generatedAudio;

    juce::TextButton generatedTab { "As a new instrument" };
    juce::TextButton midiTab { "As notes" };
    GeneratedAudioPanel generated;
    std::unique_ptr<HumToBandDialog> midi;
    int midiHeight = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RecordingDialog)
};

} // namespace kantus
