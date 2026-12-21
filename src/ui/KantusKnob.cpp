#include "ui/KantusKnob.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {
int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}
} // namespace

KantusKnob::KantusKnob(NormaLookAndFeel& lookAndFeel)
    : laf(lookAndFeel)
{
    // Draw with the Norma look the knob was given, even before it has a themed parent
    // (pop-out windows, the inspector while it is rebuilt).
    setLookAndFeel(&laf);
    setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                        juce::MathConstants<float>::pi * 2.75f,
                        true);
    setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    setWantsKeyboardFocus(true);
    setScrollWheelEnabled(false);
}

KantusKnob::~KantusKnob()
{
    hideValuePopup();
    setLookAndFeel(nullptr);
}

void KantusKnob::setValueFormatter(std::function<juce::String(double)> newFormatter)
{
    formatter = std::move(newFormatter);
}

void KantusKnob::setShowValuePopup(bool shouldShow) noexcept
{
    showValuePopupEnabled = shouldShow;
    if (! shouldShow)
        hideValuePopup();
}

double KantusKnob::computeDragValue(double startValue, double minValue, double maxValue,
                                    int deltaY, bool fine)
{
    const double range = maxValue - minValue;
    if (range <= 0.0)
        return startValue;

    const double sensitivity = fine ? (1.0 / 1200.0) : (1.0 / 200.0);
    return std::clamp(startValue + deltaY * range * sensitivity, minValue, maxValue);
}

void KantusKnob::setModulationAmount(float amount)
{
    const float clamped = std::clamp(amount, 0.0f, 1.0f);
    if (std::abs(clamped - modulationAmount) > 0.001f) {
        modulationAmount = clamped;
        repaint();
    }
}

void KantusKnob::mouseDown(const juce::MouseEvent& event)
{
    if (!isEnabled())
        return;

    grabKeyboardFocus();
    dragging = true;
    dragStartValue = getValue();
    dragStartY = event.getPosition().y;

    if (onDragStart)
        onDragStart();

    showValuePopup();
}

void KantusKnob::mouseDrag(const juce::MouseEvent& event)
{
    if (!dragging || !isEnabled())
        return;

    // 200 px for the full travel, 1200 px with Shift for fine adjustment.
    double next = computeDragValue(dragStartValue, getMinimum(), getMaximum(),
                                   dragStartY - event.getPosition().y,
                                   event.mods.isShiftDown());

    if (const double interval = getInterval(); interval > 0.0)
        next = std::round(next / interval) * interval;

    setValue(std::clamp(next, getMinimum(), getMaximum()), juce::sendNotificationSync);
    updateValuePopup();
}

void KantusKnob::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    if (!dragging) {
        juce::Slider::mouseUp(event);
        return;
    }

    dragging = false;
    if (onDragEnd)
        onDragEnd();
    hideValuePopup();
}

void KantusKnob::mouseDoubleClick(const juce::MouseEvent& event)
{
    juce::Slider::mouseDoubleClick(event);
}

void KantusKnob::paintOverChildren(juce::Graphics& g)
{
    if (modulationAmount <= 0.001f)
        return;

    const auto& d = laf.daw();
    const float side = static_cast<float>(std::min(getWidth(), getHeight()));
    if (side <= norma::core::space::s8)
        return;

    const auto params = getRotaryParameters();
    const float radius = side * 0.5f - norma::core::border::width;
    const float endAngle = params.startAngleRadians
                           + modulationAmount * (params.endAngleRadians - params.startAngleRadians);

    juce::Path ring;
    ring.addCentredArc(getWidth() * 0.5f, getHeight() * 0.5f,
                       radius, radius, 0.0f,
                       params.startAngleRadians, endAngle, true);
    g.setColour(NormaLookAndFeel::colour(d.send));
    g.strokePath(ring, juce::PathStrokeType(norma::core::border::width * 2.0f,
                                            juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
}

void KantusKnob::visibilityChanged()
{
    if (!isVisible())
        hideValuePopup();
}

juce::String KantusKnob::valueText()
{
    return formatter != nullptr ? formatter(getValue()) : getTextFromValue(getValue());
}

void KantusKnob::showValuePopup()
{
    if (! showValuePopupEnabled)
        return;

    auto* parent = getParentComponent();
    if (parent == nullptr || valuePopup.getComponent() != nullptr)
        return;

    auto* label = new juce::Label();
    valuePopup = label;
    label->setInterceptsMouseClicks(false, false);
    label->setJustificationType(juce::Justification::centred);
    applyValuePopupColours(*label);
    label->setFont(laf.makeFont(norma::core::text::label, true));
    label->setBorderSize(juce::BorderSize<int>(px(norma::core::space::s2),
                                               px(norma::core::space::s4),
                                               px(norma::core::space::s2),
                                               px(norma::core::space::s4)));
    parent->addAndMakeVisible(*label);
    updateValuePopup();
}

void KantusKnob::applyValuePopupColours(juce::Label& label) const
{
    label.setColour(juce::Label::backgroundColourId,
                    NormaLookAndFeel::colour(laf.theme().surface_overlay));
    label.setColour(juce::Label::textColourId,
                    NormaLookAndFeel::colour(laf.theme().text_primary));
    label.setColour(juce::Label::outlineColourId,
                    NormaLookAndFeel::colour(laf.theme().line_edge));
}

void KantusKnob::lookAndFeelChanged()
{
    // Slider drops its value label here when the style is NoTextBox, and refreshes
    // the colours the base class reads. Skipping this left a zero size "0.00" label.
    juce::Slider::lookAndFeelChanged();

    if (auto* label = valuePopup.getComponent())
        applyValuePopupColours(*label);

    repaint();
}

void KantusKnob::updateValuePopup()
{
    if (valuePopup.getComponent() == nullptr)
        return;

    auto* parent = getParentComponent();
    if (parent == nullptr)
        return;

    const juce::String text = valueText();
    valuePopup->setText(text, juce::dontSendNotification);

    const auto font = laf.makeFont(norma::core::text::label, true);
    const int width = std::max(px(norma::core::space::s48),
                               juce::GlyphArrangement::getStringWidthInt(font, text)
                                   + px(norma::core::space::s16));
    const int height = px(norma::core::font::lineHeight::md + norma::core::space::s4);

    const auto knobArea = parent->getLocalArea(this, getLocalBounds());
    int x = knobArea.getCentreX() - width / 2;
    int y = knobArea.getY() - height - px(norma::core::space::s2);
    if (y < 0)
        y = knobArea.getBottom() + px(norma::core::space::s2);

    x = std::clamp(x, 0, std::max(0, parent->getWidth() - width));
    y = std::clamp(y, 0, std::max(0, parent->getHeight() - height));

    valuePopup->setBounds(x, y, width, height);
}

void KantusKnob::hideValuePopup()
{
    if (valuePopup.getComponent() == nullptr)
        return;

    delete valuePopup.getComponent();
    valuePopup = nullptr;
}

} // namespace kantus
