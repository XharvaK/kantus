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

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawComboBox(juce::Graphics& g,
                      int width, int height,
                      bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getComboBoxFont(juce::ComboBox& box) override;

    void drawMenuBarBackground(juce::Graphics& g,
                               int width, int height,
                               bool isMouseOverBar,
                               juce::MenuBarComponent& menuBar) override;

    void drawMenuBarItem(juce::Graphics& g,
                         int width, int height,
                         int itemIndex,
                         const juce::String& itemText,
                         bool isMouseOverItem,
                         bool isMenuOpen,
                         bool isMouseOverBar,
                         juce::MenuBarComponent& menuBar) override;

    juce::Font getMenuBarFont(juce::MenuBarComponent& menuBar,
                              int itemIndex,
                              const juce::String& itemText) override;

    int getMenuBarItemWidth(juce::MenuBarComponent& menuBar,
                            int itemIndex,
                            const juce::String& itemText) override;

    int getDefaultMenuBarHeight() override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;

    void drawPopupMenuItem(juce::Graphics& g,
                           const juce::Rectangle<int>& area,
                           bool isSeparator,
                           bool isActive,
                           bool isHighlighted,
                           bool isTicked,
                           bool hasSubMenu,
                           const juce::String& text,
                           const juce::String& shortcutKeyText,
                           const juce::Drawable* icon,
                           const juce::Colour* textColourToUse) override;

    void drawPopupMenuSectionHeader(juce::Graphics& g,
                                    const juce::Rectangle<int>& area,
                                    const juce::String& sectionName) override;

    juce::Font getPopupMenuFont() override;

    void getIdealPopupMenuItemSize(const juce::String& text,
                                   bool isSeparator,
                                   int standardMenuItemHeight,
                                   int& idealWidth,
                                   int& idealHeight) override;

    void drawScrollbar(juce::Graphics& g,
                       juce::ScrollBar& scrollbar,
                       int x, int y, int width, int height,
                       bool isScrollbarVertical,
                       int thumbStartPosition,
                       int thumbSize,
                       bool isMouseOver,
                       bool isMouseDown) override;

    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText,
                                          juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override;

    void drawTooltip(juce::Graphics& g,
                     const juce::String& text,
                     int width,
                     int height) override;

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont(juce::Label&) override;

private:
    void applyPaletteToColourIds();

    norma::kantus::ThemeColors themeColors;
    norma::kantus::DawColors dawColors;
};

} // namespace kantus
