#pragma once

#include "engine/AudioImitation.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TimeLeft.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <deque>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

class AudioSession;
namespace te = tracktion;

/** Magenta plays several MIDI parts, each as the instrument that is written beside it: a whole MIDI
    file becomes a band. One after the other, and each lands on a new track under its own as soon as
    it is ready. One Undo takes them all back. */
class PlayPartsWindow final : public juce::Component,
                              private juce::Timer {
public:
    /** `regions` are the ones to play; what sits on a muted track starts without its tick. */
    PlayPartsWindow(AudioSession& session, NormaLookAndFeel& laf, const juce::Array<te::EditItemID>& regions,
                    std::function<void()> onChanged = {});
    ~PlayPartsWindow() override; ///< stops

    /** The MIDI regions of a track that can be heard, in the order of the song. */
    static juce::Array<te::EditItemID> regionsOf(te::AudioTrack& track);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void play();
    void stop();
    bool isRunning() const noexcept { return running; }

    int getNumParts() const noexcept { return static_cast<int>(parts.size()); }
    juce::ToggleButton& getTickForTest(int part) { return parts[static_cast<std::size_t>(part)]->tick; }
    juce::TextEditor& getWordsForTest(int part) { return parts[static_cast<std::size_t>(part)]->words; }
    juce::String getStateForTest(int part) const { return parts[static_cast<std::size_t>(part)]->state.getText(); }
    juce::String getStatusForTest() const { return status.getText(); }
    juce::TextButton& getPlayButtonForTest() noexcept { return playButton; }

private:
    struct Part {
        juce::String name;
        AudioImitation::Source source = AudioImitation::Source::melody;
        std::vector<std::unique_ptr<AudioImitation>> regions;
        int wanted = 0; ///< regions of this round that have not landed yet
        int takes = 0;  ///< that are in the song now
        juce::String problem;
        juce::ToggleButton tick;
        juce::TextEditor words;
        juce::Label state;
    };
    struct Turn {
        Part* part = nullptr;
        AudioImitation* region = nullptr;
        double seconds = 0.0;
    };

    void timerCallback() override;
    void nextTurn();
    void landed(Part& part, AudioImitation& region, const juce::String& error);
    void finishRound();
    /** 0..1 of all that Magenta plays in this round. */
    double roundDone() const;
    void refresh();
    /** Counts the takes that are in the song; true when an Undo or a Redo changed that. */
    bool countTakes();
    void applyThemeColours();
    int numTicked() const;
    int rowHeight() const noexcept;

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    std::vector<std::unique_ptr<Part>> parts;
    std::deque<Turn> waiting;
    Turn current;             ///< Magenta works on it
    bool running = false;
    int playedThisRound = 0;
    double secondsToPlay = 0.0, secondsPlayed = 0.0;
    TimeLeft timeLeft;
    juce::String said;        ///< the line below while nothing runs
    bool saidIsProblem = false;

    juce::Label intro, status;
    juce::Component rows;
    juce::Viewport viewport;
    juce::ToggleButton muteToggle { "Silence the MIDI regions afterwards" };
    juce::TextButton playButton { "Play them" }, closeButton { "Close" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlayPartsWindow)
};

} // namespace kantus
