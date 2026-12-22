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
    BounceDialog(NormaLookAndFeel& laf,
                 bool cycleAvailable,
                 const juce::String& cycleRangeText,
                 BounceCallback onBounce,
                 juce::File settingsFile = {});

    /** The edit's loop range as bar text, such as "bars 9 to 16"; empty when the loop is empty. */
    static juce::String cycleBarSpanText(const te::Edit& edit);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void setRangeSelection(bool useCycle);
    /** Where a bar starts, in beats. The app gives the song's own bars; without it a bar has four beats. */
    std::function<double(int bar)> beatAtBar;

    /** Selects "Some bars" and fills in the first and the last bar, then validates them. */
    void setCustomRange(const juce::String& startText, const juce::String& endText);
    ExportSettings getSettings() const;

    bool isBounceEnabled() const noexcept { return bounce.isEnabled(); }
    bool isRangeErrorShown() const noexcept { return rangeErrorLabel.isVisible(); }

    /** Test hooks: choose options as the dialog does and read the boxes and cycle line back. */
    void selectFormatChoiceForTest(const juce::String& itemText);
    void selectNormalizeChoiceForTest(const juce::String& itemText);
    juce::String getFormatTextForTest() const { return formatBox.getText(); }
    juce::String getNormalizeTextForTest() const { return normalizeBox.getText(); }
    juce::String getCycleHintTextForTest() const { return cycleHintLabel.getText(); }
    bool isCycleHintVisibleForTest() const noexcept { return cycleHintLabel.isVisible(); }
    void pressBounceForTest();

private:
    void applyThemeColours();
    bool customRangeIsValid() const;
    /** The rows that count for the chosen format and range, top to bottom. */
    std::vector<std::pair<juce::Label*, juce::Component*>> visibleRows();
    void saveChoices() const;
    void restoreChoices();
    juce::File resolvedSettingsFile() const;

    NormaLookAndFeel& laf;
    BounceCallback onBounce;
    bool cycleAvailable = false;
    juce::File settingsFile;

    juce::Label formatLabel;
    juce::Label depthLabel;
    juce::Label rateLabel;
    juce::Label rangeLabel;
    juce::Label normalizeLabel;
    juce::Label bitrateLabel;
    juce::Label ditherLabel;
    juce::Label customRangeLabel;
    juce::Label customRangeTo;
    juce::Label rangeErrorLabel;
    juce::Label cycleHintLabel;
    juce::ComboBox formatBox;
    juce::ComboBox depthBox;
    juce::ComboBox rateBox;
    juce::ComboBox rangeBox;
    juce::ComboBox normalizeBox;
    juce::ComboBox ditherBox;
    juce::ComboBox bitrateBox;
    juce::TextEditor rangeStart;
    juce::TextEditor rangeEnd;
    juce::ToggleButton stems { "Also one file per track (stems)" };
    juce::TextButton bounce { "Bounce..." };
    juce::TextButton cancel { "Cancel" };

    void updateControlStates();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BounceDialog)
};

} // namespace kantus
