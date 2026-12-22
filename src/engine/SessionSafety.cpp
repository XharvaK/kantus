#include "engine/SessionSafety.h"

#include "engine/AppPaths.h"
#include "engine/AutosaveWriter.h"
#include "engine/CommentStore.h"
#include "engine/MessageStallWatch.h"
#include "engine/Profiling.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"

#include <algorithm>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#else
 #include <fcntl.h>
 #include <unistd.h>
#endif

namespace kantus {

namespace {

constexpr const char* kAutosaveBundleSuffix = ".autosave.kantus";
constexpr const char* kAutosaveEditSuffix = ".autosave.tracktionedit";
constexpr const char* kBundleEditFileName = "project.tracktionedit";

/** True for a plain *.tracktionedit project, false for a bundle directory. */
bool isPlainEditProject(const juce::File& file)
{
    return file != juce::File{}
           && !file.isDirectory()
           && file.hasFileExtension("tracktionedit");
}

/** The file whose timestamp represents the project for recovery comparisons. */
juce::File getProjectTimestampFile(const juce::File& projectFile)
{
    if (projectFile == juce::File{})
        return {};

    if (projectFile.isDirectory()) {
        const auto editFile = projectFile.getChildFile(kBundleEditFileName);
        return editFile.existsAsFile() ? editFile : projectFile;
    }

    return projectFile;
}

} // namespace

//==============================================================================
SessionSafety::SessionSafety(ProjectController& controllerToUse, te::Edit& editToWatch)
    : controller(&controllerToUse),
      autosaveWriter(std::make_unique<AutosaveWriter>())
{
    lastAutosaveMs = juce::Time::currentTimeMillis();

    // A manual save waits for a queued copy, so the two writers never interleave.
    if (controller != nullptr)
        controller->setPendingAutosaveWaiter([this] { waitForAutosaveWrite(); });

    setEdit(editToWatch);
    markClean();
}

SessionSafety::~SessionSafety()
{
    if (aliveToken != nullptr)
        aliveToken->store(false, std::memory_order_release);

    detachFromEdit();

    if (controller != nullptr)
        controller->setPendingAutosaveWaiter({});

    if (autosaveWriter != nullptr) {
        // A queued copy still lands on disk before the writer goes away.
        autosaveWriter->waitForIdle(kDefaultAutosaveWaitTimeoutMs);
        autosaveWriter.reset();
    }
}

void SessionSafety::setEdit(te::Edit& newEdit)
{
    // A copy queued for the previous Edit must land before the switch, or its write would
    // race the new document (plan 22 item 2H-B05).
    waitForAutosaveWrite();
    detachFromEdit();
    ++sessionGeneration;
    edit = &newEdit;
    attachToEdit();
    applyUndoHistoryLimit(newEdit, settings.undoHistoryActions);
    forceDirty = false;
    pendingAfterPlayback = false;
    savedSignature = makeChangeSignature();
    autosavedSignature = savedSignature;
    lastAutosaveMs = juce::Time::currentTimeMillis();
    refreshCachedUndoDepth();
}

void SessionSafety::attachToEdit()
{
    if (edit == nullptr || attached)
        return;

    edit->getUndoManager().addChangeListener(this);
    attached = true;
}

void SessionSafety::detachFromEdit()
{
    if (edit != nullptr && attached)
        edit->getUndoManager().removeChangeListener(this);

    attached = false;
}

void SessionSafety::changeListenerCallback(juce::ChangeBroadcaster*)
{
    noteStateChanged();
}

//==============================================================================
void SessionSafety::setAutosaveIntervalSeconds(double seconds)
{
    settings.autosaveIntervalSeconds = juce::jlimit(1.0, 3600.0, seconds);
}

void SessionSafety::setUndoHistoryDepth(int maxActions)
{
    settings.undoHistoryActions = juce::jlimit(1, 1000, maxActions);

    if (edit != nullptr)
        applyUndoHistoryLimit(*edit, settings.undoHistoryActions);
}

bool SessionSafety::loadSettingsFromStore(const juce::File& settingsFile)
{
    auto child = UserSettingsStore::readChildCopy(settingsFile, "sessionSafety");
    if (child == nullptr)
        return false;

    if (child->hasAttribute("autosaveIntervalSeconds"))
        setAutosaveIntervalSeconds(child->getDoubleAttribute("autosaveIntervalSeconds",
                                                             settings.autosaveIntervalSeconds));
    if (child->hasAttribute("undoHistoryActions"))
        setUndoHistoryDepth(child->getIntAttribute("undoHistoryActions",
                                                   settings.undoHistoryActions));
    if (child->hasAttribute("autosaveEnabled"))
        setAutosaveEnabled(child->getBoolAttribute("autosaveEnabled",
                                                   settings.autosaveEnabled));
    return true;
}

bool SessionSafety::saveSettingsToStore(const juce::File& settingsFile) const
{
    return UserSettingsStore::updateChild(
        settingsFile,
        "sessionSafety",
        [this](juce::XmlElement& child) {
            child.setAttribute("autosaveIntervalSeconds", settings.autosaveIntervalSeconds);
            child.setAttribute("undoHistoryActions", settings.undoHistoryActions);
            child.setAttribute("autosaveEnabled", settings.autosaveEnabled);
        });
}

//==============================================================================
void SessionSafety::setProjectFile(const juce::File& file)
{
    if (projectFile == file)
        return;

    projectFile = file;
    ++sessionGeneration;
    pendingAfterPlayback = false;
    lastAutosaveMs = juce::Time::currentTimeMillis();
}

juce::File SessionSafety::getDefaultAutosaveRoot()
{
    return AppPaths::roamingDir().getChildFile(kAutosaveFolderName);
}

juce::File SessionSafety::getAutosaveFileForProject(const juce::File& projectFile)
{
    if (projectFile == juce::File{})
        return getDefaultAutosaveRoot().getChildFile(juce::String(kUntitledProjectName) + kAutosaveBundleSuffix);

    const auto parent = projectFile.getParentDirectory();
    const auto base = projectFile.getFileNameWithoutExtension();

    if (isPlainEditProject(projectFile))
        return parent.getChildFile(base + kAutosaveEditSuffix);

    return parent.getChildFile(kAutosaveFolderName).getChildFile(base + kAutosaveBundleSuffix);
}

juce::File SessionSafety::getAutosaveStateFile(const juce::File& autosaveFile)
{
    if (autosaveFile == juce::File{})
        return {};

    // Decide by suffix, not by existence: callers ask for the state file before the
    // copy exists (recovery detection) as well as after it was written.
    if (autosaveFile.hasFileExtension("tracktionedit"))
        return autosaveFile;

    return autosaveFile.getChildFile(kBundleEditFileName);
}

juce::File SessionSafety::getAutosaveFile() const
{
    return getAutosaveFileForProject(projectFile);
}

juce::File SessionSafety::getAutosaveDirectory() const
{
    const auto autosave = getAutosaveFile();
    if (autosave == juce::File{})
        return {};

    return isPlainEditProject(autosave) ? autosave.getParentDirectory() : autosave;
}

//==============================================================================
juce::String SessionSafety::makeChangeSignature(bool includeForceDirty) const
{
    if (edit == nullptr)
        return {};

    // The undo history is the document state model: every named transaction is one
    // user action. The signature identifies the position in that history (label and
    // creation time of the transaction Undo would revert), so undoing back to the save
    // point restores it and any new transaction changes it, even when the new
    // transaction carries the same label as an earlier one and at the history cap.
    auto signature = undo::makeHistoryPositionSignature(edit->getUndoManager());

    // The history signature cannot see the difference between the sealed position and a
    // fresh action that landed in the same millisecond with the same label at the cap:
    // both show the same labels and time. The open transaction can: an action opens one
    // and undo or a seal closes it, so the marker returns with the position and sealing
    // never waits for the wall clock.
    if (edit->getUndoManager().canUndo() && undo::hasOpenTransaction(edit->getUndoManager()))
        signature << "|open";

    // markEdited() declares a durable change that may leave the undo history untouched.
    // Folding the flag into the signature lets autosaveDue see that state too.
    if (includeForceDirty && forceDirty)
        signature << "|forced";

    return signature;
}

bool SessionSafety::isDirty() const
{
    if (edit == nullptr)
        return false;

    if (forceDirty)
        return true;

    return makeChangeSignature() != savedSignature;
}

juce::String SessionSafety::getDocumentTitle() const
{
    const auto name = hasProjectFile()
                          ? projectFile.getFileNameWithoutExtension()
                          : juce::String(kUntitledProjectName);

    return juce::String("Kantus - ") + name + (isDirty() ? " *" : "");
}

void SessionSafety::markClean()
{
    if (edit != nullptr) {
        // Flush the pending change message first so resetChangedStatus really ends clean.
        edit->getUndoManager().dispatchPendingMessages();
        edit->resetChangedStatus();

        // Seal the open transaction so that actions made after the save start a new
        // undo step. Otherwise they would coalesce into the saved one and leave the
        // history position unchanged.
        // Inside batch.apply the batch owns the transaction, so leave it whole.
        undo::sealOpenTransaction(*edit);
    }

    forceDirty = false;
    pendingAfterPlayback = false;
    savedSignature = makeChangeSignature();
    autosavedSignature = savedSignature;
    lastAutosaveMs = juce::Time::currentTimeMillis();
    ++revision;
    refreshCachedUndoDepth();
}

bool SessionSafety::markCleanAfterAsyncSave(const juce::File& target,
                                            std::uint64_t expectedGeneration,
                                            const juce::String& snapshotSignature)
{
    if (expectedGeneration != sessionGeneration)
        return false;

    projectFile = target;

    if (edit != nullptr) {
        edit->getUndoManager().dispatchPendingMessages();
        edit->resetChangedStatus();
        undo::sealOpenTransaction(*edit);
    }

    forceDirty = false;
    pendingAfterPlayback = false;
    // The clean baseline is the state that was written, not the current state: an edit
    // made while the worker wrote keeps the document dirty and autosave-eligible.
    savedSignature = snapshotSignature;
    autosavedSignature = snapshotSignature;
    if (! isDirty())
        lastAutosaveMs = juce::Time::currentTimeMillis();
    ++revision;
    refreshCachedUndoDepth();
    return true;
}

void SessionSafety::markSaved()
{
    // A queued copy must finish before the clean state and its file are made final
    // (plan 22 item 2H-B05).
    waitForAutosaveWrite();
    markClean();
    deleteAutosave();

    // An untitled autosave from before the first Save As is redundant now.
    if (hasProjectFile()) {
        const auto untitled = getAutosaveFileForProject({});
        if (untitled != juce::File{} && untitled != getAutosaveFile())
            deleteAutosaveCopy(untitled);
    }
}

void SessionSafety::markEdited()
{
    if (edit != nullptr)
        edit->markAsChanged();

    forceDirty = true;
    ++revision;
}

void SessionSafety::discardUnsavedChanges()
{
    waitForAutosaveWrite();
    deleteAutosave();
    if (getProjectFile() == juce::File{})
        CommentStore::setAsideUnsavedSong();
    forceDirty = false;
    pendingAfterPlayback = false;

    if (edit != nullptr) {
        edit->getUndoManager().dispatchPendingMessages();
        edit->resetChangedStatus();

        // Same seal as markClean: later actions must not coalesce into this step.
        undo::sealOpenTransaction(*edit);
    }

    savedSignature = makeChangeSignature();
    autosavedSignature = savedSignature;
    ++revision;
}

void SessionSafety::noteStateChanged()
{
    ++revision;
    refreshCachedUndoDepth();
}

void SessionSafety::refreshCachedUndoDepth()
{
    if (edit != nullptr)
        cachedUndoDepth.store(edit->getUndoManager().getUndoDescriptions().size(),
                              std::memory_order_release);
    else
        cachedUndoDepth.store(0, std::memory_order_release);
}

void SessionSafety::deleteAutosave()
{
    // A queued background write would recreate the file right after the delete, so wait
    // for it first (plan 22 item 2H-B05).
    waitForAutosaveWrite();
    deleteAutosaveCopy(getAutosaveFile());
}

void SessionSafety::deleteAutosaveCopy(const juce::File& autosaveFile)
{
    if (autosaveFile == juce::File{})
        return;

    if (autosaveFile.isDirectory())
        autosaveFile.deleteRecursively();
    else if (autosaveFile.existsAsFile())
        autosaveFile.deleteFile();
}

void SessionSafety::markSessionClean()
{
    waitForAutosaveWrite();
    deleteAutosave();

    const auto untitled = getAutosaveFileForProject({});
    if (untitled != juce::File{} && untitled != getAutosaveFile())
        deleteAutosaveCopy(untitled);
}

//==============================================================================
bool SessionSafety::autosaveDue(juce::int64 nowMs) const
{
    if (!settings.autosaveEnabled)
        return false;

    if (edit == nullptr || controller == nullptr)
        return false;

    if (manualSavesInFlight > 0)
        return false;

    if (!isDirty())
        return false;

    // Nothing changed since the last autosave: keep the existing copy.
    if (makeChangeSignature() == autosavedSignature)
        return false;

    if (lastAutosaveMs <= 0)
        return true;

    const auto intervalMs = static_cast<juce::int64>(settings.autosaveIntervalSeconds * 1000.0);
    return nowMs - lastAutosaveMs >= intervalMs;
}

bool SessionSafety::runAutosave(juce::int64 nowMs)
{
    KANTUS_ZONE("SessionSafety runAutosave");
    return writeAutosaveCopy(nowMs, false);
}

bool SessionSafety::requestAutosave(juce::int64 nowMs)
{
    const ScopedMessageTask task("autosave");
    return writeAutosaveCopy(nowMs, true);
}

bool SessionSafety::requestManualSave(const juce::File& target,
                                      bool isPlainEdit,
                                      bool markSaved,
                                      std::function<void()> postWriteWorkerTask,
                                      std::function<void(bool)> completionCallback)
{
    const ScopedMessageTask task("save snapshot");
    if (edit == nullptr || controller == nullptr || autosaveWriter == nullptr)
        return false;

    const auto generation = sessionGeneration;

    ProjectController::AsyncSavePlan plan;
    if (!controller->prepareManualSavePlan(target, isPlainEdit, markSaved, plan))
        return false;

    // The snapshot is complete: seal any open transaction so the baseline signature matches
    // the state after the save, and ignore the forced-dirty marker that the save clears.
    undo::sealOpenTransaction(*edit);
    const auto snapshotSignature = makeChangeSignature(false);
    auto repoint = std::move(plan.repoint);

    AutosaveWriter::SaveJob job;
    job.stateFile = std::move(plan.stateFile);
    job.ensureAudioDir = std::move(plan.ensureAudioDir);
    job.snapshot = std::move(plan.snapshot);
    job.assets = std::move(plan.assets);
    job.postWriteWorkerTask = std::move(postWriteWorkerTask);
    job.isManual = true;

    auto alive = aliveToken;
    job.completionCallback = [this, alive, target, markSaved, generation, snapshotSignature,
                              repoint = std::move(repoint),
                              userCompletion = std::move(completionCallback)](bool ok) mutable {
        if (alive == nullptr || ! alive->load(std::memory_order_acquire))
            return;

        if (manualSavesInFlight > 0)
            --manualSavesInFlight;

        // A different Edit or New Project took over while this save was writing: ignore it.
        if (sessionGeneration != generation)
            return;

        if (ok) {
            if (markSaved) {
                if (controller != nullptr)
                    controller->applyManualSaveRepoint(repoint);
                markCleanAfterAsyncSave(target, generation, snapshotSignature);
            } else {
                projectFile = target;
                pendingAfterPlayback = false;
                lastAutosaveMs = juce::Time::currentTimeMillis();
            }
        }

        if (userCompletion)
            userCompletion(ok);
    };

    ++manualSavesInFlight;
    if (! autosaveWriter->requestJob(std::move(job))) {
        --manualSavesInFlight;
        return false;
    }
    return true;
}

bool SessionSafety::writeAutosaveCopy(juce::int64 nowMs, bool onBackgroundThread)
{
    if (edit == nullptr || controller == nullptr)
        return false;

    pollAutosaveWriter();

    // A manual save owns the project file until it completes.
    if (manualSavesInFlight > 0)
        return false;

    if (! settings.autosaveEnabled) {
        pendingAfterPlayback = false;
        return false;
    }

    // Never snapshot while recording (the take file is still being written, so the copy
    // would contain a truncated asset) and never while the transport plays (the copy is not
    // needed for recovery and the snapshot would compete with playback). The due save is
    // remembered and written once after the stop.
    if (edit->getTransport().isRecording() || edit->getTransport().isPlaying()) {
        if (autosaveDue(nowMs))
            pendingAfterPlayback = true;

        return false;
    }

    const bool saveWasPending = pendingAfterPlayback;

    if (! saveWasPending && ! autosaveDue(nowMs))
        return false;

    const auto target = getAutosaveFile();
    if (target == juce::File{})
        return false;

    // Capture the state signature before writing: the write itself may ping the
    // undo manager and must not look like a user edit.
    const auto signature = makeChangeSignature();

    // Schedule the next attempt before writing so a failure cannot retry on every tick.
    lastAutosaveMs = nowMs;
    pendingAfterPlayback = false;

    if (onBackgroundThread) {
        if (autosaveWriter == nullptr)
            return false;

        ProjectController::AsyncSavePlan plan;
        if (! controller->prepareAutosavePlan(target, plan))
            return false;

        AutosaveWriter::SaveJob job;
        job.stateFile = std::move(plan.stateFile);
        job.ensureAudioDir = std::move(plan.ensureAudioDir);
        job.snapshot = std::move(plan.snapshot);
        job.assets = std::move(plan.assets);
        job.isManual = false;

        if (! autosaveWriter->requestJob(std::move(job)))
            return false;

        autosavedSignature = signature;
        lastQueuedAutosaveSignature = signature;
        ++revision;
        return true;
    }

    const auto stateFile = controller->prepareAutosaveTarget(target);
    if (stateFile == juce::File{})
        return false;

    auto snapshot = controller->createSaveSnapshotXml();
    if (snapshot == nullptr)
        return false;

    if (! writeXmlAtomically(stateFile, *snapshot))
        return false;

    autosavedSignature = signature;
    ++revision;
    return true;
}

bool SessionSafety::waitForAutosaveWrite(int timeoutMs)
{
    if (autosaveWriter == nullptr)
        return true;

    const bool idleNow = autosaveWriter->waitForIdle(timeoutMs);
    pollAutosaveWriter();
    return idleNow;
}

bool SessionSafety::hasPendingAutosaveWrite() const
{
    return autosaveWriter != nullptr && autosaveWriter->isBusy();
}

void SessionSafety::pollAutosaveWriter()
{
    if (autosaveWriter == nullptr || ! autosaveWriter->hasFinishedResult())
        return;

    const auto result = autosaveWriter->takeFinishedResult();
    if (result.ok)
        return;

    // A failed background write must not claim the state is saved: let the next due tick
    // retry, but only while the failure still belongs to the current queued state.
    if (autosavedSignature == lastQueuedAutosaveSignature) {
        autosavedSignature = {};
        ++revision;
    }
}

//==============================================================================
SessionSafety::RecoveryInfo SessionSafety::findRecovery(const juce::File& projectFile)
{
    RecoveryInfo info;
    info.projectFile = projectFile;
    info.hasProjectFile = projectFile != juce::File{};
    info.autosaveFile = getAutosaveFileForProject(projectFile);
    info.autosaveStateFile = getAutosaveStateFile(info.autosaveFile);

    if (!info.autosaveStateFile.existsAsFile() || info.autosaveStateFile.getSize() <= 0)
        return {};

    info.autosaveTime = info.autosaveStateFile.getLastModificationTime();

    if (!info.hasProjectFile) {
        // No project to compare against: an existing copy means a previous session
        // ended without saving or discarding it.
        return info;
    }

    const auto projectStampFile = getProjectTimestampFile(projectFile);
    if (!projectStampFile.exists()) {
        // The project file vanished; the autosave is the only copy left.
        return info;
    }

    info.projectTime = projectStampFile.getLastModificationTime();

    if (info.autosaveTime <= info.projectTime)
        return {};

    return info;
}

SessionSafety::RecoveryInfo SessionSafety::findPendingStartupRecovery()
{
    return findRecovery({});
}

//==============================================================================
void SessionSafety::applyUndoHistoryLimit(te::Edit& edit, int maxActions)
{
    const int clamped = juce::jlimit(1, 1000, maxActions);

    // JUCE trims the oldest transactions only while both the unit budget is exceeded
    // and more than minimumTransactionsToKeep transactions are stored. With a one unit
    // budget the trim stops exactly at the minimum, which turns the transaction count
    // into a hard action based history depth instead of a byte estimate.
    edit.getUndoManager().setMaxNumberOfStoredUnits(1, clamped);
}

int SessionSafety::getUndoTransactionCount(const te::Edit& edit)
{
    // Tracktion has no const accessor for the undo manager; reading the transaction
    // descriptions is logically const and does not mutate the edit.
    return const_cast<te::Edit&>(edit).getUndoManager().getUndoDescriptions().size();
}

//==============================================================================
bool SessionSafety::writeXmlAtomically(const juce::File& targetFile, const juce::XmlElement& xml)
{
    if (targetFile == juce::File{})
        return false;

    const auto parent = targetFile.getParentDirectory();
    if (parent != juce::File{} && !parent.isDirectory() && !parent.createDirectory().wasOk())
        return false;

    const auto tempFile = targetFile.getSiblingFile(targetFile.getFileName() + ".tmp");
    tempFile.deleteFile();

    // A stale directory in the temp path would make the write ambiguous: refuse and
    // leave the previous target untouched.
    if (tempFile.isDirectory())
        return false;

    {
        juce::FileOutputStream out(tempFile);
        if (!out.openedOk())
            return false;

        xml.writeTo(out);
        out.flush();

        if (out.getStatus().failed()) {
            tempFile.deleteFile();
            return false;
        }
    }

    if (!tempFile.existsAsFile() || tempFile.getSize() == 0) {
        tempFile.deleteFile();
        return false;
    }

    // Best effort durability: the rename below is the commit point, and a crash
    // between flush and rename must leave the previous target untouched.
    flushFileToDisk(tempFile);

    if (!tempFile.replaceFileIn(targetFile)) {
        tempFile.deleteFile();
        return false;
    }

    return targetFile.existsAsFile() && targetFile.getSize() > 0;
}

bool SessionSafety::copyFileAtomically(const juce::File& sourceFile, const juce::File& destination)
{
    if (sourceFile == juce::File{} || destination == juce::File{} || ! sourceFile.existsAsFile())
        return false;

    if (sourceFile == destination)
        return true;

    const auto parent = destination.getParentDirectory();
    if (parent != juce::File{} && !parent.exists() && !parent.createDirectory().wasOk())
        return false;

    const auto tempFile = destination.getSiblingFile(destination.getFileName() + ".tmp");
    if (tempFile.isDirectory())
        return false;

    tempFile.deleteFile();
    if (!sourceFile.copyFileTo(tempFile)) {
        tempFile.deleteFile();
        return false;
    }

    if (!tempFile.existsAsFile() || tempFile.getSize() != sourceFile.getSize()) {
        tempFile.deleteFile();
        return false;
    }

    flushFileToDisk(tempFile);

    if (!tempFile.replaceFileIn(destination)) {
        tempFile.deleteFile();
        return false;
    }

    return destination.existsAsFile() && destination.getSize() == sourceFile.getSize();
}

bool SessionSafety::flushFileToDisk(const juce::File& file)
{
    if (file == juce::File{} || !file.existsAsFile())
        return false;

#if JUCE_WINDOWS
    const auto path = file.getFullPathName().toWideCharPointer();
    HANDLE handle = CreateFileW(path,
                                GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE,
                                nullptr,
                                OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL,
                                nullptr);

    if (handle == INVALID_HANDLE_VALUE)
        return false;

    const BOOL flushed = FlushFileBuffers(handle);
    CloseHandle(handle);
    return flushed != FALSE;
#else
    const int fd = ::open(file.getFullPathName().toRawUTF8(), O_RDWR);
    if (fd < 0)
        return false;

    const bool flushed = ::fsync(fd) == 0;
    ::close(fd);
    return flushed;
#endif
}

//==============================================================================
juce::Array<SessionSafety::CommandSpec> SessionSafety::getCommandCatalog()
{
    auto spec = [](const char* id, const char* label, bool undoable, bool mutates, const char* description) {
        CommandSpec s;
        s.id = id;
        s.label = label;
        s.undoable = undoable;
        s.mutatesProjectState = mutates;
        s.description = description;
        return s;
    };

    // Deliberately sorted by id so headless callers see a deterministic list.
    juce::Array<CommandSpec> commands;
    commands.add(spec(SessionCommandIds::autosaveProject, "Autosave Project", false, false,
                      "Writes the autosave copy when the project is dirty and the interval elapsed."));
    commands.add(spec(SessionCommandIds::dismissAutosave, "Dismiss Autosave", false, false,
                      "Deletes the autosave copy without loading it."));
    commands.add(spec(SessionCommandIds::newProject, "New Project", false, true,
                      "Replaces the session with an empty project. The unsaved prompt is handled by the caller."));
    commands.add(spec(SessionCommandIds::openProject, "Open Project", false, true,
                      "Loads a project bundle or edit file into the session."));
    commands.add(spec(SessionCommandIds::recoverAutosave, "Recover Autosave", false, true,
                      "Loads the autosave copy into the session."));
    commands.add(spec(SessionCommandIds::redo, "Redo", true, true,
                      "Redoes the last undone transaction."));
    commands.add(spec(SessionCommandIds::saveProject, "Save Project", false, false,
                      "Writes the main project file atomically."));
    commands.add(spec(SessionCommandIds::saveProjectAs, "Save Project As", false, false,
                      "Writes the project to a new bundle atomically."));
    commands.add(spec(SessionCommandIds::setAutosaveInterval, "Set Autosave Interval", false, false,
                      "Changes the autosave interval in seconds."));
    commands.add(spec(SessionCommandIds::undo, "Undo", true, true,
                      "Undoes the last transaction using its human readable label."));
    return commands;
}

juce::var SessionSafety::toJson() const
{
    const auto autosave = getAutosaveFile();
    const auto autosaveState = getAutosaveStateFile(autosave);

    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("projectFile", projectFile.getFullPathName());
    obj->setProperty("hasProjectFile", hasProjectFile());
    obj->setProperty("documentTitle", getDocumentTitle());
    obj->setProperty("dirty", isDirty());
    obj->setProperty("autosaveEnabled", settings.autosaveEnabled);
    obj->setProperty("autosaveIntervalSeconds", settings.autosaveIntervalSeconds);
    obj->setProperty("autosaveFile", autosave.getFullPathName());
    obj->setProperty("autosaveExists", autosaveState.existsAsFile());
    obj->setProperty("autosaveDue", autosaveDue(juce::Time::currentTimeMillis()));
    obj->setProperty("autosavePendingAfterTransport", pendingAfterPlayback);
    obj->setProperty("autosaveWriteInFlight", hasPendingAutosaveWrite());
    obj->setProperty("lastAutosaveTimeMs", static_cast<juce::int64>(lastAutosaveMs));
    obj->setProperty("stateRevision", static_cast<juce::int64>(revision));
    obj->setProperty("undoHistoryDepth", settings.undoHistoryActions);
    obj->setProperty("undoHistorySize", edit != nullptr ? getUndoTransactionCount(*edit) : 0);
    obj->setProperty("redoHistorySize", edit != nullptr ? edit->getUndoManager().getRedoDescriptions().size() : 0);
    obj->setProperty("pendingStartupRecovery", findPendingStartupRecovery().isValid());

    juce::Array<juce::var> commands;
    for (const auto& command : getCommandCatalog()) {
        auto c = std::make_unique<juce::DynamicObject>();
        c->setProperty("id", command.id);
        c->setProperty("label", command.label);
        c->setProperty("undoable", command.undoable);
        c->setProperty("mutatesProjectState", command.mutatesProjectState);
        c->setProperty("description", command.description);
        commands.add(juce::var(c.release()));
    }
    obj->setProperty("commands", commands);

    return juce::var(obj.release());
}

} // namespace kantus
