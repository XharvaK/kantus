#pragma once

#include "engine/ProjectController.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

class AudioSession;
class NormaLookAndFeel;

/** The tuner. It listens to the audio interface itself, so it works with monitoring off and adds
    nothing to the song. */
class TunerComponent final : public juce::Component,
                             private juce::Timer {
public:
    /** chooseInput says which input to listen to; it's asked again and again, so the tuner follows the
        selected track. */
    TunerComponent(AudioSession& session, NormaLookAndFeel& laf,
                   std::function<ProjectController::TrackInput()> chooseInput);
    ~TunerComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;

    void setReferenceHz(double hz);
    double getReferenceHz() const noexcept { return referenceHz; }

    //==============================================================================
    // Test hooks.
    void timerCallbackForTest() { timerCallback(); }
    bool isTimerRunningForTest() const { return isTimerRunning(); }
    bool hasReadingForTest() const noexcept { return readingValid; }
    float getFrequencyForTest() const noexcept { return frequencyHz; }
    juce::String getInputNameForTest() const { return ProjectController::describeTrackInput(input); }
    int getTimerIntervalForTest() const { return getTimerInterval(); }
    /** Feeds the poll a reading without an audio device (P4 finding U3-09). */
    void setTunerReadingForTest(bool valid, float freqHz);

    /** Message-thread counters for the reading-gated repaint (P4 finding U3-09). */
    struct PaintCounters {
        int timerTicks = 0;
        int repaintRequests = 0;
        int paints = 0;

        void reset() noexcept
        {
            timerTicks = 0;
            repaintRequests = 0;
            paints = 0;
        }
    };
    static PaintCounters& paintCountersForTest() noexcept;

private:
    void timerCallback() override;
    void followInput();
    void updateNoteFromFrequency();
    void requestRepaint();
    juce::String noteNameForReading(int midiNote, float cents) const;

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<ProjectController::TrackInput()> chooseInput;
    ProjectController::TrackInput input;
    juce::Slider referenceSlider;
    double referenceHz = 440.0;

    bool readingValid = false;
    float frequencyHz = 0.0f;
    int midiNote = 69;
    float centsOffset = 0.0f;
    /** Unchanged polls before the timer drops to its idle rate (P4 finding U3-09). */
    int idleTicks = 0;
    bool simulatedReadingActive = false;
    bool simulatedReadingValid = false;
    float simulatedFrequencyHz = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TunerComponent)
};

} // namespace kantus
