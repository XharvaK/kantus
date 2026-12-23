#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

class ProjectController;

/**
 * Logic-style MIDI Piano Roll editor operating directly on Tracktion Engine MidiList
 * with UndoManager transactions, scale highlighting, swing quantization, key preview,
 * velocity color spectrum, drum-kit key naming, and a collapsible bottom velocity lane.
 */
class PianoRollComponent final : public juce::Component,
                                 private juce::AsyncUpdater,
                                 private juce::ScrollBar::Listener,
                                 private juce::Timer,
                                 private juce::ValueTree::Listener {
public:
    PianoRollComponent(te::Edit& edit, NormaLookAndFeel& lookAndFeel);
    ~PianoRollComponent() override;

    void setEdit(te::Edit& newEdit);
    void setProjectController(ProjectController* controller) noexcept;
    void setTargetTrack(te::AudioTrack* track);
    void setTargetClip(te::MidiClip* clip);
    te::MidiClip* getTargetClip() const noexcept;

    /** Embeds [Mixer | Piano Roll] in the left side of the single 32px toolbar when docked. */
    void setDockedTabBar(bool docked, std::function<void()> onSwitchToMixer);

    void setPopOutCallback(std::function<void()> cb);
    /** In its own window the button puts it back. */
    void setInOwnWindow(bool inOwnWindow);
    void setPreviewNoteCallback(std::function<void(int midiNote, int velocity)> cb);

    /** Shortcut text for a command id, such as "kantus.edit.quantize", shown in tooltips. Empty hides the hint. */
    void setShortcutTextProvider(std::function<juce::String(const juce::String&)> provider);
    /** X2-13 test hook: coalesced async update count from external sequence changes. */
    int getCoalescedListenerUpdateCountForTest() const noexcept { return coalescedListenerUpdatesForTest; }
    void resetCoalescedListenerUpdateCountForTest() noexcept { coalescedListenerUpdatesForTest = 0; }
    void visibilityChanged() override;
    juce::StringArray getVisibleStringsForTests();

    /** Logic's note spelling (MIDI 60 is C3), shared with the List Editor. */
    static juce::String noteNameForPitch(int midiNote);

    // Public MIDI editing commands (also bound to Logic-style shortcuts)
    void copySelection();
    void cutSelection();
    void pasteAtPlayhead();
    void repeatSelection();
    void deleteSelection();
    void selectAll();
    void toggleMuteSelection();
    void quantizeSelection();
    void zoomHorizontal(float factor);
    void zoomVertical(float factor);
    void refreshFromClip();

    /** True when at least one note in the target clip is selected. */
    bool hasNoteSelection() const;
    /** True when the target clip has at least one note. */
    bool hasAnyNotes() const;
    /** True when the note clipboard holds notes that pasteAtPlayhead() would paste. */
    bool canPaste() const;

    /** Test hook: the grid position of a note's centre, for simulated mouse input. */
    juce::Point<float> noteCentreForTest(const te::MidiNote& note) const;
    /** Test hook: the right-click shortcut menu, built without showing it.
        Note items are disabled when onNote is false. */
    juce::PopupMenu buildContextMenuForTest(bool onNote) const;
    /** Test hook: when suppressed, a right-click records its menu request but never shows a PopupMenu. */
    void setContextMenuSuppressedForTest(bool suppressed) noexcept;
    /** Test hook: how many right-click menus were requested. */
    int getContextMenuRequestCountForTest() const noexcept;
    /** Test hook: true when the note is in the current selection. */
    bool isNoteSelectedForTest(const te::MidiNote& note) const;
    /** Test hook: runs one playback timer tick, as the message thread would (plan 22 item E-03). */
    void runPlaybackTimerTickForTest();
    /** Test hook: the strip the playhead last asked to repaint, in component coordinates. */
    juce::Rectangle<int> getPlayheadRepaintAreaForTest() const { return lastPlayheadRepaintArea; }
    /** Test hook: the active grid division in beats at the clip position (U2-03). */
    double getGridBeatsForTest() const noexcept { return getGridBeats(); }
    /** Test hook: the bar length in beats at the target clip position (U2-02). */
    double getBeatsPerBarForTest() const noexcept { return getBeatsPerBar(); }
    /** Test hook: selects a grid combo item, as the toolbar combo would. */
    bool setGridOptionForTest(int itemId);
    /** Test hook: the note grid and ruler rectangles. */
    juce::Rectangle<int> getGridBoundsForTest() const noexcept { return gridBounds; }
    juce::Rectangle<int> getRulerBoundsForTest() const noexcept { return rulerBounds; }
    /** Test hook: x coordinate of a clip-relative beat. */
    float getBeatXForTest(double beat) const noexcept { return beatToX(beat); }
    /** Test hook: how many notes the last paint touched after culling (U2-14). */
    int getLastPaintNoteTouchCountForTest() const noexcept { return lastPaintNoteTouchCount; }

    // Key and mode list (12 roots x 8 modes, plus Off).
    int getScaleOptionCountForTest() const { return scaleCombo.getNumItems(); }
    juce::String getScaleOptionTextForTest(int itemId) const;
    juce::String getActiveScaleTextForTest() const;
    bool setScaleOptionForTest(int itemId);
    bool isPitchInActiveScaleForTest(int midiNote) const noexcept;

    // CC and automation lanes below the velocity lane.
    void setCcLaneVisible(bool visible);
    void setAutomationLaneVisible(bool visible);
    bool isCcLaneVisible() const noexcept { return showCcLane; }
    bool isAutomationLaneVisible() const noexcept { return showAutomationLane; }
    juce::Rectangle<int> getCcLaneBoundsForTest() const noexcept { return ccLaneBounds; }
    juce::Rectangle<int> getAutomationLaneBoundsForTest() const noexcept { return automationLaneBounds; }
    int getCcLanePointCountForTest() const;
    int getAutomationLanePointCountForTest() const;
    juce::Rectangle<int> getVelocityLaneBoundsForTest() const noexcept { return velocityLaneBounds; }
    void setCcLaneTypeForTest(int controllerType);
    int getCcLaneTypeForTest() const noexcept { return ccLaneType; }

    // Step input mode.
    void setStepInputEnabled(bool enabled);
    bool isStepInputEnabled() const noexcept { return stepInputEnabled; }
    double getStepInputCursorForTest() const noexcept { return stepInputBeat; }
    bool stepInputNoteAtForTest(int pitch, double beat);

    /** Fired whenever MIDI notes are edited, undone, or redone so Arrange previews stay in sync. */
    std::function<void()> onNotesChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    enum class DragMode {
        none,
        pianoKeyPreview,
        rulerScrub,
        moveNotes,
        resizeNotes,
        marquee,
        velocityEdit,
        ccLaneEdit,
        automationLaneEdit
    };

    struct NoteSnapshot {
        juce::ValueTree state;
        double startBeat = 0.0;
        double lengthBeats = 0.25;
        int pitch = 60;
        int velocity = 100;
        bool muted = false;
    };

    struct LocalClipboardNote {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 0.5;
        int velocity = 100;
        bool muted = false;
    };

    // Setup & target resolution
    void setupToolbarControls();
    void updateDockTabStyles();
    void resolveInitialTarget();
    void attachClipListener();
    void detachClipListener();
    bool showsPatternTrack() const;
    te::MidiClip* ensureTargetClipForEditing();
    void ensureClipCoversBeat(te::MidiClip& clip, double endBeat);
    void notifyNotesChanged();
    void cancelNoteGesture();
    void restoreNoteGestureState();
    void commitNoteGesture();
    void showNoteContextMenu(juce::Point<float> pos, bool onNote);

    // Coordinate mapping & grid helpers
    double getGridBeats() const noexcept;
    bool isTripletGrid() const noexcept;
    double getBeatsPerBar() const noexcept;
    double getTotalTimelineBeats() const;
    double quantizeBeat(double rawBeat, bool applySwing) const noexcept;
    double floorSnapBeat(double rawBeat) const noexcept;

    float beatToX(double beat) const noexcept;
    double xToBeat(float x) const noexcept;
    float pitchToY(int midiNote) const noexcept;
    int yToPitch(float y) const noexcept;
    juce::Rectangle<float> getNoteRect(const te::MidiNote& note) const noexcept;

    bool isBlackKey(int midiNote) const noexcept;
    bool isNoteInActiveScale(int midiNote) const noexcept;
    te::Plugin* findTargetSynthPlugin() const noexcept;
    bool hasDrumNoteNames() const;
    juce::String getDrumNameForNote(int midiNote) const;

    // Selection & note operations
    bool isNoteSelected(const juce::ValueTree& noteState) const;
    void clearSelection();
    void addToSelection(const juce::ValueTree& noteState);
    void toggleSelection(const juce::ValueTree& noteState);
    void selectAllNotes();
    void pruneSelection();
    void deleteSelectedNotes();
    void transposeSelectedNotes(int semitoneDelta);
    void nudgeSelectedNotes(double beatDelta);
    te::MidiNote* hitTestNote(juce::Point<float> pos, bool& hitRightEdge) const;
    void createNoteAt(juce::Point<float> pos, bool startResizeDrag);
    void sendPreviewNote(int midiNote, int velocity);
    /** Inserts one step-input note at the cursor and advances the cursor by the grid. */
    bool stepInputNoteAt(int pitch, double rawBeat);
    void showCcTypeMenu(juce::Point<int> screenPos);
    void handleCcLaneClickOrDrag(juce::Point<float> pos);
    void deleteNearestCcPointAt(juce::Point<float> pos);
    void handleAutomationLaneClickOrDrag(juce::Point<float> pos);
    void deleteNearestAutomationPointAt(juce::Point<float> pos);
    void updateVelocityAtDrag(juce::Point<float> prevPos, juce::Point<float> currPos);
    void scrubPlayheadAt(float x, bool snapToGrid);
    void updateScrollBars();
    void centerVerticalScrollOnMiddleC();
    void scrollToClipNotes();
    void updateVelocityToggleLabel();
    void refreshShortcutTooltips();
    juce::String shortcutHint(const juce::String& commandId) const;
    std::function<juce::String(const juce::String&)> shortcutTextProvider;
    void updateSwingReadout();

    // Painting helpers
    void paintToolbar(juce::Graphics& g, juce::Rectangle<int> area);
    void paintRuler(juce::Graphics& g, juce::Rectangle<int> area);
    void paintPianoKeys(juce::Graphics& g, juce::Rectangle<int> area);
    void paintNoteGrid(juce::Graphics& g, juce::Rectangle<int> area);
    void paintVelocityLane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintCcLane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintAutomationLane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintPlayhead(juce::Graphics& g, juce::Rectangle<int> clipArea);

    // Listeners
    void handleAsyncUpdate() override;
    void scrollBarMoved(juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart) override;
    void timerCallback() override;
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;
    void valueTreeChildAdded(juce::ValueTree& parent, juce::ValueTree& child) override;
    void valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child, int index) override;
    void valueTreeChildOrderChanged(juce::ValueTree& parent, int oldIndex, int newIndex) override;
    void valueTreeRedirected(juce::ValueTree& tree) override;

    te::Edit* edit = nullptr;
    ProjectController* projectController = nullptr;
    NormaLookAndFeel& laf;

    te::SafeSelectable<te::AudioTrack> targetTrack;
    te::SafeSelectable<te::MidiClip> targetClip;
    juce::ValueTree observedSequenceState;

    bool dockedTabBarVisible = false;
    std::function<void()> switchToMixerCallback;
    std::function<void()> popOutCallback;
    std::function<void(int midiNote, int velocity)> previewNoteCallback;

    // Toolbar controls
    juce::TextButton dockMixerTabBtn { "Mixer" };
    juce::TextButton dockPianoRollTabBtn { "Piano Roll" };
    juce::ComboBox gridCombo;
    juce::TextButton quantizeBtn { "Quantize" };
    juce::Slider swingSlider;
    juce::ComboBox scaleCombo;
    juce::TextButton velocityToggleBtn;
    juce::TextButton ccLaneBtn { "CC" };
    juce::TextButton autoLaneBtn { "Auto" };
    juce::TextButton stepInputBtn { "Step" };
    juce::TextButton popOutBtn { "Own window" };
    bool isInOwnWindow = false;

    juce::ScrollBar horizontalScrollBar { false };
    juce::ScrollBar verticalScrollBar { true };

    // Cached layout rectangles
    juce::Rectangle<int> toolbarBounds;
    juce::Rectangle<int> dockTabDividerBounds;
    juce::Rectangle<int> titleBadgeBounds;
    juce::Rectangle<int> gridLabelBounds;
    juce::Rectangle<int> swingLabelBounds;
    juce::Rectangle<int> swingReadoutBounds;
    juce::Rectangle<int> scaleLabelBounds;
    juce::Rectangle<int> rulerCornerBounds;
    juce::Rectangle<int> rulerBounds;
    juce::Rectangle<int> keyGutterBounds;
    juce::Rectangle<int> gridBounds;
    juce::Rectangle<int> velocityGutterBounds;
    juce::Rectangle<int> velocityLaneBounds;
    juce::Rectangle<int> ccGutterBounds;
    juce::Rectangle<int> ccLaneBounds;
    juce::Rectangle<int> automationGutterBounds;
    juce::Rectangle<int> automationLaneBounds;

    // View & zoom state (initialized from norma::core tokens in constructor)
    float pixelsPerBeat = 0.0f;
    float rowHeight = 0.0f;
    double scrollXBeats = 0.0;
    float scrollYPx = 0.0f;
    bool hasInitializedScroll = false;
    bool pendingClipScroll = false;
    bool showVelocityLane = true;
    bool showCcLane = false;
    bool showAutomationLane = false;
    bool stepInputEnabled = false;
    int ccLaneType = 1;
    bool ccLaneChosen = false; ///< picked in the menu, so the lane stays with it
    void showRecordedController();
    static juce::String ccLaneLabel(int type);
    double stepInputBeat = 0.0;
    bool stepInputCursorValid = false;
    double swingPercent = 0.0;
    int activeScaleIndex = 0; // 0=Off, 1=C Major, 2=A Minor, 3=D Minor, 4=G Major

    // Selection, clipboard & drag state
    std::vector<juce::ValueTree> selectedNoteStates;
    std::vector<LocalClipboardNote> localNoteClipboard;
    DragMode dragMode = DragMode::none;
    bool dragMutatedNotes = false;
    juce::Point<float> dragStartPos;
    juce::Point<float> lastDragPos;
    double dragAnchorBeat = 0.0;
    int dragAnchorPitch = 60;
    int lastPreviewPitch = -1;
    int pressedKeyNote = -1;
    int hoveredKeyNote = -1;
    int activeVelocityReadout = -1;
    bool velocityDragRespectsSelection = false;
    juce::Rectangle<float> marqueeRect;
    std::vector<NoteSnapshot> dragSnapshots;
    std::vector<juce::ValueTree> marqueeInitialSelection;
    std::vector<juce::ValueTree> gestureStartSelection;
    bool dragDuplicatedNotes = false;
    bool dragCreatesNote = false;
    bool laneGestureStarted = false;
    bool contextMenuSuppressedForTest = false;
    int contextMenuRequestsForTest = 0;
    bool gestureMovedPastThreshold = false;
    bool shiftClickPending = false;
    bool shiftClickNoteWasSelected = false;
    juce::ValueTree shiftClickNote;

    bool suppressListenerRepaint = false;
    bool listenerDirty = false;
    bool listenerNeedsScrollBars = false;
    bool listenerNeedsPrune = false;
    int coalescedListenerUpdatesForTest = 0;
    double lastPaintedPlayheadSec = -1.0;

    /** Records one playback repaint request in the perf counters and asks JUCE for it
        (plan 22 item E-03). */
    void requestPlaybackRepaint();
    /** Like requestPlaybackRepaint, but only for the given area. */
    void requestPlaybackRepaintArea(juce::Rectangle<int> area);
    /** Repaints the old and new playhead strips, or the whole view when it must. */
    void repaintPlayheadStrip();
    /** The vertical band the playhead crosses: ruler through the velocity lane. */
    juce::Rectangle<int> playheadRepaintSpan() const;
    /** The strip a playhead at this x covers, with an antialias margin on each side. */
    juce::Rectangle<int> playheadStripAtX(float x) const;

    float lastRequestedPlayheadX = -1.0f;
    bool hasRequestedPlayheadX = false;
    juce::Rectangle<int> lastPlayheadRepaintArea;

    // Sorted note index and filtered CC cache so narrow repaints only touch visible events (U2-14).
    struct NotePaintIndex {
        te::MidiClip* clip = nullptr;
        std::vector<const te::MidiNote*> notes;
        std::vector<double> starts;
        std::vector<double> prefixMaxEnd;
    };
    void ensureNotePaintIndex();
    void invalidateNotePaintIndex() noexcept;
    std::pair<std::size_t, std::size_t> noteIndexRangeForOverlap(double fromBeat, double toBeat) const;
    std::pair<std::size_t, std::size_t> noteIndexRangeForStarts(double fromBeat, double toBeat) const;

    struct CcEventCache {
        te::MidiClip* clip = nullptr;
        int controllerType = -1;
        int sourceCount = -1;
        std::vector<const te::MidiControllerEvent*> events;
    };
    void invalidateCcEventCache() noexcept;

    NotePaintIndex notePaintIndex;
    bool notePaintIndexValid = false;
    CcEventCache ccEventCache;
    int lastPaintNoteTouchCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollComponent)
};

} // namespace kantus
