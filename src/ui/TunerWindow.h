#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace kantus {

namespace te = tracktion;

class UtilityTunerPlugin;
class NormaLookAndFeel;

/** Large single-purpose instrument tuner window content. */
class TunerComponent final : public juce::Component,
                             private juce::Timer {
public:
    TunerComponent(UtilityTunerPlugin& tuner, NormaLookAndFeel& laf);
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
    void updateNoteFromFrequency();
    void requestRepaint();
    juce::String noteNameForReading(int midiNote, float cents) const;

    // Keeps the plugin alive when it leaves its track, so the poll below can never dangle.
    te::Plugin::Ptr plugin;
    UtilityTunerPlugin* tuner = nullptr;
    NormaLookAndFeel& laf;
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
