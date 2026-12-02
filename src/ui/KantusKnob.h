#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace kantus {

/**
 * Rotary control with a value popup, Shift fine drag, double-click reset and an
 * optional modulation ring. Drag mapping is vertical, the DAW convention on Windows.
 */
class KantusKnob final : public juce::Slider {
public:
    explicit KantusKnob(NormaLookAndFeel& lookAndFeel);
    ~KantusKnob() override;

    /** Formats the popup text; the slider's own text conversion is used when unset. */
    void setValueFormatter(std::function<juce::String(double)> formatter);

    /** Disables the floating drag value popup when the host already shows a dedicated readout. */
    void setShowValuePopup(bool shouldShow) noexcept;
    bool showsValuePopup() const noexcept { return showValuePopupEnabled; }

    /** Pure drag mapping: 200 px for full travel, 1200 px with Shift. Exposed for headless tests. */
    static double computeDragValue(double startValue, double minValue, double maxValue,
                                   int deltaY, bool fine);

    /** Draws an outer ring from the start angle to amount (0..1). Ready for modulation routing. */
    void setModulationAmount(float amount);
    float getModulationAmount() const noexcept { return modulationAmount; }

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void paintOverChildren(juce::Graphics& g) override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

private:
    void applyValuePopupColours(juce::Label& label) const;
    void showValuePopup();
    void updateValuePopup();
    void hideValuePopup();
    juce::String valueText();

    NormaLookAndFeel& laf;
    std::function<juce::String(double)> formatter;
    juce::Component::SafePointer<juce::Label> valuePopup;
    bool dragging = false;
    bool showValuePopupEnabled = true;
    double dragStartValue = 0.0;
    int dragStartY = 0;
    float modulationAmount = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusKnob)
};

} // namespace kantus
