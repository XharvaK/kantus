#pragma once

#include "ui/tokens/kantus.hpp"
#include "ui/tokens/norma_core.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>

namespace kantus {

/** JUCE LookAndFeel driven strictly by Norma scale and Kantus theme tokens. */
class NormaLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    explicit NormaLookAndFeel(
        const norma::kantus::ThemeColors& themeColors = norma::kantus::dark::theme,
        const norma::kantus::DawColors& dawColors = norma::kantus::dark::daw);

    static juce::Colour colour(std::uint32_t argb) noexcept { return juce::Colour(argb); }

    const norma::kantus::ThemeColors& theme() const noexcept { return themeColors; }
    const norma::kantus::DawColors& daw() const noexcept { return dawColors; }

    void setPalette(const norma::kantus::ThemeColors& newTheme,
                    const norma::kantus::DawColors& newDaw);

    juce::Font makeFont(norma::core::TextRole role, bool monospace = false) const;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          float minSliderPos,
                          float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    void drawComboBox(juce::Graphics& g,
                      int width, int height,
                      bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;

    void drawScrollbar(juce::Graphics& g,
                       juce::ScrollBar& scrollbar,
                       int x, int y, int width, int height,
                       bool isScrollbarVertical,
                       int thumbStartPosition,
                       int thumbSize,
                       bool isMouseOver,
                       bool isMouseDown) override;

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont(juce::Label&) override;

private:
    void applyPaletteToColourIds();

    norma::kantus::ThemeColors themeColors;
    norma::kantus::DawColors dawColors;
};

} // namespace kantus
