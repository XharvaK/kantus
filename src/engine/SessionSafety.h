#pragma once

#include "engine/UserSettingsStore.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

namespace kantus {

namespace te = tracktion;

class ProjectController;
class AutosaveWriter;

/**
    Stable ids for the session and project safety commands.

    Every user facing action in this area is a named command. The ids are permanent:
    the UI, a headless caller and (later) the agent/MCP layer all refer to the same id,
    so a script and the keyboard run exactly the same code path.
*/
namespace SessionCommandIds {
    inline constexpr const char* newProject           = "kantus.project.new";
    inline constexpr const char* openProject          = "kantus.project.open";
    inline constexpr const char* saveProject          = "kantus.project.save";
    inline constexpr const char* saveProjectAs        = "kantus.project.saveAs";
    inline constexpr const char* autosaveProject      = "kantus.project.autosave";
    inline constexpr const char* recoverAutosave      = "kantus.project.recoverAutosave";
    inline constexpr const char* dismissAutosave      = "kantus.project.dismissAutosave";
    inline constexpr const char* setAutosaveInterval  = "kantus.session.setAutosaveInterval";
    inline constexpr const char* undo                 = "kantus.edit.undo";
    inline constexpr const char* redo                 = "kantus.edit.redo";
}

/**
    Session safety for the message thread: dirty tracking, autosave copies, crash
    recovery detection, atomic project writes and the undo history policy.

    Autosave layout (documented, chosen once, never mixed):

    - Bundle project "Foo.kantus" (or any project directory):
      <projectParent>/Autosave/Foo.autosave.kantus
    - Plain edit file "Song.tracktionedit":
      <projectParent>/Song.autosave.tracktionedit
    - Untitled session (never saved yet):
      <userAppData>/Kantus/Autosave/Untitled.autosave.kantus

    The original project is never touched by autosave. Manual saves keep writing the
    main project file. Autosave always writes a separate copy.
*/
class SessionSafety final : private juce::ChangeListener {
public:
    struct Settings {
        double autosaveIntervalSeconds = kDefaultAutosaveIntervalSeconds;
        bool autosaveEnabled = true;
        int undoHistoryActions = kUndoHistoryDepth;
    };

    /** A crash recovery candidate left behind by a previous session. */
    struct RecoveryInfo {
        /** Bundle directory or edit file to hand to ProjectController::loadProjectBundle. */
        juce::File autosaveFile;
        /** The edit file inside the copy; used for the timestamp comparison. */
        juce::File autosaveStateFile;
        juce::File projectFile;
        juce::Time autosaveTime;
        juce::Time projectTime;
        bool hasProjectFile = false;

        bool isValid() const noexcept
        {
            return autosaveStateFile.existsAsFile() && autosaveStateFile.getSize() > 0;
        }
    };

    /** A named command exposed by this component. */
    struct CommandSpec {
        juce::String id;
        juce::String label;
        bool undoable = false;
        bool mutatesProjectState = false;
        juce::String description;
    };

    static constexpr double kDefaultAutosaveIntervalSeconds = 60.0;
    static constexpr int kUndoHistoryDepth = 100;
    static constexpr int kDefaultAutosaveWaitTimeoutMs = 5000;
    static constexpr const char* kAutosaveFolderName = "Autosave";
    static constexpr const char* kUntitledProjectName = "Untitled";

    SessionSafety(ProjectController& controller, te::Edit& editToWatch);
    ~SessionSafety() override;

    SessionSafety(const SessionSafety&) = delete;
    SessionSafety& operator=(const SessionSafety&) = delete;

    /** Re-attaches the watcher after the session replaced its Edit. */
    void setEdit(te::Edit& newEdit);

    //==============================================================================
    // Settings
    void setAutosaveIntervalSeconds(double seconds);
    double getAutosaveIntervalSeconds() const noexcept { return settings.autosaveIntervalSeconds; }
    void setAutosaveEnabled(bool shouldBeEnabled) noexcept { settings.autosaveEnabled = shouldBeEnabled; }
    bool isAutosaveEnabled() const noexcept { return settings.autosaveEnabled; }
    void setUndoHistoryDepth(int maxActions);
    int getUndoHistoryDepth() const noexcept { return settings.undoHistoryActions; }
    bool loadSettingsFromStore(const juce::File& settingsFile = UserSettingsStore::getDefaultFile());
    bool saveSettingsToStore(const juce::File& settingsFile = UserSettingsStore::getDefaultFile()) const;

    //==============================================================================
    // Project identity
    void setProjectFile(const juce::File& file);
    juce::File getProjectFile() const { return projectFile; }
    bool hasProjectFile() const noexcept { return projectFile != juce::File{}; }
    /** Bumps whenever another Edit or a New Project replaces the document, so an in-flight
        background save from the old session is ignored when it completes. */
    std::uint64_t getSessionGeneration() const noexcept { return sessionGeneration; }
    void bumpSessionGeneration() noexcept { ++sessionGeneration; }

    /** The autosave copy the current session writes to. Empty only if no rule applies. */
    juce::File getAutosaveFile() const;

    /** The autosave copy for any project path. An empty path means "untitled". */
    static juce::File getAutosaveFileForProject(const juce::File& projectFile);

    /** Deletes the autosave copy for any project path. An empty path means "untitled". */
    static void deleteAutosaveForProject(const juce::File& projectFile)
    {
        deleteAutosaveCopy(getAutosaveFileForProject(projectFile));
    }

    /** The edit file inside an autosave copy (project.tracktionedit for bundles). */
    static juce::File getAutosaveStateFile(const juce::File& autosaveFile);

    /** Root used for the untitled autosave copy: <userAppData>/Kantus/Autosave. */
    static juce::File getDefaultAutosaveRoot();

    juce::File getAutosaveDirectory() const;

    //==============================================================================
    // Dirty state and save points
    /** True when the undo history no longer matches the last save or autosave point. */
    bool isDirty() const;

    /** Title for the window, e.g. "Kantus - Untitled" or "Kantus - Song *". */
    juce::String getDocumentTitle() const;

    /** Marks the current state as the clean baseline without touching any file. */
    void markClean();

    /** Called after a manual save: clean baseline plus the autosave copy is removed. */
    void markSaved();

    /** Marks the current state as changed (used after loading a recovered autosave). */
    void markEdited();

    /** Forgets the state without saving: clears the dirty marker and removes the autosave. */
    void discardUnsavedChanges();

    /** Bumps the change revision. Wired to AudioSession::notifySessionMutated. */
    void noteStateChanged();

    std::uint64_t getStateRevision() const noexcept { return revision; }

    //==============================================================================
    // Autosave
    /** True when autosave is enabled, the project is dirty, it changed since the last
        autosave and the configured interval has elapsed. */
    bool autosaveDue(juce::int64 nowMs) const;

    /** Writes the autosave copy now, on the calling thread, when autosaveDue(). While the
        transport plays or records it writes nothing and only marks the save as pending.
        Returns true when a copy was written. */
    bool runAutosave(juce::int64 nowMs);

    /** Queues the autosave copy on the background writer when autosaveDue(). While the
        transport plays or records it queues nothing and only marks the save as pending.
        The first call after the stop writes the pending copy once, even when the interval
        has not elapsed again. Returns true when a write was queued. */
    bool requestAutosave(juce::int64 nowMs);

    /** Queues a manual save on the serialized background writer (`X2-08`), running snapshot creation
        on the message thread and disk I/O + FlushFileBuffers + cleanup off the message thread. */
    bool requestManualSave(const juce::File& target,
                           bool isPlainEdit,
                           bool markSaved,
                           std::function<void()> postWriteWorkerTask,
                           std::function<void(bool)> completionCallback);

    /** Completes a clean mark-saved baseline update after an async manual save finished writing.
        Returns false and leaves the session untouched when expectedGeneration is stale. */
    bool markCleanAfterAsyncSave(const juce::File& target,
                                 std::uint64_t expectedGeneration,
                                 const juce::String& snapshotSignature);

    /** True while a manual save is queued or writing; autosave is suppressed meanwhile. */
    bool isManualSaveInFlight() const noexcept { return manualSavesInFlight > 0; }

    /** Waits until a queued background autosave or manual write finished. True when idle. */
    bool waitForAutosaveWrite(int timeoutMs = kDefaultAutosaveWaitTimeoutMs);

    /** True while an autosave write is queued or running. */
    bool hasPendingAutosaveWrite() const;

    /** True when a save was skipped during playback or recording and still waits for the stop. */
    bool isAutosavePendingAfterTransport() const noexcept { return pendingAfterPlayback; }

    juce::int64 getLastAutosaveTimeMs() const noexcept { return lastAutosaveMs; }

    //==============================================================================
    // Recovery
    /** True when an autosave newer than the project exists for this project file. */
    static RecoveryInfo findRecovery(const juce::File& projectFile);

    /** Checks the untitled autosave left by a previous, unclean session. */
    static RecoveryInfo findPendingStartupRecovery();

    /** Removes the autosave copy of the current project. */
    void deleteAutosave();

    /** Called on a clean shutdown after the user saved or discarded the work. */
    void markSessionClean();

    //==============================================================================
    // Undo policy
    /** Applies the action based undo history limit to an Edit. */
    static void applyUndoHistoryLimit(te::Edit& edit, int maxActions = kUndoHistoryDepth);
    static int getUndoTransactionCount(const te::Edit& edit);
    /** E3-06: cached undo transaction count maintained on undo changes (avoids StringArray builds). */
    int getCachedUndoTransactionCount() const noexcept { return cachedUndoDepth.load(std::memory_order_acquire); }

    //==============================================================================
    // Atomic file writes
    /** Writes the XML to targetFile through a temp file, a disk flush and a rename.
        The previous target content survives any failure. */
    static bool writeXmlAtomically(const juce::File& targetFile, const juce::XmlElement& xml);
    static bool flushFileToDisk(const juce::File& file);
    /** Copies sourceFile to destination through a sibling .tmp file and File::replaceFileIn,
        so a failure or crash leaves any previous destination content intact. */
    static bool copyFileAtomically(const juce::File& sourceFile, const juce::File& destination);

    //==============================================================================
    // Agent ready state
    /** Deterministic list of the commands this component owns. */
    static juce::Array<CommandSpec> getCommandCatalog();

    /** JSON description of the safety state (also embedded in SessionStateSerializer). */
    juce::var toJson() const;

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void attachToEdit();
    void detachFromEdit();
    static void deleteAutosaveCopy(const juce::File& autosaveFile);

    /** Cheap, synchronous fingerprint of the undo history position. */
    juce::String makeChangeSignature(bool includeForceDirty = true) const;

    /** Shared body of runAutosave and requestAutosave. onBackgroundThread queues on the writer. */
    bool writeAutosaveCopy(juce::int64 nowMs, bool onBackgroundThread);

    /** Takes the finished background result, and lets a failed write retry at the next tick. */
    void pollAutosaveWriter();
    void refreshCachedUndoDepth();

    ProjectController* controller = nullptr;
    te::Edit* edit = nullptr;
    Settings settings;
    juce::File projectFile;
    // Declared after controller and before the counters it serves. Its worker never reads
    // the Edit, so it may finish during shutdown.
    std::unique_ptr<AutosaveWriter> autosaveWriter;

    std::uint64_t revision = 0;
    std::atomic<int> cachedUndoDepth { 0 };
    juce::String savedSignature;
    juce::String autosavedSignature;
    juce::String lastQueuedAutosaveSignature;
    juce::int64 lastAutosaveMs = 0;
    bool attached = false;
    bool forceDirty = false;
    bool pendingAfterPlayback = false;
    std::uint64_t sessionGeneration = 0;
    int manualSavesInFlight = 0;
    std::shared_ptr<std::atomic<bool>> aliveToken = std::make_shared<std::atomic<bool>>(true);

    JUCE_LEAK_DETECTOR(SessionSafety)
};

} // namespace kantus
