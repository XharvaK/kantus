#pragma once

#include "engine/ExportController.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/** Bounce settings dialog: format, depth, range, loudness and stems. */
class BounceDialog final : public juce::Component {
public:
    using BounceCallback = std::function<void(const ExportSettings&, bool stems)>;

    BounceDialog(NormaLookAndFeel& laf, bool cycleAvailable, BounceCallback onBounce);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setRangeSelection(bool useCycle);
    ExportSettings getSettings() const;

private:
    NormaLookAndFeel& laf;
    BounceCallback onBounce;
    bool cycleAvailable = false;

    juce::Label title;
    juce::Label formatLabel;
    juce::Label depthLabel;
    juce::Label rateLabel;
    juce::Label rangeLabel;
    juce::Label normalizeLabel;
    juce::Label bitrateLabel;
    juce::Label ditherLabel;
    juce::Label customRangeLabel;
    juce::ComboBox formatBox;
    juce::ComboBox depthBox;
    juce::ComboBox rateBox;
    juce::ComboBox rangeBox;
    juce::ComboBox normalizeBox;
    juce::ComboBox ditherBox;
    juce::ComboBox bitrateBox;
    juce::TextEditor rangeStart;
    juce::TextEditor rangeEnd;
    juce::ToggleButton stems { "Stems (one file per track)" };
    juce::TextButton bounce { "Bounce..." };
    juce::TextButton cancel { "Cancel" };

    void updateControlStates();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BounceDialog)
};

} // namespace kantus
