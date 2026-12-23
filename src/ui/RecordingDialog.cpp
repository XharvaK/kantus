#include "ui/RecordingDialog.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/KomitesEngineService.h"
#include "ui/HumToBandDialog.h"

#include <cmath>
#include <utility>

namespace kantus {

namespace {

int px (float value) noexcept { return static_cast<int> (std::lround (value)); }

struct Idea
{
    const char* name;
    const char* prompt;
};

constexpr Idea kDrumIdeas[] = {
    { "Acoustic", "tight acoustic drum kit, dry room" },
    { "Funk", "tight funk drum kit, crisp snare" },
    { "808 Trap", "808 trap drum machine, deep kick" },
    { "Brushed Jazz", "brushed jazz drum kit, soft" },
    { "Lo-fi", "dusty lo-fi drum kit, vinyl" },
};

constexpr Idea kMelodyIdeas[] = {
    { "Tenor Sax", "tenor saxophone, solo melody" },
    { "Lead Guitar", "distorted electric guitar lead, rock" },
    { "Violin", "solo violin, expressive" },
    { "Trumpet", "muted jazz trumpet, solo" },
    { "Analog Synth", "warm analog synth lead" },
};

constexpr Idea kBassIdeas[] = {
    { "Electric", "electric bass guitar, fingerstyle" },
    { "Slap", "slap bass guitar, funky" },
    { "Upright", "jazz upright double bass" },
    { "Synth", "analog synth bass" },
    { "Fretless", "singing fretless bass, fusion" },
};

constexpr Idea kChordIdeas[] = {
    { "Rhodes", "rhodes electric piano" },
    { "Clean Guitar", "clean electric guitar" },
    { "Brass", "brass section" },
    { "Synth Pad", "warm synth pad" },
    { "Vibraphone", "vibraphone" },
};

void setUpLabel (juce::Label& label, const juce::String& text, const juce::Font& font)
{
    label.setText (text, juce::dontSendNotification);
    label.setFont (font);
    label.setBorderSize ({});
    label.setInterceptsMouseClicks (false, false);
}

} // namespace

//==================================================================================================
GeneratedAudioPanel::GeneratedAudioPanel (AudioSession& s, te::EditItemID clipId, NormaLookAndFeel& l,
                                          std::function<void()> changed)
    : session (s), laf (l), onChanged (std::move (changed)), imitation (s, clipId)
{
    if (auto* region = dynamic_cast<te::MidiClip*> (te::findClipForID (session.getEdit(), clipId)))
    {
        notes = true;
        suggestion = AudioImitation::suggestFor (*region);
        beatboxButton.setButtonText ("Drums");
        melodyButton.setButtonText (suggestion.chords ? "Chords" : suggestion.bass ? "Bass" : "Melody");
        muteToggle.setButtonText ("Silence the MIDI region afterwards");
    }

    const auto labelFont = laf.makeFont (norma::core::text::label);
    const auto metaFont = laf.makeFont (norma::core::text::label);
    setUpLabel (sourceLabel, notes ? "This part is" : "This recording is", labelFont);
    setUpLabel (promptLabel, "Play it as", labelFont);
    setUpLabel (closenessLabel, "How close", labelFont);
    setUpLabel (freerLabel, "Freer", metaFont);
    setUpLabel (closerLabel, "Closer", metaFont);
    setUpLabel (statusLabel, {}, metaFont);
    closerLabel.setJustificationType (juce::Justification::centredRight);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    statusLabel.setMinimumHorizontalScale (1.0f);

    for (auto* label : { &sourceLabel, &promptLabel, &closenessLabel, &freerLabel, &closerLabel, &statusLabel })
        addAndMakeVisible (label);

    beatboxButton.setConnectedEdges (juce::Button::ConnectedOnRight);
    melodyButton.setConnectedEdges (juce::Button::ConnectedOnLeft);
    beatboxButton.setTooltip (notes ? "Every note is a hit, where it stands." : "The result keeps your hits and accents, played on drums.");
    melodyButton.setTooltip ("The result keeps your notes and timing, played on an instrument.");
    beatboxButton.onClick = [this] { chooseSource (AudioImitation::Source::beatbox); };
    melodyButton.onClick = [this] { chooseSource (AudioImitation::Source::melody); };
    addAndMakeVisible (beatboxButton);
    addAndMakeVisible (melodyButton);

    promptEditor.setFont (laf.makeFont (norma::core::text::body));
    NormaLookAndFeel::makeField (promptEditor);
    promptEditor.setTitle ("Play it as");
    promptEditor.setTextToShowWhenEmpty ("An instrument, its sound, a vibe",
                                         NormaLookAndFeel::colour (laf.theme().text_tertiary));
    promptEditor.setSelectAllWhenFocused (true);
    promptEditor.onReturnKey = [this] { generate(); };
    promptEditor.onEscapeKey = [this] { closeButton.triggerClick(); };
    addAndMakeVisible (promptEditor);

    closenessSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    closenessSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    closenessSlider.setRange (0.0, 100.0, 1.0);
    closenessSlider.setValue (50.0, juce::dontSendNotification);
    closenessSlider.setDoubleClickReturnValue (true, 50.0);
    closenessSlider.setTitle ("How close to " + thing());
    closenessSlider.setTooltip ("Closer keeps every hit or note, and more of " + juce::String (notes ? "the sound it has now" : "your own sound")
                                + " with it. Freer sounds more like the instrument, and may add or drop things.");
    addAndMakeVisible (closenessSlider);

    muteToggle.setToggleState (true, juce::dontSendNotification);
    muteToggle.setTooltip ("So you hear the new instrument alone. Unmute the region to hear both.");
    addAndMakeVisible (muteToggle);

    closeButton.onClick = [this]
    {
        if (imitation.isRunning())
        {
            imitation.cancel();
            setStatus ("Stopped. Nothing was added.", false);
            updateRunning();
        }
        else if (onClose)
            onClose();
    };
    generateButton.onClick = [this] { generate(); };
    addAndMakeVisible (closeButton);
    addAndMakeVisible (generateButton);

    imitation.onFinished = [this] (juce::String error) { finished (error); };

    // Start on the side the recording sounds like. Only a plain file is read here: a looped or
    // stretched clip would need a render, and the choice is one click away.
    auto first = notes ? suggestion.source : AudioImitation::Source::beatbox;

    if (auto* clip = dynamic_cast<te::WaveAudioClip*> (te::findClipForID (session.getEdit(), clipId)))
    {
        juce::AudioBuffer<float> audio;
        double rate = 0.0;
        juce::String ignored;

        if (! clip->isLooping() && ! clip->getAutoTempo()
            && clip->getActualTimeStretchMode() == te::TimeStretcher::disabled
            && clip->getPosition().getLength().inSeconds() < 120.0
            && AudioToMidiWorkflow::extractClipAudio (session.getEdit(), *clip, audio, rate, ignored,
                                                      [] { return false; }))
            first = AudioImitation::suggestSource (audio, rate);
    }

    chooseSource (first);
    setStatus ("Makes a new track under this one, in time with " + thing() + ".", false);
    applyThemeColours();
    startTimerHz (10);
}

GeneratedAudioPanel::~GeneratedAudioPanel() { stopTimer(); }

int GeneratedAudioPanel::preferredHeight()
{
    using namespace norma::core;
    const auto row = size::controlMd;
    return px (row + space::s16                          // source
               + row + space::s8 + size::controlSm       // prompt and its ideas
               + space::s16 + row + space::s16           // closeness
               + space::s16 + row                        // mute
               + space::s16 + space::s16 + space::s8     // status and progress
               + space::s16
               + row + space::s16 * 2.0f);               // footer and margins
}

AudioImitation::Settings GeneratedAudioPanel::getSettings() const
{
    AudioImitation::Settings settings;
    settings.source = source;
    settings.prompt = promptEditor.getText().trim();
    settings.closeness = (float) closenessSlider.getValue() / 100.0f;
    settings.muteRecording = muteToggle.getToggleState();
    return settings;
}

void GeneratedAudioPanel::chooseSource (AudioImitation::Source newSource)
{
    // Keep words the user typed; swap only a suggestion for the other side's suggestion.
    const auto text = promptEditor.getText().trim();
    bool isSuggestion = text.isEmpty();

    for (const auto& idea : kDrumIdeas)
        isSuggestion = isSuggestion || text == idea.prompt;

    for (const auto* ideas : { kMelodyIdeas, kBassIdeas, kChordIdeas })
        for (int i = 0; i < 5; ++i)
            isSuggestion = isSuggestion || text == ideas[i].prompt;
    isSuggestion = isSuggestion || (notes && text == suggestion.prompt);

    source = newSource;
    beatboxButton.setToggleState (source == AudioImitation::Source::beatbox, juce::dontSendNotification);
    melodyButton.setToggleState (source == AudioImitation::Source::melody, juce::dontSendNotification);

    if (isSuggestion)
        promptEditor.setText (notes && source == suggestion.source ? suggestion.prompt : AudioImitation::defaultPrompt (source),
                              juce::dontSendNotification);

    fillIdeas();
}

void GeneratedAudioPanel::fillIdeas()
{
    ideaButtons.clear();

    const auto add = [this] (const Idea& idea)
    {
        auto* button = ideaButtons.add (new juce::TextButton (idea.name));
        const juce::String prompt (idea.prompt);
        button->setTooltip (prompt);
        button->onClick = [this, prompt] { promptEditor.setText (prompt, juce::sendNotification); };
        button->setEnabled (! imitation.isRunning());
        addAndMakeVisible (button);
    };

    if (source == AudioImitation::Source::beatbox)
        for (const auto& idea : kDrumIdeas)
            add (idea);
    else
        for (const auto& idea : suggestion.bass ? kBassIdeas : suggestion.chords ? kChordIdeas : kMelodyIdeas)
            add (idea);

    resized();
}

void GeneratedAudioPanel::generate()
{
    if (imitation.isHeld())
    {
        imitation.land();
        return;
    }

    if (imitation.isRunning())
        return;

    juce::String error;

    if (! imitation.start (getSettings(), error))
    {
        setStatus (error, true);
        promptEditor.grabKeyboardFocus();
        return;
    }

    startedAt = juce::Time::getMillisecondCounter();
    updateRunning();
}

void GeneratedAudioPanel::finished (const juce::String& error)
{
    if (error.isNotEmpty())
        setStatus (error, true);
    else if (imitation.getTakeCount() == 1)
        setStatus ("Done: it's on the new track. Play it, or try again for another take.", false);
    else
        setStatus ("Done: take " + juce::String (imitation.getTakeCount())
                       + " plays now. The earlier ones are in the same take folder.", false);

    updateRunning();

    if (error.isEmpty() && onChanged)
        onChanged();
}

void GeneratedAudioPanel::updateRunning()
{
    const bool running = imitation.isRunning();
    shownRunning = running;
    shownHeld = false;
    closeButton.setButtonText (running ? "Stop" : "Close");
    generateButton.setButtonText (imitation.getTakeCount() > 0 ? "Try again" : "Play it");

    for (juce::Component* c : { (juce::Component*) &beatboxButton, (juce::Component*) &melodyButton,
                                (juce::Component*) &promptEditor, (juce::Component*) &closenessSlider,
                                (juce::Component*) &muteToggle, (juce::Component*) &generateButton })
        c->setEnabled (! running);

    for (auto* button : ideaButtons)
        button->setEnabled (! running);

    timerCallback();
    repaint();
}

void GeneratedAudioPanel::showProgressForScreenshot (double progress)
{
    stopTimer();
    shownRunning = true;
    shownProgress = progress;
    closeButton.setButtonText ("Stop");
    generateButton.setEnabled (false);
    setStatus ("Magenta is playing " + thing() + ": " + juce::String (juce::roundToInt (progress * 100.0)) + "%", false);
    repaint();
}

void GeneratedAudioPanel::timerCallback()
{
    if (! imitation.isRunning())
    {
        shownProgress = -1.0;
        return;
    }

    using State = komites::KomitesEngineService::State;
    const auto* service = session.getKomitesService();
    const auto status = service != nullptr ? service->getStatus() : komites::KomitesEngineService::Status{};
    auto progress = imitation.getProgress();
    const bool held = imitation.isHeld();

    if (held != shownHeld)
    {
        shownHeld = held;
        generateButton.setButtonText (held ? "Add it" : imitation.getTakeCount() > 0 ? "Try again" : "Play it");
        generateButton.setEnabled (held);
    }

    if (held)
    {
        progress = 1.0;
        setStatus ("It's ready. If you add it, you can't redo what you undid.", false);
    }
    else if (status.state == State::starting || status.state == State::restarting)
    {
        progress = -1.0;
        setStatus ("Magenta is loading: " + juce::String (juce::roundToInt (status.progress * 100.0f))
                       + "%. The first time takes a few minutes.", false);
    }
    else if (progress < 0.0)
        setStatus ("Getting " + thing() + " ready.", false);
    else if (progress <= 0.0)
        // Usually seconds. The first time ever, the engine prepares itself for this kind of work.
        setStatus (juce::Time::getMillisecondCounter() - startedAt < 20000
                       ? "Magenta is listening to " + thing() + "."
                       : "Magenta is getting ready. The first time on this PC takes a few minutes.", false);
    else
        setStatus ("Magenta is playing " + thing() + ": " + juce::String (juce::roundToInt (progress * 100.0)) + "%",
                   false);

    if (std::abs (progress - shownProgress) > 1.0e-6)
    {
        shownProgress = progress;
        repaint (progressBounds);
    }
}

void GeneratedAudioPanel::setStatus (const juce::String& text, bool isError)
{
    statusLabel.setText (text, juce::dontSendNotification);

    if (std::exchange (statusIsError, isError) != isError)
        applyThemeColours();
}

void GeneratedAudioPanel::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void GeneratedAudioPanel::applyThemeColours()
{
    const auto& theme = laf.theme();

    for (auto* label : { &sourceLabel, &promptLabel, &closenessLabel, &freerLabel, &closerLabel })
        label->setColour (juce::Label::textColourId, NormaLookAndFeel::colour (theme.text_secondary));

    statusLabel.setColour (juce::Label::textColourId,
                           NormaLookAndFeel::colour (statusIsError ? theme.status_failed : theme.text_secondary));
    for (auto* choice : { &beatboxButton, &melodyButton })
    {
        choice->setColour (juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour (theme.accent_fill));
        choice->setColour (juce::TextButton::textColourOnId, NormaLookAndFeel::colour (theme.accent_onFill));
    }

    laf.makeMain (generateButton, true);
}

void GeneratedAudioPanel::paint (juce::Graphics& g)
{
    if (! shownRunning)
        return;

    const auto bar = progressBounds.toFloat();
    const auto radius = bar.getHeight() * 0.5f;
    g.setColour (NormaLookAndFeel::colour (laf.theme().surface_sunken));
    g.fillRoundedRectangle (bar, radius);

    if (shownProgress > 0.0)
    {
        g.setColour (NormaLookAndFeel::colour (laf.theme().accent_fill));
        g.fillRoundedRectangle (bar.withWidth (juce::jmax (bar.getHeight(), bar.getWidth() * (float) shownProgress)),
                                radius);
    }
}

void GeneratedAudioPanel::resized()
{
    using namespace norma::core;
    auto area = getLocalBounds().reduced (px (space::s16));
    const int row = px (size::controlMd), gap = px (space::s16), small = px (space::s8);
    const int labelWidth = px (space::s48 * 2.5f);

    auto footer = area.removeFromBottom (row);
    const int buttonWidth = px (space::s48 * 2.8f);
    closeButton.setBounds (footer.removeFromLeft (px (space::s48 * 2.0f)));
    generateButton.setBounds (footer.removeFromRight (buttonWidth));

    auto sourceRow = area.removeFromTop (row);
    sourceLabel.setBounds (sourceRow.removeFromLeft (labelWidth));
    const int choice = px (space::s48 * 3.4f);
    beatboxButton.setBounds (sourceRow.removeFromLeft (choice));
    melodyButton.setBounds (sourceRow.removeFromLeft (choice));
    area.removeFromTop (gap);

    auto promptRow = area.removeFromTop (row);
    promptLabel.setBounds (promptRow.removeFromLeft (labelWidth));
    promptEditor.setBounds (promptRow);
    area.removeFromTop (small);

    auto ideas = area.removeFromTop (px (size::controlSm));
    ideas.removeFromLeft (labelWidth);

    if (const int count = ideaButtons.size(); count > 0)
    {
        const int width = (ideas.getWidth() - small * (count - 1)) / count;

        for (auto* button : ideaButtons)
        {
            button->setBounds (ideas.removeFromLeft (width));
            ideas.removeFromLeft (small);
        }
    }

    area.removeFromTop (gap);
    auto closenessRow = area.removeFromTop (row);
    closenessLabel.setBounds (closenessRow.removeFromLeft (labelWidth));
    closenessSlider.setBounds (closenessRow);
    auto ends = area.removeFromTop (gap);
    ends.removeFromLeft (labelWidth);
    freerLabel.setBounds (ends.removeFromLeft (ends.getWidth() / 2));
    closerLabel.setBounds (ends);

    area.removeFromTop (gap);
    auto muteRow = area.removeFromTop (row);
    muteRow.removeFromLeft (labelWidth);
    muteToggle.setBounds (muteRow);

    area.removeFromTop (gap);
    statusLabel.setBounds (area.removeFromTop (gap));
    area.removeFromTop (px (space::s4));
    progressBounds = area.removeFromTop (px (space::s4));
}

//==================================================================================================
RecordingDialog::RecordingDialog (AudioSession& s, te::EditItemID clip, Section first, AudioToMidiMode mode,
                                  NormaLookAndFeel& l, std::function<void()> changed, bool analyse)
    : session (s), clipId (clip), midiMode (mode), laf (l), onChanged (std::move (changed)),
      runAnalysisOnOpen (analyse), generated (s, clip, l, [this] { if (onChanged) onChanged(); })
{
    generatedTab.setConnectedEdges (juce::Button::ConnectedOnRight);
    midiTab.setConnectedEdges (juce::Button::ConnectedOnLeft);
    generatedTab.setTooltip ("Magenta plays your recording as a real instrument.");
    midiTab.setTooltip ("Writes your recording down as notes you can edit.");
    generatedTab.onClick = [this] { showSection (Section::generatedAudio); };
    midiTab.onClick = [this] { showSection (Section::midi); };
    if (! generated.isForNotes())
    {
        addAndMakeVisible (generatedTab);
        addAndMakeVisible (midiTab);
    }

    generated.onClose = [this]
    {
        if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
            window->closeButtonPressed();
    };
    addChildComponent (generated);
    applyThemeColours();
    showSection (first);
}

RecordingDialog::~RecordingDialog() = default;

void RecordingDialog::showSection (Section newSection)
{
    section = generated.isForNotes() ? Section::generatedAudio : newSection; // notes are written down already
    const bool showGenerated = section == Section::generatedAudio;

    if (! showGenerated && midi == nullptr)
    {
        midi = std::make_unique<HumToBandDialog> (session, clipId, midiMode, laf,
                                                  [this] { if (onChanged) onChanged(); },
                                                  false, runAnalysisOnOpen);
        midiHeight = midi->getHeight();
        addChildComponent (*midi);
    }

    generatedTab.setToggleState (showGenerated, juce::dontSendNotification);
    midiTab.setToggleState (! showGenerated, juce::dontSendNotification);
    generated.setVisible (showGenerated);

    if (midi != nullptr)
        midi->setVisible (! showGenerated);

    const int header = generated.isForNotes() ? 0 : px (norma::core::space::s16 + norma::core::size::controlLg);
    const int height = header + (showGenerated ? GeneratedAudioPanel::preferredHeight() : midiHeight);
    setSize (px (norma::core::space::s48 * 16.0f), height);
    resized();
}

void RecordingDialog::takeFocus()
{
    if (section == Section::generatedAudio)
        generated.takeFocus();
}

void RecordingDialog::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void RecordingDialog::applyThemeColours()
{
    for (auto* tab : { &generatedTab, &midiTab })
    {
        tab->setColour (juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour (laf.theme().accent_fill));
        tab->setColour (juce::TextButton::textColourOnId, NormaLookAndFeel::colour (laf.theme().accent_onFill));
    }
}

void RecordingDialog::paint (juce::Graphics& g)
{
    g.fillAll (NormaLookAndFeel::colour (laf.theme().surface_chrome));
}

void RecordingDialog::resized()
{
    auto area = getLocalBounds();

    if (! generated.isForNotes())
    {
        auto header = area.removeFromTop (px (norma::core::space::s16 + norma::core::size::controlLg))
                          .withTrimmedTop (px (norma::core::space::s16))
                          .reduced (px (norma::core::space::s16), 0);
        generatedTab.setBounds (header.removeFromLeft (header.getWidth() / 2));
        midiTab.setBounds (header);
    }

    if (section == Section::generatedAudio)
        generated.setBounds (area);
    else if (midi != nullptr)
        midi->setBounds (area);
}

} // namespace kantus
