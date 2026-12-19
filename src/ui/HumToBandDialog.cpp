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

} // namespace

HumToBandDialog::HumToBandDialog(AudioSession& sessionToUse,
                                 te::EditItemID targetClipId,
                                 AudioToMidiMode initialMode,
                                 bool focusBackingBand,
                                 NormaLookAndFeel& lookAndFeel,
                                 std::function<void()> onChangedCallback,
                                 bool sketchModeIn,
                                 bool runAnalysisOnOpen)
    : session(sessionToUse),
      clipId(targetClipId),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback)),
      sketchMode(sketchModeIn),
      midiOnly(! focusBackingBand && ! sketchModeIn)
{
    setSize(px(norma::core::space::s48 * 16.0f),
            px(norma::core::space::s48 * (midiOnly ? 10.6f : 12.8f)));

    titleLabel.setText(sketchMode ? "Song Sketch" : midiOnly ? "Audio to MIDI" : "Hum to Band",
                       juce::dontSendNotification);
    titleLabel.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(titleLabel);

    juce::String clipTitle = "Selected Audio Region";
    if (auto* clip = te::findClipForID(session.getEdit(), clipId))
        if (clip->getName().isNotEmpty())
            clipTitle = clip->getName();

    clipNameLabel.setText(clipTitle, juce::dontSendNotification);
    clipNameLabel.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(clipNameLabel);

    modeLabel.setText("Mode", juce::dontSendNotification);
    modeLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(modeLabel);

    // The user says what the audio is; the analysis never re-routes a voice to drums.
    for (const auto mode : { AudioToMidiMode::melodyMonophonic, AudioToMidiMode::bassMonophonic,
                             AudioToMidiMode::polyphonic, AudioToMidiMode::drumsPercussion })
        modeBox.addItem(AudioToMidiEngine::modeLabel(mode), modeToComboId(mode));
    modeBox.setSelectedId(modeToComboId(initialMode), juce::dontSendNotification);
    modeBox.onChange = [this] {
        chordsEditedByUser = false;
        updateNoteControls();
        startAnalysis();
    };
    addAndMakeVisible(modeBox);

    reanalyzeButton.onClick = [this] {
        chordsEditedByUser = false;
        startAnalysis();
    };
    addAndMakeVisible(reanalyzeButton);

    for (auto* badge : { &backendBadge, &tempoBadge, &keyBadge, &notesBadge }) {
        badge->setFont(laf.makeFont(norma::core::text::meta));
        badge->setJustificationType(juce::Justification::centred);
        addAndMakeVisible(badge);
    }
    backendBadge.setText("Backend: Initializing", juce::dontSendNotification);
    tempoBadge.setText("Tempo: ...", juce::dontSendNotification);
    keyBadge.setText("Key: ...", juce::dontSendNotification);
    notesBadge.setText("Notes: 0", juce::dontSendNotification);

    halfTempoButton.setTooltip("Halve the detected tempo.");
    doubleTempoButton.setTooltip("Double the detected tempo.");
    earlierButton.setTooltip("Move beat 1 one beat earlier.");
    laterButton.setTooltip("Move beat 1 one beat later.");
    halfTempoButton.onClick = [this] { applyTempoFactor(0.5); };
    doubleTempoButton.onClick = [this] { applyTempoFactor(2.0); };
    earlierButton.onClick = [this] { applyDownbeatShift(-1); };
    laterButton.onClick = [this] { applyDownbeatShift(1); };
    for (auto* button : { &halfTempoButton, &doubleTempoButton, &earlierButton, &laterButton }) {
        button->setEnabled(false);
        addAndMakeVisible(button);
    }

    feelLabel.setText("Feel", juce::dontSendNotification);
    feelLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(feelLabel);
    feelBox.addItem("None", 1);
    feelBox.addItem("Acoustic / Indie", 2);
    feelBox.addItem("Warm Pop", 3);
    feelBox.addItem("Lo-fi / Chill", 4);
    feelBox.addItem("Funk / Groove", 5);
    feelBox.addItem("Jazz", 6);
    feelBox.addItem("Cinematic", 7);
    feelBox.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(feelBox);

    writeSectionsToggle.setToggleState(true, juce::dontSendNotification);
    if (! ArrangementController::getSections(session.getEdit()).empty()) {
        writeSectionsToggle.setToggleState(false, juce::dontSendNotification);
        writeSectionsToggle.setEnabled(false);
        writeSectionsToggle.setTooltip("This song already has sections.");
    }
    addAndMakeVisible(writeSectionsToggle);

    muteMelodyToggle.setToggleState(sketchMode, juce::dontSendNotification);
    muteMelodyToggle.setTooltip("Keeps the MIDI melody silent so you hear your own voice.");
    addAndMakeVisible(muteMelodyToggle);

    previewButton.onClick = [this] { togglePreview(); };
    addAndMakeVisible(previewButton);

    sensitivityLabel.setText("Sensitivity", juce::dontSendNotification);
    splitLabel.setText("Note Split", juce::dontSendNotification);
    quantizeLabel.setText("Quantize", juce::dontSendNotification);
    for (auto* label : { &sensitivityLabel, &splitLabel, &quantizeLabel }) {
        label->setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(label);
    }

    setUpNoteSlider(sensitivitySlider, "Higher lets quieter, less certain sounds become notes.");
    setUpNoteSlider(splitSlider, "Higher splits pitch changes and repeated notes more readily. "
                                 "Lower keeps slides and vibrato as one note.");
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
    quantizeSlider.setTextValueSuffix("%");
    quantizeSlider.setTooltip("Moves note starts toward the project's 1/16 grid when applied. 0% keeps your timing.");
    addAndMakeVisible(quantizeSlider);

    chordsLabel.setText("Chords", juce::dontSendNotification);
    chordsLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(chordsLabel);

    chordsEditor.setFont(laf.makeFont(norma::core::text::body));
    chordsEditor.setTextToShowWhenEmpty("C | Am | F | G", NormaLookAndFeel::colour(laf.theme().text_tertiary));
    chordsEditor.onTextChange = [this] {
        if (! settingChordsText)
            chordsEditedByUser = true;
    };
    addAndMakeVisible(chordsEditor);

    // The take keeps its timing on the project's tempo unless the user asks to adapt the tempo.
    // A sketch dropped on a blank project wants its own tempo.
    const bool blankSketch = sketchMode && SongSketch::isBlankForSketch(session.getEdit(), clipId);
    applyTempoToggle.setToggleState(blankSketch, juce::dontSendNotification);
    applyTempoToggle.setTooltip("Set the project tempo (and meter) from this take. Off keeps the project's tempo.");
    rubatoToggle.setToggleState(false, juce::dontSendNotification);
    rubatoToggle.setTooltip("With Adapt Project Tempo: follow the take's tempo beat by beat.");
    applyChordsToggle.setToggleState(true, juce::dontSendNotification);
    pitchBendsToggle.setToggleState(true, juce::dontSendNotification);

    for (auto* toggle : { &applyTempoToggle, &rubatoToggle, &applyChordsToggle, &pitchBendsToggle }) {
        toggle->onClick = [this] {
            if (! applyTempoToggle.getToggleState())
                rubatoToggle.setToggleState(false, juce::dontSendNotification);
            rubatoToggle.setEnabled(applyTempoToggle.getToggleState());
            if (resultReady.load(std::memory_order_acquire))
                showResult(getResult()); // the tempo hint depends on Adapt Project Tempo
        };
        addAndMakeVisible(toggle);
    }
    rubatoToggle.setEnabled(applyTempoToggle.getToggleState());

    bandHeaderLabel.setText("Komites players will play along with your hum.", juce::dontSendNotification);
    bandHeaderLabel.setFont(laf.makeFont(norma::core::text::strong));
    addAndMakeVisible(bandHeaderLabel);

    bassToggle.setToggleState(true, juce::dontSendNotification);
    drumsToggle.setToggleState(true, juce::dontSendNotification);
    combinedBandToggle.setToggleState(false, juce::dontSendNotification);
    keysToggle.setToggleState(false, juce::dontSendNotification);
    guitarToggle.setToggleState(false, juce::dontSendNotification);

    for (auto* toggle : { &drumsToggle, &bassToggle, &combinedBandToggle, &keysToggle, &guitarToggle }) {
        toggle->onClick = [this] { syncBandToggles(); };
        addAndMakeVisible(toggle);
    }

    bandNoteLabel.setFont(laf.makeFont(norma::core::text::meta));
    bandNoteLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(bandNoteLabel);
    syncBandToggles();

    statusLabel.setText("Ready", juce::dontSendNotification);
    statusLabel.setFont(laf.makeFont(norma::core::text::meta));
    statusLabel.setJustificationType(juce::Justification::topLeft);
    statusLabel.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(statusLabel);

    if (sketchMode)
        buildBandButton.setButtonText("Create Sketch");

    cancelButton.onClick = [this] { closeDialog(); };
    applyMidiButton.onClick = [this] { applyMidiOnly(); };
    buildBandButton.onClick = [this] { applyBackingBand(); };

    applyMidiButton.setEnabled(false);
    buildBandButton.setEnabled(false);

    addAndMakeVisible(cancelButton);
    addAndMakeVisible(applyMidiButton);
    addAndMakeVisible(buildBandButton);

    if (midiOnly) {
        applyMidiButton.setButtonText("Create MIDI Track");
        for (juce::Component* c : { static_cast<juce::Component*>(&bandHeaderLabel), static_cast<juce::Component*>(&bandNoteLabel),
                                    static_cast<juce::Component*>(&drumsToggle), static_cast<juce::Component*>(&bassToggle),
                                    static_cast<juce::Component*>(&combinedBandToggle), static_cast<juce::Component*>(&keysToggle),
                                    static_cast<juce::Component*>(&guitarToggle), static_cast<juce::Component*>(&feelLabel),
                                    static_cast<juce::Component*>(&feelBox), static_cast<juce::Component*>(&writeSectionsToggle),
                                    static_cast<juce::Component*>(&muteMelodyToggle), static_cast<juce::Component*>(&buildBandButton) })
            c->setVisible(false);
    }

    updateNoteControls();
    applyThemeColours();
    refreshSketchControls(getResult());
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

    titleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    clipNameLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    for (auto* label : { &modeLabel, &chordsLabel, &sensitivityLabel, &splitLabel, &quantizeLabel, &feelLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    bandHeaderLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    bandNoteLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    statusLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    for (auto* badge : { &backendBadge, &tempoBadge, &keyBadge, &notesBadge }) {
        badge->setColour(juce::Label::backgroundColourId, NormaLookAndFeel::colour(theme.surface_raised));
        badge->setColour(juce::Label::outlineColourId, NormaLookAndFeel::colour(theme.line_divider));
        badge->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    }

    auto& mainButton = midiOnly ? applyMidiButton : buildBandButton;
    mainButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(theme.accent_fill));
    mainButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(theme.accent_onFill));

    // The Quantize value box follows the appearance like every other slider value box.
    quantizeSlider.setColour(juce::Slider::textBoxTextColourId, NormaLookAndFeel::colour(theme.text_primary));
    quantizeSlider.setColour(juce::Slider::textBoxHighlightColourId,
                             NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.35f));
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
    return 1; // Voice / Hum is the default, also for callers that still pass Auto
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

void HumToBandDialog::updateNoteControls()
{
    // Sensitivity and Note Split drive the melody segmenter; Chords and Drums have their own detectors.
    const bool mono = AudioToMidiEngine::isMonophonicMode(selectedMode());
    for (juce::Component* c : { static_cast<juce::Component*>(&sensitivitySlider), static_cast<juce::Component*>(&splitSlider),
                                static_cast<juce::Component*>(&sensitivityLabel), static_cast<juce::Component*>(&splitLabel) })
        c->setEnabled(mono);

    const juce::String why = "Sensitivity and Note Split shape Voice / Hum and Bass notes; Chords and Drums find notes their own way.";
    sensitivitySlider.setTooltip(mono ? "Higher lets quieter, less certain sounds become notes." : why);
    splitSlider.setTooltip(mono ? "Higher splits pitch changes and repeated notes more readily. "
                                  "Lower keeps slides and vibrato as one note."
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

void HumToBandDialog::syncBandToggles()
{
    const bool combined = combinedBandToggle.getToggleState();
    drumsToggle.setEnabled(! combined);
    bassToggle.setEnabled(! combined);
    updateBandNote();
}

void HumToBandDialog::updateBandNote()
{
    int players = 0;

    if (combinedBandToggle.getToggleState()) {
        ++players;
    } else {
        if (drumsToggle.getToggleState())
            ++players;
        if (bassToggle.getToggleState())
            ++players;
    }

    if (keysToggle.getToggleState())
        ++players;
    if (guitarToggle.getToggleState())
        ++players;

    bandNoteLabel.setText(players > 2 ? "Two players can play at once; the rest wait."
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
    applyOpts.undoLabel = withBand ? "Hum to Band" : "Audio to MIDI";

    if (withBand) {
        if (combinedBandToggle.getToggleState()) {
            applyOpts.bandInstruments.add("drums+bass");
        } else {
            if (drumsToggle.getToggleState()) applyOpts.bandInstruments.add("drums");
            if (bassToggle.getToggleState()) applyOpts.bandInstruments.add("bass");
        }
        if (keysToggle.getToggleState()) applyOpts.bandInstruments.add("keys");
        if (guitarToggle.getToggleState()) applyOpts.bandInstruments.add("guitar");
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
    drumsToggle.setToggleState(drumsOn, juce::dontSendNotification);
    bassToggle.setToggleState(bassOn, juce::dontSendNotification);
    combinedBandToggle.setToggleState(combinedOn, juce::dontSendNotification);
    keysToggle.setToggleState(keysOn, juce::dontSendNotification);
    guitarToggle.setToggleState(guitarOn, juce::dontSendNotification);
    syncBandToggles();
}

juce::String HumToBandDialog::getBandNoteTextForTests() const
{
    return bandNoteLabel.getText();
}

bool HumToBandDialog::areDrumsAndBassBandTogglesEnabledForTests() const noexcept
{
    return drumsToggle.isEnabled() && bassToggle.isEnabled();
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
        statusLabel.setText("Audio clip is no longer available.", juce::dontSendNotification);
        return;
    }

    const auto pos = waveClip->getPosition();
    const double lengthSec = pos.getLength().inSeconds();
    if (lengthSec <= 0.005) {
        statusLabel.setText("Audio clip duration is empty.", juce::dontSendNotification);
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
    statusLabel.setText("Analyzing the take...", juce::dontSendNotification);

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
                                                                  : juce::String("Failed to extract clip audio.");
                } else {
                    extractError = "Audio clip is no longer available.";
                }
            } else {
                extractError = "Audio clip is no longer available.";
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
                    res.error = extractError.isNotEmpty() ? extractError : juce::String("Failed to extract clip audio.");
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
    if (analyzing.load(std::memory_order_acquire)) {
        spinnerPhase += 0.14f;
        if (spinnerPhase > juce::MathConstants<float>::twoPi)
            spinnerPhase -= juce::MathConstants<float>::twoPi;
        repaint(previewBounds);
    }

    if (workerDonePendingUi.exchange(false, std::memory_order_acq_rel))
        onWorkerCompleted();

    if (resegmentPending && ! analyzing.load(std::memory_order_acquire)
        && (juce::Time::currentTimeMillis() - resegmentRequestMs >= 60)) {
        runResegment();
    }

    if (! session.getSketchPreviewPlayer().isPlaying()
        && previewButton.getButtonText() == "Stop Preview")
        previewButton.setButtonText("Preview");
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

juce::String HumToBandDialog::formatChordsBarString(const AudioToMidiResult& res)
{
    if (res.inferredChords.empty())
        return {};

    juce::StringArray tokens;
    for (const auto& c : res.inferredChords) {
        if (c.name.trim().isNotEmpty())
            tokens.add(c.name.trim());
    }
    return tokens.joinIntoString(" | ");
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
        backendBadge.setText("Backend: Failed", juce::dontSendNotification);
        statusLabel.setText(snapshot.error.isNotEmpty() ? snapshot.error : "Transcription failed.",
                            juce::dontSendNotification);
        repaint();
        return;
    }

    resultReady.store(true, std::memory_order_release);
    sections = SongSketch::proposeSections(snapshot);
    showResult(snapshot);

    // A slider moved while the analysis ran: the worker read the old values.
    if (resegmentPending)
        runResegment();
}

void HumToBandDialog::showResult(const AudioToMidiResult& res)
{
    const juce::String backendShort = res.backend.isNotEmpty()
                                          ? res.backend
                                          : (res.usedOnnx ? "ONNX" : "DSP");
    backendBadge.setText(backendShort, juce::dontSendNotification);
    tempoBadge.setText(juce::String(res.beatGrid.bpm, 1) + " BPM "
                           + juce::String(res.beatGrid.numerator) + "/"
                           + juce::String(res.beatGrid.denominator),
                       juce::dontSendNotification);
    keyBadge.setText(res.keyEstimate.displayName.isNotEmpty()
                         ? res.keyEstimate.displayName
                         : "Unknown Key",
                     juce::dontSendNotification);
    const int noteCount = static_cast<int>(res.notes.size());
    notesBadge.setText(juce::String(noteCount) + (noteCount == 1 ? " note" : " notes"),
                       juce::dontSendNotification);

    if (! chordsEditedByUser) {
        const juce::ScopedValueSetter<bool> programmatic(settingChordsText, true);
        chordsEditor.setText(formatChordsBarString(res), juce::dontSendNotification);
    }

    const bool hasNotes = ! res.notes.empty();
    applyMidiButton.setEnabled(hasNotes);
    buildBandButton.setEnabled(hasNotes || ! res.inferredChords.empty());

    juce::StringArray status;
    if (res.conditioning.channelUsed >= 0)
        status.add(juce::String("Used the ") + (res.conditioning.channelUsed == 0 ? "left" : "right")
                   + " channel; the other was much quieter.");
    if (res.diagnosis.isNotEmpty())
        status.add(res.diagnosis);

    // The take keeps the project's tempo unless Adapt is on. Say so when the two clearly differ;
    // half or double the project tempo is the beat tracker's octave error, not a different tempo.
    if (hasNotes && res.beatGrid.ok && ! applyTempoToggle.getToggleState()) {
        if (auto* clip = te::findClipForID(session.getEdit(), clipId)) {
            auto& tempo = session.getEdit().tempoSequence;
            const double projectBpm = tempo.getTempoAt(tempo.toBeats(clip->getPosition().getStart())).getBpm();
            const double ratio = projectBpm > 0.0 ? res.beatGrid.bpm / projectBpm : 1.0;
            const bool sameTempo = std::abs(ratio - 1.0) < 0.04 || std::abs(ratio - 2.0) < 0.08 || std::abs(ratio - 0.5) < 0.02;
            if (! sameTempo)
                status.add("The take sounds like " + juce::String(juce::roundToInt(res.beatGrid.bpm))
                           + " BPM and the project runs at " + juce::String(juce::roundToInt(projectBpm))
                           + " BPM. If you sang without the click, tick Adapt Project Tempo.");
        }
    }
    if (status.isEmpty())
        status.add("Ready. Check the notes, then apply MIDI or build a backing band.");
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
    const bool canAdjust = res.ok && res.beatGrid.ok
                           && AudioToMidiEngine::isMonophonicMode(res.resolvedMode);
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
    if (previewButton.getButtonText() != "Preview")
        previewButton.setButtonText("Preview");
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
        statusLabel.setText("There is no audio to preview.", juce::dontSendNotification);
        return;
    }
    if (! res.ok) {
        statusLabel.setText("There is no result to preview.", juce::dontSendNotification);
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
                    safeThis->previewButton.setButtonText("Stop Preview");
                } else {
                    safeThis->previewButton.setButtonText("Preview");
                    safeThis->statusLabel.setText(error.isNotEmpty() ? error
                                                                     : juce::String("The preview could not play."),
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
        menu.addItem(8, "Merge with Next");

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
    else if (label == "Beat 1 Earlier")
        button = &earlierButton;
    else if (label == "Beat 1 Later")
        button = &laterButton;
    if (button == nullptr || ! button->isEnabled() || ! button->onClick)
        return false;
    button->onClick();
    return true;
}

void HumToBandDialog::setFeelForTest(int index)
{
    feelBox.setSelectedId(juce::jlimit(0, 6, index) + 1, juce::dontSendNotification);
}

juce::String HumToBandDialog::selectedBandFeel() const
{
    switch (feelBox.getSelectedId()) {
        case 2: return "acoustic indie";
        case 3: return "warm pop";
        case 4: return "lo-fi chill";
        case 5: return "funk groove";
        case 6: return "jazz";
        case 7: return "cinematic";
        default: return {};
    }
}

SketchApplyOptions HumToBandDialog::buildSketchApplyOptions() const
{
    SketchApplyOptions options;
    options.apply = buildApplyOptions(true, true);
    options.apply.bandFeel = selectedBandFeel();
    options.sections = sections;
    options.writeSections = writeSectionsToggle.getToggleState();
    options.muteMelody = muteMelodyToggle.getToggleState();
    options.replaceStarterDemo = sketchMode;
    options.undoLabel = sketchMode ? "Song Sketch" : "Hum to Band";
    return options;
}

bool HumToBandDialog::executeApply(bool withBand, bool writeChords)
{
    if (! resultReady.load(std::memory_order_acquire))
        return false;

    auto* clip = te::findClipForID(session.getEdit(), clipId);
    auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip);
    if (waveClip == nullptr) {
        statusLabel.setText("Audio clip could not be resolved.", juce::dontSendNotification);
        return false;
    }

    stopPreview();

    const auto res = getResult();
    bool applied = false;
    juce::String error;
    juce::String summary;
    double firstSectionBeat = 0.0;

    if (withBand) {
        const auto options = buildSketchApplyOptions();
        const auto receipt = SongSketch::applySongSketch(session, *waveClip, res, options);
        undo::sealOpenTransaction(session.getEdit());
        session.flushPendingDocumentChanges();
        applied = receipt.ok;
        error = receipt.error;
        summary = receipt.apply.summary;
        firstSectionBeat = receipt.firstSectionBeat;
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
        statusLabel.setText(error.isNotEmpty() ? error : "Apply failed.",
                            juce::dontSendNotification);
        return false;
    }

    if (withBand && sketchMode) {
        if (session.isCycleEnabled())
            session.setCycleEnabled(false);
        if (session.isPlaying())
            session.stop(false);
        session.setPositionBeats(firstSectionBeat);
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

void HumToBandDialog::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));
    sectionBlockBounds.clear();
    previewNoteArea = {};

    if (previewBounds.isEmpty())
        return;

    const auto pf = previewBounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
    g.fillRoundedRectangle(pf, norma::core::radius::md);

    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.drawRoundedRectangle(pf, norma::core::radius::md, norma::core::border::width);

    if (analyzing.load(std::memory_order_acquire)) {
        const auto centre = pf.getCentre();
        const float r = norma::core::space::s16;
        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y - norma::core::space::s8,
                          r, r, 0.0f, spinnerPhase, spinnerPhase + 4.4f, true);
        g.setColour(NormaLookAndFeel::colour(theme.accent_text));
        g.strokePath(arc, juce::PathStrokeType(norma::core::focus::width));

        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText("Extracting notes, beats, and chords...",
                   previewBounds.withTrimmedTop(px(norma::core::space::s24)),
                   juce::Justification::centred, false);
        return;
    }

    const auto res = getResult();
    if (! res.ok || res.notes.empty()) {
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        const juce::String message = res.ok && res.diagnosis.isNotEmpty()
                                         ? res.diagnosis
                                         : juce::String("No notes detected in this audio range.");
        g.drawFittedText(message, previewBounds.reduced(px(norma::core::space::s24)),
                         juce::Justification::centred, 3);
        return;
    }

    const int chordStripH = px(norma::core::space::s20);
    auto sectionStrip = previewBounds.withHeight(chordStripH).reduced(px(norma::core::space::s6), 0);
    const int stripsH = midiOnly ? chordStripH : chordStripH * 2; // the section strip sits above the chords
    auto chordStrip = previewBounds.withTop(previewBounds.getY() + stripsH - chordStripH)
                          .withHeight(chordStripH)
                          .reduced(px(norma::core::space::s6), 0);
    auto noteArea = previewBounds.withTrimmedTop(stripsH).reduced(px(norma::core::space::s8),
                                                                           px(norma::core::space::s8));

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

    const double sectionBpm = res.beatGrid.bpm > 20.0 && std::isfinite(res.beatGrid.bpm)
                                  ? res.beatGrid.bpm
                                  : 120.0;
    previewNoteArea = noteArea;
    previewTotalSeconds = totalSeconds;
    previewFirstDownbeat = std::isfinite(res.beatGrid.firstDownbeatSeconds)
                               ? res.beatGrid.firstDownbeatSeconds
                               : 0.0;
    previewBarLength = std::max(1.0e-6,
                                static_cast<double>(std::max(1, res.beatGrid.numerator)) * 60.0 / sectionBpm);

    // Section bar: one block per proposed section above the chord strip. Audio to MIDI alone
    // writes no sections, so it shows none.
    if (! midiOnly) {
        const auto sectionCol = NormaLookAndFeel::colour(laf.daw().track_midi);
        g.setFont(laf.makeFont(norma::core::text::meta));
        for (const auto& section : sections) {
            const double s0 = previewFirstDownbeat
                              + static_cast<double>(section.startBar) * previewBarLength;
            const double s1 = previewFirstDownbeat
                              + static_cast<double>(section.startBar + section.bars) * previewBarLength;
            if (s1 <= 0.0 || s0 >= totalSeconds) {
                sectionBlockBounds.push_back({});
                continue;
            }
            const float x0 = xFor(std::max(0.0, s0));
            const float x1 = std::min(xFor(totalSeconds), xFor(std::min(totalSeconds, s1)));
            const float width = std::max(0.0f, x1 - x0);
            auto block = juce::Rectangle<float>(x0,
                                                static_cast<float>(sectionStrip.getY()) + norma::core::space::s2,
                                                width,
                                                static_cast<float>(chordStripH) - norma::core::space::s4);
            sectionBlockBounds.push_back(block.toNearestInt());
            if (width <= 0.0f)
                continue;
            g.setColour(sectionCol.withAlpha(kSectionChipAlpha));
            g.fillRoundedRectangle(block, norma::core::radius::xs);
            g.setColour(sectionCol);
            g.drawRoundedRectangle(block.reduced(norma::core::border::width * 0.5f),
                                   norma::core::radius::xs, norma::core::border::width);
            g.setColour(NormaLookAndFeel::colour(theme.solid_onFill));
            g.setFont(laf.makeFont(norma::core::text::meta));
            g.drawFittedText(section.name + " (" + juce::String(section.bars) + ")",
                             block.toNearestInt().reduced(px(norma::core::space::s4), 0),
                             juce::Justification::centredLeft, 1);
        }
    }

    // Bar lines from the detected downbeats, then subtle pitch grid lines.
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    for (const double downbeat : res.beatGrid.downbeatSeconds)
        if (downbeat >= 0.0 && downbeat <= totalSeconds)
            g.drawVerticalLine(juce::roundToInt(xFor(downbeat)),
                               static_cast<float>(noteArea.getY()),
                               static_cast<float>(noteArea.getBottom()));

    g.setColour(NormaLookAndFeel::colour(theme.line_divider).withAlpha(0.45f));
    for (int i = 1; i <= 3; ++i) {
        const float y = noteArea.getY() + (static_cast<float>(i) / 4.0f) * static_cast<float>(noteArea.getHeight());
        g.drawHorizontalLine(juce::roundToInt(y),
                             static_cast<float>(noteArea.getX()),
                             static_cast<float>(noteArea.getRight()));
    }

    // Chord strip header badges.
    g.setFont(laf.makeFont(norma::core::text::meta));
    const double gridBpm = res.beatGrid.bpm;
    for (const auto& c : res.inferredChords) {
        const double s0 = AudioToMidiEngine::quarterBeatsToSeconds(c.startBeat, res.beatGrid, gridBpm);
        const double s1 = std::min(totalSeconds, AudioToMidiEngine::quarterBeatsToSeconds(c.endBeat, res.beatGrid, gridBpm));
        if (s0 >= totalSeconds)
            continue;
        const float x0 = xFor(s0);
        const float w = std::max(norma::core::space::s24, xFor(s1) - x0 - norma::core::border::width * 2.0f);
        auto cell = juce::Rectangle<float>(x0, static_cast<float>(chordStrip.getY()) + norma::core::space::s2,
                                           w, static_cast<float>(chordStripH) - norma::core::space::s4);
        g.setColour(NormaLookAndFeel::colour(laf.daw().track_player).withAlpha(0.22f));
        g.fillRoundedRectangle(cell, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        g.drawFittedText(c.name, cell.toNearestInt(), juce::Justification::centred, 1);
    }

    const int pitchSpan = std::max(1, maxPitch - minPitch + 1);
    const float rowH = std::max(norma::core::space::s4, static_cast<float>(noteArea.getHeight()) / static_cast<float>(pitchSpan));
    const float barH = std::min(rowH, norma::core::space::s12);
    const auto yFor = [&](double midi) {
        const float normY = 1.0f - static_cast<float>(midi - minPitch) / static_cast<float>(pitchSpan);
        return static_cast<float>(noteArea.getY()) + normY * (static_cast<float>(noteArea.getHeight()) - rowH);
    };

    // Note bars.
    for (const auto& n : res.notes) {
        const float x = xFor(n.startSeconds);
        const float w = std::max(norma::core::space::s4, xFor(n.startSeconds + n.durationSeconds) - x - norma::core::border::width);
        const auto bar = juce::Rectangle<float>(x, yFor(n.pitch), w, barH);
        const float alpha = juce::jlimit(0.45f, 1.0f, static_cast<float>(n.velocity) / 127.0f);
        g.setColour(NormaLookAndFeel::colour(laf.daw().track_midi).withAlpha(alpha));
        g.fillRoundedRectangle(bar, norma::core::radius::xs * 0.5f);
    }

    // The sung pitch over the notes, so slides, vibrato and wrong splits are visible.
    // U4-13: decimate to one min/max pair per pixel column and keep it until the result or
    // preview geometry changes, so a long take draws hundreds of dots instead of tens of thousands.
    if (AudioToMidiEngine::isMonophonicMode(res.resolvedMode)) {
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

    // Min/Max pitch range hint in the corner.
    g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.drawText(midiNoteName(maxPitch),
               noteArea.withHeight(px(norma::core::space::s16)).reduced(px(norma::core::space::s4), 0),
               juce::Justification::topRight, false);
    g.drawText(midiNoteName(minPitch),
               noteArea.withTop(noteArea.getBottom() - px(norma::core::space::s16)).reduced(px(norma::core::space::s4), 0),
               juce::Justification::bottomRight, false);
}

void HumToBandDialog::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    const int gap8 = px(norma::core::space::s8);
    const int gap12 = px(norma::core::space::s12);
    const int ctrlMd = px(norma::core::size::controlMd);
    const int ctrlSm = px(norma::core::size::controlSm);

    // Header row.
    auto header = area.removeFromTop(px(norma::core::space::s32));
    titleLabel.setBounds(header.removeFromLeft(px(norma::core::space::s48 * 6.0f)));
    reanalyzeButton.setBounds(header.removeFromRight(px(norma::core::space::s48 * 2.1f)).withSizeKeepingCentre(px(norma::core::space::s48 * 2.1f), ctrlMd));
    header.removeFromRight(gap8);
    modeBox.setBounds(header.removeFromRight(px(norma::core::space::s48 * 3.2f)).withSizeKeepingCentre(px(norma::core::space::s48 * 3.2f), ctrlMd));
    header.removeFromRight(gap8);
    modeLabel.setBounds(header.removeFromRight(px(norma::core::space::s48)));

    clipNameLabel.setBounds(area.removeFromTop(px(norma::core::space::s16)));
    area.removeFromTop(gap8);

    // Badges row.
    auto badgeRow = area.removeFromTop(ctrlSm);
    const int badgeGap = px(norma::core::space::s8);
    const int badgeW = std::max(px(norma::core::space::s48), (badgeRow.getWidth() - badgeGap * 3) / 4);
    backendBadge.setBounds(badgeRow.removeFromLeft(badgeW));
    badgeRow.removeFromLeft(badgeGap);
    tempoBadge.setBounds(badgeRow.removeFromLeft(badgeW));
    badgeRow.removeFromLeft(badgeGap);
    keyBadge.setBounds(badgeRow.removeFromLeft(badgeW));
    badgeRow.removeFromLeft(badgeGap);
    notesBadge.setBounds(badgeRow);

    area.removeFromTop(gap8);

    // Reserve bottom sections cleanly so preview takes remaining center height.
    auto footer = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);
    statusLabel.setBounds(area.removeFromBottom(px(norma::core::space::s32)));
    area.removeFromBottom(gap8);

    // Band controls: header, one or two toggle rows, and the two-voice note.
    const std::array<juce::ToggleButton*, 5> bandToggles {
        &drumsToggle, &bassToggle, &combinedBandToggle, &keysToggle, &guitarToggle
    };
    const auto bandToggleFont = laf.makeFont(norma::core::text::label);
    const int toggleTextInset = px(norma::core::space::s4 + norma::core::size::iconMd
                                   + norma::core::space::s8);
    std::array<int, 5> bandToggleNatural {};
    int bandNaturalTotal = 0;

    for (size_t i = 0; i < bandToggles.size(); ++i) {
        bandToggleNatural[i] = toggleTextInset
                               + static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(
                                     bandToggleFont, bandToggles[i]->getButtonText())))
                               + px(norma::core::space::s8);
        bandNaturalTotal += bandToggleNatural[i];
    }

    bandNaturalTotal += gap8 * (static_cast<int>(bandToggles.size()) - 1);
    const bool bandTogglesNeedTwoRows = bandNaturalTotal > area.getWidth();

    std::array<juce::Rectangle<int>, 2> bandToggleRows {};

    if (! midiOnly) {
        bandNoteLabel.setBounds(area.removeFromBottom(px(norma::core::space::s16)));
        area.removeFromBottom(px(norma::core::space::s4));

        if (bandTogglesNeedTwoRows) {
            bandToggleRows[1] = area.removeFromBottom(ctrlMd);
            area.removeFromBottom(px(norma::core::space::s4));
            bandToggleRows[0] = area.removeFromBottom(ctrlMd);
        } else {
            bandToggleRows[0] = area.removeFromBottom(ctrlMd);
        }

        area.removeFromBottom(px(norma::core::space::s4));
        bandHeaderLabel.setBounds(area.removeFromBottom(px(norma::core::space::s20)));
        area.removeFromBottom(gap8);
    }

    auto optionsRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);

    auto chordsRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);

    auto notesRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);

    juce::Rectangle<int> sketchOptionsRow;

    if (! midiOnly) {
        sketchOptionsRow = area.removeFromBottom(ctrlMd);
        area.removeFromBottom(gap8);
    }

    auto tempoRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);

    previewBounds = area;

    // Note controls: three equal groups of label + slider, tighter inside a group than between groups.
    const int labelW = px(norma::core::space::s48 + norma::core::space::s12);
    const int groupGap = px(norma::core::space::s24);
    const int groupW = (notesRow.getWidth() - groupGap * 2) / 3;
    auto sensGroup = notesRow.removeFromLeft(groupW);
    notesRow.removeFromLeft(groupGap);
    auto splitGroup = notesRow.removeFromLeft(groupW);
    notesRow.removeFromLeft(groupGap);
    auto quantGroup = notesRow;
    sensitivityLabel.setBounds(sensGroup.removeFromLeft(labelW));
    sensitivitySlider.setBounds(sensGroup);
    splitLabel.setBounds(splitGroup.removeFromLeft(labelW));
    splitSlider.setBounds(splitGroup);
    quantizeLabel.setBounds(quantGroup.removeFromLeft(labelW));
    quantizeSlider.setBounds(quantGroup);

    // Chords row.
    chordsLabel.setBounds(chordsRow.removeFromLeft(labelW));
    chordsEditor.setBounds(chordsRow);

    // Timing & MIDI options row.
    applyTempoToggle.setBounds(optionsRow.removeFromLeft(px(norma::core::space::s48 * 3.4f)));
    const int toggleW = px(norma::core::space::s48 * 2.4f);
    rubatoToggle.setBounds(optionsRow.removeFromLeft(toggleW));
    applyChordsToggle.setBounds(optionsRow.removeFromLeft(toggleW));
    pitchBendsToggle.setBounds(optionsRow.removeFromLeft(toggleW));

    // Sketch toggles row.
    writeSectionsToggle.setBounds(sketchOptionsRow.removeFromLeft(px(norma::core::space::s48 * 2.6f)));
    sketchOptionsRow.removeFromLeft(gap8);
    muteMelodyToggle.setBounds(sketchOptionsRow.removeFromLeft(px(norma::core::space::s48 * 3.4f)));

    // Tempo buttons and feel row.
    halfTempoButton.setBounds(tempoRow.removeFromLeft(px(norma::core::space::s48 * 1.35f)));
    tempoRow.removeFromLeft(gap8);
    doubleTempoButton.setBounds(tempoRow.removeFromLeft(px(norma::core::space::s48 * 1.35f)));
    tempoRow.removeFromLeft(gap8);
    earlierButton.setBounds(tempoRow.removeFromLeft(px(norma::core::space::s48 * 2.2f)));
    tempoRow.removeFromLeft(gap8);
    laterButton.setBounds(tempoRow.removeFromLeft(px(norma::core::space::s48 * 2.2f)));
    feelBox.setBounds(tempoRow.removeFromRight(px(norma::core::space::s48 * 3.0f)));
    tempoRow.removeFromRight(gap8);
    feelLabel.setBounds(tempoRow.removeFromRight(px(norma::core::space::s48 * 0.9f)));

    // Band toggles: one row when they fit, otherwise two.
    const auto layBandRow = [&] (juce::Rectangle<int> row, int first, int lastExclusive) {
        const int count = lastExclusive - first;
        if (count <= 0)
            return;

        int naturalSum = 0;
        for (int i = first; i < lastExclusive; ++i)
            naturalSum += bandToggleNatural[static_cast<size_t>(i)];

        // Natural widths with an even gap when they fit; else share the row by natural width.
        const int gapWide = px(norma::core::space::s24);

        if (naturalSum + gapWide * (count - 1) <= row.getWidth()) {
            int x = row.getX();

            for (int i = first; i < lastExclusive; ++i) {
                const int width = bandToggleNatural[static_cast<size_t>(i)];
                bandToggles[static_cast<size_t>(i)]->setBounds(x, row.getY(), width, row.getHeight());
                x += width + gapWide;
            }

            return;
        }

        const int usable = juce::jmax(1, row.getWidth() - gap8 * (count - 1));
        int x = row.getX();

        for (int i = first; i < lastExclusive; ++i) {
            const int width = i == lastExclusive - 1
                                  ? juce::jmax(1, row.getRight() - x)
                                  : juce::jmax(1, usable * bandToggleNatural[static_cast<size_t>(i)]
                                                     / juce::jmax(1, naturalSum));
            bandToggles[static_cast<size_t>(i)]->setBounds(x, row.getY(), width, row.getHeight());
            x += width + gap8;
        }
    };

    if (bandTogglesNeedTwoRows) {
        layBandRow(bandToggleRows[0], 0, 3);
        layBandRow(bandToggleRows[1], 3, 5);
    } else {
        layBandRow(bandToggleRows[0], 0, 5);
    }

    // Footer action buttons.
    cancelButton.setBounds(footer.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
    footer.removeFromLeft(gap8);
    previewButton.setBounds(footer.removeFromLeft(px(norma::core::space::s48 * 2.1f)));
    if (! midiOnly) {
        buildBandButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 3.4f)));
        footer.removeFromRight(gap8);
    }
    applyMidiButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 2.8f)));
}

} // namespace kantus
