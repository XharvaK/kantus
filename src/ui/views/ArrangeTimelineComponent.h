#pragma once

#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Logic-modeled multi-track arrange canvas with waveforms, MIDI previews, dual-tool editing,
    Vocal Take Folders with Quick Swipe Comping, and Timeline Automation overlay. */
class ArrangeTimelineComponent final : public juce::Component,
                                       private juce::ScrollBar::Listener,
                                       private juce::ChangeListener,
                                       private juce::Timer {
public:
    enum class SecondaryTool { marquee, scissors };

    ArrangeTimelineComponent(te::Edit& edit, ProjectController& controller, NormaLookAndFeel& laf);
    ~ArrangeTimelineComponent() override;

    // Callbacks
    std::function<void(int)> onTrackSelected;
    std::function<void(te::Clip*)> onClipDoubleClicked;
    std::function<void()> onEditChanged;

    // Public controls / API
    void setSelectedTrackIndex(int index);
    int getSelectedTrackIndex() const noexcept { return selectedTrackIndex; }

    void setAutomationVisible(bool visible);
    bool isAutomationVisible() const noexcept { return automationVisible; }

    void setSecondaryTool(SecondaryTool tool);
    SecondaryTool getSecondaryTool() const noexcept { return secondaryTool; }

    /** Snap grid division in beats: 4.0 = Bar, 1.0 = Beat, 0.25 = 1/16, 0.0 = Off. */
    void setSnapDivisionBeats(double beats);
    double getSnapDivisionBeats() const noexcept { return snapDivisionBeats; }

    void zoomToSelection();
    void splitAtPlayhead();
    void refreshFromEdit();
    void setTrackInputPeak(int trackIndex, float peak);
    void setEdit(te::Edit& newEdit);

    // juce::Component overrides
    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    enum class RowKind { audioTrack, folderStack, takeLane };

    struct DisplayRow {
        RowKind kind = RowKind::audioTrack;
        te::EditItemID trackId;
        int audioTrackIndex = -1;
        int takeIndex = -1;
        int depth = 0;
        int yTop = 0;
        int height = 0;
    };

    struct HeaderWidgets {
        te::EditItemID trackId;
        bool isFolder = false;
        juce::TextButton recordBtn { "R" };
        juce::TextButton monitorBtn { "I" };
        juce::TextButton muteBtn { "M" };
        juce::TextButton soloBtn { "S" };
        juce::TextButton discloseBtn { ">" };
        juce::TextButton flattenBtn { "Flatten" };
        juce::Slider volumeSlider;
    };

    class HeaderHostComponent final : public juce::Component {
    public:
        explicit HeaderHostComponent(ArrangeTimelineComponent& ownerRef) : owner(ownerRef) {}
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& event) override;
        void mouseDoubleClick(const juce::MouseEvent& event) override;

    private:
        ArrangeTimelineComponent& owner;
    };

    enum class DragMode {
        none,
        scrubPlayhead,
        cycleMove,
        cycleResizeLeft,
        cycleResizeRight,
        moveClips,
        trimLeft,
        trimRight,
        fadeIn,
        fadeOut,
        loopClip,
        rubberBandSelect,
        marqueeRange,
        quickSwipeComp,
        automationPoint
    };

    struct InitialClipDragState {
        te::EditItemID clipId;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        double offsetSeconds = 0.0;
        double fadeInSeconds = 0.0;
        double fadeOutSeconds = 0.0;
        int audioTrackIndex = -1;
    };

    // Coordinate helpers
    float beatToX(double beat) const noexcept;
    double xToBeat(float x) const noexcept;
    double snapBeat(double beat, bool ignoreSnap = false) const noexcept;
    double getTotalTimelineBeats() const;
    int getTotalContentHeight() const noexcept;
    double getTimeSigBeatsPerBar() const;

    // Row & widget management
    void rebuildRows();
    void rebuildHeaderWidgets();
    void layoutHeaderWidgets();
    void syncHeaderControlStates();
    void updateScrollBars();
    void updateSnapButtonLabel();
    void showAddTrackMenu();
    void showSnapMenu();
    void showTrackContextMenu(te::Track& track, juce::Point<int> screenPos);

    // Track state helpers (mirroring Tracktion Edit state without enabling live monitoring on startup)
    bool isTrackArmed(const te::AudioTrack& track) const;
    void setTrackArmed(te::AudioTrack& track, bool armed);
    bool isTrackMonitoring(const te::AudioTrack& track) const;
    void setTrackMonitoring(te::AudioTrack& track, bool monitoring);

    // Inline track rename
    void beginInlineRename(te::Track& track, juce::Rectangle<int> titleRectInHeaderHost);
    void commitInlineRename(bool apply);

    // Painting helpers
    void paintTopToolbarAndRuler(juce::Graphics& g);
    void paintTrackHeaders(juce::Graphics& g);
    void paintTimelineCanvas(juce::Graphics& g);
    void paintTrackLaneBackground(juce::Graphics& g, const DisplayRow& row, juce::Rectangle<int> laneRect);
    void paintAudioClip(juce::Graphics& g,
                        te::WaveAudioClip& clip,
                        juce::Rectangle<int> laneRect,
                        std::uint32_t trackColor,
                        bool selected);
    void paintMidiClip(juce::Graphics& g,
                       te::MidiClip& clip,
                       juce::Rectangle<int> laneRect,
                       std::uint32_t trackColor,
                       bool selected);
    void paintTakeFolderComposite(juce::Graphics& g,
                                  te::AudioTrack& track,
                                  juce::Rectangle<int> laneRect);
    void paintTakeLane(juce::Graphics& g,
                       te::AudioTrack& track,
                       int takeIndex,
                       juce::Rectangle<int> laneRect);
    void paintLiveRecordingClip(juce::Graphics& g,
                                te::AudioTrack& track,
                                juce::Rectangle<int> laneRect);
    void paintAutomationOverlay(juce::Graphics& g,
                                te::Track& track,
                                juce::Rectangle<int> laneRect);
    void paintMeterWell(juce::Graphics& g, juce::Rectangle<int> area, float peakLevel) const;
    void paintDisclosureGlyph(juce::Graphics& g, juce::Rectangle<float> area, bool expanded, juce::Colour col) const;

    // Hit testing & waveform thumbnails
    const DisplayRow* findRowAtTimelineY(int yInTimelineComponent) const noexcept;
    const DisplayRow* findRowAtHeaderY(int yInHeaderHost) const noexcept;
    te::Clip* findClipAt(juce::Point<int> pos, const DisplayRow& row, juce::Rectangle<int>& outClipRect) const;
    juce::Rectangle<int> getClipRect(const te::Clip& clip, juce::Rectangle<int> laneRect) const;
    bool isClipSelected(te::EditItemID id) const noexcept;
    void setSingleClipSelection(te::EditItemID id);
    void clearClipSelection();
    juce::Array<te::Clip*> getSelectedClips() const;
    juce::AudioThumbnail* getOrCreateThumbnail(const juce::File& file);
    te::VolumeAndPanPlugin* getTrackVolumePlugin(te::Track& track) const;

    // Header host mouse forwarding
    void handleHeaderMouseDown(const juce::MouseEvent& event);
    void handleHeaderMouseDoubleClick(const juce::MouseEvent& event);

    // Automation hit testing
    int hitTestAutomationPoint(te::AutomationCurve& curve,
                               juce::Rectangle<int> laneRect,
                               juce::Point<int> pos) const;
    float yToNormalizedAutomation(float y, juce::Rectangle<int> laneRect) const noexcept;
    float normalizedAutomationToY(float value, juce::Rectangle<int> laneRect) const noexcept;

    // Listeners & timer
    void scrollBarMoved(juce::ScrollBar* bar, double newRangeStart) override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void timerCallback() override;

    te::Edit* edit = nullptr;
    ProjectController* controller = nullptr;
    NormaLookAndFeel& laf;

    // Top-left toolbar controls
    juce::TextButton addTrackBtn { "+" };
    juce::TextButton automationBtn { "A" };
    juce::TextButton snapBtn { "Beat" };

    // Clipped track header host & per-track dynamic widgets
    HeaderHostComponent headerHost { *this };
    juce::OwnedArray<HeaderWidgets> headerWidgets;
    std::unique_ptr<juce::TextEditor> renameEditor;
    te::EditItemID renamingTrackId;

    // Scrollbars
    juce::ScrollBar hScrollBar { false };
    juce::ScrollBar vScrollBar { true };

    // Audio waveform thumbnails
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache { 64 };
    std::unordered_map<std::string, std::unique_ptr<juce::AudioThumbnail>> thumbnails;
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Cached layout areas
    juce::Rectangle<int> headerToolbarBounds;
    juce::Rectangle<int> rulerBounds;
    juce::Rectangle<int> trackHeaderColumnBounds;
    juce::Rectangle<int> timelineBounds;

    // View & tool state
    std::vector<DisplayRow> displayRows;
    std::unordered_set<std::uint64_t> collapsedFolderIds;
    std::vector<te::EditItemID> selectedClipIds;
    std::vector<float> trackPeaks;
    int selectedTrackIndex = 0;
    bool automationVisible = false;
    SecondaryTool secondaryTool = SecondaryTool::marquee;
    double snapDivisionBeats = 1.0;

    // Zoom & scroll state
    double pixelsPerBeat = 0.0;
    double scrollBeats = 0.0;
    double verticalScrollPx = 0.0;
    int trackRowHeight = 0;

    // Live recording indicator tracking
    bool wasRecording = false;
    double recordStartBeat = 0.0;

    // Marquee range selection state
    bool hasMarqueeRange = false;
    int marqueeTrackIndex = -1;
    double marqueeStartBeat = 0.0;
    double marqueeEndBeat = 0.0;

    // Active drag interaction state
    DragMode dragMode = DragMode::none;
    juce::Point<int> dragStartPos;
    juce::Point<int> dragCurrentPos;
    double dragStartBeat = 0.0;
    double dragCurrentBeat = 0.0;
    te::TimeRange initialLoopRange;
    te::EditItemID activeClipId;
    te::EditItemID activeTrackId;
    int activeTakeIndex = -1;
    int activeAutomationPointIndex = -1;
    float activeAutomationValue = 0.0f;
    std::vector<InitialClipDragState> initialClipStates;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArrangeTimelineComponent)
};

} // namespace kantus
