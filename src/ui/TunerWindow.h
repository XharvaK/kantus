#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace kantus {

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

private:
    void timerCallback() override;
    void updateNoteFromFrequency();
    juce::String noteNameForReading(int midiNote, float cents) const;

    UtilityTunerPlugin& tuner;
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
