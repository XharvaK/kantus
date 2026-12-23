#pragma once

#include "engine/AudioSession.h"
#include "engine/GainStaging.h"
#include "engine/MasteringAssistant.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/** Balance and master, in one window. It listens as soon as it can, says which faders should move,
    and then how the whole song should sound. Nothing changes until a button is pressed.

    The master is measured on the balanced song, so with faders to move it is measured after they have. */
class FinishSongWindow final : public juce::Component,
                               private AudioSession::BackgroundWork,
                               private juce::Timer {
public:
    FinishSongWindow(AudioSession& session, NormaLookAndFeel& laf, std::function<void()> onChanged = {});
    ~FinishSongWindow() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    /** Listens now, or as soon as the song has stopped: listening takes the sound engine. */
    void listen();
    /** The faders and the master, one after the other. */
    void finish();
    void useLevels();
    void takeMasterOff();

    bool isListening() const noexcept { return listening; }
    bool isWaitingToListen() const noexcept { return waiting; }
    void waitForListeningForTest(int timeoutMs = 60000);
    int getNumMoves() const noexcept { return static_cast<int>(moves.size()); }
    bool hasPlan() const noexcept { return plan.valid; }
    juce::String getStatusForTest() const { return status.getText(); }
    juce::TextButton& getFinishButtonForTest() noexcept { return finishButton; }
    juce::TextButton& getTakeOffButtonForTest() noexcept { return takeOffButton; }

private:
    class Worker;
    enum class Job { levels, master };

    void cancelAndWaitForEditWork() override;
    void timerCallback() override;
    /** Where the song's history is: another place means another song than the one that was heard. */
    juce::String songNow() const;
    bool start(Job job);
    void heard(std::vector<TrackGainProposal> newMoves, MasteringPlan newPlan, bool levelsWereMeasured);
    bool applyPlan();
    void refresh();
    void applyThemeColours();
    void fitHeight();
    int rowHeight() const noexcept;
    int textHeight(const juce::Label& label) const;

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    std::vector<TrackGainProposal> moves; ///< only faders that should move enough to be heard
    MasteringPlan plan;
    bool levelsKnown = false;
    bool hasVoice = false;
    bool levelsMoved = false;             ///< by this window
    bool mastered = false;                ///< what the plan says is on the song
    bool waiting = false;                 ///< for the song to stop
    bool songChanged = false;             ///< since it was heard, so what was measured is gone
    juce::String heardAt;
    bool finishing = false;               ///< the plan goes on the song as soon as it is measured
    int firstRow = 0;

    std::shared_ptr<std::atomic<bool>> cancel;
    std::unique_ptr<Worker> worker;
    bool listening = false;

    juce::Label levelsTitle, levelsText, masterTitle, masterText, status;
    juce::ComboBox loudness;
    juce::TextButton finishButton, levelsButton { "Only the levels" }, takeOffButton { "Take the master off" };
    juce::Rectangle<int> rowsBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FinishSongWindow)
};

} // namespace kantus
