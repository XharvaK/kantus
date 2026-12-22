#include "ui/NormaLookAndFeel.h"

#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr const char* kUiFontName = "Segoe UI";
constexpr const char* kMonoFontName = "Cascadia Mono";

/** Fully transparent: composited popup peers and their cleared background, and fields that paint their own box. */
inline const juce::Colour kTransparentFill = juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.0f);

/** Tooltips wrap their text at this width, and never run past three lines. */
constexpr float kTooltipMaxTextWidth = norma::core::space::s48 * 5.0f;
constexpr int kTooltipMaxLines = 3;
/** Tall enough that the measured text is never cut by height before the line limit applies. */
constexpr float kTooltipMeasureHeight = norma::core::space::s48 * static_cast<float>(kTooltipMaxLines);

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

int roleCacheIndex(norma::core::TextRole role, bool monospace) noexcept
{
    int idx = -1;
    if (role.fontSize == norma::core::text::meta.fontSize
        && role.fontWeight == norma::core::text::meta.fontWeight)
        idx = 0;
    else if (role.fontSize == norma::core::text::label.fontSize
             && role.fontWeight == norma::core::text::label.fontWeight)
        idx = 1;
    else if (role.fontSize == norma::core::text::body.fontSize
             && role.fontWeight == norma::core::text::body.fontWeight)
        idx = 2;
    else if (role.fontSize == norma::core::text::strong.fontSize
             && role.fontWeight == norma::core::text::strong.fontWeight)
        idx = 3;
    else if (role.fontSize == norma::core::text::heading.fontSize
             && role.fontWeight == norma::core::text::heading.fontWeight)
        idx = 4;
    else if (role.fontSize == norma::core::text::title.fontSize
             && role.fontWeight == norma::core::text::title.fontWeight)
        idx = 5;
    else if (role.fontSize == norma::core::text::largeTitle.fontSize
             && role.fontWeight == norma::core::text::largeTitle.fontWeight)
        idx = 6;
    else if (role.fontSize == norma::core::text::display.fontSize
             && role.fontWeight == norma::core::text::display.fontWeight)
        idx = 7;

    if (idx < 0)
        return -1;
    return monospace ? (idx + 8) : idx;
}

juce::Font buildFontUncached(norma::core::TextRole role, bool monospace)
{
    const int styleFlags = role.fontWeight >= norma::core::font::weight::semibold
                               ? juce::Font::bold
                               : juce::Font::plain;
    auto opts = juce::FontOptions()
                    .withName(monospace ? kMonoFontName : kUiFontName)
                    // The token is the em size. withHeight() reads it as JUCE's ascent plus descent,
                    // which draws every text a quarter smaller than the token says.
                    .withPointHeight(role.fontSize)
                    .withStyleFlags(styleFlags);
    return juce::Font(opts);
}

} // namespace

AppearancePalette paletteFor(Appearance appearance) noexcept
{
    switch (appearance) {
        case Appearance::light:          return { norma::kantus::light::theme, norma::kantus::light::daw };
        case Appearance::dark_standard:  return { norma::kantus::dark_standard::theme, norma::kantus::dark_standard::daw };
        case Appearance::light_standard: return { norma::kantus::light_standard::theme, norma::kantus::light_standard::daw };
        case Appearance::dark_high:      return { norma::kantus::dark_high::theme, norma::kantus::dark_high::daw };
        case Appearance::light_high:     return { norma::kantus::light_high::theme, norma::kantus::light_high::daw };
        case Appearance::dark:
        default:                         return { norma::kantus::dark::theme, norma::kantus::dark::daw };
    }
}

bool isDarkAppearance(Appearance appearance) noexcept
{
    return appearance == Appearance::dark
           || appearance == Appearance::dark_standard
           || appearance == Appearance::dark_high;
}

juce::String appearanceName(Appearance appearance)
{
    switch (appearance) {
        case Appearance::light:          return "light";
        case Appearance::dark_standard:  return "dark_standard";
        case Appearance::light_standard: return "light_standard";
        case Appearance::dark_high:      return "dark_high";
        case Appearance::light_high:     return "light_high";
        case Appearance::dark:
        default:                         return "dark";
    }
}

Appearance appearanceFromName(const juce::String& name) noexcept
{
    const auto value = name.trim().toLowerCase();
    if (value == "light")
        return Appearance::light;
    if (value == "dark_standard" || value == "dark standard" || value == "standard_dark")
        return Appearance::dark_standard;
    if (value == "light_standard" || value == "light standard" || value == "standard_light")
        return Appearance::light_standard;
    if (value == "dark_high" || value == "dark high" || value == "high_dark")
        return Appearance::dark_high;
    if (value == "light_high" || value == "light high" || value == "high_light")
        return Appearance::light_high;
    return Appearance::dark;
}

NormaLookAndFeel::NormaLookAndFeel(const norma::kantus::ThemeColors& t,
                                   const norma::kantus::DawColors& d)
    : themeColors(t), dawColors(d),
      cachedFonts {
          buildFontUncached(norma::core::text::meta, false),
          buildFontUncached(norma::core::text::label, false),
          buildFontUncached(norma::core::text::body, false),
          buildFontUncached(norma::core::text::strong, false),
          buildFontUncached(norma::core::text::heading, false),
          buildFontUncached(norma::core::text::title, false),
          buildFontUncached(norma::core::text::largeTitle, false),
          buildFontUncached(norma::core::text::display, false),
          buildFontUncached(norma::core::text::meta, true),
          buildFontUncached(norma::core::text::label, true),
          buildFontUncached(norma::core::text::body, true),
          buildFontUncached(norma::core::text::strong, true),
          buildFontUncached(norma::core::text::heading, true),
          buildFontUncached(norma::core::text::title, true),
          buildFontUncached(norma::core::text::largeTitle, true),
          buildFontUncached(norma::core::text::display, true)
      }
{
    // Norma rule: text that does not fit is cut with an ellipsis, never squeezed (JUCE squeezes to 70 percent by default).
    juce::Font::setDefaultMinimumHorizontalScaleFactor(1.0f);
    applyPaletteToColourIds();
}

void NormaLookAndFeel::setPalette(const norma::kantus::ThemeColors& newTheme,
                                  const norma::kantus::DawColors& newDaw)
{
    themeColors = newTheme;
    dawColors = newDaw;
    applyPaletteToColourIds();
}

void NormaLookAndFeel::setAppearance(Appearance newAppearance)
{
    appearance = newAppearance;
    const auto palette = paletteFor(newAppearance);
    setPalette(palette.theme, palette.daw);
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
    setColour(juce::TableHeaderComponent::backgroundColourId, colour(themeColors.surface_chrome));
    setColour(juce::TableHeaderComponent::textColourId, colour(themeColors.text_tertiary));
    setColour(juce::TableHeaderComponent::outlineColourId, colour(themeColors.line_divider));
    setColour(juce::TableHeaderComponent::highlightColourId, colour(themeColors.state_hover));
    setColour(juce::ComboBox::backgroundColourId, colour(themeColors.surface_raised));
    setColour(juce::ComboBox::textColourId, colour(themeColors.text_primary));
    setColour(juce::ComboBox::outlineColourId, colour(themeColors.line_edge));
    setColour(juce::ComboBox::arrowColourId, colour(themeColors.text_secondary));
    // Transparent background id: JUCE 9 decides native popup opacity from this colour
    // (juce_PopupMenu.cpp setOpaque(lf.findColour(backgroundColourId).isOpaque())). A
    // transparent id keeps the popup window composited, so the rounded corners in
    // drawPopupMenuBackground show the desktop instead of white triangles.
    setColour(juce::PopupMenu::backgroundColourId, kTransparentFill);
    setColour(juce::PopupMenu::textColourId, colour(themeColors.text_primary));
    setColour(juce::PopupMenu::headerTextColourId, colour(themeColors.text_tertiary));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colour(themeColors.accent_fill));
    setColour(juce::PopupMenu::highlightedTextColourId, colour(themeColors.accent_onFill));
    setColour(juce::Slider::backgroundColourId, colour(themeColors.surface_sunken));
    setColour(juce::Slider::trackColourId, colour(themeColors.accent_fill));
    setColour(juce::Slider::thumbColourId, colour(themeColors.solid_fill));
    // The number beside a slider is plain text; it turns into a field when it is clicked.
    setColour(juce::Slider::textBoxTextColourId, colour(themeColors.text_primary));
    setColour(juce::Slider::textBoxBackgroundColourId, kTransparentFill);
    setColour(juce::Slider::textBoxOutlineColourId, kTransparentFill);
    setColour(juce::Slider::textBoxHighlightColourId, colour(themeColors.accent_fill).withAlpha(0.35f));
    setColour(juce::ListBox::backgroundColourId, colour(themeColors.surface_sunken));
    setColour(juce::ListBox::outlineColourId, colour(themeColors.line_divider));
    setColour(juce::ListBox::textColourId, colour(themeColors.text_primary));
    setColour(juce::ScrollBar::thumbColourId, colour(themeColors.line_edge));
    setColour(juce::TextEditor::backgroundColourId, colour(themeColors.surface_sunken));
    setColour(juce::TextEditor::textColourId, colour(themeColors.text_primary));
    setColour(juce::TextEditor::outlineColourId, colour(themeColors.line_edge));
    setColour(juce::TextEditor::focusedOutlineColourId, colour(themeColors.line_ring));
    setColour(juce::TextEditor::highlightColourId, colour(themeColors.accent_fill));
    setColour(juce::TextEditor::highlightedTextColourId, colour(themeColors.accent_onFill));
    setColour(juce::CaretComponent::caretColourId, colour(themeColors.accent_text));
    setColour(juce::TooltipWindow::backgroundColourId, colour(themeColors.surface_overlay));
    setColour(juce::TooltipWindow::textColourId, colour(themeColors.text_primary));
    setColour(juce::TooltipWindow::outlineColourId, colour(themeColors.line_edge));
    setColour(juce::AlertWindow::backgroundColourId, colour(themeColors.surface_overlay));
    setColour(juce::AlertWindow::textColourId, colour(themeColors.text_primary));
    setColour(juce::AlertWindow::outlineColourId, colour(themeColors.line_edge));
}

juce::Font NormaLookAndFeel::makeFont(norma::core::TextRole role, bool monospace) const
{
    const int idx = roleCacheIndex(role, monospace);
    if (idx >= 0)
        return cachedFonts[static_cast<std::size_t>(idx)];
    return buildFontUncached(role, monospace);
}

void NormaLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour& backgroundColour,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    const auto full = button.getLocalBounds().toFloat();
    const auto bounds = full.reduced(norma::core::border::width * 0.5f);
    const float r = norma::core::radius::sm;
    const bool isOn = button.getToggleState();
    const bool enabled = button.isEnabled();

    const bool roundLeft = !button.isConnectedOnLeft();
    const bool roundRight = !button.isConnectedOnRight();

    juce::Path shape;
    shape.addRoundedRectangle(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                              r, r,
                              roundLeft, roundRight, roundLeft, roundRight);

    // Quiet at rest: one flat fill, no gradient. The button's own colour is the fill
    // (surface_raised for an ordinary button, its state colour when toggled on).
    g.setColour(enabled ? backgroundColour : colour(themeColors.surface_chrome));
    g.fillPath(shape);

    // State is one translucent layer, and only when the pointer is on the button.
    if (enabled) {
        if (shouldDrawButtonAsDown) {
            g.setColour(colour(themeColors.state_selected));
            g.fillPath(shape);
        } else if (shouldDrawButtonAsHighlighted) {
            g.setColour(colour(themeColors.state_hover));
            g.fillPath(shape);
        }
    }

    // A lit toggle carries its state in the fill, so it needs no frame. Everything
    // else gets the quiet divider; keyboard focus alone raises the ring.
    if (button.hasKeyboardFocus(true)) {
        g.setColour(colour(themeColors.line_ring));
        g.strokePath(shape, juce::PathStrokeType(norma::core::focus::width));
    } else if (!isOn || !enabled) {
        g.setColour(colour(themeColors.line_divider));
        g.strokePath(shape, juce::PathStrokeType(norma::core::border::width));
    }
}

void NormaLookAndFeel::drawButtonText(juce::Graphics& g,
                                      juce::TextButton& button,
                                      bool shouldDrawButtonAsHighlighted,
                                      bool shouldDrawButtonAsDown)
{
    const bool isOn = button.getToggleState();
    const juce::Colour fg = !button.isEnabled()
                                ? colour(themeColors.text_disabled)
                                : (isOn
                                       ? button.findColour(juce::TextButton::textColourOnId)
                                       : ((shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown)
                                                  && ! button.getProperties().contains("main")
                                              ? colour(themeColors.text_primary)
                                              : button.findColour(juce::TextButton::textColourOffId)));
    g.setColour(fg);
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.drawFittedText(button.getButtonText(),
                     button.getLocalBounds().reduced(px(norma::core::space::s6), 0),
                     juce::Justification::centred,
                     1);
}

void NormaLookAndFeel::drawTableHeaderColumn(juce::Graphics& g, juce::TableHeaderComponent&,
                                             const juce::String& columnName, int, int width, int height,
                                             bool isMouseOver, bool isMouseDown, int)
{
    if (isMouseOver || isMouseDown) {
        g.setColour(colour(themeColors.state_hover));
        g.fillRect(0, 0, width, height);
    }

    g.setColour(colour(themeColors.text_tertiary));
    g.setFont(makeFont(norma::core::text::label));
    // The next column brings its own gap, so the title may use the room on its right.
    g.drawText(columnName, juce::Rectangle<int>(0, 0, width, height).withTrimmedLeft(px(norma::core::space::s8)),
               juce::Justification::centredLeft, true);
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

    if (button.hasKeyboardFocus(true)) {
        g.setColour(colour(themeColors.line_ring));
        g.drawRoundedRectangle(boxRect.expanded(norma::core::focus::offset),
                               norma::core::radius::xs,
                               norma::core::focus::width);
    }

    if (button.getToggleState()) {
        const auto tickBounds = boxRect.reduced(norma::core::space::s4);
        juce::Path tick;
        tick.startNewSubPath(tickBounds.getX(), tickBounds.getCentreY());
        tick.lineTo(tickBounds.getCentreX() - norma::core::border::width, tickBounds.getBottom());
        tick.lineTo(tickBounds.getRight(), tickBounds.getY());
        g.setColour(colour(themeColors.accent_onFill));
        g.strokePath(tick, juce::PathStrokeType(norma::core::focus::width,
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    }

    g.setColour(colour(!button.isEnabled()
                           ? themeColors.text_disabled
                           : ((shouldDrawButtonAsHighlighted || button.getToggleState())
                                  ? themeColors.text_primary
                                  : themeColors.text_secondary)));
    g.setFont(makeFont(norma::core::text::label));
    const auto textRect = bounds.withTrimmedLeft(boxRect.getRight() + norma::core::space::s8);
    g.drawFittedText(button.getButtonText(), textRect.toNearestInt(), juce::Justification::centredLeft, 1);
}

void NormaLookAndFeel::makeField(juce::TextEditor& editor)
{
    editor.getProperties().set("field", true);
    editor.setColour(juce::TextEditor::backgroundColourId, kTransparentFill);
    editor.setJustification(juce::Justification::centredLeft);
    editor.setIndents(static_cast<int>(norma::core::space::s8), 0);
}

void NormaLookAndFeel::makeMain(juce::TextButton& button, bool isAi) const
{
    const auto fill = colour(isAi ? dawColors.ai_fill : themeColors.accent_fill);
    const auto text = colour(isAi ? dawColors.ai_onFill : themeColors.accent_onFill);
    button.getProperties().set("main", true);
    button.getProperties().set("mainIsAi", isAi);
    button.setColour(juce::TextButton::buttonColourId, fill);
    button.setColour(juce::TextButton::buttonOnColourId, fill);
    button.setColour(juce::TextButton::textColourOffId, text);
    button.setColour(juce::TextButton::textColourOnId, text);
}

void NormaLookAndFeel::refreshFixedColours(juce::Component& root) const
{
    if (auto* button = dynamic_cast<juce::TextButton*>(&root)) {
        if (static_cast<bool>(button->getProperties()["main"]))
            makeMain(*button, static_cast<bool>(button->getProperties()["mainIsAi"]));
    } else if (auto* editor = dynamic_cast<juce::TextEditor*>(&root)) {
        editor->applyColourToAllText(editor->findColour(juce::TextEditor::textColourId), false);
    }

    for (auto* child : root.getChildren())
        refreshFixedColours(*child);
}

void NormaLookAndFeel::makePlain(juce::TextButton& button)
{
    button.getProperties().remove("main");
    for (const int id : { juce::TextButton::buttonColourId, juce::TextButton::buttonOnColourId,
                          juce::TextButton::textColourOffId, juce::TextButton::textColourOnId })
        button.removeColour(id);
}

void NormaLookAndFeel::placeButtons(juce::Rectangle<int> row, std::initializer_list<juce::TextButton*> fromTheRight) const
{
    for (auto* button : fromTheRight) {
        if (button == nullptr || ! button->isVisible())
            continue;
        const int width = std::max(px(norma::core::space::s48 * 1.75f),
                                   fittedWidth(*button) + px(norma::core::space::s16));
        button->setBounds(row.removeFromRight(width));
        row.removeFromRight(px(norma::core::space::s8));
    }
}

void NormaLookAndFeel::fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& editor)
{
    if (!editor.getProperties().contains("field")) {
        LookAndFeel_V4::fillTextEditorBackground(g, width, height, editor);
        return;
    }

    g.setColour(colour(themeColors.surface_sunken));
    g.fillRoundedRectangle(juce::Rectangle<int>(width, height).toFloat(), norma::core::radius::sm);
}

void NormaLookAndFeel::drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& editor)
{
    if (!editor.getProperties().contains("field")) {
        LookAndFeel_V4::drawTextEditorOutline(g, width, height, editor);
        return;
    }

    const bool focused = editor.hasKeyboardFocus(true);
    const float line = focused ? norma::core::focus::width : norma::core::border::width;
    g.setColour(colour(focused ? themeColors.line_ring : themeColors.line_edge));
    g.drawRoundedRectangle(juce::Rectangle<int>(width, height).toFloat().reduced(line * 0.5f), norma::core::radius::sm, line);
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
    const bool enabled = slider.isEnabled();
    const bool active = slider.isMouseOverOrDragging();
    const bool dragging = slider.isMouseButtonDown();

    if (isVertical) {
        const float capW = std::min(norma::core::space::s16,
                                    std::max(norma::core::space::s12, area.getWidth() - norma::core::space::s2));
        const float capH = std::min(norma::core::space::s24,
                                    std::max(norma::core::space::s12, area.getHeight() * 0.22f));
        const float halfCapH = capH * 0.5f;

        // Recessed hardware fader slot
        const float trackW = norma::core::space::s4;
        const auto track = juce::Rectangle<float>(area.getCentreX() - trackW * 0.5f,
                                                  area.getY() + norma::core::space::s2,
                                                  trackW,
                                                  std::max(norma::core::space::s4, area.getHeight() - norma::core::space::s4));
        g.setColour(colour(themeColors.surface_sunken));
        g.fillRoundedRectangle(track, norma::core::radius::xs);
        g.setColour(colour(themeColors.line_divider));
        g.drawRoundedRectangle(track.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs,
                               norma::core::border::width);

        // Subtle unity (0.0 dB) tick marks flanking the recessed slot
        double unityVal = 0.0;
        bool hasUnityMark = false;
        const double minV = slider.getMinimum();
        const double maxV = slider.getMaximum();
        if (slider.isDoubleClickReturnEnabled()) {
            const double retVal = slider.getDoubleClickReturnValue();
            if (retVal > minV && retVal < maxV) {
                unityVal = retVal;
                hasUnityMark = true;
            }
        }
        if (!hasUnityMark && minV < 0.0 && maxV > 0.0) {
            unityVal = 0.0;
            hasUnityMark = true;
        }
        if (hasUnityMark) {
            const float unityProp = static_cast<float>(std::clamp(slider.valueToProportionOfLength(unityVal), 0.0, 1.0));
            const float travelTop = area.getY() + halfCapH;
            const float travelBot = area.getBottom() - halfCapH;
            const float unityY = travelBot - unityProp * std::max(0.0f, travelBot - travelTop);
            const float tickLen = norma::core::space::s4;
            g.setColour(colour(themeColors.line_edge));
            g.fillRect(track.getX() - tickLen - norma::core::border::width,
                       unityY - norma::core::border::width * 0.5f,
                       tickLen,
                       norma::core::border::width);
            g.fillRect(track.getRight() + norma::core::border::width,
                       unityY - norma::core::border::width * 0.5f,
                       tickLen,
                       norma::core::border::width);
        }

        // One flat light cap with a grip line: the brightest thing on the strip is what you grab.
        const float thumbY = std::clamp(sliderPos, area.getY() + halfCapH, area.getBottom() - halfCapH);
        const auto cap = juce::Rectangle<float>(area.getCentreX() - capW * 0.5f,
                                                thumbY - halfCapH,
                                                capW,
                                                capH);

        g.setColour(colour(!enabled ? themeColors.text_disabled
                                    : (active ? themeColors.solid_fill : themeColors.text_secondary)));
        g.fillRoundedRectangle(cap, norma::core::radius::xs);

        const float gripInset = norma::core::space::s4;
        const float gripW = std::max(norma::core::space::s4, cap.getWidth() - gripInset * 2.0f);
        g.setColour(colour(themeColors.solid_onFill));
        g.fillRect(cap.getCentreX() - gripW * 0.5f,
                   cap.getCentreY() - norma::core::border::width * 0.5f,
                   gripW,
                   norma::core::border::width);

        if (dragging || slider.hasKeyboardFocus(true)) {
            g.setColour(colour(themeColors.line_ring));
            g.drawRoundedRectangle(cap.expanded(norma::core::focus::offset),
                                   norma::core::radius::xs,
                                   norma::core::focus::width);
        }
    } else {
        const float trackH = norma::core::space::s4;
        const auto track = juce::Rectangle<float>(area.getX(),
                                                  area.getCentreY() - trackH * 0.5f,
                                                  area.getWidth(),
                                                  trackH);
        g.setColour(colour(themeColors.surface_sunken));
        g.fillRoundedRectangle(track, norma::core::radius::xs);
        g.setColour(colour(themeColors.line_divider));
        g.drawRoundedRectangle(track.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs,
                               norma::core::border::width);

        const float thumbX = std::clamp(sliderPos,
                                        track.getX() + norma::core::space::s2,
                                        track.getRight() - norma::core::space::s2);

        const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);
        const bool isAi = static_cast<bool>(slider.getProperties().getWithDefault("ai", false));
        const juce::Colour fillCol = colour(!enabled ? themeColors.text_disabled
                                                     : (isAi ? dawColors.ai_fill : themeColors.accent_fill));

        if (const auto* metered = dynamic_cast<const MeteredSlider*>(&slider)) {
            // The track carries the level; the thumb alone shows the fader position, so a
            // silent track shows only the slider track.
            const float level = enabled ? juce::jlimit(0.0f, 1.0f, metered->getMeterLevel()) : 0.0f;
            if (level > 0.0f) {
                const juce::Colour meterCol = level > 0.88f ? colour(dawColors.meterClip)
                                               : (level > 0.65f ? colour(dawColors.meterWarn)
                                                                : colour(dawColors.meterSafe));
                g.setColour(meterCol);
                g.fillRoundedRectangle(track.withWidth(track.getWidth() * level),
                                       norma::core::radius::xs);
            }
        } else if (isBipolar) {
            const float zeroProp = static_cast<float>(std::clamp(slider.valueToProportionOfLength(0.0), 0.0, 1.0));
            const float zeroX = track.getX() + zeroProp * track.getWidth();
            const float fillLeft = std::min(zeroX, thumbX);
            const float fillRight = std::max(zeroX, thumbX);
            if (fillRight - fillLeft > norma::core::border::width * 0.5f) {
                g.setColour(fillCol);
                g.fillRoundedRectangle(juce::Rectangle<float>(fillLeft, track.getY(), fillRight - fillLeft, track.getHeight()),
                                       norma::core::radius::xs);
            }
            // Center zero-origin notch
            g.setColour(colour(themeColors.text_secondary));
            g.fillRect(zeroX - norma::core::border::width * 0.5f,
                       area.getCentreY() - norma::core::space::s4,
                       norma::core::border::width,
                       norma::core::space::s8);
        } else {
            const auto activeFill = track.withRight(thumbX);
            if (activeFill.getWidth() > norma::core::border::width * 0.5f) {
                g.setColour(fillCol);
                g.fillRoundedRectangle(activeFill, norma::core::radius::xs);
            }
        }

        const auto cap = juce::Rectangle<float>(thumbX - norma::core::space::s4,
                                                area.getCentreY() - norma::core::space::s8,
                                                norma::core::space::s8,
                                                norma::core::space::s16);
        g.setColour(colour(enabled ? themeColors.solid_fill : themeColors.text_disabled));
        g.fillRoundedRectangle(cap, norma::core::radius::xs);
        g.setColour(colour(themeColors.line_edge));
        g.drawRoundedRectangle(cap.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::xs,
                               norma::core::border::width);

        if (active || slider.hasKeyboardFocus(true)) {
            g.setColour(colour(dragging || slider.hasKeyboardFocus(true)
                                   ? themeColors.line_ring
                                   : themeColors.text_primary));
            g.drawRoundedRectangle(cap.reduced(norma::core::border::width * 0.5f),
                                   norma::core::radius::xs,
                                   slider.hasKeyboardFocus(true) ? norma::core::focus::width
                                                                 : norma::core::border::width);
        }
    }
}

void NormaLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                        int x, int y, int width, int height,
                                        float sliderPosProportional,
                                        float rotaryStartAngle,
                                        float rotaryEndAngle,
                                        juce::Slider& slider)
{
    const float side = std::min(static_cast<float>(width), static_cast<float>(height));
    if (side <= norma::core::space::s4)
        return;

    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;

    const float arcStroke = std::max(norma::core::border::width * 2.0f, norma::core::space::s2);
    const float arcRadius = std::max(norma::core::space::s4, side * 0.5f - arcStroke * 0.5f);
    const float bodyRadius = std::max(norma::core::space::s4, arcRadius - norma::core::space::s4);

    // A knob that is "off" looks at rest and can still be turned: turning it switches its effect on.
    const bool enabled = slider.isEnabled() && ! static_cast<bool>(slider.getProperties()["off"]);
    const bool hovered = slider.isMouseOver();
    const bool dragging = slider.isMouseButtonDown();
    const bool hasFocus = slider.hasKeyboardFocus(true);
    const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);

    const float clampedProp = std::clamp(sliderPosProportional, 0.0f, 1.0f);
    const float angleSpan = rotaryEndAngle - rotaryStartAngle;
    const float currentAngle = rotaryStartAngle + clampedProp * angleSpan;

    // Outer arc groove: line_edge keeps the full ring readable at 100% scale.
    juce::Path trackArc;
    trackArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(colour(enabled ? themeColors.line_edge : themeColors.line_divider));
    g.strokePath(trackArc, juce::PathStrokeType(arcStroke,
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    // Value sweep. Bipolar knobs sweep out from the centre detent.
    float sweepFrom = rotaryStartAngle;
    float sweepTo = currentAngle;
    if (isBipolar) {
        const float zeroProp = static_cast<float>(std::clamp(slider.valueToProportionOfLength(0.0), 0.0, 1.0));
        const float zeroAngle = rotaryStartAngle + zeroProp * angleSpan;
        sweepFrom = std::min(zeroAngle, currentAngle);
        sweepTo = std::max(zeroAngle, currentAngle);

        // Centre detent notch outside the groove.
        const float sx = std::sin(zeroAngle);
        const float sy = -std::cos(zeroAngle);
        g.setColour(colour(themeColors.text_secondary));
        g.drawLine(cx + sx * (arcRadius + arcStroke),
                   cy + sy * (arcRadius + arcStroke),
                   cx + sx * (arcRadius + arcStroke + norma::core::space::s2),
                   cy + sy * (arcRadius + arcStroke + norma::core::space::s2),
                   norma::core::border::width);
    }

    if (std::abs(sweepTo - sweepFrom) > 0.012f) {
        juce::Path valueArc;
        valueArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, sweepFrom, sweepTo, true);
        g.setColour(colour(enabled ? themeColors.accent_text : themeColors.text_disabled));
        g.strokePath(valueArc, juce::PathStrokeType(arcStroke,
                                                    juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    // Tick marks at start, centre and end of the travel.
    juce::Path ticks;
    for (const float angle : { rotaryStartAngle, rotaryStartAngle + angleSpan * 0.5f, rotaryEndAngle }) {
        const float tx = std::sin(angle);
        const float ty = -std::cos(angle);
        ticks.startNewSubPath(cx + tx * (arcRadius + arcStroke),
                              cy + ty * (arcRadius + arcStroke));
        ticks.lineTo(cx + tx * (arcRadius + arcStroke + norma::core::space::s2),
                     cy + ty * (arcRadius + arcStroke + norma::core::space::s2));
    }
    g.setColour(colour(themeColors.text_tertiary));
    g.strokePath(ticks, juce::PathStrokeType(norma::core::border::width));

    // One flat dial
    const auto dialRect = juce::Rectangle<float>(cx - bodyRadius,
                                                 cy - bodyRadius,
                                                 bodyRadius * 2.0f,
                                                 bodyRadius * 2.0f);
    g.setColour(colour(enabled ? themeColors.surface_raised : themeColors.surface_chrome));
    g.fillEllipse(dialRect);

    // Crisp rim highlight on hover/drag/focus
    const juce::Colour rimCol = (dragging || hasFocus)
                                    ? colour(themeColors.line_ring)
                                    : (hovered ? colour(themeColors.text_secondary)
                                               : colour(themeColors.line_edge));
    g.setColour(rimCol);
    g.drawEllipse(dialRect.reduced(norma::core::border::width * 0.5f),
                  hasFocus ? norma::core::focus::width : norma::core::border::width);

    // Crisp radial indicator needle from center toward outer rim
    const float nx = std::sin(currentAngle);
    const float ny = -std::cos(currentAngle);
    const float r0 = bodyRadius * 0.20f;
    const float r1 = bodyRadius * 0.82f;
    juce::Path needle;
    needle.startNewSubPath(cx + nx * r0, cy + ny * r0);
    needle.lineTo(cx + nx * r1, cy + ny * r1);

    g.setColour(colour(enabled ? themeColors.text_primary : themeColors.text_disabled));
    g.strokePath(needle, juce::PathStrokeType(norma::core::focus::width,
                                              juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
}

void NormaLookAndFeel::drawComboBox(juce::Graphics& g,
                                    int width, int height,
                                    bool isButtonDown,
                                    int buttonX, int buttonY, int buttonW, int buttonH,
                                    juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(norma::core::border::width * 0.5f);
    g.setColour(colour(isButtonDown ? themeColors.surface_sunken : themeColors.surface_raised));
    g.fillRoundedRectangle(bounds, norma::core::radius::sm);

    const bool hovered = box.isEnabled() && box.isMouseOverOrDragging();

    if (isButtonDown) {
        g.setColour(colour(themeColors.state_selected));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
    } else if (hovered) {
        g.setColour(colour(themeColors.state_hover));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
    }

    const bool hasFocus = box.hasKeyboardFocus(true);
    // The fill and the chevron show the control; only focus draws a strong line.
    g.setColour(colour(hasFocus ? themeColors.line_ring : themeColors.line_divider));
    g.drawRoundedRectangle(bounds, norma::core::radius::sm,
                           hasFocus ? norma::core::focus::width : norma::core::border::width);

    const auto arrowZone = juce::Rectangle<int>(buttonX, buttonY, buttonW, buttonH).toFloat().reduced(norma::core::space::s6);
    const float halfW = std::min(norma::core::space::s4, arrowZone.getWidth() * 0.35f);
    const float halfH = std::min(norma::core::space::s2, arrowZone.getHeight() * 0.25f);
    const float cx = arrowZone.getCentreX();
    const float cy = arrowZone.getCentreY();

    juce::Path p;
    p.startNewSubPath(cx - halfW, cy - halfH);
    p.lineTo(cx, cy + halfH);
    p.lineTo(cx + halfW, cy - halfH);
    g.setColour(colour(box.isEnabled() ? themeColors.text_secondary : themeColors.text_disabled));
    g.strokePath(p, juce::PathStrokeType(norma::core::border::width + norma::core::focus::offset * 0.5f,
                                         juce::PathStrokeType::curved,
                                         juce::PathStrokeType::rounded));
}

juce::Font NormaLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return makeFont(norma::core::text::label);
}

void NormaLookAndFeel::drawMenuBarBackground(juce::Graphics& g,
                                             int width, int height,
                                             bool /*isMouseOverBar*/,
                                             juce::MenuBarComponent&)
{
    juce::ignoreUnused(width, height);
    // No line below: the menu row and the control bar are one surface.
    g.fillAll(colour(themeColors.surface_chrome));
}

void NormaLookAndFeel::drawMenuBarItem(juce::Graphics& g,
                                       int width, int height,
                                       int itemIndex,
                                       const juce::String& itemText,
                                       bool isMouseOverItem,
                                       bool isMenuOpen,
                                       bool /*isMouseOverBar*/,
                                       juce::MenuBarComponent& menuBar)
{
    const auto pill = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(norma::core::space::s2, norma::core::space::s2);

    // Everything Magenta and Auris do is in one menu, so its title carries their colour.
    const bool aiMenu = itemText == "Magenta";

    if (isMenuOpen) {
        g.setColour(colour(aiMenu ? dawColors.ai_fill : themeColors.accent_fill));
        g.fillRoundedRectangle(pill, norma::core::radius::xs);
    } else if (isMouseOverItem) {
        g.setColour(colour(themeColors.state_selected));
        g.fillRoundedRectangle(pill, norma::core::radius::xs);
    }

    const std::uint32_t fgToken = isMenuOpen
                                      ? (aiMenu ? dawColors.ai_onFill : themeColors.accent_onFill)
                                      : (aiMenu ? dawColors.ai_text
                                                : (isMouseOverItem ? themeColors.text_primary
                                                                   : themeColors.text_secondary));
    g.setColour(colour(fgToken));
    g.setFont(getMenuBarFont(menuBar, itemIndex, itemText));
    g.drawFittedText(itemText,
                     juce::Rectangle<int>(0, 0, width, height),
                     juce::Justification::centred,
                     1);
}

juce::Font NormaLookAndFeel::getMenuBarFont(juce::MenuBarComponent&,
                                            int /*itemIndex*/,
                                            const juce::String& /*itemText*/)
{
    return makeFont(norma::core::text::label);
}

int NormaLookAndFeel::getMenuBarItemWidth(juce::MenuBarComponent& menuBar,
                                          int itemIndex,
                                          const juce::String& itemText)
{
    const auto font = getMenuBarFont(menuBar, itemIndex, itemText);
    return juce::GlyphArrangement::getStringWidthInt(font, itemText) + px(norma::core::space::s20);
}

int NormaLookAndFeel::getDefaultMenuBarHeight()
{
    return px(norma::core::size::controlMd);
}

void NormaLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    const auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat();
    // Clear first: the popup peer is composited (backgroundColourId is transparent), so
    // anything not painted here would keep stale pixels in the rounded corners.
    g.fillAll(kTransparentFill);
    g.setColour(colour(themeColors.surface_overlay));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);

    // Full-strength edge: the audit measured 60 percent alpha at 2.4:1 before this change.
    g.setColour(colour(themeColors.line_edge));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md,
                           norma::core::border::width);

    // A single inner highlight reads as a floating layer above the chrome.
    g.setColour(colour(themeColors.state_hover));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 1.5f),
                           norma::core::radius::sm,
                           norma::core::border::width);
}

void NormaLookAndFeel::drawPopupMenuItem(juce::Graphics& g,
                                         const juce::Rectangle<int>& area,
                                         bool isSeparator,
                                         bool isActive,
                                         bool isHighlighted,
                                         bool isTicked,
                                         bool hasSubMenu,
                                         const juce::String& text,
                                         const juce::String& shortcutKeyText,
                                         const juce::Drawable* icon,
                                         const juce::Colour* textColourToUse)
{
    if (isSeparator) {
        const auto sep = area.toFloat().reduced(norma::core::space::s8, 0.0f);
        g.setColour(colour(themeColors.line_divider));
        g.fillRect(sep.getX(),
                   sep.getCentreY() - norma::core::border::width * 0.5f,
                   sep.getWidth(),
                   norma::core::border::width);
        return;
    }

    auto row = area.reduced(px(norma::core::space::s4), px(norma::core::border::width));

    if (isHighlighted && isActive) {
        g.setColour(colour(themeColors.accent_fill));
        g.fillRoundedRectangle(row.toFloat(), norma::core::radius::xs);
    }

    const juce::Colour fg = !isActive
                                ? colour(themeColors.text_tertiary)
                                : (isHighlighted
                                       ? colour(themeColors.accent_onFill)
                                       : (textColourToUse != nullptr
                                              ? *textColourToUse
                                              : colour(themeColors.text_primary)));

    auto content = row.reduced(px(norma::core::space::s6), 0);

    // Left icon / checkmark column
    const auto iconCol = content.removeFromLeft(px(norma::core::space::s20));
    if (icon != nullptr) {
        const auto iconBox = iconCol.toFloat().withSizeKeepingCentre(norma::core::size::iconSm,
                                                                     norma::core::size::iconSm);
        icon->drawWithin(g, iconBox, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize,
                         isActive ? 1.0f : 0.45f);
    } else if (isTicked) {
        const auto tickBox = iconCol.toFloat().withSizeKeepingCentre(norma::core::space::s12,
                                                                     norma::core::space::s8);
        juce::Path tick;
        tick.startNewSubPath(tickBox.getX() + tickBox.getWidth() * 0.12f, tickBox.getCentreY());
        tick.lineTo(tickBox.getX() + tickBox.getWidth() * 0.40f, tickBox.getBottom());
        tick.lineTo(tickBox.getRight() - tickBox.getWidth() * 0.08f, tickBox.getY());
        g.setColour(fg);
        g.strokePath(tick, juce::PathStrokeType(norma::core::focus::width,
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    }

    // Right submenu chevron column
    if (hasSubMenu) {
        const auto arrowCol = content.removeFromRight(px(norma::core::space::s16)).toFloat();
        const float halfW = norma::core::space::s2;
        const float halfH = norma::core::space::s4;
        const float cx = arrowCol.getCentreX();
        const float cy = arrowCol.getCentreY();
        juce::Path chevron;
        chevron.startNewSubPath(cx - halfW, cy - halfH);
        chevron.lineTo(cx + halfW, cy);
        chevron.lineTo(cx - halfW, cy + halfH);
        g.setColour(fg);
        g.strokePath(chevron, juce::PathStrokeType(norma::core::border::width + norma::core::focus::offset * 0.5f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // Right-aligned tabular shortcut text
    if (shortcutKeyText.isNotEmpty()) {
        const auto shortcutFont = makeFont(norma::core::text::meta, true);
        const int shortcutW = juce::GlyphArrangement::getStringWidthInt(shortcutFont, shortcutKeyText)
                              + px(norma::core::space::s8);
        const auto shortcutArea = content.removeFromRight(shortcutW);
        content.removeFromRight(px(norma::core::space::s8));

        const juce::Colour shortcutFg = !isActive
                                            ? colour(themeColors.text_tertiary)
                                            : (isHighlighted
                                                   ? colour(themeColors.accent_onFill)
                                                   : colour(themeColors.text_tertiary));
        g.setColour(shortcutFg);
        g.setFont(shortcutFont);
        g.drawFittedText(shortcutKeyText, shortcutArea, juce::Justification::centredRight, 1);
    }

    // Main label text
    g.setColour(fg);
    g.setFont(getPopupMenuFont());
    g.drawFittedText(text, content, juce::Justification::centredLeft, 1);
}

void NormaLookAndFeel::drawPopupMenuSectionHeader(juce::Graphics& g,
                                                  const juce::Rectangle<int>& area,
                                                  const juce::String& sectionName)
{
    g.setColour(colour(themeColors.text_tertiary));
    g.setFont(makeFont(norma::core::text::meta));
    g.drawFittedText(sectionName.toUpperCase(),
                     area.reduced(px(norma::core::space::s12), 0),
                     juce::Justification::centredLeft,
                     1);
}

juce::Font NormaLookAndFeel::getPopupMenuFont()
{
    return makeFont(norma::core::text::label);
}

void NormaLookAndFeel::getIdealPopupMenuItemSize(const juce::String& text,
                                                 bool isSeparator,
                                                 int standardMenuItemHeight,
                                                 int& idealWidth,
                                                 int& idealHeight)
{
    if (isSeparator) {
        idealWidth = px(norma::core::space::s48);
        idealHeight = px(norma::core::space::s8);
        return;
    }

    const auto font = getPopupMenuFont();
    const int minItemH = px(norma::core::size::controlMd);
    idealHeight = std::max(standardMenuItemHeight, minItemH);

    // JUCE measures "name   shortcut" as one text. The shortcut is drawn in another font, so
    // the two are measured apart, or a long pair cuts the name.
    const int split = text.lastIndexOf("   ");
    const auto name = split > 0 ? text.substring(0, split) : text;
    int shortcutWidth = 0;
    if (split > 0)
        shortcutWidth = juce::GlyphArrangement::getStringWidthInt(makeFont(norma::core::text::meta, true),
                                                                  text.substring(split + 3))
                        + px(norma::core::space::s16);
    idealWidth = juce::GlyphArrangement::getStringWidthInt(font, name) + shortcutWidth
                 + px(norma::core::space::s48 + norma::core::space::s20);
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

    const auto thumb = isScrollbarVertical
                           ? juce::Rectangle<int>(x, thumbStartPosition, width, thumbSize).reduced(px(norma::core::space::s2), 0)
                           : juce::Rectangle<int>(thumbStartPosition, y, thumbSize, height).reduced(0, px(norma::core::space::s2));

    g.setColour(colour(isMouseDown ? themeColors.text_secondary
                                   : (isMouseOver ? themeColors.text_tertiary : themeColors.line_edge)));
    g.fillRoundedRectangle(thumb.toFloat(), norma::core::radius::xs);
}

juce::Rectangle<int> NormaLookAndFeel::getTooltipBounds(const juce::String& tipText,
                                                       juce::Point<int> screenPos,
                                                       juce::Rectangle<int> parentArea)
{
    const auto font = makeFont(norma::core::text::meta);
    const int textW = std::min(juce::GlyphArrangement::getStringWidthInt(font, tipText),
                               px(kTooltipMaxTextWidth));

    // Measure the same wrapped text that drawTooltip draws, with the same font, width and line limit.
    juce::GlyphArrangement arrangement;
    arrangement.addFittedText(font, tipText, 0.0f, 0.0f, static_cast<float>(textW), kTooltipMeasureHeight,
                              juce::Justification::centredLeft, kTooltipMaxLines);
    const int textH = px(arrangement.getBoundingBox(0, arrangement.getNumGlyphs(), true).getHeight());

    const int w = textW + px(norma::core::space::s16);
    const int h = std::max(px(norma::core::font::lineHeight::xs), textH) + px(norma::core::space::s8);

    return juce::Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x + px(norma::core::space::s16)
                                                                     : screenPos.x - w - px(norma::core::space::s16),
                                screenPos.y > parentArea.getCentreY() ? screenPos.y - h - px(norma::core::space::s6)
                                                                     : screenPos.y + px(norma::core::space::s20),
                                w, h)
        .constrainedWithin(parentArea);
}

void NormaLookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height)
{
    const auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat();
    g.setColour(colour(themeColors.surface_overlay));
    g.fillRoundedRectangle(bounds, norma::core::radius::sm);
    g.setColour(colour(themeColors.line_edge));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::sm,
                           norma::core::border::width);

    g.setColour(colour(themeColors.text_primary));
    g.setFont(makeFont(norma::core::text::meta));
    g.drawFittedText(text,
                     bounds.reduced(norma::core::space::s8, norma::core::space::s4).toNearestInt(),
                     juce::Justification::centredLeft,
                     kTooltipMaxLines);
}

void NormaLookAndFeel::drawAlertBox(juce::Graphics& g,
                                    juce::AlertWindow& alert,
                                    const juce::Rectangle<int>& textArea,
                                    juce::TextLayout& textLayout)
{
    const auto bounds = alert.getLocalBounds().toFloat();
    g.setColour(colour(themeColors.surface_overlay));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);

    g.setColour(colour(themeColors.line_edge));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md,
                           norma::core::border::width);

    // The title and message keep the fonts returned below, and the text colour comes from AlertWindow::textColourId.
    textLayout.draw(g, textArea.toFloat());
}

int NormaLookAndFeel::getAlertWindowButtonHeight()
{
    return px(norma::core::size::controlLg);
}

juce::Font NormaLookAndFeel::getAlertWindowTitleFont()
{
    return makeFont(norma::core::text::title);
}

juce::Font NormaLookAndFeel::getAlertWindowMessageFont()
{
    return makeFont(norma::core::text::body);
}

juce::Font NormaLookAndFeel::getAlertWindowFont()
{
    return makeFont(norma::core::text::label);
}

int NormaLookAndFeel::fittedWidth(const juce::TextButton& button) const
{
    const auto text = text_fit::widthOf(makeFont(norma::core::text::label), button.getButtonText());
    return static_cast<int>(std::ceil(text)) + 2 * px(norma::core::space::s8);
}

int NormaLookAndFeel::fittedWidth(const juce::ToggleButton& toggle) const
{
    const auto text = text_fit::widthOf(makeFont(norma::core::text::label), toggle.getButtonText());
    return static_cast<int>(std::ceil(text))
           + px(norma::core::space::s4 + norma::core::size::iconMd + norma::core::space::s8 + norma::core::space::s4);
}

int NormaLookAndFeel::fittedWidth(const juce::Label& label) const
{
    return static_cast<int>(std::ceil(text_fit::widthOf(label.getFont(), label.getText())))
           + label.getBorderSize().getLeftAndRight() + px(norma::core::space::s2);
}

juce::Font NormaLookAndFeel::getTextButtonFont(juce::TextButton&, int /*buttonHeight*/)
{
    return makeFont(norma::core::text::label);
}

juce::Font NormaLookAndFeel::getLabelFont(juce::Label& label)
{
    // A label that was given a font from makeFont() keeps it, so a window title is a title.
    // Any other label still carries JUCE's own default and gets the body role.
    const auto font = label.getFont();
    const auto name = font.getTypefaceName();
    return name == kUiFontName || name == kMonoFontName ? font : makeFont(norma::core::text::body);
}

int roleCacheIndex(norma::core::TextRole role, bool monospace) noexcept
{
    int idx = -1;
    if (role.fontSize == norma::core::text::meta.fontSize
        && role.fontWeight == norma::core::text::meta.fontWeight)
        idx = 0;
    else if (role.fontSize == norma::core::text::label.fontSize
             && role.fontWeight == norma::core::text::label.fontWeight)
        idx = 1;
    else if (role.fontSize == norma::core::text::body.fontSize
             && role.fontWeight == norma::core::text::body.fontWeight)
        idx = 2;
    else if (role.fontSize == norma::core::text::strong.fontSize
             && role.fontWeight == norma::core::text::strong.fontWeight)
        idx = 3;
    else if (role.fontSize == norma::core::text::heading.fontSize
             && role.fontWeight == norma::core::text::heading.fontWeight)
        idx = 4;
    else if (role.fontSize == norma::core::text::title.fontSize
             && role.fontWeight == norma::core::text::title.fontWeight)
        idx = 5;
    else if (role.fontSize == norma::core::text::largeTitle.fontSize
             && role.fontWeight == norma::core::text::largeTitle.fontWeight)
        idx = 6;
    else if (role.fontSize == norma::core::text::display.fontSize
             && role.fontWeight == norma::core::text::display.fontWeight)
        idx = 7;

    if (idx < 0)
        return -1;
    return monospace ? (idx + 8) : idx;
}

juce::Font buildFontUncached(norma::core::TextRole role, bool monospace)
{
    const int styleFlags = role.fontWeight >= norma::core::font::weight::semibold
                               ? juce::Font::bold
                               : juce::Font::plain;
    auto opts = juce::FontOptions()
                    .withName(monospace ? kMonoFontName : kUiFontName)
                    // The token is the em size. withHeight() reads it as JUCE's ascent plus descent,
                    // which draws every text a quarter smaller than the token says.
                    .withPointHeight(role.fontSize)
                    .withStyleFlags(styleFlags);
    return juce::Font(opts);
}

} // namespace kantus
