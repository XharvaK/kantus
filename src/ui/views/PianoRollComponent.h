#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
 * Logic-style MIDI Piano Roll editor operating directly on Tracktion Engine MidiList
 * with UndoManager transactions, scale highlighting, swing quantization, key preview,
 * and a collapsible bottom velocity lane.
 */
class PianoRollComponent final : public juce::Component,
                                 private juce::ScrollBar::Listener,
                                 private juce::Timer,
                                 private juce::ValueTree::Listener {
public:
    PianoRollComponent(te::Edit& edit, NormaLookAndFeel& lookAndFeel);
    ~PianoRollComponent() override;

    void setEdit(te::Edit& newEdit);
    void setTargetTrack(te::AudioTrack* track);
    void setTargetClip(te::MidiClip* clip);
    te::MidiClip* getTargetClip() const noexcept;

    void setPopOutCallback(std::function<void()> cb);
    void setPreviewNoteCallback(std::function<void(int midiNote, int velocity)> cb);

    void quantizeSelection();
    void refreshFromClip();

    void paint(juce::Graphics& g) override;
    void resized() override;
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
        velocityEdit
    };

    struct NoteSnapshot {
        juce::ValueTree state;
        double startBeat = 0.0;
        double lengthBeats = 0.25;
        int pitch = 60;
        int velocity = 100;
    };

    // Setup & target resolution
    void setupToolbarControls();
    void resolveInitialTarget();
    void attachClipListener();
    void detachClipListener();
    te::MidiClip* ensureTargetClipForEditing();
    void ensureClipCoversBeat(te::MidiClip& clip, double endBeat);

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
    void updateVelocityAtDrag(juce::Point<float> prevPos, juce::Point<float> currPos);
    void scrubPlayheadAt(float x, bool snapToGrid);
    void updateScrollBars();
    void centerVerticalScrollOnMiddleC();
    void updateVelocityToggleLabel();
    void updateSwingReadout();

    // Painting helpers
    void paintToolbar(juce::Graphics& g, juce::Rectangle<int> area);
    void paintRuler(juce::Graphics& g, juce::Rectangle<int> area);
    void paintPianoKeys(juce::Graphics& g, juce::Rectangle<int> area);
    void paintNoteGrid(juce::Graphics& g, juce::Rectangle<int> area);
    void paintVelocityLane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintPlayhead(juce::Graphics& g, juce::Rectangle<int> clipArea);

    // Listeners
    void scrollBarMoved(juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart) override;
    void timerCallback() override;
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;
    void valueTreeChildAdded(juce::ValueTree& parent, juce::ValueTree& child) override;
    void valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child, int index) override;
    void valueTreeChildOrderChanged(juce::ValueTree& parent, int oldIndex, int newIndex) override;
    void valueTreeRedirected(juce::ValueTree& tree) override;

    te::Edit* edit = nullptr;
    NormaLookAndFeel& laf;

    te::SafeSelectable<te::AudioTrack> targetTrack;
    te::SafeSelectable<te::MidiClip> targetClip;
    juce::ValueTree observedSequenceState;

    std::function<void()> popOutCallback;
    std::function<void(int midiNote, int velocity)> previewNoteCallback;

    // Toolbar controls
    juce::ComboBox gridCombo;
    juce::TextButton quantizeBtn { "Quantize (Q)" };
    juce::Slider swingSlider;
    juce::ComboBox scaleCombo;
    juce::TextButton velocityToggleBtn;
    juce::TextButton popOutBtn { "Pop Out (Ctrl+4)" };

    juce::ScrollBar horizontalScrollBar { false };
    juce::ScrollBar verticalScrollBar { true };

    // Cached layout rectangles
    juce::Rectangle<int> toolbarBounds;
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

    // View & zoom state (initialized from norma::core tokens in constructor)
    float pixelsPerBeat = 0.0f;
    float rowHeight = 0.0f;
    double scrollXBeats = 0.0;
    float scrollYPx = 0.0f;
    bool hasInitializedScroll = false;
    bool showVelocityLane = true;
    double swingPercent = 0.0;
    int activeScaleIndex = 0; // 0=Off, 1=C Major, 2=A Minor, 3=D Minor, 4=G Major

    // Selection & drag state
    std::vector<juce::ValueTree> selectedNoteStates;
    DragMode dragMode = DragMode::none;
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

    bool suppressListenerRepaint = false;
    double lastPaintedPlayheadSec = -1.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollComponent)
};

} // namespace kantus
