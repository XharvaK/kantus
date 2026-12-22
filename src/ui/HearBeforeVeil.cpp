#include "ui/HearBeforeVeil.h"

#include "ui/TextFit.h"

namespace kantus {

HearBeforeVeil::HearBeforeVeil(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
{
    setComponentID("kantus.hearBefore");
    setTitle("The song before the change");
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setVisible(false);
}

HearBeforeVeil::~HearBeforeVeil()
{
    setLookAndFeel(nullptr);
}

void HearBeforeVeil::setBand(juce::Rectangle<int> newBand)
{
    band = newBand;
    repaint();
}

void HearBeforeVeil::paint(juce::Graphics& g)
{
    const auto frame = NormaLookAndFeel::colour(laf.daw().ai_fill);
    g.setColour(frame);
    g.drawRect(getLocalBounds(), static_cast<int>(norma::core::focus::width));
    g.fillRect(band);

    g.setColour(NormaLookAndFeel::colour(laf.daw().ai_onFill));
    g.setFont(laf.makeFont(norma::core::text::heading));
    text_fit::drawSingleLine(g, "This is the song before the change. Click anywhere to bring the change back.",
                             band.reduced(static_cast<int>(norma::core::space::s20), 0),
                             juce::Justification::centred, true);
}

void HearBeforeVeil::leave()
{
    if (onLeave)
        onLeave();
}

void HearBeforeVeil::mouseUp(const juce::MouseEvent&)
{
    leave();
}

bool HearBeforeVeil::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey && key != juce::KeyPress::returnKey)
        return false;

    leave();
    return true;
}

} // namespace kantus
