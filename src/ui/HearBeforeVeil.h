#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/** Lies over the window while the song plays as it was before Auris changed it. The song can be
    watched but not touched; a click or Escape brings the change back. */
class HearBeforeVeil final : public juce::Component {
public:
    explicit HearBeforeVeil(NormaLookAndFeel& laf);
    ~HearBeforeVeil() override;

    /** The strip that says what is going on, in this component's coordinates. */
    void setBand(juce::Rectangle<int> newBand);

    std::function<void()> onLeave;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void leave();

    NormaLookAndFeel& laf;
    juce::Rectangle<int> band;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HearBeforeVeil)
};

} // namespace kantus
