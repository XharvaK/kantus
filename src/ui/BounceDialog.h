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
    /** Selects Custom range and fills the beat fields, then validates them. */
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
    /** The dialog's primary action: accent fill and on-fill text. The theme draws a plain
        TextButton in a neutral fill, so this button paints itself from the theme tokens. */
    class PrimaryButton final : public juce::TextButton
    {
    public:
        PrimaryButton(NormaLookAndFeel& lookAndFeel, const juce::String& text);
        void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    private:
        NormaLookAndFeel& laf;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrimaryButton)
    };

    void applyThemeColours();
    bool customRangeIsValid() const;
    void saveChoices() const;
    void restoreChoices();
    juce::File resolvedSettingsFile() const;

    NormaLookAndFeel& laf;
    BounceCallback onBounce;
    bool cycleAvailable = false;
    juce::File settingsFile;

    juce::Label title;
    juce::Label formatLabel;
    juce::Label depthLabel;
    juce::Label rateLabel;
    juce::Label rangeLabel;
    juce::Label normalizeLabel;
    juce::Label bitrateLabel;
    juce::Label ditherLabel;
    juce::Label customRangeLabel;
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
    PrimaryButton bounce;
    juce::TextButton cancel { "Cancel" };

    void updateControlStates();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BounceDialog)
};

} // namespace kantus
