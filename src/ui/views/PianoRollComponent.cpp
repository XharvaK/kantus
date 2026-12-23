#include "ui/views/PianoRollComponent.h"

#include "engine/MessageStallWatch.h"
#include "engine/PatternRegion.h"
#include "engine/PerfUiCounters.h"
#include "engine/AutomationController.h"
#include "engine/ControllerValue.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "ui/NoteNames.h"

#include <algorithm>
#include <map>
#include <array>
#include <cmath>
#include <limits>

namespace kantus {

namespace {

juce::String withShortcutHint(const juce::String& text, const juce::String& hint)
{
    return hint.isEmpty() ? text : text + " (" + hint + ")";
}

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

// Musical domain constants (MIDI pitches, velocity range, timing defaults)
constexpr int kMinMidiNote = 0;         // C-1
constexpr int kMaxMidiNote = 127;       // G9
constexpr int kNumPitchRows = kMaxMidiNote - kMinMidiNote + 1;
constexpr int kMiddleC = 60;            // C3 in Logic's spelling
constexpr int kSemitonesPerOctave = 12;
constexpr int kMaxMidiVelocity = 127;
constexpr int kMidMidiVelocity = 64;
constexpr int kDefaultNoteVelocity = 100;
constexpr double kDefaultClipBars = 4.0;constexpr double kMinNoteLengthBeats = 0.125; // 1/32
constexpr double kMinTimelineBeats = 16.0;
constexpr double kTimelineTailPaddingBeats = 8.0;
constexpr int kDoubleClickPreviewMs = 250;

// UI layout dimensions derived exclusively from norma::core tokens
float toolbarHeightPx() noexcept { return norma::core::size::row; }
float rulerHeightPx() noexcept { return norma::core::size::controlSm; }
/** Wide enough for "Closed Hat", so drums keep their names. */
float keyGutterWidthPx() noexcept { return norma::core::space::s48 + norma::core::space::s24; }
float velocityLaneHeightPx() noexcept
{
    return norma::core::space::s48 + norma::core::space::s32 + norma::core::space::s4;
}
float ccLaneHeightPx() noexcept
{
    return norma::core::space::s48 + norma::core::space::s4;
}
float automationLaneHeightPx() noexcept
{
    return norma::core::space::s48 + norma::core::space::s4;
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
float dragThresholdPx() noexcept { return norma::core::space::s4; }

juce::Colour velocityToColour(int velocity, const norma::kantus::DawColors& daw) noexcept
{
    const float norm = std::clamp(static_cast<float>(velocity - 1) / static_cast<float>(kMaxMidiVelocity - 1),
                                  0.0f, 1.0f);
    const auto cSoft = NormaLookAndFeel::colour(daw.velocity_soft);
    const auto cMid  = NormaLookAndFeel::colour(daw.velocity_mid);
    const auto cLoud = NormaLookAndFeel::colour(daw.velocity_loud);
    const auto cPeak = NormaLookAndFeel::colour(daw.velocity_peak);

    constexpr float kStop1 = 1.0f / 3.0f;
    constexpr float kStop2 = 2.0f / 3.0f;
    if (norm <= kStop1)
        return cSoft.interpolatedWith(cMid, norm / kStop1);
    if (norm <= kStop2)
        return cMid.interpolatedWith(cLoud, (norm - kStop1) / (kStop2 - kStop1));
    return cLoud.interpolatedWith(cPeak, (norm - kStop2) / (1.0f - kStop2));
}

juce::String shortDrumName(const juce::String& name)
{
    if (name == "Acoustic Kick")  return "Kick 2";
    if (name == "Electric Snare") return "Snare 2";
    return name;
}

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
{    const int pc = ((pitchClass % kSemitonesPerOctave) + kSemitonesPerOctave) % kSemitonesPerOctave;
    // Scale indices match scaleCombo IDs - 1: 0=Off, then 12 roots x 8 modes.
    static constexpr std::array<std::array<int, 7>, 8> kModes { {
        { { 0, 2, 4, 5, 7, 9, 11 } },  // Major
        { { 0, 2, 3, 5, 7, 8, 10 } },  // Minor
        { { 0, 2, 3, 5, 7, 9, 10 } },  // Dorian
        { { 0, 1, 3, 5, 7, 8, 10 } },  // Phrygian
        { { 0, 2, 4, 6, 7, 9, 11 } },  // Lydian
        { { 0, 2, 4, 5, 7, 9, 10 } },  // Mixolydian
        { { 0, 1, 3, 5, 6, 8, 10 } },  // Locrian
        { { 0, 2, 3, 5, 7, 8, 11 } },  // Harmonic Minor
    } };

    if (scaleIndex <= 0
        || scaleIndex > static_cast<int>(kModes.size()) * kSemitonesPerOctave)
        return false;

    const int modeIndex = (scaleIndex - 1) % static_cast<int>(kModes.size());
    const int root = (scaleIndex - 1) / static_cast<int>(kModes.size());

    for (const int interval : kModes[static_cast<std::size_t>(modeIndex)])
        if ((root + interval) % kSemitonesPerOctave == pc)
            return true;

    return false;
}

te::AutomatableParameter::Ptr activeAutomationParameterFor(const te::AudioTrack* track)
{
    if (track == nullptr)
        return {};

    auto& mutableTrack = const_cast<te::AudioTrack&>(*track);
    const auto parameters = AutomationController::collectParameters(mutableTrack);

    if (parameters.empty())
        return {};

    const auto key = track->state.getProperty("kantusActiveAutoParamId").toString();

    if (key.isNotEmpty())
        for (const auto& ref : parameters)
            if (ref.key == key)
                return ref.parameter;

    for (const auto& ref : parameters)
        if (ref.isVolume)
            return ref.parameter;

    return parameters.front().parameter;
}

juce::String automationParameterLabelFor(const te::AudioTrack* track)
{
    const auto parameter = activeAutomationParameterFor(track);

    if (parameter == nullptr)
        return "Automation";

    const auto name = parameter->getParameterName();
    return name.isNotEmpty() ? name : juce::String("Automation");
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
    cancelPendingUpdate();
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
    // Unified bottom-dock tab controls (hidden until setDockedTabBar(true, ...))
    dockMixerTabBtn.setClickingTogglesState(false);
    dockMixerTabBtn.setToggleState(false, juce::dontSendNotification);
    dockMixerTabBtn.setWantsKeyboardFocus(true);
    dockMixerTabBtn.setConnectedEdges(juce::Button::ConnectedOnRight);
    dockMixerTabBtn.onClick = [this] {
        if (switchToMixerCallback)
            switchToMixerCallback();
    };
    addChildComponent(dockMixerTabBtn);

    dockPianoRollTabBtn.setClickingTogglesState(false);
    dockPianoRollTabBtn.setToggleState(true, juce::dontSendNotification);
    dockPianoRollTabBtn.setWantsKeyboardFocus(true);
    dockPianoRollTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft);
    addChildComponent(dockPianoRollTabBtn);

    gridCombo.addItem("1/4", 1);
    gridCombo.addItem("1/8", 2);
    gridCombo.addItem("1/16", 3);
    gridCombo.addItem("1/32", 4);
    gridCombo.addItem("1/8T", 5);
    gridCombo.addItem("1/16T", 6);
    gridCombo.setSelectedId(3, juce::dontSendNotification);
    gridCombo.setTooltip("How fine the grid is");
    gridCombo.setWantsKeyboardFocus(true);
    gridCombo.onChange = [this] { repaint(); };
    addAndMakeVisible(gridCombo);

    quantizeBtn.setWantsKeyboardFocus(true);
    quantizeBtn.onClick = [this] { quantizeSelection(); };
    addAndMakeVisible(quantizeBtn);

    swingSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    swingSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    swingSlider.setRange(0.0, 100.0, 1.0);
    swingSlider.setValue(0.0, juce::dontSendNotification);
    swingSlider.setScrollWheelEnabled(false);
    swingSlider.setTooltip("How much swing");
    swingSlider.setWantsKeyboardFocus(true);
    swingSlider.onValueChange = [this] {
        swingPercent = swingSlider.getValue();
        updateSwingReadout();
    };
    addAndMakeVisible(swingSlider);

    scaleCombo.addItem("Off", 1);
    {
        static const char* const rootNames[kSemitonesPerOctave] = {
            "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
        };
        static const char* const modeNames[8] = {
            "Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian",
            "Locrian", "Harmonic Minor"
        };

        int itemId = 2;

        for (int root = 0; root < kSemitonesPerOctave; ++root)
            for (const auto* mode : modeNames)
                scaleCombo.addItem(juce::String(rootNames[root]) + " " + mode, itemId++);
    }
    scaleCombo.setSelectedId(1, juce::dontSendNotification);
    scaleCombo.setTooltip("Show which notes are in the key");
    scaleCombo.setWantsKeyboardFocus(true);
    scaleCombo.onChange = [this] {
        activeScaleIndex = std::max(0, scaleCombo.getSelectedId() - 1);
        repaint();
    };
    addAndMakeVisible(scaleCombo);

    velocityToggleBtn.setClickingTogglesState(true);
    velocityToggleBtn.setToggleState(showVelocityLane, juce::dontSendNotification);
    velocityToggleBtn.setTooltip("Show how loud each note is");
    velocityToggleBtn.setWantsKeyboardFocus(true);
    velocityToggleBtn.onClick = [this] {
        showVelocityLane = velocityToggleBtn.getToggleState();
        updateVelocityToggleLabel();
        resized();
        repaint();
    };
    updateVelocityToggleLabel();
    addAndMakeVisible(velocityToggleBtn);

    auto setupLaneToggle = [this](juce::TextButton& button, bool initialState,
                                  const juce::String& tooltip) {
        button.setClickingTogglesState(true);
        button.setToggleState(initialState, juce::dontSendNotification);
        button.setTooltip(tooltip);
        button.setWantsKeyboardFocus(true);
        button.onClick = [this] {
            if (ccLaneBtn.getToggleState() != showCcLane) {
                showCcLane = ccLaneBtn.getToggleState();
                showRecordedController();
            }
            if (autoLaneBtn.getToggleState() != showAutomationLane) {
                showAutomationLane = autoLaneBtn.getToggleState();
            }
            resized();
            repaint();
        };
        addAndMakeVisible(button);
    };

    setupLaneToggle(ccLaneBtn, showCcLane, "Show the knobs and pedals you recorded");
    setupLaneToggle(autoLaneBtn, showAutomationLane,
                    "Show the automation");

    stepInputBtn.setClickingTogglesState(true);
    stepInputBtn.setToggleState(stepInputEnabled, juce::dontSendNotification);
    stepInputBtn.setTooltip("Step input: each key you play adds one note and moves on");
    stepInputBtn.setWantsKeyboardFocus(true);
    stepInputBtn.onClick = [this] { setStepInputEnabled(stepInputBtn.getToggleState()); };
    addAndMakeVisible(stepInputBtn);

    refreshShortcutTooltips();
    popOutBtn.setWantsKeyboardFocus(true);
    popOutBtn.onClick = [this] {
        if (popOutCallback)
            popOutCallback();
    };
    addAndMakeVisible(popOutBtn);

    updateDockTabStyles();
}

void PianoRollComponent::lookAndFeelChanged()
{
    updateDockTabStyles();
    repaint();
}

void PianoRollComponent::updateDockTabStyles()
{
    const auto& t = laf.theme();

    dockMixerTabBtn.setToggleState(false, juce::dontSendNotification);
    dockMixerTabBtn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
    dockMixerTabBtn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));

    dockPianoRollTabBtn.setToggleState(true, juce::dontSendNotification);
    dockPianoRollTabBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
    dockPianoRollTabBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
    dockPianoRollTabBtn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
}

void PianoRollComponent::setDockedTabBar(bool docked, std::function<void()> onSwitchToMixer)
{
    dockedTabBarVisible = docked;
    switchToMixerCallback = std::move(onSwitchToMixer);
    dockMixerTabBtn.setVisible(dockedTabBarVisible);
    dockPianoRollTabBtn.setVisible(dockedTabBarVisible);
    updateDockTabStyles();
    resized();
    repaint();
}

void PianoRollComponent::setProjectController(ProjectController* controller) noexcept
{
    projectController = controller;
}

void PianoRollComponent::setShortcutTextProvider(std::function<juce::String(const juce::String&)> provider)
{
    shortcutTextProvider = std::move(provider);
    refreshShortcutTooltips();
}

juce::String PianoRollComponent::shortcutHint(const juce::String& commandId) const
{
    return shortcutTextProvider ? shortcutTextProvider(commandId) : juce::String();
}

void PianoRollComponent::setInOwnWindow(bool inOwnWindow)
{
    isInOwnWindow = inOwnWindow;
    popOutBtn.setButtonText(inOwnWindow ? "Put back" : "Own window");
    refreshShortcutTooltips();
    resized();
}

void PianoRollComponent::refreshShortcutTooltips()
{
    dockMixerTabBtn.setTooltip(withShortcutHint("Show the Mixer", shortcutHint("kantus.view.toggleMixer")));
    dockPianoRollTabBtn.setTooltip(withShortcutHint("Piano Roll", shortcutHint("kantus.view.togglePianoRoll")));
    quantizeBtn.setTooltip(withShortcutHint("Move the selected notes onto the grid, or all of them",
                                            shortcutHint("kantus.edit.quantize")));
    popOutBtn.setTooltip(withShortcutHint(isInOwnWindow ? "Put the piano roll back into the main window" : "The piano roll in a window of its own",
                                          shortcutHint("kantus.window.pianoRollPopOut")));
}

juce::StringArray PianoRollComponent::getVisibleStringsForTests()
{
    juce::StringArray out;
    for (auto* button : { &dockMixerTabBtn, &dockPianoRollTabBtn, &quantizeBtn, &velocityToggleBtn, &popOutBtn }) {
        out.add(button->getButtonText());
        out.add(button->getTooltip());
    }
    return out;
}

juce::String PianoRollComponent::noteNameForPitch(int midiNote)
{
    return note_names::forMidiNote(midiNote);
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

void PianoRollComponent::notifyNotesChanged()
{
    if (onNotesChanged)
        onNotesChanged();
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
            if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip); midiClip != nullptr && ! PatternRegion::isPatternClip(*midiClip)) {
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
    pendingClipScroll = false;
    invalidateNotePaintIndex();
    invalidateCcEventCache();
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

    // The region at the playhead, or the first one. A pattern has an editor of its own.
    if (targetClip.get() == nullptr && track != nullptr && edit != nullptr) {
        const auto playhead = edit->getTransport().getPosition();
        te::MidiClip *first = nullptr, *here = nullptr;
        for (auto* clip : track->getClips())
            if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip); midiClip != nullptr && ! PatternRegion::isPatternClip(*midiClip)) {
                if (first == nullptr)
                    first = midiClip;
                if (here == nullptr && midiClip->getEditTimeRange().contains(playhead))
                    here = midiClip;
            }

        if (auto* found = here != nullptr ? here : first) {
            setTargetClip(found);
            return;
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
    // New target clip: reset caches below along with selection and scroll.

    detachClipListener();
    targetClip = clip;
    clearSelection();
    invalidateNotePaintIndex();
    invalidateCcEventCache();

    if (clip != nullptr) {
        if (auto* ownerTrack = clip->getAudioTrack())
            targetTrack = ownerTrack;
        attachClipListener();
        showRecordedController();
    }

    pendingClipScroll = (clip != nullptr);
    if (pendingClipScroll && gridBounds.getHeight() > 0) {
        pendingClipScroll = false;
        scrollToClipNotes();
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
    // X2-13: stay detached while hidden inside a parent pane so closed-pane edits do not fire.
    if (getParentComponent() != nullptr && !isVisible())
        return;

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

void PianoRollComponent::visibilityChanged()
{
    if (getParentComponent() != nullptr && !isVisible()) {
        cancelPendingUpdate();
        listenerDirty = false;
        listenerNeedsScrollBars = false;
        listenerNeedsPrune = false;
        detachClipListener();
        return;
    }

    if (targetClip.get() != nullptr) {
        attachClipListener();
        pruneSelection();
        updateScrollBars();
        repaint();
    }
}

bool PianoRollComponent::showsPatternTrack() const
{
    if (auto* track = targetTrack.get())
        for (auto* clip : track->getClips())
            if (clip != nullptr && PatternRegion::isPatternClip(*clip))
                return true;
    return false;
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
        if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip); midiClip != nullptr && ! PatternRegion::isPatternClip(*midiClip)) {
            setTargetClip(midiClip);
            return midiClip;
        }
    }

    // Notes drawn here would play on top of the pattern, in a region of their own.
    if (showsPatternTrack())
        return nullptr;

    // Auto-create a 4-bar MidiClip on the target track, measured through the tempo map
    edit->getUndoManager().beginNewTransaction("New MIDI Region");
    const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
    double defaultEndBeat = kDefaultClipBars * getBeatsPerBar();
    const auto defaultBars = tempoGrid::buildBars(edit->tempoSequence, 0.0, 1.0e12,
                                                  static_cast<int>(kDefaultClipBars));
    if (static_cast<int>(defaultBars.size()) >= static_cast<int>(kDefaultClipBars))
        defaultEndBeat = defaultBars[static_cast<std::size_t>(kDefaultClipBars) - 1].endBeat;
    const auto endTime = edit->tempoSequence.toTime(
        te::BeatPosition::fromBeats(defaultEndBeat));
    auto created = track->insertMIDIClip(track->getName() + " Region",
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

    // Extend to the end of the bar containing the new end, using the tempo map so
    // off-bar clip starts and meter changes inside the clip stay aligned (U2-02).
    const double clipStartBeat = clip.getStartBeat().inBeats();
    const double absEndBeat = clipStartBeat + endBeat;
    double alignedAbsEndBeat = absEndBeat;
    const double barStart = tempoGrid::barStartBeatForBeat(edit->tempoSequence, absEndBeat);
    constexpr double kBarEpsilon = 1.0e-6;
    if (absEndBeat > barStart + kBarEpsilon) {
        const auto bars = tempoGrid::buildBars(edit->tempoSequence, absEndBeat, absEndBeat + 1.0, 1);
        if (!bars.empty())
            alignedAbsEndBeat = std::max(absEndBeat, bars.front().endBeat);
    }

    const double extendedBeats = std::max(endBeat, alignedAbsEndBeat - clipStartBeat);
    const auto newEndBeat = clip.getStartBeat() + te::BeatDuration::fromBeats(extendedBeats);
    clip.setEnd(edit->tempoSequence.toTime(newEndBeat), true);
}

void PianoRollComponent::refreshFromClip()
{
    if (targetClip.get() != nullptr && !observedSequenceState.isValid())
        attachClipListener();
    invalidateNotePaintIndex();
    invalidateCcEventCache();
    pruneSelection();
    updateScrollBars();
    repaint();
}

//==============================================================================
double PianoRollComponent::getGridBeats() const noexcept
{
    // The engine beat is the meter's denominator note, so a note value 1/X is
    // denominator / X engine beats (triplets x 2/3) (U2-03).
    double denominator = 4.0;
    if (edit != nullptr) {
        double referenceBeat = 0.0;
        if (auto* clip = targetClip.get()) {
            referenceBeat = clip->getStartBeat().inBeats();
        } else {
            referenceBeat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
        }
        const auto& ts = edit->tempoSequence.getTimeSigAt(
            te::BeatPosition::fromBeats(std::max(0.0, referenceBeat)));
        const int den = ts.denominator.get();
        if (den > 0)
            denominator = static_cast<double>(den);
    }

    switch (gridCombo.getSelectedId()) {
        case 1: return denominator / 4.0;                    // 1/4
        case 2: return denominator / 8.0;                    // 1/8
        case 3: return denominator / 16.0;                   // 1/16
        case 4: return denominator / 32.0;                   // 1/32
        case 5: return (denominator / 8.0) * (2.0 / 3.0);    // 1/8T
        case 6: return (denominator / 16.0) * (2.0 / 3.0);   // 1/16T
        default: return denominator / 16.0;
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

    const double referenceBeat = targetClip.get() != nullptr
                                     ? targetClip.get()->getStartBeat().inBeats()
                                     : 0.0;
    const auto bars = tempoGrid::buildBars(edit->tempoSequence,
                                           std::max(0.0, referenceBeat),
                                           std::max(1.0, referenceBeat) + 1.0e6,
                                           1);
    if (!bars.empty()) {
        const double length = bars.front().endBeat - bars.front().startBeat;
        if (length > 0.0)
            return length;
    }

    const auto& ts = edit->tempoSequence.getTimeSigAt(
        te::BeatPosition::fromBeats(std::max(0.0, referenceBeat)));
    const int num = ts.numerator.get();
    if (num <= 0)
        return 4.0;
    return static_cast<double>(num);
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

te::Plugin* PianoRollComponent::findTargetSynthPlugin() const noexcept
{
    auto* track = targetTrack.get();
    if (track == nullptr) {
        if (auto* clip = targetClip.get())
            track = clip->getAudioTrack();
    }
    if (track == nullptr)
        return nullptr;

    for (auto* p : track->pluginList) {
        if (p != nullptr && p->isSynth())
            return p;
    }
    return nullptr;
}

bool PianoRollComponent::hasDrumNoteNames() const
{
    auto* synth = findTargetSynthPlugin();
    if (synth == nullptr)
        return false;

    juce::String dummy;
    return synth->hasNameForMidiNoteNumber(36, 1, dummy)
           || synth->hasNameForMidiNoteNumber(38, 1, dummy);
}

juce::String PianoRollComponent::getDrumNameForNote(int midiNote) const
{
    auto* synth = findTargetSynthPlugin();
    if (synth == nullptr)
        return {};

    juce::String drumName;
    if (synth->hasNameForMidiNoteNumber(midiNote, 1, drumName))
        return drumName;
    return {};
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

void PianoRollComponent::selectAll()
{
    selectAllNotes();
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

void PianoRollComponent::copySelection()
{
    auto* clip = targetClip.get();
    if (clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& seq = clip->getSequence();
    double minStartBeat = std::numeric_limits<double>::max();
    std::vector<const te::MidiNote*> notesToCopy;
    notesToCopy.reserve(selectedNoteStates.size());

    for (const auto& st : selectedNoteStates) {
        if (const auto* note = seq.getNoteFor(st)) {
            notesToCopy.push_back(note);
            minStartBeat = std::min(minStartBeat, note->getStartBeat().inBeats());
        }
    }

    if (notesToCopy.empty())
        return;

    localNoteClipboard.clear();
    localNoteClipboard.reserve(notesToCopy.size());

    std::vector<ProjectController::MidiNoteData> sharedClipboard;
    if (projectController != nullptr)
        sharedClipboard.reserve(notesToCopy.size());

    for (const auto* note : notesToCopy) {
        const double relStart = std::max(0.0, note->getStartBeat().inBeats() - minStartBeat);
        const double len = std::max(kMinNoteLengthBeats, note->getLengthBeats().inBeats());
        localNoteClipboard.push_back({
            note->getNoteNumber(),
            relStart,
            len,
            note->getVelocity(),
            note->isMute()
        });
        if (projectController != nullptr) {
            sharedClipboard.push_back({
                note->getNoteNumber(),
                relStart,
                len,
                note->getVelocity(),
                note->isMute()
            });
        }
    }

    if (projectController != nullptr)
        projectController->copyMidiNotes(sharedClipboard);
}

void PianoRollComponent::cutSelection()
{
    copySelection();
    deleteSelectedNotes();
}

bool PianoRollComponent::hasNoteSelection() const
{
    auto* clip = targetClip.get();
    if (clip == nullptr || !clip->hasValidSequence())
        return false;

    auto& seq = clip->getSequence();
    for (const auto& st : selectedNoteStates) {
        if (st.isValid() && seq.getNoteFor(st) != nullptr)
            return true;
    }
    return false;
}

bool PianoRollComponent::hasAnyNotes() const
{
    auto* clip = targetClip.get();
    return clip != nullptr && clip->hasValidSequence() && !clip->getSequence().getNotes().isEmpty();
}

bool PianoRollComponent::canPaste() const
{
    // Mirrors pasteAtPlayhead(): the shared clipboard wins when it holds notes, else the local one.
    return (projectController != nullptr && projectController->hasMidiNoteClipboard())
           || !localNoteClipboard.empty();
}

juce::Point<float> PianoRollComponent::noteCentreForTest(const te::MidiNote& note) const
{
    return getNoteRect(note).getCentre();
}

void PianoRollComponent::pasteAtPlayhead()
{
    if (edit == nullptr)
        return;

    std::vector<LocalClipboardNote> toPaste;
    if (projectController != nullptr && projectController->hasMidiNoteClipboard()) {
        const auto& shared = projectController->getMidiNoteClipboard();
        toPaste.reserve(shared.size());
        for (const auto& n : shared)
            toPaste.push_back({ n.pitch, n.startBeat, n.lengthBeats, n.velocity, n.muted });
    } else {
        toPaste = localNoteClipboard;
    }

    if (toPaste.empty())
        return;

    auto* clip = ensureTargetClipForEditing();
    if (clip == nullptr || !clip->hasValidSequence())
        return;

    const auto transportPos = edit->getTransport().getPosition();
    const auto editBeat = edit->tempoSequence.toBeats(transportPos);
    const double rawRelBeat = std::max(0.0, (editBeat - clip->getStartBeat()).inBeats());
    const double pasteBaseBeat = quantizeBeat(rawRelBeat, false);

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Paste Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto& seq = clip->getSequence();
    clearSelection();

    double maxEndBeat = 0.0;
    for (const auto& item : toPaste) {
        const double startBeat = std::max(0.0, pasteBaseBeat + item.startBeat);
        const double lenBeats = std::max(kMinNoteLengthBeats, item.lengthBeats);
        if (auto* added = seq.addNote(std::clamp(item.pitch, 0, 127),
                                      te::BeatPosition::fromBeats(startBeat),
                                      te::BeatDuration::fromBeats(lenBeats),
                                      std::clamp(item.velocity, 1, kMaxMidiVelocity),
                                      0,
                                      &um)) {
            if (item.muted)
                added->setMute(true, &um);
            addToSelection(added->state);
            maxEndBeat = std::max(maxEndBeat, startBeat + lenBeats);
        }
    }

    invalidateNotePaintIndex();
    ensureClipCoversBeat(*clip, maxEndBeat);
    updateScrollBars();
    repaint();
    notifyNotesChanged();
}

void PianoRollComponent::repeatSelection()
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& seq = clip->getSequence();
    double minStartBeat = std::numeric_limits<double>::max();
    double maxEndBeat = 0.0;
    std::vector<LocalClipboardNote> originals;
    originals.reserve(selectedNoteStates.size());

    for (const auto& st : selectedNoteStates) {
        if (const auto* note = seq.getNoteFor(st)) {
            const double start = note->getStartBeat().inBeats();
            const double len = std::max(kMinNoteLengthBeats, note->getLengthBeats().inBeats());
            minStartBeat = std::min(minStartBeat, start);
            maxEndBeat = std::max(maxEndBeat, start + len);
            originals.push_back({ note->getNoteNumber(), start, len, note->getVelocity(), note->isMute() });
        }
    }

    if (originals.empty())
        return;

    const double repeatOffset = std::max(getGridBeats(), maxEndBeat - minStartBeat);

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Repeat Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    clearSelection();

    double newMaxEnd = maxEndBeat;
    for (const auto& item : originals) {
        const double nextStart = item.startBeat + repeatOffset;
        if (auto* added = seq.addNote(item.pitch,
                                      te::BeatPosition::fromBeats(nextStart),
                                      te::BeatDuration::fromBeats(item.lengthBeats),
                                      item.velocity,
                                      0,
                                      &um)) {
            if (item.muted)
                added->setMute(true, &um);
            addToSelection(added->state);
            newMaxEnd = std::max(newMaxEnd, nextStart + item.lengthBeats);
        }
    }

    invalidateNotePaintIndex();
    ensureClipCoversBeat(*clip, newMaxEnd);
    updateScrollBars();
    repaint();
    notifyNotesChanged();
}

void PianoRollComponent::deleteSelection()
{
    deleteSelectedNotes();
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
    um.beginNewTransaction("Delete Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto& seq = clip->getSequence();
    auto toDelete = selectedNoteStates;
    selectedNoteStates.clear();

    for (const auto& st : toDelete) {
        if (auto* note = seq.getNoteFor(st))
            seq.removeNote(*note, &um);
    }
    invalidateNotePaintIndex();

    updateScrollBars();
    repaint();
    notifyNotesChanged();
}

void PianoRollComponent::toggleMuteSelection()
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& seq = clip->getSequence();
    bool anyUnmuted = false;
    for (const auto& st : selectedNoteStates) {
        if (const auto* note = seq.getNoteFor(st)) {
            if (!note->isMute()) {
                anyUnmuted = true;
                break;
            }
        }
    }

    auto& um = edit->getUndoManager();
    um.beginNewTransaction(anyUnmuted ? "Mute Notes" : "Unmute Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    for (const auto& st : selectedNoteStates) {
        if (auto* note = seq.getNoteFor(st))
            note->setMute(anyUnmuted, &um);
    }

    repaint();
    notifyNotesChanged();
}

void PianoRollComponent::zoomHorizontal(float factor)
{
    if (factor <= 0.0f)
        return;

    const double centerBeat = scrollXBeats
                              + (static_cast<double>(gridBounds.getWidth()) * 0.5) / static_cast<double>(pixelsPerBeat);
    pixelsPerBeat = std::clamp(pixelsPerBeat * factor, minPixelsPerBeatPx(), maxPixelsPerBeatPx());
    const double halfVisibleBeats = (static_cast<double>(gridBounds.getWidth()) * 0.5) / static_cast<double>(pixelsPerBeat);
    scrollXBeats = std::max(0.0, centerBeat - halfVisibleBeats);
    updateScrollBars();
    repaint();
}

void PianoRollComponent::zoomVertical(float factor)
{
    if (factor <= 0.0f)
        return;

    const float halfViewH = static_cast<float>(gridBounds.getHeight()) * 0.5f;
    const float centerRow = (scrollYPx + halfViewH) / std::max(1.0f, rowHeight);
    rowHeight = std::clamp(rowHeight * factor, minRowHeightPx(), maxRowHeightPx());
    scrollYPx = std::max(0.0f, centerRow * rowHeight - halfViewH);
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

    auto& seq = clip->getSequence();
    std::vector<te::MidiNote*> notes;
    notes.reserve(selectedNoteStates.size());
    int minPitch = kMaxMidiNote;
    int maxPitch = kMinMidiNote;
    for (const auto& st : selectedNoteStates) {
        if (auto* note = seq.getNoteFor(st)) {
            notes.push_back(note);
            minPitch = std::min(minPitch, note->getNoteNumber());
            maxPitch = std::max(maxPitch, note->getNoteNumber());
        }
    }
    if (notes.empty())
        return;

    // Clamp the shared delta once so the selection keeps its intervals (U2-04).
    const int effectiveDelta = std::clamp(semitoneDelta,
                                          kMinMidiNote - minPitch,
                                          kMaxMidiNote - maxPitch);

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Transpose Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    int previewPitch = -1;
    for (auto* note : notes) {
        const int nextPitch = note->getNoteNumber() + effectiveDelta;
        note->setNoteNumber(nextPitch, &um);
        previewPitch = nextPitch;
    }
    invalidateNotePaintIndex();

    if (previewPitch >= 0) {
        sendPreviewNote(previewPitch, kDefaultNoteVelocity);
        sendPreviewNote(previewPitch, 0);
    }
    repaint();
    notifyNotesChanged();
}

void PianoRollComponent::nudgeSelectedNotes(double beatDelta)
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    pruneSelection();
    if (selectedNoteStates.empty())
        return;

    auto& seq = clip->getSequence();
    std::vector<te::MidiNote*> notes;
    notes.reserve(selectedNoteStates.size());
    double minStartBeat = std::numeric_limits<double>::max();
    for (const auto& st : selectedNoteStates) {
        if (auto* note = seq.getNoteFor(st)) {
            notes.push_back(note);
            minStartBeat = std::min(minStartBeat, note->getStartBeat().inBeats());
        }
    }
    if (notes.empty())
        return;

    // Clamp the shared delta once so notes keep their relative timing (U2-12).
    const double effectiveDelta = std::max(beatDelta, -minStartBeat);

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Nudge Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    double maxEndBeat = 0.0;
    for (auto* note : notes) {
        const double nextStart = note->getStartBeat().inBeats() + effectiveDelta;
        note->setStartAndLength(te::BeatPosition::fromBeats(nextStart), note->getLengthBeats(), &um);
        maxEndBeat = std::max(maxEndBeat, nextStart + note->getLengthBeats().inBeats());
    }
    invalidateNotePaintIndex();
    ensureClipCoversBeat(*clip, maxEndBeat);
    updateScrollBars();
    repaint();
    notifyNotesChanged();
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
    um.beginNewTransaction("Quantize Notes");

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    double maxEndBeat = 0.0;
    for (auto* note : targets) {
        const double snappedStart = quantizeBeat(note->getStartBeat().inBeats(), true);
        note->setStartAndLength(te::BeatPosition::fromBeats(snappedStart), note->getLengthBeats(), &um);
        maxEndBeat = std::max(maxEndBeat, snappedStart + note->getLengthBeats().inBeats());
    }
    invalidateNotePaintIndex();

    ensureClipCoversBeat(*clip, maxEndBeat);
    updateScrollBars();
    repaint();
    notifyNotesChanged();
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

    // A drawn note is added silently and committed on mouse-up, so Escape can remove it without an undo step.
    juce::UndoManager* undo = nullptr;
    if (!startResizeDrag) {
        undo = &edit->getUndoManager();
        undo->beginNewTransaction("Add Note");
    }

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    auto* added = clip->getSequence().addNote(pitch,
                                              te::BeatPosition::fromBeats(snappedStart),
                                              te::BeatDuration::fromBeats(defaultLen),
                                              kDefaultNoteVelocity,
                                              0,
                                              undo);
    if (added == nullptr)
        return;
    invalidateNotePaintIndex();

    if (!startResizeDrag)
        ensureClipCoversBeat(*clip, snappedStart + defaultLen);

    clearSelection();
    addToSelection(added->state);

    sendPreviewNote(pitch, kDefaultNoteVelocity);
    lastPreviewPitch = pitch;

    if (startResizeDrag) {
        dragMode = DragMode::resizeNotes;
        dragMutatedNotes = true;
        dragCreatesNote = true;
        dragStartPos = pos;
        lastDragPos = pos;
        dragAnchorBeat = snappedStart;
        dragAnchorPitch = pitch;
        dragSnapshots.clear();
        dragSnapshots.push_back({ added->state, snappedStart, defaultLen, pitch, kDefaultNoteVelocity, false });
    } else {
        sendPreviewNote(pitch, 0);
        lastPreviewPitch = -1;
    }

    updateScrollBars();
    repaint();
    if (!startResizeDrag)
        notifyNotesChanged();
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

    if (projectController != nullptr)
        projectController->movePlayhead(edit->tempoSequence.toTime(editBeat));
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

    // Silent while dragging; commitNoteGesture() makes the sweep one undo step on mouse-up.
    auto& seq = clip->getSequence();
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
                note->setVelocity(vel, nullptr);
                anyChanged = true;
            }
            activeVelocityReadout = vel;
        }
    }

    if (singlePoint && closestNote != nullptr) {
        const int vel = yToVelocity(currPos.y);
        if (closestNote->getVelocity() != vel) {
            closestNote->setVelocity(vel, nullptr);
            anyChanged = true;
        }
        activeVelocityReadout = vel;
    }

    if (anyChanged)
        dragMutatedNotes = true;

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

void PianoRollComponent::scrollToClipNotes()
{
    if (gridBounds.getHeight() <= 0 || rowHeight <= 0.0f)
        return;

    auto* clip = targetClip.get();
    if (clip == nullptr || !clip->hasValidSequence())
        return;

    int minPitch = kMaxMidiNote + 1;
    int maxPitch = -1;
    for (const auto* note : clip->getSequence().getNotes()) {
        if (note == nullptr)
            continue;
        const int pitch = std::clamp(note->getNoteNumber(), kMinMidiNote, kMaxMidiNote);
        minPitch = std::min(minPitch, pitch);
        maxPitch = std::max(maxPitch, pitch);
    }
    // An empty region opens where people write: around middle C, or at the drums of a kit.
    if (maxPitch < 0)
        minPitch = maxPitch = hasDrumNoteNames() ? 43 : 60;

    const float visibleH = static_cast<float>(gridBounds.getHeight());
    const float topRowY = static_cast<float>(kMaxMidiNote - maxPitch) * rowHeight;
    const float bottomRowY = static_cast<float>(kMaxMidiNote - minPitch + 1) * rowHeight;
    const float centreY = (topRowY + bottomRowY) * 0.5f;
    scrollYPx = std::max(0.0f, centreY - visibleH * 0.5f);
    updateScrollBars();
}

void PianoRollComponent::invalidateNotePaintIndex() noexcept
{
    notePaintIndexValid = false;
}

void PianoRollComponent::invalidateCcEventCache() noexcept
{
    ccEventCache.clip = nullptr;
    ccEventCache.controllerType = -1;
    ccEventCache.sourceCount = -1;
    ccEventCache.events.clear();
}

void PianoRollComponent::ensureNotePaintIndex()
{
    auto* clip = targetClip.get();
    if (notePaintIndexValid && notePaintIndex.clip == clip)
        return;

    notePaintIndex.clip = clip;
    notePaintIndex.notes.clear();
    notePaintIndex.starts.clear();
    notePaintIndex.prefixMaxEnd.clear();
    notePaintIndexValid = true;

    if (clip == nullptr || !clip->hasValidSequence())
        return;

    const auto& source = clip->getSequence().getNotes();
    notePaintIndex.notes.reserve(static_cast<std::size_t>(source.size()));
    for (auto* note : source)
        if (note != nullptr)
            notePaintIndex.notes.push_back(note);

    std::stable_sort(notePaintIndex.notes.begin(), notePaintIndex.notes.end(),
                     [](const te::MidiNote* a, const te::MidiNote* b) {
                         return a->getStartBeat() < b->getStartBeat();
                     });

    notePaintIndex.starts.reserve(notePaintIndex.notes.size());
    notePaintIndex.prefixMaxEnd.reserve(notePaintIndex.notes.size());
    double maxEnd = 0.0;
    for (const auto* note : notePaintIndex.notes) {
        notePaintIndex.starts.push_back(note->getStartBeat().inBeats());
        maxEnd = std::max(maxEnd, note->getEndBeat().inBeats());
        notePaintIndex.prefixMaxEnd.push_back(maxEnd);
    }
}

std::pair<std::size_t, std::size_t> PianoRollComponent::noteIndexRangeForOverlap(double fromBeat,
                                                                                  double toBeat) const
{
    const auto& starts = notePaintIndex.starts;
    const auto& prefixMaxEnd = notePaintIndex.prefixMaxEnd;
    if (starts.empty() || toBeat < fromBeat)
        return { 0, 0 };

    const auto first = std::lower_bound(prefixMaxEnd.begin(), prefixMaxEnd.end(), fromBeat);
    const auto last = std::upper_bound(starts.begin(), starts.end(), toBeat);
    const auto firstIndex = static_cast<std::size_t>(first - prefixMaxEnd.begin());
    const auto lastIndex = static_cast<std::size_t>(last - starts.begin());
    if (firstIndex >= lastIndex)
        return { 0, 0 };
    return { firstIndex, lastIndex };
}

std::pair<std::size_t, std::size_t> PianoRollComponent::noteIndexRangeForStarts(double fromBeat,
                                                                                 double toBeat) const
{
    const auto& starts = notePaintIndex.starts;
    if (starts.empty() || toBeat < fromBeat)
        return { 0, 0 };

    const auto first = std::lower_bound(starts.begin(), starts.end(), fromBeat);
    const auto last = std::upper_bound(starts.begin(), starts.end(), toBeat);
    return { static_cast<std::size_t>(first - starts.begin()),
             static_cast<std::size_t>(last - starts.begin()) };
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

    // Single unified 32px toolbar: optional [Mixer | Piano Roll] on left, title badge, compact controls on right
    const int ctrlH = px(norma::core::size::controlSm);
    const int gapTight = px(norma::core::space::s4);
    const int gapGroup = px(norma::core::space::s8);
    const int padX = px(norma::core::space::s8);
    const int dividerW = px(norma::core::border::width);
    auto tb = toolbarBounds.reduced(padX, (barH - ctrlH) / 2);

    dockTabDividerBounds = {};
    if (dockedTabBarVisible) {
        const int mixerTabW = px(norma::core::space::s48 + norma::core::space::s8);
        const int prTabW = px(norma::core::space::s48 + norma::core::space::s32);
        dockMixerTabBtn.setBounds(tb.removeFromLeft(mixerTabW));
        dockPianoRollTabBtn.setBounds(tb.removeFromLeft(prTabW));
        tb.removeFromLeft(gapGroup);
        dockTabDividerBounds = tb.removeFromLeft(dividerW).reduced(0, px(norma::core::space::s2));
        tb.removeFromLeft(gapGroup);
    }

    const bool compactToolbar = tb.getWidth() < px(norma::core::space::s48 * 17.0f);

    const int popOutW = laf.fittedWidth(popOutBtn);
    popOutBtn.setBounds(tb.removeFromRight(popOutW));
    tb.removeFromRight(gapGroup);

    const int velToggleW = px(norma::core::space::s48);
    velocityToggleBtn.setBounds(tb.removeFromRight(velToggleW));
    tb.removeFromRight(gapGroup);

    auto laneToggleW = [&]() { return px(norma::core::space::s48); };
    stepInputBtn.setBounds(tb.removeFromRight(laneToggleW()));
    tb.removeFromRight(gapTight);
    autoLaneBtn.setBounds(tb.removeFromRight(laneToggleW()));
    tb.removeFromRight(gapTight);
    ccLaneBtn.setBounds(tb.removeFromRight(laneToggleW()));
    tb.removeFromRight(gapGroup);

    const int scaleComboW = px(norma::core::space::s48 + norma::core::space::s32);
    scaleCombo.setBounds(tb.removeFromRight(scaleComboW));
    if (!compactToolbar) {
        tb.removeFromRight(gapTight);
        scaleLabelBounds = tb.removeFromRight(px(norma::core::space::s32 + norma::core::space::s4));
    } else {
        scaleLabelBounds = {};
    }
    tb.removeFromRight(gapGroup);

    const int swingReadoutW = px(norma::core::space::s32);
    const int swingLabelW = compactToolbar
                                ? 0
                                : gapTight + px(norma::core::space::s32 + norma::core::space::s8);
    const int quantizeTextW = static_cast<int>(std::ceil(
                                  juce::GlyphArrangement::getStringWidth(laf.makeFont(norma::core::text::label),
                                                                         "Quantize")))
                              + px(norma::core::space::s6) * 2;
    const int quantBtnW = std::max(compactToolbar ? px(norma::core::space::s48)
                                                  : px(norma::core::space::s48 + norma::core::space::s16),
                                   quantizeTextW);
    const int gridComboW = px(norma::core::space::s48 + norma::core::space::s32);
    const int gridLabelW = compactToolbar
                               ? 0
                               : gapTight + px(norma::core::space::s24 + norma::core::space::s4);
    const int swingSliderReserve = swingLabelW + gapGroup + quantBtnW + gapTight + gridComboW
                                   + gridLabelW + gapGroup;
    const int swingSliderAvailable = tb.getWidth() - swingReadoutW - gapTight - swingSliderReserve;
    const int swingSliderW = std::clamp(swingSliderAvailable,
                                        px(norma::core::space::s24),
                                        px(norma::core::space::s48 + norma::core::space::s12));

    swingReadoutBounds = tb.removeFromRight(swingReadoutW);
    tb.removeFromRight(gapTight);
    swingSlider.setBounds(tb.removeFromRight(swingSliderW));
    if (!compactToolbar) {
        tb.removeFromRight(gapTight);
        swingLabelBounds = tb.removeFromRight(px(norma::core::space::s32 + norma::core::space::s8));
    } else {
        swingLabelBounds = {};
    }
    tb.removeFromRight(gapGroup);

    quantizeBtn.setBounds(tb.removeFromRight(quantBtnW));
    tb.removeFromRight(gapTight);
    gridCombo.setBounds(tb.removeFromRight(gridComboW));
    if (!compactToolbar) {
        tb.removeFromRight(gapTight);
        gridLabelBounds = tb.removeFromRight(px(norma::core::space::s24 + norma::core::space::s4));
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

    // Optional bottom lanes, from the bottom up: automation, CC, velocity.
    if (showAutomationLane) {
        auto automationRow = area.removeFromBottom(px(automationLaneHeightPx()));
        automationGutterBounds = automationRow.removeFromLeft(gutterW);
        automationRow.removeFromRight(sbW);
        automationLaneBounds = automationRow;
    } else {
        automationGutterBounds = {};
        automationLaneBounds = {};
    }

    if (showCcLane) {
        auto ccRow = area.removeFromBottom(px(ccLaneHeightPx()));
        ccGutterBounds = ccRow.removeFromLeft(gutterW);
        ccRow.removeFromRight(sbW);
        ccLaneBounds = ccRow;
    } else {
        ccGutterBounds = {};
        ccLaneBounds = {};
    }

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
        if (pendingClipScroll && targetClip.get() != nullptr) {
            pendingClipScroll = false;
            scrollToClipNotes();
        } else {
            centerVerticalScrollOnMiddleC();
        }
    } else {
        updateScrollBars();
        if (pendingClipScroll && gridBounds.getHeight() > 0) {
            pendingClipScroll = false;
            scrollToClipNotes();
        }
    }
}

//==============================================================================
void PianoRollComponent::paint(juce::Graphics& g)
{
    auto& perf = perf_ui::pianoRollCounters();
    if (perf.enabled)
        ++perf.paintCalls;
    lastPaintNoteTouchCount = 0;

    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_base));

    // A playback tick repaints one narrow strip; sections outside it are skipped, so the
    // per-tick work stays proportional to the strip (plan 22 item E-03).
    const auto clipBounds = g.getClipBounds();

    if (clipBounds.intersects(toolbarBounds))
        paintToolbar(g, toolbarBounds);
    if (clipBounds.intersects(rulerBounds))
        paintRuler(g, rulerBounds);
    if (clipBounds.intersects(keyGutterBounds))
        paintPianoKeys(g, keyGutterBounds);
    if (clipBounds.intersects(gridBounds))
        paintNoteGrid(g, gridBounds);

    if (targetClip.get() == nullptr && !gridBounds.isEmpty() && clipBounds.intersects(gridBounds)) {
        auto empty = gridBounds.reduced(px(norma::core::space::s32)).withSizeKeepingCentre(
            std::min(gridBounds.getWidth() - px(norma::core::space::s32 * 2.0f),
                     px(norma::core::space::s48 * 6.0f)),
            px(norma::core::space::s48 + norma::core::space::s16));
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        g.setFont(laf.makeFont(norma::core::text::heading));
        g.drawFittedText("No region selected",
                         empty.removeFromTop(px(norma::core::font::lineHeight::lg)),
                         juce::Justification::centred, 1);
        empty.removeFromTop(px(norma::core::space::s4));
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(showsPatternTrack() ? "This track has a pattern. Double-click it to change its steps."
                                             : "Select a MIDI region to see its notes.",
                         empty.removeFromTop(px(norma::core::font::lineHeight::md * 2)),
                         juce::Justification::centredTop, 2);
    }

    if (showVelocityLane && !velocityLaneBounds.isEmpty() && clipBounds.intersects(velocityLaneBounds))
        paintVelocityLane(g, velocityLaneBounds);

    if (showCcLane && !ccLaneBounds.isEmpty() && clipBounds.intersects(ccLaneBounds))
        paintCcLane(g, ccLaneBounds);

    if (showAutomationLane && !automationLaneBounds.isEmpty()
        && clipBounds.intersects(automationLaneBounds))
        paintAutomationLane(g, automationLaneBounds);

    auto paintLaneGutter = [&](juce::Rectangle<int> gutter, const juce::String& label) {
        if (gutter.isEmpty() || ! clipBounds.intersects(gutter))
            return;

        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        g.fillRect(gutter);
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(label, gutter.reduced(px(norma::core::space::s4), 0),
                         juce::Justification::centredRight, 1);
        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.fillRect(gutter.getRight() - px(norma::core::border::width), gutter.getY(),
                   px(norma::core::border::width), gutter.getHeight());
    };

    paintLaneGutter(ccGutterBounds, ccLaneLabel(ccLaneType));
    paintLaneGutter(automationGutterBounds,
                    automationParameterLabelFor(targetTrack.get()));

    // Corner gutter above piano keys
    if (!rulerCornerBounds.isEmpty() && clipBounds.intersects(rulerCornerBounds)) {
        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        g.fillRect(rulerCornerBounds);
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        juce::String cornerLabel = hasDrumNoteNames() ? "Drums" : "Keys";
        if (hoveredKeyNote >= kMinMidiNote && hoveredKeyNote <= kMaxMidiNote) {
            const auto drumName = getDrumNameForNote(hoveredKeyNote);
            cornerLabel = drumName.isNotEmpty()
                              ? shortDrumName(drumName)
                              : note_names::forMidiNote(hoveredKeyNote);
        }
        g.drawFittedText(cornerLabel, rulerCornerBounds.reduced(px(norma::core::space::s2), 0),
                         juce::Justification::centred, 1);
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
    if (!horizontalScrollBar.getBounds().isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        auto bottomLeft = juce::Rectangle<int>(0,
                                               horizontalScrollBar.getY(),
                                               keyGutterBounds.getWidth(),
                                               horizontalScrollBar.getHeight());
        auto bottomRight = juce::Rectangle<int>(horizontalScrollBar.getRight(),
                                                horizontalScrollBar.getY(),
                                                verticalScrollBar.getWidth(),
                                                horizontalScrollBar.getHeight());
        if (clipBounds.intersects(bottomLeft))
            g.fillRect(bottomLeft);
        if (clipBounds.intersects(bottomRight))
            g.fillRect(bottomRight);
    }

    // Crisp unified playhead across ruler, note grid, and velocity lane
    auto playheadArea = rulerBounds.getUnion(gridBounds);
    if (showVelocityLane && !velocityLaneBounds.isEmpty())
        playheadArea = playheadArea.getUnion(velocityLaneBounds);
    if (showCcLane && !ccLaneBounds.isEmpty())
        playheadArea = playheadArea.getUnion(ccLaneBounds);
    if (showAutomationLane && !automationLaneBounds.isEmpty())
        playheadArea = playheadArea.getUnion(automationLaneBounds);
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

    if (!dockTabDividerBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.fillRect(dockTabDividerBounds);
    }

    // Track/clip badge on left
    if (!titleBadgeBounds.isEmpty()) {
        auto badge = titleBadgeBounds;
        const float pipSize = norma::core::space::s8;
        const auto pipRect = juce::Rectangle<float>(static_cast<float>(badge.getX()),
                                                    static_cast<float>(badge.getCentreY()) - pipSize * 0.5f,
                                                    pipSize,
                                                    pipSize);
        g.setColour(NormaLookAndFeel::colour(daw.track_midi));
        g.fillRoundedRectangle(pipRect, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.6f));
        g.drawRoundedRectangle(pipRect, norma::core::radius::xs, norma::core::border::width);

        badge.removeFromLeft(px(pipSize + norma::core::space::s6));

        juce::String labelText = "No track";
        const auto sep = juce::String::fromUTF8(" \xc2\xb7 ");
        if (auto* clip = targetClip.get()) {
            const auto trackName = (clip->getAudioTrack() != nullptr) ? clip->getAudioTrack()->getName() : juce::String("MIDI");
            labelText = trackName + sep + clip->getName();
        } else if (auto* track = targetTrack.get()) {
            labelText = track->getName() + sep + "empty, draw to begin";
        }

        const auto font = laf.makeFont(norma::core::text::strong);
        g.setFont(font);
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        const auto fitted = middleTruncate(labelText, font, static_cast<float>(badge.getWidth()));
        g.drawText(fitted, badge, juce::Justification::centredLeft, false);
    }

    // Toolbar control labels
    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
    if (!gridLabelBounds.isEmpty())
        g.drawText("Grid", gridLabelBounds, juce::Justification::centredRight, false);
    if (!swingLabelBounds.isEmpty())
        g.drawText("Swing", swingLabelBounds, juce::Justification::centredRight, false);
    if (!scaleLabelBounds.isEmpty())
        g.drawText("Scale", scaleLabelBounds, juce::Justification::centredRight, false);

    if (!swingReadoutBounds.isEmpty()) {
        g.setFont(laf.makeFont(norma::core::text::label, true));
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

    const auto rulerClip = g.getClipBounds().getIntersection(area);
    if (! rulerClip.isEmpty()) {
        const double invPpb = 1.0 / std::max(1.0, static_cast<double>(pixelsPerBeat));
        const double leftPx = std::max(0.0, static_cast<double>(rulerClip.getX() - area.getX())
                                                - norma::core::space::s32 - norma::core::space::s4);
        const double rightPx = static_cast<double>(rulerClip.getRight() - area.getX());
        const double startBeat = std::max(0.0, std::floor(scrollXBeats + leftPx * invPpb));
        const double endBeat = std::max(startBeat, scrollXBeats + rightPx * invPpb + 1.0);

        g.setFont(laf.makeFont(norma::core::text::label, true));

        const double clipStartBeatOffset = (targetClip.get() != nullptr) ? targetClip.get()->getStartBeat().inBeats() : 0.0;
        std::vector<tempoGrid::BarInfo> bars;
        if (edit != nullptr) {
            bars = tempoGrid::buildBars(edit->tempoSequence,
                                        clipStartBeatOffset + startBeat,
                                        clipStartBeatOffset + endBeat + 1.0,
                                        4096);
        }

        // Bar lines and labels come from the absolute tempo map, so off-bar clip starts
        // and meter changes line up with the arrangement (U2-11).
        for (const auto& bar : bars) {
            const double localBarBeat = bar.startBeat - clipStartBeatOffset;
            if (localBarBeat < -1.0e-4 || localBarBeat > endBeat + 1.0e-4)
                continue;
            const float x = beatToX(localBarBeat);
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.55f));
            g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));

            g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
            g.drawText(juce::String(bar.barNumber),
                       juce::Rectangle<int>(px(x + norma::core::space::s4),
                                            area.getY(),
                                            px(norma::core::space::s32),
                                            area.getHeight()),
                       juce::Justification::centredLeft,
                       false);
        }

        // Beat ticks on non-bar beats using an advancing index over sorted bars.
        std::size_t barIdx = 0;
        for (double b = startBeat; b <= endBeat; b += 1.0) {
            const double absBeat = clipStartBeatOffset + b;
            while (barIdx < bars.size() && bars[barIdx].startBeat < absBeat - 1.0e-4)
                ++barIdx;
            if (barIdx < bars.size() && std::abs(bars[barIdx].startBeat - absBeat) < 1.0e-4)
                continue;
            const float x = beatToX(b);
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

    // Ivory white-key base across entire gutter
    g.setColour(NormaLookAndFeel::colour(daw.piano_whiteKey));
    g.fillRect(area);

    const auto metaFont = laf.makeFont(norma::core::text::label, true);
    const auto labelFont = laf.makeFont(norma::core::text::label);
    const bool drumMode = hasDrumNoteNames();
    const float blackKeyW = static_cast<float>(area.getWidth()) * 0.62f;

    for (int note = kMinMidiNote; note <= kMaxMidiNote; ++note) {
        const float y = pitchToY(note);
        if (y + rowHeight < static_cast<float>(area.getY()) || y > static_cast<float>(area.getBottom()))
            continue;

        const bool black = isBlackKey(note);
        const bool isPressed = (note == pressedKeyNote);
        const bool isHovered = (note == hoveredKeyNote);
        const bool inScale = isNoteInActiveScale(note);
        const juce::String drumName = drumMode ? getDrumNameForNote(note) : juce::String();
        const auto rowRect = juce::Rectangle<float>(static_cast<float>(area.getX()),
                                                    y,
                                                    static_cast<float>(area.getWidth()),
                                                    rowHeight);

        if (drumMode && drumName.isNotEmpty()) {
            // Drum kit named key row: full-width high-contrast lane with drum piece label
            const auto fillCol = isPressed
                                     ? NormaLookAndFeel::colour(theme.accent_fill)
                                     : NormaLookAndFeel::colour(black ? daw.piano_blackKey : daw.piano_whiteKey);
            g.setColour(fillCol);
            g.fillRect(rowRect);
            if (isHovered && !isPressed) {
                g.setColour(NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.24f));
                g.fillRect(rowRect);
            }
            g.setFont(labelFont);
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_onFill
                                                           : (black ? daw.piano_blackKeyText : daw.piano_whiteKeyText)));
            g.drawFittedText(shortDrumName(drumName),
                             rowRect.reduced(norma::core::space::s4, 0.0f).toNearestInt(),
                             juce::Justification::centredLeft,
                             1);
        } else if (black) {
            // Ivory white-key backdrop on right 38%, Logic dark overhanging black key cap on left 62%
            g.setColour(NormaLookAndFeel::colour(daw.piano_whiteKey));
            g.fillRect(rowRect);

            const auto blackRect = rowRect.withWidth(blackKeyW).reduced(0.0f, norma::core::border::width);
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_fill : daw.piano_blackKey));
            g.fillRect(blackRect);

            // Subtle right & bottom bevel edge on black key cap
            if (isHovered && !isPressed) {
                g.setColour(NormaLookAndFeel::colour(theme.line_ring).withAlpha(0.35f));
                g.fillRect(blackRect);
            }
            g.setColour(NormaLookAndFeel::colour((isPressed || isHovered) ? theme.line_ring : theme.line_edge)
                            .withAlpha((isPressed || isHovered) ? 0.90f : 0.45f));
            g.drawRect(blackRect, norma::core::border::width);
        } else {
            // Classic ivory white key
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_fill : daw.piano_whiteKey));
            g.fillRect(rowRect);
            if (isHovered && !isPressed) {
                g.setColour(NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.22f));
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
            g.fillRect(pipRect);
        }

        // Row separator (stronger below C and F keys to mark octave / half-octave boundaries)
        const int pitchClass = note % kSemitonesPerOctave;
        const bool isC = (pitchClass == 0);
        const bool isF = (pitchClass == 5);
        g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(isC ? 0.55f : (isF ? 0.35f : 0.22f)));
        g.fillRect(rowRect.getX(), rowRect.getBottom() - norma::core::border::width, rowRect.getWidth(), norma::core::border::width);

        // Octave labels on C keys (Logic C3 = 60 convention, matching note pills, unless drum piece occupies this key)
        if (isC && drumName.isEmpty() && rowHeight >= norma::core::space::s8) {
            const juce::String cLabel = noteNameForPitch(note);
            g.setFont(metaFont);
            g.setColour(NormaLookAndFeel::colour(isPressed ? theme.accent_onFill : daw.piano_whiteKeyText));
            g.drawText(cLabel,
                       rowRect.reduced(norma::core::space::s4, 0.0f).toNearestInt(),
                       juce::Justification::centredRight,
                       false);
        }
    }

    // Right border dividing piano keys from note grid
    g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.45f));
    g.fillRect(area.getRight() - px(norma::core::border::width), area.getY(), px(norma::core::border::width), area.getHeight());
}

void PianoRollComponent::paintNoteGrid(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    const auto& theme = laf.theme();
    const auto& daw = laf.daw();
    const bool drumMode = hasDrumNoteNames();

    // Only the part of the grid the repaint covers; a playhead strip is a few pixels wide
    // while a full repaint covers the whole grid, so every pixel is unchanged (item E-03).
    const auto drawArea = area.getIntersection(g.getClipBounds());
    if (drawArea.isEmpty())
        return;

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area);

    g.setColour(NormaLookAndFeel::colour(theme.surface_base));
    g.fillRect(drawArea);

    // Horizontal pitch lanes (deep black-key row shading + optional scale highlight tint)
    for (int note = kMinMidiNote; note <= kMaxMidiNote; ++note) {
        const float y = pitchToY(note);
        if (y + rowHeight < static_cast<float>(area.getY()) || y > static_cast<float>(area.getBottom()))
            continue;

        const auto laneRect = juce::Rectangle<float>(static_cast<float>(area.getX()),
                                                     y,
                                                     static_cast<float>(area.getWidth()),
                                                     rowHeight);
        if (isBlackKey(note)) {
            g.setColour(NormaLookAndFeel::colour(theme.surface_sunken).withAlpha(0.88f));
            g.fillRect(laneRect);
        }

        if (isNoteInActiveScale(note)) {
            g.setColour(NormaLookAndFeel::colour(daw.track_midi).withAlpha(0.10f));
            g.fillRect(laneRect);
        }

        // Clean Norma pitch row dividers: line_divider as-is, slightly stronger C/F octave seam
        const int pitchClass = note % kSemitonesPerOctave;
        if (pitchClass == 0)
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.30f));
        else if (pitchClass == 5)
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.16f));
        else
            g.setColour(NormaLookAndFeel::colour(theme.line_divider));

        g.fillRect(laneRect.getX(), laneRect.getBottom() - norma::core::border::width, laneRect.getWidth(), norma::core::border::width);
    }

    // Shade area beyond current clip end so clip boundary is unmistakably clear
    if (auto* clip = targetClip.get()) {
        const float clipEndX = beatToX(clip->getLengthInBeats().inBeats());
        if (clipEndX < static_cast<float>(area.getRight())) {
            const float shadeStart = std::max(static_cast<float>(area.getX()), clipEndX);
            g.setColour(NormaLookAndFeel::colour(theme.surface_sunken).withAlpha(0.55f));
            g.fillRect(shadeStart,
                       static_cast<float>(area.getY()),
                       static_cast<float>(area.getRight()) - shadeStart,
                       static_cast<float>(area.getHeight()));
            g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.45f));
            g.fillRect(clipEndX, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
        }
    }

    // Vertical time gridlines -- strict Norma hierarchy (NEVER overwrite line_divider alpha!)
    const double gridStep = getGridBeats();
    const double visibleStartBeat = std::max(0.0, xToBeat(static_cast<float>(drawArea.getX())));
    const double visibleEndBeat = xToBeat(static_cast<float>(drawArea.getRight())) + gridStep;

    // 1. Whisper-soft subdivision lines (line_divider as-is) when readable (>= s6 px)
    if (gridStep * static_cast<double>(pixelsPerBeat) >= static_cast<double>(norma::core::space::s6)) {
        const long long firstStep = std::max<long long>(0, static_cast<long long>(std::floor(visibleStartBeat / gridStep)));
        const long long lastStep = static_cast<long long>(std::ceil(visibleEndBeat / gridStep));
        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        for (long long stepIdx = firstStep; stepIdx <= lastStep; ++stepIdx) {
            const double b = static_cast<double>(stepIdx) * gridStep;
            const float x = beatToX(b);
            g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
        }
    }

    // 2. Beat lines (line_divider) and Bar lines (line_edge) from the absolute bar map
    const double clipStartBeatOffset = (targetClip.get() != nullptr) ? targetClip.get()->getStartBeat().inBeats() : 0.0;
    std::vector<tempoGrid::BarInfo> visibleBars;
    if (edit != nullptr) {
        visibleBars = tempoGrid::buildBars(edit->tempoSequence,
                                           clipStartBeatOffset + visibleStartBeat,
                                           clipStartBeatOffset + visibleEndBeat + 1.0,
                                           4096);
    }
    auto isBarStart = [&visibleBars, clipStartBeatOffset](double localBeat) {
        const double absBeat = clipStartBeatOffset + localBeat;
        for (const auto& bar : visibleBars)
            if (std::abs(bar.startBeat - absBeat) < 1.0e-4)
                return true;
        return false;
    };
    const double firstBeat = std::max(0.0, std::floor(visibleStartBeat));
    for (double b = firstBeat; b <= visibleEndBeat; b += 1.0) {
        if (isBarStart(b))
            continue;
        const float x = beatToX(b);
        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
    }
    for (const auto& bar : visibleBars) {
        const double localBarBeat = bar.startBeat - clipStartBeatOffset;
        if (localBarBeat < -1.0e-4 || localBarBeat > visibleEndBeat + 1.0e-4)
            continue;
        const float x = beatToX(localBarBeat);
        g.setColour(NormaLookAndFeel::colour(theme.line_edge));
        g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
    }

    // MIDI Notes with Logic velocity color spectrum (daw.velocity_*) + muted note styling
    bool hasAnyNotes = false;
    if (auto* clip = targetClip.get()) {
        if (clip->hasValidSequence()) {
            const auto& notes = clip->getSequence().getNotes();
            hasAnyNotes = !notes.isEmpty();
            const auto noteFont = laf.makeFont(norma::core::text::label);
            g.setFont(noteFont);

            ensureNotePaintIndex();
            const double visibleNotesEndBeat = xToBeat(static_cast<float>(drawArea.getRight()));
            const double widthSlopBeats = static_cast<double>(norma::core::space::s6 + norma::core::space::s2)
                                          / std::max(1.0, static_cast<double>(pixelsPerBeat));
            const auto noteRange = noteIndexRangeForOverlap(visibleStartBeat - widthSlopBeats,
                                                            visibleNotesEndBeat);
            for (std::size_t noteIndex = noteRange.first; noteIndex < noteRange.second; ++noteIndex) {
                const auto* note = notePaintIndex.notes[noteIndex];
                if (note == nullptr)
                    continue;
                ++lastPaintNoteTouchCount;
                const int pitch = note->getNoteNumber();
                const auto rect = getNoteRect(*note);
                if (!rect.intersects(drawArea.toFloat()))
                    continue;

                const bool selected = isNoteSelected(note->state);
                const bool muted = note->isMute();
                const float velNorm = std::clamp(static_cast<float>(note->getVelocity()) / static_cast<float>(kMaxMidiVelocity), 0.08f, 1.0f);

                if (muted) {
                    // Muted note: desaturated surface_raised fill + dashed/hollow border
                    g.setColour(NormaLookAndFeel::colour(theme.surface_raised));
                    g.fillRoundedRectangle(rect, norma::core::radius::xs);

                    juce::Path outlinePath;
                    outlinePath.addRoundedRectangle(rect.reduced(norma::core::border::width * 0.5f), norma::core::radius::xs);
                    juce::Path dashedPath;
                    const float dashes[2] = { norma::core::space::s4, norma::core::space::s2 };
                    juce::PathStrokeType(selected ? norma::core::focus::width : norma::core::border::width)
                        .createDashedStroke(dashedPath, outlinePath, dashes, 2);
                    g.setColour(NormaLookAndFeel::colour(selected ? theme.line_ring : theme.text_tertiary));
                    g.fillPath(dashedPath);
                } else {
                    const auto velCol = velocityToColour(note->getVelocity(), daw);
                    g.setColour(velCol);
                    g.fillRoundedRectangle(rect, norma::core::radius::xs);

                    // Subtle top inner highlight on selected notes
                    if (selected && rect.getHeight() >= norma::core::space::s8) {
                        g.setColour(NormaLookAndFeel::colour(theme.text_primary).withAlpha(0.24f));
                        g.fillRect(rect.getX() + norma::core::space::s2,
                                   rect.getY() + norma::core::border::width,
                                   std::max(0.0f, rect.getWidth() - norma::core::space::s4),
                                   norma::core::border::width);
                    }

                    // Non-color redundancy inner velocity bar along bottom edge (NRM-COL-002)
                    const float velBarH = norma::core::space::s2;
                    const auto velBar = juce::Rectangle<float>(
                        rect.getX() + norma::core::space::s2,
                        rect.getBottom() - velBarH - norma::core::border::width,
                        std::max(norma::core::space::s2, (rect.getWidth() - norma::core::space::s4) * velNorm),
                        velBarH);
                    g.setColour(NormaLookAndFeel::colour(daw.velocity_onFill).withAlpha(0.45f));
                    g.fillRect(velBar);

                    // Crisp edge contrast; selected notes gain 2px focus::width line_ring border
                    g.setColour(NormaLookAndFeel::colour(selected ? theme.line_ring : daw.velocity_onFill));
                    g.drawRoundedRectangle(rect.reduced(selected ? norma::core::border::width * 0.5f : 0.0f),
                                           norma::core::radius::xs,
                                           selected ? norma::core::focus::width : norma::core::border::width);
                }

                // High-contrast pitch / drum label positioned cleanly above the bottom velocity bar
                if (rect.getWidth() >= noteLabelMinWidthPx() && rect.getHeight() >= norma::core::space::s12) {
                    juce::String name;
                    if (drumMode)
                        name = shortDrumName(getDrumNameForNote(pitch));
                    if (name.isEmpty())
                        name = note_names::forMidiNote(pitch);
                    if (muted)
                        name = "[M] " + name;

                    const auto labelRect = rect.withTrimmedBottom(norma::core::space::s2)
                                               .reduced(norma::core::space::s4, 0.0f)
                                               .toNearestInt();
                    g.setColour(NormaLookAndFeel::colour(muted ? theme.text_disabled : daw.velocity_onFill));
                    g.drawFittedText(name, labelRect, juce::Justification::centredLeft, 1);
                }
            }
        }
    }

    // Restrained empty-state cue when the region exists but has no notes yet.
    if (targetClip.get() != nullptr && !hasAnyNotes) {
        g.setFont(laf.makeFont(norma::core::text::label));
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        const auto hintRect = area.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
        g.drawText("Double-click to add notes",
                   hintRect,
                   juce::Justification::bottomRight,
                   false);
    }

    // Step-input cursor indicator inside the grid (WF-M06)
    if (stepInputEnabled && targetClip.get() != nullptr) {
        const double cursorBeat = stepInputCursorValid ? stepInputBeat : 0.0;
        const float cursorX = beatToX(cursorBeat);
        if (cursorX >= static_cast<float>(area.getX()) && cursorX <= static_cast<float>(area.getRight())) {
            g.setColour(NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.75f));
            g.fillRect(cursorX - norma::core::focus::width * 0.5f,
                       static_cast<float>(area.getY()),
                       norma::core::focus::width,
                       static_cast<float>(area.getHeight()));
        }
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

    const float padV = norma::core::space::s6;
    const float topY = static_cast<float>(area.getY()) + padV;
    const float botY = static_cast<float>(area.getBottom()) - padV;
    const float spanY = std::max(1.0f, botY - topY);
    const float midY = botY - spanY * (static_cast<float>(kMidMidiVelocity) / static_cast<float>(kMaxMidiVelocity));

    // Left gutter for Velocity Lane: clean left "Vel"/value label + right scale anchored strictly to topY/midY/botY
    if (!velocityGutterBounds.isEmpty() && g.getClipBounds().intersects(velocityGutterBounds)) {
        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        g.fillRect(velocityGutterBounds);

        const int padX = px(norma::core::space::s4);
        const int lineH = px(norma::core::font::lineHeight::xs);
        const int gutterTop = velocityGutterBounds.getY() + px(norma::core::border::width);
        const int gutterBot = velocityGutterBounds.getBottom();

        auto gutterInner = velocityGutterBounds.reduced(padX, 0);
        const int scaleColW = px(norma::core::space::s24);
        const auto scaleCol = gutterInner.removeFromRight(scaleColW);
        const auto titleCol = gutterInner;

        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.setColour(NormaLookAndFeel::colour(activeVelocityReadout >= 0 ? theme.accent_text : theme.text_secondary));
        const auto headerLabel = (activeVelocityReadout >= 0)
                                     ? juce::String(activeVelocityReadout)
                                     : juce::String("Vel");
        g.drawText(headerLabel, titleCol, juce::Justification::centredLeft, false);

        auto anchoredRow = [&](float anchorY) {
            const int y = std::clamp(px(anchorY - static_cast<float>(lineH) * 0.5f),
                                     gutterTop,
                                     std::max(gutterTop, gutterBot - lineH));
            return juce::Rectangle<int>(scaleCol.getX(), y, scaleCol.getWidth(), lineH);
        };

        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.drawText("127", anchoredRow(topY), juce::Justification::centredRight, false);
        g.drawText("64", anchoredRow(midY), juce::Justification::centredRight, false);
        g.drawText("0", anchoredRow(botY), juce::Justification::centredRight, false);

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

    // Midpoint (64) reference hairline (line_divider as-is)
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(static_cast<float>(area.getX()), midY, static_cast<float>(area.getWidth()), norma::core::border::width);

    const auto drawArea = area.getIntersection(g.getClipBounds());

    // Subtle bar lines synchronized with note grid
    if (edit != nullptr && !drawArea.isEmpty()) {
        const double clipStartBeatOffset = (targetClip.get() != nullptr) ? targetClip.get()->getStartBeat().inBeats() : 0.0;
        const double visibleStartBeat = std::max(0.0, xToBeat(static_cast<float>(drawArea.getX())));
        const double visibleEndBeat = xToBeat(static_cast<float>(drawArea.getRight()));
        const auto bars = tempoGrid::buildBars(edit->tempoSequence,
                                               clipStartBeatOffset + visibleStartBeat,
                                               clipStartBeatOffset + visibleEndBeat + 1.0,
                                               4096);
        g.setColour(NormaLookAndFeel::colour(theme.line_edge).withAlpha(0.24f));
        for (const auto& bar : bars) {
            const double localBarBeat = bar.startBeat - clipStartBeatOffset;
            if (localBarBeat < -1.0e-4 || localBarBeat > visibleEndBeat + 1.0e-4)
                continue;
            const float x = beatToX(localBarBeat);
            g.fillRect(x, static_cast<float>(area.getY()), norma::core::border::width, static_cast<float>(area.getHeight()));
        }
    }

    // Velocity lollipop stems matching Logic velocity spectrum (daw.velocity_*)
    if (auto* clip = targetClip.get()) {
        if (clip->hasValidSequence() && !drawArea.isEmpty()) {
            const float stemW = norma::core::space::s2;
            const float headD = norma::core::space::s6;
            const float headR = headD * 0.5f;

            ensureNotePaintIndex();
            const double headBeats = static_cast<double>(headD) / std::max(1.0, static_cast<double>(pixelsPerBeat));
            const double visibleStartNotes = xToBeat(static_cast<float>(drawArea.getX())) - headBeats;
            const double visibleEndNotes = xToBeat(static_cast<float>(drawArea.getRight())) + headBeats;
            const auto noteRange = noteIndexRangeForStarts(visibleStartNotes, visibleEndNotes);
            for (std::size_t noteIndex = noteRange.first; noteIndex < noteRange.second; ++noteIndex) {
                const auto* note = notePaintIndex.notes[noteIndex];
                if (note == nullptr)
                    continue;
                ++lastPaintNoteTouchCount;
                const float x = beatToX(notePaintIndex.starts[noteIndex]) + stemW;
                if (x < static_cast<float>(drawArea.getX()) - headD
                    || x > static_cast<float>(drawArea.getRight()) + headD)
                    continue;

                const bool selected = isNoteSelected(note->state);
                const bool muted = note->isMute();
                const float velNorm = std::clamp(static_cast<float>(note->getVelocity()) / static_cast<float>(kMaxMidiVelocity), 0.0f, 1.0f);
                const float headY = botY - velNorm * spanY;

                const auto stemCol = muted
                                         ? NormaLookAndFeel::colour(theme.text_disabled)
                                         : velocityToColour(note->getVelocity(), daw);
                g.setColour(stemCol);
                g.fillRect(x - stemW * 0.5f, headY, stemW, std::max(norma::core::border::width, botY - headY));

                if (muted) {
                    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
                    g.fillEllipse(x - headR, headY - headR, headD, headD);
                    g.setColour(NormaLookAndFeel::colour(selected ? theme.line_ring : theme.text_disabled));
                    g.drawEllipse(x - headR, headY - headR, headD, headD, norma::core::border::width);
                } else {
                    g.fillEllipse(x - headR, headY - headR, headD, headD);
                    if (selected) {
                        g.setColour(NormaLookAndFeel::colour(theme.line_ring));
                        g.drawEllipse(x - headR - norma::core::border::width,
                                      headY - headR - norma::core::border::width,
                                      headD + norma::core::space::s2,
                                      headD + norma::core::space::s2,
                                      norma::core::border::width);
                    }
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
    lastRequestedPlayheadX = x;
    hasRequestedPlayheadX = true;

    if (x < static_cast<float>(clipArea.getX()) || x > static_cast<float>(clipArea.getRight()))
        return;

    juce::Graphics::ScopedSaveState state(g);
    // One pixel of clip margin above the cap, so its antialiased top edge is never exactly on
    // the clip boundary and a strip repaint matches a full paint (plan 22 item E-03).
    g.reduceClipRegion(clipArea.expanded(0, 1).getIntersection(getLocalBounds()));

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
    dragMutatedNotes = false;
    dragDuplicatedNotes = false;
    dragCreatesNote = false;
    gestureMovedPastThreshold = false;

    // 1. Beat Ruler -> scrub playhead
    if (rulerBounds.toFloat().contains(pos)) {
        dragMode = DragMode::rulerScrub;
        scrubPlayheadAt(pos.x, !event.mods.isShiftDown());
        return;
    }

    // 2. Piano Key Gutter: step input note or preview key
    if (keyGutterBounds.toFloat().contains(pos)) {
        const int note = yToPitch(pos.y);
        if (stepInputEnabled && !event.mods.isPopupMenu()) {
            stepInputNoteAt(note, stepInputCursorValid ? stepInputBeat : 0.0);
            return;
        }
        dragMode = DragMode::pianoKeyPreview;
        pressedKeyNote = note;
        sendPreviewNote(note, kDefaultNoteVelocity);
        repaint(keyGutterBounds);
        return;
    }

    // 3. Velocity Lane -> live velocity edit
    if (showVelocityLane && velocityLaneBounds.toFloat().contains(pos) && !event.mods.isPopupMenu()) {
        auto* clip = targetClip.get();
        if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
            return;

        dragMode = DragMode::velocityEdit;

        dragSnapshots.clear();
        for (const auto* n : clip->getSequence().getNotes()) {
            if (n != nullptr)
                dragSnapshots.push_back({ n->state,
                                          n->getStartBeat().inBeats(),
                                          n->getLengthBeats().inBeats(),
                                          n->getNoteNumber(),
                                          n->getVelocity(),
                                          n->isMute() });
        }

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

    // 3b. CC Gutter: select CC controller type
    if (showCcLane && ccGutterBounds.toFloat().contains(pos)) {
        showCcTypeMenu(event.getScreenPosition());
        return;
    }

    // 3c. CC Lane: add, edit, or delete CC points
    if (showCcLane && ccLaneBounds.toFloat().contains(pos)) {
        if (event.mods.isPopupMenu()) {
            deleteNearestCcPointAt(pos);
        } else {
            dragMode = DragMode::ccLaneEdit;
            laneGestureStarted = false;
            handleCcLaneClickOrDrag(pos);
        }
        return;
    }

    // 3d. Automation Lane: add, edit, or delete automation points
    if (showAutomationLane && automationLaneBounds.toFloat().contains(pos)) {
        if (event.mods.isPopupMenu()) {
            deleteNearestAutomationPointAt(pos);
        } else {
            dragMode = DragMode::automationLaneEdit;
            laneGestureStarted = false;
            handleAutomationLaneClickOrDrag(pos);
        }
        return;
    }

    // 4. Main Note Grid
    if (!gridBounds.toFloat().contains(pos))
        return;

    bool hitRightEdge = false;
    auto* hitNote = hitTestNote(pos, hitRightEdge);

    if (event.mods.isPopupMenu()) {
        if (hitNote != nullptr && !isNoteSelected(hitNote->state)) {
            clearSelection();
            addToSelection(hitNote->state);
            repaint();
        }
        showNoteContextMenu(pos, hitNote != nullptr);
        return;
    }

    // Ctrl+Click on empty grid acts as Logic Pencil secondary tool to create note
    if (hitNote == nullptr && event.mods.isCommandDown()) {
        createNoteAt(pos, true);
        return;
    }

    if (hitNote == nullptr && stepInputEnabled) {
        stepInputNoteAt(yToPitch(pos.y), xToBeat(pos.x));
        return;
    }

    if (hitNote != nullptr) {
        // Shift-click toggles the note on mouse-up if the mouse did not move, so Shift-drag moves the selection.
        if (event.mods.isShiftDown()) {
            shiftClickPending = true;
            shiftClickNote = hitNote->state;
            shiftClickNoteWasSelected = isNoteSelected(hitNote->state);
            addToSelection(hitNote->state);
        } else if (!isNoteSelected(hitNote->state)) {
            clearSelection();
            addToSelection(hitNote->state);
        }

        pruneSelection();
        dragSnapshots.clear();

        auto* clip = targetClip.get();
        if (clip != nullptr && clip->hasValidSequence()) {
            auto& seq = clip->getSequence();

            // Alt+Drag on selected notes duplicates them in place (Logic Option+Drag workflow)
            if (!hitRightEdge && event.mods.isAltDown() && edit != nullptr) {
                auto& um = edit->getUndoManager();
                um.beginNewTransaction("Duplicate Notes");
                const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

                std::vector<NoteSnapshot> origSnaps;
                origSnaps.reserve(selectedNoteStates.size());
                for (const auto& st : selectedNoteStates) {
                    if (const auto* n = seq.getNoteFor(st)) {
                        origSnaps.push_back({
                            n->state,
                            n->getStartBeat().inBeats(),
                            n->getLengthBeats().inBeats(),
                            n->getNoteNumber(),
                            n->getVelocity(),
                            n->isMute()
                        });
                    }
                }

                gestureStartSelection = selectedNoteStates;
                clearSelection();
                for (const auto& snap : origSnaps) {
                    if (auto* dup = seq.addNote(snap.pitch,
                                                te::BeatPosition::fromBeats(snap.startBeat),
                                                te::BeatDuration::fromBeats(snap.lengthBeats),
                                                snap.velocity,
                                                0,
                                                &um)) {
                        if (snap.muted)
                            dup->setMute(true, &um);
                        addToSelection(dup->state);
                        dragSnapshots.push_back({
                            dup->state,
                            snap.startBeat,
                            snap.lengthBeats,
                            snap.pitch,
                            snap.velocity,
                            snap.muted
                        });
                    }
                }
                dragMutatedNotes = true;
                dragDuplicatedNotes = true;
                invalidateNotePaintIndex();
            } else {
                for (const auto& st : selectedNoteStates) {
                    if (const auto* n = seq.getNoteFor(st)) {
                        dragSnapshots.push_back({
                            n->state,
                            n->getStartBeat().inBeats(),
                            n->getLengthBeats().inBeats(),
                            n->getNoteNumber(),
                            n->getVelocity(),
                            n->isMute()
                        });
                    }
                }
            }
        }

        dragAnchorBeat = xToBeat(pos.x);
        dragAnchorPitch = yToPitch(pos.y);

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
    gestureStartSelection = selectedNoteStates;
    if (event.mods.isShiftDown()) {
        marqueeInitialSelection = selectedNoteStates;
    } else {
        marqueeInitialSelection.clear();
        clearSelection();
    }
    repaint();
}

juce::PopupMenu PianoRollComponent::buildContextMenuForTest(bool onNote) const
{
    // Note items act on the selection, so they are only enabled when the right-click was on a note.
    const bool noteItems = onNote && hasNoteSelection();

    juce::PopupMenu menu;
    menu.addItem(1, "Cut", noteItems);
    menu.addItem(2, "Copy", noteItems);
    menu.addItem(3, "Paste", canPaste());
    menu.addItem(4, "Delete", noteItems);
    menu.addSeparator();
    menu.addItem(5, "Select All", hasAnyNotes());
    menu.addSeparator();
    menu.addItem(6, "Quantize", hasAnyNotes());
    menu.addItem(7, "Mute", noteItems);
    return menu;
}

void PianoRollComponent::setContextMenuSuppressedForTest(bool suppressed) noexcept
{
    contextMenuSuppressedForTest = suppressed;
}

int PianoRollComponent::getContextMenuRequestCountForTest() const noexcept
{
    return contextMenuRequestsForTest;
}

bool PianoRollComponent::isNoteSelectedForTest(const te::MidiNote& note) const
{
    return isNoteSelected(note.state);
}

void PianoRollComponent::showNoteContextMenu(juce::Point<float> pos, bool onNote)
{
    ++contextMenuRequestsForTest;
    if (contextMenuSuppressedForTest)
        return;

    auto menu = buildContextMenuForTest(onNote);

    const auto screenPos = localPointToGlobal(pos.roundToInt());
    juce::Component::SafePointer<PianoRollComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(
                           juce::Rectangle<int>(screenPos.x, screenPos.y, 1, 1)),
                       [safeThis](int result) {
        if (safeThis == nullptr)
            return;

        switch (result) {
            case 1: safeThis->cutSelection(); break;
            case 2: safeThis->copySelection(); break;
            case 3: safeThis->pasteAtPlayhead(); break;
            case 4: safeThis->deleteSelectedNotes(); break;
            case 5: safeThis->selectAllNotes(); break;
            case 6: safeThis->quantizeSelection(); break;
            case 7: safeThis->toggleMuteSelection(); break;
            default: break;
        }
    });
}

void PianoRollComponent::restoreNoteGestureState()
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    auto& seq = clip->getSequence();
    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

    for (const auto& snap : dragSnapshots) {
        auto* note = seq.getNoteFor(snap.state);
        if (note == nullptr)
            continue;

        if (dragCreatesNote) {
            seq.removeNote(*note, nullptr);
            continue;
        }

        note->setStartAndLength(te::BeatPosition::fromBeats(snap.startBeat),
                                te::BeatDuration::fromBeats(snap.lengthBeats),
                                nullptr);
        note->setNoteNumber(snap.pitch, nullptr);
        note->setVelocity(snap.velocity, nullptr);
    }
    invalidateNotePaintIndex();
}

void PianoRollComponent::commitNoteGesture()
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence())
        return;

    struct FinalNote {
        juce::ValueTree state;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        int pitch = 60;
        int velocity = 100;
    };

    auto& seq = clip->getSequence();
    std::vector<FinalNote> finals;
    bool changed = dragCreatesNote;
    for (const auto& snap : dragSnapshots) {
        auto* note = seq.getNoteFor(snap.state);
        if (note == nullptr)
            continue;

        FinalNote result;
        result.state = snap.state;
        result.startBeat = note->getStartBeat().inBeats();
        result.lengthBeats = note->getLengthBeats().inBeats();
        result.pitch = note->getNoteNumber();
        result.velocity = note->getVelocity();
        changed = changed || result.startBeat != snap.startBeat || result.lengthBeats != snap.lengthBeats
                  || result.pitch != snap.pitch || result.velocity != snap.velocity;
        finals.push_back(result);
    }

    if (!changed)
        return;

    // Put the notes back to their mouse-down state silently, then apply the final state as one undo step.
    restoreNoteGestureState();

    const char* name = dragCreatesNote ? "Add Note"
                       : dragMode == DragMode::velocityEdit ? "Change Velocity"
                       : dragMode == DragMode::resizeNotes ? "Change Note Length"
                                                           : "Move Notes";
    auto& um = edit->getUndoManager();
    um.beginNewTransaction(name);
    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

    double maxEndBeat = 0.0;
    for (const auto& result : finals) {
        maxEndBeat = std::max(maxEndBeat, result.startBeat + result.lengthBeats);

        if (dragCreatesNote) {
            auto* added = seq.addNote(result.pitch,
                                      te::BeatPosition::fromBeats(result.startBeat),
                                      te::BeatDuration::fromBeats(result.lengthBeats),
                                      result.velocity,
                                      0,
                                      &um);
            clearSelection();
            if (added != nullptr)
                addToSelection(added->state);
            continue;
        }

        if (auto* note = seq.getNoteFor(result.state)) {
            note->setStartAndLength(te::BeatPosition::fromBeats(result.startBeat),
                                    te::BeatDuration::fromBeats(result.lengthBeats),
                                    &um);
            note->setNoteNumber(result.pitch, &um);
            note->setVelocity(result.velocity, &um);
        }
    }

    invalidateNotePaintIndex();
    ensureClipCoversBeat(*clip, maxEndBeat);
    updateScrollBars();
}

void PianoRollComponent::cancelNoteGesture()
{
    auto* clip = targetClip.get();
    const bool restoresNotes = dragMode == DragMode::moveNotes
                               || dragMode == DragMode::resizeNotes
                               || dragMode == DragMode::velocityEdit;

    if (restoresNotes && edit != nullptr && clip != nullptr && clip->hasValidSequence()) {
        if (dragDuplicatedNotes) {
            // Duplicates were added undoably at mouse-down, so removing them stays undoable.
            auto& seq = clip->getSequence();
            auto& um = edit->getUndoManager();
            const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
            for (const auto& snap : dragSnapshots) {
                if (auto* note = seq.getNoteFor(snap.state))
                    seq.removeNote(*note, &um);
            }
            invalidateNotePaintIndex();
        } else {
            // Silent, so the cancelled gesture leaves no undo step.
            restoreNoteGestureState();
        }
    }

    if (dragMode == DragMode::marquee || dragDuplicatedNotes)
        selectedNoteStates = gestureStartSelection;

    const bool mutated = dragMutatedNotes;

    if (lastPreviewPitch >= 0) {
        sendPreviewNote(lastPreviewPitch, 0);
        lastPreviewPitch = -1;
    }

    dragMode = DragMode::none;
    dragMutatedNotes = false;
    dragDuplicatedNotes = false;
    dragCreatesNote = false;
    dragSnapshots.clear();
    gestureStartSelection.clear();
    marqueeInitialSelection.clear();
    marqueeRect = {};
    activeVelocityReadout = -1;
    velocityDragRespectsSelection = false;
    shiftClickPending = false;
    shiftClickNote = {};

    pruneSelection();
    updateScrollBars();
    repaint();

    if (mutated)
        notifyNotesChanged();
}

void PianoRollComponent::mouseDrag(const juce::MouseEvent& event)
{
    const auto pos = event.position;
    if (pos.getDistanceFrom(dragStartPos) > dragThresholdPx())
        gestureMovedPastThreshold = true;

    switch (dragMode) {
        case DragMode::none:
            break;

        case DragMode::rulerScrub:
            scrubPlayheadAt(pos.x, !event.mods.isShiftDown());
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

            // Shift bypasses grid snap while dragging (Alt is reserved for duplicate-drag)
            const double rawDeltaBeat = xToBeat(pos.x) - dragAnchorBeat;
            const double step = getGridBeats();
            const double deltaBeat = event.mods.isShiftDown()
                                         ? rawDeltaBeat
                                         : (std::round(rawDeltaBeat / step) * step);
            const int deltaPitch = yToPitch(pos.y) - dragAnchorPitch;

            auto& seq = clip->getSequence();
            // Live edits are silent; commitNoteGesture() makes the gesture one undo step. Duplicates stay undoable.
            juce::UndoManager* undo = dragDuplicatedNotes ? &edit->getUndoManager() : nullptr;
            const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

            // Clamp the shared timing and pitch deltas once for the whole selection so
            // relative timing and pitch intervals stay intact (U2-12, U2-04).
            double minStartBeat = std::numeric_limits<double>::max();
            int minPitch = kMaxMidiNote;
            int maxPitch = kMinMidiNote;
            for (const auto& snap : dragSnapshots) {
                minStartBeat = std::min(minStartBeat, snap.startBeat);
                minPitch = std::min(minPitch, snap.pitch);
                maxPitch = std::max(maxPitch, snap.pitch);
            }
            if (dragSnapshots.empty()) {
                minStartBeat = 0.0;
                minPitch = kMiddleC;
                maxPitch = kMiddleC;
            }
            const double effectiveDeltaBeat = std::max(deltaBeat, -minStartBeat);
            const int effectiveDeltaPitch = std::clamp(deltaPitch,
                                                      kMinMidiNote - minPitch,
                                                      kMaxMidiNote - maxPitch);

            double maxEndBeat = 0.0;
            int anchorNewPitch = -1;
            for (std::size_t i = 0; i < dragSnapshots.size(); ++i) {
                const auto& snap = dragSnapshots[i];
                if (auto* note = seq.getNoteFor(snap.state)) {
                    const double newStart = snap.startBeat + effectiveDeltaBeat;
                    const int newPitch = snap.pitch + effectiveDeltaPitch;
                    note->setStartAndLength(te::BeatPosition::fromBeats(newStart),
                                            te::BeatDuration::fromBeats(snap.lengthBeats),
                                            undo);
                    note->setNoteNumber(newPitch, undo);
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

            dragMutatedNotes = true;
            invalidateNotePaintIndex();
            if (dragDuplicatedNotes)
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
            const double deltaBeat = event.mods.isShiftDown()
                                         ? rawDeltaBeat
                                         : (std::round(rawDeltaBeat / step) * step);

            auto& seq = clip->getSequence();
            // Live edits are silent; commitNoteGesture() makes the gesture one undo step. Duplicates stay undoable.
            juce::UndoManager* undo = dragDuplicatedNotes ? &edit->getUndoManager() : nullptr;
            const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);

            double maxEndBeat = 0.0;
            for (const auto& snap : dragSnapshots) {
                if (auto* note = seq.getNoteFor(snap.state)) {
                    const double newLen = std::max(kMinNoteLengthBeats, snap.lengthBeats + deltaBeat);
                    note->setStartAndLength(te::BeatPosition::fromBeats(snap.startBeat),
                                            te::BeatDuration::fromBeats(newLen),
                                            undo);
                    maxEndBeat = std::max(maxEndBeat, snap.startBeat + newLen);
                }
            }

            dragMutatedNotes = true;
            invalidateNotePaintIndex();
            if (dragDuplicatedNotes)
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

        case DragMode::ccLaneEdit:
            handleCcLaneClickOrDrag(pos);
            break;

        case DragMode::automationLaneEdit:
            handleAutomationLaneClickOrDrag(pos);
            break;
    }

    lastDragPos = pos;
}

void PianoRollComponent::mouseUp(const juce::MouseEvent& event)
{
    if (pressedKeyNote >= 0) {
        sendPreviewNote(pressedKeyNote, 0);
        pressedKeyNote = -1;
    }
    if (lastPreviewPitch >= 0) {
        sendPreviewNote(lastPreviewPitch, 0);
        lastPreviewPitch = -1;
    }

    // Shift-click without movement toggles the note; a Shift-drag keeps the selection it moved.
    const bool moved = gestureMovedPastThreshold || event.mouseWasDraggedSinceMouseDown();
    if (shiftClickPending && !moved && shiftClickNoteWasSelected)
        toggleSelection(shiftClickNote);
    shiftClickPending = false;
    shiftClickNote = {};

    // Duplicates were already undoable at mouse-down; other note gestures become one undo step here.
    const bool didMutate = dragMutatedNotes;
    if (didMutate && !dragDuplicatedNotes)
        commitNoteGesture();

    dragMutatedNotes = false;
    dragMode = DragMode::none;
    dragCreatesNote = false;
    laneGestureStarted = false;
    marqueeRect = {};
    dragSnapshots.clear();
    marqueeInitialSelection.clear();
    activeVelocityReadout = -1;
    velocityDragRespectsSelection = false;
    repaint();

    if (didMutate)
        notifyNotesChanged();
}

void PianoRollComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (!gridBounds.toFloat().contains(event.position))
        return;

    bool hitRightEdge = false;
    if (auto* hitNote = hitTestNote(event.position, hitRightEdge)) {
        // Logic opens the note in the List Editors; this view has no such path, so select only this note and preview it.
        clearSelection();
        addToSelection(hitNote->state);
        repaint();

        const int pitch = hitNote->getNoteNumber();
        sendPreviewNote(pitch, hitNote->getVelocity());
        juce::Component::SafePointer<PianoRollComponent> safeThis(this);
        juce::Timer::callAfterDelay(kDoubleClickPreviewMs, [safeThis, pitch] {
            if (safeThis != nullptr)
                safeThis->sendPreviewNote(pitch, 0);
        });
        return;
    }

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

    if (key == juce::KeyPress::escapeKey) {
        if (dragMode != DragMode::none) {
            cancelNoteGesture();
            return true;
        }
        if (!selectedNoteStates.empty()) {
            clearSelection();
            repaint();
            return true;
        }
        return false;
    }

    if (mods.isCommandDown()) {
        if (code == 'A' || code == 'a') {
            selectAll();
            return true;
        }
        if (code == 'C' || code == 'c') {
            copySelection();
            return true;
        }
        if (code == 'X' || code == 'x') {
            cutSelection();
            return true;
        }
        if (code == 'V' || code == 'v') {
            pasteAtPlayhead();
            return true;
        }
        if (code == 'R' || code == 'r') {
            repeatSelection();
            return true;
        }
        if (code == 'M' || code == 'm') {
            toggleMuteSelection();
            return true;
        }
        if (code == juce::KeyPress::leftKey) {
            zoomHorizontal(1.0f / 1.2f);
            return true;
        }
        if (code == juce::KeyPress::rightKey) {
            zoomHorizontal(1.2f);
            return true;
        }
        if (code == juce::KeyPress::upKey) {
            zoomVertical(1.2f);
            return true;
        }
        if (code == juce::KeyPress::downKey) {
            zoomVertical(1.0f / 1.2f);
            return true;
        }
        if (code == '4' && popOutCallback) {
            popOutCallback();
            return true;
        }
        // Undo and Redo are left to the app command registry, which refreshes every view.
        return false;
    }

    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) {
        deleteSelection();
        return true;
    }

    if (!mods.isAltDown() && (code == 'Q' || code == 'q')) {
        quantizeSelection();
        return true;
    }

    // Both Up/Down and Alt+Up/Down transpose (Shift = octave)
    if (code == juce::KeyPress::upKey && !selectedNoteStates.empty()) {
        transposeSelectedNotes(mods.isShiftDown() ? kSemitonesPerOctave : 1);
        return true;
    }
    if (code == juce::KeyPress::downKey && !selectedNoteStates.empty()) {
        transposeSelectedNotes(mods.isShiftDown() ? -kSemitonesPerOctave : -1);
        return true;
    }
    // Both Left/Right and Alt+Left/Right nudge by active grid step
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
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    if (edit == nullptr)
        return;

    auto& perf = perf_ui::pianoRollCounters();
    if (perf.enabled)
        ++perf.timerTicks;

    const double posSec = edit->getTransport().getPosition().inSeconds();
    if (std::abs(posSec - lastPaintedPlayheadSec) > 1.0e-4) {
        lastPaintedPlayheadSec = posSec;
        repaintPlayheadStrip();
    }
}

void PianoRollComponent::runPlaybackTimerTickForTest()
{
    timerCallback();
}

void PianoRollComponent::repaintPlayheadStrip()
{
    if (edit == nullptr)
        return;

    const auto editBeat = edit->tempoSequence.toBeats(edit->getTransport().getPosition());
    double relativeBeat = editBeat.inBeats();
    if (auto* clip = targetClip.get())
        relativeBeat = (editBeat - clip->getStartBeat()).inBeats();

    const float newX = beatToX(relativeBeat);

    if (!hasRequestedPlayheadX) {
        hasRequestedPlayheadX = true;
        lastRequestedPlayheadX = newX;
        requestPlaybackRepaint();
        return;
    }

    if (std::abs(newX - lastRequestedPlayheadX) < 0.5f)
        return;

    const auto area = playheadStripAtX(lastRequestedPlayheadX).getUnion(playheadStripAtX(newX));
    lastRequestedPlayheadX = newX;
    requestPlaybackRepaintArea(area);
}

juce::Rectangle<int> PianoRollComponent::playheadRepaintSpan() const
{
    auto span = rulerBounds.getUnion(gridBounds);
    if (showVelocityLane && !velocityLaneBounds.isEmpty())
        span = span.getUnion(velocityLaneBounds);
    // The CC and automation lanes sit below the velocity lane and both draw the playhead.
    if (showCcLane && !ccLaneBounds.isEmpty())
        span = span.getUnion(ccLaneBounds);
    if (showAutomationLane && !automationLaneBounds.isEmpty())
        span = span.getUnion(automationLaneBounds);
    // One pixel above and below the band, so the cap's antialiased top edge never sits
    // exactly on the clip boundary (its coverage would differ from a full paint).
    return span.expanded(0, 1).getIntersection(getLocalBounds());
}

juce::Rectangle<int> PianoRollComponent::playheadStripAtX(float x) const
{
    const auto span = playheadRepaintSpan();
    if (span.isEmpty())
        return {};

    // The focus-width line, the ruler cap and one antialias pixel on each side.
    const float halfW = std::max(norma::core::focus::width * 0.5f, norma::core::space::s4)
                        + norma::core::space::s2 + 1.0f;
    const int left = juce::roundToInt(x - halfW);
    const int width = juce::roundToInt(halfW * 2.0f);
    return juce::Rectangle<int>(left, span.getY(), width, span.getHeight()).getIntersection(span);
}

void PianoRollComponent::requestPlaybackRepaintArea(juce::Rectangle<int> area)
{
    auto& perf = perf_ui::pianoRollCounters();
    area = area.getIntersection(getLocalBounds());
    lastPlayheadRepaintArea = area;

    if (perf.enabled) {
        ++perf.partialRepaints;
        const std::int64_t areaPx = static_cast<std::int64_t>(area.getWidth())
                                    * static_cast<std::int64_t>(area.getHeight());
        perf.repaintAreaPx += areaPx;
        perf.componentAreaPx += static_cast<std::int64_t>(std::max(0, getWidth()))
                                * static_cast<std::int64_t>(std::max(0, getHeight()));
    }

    if (!area.isEmpty())
        repaint(area);
}

void PianoRollComponent::requestPlaybackRepaint()
{
    auto& perf = perf_ui::pianoRollCounters();
    if (perf.enabled) {
        ++perf.fullRepaints;
        const std::int64_t area = static_cast<std::int64_t>(std::max(0, getWidth()))
                                  * static_cast<std::int64_t>(std::max(0, getHeight()));
        perf.repaintAreaPx += area;
        perf.componentAreaPx += area;
    }
    repaint();
}

void PianoRollComponent::handleAsyncUpdate()
{
    const ScopedMessageTask task("piano roll update");
    const bool needsPrune = listenerNeedsPrune;
    const bool needsScroll = listenerNeedsScrollBars;
    listenerDirty = false;
    listenerNeedsPrune = false;
    listenerNeedsScrollBars = false;

    if (getParentComponent() != nullptr && !isVisible())
        return;

    if (needsPrune)
        pruneSelection();
    if (needsScroll)
        updateScrollBars();

    ++coalescedListenerUpdatesForTest;
    repaint();
}

void PianoRollComponent::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)
{
    invalidateNotePaintIndex();
    invalidateCcEventCache();
    if (!suppressListenerRepaint) {
        listenerDirty = true;
        triggerAsyncUpdate();
    }
}

void PianoRollComponent::valueTreeChildAdded(juce::ValueTree&, juce::ValueTree&)
{
    invalidateNotePaintIndex();
    invalidateCcEventCache();
    if (!suppressListenerRepaint) {
        listenerDirty = true;
        listenerNeedsScrollBars = true;
        triggerAsyncUpdate();
    }
}

void PianoRollComponent::valueTreeChildRemoved(juce::ValueTree&, juce::ValueTree&, int)
{
    invalidateNotePaintIndex();
    invalidateCcEventCache();
    if (!suppressListenerRepaint) {
        listenerDirty = true;
        listenerNeedsPrune = true;
        listenerNeedsScrollBars = true;
        triggerAsyncUpdate();
    }
}

void PianoRollComponent::valueTreeChildOrderChanged(juce::ValueTree&, int, int)
{
    invalidateNotePaintIndex();
    invalidateCcEventCache();
    if (!suppressListenerRepaint) {
        listenerDirty = true;
        triggerAsyncUpdate();
    }
}

void PianoRollComponent::valueTreeRedirected(juce::ValueTree&)
{
    invalidateNotePaintIndex();
    invalidateCcEventCache();
    if (!suppressListenerRepaint) {
        listenerDirty = true;
        listenerNeedsPrune = true;
        listenerNeedsScrollBars = true;
        triggerAsyncUpdate();
    }
}

//==============================================================================
juce::String PianoRollComponent::getScaleOptionTextForTest(int itemId) const
{
    for (int i = 0; i < scaleCombo.getNumItems(); ++i)
        if (scaleCombo.getItemId(i) == itemId)
            return scaleCombo.getItemText(i);

    return {};
}

juce::String PianoRollComponent::getActiveScaleTextForTest() const
{
    return scaleCombo.getText();
}

bool PianoRollComponent::setScaleOptionForTest(int itemId)
{
    for (int i = 0; i < scaleCombo.getNumItems(); ++i) {
        if (scaleCombo.getItemId(i) != itemId)
            continue;

        scaleCombo.setSelectedId(itemId, juce::dontSendNotification);
        activeScaleIndex = std::max(0, itemId - 1);
        repaint();
        return true;
    }

    return false;
}

bool PianoRollComponent::isPitchInActiveScaleForTest(int midiNote) const noexcept
{
    return isNoteInActiveScale(midiNote);
}

bool PianoRollComponent::setGridOptionForTest(int itemId)
{
    for (int i = 0; i < gridCombo.getNumItems(); ++i) {
        if (gridCombo.getItemId(i) != itemId)
            continue;
        gridCombo.setSelectedId(itemId, juce::dontSendNotification);
        repaint();
        return true;
    }
    return false;
}

void PianoRollComponent::setCcLaneVisible(bool visible)
{
    showCcLane = visible;
    ccLaneBtn.setToggleState(visible, juce::dontSendNotification);
    showRecordedController();
    resized();
    repaint();
}

juce::String PianoRollComponent::ccLaneLabel(int type)
{
    switch (type) {
        case 1: return "Wheel";
        case 7: return "Volume";
        case 10: return "Pan";
        case 11: return "Expr.";
        case 64: return "Pedal";
        case 74: return "Filter";
        default: return "CC " + juce::String(type);
    }
}

void PianoRollComponent::showRecordedController()
{
    auto* clip = targetClip.get();
    if (! showCcLane || ccLaneChosen || clip == nullptr || ! clip->hasValidSequence())
        return;

    // The one the region has most of: a pedal it was played with, or a wheel.
    std::map<int, int> counts;
    for (const auto* event : clip->getSequence().getControllerEvents())
        if (event != nullptr && event->getType() >= 0 && event->getType() < 128)
            ++counts[event->getType()];
    if (counts.empty() || counts.contains(ccLaneType))
        return;
    ccLaneType = std::max_element(counts.begin(), counts.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
    invalidateCcEventCache();
}

void PianoRollComponent::setAutomationLaneVisible(bool visible)
{
    showAutomationLane = visible;
    autoLaneBtn.setToggleState(visible, juce::dontSendNotification);
    resized();
    repaint();
}

void PianoRollComponent::setCcLaneTypeForTest(int controllerType)
{
    ccLaneType = juce::jlimit(0, 127, controllerType);
    invalidateCcEventCache();
    repaint();
}

int PianoRollComponent::getCcLanePointCountForTest() const
{
    auto* clip = targetClip.get();

    if (clip == nullptr || ! clip->hasValidSequence())
        return 0;

    int count = 0;

    for (const auto* event : clip->getSequence().getControllerEvents())
        if (event != nullptr && event->getType() == ccLaneType)
            ++count;

    return count;
}

int PianoRollComponent::getAutomationLanePointCountForTest() const
{
    const auto parameter = activeAutomationParameterFor(targetTrack.get());
    return parameter != nullptr ? parameter->getCurve().getNumPoints() : 0;
}

void PianoRollComponent::setStepInputEnabled(bool enabled)
{
    stepInputEnabled = enabled;
    stepInputBtn.setToggleState(enabled, juce::dontSendNotification);

    if (enabled) {
        stepInputCursorValid = false;
        stepInputBeat = 0.0;
    }

    repaint();
}

bool PianoRollComponent::stepInputNoteAtForTest(int pitch, double beat)
{
    return stepInputNoteAt(pitch, beat);
}

bool PianoRollComponent::stepInputNoteAt(int pitch, double rawBeat)
{
    auto* clip = targetClip.get();

    if (! stepInputEnabled || edit == nullptr || clip == nullptr || ! clip->hasValidSequence())
        return false;

    const double gridBeats = getGridBeats();

    if (! stepInputCursorValid) {
        stepInputBeat = floorSnapBeat(rawBeat);
        stepInputCursorValid = true;
    }

    ensureClipCoversBeat(*clip, stepInputBeat + gridBeats);

    auto& undoManager = edit->getUndoManager();
    undoManager.beginNewTransaction("Step Input");

    auto* note = clip->getSequence().addNote(pitch,
                                             te::BeatPosition::fromBeats(stepInputBeat),
                                             te::BeatDuration::fromBeats(gridBeats),
                                             kDefaultNoteVelocity, 0, &undoManager);

    if (note == nullptr)
        return false;

    invalidateNotePaintIndex();
    clearSelection();
    addToSelection(note->state);
    stepInputBeat += gridBeats;
    sendPreviewNote(pitch, kDefaultNoteVelocity);

    if (! suppressListenerRepaint) {
        repaint();
        notifyNotesChanged();
    }

    return true;
}

void PianoRollComponent::showCcTypeMenu(juce::Point<int> screenPos)
{
    struct CcChoice {
        int cc;
        const char* label;
    };
    static constexpr CcChoice kChoices[] = {
        { 1, "Modulation wheel (CC 1)" },
        { 7, "Volume (CC 7)" },
        { 10, "Pan (CC 10)" },
        { 11, "Expression (CC 11)" },
        { 64, "Sustain pedal (CC 64)" },
        { 74, "Filter (CC 74)" }
    };

    juce::PopupMenu menu;
    for (const auto& c : kChoices)
        menu.addItem(c.cc + 1, c.label, true, ccLaneType == c.cc);

    juce::Component::SafePointer<PianoRollComponent> safeThis(this);
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y,
                                                          px(norma::core::border::width),
                                                          px(norma::core::border::width) }),
        [safeThis](int result) {
            if (safeThis == nullptr || result <= 0)
                return;
            safeThis->ccLaneChosen = true;
            safeThis->setCcLaneTypeForTest(result - 1);
        });
}

void PianoRollComponent::handleCcLaneClickOrDrag(juce::Point<float> pos)
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence() || ccLaneBounds.isEmpty())
        return;

    const double beat = std::max(0.0, xToBeat(pos.x));
    const float clampedY = std::clamp(pos.y, static_cast<float>(ccLaneBounds.getY()),
                                      static_cast<float>(ccLaneBounds.getBottom()));
    const float norm = (static_cast<float>(ccLaneBounds.getBottom()) - clampedY)
                       / static_cast<float>(std::max(1, ccLaneBounds.getHeight()));
    const int value = controller_value::toEngine(ccLaneType, static_cast<int>(std::lround(norm * 127.0f)));

    auto& seq = clip->getSequence();
    auto& um = edit->getUndoManager();
    if (!laneGestureStarted) {
        um.beginNewTransaction("Change Controller");
        laneGestureStarted = true;
    }

    const float hitTolPx = norma::core::space::s6;
    te::MidiControllerEvent* nearest = nullptr;
    float bestDist = hitTolPx + 1.0f;
    for (auto* evt : seq.getControllerEvents()) {
        if (evt == nullptr || evt->getType() != ccLaneType)
            continue;
        const float dist = std::abs(beatToX(evt->getBeatPosition().inBeats()) - pos.x);
        if (dist <= hitTolPx && dist < bestDist) {
            bestDist = dist;
            nearest = evt;
        }
    }

    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    if (nearest != nullptr) {
        nearest->setControllerValue(value, &um);
        nearest->setBeatPosition(te::BeatPosition::fromBeats(beat), &um);
    } else {
        ensureClipCoversBeat(*clip, beat + getGridBeats());
        seq.addControllerEvent(te::BeatPosition::fromBeats(beat), ccLaneType, value, &um);
    }
    invalidateCcEventCache();

    repaint(ccLaneBounds);
}

void PianoRollComponent::deleteNearestCcPointAt(juce::Point<float> pos)
{
    auto* clip = targetClip.get();
    if (edit == nullptr || clip == nullptr || !clip->hasValidSequence() || ccLaneBounds.isEmpty())
        return;

    auto& seq = clip->getSequence();
    const float hitTolPx = norma::core::space::s8;
    te::MidiControllerEvent* nearest = nullptr;
    float bestDist = hitTolPx + 1.0f;
    for (auto* evt : seq.getControllerEvents()) {
        if (evt == nullptr || evt->getType() != ccLaneType)
            continue;
        const float dist = std::abs(beatToX(evt->getBeatPosition().inBeats()) - pos.x);
        if (dist <= hitTolPx && dist < bestDist) {
            bestDist = dist;
            nearest = evt;
        }
    }

    if (nearest == nullptr)
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Delete Controller");
    const juce::ScopedValueSetter<bool> guard(suppressListenerRepaint, true);
    seq.removeControllerEvent(*nearest, &um);
    invalidateCcEventCache();
    repaint(ccLaneBounds);
}

void PianoRollComponent::handleAutomationLaneClickOrDrag(juce::Point<float> pos)
{
    const auto parameter = activeAutomationParameterFor(targetTrack.get());
    if (parameter == nullptr || edit == nullptr || automationLaneBounds.isEmpty())
        return;

    const double clipOffset = targetClip.get() != nullptr
                                  ? targetClip.get()->getStartBeat().inBeats()
                                  : 0.0;
    const double relBeat = std::max(0.0, xToBeat(pos.x));
    const double absBeat = std::max(0.0, relBeat + clipOffset);
    const float clampedY = std::clamp(pos.y, static_cast<float>(automationLaneBounds.getY()),
                                      static_cast<float>(automationLaneBounds.getBottom()));
    const float norm = juce::jlimit(0.0f, 1.0f,
                                    (static_cast<float>(automationLaneBounds.getBottom()) - clampedY)
                                        / static_cast<float>(std::max(1, automationLaneBounds.getHeight())));
    const float paramVal = AutomationController::toParameterValue(*parameter, norm);
    const auto editPos = te::EditPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(absBeat)));

    auto& curve = parameter->getCurve();
    auto& um = edit->getUndoManager();
    if (!laneGestureStarted) {
        um.beginNewTransaction("Edit Automation");
        laneGestureStarted = true;
    }

    const float hitTolPx = norma::core::space::s6;
    int bestIdx = -1;
    float bestDist = hitTolPx + 1.0f;
    for (int i = 0; i < curve.getNumPoints(); ++i) {
        const double ptRelBeat = te::toBeats(curve.getPointPosition(i), edit->tempoSequence).inBeats() - clipOffset;
        const float dist = std::abs(beatToX(ptRelBeat) - pos.x);
        if (dist <= hitTolPx && dist < bestDist) {
            bestDist = dist;
            bestIdx = i;
        }
    }

    if (bestIdx >= 0)
        curve.movePoint(bestIdx, editPos, paramVal, std::nullopt, false, &um);
    else
        curve.addPoint(editPos, paramVal, 0.0f, &um);

    repaint(automationLaneBounds);
}

void PianoRollComponent::deleteNearestAutomationPointAt(juce::Point<float> pos)
{
    const auto parameter = activeAutomationParameterFor(targetTrack.get());
    if (parameter == nullptr || edit == nullptr || automationLaneBounds.isEmpty())
        return;

    const double clipOffset = targetClip.get() != nullptr
                                  ? targetClip.get()->getStartBeat().inBeats()
                                  : 0.0;
    auto& curve = parameter->getCurve();
    const float hitTolPx = norma::core::space::s8;
    int bestIdx = -1;
    float bestDist = hitTolPx + 1.0f;
    for (int i = 0; i < curve.getNumPoints(); ++i) {
        const double ptRelBeat = te::toBeats(curve.getPointPosition(i), edit->tempoSequence).inBeats() - clipOffset;
        const float dist = std::abs(beatToX(ptRelBeat) - pos.x);
        if (dist <= hitTolPx && dist < bestDist) {
            bestDist = dist;
            bestIdx = i;
        }
    }

    if (bestIdx < 0)
        return;

    auto& um = edit->getUndoManager();
    um.beginNewTransaction("Delete Automation Point");
    curve.removePoint(bestIdx, &um);
    repaint(automationLaneBounds);
}

void PianoRollComponent::paintCcLane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& theme = laf.theme();
    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
    g.fillRect(area);

    auto* clip = targetClip.get();

    if (clip == nullptr || ! clip->hasValidSequence())
        return;

    auto& seq = clip->getSequence();
    const auto& sourceEvents = seq.getControllerEvents();
    auto& cache = ccEventCache;
    if (cache.clip != clip || cache.controllerType != ccLaneType
        || cache.sourceCount != sourceEvents.size()) {
        cache.clip = clip;
        cache.controllerType = ccLaneType;
        cache.sourceCount = sourceEvents.size();
        cache.events.clear();
        for (const auto* event : sourceEvents)
            if (event != nullptr && event->getType() == ccLaneType)
                cache.events.push_back(event);
        std::sort(cache.events.begin(), cache.events.end(), [](const auto* a, const auto* b) {
            return a->getBeatPosition() < b->getBeatPosition();
        });
    }

    const auto& events = cache.events;
    if (events.empty())
        return;

    const auto drawArea = area.getIntersection(g.getClipBounds());
    if (drawArea.isEmpty())
        return;

    const double visibleStartBeat = xToBeat(static_cast<float>(drawArea.getX()));
    const double visibleEndBeat = xToBeat(static_cast<float>(drawArea.getRight()));
    const auto firstIt = std::lower_bound(events.begin(), events.end(), visibleStartBeat,
                                          [](const te::MidiControllerEvent* event, double beat) {
                                              return event->getBeatPosition().inBeats() < beat;
                                          });
    const auto lastIt = std::upper_bound(events.begin(), events.end(), visibleEndBeat,
                                         [](double beat, const te::MidiControllerEvent* event) {
                                             return beat < event->getBeatPosition().inBeats();
                                         });
    const auto firstIndex = std::max<std::ptrdiff_t>(
        0, static_cast<std::ptrdiff_t>(firstIt - events.begin()) - 1);
    const auto lastIndex = std::min<std::ptrdiff_t>(
        static_cast<std::ptrdiff_t>(events.size()) - 1,
        static_cast<std::ptrdiff_t>(lastIt - events.begin()));

    const float dotRadius = norma::core::space::s2;
    const float dotSize = norma::core::space::s4;
    juce::Path path;
    bool first = true;

    for (std::ptrdiff_t index = firstIndex; index <= lastIndex; ++index) {
        const auto* event = events[static_cast<std::size_t>(index)];
        const float x = beatToX(event->getBeatPosition().inBeats());
        const float y = static_cast<float>(area.getBottom())
                        - static_cast<float>(area.getHeight())
                              * static_cast<float>(controller_value::toShown(*event))
                              / 127.0f;

        // A controller stays where it is until the next one comes.
        if (first) {
            path.startNewSubPath(x, y);
            first = false;
        } else {
            path.lineTo(x, path.getCurrentPosition().y);
            path.lineTo(x, y);
        }

        if (x >= static_cast<float>(drawArea.getX()) - dotRadius
            && x <= static_cast<float>(drawArea.getRight()) + dotRadius) {
            g.setColour(NormaLookAndFeel::colour(theme.accent_text));
            g.fillEllipse(x - dotRadius, y - dotRadius, dotSize, dotSize);
        }
    }

    if (const auto* clip = targetClip.get(); clip != nullptr && ! first && lastIndex + 1 == static_cast<std::ptrdiff_t>(events.size()))
        path.lineTo(std::max(path.getCurrentPosition().x, beatToX(clip->getLengthInBeats().inBeats())), path.getCurrentPosition().y);

    g.setColour(NormaLookAndFeel::colour(theme.accent_fill));
    g.strokePath(path, juce::PathStrokeType(static_cast<float>(norma::core::border::width * 2)));

    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.getX(), area.getY(), area.getWidth(),
               px(norma::core::border::width));
}

void PianoRollComponent::paintAutomationLane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& theme = laf.theme();
    g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
    g.fillRect(area);

    const auto parameter = activeAutomationParameterFor(targetTrack.get());

    if (parameter == nullptr || edit == nullptr)
        return;

    const auto& curve = parameter->getCurve();
    const int points = curve.getNumPoints();

    if (points <= 0)
        return;

    const double clipOffset = targetClip.get() != nullptr
                                  ? targetClip.get()->getStartBeat().inBeats()
                                  : 0.0;
    const auto drawArea = area.getIntersection(g.getClipBounds());
    if (drawArea.isEmpty())
        return;

    auto pointBeat = [&curve, this](int index) {
        return te::toBeats(curve.getPointPosition(index), edit->tempoSequence).inBeats();
    };
    const double visibleStartAbs = clipOffset + xToBeat(static_cast<float>(drawArea.getX()));
    const double visibleEndAbs = clipOffset + xToBeat(static_cast<float>(drawArea.getRight()));

    int lo = 0;
    int hi = points;
    while (lo < hi) {
        const int mid = lo + (hi - lo) / 2;
        if (pointBeat(mid) < visibleStartAbs)
            lo = mid + 1;
        else
            hi = mid;
    }
    const int firstAtOrAfter = lo;

    lo = 0;
    hi = points;
    while (lo < hi) {
        const int mid = lo + (hi - lo) / 2;
        if (pointBeat(mid) <= visibleEndAbs)
            lo = mid + 1;
        else
            hi = mid;
    }
    const int lastAtOrBefore = lo - 1;

    const int firstIndex = std::max(0, firstAtOrAfter - 1);
    const int lastIndex = std::min(points - 1, lastAtOrBefore + 1);
    const float dotRadius = norma::core::space::s2;
    const float dotSize = norma::core::space::s4;
    juce::Path path;

    for (int i = firstIndex; i <= lastIndex; ++i) {
        const double beat = pointBeat(i) - clipOffset;
        const float x = beatToX(beat);
        const float normalized = AutomationController::toNormalizedValue(*parameter,
                                                                         curve.getPointValue(i));
        const float y = static_cast<float>(area.getBottom())
                        - static_cast<float>(area.getHeight())
                              * juce::jlimit(0.0f, 1.0f, normalized);

        if (i == firstIndex)
            path.startNewSubPath(x, y);
        else
            path.lineTo(x, y);

        if (x >= static_cast<float>(drawArea.getX()) - dotRadius
            && x <= static_cast<float>(drawArea.getRight()) + dotRadius) {
            g.setColour(NormaLookAndFeel::colour(theme.accent_text));
            g.fillEllipse(x - dotRadius, y - dotRadius, dotSize, dotSize);
        }
    }

    g.setColour(NormaLookAndFeel::colour(theme.accent_fill));
    g.strokePath(path, juce::PathStrokeType(static_cast<float>(norma::core::border::width * 2)));

    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.getX(), area.getY(), area.getWidth(),
               px(norma::core::border::width));
}

} // namespace kantus
