#include "ui/TunerWindow.h"

#include "dsp/UtilityTunerProcessor.h"
#include "ui/NormaLookAndFeel.h"

#include <cmath>

namespace kantus {

TunerComponent::TunerComponent(UtilityTunerPlugin& tunerIn, NormaLookAndFeel& lookAndFeel)
    : tuner(tunerIn),
      laf(lookAndFeel)
{
    setSize(juce::roundToInt(norma::core::space::s48 * 8.5f),
            juce::roundToInt(norma::core::space::s48 * 7.0f));

    referenceSlider.setRange(415.0, 466.0, 0.5);
    referenceSlider.setValue(referenceHz, juce::dontSendNotification);
    referenceSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    referenceSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 20);
    referenceSlider.setTextValueSuffix(" Hz");
    referenceSlider.setTooltip("Reference pitch for A4");
    referenceSlider.onValueChange = [this] { referenceHz = referenceSlider.getValue(); repaint(); };
    addAndMakeVisible(referenceSlider);

    startTimerHz(15);
}

TunerComponent::~TunerComponent()
{
    stopTimer();
}

void TunerComponent::setReferenceHz(double hz)
{
    referenceHz = juce::jlimit(415.0, 466.0, hz);
    referenceSlider.setValue(referenceHz, juce::dontSendNotification);
}

void TunerComponent::timerCallback()
{
    const auto reading = tuner.getTunerReading();
    readingValid = reading.valid;
    frequencyHz = reading.freqHz;
    midiNote = reading.midiNote;
    centsOffset = reading.centsOffset;
    repaint();
}

juce::String TunerComponent::noteNameForReading(int note, float cents) const
{
    auto name = UtilityTunerPlugin::midiNoteToName(note);
    if (std::abs(cents) < 1.0f)
        name << " in tune";
    else if (cents > 0.0f)
        name << " +" << juce::String(cents, 1) << " cents";
    else
        name << " " << juce::String(cents, 1) << " cents";
    return name;
}

void TunerComponent::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s16));
    auto header = area.removeFromTop(juce::roundToInt(norma::core::space::s24));
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::heading));
    g.drawText("Tuner", header, juce::Justification::centredLeft);

    auto display = area.removeFromTop(juce::roundToInt(norma::core::space::s48 * 3.2f));
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(display.toFloat(), norma::core::radius::sm);

    // Cents scale from -50 to +50 with a needle.
    auto dial = display.reduced(juce::roundToInt(norma::core::space::s12));
    const auto dialF = dial.toFloat();
    const float centreX = dialF.getCentreX();
    const float centreY = dialF.getBottom() - norma::core::space::s8;
    const float radius = juce::jmin(dialF.getWidth() * 0.42f, dialF.getHeight() * 0.78f);

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    for (int i = -5; i <= 5; ++i) {
        const float angle = juce::MathConstants<float>::halfPi
                            * 0.55f * static_cast<float>(i) / 5.0f;
        const float x = centreX + std::sin(angle) * radius;
        const float y = centreY - std::cos(angle) * radius;
        g.fillRect(x - norma::core::border::width * 0.5f, y,
                   norma::core::border::width, norma::core::space::s6);
    }

    const float cents = readingValid
                            ? juce::jlimit(-50.0f, 50.0f,
                                           static_cast<float>(1200.0
                                                              * std::log2(frequencyHz
                                                                          / (referenceHz
                                                                             * std::pow(2.0, (midiNote - 69) / 12.0)))))
                            : 0.0f;
    const float angle = juce::MathConstants<float>::halfPi * 0.55f * cents / 50.0f;
    const float needleX = centreX + std::sin(angle) * radius;
    const float needleY = centreY - std::cos(angle) * radius;
    g.setColour(NormaLookAndFeel::colour(readingValid
                                             ? (std::abs(cents) < 5.0f ? d.meterSafe
                                                                       : (std::abs(cents) < 20.0f
                                                                              ? d.meterWarn
                                                                              : d.meterClip))
                                             : t.text_disabled));
    g.drawLine(centreX, centreY, needleX, needleY, norma::core::focus::width);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::display));
    g.drawFittedText(readingValid ? UtilityTunerPlugin::midiNoteToName(midiNote) : "--",
                     display.reduced(juce::roundToInt(norma::core::space::s12)),
                     juce::Justification::centredTop,
                     1);

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::body));
    g.drawFittedText(readingValid ? noteNameForReading(midiNote, cents) : "Listening...",
                     display.reduced(juce::roundToInt(norma::core::space::s12))
                         .withTrimmedTop(juce::roundToInt(norma::core::space::s48)),
                     juce::Justification::centredBottom,
                     1);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.drawFittedText(readingValid ? juce::String(frequencyHz, 2) + " Hz" : "No pitch",
                     display.reduced(juce::roundToInt(norma::core::space::s12)),
                     juce::Justification::bottomRight,
                     1);
}

void TunerComponent::resized()
{
    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s16));
    area.removeFromTop(juce::roundToInt(norma::core::space::s24 + norma::core::space::s48 * 3.2f
                                        + norma::core::space::s8));
    referenceSlider.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s24)));
}

} // namespace kantus
