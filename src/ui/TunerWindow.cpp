#include "ui/TunerWindow.h"

#include "dsp/UtilityTunerProcessor.h"
#include "engine/AudioSession.h"
#include "ui/NormaLookAndFeel.h"

#include <cmath>

namespace kantus {

namespace {

// Within this many cents of the reference note the tuner reads "in tune" and
// draws the needle green. One constant keeps the text and the colour in step.
constexpr float kInTuneCents = 2.0f;

// While the reading moves the poll runs at 15 Hz; after a second without a change it drops
// to 4 Hz, so an idle window wakes the message thread far less often (P4 finding U3-09).
constexpr int kActiveTimerIntervalMs = 66;
constexpr int kIdleTimerIntervalMs = 250;
constexpr int kIdleTicksBeforeSlow = 15;
constexpr float kFrequencyEpsilonHz = 0.005f;

} // namespace

TunerComponent::PaintCounters& TunerComponent::paintCountersForTest() noexcept
{
    static PaintCounters counters;
    return counters;
}

TunerComponent::TunerComponent(AudioSession& sessionToUse, NormaLookAndFeel& lookAndFeel,
                               std::function<ProjectController::TrackInput()> chooser)
    : session(sessionToUse),
      laf(lookAndFeel),
      chooseInput(std::move(chooser))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 8.0f),
            juce::roundToInt(norma::core::space::s48 * 5.0f));

    referenceSlider.setRange(415.0, 466.0, 0.5);
    referenceSlider.setValue(referenceHz, juce::dontSendNotification);
    referenceSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    referenceSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false,
                                    juce::roundToInt(norma::core::space::s48 * 1.33f),
                                    juce::roundToInt(norma::core::space::s20));
    referenceSlider.setTextValueSuffix(" Hz");
    referenceSlider.setTitle("A4 is");
    referenceSlider.setTooltip("The pitch of A4. Most music uses 440 Hz.");
    referenceSlider.onValueChange = [this] {
        referenceHz = referenceSlider.getValue();
        updateNoteFromFrequency();
        repaint();
    };
    addAndMakeVisible(referenceSlider);

    followInput();
    startTimer(kActiveTimerIntervalMs);
}

TunerComponent::~TunerComponent()
{
    stopTimer();
    session.setTunerInput(-1, false);
}

void TunerComponent::followInput()
{
    const auto wanted = chooseInput != nullptr ? chooseInput() : ProjectController::TrackInput { 0, false };

    if (wanted.channel == input.channel && wanted.stereo == input.stereo)
        return;

    input = wanted;
    session.setTunerInput(input.channel, input.stereo);
    requestRepaint();
}

void TunerComponent::setReferenceHz(double hz)
{
    referenceHz = juce::jlimit(415.0, 466.0, hz);
    referenceSlider.setValue(referenceHz, juce::dontSendNotification);
    updateNoteFromFrequency();
}

void TunerComponent::setTunerReadingForTest(bool valid, float freqHz)
{
    simulatedReadingActive = true;
    simulatedReadingValid = valid;
    simulatedFrequencyHz = freqHz;
}

void TunerComponent::requestRepaint()
{
    ++paintCountersForTest().repaintRequests;
    repaint();
}

void TunerComponent::timerCallback()
{
    ++paintCountersForTest().timerTicks;

    followInput();

    const auto reading = simulatedReadingActive
                             ? PitchTracker::Reading { simulatedReadingValid, simulatedFrequencyHz, 69, 0.0f }
                             : session.readTuner();

    // The dial and readout only change with a new validity or a frequency that moves the
    // displayed 0.01 Hz text (P4 finding U3-09).
    const bool validChanged = (reading.valid != readingValid);
    const bool frequencyChanged = reading.valid && readingValid
                                  && std::abs(reading.freqHz - frequencyHz) > kFrequencyEpsilonHz;

    if (validChanged || frequencyChanged)
    {
        readingValid = reading.valid;
        frequencyHz = reading.valid ? reading.freqHz : 0.0f;
        updateNoteFromFrequency();
        requestRepaint();
        idleTicks = 0;

        if (getTimerInterval() != kActiveTimerIntervalMs)
            startTimer(kActiveTimerIntervalMs);
        return;
    }

    if (getTimerInterval() != kIdleTimerIntervalMs && ++idleTicks >= kIdleTicksBeforeSlow)
    {
        idleTicks = 0;
        startTimer(kIdleTimerIntervalMs);
    }
}

void TunerComponent::updateNoteFromFrequency()
{
    // The reading's own note is fixed to A4 = 440 Hz, so the note and cents are
    // derived here from the detected frequency and the chosen A4 reference.
    if (! readingValid || frequencyHz <= 0.0f || referenceHz <= 0.0)
    {
        midiNote = 69;
        centsOffset = 0.0f;
        return;
    }

    const double midiFloat = 69.0 + 12.0 * std::log2(static_cast<double>(frequencyHz) / referenceHz);
    midiNote = juce::jlimit(0, 127, static_cast<int>(std::lround(midiFloat)));
    centsOffset = static_cast<float>(juce::jlimit(-50.0, 50.0, (midiFloat - midiNote) * 100.0));
}

juce::String TunerComponent::noteNameForReading(int note, float cents) const
{
    auto name = UtilityTunerPlugin::midiNoteToName(note);
    if (std::abs(cents) < kInTuneCents)
        name << " in tune";
    else if (cents > 0.0f)
        name << " +" << juce::String(cents, 1) << " cents";
    else
        name << " " << juce::String(cents, 1) << " cents";
    return name;
}

void TunerComponent::paint(juce::Graphics& g)
{
    ++paintCountersForTest().paints;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s16));
    auto header = area.removeFromTop(juce::roundToInt(norma::core::space::s24));
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::body));
    g.drawText("Listening to " + ProjectController::describeTrackInput(input) + ".", header,
               juce::Justification::centredLeft);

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

    const float cents = readingValid ? centsOffset : 0.0f;
    const float angle = juce::MathConstants<float>::halfPi * 0.55f * cents / 50.0f;
    const float needleX = centreX + std::sin(angle) * radius;
    const float needleY = centreY - std::cos(angle) * radius;
    g.setColour(NormaLookAndFeel::colour(readingValid
                                             ? (std::abs(cents) < kInTuneCents ? laf.theme().status_done
                                                                       : (std::abs(cents) < 20.0f
                                                                              ? d.meterWarn
                                                                              : d.meterClip))
                                             : t.text_disabled));
    if (readingValid)
        g.drawLine(centreX, centreY, needleX, needleY, norma::core::focus::width);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::display));
    g.drawFittedText(readingValid ? UtilityTunerPlugin::midiNoteToName(midiNote) : juce::String(),
                     display.reduced(juce::roundToInt(norma::core::space::s12)),
                     juce::Justification::centredTop,
                     1);

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::body));
    g.drawFittedText(readingValid ? noteNameForReading(midiNote, cents) : juce::String("Play or sing a note."),
                     display.reduced(juce::roundToInt(norma::core::space::s12))
                         .withTrimmedTop(juce::roundToInt(norma::core::space::s48)),
                     juce::Justification::centredBottom,
                     1);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(readingValid ? juce::String(frequencyHz, 1) + " Hz" : juce::String(),
                     display.reduced(juce::roundToInt(norma::core::space::s12)),
                     juce::Justification::bottomRight,
                     1);

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.drawText("A4 is", referenceSlider.getBounds().withX(area.getX()).withRight(referenceSlider.getX()),
               juce::Justification::centredLeft);
}

void TunerComponent::resized()
{
    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s16));
    area.removeFromTop(juce::roundToInt(norma::core::space::s24 + norma::core::space::s48 * 3.2f
                                        + norma::core::space::s8));
    referenceSlider.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s24))
                                  .withTrimmedLeft(juce::roundToInt(norma::core::space::s48)));
}

void TunerComponent::visibilityChanged()
{
    // A hidden tuner has no pixels to update; poll again when it is shown (P4 finding U3-09).
    if (isVisible()) {
        if (!isTimerRunning())
            startTimer(kActiveTimerIntervalMs);
    } else {
        stopTimer();
    }
}

} // namespace kantus
