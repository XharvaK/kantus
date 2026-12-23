#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/CommentStore.h"
#include "engine/CycleStripModel.h"
#include "engine/LeadIns.h"
#include "engine/PartWriter.h"
#include "engine/ProjectController.h"
#include "engine/SongChanges.h"
#include "engine/ToolSettings.h"
#include "ui/AutomationDrag.h"
#include "ui/KantusIcons.h"
#include "ui/KomitesUiModel.h"
#include "engine/ChordController.h"
#include "ui/LaneNote.h"
#include "ui/LiveSwitch.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/StartScreen.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Small always-compiled counters for the P4 arrange repaint checks. */
struct ArrangeP4Counters {
    bool enabled = false;

    int recordStripPaints = 0;
    int recordHeaderPathBuilds = 0;
    int recordLabelBuilds = 0;
    int komitesBadgeWidthMeasures = 0;
    int passGradientBuilds = 0;
    int passFontBuilds = 0;
    int passLabelBuilds = 0;
    int takeMidiListBuilds = 0;
    int takeMidiListCacheHits = 0;

    void enable() noexcept { enabled = true; }
    void disable() noexcept { enabled = false; }

    void reset() noexcept
    {
        recordStripPaints = 0;
        recordHeaderPathBuilds = 0;
        recordLabelBuilds = 0;
        komitesBadgeWidthMeasures = 0;
        passGradientBuilds = 0;
        passFontBuilds = 0;
        passLabelBuilds = 0;
        takeMidiListBuilds = 0;
        takeMidiListCacheHits = 0;
    }
};

inline ArrangeP4Counters& arrangeP4Counters()
{
    static ArrangeP4Counters counters;
    return counters;
}

/** Small counters for the MIDI clip loop paint culling check (U2-13). */
struct ArrangeMidiPaintCounters {
    bool enabled = false;
    int clipPaints = 0;
    int repetitionIterations = 0;
    int noteRects = 0;

    void enable() noexcept { enabled = true; }
    void disable() noexcept { enabled = false; }

    void reset() noexcept
    {
        clipPaints = 0;
        repetitionIterations = 0;
        noteRects = 0;
    }
};

inline ArrangeMidiPaintCounters& arrangeMidiPaintCounters()
{
    static ArrangeMidiPaintCounters counters;
    return counters;
}

/** Toolbar control that reads as a pull-down menu: its label, a quiet frame and a chevron. */
class MenuComboButton final : public juce::TextButton {
public:
    MenuComboButton(const juce::String& text, const NormaLookAndFeel& lookAndFeel)
        : juce::TextButton(text), laf(lookAndFeel) {}

    /** Width that fits text at the current theme, with room for the chevron. */
    static int widthFor(const NormaLookAndFeel& lookAndFeel, const juce::String& text);

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override;

private:
    const NormaLookAndFeel& laf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MenuComboButton)
};

/** Track header volume fader that carries the track's level along its own track. */
class TrackVolumeSlider final : public juce::Slider, public MeteredSlider {
public:
    TrackVolumeSlider() = default;

    float getMeterLevel() const override { return meterLevel; }

    void setMeterLevel(float newLevel)
    {
        newLevel = juce::jlimit(0.0f, 1.0f, newLevel);
        if (std::abs(newLevel - meterLevel) < 0.001f)
            return;

        meterLevel = newLevel;
        repaint();
    }

private:
    float meterLevel = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackVolumeSlider)
};

class AudioSession;

/** Logic-modeled multi-track arrange canvas with waveforms, MIDI previews, dual-tool editing,
    Vocal Take Folders with Quick Swipe Comping, and Timeline Automation overlay. */
class ArrangeTimelineComponent final : public juce::Component,
                                       public juce::TooltipClient,
                                       private juce::ScrollBar::Listener,
                                       private juce::ChangeListener,
                                       private juce::Timer {
public:
    using PrimaryTool = ArrangeTool;
    using SecondaryTool = ArrangeTool;
    enum class RightClickTarget {
        none,
        tempoLane,
        signatureLane,
        ruler,
        takeLane,
        sectionsLane,
        automationPoint,
        flexMarker,
        clip,
        emptyTimeline
    };

    ArrangeTimelineComponent(te::Edit& edit, ProjectController& controller, NormaLookAndFeel& laf);
    ~ArrangeTimelineComponent() override;

    // Callbacks
    std::function<void(int)> onTrackSelected;
    std::function<void(te::Clip*)> onClipDoubleClicked;
    /** A new pattern on this instrument track, at the bar with this beat. */
    std::function<void(te::AudioTrack&, double beat)> onNewPatternRequested;
    std::function<void()> onEditChanged;
    std::function<void()> onTrackValueChanged;
    std::function<void()> onCycleToggleRequested;
    std::function<void(double startBeat, double endBeat, std::optional<bool> enabled)> onCycleRangeChanged;
    std::function<void(int trackIndex, const juce::String& folderId, int takeIndex)> onTakeSelectRequested;
    std::function<void(int trackIndex, const juce::String& folderId, bool expanded)> onTakeFolderExpandRequested;
    std::function<void(int trackIndex, const juce::String& folderId)> onTakeFolderFlattenRequested;
    /** Double-clicking the chord lane or its header opens the chord editor. */
    /** Clicking a comment pin opens the Notes pane on that comment. */
    std::function<void(const juce::String&)> onCommentPinClicked;
    /** A punch locator drag or the selection command asks the host to apply it. */
    std::function<void(double startBeat, double endBeat, std::optional<bool> enabled)>
        onPunchRangeChanged;
    /** Messages the arrange shows to the user, such as a rejected tempo or signature change.
        With no handler set, no message is shown. */
    std::function<void(const juce::String& message)> onNotice;
    /** The + button asks the host to open the New Tracks sheet. When unset the fast
        track-creation popup opens instead. */
    std::function<void()> onNewTracksRequested;
    /** One of the ways to start was chosen on the first screen of an empty song. */
    std::function<void(StartAction action, juce::Component& source)> onStart;
    /** The first screen. It shows while the song has no tracks. */
    StartScreen& getStartScreen() noexcept { return startScreen; }
    /** "Generated Audio from This...": Magenta plays the clip again as a real instrument. */
    std::function<void(te::Clip*)> onGeneratedAudioRequested;
    std::function<void(te::WaveAudioClip*, AudioToMidiMode)> onAudioToMidiRequested;
    std::function<void(te::WaveAudioClip*)> onSongSketchRequested;
    /** A click on the words of a lane note. */
    std::function<void(const LaneNote&, juce::Point<int> screenPosition)> onLaneNoteClicked;
    /** What a player's menu says while bars of its take no longer fit, and what does it. */
    std::function<juce::String(const juce::String& trackId)> getUpdateLabel;
    std::function<void(const juce::String& trackId)> onUpdateParts;
    /** The track menu's Write Part: the player writes its part for that place. */
    std::function<void(te::AudioTrack&, const komites::PartWriter::Place&)> onWritePartRequested;
    /** The track menu's Freeze Track (true) and Unfreeze Track (false). */
    std::function<void(te::AudioTrack&, bool freeze)> onFreezeRequested;
    /** Double-click on a Komites player's header (outside its name): open its dock tab. */
    std::function<void(te::AudioTrack&)> onKomitesPlayerHeaderDoubleClicked;
    /** Hear It in a section's Lead-In menu asks the host to play from this beat. */
    std::function<void(double beat)> onPlayFrom;
    /** The section menu's Rehearse Section item asks the host to start a rehearsal on that marker. */
    std::function<void(int markerId)> onRehearseSection;
    /** A click on a section in the arrangement lane selected it. */
    std::function<void(int markerId)> onSectionSelected;
    /** The section menu's Show Band for This Section item asks the host to open the Sections tab. */
    std::function<void(int markerId)> onShowBandForSection;

    // Public controls / API
    void setSelectedTrackIndex(int index);
    /** Selects a track that Kantus wants seen, and brings it into view. Regions of other tracks are no
        longer selected, so the Inspector is about this track too. */
    void showTrack(int audioTrackIndex);
    int getSelectedTrackIndex() const noexcept { return selectedTrackIndex; }
    int getSelectedSectionId() const noexcept { return selectedSectionId; }
    /** Selects a section from outside the lane (the Sections tab's pills). */
    void selectSection(int markerId);

    /** Komites Live: the controller that knows each player's live pass. The host sets it after
        construction; while it is null a player is drawn from its saved state alone (no pass,
        no voice). The engine service is found through the edit. */
    void setKomitesController(komites::KomitesController* newController);
    void setAudioSession(AudioSession* newSession) noexcept { audioSession = newSession; }
    /** What to say about bars of the Magenta tracks (MagentaParts). */
    void setLaneNotes(std::vector<LaneNote> notes);
    const std::vector<LaneNote>& getLaneNotes() const noexcept { return laneNotes; }
    /** Where a note's words are, in component coordinates; empty while its bars are off screen. */
    juce::Rectangle<int> getLaneNoteLabelBounds(const LaneNote& note) const;
    /** Clips created by the last file drop, in the order they were made. */
    const std::vector<te::EditItemID>& getLastDroppedClipIds() const noexcept { return lastDroppedClipIds; }
    /** What there is to say about the MIDI files of the last import: how many parts, which tempo. */
    const juce::StringArray& getLastImportMessages() const noexcept { return lastImportMessages; }
    /** Scrolls the arrange canvas so the lane for this audio track is visible. */
    void scrollToTrack(int audioTrackIndex);
    juce::String getSelectedTakeFolderId() const noexcept { return selectedTakeFolderId; }
    te::EditItemID getSelectedTakeFolderTrackId() const noexcept { return selectedTakeFolderTrackId; }
    /** True when a take folder (or one of its take lanes) is selected; Delete then removes it. */
    bool hasSelectedTakeFolder() const;
    /** Deletes the selected take lane's take, or the selected folder. False when none is selected. */
    bool deleteSelectedTakeOrFolder();
    void setSelectedTakeFolderId(te::EditItemID trackId, const juce::String& folderId);
    void setTakeMenuPreviewFolderId(te::EditItemID trackId, const juce::String& folderId);
    void prewarmTakeThumbnailsSync();
    /** Fills one clip's waveform thumbnail synchronously before a screenshot (plan 22 item 2H-M01). */
    void prewarmClipThumbnailSync(const juce::File& file);
    bool hasSelectedClips() const noexcept { return !selectedClipIds.empty(); }
    juce::Array<te::Clip*> getSelectedClipsSnapshot() const { return getSelectedClips(); }

    // Canvas probing for headless visual self-tests (component coordinates).
    juce::Rectangle<int> getTimelineCanvasBounds() const noexcept { return timelineBounds; }
    /** The strip of the Sections lane that holds the marker flags; empty while the song shows none. */
    juce::Rectangle<int> getMarkerFlagStripBounds() const noexcept;
    /** A flag's chip in the strip, or a section's block. */
    juce::Rectangle<int> getMarkerChipRect(te::MarkerClip& marker) const;
    /** The Sections lane: the flag strip, when there is one, above the section blocks. */
    juce::Rectangle<int> getArrangementLaneBounds() const noexcept;
    juce::Rectangle<int> getSectionBlocksBounds() const noexcept;
    juce::Rectangle<int> getArrangementHeaderBounds() const noexcept;
    juce::Rectangle<int> getArrangementAddBounds() const noexcept;
    juce::Rectangle<int> getChordLaneBounds() const noexcept;
    juce::Rectangle<int> getTrackLaneBounds(int audioTrackIndex) const noexcept;

    /** Test hook: runs one playback timer tick, as the message thread would (plan 22 item E-01). */
    void runPlaybackTimerTickForTest();
    /** Test hook: the area the last playback tick asked to repaint, in component coordinates. */
    juce::Rectangle<int> getPlayheadRepaintAreaForTest() const noexcept { return lastPlayheadRepaintArea; }
    /** Test hooks for the header widget diff (plan 22 item E-08). */
    int getHeaderWidgetCountForTest() const noexcept { return headerWidgets.size(); }
    juce::StringArray getHeaderWidgetStatesForTest() const;
    /** Test hooks for the throttled live drag (plan 22 item 2H-B08). */
    bool isClipDragWritePendingForTest() const noexcept { return clipDragWritePending; }
    int getClipDragFlushCountForTest() const noexcept { return clipDragTimerFlushes; }

    /** Ruler strip geometry and Autopunch hit testing, exposed for checks. */
    juce::Rectangle<int> getCycleStripBounds() const noexcept;
    juce::Rectangle<int> getPunchStripBounds() const noexcept;
    /** Test hook: the ruler band height (bar + Cycle + optional Autopunch + optional Global lanes). */
    int getRulerHeightForTest() const noexcept;
    juce::Rectangle<int> getHeaderToolbarBoundsForTest() const noexcept { return headerToolbarBounds; }
    juce::Rectangle<int> getTempoLaneBoundsForTest() const { return getTempoLaneBounds(); }
    juce::Rectangle<int> getSignatureLaneBoundsForTest() const { return getSignatureLaneBounds(); }
    juce::Rectangle<int> getPunchRangeRect() const;
    enum class PunchHit { none, body, leftEdge, rightEdge, empty };
    PunchHit hitTestPunchStrip(juce::Point<int> pos) const;
    void setPunchToSelection();
    /** Runs the same range maths as a pointer drag, without a mouse event. */
    bool dragPunchLocatorsForTest(PunchHit hit, double fromBeat, double toBeat);
    /** Centre of a track's name in header host coordinates, for headless probing. */
    juce::Point<int> getTrackNameCentreInHeaderForTest(int audioTrackIndex) const;
    /** Runs the header-row selection a click performs, for headless probing. */
    bool selectHeaderRowForTest(te::Track& track);
    /** The track the last header selection aimed live MIDI at, or an invalid id. */
    te::EditItemID getLiveMidiTargetForTest() const noexcept { return lastLiveMidiTargetId; }
    /** Canvas bounds of one take lane row of a track, for headless probing. */
    juce::Rectangle<int> getTakeLaneBoundsForTest(int audioTrackIndex, int takeIndex) const;
    /** Canvas bounds of the MIDI conductor lane inside a MIDI summing stack. */
    juce::Rectangle<int> getMidiConductorLaneBoundsForTest(te::FolderTrack& stack) const;
    /** The named comp label the take folder header shows, for headless probing. */
    juce::String getTakeFolderCompLabelForTest(te::AudioTrack& track,
                                               const juce::String& folderId) const;
    /** Names the comp segment that starts at segmentIndex and stores the name on the folder state. */
    static bool setTakeFolderCompName(te::AudioTrack& track, const juce::String& folderId,
                                      int segmentIndex, const juce::String& name);
    /** Hit zone of a take folder header inside a folder rectangle, for the 24 px hit target check. */
    juce::Rectangle<int> getTakeFolderHeaderHitBoundsForTest(juce::Rectangle<int> folderRect) const;
    juce::Rectangle<int> getTakeFolderChooserRectForTest(juce::Rectangle<int> headerRect, const ProjectController::TakeFolderInfo& folder) const
    {
        return getTakeFolderChooserRect(headerRect, folder);
    }
    /** Hit zone of the take folder chooser pill inside a folder rectangle, for the 24 px hit target check. */
    juce::Rectangle<int> getTakeFolderChooserHitBoundsForTest(juce::Rectangle<int> folderRect) const;
    /** Hit zone of an automation badge in a lane rectangle, for the 24 px hit target check. */
    juce::Rectangle<int> getAutomationBadgeHitBoundsForTest(juce::Rectangle<int> laneRect) const;
    /** Exact canvas bounds of a clip on a track, for headless probing. */
    juce::Rectangle<int> getClipBoundsInCanvas(const te::Clip& clip, int audioTrackIndex) const;
    juce::Rectangle<int> getEmptyCanvasBounds() const noexcept;
    float getBeatXInCanvas(double beat) const noexcept { return beatToX(beat); }
    double getPixelsPerBeat() const noexcept { return pixelsPerBeat; }
    double getScrollBeats() const noexcept { return scrollBeats; }
    void setViewState(double newPixelsPerBeat, double newScrollBeats);
    /** Scrolls to an absolute beat offset, clamped to the timeline like any other scroll. */
    void setScrollBeats(double newScrollBeats);

    // Flex warp marker geometry and editing (also the arrange mouse path).
    float getFlexMarkerX(const te::WaveAudioClip& clip,
                         juce::Rectangle<int> clipRect,
                         double sourceSeconds) const;
    double getFlexMarkerSourceSecondsAt(const te::WaveAudioClip& clip,
                                        juce::Rectangle<int> clipRect,
                                        int x) const;
    /** Index of the warp marker within the handle zone of pos, or -1. */
    int findFlexMarkerAt(const te::WaveAudioClip& clip,
                         juce::Rectangle<int> clipRect,
                         juce::Point<int> pos) const;
    /** Moves a warp marker to a canvas x. Returns false when the index is bad. */
    bool moveFlexMarkerTo(te::WaveAudioClip& clip,
                          juce::Rectangle<int> clipRect,
                          int markerIndex,
                          int x,
                          bool beginTransaction = true);
    /** Adds a warp marker at a canvas x. Returns its index, or -1. */
    int addFlexMarkerAt(te::WaveAudioClip& clip, juce::Rectangle<int> clipRect, int x);
    bool removeFlexMarker(te::WaveAudioClip& clip, int markerIndex);

    /** Marker selection and inline rename, exposed for headless checks. */
    void setSelectedMarkerIdForTest(int markerId) { selectedMarkerId = markerId; }
    int getSelectedMarkerIdForTest() const noexcept { return selectedMarkerId; }
    int getSelectedSectionIdForTest() const noexcept { return selectedSectionId; }
    void setSelectedSectionIdForTest(int markerId) { selectedSectionId = markerId; repaint(); }
    juce::Rectangle<int> getArrangementSectionBoundsForTest(int markerId) const;
    /** What the lane shows of a section's lead-in, its stop included; empty without one. */
    juce::Rectangle<int> getLeadInBounds(int markerId) const;
    /** What leads into a section, while the mouse is over it in the lane. */
    juce::String getTooltip() override;
    juce::String getTooltipAt(juce::Point<int> position) const;
    juce::PopupMenu buildArrangementSectionMenuForTest(int markerId) const;
    void handleArrangementSectionMenuResultForTest(int markerId, int itemId);
    /** Type chords in the Chords lane: the chord at this beat, or a new row from its bar on. The lane
        comes into sight for it. */
    void beginTypingChords(double beat);
    bool isTypingChords() const noexcept { return chordField != nullptr; }
    juce::TextEditor* getChordFieldForTest() const noexcept { return chordField.get(); }
    /** Writes what the field says. False when that is no row of chords: the field stays then. */
    bool commitChords(bool goOn, bool takeKeyboard = true);
    void leaveChords();
    /** Drops the end of a chord at this beat, up to the next chord. */
    void setChordEnd(te::EditItemID chordId, double endBeat);
    juce::Rectangle<int> getChordAddBounds() const noexcept;

    void beginMarkerRenameForTest(int markerId);
    void commitMarkerRenameForTest(const juce::String& name);
    bool isMarkerRenameActiveForTest() const noexcept { return markerRenameEditor != nullptr; }
    void deleteSelectedMarkerForTest();
    juce::PopupMenu buildMarkerMenuForTest(int markerId) const { return buildMarkerMenu(markerId); }
    void handleMarkerMenuResultForTest(int markerId, double clickBeat, int itemId) { handleMarkerMenuResult(markerId, clickBeat, itemId); }

    /** Comment pins at the top of the canvas, reloaded from comments.jsonl. */
    void refreshComments();
    void setCommentsFile(const juce::File& file);
    /** Shows or hides the review-comment pins; turning them back on reloads them. */
    void setCommentPinsShown(bool shown);
    int getCommentPinCount() const noexcept { return static_cast<int>(commentPins.size()); }
    juce::Rectangle<int> getCommentPinRect(const juce::String& commentId) const;
    juce::String findCommentPinAt(juce::Point<int> pos) const;
    bool activateCommentPinForTest(const juce::String& commentId);
    /** Reveals a comment anchor: scrolls, moves the playhead and selects its clip. */
    void revealCommentAnchor(double startBeat, const juce::String& clipId);
    bool isClipSelectedForTest(te::EditItemID id) const noexcept { return isClipSelected(id); }

    void setAutomationVisible(bool visible);
    bool isAutomationVisible() const noexcept { return automationVisible; }

    enum class AutomationScope {
        track,
        region
    };

    void setAutomationScope(AutomationScope scope);
    AutomationScope getAutomationScope() const noexcept { return automationScope; }
    /** Header parameter picker, keyed per track in "kantusActiveAutoParamId". */
    void setActiveAutomationParameterForTrack(te::Track& track, const juce::String& paramId);
    juce::String getActiveAutomationParameterIdForTrack(te::Track& track) const;
    juce::PopupMenu buildAutomationParameterMenuForTest(te::Track& track) const { return buildAutomationParameterMenu(track); }
    juce::String getCatchButtonTooltipForTest() { return catchBtn.getTooltip(); }
    juce::String getCatchButtonLabelForTest() const { return catchBtn.getButtonText(); }
    juce::String getDragModeButtonLabelForTest() const { return dragModeBtn.getButtonText(); }
    juce::String getSnapButtonLabelForTest() const { return snapBtn.getButtonText(); }
    int getTrackRowHeightForTest() const noexcept { return trackRowHeight; }
    void setTrackRowHeightForTest(int height);
    juce::Rectangle<int> getTrackHeaderFaderBoundsForTest(int widgetIndex) const;
    bool isTrackHeaderFaderVisibleForTest(int widgetIndex) const;
    juce::Slider& getTrackHeaderFaderForTest(int widgetIndex) { return headerWidgets.getUnchecked(widgetIndex)->volumeSlider; }
    juce::String getAutomationButtonNameForTest() const { return automationBtn.getName(); }
    juce::String getAutomationButtonTooltipForTest() { return automationBtn.getTooltip(); }
    juce::String getPrimaryToolTooltipForTest() { return primaryToolBtn != nullptr ? primaryToolBtn->getTooltip() : juce::String(); }
    juce::String getTrackMuteTooltipForTest(te::EditItemID trackId);
    juce::String getTrackTypeBadgeForTest(const te::Track& track) const;
    /** Komites Live seams: the accent stripe colour, the role glyphs and style line the header
        meta row draws, the state word for a track, and whether a capturing pass would draw. */
    std::uint32_t getTrackAccentColorForTest(const te::Track& track) const;
    juce::StringArray getTrackRoleGlyphsForTest(const te::Track& track);
    /** Where "Silent" stands in a player's lane: in each section it rests in, unless a region is there. */
    std::vector<juce::Rectangle<int>> getSilentLabelBounds(te::AudioTrack& track, juce::Rectangle<int> laneRect) const;
    juce::String getTrackStyleLineForTest(const te::Track& track);
    komites::ui::Badge getTrackStateBadgeForTest(const te::Track& track);
    /** Null on a track that is not Magenta's: that one has the I button. */
    LiveSwitch* getLiveSwitchForTest(const te::Track& track) const;
    bool wouldDrawCapturingPassForTest(const te::Track& track);
    /** Re-reads every player's facts now, as the timer does about four times a second. */
    void refreshKomitesFactsForTest();
    /** P4 hooks: draw the live record block and a capturing pass for fixed beats, and stage a
        pass on a player's facts, so the cached labels and paths can be checked headlessly. */
    void paintLiveRecordingClipForTest(juce::Graphics& g,
                                       te::AudioTrack& track,
                                       juce::Rectangle<int> laneRect,
                                       double startBeat,
                                       double nowBeat);
    void setKomitesCapturingPassForTest(te::AudioTrack& track, bool active,
                                        double startSeconds, int takeNumber);
    void paintKomitesCapturingPassForTest(juce::Graphics& g,
                                          te::AudioTrack& track,
                                          juce::Rectangle<int> laneRect,
                                          double startBeat,
                                          double nowBeat);
    /** P4: the narrow record strip the last timer tick asked to repaint. */
    juce::Rectangle<int> getRecordStripRepaintAreaForTest() const noexcept
    {
        return lastRecordStripRepaintArea;
    }
    /** P4: drives the record-strip timer path without an input device. */
    void setRecordRepaintStateForTest(bool active, double startBeat);
    juce::String getAutomationModePillTextForTest(te::Track& track) const;
    juce::String getAutomationModeTooltipForTest(te::Track& track) const;
    juce::String getAutomationScopePillTextForTest() const;
    juce::String getAutomationScopeTooltipForTest() const;
    juce::String getTrackTypeBadgeTooltipForTest(const te::Track& track) const;
    juce::String getDragModeTooltipForTest() { return dragModeBtn.getTooltip(); }
    /** Centre of the first audio track row's automation mode pill, or of its scope pill. */
    juce::Point<int> getAutomationPillCentreForTest(bool scopePill) const;
    juce::String getHeaderTooltipAtForTest(juce::Point<int> pos) { return headerTooltipAt(pos); }
    juce::String getShortcutLabelForTest(const juce::String& text, const juce::String& commandId) const
    {
        return withShortcutHint(text, commandId);
    }

    /** Supplies the shortcut text shown in menus and tooltips, looked up by command id. An empty
        result or an unset provider shows no hint. MainComponent wires the command registry to it. */
    using ShortcutTextProvider = std::function<juce::String(const juce::String& commandId)>;
    void setShortcutTextProvider(ShortcutTextProvider provider);

    /** Non-focus-stealing agent highlight, painted above every lane. */
    void setUiHighlightOverlay(bool active, const juce::String& trackId,
                               double startBeat, double endBeat, const juce::String& label);

    /** The regions and take folders Auris's last request made or changed: they get a magenta edge
        and a word in the corner. */
    void setAurisMarks(std::map<juce::String, RegionMark> marks);
    const std::map<juce::String, RegionMark>& getAurisMarks() const noexcept { return aurisMarks; }
    /** Cycles these beats and turns the cycle on. */
    void setCycleRange(double startBeat, double endBeat);

    RightClickTarget classifyRightClickTarget(juce::Point<int> pos) const;
    float getTrackVolumeSliderPos(te::Track& track) const;
    bool setTrackVolumeSliderPos(te::Track& track, float sliderPos);
    bool beginInlineRenameSelectedTrack();
    bool isInlineRenameActive() const noexcept { return renameEditor != nullptr; }

    static bool isSupportedAudioDropExtension(const juce::String& ext);
    static bool isSupportedMidiDropExtension(const juce::String& ext);
    static bool isSupportedDropExtension(const juce::String& ext);

    /** Drops audio or MIDI files at a point in this component, creating tracks when the target does not fit.
        Returns the number of files accepted. */
    /** The track whose lane is at this point of the view, or null below the last one. */
    te::Track* getTrackAt(juce::Point<int> positionInThis) const;
    int handleFileDrop(const juce::StringArray& files, juce::Point<int> positionInThis);
    /** As above, and fills failedFiles with the full paths of files that could not be imported. */
    int handleFileDrop(const juce::StringArray& files,
                       juce::Point<int> positionInThis,
                       juce::StringArray& failedFiles);
    /** Imports audio or MIDI files at a beat. The first file goes to targetTrack when its kind fits;
        every other file gets a track of its own. Fills failedFiles like handleFileDrop. */
    int importFiles(const juce::StringArray& files,
                    te::Track* targetTrack,
                    double beat,
                    juce::StringArray& failedFiles);

    void setPrimaryTool(PrimaryTool tool);
    PrimaryTool getPrimaryTool() const noexcept { return primaryTool; }
    void setSecondaryTool(SecondaryTool tool);
    SecondaryTool getSecondaryTool() const noexcept { return secondaryTool; }

    /** Opens the Logic-style tool menu at the pointer, or below the toolbar button. */
    void showToolMenu(bool secondary = false);
    /** Applies a tool menu choice by menu id (1 to 9) for headless checks. */
    bool selectToolForMenuTest(bool secondary, int menuId);

    /**
        Applies a tool at a canvas point exactly as a click would. Exposed for
        headless checks; returns true when the tool consumed the click.
    */
    bool applyToolAtForTest(ArrangeTool tool, juce::Point<int> pos, bool ignoreSnap = false);
    /** Applies a fade drag from a start beat to an end beat in one undo step. Both ends snap as a drag does. */
    bool dragFadeForTest(te::Clip& clip, bool fadeIn, double startBeat, double endBeat);
    /** Ends a body move of one region the way a mouse drag does, then applies the drag mode policy. */
    bool dragClipForTest(te::Clip& clip, double newStartBeat);
    /** Removes the automation point drawn at a beat and normalized value on a lane, as a double-click does. */
    bool removeAutomationPointAtForTest(te::Track& track, double beat, float normalizedValue);
    /** Menu of the take folder a take lane belongs to: each take, then expand or collapse and flatten. */
    juce::PopupMenu buildTakeLaneMenuForTest(te::AudioTrack& track, const juce::String& folderId) const;
    /** True when the scissors split line would be drawn with the pointer at pos under the current tool. */
    bool isScissorsLineShowingForTest(juce::Point<int> pos, const juce::ModifierKeys& mods = {});
    /** Runs the tempo point removal the point menu runs, so a rejected removal can be checked. */
    void removeTempoPointForTest(int index);
    /** Sets the marquee range a marquee drag leaves behind on a track. */
    void setMarqueeRangeForTest(te::EditItemID trackId, double startBeat, double endBeat);
    /** Sets a multi-track marquee range spanning [topTrackIdx, bottomTrackIdx]. */
    void setMarqueeRangeMultiTrackForTest(int topTrackIdx, int bottomTrackIdx, double startBeat, double endBeat);
    bool hasMarqueeSelectionForTest() const noexcept { return hasMarqueeRange; }
    std::pair<double, double> getMarqueeRangeBeatsForTest() const noexcept { return { marqueeStartBeat, marqueeEndBeat }; }
    /** Display name of an arrange tool for menus and tooltips, such as "Glue Tool" for join. */
    static juce::String toolDisplayName(ArrangeTool tool);

    /** Drag mode policy for clip moves, persisted in the Edit state. */
    void setDragModePolicy(DragModePolicy policy);
    DragModePolicy getDragModePolicy() const;
    void showDragModeMenu();

    /** Snap grid division in beats: 4.0 = Bar, 1.0 = Beat, 0.25 = 1/16, 0.0 = Off. */
    void setSnapDivisionBeats(double beats);
    double getSnapDivisionBeats() const noexcept { return snapDivisionBeats; }

    /** Logic-style snap division, persisted in the Edit state. */
    void setSnapDivision(SnapDivision division, bool relative = true);
    SnapDivision getSnapDivision() const noexcept { return snapDivision; }
    bool isSnapRelative() const noexcept { return snapRelative; }
    /** Current effective division after Smart zoom adaptation. */
    double getEffectiveSnapBeats() const noexcept;
    double snapBeatForTest(double beat) const { return snapBeat(beat, false); }
    double snapDeltaForTest(double delta, double anchorBeat = 0.0) const
    {
        return snapDeltaBeats(delta, false, anchorBeat);
    }

    /** Catch Playhead follows the transport during playback when enabled. */
    void setCatchPlayhead(bool enabled);
    bool isCatchPlayheadEnabled() const noexcept { return catchPlayhead; }

    /** Toggles the marker, chord, signature and tempo lanes without an undo step. */
    void toggleGlobalTracks();
    bool areGlobalTracksVisible() const noexcept;
    /** Opens the New Tracks sheet when the host provides one, else the fast track menu. */
    void requestNewTracks();
    void placeStartScreen();
    /** Copies the selected track's type, plugin chain, sends and colour below it, without clips. */
    void duplicateSelectedTrackSettings();
    /** Selects the track or moves the playhead/cycle to the bar an agent pill names. */
    void highlightTargetForAgent(const juce::String& target);

    void cancelActiveDrag();
    void zoomToSelection();
    void showWholeSong();
    /** The recording a track's own menu works on: the selected one, the one at the playhead, or its last. */
    te::WaveAudioClip* findPrimaryWaveClipOnTrack(const te::AudioTrack& track) const;
    void splitAtPlayhead();
    void refreshFromEdit();
    void syncTrackControlsFromEdit();
    void setTrackInputPeak(int trackIndex, float peak);
    void updateTrackInputPeaks(const AudioSession& session,
                               const std::array<float, 32>& hwInPeaks,
                               const std::array<bool, 32>& hwInClipped);
    void setEdit(te::Edit& newEdit);

    /** Tempo and signature lane support (add, move, delete change points). */
    void addTempoChangeAtPlayhead();
    void addSignatureChangeAtPlayhead();

    // Logic Pro editing & menu commands
    void copySelection();
    void cutSelection();
    void pasteAtPlayhead();
    void duplicateSelection();
    void repeatSelection();
    void deleteSelection();
    void selectAllClips();
    /** Selects one clip by id, the same state a single click leaves behind. */
    void selectSingleClip(te::EditItemID clipId);
    void toggleLoopSelection();
    void toggleMuteSelection();
    void joinSelection();
    void setCycleToSelection();
    void applyPunchRangeBeats(double startBeat, double endBeat, std::optional<bool> enabled);
    void beginPunchDrag(PunchHit hit, double atBeat);
    void finishPunchDrag();
    void nudgeSelection(double beats);
    void stepPlayheadByBars(int barDelta);
    /** False while recording, when the playhead stays where it is. */
    bool movePlayhead(double beat);
    void zoomHorizontal(double factor);
    void zoomVertical(int pxDelta);
    void toggleSelectedTrackMute();
    void toggleSelectedTrackSolo();

    // juce::Component overrides
    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void lookAndFeelChanged() override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;

private:
    enum class RowKind { audioTrack, folderStack, midiConductor, takeLane, arrangementLane, chordLane };

    struct DisplayRow {
        RowKind kind = RowKind::audioTrack;
        te::EditItemID trackId;
        juce::String takeFolderId;
        int audioTrackIndex = -1;
        int takeIndex = -1;
        int depth = 0;
        int yTop = 0;
        int height = 0;
    };

    /** Rows that carry clips: normal audio/instrument tracks and a MIDI conductor. */
    static bool rowHasClips(const DisplayRow& row) noexcept
    {
        return row.kind == RowKind::audioTrack || row.kind == RowKind::midiConductor;
    }

    class DisclosureButton;

    struct HeaderWidgets {
        te::EditItemID trackId;
        bool isFolder = false;
        juce::TextButton recordBtn { "R" };
        juce::TextButton monitorBtn { "I" };
        juce::TextButton muteBtn { "M" };
        juce::TextButton soloBtn { "S" };
        std::unique_ptr<DisclosureButton> discloseBtn;
        std::unique_ptr<LiveSwitch> liveSwitch; ///< on a Magenta track, in place of I
        TrackVolumeSlider volumeSlider;
        AutomationDrag automationDrag;

        // Cached control state to avoid redundant JUCE widget updates in timerCallback
        bool syncedOnce = false;
        bool cachedMuted = false;
        bool cachedSolo = false;
        bool cachedArmed = false;
        bool cachedMonitoring = false;
        bool cachedFrozen = false;
        bool cachedExpanded = false;
        bool cachedHasTakes = false;
        float cachedVolumePos = -1.0f;
    };

    struct TrackMeterBinding {
        te::EditItemID trackId;
        juce::WeakReference<te::LevelMeasurer> measurer;
        std::unique_ptr<te::LevelMeasurer::Client> client;
        float peakL = 0.0f;
        float peakR = 0.0f;
        float inputPeak = 0.0f;
    };

    class HeaderHostComponent final : public juce::Component,
                                      public juce::TooltipClient {
    public:
        explicit HeaderHostComponent(ArrangeTimelineComponent& ownerRef) : owner(ownerRef) {}
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& event) override;
        void mouseDoubleClick(const juce::MouseEvent& event) override;
        juce::String getTooltip() override;

    private:
        ArrangeTimelineComponent& owner;
    };

    enum class DragMode {
        none,
        scrubPlayhead,
        cycleCreate,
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
        automationPoint,
        flexMarker,
        tempoLaneMove,
        signatureLaneMove,
        arrangementBoundary,
        chordEnd,
        arrangementSection,
        markerMove,
        punchCreate,
        punchMove,
        punchResizeLeft,
        punchResizeRight
    };

    enum class HoverTarget {
        none,
        rulerCycleStripEmpty,
        rulerCycleBody,
        rulerCycleLeft,
        rulerCycleRight,
        rulerPunchStripEmpty,
        rulerPunchBody,
        rulerPunchLeft,
        rulerPunchRight,
        rulerScrub,
        clipBody,
        clipTrimLeft,
        clipTrimRight,
        clipFadeIn,
        clipFadeOut,
        clipLoop,
        takeFolderHeader,
        takeFolderChooser,
        takeLane,
        automationNode,
        automationLine,
        flexMarker,
        marqueeTool,
        scissorsTool
    };

    struct InitialClipDragState {
        te::EditItemID clipId;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        double offsetSeconds = 0.0;
        double fadeInSeconds = 0.0;
        double fadeOutSeconds = 0.0;
        int audioTrackIndex = -1;
        bool wasLooping = false;
        double loopStartBeats = 0.0;
        double loopLengthBeats = 0.0;
        double loopStartSeconds = 0.0;
        double loopLengthSeconds = 0.0;
    };

    // Coordinate helpers
    float beatToX(double beat) const noexcept;
    double xToBeat(float x) const noexcept;
    double snapBeat(double beat, bool ignoreSnap = false) const noexcept;
    double snapDeltaBeats(double delta, bool ignoreSnap = false, double anchorBeat = 0.0) const noexcept;
    double getTotalTimelineBeats() const;
    int getTotalContentHeight() const noexcept;
    double getTimeSigBeatsPerBar() const;
    CycleStripModel::Geometry makeCycleStripGeometry() const noexcept;
    CycleStripModel::CycleState currentCycleState() const;
    void applyCycleRangeBeats(double startBeat, double endBeat, std::optional<bool> enabled);
    void paintAurisMark(juce::Graphics& g, const juce::String& regionId, juce::Rectangle<int> regionRect) const;
    void requestCycleToggle();

    // Row, widget & meter management
    void rebuildRows();
    void rebuildHeaderWidgets();
    void layoutHeaderWidgets();
    void syncHeaderControlStates(bool force = false);
    /** One widget's state from its track, shared by the full sync and the diff (item E-08). */
    void syncHeaderControlState(HeaderWidgets& widget, bool force);
    void syncHeaderControlState(HeaderWidgets& widget, te::Track* track, bool force);
    /** Resets every displayed field of a widget from its track (plan 22 item E-08). */
    void updateHeaderWidgetFromTrack(HeaderWidgets& w);
    void rebuildTrackMeterBindings();
    void detachAllTrackMeters();
    void updateScrollBars();
    void updateSnapButtonLabel();
    void updateCatchButtonTooltip();
    /** Sets the colours of child controls that are painted with explicit colours. */
    void applyThemeColours();
    void updateDragModeButtonLabel();
    void notifyTrackValueChanged();

    // Menus & clip insertion
    void showAddTrackMenu();
    void showSnapMenu();
    void showTrackContextMenu(te::Track& track, juce::Point<int> screenPos);
    void showClipContextMenu(te::Clip& clip, juce::Point<int> screenPos);
    /** What Kantus can make from a recording: the same entries wherever one is right-clicked. */
    static void addRecordingItems(juce::PopupMenu& menu, bool hasRecording);
    /** Runs one of them. False when the choice was something else. */
    bool useRecording(int menuResult, te::WaveAudioClip* recording);
    /** The region that plays a recording with takes: the take in use, or whichever is there. */
    te::WaveAudioClip* findPlayingTake(const te::AudioTrack& track, const ProjectController::TakeFolderInfo& folder) const;
    void showEmptyTimelineContextMenu(te::AudioTrack* track, double clickBeat, juce::Point<int> screenPos);
    void showRulerContextMenu(juce::Point<int> screenPos);
    /** The menu of a flag, or of an empty place in the Sections lane when markerId is 0. */
    juce::PopupMenu buildMarkerMenu(int markerId) const;
    void paintSongVolume(juce::Graphics& g, juce::Rectangle<int> laneRect);
    void removeSongVolumeCurve();
    void handleMarkerMenuResult(int markerId, double clickBeat, int itemId);
    void showMarkerMenu(int markerId, double clickBeat, juce::Point<int> screenPos);
    void addMarkerFlagAt(double beat);
    void goToMarker(int markerId);
    void cycleMarker(int markerId);
    te::MarkerClip* findMarkerFlagAt(juce::Point<int> pos) const;
    /** The height of the sections, the flags above them left out. */
    bool isOnSectionBlocks(int y) const noexcept;
    /** Where the dragged flag would land: it keeps the distance to the pointer it was picked up with. */
    double markerDragTargetBeat() const;
    void insertBlankMidiRegionOnTrack(te::AudioTrack& track, double startBeat);
    void launchImportAudioChooser(te::EditItemID targetTrackId, double insertBeat);
    bool applyToolAt(ArrangeTool tool, juce::Point<int> pos, bool ignoreSnap);
    void applyFadeDrag(te::Clip& clip, bool fadeIn, double seconds);

    // Track state & safety helpers
    bool isTrackArmed(const te::AudioTrack& track) const;
    void setTrackArmed(te::AudioTrack& track, bool armed);
    bool isTrackMonitoring(const te::AudioTrack& track) const;
    void setTrackMonitoring(te::AudioTrack& track, bool monitoring);
    bool canClipMoveToTrack(const te::Clip& clip, const te::AudioTrack& dstTrack) const;
    /** Fits these beats in the window. */
    void showBeats(double minBeat, double maxBeat);
    juce::Rectangle<int> getTrackTitleRect(const DisplayRow& row) const;
    void clearMarqueeRange() noexcept;
    std::vector<te::AudioTrack*> getMarqueeTracks() const;
    bool isTrackInMarquee(int audioTrackIdx, te::EditItemID trackId) const noexcept;
    /** With splitTakes, take folders become folders of their own there. Without, only the clips they
        play through are cut, and the caller makes the folder whole again. */
    juce::Array<te::Clip*> sliceMarqueeRangeClips(const juce::String& transactionName, bool splitTakes = false);
    // Inline track rename
    void beginInlineRename(te::Track& track, juce::Rectangle<int> titleRectInHeaderHost);
    void commitInlineRename(bool apply);

    // Painting helpers
    void paintTopToolbarAndRuler(juce::Graphics& g);
    void paintTempoAndSignatureLanes(juce::Graphics& g,
                                     juce::Rectangle<int> tempoLane,
                                     juce::Rectangle<int> signatureLane);
    void paintTrackHeaders(juce::Graphics& g);    void paintTimelineCanvas(juce::Graphics& g);
    void paintTrackLaneBackground(juce::Graphics& g,
                                  const DisplayRow& row,
                                  juce::Rectangle<int> laneRect);
    void paintTrackLaneDivider(juce::Graphics& g, juce::Rectangle<int> laneRect);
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
                       const juce::String& folderId,
                       int takeIndex,
                       juce::Rectangle<int> laneRect);
    void paintMarkerFlags(juce::Graphics& g, juce::Rectangle<int> laneRect);
    void paintArrangementLane(juce::Graphics& g, juce::Rectangle<int> laneRect);
    juce::Rectangle<int> getArrangementSectionRect(double startBeat, double endBeat) const;
    int findArrangementSectionAt(juce::Point<int> pos) const;
    /** The section whose start is under the pointer, or 0. */
    int findArrangementBoundaryNear(juce::Point<int> pos) const;
    /** The last section when its end is under the pointer, or 0. */
    int findLastSectionEndNear(juce::Point<int> pos) const;
    juce::PopupMenu buildArrangementSectionMenu(int markerId) const;
    void handleArrangementSectionMenuResult(int markerId, int itemId);
    void setEnergyForAllPlayers(int markerId, int energy);
    void deleteArrangementSection(int markerId);
    void updateArrangementSectionDropTarget(int pointerX);
    void beginMarkerRenameAt(int markerId, juce::Rectangle<int> bounds);
    void paintCommentPins(juce::Graphics& g);
    void paintChordLane(juce::Graphics& g, juce::Rectangle<int> laneRect);
    void paintMidiSequenceBars(juce::Graphics& g,
                               const te::MidiList& list,
                               double seqOriginBeat,
                               double visibleStartBeat,
                               double visibleEndBeat,
                               juce::Rectangle<int> body,
                               juce::Colour noteCol) const;
    /** One take's cached MidiList, rebuilt only when the sequence tree's fingerprint changes. */
    te::MidiList* takeMidiListForPaint(const te::AudioTrack& track,
                                       const juce::String& folderId,
                                       int takeIndex,
                                       const juce::ValueTree& sequence);
    static std::uint64_t midiSequenceFingerprint(const juce::ValueTree& sequence);
    /** Draws the live record block for a start and playhead beat; the label and header path cache. */
    void paintLiveRecordingClipBlock(juce::Graphics& g,
                                     te::AudioTrack& track,
                                     juce::Rectangle<int> laneRect,
                                     double startBeat,
                                     double nowBeat);
    /** Draws a Komites capturing pass for a start and playhead beat, with a cached gradient,
        font and take label. */
    void paintKomitesCapturingPassBlock(juce::Graphics& g,
                                        te::AudioTrack& track,
                                        juce::Rectangle<int> laneRect,
                                        double startBeat,
                                        double nowBeat);
    /** Trim, fade and automation drags share the clip-drag write throttle. */
    bool isClipEditDragMode(DragMode mode) const noexcept;
    void applyClipEditDrag(DragMode mode, juce::Point<int> pos,
                           const juce::ModifierKeys& mods, bool force);
    juce::Rectangle<int> laneRectForTrackId(te::EditItemID trackId) const;
    void repaintActiveClipLane();
    juce::String resolveTargetFolderIdForTrack(const te::AudioTrack& track) const;
    juce::Rectangle<int> getTakeFolderRect(const ProjectController::TakeFolderInfo& folder,
                                           juce::Rectangle<int> laneRect) const;
    juce::Rectangle<int> getTakeFolderHeaderRect(juce::Rectangle<int> folderRect) const;
    /** The take in use, as its folder's box names it. */
    static juce::String takeFolderChooserText(const ProjectController::TakeFolderInfo& folder);
    /** Hit zone of a take folder header: the 24 px minimum, ending where the folder body starts. */
    juce::Rectangle<int> getTakeFolderHeaderHitRect(juce::Rectangle<int> folderRect) const;
    /** Hit zone of the chooser pill: its drawn width, spanning the full header hit height. */
    juce::Rectangle<int> getTakeFolderChooserHitRect(juce::Rectangle<int> folderRect,
                                                     const ProjectController::TakeFolderInfo& folder) const;
    juce::Rectangle<int> getTakeFolderDisclosureRect(juce::Rectangle<int> headerRect) const;
    juce::Rectangle<int> getTakeFolderChooserRect(juce::Rectangle<int> headerRect,
                                                  const ProjectController::TakeFolderInfo& folder) const;
    juce::PopupMenu buildTakeFolderMenu(const ProjectController::TakeFolderInfo& folder) const;
    /** The folder state tree for one take folder id, or an invalid tree. */
    static juce::ValueTree findTakeFolderState(const te::AudioTrack& track,
                                               const juce::String& folderId);
    /** The stored or default name of one comp segment ("Comp 1", "Comp 2", ...). */
    static juce::String storedCompName(const te::AudioTrack& track, const juce::String& folderId,
                                       int segmentIndex);
    /** Header meta label for a take folder: the active comp name and its take count. */
    juce::String takeFolderCompLabel(const te::AudioTrack& track,
                                     const ProjectController::TakeFolderInfo& folder) const;
    /** Collapsed state of a track stack, kept on the track state as a non-undoable property. */
    bool isStackCollapsed(const te::Track& track) const;
    void setStackCollapsed(te::Track& track, bool collapsed);
    void showTakeFolderChooserMenu(te::AudioTrack& track,
                                   const ProjectController::TakeFolderInfo& folder,
                                   juce::Point<int> screenPos);
    void beginCompRename(te::AudioTrack& track,
                         const ProjectController::TakeFolderInfo& folder,
                         int segmentIndex,
                         juce::Point<int> screenPos);
    void commitCompRename(bool apply);
    void paintLiveRecordingClip(juce::Graphics& g,
                                te::AudioTrack& track,
                                juce::Rectangle<int> laneRect);
    void paintAutomationOverlay(juce::Graphics& g,
                                te::Track& track,
                                juce::Rectangle<int> laneRect);
    void paintDisclosureGlyph(juce::Graphics& g, juce::Rectangle<float> area, bool expanded, juce::Colour col) const;

    // Hit testing & hover
    const DisplayRow* findRowAtTimelineY(int yInTimelineComponent) const noexcept;
    const DisplayRow* findRowAtHeaderY(int yInHeaderHost) const noexcept;
    te::Clip* findClipAt(juce::Point<int> pos, const DisplayRow& row, juce::Rectangle<int>& outClipRect) const;
    std::optional<ProjectController::TakeFolderInfo> findTakeFolderAt(juce::Point<int> pos, const DisplayRow& row) const;
    te::EditItemID findTakeClipAt(juce::Point<int> pos, const DisplayRow& row) const;
    juce::Rectangle<int> getClipRect(const te::Clip& clip, juce::Rectangle<int> laneRect) const;
    bool isClipSelected(te::EditItemID id) const noexcept;
    void setSingleClipSelection(te::EditItemID id);
    void clearClipSelection();
    juce::Array<te::Clip*> getSelectedClips() const;
    /** What stands in a region until its waveform is read: a line, and a word when its file is gone. */
    void paintWithoutWaveform(juce::Graphics& g, juce::Rectangle<int> area, const juce::File& file, juce::Colour line);
    juce::AudioThumbnail* getOrCreateThumbnail(const juce::File& file, bool startAsyncLoad = true);
    te::VolumeAndPanPlugin* getTrackVolumePlugin(te::Track& track) const;
    void updateHoverAndCursor(juce::Point<int> pos, const juce::ModifierKeys& mods);

    /** Moves every clip of the active drag to the pointer; `force` writes the final position
        on mouse up regardless of the live-drag throttle (plan 22 item E-09). */
    void applyClipMoveDrag(juce::Point<int> pos, const juce::ModifierKeys& mods, bool force);

    /** Records one playback repaint request in the perf counters and asks JUCE for it
        (plan 22 item E-01). */
    void requestPlaybackRepaint();
    /** Like requestPlaybackRepaint, but only for the given area (plan 22 item E-02). */
    void requestPlaybackRepaintArea(juce::Rectangle<int> area);
    /** Repaints the old and new playhead strips plus the ruler band they cross. */
    void repaintPlayheadStrips();
    /** The vertical band the playhead covers: lower ruler band through the canvas bottom. */
    juce::Rectangle<int> playheadRepaintSpan() const;
    /** The strip a playhead at this x covers, with an antialias margin on each side. */
    juce::Rectangle<int> playheadStripAtX(float x) const;

    // Header host mouse forwarding
    void selectHeaderRow(const DisplayRow& row);
    void handleHeaderMouseDown(const juce::MouseEvent& event);
    void handleHeaderMouseDoubleClick(const juce::MouseEvent& event);

    // Tempo / signature lanes
    bool isAutopunchStripVisible() const noexcept;
    juce::Rectangle<int> getTempoLaneBounds() const;
    juce::Rectangle<int> getSignatureLaneBounds() const;
    int hitTestTempoPoint(juce::Point<int> pos) const;
    int hitTestSignaturePoint(juce::Point<int> pos) const;
    bool handleTempoLaneMouseDown(const juce::MouseEvent& event);
    void handleTempoLaneDoubleClick(const juce::MouseEvent& event);
    void showTempoPointMenu(int index, juce::Point<int> screenPos);
    void removeTempoPointAt(int index);
    void showSignaturePointMenu(int index, juce::Point<int> screenPos);
    void showMapLaneMenu(bool tempoLane, double beat, juce::Point<int> screenPos);
    void beginMapValueEdit(bool tempo, int index, juce::Rectangle<int> anchor);
    /** The field over the lane: for the change with that index, or for a new one at the beat when it is -1. */
    void openMapValueField(bool tempo, int index, double beat, const juce::String& text, juce::Rectangle<int> anchor);
    void commitMapValueEdit(bool apply, bool pressedReturn = false);
    void addTempoChangeAtBeat(double beat);
    void addSignatureChangeAtBeat(double beat);

    // Automation hit testing
    int hitTestAutomationPoint(te::AutomationCurve& curve,
                               const te::AutomatableParameter& parameter,
                               juce::Rectangle<int> laneRect,
                               juce::Point<int> pos) const;
    /** Region scope: finds the clip-local point that paintAutomationOverlay draws under pos. */
    bool findRegionAutomationPointAt(te::Track& track,
                                     const te::AutomatableParameter& parameter,
                                     juce::Rectangle<int> laneRect,
                                     juce::Point<int> pos,
                                     te::Clip*& clipOut,
                                     int& indexOut) const;
    /** In the automation view the name strip of a region and of a recording with takes still belongs
        to the region; the rest of the lane belongs to the curve. */
    bool isRegionNameAt(const DisplayRow& row, juce::Rectangle<int> laneRect, juce::Point<int> pos) const;
    /** True when pos hits an automation point of the active parameter in the current scope. */
    bool isAutomationPointAt(te::Track& track,
                             te::AutomatableParameter& parameter,
                             juce::Rectangle<int> laneRect,
                             juce::Point<int> pos) const;
    /** Removes the point under pos in the current scope. Track scope edits the track curve,
        region scope edits the clip curve. Returns false when no point is under pos. */
    bool removeAutomationPointAt(te::Track& track,
                                 te::AutomatableParameter& parameter,
                                 juce::Rectangle<int> laneRect,
                                 juce::Point<int> pos);
    /** Region scope: adds a clip-local point at an absolute beat, as one undo step. */
    void addRegionAutomationPoint(te::Clip& clip,
                                  te::AutomatableParameter& parameter,
                                  double absoluteBeat,
                                  float normalizedValue);
    /** Applies the drag mode policy to a single region that a body move has just placed. */
    void applyDragModeAfterMove(te::EditItemID clipId, te::Track* originalTrack);
    /** Clears the marker selection so that Delete acts on regions again. */
    void clearMarkerSelection();
    float evaluateAutomationYAt(const te::AutomationCurve& curve,
                                te::AutomatableParameter& parameter,
                                double beat,
                                juce::Rectangle<int> laneRect) const;
    int getAutomationModePillWidth() const;
    juce::Rectangle<int> getAutomationModePillBounds(juce::Rectangle<int> rowRect) const;
    juce::Rectangle<int> getAutomationScopePillBounds(juce::Rectangle<int> rowRect) const;
    juce::Rectangle<int> getAutomationBadgeBounds(juce::Rectangle<int> laneRect) const;
    juce::Rectangle<int> getAutomationBadgeHitBounds(juce::Rectangle<int> laneRect) const;
    juce::Rectangle<int> getTrackBadgeBounds(juce::Rectangle<int> rowRect) const;
    /** Tooltip for the automation pills, the track type badge and the header row under a point in the header host. */
    juce::String headerTooltipAt(juce::Point<int> pos);
    juce::String shortcutHint(const juce::String& commandId) const;
    juce::String withShortcutHint(const juce::String& text, const juce::String& commandId) const;
    void updateShortcutTooltips();
    juce::String primaryToolTooltip() const;
    int primaryToolWidth() const;
    juce::String secondaryToolTooltip() const;
    void showAutomationParameterMenu(te::Track& track, juce::Point<int> screenPos);
    juce::PopupMenu buildAutomationParameterMenu(te::Track& track) const;
    int getAutomationScopePillWidth() const;
    void paintUiHighlight(juce::Graphics& g);
    float yToNormalizedAutomation(float y, juce::Rectangle<int> laneRect) const noexcept;
    float normalizedAutomationToY(float value, juce::Rectangle<int> laneRect) const noexcept;

    // Listeners & timer
    void scrollBarMoved(juce::ScrollBar* bar, double newRangeStart) override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void timerCallback() override;

    te::Edit* edit = nullptr;
    ProjectController* controller = nullptr;
    AudioSession* audioSession = nullptr;
    std::vector<te::EditItemID> lastDroppedClipIds;
    juce::StringArray lastImportMessages;
    NormaLookAndFeel& laf;

    // Top-left toolbar controls
    juce::TextButton addTrackBtn { "+ New track" };
    VectorIconButton duplicateTrackBtn { "Duplicate Track Settings", KantusIcon::duplicate, laf };
    VectorIconButton globalTracksBtn { "Song Lanes", KantusIcon::songLanes, laf };
    VectorIconButton automationBtn { "Automation", KantusIcon::automation, laf };
    MenuComboButton snapBtn { "Snap: Beat", laf };
    MenuComboButton dragModeBtn { "Drag: Overlap", laf };
    juce::TextButton catchBtn { "Follow playhead: on" };
    ShortcutTextProvider shortcutTextProvider;
    std::unique_ptr<VectorIconButton> primaryToolBtn;
    std::unique_ptr<VectorIconButton> secondaryToolBtn;

    // Clipped track header host & per-track dynamic widgets
    HeaderHostComponent headerHost { *this };
    StartScreen startScreen { laf };
    juce::OwnedArray<HeaderWidgets> headerWidgets;
    std::unique_ptr<juce::TextEditor> renameEditor;
    te::EditItemID renamingTrackId;

    /** What a Komites player's header and lane need, read on the message thread at about 4 Hz so
        paint never scans take folders or parses player state. */
    struct KomitesHeaderFacts {
        komites::ui::TrackFacts facts;
        komites::ui::Badge badge;
        juce::StringArray roleGlyphs;
        juce::String styleLine;
        std::vector<std::pair<double, double>> silentSections; ///< where the player rests, in beats
        bool hasCapturingPass = false;
        double capturingStartSeconds = 0.0;
        std::uint64_t lastLateFrames = 0;
        double lastLateFrameSeconds = -1000.0;
        double lastRefreshSeconds = -1000.0;
        juce::Rectangle<int> badgeBounds; ///< header-host coordinates, for the tooltip

        // Cached paint inputs. The generation changes with the look, so paint never rebuilds
        // these unless the facts or the theme changed.
        juce::String badgeLabelFull;
        juce::String badgeLabelCompact;
        int badgeTextWidthFull = 0;
        int badgeTextWidthCompact = 0;
        juce::Font badgeFont;
        int badgeFontGeneration = -1;
        juce::ColourGradient passGradient { juce::Colours::transparentBlack, 0.0f, 0.0f,
                                            juce::Colours::transparentBlack, 0.0f, 1.0f, false };
        bool passGradientReady = false;
        juce::Font passFont;
        int passFontGeneration = -1;
        juce::String passLabel;
        int passLabelTake = std::numeric_limits<int>::min();
    };

    komites::KomitesController* komitesController = nullptr;
    std::unordered_map<std::uint64_t, KomitesHeaderFacts> komitesFacts;

    /** Recomputes each player's facts; true when a badge's text or tone changed. */
    bool refreshKomitesFacts(bool force);
    /** The last beats before a section that something leads into: a wedge that opens or closes in the lane. */
    void paintLeadIns(juce::Graphics& g, juce::Rectangle<int> laneRect);
    /** Where a lead-in stops the band, the regions lose their ink on every track that stops. */
    void paintLeadInStops(juce::Graphics& g, const std::vector<LeadIns::Place>& places, const te::AudioTrack& track,
                          juce::Rectangle<int> laneRect);
    void paintSilentSections(juce::Graphics& g, te::AudioTrack& track, juce::Rectangle<int> laneRect);
    KomitesHeaderFacts* findKomitesFacts(const te::Track& track);
    const KomitesHeaderFacts* findKomitesFacts(const te::Track& track) const;
    komites::KomitesEngineService* findKomitesService() const;
    juce::Colour komitesToneColour(komites::ui::Tone tone) const;
    void paintKomitesCapturingPass(juce::Graphics& g, te::AudioTrack& track,
                                   juce::Rectangle<int> laneRect);
    std::vector<LaneNote> laneNotes;
    int liveSwitchWidth = 0;
    int takeControlsWidth(const te::AudioTrack& track, bool hasTakes) const;
    void layoutTakeControls(HeaderWidgets& w, juce::Rectangle<int>& line, bool hasTakes);
    void paintLaneNotes(juce::Graphics& g, te::AudioTrack& track, juce::Rectangle<int> laneRect);
    juce::Rectangle<int> laneNoteBars(const LaneNote& note, juce::Rectangle<int> laneRect) const;
    juce::Rectangle<int> laneNoteLabel(const LaneNote& note, juce::Rectangle<int> laneRect) const;
    const LaneNote* findLaneNoteAt(juce::Point<int> pos) const;

    // Live per-track stereo meters
    std::vector<TrackMeterBinding> meterBindings;

    // Scrollbars
    juce::ScrollBar hScrollBar { false };
    juce::ScrollBar vScrollBar { true };

    // Audio waveform thumbnails
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache { 64 };
    std::unordered_map<std::string, std::unique_ptr<juce::AudioThumbnail>> thumbnails;
    /** File existence per clip path, cleared when the edit changes (plan 22 item E-06). */
    std::unordered_map<std::string, bool> thumbnailFileExists;
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Cached layout areas
    juce::Rectangle<int> headerToolbarBounds;
    juce::Rectangle<int> rulerBounds;
    juce::Rectangle<int> trackHeaderColumnBounds;
    juce::Rectangle<int> timelineBounds;

    // View & tool state
    std::vector<DisplayRow> displayRows;
    std::vector<te::EditItemID> selectedClipIds;
    std::vector<float> trackPeaks;
    int selectedTrackIndex = 0;
    te::EditItemID lastLiveMidiTargetId;
    bool automationVisible = false;
    AutomationScope automationScope = AutomationScope::track;
    bool uiHighlightActive = false;
    juce::String uiHighlightTrackId;
    double uiHighlightStartBeat = 0.0;
    double uiHighlightEndBeat = 0.0;
    juce::String uiHighlightLabel;
    SecondaryTool secondaryTool = SecondaryTool::marquee;
    PrimaryTool primaryTool = PrimaryTool::pointer;
    SnapDivision snapDivision = SnapDivision::beat;
    bool snapRelative = true;
    bool catchPlayhead = true;
    double snapDivisionBeats = 1.0;

    // Zoom & scroll state (including Z two-way toggle memory)
    double pixelsPerBeat = 0.0;
    double scrollBeats = 0.0;
    double verticalScrollPx = 0.0;
    void keepSelectedTrackInView(int heightBefore);
    int trackRowHeight = 0;
    bool hasSavedZoom = false;
    double savedPixelsPerBeat = 0.0;
    double savedScrollBeats = 0.0;
    double lastZoomedPixelsPerBeat = 0.0;
    double lastZoomedScrollBeats = 0.0;

    // Live recording & playhead auto-scroll tracking
    bool wasRecording = false;
    double recordStartBeat = 0.0;

    /** What the microphone gave so far, for the waveform of the take being recorded. */
    struct LiveTakeLevel {
        double beat = 0.0;
        float level = 0.0f;
    };
    void addLiveTakeLevel(te::EditItemID trackId, float level);
    std::unordered_map<std::uint64_t, std::vector<LiveTakeLevel>> liveTakeLevels;
    double lastPlayheadBeat = 0.0;
    std::uint32_t idleSyncCounter = 0;

    // P4: the record timer repaints only the strip the take grew since the last tick.
    bool hasRecordPaintSpan = false;
    float lastRecordPaintX = 0.0f;
    float lastRecordPaintStartX = 0.0f;
    juce::Rectangle<int> lastRecordStripRepaintArea;
    bool forceRecordRepaintForTest = false;

    // P4: the live record block's header path and label, rebuilt only on resize or rename.
    juce::Path liveRecordHeaderPath;
    juce::Rectangle<float> liveRecordHeaderPathBounds;
    bool liveRecordHeaderPathValid = false;
    juce::String liveRecordLabel;
    te::EditItemID liveRecordLabelTrackId;
    juce::String liveRecordLabelTrackName;
    bool liveRecordLabelValid = false;

    // P4: Komites cached paint inputs are rebuilt when this changes (look and feel changes).
    int komitesStyleGeneration = 0;

    // P4: one MidiList per take, rebuilt only when the sequence tree changes.
    struct TakeMidiListEntry {
        std::uint64_t fingerprint = 0;
        std::unique_ptr<te::MidiList> list;
    };
    std::unordered_map<std::string, TakeMidiListEntry> takeMidiLists;

    // Playback repaint state (plan 22 item E-02): the x each paint drew the playhead at,
    // and the x the last timer tick asked to repaint, so only the two strips are redrawn.
    float lastPaintedPlayheadX = -1.0f;
    float lastRequestedPlayheadX = -1.0f;
    bool hasPaintedPlayhead = false;
    // Each menu is sized from its longest label, and the snap menu uses a compact label
    // when the toolbar right side narrows (plan 22 item 2H-B09).
    bool snapLabelCompact = false;
    bool hasRequestedPlayhead = false;
    juce::Rectangle<int> lastPlayheadRepaintArea;

    // Live clip drag throttle (plan 22 item E-09).
    double lastClipDragWriteMs = 0.0;
    bool clipDragWritePending = false;
    /** Pending drag position that the playback timer writes once the interval elapsed. */
    juce::Point<int> pendingClipDragPos;
    juce::ModifierKeys pendingClipDragMods;
    int clipDragTimerFlushes = 0;

    // Marquee range selection state (tracked by EditItemID + multi-track index span)
    bool hasMarqueeRange = false;
    te::EditItemID marqueeTrackId;
    int marqueeAnchorTrackIdx = -1;
    int marqueeTopTrackIdx = -1;
    int marqueeBottomTrackIdx = -1;
    double marqueeStartBeat = 0.0;
    double marqueeEndBeat = 0.0;

    // Hover & cursor feedback state
    bool mouseInside = false;
    juce::Point<int> lastMousePos { -1, -1 };
    HoverTarget hoverTarget = HoverTarget::none;
    te::EditItemID hoverClipId;
    te::EditItemID hoverTrackId;
    juce::String hoverTakeFolderId;
    int hoverAutoPointIndex = -1;
    int hoverFlexMarkerIndex = -1;
    double hoverSnapBeat = 0.0;

    // Active drag interaction state
    DragMode dragMode = DragMode::none;
    juce::Point<int> dragStartPos;
    juce::Point<int> dragCurrentPos;
    double dragStartBeat = 0.0;
    double dragCurrentBeat = 0.0;
    bool dragDidMove = false;
    bool dragTransactionOpened = false;
    bool dragIsAltDuplicate = false;
    bool altDuplicateCreated = false;
    CycleStripModel::CycleState initialCycleState;
    te::EditItemID activeClipId;
    te::EditItemID activeTrackId;
    te::EditItemID selectedTakeFolderTrackId;
    juce::String selectedTakeFolderId;
    /** The take lane last clicked in the selected folder, or -1 when the folder itself is selected. */
    int selectedTakeIndex = -1;
    void clearTakeFolderSelection();
    juce::String activeTakeFolderId;
    int activeTakeIndex = -1;
    te::EditItemID previewMenuTrackId;
    juce::String previewMenuFolderId;
    int activeAutomationPointIndex = -1;
    bool firstClickAddedPoint = false; ///< so that the second click of a double-click leaves it there
    float activeAutomationValue = 0.0f;
    te::EditItemID activeFlexClipId;
    int activeFlexMarkerIndex = -1;
    juce::Rectangle<int> flexMarkerDragRect;
    int selectedMarkerId = -1;
    std::map<juce::String, RegionMark> aurisMarks;
    int selectedSectionId = 0;
    int activeMarkerId = -1;
    int activeArrangementBoundaryId = -1;
    bool draggingLastSectionEnd = false;
    double sectionMenuBeat = -1.0;
    int arrangementSectionDropBeforeId = 0;
    double arrangementSectionDropBeat = 0.0;
    double markerDragInitialStart = 0.0;
    std::unique_ptr<juce::TextEditor> markerRenameEditor;

    std::unique_ptr<juce::TextEditor> chordField;
    te::EditItemID chordFieldId;     ///< the chord it changes; invalid for a new row
    double chordFieldBeat = 0.0;
    bool chordLaneAsked = false;     ///< someone wants to type in it, so it shows without chords too
    te::EditItemID draggedChordId;
    std::optional<ChordController::ChordInfo> chordAt(double beat) const;
    te::EditItemID findChordEndNear(juce::Point<int> pos) const;
    void layoutChordField();
    void showChordMenu(double beat, juce::Point<int> screenPosition);
    int renamingMarkerId = -1;

    struct CommentPin {
        juce::String id;
        double startBeat = 0.0;
        double endBeat = 0.0;
        juce::String state;
        juce::String status;
        juce::String clipId;
    };

    juce::File commentsFile;
    bool commentPinsShown = true;
    std::vector<CommentPin> commentPins;
    std::unique_ptr<CommentStore> cachedCommentStore;
    te::Edit* cachedCommentEdit = nullptr;
    juce::File cachedCommentsPath;
    juce::Time cachedCommentsMtime;
    juce::int64 cachedCommentsSize = -1;

    PunchHit activePunchHit = PunchHit::none;
    double initialPunchStart = 0.0;
    double initialPunchEnd = 4.0;
    bool initialPunchEnabled = false;
    std::vector<InitialClipDragState> initialClipStates;

    // Tempo / signature lane state
    int dragMapPointIndex = -1;
    int hoverMapPointIndex = -1;
    bool hoverMapPointIsTempo = true;
    std::unique_ptr<juce::TextEditor> mapValueEditor;
    bool mapEditorIsTempo = true;
    int mapEditorPointIndex = -1;
    double mapEditorBeat = 0.0;
    juce::String mapEditorOpenedWith;

    // Inline comp segment rename state
    std::unique_ptr<juce::TextEditor> compRenameEditor;
    te::EditItemID compRenameTrackId;
    juce::String compRenameFolderId;
    int compRenameSegmentIndex = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArrangeTimelineComponent)
};

} // namespace kantus
