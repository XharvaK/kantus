#include "ui/HumToBandDialog.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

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

} // namespace

HumToBandDialog::HumToBandDialog(AudioSession& sessionToUse,
                                 te::EditItemID targetClipId,
                                 AudioToMidiMode initialMode,
                                 bool focusBackingBand,
                                 NormaLookAndFeel& lookAndFeel,
                                 std::function<void()> onChangedCallback)
    : session(sessionToUse),
      clipId(targetClipId),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(px(norma::core::space::s48 * 16.0f),
            px(norma::core::space::s48 * 11.6f));

    titleLabel.setText("Audio to MIDI & Hum to Band", juce::dontSendNotification);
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

    modeBox.addItem("Auto-Detect", 1);
    modeBox.addItem("Melody / Hum", 2);
    modeBox.addItem("Bass", 3);
    modeBox.addItem("Polyphonic Chords", 4);
    modeBox.addItem("Drums / Perc", 5);
    modeBox.setSelectedId(modeToComboId(initialMode), juce::dontSendNotification);
    modeBox.onChange = [this] { startAnalysis(); };
    addAndMakeVisible(modeBox);

    reanalyzeButton.onClick = [this] { startAnalysis(); };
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

    chordsLabel.setText("Chords", juce::dontSendNotification);
    chordsLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(chordsLabel);

    chordsEditor.setFont(laf.makeFont(norma::core::text::body));
    chordsEditor.setTextToShowWhenEmpty("C | Am | F | G", NormaLookAndFeel::colour(laf.theme().text_tertiary));
    addAndMakeVisible(chordsEditor);

    applyTempoToggle.setToggleState(focusBackingBand, juce::dontSendNotification);
    rubatoToggle.setToggleState(false, juce::dontSendNotification);
    applyChordsToggle.setToggleState(true, juce::dontSendNotification);
    pitchBendsToggle.setToggleState(true, juce::dontSendNotification);

    for (auto* toggle : { &applyTempoToggle, &rubatoToggle, &applyChordsToggle, &pitchBendsToggle }) {
        toggle->onClick = [this] {
            if (! applyTempoToggle.getToggleState())
                rubatoToggle.setToggleState(false, juce::dontSendNotification);
            rubatoToggle.setEnabled(applyTempoToggle.getToggleState());
        };
        addAndMakeVisible(toggle);
    }
    rubatoToggle.setEnabled(applyTempoToggle.getToggleState());

    quantizeLabel.setText("Quantize", juce::dontSendNotification);
    quantizeLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(quantizeLabel);

    quantizeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    quantizeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false,
                                   px(norma::core::space::s48 * 1.1f),
                                   px(norma::core::size::controlSm));
    quantizeSlider.setRange(0.0, 100.0, 5.0);
    quantizeSlider.setValue(0.0, juce::dontSendNotification);
    quantizeSlider.setTextValueSuffix("%");
    addAndMakeVisible(quantizeSlider);

    bandHeaderLabel.setText("Backing Band (Komites)", juce::dontSendNotification);
    bandHeaderLabel.setFont(laf.makeFont(norma::core::text::strong));
    addAndMakeVisible(bandHeaderLabel);

    genreLabel.setText("Genre", juce::dontSendNotification);
    genreLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(genreLabel);

    genreBox.addItem("Pop", 1);
    genreBox.addItem("Rock", 2);
    genreBox.addItem("Jazz", 3);
    genreBox.addItem("Funk", 4);
    genreBox.addItem("Lo-Fi", 5);
    genreBox.addItem("Metal", 6);
    genreBox.addItem("Electronic", 7);
    genreBox.addItem("Balkan", 8);
    genreBox.setSelectedId(1, juce::dontSendNotification);
    genreBox.onChange = [this] { startAnalysis(); };
    addAndMakeVisible(genreBox);

    drummerToggle.setToggleState(true, juce::dontSendNotification);
    bassToggle.setToggleState(true, juce::dontSendNotification);
    keysToggle.setToggleState(true, juce::dontSendNotification);
    guitarToggle.setToggleState(false, juce::dontSendNotification);
    percussionToggle.setToggleState(false, juce::dontSendNotification);
    stringsToggle.setToggleState(false, juce::dontSendNotification);
    hornsToggle.setToggleState(false, juce::dontSendNotification);

    for (auto* toggle : { &drummerToggle, &bassToggle, &keysToggle, &guitarToggle,
                          &percussionToggle, &stringsToggle, &hornsToggle })
        addAndMakeVisible(toggle);

    statusLabel.setText("Ready", juce::dontSendNotification);
    statusLabel.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(statusLabel);

    cancelButton.onClick = [this] { closeDialog(); };
    applyMidiButton.onClick = [this] { applyMidiOnly(); };
    buildBandButton.onClick = [this] { applyBackingBand(); };

    applyMidiButton.setEnabled(false);
    buildBandButton.setEnabled(false);

    addAndMakeVisible(cancelButton);
    addAndMakeVisible(applyMidiButton);
    addAndMakeVisible(buildBandButton);

    applyThemeColours();
    startTimerHz(30);
    startAnalysis();
}

HumToBandDialog::~HumToBandDialog()
{
    stopTimer();
    stopWorker();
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
    modeLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    chordsLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    quantizeLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    bandHeaderLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    genreLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    statusLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));

    for (auto* badge : { &backendBadge, &tempoBadge, &keyBadge, &notesBadge }) {
        badge->setColour(juce::Label::backgroundColourId, NormaLookAndFeel::colour(theme.surface_raised));
        badge->setColour(juce::Label::outlineColourId, NormaLookAndFeel::colour(theme.line_divider));
        badge->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    }

    buildBandButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(theme.accent_fill));
    buildBandButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(theme.accent_onFill));
}

int HumToBandDialog::modeToComboId(AudioToMidiMode mode) noexcept
{
    switch (mode) {
        case AudioToMidiMode::melodyMonophonic: return 2;
        case AudioToMidiMode::bassMonophonic: return 3;
        case AudioToMidiMode::polyphonic: return 4;
        case AudioToMidiMode::drumsPercussion: return 5;
        default: return 1;
    }
}

AudioToMidiMode HumToBandDialog::selectedMode() const
{
    switch (modeBox.getSelectedId()) {
        case 2: return AudioToMidiMode::melodyMonophonic;
        case 3: return AudioToMidiMode::bassMonophonic;
        case 4: return AudioToMidiMode::polyphonic;
        case 5: return AudioToMidiMode::drumsPercussion;
        default: return AudioToMidiMode::autoDetect;
    }
}

void HumToBandDialog::stopWorker()
{
    cancelFlag.store(true, std::memory_order_release);
    if (workerThread.joinable())
        workerThread.join();
    cancelFlag.store(false, std::memory_order_release);
    analyzing.store(false, std::memory_order_release);
}

void HumToBandDialog::startAnalysis()
{
    stopWorker();

    auto* clip = te::findClipForID(session.getEdit(), clipId);
    auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip);
    if (waveClip == nullptr) {
        statusLabel.setText("Audio clip is no longer available.", juce::dontSendNotification);
        return;
    }

    juce::AudioBuffer<float> clipAudio;
    double clipSampleRate = 0.0;
    juce::String extractError;
    if (! AudioToMidiWorkflow::extractClipAudio(session.getEdit(), *waveClip,
                                                clipAudio, clipSampleRate, extractError)) {
        statusLabel.setText(extractError.isNotEmpty() ? extractError : "Failed to extract clip audio.",
                            juce::dontSendNotification);
        return;
    }

    AudioToMidiOptions opts;
    opts.mode = selectedMode();
    opts.preferOnnx = true;
    opts.preferDirectMl = true;
    opts.extractPitchBends = pitchBendsToggle.getToggleState();
    opts.inferChords = true;
    const double quant = quantizeSlider.getValue() / 100.0;
    opts.snapToBeatGrid = quant > 0.01;
    opts.quantizeStrength = quant;
    opts.harmonyGenre = genreBox.getText().trim().toLowerCase();
    if (opts.harmonyGenre.isEmpty())
        opts.harmonyGenre = "pop";

    analyzing.store(true, std::memory_order_release);
    workerDonePendingUi.store(false, std::memory_order_release);
    resultReady.store(false, std::memory_order_release);
    applyMidiButton.setEnabled(false);
    buildBandButton.setEnabled(false);
    statusLabel.setText("Analyzing audio via ONNX DirectML...", juce::dontSendNotification);

    workerThread = std::thread([this,
                                audio = std::move(clipAudio),
                                sr = clipSampleRate,
                                opts]() mutable {
        auto res = AudioToMidiEngine::transcribeBuffer(audio, sr, opts, &cancelFlag);
        {
            std::lock_guard<std::mutex> lock(workerMutex);
            latestResult = std::move(res);
        }
        analyzing.store(false, std::memory_order_release);
        workerDonePendingUi.store(true, std::memory_order_release);
    });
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
        backendBadge.setText("Backend: Failed", juce::dontSendNotification);
        statusLabel.setText(snapshot.error.isNotEmpty() ? snapshot.error : "Transcription failed.",
                            juce::dontSendNotification);
        repaint();
        return;
    }

    resultReady.store(true, std::memory_order_release);

    const juce::String backendShort = snapshot.backend.isNotEmpty()
                                          ? snapshot.backend
                                          : (snapshot.usedOnnx ? "ONNX" : "DSP");
    backendBadge.setText(backendShort, juce::dontSendNotification);
    tempoBadge.setText(juce::String(snapshot.beatGrid.bpm, 1) + " BPM "
                           + juce::String(snapshot.beatGrid.numerator) + "/"
                           + juce::String(snapshot.beatGrid.denominator),
                       juce::dontSendNotification);
    keyBadge.setText(snapshot.keyEstimate.displayName.isNotEmpty()
                         ? snapshot.keyEstimate.displayName
                         : "Unknown Key",
                     juce::dontSendNotification);
    notesBadge.setText(juce::String(static_cast<int>(snapshot.notes.size())) + " notes ("
                           + juce::String(juce::roundToInt(snapshot.elapsedMs)) + " ms)",
                       juce::dontSendNotification);

    const auto chordStr = formatChordsBarString(snapshot);
    chordsEditor.setText(chordStr, juce::dontSendNotification);

    const bool hasNotes = ! snapshot.notes.empty();
    applyMidiButton.setEnabled(hasNotes);
    buildBandButton.setEnabled(hasNotes || ! snapshot.inferredChords.empty());
    statusLabel.setText("Ready. Review notes and chords, then apply MIDI or build a backing band.",
                        juce::dontSendNotification);
    repaint();
}

AudioToMidiResult HumToBandDialog::getResult() const
{
    std::lock_guard<std::mutex> lock(workerMutex);
    return latestResult;
}

bool HumToBandDialog::executeApply(bool withBand)
{
    if (! resultReady.load(std::memory_order_acquire))
        return false;

    auto* clip = te::findClipForID(session.getEdit(), clipId);
    auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip);
    if (waveClip == nullptr) {
        statusLabel.setText("Audio clip could not be resolved.", juce::dontSendNotification);
        return false;
    }

    const auto res = getResult();

    AudioToMidiApplyOptions applyOpts;
    applyOpts.writeMidi = true;
    applyOpts.writePitchBends = pitchBendsToggle.getToggleState();
    applyOpts.applyTempo = applyTempoToggle.getToggleState();
    applyOpts.rubatoTempoMap = rubatoToggle.getToggleState();
    applyOpts.applyChords = applyChordsToggle.getToggleState();
    applyOpts.buildBackingBand = withBand;
    applyOpts.overrideChordProgression = chordsEditor.getText().trim();
    applyOpts.bandGenre = genreBox.getText().trim().toLowerCase();
    applyOpts.asyncInstrumentLoad = true;
    applyOpts.undoLabel = withBand ? "Hum to Band" : "Audio to MIDI";

    if (withBand) {
        if (drummerToggle.getToggleState()) applyOpts.bandInstruments.add("drummer");
        if (percussionToggle.getToggleState()) applyOpts.bandInstruments.add("percussion");
        if (bassToggle.getToggleState()) applyOpts.bandInstruments.add("bass");
        if (keysToggle.getToggleState()) applyOpts.bandInstruments.add("keys");
        if (guitarToggle.getToggleState()) applyOpts.bandInstruments.add("guitar");
        if (stringsToggle.getToggleState()) applyOpts.bandInstruments.add("strings");
        if (hornsToggle.getToggleState()) applyOpts.bandInstruments.add("horns");
    }

    const auto receipt = AudioToMidiWorkflow::applyToEdit(session, waveClip, res, applyOpts);
    undo::sealOpenTransaction(session.getEdit());
    session.flushPendingDocumentChanges();

    if (! receipt.ok) {
        statusLabel.setText(receipt.error.isNotEmpty() ? receipt.error : "Apply failed.",
                            juce::dontSendNotification);
        return false;
    }

    statusLabel.setText(receipt.summary, juce::dontSendNotification);
    if (onChanged)
        onChanged();

    closeDialog();
    return true;
}

bool HumToBandDialog::applyMidiOnly()
{
    return executeApply(false);
}

bool HumToBandDialog::applyBackingBand()
{
    return executeApply(true);
}

void HumToBandDialog::closeDialog()
{
    if (auto* dlg = findParentComponentOfClass<juce::DialogWindow>())
        dlg->closeButtonPressed();
}

void HumToBandDialog::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));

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
        g.drawText("No notes detected in this audio range.", previewBounds,
                   juce::Justification::centred, false);
        return;
    }

    const int chordStripH = px(norma::core::space::s20);
    auto chordStrip = previewBounds.withHeight(chordStripH).reduced(px(norma::core::space::s6), 0);
    auto noteArea = previewBounds.withTrimmedTop(chordStripH).reduced(px(norma::core::space::s8),
                                                                      px(norma::core::space::s8));

    int minPitch = 127;
    int maxPitch = 0;
    double totalBeats = 4.0;
    for (const auto& n : res.notes) {
        minPitch = std::min(minPitch, n.pitch);
        maxPitch = std::max(maxPitch, n.pitch);
        totalBeats = std::max(totalBeats, n.startBeat + n.lengthBeats);
    }
    if (maxPitch - minPitch < 12) {
        const int pad = (12 - (maxPitch - minPitch)) / 2;
        minPitch = std::max(0, minPitch - pad);
        maxPitch = std::min(127, maxPitch + pad);
    }

    // Subtle pitch grid lines.
    g.setColour(NormaLookAndFeel::colour(theme.line_divider).withAlpha(0.45f));
    for (int i = 1; i <= 3; ++i) {
        const float y = noteArea.getY() + (static_cast<float>(i) / 4.0f) * static_cast<float>(noteArea.getHeight());
        g.drawHorizontalLine(juce::roundToInt(y),
                             static_cast<float>(noteArea.getX()),
                             static_cast<float>(noteArea.getRight()));
    }

    // Chord strip header badges.
    g.setFont(laf.makeFont(norma::core::text::meta));
    for (const auto& c : res.inferredChords) {
        const float x0 = noteArea.getX() + static_cast<float>(c.startBeat / totalBeats) * noteArea.getWidth();
        const float x1 = noteArea.getX() + static_cast<float>(std::min(totalBeats, c.endBeat) / totalBeats) * noteArea.getWidth();
        const float w = std::max(28.0f, x1 - x0 - 2.0f);
        auto cell = juce::Rectangle<float>(x0, static_cast<float>(chordStrip.getY() + 2), w, static_cast<float>(chordStripH - 4));
        g.setColour(NormaLookAndFeel::colour(laf.daw().track_player).withAlpha(0.22f));
        g.fillRoundedRectangle(cell, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        g.drawFittedText(c.name, cell.toNearestInt(), juce::Justification::centred, 1);
    }

    // Note bars.
    const int pitchSpan = std::max(1, maxPitch - minPitch + 1);
    const float rowH = std::max(4.0f, static_cast<float>(noteArea.getHeight()) / static_cast<float>(pitchSpan));

    for (const auto& n : res.notes) {
        const float x = noteArea.getX() + static_cast<float>(n.startBeat / totalBeats) * noteArea.getWidth();
        const float w = std::max(4.0f, static_cast<float>(n.lengthBeats / totalBeats) * noteArea.getWidth() - 1.0f);
        const float normY = 1.0f - static_cast<float>(n.pitch - minPitch) / static_cast<float>(pitchSpan);
        const float y = noteArea.getY() + normY * (static_cast<float>(noteArea.getHeight()) - rowH);

        const auto bar = juce::Rectangle<float>(x, y, w, std::min(rowH, 10.0f));
        const float alpha = juce::jlimit(0.45f, 1.0f, static_cast<float>(n.velocity) / 127.0f);
        g.setColour(NormaLookAndFeel::colour(laf.daw().track_midi).withAlpha(alpha));
        g.fillRoundedRectangle(bar, norma::core::radius::xs * 0.5f);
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
    const int badgeW = std::max(60, (badgeRow.getWidth() - badgeGap * 3) / 4);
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
    statusLabel.setBounds(area.removeFromBottom(px(norma::core::space::s16)));
    area.removeFromBottom(gap8);

    auto bandRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(px(norma::core::space::s4));
    bandHeaderLabel.setBounds(area.removeFromBottom(px(norma::core::space::s20)));
    area.removeFromBottom(gap8);

    auto optionsRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);

    auto chordsRow = area.removeFromBottom(ctrlMd);
    area.removeFromBottom(gap8);

    previewBounds = area;

    // Chords row.
    chordsLabel.setBounds(chordsRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    chordsEditor.setBounds(chordsRow);

    // Timing & MIDI options row.
    const int toggleW = px(norma::core::space::s48 * 2.15f);
    applyTempoToggle.setBounds(optionsRow.removeFromLeft(toggleW));
    rubatoToggle.setBounds(optionsRow.removeFromLeft(toggleW));
    applyChordsToggle.setBounds(optionsRow.removeFromLeft(toggleW));
    pitchBendsToggle.setBounds(optionsRow.removeFromLeft(toggleW));
    optionsRow.removeFromLeft(gap8);
    quantizeLabel.setBounds(optionsRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    quantizeSlider.setBounds(optionsRow);

    // Backing band row.
    genreLabel.setBounds(bandRow.removeFromLeft(px(norma::core::space::s48)));
    genreBox.setBounds(bandRow.removeFromLeft(px(norma::core::space::s48 * 2.3f)));
    bandRow.removeFromLeft(gap12);
    const int instW = std::max(58, bandRow.getWidth() / 7);
    for (auto* toggle : { &drummerToggle, &bassToggle, &keysToggle, &guitarToggle,
                          &percussionToggle, &stringsToggle, &hornsToggle })
        toggle->setBounds(bandRow.removeFromLeft(instW));

    // Footer action buttons.
    cancelButton.setBounds(footer.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
    buildBandButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 3.4f)));
    footer.removeFromRight(gap8);
    applyMidiButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 2.8f)));
}

} // namespace kantus
