#pragma once

#include "engine/AutosaveWriter.h"
#include "engine/ToolSettings.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>
#include <optional>
#include <functional>
#include <limits>
#include <atomic>
#include <cstdint>
#include <thread>
#include <unordered_map>
#include <vector>

namespace kantus {

namespace te = tracktion;

class LeadInWatcher;
class PluginHostManager;
class TrimPlugin;

/** High-level DAW project, track, clip, take-folder, library patch, undo/redo, and bounce controller. */
class ProjectController {
public:
    /** The name of a region that the last recording cut, once. A loop or a stretched region can't
        become a take. */
    juce::String consumeCutRegionName() { return std::exchange(cutRegionName, {}); }

    /** Version of the stored project format. Bump it when stored data changes meaning and add the
        step to migrateProject. A project saved before versioning has no version and reads as 0. */
    static constexpr int kProjectFormatVersion = 1;

    struct CompSegment {
        int takeIndex = 0;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };

    enum class TakeFolderKind {
        audio,
        midi
    };

    enum class OverlapRecordingMode {
        takeFolder,
        merge,
        replace,
        newTrack
    };

    struct TakeInfo {
        juce::String name;
        juce::File audioFile;
        juce::ValueTree midiSequence;
        int midiNoteCount = 0;
        double startBeat = 0.0;
        double lengthBeats = 4.0;
        /** Free-form JSON kept with the take, for reference only (Komites players store role,
            style, guidance and seed here). Empty for ordinary recordings. */
        juce::String metadataJson;
        /** Where in its file the take starts, and its level, as the region had them. */
        double sourceOffsetSeconds = 0.0;
        float gainDb = 0.0f;
    };

    struct TakeFolderInfo {
        juce::String id;
        TakeFolderKind kind = TakeFolderKind::audio;
        double startBeat = 0.0;
        double endBeat = 0.0;
        bool expanded = false;
        int activeTakeIndex = -1;
        std::vector<TakeInfo> takes;
        std::vector<CompSegment> compSegments;
    };

    struct MidiNoteData {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 0.5;
        int velocity = 100;
        bool muted = false;
    };

    ProjectController(te::Engine& engine, te::Edit& edit);
    ~ProjectController();

    ProjectController(const ProjectController&) = delete;
    ProjectController& operator=(const ProjectController&) = delete;

    void setEdit(te::Edit& newEdit);
    te::Engine& getEngine() noexcept { return *engine; }
    te::Edit& getEdit() noexcept { return *edit; }
    const te::Edit& getEdit() const noexcept { return *edit; }

    // Track CRUD & management
    te::AudioTrack* addAudioTrack(const juce::String& name = {});
    te::AudioTrack* addMidiTrack(const juce::String& name = {});
    /** Creates an Aux Bus track hosting an AuxReturnPlugin for the given Tracktion bus index (0-based by default). */
    te::AudioTrack* addAuxBusTrack(const juce::String& name, int busNumber);
    te::FolderTrack* createTrackStack(const juce::Array<te::Track*>& tracks, bool summing, const juce::String& name);
    /** The mixer strip list, including user stack masters but not internal conductors. */
    std::vector<te::Track*> getMixableTracks() const;
    /** Finds an audio track or a user stack folder by item id. */
    te::Track* findAnyTrackById(const juce::String& trackId) const;
    /** Folder stack fader: the submix volume plugin, or the VCA of a plain folder. */
    void setStackVolumeNormalized(te::FolderTrack& stack, float normalized);
    float getStackVolumeNormalized(const te::FolderTrack& stack) const;
    /** Copies the track with its instrument, effects, volume curve, regions and takes onto a new track
        right below it. A Magenta player stays one. copyClips false leaves out all that plays: a new
        track with the same settings. One undo step labelled `label`. */
    te::AudioTrack* duplicateTrack(te::AudioTrack& track, bool copyClips = true,
                                   const juce::String& label = "Duplicate Track");
    bool deleteTrack(te::Track& track);
    /** True while something is being recorded on the track, or on one inside it. It can't be deleted
        then, and its R button and its input stay as they are. */
    bool isBeingRecorded(te::Track& track) const;
    /** Moves the playhead. Not while recording: the engine would end the recording there. */
    bool movePlayhead(te::TimePosition position);
    bool movePlayheadToBeat(double beat);
    /** Told when one of these was tried during a recording. */
    std::function<void()> onWaitsForRecording;
    void renameTrack(te::Track& track, const juce::String& newName);

    // Master safety & bus allocation
    int getMasterPreLimiterInsertIndex() const;
    int allocateNextAuxBusNumber() const;

    // Project templates / resets
    /** What a song without content starts with: no track at all (the start screen shows), or one audio
        and one MIDI track with their usual effects. */
    enum class FirstTracks { none, audioAndMidi };
    void resetToEmptyProject(PluginHostManager& host, FirstTracks firstTracks = FirstTracks::audioAndMidi);
    void resetToStarterDemo(PluginHostManager& host);

    // Canonical Arm / Input Monitoring helpers
    bool isTrackArmed(const te::AudioTrack& track) const;
    void setTrackArmed(te::AudioTrack& track, bool armed);
    /** Audio tracks: the track's own I button, nothing else. Arming never turns it on, and
        Auto Input Monitoring (off by default) never lights it. MIDI tracks: live MIDI play. */
    bool isTrackMonitoring(const te::AudioTrack& track) const;
    void setTrackMonitoring(te::AudioTrack& track, bool monitoring);
    /** Both start an undo step with a name of its own, for a button or a key. */
    void clickTrackArmed(te::AudioTrack& track, bool armed);
    void clickTrackMonitoring(te::AudioTrack& track, bool monitoring);

    /** Set by AudioSession when real audio hardware is open. Tracktion frees its playback context
        when the transport stops, and without one the edit has no input devices at all: arming
        binds nothing and Record from stop is refused. With live hardware, arming, input and
        monitoring changes first make sure the context exists. */
    void setLiveHardwareOpen(bool open) noexcept { liveHardwareOpen = open; }

    /** Puts the live MIDI keyboard on a kit's conductor when a kit track is selected, so
        playing the keyboard triggers the pads while stopped and during playback. */
    void prepareLiveMidiForTrack(te::AudioTrack& track);
    /** Puts the live MIDI keyboard on a MIDI summing stack's conductor. */
    void prepareLiveMidiForStack(te::FolderTrack& stack);
    /** Makes the preferred MIDI keyboard play the selected MIDI track live, as Logic does.
        Pass nullptr when the setting is off or nothing selected is a MIDI track. */
    void followSelectedTrackWithKeyboard(te::AudioTrack* selected);

    void recalculatePlayInStopEnabled();

    /** The hardware input an audio track records from, like Logic's Input menu: a 0-based
        hardware channel and mono or stereo. channel < 0 is No Input. A stereo input always
        starts on an even channel (Input 1-2, 3-4). */
    struct TrackInput {
        int channel = -1;
        bool stereo = false;
        bool isNone() const noexcept { return channel < 0; }
    };

    /** The track's chosen input: the stored choice, or for an older project the input its live
        routes imply. */
    TrackInput getTrackInput(const te::AudioTrack& track) const;
    /** Stores the track's input and binds it, keeping its arm state; one undo step. Switching a
        pair between mono and stereo rebuilds Tracktion's devices, and the binding completes in
        reapplyTrackInputs when the rebuild is announced. False for MIDI and bus tracks or an
        input the interface does not have. */
    bool setTrackInput(te::AudioTrack& track, TrackInput input);
    /** Whether the track's input is live now (false with No Input, or while the pair it wants is
        the wrong shape because another track uses it the other way). */
    bool isTrackInputBound(const te::AudioTrack& track) const;
    /** Binds every audio track to its stored input and restores its arm state. Call after a
        project loads and whenever Tracktion's device list is rebuilt. Never changes the layout. */
    void reapplyTrackInputs();
    /** At device open and project load: stores an input on tracks of older projects (from their
        live routes), then makes every input mono except the pairs a track wants as stereo. */
    void normaliseInputLayout();
    /** Input channels on the open audio device (0 when headless). */
    int getHardwareInputChannelCount() const;
    /** Sets initial track input intent without creating an undo step or touching live devices. */
    static void seedTrackInput(te::AudioTrack& track, TrackInput input)
    {
        track.state.setProperty(kTrackInputChannelProp, input.channel, nullptr);
        track.state.setProperty(kTrackInputStereoProp, input.stereo, nullptr);
    }
    static bool hasExplicitTrackInput(const te::AudioTrack& track)
    {
        return track.state.hasProperty(kTrackInputChannelProp);
    }
    /** "Input 1", "Input 1-2" or "No Input". */
    static juce::String describeTrackInput(TrackInput input);

    /** One assigned hardware input channel on a track. */
    struct InputRouteInfo {
        juce::String deviceName;
        int channelIndex = 0; ///< 0-based hardware channel
    };

    /** The hardware channels feeding a track, in channel order: one for mono, two for stereo. */
    std::vector<InputRouteInfo> getTrackInputRoutes(const te::AudioTrack& track) const;
    /** Older entry point for setTrackInput. An empty deviceName is No Input. When deviceName is a
        Tracktion wave input device, firstChannel counts from that device's first channel;
        otherwise (the audio interface's name) firstChannel is the hardware channel. */
    bool setTrackInputRouting(te::AudioTrack& track,
                              const juce::String& deviceName,
                              int firstChannel,
                              bool stereo);

    // Undoable mute / solo (Tracktion's setMute uses a null UndoManager, so the
    // state property is written through the edit's manager instead).
    void setTrackMuted(te::Track& track, bool muted);
    void setTrackSoloed(te::Track& track, bool soloed);

    /** The track a mute or solo acts on: the kit folder for a conductor, the track itself else. */
    static te::Track& getMuteSoloTarget(te::Track& track);

    // Arrange header state (power, protect, hide, colour, pan)
    void setTrackPowered(te::Track& track, bool powered);
    bool isTrackPowered(const te::Track& track) const;
    void setTrackProtected(te::Track& track, bool protectedFlag);
    bool isTrackProtected(const te::Track& track) const;
    void setTrackHidden(te::Track& track, bool hidden);
    bool isTrackHidden(const te::Track& track) const;
    void setShowHiddenTracks(bool show);
    bool areHiddenTracksShown() const;
    void setTrackColour(te::Track& track, juce::uint32 argb);
    juce::uint32 getTrackColour(const te::Track& track, juce::uint32 fallback) const;
    void setTrackPan(te::Track& track, float pan);
    float getTrackPan(const te::Track& track) const;

    // Undoable level controls. Tracktion's setSliderPos / setPan write the parameter
    // value with a null UndoManager, so the state property is written directly.
    void setTrackVolumeNormalized(te::AudioTrack& track, float normalized);
    void setTrackPan(te::AudioTrack& track, float pan);
    void setMasterVolumeNormalized(float normalized);
    void setMasterPan(float pan);
    void setAuxSendGainDb(te::AuxSendPlugin& send, float db);
    /** Sends a track to a bus after its fader. A track with a send keeps it, and only its bus changes. */
    te::AuxSendPlugin* addSend(te::AudioTrack& track, int busNumber, float db);

    /** This name, with a number after it when another track has it already. */
    juce::String freeTrackName(const juce::String& name, const te::Track* except = nullptr) const;
    /** Names a track after its sound, unless the user has given it a name. */
    void nameTrackAfterSound(te::AudioTrack& track, const juce::String& sound);

    // Pre-fader Trim stage (hidden internal plugin)
    TrimPlugin* findTrackTrim(te::Track& track) const;
    TrimPlugin* getOrCreateTrackTrim(te::AudioTrack& track, juce::UndoManager* um);
    float getTrackTrimDb(const te::Track& track) const;
    /** Writes Trim as one undo step unless an undo manager is supplied. */
    void setTrackTrimDb(te::Track& track, float db, juce::UndoManager* um = nullptr);
    TrimPlugin* findMasterTrim() const;
    TrimPlugin* getOrCreateMasterTrim(juce::UndoManager* um);
    float getMasterTrimDb() const;
    void setMasterTrimDb(float db, juce::UndoManager* um = nullptr);

    // Dim Solo: non-soloed tracks attenuate instead of muting
    bool isDimSoloEnabled() const;
    float getDimSoloDb() const;
    bool isTrackSoloed(const te::Track& track) const;
    /** Resolves the conductor's mute to the kit folder, like isTrackSoloed. */
    bool isTrackMuted(const te::Track& track) const;
    /** Recomputes every Trim dim gain from the current solo state. */
    void refreshDimSoloGains(juce::UndoManager* um);
    /** Enables or disables Dim Solo and persists the attenuation in the Edit state. */
    void setDimSolo(bool enabled, float dimDb);

    // Track classification helpers
    static bool isAuxBusTrack(const te::AudioTrack& track);
    /** An audio track that Magenta made from a recording; it is drawn in Magenta's colour. */
    static bool isMadeByMagenta(const te::AudioTrack& track);
    static void setMadeByMagenta(te::AudioTrack& track);
    static bool isMidiTrack(const te::AudioTrack& track);

    // Project save/load & WAV bounce
    bool saveProjectBundle(const juce::File& bundleDir);
    /** Format version of the project last loaded into this controller. A different edit
        (a new project) reports the current version. */
    int getLoadedFormatVersion() const;
    /** Empty unless the loaded project was saved by a newer Kantus build or its file is damaged,
        then it says so. */
    juce::String getLoadedFormatWarning() const;
    /** Names of clip, take and sampler source files that do not exist, plus plugins
        Tracktion could not create or that are missing. Empty when all references resolve. */
    juce::StringArray getMissingReferences() const;
    /** Static form of getMissingReferences for a loaded Edit that is not attached to this controller. */
    static juce::StringArray collectMissingReferences(const te::Edit& editToScan);
    /** One plain notice listing at most five missing names, then "and N more". */
    static juce::String formatMissingReferencesNotice(const juce::StringArray& names);
    juce::String getMissingReferencesNotice() const;
    /** Applies the data steps from fromVersion up to kProjectFormatVersion. Called once after load. */
    static void migrateProject(te::Edit& editToMigrate, int fromVersion);
    /** Installs runtime-only bypass hooks so every save, render and export writes a
        project with every plugin at its saved enabled value and then restores the
        runtime bypass. Called by AudioSession; tests may leave them empty. */
    void setRuntimeBypassHooks(std::function<void()> suspendBypass,
                               std::function<void()> resumeBypass);
    /** Installs the session's render claim, so an async export and every other render
        entry point share one busy state. Called by AudioSession; tests may leave them empty. */
    void setRenderClaimHooks(std::function<bool()> claimRender,
                             std::function<void()> releaseRender);
    /** Called after a durable but non-undoable change, so the session revision moves. */
    void setDurableStateChangeCallback(std::function<void()> callback);
    /** Installs the plugins a runtime-only mode has bypassed (Low Latency Mode), so a save
        records the enabled flag the project owns without touching the live graph. Returns
        the list fresh; called on the message thread while a snapshot is taken. */
    void setRuntimeBypassedPluginIdsProvider(std::function<std::vector<te::EditItemID>()> provider);
    /** Installs a waiter that returns once a queued background autosave write finished, so a
        manual save never writes while the writer holds the same state. Message thread only. */
    void setPendingAutosaveWaiter(std::function<void()> waiter);
    /** Writes a bundle to disk. markSaved == false is the autosave path: the edit's
        changed status and the clip references stay untouched. */
    bool writeProjectBundle(const juce::File& bundleDir, bool markSaved);
    /** Writes a plain *.tracktionedit project file atomically. */
    bool writeEditFile(const juce::File& editFile, bool markSaved);
    /** Writes edit.state to targetFile through temp file, flush and rename. */
    bool writeEditStateAtomically(const juce::File& targetFile);
    /** Paths/flags to apply to the live Edit only after a manual save succeeds. */
    struct ManualSaveRepoint {
        struct ClipSource {
            te::EditItemID clipId;
            juce::String storedPath;
        };
        struct TakeSource {
            te::EditItemID trackId;
            juce::String folderId;
            bool legacyFolder = false;
            int takeIndex = 0;
            juce::String storedPath;
        };
        struct SamplerSource {
            te::EditItemID pluginId;
            juce::String storedPath;
        };
        juce::File editFile;
        bool setRetriever = false;
        bool alwaysUseRelativePaths = false;
        std::vector<ClipSource> clips;
        std::vector<TakeSource> takes;
        std::vector<SamplerSource> samplers;
    };

    /** Applies the planned retriever/clip/take/sampler changes after a successful save. */
    void applyManualSaveRepoint(const ManualSaveRepoint& repoint);

    /** Prepares directories/assets/XML plan for background manual or autosave write (`E4-01`, `X2-08`). */
    struct AsyncSavePlan {
        juce::File stateFile;
        juce::File ensureAudioDir;
        std::unique_ptr<juce::XmlElement> snapshot;
        std::vector<AutosaveWriter::AssetCopy> assets;
        ManualSaveRepoint repoint;
    };

    /** Message thread: collects an autosave plan (directories, asset copy list, snapshot XML)
        without touching disk on the message thread. Live clip references stay untouched. */
    bool prepareAutosavePlan(const juce::File& target, AsyncSavePlan& plan);
    /** Message thread: prepares a manual bundle or plain-edit save plan and snapshot XML so all
        directory creation, asset copies, XML serialisation, FlushFileBuffers and cleanup run off the
        message thread (`X2-08`). */
    bool prepareManualSavePlan(const juce::File& target,
                               bool isPlainEdit,
                               bool markSaved,
                               AsyncSavePlan& plan,
                               juce::File* outEditFileForMarkSaved = nullptr);
    /** Message thread: makes an autosave target ready and returns the state file to write.
        A bundle target gets its folder and a copy of the audio assets (names preserved);
        a plain edit file is used as is. The live clip references are never repointed. */
    juce::File prepareAutosaveTarget(const juce::File& target);
    /** Message thread: flushes plugin state (third-party getStateInformation runs here),
        copies the edit state and patches runtime-only bypass flags in the copy. The live
        edit is not restructured and no plugin is enabled or disabled on the audio graph. */
    std::unique_ptr<juce::XmlElement> createSaveSnapshotXml(const ManualSaveRepoint* repoint = nullptr);
    std::unique_ptr<te::Edit> loadProjectBundle(const juce::File& bundleDir);
    bool exportWav(const juce::File& outWav, std::optional<te::TimeRange> range = std::nullopt);

    struct ExportOptions {
        std::optional<te::TimeRange> range;
        int bitDepth = 24;
        bool normalize = false;
        double normalizeCeilingDb = -1.0;
        bool dither = false;
    };

    struct ExportResult {
        bool success = false;
        int bitDepth = 24;
        bool normalized = false;
        bool dithered = false;
        float peakDb = -100.0f;
        juce::String error;
    };

    /** Exports with range, peak normalize and TPDF dither options. */
    ExportResult exportWav(const juce::File& outWav, const ExportOptions& options);

    /** Runs an export on a background thread. The callback runs on the message thread. */
    bool exportWavAsync(const juce::File& outWav,
                        const ExportOptions& options,
                        std::function<void(const ExportResult&)> callback = {});
    void cancelExport();

    /** Cancels a running export and waits for its worker to exit. Message thread only. */
    void cancelAndWaitForExport();

    bool isExportRunning() const noexcept { return exportRunning.load(std::memory_order_acquire); }
    float getExportProgress() const noexcept { return exportProgress.load(std::memory_order_acquire); }
    bool didLastExportRunOffMessageThread() const noexcept
    {
        return exportRanOffMessageThread.load(std::memory_order_acquire);
    }

    /** Cycle range when cycle is on, otherwise no range (the whole edit). */
    std::optional<te::TimeRange> getDefaultExportRange() const;

    ExportResult getLastExportResult() const { return lastExportResult; }

    // Undo / Redo
    /** While recording, this ends the recording and takes back that alone. Redo returns it. */
    bool undo();
    bool redo();
    /** Reverts the open transaction; used by batch rollback, with the parameter re-projection. */
    void undoCurrentTransactionOnly();
    bool canUndo() const;
    bool canRedo() const;
    juce::String getUndoDescription() const;

    // Clip clipboard & Logic editing ops (all undoable)
    void splitClipsAtPlayhead(const juce::Array<te::Clip*>& clips);
    /** Splits the regions, and the take folder of a clip that plays takes. False when none reaches
        across that beat. One undo step. */
    bool splitClipsAt(const juce::Array<te::Clip*>& clips, double beat, const juce::String& undoName);
    /** Inserts an audio file as a clip at a beat position, one undo step. */
    te::Clip* importAudioFile(te::AudioTrack& track, const juce::File& file, double startBeat);
    te::Clip* duplicateClip(te::Clip& clip);
    void setClipFades(te::AudioClipBase& clip, double fadeInSec, double fadeOutSec);
    void setClipLooping(te::Clip& clip, bool enabled, te::TimeDuration totalLength);

    // Arrange drag mode policies, persisted in the Edit state.
    void setDragModePolicy(DragModePolicy policy);
    DragModePolicy getDragModePolicy() const;
    /** Moves a clip, applying overlap, no-overlap, crossfade or shuffle right policy. */
    bool moveClipByPolicy(te::Clip& clip, double newStartBeat);
    /** Deletes a clip, closing the gap when shuffle left is active. */
    bool deleteClipByPolicy(te::Clip& clip);

    // Alias clips: MIDI clips that share one note group.
    static bool isAliasClip(const te::Clip& clip);
    te::MidiClip* createAliasClip(te::MidiClip& source, double startBeat);
    bool convertAliasToReal(te::MidiClip& clip);
    /** Copies the source clip's notes into every other clip in its alias group. */
    void syncAliasGroup(te::MidiClip& source, juce::UndoManager* um);

    bool copyClips(const juce::Array<te::Clip*>& clips);
    bool cutClips(const juce::Array<te::Clip*>& clips);
    bool hasClipClipboard() const noexcept { return !clipClipboard.empty(); }
    std::vector<te::EditItemID> pasteClipsAtPlayhead(te::AudioTrack& targetTrack, double playheadBeat);
    std::vector<te::EditItemID> repeatClips(const juce::Array<te::Clip*>& clips, const juce::String& undoName = "Repeat Regions");
    /** The takes a clip plays, as track and folder; the folder's id is empty for a region of its own. */
    std::pair<te::AudioTrack*, juce::String> takesPlayedBy(const te::Clip& clip) const;
    void toggleClipMute(const juce::Array<te::Clip*>& clips);
    struct JoinResult {
        std::vector<te::EditItemID> regions; // one for each track where regions became one
        juce::String problem;                // why nothing was joined, for the user
    };
    /** Makes one region of these on every track with two or more: notes as they play, with their
        loops, and recordings as one new file, without the track's effects and fader. */
    JoinResult joinClips(const juce::Array<te::Clip*>& clips);
    void nudgeClips(const juce::Array<te::Clip*>& clips, double beatDelta);

    // Headless MIDI clipboard helpers
    void copyMidiNotes(const std::vector<MidiNoteData>& notes);
    bool hasMidiNoteClipboard() const noexcept { return !midiNoteClipboard.empty(); }
    const std::vector<MidiNoteData>& getMidiNoteClipboard() const noexcept { return midiNoteClipboard; }

    // Vocal Take Folders & Quick Swipe Comping (non-destructive, persisted in track ValueTree)
    void addTakeToFolder(te::AudioTrack& track,
                         const juce::File& wavFile,
                         double startBeat,
                         double lengthBeats,
                         const juce::String& label = {});
    int getTakeCount(const te::AudioTrack& track) const;
    std::vector<TakeInfo> getTakes(const te::AudioTrack& track) const;
    std::vector<CompSegment> getCompSegments(const te::AudioTrack& track) const;
    bool isTakeFolderExpanded(const te::AudioTrack& track) const;
    void setTakeFolderExpanded(te::AudioTrack& track, bool expanded);
    void applyQuickSwipeComp(te::AudioTrack& track, int takeIndex, double startBeat, double endBeat);
    bool flattenTakeFolder(te::AudioTrack& track, double crossfadeSeconds = 0.010);
    /** Asked for each recorded audio lap; true leaves it out of the song. */
    std::function<bool(const te::AudioTrack&, const juce::File&)> isEmptyLap;
    /** Stops a running recording as the Stop button does and goes back to where it began. */
    std::function<void()> endRecording;
    bool ingestRecordedClips(te::AudioTrack& track,
                             const juce::Array<te::Clip*>& recordedClips,
                             bool wasCycleRecording,
                             bool openTransaction = true);

    // Per-region Take Folders (audio + MIDI), migration, and overlap recording policy
    static void migrateLegacyTakeFolders(te::Edit& targetEdit);
    static juce::String overlapModeToString(OverlapRecordingMode mode);
    static std::optional<OverlapRecordingMode> overlapModeFromString(const juce::String& text);

    OverlapRecordingMode getOverlapAudioMode() const;
    bool setOverlapAudioMode(OverlapRecordingMode mode);
    OverlapRecordingMode getOverlapMidiMode() const;
    bool setOverlapMidiMode(OverlapRecordingMode mode);

    std::vector<TakeFolderInfo> getTakeFolders(const te::AudioTrack& track) const;
    std::optional<TakeFolderInfo> getTakeFolder(const te::AudioTrack& track, const juce::String& folderId) const;
    /** True when the track holds at least one take folder. Stops at the first match and
        builds no info, so paint can ask it every frame (plan 22 item E-05). */
    bool hasTakeFolders(const te::AudioTrack& track) const;
    juce::String findOverlappingTakeFolderId(const te::AudioTrack& track,
                                             double startBeat,
                                             double endBeat,
                                             std::optional<TakeFolderKind> kindFilter = std::nullopt) const;
    juce::String addTakeToRegionFolder(te::AudioTrack& track,
                                       const juce::String& folderId,
                                       const TakeInfo& take,
                                       TakeFolderKind kind,
                                       bool openTransaction = true,
                                       bool activateAndSync = true);
    /** Adds a take and lets it play alone over its bars, whatever take folders lie there: it joins
        the first folder it overlaps (a new one when there is none), with the regions under it, and
        any further folder gives up those bars in its comp. No take is lost. The caller owns the undo step.
        Returns the folder's id, empty on failure. */
    juce::String addTakeInPlace(te::AudioTrack& track, const TakeInfo& take, TakeFolderKind kind);
    /** Nothing of the track's takes sounds in these bars any more. They keep their takes. The caller
        owns the undo step. False when nothing sounded there. */
    bool silenceTakes(te::AudioTrack& track, double startBeat, double endBeat, TakeFolderKind kind);
    /** As if the track were empty in these bars: folders that lie inside go, the others are silent
        there and keep their takes. One undo step. False when there was nothing. */
    bool clearTakes(te::AudioTrack& track, double startBeat, double endBeat);
    /** Changes what a take remembers about how it was made. The caller owns the undo step. */
    bool setTakeMetadata(te::AudioTrack& track, const juce::String& folderId, int takeIndex, const juce::String& json);
    /** Another number after every change to the song's state. */
    std::uint64_t getEditRevision() const noexcept { return editStateRevision; }
    bool isTakeFolderExpanded(const te::AudioTrack& track, const juce::String& folderId) const;
    void setTakeFolderExpanded(te::AudioTrack& track, const juce::String& folderId, bool expanded);
    void applyQuickSwipeComp(te::AudioTrack& track,
                             const juce::String& folderId,
                             int takeIndex,
                             double startBeat,
                             double endBeat,
                             bool openTransaction = true);
    bool selectActiveTake(te::AudioTrack& track, const juce::String& folderId, int takeIndex);
    bool selectAdjacentTake(te::AudioTrack& track, const juce::String& folderId, int delta);
    bool flattenTakeFolder(te::AudioTrack& track,
                           const juce::String& folderId,
                           double crossfadeSeconds = 0.010);
    /** Removes the folder and the comp clips it plays through; the take files stay on disk.
        One undo step. */
    bool deleteTakeFolder(te::AudioTrack& track, const juce::String& folderId);
    /** Removes one take; the comp drops its sections (or plays the newest take when nothing is
        left). Deleting the only take deletes the folder. One undo step. */
    bool deleteTake(te::AudioTrack& track, const juce::String& folderId, int takeIndex);
    /** Removes the takes no comp section uses (Logic's Delete Unused Takes). Returns how many. */
    int deleteUnusedTakes(te::AudioTrack& track, const juce::String& folderId);
    /** True when the clip is a generated comp preview clip owned by a take folder. */
    static bool isTakeCompClip(const te::Clip& clip);
    /** Moves every take and comp segment of the folder by deltaBeats and rebuilds its comp clips. */
    bool shiftTakeFolder(te::AudioTrack& track, const juce::String& folderId, double deltaBeats);
    /** Clones the folder with a fresh id, shifted by deltaBeats, rebuilds its comp clips and returns
        the new folder id (empty on failure). With a range, the copy has only those bars of every take.
        It lands on the same track, or on another one. */
    juce::String copyTakeFolder(te::AudioTrack& track, const juce::String& folderId, double deltaBeats,
                                double fromBeat = 0.0, double toBeat = std::numeric_limits<double>::infinity(),
                                te::AudioTrack* onto = nullptr);
    /** Makes two folders of one: every take is cut there, and both play what the one played. The left
        one keeps the id. False when the folder doesn't reach across that beat. One undo step. */
    bool splitTakeFolder(te::AudioTrack& track, const juce::String& folderId, double beat);

    te::InputDeviceInstance* ensureInputDeviceAssignedForTest(te::AudioTrack& track)
    {
        return ensureInputDeviceAssigned(track);
    }
    /** Test hook: makes findPreferredInputDeviceForTrack pick the MIDI input with this
        instance's device name. Pass nullptr to restore the normal lookup. */
    void setPreferredMidiInputForTest(te::InputDeviceInstance* instance) noexcept
    {
        preferredMidiInputForTestName = instance != nullptr ? instance->getInputDevice().getName()
                                                            : juce::String{};
    }
    /** The same for a keyboard that isn't there yet. */
    void setPreferredMidiInputNameForTest(const juce::String& name) { preferredMidiInputForTestName = name; }

private:
    /** isBeingRecorded, and says so. */
    bool waitsForRecording(te::Track& track) const;

    struct CopiedClipEntry {
        juce::ValueTree state;
        /** Start relative to the copy anchor. Multi-clip copies anchor on the bar that holds
            the earliest clip, so an in-bar pickup keeps its exact beat position. */
        double relativeStartBeats = 0.0;
        int relativeTrackOffset = 0;
        /** The track the clip was copied from, so a multi-track section pastes back onto the
            same tracks no matter which track is selected when Paste runs. */
        te::EditItemID sourceTrackId;
        int sourceTrackOrderIndex = 0;
        bool isMidi = false;
    };

    static const juce::Identifier kTrackKindProp;
    static const juce::Identifier kMadeByMagentaProp;
    static const juce::Identifier kFormatVersionProp;
    static const juce::Identifier kBusNumberProp;
    static const juce::Identifier kTrackArmedProp;
    static const juce::Identifier kTrackMonitoringProp;
    static const juce::Identifier kTrackInputChannelProp;
    static const juce::Identifier kTrackInputStereoProp;
    static const juce::Identifier kTakeFoldersNode;
    static const juce::Identifier kTakeFolderNode;
    static const juce::Identifier kFolderIdProp;
    static const juce::Identifier kFolderKindProp;
    static const juce::Identifier kActiveTakeProp;
    static const juce::Identifier kTakesListNode;
    static const juce::Identifier kAliasGroupProp;
    static const juce::Identifier kTakeItemNode;
    static const juce::Identifier kCompListNode;
    static const juce::Identifier kCompSegmentNode;
    static const juce::Identifier kExpandedProp;
    static const juce::Identifier kTakeNameProp;
    static const juce::Identifier kTakeFileProp;
    static const juce::Identifier kMidiNoteCountProp;
    static const juce::Identifier kTakeMetadataProp;
    static const juce::Identifier kTakeOffsetProp;
    static const juce::Identifier kTakeGainProp;
    static const juce::Identifier kStartBeatProp;
    static const juce::Identifier kLengthBeatsProp;
    static const juce::Identifier kEndBeatProp;
    static const juce::Identifier kTakeIndexProp;
    static const juce::Identifier kTakeCompClipProp;
    static const juce::Identifier kTakeFolderIdProp;
    static const juce::Identifier kRecordSettingsNode;
    static const juce::Identifier kOverlapAudioProp;
    static const juce::Identifier kOverlapMidiProp;

    te::InputDeviceInstance* findPreferredInputDeviceForTrack(const te::AudioTrack& track) const;
    te::InputDeviceInstance* ensureInputDeviceAssigned(te::AudioTrack& track);
    /** Binds one audio track to its stored input at Tracktion slot 0 and drops it from every
        other wave input; sets record enable from the arm property. Returns the bound instance. */
    te::InputDeviceInstance* applyTrackInput(te::AudioTrack& track, juce::UndoManager* um);
    /** Asks Tracktion to make the pair holding that channel mono or stereo, if it is not already. */
    void requestInputLayout(TrackInput input);
    /** True when the edit has live inputs of the track's kind (wave for audio, a physical MIDI
        device for MIDI); false headless, where the arm property stands in for the device. */
    bool hasLiveInputsFor(const te::AudioTrack& track) const;
    /** With live hardware, allocates Tracktion's playback context when it is missing. */
    void ensureLiveInputContext();
    /** A wave input's monitor mode is per device in Tracktion: on when any track bound to it has
        its I button on; with Auto Input Monitoring on, automatic while one of them is armed;
        otherwise off. */
    void applyWaveMonitorMode(te::InputDeviceInstance& instance);
    /** A MIDI input's monitor mode is per device in Tracktion: on when a destination has its I
        button on or is the followed track; automatic while a destination is recording-enabled
        and Auto Input Monitoring is on; otherwise off. */
    void applyMidiMonitorMode(te::InputDeviceInstance& instance);
    /** The input instance that carries a track in its destination list, or nullptr. */
    te::InputDeviceInstance* findMidiInputCarrying(te::EditItemID trackId) const;
    bool liveHardwareOpen = false;
    juce::String preferredMidiInputForTestName;
    te::EditItemID keyboardTrack;     ///< the track the keyboard is to follow, with or without a keyboard
    te::EditItemID followedMidiTrack; ///< the one it plays now
    bool followedMidiTrackAddedByFollow = false;
    bool followedMidiMonitorSuppressed = false;
    juce::File resolveTakeFilePath(const juce::String& storedPath) const;
    juce::String encodeTakeFilePath(const juce::File& file, const juce::File& baseDir) const;
    /** Copies the audio assets of the edit into <bundle>/Audio. The file names are
        preserved so an autosave copy resolves the same relative paths; the live Edit is
        never repointed (manual saves apply their repoint after the write succeeds). */
    /** previousEditFile is where the Edit was saved before this save (empty when it never was).
        Relative asset paths that no longer resolve after a Save As are looked up beside it. */
    bool bundleAudioAssets(const juce::File& bundleDir,
                           const juce::File& previousEditFile = {});
    void writeCompSegments(juce::ValueTree& folderTree,
                           const std::vector<CompSegment>& segments,
                           juce::UndoManager* um) const;
    static std::vector<CompSegment> readCompSegments(const juce::ValueTree& folderTree);
    std::vector<TakeInfo> readTakesFromFolderTree(const juce::ValueTree& folderTree) const;
    /** Lets the newest take of a cycle recording play. It was stopped somewhere, recordedSeconds into
        the lap: from there on the lap before goes on, and a lap of less than a bar leaves all to it. */
    void playNewestLap(te::AudioTrack& track, const juce::String& folderId, int newTakes, double recordedSeconds);
    /** The other take folders under a range stay silent there. They keep their takes. */
    bool silenceTakeFolders(te::AudioTrack& track, double startBeat, double endBeat, TakeFolderKind kind,
                            const juce::String& exceptFolderId);
    /** Turns the plain regions under a range into takes, each playing where it did, so that a new
        take does not sound on top of them. A take holds no loop and no stretched audio: such a
        region is cut where the new take plays. Returns the folder's id, or folderId when no
        region became a take. */
    juce::String cutRegionName; ///< the last region a recording cut because it can't be a take
    juce::String takeRegionsIntoFolder(te::AudioTrack& track, juce::String folderId,
                                       double startBeat, double endBeat, TakeFolderKind kind,
                                       const juce::Array<te::Clip*>& recorded = {});
    TakeFolderInfo buildTakeFolderInfo(const juce::ValueTree& folderTree,
                                       const juce::String& fallbackId = {}) const;
    static juce::ValueTree findTakeFolderTree(const te::AudioTrack& track,
                                              const juce::String& folderId);
    /** A copy of the folder with only these bars of its takes and its comp. Without takes when none
        plays there. */
    juce::ValueTree takeFolderBetween(const juce::ValueTree& folderTree, double fromBeat, double toBeat) const;
    void removeTakeCompClips(te::AudioTrack& track, const juce::String& folderId);
    static juce::String generateNextTakeFolderId(const juce::ValueTree& foldersTree);
    static int computeActiveTakeIndex(const std::vector<CompSegment>& segments);
    void syncTakeFolderPlayableClips(te::AudioTrack& track,
                                     const juce::String& folderId = {},
                                     double crossfadeSeconds = 0.010);

    te::Engine* engine = nullptr;
    te::Edit* edit = nullptr;

    /** Bumps on every edit state change, so the take folder cache can key on it
        (plan 22 item E-05). Message thread only. */
    class EditRevisionListener;
    std::unique_ptr<EditRevisionListener> editRevisionListener;
    std::unique_ptr<LeadInWatcher> leadInWatcher;
    // The tree the listener was added to. Held by value, so detaching never reads an Edit that
    // was destroyed before this controller (some tests reset the Edit first).
    juce::ValueTree listenedEditState;
    std::uint64_t editStateRevision = 0;
    mutable std::uint64_t takeFolderCacheRevision = 0;
    mutable std::unordered_map<std::uint64_t, std::vector<TakeFolderInfo>> takeFolderCache;
    void attachEditRevisionListener();
    void detachEditRevisionListener();

    // Set by loadProjectBundle. The state handle identifies the edit the load produced.
    juce::ValueTree loadedFormatState;
    int loadedFormatVersion = kProjectFormatVersion;
    juce::String loadedFormatWarning;

    std::function<void()> suspendRuntimeBypass;
    std::function<void()> resumeRuntimeBypass;
    std::function<std::vector<te::EditItemID>()> runtimeBypassedPluginIdsProvider;
    std::function<void()> pendingAutosaveWaiter;
    /** Sets the enabled flag on one plugin node of a snapshot copy. True when it was found. */
    static bool forcePluginEnabledInSnapshot(juce::ValueTree& snapshot, te::EditItemID pluginId);
    std::function<bool()> tryClaimRender;
    std::function<void()> releaseRenderClaim;
    bool exportClaimedRender = false;
    std::function<void()> durableStateChangeCallback;

    ExportResult lastExportResult;
    /** Signals and joins the export worker, if any. Message thread only. */
    void stopExportThread();

    /** The explicit RenderTask path, optionally polled for cancellation by a worker export. */
    bool renderWavFile(const juce::File& outWav,
                       std::optional<te::TimeRange> range,
                       std::atomic<bool>* cancelFlag);

    ExportResult performExport(const juce::File& outWav,
                               const ExportOptions& options,
                               std::atomic<float>* progressOut,
                               std::atomic<bool>* cancelFlag);

    std::atomic<bool> exportRunning { false };
    std::atomic<bool> exportCancelRequested { false };
    std::atomic<float> exportProgress { 0.0f };
    std::atomic<bool> exportRanOffMessageThread { false };
    std::shared_ptr<std::atomic<bool>> exportAliveToken { std::make_shared<std::atomic<bool>>(true) };
    std::thread exportThread;
    std::optional<te::ScopedThreadExitStatusEnabler> exportThreadExitStatus;

    std::vector<CopiedClipEntry> clipClipboard;
    std::vector<MidiNoteData> midiNoteClipboard;
};

} // namespace kantus
