#pragma once

#include "dsp/SoundFontLoader.h"
#include "engine/AudioSession.h"
#include "engine/LibraryManifest.h"
#include "engine/PatchLibrary.h"
#include "engine/SessionSafety.h"
#include "ui/RecordingTempo.h"
#include "ui/AppearanceSettings.h"
#include "ui/CommandRegistry.h"
#include "ui/ControlBarModel.h"
#include "ui/KantusIcons.h"
#include "ui/MainMenuModel.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/PluginEditorWindowManager.h"
#include "ui/RightPaneHost.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace kantus {

namespace komites {
class KomitesPlayerEditorView;
class KomitesJamView;
class SectionBandView;
class KomitesSettingsPanel;
}

class FreezeController;
class AgentBridgeClient;
class HumToBandDialog;
class PlayPartsWindow;
class RecordingDialog;
class AudioTrackEditorView;
class MusicalTypingWindow;
class ComposerComponent;
class BounceDialog;
class AskLineComponent;
class SpokenRequest;
class MagentaParts;
class NextSteps;
struct NextStep;
struct PlainRequest;
class AurisWork;
class HearBeforeVeil;
class AurisCard;
class LoopbackServer;
class QuickSamplerPlugin;
class RegionInspectorComponent;
class KnobReadout;
class NoticeBanner;
class DockSplitter;
struct ExportSettings;
struct ExportOutcome;
struct Screenset;

namespace startup_settings {
/** Reopen Last Project at Launch: on by default, stored in <Startup reopenLastProject="..."/>. */
bool reopenLastProject(const juce::File& settingsFile);
bool setReopenLastProject(const juce::File& settingsFile, bool enabled);

/** The song that is being opened at launch. If Kantus doesn't live to clear it, the next launch
    finds it there and starts with an empty song, so that one bad song can't keep Kantus shut. */
juce::String songBeingOpened(const juce::File& settingsFile);
bool setSongBeingOpened(const juce::File& settingsFile, const juce::String& path);
}

namespace midi_follow {
/** MIDI Input Follows Selected Track: on by default, stored in <LiveMidi followSelection="..."/>. */
bool isOn(const juce::File& settingsFile);
bool setOn(const juce::File& settingsFile, bool on);
}

namespace review_comments {
/** Review comments shown: off by default, stored in <ReviewComments show="..."/>. */
bool isShown(const juce::File& settingsFile);
bool setShown(const juce::File& settingsFile, bool shown);
}

/** Holds keyboard focus while the Library list is in use, so Up, Down and Return reach the rows. */
class LibraryListKeyTarget final : public juce::Component {
public:
    std::function<bool(const juce::KeyPress&)> onKeyPressed;

    bool keyPressed(const juce::KeyPress& key) override
    {
        return onKeyPressed != nullptr && onKeyPressed(key);
    }
};

/** Single-window Logic-modeled workspace consuming Norma/Kantus tokens. */
class ControlBarOutputMeter final : public juce::Component,
                                    private juce::Timer {
public:
    ControlBarOutputMeter(AudioSession& sessionToUse, NormaLookAndFeel& lookAndFeel);

    void paint(juce::Graphics& g) override;

    /** Always-compiled counters for the P4 control bar checks (U4-20). */
    struct Counters {
        int paints = 0;
        int repaints = 0;
        float shownL = 0.0f;
        float shownR = 0.0f;
    };

    void pollForTesting() { timerCallback(); }
    void updateShownLevelsForTesting(float left, float right) { updateShownLevels(left, right); }
    const Counters& getCountersForTesting() const noexcept { return counters; }
    void resetCountersForTesting() noexcept { counters = Counters(); }

private:
    void timerCallback() override;
    void updateShownLevels(float left, float right);

    AudioSession& session;
    NormaLookAndFeel& laf;
    Counters counters;
};

/** Always-compiled counters for the P4 control bar checks (U4-20). */
struct ControlBarTimerCounters
{
    int readoutRepaints = 0;
    int wholeBarRepaints = 0;
    int lcdRepaints = 0;
    juce::Rectangle<int> lastReadoutRepaint;
};

class MainComponent final : public juce::Component,
                            public juce::FileDragAndDropTarget,
                            public juce::TooltipClient,
                            private juce::FocusChangeListener,
                            private juce::KeyListener,
                            private juce::DarkModeSettingListener,
                            private juce::Timer,
                            private AudioSession::Listener,
                            private AudioSession::BackgroundWork {
public:
    explicit MainComponent(AudioSession& session, Appearance appearance = Appearance::dark);
    /** Starts with a View > Appearance choice. System follows the Windows app mode while the window lives. */
    MainComponent(AudioSession& session, AppearanceChoice choice);
    ~MainComponent() override;

    void configureForScreenshotView(const juce::String& viewMode);
    /** Deletes the per-run screenshot fixture folder (plan 22 item 2H-M01). */
    void cleanupScreenshotTemp();
    bool renderToPng(const juce::File& outFile, int width = 1440, int height = 900, float scale = 1.0f);
    /** The image renderToPng writes. paintMs, when given, receives the time of the paint alone,
        without the layout and session sync before it (P0's --perf-bench). */
    juce::Image renderToImage(int width = 1440, int height = 900, float scale = 1.0f, double* paintMs = nullptr);

    void setMenuPreviewForScreenshot(const juce::String& menuName);

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    /** Tooltips for the LCD fields, which MainComponent paints itself. */
    juce::String getTooltip() override;

    // Drag and drop of audio and MIDI files anywhere in the window.
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void toggleLibraryPane();
    void toggleInspectorPane();
    void toggleMixerPane();
    void toggleEditorPane();
    /** Gives the Piano Roll the selected MIDI region, or one on the selected track when it shows none. */
    void aimPianoRoll(const juce::Array<te::Clip*>& selected);
    void selectNewRecording();
    bool wasRecordingForSelection = false;
    std::vector<te::EditItemID> regionsBeforeRecording;
    void toggleRightPane();
    void showScreensetsMenu();
    void showUndoHistoryWindow();
    void toggleCycle();

    /** Applies a Norma appearance to every window and colour this component owns. */
    void applyAppearance(Appearance newAppearance);
    AppearanceChoice getAppearanceChoice() const noexcept { return appearanceChoice; }
    /** Switches to a choice at once. persist saves it to the settings file. */
    void setAppearanceChoice(AppearanceChoice choice, bool persist);
    void openAudioMidiSettings();
    /** Opens the Komites Live settings page in its own window, like Audio & MIDI Settings. */
    void openKomitesSettings();
    void toggleTuner();
    /** Opens a small window around the content, which it owns. onClosed runs on its close button and on Escape. */
    std::unique_ptr<juce::DialogWindow> openToolWindow(const juce::String& title, juce::Component* content,
                                                       std::function<void()> onClosed, bool resizable = false);
    /** Hosts the Komites player's dock tab for this track (the Player tab). */
    void openKomitesPlayerEditor(te::AudioTrack& track);
    /** Opens the Sections dock tab; markerId > 0 selects that section. */
    void openSectionsTab(int markerId = 0);
    void openAudioEditor(te::WaveAudioClip* audioClip);
    /** Opens the Logic-style New Tracks sheet and applies what Doc chooses. */
    /** Loads a library patch; false for an unknown id or when it failed, which it says itself. */
    bool loadPatchOnTrack(te::AudioTrack& track, const juce::String& patchId);
    /** A software instrument track with this patch, or with the built-in piano, named after its sound. */
    te::AudioTrack* addInstrumentTrack(const juce::String& patchId);
    void openNewTracksSheet(NewTracksRequest::Kind initialKind = NewTracksRequest::Kind::instrument);
    void applyNewTracksRequest(const NewTracksRequest& request);
    /** Opens or closes the composer pane (Alt+C). */
    void toggleComposerPane();
    /** Opens or closes the Musical Typing palette (Ctrl+K). */
    void toggleMusicalTyping();
    void closeComposerPane();
    void noteComposerMode(int mode);
    bool isComposerPaneOpen() const;
    void openStemSeparationWindow();
    /** Song Sketch: a hum or riff becomes MIDI, chords, sections and a band. */
    void openSongSketchWindow(te::WaveAudioClip* clip);
    /** Closes the song window and records a new hum in place of the old one. */
    void humAgain(te::EditItemID oldHum);
    void noticeAfterHumStart(bool listening, const juce::String& problem);
    /** "Convert Audio": a recording into generated audio (the first section) or MIDI. */
    /** Convert Audio for a recording; for a MIDI region, Magenta plays its notes. */
    void openRecordingWindow(te::Clip* clip, bool midiSection,
                             AudioToMidiMode midiMode = AudioToMidiMode::melodyMonophonic);
    void closeRecordingWindow();
    /** Magenta plays several MIDI parts as a band. */
    void openPlayPartsWindow(const juce::Array<te::EditItemID>& regions);
    /** The selected MIDI regions when they are on more than one track; else none. */
    juce::Array<te::EditItemID> getSelectedParts() const;
    PlayPartsWindow* getPlayPartsWindowForTest() const noexcept { return playPartsWindow; }
    /** After "Play It on Another Instrument": the new track and its take are what is selected. */
    void selectNewInstrumentTake();
    void showRecordingWindow(const juce::String& title, juce::Component* content);
    RecordingDialog* getRecordingDialogForTest() const noexcept { return recordingDialog; }
    void showRecordSettings();
    /** Applies one Record Settings control at once; index is its selected item. */
    void applyRecordSetting(const juce::String& key, int index);
    /** The mixer in a window of its own, or back in the main window when it is there already. */
    void popOutMixerWindow();
    void putMixerBack();
    void popOutPianoRollWindow();
    void putPianoRollBack();
    void openPluginEditor(te::Plugin& plugin);

    /** Shows a non-blocking notice above the arrange area. The text is also kept for tests. */
    void showNotice(const juce::String& message);
    /** Shows a notice with an optional action button that runs action and dismisses the notice. */
    void showNotice(const juce::String& message,
                    const juce::String& actionLabel,
                    std::function<void()> action);
    juce::String getLastNoticeForTest() const { return lastNoticeText; }
    juce::String getNoticeTextForTest() const;
    /** Runs the action attached to the current notice, as clicking its action button does. */
    bool runNoticeActionForTest();
    HumToBandDialog* getHumToBandDialogForTest() const noexcept { return humToBandDialog; }
    /** Runs one rehearsal strip tick without waiting for the window timer. */
    void runRehearsalStripTickForTest() { updateRehearsalStrip(); }
    void runKeepBarTickForTest() { updateKeepBar(); }
    juce::String getKeepBarTextForTest() const { return keepBarText; }
    /** Forces the audio device notice state for a test or the device-notice screenshot. */
    void setAudioDeviceStateOverrideForTest(std::optional<AudioDeviceState> state,
                                            const AudioDeviceSnapshot& saved = {},
                                            const AudioDeviceSnapshot& actual = {});
    void pollAudioDeviceNoticeForTest() { updateAudioDeviceNotice(); }
    /** Clicks the notice banner's Close button. */
    void closeNoticeBannerForTest();
    bool isAudioDeviceNoticeShowingForTest() const;
    juce::String getAudioDeviceNoticeTextForTest() const;
    /** Reports a finished bounce, or the reason it did not finish, in the notice strip. */
    void announceBounceOutcome(const ExportOutcome& outcome);
    /** Bottom dock bounds, its splitter and the stored dock height, for layout tests. */
    juce::Rectangle<int> getBottomDockBoundsForTest() const noexcept { return bottomPaneBounds; }
    juce::Rectangle<int> getDockSplitterBoundsForTest() const noexcept { return dockSplitterBounds; }
    juce::Rectangle<int> getArrangeBoundsForTest() const noexcept { return arrangeBounds; }
    /** Moves the splitter as a drag or the Up and Down keys do; positive moves the divider down. */
    void moveDockSplitterForTest(int dividerDeltaY) { moveDockSplitter(dividerDeltaY); }
    /** Stores a dock height as the Edit state keeps it, clamped to the current layout. */
    void setBottomDockHeightForTest(int height);
    /** The LCD menu hit zone, at least a 24 px target. */
    juce::Rectangle<int> getLcdMenuHitBoundsForTest() const { return lcdMenuHitBounds(); }
    /** Keyboard focus targets by name ("library", "librarySearch", "bottomMixerTab", ...), or nullptr. */
    juce::Component* getFocusTargetForTest(const juce::String& name);
    /** Controls hidden from the bar at the current width, in the order the More menu lists them. */
    juce::StringArray getHiddenControlBarItemsForTest() const { return hiddenControlBarItems; }
    /** Builds the More menu without showing it. Returns the menu, whose item count is the hidden count. */
    juce::PopupMenu buildOverflowMenuForTest() const { return buildControlBarOverflowMenu(); }
    /** Builds a fresh shortcut sheet and returns how many command rows it lists. */
    int getShortcutSheetRowCountForTest();
    /** Builds a fresh shortcut sheet and returns the shortcut text listed for a command id. */
    juce::String getShortcutSheetShortcutForTest(const juce::String& commandId);
    /** Remaps a command in this view's registry for a headless check. */
    bool setKeyMappingForTest(const juce::String& id, const juce::KeyPress& key)
    {
        return commandRegistry.setKeyMapping(id, key);
    }
    AskLineComponent& getAskLine() const noexcept { return *askLine; }
    AgentBridgeClient& getAgentBridgeForTest() const noexcept { return *agentBridge; }
    AurisCard& getAurisCard() const noexcept { return *aurisCard; }
    AurisWork& getAurisWork() const noexcept { return *aurisWork; }
    NextSteps& getNextSteps() const noexcept { return *nextSteps; }
    /** The conversation, so a test can play Auris's side without a connection. */
    ComposerComponent& getComposerForTest() const noexcept { return *composerView; }
    ChannelStripComponent* getInspectorMasterStripForTest() const noexcept
    {
        return inspectorMasterStrip.get();
    }
    RightPaneHost* getRightPaneForTest() const noexcept { return rightPane.get(); }
    /** Drives the Recover autosave branch without showing the dialog. */
    bool recoverAutosaveForTest(const SessionSafety::RecoveryInfo& info) { return recoverAutosave(info); }
    /** Asks what to do with work that was never saved. Return and Escape both bring it back; throwing it
        away takes a click. The window's result is 1 for bringing it back and 2 for throwing it away. */
    static std::unique_ptr<juce::AlertWindow> createRecoveryWindow(const SessionSafety::RecoveryInfo& info);
    /** Opens a project bundle through the File > Open path without showing a chooser. */
    bool openProjectFileForTest(const juce::File& target) { return openProjectFile(target); }
    /** Runs the document-change view refresh as File > Open and New Project do. */
    void refreshViewsAfterDocumentChangeForTest() { refreshViewsAfterDocumentChange(true); }
    juce::Rectangle<int> getLcdFieldBoundsForTest(const juce::String& id) const { return lcdFieldBounds(id); }
    juce::String getTooltipAtForTest(juce::Point<int> position)
    {
        lastMousePosition = position;
        return getTooltip();
    }
    /** Installs or checks a modeless tool window stand-in by id ("mastering", "patternEditor", ...). */
    void setToolWindowForTest(const juce::String& id, std::unique_ptr<juce::DialogWindow> window);
    bool hasToolWindowForTest(const juce::String& id) const noexcept;
    /** File > Import with these files, as if they were picked in the chooser. */
    void importFilesForTest(const juce::StringArray& files) { importFiles(files, std::nullopt); }
    void selectTrackForTest(int trackIndex) { selectTrack(trackIndex); }
    /** One tick with all the work that otherwise takes turns. */
    void tickForTest() { lastKomitesPillTickMs = lastSafetyTickMs = lastRegionPollMs = 0; timerCallback(); }
    int getSelectedTrackIndexForTest() const noexcept { return selectedTrackIndex; }
    /** Test hook: runs the Save As path to a known file and waits for background completion. */
    void waitForPendingSaveForTest();
    void saveToFileForTest(const juce::File& target, bool markSaved)
    {
        performSaveToFile(target, markSaved, nullptr);
        waitForPendingSaveForTest();
    }
    juce::Slider& getMasterVolumeSliderForTest() noexcept { return masterVolumeSlider; }
    /** Replaces the text of an open LCD editor, as if the user had typed it. */
    void setLcdEditTextForTest(const juce::String& text);
    /** Commits the LCD editor as clicking away from it does. Returns false when no editor
        is open or it would not commit on focus loss. */
    bool loseLcdEditFocusForTest();
    int getCurrentScreensetForTest() const noexcept { return currentScreensetIndex; }
    /** The LCD caption that would be drawn for a field, or empty when the word does not fit. */
    juce::String getLcdCaptionForTest(const juce::String& fieldId);
    /** What another program on this PC may do with the song, as the settings menu says it. */
    juce::String describeLocalProgram() const;
    juce::String getSongNameText() const { return songNameLabel.getText(); }
    /** Runs the Allow Write path: a dialog request when headless, and the grant only for answer 1. */
    void requestAllowWriteForTest() { requestAllowAgentWrite(); }
    void answerAllowWriteForTest(int result) { handleAllowWriteAnswer(result); }
    /** Runs Revoke and Stop, the same path as the agent menu item. */
    void revokeAgentForTest() { revokeAgentAndStop(); }
    /** Runs the drag enter path for these files and reports whether the drop hint would show. */
    bool isFileDropHintForTest(const juce::StringArray& files);
    void cancelAndWaitForEditWorkForTest() { cancelAndWaitForEditWork(); }
    /** Test hook: installs a stand-in stem separation window, and reports whether one exists. */
    void setStemSeparationWindowForTest(std::unique_ptr<juce::DialogWindow> window)
    {
        stemSeparationWindow = std::move(window);
    }
    bool hasStemSeparationWindowForTest() const { return stemSeparationWindow != nullptr; }
    /** Komites Live: the dock tab, the pill and the Launchkey knobs. */
    bool hasKomitesPlayerEditorForTest() const noexcept;
    komites::KomitesPlayerEditorView* getKomitesPlayerEditorForTest() const noexcept { return dockedKomitesPlayerView.get(); }
    te::EditItemID getKomitesPlayerEditorTrackIdForTest() const noexcept;
    /** Builds the dock view without opening a window or noting a dialog request. */
    void openKomitesPlayerEditorForTest(te::AudioTrack& track);
    /** The Sections dock tab. */
    bool hasSectionsTabForTest() const noexcept { return dockedSectionBandView != nullptr; }
    komites::SectionBandView* getSectionsViewForTest() const noexcept { return dockedSectionBandView.get(); }
    bool isSectionsTabVisibleForTest() const noexcept;
    juce::String getSectionsTabButtonTextForTest() const { return bottomSectionsTabBtn.getButtonText(); }
    juce::String getKomitesPillTextForTest() const { return komitesPillBtn.getButtonText(); }
    juce::String getKomitesPillTooltipForTest() { return komitesPillBtn.getTooltip(); }
    void refreshKomitesPillForTest() { updateKomitesPill(); }
    void setKomitesVaryRandomSeedForTest(juce::int64 seed) { komitesVaryRandom.setSeed(seed); }
    /** Runs the knob override as a MIDI Learn event would; true when consumed. */
    bool handleKomitesKnobForTest(int controllerNumber, int value);
    bool hasKomitesSettingsWindowForTest() const noexcept { return komitesSettingsWindow != nullptr; }
    /** The Jam dock tab and the Launchkey pads. */
    void toggleJamForTest() { toggleJam(); }
    bool hasJamTabForTest() const noexcept { return dockedJamView != nullptr; }
    /** Runs one note through the knob override as MIDI Learn delivers it; true when consumed. */
    bool handleKomitesNoteForTest(int channel, int note, int velocity);
    /** One tick of the Jam follow: transport play ends Jam, the button and tab follow. */
    void runJamFollowTickForTest();

    void saveProjectInteractive();
    void saveProjectAsInteractive(const juce::String& name = {});
    void openProjectInteractive();
    void exportWavInteractive();
    void runBounce(const ExportSettings& settings, bool stems);
    /** Bounces the whole song to an MP3 in the project's Bounces folder, without asking. */
    void runRoughMix();
    /** Suggested bounce path: <bundle>/Bounces/<project name><ext> when saved, Documents otherwise. */
    static juce::File suggestedBounceFile(const juce::File& projectBundle, const juce::String& extension);
    /** Settings and destination name for File > Bounce Rough Mix. */
    static ExportSettings roughMixSettings();
    static juce::File roughMixFile(const juce::File& projectBundle, const juce::Time& time);

    /** Headless harness: records native dialog requests instead of opening windows. */
    void setHeadlessDialogMode(bool shouldSuppressDialogs) { headlessDialogMode = shouldSuppressDialogs; }
    bool hasDialogRequest(const juce::String& requestId) const { return dialogRequests.contains(requestId); }
    void clearDialogRequests() { dialogRequests.clear(); }

    /** Replaces the final application quit so a host or a test can intercept it. */
    void setApplicationQuitAction(std::function<void()> action) { applicationQuitAction = std::move(action); }

    /** Offers to recover an autosave left behind by a previous, unclean session. */
    void checkForRecoveryOnStartup();
    /** Reopens the first recent project at launch when the Startup setting is on. */
    void reopenLastProjectOnStartup();
    /** What there is to say about the song that was just opened: its version, damage, missing files. */
    juce::StringArray noticesForOpenedSong();
    /** What Kantus shows when it opens without a song: the start screen. */
    void startEmptySong();

    /** Quits the application after the unsaved changes prompt (Save / Do not save / Cancel). */
    void requestApplicationQuit();

    /** Creates a new empty project after the unsaved changes prompt. */
    void newProject();
    /** The grid of this pattern, or of the selected one. */
    void showPatternEditor(te::Clip* wanted = nullptr);
    /** An empty pattern on this track, or on a new drum kit, and its grid. */
    void newPattern(te::AudioTrack* track, std::optional<double> wantedBeat);
    void showPianoRollFor(te::MidiClip& clip);
    void playNoteOnTrack(te::AudioTrack& track, int note, int velocity);
    void showKeyCommandsWindow();
    void showKeyboardShortcutsWindow();
    void showAboutWindow();

    // Command backbone (agent-native seam). Every menu item and shortcut resolves here.
    const commands::CommandRegistry& getCommandRegistry() const noexcept { return commandRegistry; }
    /** Restores saved key remaps; the app calls this once after construction. */
    void loadSavedKeyMappings();
    menus::MainMenuModel* getMenuModel() const noexcept { return menuModel.get(); }
    juce::MenuBarComponent& getMenuBar() noexcept { return menuBar; }
    juce::TooltipWindow* getTooltipWindow() const noexcept { return tooltipWindow.get(); }
    ArrangeTimelineComponent* getArrangeViewForTest() const noexcept { return arrangeView.get(); }
    juce::Component* getMixerViewForTest() const noexcept;
    juce::Component* getPianoRollViewForTest() const noexcept;
    NormaLookAndFeel& getLookAndFeelForTest() noexcept { return laf; }
    std::vector<juce::ResizableWindow*> getToolWindowsForTest() const { return topLevelToolWindows(); }
    void applyAppearanceForTest(Appearance appearance) { applyAppearance(appearance); }
    int getVisibleLibraryRowCountForTest() const noexcept;
    void setLibraryCategoryFilterForTest(const juce::String& category);
    void setLibraryViewForTest(const juce::String& view);
    juce::String getLibraryViewForTest() const;
    bool isLibraryLinkToSelectionForTest() const noexcept { return libraryLinkToSelection; }
    bool loadLibraryRowOnNewTrackForTest(int rowIndex) { return loadLibraryRowOnNewTrack(rowIndex); }
    void selectLibraryRowForTest(int rowIndex);
    bool applyLibrarySelectionForTest();
    // TextEditor delivers its change message asynchronously, so the hook filters straight away.
    void setLibrarySearchTextForTest(const juce::String& text) { librarySearch.setText(text, false); updateLibraryFilter(); }
    bool isClearLibrarySearchShowingForTest() const noexcept { return clearSearchBtn.isVisible(); }
    int getSelectedLibraryPatchIndexForTest() const noexcept { return selectedPatchIndex; }
    bool isLibraryPreviewEnabledForTest() const noexcept { return libraryPreviewBtn.isEnabled(); }
    juce::String getLibraryPreviewTooltipForTest() { return libraryPreviewBtn.getTooltip(); }
    bool handleLibraryListKeyForTest(const juce::KeyPress& key);
    bool previewLibraryRowForTest(int rowIndex);
    void flushLibraryArrowLoadForTest();
    bool hasPendingLibraryArrowLoadForTest() const noexcept { return libraryArrowLoadPending; }
    static juce::String countInModeTextForMenuId(int result);

    bool isLibraryVisible() const noexcept { return showLibrary; }
    /** In a song without tracks it stays away until someone asks for it: there is nothing to inspect. */
    bool isInspectorVisible() const;
    juce::Rectangle<int> getInspectorTrackStripBoundsForTest() const noexcept
    {
        return inspectorTrackStrip != nullptr ? inspectorTrackStrip->getBounds() : juce::Rectangle<int>();
    }
    juce::Rectangle<int> getInspectorMasterStripBoundsForTest() const noexcept
    {
        return inspectorMasterStrip != nullptr ? inspectorMasterStrip->getBounds() : juce::Rectangle<int>();
    }
    bool isMixerVisible() const noexcept { return showBottomPane && activeBottomTab == BottomTab::mixer; }
    bool isPianoRollVisible() const noexcept { return showBottomPane && activeBottomTab == BottomTab::editor; }
    bool isDockedPlayerVisibleForTest() const noexcept { return showBottomPane && activeBottomTab == BottomTab::sessionPlayer && dockedKomitesPlayerView != nullptr; }
    bool isDockedAudioVisibleForTest() const noexcept { return showBottomPane && activeBottomTab == BottomTab::audioTrack && dockedAudioView != nullptr; }
    juce::Rectangle<int> getBottomPaneBoundsForTest() const noexcept { return bottomPaneBounds; }
    juce::Rectangle<int> getMixerDockBoundsForTest() const noexcept { return mixerView != nullptr ? mixerView->getBounds() : juce::Rectangle<int>(); }
    bool isAutomationVisible() const noexcept {
        return arrangeView != nullptr && arrangeView->isAutomationVisible();
    }
    bool isRightPaneVisible() const noexcept {
        return rightPane != nullptr && rightPane->isVisible();
    }
    bool isLcdEditing() const noexcept { return lcdEditor != nullptr; }
    bool isLcdEditingTempo() const noexcept {
        return lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::tempo;
    }
    bool isLcdEditingTimeSignature() const noexcept {
        return lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::signature;
    }
    bool isLcdEditingPosition() const noexcept {
        return lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::position;
    }
    bool isCycleButtonToggled() const noexcept { return cycleBtn.getToggleState(); }
    /** -1 when no freeze is running, otherwise 0..1 for the control bar progress strip. */
    float getFreezeProgressForDisplay() const noexcept;
    int getVisibleLibraryPatchCount() const noexcept { return static_cast<int>(visibleLibraryPatches.size()); }
    juce::Rectangle<int> getMenuBarBounds() const noexcept { return menuBarBounds; }
    juce::Rectangle<int> getControlBarBounds() const noexcept { return controlBarBounds; }
    juce::Rectangle<int> getControlBarItemBounds(const juce::String& id) const;
    juce::Rectangle<int> getLcdBounds() const noexcept { return lcdBounds; }
    ControlBarOutputMeter* getOutputMeterForTest() const noexcept { return outputMeter.get(); }
    void runControlBarTimerForTest() { updateControlBarTimerState(); }
    const ControlBarTimerCounters& getControlBarTimerCountersForTest() const noexcept
    {
        return controlBarTimerCounters;
    }
    void resetControlBarTimerCountersForTest() noexcept { controlBarTimerCounters = ControlBarTimerCounters(); }
    const ControlBarModel::Config& getControlBarConfig() const noexcept { return controlBarConfig; }
    /** Applies a control bar configuration live and stores it in the project. */
    void setControlBarConfig(const ControlBarModel::Config& config);

    /** The live loopback server this window publishes, or nullptr when offline. */
    void setLoopbackServer(LoopbackServer* server);

    /** KeyListener policy: Space always drives the transport while a button or slider has focus. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    /** Listens to the window's keys too, for the moments when nothing in it has the keyboard. */
    void parentHierarchyChanged() override;
    juce::Component::SafePointer<juce::Component> keyWindow;

private:
    enum class BottomTab { mixer, editor, sessionPlayer, audioTrack, jam, sections };
    enum class LcdEditTarget { none, tempo, signature, position, volume };
    enum class LcdDragTarget { none, tempo, position };

    /** One-shot message-thread timer that can be stopped cleanly when its load is cancelled. */
    class ArrowLoadTimer final : private juce::Timer {
    public:
        std::function<void()> callback;

        void start(int milliseconds) { startTimer(milliseconds); }
        void stop() { stopTimer(); }

    private:
        void timerCallback() override
        {
            stopTimer();
            if (callback != nullptr)
                callback();
        }
    };

    struct LibraryRow {
        juce::String name;
        juce::String subtitle;
        juce::String category;
        juce::String manifestId;
        juce::String filePath;
        juce::String pluginId;
        juce::String kpatchId;
        int vocalChainIndex = -1;
        int starterPreset = -1;
        bool isInstrument = false;
        bool isKpatch = false;
        bool missing = false;
        LibraryItemKind kind = LibraryItemKind::patch;
        std::optional<juce::PluginDescription> vst3Description;
    };

    struct LibraryCategoryEntry {
        juce::String name;
        int count = 0;
        std::uint32_t dotToken = 0;
    };

    void setupControls();
    void setupSubViews();
    void setupAskLine();
    void moveDockSplitter(int dividerDeltaY);
    void storeBottomDockHeight(int height);
    void showControlBarOverflowMenu();
    juce::PopupMenu buildControlBarOverflowMenu() const;
    void runControlBarItem(const juce::String& id);
    juce::Button* controlBarButtonFor(const juce::String& id);
    juce::Rectangle<int> lcdMenuHitBounds() const;
    void setupCommands();
    void requestAllowAgentWrite();
    void handleAllowWriteAnswer(int result);
    void revokeAgentAndStop();
    juce::String getLibraryPreviewBlockReason() const;
    void updateLibraryPreviewState();
    bool handleLibraryListKey(const juce::KeyPress& key);
    void updateLibraryHover(juce::Point<int> position);
    void applyThemeColours();
    void updateDarkModeListener();
    void darkModeSettingChanged() override;
    void captureScreenset(int index, bool withUndoStep);
    void applyScreenset(const Screenset& screenset);
    void selectScreenset(int index);
    bool openProjectFile(const juce::File& target);
    void openRecentProject(const juce::File& target);
    void runBounceToTarget(const ExportSettings& effective, bool stems, const juce::File& target);
    void syncFromSession();
    void updatePaneButtonStates();
    void applyReviewCommentsShown();
    static juce::String hiddenReviewCommentsNotice(int count);
    /** Tells the ask line, the first screen and the open player whether Auris is there and what they do. */
    void updateAurisState();
    /** Sends words to Auris. The ask line shows the progress and the card the answer. */
    void sendToAuris(const juce::String& words, const juce::StringArray& payloads);
    /** Does what the ask line understood by itself, without Auris: one Undo, and a line that says so. */
    void doPlainRequest(const PlainRequest& request);
    /** Escape closes Auris's answer, or goes back from "Hear it before". A question stays open. */
    bool closeAurisAnswer();
    /** Sends a player's Ask Auris request, with the player as context. */
    void placeAurisCard();
    void setUpAurisWork();
    /** Screenshots: a request with real changes in the demo song. */
    void showAurisDemo(const juce::String& mode);
    void showHearBeforeVeil(bool show);
    void placeHearBeforeVeil();
    /** What goes along with every request: what is selected, the cycle and the playhead. */
    juce::StringArray aurisContext();
    void setAurisMayChange(bool shouldAllow);
    void disconnectAuris();
    void connectAuris();
    /** Runs one of the ways to start on the first screen. */
    void startSong(StartAction action, juce::Component& source);
    void startWithRecording();
    void startWithJam();
    void showOpenOrImportMenu(juce::Component& source);
    /** Freezes a track on a background thread (the menu's Freeze and the Komites tab's). A
        Komites player is taken off live first. Refuses while another freeze runs. */
    void freezeTrackInBackground(te::AudioTrack& track);
    void unfreezeTrack(te::AudioTrack& track);
    /** A player writes its part for a place in the background (PartWriter). */
    void writePart(te::AudioTrack& track, const komites::PartWriter::Place& place);
    void writePartHere();
    void showAurisMenu(juce::Component& source);
    void updateKomitesPill();
    void showKomitesPillMenu();
    /** Gives a Komites player new nudges and a fresh start, one undo step. */
    bool varyPlayer(te::AudioTrack& track);
    void openSoundWindow(te::AudioTrack& track);
    void giveSound(te::EditItemID trackId, const juce::String& soundId);
public:
    void giveSoundForTest(te::EditItemID trackId, const juce::String& soundId) { giveSound(trackId, soundId); }
private:
    bool handleKomitesKnobEvent(const AudioSession::MidiLearnEvent& event);
    bool handleKomitesPadEvent(const AudioSession::MidiLearnEvent& event);
    void openKomitesPlayerEditorImpl(te::AudioTrack& track);
    void toggleJam();
    void endJam();
    void openJamImpl(te::AudioTrack* player);
    void closeJamTab();
    te::AudioTrack* resolveJamPlayer() const;
    void followJamState();
    void keepRehearsalLap();
    /** Plays from a place in the song, wherever the play head was. */
    void playFrom(double beat);
    void startRehearsalForMarker(int markerId);
    void updateRehearsalStrip();
    /** The one Keep: the Keep bar, Shift+R, pad 39 and Record > Keep all land here. It keeps the
        rehearsal's lap, the jam, the pass the players just played, the selected player's pass, or
        the selected track's capture buffer, in that order. */
    void keepNow();
    /** The players that played for 2 s or more since Play was last pressed. */
    juce::StringArray playersSincePlay();
    /** Names of the players that ran along since then without a sound. */
    juce::StringArray silentPlayersSincePlay();
    /** Keeps the players' passes, and your own notes and audio on their tracks, in one undo step.
        `yoursHasNoTrack` says so in the notice when you played but nothing can take it. */
    void keepPasses(const juce::StringArray& trackIds, te::AudioTrack* notesTrack = nullptr,
                    te::AudioTrack* audioTrack = nullptr, bool yoursHasNoTrack = false);
    /** What another Shift+R would add, or nothing. */
    juce::String keepAgainHint();
    /** Offers Keep at the bottom of the arrangement: while rehearsing, while jamming, and when
        the transport stops after a live pass. */
    void updateKeepBar();
    void showKeepBar(const juce::String& text, bool withKeepAction);
    void showSnapshotMenu();
    void updateSnapshotPill();
    bool isPairOfMixes();
    void saveMix(const juce::String& name);
    void switchMixes();
    void selectTrack(int trackIndex);
    void applyLibraryPatch(int patchIndex);
    bool canArrowLoadLibraryOnSelectedTrack() const;
    void scheduleLibraryArrowLoad(bool sf2, int row);
    void cancelLibraryArrowLoad();
    void runLibraryArrowLoad();
    void ensureLibraryRowsLoaded();
    /** False: only the sounds and presets have changed, so the samples folder is not gone through
        again, which takes a second or more. */
    void rebuildLibraryRows(bool lookForFiles = true);
    /** The samples folder as rows; looks for new files first. */
    std::vector<LibraryRow> readLibraryFiles();
    bool applyLibraryRow(const LibraryRow& row);
    /** Says that a sound needs the other kind of track, with a button that adds one and puts the sound on it. */
    void offerTrackFor(const LibraryRow& row, bool instrument);
    bool loadLibraryRowOnNewTrack(int rowIndex);
    void showLibraryRowMenu(int rowIndex);
    void updateLibraryViewForSelection();
    void refreshLibraryCategories();
    LibraryManifest::LibraryRowView makeLibraryRowView(const LibraryRow& row) const;
    void chooseSf2Preset(const juce::File& sf2File, te::Plugin::Ptr starter);
    void openLibrarySf2Browser(const juce::File& sf2File, const juce::String& bankTitle, te::Plugin::Ptr starter);
    void closeLibrarySf2Browser();
    void updateLibrarySf2Filter();
    void applySf2PresetFromBrowser(int filteredIndex);
    void ensureLibraryRowVisible(int visiblePosition, int totalCount);
    static juce::String sf2GmCategoryForPreset(const soundfont::PresetInfo& preset);
    juce::File getContentRoot() const;
    void updateLibraryFilter();
    void focusLibrarySearch();
    void previewSelectedLibraryRow();
    te::AudioTrack* getTrackAt(int trackIndex) const;
    te::AudioTrack* getSelectedTrack() const;
    /** Says what the owner's keyboard knob turned, unless the Smart Controls show it already. */
    void showKeyboardKnob(te::Track& track, int index);
    void refreshAfterCommand();
    /** A first recording in an empty song: puts it on a track and offers to make the song from it. */
    void openFirstRecording(const juce::File& original, const juce::File& importFile, std::optional<juce::Point<int>> droppedAt);
    /** Imports files and says what could not be imported. Without a drop point they land at the playhead. */
    void importFiles(const juce::StringArray& files, std::optional<juce::Point<int>> droppedAt);
    /** The Quick Sampler a sound dropped here is meant for: on its strip or its track's header, and
        anywhere in its lane while it has no sound yet. */
    QuickSamplerPlugin* findSamplerAt(juce::Point<int> pos);
    void loadDroppedSample(QuickSamplerPlugin& sampler, const juce::File& file);
    /** File > Import Audio or MIDI: a file chooser, then importFiles at the playhead. */
    void importFilesInteractive();
    /** Puts the cursor in the ask line. */
    void askAuris();
    void setUpSpokenRequest();
    void showTalkState();
    void setUpNextSteps();
    void setUpMagentaParts();
    void doNextStep(const NextStep& step);
    komites::PartWriter::Place placeFor(const NextStep& step) const;
    void openSketchForDroppedClip(te::EditItemID clipId);
    void scanVst3Plugins();
    void installShortcutGuard(juce::Component& root);

    struct ScopedDocumentRefresh {
        explicit ScopedDocumentRefresh(bool& flag) noexcept : target(flag), previous(flag) { target = true; }
        ~ScopedDocumentRefresh() { target = previous; }
        bool& target;
        bool previous;
    };

    /** Keep what it returns until refreshViewsAfterDocumentChange: the views show the old song until then. */
    [[nodiscard]] std::unique_ptr<te::Edit> replaceDocumentEdit(std::unique_ptr<te::Edit> loaded);
    bool recoverAutosave(const SessionSafety::RecoveryInfo& info);
    void promptForMarkerRename(int markerId);
    std::vector<juce::ResizableWindow*> topLevelToolWindows() const;

    void chooseAndOpenProject();
    void promptForSaveTarget(std::function<void(const juce::File&)> onChosen, const juce::String& name = {});
    void saveProjectThen(std::function<void()> onSuccess);
    void performSaveToFile(const juce::File& target, bool markSaved, std::function<void()> onSuccess);
    void confirmDiscardChanges(const juce::String& actionLabel, std::function<void()> onProceed);
    void promptForRecovery(const SessionSafety::RecoveryInfo& info, std::function<void()> afterChoice);
    void refreshViewsAfterDocumentChange(bool selectFirstTrack);
    void updateWindowTitle();
    int menuBarWidth();
    juce::String getProjectDisplayName() const;
    void showSaveFailure(const juce::File& target);
    void noteDialogRequest(const juce::String& requestId, const juce::String& noticeMessage = {});
    void performApplicationQuit();
    void placeNoticeBanner();
    void updateAudioDeviceNotice();
    void updateMasterVolumeTooltip();
    bool isPianoRollEditFocused() const;
    void globalFocusChanged(juce::Component* focusedComponent) override;

    void paintControlBar(juce::Graphics& g, juce::Rectangle<int> area);
    void updateControlBarTimerState();
    juce::Rectangle<int> controlBarReadoutBounds() const;
    void paintLcdReadout(juce::Graphics& g, juce::Rectangle<int> area);
    void paintLibraryPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintInspectorPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintBottomPane(juce::Graphics& g, juce::Rectangle<int> area);

    juce::Rectangle<int> lcdFieldBounds(const juce::String& id) const;
    void showLcdMenu();
    void showCountInMenu();
    void showControlBarContextMenu();
    void showCustomizeControlBar();
    void applyControlBarSegments();
    void beginLcdEdit(LcdEditTarget target);
    void openLcdEditor(LcdEditTarget target, const juce::String& text, juce::Rectangle<int> bounds);
    void commitLcdEdit(bool apply);
    void showLegacyLowLatencyNotice();

    void timerCallback() override;
    void onSessionMutated() override;
    void onEditReplaced(te::Edit&) override;
    void onUiHighlightChanged() override;
    void cancelAndWaitForEditWork() override;

    AudioSession& session;
    NormaLookAndFeel laf;

    commands::CommandRegistry commandRegistry;
    std::unique_ptr<menus::MainMenuModel> menuModel;
    juce::MenuBarComponent menuBar;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::unique_ptr<juce::DocumentWindow> undoHistoryWindow;

    // Pane visibility state
    bool showLibrary = false;
    bool showInspector = true;
    bool inspectorAsked = false; ///< opened by hand in a song without tracks
    bool showBottomPane = false;
    bool debugFocusRing = false;
    bool debugTooltip = false;
    bool fileDropActive = false;
    BottomTab activeBottomTab = BottomTab::mixer;
    int selectedTrackIndex = 0;
    LoopbackServer* loopbackServer = nullptr;
    int selectedPatchIndex = 0;
    int hoveredLibraryRow = -1;
    int hoveredCategoryRow = -1;
    int libraryScrollOffset = 0;
    int libraryCategoryScrollOffset = 0;
    int libraryVisibleSlotCount = 0;
    int libraryCategoryVisibleSlotCount = 0;
    bool librarySf2BrowserActive = false;
    juce::File librarySf2File;
    juce::String librarySf2BankTitle;
    juce::String librarySf2Category = "All Sounds";
    int selectedSf2PresetRow = 0;
    int hoveredSf2Row = -1;
    std::vector<soundfont::PresetInfo> librarySf2AllPresets;
    std::vector<int> librarySf2VisibleIndices;
    std::vector<juce::Rectangle<int>> librarySf2RowBounds;
    juce::Rectangle<int> librarySf2BackBarBounds;
    juce::Rectangle<int> libraryCategoryListBounds;
    juce::Rectangle<int> libraryListBounds;

    // Cached layout rectangles
    juce::Rectangle<int> menuBarBounds;
    /** The song's name and whether it is saved, at the right end of the menu bar. */
    juce::Label songNameLabel;
    juce::Label volumeLabel;
    juce::Rectangle<int> controlBarBounds;
    juce::Rectangle<int> lcdBounds;
    juce::Rectangle<int> lcdTempoBounds;
    juce::Rectangle<int> lcdSignatureBounds;
    std::vector<ControlBarModel::LcdField> lcdFields;
    juce::Rectangle<int> libraryBounds;
    juce::Rectangle<int> librarySearchBounds;
    std::vector<juce::Rectangle<int>> libraryCategoryRowBounds;
    std::vector<juce::Rectangle<int>> libraryRowBounds;
    std::vector<LibraryCategoryEntry> libraryCategories;
    std::vector<LibraryRow> libraryRows;
    std::vector<int> visibleLibraryPatches;
    PatchLibrary patchLibrary;
    LibraryManifest libraryManifest;
    juce::File contentRoot;
    juce::Rectangle<int> inspectorBounds;
    juce::Rectangle<int> bottomPaneBounds;
    juce::Rectangle<int> dockSplitterBounds;
    std::unique_ptr<DockSplitter> dockSplitter;
    int dockMaxHeight = 0;
    int dockHeightAtDragStart = 0;
    juce::Rectangle<int> arrangeBounds;
    juce::Rectangle<int> inlineEqOverlayFrameBounds;
    int menuPreviewIndex = -1;
    int menuPreviewHighlight = 1;

    // Pane toggles
    VectorIconButton libraryBtn { "Library", KantusIcon::library, laf };
    VectorIconButton inspectorBtn { "Inspector", KantusIcon::inspector, laf };
    VectorIconButton mixerBtn { "Mixer", KantusIcon::mixer, laf };
    VectorIconButton editorBtn { "Piano Roll", KantusIcon::pianoRoll, laf };

    // Transport
    VectorIconButton rewindBtn { "Back", KantusIcon::fastRewind, laf };
    VectorIconButton forwardBtn { "Forward", KantusIcon::fastForward, laf };
    VectorIconButton playBtn { "Play", KantusIcon::play, laf };
    VectorIconButton stopBtn { "Stop", KantusIcon::stop, laf };
    VectorIconButton recordBtn { "Record", KantusIcon::record, laf };
    VectorIconButton cycleBtn { "Cycle", KantusIcon::cycle, laf };
    VectorIconButton clickBtn { "Metronome", KantusIcon::metronome, laf };
    VectorIconButton lowLatencyBtn { "Low latency", KantusIcon::lowLatency, laf };
    VectorIconButton tunerBtn { "Tuner", KantusIcon::tuner, laf };
    juce::TextButton replaceBtn { "Replace" };
    juce::TextButton punchBtn { "Autopunch" };
    juce::TextButton countInBtn { "1234" };
    juce::Slider masterVolumeSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    std::unique_ptr<ControlBarOutputMeter> outputMeter;
    VectorIconButton listEditorsBtn { "Event lists", KantusIcon::listEditors, laf };
    juce::TextButton komitesPillBtn { "Magenta" };
    std::uint64_t lastKomitesLateFrames = 0;
    juce::int64 lastKomitesLateSampleMs = 0;
    std::uint64_t recentKomitesLateFrames = 0;
    juce::String lastKomitesPillText;
    int lastKomitesPillTone = -1;
    juce::int64 lastKomitesPillTickMs = 0;
    juce::TextButton snapshotBtn { "A/B" };
    VectorIconButton moreControlsBtn { "More buttons", KantusIcon::chevronDown, laf };
    juce::StringArray hiddenControlBarItems;
    std::vector<ControlBarModel::Slot> controlBarSlots;
    ControlBarModel::Config controlBarConfig = ControlBarModel::Config::defaults();

    // Library pane action button
    juce::TextButton scanVst3Btn { "Look for New Plugins" };
    juce::TextEditor librarySearch;
    juce::ComboBox libraryViewBox;
    juce::ComboBox libraryCategoryBox;
    juce::ToggleButton libraryLinkToggle { "Match my track" };
    juce::TextButton libraryPreviewBtn { "Preview" };
    juce::String libraryCategory = "All";
    LibraryManifest::LibraryView libraryView = LibraryManifest::LibraryView::all;
    bool libraryLinkToSelection = true;
    juce::TextButton clearSearchBtn { "Clear" };
    LibraryListKeyTarget libraryKeyTarget;

    // Bottom pane header tab buttons & embedded editors
    juce::TextButton bottomMixerTabBtn { "Mixer" };
    juce::TextButton bottomEditorTabBtn { "Piano Roll" };
    juce::TextButton bottomPlayerTabBtn { "Magenta player" };
    juce::TextButton bottomJamTabBtn { "Jam" };
    juce::TextButton bottomSectionsTabBtn { "Sections" };
    juce::TextButton bottomAudioTabBtn { "Audio" };
    juce::Viewport dockedJamViewport;
    juce::Viewport dockedSectionsViewport;
    std::unique_ptr<komites::KomitesPlayerEditorView> dockedKomitesPlayerView;
    std::unique_ptr<komites::KomitesJamView> dockedJamView;
    std::unique_ptr<komites::SectionBandView> dockedSectionBandView;
    bool jamTabActive = false;
    te::EditItemID lastKomitesPlayerId;
    std::unique_ptr<AudioTrackEditorView> dockedAudioView;
    juce::String lastKnobTrackId;
    juce::int64 lastKnobEventMs = 0;

    // Real Wave 1 views
    std::unique_ptr<ArrangeTimelineComponent> arrangeView;
    std::unique_ptr<AgentBridgeClient> agentBridge;
    std::unique_ptr<ComposerComponent> composerView;
    std::unique_ptr<MusicalTypingWindow> musicalTyping;    std::unique_ptr<ChannelStripComponent> inspectorTrackStrip;
    std::unique_ptr<ChannelStripComponent> inspectorMasterStrip;
    std::unique_ptr<RegionInspectorComponent> regionInspector;
    std::unique_ptr<MixerViewComponent> mixerView;
    std::unique_ptr<PianoRollComponent> pianoRollView;
    std::unique_ptr<RightPaneHost> rightPane;
    std::unique_ptr<AskLineComponent> askLine;
    std::unique_ptr<SpokenRequest> spokenRequest;
    RecordingTempo recordingTempo;
    std::unique_ptr<NextSteps> nextSteps;
    std::unique_ptr<MagentaParts> magentaParts;
    std::unique_ptr<AurisCard> aurisCard;
    std::unique_ptr<HearBeforeVeil> hearBeforeVeil;
    std::unique_ptr<AurisWork> aurisWork;
    /** What Auris does right now, in plain words. Empty while thinking. */
    juce::String aurisActivity;
    std::unique_ptr<ChannelEqEditorView> inlineEqOverlayView;


    std::unique_ptr<juce::DialogWindow> settingsWindow;
    std::unique_ptr<juce::DialogWindow> komitesSettingsWindow;
    std::unique_ptr<juce::Component> settingsPreview;
    std::unique_ptr<komites::KomitesEngineService> komitesScreenshotService;
    /** Screenshot-only overlay (Session Player editor, alert): a child so the capture sees it. */
    std::unique_ptr<juce::Component> screenshotOverlay;
    juce::Point<int> screenshotOverlaySize { 0, 0 };
    juce::File screenshotTempRoot;
    juce::File makeScreenshotTempDir(const juce::String& tag);
    std::unique_ptr<juce::DialogWindow> builtInPluginWindow;
    std::unique_ptr<juce::DialogWindow> patternEditorWindow;
    std::unique_ptr<juce::DialogWindow> keyCommandsWindow;
    std::unique_ptr<juce::DialogWindow> shortcutsWindow;
    std::unique_ptr<juce::DialogWindow> aboutWindow;
    std::unique_ptr<juce::DialogWindow> customizeWindow;
    std::unique_ptr<juce::DialogWindow> essentialsWindow;
    std::unique_ptr<juce::DialogWindow> audioEditorWindow;
    std::unique_ptr<juce::DialogWindow> stemSeparationWindow;
    int examplesTurn = 0; ///< the ask line's examples take turns
    std::unique_ptr<juce::DialogWindow> humToBandWindow;
    HumToBandDialog* humToBandDialog = nullptr;
    std::unique_ptr<HumToBandDialog> headlessHumToBandDialog;
    RecordingDialog* recordingDialog = nullptr; // lives in humToBandWindow, or headless below
    std::unique_ptr<RecordingDialog> headlessRecordingDialog;
    PlayPartsWindow* playPartsWindow = nullptr; // the same
    std::unique_ptr<PlayPartsWindow> headlessPlayPartsWindow;
    std::unique_ptr<juce::DialogWindow> bounceWindow;
    std::unique_ptr<juce::DialogWindow> finishSongWindow;
    std::unique_ptr<juce::DialogWindow> soundWindow;
    std::unique_ptr<juce::DialogWindow> pluginManagerWindow;
    std::unique_ptr<FreezeController> freezeController;
    std::unique_ptr<juce::DocumentWindow> tunerWindow;
    PluginEditorWindowManager pluginEditorWindows;
    std::unique_ptr<juce::DocumentWindow> mixerPopOutWindow;
    std::unique_ptr<juce::DocumentWindow> pianoRollPopOutWindow;
    std::unique_ptr<juce::FileChooser> projectFileChooser;
    std::unique_ptr<juce::TextEditor> lcdEditor;
    LcdEditTarget lcdEditTarget = LcdEditTarget::none;
    LcdDragTarget lcdDragTarget = LcdDragTarget::none;
    int lcdDragStartY = 0;
    double lcdDragStartValue = 0.0;
    bool lcdDragMoved = false;
    bool lcdDragTransactionOpen = false;

    juce::String lastWindowTitle;
    bool hasControlBarTimerState = false;
    bool lastControlBarPlaying = false;
    bool lastControlBarRecording = false;
    bool hasControlBarReadout = false;
    double lastControlBarPositionSeconds = 0.0;
    juce::String lastControlBarReadout;
    bool hasControlBarLcdState = false;
    double lastControlBarBpm = 0.0;
    int lastControlBarTimeSigNum = 4;
    int lastControlBarTimeSigDen = 4;
    juce::String lastControlBarMidiActivity;
    ControlBarTimerCounters controlBarTimerCounters;
    juce::Array<te::EditItemID> lastRegionInspectorClipIds;
    juce::int64 lastSafetyTickMs = 0;
    juce::int64 lastRegionPollMs = 0;
    bool inDocumentRefresh = false;
    bool inRefreshAfterCommand = false;
    bool screenshotReviewCommentsShown = false;
    bool pendingExternalRefresh = false;
    bool libraryRowsLoaded = false;
    bool libraryArrowLoadPending = false;
    bool libraryArrowLoadSf2 = false;
    int libraryArrowLoadRow = -1;
    int libraryArrowLoadGeneration = 0;
    ArrowLoadTimer libraryArrowLoadTimer;
    juce::Random komitesVaryRandom;
    bool quitPromptActive = false;
    bool recoveryPromptActive = false;
    bool headlessDialogMode = false;
    juce::StringArray dialogRequests;
    juce::String lastNoticeText;
    std::function<void()> currentNoticeAction;
    bool lastSketchActive = false;
    bool rehearsalStripActive = false;
    juce::String rehearsalStripText;
    bool rehearsalStripClosed = false;
    juce::StringArray playedPassIds;      ///< players whose last pass the Keep bar offers
    bool playedAudio = false;             ///< and whether your mic or guitar played with them
    juce::int64 lookForPassesUntilMs = 0; ///< a pass is complete a moment after the stop
    juce::String keepBarText;
    bool keepBarClosed = false;
    bool wasPlayingForKeepBar = false;
    std::unique_ptr<NoticeBanner> noticeBanner;
    std::unique_ptr<KnobReadout> knobReadout;
    std::optional<AudioDeviceState> forcedAudioDeviceState;
    AudioDeviceSnapshot forcedSavedAudioDevice;
    AudioDeviceSnapshot forcedActualAudioDevice;
    bool audioDeviceNoticeActive = false;
    juce::String audioDeviceNoticeShownText;
    /** The device notice text the owner closed; it stays closed until the text changes. */
    juce::String audioDeviceNoticeClosedText;
    juce::int64 lastAudioDeviceNoticeCheckMs = 0;
    juce::int64 lastAudioReconnectPollMs = 0;
    enum class EditorFocus { arrange, pianoRoll };
    EditorFocus lastEditorFocus = EditorFocus::arrange;
    bool masterVolumeGestureOpen = false;
    std::function<void()> applicationQuitAction;
    AppearanceChoice appearanceChoice = AppearanceChoice::dark;
    int currentScreensetIndex = 0; // 0 means no screenset is current.
    juce::Point<int> lastMousePosition { -1, -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

} // namespace kantus
