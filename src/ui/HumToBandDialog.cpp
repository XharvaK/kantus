#include "ui/HumToBandDialog.h"

#include "dsp/SketchPreviewRender.h"
#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/EditWorker.h"
#include "engine/MessageStallWatch.h"
#include "engine/SketchPreviewPlayer.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <thread>

namespace kantus {

namespace {

const char* const sketchSectionNames[] = { "Intro", "Verse", "Pre-Chorus", "Chorus", "Bridge", "Outro" };
constexpr float kSectionChipAlpha = 0.85f;
constexpr float kChosenChipAlpha = 0.45f;
constexpr float kWaveformAlpha = 0.45f;
constexpr float kPreviewHeight = norma::core::space::s48 * 4.0f;
constexpr int kLongestFeel = 120;

/** What a feel chip says, and the words it puts in the field. */
struct FeelIdea {
    const char* label;
    const char* words;
};
constexpr std::array<FeelIdea, 6> kFeelIdeas { {
    { "Warm pop", "warm pop" },
    { "Lo-fi", "lo-fi, chill" },
    { "Funk", "funk groove" },
    { "Acoustic", "acoustic, indie" },
    { "Jazz", "jazz" },
    { "Cinematic", "cinematic" },
} };

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

juce::String midiNoteName(int pitch)
{
    static const char* names[12] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const int p = juce::jlimit(0, 127, pitch);
    const int octave = (p / 12) - 2; // C3 = MIDI 60
    return juce::String(names[p % 12]) + juce::String(octave);
}

void setUpNoteSlider(juce::Slider& slider, const juce::String& tooltip)
{
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange(0.0, 100.0, 1.0);
    slider.setValue(50.0, juce::dontSendNotification);
    slider.setDoubleClickReturnValue(true, 50.0);
    slider.setTooltip(tooltip);
}

/** 96, or 96.3 when it isn't a whole number. */
juce::String tempoText(double bpm)
{
    return std::abs(bpm - std::round(bpm)) < 0.05 ? juce::String(juce::roundToInt(bpm)) : juce::String(bpm, 1);
}

/** How long one bar of the detected grid is, in seconds. */
double barSeconds(const AudioToMidiResult& res)
{
    const double bpm = res.beatGrid.bpm > 20.0 && std::isfinite(res.beatGrid.bpm) ? res.beatGrid.bpm : 120.0;
    return std::max(1.0e-6, static_cast<double>(std::max(1, res.beatGrid.numerator)) * 60.0 / bpm);
}

} // namespace

/** A round choice, in Magenta's colour when it is on. One with a tick is a player that joins;
    one without puts words in the field. */
class HumToBandDialog::ChoiceChip final : public juce::Button {
public:
    ChoiceChip(const juce::String& text, bool showsTick, NormaLookAndFeel& lookAndFeel)
        : juce::Button(text), laf(lookAndFeel), ticks(showsTick)
    {
        setButtonText(text);
        setClickingTogglesState(showsTick);
        setWantsKeyboardFocus(true);
    }

    int wantedWidth() const
    {
        const float side = ticks ? norma::core::space::s20 : norma::core::space::s12;
        return static_cast<int>(std::ceil(textWidth() + side * 2.0f))
               + (ticks ? px(norma::core::size::iconSm + norma::core::space::s6) : 0);
    }

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& theme = laf.theme();
        const bool on = getToggleState();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float radius = bounds.getHeight() * 0.5f;

        g.setColour(NormaLookAndFeel::colour(theme.surface_raised));
        g.fillRoundedRectangle(bounds, radius);
        if (on) {
            g.setColour(NormaLookAndFeel::colour(laf.daw().ai_fill).withAlpha(kChosenChipAlpha));
            g.fillRoundedRectangle(bounds, radius);
        }
        if (isEnabled() && (highlighted || down)) {
            g.setColour(NormaLookAndFeel::colour(down ? theme.state_selected : theme.state_hover));
            g.fillRoundedRectangle(bounds, radius);
        }

        const bool focused = hasKeyboardFocus(true);
        g.setColour(NormaLookAndFeel::colour(focused ? theme.line_ring
                                                     : (on ? laf.daw().track_player : theme.line_divider)));
        g.drawRoundedRectangle(bounds, radius, focused ? norma::core::focus::width : norma::core::border::width);

        // The room for the tick is always there, so a chip keeps its size when it is chosen.
        const float tickRoom = ticks && on ? norma::core::size::iconSm + norma::core::space::s6 : 0.0f;
        const float width = textWidth() + tickRoom;
        auto content = bounds.withSizeKeepingCentre(width, bounds.getHeight());
        g.setColour(NormaLookAndFeel::colour(isEnabled() ? theme.text_primary : theme.text_disabled));
        if (tickRoom > 0.0f) {
            const auto box = content.removeFromLeft(norma::core::size::iconSm)
                                 .withSizeKeepingCentre(norma::core::space::s8, norma::core::space::s6);
            content.removeFromLeft(norma::core::space::s6);
            juce::Path tick;
            tick.startNewSubPath(box.getX(), box.getCentreY());
            tick.lineTo(box.getX() + box.getWidth() * 0.38f, box.getBottom());
            tick.lineTo(box.getRight(), box.getY());
            g.strokePath(tick, juce::PathStrokeType(norma::core::focus::width * 0.75f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
        }
        g.setFont(font());
        g.drawText(getButtonText(), content.expanded(norma::core::space::s2, 0.0f), juce::Justification::centred, false);
    }

private:
    juce::Font font() const { return laf.makeFont(ticks ? norma::core::text::body : norma::core::text::label); }
    float textWidth() const { return juce::GlyphArrangement::getStringWidth(font(), getButtonText()); }

    NormaLookAndFeel& laf;
    bool ticks;
};

/** Words with a small arrow that opens the settings behind them. */
class HumToBandDialog::FineTuneButton final : public juce::Button {
public:
    explicit FineTuneButton(NormaLookAndFeel& lookAndFeel)
        : juce::Button("Fine-tune the notes and timing"), laf(lookAndFeel)
    {
        setButtonText(getName());
        setClickingTogglesState(true);
        setWantsKeyboardFocus(true);
    }

    int wantedWidth() const
    {
        return static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(
                   laf.makeFont(norma::core::text::label), getButtonText())))
               + px(norma::core::space::s8 * 2.0f + norma::core::space::s6 + norma::core::size::iconSm);
    }

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& theme = laf.theme();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        if (highlighted || down) {
            g.setColour(NormaLookAndFeel::colour(down ? theme.state_selected : theme.state_hover));
            g.fillRoundedRectangle(bounds, norma::core::radius::sm);
        }
        if (hasKeyboardFocus(true)) {
            g.setColour(NormaLookAndFeel::colour(theme.line_ring));
            g.drawRoundedRectangle(bounds, norma::core::radius::sm, norma::core::focus::width);
        }

        auto content = bounds.reduced(norma::core::space::s8, 0.0f);
        const auto arrow = content.removeFromRight(norma::core::size::iconSm)
                               .withSizeKeepingCentre(norma::core::space::s8, norma::core::space::s4);
        g.setColour(NormaLookAndFeel::colour(highlighted || getToggleState() ? theme.text_primary : theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(getButtonText(), content, juce::Justification::centredLeft, false);

        const bool open = getToggleState();
        juce::Path chevron;
        chevron.startNewSubPath(arrow.getX(), open ? arrow.getBottom() : arrow.getY());
        chevron.lineTo(arrow.getCentreX(), open ? arrow.getY() : arrow.getBottom());
        chevron.lineTo(arrow.getRight(), open ? arrow.getBottom() : arrow.getY());
        g.strokePath(chevron, juce::PathStrokeType(norma::core::focus::width * 0.75f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

private:
    NormaLookAndFeel& laf;
};

HumToBandDialog::HumToBandDialog(AudioSession& sessionToUse,
                                 te::EditItemID targetClipId,
                                 AudioToMidiMode initialMode,
                                 NormaLookAndFeel& lookAndFeel,
                                 std::function<void()> onChangedCallback,
                                 bool sketchModeIn,
                                 bool runAnalysisOnOpen)
    : session(sessionToUse),
      clipId(targetClipId),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback)),
      sketchMode(sketchModeIn),
      midiOnly(! sketchModeIn),
      previewButton("Listen", KantusIcon::play, lookAndFeel)
{
    const auto caption = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        label.setBorderSize({});
        addAndMakeVisible(label);
    };

    // What Kantus heard.
    caption(tempoCaption, "Tempo");
    caption(keyCaption, "Key");
    caption(lengthCaption, "Length");
    caption(notesCaption, "Notes");
    for (auto* value : { &tempoValue, &keyValue, &lengthValue, &notesValue }) {
        value->setFont(laf.makeFont(norma::core::text::title));
        value->setBorderSize({});
        value->setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(value);
    }

    halfTempoButton.setTooltip("Your hum was half as fast.");
    doubleTempoButton.setTooltip("Your hum was twice as fast.");
    earlierButton.setTooltip("The song starts one beat earlier.");
    laterButton.setTooltip("The song starts one beat later.");
    halfTempoButton.onClick = [this] { applyTempoFactor(0.5); };
    doubleTempoButton.onClick = [this] { applyTempoFactor(2.0); };
    earlierButton.onClick = [this] { applyDownbeatShift(-1); };
    laterButton.onClick = [this] { applyDownbeatShift(1); };
    for (auto* button : { &halfTempoButton, &doubleTempoButton }) {
        button->setEnabled(false);
        addAndMakeVisible(button);
    }

    previewButton.setLabelText("Listen");
    previewButton.setTooltip("Plays your hum with the chords and beats Kantus heard. Key: Space");
    previewButton.setWantsKeyboardFocus(true);
    previewButton.onClick = [this] { togglePreview(); };
    addAndMakeVisible(previewButton);

    humAgainButton.setTooltip("Records a new hum in place of this one.");
    humAgainButton.onClick = [this] {
        stopPreview();
        if (onHumAgain)
            onHumAgain();
    };
    addAndMakeVisible(humAgainButton);

    kindLabel.setFont(laf.makeFont(norma::core::text::body));
    kindLabel.setBorderSize({});
    addChildComponent(kindLabel);
    kindButton.onClick = [this] {
        modeBox.setSelectedId(modeToComboId(isBeat() ? AudioToMidiMode::melodyMonophonic
                                                     : AudioToMidiMode::drumsPercussion),
                              juce::sendNotificationSync);
    };
    addChildComponent(kindButton);

    // Who plays with you?
    bandHeaderLabel.setText("Who plays with you?", juce::dontSendNotification);
    feelLabel.setText("What should it feel like?", juce::dontSendNotification);
    for (auto* header : { &bandHeaderLabel, &feelLabel }) {
        header->setFont(laf.makeFont(norma::core::text::strong));
        header->setBorderSize({});
        addAndMakeVisible(header);
    }

    drumsChip = std::make_unique<ChoiceChip>("Drums", true, laf);
    bassChip = std::make_unique<ChoiceChip>("Bass", true, laf);
    keysChip = std::make_unique<ChoiceChip>("Keys", true, laf);
    guitarChip = std::make_unique<ChoiceChip>("Guitar", true, laf);
    drumsChip->setToggleState(true, juce::dontSendNotification);
    bassChip->setToggleState(true, juce::dontSendNotification);
    for (auto* chip : bandChips()) {
        chip->setTooltip("Magenta plays " + chip->getButtonText().toLowerCase() + " with you.");
        chip->onClick = [this] { updateBandNote(); };
        addAndMakeVisible(chip);
    }

    bandNoteLabel.setFont(laf.makeFont(norma::core::text::label));
    bandNoteLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(bandNoteLabel);

    // What should it feel like?
    feelEditor.setFont(laf.makeFont(norma::core::text::body));
    NormaLookAndFeel::makeField(feelEditor);
    feelEditor.setTitle("What should it feel like?");
    feelEditor.setInputRestrictions(kLongestFeel);
    feelEditor.onTextChange = [this] { updateFeelChips(); };
    feelEditor.onReturnKey = [this] { buildBandButton.grabKeyboardFocus(); };
    addAndMakeVisible(feelEditor);

    for (std::size_t i = 0; i < kFeelIdeas.size(); ++i) {
        auto* chip = feelChips.add(new ChoiceChip(kFeelIdeas[i].label, false, laf));
        chip->setTooltip(juce::String("Writes \"") + kFeelIdeas[i].words + "\" above. Click again to clear it.");
        chip->onClick = [this, i] {
            const juce::String words(kFeelIdeas[i].words);
            feelEditor.setText(feelEditor.getText().trim() == words ? juce::String() : words, true);
            updateFeelChips();
        };
        addAndMakeVisible(chip);
    }

    // Fine-tune.
    modeLabel.setText("This recording is", juce::dontSendNotification);
    modeLabel.setFont(laf.makeFont(norma::core::text::label));
    modeLabel.setBorderSize({});
    addAndMakeVisible(modeLabel);

    // The user says what the audio is; the analysis never re-routes a voice to drums.
    for (const auto mode : { AudioToMidiMode::melodyMonophonic, AudioToMidiMode::bassMonophonic,
                             AudioToMidiMode::polyphonic, AudioToMidiMode::drumsPercussion })
        modeBox.addItem(AudioToMidiEngine::modeLabel(mode), modeToComboId(mode));
    modeBox.setSelectedId(modeToComboId(initialMode), juce::dontSendNotification);
    modeBox.onChange = [this] {
        kindChosen = true;
        tookAsBeat = false;
        chordsEditedByUser = false;
        updateNoteControls();
        kindChanged();
        startAnalysis();
    };
    addAndMakeVisible(modeBox);

    reanalyzeButton.setTooltip("Kantus finds the notes, the beat and the chords once more.");
    reanalyzeButton.onClick = [this] {
        chordsEditedByUser = false;
        startAnalysis();
    };
    addAndMakeVisible(reanalyzeButton);

    for (auto* button : { &earlierButton, &laterButton }) {
        button->setEnabled(false);
        addAndMakeVisible(button);
    }

    sensitivityLabel.setText("Catch quiet notes", juce::dontSendNotification);
    splitLabel.setText("Split slides into notes", juce::dontSendNotification);
    quantizeLabel.setText("Move to the grid", juce::dontSendNotification);
    for (auto* label : { &sensitivityLabel, &splitLabel, &quantizeLabel }) {
        label->setFont(laf.makeFont(norma::core::text::label));
        label->setBorderSize({});
        addAndMakeVisible(label);
    }

    setUpNoteSlider(sensitivitySlider, "Higher: quiet sounds become notes too.");
    setUpNoteSlider(splitSlider, "Higher: a slide becomes several notes. "
                                 "Lower: a slide stays one note.");
    sensitivitySlider.onValueChange = [this] { requestResegment(); };
    splitSlider.onValueChange = [this] { requestResegment(); };
    addAndMakeVisible(sensitivitySlider);
    addAndMakeVisible(splitSlider);

    // Quantize applies to the project grid at apply time; the preview keeps the sung timing.
    quantizeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    quantizeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false,
                                   px(norma::core::space::s48 * 1.1f),
                                   px(norma::core::size::controlSm));
    quantizeSlider.setRange(0.0, 100.0, 5.0);
    quantizeSlider.setValue(0.0, juce::dontSendNotification);
    quantizeSlider.setTextValueSuffix(" %");
    quantizeSlider.setTooltip("Moves the notes onto the grid. At 0 % your own timing stays.");
    addAndMakeVisible(quantizeSlider);

    chordsLabel.setText("Chords", juce::dontSendNotification);
    chordsLabel.setFont(laf.makeFont(norma::core::text::label));
    chordsLabel.setBorderSize({});
    addAndMakeVisible(chordsLabel);

    chordsEditor.setFont(laf.makeFont(norma::core::text::body));
    NormaLookAndFeel::makeField(chordsEditor);
    chordsEditor.setTitle("Chords");
    chordsEditor.setTooltip("One chord for each bar. Change what Kantus heard, or write your own.");
    chordsEditor.onTextChange = [this] {
        if (! settingChordsText)
            chordsEditedByUser = true;
    };
    addAndMakeVisible(chordsEditor);

    // The take keeps its timing on the project's tempo unless the user asks to adapt the tempo.
    // A sketch dropped on a blank project wants its own tempo.
    const bool blankSketch = sketchMode && SongSketch::isBlankForSketch(session.getEdit(), clipId);
    applyTempoToggle.setToggleState(blankSketch, juce::dontSendNotification);
    applyTempoToggle.setTooltip("The song takes the tempo of your hum.");
    rubatoToggle.setToggleState(false, juce::dontSendNotification);
    rubatoToggle.setTooltip("The song slows down and speeds up with you.");
    applyChordsToggle.setToggleState(true, juce::dontSendNotification);
    applyChordsToggle.setTooltip("Writes the chords above into the song.");
    pitchBendsToggle.setToggleState(true, juce::dontSendNotification);
    pitchBendsToggle.setTooltip("The notes bend as your voice did.");

    for (auto* toggle : { &applyTempoToggle, &rubatoToggle, &applyChordsToggle, &pitchBendsToggle }) {
        toggle->onClick = [this] {
            if (! applyTempoToggle.getToggleState())
                rubatoToggle.setToggleState(false, juce::dontSendNotification);
            rubatoToggle.setEnabled(applyTempoToggle.getToggleState());
            if (resultReady.load(std::memory_order_acquire))
                showResult(getResult()); // the tempo hint depends on Use This Tempo
        };
        addAndMakeVisible(toggle);
    }
    rubatoToggle.setEnabled(applyTempoToggle.getToggleState());

    writeSectionsToggle.setToggleState(true, juce::dontSendNotification);
    writeSectionsToggle.setTooltip("Writes the sections above into the song. Click one to rename it.");
    if (! ArrangementController::getSections(session.getEdit()).empty()) {
        writeSectionsToggle.setToggleState(false, juce::dontSendNotification);
        writeSectionsToggle.setEnabled(false);
        writeSectionsToggle.setTooltip("This song already has sections.");
    }
    addAndMakeVisible(writeSectionsToggle);

    muteMelodyToggle.setToggleState(sketchMode, juce::dontSendNotification);
    muteMelodyToggle.setTooltip("You hear your own voice. The notes stay silent on their track.");
    muteMelodyToggle.onClick = [this] { updateBandNote(); };
    addAndMakeVisible(muteMelodyToggle);

    combinedBandToggle.setToggleState(false, juce::dontSendNotification);
    combinedBandToggle.setTooltip("One player for both, so another can play live beside it.");
    combinedBandToggle.onClick = [this] { updateBandNote(); };
    addAndMakeVisible(combinedBandToggle);

    statusLabel.setFont(laf.makeFont(norma::core::text::label));
    statusLabel.setJustificationType(juce::Justification::topLeft);
    statusLabel.setMinimumHorizontalScale(1.0f);
    statusLabel.setBorderSize({});
    addAndMakeVisible(statusLabel);

    fineTuneButton = std::make_unique<FineTuneButton>(laf);
    fineTuneButton->setTooltip("Notes, beat 1, chords, tempo and sections.");
    fineTuneButton->onClick = [this] { setFineTuneOpen(fineTuneButton->getToggleState()); };
    addAndMakeVisible(*fineTuneButton);

    applyMidiButton.setButtonText(midiOnly ? "Make the notes" : "Only the notes");
    applyMidiButton.setTooltip(midiOnly ? "Writes the notes on a new track."
                                        : "Writes your melody as notes, without players.");
    buildBandButton.setTooltip("Magenta plays along, and the song starts.");
    applyMidiButton.onClick = [this] { applyMidiOnly(); };
    buildBandButton.onClick = [this] { applyBackingBand(); };
    applyMidiButton.setEnabled(false);
    buildBandButton.setEnabled(false);
    addAndMakeVisible(applyMidiButton);
    addAndMakeVisible(buildBandButton);

    updateBandNote();
    updateNoteControls();
    applyThemeColours();
    refreshSketchControls(getResult());
    showHeard({});
    setFineTuneOpen(midiOnly); // Audio to MIDI alone is all fine-tuning, so there it stays open
    startTimerHz(30);
    if (runAnalysisOnOpen)
        startAnalysis();
}

HumToBandDialog::~HumToBandDialog()
{
    stopTimer();
    aliveToken->store(false, std::memory_order_release);
    previewGeneration->fetch_add(1u, std::memory_order_acq_rel);
    previewInFlight.store(false, std::memory_order_release);
    session.getSketchPreviewPlayer().stop();
    stopWorker();
    extractor.reset(); // the project may be replaced as soon as this window is gone
}

void HumToBandDialog::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void HumToBandDialog::applyThemeColours()
{
    const auto& theme = laf.theme();
    const auto text = [](juce::Label& label, std::uint32_t token) {
        label.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(token));
    };

    for (auto* label : { &tempoCaption, &keyCaption, &lengthCaption, &notesCaption, &modeLabel, &chordsLabel,
                         &sensitivityLabel, &splitLabel, &quantizeLabel, &bandNoteLabel, &statusLabel })
        text(*label, theme.text_secondary);
    for (auto* label : { &tempoValue, &keyValue, &lengthValue, &notesValue, &bandHeaderLabel, &feelLabel, &kindLabel })
        text(*label, theme.text_primary);

    const auto hint = NormaLookAndFeel::colour(theme.text_tertiary);
    chordsEditor.setTextToShowWhenEmpty("C | Am | F | G", hint);
    feelEditor.setTextToShowWhenEmpty("slow and heavy, late at night", hint);

    // Magenta when it makes the players play, cyan when it only writes the user's own notes.
    laf.makeMain(midiOnly ? applyMidiButton : buildBandButton, ! midiOnly);
}

int HumToBandDialog::modeToComboId(AudioToMidiMode mode) noexcept
{
    switch (mode) {
        case AudioToMidiMode::bassMonophonic: return 2;
        case AudioToMidiMode::polyphonic: return 3;
        case AudioToMidiMode::drumsPercussion: return 4;
        case AudioToMidiMode::melodyMonophonic:
        case AudioToMidiMode::autoDetect: break;
    }
    return 1; // a hummed line is the default, also for callers that still pass Auto
}

AudioToMidiMode HumToBandDialog::selectedMode() const
{
    switch (modeBox.getSelectedId()) {
        case 2: return AudioToMidiMode::bassMonophonic;
        case 3: return AudioToMidiMode::polyphonic;
        case 4: return AudioToMidiMode::drumsPercussion;
        default: return AudioToMidiMode::melodyMonophonic;
    }
}

bool HumToBandDialog::isBeat() const
{
    return sketchMode && selectedMode() == AudioToMidiMode::drumsPercussion;
}

void HumToBandDialog::kindChanged()
{
    if (! sketchMode)
        return;

    const bool beat = isBeat();
    const juce::String what = beat ? "beat" : "hum";
    if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
        window->setName("Make a song from your " + what);

    halfTempoButton.setTooltip("Your " + what + " was half as fast.");
    doubleTempoButton.setTooltip("Your " + what + " was twice as fast.");
    applyTempoToggle.setTooltip("The song takes the tempo of your " + what + ".");
    previewButton.setTooltip(beat ? "Plays your beat with the count Kantus heard. Key: Space"
                                  : "Plays your hum with the chords and beats Kantus heard. Key: Space");
    humAgainButton.setButtonText(beat ? "Record again" : "Hum again");
    humAgainButton.setTooltip("Records a new " + what + " in place of this one.");
    keyCaption.setText(beat ? "Hits" : "Key", juce::dontSendNotification);
    keyValue.setText(juce::String::charToString(static_cast<juce::juce_wchar>(0x2013)), juce::dontSendNotification);
    muteMelodyToggle.setButtonText(beat ? "Keep my recording, silence the kit" : "Keep my hum, silence the notes");
    muteMelodyToggle.setTooltip(beat ? "You hear yourself. The drum kit stays silent on its track."
                                     : "You hear your own voice. The notes stay silent on their track.");
    drumsChip->setTooltip(beat ? "A Magenta drummer plays on top of your beat." : "Magenta plays drums with you.");

    // The beat is the drums, so it is heard as a kit and needs no second drummer.
    muteMelodyToggle.setToggleState(! beat, juce::dontSendNotification);
    drumsChip->setToggleState(! beat, juce::dontSendNotification);
    updateBandNote();
    resized();
}

void HumToBandDialog::updateKindRow()
{
    const bool beat = isBeat();
    const auto res = getResult();
    const bool soundsLikeBeat = res.ok && res.suggestion.mode == AudioToMidiMode::drumsPercussion;
    // It stays while Kantus listens again, so nothing jumps and a slip can be taken back.
    const bool shown = sketchMode && (beat || (analyzing.load(std::memory_order_acquire) ? kindLabel.isVisible()
                                                                                         : soundsLikeBeat));

    kindLabel.setText(beat ? (tookAsBeat ? "This is a beat, so a drum kit plays it." : "Kantus treats this as a beat.")
                           : "This sounds like a beat, not a tune.",
                      juce::dontSendNotification);
    kindButton.setButtonText(beat ? "It's a tune" : "It's a beat");
    kindButton.setTooltip(beat ? "Kantus finds the notes and the chords in it instead."
                               : "Kantus finds the kicks, snares and hats in it, and a drum kit plays them.");
    if (kindLabel.isVisible() != shown) {
        kindLabel.setVisible(shown);
        kindButton.setVisible(shown);
        resized();
    }
}

bool HumToBandDialog::pressKindButtonForTest()
{
    if (! kindButton.isVisible())
        return false;
    kindButton.onClick();
    return true;
}

void HumToBandDialog::updateNoteControls()
{
    // Sensitivity and Note Split drive the melody segmenter; Chords and Drums have their own detectors.
    const bool mono = AudioToMidiEngine::isMonophonicMode(selectedMode());
    for (juce::Component* c : { static_cast<juce::Component*>(&sensitivitySlider), static_cast<juce::Component*>(&splitSlider),
                                static_cast<juce::Component*>(&sensitivityLabel), static_cast<juce::Component*>(&splitLabel) })
        c->setEnabled(mono);

    const juce::String why = "This works for voice, hum and bass. Chords and drums find their notes another way.";
    sensitivitySlider.setTooltip(mono ? "Higher: quiet sounds become notes too." : why);
    splitSlider.setTooltip(mono ? "Higher: a slide becomes several notes. "
                                  "Lower: a slide stays one note."
                                : why);
}

AudioToMidiOptions HumToBandDialog::currentOptions() const
{
    AudioToMidiOptions opts;
    opts.mode = selectedMode();
    opts.preferOnnx = true;
    opts.preferDirectMl = true;
    opts.extractPitchBends = true; // cheap; the Pitch Bends toggle decides whether they are written
    opts.inferChords = true;
    opts.snapToBeatGrid = false;
    opts.quantizeStrength = 0.0;
    opts.sensitivity = sensitivitySlider.getValue() / 100.0;
    opts.noteSplit = splitSlider.getValue() / 100.0;
    return opts;
}

bool HumToBandDialog::drumsAndBassShareAPlayer() const
{
    return combinedBandToggle.getToggleState() && drumsChip->getToggleState() && bassChip->getToggleState();
}

void HumToBandDialog::updateBandNote()
{
    combinedBandToggle.setEnabled(drumsChip->getToggleState() && bassChip->getToggleState());

    int players = drumsAndBassShareAPlayer() ? -1 : 0;
    for (const auto* chip : bandChips())
        players += chip->getToggleState() ? 1 : 0;

    const bool rhythm = drumsChip->getToggleState() || bassChip->getToggleState();
    bandNoteLabel.setText(players > 2 && rhythm ? "Drums and bass write first, so the others hear them."
                          : isBeat() && ! muteMelodyToggle.getToggleState() ? "Your beat is played by a drum kit."
                                                                            : juce::String(),
                          juce::dontSendNotification);
}

AudioToMidiApplyOptions HumToBandDialog::buildApplyOptions(bool withBand, bool writeChords) const
{
    AudioToMidiApplyOptions applyOpts;
    applyOpts.writeMidi = true;
    applyOpts.writePitchBends = pitchBendsToggle.getToggleState();
    applyOpts.quantizeStrength = quantizeSlider.getValue() / 100.0;
    applyOpts.applyTempo = applyTempoToggle.getToggleState();
    applyOpts.rubatoTempoMap = rubatoToggle.getToggleState();
    applyOpts.applyChords = writeChords && applyChordsToggle.getToggleState();
    applyOpts.buildBackingBand = withBand;
    applyOpts.overrideChordProgression = chordsEditedByUser ? chordsEditor.getText().trim() : juce::String();
    applyOpts.asyncInstrumentLoad = true;
    applyOpts.undoLabel = withBand ? (isBeat() ? "Song from a Beat" : "Song from a Hum") : "Turn into Notes";

    if (withBand) {
        if (drumsAndBassShareAPlayer()) {
            applyOpts.bandInstruments.add("drums+bass");
        } else {
            if (drumsChip->getToggleState()) applyOpts.bandInstruments.add("drums");
            if (bassChip->getToggleState()) applyOpts.bandInstruments.add("bass");
        }
        if (keysChip->getToggleState()) applyOpts.bandInstruments.add("keys");
        if (guitarChip->getToggleState()) applyOpts.bandInstruments.add("guitar");
    }

    return applyOpts;
}

AudioToMidiApplyOptions HumToBandDialog::buildApplyOptionsForTests(bool withBand, bool writeChords) const
{
    return buildApplyOptions(withBand, writeChords);
}

void HumToBandDialog::setBandTogglesForTests(bool drumsOn, bool bassOn, bool combinedOn,
                                             bool keysOn, bool guitarOn)
{
    drumsChip->setToggleState(drumsOn, juce::dontSendNotification);
    bassChip->setToggleState(bassOn, juce::dontSendNotification);
    combinedBandToggle.setToggleState(combinedOn, juce::dontSendNotification);
    keysChip->setToggleState(keysOn, juce::dontSendNotification);
    guitarChip->setToggleState(guitarOn, juce::dontSendNotification);
    updateBandNote();
}

juce::String HumToBandDialog::getBandNoteTextForTests() const
{
    return bandNoteLabel.getText();
}

void HumToBandDialog::stopWorker()
{
    // U-03 / U1-07: cancel via shared token + generation bump without joining on the message thread.
    activeGeneration->fetch_add(1u, std::memory_order_acq_rel);
    resegmentGeneration->fetch_add(1u, std::memory_order_acq_rel);
    if (currentCancelFlag != nullptr)
        currentCancelFlag->store(true, std::memory_order_release);
    analyzing.store(false, std::memory_order_release);
    workerDonePendingUi.store(false, std::memory_order_release);
}

void HumToBandDialog::startAnalysis()
{
    stopWorker();
    extractor.reset();
    resegmentPending = false;

    auto* clip = te::findClipForID(session.getEdit(), clipId);
    auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip);
    if (waveClip == nullptr) {
        statusLabel.setText("The recording is gone.", juce::dontSendNotification);
        return;
    }

    const auto pos = waveClip->getPosition();
    const double lengthSec = pos.getLength().inSeconds();
    if (lengthSec <= 0.005) {
        statusLabel.setText("The recording is empty.", juce::dontSendNotification);
        return;
    }

    // A6-03: extract the clip audio on the worker. The render fallback for a missing
    // source file takes as long as the clip and must not block the message thread.
    auto* editToUse = &session.getEdit();
    const auto targetClipId = clipId;

    const auto opts = currentOptions();
    const std::uint64_t jobGen = activeGeneration->load(std::memory_order_acquire);
    auto alive = aliveToken;
    auto activeGenPtr = activeGeneration;
    auto cancelPtr = std::make_shared<std::atomic<bool>>(false);
    auto doneEvent = std::make_shared<juce::WaitableEvent>(true);
    currentCancelFlag = cancelPtr;
    currentJobDone = doneEvent;

    analyzing.store(true, std::memory_order_release);
    workerDonePendingUi.store(false, std::memory_order_release);
    resultReady.store(false, std::memory_order_release);
    applyMidiButton.setEnabled(false);
    buildBandButton.setEnabled(false);
    statusLabel.setText({}, juce::dontSendNotification);
    updateKindRow();
    repaint();

    juce::Component::SafePointer<HumToBandDialog> safeThis(this);
    auto analyzingFlag = std::make_shared<std::atomic<bool>>(true);
    extractor = std::make_unique<EditWorker>("Clip audio", [editToUse,
                 targetClipId,
                 opts,
                 alive,
                 activeGenPtr,
                 jobGen,
                 cancelPtr,
                 doneEvent,
                 safeThis] {
        juce::AudioBuffer<float> clipAudio;
        double clipSampleRate = 0.0;
        juce::String extractError;

        if (! cancelPtr->load(std::memory_order_acquire) && alive->load(std::memory_order_acquire)
            && activeGenPtr->load(std::memory_order_acquire) == jobGen) {
            if (safeThis != nullptr)
                safeThis->extractionOffMessageThread.store (
                    ! juce::MessageManager::existsAndIsCurrentThread(), std::memory_order_release);

            if (auto* clip = te::findClipForID(*editToUse, targetClipId)) {
                if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                    if (! AudioToMidiWorkflow::extractClipAudio(*editToUse, *waveClip,
                                                                clipAudio, clipSampleRate, extractError,
                                                                [] { return juce::Thread::currentThreadShouldExit(); }))
                        extractError = extractError.isNotEmpty() ? extractError
                                                                  : juce::String("The recording could not be read.");
                } else {
                    extractError = "The recording is gone.";
                }
            } else {
                extractError = "The recording is gone.";
            }
        }

        // Nothing below touches the Edit, so the long part runs on without being waited for.
        std::thread([opts, alive, activeGenPtr, jobGen, cancelPtr, doneEvent, safeThis,
                     clipAudio = std::move(clipAudio), clipSampleRate, extractError]() mutable {
            AudioToMidiResult res;
            if (! cancelPtr->load(std::memory_order_acquire) && alive->load(std::memory_order_acquire)
                && activeGenPtr->load(std::memory_order_acquire) == jobGen) {
                if (clipAudio.getNumSamples() > 0 && clipSampleRate > 0.0) {
                    res = AudioToMidiEngine::transcribeBuffer(clipAudio, clipSampleRate, opts, cancelPtr.get());
                } else {
                    res.ok = false;
                    res.error = extractError.isNotEmpty() ? extractError : juce::String("The recording could not be read.");
                }
            }

            if (! cancelPtr->load(std::memory_order_acquire) && alive->load(std::memory_order_acquire)
                && activeGenPtr->load(std::memory_order_acquire) == jobGen) {
                std::shared_ptr<const juce::AudioBuffer<float>> sharedAudio;
                if (clipSampleRate > 0.0 && clipAudio.getNumSamples() > 0)
                    sharedAudio = std::make_shared<const juce::AudioBuffer<float>>(std::move(clipAudio));
                const double audioRate = clipSampleRate;
                if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
                    juce::MessageManager::callAsync([safeThis, alive, activeGenPtr, jobGen,
                                                     doneEvent, res = std::move(res),
                                                     sharedAudio = std::move(sharedAudio), audioRate]() mutable {
                        const ScopedMessageTask task("analysis reply");
                        if (safeThis != nullptr && alive->load(std::memory_order_acquire)
                            && activeGenPtr->load(std::memory_order_acquire) == jobGen) {
                            {
                                std::lock_guard<std::mutex> lock(safeThis->workerMutex);
                                safeThis->latestResult = std::move(res);
                                if (sharedAudio != nullptr && audioRate > 0.0) {
                                    safeThis->previewAudio = sharedAudio;
                                    safeThis->previewAudioRate = audioRate;
                                }
                                ++safeThis->resultSerial;
                            }
                            safeThis->analyzing.store(false, std::memory_order_release);
                            safeThis->workerDonePendingUi.store(false, std::memory_order_release);
                            safeThis->onWorkerCompleted();
                        }
                        doneEvent->signal();
                    });
                    return;
                }
            }

            doneEvent->signal();
        }).detach();
    });
}

void HumToBandDialog::waitForAnalysis()
{
    auto doneEvent = currentJobDone;
    if (doneEvent != nullptr) {
        while (! doneEvent->wait(10)) {
            if (auto* mm = juce::MessageManager::getInstanceWithoutCreating(); mm != nullptr && mm->isThisTheMessageThread())
                mm->runDispatchLoopUntil(5);
        }
    }
    if (workerDonePendingUi.exchange(false, std::memory_order_acq_rel))
        onWorkerCompleted();
}

void HumToBandDialog::timerCallback()
{
    if (workerDonePendingUi.exchange(false, std::memory_order_acq_rel))
        onWorkerCompleted();

    if (resegmentPending && ! analyzing.load(std::memory_order_acquire)
        && (juce::Time::currentTimeMillis() - resegmentRequestMs >= 60)) {
        runResegment();
    }

    if (session.getSketchPreviewPlayer().isPlaying())
        repaint(previewBounds); // the line that shows where it plays
    else
        showListening(false);
}

void HumToBandDialog::requestResegment()
{
    resegmentPending = true;
    resegmentRequestMs = juce::Time::currentTimeMillis();
}

void HumToBandDialog::runResegment()
{
    if (analyzing.load(std::memory_order_acquire) || ! resultReady.load(std::memory_order_acquire))
        return; // the running analysis already reads the current slider values
    resegmentPending = false;

    AudioToMidiResult inputResult;
    {
        std::lock_guard<std::mutex> lock(workerMutex);
        if (! AudioToMidiEngine::isMonophonicMode(latestResult.resolvedMode))
            return;
        inputResult = latestResult;
    }

    const auto opts = currentOptions();
    const std::uint64_t resegGen = resegmentGeneration->fetch_add(1u, std::memory_order_acq_rel) + 1u;
    auto alive = aliveToken;
    auto resegGenPtr = resegmentGeneration;
    juce::Component::SafePointer<HumToBandDialog> safeThis(this);

    std::thread([this, alive, resegGenPtr, resegGen, safeThis, opts,
                 inputResult = std::move(inputResult)]() mutable {
        auto resegResult = AudioToMidiEngine::resegment(inputResult, opts);
        if (! alive->load(std::memory_order_acquire)
            || resegGenPtr->load(std::memory_order_acquire) != resegGen)
            return;

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([safeThis, alive, resegGenPtr, resegGen,
                                             resegResult = std::move(resegResult)]() mutable {
                const ScopedMessageTask task("analysis reply");
                if (safeThis == nullptr || ! alive->load(std::memory_order_acquire)
                    || resegGenPtr->load(std::memory_order_acquire) != resegGen)
                    return;

                AudioToMidiResult updated;
                {
                    std::lock_guard<std::mutex> lock(safeThis->workerMutex);
                    safeThis->latestResult = std::move(resegResult);
                    ++safeThis->resultSerial;
                    updated = safeThis->latestResult;
                    safeThis->sections = SongSketch::proposeSections(updated);
                }
                safeThis->showResult(updated);
                safeThis->repaint();
            });
        }
    }).detach();
}

void HumToBandDialog::onWorkerCompleted()
{
    AudioToMidiResult snapshot;
    {
        std::lock_guard<std::mutex> lock(workerMutex);
        snapshot = latestResult;
    }

    if (! snapshot.ok) {
        resultReady.store(false, std::memory_order_release);
        sections.clear();
        statusLabel.setText(snapshot.error, juce::dontSendNotification);
        showHeard(snapshot);
        repaint();
        return;
    }

    if (takeAsBeat(snapshot))
        return;

    resultReady.store(true, std::memory_order_release);
    sections = SongSketch::proposeSections(snapshot);
    showResult(snapshot);

    // A slider moved while the analysis ran: the worker read the old values.
    if (resegmentPending)
        runResegment();
}

bool HumToBandDialog::takeAsBeat(const AudioToMidiResult& res)
{
    if (! sketchMode || kindChosen || isBeat() || ! res.ok || ! res.suggestion.sure)
        return false;

    modeBox.setSelectedId(modeToComboId(AudioToMidiMode::drumsPercussion), juce::dontSendNotification);
    tookAsBeat = true;
    chordsEditedByUser = false;
    updateNoteControls();
    kindChanged();
    startAnalysis();
    return true;
}

void HumToBandDialog::showResult(const AudioToMidiResult& res)
{
    showHeard(res);
    updateKindRow();

    if (! chordsEditedByUser) {
        const juce::ScopedValueSetter<bool> programmatic(settingChordsText, true);
        chordsEditor.setText(AudioToMidiWorkflow::formatChordStrip(res), juce::dontSendNotification);
    }

    const bool hasNotes = ! res.notes.empty();
    applyMidiButton.setEnabled(hasNotes);
    buildBandButton.setEnabled(hasNotes || ! res.inferredChords.empty());

    juce::StringArray status;
    if (res.conditioning.channelUsed >= 0)
        status.add(juce::String("Kantus used the ") + (res.conditioning.channelUsed == 0 ? "left" : "right")
                   + " side. The other was much quieter.");
    // The row above says that it sounds like a beat, with the button that does something about it.
    if (res.diagnosis.isNotEmpty())
        status.add(kindLabel.isVisible() ? res.diagnosis.replace(res.suggestion.reason, {}).trim() : res.diagnosis);

    // The take keeps the project's tempo unless Adapt is on. Say so when the two clearly differ;
    // half or double the project tempo is the beat tracker's octave error, not a different tempo.
    if (hasNotes && res.beatGrid.ok && ! applyTempoToggle.getToggleState()) {
        if (auto* clip = te::findClipForID(session.getEdit(), clipId)) {
            auto& tempo = session.getEdit().tempoSequence;
            const double projectBpm = tempo.getTempoAt(tempo.toBeats(clip->getPosition().getStart())).getBpm();
            const double ratio = projectBpm > 0.0 ? res.beatGrid.bpm / projectBpm : 1.0;
            const bool sameTempo = std::abs(ratio - 1.0) < 0.04 || std::abs(ratio - 2.0) < 0.08 || std::abs(ratio - 0.5) < 0.02;
            if (! sameTempo)
                status.add(juce::String(isBeat() ? "You played at about " : "You hummed at about ") + juce::String(juce::roundToInt(res.beatGrid.bpm))
                           + " BPM and the song is at " + juce::String(juce::roundToInt(projectBpm))
                           + " BPM. If you had no click, turn on \"Use this tempo for the song\""
                           + (fineTuneOpen ? "." : " under Fine-tune."));
        }
    }
    statusLabel.setText(status.joinIntoString(" "), juce::dontSendNotification);
    refreshSketchControls(res);
    repaint();
}

AudioToMidiResult HumToBandDialog::getResult() const
{
    std::lock_guard<std::mutex> lock(workerMutex);
    return latestResult;
}

int HumToBandDialog::getPreviewPitchPointCountForTest() const noexcept
{
    return static_cast<int>(pitchPreviewCache.points.size());
}

void HumToBandDialog::setResultForTests(const AudioToMidiResult& result)
{
    stopWorker();
    {
        std::lock_guard<std::mutex> lock(workerMutex);
        latestResult = result;
        ++resultSerial;
    }
    resultReady.store(result.ok, std::memory_order_release);
    analyzing.store(false, std::memory_order_release);
    workerDonePendingUi.store(false, std::memory_order_release);
    sections = result.ok ? SongSketch::proposeSections(result) : std::vector<SketchSection> {};
    ensurePreviewAudio();
    showResult(result);
    repaint();
}

void HumToBandDialog::refreshSketchControls(const AudioToMidiResult& res)
{
    const bool canAdjust = res.ok && res.beatGrid.ok && res.resolvedMode != AudioToMidiMode::polyphonic;
    halfTempoButton.setEnabled(canAdjust);
    doubleTempoButton.setEnabled(canAdjust);
    earlierButton.setEnabled(canAdjust);
    laterButton.setEnabled(canAdjust);
}

void HumToBandDialog::replaceResultAndRefresh(const AudioToMidiResult& res)
{
    stopPreview();
    {
        std::lock_guard<std::mutex> lock(workerMutex);
        latestResult = res;
        ++resultSerial;
    }
    resultReady.store(res.ok, std::memory_order_release);
    sections = res.ok ? SongSketch::proposeSections(res) : std::vector<SketchSection> {};
    showResult(res);
    repaint();
}

void HumToBandDialog::applyTempoFactor(double factor)
{
    const auto current = getResult();
    replaceResultAndRefresh(SongSketch::withTempoFactor(current, factor, currentOptions()));
}

void HumToBandDialog::applyDownbeatShift(int beats)
{
    const auto current = getResult();
    replaceResultAndRefresh(SongSketch::withDownbeatShift(current, beats, currentOptions()));
}

void HumToBandDialog::ensurePreviewAudio()
{
    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr
        || ! juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread())
        return;

    {
        std::lock_guard<std::mutex> lock(workerMutex);
        if (previewAudio != nullptr && previewAudioRate > 0.0)
            return;
    }

    auto* clip = te::findClipForID(session.getEdit(), clipId);
    auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
    if (wave == nullptr)
        return;

    auto audio = std::make_shared<juce::AudioBuffer<float>>();
    double rate = 0.0;
    juce::String error;
    if (! AudioToMidiWorkflow::extractClipAudio(session.getEdit(), *wave, *audio, rate, error))
        return;

    std::lock_guard<std::mutex> lock(workerMutex);
    previewAudio = audio;
    previewAudioRate = rate;
}

void HumToBandDialog::togglePreview()
{
    if (session.getSketchPreviewPlayer().isPlaying())
        stopPreview();
    else
        startPreview();
}

void HumToBandDialog::stopPreview()
{
    previewGeneration->fetch_add(1u, std::memory_order_acq_rel);
    previewInFlight.store(false, std::memory_order_release);
    session.getSketchPreviewPlayer().stop();
    showListening(false);
}

void HumToBandDialog::startPreview()
{
    auto& player = session.getSketchPreviewPlayer();
    const std::uint64_t gen = previewGeneration->fetch_add(1u, std::memory_order_acq_rel) + 1u;

    std::shared_ptr<const juce::AudioBuffer<float>> audio;
    double humRate = 0.0;
    AudioToMidiResult res;
    {
        std::lock_guard<std::mutex> lock(workerMutex);
        audio = previewAudio;
        humRate = previewAudioRate;
        res = latestResult;
    }

    if (audio == nullptr || humRate <= 0.0 || audio->getNumSamples() <= 0) {
        statusLabel.setText("There is nothing to listen to.", juce::dontSendNotification);
        return;
    }
    if (! res.ok) {
        statusLabel.setText("There is nothing to listen to yet.", juce::dontSendNotification);
        return;
    }

    const double outputRate = player.getOutputSampleRate();
    const double renderRate = outputRate > 0.0 ? outputRate : 48000.0;
    previewInFlight.store(true, std::memory_order_release);
    auto alive = aliveToken;
    auto genPtr = previewGeneration;
    juce::Component::SafePointer<HumToBandDialog> safeThis(this);

    std::thread([alive, genPtr, gen, safeThis, audio, humRate, res, renderRate, outputRate]() mutable {
        auto rendered = std::make_shared<juce::AudioBuffer<float>>(
            renderSketchPreview(*audio, humRate, res, renderRate));
        if (! alive->load(std::memory_order_acquire)
            || genPtr->load(std::memory_order_acquire) != gen)
            return;
        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([safeThis, alive, genPtr, gen, rendered,
                                             renderRate, outputRate]() mutable {
                if (safeThis == nullptr || ! alive->load(std::memory_order_acquire)
                    || genPtr->load(std::memory_order_acquire) != gen)
                    return;
                safeThis->previewInFlight.store(false, std::memory_order_release);
                auto& previewer = safeThis->session.getSketchPreviewPlayer();
                juce::String error;
                const double playRate = outputRate > 0.0 ? outputRate : renderRate;
                if (previewer.play(rendered, playRate, &error)) {
                    safeThis->showListening(true);
                } else {
                    safeThis->showListening(false);
                    safeThis->statusLabel.setText(error.isNotEmpty() ? error
                                                                     : juce::String("It could not be played."),
                                                  juce::dontSendNotification);
                }
            });
        }
    }).detach();
}

void HumToBandDialog::pressPreviewForTest()
{
    togglePreview();
}

void HumToBandDialog::waitForPreviewForTest()
{
    const double deadline = juce::Time::getMillisecondCounterHiRes() + 10000.0;
    while (previewInFlight.load(std::memory_order_acquire)
           && juce::Time::getMillisecondCounterHiRes() < deadline) {
        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating();
            mm != nullptr && mm->isThisTheMessageThread())
            mm->runDispatchLoopUntil(5);
        else
            juce::Thread::sleep(2);
    }
}

bool HumToBandDialog::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey) {
        if (auto* focused = juce::Component::getCurrentlyFocusedComponent()) {
            if (dynamic_cast<juce::TextEditor*>(focused) != nullptr)
                return false;
            if (dynamic_cast<juce::ComboBox*>(focused) != nullptr)
                return false;
        }
        togglePreview();
        return true;
    }
    return false;
}

int HumToBandDialog::sectionIndexAt(juce::Point<int> position) const
{
    for (std::size_t i = 0; i < sectionBlockBounds.size(); ++i)
        if (sectionBlockBounds[i].contains(position))
            return static_cast<int>(i);
    return -1;
}

void HumToBandDialog::cycleSectionName(int index)
{
    if (index < 0 || index >= static_cast<int>(sections.size()))
        return;

    int current = -1;
    for (int i = 0; i < 6; ++i) {
        if (sections[static_cast<std::size_t>(index)].name == sketchSectionNames[i]) {
            current = i;
            break;
        }
    }
    sections[static_cast<std::size_t>(index)].name = sketchSectionNames[(current + 1) % 6];
    repaint();
}

bool HumToBandDialog::splitSectionAt(int sectionIndex, int barIndex0)
{
    if (sectionIndex < 0 || sectionIndex >= static_cast<int>(sections.size()))
        return false;

    auto& section = sections[static_cast<std::size_t>(sectionIndex)];
    if (barIndex0 <= section.startBar || barIndex0 >= section.startBar + section.bars)
        return false;

    SketchSection right;
    right.name = section.name;
    right.startBar = barIndex0;
    right.bars = section.startBar + section.bars - barIndex0;
    section.bars = barIndex0 - section.startBar;
    sections.insert(sections.begin() + sectionIndex + 1, right);
    repaint();
    return true;
}

bool HumToBandDialog::mergeSectionWithNext(int sectionIndex)
{
    if (sectionIndex < 0 || sectionIndex + 1 >= static_cast<int>(sections.size()))
        return false;

    auto& section = sections[static_cast<std::size_t>(sectionIndex)];
    section.bars += sections[static_cast<std::size_t>(sectionIndex + 1)].bars;
    sections.erase(sections.begin() + sectionIndex + 1);
    repaint();
    return true;
}

void HumToBandDialog::showSectionMenu(int index, juce::Point<int> localPos)
{
    if (index < 0 || index >= static_cast<int>(sections.size()))
        return;

    const auto section = sections[static_cast<std::size_t>(index)];
    int barIndex0 = -1;
    if (previewNoteArea.getWidth() > 0 && previewTotalSeconds > 0.0 && previewBarLength > 0.0) {
        const double seconds = (static_cast<double>(localPos.x - previewNoteArea.getX())
                                / static_cast<double>(previewNoteArea.getWidth()))
                               * previewTotalSeconds;
        barIndex0 = static_cast<int>(std::floor((seconds - previewFirstDownbeat) / previewBarLength));
    }
    const bool canSplit = barIndex0 > section.startBar && barIndex0 < section.startBar + section.bars;
    const bool canMerge = index + 1 < static_cast<int>(sections.size());

    juce::PopupMenu menu;
    for (int i = 0; i < 6; ++i)
        menu.addItem(i + 1, sketchSectionNames[i], true, section.name == sketchSectionNames[i]);
    menu.addSeparator();
    if (canSplit)
        menu.addItem(7, "Split at Bar " + juce::String(barIndex0 + 1));
    if (canMerge)
        menu.addItem(8, "Join with the Next One");

    juce::Component::SafePointer<HumToBandDialog> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, index, barIndex0](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;
                           if (result >= 1 && result <= 6) {
                               if (index >= 0 && index < static_cast<int>(safeThis->sections.size())) {
                                   safeThis->sections[static_cast<std::size_t>(index)].name = sketchSectionNames[result - 1];
                                   safeThis->repaint();
                               }
                           } else if (result == 7) {
                               safeThis->splitSectionAt(index, barIndex0);
                           } else if (result == 8) {
                               safeThis->mergeSectionWithNext(index);
                           }
                       });
}

void HumToBandDialog::mouseDown(const juce::MouseEvent& event)
{
    const int index = sectionIndexAt(event.getPosition());
    if (index < 0)
        return;
    if (event.mods.isPopupMenu())
        showSectionMenu(index, event.getPosition());
    else if (event.mods.isLeftButtonDown())
        cycleSectionName(index);
}

void HumToBandDialog::clickSectionForTest(int index)
{
    cycleSectionName(index);
}

bool HumToBandDialog::splitSectionForTest(int section, int bar)
{
    return splitSectionAt(section, bar - 1);
}

bool HumToBandDialog::mergeSectionForTest(int section)
{
    return mergeSectionWithNext(section);
}

bool HumToBandDialog::pressTempoButtonForTest(const juce::String& label)
{
    juce::TextButton* button = nullptr;
    if (label == "Half")
        button = &halfTempoButton;
    else if (label == "Double")
        button = &doubleTempoButton;
    else if (label == "Beat 1 left")
        button = &earlierButton;
    else if (label == "Beat 1 right")
        button = &laterButton;
    if (button == nullptr || ! button->isEnabled() || ! button->onClick)
        return false;
    button->onClick();
    return true;
}

void HumToBandDialog::pressFeelChipForTest(int index)
{
    if (auto* chip = feelChips[index])
        chip->onClick();
}

SketchApplyOptions HumToBandDialog::buildSketchApplyOptions() const
{
    SketchApplyOptions options;
    options.apply = buildApplyOptions(true, true);
    options.apply.bandFeel = feelEditor.getText().trim();
    options.sections = sections;
    options.writeSections = writeSectionsToggle.getToggleState();
    options.muteMelody = muteMelodyToggle.getToggleState();
    options.replaceStarterDemo = sketchMode;
    options.undoLabel = options.apply.undoLabel;
    return options;
}

bool HumToBandDialog::executeApply(bool withBand, bool writeChords)
{
    if (! resultReady.load(std::memory_order_acquire))
        return false;

    auto* clip = te::findClipForID(session.getEdit(), clipId);
    auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip);
    if (waveClip == nullptr) {
        statusLabel.setText("The recording is gone.", juce::dontSendNotification);
        return false;
    }

    stopPreview();

    const auto res = getResult();
    bool applied = false;
    juce::String error;
    juce::String summary;
    double firstSectionBeat = 0.0;
    bool writing = false;

    if (withBand) {
        const auto options = buildSketchApplyOptions();
        const auto receipt = SongSketch::applySongSketch(session, *waveClip, res, options);
        undo::sealOpenTransaction(session.getEdit());
        session.flushPendingDocumentChanges();
        applied = receipt.ok;
        error = receipt.error;
        summary = receipt.apply.summary;
        firstSectionBeat = receipt.firstSectionBeat;
        writing = ! receipt.writing.trackIds.isEmpty();
    } else {
        const auto applyOpts = buildApplyOptions(withBand, writeChords);
        const auto receipt = AudioToMidiWorkflow::applyToEdit(session, waveClip, res, applyOpts);
        undo::sealOpenTransaction(session.getEdit());
        session.flushPendingDocumentChanges();
        applied = receipt.ok;
        error = receipt.error;
        summary = receipt.summary;
    }

    if (! applied) {
        statusLabel.setText(error.isNotEmpty() ? error : "It did not work.",
                            juce::dontSendNotification);
        return false;
    }

    if (withBand && sketchMode) {
        if (session.isCycleEnabled())
            session.setCycleEnabled(false);
        if (session.isPlaying())
            session.stop(false);
        session.setPositionBeats(firstSectionBeat);

        // While the band writes there is only the recording to hear, and mixing would stop it.
        if (! writing)
            session.togglePlay();
    }

    statusLabel.setText(summary, juce::dontSendNotification);
    if (onChanged)
        onChanged();

    closeDialog();
    return true;
}

bool HumToBandDialog::applyMidiOnly()
{
    // U4-11: the button says MIDI only, so it never writes the chord track.
    return executeApply(false, false);
}

bool HumToBandDialog::applyBackingBand()
{
    return executeApply(true, true);
}

void HumToBandDialog::closeDialog()
{
    stopPreview();
    if (auto* dlg = findParentComponentOfClass<juce::DialogWindow>())
        dlg->closeButtonPressed();
}

std::array<HumToBandDialog::ChoiceChip*, 4> HumToBandDialog::bandChips() const
{
    return { drumsChip.get(), bassChip.get(), keysChip.get(), guitarChip.get() };
}

void HumToBandDialog::setFineTuneOpen(bool open)
{
    fineTuneOpen = open;
    fineTuneButton->setToggleState(open, juce::dontSendNotification);
    updateVisibility();

    // Everything but the preview has a height of its own, so lay out once to learn the rest.
    const int width = px(norma::core::space::s48 * (midiOnly ? 16.0f : 18.75f));
    setSize(width, px(norma::core::space::s48 * 20.0f));
    resized();
    int height = getHeight() - previewBounds.getHeight() + px(kPreviewHeight);

    auto* window = findParentComponentOfClass<juce::ResizableWindow>();
    juce::Rectangle<int> screen;
    if (window != nullptr)
        if (const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(window->getScreenBounds())) {
            screen = display->userArea;
            const int frame = window->getHeight() - getHeight();
            height = std::min(height, screen.getHeight() - std::max(0, frame));
        }

    setSize(width, height);
    if (window != nullptr && ! screen.isEmpty())
        window->setTopLeftPosition(window->getBounds().constrainedWithin(screen).getPosition());
    repaint();
}

void HumToBandDialog::updateVisibility()
{
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &modeLabel, &modeBox, &reanalyzeButton, &earlierButton, &laterButton, &sensitivityLabel, &sensitivitySlider,
             &splitLabel, &splitSlider, &quantizeLabel, &quantizeSlider, &chordsLabel, &chordsEditor, &applyTempoToggle,
             &rubatoToggle, &applyChordsToggle, &pitchBendsToggle })
        c->setVisible(fineTuneOpen);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &writeSectionsToggle, &muteMelodyToggle,
                                                                        &combinedBandToggle })
        c->setVisible(fineTuneOpen && ! midiOnly);
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &bandHeaderLabel, &bandNoteLabel, &feelLabel, &feelEditor, &humAgainButton, &buildBandButton,
             fineTuneButton.get() })
        c->setVisible(! midiOnly);
    for (auto* chip : bandChips())
        chip->setVisible(! midiOnly);
    for (auto* chip : feelChips)
        chip->setVisible(! midiOnly);
    notesCaption.setVisible(midiOnly);
    notesValue.setVisible(midiOnly);
}

void HumToBandDialog::showHeard(const AudioToMidiResult& res)
{
    const juce::String nothing = juce::String::charToString(static_cast<juce::juce_wchar>(0x2013));
    const bool heard = res.ok && res.beatGrid.bpm > 0.0;
    tempoValue.setText(heard ? tempoText(res.beatGrid.bpm) : nothing, juce::dontSendNotification);
    // "C Major" is how the analysis names it; people write "C major".
    const auto& key = res.keyEstimate.displayName;
    keyValue.setText(! res.ok ? nothing
                              : isBeat() ? juce::String(static_cast<int>(res.notes.size()))
                              : key.isEmpty() ? juce::String("No clear key")
                                              : key.upToFirstOccurrenceOf(" ", true, false)
                                                    + key.fromFirstOccurrenceOf(" ", false, false).toLowerCase(),
                     juce::dontSendNotification);

    int bars = 0;
    for (const auto& section : sections)
        bars = std::max(bars, section.startBar + section.bars);
    if (bars == 0 && res.ok)
        bars = std::max(1, static_cast<int>(std::ceil(res.audioDurationSeconds / barSeconds(res) - 0.05)));
    juce::String length = juce::String(bars) + (bars == 1 ? " bar" : " bars");
    if (res.beatGrid.numerator != 4 || res.beatGrid.denominator != 4)
        length << " of " << res.beatGrid.numerator << "/" << res.beatGrid.denominator;
    lengthValue.setText(res.ok ? length : nothing, juce::dontSendNotification);
    notesValue.setText(res.ok ? juce::String(static_cast<int>(res.notes.size())) : nothing, juce::dontSendNotification);
    resized(); // the row follows the width of its values
}

void HumToBandDialog::updateFeelChips()
{
    const auto text = feelEditor.getText().trim();
    for (int i = 0; i < feelChips.size(); ++i)
        feelChips[i]->setToggleState(text == kFeelIdeas[static_cast<std::size_t>(i)].words, juce::dontSendNotification);
}

void HumToBandDialog::showListening(bool playing)
{
    const juce::String text = playing ? "Stop" : "Listen";
    if (previewButton.getLabelText() == text)
        return;
    previewButton.setLabelText(text);
    previewButton.setIcon(playing ? KantusIcon::stop : KantusIcon::play);
    repaint(previewBounds);
}

void HumToBandDialog::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    const int hairline = px(norma::core::border::width);
    g.fillRect(footerBounds.withHeight(hairline));
    if (fineTuneOpen && ! midiOnly)
        g.fillRect(fineTuneBounds.withHeight(hairline));

    sectionBlockBounds.clear();
    previewNoteArea = {};

    if (previewBounds.getHeight() < px(norma::core::space::s48))
        return;

    const auto pf = previewBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
    g.fillRoundedRectangle(pf, norma::core::radius::lg);

    const auto say = [&](const juce::String& text, std::uint32_t colour) {
        g.setColour(NormaLookAndFeel::colour(colour));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(text, previewBounds.reduced(px(norma::core::space::s24)), juce::Justification::centred, 3);
    };

    if (analyzing.load(std::memory_order_acquire)) {
        say(midiOnly ? "Finding the notes..." : isBeat() ? "Listening to your beat..." : "Listening to your hum...",
            theme.text_secondary);
        return;
    }

    const auto res = getResult();
    if (! res.ok || res.notes.empty()) {
        say(res.ok && res.diagnosis.isNotEmpty() ? res.diagnosis : juce::String("Kantus could not hear notes in it."),
            theme.text_secondary);
        return;
    }

    // The section names are part of Fine-tune. Audio to MIDI alone writes no sections, so it shows none.
    const bool showsSections = fineTuneOpen && ! midiOnly;
    const int strip = px(norma::core::space::s24);
    auto inner = previewBounds.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    const auto sectionStrip = showsSections ? inner.removeFromTop(strip) : juce::Rectangle<int>();
    const auto chordStrip = inner.removeFromTop(strip);
    const auto noteArea = inner.withTrimmedTop(px(norma::core::space::s4));

    // The preview runs on the take's own seconds: what was sung, before any quantize or tempo change.
    int minPitch = 127;
    int maxPitch = 0;
    double totalSeconds = std::max(1.0, res.audioDurationSeconds);
    for (const auto& n : res.notes) {
        minPitch = std::min(minPitch, n.pitch);
        maxPitch = std::max(maxPitch, n.pitch);
        totalSeconds = std::max(totalSeconds, n.startSeconds + n.durationSeconds);
    }
    if (maxPitch - minPitch < 12) {
        const int pad = (12 - (maxPitch - minPitch)) / 2;
        minPitch = std::max(0, minPitch - pad);
        maxPitch = std::min(127, maxPitch + pad);
    }

    const auto xFor = [&noteArea, totalSeconds](double seconds) {
        return static_cast<float>(noteArea.getX())
               + static_cast<float>(seconds / totalSeconds) * static_cast<float>(noteArea.getWidth());
    };

    previewNoteArea = noteArea;
    previewTotalSeconds = totalSeconds;
    previewFirstDownbeat = std::isfinite(res.beatGrid.firstDownbeatSeconds) ? res.beatGrid.firstDownbeatSeconds : 0.0;
    previewBarLength = barSeconds(res);

    // Bar lines from the detected downbeats.
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    for (const double downbeat : res.beatGrid.downbeatSeconds)
        if (downbeat >= 0.0 && downbeat <= totalSeconds)
            g.drawVerticalLine(juce::roundToInt(xFor(downbeat)), static_cast<float>(noteArea.getY()),
                               static_cast<float>(noteArea.getBottom()));

    if (showsSections) {
        g.setFont(laf.makeFont(norma::core::text::label));
        for (const auto& section : sections) {
            const double s0 = previewFirstDownbeat + static_cast<double>(section.startBar) * previewBarLength;
            const double s1 = s0 + static_cast<double>(section.bars) * previewBarLength;
            if (s1 <= 0.0 || s0 >= totalSeconds) {
                sectionBlockBounds.push_back({});
                continue;
            }
            const float x0 = xFor(std::max(0.0, s0));
            const float x1 = xFor(std::min(totalSeconds, s1));
            const auto block = juce::Rectangle<float>(x0, static_cast<float>(sectionStrip.getY()),
                                                      std::max(0.0f, x1 - x0 - norma::core::space::s2),
                                                      static_cast<float>(sectionStrip.getHeight()) - norma::core::space::s4);
            sectionBlockBounds.push_back(block.toNearestInt());
            if (block.getWidth() <= 0.0f)
                continue;
            const auto fill = NormaLookAndFeel::colour(laf.daw().cycle);
            g.setColour(fill.withAlpha(kSectionChipAlpha));
            g.fillRoundedRectangle(block, norma::core::radius::xs);
            g.setColour(NormaLookAndFeel::colour(theme.solid_onFill));
            g.drawFittedText(section.name + ", " + juce::String(section.bars) + (section.bars == 1 ? " bar" : " bars"),
                             block.toNearestInt().reduced(px(norma::core::space::s4), 0),
                             juce::Justification::centredLeft, 1);
        }
    }

    // Chord names stand where they start. One that has no room is left out.
    const auto chordFont = laf.makeFont(norma::core::text::strong);
    g.setFont(chordFont);
    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    float chordEnd = static_cast<float>(chordStrip.getX());
    for (const auto& c : res.inferredChords) {
        const double s0 = std::max(0.0, AudioToMidiEngine::quarterBeatsToSeconds(c.startBeat, res.beatGrid,
                                                                                 res.beatGrid.bpm));
        const float x0 = xFor(s0);
        const float width = juce::GlyphArrangement::getStringWidth(chordFont, c.name);
        if (s0 >= totalSeconds || x0 < chordEnd || x0 + width > static_cast<float>(chordStrip.getRight()))
            continue;
        g.drawText(c.name, juce::Rectangle<float>(x0, static_cast<float>(chordStrip.getY()),
                                                  width + norma::core::space::s2, static_cast<float>(chordStrip.getHeight())),
                   juce::Justification::centredLeft, false);
        chordEnd = x0 + width + norma::core::space::s8;
    }

    paintWaveform(g, noteArea, totalSeconds);

    const int pitchSpan = std::max(1, maxPitch - minPitch + 1);
    const float rowH = std::max(norma::core::space::s4,
                                static_cast<float>(noteArea.getHeight()) / static_cast<float>(pitchSpan));
    const float barH = std::min(rowH, norma::core::space::s8);
    const auto yFor = [&](double midi) {
        const float normY = 1.0f - static_cast<float>(midi - minPitch) / static_cast<float>(pitchSpan);
        return static_cast<float>(noteArea.getY()) + normY * (static_cast<float>(noteArea.getHeight()) - rowH);
    };

    // The notes Kantus heard, over the voice that sang them.
    g.setColour(NormaLookAndFeel::colour(laf.daw().track_player));
    for (const auto& n : res.notes) {
        const float x = xFor(n.startSeconds);
        const float w = std::max(norma::core::space::s4,
                                 xFor(n.startSeconds + n.durationSeconds) - x - norma::core::border::width);
        g.fillRoundedRectangle(x, yFor(n.pitch), w, barH, barH * 0.5f);
    }

    // The sung pitch over the notes, so slides, vibrato and wrong splits are visible while fine-tuning.
    // U4-13: decimate to one min/max pair per pixel column and keep it until the result or
    // preview geometry changes, so a long take draws hundreds of dots instead of tens of thousands.
    if (fineTuneOpen && AudioToMidiEngine::isMonophonicMode(res.resolvedMode)) {
        const bool stale = ! pitchPreviewCache.valid
                           || pitchPreviewCache.resultSerial != resultSerial
                           || pitchPreviewCache.noteArea != noteArea
                           || pitchPreviewCache.minPitch != minPitch
                           || pitchPreviewCache.maxPitch != maxPitch
                           || pitchPreviewCache.pitchSpan != pitchSpan
                           || std::abs(pitchPreviewCache.totalSeconds - totalSeconds) > 1.0e-9
                           || pitchPreviewCache.rowH != rowH
                           || pitchPreviewCache.barH != barH;

        if (stale) {
            ++previewPitchRebuilds;
            pitchPreviewCache = {};
            pitchPreviewCache.valid = true;
            pitchPreviewCache.resultSerial = resultSerial;
            pitchPreviewCache.noteArea = noteArea;
            pitchPreviewCache.minPitch = minPitch;
            pitchPreviewCache.maxPitch = maxPitch;
            pitchPreviewCache.pitchSpan = pitchSpan;
            pitchPreviewCache.totalSeconds = totalSeconds;
            pitchPreviewCache.rowH = rowH;
            pitchPreviewCache.barH = barH;

            const int columns = juce::jmax(1, noteArea.getWidth());
            struct ColumnRange {
                bool used = false;
                double minMidi = 127.0;
                double maxMidi = 0.0;
            };
            std::vector<ColumnRange> ranges(static_cast<std::size_t>(columns));
            const double secondsPerColumn = totalSeconds / static_cast<double>(columns);

            for (const auto& f : res.pitchFrames) {
                if (f.hz <= 1.0 || f.confidence < 0.5)
                    continue;
                const double midi = AudioToMidiEngine::hzToMidiFloat(f.hz);
                if (midi < minPitch - 0.5 || midi > maxPitch + 0.5)
                    continue;
                if (f.timeSeconds < 0.0 || f.timeSeconds > totalSeconds)
                    continue;
                const int column = juce::jlimit(
                    0, columns - 1,
                    static_cast<int>(std::floor(f.timeSeconds / juce::jmax(1.0e-9, secondsPerColumn))));
                auto& range = ranges[static_cast<std::size_t>(column)];
                range.used = true;
                range.minMidi = std::min(range.minMidi, midi);
                range.maxMidi = std::max(range.maxMidi, midi);
            }

            pitchPreviewCache.points.reserve(static_cast<std::size_t>(columns) * 2);
            for (int column = 0; column < columns; ++column) {
                const auto& range = ranges[static_cast<std::size_t>(column)];
                if (! range.used)
                    continue;
                const float x = static_cast<float>(noteArea.getX() + column) + 0.5f;
                const float yMin = yFor(range.minMidi) + barH * 0.5f;
                const float yMax = yFor(range.maxMidi) + barH * 0.5f;
                pitchPreviewCache.points.push_back({ x, yMin });
                if (std::abs(yMax - yMin) > 0.01f)
                    pitchPreviewCache.points.push_back({ x, yMax });
            }
        }

        g.setColour(NormaLookAndFeel::colour(theme.text_primary).withAlpha(0.7f));
        const float dot = norma::core::border::width * 2.0f;
        for (const auto& point : pitchPreviewCache.points)
            g.fillRect(point.x - dot * 0.5f, point.y - dot * 0.5f, dot, dot);
    }

    if (fineTuneOpen && res.resolvedMode != AudioToMidiMode::drumsPercussion) {
        // The highest and the lowest note, in the corners.
        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        const int line = px(norma::core::space::s16);
        g.drawText(midiNoteName(maxPitch), noteArea.withHeight(line), juce::Justification::topRight, false);
        g.drawText(midiNoteName(minPitch), noteArea.withTop(noteArea.getBottom() - line),
                   juce::Justification::bottomRight, false);
    }

    if (const auto& player = session.getSketchPreviewPlayer(); player.isPlaying())
        if (const double at = player.getPositionSeconds(); at <= totalSeconds) {
            g.setColour(NormaLookAndFeel::colour(laf.daw().playhead));
            g.fillRect(xFor(at), static_cast<float>(previewBounds.getY()), norma::core::border::width,
                       static_cast<float>(previewBounds.getHeight()));
        }
}

void HumToBandDialog::paintWaveform(juce::Graphics& g, juce::Rectangle<int> area, double totalSeconds)
{
    std::shared_ptr<const juce::AudioBuffer<float>> audio;
    double rate = 0.0;
    {
        std::lock_guard<std::mutex> lock(workerMutex);
        audio = previewAudio;
        rate = previewAudioRate;
    }
    if (audio == nullptr || rate <= 0.0 || area.getWidth() <= 0)
        return;

    auto& cache = waveformCache;
    if (cache.audio != audio || cache.width != area.getWidth() || std::abs(cache.totalSeconds - totalSeconds) > 1.0e-9) {
        cache = { audio, area.getWidth(), totalSeconds, 0.0f, {} };
        cache.peaks.reserve(static_cast<std::size_t>(area.getWidth()));
        const double samplesPerColumn = totalSeconds * rate / static_cast<double>(area.getWidth());
        for (int column = 0; column < area.getWidth(); ++column) {
            const int from = static_cast<int>(std::min<double>(audio->getNumSamples(), column * samplesPerColumn));
            const int to = static_cast<int>(std::min<double>(audio->getNumSamples(), (column + 1) * samplesPerColumn));
            const float peak = to > from ? audio->getMagnitude(from, to - from) : 0.0f;
            cache.peaks.push_back(peak);
            cache.loudest = std::max(cache.loudest, peak);
        }
    }
    if (cache.loudest <= 0.0f)
        return;

    g.setColour(NormaLookAndFeel::colour(laf.daw().track_audio).withAlpha(kWaveformAlpha));
    const float centre = static_cast<float>(area.getCentreY());
    const float half = static_cast<float>(area.getHeight()) * 0.5f;
    for (std::size_t i = 0; i < cache.peaks.size(); ++i) {
        const float h = std::max(norma::core::border::width * 0.5f, cache.peaks[i] / cache.loudest * half);
        g.fillRect(static_cast<float>(area.getX() + static_cast<int>(i)), centre - h, 1.0f, h * 2.0f);
    }
}

void HumToBandDialog::resized()
{
    namespace space = norma::core::space;
    namespace size = norma::core::size;
    const int pad = px(space::s24);
    const int gap = px(space::s8);

    auto area = getLocalBounds();
    footerBounds = area.removeFromBottom(px(size::controlLg + space::s16 * 2.0f));
    auto footer = footerBounds.reduced(pad, px(space::s16));
    auto& mainButton = midiOnly ? applyMidiButton : buildBandButton;
    mainButton.setBounds(footer.removeFromRight(std::max(laf.fittedWidth(mainButton) + pad, px(space::s48 * 2.5f))));
    footer.removeFromRight(gap);
    if (! midiOnly) {
        applyMidiButton.setBounds(footer.removeFromRight(laf.fittedWidth(applyMidiButton) + gap));
        fineTuneButton->setBounds(footer.removeFromLeft(fineTuneButton->wantedWidth()));
    }

    area.reduce(pad, 0);
    area.removeFromTop(px(space::s20));
    area.removeFromBottom(gap);
    statusLabel.setBounds(area.removeFromBottom(px(space::s32)));
    area.removeFromBottom(gap);

    const auto takeRow = [&area, gap](float height, int gapAbove = -1) {
        const auto row = area.removeFromBottom(px(height));
        area.removeFromBottom(gapAbove < 0 ? gap : gapAbove);
        return row;
    };
    const auto layLeft = [this, gap](juce::Rectangle<int> row, std::initializer_list<juce::ToggleButton*> toggles) {
        for (auto* toggle : toggles) {
            toggle->setBounds(row.removeFromLeft(laf.fittedWidth(*toggle)));
            row.removeFromLeft(gap);
        }
    };

    if (fineTuneOpen) {
        const int bottom = area.getBottom();
        if (! midiOnly)
            layLeft(takeRow(size::controlMd), { &writeSectionsToggle, &muteMelodyToggle, &combinedBandToggle });
        layLeft(takeRow(size::controlMd), { &applyTempoToggle, &rubatoToggle, &applyChordsToggle, &pitchBendsToggle });

        auto chordsRow = takeRow(size::controlMd);
        chordsLabel.setBounds(chordsRow.removeFromLeft(laf.fittedWidth(chordsLabel) + gap));
        chordsEditor.setBounds(chordsRow);

        // Three equal groups of label and slider, tighter inside a group than between groups.
        auto notesRow = takeRow(size::controlMd);
        const int labelW = std::max({ laf.fittedWidth(sensitivityLabel), laf.fittedWidth(splitLabel),
                                      laf.fittedWidth(quantizeLabel) });
        const int groupW = (notesRow.getWidth() - pad * 2) / 3;
        const std::array<std::pair<juce::Label*, juce::Slider*>, 3> groups { {
            { &sensitivityLabel, &sensitivitySlider }, { &splitLabel, &splitSlider }, { &quantizeLabel, &quantizeSlider } } };
        for (const auto& [label, slider] : groups) {
            auto group = notesRow.removeFromLeft(groupW);
            notesRow.removeFromLeft(pad);
            label->setBounds(group.removeFromLeft(labelW));
            slider->setBounds(group);
        }

        auto modeRow = takeRow(size::controlMd, px(space::s16));
        modeLabel.setBounds(modeRow.removeFromLeft(laf.fittedWidth(modeLabel) + gap));
        modeBox.setBounds(modeRow.removeFromLeft(px(space::s48 * 3.4f)));
        modeRow.removeFromLeft(gap);
        reanalyzeButton.setBounds(modeRow.removeFromLeft(laf.fittedWidth(reanalyzeButton)));
        laterButton.setBounds(modeRow.removeFromRight(laf.fittedWidth(laterButton)));
        modeRow.removeFromRight(gap);
        earlierButton.setBounds(modeRow.removeFromRight(laf.fittedWidth(earlierButton)));
        fineTuneBounds = area.withTop(area.getBottom()).withBottom(bottom);
        if (! midiOnly)
            area.removeFromBottom(px(space::s12));
    }

    if (! midiOnly) {
        auto ideas = takeRow(size::controlMd);
        for (auto* chip : feelChips) {
            chip->setBounds(ideas.removeFromLeft(chip->wantedWidth()));
            ideas.removeFromLeft(gap);
        }
        feelEditor.setBounds(takeRow(size::bar));
        feelLabel.setBounds(takeRow(space::s20, px(space::s20)));

        auto players = takeRow(size::bar);
        for (auto* chip : bandChips()) {
            chip->setBounds(players.removeFromLeft(chip->wantedWidth()));
            players.removeFromLeft(gap);
        }
        players.removeFromLeft(gap);
        bandNoteLabel.setBounds(players);
        bandHeaderLabel.setBounds(takeRow(space::s20, px(space::s20)));
    }

    // Captions over values: what Kantus heard. Listen and Hum again at the right.
    auto heard = takeRow(space::s16 + space::s24, px(space::s16));
    const auto buttonRow = [&heard, gap](int width) {
        const auto place = heard.removeFromRight(width).withSizeKeepingCentre(width, px(size::controlLg));
        heard.removeFromRight(gap);
        return place;
    };
    if (! midiOnly)
        humAgainButton.setBounds(buttonRow(laf.fittedWidth(humAgainButton) + gap));
    previewButton.setBounds(buttonRow(px(space::s48 * 1.75f)));

    auto captions = heard.removeFromTop(px(space::s16));
    const auto column = [&captions, &heard, this](juce::Label& caption, juce::Label& value) {
        const int width = std::max(laf.fittedWidth(caption), laf.fittedWidth(value));
        caption.setBounds(captions.removeFromLeft(width));
        value.setBounds(heard.removeFromLeft(width));
    };
    const auto skip = [&captions, &heard](int width) {
        captions.removeFromLeft(width);
        heard.removeFromLeft(width);
    };
    column(tempoCaption, tempoValue);
    skip(gap);
    for (auto* button : { &halfTempoButton, &doubleTempoButton }) {
        const int width = laf.fittedWidth(*button);
        button->setBounds(heard.withWidth(width));
        skip(width + px(space::s4));
    }
    skip(px(space::s32));
    column(keyCaption, keyValue);
    skip(px(space::s32));
    column(lengthCaption, lengthValue);
    skip(px(space::s32));
    column(notesCaption, notesValue);

    if (kindLabel.isVisible()) {
        auto row = takeRow(size::controlMd, px(space::s12));
        kindLabel.setBounds(row.removeFromLeft(laf.fittedWidth(kindLabel) + gap));
        kindButton.setBounds(row.removeFromLeft(laf.fittedWidth(kindButton) + gap));
    }

    previewBounds = area;
}

} // namespace kantus
