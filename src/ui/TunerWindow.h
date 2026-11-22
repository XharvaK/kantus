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

    void setReferenceHz(double hz);
    double getReferenceHz() const noexcept { return referenceHz; }

    //==============================================================================
    // Test hooks.
    void timerCallbackForTest() { timerCallback(); }
    bool isTimerRunningForTest() const { return isTimerRunning(); }
    bool hasReadingForTest() const noexcept { return readingValid; }

private:
    void timerCallback() override;
    void updateNoteFromFrequency();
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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TunerComponent)
};

} // namespace kantus
