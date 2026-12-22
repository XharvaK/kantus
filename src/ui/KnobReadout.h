#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace kantus {

/** Says what a knob on the owner's keyboard just turned, and to what: "Reverb  35 %". It leaves by
    itself, and clicks go through it. */
class KnobReadout final : public juce::Component,
                          private juce::Timer {
public:
    explicit KnobReadout(NormaLookAndFeel& laf);

    /** Shows it in the middle of area, near its top. */
    void show(const juce::String& name, const juce::String& value, float position, bool centred, juce::Rectangle<int> area);

    juce::String getTextForTest() const { return isVisible() ? name + " " + value : juce::String(); }

    void paint(juce::Graphics& g) override;

private:
    void timerCallback() override;

    NormaLookAndFeel& laf;
    juce::String name;
    juce::String value;
    float position = 0.0f;
    bool centred = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnobReadout)
};

} // namespace kantus
