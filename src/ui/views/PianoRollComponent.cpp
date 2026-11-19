#include "ui/views/PianoRollComponent.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

// Musical domain constants (MIDI pitches, velocity range, timing defaults)
constexpr int kMinMidiNote = 24;        // C1
constexpr int kMaxMidiNote = 84;        // C6
constexpr int kNumPitchRows = kMaxMidiNote - kMinMidiNote + 1;
constexpr int kMiddleC = 60;            // C4
constexpr int kSemitonesPerOctave = 12;
constexpr int kMaxMidiVelocity = 127;
constexpr int kMidMidiVelocity = 64;
constexpr int kDefaultNoteVelocity = 100;
constexpr double kDefaultClipBars = 4.0;
constexpr double kMinNoteLengthBeats = 0.125; // 1/32
constexpr double kMinTimelineBeats = 16.0;
constexpr double kTimelineTailPaddingBeats = 8.0;

// UI layout dimensions derived exclusively from norma::core tokens
float toolbarHeightPx() noexcept { return norma::core::size::row; }
float rulerHeightPx() noexcept { return norma::core::size::controlSm; }
float keyGutterWidthPx() noexcept { return norma::core::space::s48 + norma::core::space::s8; }
float velocityLaneHeightPx() noexcept
{
    return norma::core::space::s48 + norma::core::space::s32 + norma::core::space::s4;
}
float scrollbarThicknessPx() noexcept { return norma::core::space::s12; }
float minRowHeightPx() noexcept { return norma::core::space::s8; }
float defaultRowHeightPx() noexcept { return norma::core::space::s16; }
float maxRowHeightPx() noexcept { return norma::core::space::s32; }
float minPixelsPerBeatPx() noexcept { return norma::core::space::s24; }
float defaultPixelsPerBeatPx() noexcept { return norma::core::space::s48 + norma::core::space::s16; }
float maxPixelsPerBeatPx() noexcept { return norma::core::space::s48 * 4.0f; }
float resizeHandleWidthPx() noexcept { return norma::core::space::s8; }
float noteLabelMinWidthPx() noexcept { return norma::core::space::s24 + norma::core::space::s4; }
float velocityHitTolerancePx() noexcept { return norma::core::space::s12; }

juce::String middleTruncate(const juce::String& text, const juce::Font& font, float maxWidth)
{
    if (maxWidth <= norma::core::space::s16 || text.isEmpty())
        return {};
    if (juce::GlyphArrangement::getStringWidth(font, text) <= maxWidth)
        return text;

    const auto ellipsis = juce::String::fromUTF8("\xe2\x80\xa6");
    if (juce::GlyphArrangement::getStringWidth(font, ellipsis) > maxWidth)
        return {};

    int keep = text.length() - 1;
    while (keep > 2) {
        const int leftLen = (keep + 1) / 2;
        const int rightLen = keep - leftLen;
        const auto candidate = text.substring(0, leftLen) + ellipsis + text.substring(text.length() - rightLen);
        if (juce::GlyphArrangement::getStringWidth(font, candidate) <= maxWidth)
            return candidate;
        --keep;
    }
    return ellipsis;
}

bool pitchClassInScale(int pitchClass, int scaleIndex) noexcept
{
    const int pc = ((pitchClass % kSemitonesPerOctave) + kSemitonesPerOctave) % kSemitonesPerOctave;
    // Scale indices match scaleCombo IDs - 1: 0=Off, 1=C Major, 2=A Minor, 3=D Minor, 4=G Major
    static constexpr std::array<int, 7> kCMajor { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr std::array<int, 7> kAMinor { 9, 11, 0, 2, 4, 5, 7 };
    static constexpr std::array<int, 7> kDMinor { 2, 4, 5, 7, 9, 10, 0 };
    static constexpr std::array<int, 7> kGMajor { 7, 9, 11, 0, 2, 4, 6 };

    const std::array<int, 7>* scale = nullptr;
    switch (scaleIndex) {
        case 1: scale = &kCMajor; break;
        case 2: scale = &kAMinor; break;
        case 3: scale = &kDMinor; break;
        case 4: scale = &kGMajor; break;
        default: return false;
    }
    return std::find(scale->begin(), scale->end(), pc) != scale->end();
}

} // namespace

//==============================================================================
PianoRollComponent::PianoRollComponent(te::Edit& editRef, NormaLookAndFeel& lookAndFeel)
    : edit(&editRef),
      laf(lookAndFeel),
      pixelsPerBeat(defaultPixelsPerBeatPx()),
      rowHeight(defaultRowHeightPx())
{
    setOpaque(true);
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);

    setupToolbarControls();

    horizontalScrollBar.setAutoHide(false);
    verticalScrollBar.setAutoHide(false);
    horizontalScrollBar.addListener(this);
    verticalScrollBar.addListener(this);
    addAndMakeVisible(horizontalScrollBar);
    addAndMakeVisible(verticalScrollBar);

    resolveInitialTarget();
    startTimerHz(30);
}

PianoRollComponent::~PianoRollComponent()
{
    stopTimer();
    if (pressedKeyNote >= 0) {
        sendPreviewNote(pressedKeyNote, 0);
        pressedKeyNote = -1;
    }
    detachClipListener();
    horizontalScrollBar.removeListener(this);
    verticalScrollBar.removeListener(this);
    setLookAndFeel(nullptr);
}

//==============================================================================
void PianoRollComponent::setupToolbarControls()
{
    gridCombo.addItem("1/4", 1);
    gridCombo.addItem("1/8", 2);
    gridCombo.addItem("1/16", 3);
    gridCombo.addItem("1/32", 4);
    gridCombo.addItem("1/8T", 5);
    gridCombo.addItem("1/16T", 6);
    gridCombo.setSelectedId(3, juce::dontSendNotification);
    gridCombo.setTooltip("Grid quantization division");
    gridCombo.setWantsKeyboardFocus(false);
    gridCombo.onChange = [this] { repaint(); };
    addAndMakeVisible(gridCombo);

    quantizeBtn.setTooltip("Quantize selected notes to grid (Q)");
    quantizeBtn.setWantsKeyboardFocus(false);
    quantizeBtn.onClick = [this] { quantizeSelection(); };
    addAndMakeVisible(quantizeBtn);

    swingSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    swingSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    swingSlider.setRange(0.0, 100.0, 1.0);
    swingSlider.setValue(0.0, juce::dontSendNotification);
    swingSlider.setTooltip("Quantize swing amount (0 to 100%)");
    swingSlider.setWantsKeyboardFocus(false);
    swingSlider.onValueChange = [this] {
        swingPercent = swingSlider.getValue();
        updateSwingReadout();
    };
    addAndMakeVisible(swingSlider);

    scaleCombo.addItem("Off", 1);
    scaleCombo.addItem("C Major", 2);
    scaleCombo.addItem("A Minor", 3);
    scaleCombo.addItem("D Minor", 4);
    scaleCombo.addItem("G Major", 5);
    scaleCombo.setSelectedId(1, juce::dontSendNotification);
    scaleCombo.setTooltip("Highlight notes belonging to a musical scale");
    scaleCombo.setWantsKeyboardFocus(false);
    scaleCombo.onChange = [this] {
        activeScaleIndex = std::max(0, scaleCombo.getSelectedId() - 1);
        repaint();
    };
    addAndMakeVisible(scaleCombo);

    velocityToggleBtn.setClickingTogglesState(true);
    velocityToggleBtn.setToggleState(showVelocityLane, juce::dontSendNotification);
    velocityToggleBtn.setTooltip("Show or hide the bottom Velocity Lane");
    velocityToggleBtn.setWantsKeyboardFocus(false);
    velocityToggleBtn.onClick = [this] {
        showVelocityLane = velocityToggleBtn.getToggleState();
        updateVelocityToggleLabel();
        resized();
        repaint();
    };
    updateVelocityToggleLabel();
    addAndMakeVisible(velocityToggleBtn);

    popOutBtn.setTooltip("Open Piano Roll in a separate window (Ctrl+4)");
    popOutBtn.setWantsKeyboardFocus(false);
    popOutBtn.onClick = [this] {
        if (popOutCallback)
            popOutCallback();
    };
    addAndMakeVisible(popOutBtn);
}

void PianoRollComponent::updateVelocityToggleLabel()
{
    const auto glyph = showVelocityLane
                           ? juce::String::fromUTF8("\xe2\x96\xbe ")
                           : juce::String::fromUTF8("\xe2\x96\xb8 ");
    velocityToggleBtn.setButtonText(glyph + "Vel");
}

void PianoRollComponent::updateSwingReadout()
{
    if (!swingReadoutBounds.isEmpty())
        repaint(swingReadoutBounds);
}

//==============================================================================
void PianoRollComponent::resolveInitialTarget()
{
    if (edit == nullptr)
        return;

    const auto tracks = te::getAudioTracks(*edit);
    if (tracks.isEmpty())
        return;

    // 1. Prefer the first track that already contains a MidiClip
    for (auto* track : tracks) {
        if (track == nullptr)
            continue;
        for (auto* clip : track->getClips()) {
            if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip)) {
                setTargetClip(midiClip);
                return;
            }
        }
    }

    // 2. Otherwise prefer a track named MIDI / Inst, else the last track
    for (auto* track : tracks) {
        if (track == nullptr)
            continue;
        const auto name = track->getName();
        if (name.containsIgnoreCase("MIDI") || name.containsIgnoreCase("Inst")) {
            setTargetTrack(track);
            return;
        }
    }

    setTargetTrack(tracks.getLast());
}

void PianoRollComponent::setEdit(te::Edit& newEdit)
{
    detachClipListener();
    edit = &newEdit;
    targetTrack = nullptr;
    targetClip = nullptr;
    clearSelection();
    scrollXBeats = 0.0;
    hasInitializedScroll = false;
    resolveInitialTarget();
    updateScrollBars();
    repaint();
}

void PianoRollComponent::setTargetTrack(te::AudioTrack* track)
{
    targetTrack = track;
    if (auto* current = targetClip.get()) {
        if (current->getAudioTrack() != track)
            setTargetClip(nullptr);
    }

    if (targetClip.get() == nullptr && track != nullptr) {
        for (auto* clip : track->getClips()) {
            if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip)) {
                setTargetClip(midiClip);
                return;
            }
        }
    }

    updateScrollBars();
    repaint();
}

void PianoRollComponent::setTargetClip(te::MidiClip* clip)
{
    if (targetClip.get() == clip) {
        refreshFromClip();
        return;
    }

    detachClipListener();
    targetClip = clip;
    clearSelection();

    if (clip != nullptr) {
        if (auto* ownerTrack = clip->getAudioTrack())
            targetTrack = ownerTrack;
        attachClipListener();
    }

    updateScrollBars();
    repaint();
}

te::MidiClip* PianoRollComponent::getTargetClip() const noexcept
{
    return targetClip.get();
}

void PianoRollComponent::setPopOutCallback(std::function<void()> cb)
{
    popOutCallback = std::move(cb);
}

void PianoRollComponent::setPreviewNoteCallback(std::function<void(int midiNote, int velocity)> cb)
{
    previewNoteCallback = std::move(cb);
}

void PianoRollComponent::attachClipListener()
{
    detachClipListener();
    if (auto* clip = targetClip.get()) {
        if (clip->hasValidSequence()) {
            observedSequenceState = clip->getSequence().state;
            if (observedSequenceState.isValid())
                observedSequenceState.addListener(this);
        }
    }
}

void PianoRollComponent::detachClipListener()
{
    if (observedSequenceState.isValid()) {
        observedSequenceState.removeListener(this);
        observedSequenceState = {};
    }
}

te::MidiClip* PianoRollComponent::ensureTargetClipForEditing()
{
    if (auto* existing = targetClip.get())
        return existing;

    if (edit == nullptr)
        return nullptr;

    auto* track = targetTrack.get();
    if (track == nullptr) {
        resolveInitialTarget();
        if (auto* resolved = targetClip.get())
            return resolved;
        track = targetTrack.get();
    }

    if (track == nullptr) {
        const auto tracks = te::getAudioTracks(*edit);
        if (!tracks.isEmpty()) {
            track = tracks.getLast();
            targetTrack = track;
        }
    }
    if (track == nullptr)
        return nullptr;

    // Target first existing MidiClip on this track if present
    for (auto* clip : track->getClips()) {
        if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip)) {
            setTargetClip(midiClip);
            return midiClip;
        }
    }

    // Auto-create a 4-bar MidiClip on the target track
    edit->getUndoManager().beginNewTransaction("Create MIDI Clip");
    const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
    const auto endTime = edit->tempoSequence.toTime(
        te::BeatPosition::fromBeats(kDefaultClipBars * getBeatsPerBar()));
    auto created = track->insertMIDIClip(track->getName() + " Clip",
                                         te::TimeRange(startTime, endTime),
                                         nullptr);
    if (created != nullptr) {
        setTargetClip(created.get());
        return created.get();
    }
    return nullptr;
}

void PianoRollComponent::ensureClipCoversBeat(te::MidiClip& clip, double endBeat)
{
    if (edit == nullptr)
        return;

    const double currentLenBeats = clip.getLengthInBeats().inBeats();
    if (endBeat <= currentLenBeats)
        return;

    const double barBeats = getBeatsPerBar();
    const double extendedBeats = std::ceil(endBeat / barBeats) * barBeats;
    const auto newEndBeat = clip.getStartBeat() + te::BeatDuration::fromBeats(extendedBeats);
    clip.setEnd(edit->tempoSequence.toTime(newEndBeat), true);
}

void PianoRollComponent::refreshFromClip()
{
    if (targetClip.get() != nullptr && !observedSequenceState.isValid())
        attachClipListener();
    pruneSelection();
    updateScrollBars();
    repaint();
}

//==============================================================================
double PianoRollComponent::getGridBeats() const noexcept
{
    switch (gridCombo.getSelectedId()) {
        case 1: return 1.0;          // 1/4
        case 2: return 0.5;          // 1/8
        case 3: return 0.25;         // 1/16
        case 4: return 0.125;        // 1/32
        case 5: return 1.0 / 3.0;    // 1/8T
        case 6: return 1.0 / 6.0;    // 1/16T
        default: return 0.25;
    }
}

bool PianoRollComponent::isTripletGrid() const noexcept
{
    const int id = gridCombo.getSelectedId();
    return id == 5 || id == 6;
}

double PianoRollComponent::getBeatsPerBar() const noexcept
{
    if (edit == nullptr)
        return 4.0;

    const auto& ts = edit->tempoSequence.getTimeSigAt(te::TimePosition::fromSeconds(0.0));
    const int num = ts.numerator.get();
    const int den = ts.denominator.get();
    if (num <= 0 || den <= 0)
        return 4.0;
    return static_cast<double>(num) * (4.0 / static_cast<double>(den));
}

double PianoRollComponent::getTotalTimelineBeats() const
{
    double maxBeat = kMinTimelineBeats;
    if (auto* clip = targetClip.get()) {
        maxBeat = std::max(maxBeat, clip->getLengthInBeats().inBeats() + kTimelineTailPaddingBeats);
        if (clip->hasValidSequence()) {
            for (const auto* note : clip->getSequence().getNotes()) {
                if (note != nullptr)
                    maxBeat = std::max(maxBeat, note->getEndBeat().inBeats() + kTimelineTailPaddingBeats);
            }
        }
    }
    return maxBeat;
}

double PianoRollComponent::quantizeBeat(double rawBeat, bool applySwing) const noexcept
{
    const double step = getGridBeats();
    const long long idx = std::max<long long>(0, static_cast<long long>(std::llround(rawBeat / step)));
    double snapped = static_cast<double>(idx) * step;
    if (applySwing && !isTripletGrid() && (idx % 2 != 0))
        snapped += (swingPercent * 0.01) * (step / 3.0);
    return std::max(0.0, snapped);
}

double PianoRollComponent::floorSnapBeat(double rawBeat) const noexcept
{
    const double step = getGridBeats();
    const long long idx = std::max<long long>(0, static_cast<long long>(std::floor(rawBeat / step)));
    return static_cast<double>(idx) * step;
}

float PianoRollComponent::beatToX(double beat) const noexcept
{
    return static_cast<float>(gridBounds.getX()) + static_cast<float>((beat - scrollXBeats) * static_cast<double>(pixelsPerBeat));
}

double PianoRollComponent::xToBeat(float x) const noexcept
{
    return std::max(0.0, scrollXBeats + static_cast<double>(x - static_cast<float>(gridBounds.getX())) / static_cast<double>(pixelsPerBeat));
}

float PianoRollComponent::pitchToY(int midiNote) const noexcept
{
    const int row = kMaxMidiNote - midiNote;
    return static_cast<float>(gridBounds.getY()) + static_cast<float>(row) * rowHeight - scrollYPx;
}

int PianoRollComponent::yToPitch(float y) const noexcept
{
    const float localY = (y - static_cast<float>(gridBounds.getY())) + scrollYPx;
    const int row = static_cast<int>(std::floor(localY / std::max(1.0f, rowHeight)));
    return std::clamp(kMaxMidiNote - row, kMinMidiNote, kMaxMidiNote);
}

juce::Rectangle<float> PianoRollComponent::getNoteRect(const te::MidiNote& note) const noexcept
{
    const float x = beatToX(note.getStartBeat().inBeats());
    const float w = std::max(norma::core::space::s6,
                             static_cast<float>(note.getLengthBeats().inBeats() * static_cast<double>(pixelsPerBeat)));
    const float inset = norma::core::border::width;
    const float y = pitchToY(note.getNoteNumber()) + inset;
    const float h = std::max(norma::core::space::s4, rowHeight - inset * 2.0f);
    return { x, y, w, h };
}

bool PianoRollComponent::isBlackKey(int midiNote) const noexcept
{
    const int pc = ((midiNote % kSemitonesPerOctave) + kSemitonesPerOctave) % kSemitonesPerOctave;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

bool PianoRollComponent::isNoteInActiveScale(int midiNote) const noexcept
{
    return activeScaleIndex > 0 && pitchClassInScale(midiNote, activeScaleIndex);
}

//==============================================================================
bool PianoRollComponent::isNoteSelected(const juce::ValueTree& noteState) const
{
    return std::find(selectedNoteStates.begin(), selectedNoteStates.end(), noteState) != selectedNoteStates.end();
}

void PianoRollComponent::clearSelection()
{
    selectedNoteStates.clear();
}

void PianoRollComponent::addToSelection(const juce::ValueTree& noteState)
{
    if (noteState.isValid() && !isNoteSelected(noteState))
        selectedNoteStates.push_back(noteState);
}

void PianoRollComponent::toggleSelection(const juce::ValueTree& noteState)
{
    auto it = std::find(selectedNoteStates.begin(), selectedNoteStates.end(), noteState);
    if (it != selectedNoteStates.end())
        selectedNoteStates.erase(it);
    else if (noteState.isValid())
        selectedNoteStates.push_back(noteState);
}

void PianoRollComponent::selectAllNotes()
{
    clearSelection();
    if (auto* clip = targetClip.get()) {
        if (clip->hasValidSequence()) {
            for (const auto* note : clip->getSequence().getNotes()) {
                if (note != nullptr)
                    selectedNoteStates.push_back(note->state);
            }
        }
    }
    repaint();
}

void PianoRollComponent::pruneSelection()
{
    auto* clip = targetClip.get();
    if (clip == nullptr || !clip->hasValidSequence()) {
        selectedNoteStates.clear();
        return;
    }

    auto& seq = clip->getSequence();
    selectedNoteStates.erase(
        std::remove_if(selectedNoteStates.begin(),
                       selectedNoteStates.end(),
                       [&seq](const juce::ValueTree& s) {
                           return !s.isValid() || seq.getNoteFor(s) == nullptr;
                       }),
        selectedNoteStates.end());
}

void PianoRollComponent::deleteSelectedNotes()
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Delete MIDI Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto& seq = clip->getSequence();
    auto toDelete = selectedNoteStates;
    selectedNoteStates.clear();

    for (const auto& st : toDelete) {
        if (auto* note = seq.getNoteFor(st))
            seq.removeNote(*note, &um);
    }

    updateScrollBars();
    repaint();
}

void PianoRollComponent::transposeSelectedNotes(int semitoneDelta)
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Transpose MIDI Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto& seq = clip->getSequence();
    int previewPitch = -1;
    for (const auto& st : selectedNoteStates) {
        if (auto* note = seq.getNoteFor(st)) {
            const int nextPitch = std::clamp(note->getNoteNumber() + semitoneDelta, 0, 127);
            note->setNoteNumber(nextPitch, &um);
            previewPitch = nextPitch;
        }
    }

    if (previewPitch >= 0) {
        sendPreviewNote(previewPitch, kDefaultNoteVelocity);
        sendPreviewNote(previewPitch, 0);
    }
    repaint();
}

void PianoRollComponent::nudgeSelectedNotes(double beatDelta)
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Nudge MIDI Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto& seq = clip->getSequence();
    double maxEndBeat = 0.0;
    for (const auto& st : selectedNoteStates) {
        if (auto* note = seq.getNoteFor(st)) {
            const double nextStart = std::max(0.0, note->getStartBeat().inBeats() + beatDelta);
            note->setStartAndLength(te::BeatPosition::fromBeats(nextStart), note->getLengthBeats(), &um);
            maxEndBeat = std::max(maxEndBeat, nextStart + note->getLengthBeats().inBeats());
        }
    }
    ensureClipCoversBeat(*clip, maxEndBeat);
    updateScrollBars();
    repaint();
}

void PianoRollComponent::quantizeSelection()
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    auto& seq = clip->getSequence();
    const auto& allNotes = seq.getNotes();
    if (allNotes.isEmpty())
        return;

    std::vector<te::MidiNote*> targets;
    if (!selectedNoteStates.empty()) {
        targets.reserve(selectedNoteStates.size());
        for (const auto& st : selectedNoteStates) {
            if (auto* note = seq.getNoteFor(st))
                targets.push_back(note);
        }
    } else {
        targets.reserve(static_cast<std::size_t>(allNotes.size()));
        for (auto* note : allNotes) {
            if (note != nullptr)
                targets.push_back(note);
        }
    }

    if (targets.empty())
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Quantize MIDI Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    double maxEndBeat = 0.0;
    for (auto* note : targets) {
        const double snappedStart = quantizeBeat(note->getStartBeat().inBeats(), true);
        note->setStartAndLength(te::BeatPosition::fromBeats(snappedStart), note->getLengthBeats(), &um);
        maxEndBeat = std::max(maxEndBeat, snappedStart + note->getLengthBeats().inBeats());
    }

    ensureClipCoversBeat(*clip, maxEndBeat);
    updateScrollBars();
    repaint();
}

te::MidiNote* PianoRollComponent::hitTestNote(juce::Point<float> pos, bool& hitRightEdge) const
{
    hitRightEdge = false;
    auto* clip = targetClip.get();
    if (clip == nullptr || !clip->hasValidSequence())
        return nullptr;

    const auto& notes = clip->getSequence().getNotes();
    // Iterate in reverse so topmost drawn notes win overlapping hit tests
    for (int i = notes.size() - 1; i >= 0; --i) {
        auto* note = notes.getUnchecked(i);
        if (note == nullptr)
            continue;
        const auto rect = getNoteRect(*note);
        if (rect.contains(pos)) {
            const float handleW = std::min(resizeHandleWidthPx(), rect.getWidth() * 0.35f);
            hitRightEdge = (pos.x >= rect.getRight() - handleW);
            return note;
        }
    }
    return nullptr;
}

void PianoRollComponent::createNoteAt(juce::Point<float> pos, bool startResizeDrag)
{
    auto* clip = ensureTargetClipForEditing();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    const double snappedStart = floorSnapBeat(xToBeat(pos.x));
    const double defaultLen = std::max(kMinNoteLengthBeats, getGridBeats());
    const int pitch = yToPitch(pos.y);

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Insert MIDI Note");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto* added = clip->getSequence().addNote(pitch,
                                              te::BeatPosition::fromBeats(snappedStart),
                                              te::BeatDuration::fromBeats(defaultLen),
                                              kDefaultNoteVelocity,
                                              0,
                                              &um);
    if (added == nullptr)
        return;

    ensureClipCoversBeat(*clip, snappedStart + defaultLen);

    clearSelection();
    addToSelection(added->state);

    sendPreviewNote(pitch, kDefaultNoteVelocity);
    lastPreviewPitch = pitch;

    if (startResizeDrag) {
        dragMode = DragMode::resizeNotes;
        dragStartPos = pos;
        lastDragPos = pos;
        dragAnchorBeat = snappedStart;
        dragAnchorPitch = pitch;
        dragSnapshots.clear();
        dragSnapshots.push_back({ added->state, snappedStart, defaultLen, pitch, kDefaultNoteVelocity });
    } else {
        sendPreviewNote(pitch, 0);
        lastPreviewPitch = -1;
    }

    updateScrollBars();
    repaint();
}

void PianoRollComponent::sendPreviewNote(int midiNote, int velocity)
{
    const int clampedNote = std::clamp(midiNote, 0, 127);
    const int clampedVel = std::clamp(velocity, 0, kMaxMidiVelocity);

    if (previewNoteCallback) {
        previewNoteCallback(clampedNote, clampedVel);
        return;
    }

    if (auto* track = targetTrack.get()) {
        const auto msg = (clampedVel > 0)
                             ? juce::MidiMessage::noteOn(1, clampedNote, static_cast<juce::uint8>(clampedVel))
                             : juce::MidiMessage::noteOff(1, clampedNote);
        track->injectLiveMidiMessage(msg, te::MPESourceID {});
    }
}

void PianoRollComponent::scrubPlayheadAt(float x, bool snapToGrid)
{
    if (edit == nullptr)
        return;

    double beat = xToBeat(x);
    if (snapToGrid)
        beat = quantizeBeat(beat, false);

    te::BeatPosition editBeat = te::BeatPosition::fromBeats(beat);
    if (auto* clip = targetClip.get())
        editBeat = clip->getStartBeat() + te::BeatDuration::fromBeats(beat);

    edit->getTransport().setPosition(edit->tempoSequence.toTime(editBeat));
    repaint();
}

void PianoRollComponent::updateVelocityAtDrag(juce::Point<float> prevPos, juce::Point<float> currPos)
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence() || velocityLaneBounds.isEmpty())
        return;

    const float padV = norma::core::space::s6;
    const float laneTop = static_cast<float>(velocityLaneBounds.getY()) + padV;
    const float laneBottom = static_cast<float>(velocityLaneBounds.getBottom()) - padV;
    const float laneSpan = std::max(1.0f, laneBottom - laneTop);

    auto yToVelocity = [laneTop, laneSpan](float y) noexcept {
        const float norm = std::clamp(1.0f - (y - laneTop) / laneSpan, 0.0f, 1.0f);
        return std::clamp(static_cast<int>(std::lround(norm * static_cast<float>(kMaxMidiVelocity))), 1, kMaxMidiVelocity);
    };

    const float minX = std::min(prevPos.x, currPos.x);
    const float maxX = std::max(prevPos.x, currPos.x);
    const float hitTol = velocityHitTolerancePx();
    const bool singlePoint = (maxX - minX) < norma::core::space::s2;

    auto& seq = clip->getSequence();
    auto& um = edit->getUndoManager();
    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

    bool anyChanged = false;
    te::MidiNote* closestNote = nullptr;
    float closestDist = hitTol + 1.0f;

    for (auto* note : seq.getNotes()) {
        if (note == nullptr)
            continue;
        if (velocityDragRespectsSelection && !isNoteSelected(note->state))
            continue;

        const float nx = beatToX(note->getStartBeat().inBeats());
        if (singlePoint) {
            const float dist = std::abs(nx - currPos.x);
            if (dist < closestDist) {
                closestDist = dist;
                closestNote = note;
            }
        } else if (nx >= minX - hitTol * 0.5f && nx <= maxX + hitTol * 0.5f) {
            const float dx = currPos.x - prevPos.x;
            const float t = (std::abs(dx) > 0.001f) ? std::clamp((nx - prevPos.x) / dx, 0.0f, 1.0f) : 1.0f;
            const float interpY = prevPos.y + t * (currPos.y - prevPos.y);
            const int vel = yToVelocity(interpY);
            if (note->getVelocity() != vel) {
                note->setVelocity(vel, &um);
                anyChanged = true;
            }
            activeVelocityReadout = vel;
        }
    }

    if (singlePoint && closestNote != nullptr) {
        const int vel = yToVelocity(currPos.y);
        if (closestNote->getVelocity() != vel) {
            closestNote->setVelocity(vel, &um);
            anyChanged = true;
        }
        activeVelocityReadout = vel;
    }

    if (anyChanged || activeVelocityReadout >= 0)
        repaint();
}

//==============================================================================
void PianoRollComponent::updateScrollBars()
{
    const float totalPitchH = static_cast<float>(kNumPitchRows) * rowHeight;
    const float visiblePitchH = static_cast<float>(std::max(1, gridBounds.getHeight()));
    const float maxScrollY = std::max(0.0f, totalPitchH - visiblePitchH);
    scrollYPx = std::clamp(scrollYPx, 0.0f, maxScrollY);

    verticalScrollBar.setRangeLimits(0.0, static_cast<double>(totalPitchH), juce::dontSendNotification);
    verticalScrollBar.setCurrentRange(static_cast<double>(scrollYPx),
                                      static_cast<double>(visiblePitchH),
                                      juce::dontSendNotification);

    const double totalBeats = getTotalTimelineBeats();
    const double visibleBeats = static_cast<double>(std::max(1, gridBounds.getWidth())) / static_cast<double>(pixelsPerBeat);
    const double maxScrollX = std::max(0.0, totalBeats - visibleBeats);
    scrollXBeats = std::clamp(scrollXBeats, 0.0, maxScrollX);

    horizontalScrollBar.setRangeLimits(0.0, totalBeats, juce::dontSendNotification);
    horizontalScrollBar.setCurrentRange(scrollXBeats, visibleBeats, juce::dontSendNotification);
}

void PianoRollComponent::centerVerticalScrollOnMiddleC()
{
    const float middleCRowY = static_cast<float>(kMaxMidiNote - kMiddleC) * rowHeight;
    const float halfView = static_cast<float>(gridBounds.getHeight()) * 0.5f;
    scrollYPx = std::max(0.0f, middleCRowY - halfView);
    updateScrollBars();
}

//==============================================================================
void PianoRollComponent::resized()
{
    auto area = getLocalBounds();
    const int barH = px(toolbarHeightPx());
    const int rulerH = px(rulerHeightPx());
    const int gutterW = px(keyGutterWidthPx());
    const int sbW = px(scrollbarThicknessPx());
    const int velH = showVelocityLane ? px(velocityLaneHeightPx()) : 0;

    toolbarBounds = area.removeFromTop(barH);

    // Layout toolbar controls from right to left so actions stay crisp and never collide
    const int ctrlH = px(norma::core::size::controlSm);
    const int gapTight = px(norma::core::space::s4);
    const int gapGroup = px(norma::core::space::s12);
    const int padX = px(norma::core::space::s8);
    auto tb = toolbarBounds.reduced(padX, (barH - ctrlH) / 2);

    const bool compactToolbar = tb.getWidth() < px(norma::core::space::s48 * 18.0f);

    const int popOutW = px(norma::core::space::s48 + norma::core::space::s48 + norma::core::space::s24);
    popOutBtn.setBounds(tb.removeFromRight(popOutW));
    tb.removeFromRight(gapGroup);

    const int velToggleW = px(norma::core::space::s48 + norma::core::space::s16);
    velocityToggleBtn.setBounds(tb.removeFromRight(velToggleW));
    tb.removeFromRight(gapGroup);

    const int scaleComboW = px(norma::core::space::s48 + norma::core::space::s48);
    scaleCombo.setBounds(tb.removeFromRight(scaleComboW));
    if (!compactToolbar) {
        tb.removeFromRight(gapTight);
        scaleLabelBounds = tb.removeFromRight(px(norma::core::space::s32 + norma::core::space::s8));
    } else {
        scaleLabelBounds = {};
    }
    tb.removeFromRight(gapGroup);

    const int swingReadoutW = px(norma::core::space::s32 + norma::core::space::s4);
    swingReadoutBounds = tb.removeFromRight(swingReadoutW);
    tb.removeFromRight(gapTight);
    const int swingSliderW = px(norma::core::space::s48 + norma::core::space::s24);
    swingSlider.setBounds(tb.removeFromRight(swingSliderW));
    if (!compactToolbar) {
        tb.removeFromRight(gapTight);
        swingLabelBounds = tb.removeFromRight(px(norma::core::space::s48));
    } else {
        swingLabelBounds = {};
    }
    tb.removeFromRight(gapGroup);

    const int quantBtnW = px(norma::core::space::s48 + norma::core::space::s48);
    quantizeBtn.setBounds(tb.removeFromRight(quantBtnW));
    tb.removeFromRight(gapTight);
    const int gridComboW = px(norma::core::space::s48 + norma::core::space::s24);
    gridCombo.setBounds(tb.removeFromRight(gridComboW));
    if (!compactToolbar) {
        tb.removeFromRight(gapTight);
        gridLabelBounds = tb.removeFromRight(px(norma::core::space::s32));
    } else {
        gridLabelBounds = {};
    }
    tb.removeFromRight(gapGroup);

    titleBadgeBounds = tb;

    // Main workspace below toolbar
    auto rulerRow = area.removeFromTop(rulerH);
    rulerCornerBounds = rulerRow.removeFromLeft(gutterW);
    rulerRow.removeFromRight(sbW);
    rulerBounds = rulerRow;

    // Bottom horizontal scrollbar
    auto hScrollRow = area.removeFromBottom(sbW);
    hScrollRow.removeFromLeft(gutterW);
    hScrollRow.removeFromRight(sbW);
    horizontalScrollBar.setBounds(hScrollRow);

    // Optional bottom velocity lane
    if (showVelocityLane && velH > 0) {
        auto velRow = area.removeFromBottom(velH);
        velocityGutterBounds = velRow.removeFromLeft(gutterW);
        velRow.removeFromRight(sbW);
        velocityLaneBounds = velRow;
    } else {
        velocityGutterBounds = {};
        velocityLaneBounds = {};
    }

    // Center piano keys + note grid + vertical scrollbar
    auto vScrollCol = area.removeFromRight(sbW);
    verticalScrollBar.setBounds(vScrollCol);
    keyGutterBounds = area.removeFromLeft(gutterW);
    gridBounds = area;

    if (!hasInitializedScroll && gridBounds.getHeight() > 0) {
        hasInitializedScroll = true;
        centerVerticalScrollOnMiddleC();
    } else {
        updateScrollBars();
    }
}

//==============================================================================
void PianoRollComponent::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_base));

    paintToolbar(g, toolbarBounds);
    paintRuler(g, rulerBounds);
    paintPianoKeys(g, keyGutterBounds);
    paintNoteGrid(g, gridBounds);

    if (showVelocityLane && !velocityLaneBounds.isEmpty())
        paintVelocityLane(g, velocityLaneBounds);

    // Corner gutter above piano keys
    if (!rulerCornerBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        g.fillRect(rulerCornerBounds);
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta, true));
        const juce::String cornerLabel = (hoveredKeyNote >= kMinMidiNote && hoveredKeyNote <= kMaxMidiNote)
                                             ? juce::MidiMessage::getMidiNoteName(hoveredKeyNote, true, true, 4)
                                             : juce::String("Keys");
        g.drawText(cornerLabel, rulerCornerBounds, juce::Justification::centred, false);
        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.fillRect(rulerCornerBounds.getRight() - px(norma::core::border::width),
                   rulerCornerBounds.getY(),
                   px(norma::core::border::width),
                   rulerCornerBounds.getHeight());
        g.fillRect(rulerCornerBounds.getX(),
                   rulerCornerBounds.getBottom() - px(norma::core::border::width),
                   rulerCornerBounds.getWidth(),
                   px(norma::core::border::width));
    }

    // Scrollbar gutters background
    g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
    if (!horizontalScrollBar.getBounds().isEmpty()) {
        auto bottomLeft = juce::Rectangle<int>(0,
                                               horizontalScrollBar.getY(),
                                               keyGutterBounds.getWidth(),
                                               horizontalScrollBar.getHeight());
        g.fillRect(bottomLeft);
        auto bottomRight = juce::Rectangle<int>(horizontalScrollBar.getRight(),
                                                horizontalScrollBar.getY(),
                                                verticalScrollBar.getWidth(),
                                                horizontalScrollBar.getHeight());
        g.fillRect(bottomRight);
    }

    // Crisp unified playhead across ruler, note grid, and velocity lane
    auto playheadArea = rulerBounds.getUnion(gridBounds);
    if (showVelocityLane && !velocityLaneBounds.isEmpty())
        playheadArea = playheadArea.getUnion(velocityLaneBounds);
    paintPlayhead(g, playheadArea);
}

void PianoRollComponent::paintToolbar(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
    g.fillRect(area);

    // Track/clip badge on left
    if (!titleBadgeBounds.isEmpty()) {
        auto badge = titleBadgeBounds;
        const float pipSize = norma::core::space::s8;
        const auto pipRect = juce::Rectangle<float>(static_cast<float>(badge.getX()),
                                                    static_cast<float>(badge.getCentreY()) - pipSize * 0.5f,
                                                    pipSize,
                                                    pipSize);
        g.setColour(NormaLookAndFeel::colour(daw.track_midi));
        g.fillRoundedRectangle(pipRect, norma::core::radius::xs * 0.5f);
        g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.6f));
        g.drawRoundedRectangle(pipRect, norma::core::radius::xs * 0.5f, norma::core::border::width);

        badge.removeFromLeft(px(pipSize + norma::core::space::s8));

        juce::String labelText = "No MIDI Track";
        const auto sep = juce::String::fromUTF8(" \xc2\xb7 ");
        if (auto* clip = targetClip.get()) {
            const auto trackName = (clip->getAudioTrack() != nullptr) ? clip->getAudioTrack()->getName() : juce::String("MIDI");
            labelText = trackName + sep + clip->getName();
        } else if (auto* track = targetTrack.get()) {
            labelText = track->getName() + sep + "Empty (draw to create)";
        }

        const auto font = laf.makeFont(norma::core::text::strong);
        g.setFont(font);
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        const auto fitted = middleTruncate(labelText, font, static_cast<float>(badge.getWidth()));
        g.drawText(fitted, badge, juce::Justification::centredLeft, false);
    }

    // Toolbar control labels
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
    if (!gridLabelBounds.isEmpty())
        g.drawText("Grid", gridLabelBounds, juce::Justification::centredRight, false);
    if (!swingLabelBounds.isEmpty())
        g.drawText("Swing", swingLabelBounds, juce::Justification::centredRight, false);
    if (!scaleLabelBounds.isEmpty())
        g.drawText("Scale", scaleLabelBounds, juce::Justification::centredRight, false);

    if (!swingReadoutBounds.isEmpty()) {
        g.setFont(laf.makeFont(norma::core::text::meta, true));
        g.setColour(NormaLookAndFeel::colour(swingPercent > 0.5 ? theme.accent_text : theme.text_secondary));
        g.drawText(juce::String(static_cast<int>(std::lround(swingPercent))) + "%",
                   swingReadoutBounds,
                   juce::Justification::centredLeft,
                   false);
    }

    // Bottom divider
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.getX(), area.getBottom() - px(norma::core::border::width), area.getWidth(), px(norma::core::border::width));
}

void PianoRollComponent::paintRuler(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area);

    g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
    g.fillRect(area);

    // Cycle loop highlight if active on Edit
    if (edit != nullptr && edit->getTransport().looping.get()) {
        const auto loopRange = edit->getTransport().getLoopRange();
        double clipOffsetBeat = 0.0;
        if (auto* clip = targetClip.get())
            clipOffsetBeat = clip->getStartBeat().inBeats();

        const double loopStartBeat = edit->tempoSequence.toBeats(loopRange.getStart()).inBeats() - clipOffsetBeat;
        const double loopEndBeat = edit->tempoSequence.toBeats(loopRange.getEnd()).inBeats() - clipOffsetBeat;
        const float lx0 = beatToX(loopStartBeat);
        const float lx1 = beatToX(loopEndBeat);
        if (lx1 > static_cast<float>(area.getX()) && lx0 < static_cast<float>(area.getRight())) {
            const auto cycleBar = juce::Rectangle<float>(lx0,
                                                         static_cast<float>(area.getY()),
                                                         std::max(norma::core::space::s2, lx1 - lx0),
                                                         norma::core::space::s4);
            g.setColour(NormaLookAndFeel::colour(daw.cycle));
            g.fillRect(cycleBar);
        }
    }

    const double beatsPerBar = getBeatsPerBar();
    const double startBeat = std::max(0.0, std::floor(scrollXBeats));
    const double endBeat = scrollXBeats + static_cast<double>(area.getWidth()) / static_cast<double>(pixelsPerBeat) + 1.0;

    g.setFont(laf.makeFont(norma::core::text::meta, true));

    const double clipStartBeatOffset = (targetClip.get() != nullptr) ? targetClip.get()->getStartBeat().inBeats() : 0.0;

    for (double b = startBeat; b <= endBeat; b += 1.0) {
        const float x = beatToX(b);
        const double barMod = std::fmod(b, beatsPerBar);
        const bool isBar = (std::abs(barMod) < 1.0e-4 || std::abs(barMod - beatsPerBar) < 1.0e-4);

        if (isBar) {
            const int barNum = static_cast<int>(std::lround((b + clipStartBeatOffset) / beatsPerBar)) + 1;
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.55f));
            g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));

            g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
            g.drawText(juce::String(barNum),
                       juce::Rectangle<int>(px(x + norma::core::space::s4),
                                            area.getY(),
                                            px(norma::core::space::s32),
                                            area.getHeight()),
                       juce::Justification::centredLeft,
                       false);
        } else {
            g.setColour(NormaLookAndFeel::colour(theme.line_divider));
            g.fillRect(x,
                       static_cast<float>(area.getBottom()) - norma::core::space::s6,
                       norma::core::border::width,
                       norma::core::space::s6);
        }
    }

    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.getX(), area.getBottom() - px(norma::core::border::width), area.getWidth(), px(norma::core::border::width));
}

void PianoRollComponent::paintPianoKeys(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area);

    g.setColour(NormaLookAndFeel::colour(theme.surface_raised));
    g.fillRect(area);

    const auto metaFont = laf.makeFont(norma::core::text::meta, true);
    g.setFont(metaFont);

    const float blackKeyW = static_cast<float>(area.getWidth()) * 0.62f;

    for (int note = kMinMidiNote; note <= kMaxMidiNote; ++note) {
        const float y = pitchToY(note);
        if (y + rowHeight < static_cast<float>(area.getY()) || y > static_cast<float>(area.getBottom()))
            continue;

        const bool black = isBlackKey(note);
        const bool isPressed = (note == pressedKeyNote);
        const bool isHovered = (note == hoveredKeyNote);
        const bool inScale = isNoteInActiveScale(note);
        const auto rowRect = juce::Rectangle<float>(static_cast<float>(area.getX()),
                                                    y,
                                                    static_cast<float>(area.getWidth()),
                                                    rowHeight);

        if (black) {
            // Subtle white-key backdrop seam on right side, black key cap on left
            g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
            g.fillRect(rowRect);

            const auto blackRect = rowRect.withWidth(blackKeyW).reduced(0.0f, norma::core::border::width * 0.5f);
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_fill : theme.surface_sunken));
            g.fillRoundedRectangle(blackRect, norma::core::radius::xs * 0.5f);
            if (isHovered && !isPressed) {
                g.setColour(NormaLookAndFeel::colour(theme.state_hover));
                g.fillRoundedRectangle(blackRect, norma::core::radius::xs * 0.5f);
            }
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.35f));
            g.drawRoundedRectangle(blackRect, norma::core::radius::xs * 0.5f, norma::core::border::width);
        } else {
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_fill : theme.surface_raised));
            g.fillRect(rowRect);
            if (isHovered && !isPressed) {
                g.setColour(NormaLookAndFeel::colour(theme.state_hover));
                g.fillRect(rowRect);
            }
        }

        // Scale highlight pip on right edge of gutter (shape + color per NRM-COL-002)
        if (inScale) {
            const float pipSide = norma::core::space::s4;
            const auto pipRect = juce::Rectangle<float>(rowRect.getRight() - pipSide - norma::core::space::s2,
                                                        rowRect.getCentreY() - pipSide * 0.5f,
                                                        pipSide,
                                                        pipSide);
            g.setColour(NormaLookAndFeel::colour(daw.track_midi));
            g.fillRoundedRectangle(pipRect, norma::core::radius::xs * 0.25f);
        }

        // Row separator (stronger below C keys to mark octaves clearly)
        const int pitchClass = note % kSemitonesPerOctave;
        const bool isC = (pitchClass == 0);
        g.setColour(NormaLookAndFeel::colour(isC ? theme.line_edge : theme.line_divider).withAlpha(isC ? 0.45f : 0.7f));
        g.fillRect(rowRect.getX(), rowRect.getBottom() - norma::core::border::width, rowRect.getWidth(), norma::core::border::width);

        // Octave labels on C1..C6
        if (isC && rowHeight >= norma::core::space::s8) {
            const int octave = (note / kSemitonesPerOctave) - 1;
            const juce::String cLabel = "C" + juce::String(octave);
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_onFill
                                                           : (note == kMiddleC ? theme.text_primary : theme.text_secondary)));
            g.drawText(cLabel,
                       rowRect.reduced(norma::core::space::s6, 0.0f).toNearestInt(),
                       juce::Justification::centredRight,
                       false);
        }
    }

    // Right border dividing piano keys from note grid
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.getRight() - px(norma::core::border::width), area.getY(), px(norma::core::border::width), area.getHeight());
}

void PianoRollComponent::paintNoteGrid(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area);

    g.setColour(NormaLookAndFeel::colour(theme.surface_base));
    g.fillRect(area);

    // Horizontal pitch lanes (black-key shading + optional scale highlight tint)
    for (int note = kMinMidiNote; note <= kMaxMidiNote; ++note) {
        const float y = pitchToY(note);
        if (y + rowHeight < static_cast<float>(area.getY()) || y > static_cast<float>(area.getBottom()))
            continue;

        const auto laneRect = juce::Rectangle<float>(static_cast<float>(area.getX()),
                                                     y,
                                                     static_cast<float>(area.getWidth()),
                                                     rowHeight);
        if (isBlackKey(note)) {
            g.setColour(NormaLookAndFeel::colour(theme.surface_sunken).withAlpha(0.55f));
            g.fillRect(laneRect);
        }

        if (isNoteInActiveScale(note)) {
            g.setColour(NormaLookAndFeel::colour(daw.track_midi).withAlpha(0.11f));
            g.fillRect(laneRect);
        }

        const bool isC = (note % kSemitonesPerOctave == 0);
        g.setColour(NormaLookAndFeel::colour(isC ? theme.line_edge : theme.line_divider).withAlpha(isC ? 0.30f : 0.65f));
        g.fillRect(laneRect.getX(), laneRect.getBottom() - norma::core::border::width, laneRect.getWidth(), norma::core::border::width);
    }

    // Shade area beyond current clip end so clip boundary is unmistakably clear
    if (auto* clip = targetClip.get()) {
        const float clipEndX = beatToX(clip->getLengthInBeats().inBeats());
        if (clipEndX < static_cast<float>(area.getRight())) {
            const float shadeStart = std::max(static_cast<float>(area.getX()), clipEndX);
            g.setColour(NormaLookAndFeel::colour(theme.surface_sunken).withAlpha(0.45f));
            g.fillRect(shadeStart,
                       static_cast<float>(area.getY()),
                       static_cast<float>(area.getRight()) - shadeStart,
                       static_cast<float>(area.getHeight()));
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.45f));
            g.fillRect(clipEndX, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
        }
    }

    // Vertical time gridlines (bar, beat, active quantize subdivision)
    const double beatsPerBar = getBeatsPerBar();
    const double gridStep = getGridBeats();
    const double visibleEndBeat = scrollXBeats + static_cast<double>(area.getWidth()) / static_cast<double>(pixelsPerBeat) + gridStep;

    // Draw subdivision lines only when spacing is visually readable (>= s6 px)
    if (gridStep * static_cast<double>(pixelsPerBeat) >= static_cast<double>(norma::core::space::s6)) {
        const long long firstStep = std::max<long long>(0, static_cast<long long>(std::floor(scrollXBeats / gridStep)));
        const long long lastStep = static_cast<long long>(std::ceil(visibleEndBeat / gridStep));
        g.setColour(NormaLookAndFeel::colour(theme.line_divider).withAlpha(0.45f));
        for (long long stepIdx = firstStep; stepIdx <= lastStep; ++stepIdx) {
            const double b = static_cast<double>(stepIdx) * gridStep;
            const float x = beatToX(b);
            g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
        }
    }

    const double firstBeat = std::max(0.0, std::floor(scrollXBeats));
    for (double b = firstBeat; b <= visibleEndBeat; b += 1.0) {
        const float x = beatToX(b);
        const double barMod = std::fmod(b, beatsPerBar);
        const bool isBar = (std::abs(barMod) < 1.0e-4 || std::abs(barMod - beatsPerBar) < 1.0e-4);
        g.setColour(NormaLookAndFeel::colour(isBar ? theme.line_edge : theme.line_divider).withAlpha(isBar ? 0.42f : 0.85f));
        g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
    }

    // MIDI Notes
    bool hasAnyNotes = false;
    if (auto* clip = targetClip.get()) {
        if (clip->hasValidSequence()) {
            const auto& notes = clip->getSequence().getNotes();
            hasAnyNotes = !notes.isEmpty();
            const auto noteFont = laf.makeFont(norma::core::text::meta);
            g.setFont(noteFont);

            for (const auto* note : notes) {
                if (note == nullptr)
                    continue;
                const int pitch = note->getNoteNumber();
                if (pitch < kMinMidiNote || pitch > kMaxMidiNote)
                    continue;

                const auto rect = getNoteRect(*note);
                if (!rect.intersects(area.toFloat()))
                    continue;

                const bool selected = isNoteSelected(note->state);
                const float velNorm = std::clamp(static_cast<float>(note->getVelocity()) / static_cast<float>(kMaxMidiVelocity), 0.1f, 1.0f);

                const auto baseFill = NormaLookAndFeel::colour(selected ? theme.accent_fill : daw.track_midi);
                g.setColour(baseFill);
                g.fillRoundedRectangle(rect, norma::core::radius::xs);

                // Inner velocity intensity bar at bottom edge (encodes velocity without losing fill color)
                const float velBarH = norma::core::space::s2;
                const auto velBar = juce::Rectangle<float>(rect.getX() + norma::core::space::s2,
                                                           rect.getBottom() - velBarH - norma::core::border::width,
                                                           std::max(norma::core::space::s2, (rect.getWidth() - norma::core::space::s4) * velNorm),
                                                           velBarH);
                g.setColour(NormaLookAndFeel::colour(theme.accent_onFill).withAlpha(selected ? 0.85f : 0.50f));
                g.fillRect(velBar);

                // Crisp edge contrast; selected notes gain focus ring (NRM-COL-002 / NRM-COL-003)
                g.setColour(NormaLookAndFeel::colour(selected ? theme.line_ring : theme.line_edge).withAlpha(selected ? 1.0f : 0.70f));
                g.drawRoundedRectangle(rect,
                                       norma::core::radius::xs,
                                       selected ? norma::core::focus::width : norma::core::border::width);

                // Pitch label when note rectangle is wide and tall enough
                if (rect.getWidth() >= noteLabelMinWidthPx() && rect.getHeight() >= norma::core::space::s12) {
                    const auto name = juce::MidiMessage::getMidiNoteName(pitch, true, true, 4);
                    g.setColour(NormaLookAndFeel::colour(theme.accent_onFill));
                    g.drawText(name,
                               rect.reduced(norma::core::space::s4, 0.0f).toNearestInt(),
                               juce::Justification::centredLeft,
                               false);
                }
            }
        }
    }

    // Restrained empty-state cue when no notes exist yet
    if (!hasAnyNotes) {
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        const auto hintRect = area.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
        g.drawText("Double-click or Ctrl+Click to add notes",
                   hintRect,
                   juce::Justification::bottomRight,
                   false);
    }

    // Rubber-band marquee selection overlay
    if (dragMode == DragMode::marquee && !marqueeRect.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.20f));
        g.fillRect(marqueeRect);
        g.setColour(NormaLookAndFeel::colour(theme.line_ring));
        g.drawRect(marqueeRect, norma::core::border::width);
    }
}

void PianoRollComponent::paintVelocityLane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    // Left gutter header for Velocity Lane
    if (!velocityGutterBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        g.fillRect(velocityGutterBounds);

        g.setFont(laf.makeFont(norma::core::text::meta, true));
        g.setColour(NormaLookAndFeel::colour(activeVelocityReadout >= 0 ? theme.accent_text : theme.text_secondary));
        const auto headerLabel = (activeVelocityReadout >= 0)
                                     ? ("Vel " + juce::String(activeVelocityReadout))
                                     : juce::String("Velocity");
        const auto pad = px(norma::core::space::s4);
        auto inner = velocityGutterBounds.reduced(pad, pad);
        g.drawText(headerLabel, inner.removeFromTop(px(norma::core::size::iconSm)), juce::Justification::centredRight, false);

        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.drawText("127", inner, juce::Justification::topRight, false);
        g.drawText("64", inner, juce::Justification::centredRight, false);
        g.drawText("0", inner, juce::Justification::bottomRight, false);

        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.fillRect(velocityGutterBounds.getX(), velocityGutterBounds.getY(), velocityGutterBounds.getWidth(), px(norma::core::border::width));
        g.fillRect(velocityGutterBounds.getRight() - px(norma::core::border::width),
                   velocityGutterBounds.getY(),
                   px(norma::core::border::width),
                   velocityGutterBounds.getHeight());
    }

    if (area.isEmpty())
        return;

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area);

    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
    g.fillRect(area);

    const float padV = norma::core::space::s6;
    const float topY = static_cast<float>(area.getY()) + padV;
    const float botY = static_cast<float>(area.getBottom()) - padV;
    const float spanY = std::max(1.0f, botY - topY);

    // Midpoint (64) and nominal (100) reference lines
    g.setColour(NormaLookAndFeel::colour(theme.line_divider).withAlpha(0.65f));
    const float midY = botY - spanY * (static_cast<float>(kMidMidiVelocity) / static_cast<float>(kMaxMidiVelocity));
    g.fillRect(static_cast<float>(area.getX()), midY, static_cast<float>(area.getWidth()), norma::core::border::width);

    // Subtle bar lines synchronized with note grid
    const double beatsPerBar = getBeatsPerBar();
    const double firstBarBeat = std::max(0.0, std::floor(scrollXBeats / beatsPerBar) * beatsPerBar);
    const double endBeat = scrollXBeats + static_cast<double>(area.getWidth()) / static_cast<double>(pixelsPerBeat) + beatsPerBar;
    g.setColour(NormaLookAndFeel::colour(theme.line_divider).withAlpha(0.75f));
    for (double b = firstBarBeat; b <= endBeat; b += beatsPerBar) {
        const float x = beatToX(b);
        g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
    }

    // Velocity stems aligned under every note start
    if (auto* clip = targetClip.get()) {
        if (clip->hasValidSequence()) {
            const float stemW = norma::core::space::s2;
            const float headD = norma::core::space::s6;
            const float headR = headD * 0.5f;

            for (const auto* note : clip->getSequence().getNotes()) {
                if (note == nullptr)
                    continue;
                const float x = beatToX(note->getStartBeat().inBeats()) + stemW;
                if (x < static_cast<float>(area.getX()) - headD || x > static_cast<float>(area.getRight()) + headD)
                    continue;

                const bool selected = isNoteSelected(note->state);
                const float velNorm = std::clamp(static_cast<float>(note->getVelocity()) / static_cast<float>(kMaxMidiVelocity), 0.0f, 1.0f);
                const float headY = botY - velNorm * spanY;

                const auto stemCol = NormaLookAndFeel::colour(selected ? theme.line_ring : daw.track_midi);
                g.setColour(stemCol);
                g.fillRect(x - stemW * 0.5f, headY, stemW, std::max(norma::core::border::width, botY - headY));

                g.fillEllipse(x - headR, headY - headR, headD, headD);
                if (selected) {
                    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
                    g.drawEllipse(x - headR, headY - headR, headD, headD, norma::core::border::width);
                }
            }
        }
    }

    // Top divider separating Velocity Lane from Note Grid
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.getX(), area.getY(), area.getWidth(), px(norma::core::border::width));
}

void PianoRollComponent::paintPlayhead(juce::Graphics& g, juce::Rectangle<int> clipArea)
{
    if (edit == nullptr || clipArea.isEmpty())
        return;

    const auto transportPos = edit->getTransport().getPosition();
    const auto editBeat = edit->tempoSequence.toBeats(transportPos);
    double relativeBeat = editBeat.inBeats();
    if (auto* clip = targetClip.get())
        relativeBeat = (editBeat - clip->getStartBeat()).inBeats();

    const float x = beatToX(relativeBeat);
    if (x < static_cast<float>(clipArea.getX()) || x > static_cast<float>(clipArea.getRight()))
        return;

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(clipArea);

    g.setColour(NormaLookAndFeel::colour(laf.daw().playhead));
    g.fillRect(x - norma::core::focus::width * 0.5f,
               static_cast<float>(clipArea.getY()),
               norma::core::focus::width,
               static_cast<float>(clipArea.getHeight()));

    // Playhead cap triangle in ruler
    if (!rulerBounds.isEmpty()) {
        const float capHalf = norma::core::space::s4;
        const float capY = static_cast<float>(rulerBounds.getY());
        const float capH = norma::core::space::s6;
        juce::Path cap;
        cap.startNewSubPath(x - capHalf, capY);
        cap.lineTo(x + capHalf, capY);
        cap.lineTo(x, capY + capH);
        cap.closeSubPath();
        g.fillPath(cap);
    }
}

//==============================================================================
void PianoRollComponent::mouseDown(const juce::MouseEvent& event)
{
    grabKeyboardFocus();
    const auto pos = event.position;
    dragStartPos = pos;
    lastDragPos = pos;
    dragMode = DragMode::none;

    // 1. Beat Ruler -> scrub playhead
    if (rulerBounds.toFloat().contains(pos)) {
        dragMode = DragMode::rulerScrub;
        scrubPlayheadAt(pos.x, !event.mods.isAltDown());
        return;
    }

    // 2. Piano Key Gutter -> preview key
    if (keyGutterBounds.toFloat().contains(pos)) {
        const int note = yToPitch(pos.y);
        dragMode = DragMode::pianoKeyPreview;
        pressedKeyNote = note;
        sendPreviewNote(note, kDefaultNoteVelocity);
        repaint(keyGutterBounds);
        return;
    }

    // 3. Velocity Lane -> live velocity edit
    if (showVelocityLane && velocityLaneBounds.toFloat().contains(pos)) {
        auto* clip = targetClip.get();
        if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
            return;

        edit->getUndoManager().beginNewTransaction("Edit MIDI Velocity");
        dragMode = DragMode::velocityEdit;

        // If notes are selected and click is near a selected note stem, restrict sweep to selected notes
        velocityDragRespectsSelection = false;
        if (!selectedNoteStates.empty()) {
            const float tol = velocityHitTolerancePx();
            for (const auto& st : selectedNoteStates) {
                if (const auto* n = clip->getSequence().getNoteFor(st)) {
                    if (std::abs(beatToX(n->getStartBeat().inBeats()) - pos.x) <= tol) {
                        velocityDragRespectsSelection = true;
                        break;
                    }
                }
            }
        }

        updateVelocityAtDrag(pos, pos);
        return;
    }

    // 4. Main Note Grid
    if (!gridBounds.toFloat().contains(pos))
        return;

    bool hitRightEdge = false;
    auto* hitNote = hitTestNote(pos, hitRightEdge);

    // Ctrl+Click on empty grid acts as Logic Pencil secondary tool to create note
    if (hitNote == nullptr && event.mods.isCommandDown()) {
        createNoteAt(pos, true);
        return;
    }

    if (hitNote != nullptr) {
        if (event.mods.isShiftDown()) {
            toggleSelection(hitNote->state);
            repaint();
            return;
        }

        if (!isNoteSelected(hitNote->state)) {
            clearSelection();
            addToSelection(hitNote->state);
        }

        pruneSelection();
        dragSnapshots.clear();
        if (auto* clip = targetClip.get()) {
            auto& seq = clip->getSequence();
            for (const auto& st : selectedNoteStates) {
                if (const auto* n = seq.getNoteFor(st)) {
                    dragSnapshots.push_back({
                        n->state,
                        n->getStartBeat().inBeats(),
                        n->getLengthBeats().inBeats(),
                        n->getNoteNumber(),
                        n->getVelocity()
                    });
                }
            }
        }

        dragAnchorBeat = xToBeat(pos.x);
        dragAnchorPitch = yToPitch(pos.y);

        if (edit != nullptr) {
            edit->getUndoManager().beginNewTransaction(hitRightEdge ? "Resize MIDI Notes" : "Move MIDI Notes");
        }

        if (hitRightEdge) {
            dragMode = DragMode::resizeNotes;
        } else {
            dragMode = DragMode::moveNotes;
            sendPreviewNote(hitNote->getNoteNumber(), hitNote->getVelocity());
            lastPreviewPitch = hitNote->getNoteNumber();
        }
        repaint();
        return;
    }

    // Empty grid click without Ctrl -> rubber-band marquee selection
    dragMode = DragMode::marquee;
    marqueeRect = { pos.x, pos.y, 0.0f, 0.0f };
    if (event.mods.isShiftDown()) {
        marqueeInitialSelection = selectedNoteStates;
    } else {
        marqueeInitialSelection.clear();
        clearSelection();
    }
    repaint();
}

void PianoRollComponent::mouseDrag(const juce::MouseEvent& event)
{
    const auto pos = event.position;

    switch (dragMode) {
        case DragMode::none:
            break;

        case DragMode::rulerScrub:
            scrubPlayheadAt(pos.x, !event.mods.isAltDown());
            break;

        case DragMode::pianoKeyPreview: {
            const int nextNote = yToPitch(pos.y);
            if (nextNote != pressedKeyNote) {
                if (pressedKeyNote >= 0)
                    sendPreviewNote(pressedKeyNote, 0);
                pressedKeyNote = nextNote;
                sendPreviewNote(pressedKeyNote, kDefaultNoteVelocity);
                repaint(keyGutterBounds);
            }
            break;
        }

        case DragMode::velocityEdit:
            updateVelocityAtDrag(lastDragPos, pos);
            break;

        case DragMode::moveNotes: {
            auto* clip = targetClip.get();
            if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
                break;

            const double rawDeltaBeat = xToBeat(pos.x) - dragAnchorBeat;
            const double step = getGridBeats();
            const double deltaBeat = event.mods.isAltDown()
                                         ? rawDeltaBeat
                                         : (std::round(rawDeltaBeat / step) * step);
            const int deltaPitch = yToPitch(pos.y) - dragAnchorPitch;

            auto& seq = clip->getSequence();
            auto& um = edit->getUndoManager();
            const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

            double maxEndBeat = 0.0;
            int anchorNewPitch = -1;
            for (std::size_t i = 0; i < dragSnapshots.size(); ++i) {
                const auto& snap = dragSnapshots[i];
                if (auto* note = seq.getNoteFor(snap.state)) {
                    const double newStart = std::max(0.0, snap.startBeat + deltaBeat);
                    const int newPitch = std::clamp(snap.pitch + deltaPitch, kMinMidiNote, kMaxMidiNote);
                    note->setStartAndLength(te::BeatPosition::fromBeats(newStart),
                                            te::BeatDuration::fromBeats(snap.lengthBeats),
                                            &um);
                    note->setNoteNumber(newPitch, &um);
                    maxEndBeat = std::max(maxEndBeat, newStart + snap.lengthBeats);
                    if (i == 0)
                        anchorNewPitch = newPitch;
                }
            }

            if (anchorNewPitch >= 0 && anchorNewPitch != lastPreviewPitch) {
                if (lastPreviewPitch >= 0)
                    sendPreviewNote(lastPreviewPitch, 0);
                sendPreviewNote(anchorNewPitch, kDefaultNoteVelocity);
                lastPreviewPitch = anchorNewPitch;
            }

            ensureClipCoversBeat(*clip, maxEndBeat);
            updateScrollBars();
            repaint();
            break;
        }

        case DragMode::resizeNotes: {
            auto* clip = targetClip.get();
            if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
                break;

            const double rawDeltaBeat = xToBeat(pos.x) - dragAnchorBeat;
            const double step = getGridBeats();
            const double deltaBeat = event.mods.isAltDown()
                                         ? rawDeltaBeat
                                         : (std::round(rawDeltaBeat / step) * step);

            auto& seq = clip->getSequence();
            auto& um = edit->getUndoManager();
            const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

            double maxEndBeat = 0.0;
            for (const auto& snap : dragSnapshots) {
                if (auto* note = seq.getNoteFor(snap.state)) {
                    const double newLen = std::max(kMinNoteLengthBeats, snap.lengthBeats + deltaBeat);
                    note->setStartAndLength(te::BeatPosition::fromBeats(snap.startBeat),
                                            te::BeatDuration::fromBeats(newLen),
                                            &um);
                    maxEndBeat = std::max(maxEndBeat, snap.startBeat + newLen);
                }
            }

            ensureClipCoversBeat(*clip, maxEndBeat);
            updateScrollBars();
            repaint();
            break;
        }

        case DragMode::marquee: {
            const float x0 = std::min(dragStartPos.x, pos.x);
            const float y0 = std::min(dragStartPos.y, pos.y);
            const float x1 = std::max(dragStartPos.x, pos.x);
            const float y1 = std::max(dragStartPos.y, pos.y);
            marqueeRect = { x0, y0, x1 - x0, y1 - y0 };

            selectedNoteStates = marqueeInitialSelection;
            if (auto* clip = targetClip.get()) {
                if (clip->hasValidSequence()) {
                    for (const auto* note : clip->getSequence().getNotes()) {
                        if (note == nullptr)
                            continue;
                        if (getNoteRect(*note).intersects(marqueeRect))
                            addToSelection(note->state);
                    }
                }
            }
            repaint();
            break;
        }
    }

    lastDragPos = pos;
}

void PianoRollComponent::mouseUp(const juce::MouseEvent&)
{
    if (pressedKeyNote >= 0) {
        sendPreviewNote(pressedKeyNote, 0);
        pressedKeyNote = -1;
    }
    if (lastPreviewPitch >= 0) {
        sendPreviewNote(lastPreviewPitch, 0);
        lastPreviewPitch = -1;
    }

    dragMode = DragMode::none;
    marqueeRect = {};
    dragSnapshots.clear();
    marqueeInitialSelection.clear();
    activeVelocityReadout = -1;
    velocityDragRespectsSelection = false;
    repaint();
}

void PianoRollComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (!gridBounds.toFloat().contains(event.position))
        return;

    bool hitRightEdge = false;
    if (hitTestNote(event.position, hitRightEdge) == nullptr)
        createNoteAt(event.position, false);
}

void PianoRollComponent::mouseMove(const juce::MouseEvent& event)
{
    const auto pos = event.position;

    if (keyGutterBounds.toFloat().contains(pos)) {
        const int nextHover = yToPitch(pos.y);
        if (nextHover != hoveredKeyNote) {
            hoveredKeyNote = nextHover;
            repaint(keyGutterBounds);
            repaint(rulerCornerBounds);
        }
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        return;
    }

    if (hoveredKeyNote >= 0) {
        hoveredKeyNote = -1;
        repaint(keyGutterBounds);
        repaint(rulerCornerBounds);
    }

    if (gridBounds.toFloat().contains(pos)) {
        bool hitRightEdge = false;
        if (hitTestNote(pos, hitRightEdge) != nullptr) {
            setMouseCursor(hitRightEdge ? juce::MouseCursor::LeftRightResizeCursor
                                        : juce::MouseCursor::NormalCursor);
            return;
        }
    }

    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void PianoRollComponent::mouseExit(const juce::MouseEvent&)
{
    if (hoveredKeyNote >= 0) {
        hoveredKeyNote = -1;
        repaint(keyGutterBounds);
        repaint(rulerCornerBounds);
    }
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void PianoRollComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    const float deltaY = wheel.deltaY;
    const float deltaX = wheel.deltaX;

    // Alt + Scroll: horizontal zoom anchored around cursor X
    if (event.mods.isAltDown()) {
        const double anchorBeat = xToBeat(event.position.x);
        const float factor = (deltaY > 0.0f) ? 1.15f : (1.0f / 1.15f);
        pixelsPerBeat = std::clamp(pixelsPerBeat * factor, minPixelsPerBeatPx(), maxPixelsPerBeatPx());
        const double cursorOffsetBeats = static_cast<double>(event.position.x - static_cast<float>(gridBounds.getX()))
                                         / static_cast<double>(pixelsPerBeat);
        scrollXBeats = std::max(0.0, anchorBeat - cursorOffsetBeats);
        updateScrollBars();
        repaint();
        return;
    }

    // Ctrl + Scroll: vertical zoom anchored around cursor Y
    if (event.mods.isCommandDown()) {
        const float localY = (event.position.y - static_cast<float>(gridBounds.getY())) + scrollYPx;
        const float anchorRow = localY / std::max(1.0f, rowHeight);
        const float factor = (deltaY > 0.0f) ? 1.15f : (1.0f / 1.15f);
        rowHeight = std::clamp(rowHeight * factor, minRowHeightPx(), maxRowHeightPx());
        scrollYPx = std::max(0.0f, anchorRow * rowHeight - (event.position.y - static_cast<float>(gridBounds.getY())));
        updateScrollBars();
        repaint();
        return;
    }

    // Shift + Scroll or trackpad horizontal wheel -> horizontal scroll
    if (event.mods.isShiftDown() || std::abs(deltaX) > std::abs(deltaY)) {
        const float delta = (std::abs(deltaX) > 0.001f) ? deltaX : deltaY;
        scrollXBeats = std::max(0.0, scrollXBeats - static_cast<double>(delta) * 2.0);
        updateScrollBars();
        repaint();
        return;
    }

    // Default wheel -> vertical pitch scroll
    scrollYPx = std::max(0.0f, scrollYPx - deltaY * rowHeight * 4.0f);
    updateScrollBars();
    repaint();
}

//==============================================================================
bool PianoRollComponent::keyPressed(const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    const int code = key.getKeyCode();

    if (mods.isCommandDown()) {
        if (code == 'A' || code == 'a') {
            selectAllNotes();
            return true;
        }
        if (code == '4' && popOutCallback) {
            popOutCallback();
            return true;
        }
        if (code == 'Z' || code == 'z') {
            if (edit != nullptr) {
                if (mods.isShiftDown())
                    edit->getUndoManager().redo();
                else
                    edit->getUndoManager().undo();
                refreshFromClip();
            }
            return true;
        }
        if (code == 'Y' || code == 'y') {
            if (edit != nullptr) {
                edit->getUndoManager().redo();
                refreshFromClip();
            }
            return true;
        }
        return false;
    }

    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) {
        deleteSelectedNotes();
        return true;
    }

    if (!mods.isAltDown() && (code == 'Q' || code == 'q')) {
        quantizeSelection();
        return true;
    }

    if (code == juce::KeyPress::upKey && !selectedNoteStates.empty()) {
        transposeSelectedNotes(mods.isShiftDown() ? kSemitonesPerOctave : 1);
        return true;
    }
    if (code == juce::KeyPress::downKey && !selectedNoteStates.empty()) {
        transposeSelectedNotes(mods.isShiftDown() ? -kSemitonesPerOctave : -1);
        return true;
    }
    if (code == juce::KeyPress::leftKey && !selectedNoteStates.empty()) {
        nudgeSelectedNotes(-getGridBeats());
        return true;
    }
    if (code == juce::KeyPress::rightKey && !selectedNoteStates.empty()) {
        nudgeSelectedNotes(getGridBeats());
        return true;
    }

    return false;
}

//==============================================================================
void PianoRollComponent::scrollBarMoved(juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart)
{
    if (scrollBarThatHasMoved == &horizontalScrollBar) {
        scrollXBeats = std::max(0.0, newRangeStart);
        repaint();
    } else if (scrollBarThatHasMoved == &verticalScrollBar) {
        scrollYPx = std::max(0.0f, static_cast<float>(newRangeStart));
        repaint();
    }
}

void PianoRollComponent::timerCallback()
{
    if (edit == nullptr)
        return;

    const double posSec = edit->getTransport().getPosition().inSeconds();
    if (std::abs(posSec - lastPaintedPlayheadSec) > 1.0e-4) {
        lastPaintedPlayheadSec = posSec;
        repaint();
    }
}

void PianoRollComponent::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)
{
    if (!suppressListenerRepaint)
        repaint();
}

void PianoRollComponent::valueTreeChildAdded(juce::ValueTree&, juce::ValueTree&)
{
    if (!suppressListenerRepaint) {
        updateScrollBars();
        repaint();
    }
}

void PianoRollComponent::valueTreeChildRemoved(juce::ValueTree&, juce::ValueTree&, int)
{
    if (!suppressListenerRepaint) {
        pruneSelection();
        updateScrollBars();
        repaint();
    }
}

void PianoRollComponent::valueTreeChildOrderChanged(juce::ValueTree&, int, int)
{
    if (!suppressListenerRepaint)
        repaint();
}

void PianoRollComponent::valueTreeRedirected(juce::ValueTree&)
{
    if (!suppressListenerRepaint) {
        pruneSelection();
        updateScrollBars();
        repaint();
    }
}

} // namespace kantus
