#include "ui/NormaLookAndFeel.h"

namespace kantus {

namespace {
constexpr const char* kUiFontName = "Segoe UI";
constexpr const char* kMonoFontName = "Cascadia Mono";
} // namespace

NormaLookAndFeel::NormaLookAndFeel(const norma::kantus::ThemeColors& t,
                                   const norma::kantus::DawColors& d)
    : themeColors(t), dawColors(d)
{
    applyPaletteToColourIds();
}

void NormaLookAndFeel::setPalette(const norma::kantus::ThemeColors& newTheme,
                                  const norma::kantus::DawColors& newDaw)
{
    themeColors = newTheme;
    dawColors = newDaw;
    applyPaletteToColourIds();
}

void NormaLookAndFeel::applyPaletteToColourIds()
{
    setColour(juce::ResizableWindow::backgroundColourId, colour(themeColors.surface_base));
    setColour(juce::DocumentWindow::backgroundColourId, colour(themeColors.surface_chrome));
    setColour(juce::Label::textColourId, colour(themeColors.text_primary));
    setColour(juce::TextButton::buttonColourId, colour(themeColors.surface_raised));
    setColour(juce::TextButton::buttonOnColourId, colour(themeColors.surface_raised));
    setColour(juce::TextButton::textColourOffId, colour(themeColors.text_secondary));
    setColour(juce::TextButton::textColourOnId, colour(themeColors.text_primary));
    setColour(juce::ToggleButton::textColourId, colour(themeColors.text_secondary));
    setColour(juce::ToggleButton::tickColourId, colour(themeColors.accent_text));
    setColour(juce::ToggleButton::tickDisabledColourId, colour(themeColors.text_disabled));
    setColour(juce::ComboBox::backgroundColourId, colour(themeColors.surface_raised));
    setColour(juce::ComboBox::textColourId, colour(themeColors.text_primary));
    setColour(juce::ComboBox::outlineColourId, colour(themeColors.line_edge));
    setColour(juce::ComboBox::arrowColourId, colour(themeColors.text_secondary));
    setColour(juce::PopupMenu::backgroundColourId, colour(themeColors.surface_overlay));
    setColour(juce::PopupMenu::textColourId, colour(themeColors.text_primary));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colour(themeColors.state_selected));
    setColour(juce::PopupMenu::highlightedTextColourId, colour(themeColors.text_primary));
    setColour(juce::Slider::backgroundColourId, colour(themeColors.surface_sunken));
    setColour(juce::Slider::trackColourId, colour(themeColors.accent_fill));
    setColour(juce::Slider::thumbColourId, colour(themeColors.solid_fill));
    setColour(juce::ListBox::backgroundColourId, colour(themeColors.surface_chrome));
    setColour(juce::ListBox::textColourId, colour(themeColors.text_primary));
    setColour(juce::ScrollBar::thumbColourId, colour(themeColors.line_edge));
    setColour(juce::TextEditor::backgroundColourId, colour(themeColors.surface_sunken));
    setColour(juce::TextEditor::textColourId, colour(themeColors.text_primary));
    setColour(juce::TextEditor::outlineColourId, colour(themeColors.line_edge));
    setColour(juce::TextEditor::focusedOutlineColourId, colour(themeColors.line_ring));
}

juce::Font NormaLookAndFeel::makeFont(norma::core::TextRole role, bool monospace) const
{
    const int styleFlags = role.fontWeight >= norma::core::font::weight::semibold
                               ? juce::Font::bold
                               : juce::Font::plain;
    auto opts = juce::FontOptions()
                    .withName(monospace ? kMonoFontName : kUiFontName)
                    .withHeight(role.fontSize)
                    .withStyleFlags(styleFlags);
    return juce::Font(opts);
}

void NormaLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour& backgroundColour,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
    const float r = norma::core::radius::sm;
    const bool isOn = button.getToggleState();

    const juce::Colour baseFill = isOn
                                      ? backgroundColour
                                      : colour(themeColors.surface_raised);
    g.setColour(baseFill);
    g.fillRoundedRectangle(bounds, r);

    if (shouldDrawButtonAsDown || isOn) {
        g.setColour(colour(themeColors.state_selected));
        g.fillRoundedRectangle(bounds, r);
    } else if (shouldDrawButtonAsHighlighted) {
        g.setColour(colour(themeColors.state_hover));
        g.fillRoundedRectangle(bounds, r);
    }

    const juce::Colour edge = button.hasKeyboardFocus(true)
                                  ? colour(themeColors.line_ring)
                                  : colour(themeColors.line_edge).withAlpha(isOn ? 0.9f : 0.45f);
    g.setColour(edge);
    g.drawRoundedRectangle(bounds, r, button.hasKeyboardFocus(true) ? norma::core::focus::width : norma::core::border::width);
}

void NormaLookAndFeel::drawButtonText(juce::Graphics& g,
                                      juce::TextButton& button,
                                      bool shouldDrawButtonAsHighlighted,
                                      bool shouldDrawButtonAsDown)
{
    const bool isOn = button.getToggleState();
    const juce::Colour fg = !button.isEnabled()
                                ? colour(themeColors.text_disabled)
                                : (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown || isOn
                                       ? colour(themeColors.text_primary)
                                       : button.findColour(juce::TextButton::textColourOffId));
    g.setColour(fg);
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.drawFittedText(button.getButtonText(),
                       button.getLocalBounds().reduced(static_cast<int>(norma::core::space::s6), 0),
                       juce::Justification::centred,
                       1);
}

void NormaLookAndFeel::drawToggleButton(juce::Graphics& g,
                                        juce::ToggleButton& button,
                                        bool shouldDrawButtonAsHighlighted,
                                        bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const float boxSide = norma::core::size::iconMd;
    const auto boxRect = juce::Rectangle<float>(norma::core::space::s4,
                                                (bounds.getHeight() - boxSide) * 0.5f,
                                                boxSide,
                                                boxSide);

    g.setColour(colour(button.getToggleState() ? themeColors.accent_fill : themeColors.surface_sunken));
    g.fillRoundedRectangle(boxRect, norma::core::radius::xs);

    if (shouldDrawButtonAsDown) {
        g.setColour(colour(themeColors.state_selected));
        g.fillRoundedRectangle(boxRect, norma::core::radius::xs);
    } else if (shouldDrawButtonAsHighlighted) {
        g.setColour(colour(themeColors.state_hover));
        g.fillRoundedRectangle(boxRect, norma::core::radius::xs);
    }

    g.setColour(colour(button.getToggleState() ? themeColors.accent_text : themeColors.line_edge));
    g.drawRoundedRectangle(boxRect, norma::core::radius::xs, norma::core::border::width);

    if (button.getToggleState()) {
        const auto tickBounds = boxRect.reduced(norma::core::space::s4);
        juce::Path tick;
        tick.startNewSubPath(tickBounds.getX(), tickBounds.getCentreY());
        tick.lineTo(tickBounds.getCentreX() - 1.0f, tickBounds.getBottom());
        tick.lineTo(tickBounds.getRight(), tickBounds.getY());
        g.setColour(colour(themeColors.accent_onFill));
        g.strokePath(tick, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour(colour((shouldDrawButtonAsHighlighted || button.getToggleState())
                           ? themeColors.text_primary
                           : themeColors.text_secondary));
    g.setFont(makeFont(norma::core::text::label));
    auto textRect = bounds.withTrimmedLeft(boxRect.getRight() + norma::core::space::s8);
    g.drawFittedText(button.getButtonText(), textRect.toNearestInt(), juce::Justification::centredLeft, 1);
}

void NormaLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                        int x, int y, int width, int height,
                                        float sliderPos,
                                        float /*minSliderPos*/,
                                        float /*maxSliderPos*/,
                                        juce::Slider::SliderStyle style,
                                        juce::Slider& slider)
{
    const bool isVertical = (style == juce::Slider::LinearVertical);
    const auto area = juce::Rectangle<int>(x, y, width, height).toFloat();

    if (isVertical) {
        const float trackW = norma::core::space::s4;
        const auto track = juce::Rectangle<float>(area.getCentreX() - trackW * 0.5f,
                                                  area.getY(),
                                                  trackW,
                                                  area.getHeight());
        g.setColour(colour(themeColors.surface_sunken));
        g.fillRoundedRectangle(track, norma::core::radius::xs);
        g.setColour(colour(themeColors.line_edge).withAlpha(0.45f));
        g.drawRoundedRectangle(track, norma::core::radius::xs, norma::core::border::width);

        const float thumbY = std::clamp(sliderPos, track.getY() + norma::core::space::s4, track.getBottom() - norma::core::space::s4);
        const auto activeFill = track.withTop(thumbY);
        g.setColour(colour(themeColors.accent_fill));
        g.fillRoundedRectangle(activeFill, norma::core::radius::xs);

        const auto cap = juce::Rectangle<float>(area.getCentreX() - norma::core::space::s12 * 0.7f,
                                                thumbY - norma::core::space::s4,
                                                norma::core::space::s12 * 1.4f,
                                                norma::core::space::s8);
        g.setColour(colour(themeColors.surface_raised));
        g.fillRoundedRectangle(cap, norma::core::radius::xs);
        g.setColour(colour(slider.isMouseOverOrDragging() ? themeColors.text_primary : themeColors.line_edge));
        g.drawRoundedRectangle(cap, norma::core::radius::xs, norma::core::border::width);
        g.setColour(colour(themeColors.text_primary));
        g.fillRect(cap.getX() + norma::core::space::s2, cap.getCentreY() - 0.5f, cap.getWidth() - norma::core::space::s4, 1.0f);
    } else {
        const float trackH = norma::core::space::s4;
        const auto track = juce::Rectangle<float>(area.getX(),
                                                  area.getCentreY() - trackH * 0.5f,
                                                  area.getWidth(),
                                                  trackH);
        g.setColour(colour(themeColors.surface_sunken));
        g.fillRoundedRectangle(track, norma::core::radius::xs);

        const float thumbX = std::clamp(sliderPos, track.getX() + norma::core::space::s2, track.getRight() - norma::core::space::s2);
        const auto activeFill = track.withRight(thumbX);
        g.setColour(colour(themeColors.accent_fill));
        g.fillRoundedRectangle(activeFill, norma::core::radius::xs);

        const auto cap = juce::Rectangle<float>(thumbX - norma::core::space::s4,
                                                area.getCentreY() - norma::core::space::s6,
                                                norma::core::space::s8,
                                                norma::core::space::s12);
        g.setColour(colour(themeColors.solid_fill));
        g.fillRoundedRectangle(cap, norma::core::radius::xs);
    }
}

void NormaLookAndFeel::drawComboBox(juce::Graphics& g,
                                    int width, int height,
                                    bool isButtonDown,
                                    int buttonX, int buttonY, int buttonW, int buttonH,
                                    juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(norma::core::border::width * 0.5f);
    g.setColour(colour(themeColors.surface_raised));
    g.fillRoundedRectangle(bounds, norma::core::radius::sm);

    if (isButtonDown) {
        g.setColour(colour(themeColors.state_selected));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
    } else if (box.isMouseOver()) {
        g.setColour(colour(themeColors.state_hover));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
    }

    g.setColour(colour(box.hasKeyboardFocus(true) ? themeColors.line_ring : themeColors.line_edge));
    g.drawRoundedRectangle(bounds, norma::core::radius::sm, norma::core::border::width);

    const auto arrowZone = juce::Rectangle<int>(buttonX, buttonY, buttonW, buttonH).toFloat().reduced(norma::core::space::s6);
    juce::Path p;
    const float cx = arrowZone.getCentreX();
    const float cy = arrowZone.getCentreY();
    p.startNewSubPath(cx - 3.5f, cy - 1.5f);
    p.lineTo(cx, cy + 2.5f);
    p.lineTo(cx + 3.5f, cy - 1.5f);
    g.setColour(colour(themeColors.text_secondary));
    g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void NormaLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    const auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat();
    g.setColour(colour(themeColors.surface_overlay));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    g.setColour(colour(themeColors.line_edge));
    g.drawRoundedRectangle(bounds.reduced(0.5f), norma::core::radius::md, norma::core::border::width);
}

void NormaLookAndFeel::drawScrollbar(juce::Graphics& g,
                                     juce::ScrollBar& /*scrollbar*/,
                                     int x, int y, int width, int height,
                                     bool isScrollbarVertical,
                                     int thumbStartPosition,
                                     int thumbSize,
                                     bool isMouseOver,
                                     bool isMouseDown)
{
    if (thumbSize <= 0)
        return;

    auto thumb = isScrollbarVertical
                     ? juce::Rectangle<int>(x, thumbStartPosition, width, thumbSize).reduced(static_cast<int>(norma::core::space::s2), 0)
                     : juce::Rectangle<int>(thumbStartPosition, y, thumbSize, height).reduced(0, static_cast<int>(norma::core::space::s2));

    const float alpha = isMouseDown ? 0.9f : (isMouseOver ? 0.7f : 0.45f);
    g.setColour(colour(themeColors.line_edge).withAlpha(alpha));
    g.fillRoundedRectangle(thumb.toFloat(), norma::core::radius::xs);
}

juce::Font NormaLookAndFeel::getTextButtonFont(juce::TextButton&, int /*buttonHeight*/)
{
    return makeFont(norma::core::text::label);
}

juce::Font NormaLookAndFeel::getLabelFont(juce::Label&)
{
    return makeFont(norma::core::text::body);
}

} // namespace kantus
