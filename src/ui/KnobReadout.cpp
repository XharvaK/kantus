#include "ui/KnobReadout.h"

#include "ui/TextFit.h"
#include "ui/tokens/norma_core.hpp"

#include <cmath>

namespace kantus {

namespace {

constexpr int kStaysMs = 1400;

int px(float value)
{
    return static_cast<int>(std::lround(value));
}

} // namespace

KnobReadout::KnobReadout(NormaLookAndFeel& lookAndFeel)
    : laf(lookAndFeel)
{
    setInterceptsMouseClicks(false, false);
    setAccessible(false);
    setVisible(false);
}

void KnobReadout::show(const juce::String& newName, const juce::String& newValue, float newPosition, bool isCentred,
                       juce::Rectangle<int> area)
{
    name = newName;
    value = newValue;
    position = juce::jlimit(0.0f, 1.0f, newPosition);
    centred = isCentred;

    const int width = juce::jmin(px(norma::core::space::s48 * 4.5f), area.getWidth() - px(norma::core::space::s24));
    const int height = px(norma::core::size::controlMd + norma::core::space::s12);
    setBounds(area.getCentreX() - width / 2, area.getY() + px(norma::core::space::s16), width, height);
    setVisible(true);
    toFront(false);
    repaint();
    startTimer(kStaysMs);
}

void KnobReadout::timerCallback()
{
    stopTimer();
    setVisible(false);
}

void KnobReadout::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);

    g.setColour(NormaLookAndFeel::colour(theme.surface_overlay));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(theme.line_edge));
    g.drawRoundedRectangle(bounds, norma::core::radius::md, norma::core::border::width);

    auto inner = getLocalBounds().reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    auto bar = inner.removeFromBottom(px(norma::core::space::s4)).toFloat();

    g.setFont(laf.makeFont(norma::core::text::body));
    const int valueWidth = juce::jmin(inner.getWidth() / 2, px(text_fit::widthOf(g.getCurrentFont(), value)) + 1);
    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    text_fit::drawSingleLine(g, value, inner.removeFromRight(valueWidth), juce::Justification::centredRight);
    g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
    text_fit::drawSingleLine(g, name, inner.withTrimmedRight(px(norma::core::space::s8)), juce::Justification::centredLeft);

    const float radius = bar.getHeight() * 0.5f;
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRoundedRectangle(bar, radius);
    const float from = centred ? juce::jmin(0.5f, position) : 0.0f;
    const float to = centred ? juce::jmax(0.5f, position) : position;
    if (to - from > 0.001f) {
        g.setColour(NormaLookAndFeel::colour(theme.accent_text));
        g.fillRoundedRectangle(bar.withX(bar.getX() + from * bar.getWidth()).withWidth(juce::jmax(bar.getHeight(), (to - from) * bar.getWidth())),
                               radius);
    }
}

} // namespace kantus
