#include "tests/SessionSafetySelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioAnalysis.h"
#include "engine/AutosaveWriter.h"
#include "engine/CommandService.h"
#include "engine/ExitGuard.h"
#include "engine/ExportController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RenderThreading.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"

#include <atomic>
#include <cmath>
#include <functional>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

namespace kantus::tests {

namespace {

juce::String readFileText(const juce::File& file)
{
    return file.existsAsFile() ? file.loadFileAsString() : juce::String{};
}

int countChildFiles(const juce::File& dir)
{
    return dir.isDirectory() ? dir.getNumberOfChildFiles(juce::File::findFiles, "*") : 0;
}

/** Holds an exclusive OS handle on a file so the next open fails with a sharing
    violation. Used to force a deterministic save failure in the atomic write test. */
class ScopedExclusiveFileLock {
public:
    explicit ScopedExclusiveFileLock(const juce::File& targetFile)
        : file(targetFile)
    {
        file.deleteFile();
#if JUCE_WINDOWS
        file.create();
        handle = CreateFileW(file.getFullPathName().toWideCharPointer(),
                             GENERIC_READ | GENERIC_WRITE,
                             0,
                             nullptr,
                             OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL,
                             nullptr);
        locked = (handle != INVALID_HANDLE_VALUE);
#else
        // POSIX has no sharing violation on open, so a directory at the temp path
        // is the portable way to make the atomic write fail before it can touch
        // the target. The directory is removed when the scope ends.
        locked = file.createDirectory().wasOk();
        if (locked)
            locked = file.getChildFile("keep").replaceWithText("occupied");
#endif
    }

    ~ScopedExclusiveFileLock()
    {
#if JUCE_WINDOWS
        if (handle != INVALID_HANDLE_VALUE)
            CloseHandle(handle);
#else
        if (locked)
            file.deleteRecursively();
#endif
    }

    bool isLocked() const noexcept { return locked; }

private:
    juce::File file;
    bool locked = false;
#if JUCE_WINDOWS
    HANDLE handle = INVALID_HANDLE_VALUE;
#endif
};

/** H-01 test-only plugin with a real reported latency, so Low Latency Mode bypasses it.
    A save must record the enabled value the project owns without changing the live graph. */
class H01LatencyProbePlugin final : public te::Plugin {
public:
    static const char* xmlTypeName;

    static juce::ValueTree create()
    {
        juce::ValueTree v(te::IDs::PLUGIN);
        v.setProperty(te::IDs::type, xmlTypeName, nullptr);
        return v;
    }

    explicit H01LatencyProbePlugin(te::PluginCreationInfo info)
        : te::Plugin(info)
    {
    }

    juce::String getName() const override { return "H01 Latency Probe"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "H01L"; }
    juce::String getVendor() override { return "Kantus Tests"; }
    juce::String getSelectableDescription() override { return "H01 Latency Probe Plugin"; }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    int getNumOutputChannelsGivenInputs(int channels) override { return juce::jlimit(1, 2, channels); }
    double getLatencySeconds() override { return 0.020; }

    void initialise(const te::PluginInitialisationInfo&) override {}
    void deinitialise() override {}
    void reset() override {}
    void applyToBuffer(const te::PluginRenderContext&) override {}
};

const char* H01LatencyProbePlugin::xmlTypeName = "kantusSessionLatencyProbe";

/** Kantus listens to the song in the background, for the balance or an export, while tracks come and go. */
void testTracksGoWhileTheyAreHeard(const std::function<void(const juce::String&, bool)>& check)
{
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    const auto addPart = [&](int number) {
        undo::beginTransaction(edit, "Add a Part");
        auto* track = project.addMidiTrack("Part " + juce::String(number));
        auto clip = track->insertMIDIClip("Part", { te::TimePosition(), te::TimePosition::fromSeconds(1.0) }, nullptr);
        for (int note = 0; note < 4; ++note)
            clip->getSequence().addNote(48 + note, te::BeatPosition::fromBeats(note * 0.5), te::BeatDuration::fromBeats(0.4), 100, 0, &edit.getUndoManager());
        track->pluginList.insertPlugin(edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::create()), 0, nullptr);
    };
    for (int number = 0; number < 6; ++number)
        addPart(number);

    struct Listener final : juce::Thread {
        explicit Listener(std::function<void(int)> jobToDo) : juce::Thread("Listener"), job(std::move(jobToDo)) { startThread(); }
        ~Listener() override { stop.store(true); stopThread(-1); }
        void run() override
        {
            while (! threadShouldExit() && ! stop.load())
                job(rounds++);
        }
        std::function<void(int)> job;
        std::atomic<bool> stop { false };
        std::atomic<int> rounds { 0 };
    };

    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KantusHeard_" + juce::Uuid().toString());
    folder.createDirectory();
    const te::TimeRange range { te::TimePosition(), te::TimePosition::fromSeconds(1.0) };
    juce::Random random(11);
    int changes = 0, rounds = 0;
    {
        Listener listener([&](int round) {
            const auto stop = [] { return juce::Thread::currentThreadShouldExit(); };
            if (round % 2 == 0) {
                analysis::measureEdit(edit, range, true);
            } else {
                ExportSettings settings;
                settings.rangeMode = ExportSettings::RangeMode::selection;
                settings.range = range;
                ExportController(edit).exportStems(folder, settings, {}, stop);
            }
        });

        const auto until = juce::Time::getMillisecondCounter() + 6000;
        while (juce::Time::getMillisecondCounter() < until) {
            juce::MessageManager::getInstance()->runDispatchLoopUntil(1 + random.nextInt(25));
            ++changes;
            const auto tracks = te::getAudioTracks(edit);
            const int what = random.nextInt(4);
            if (what == 0 && edit.getUndoManager().canUndo() && tracks.size() > 2)
                project.undo();
            else if (what == 1 && edit.getUndoManager().canRedo())
                project.redo();
            else if (what == 2 && tracks.size() > 3) {
                undo::beginTransaction(edit, "Delete Track");
                edit.deleteTrack(tracks[random.nextInt(tracks.size())]);
            } else if (tracks.size() < 9)
                addPart(changes);
        }
        rounds = listener.rounds.load();
    }
    MessageThreadRenderStatus::releaseOrphans();
    folder.deleteRecursively();
    check("heard while it changes: " + juce::String(rounds) + " rounds through " + juce::String(changes) + " changes of the song", rounds >= 2 && changes > 50);
}

/** Kantus closes, whatever is still busy. */
/** Saving writes the settings of every plugin into the song. That is nothing to undo: autosave comes at any
    time, and a step of its own would take Redo away and make the next Undo seem to do nothing. */
void testSavingIsNothingToUndo(const std::function<void(const juce::String&, bool)>& check)
{
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto& history = edit.getUndoManager();
    auto* track = project.addMidiTrack("Synth");
    const auto add = [&](const juce::String& type) {
        auto plugin = edit.getPluginCache().createNewPlugin(type, {});
        track->pluginList.insertPlugin(plugin, 0, nullptr);
        return plugin;
    };
    auto synth = add(te::FourOscPlugin::xmlTypeName);
    auto air = add(te::AirWindowsAir::xmlTypeName);
    auto* fader = track->getVolumePlugin()->volParam.get();
    fader->getCurve().addPoint(te::TimePosition(), 0.2f, 0.0f, nullptr);
    fader->getCurve().addPoint(te::TimePosition::fromSeconds(4.0), 0.7f, 0.0f, nullptr);

    const auto save = [&](const juce::String& what) {
        undo::clearHistory(edit);
        undo::beginTransaction(edit, "Rename One");
        track->state.setProperty(te::IDs::name, "One, " + what, &history);
        undo::beginTransaction(edit, "Rename Two");
        track->state.setProperty(te::IDs::name, "Two, " + what, &history);
        project.undo();
        undo::sealOpenTransaction(edit);
        fader->updateToFollowCurve(te::TimePosition::fromSeconds(3.0));
        const auto steps = history.getUndoDescriptions(), again = history.getRedoDescriptions();
        const bool written = project.createSaveSnapshotXml() != nullptr;
        check("Session safety: saving " + what + " adds no undo step and keeps Redo (" + steps.joinIntoString("|") + " / "
                  + again.joinIntoString("|") + " became " + history.getUndoDescriptions().joinIntoString("|") + " / " + history.getRedoDescriptions().joinIntoString("|") + ")",
              written && steps.size() == 1 && again.size() == 1 && history.getUndoDescriptions() == steps && history.getRedoDescriptions() == again);
    };
    save("for the first time");
    air->getAutomatableParameter(0)->setParameter(0.9f, juce::dontSendNotification);
    save("after an effect was changed");
    synth->getAutomatableParameter(0)->setParameter(0.4f, juce::dontSendNotification);
    save("after a synth was changed");
}

void testClosing(const std::function<void(const juce::String&, bool)>& check)
{
    struct Sleeper final : juce::Thread {
        Sleeper() : juce::Thread("Sleeper") {}
        void run() override
        {
            before = GetThreadPriority(GetCurrentThread());
            running.signal();
            while (! threadShouldExit())
                wait(1000);
            after = GetThreadPriority(GetCurrentThread());
        }
        juce::WaitableEvent running;
        int before = 0, after = 0;
    };

    for (const bool low : { true, false }) {
        Sleeper sleeper;
        sleeper.startThread(low ? juce::Thread::Priority::low : juce::Thread::Priority::high);
        sleeper.running.wait(5000);
        const bool stopped = sleeper.stopThread(5000);
        check(juce::String("closing: a ") + (low ? "low" : "high") + " priority thread that must stop ("
                  + juce::String(sleeper.before) + " -> " + juce::String(sleeper.after) + ")",
              stopped && (low ? sleeper.before < THREAD_PRIORITY_NORMAL && sleeper.after == THREAD_PRIORITY_NORMAL
                              : sleeper.before > THREAD_PRIORITY_NORMAL && sleeper.after == sleeper.before));
    }

    std::atomic<int> ended { 0 };
    { const ExitGuard inTime(20000, [&ended] { ++ended; }); }
    check("closing: nothing is ended when it closes in time", ended == 0);
    {
        juce::WaitableEvent late;
        const ExitGuard guard(20, [&ended, &late] { ++ended; late.signal(); });
        late.wait(5000);
    }
    check("closing: what doesn't let go is ended", ended == 1);
}

} // namespace

void runSessionSafetySelfTests(AudioSession& session,
                               const juce::File& testRoot,
                               const std::function<void(const juce::String&, bool)>& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& safety = session.getSessionSafety();
    auto& um = edit.getUndoManager();

    testRoot.createDirectory();

    //==============================================================================
    // 1. No autosave while the project is clean.
    // 2. Autosave writes a separate copy when the project is dirty.
    // 3. The original project file is untouched by autosave.
    {
        const auto projectBundle = testRoot.getChildFile("Mix.kantus");
        const bool saved = controller.saveProjectBundle(projectBundle);
        safety.setProjectFile(projectBundle);
        safety.markSaved();

        const auto projectEditFile = projectBundle.getChildFile("project.tracktionedit");
        const auto originalText = readFileText(projectEditFile);
        const auto originalSize = projectEditFile.getSize();
        const auto originalTime = projectEditFile.getLastModificationTime();
        const int originalBundleFiles = countChildFiles(projectBundle);

        const auto now = juce::Time::currentTimeMillis();
        const auto dueWhileClean = safety.autosaveDue(now + 600000);
        const bool wroteWhileClean = safety.runAutosave(now + 600000);
        const auto autosaveStateFile = SessionSafety::getAutosaveStateFile(safety.getAutosaveFile());
        const bool noCopyWhileClean = !autosaveStateFile.existsAsFile();
        check("Session safety: no autosave while the project is clean",
              saved && !dueWhileClean && !wroteWhileClean && noCopyWhileClean);

        auto* probeTrack = controller.addAudioTrack("Autosave Probe");
        const bool dirtyNow = safety.isDirty();
        const bool dueWhenDirty = safety.autosaveDue(now + 61000);
        const bool wroteWhenDirty = safety.runAutosave(now + 61000);
        const bool copyExists = autosaveStateFile.existsAsFile();
        const auto copyText = readFileText(autosaveStateFile);

        const bool copySeparate = safety.getAutosaveFile() != projectBundle
                                  && !safety.getAutosaveFile().isAChildOf(projectBundle);

        check("Session safety: autosave writes a separate copy when dirty",
              probeTrack != nullptr && dirtyNow && dueWhenDirty && wroteWhenDirty
                  && copyExists && copySeparate && copyText.contains("Autosave Probe"));

        // The copy must be a loadable project, not just a file on disk.
        auto recovered = controller.loadProjectBundle(safety.getAutosaveFile());
        const bool recoveredOk = recovered != nullptr
                                 && te::getAudioTracks(*recovered).size() == te::getAudioTracks(edit).size();
        recovered.reset();

        check("Session safety: the autosave copy loads as a project", recoveredOk);

        const bool originalTextUnchanged = readFileText(projectEditFile) == originalText;
        const bool originalSizeUnchanged = projectEditFile.getSize() == originalSize;
        const bool originalTimeUnchanged = projectEditFile.getLastModificationTime() == originalTime;
        const bool bundleContentsUnchanged = countChildFiles(projectBundle) == originalBundleFiles;

        check("Session safety: original project file is unchanged after autosave",
              originalTextUnchanged && originalSizeUnchanged && originalTimeUnchanged
                  && bundleContentsUnchanged);

        // 4. Nothing changed since the last copy: the next tick must skip.
        const bool dueWithoutChange = safety.autosaveDue(now + 600000);
        const bool wroteWithoutChange = safety.runAutosave(now + 600000);
        check("Session safety: autosave is skipped when nothing changed since the last copy",
              !dueWithoutChange && !wroteWithoutChange);
    }

    // Audit32 4.6: the autosave copy must not repoint the live Edit at itself, or clip paths
    // would resolve against the autosave file's folder from then on.
    {
        const auto projectFile = testRoot.getChildFile("PlainRetriever.tracktionedit");
        const auto previousRetriever = edit.editFileRetriever;
        const bool saved = controller.writeEditFile(projectFile, true);

        safety.setProjectFile(projectFile);
        safety.markClean();

        auto* probeTrack = controller.addAudioTrack("Audit32 Retriever Probe");
        const bool wrote = safety.runAutosave(juce::Time::currentTimeMillis() + 61000);
        const auto autosaveFile = safety.getAutosaveFile();
        const bool autosaveWritten = autosaveFile.existsAsFile();
        const auto retriever = edit.editFileRetriever ? edit.editFileRetriever() : juce::File{};
        const bool keptProjectFile = retriever == projectFile;
        const bool autosaveIsSeparate = autosaveFile != projectFile;
        const bool ok = saved && probeTrack != nullptr && wrote && autosaveWritten
                        && autosaveIsSeparate && keptProjectFile;

        edit.editFileRetriever = previousRetriever;

        check("Audit32 4.6 an autosave leaves the Edit file retriever on the project file"
                  + (ok ? juce::String()
                        : juce::String(" saved=") + juce::String(static_cast<int>(saved))
                              + " wrote=" + juce::String(static_cast<int>(wrote))
                              + " autosave=" + juce::String(static_cast<int>(autosaveWritten))
                              + " retriever=" + retriever.getFullPathName()),
              ok);
    }

    //==============================================================================
    // 4. Atomic write: a blocked temp write leaves the target intact, and a
    //    successful write replaces it without leaving a temp file behind.
    {
        const auto target = testRoot.getChildFile("Atomic.txt");
        const bool seeded = target.replaceWithText("original");

        const auto tempFile = target.getSiblingFile(target.getFileName() + ".tmp");
        tempFile.deleteFile();

        juce::XmlElement xml("KANTUS_TEST");
        xml.setAttribute("value", "new");

        bool lockHeld = false;
        bool failedWrite = false;
        bool targetPreserved = false;

        {
            ScopedExclusiveFileLock lock(tempFile);
            lockHeld = lock.isLocked();
            failedWrite = SessionSafety::writeXmlAtomically(target, xml);
            targetPreserved = readFileText(target) == "original";
        }

        tempFile.deleteFile();

        const bool okWrite = SessionSafety::writeXmlAtomically(target, xml);
        const bool targetReplaced = readFileText(target).contains("new");
        const bool tempCleaned = !tempFile.exists();

        check("Session safety: atomic write preserves the target on failure",
              seeded && lockHeld && !failedWrite && targetPreserved
                  && okWrite && targetReplaced && tempCleaned);
    }

    //==============================================================================
    // 5. Recovery detection: only an autosave newer than the project counts.
    {
        const auto project = testRoot.getChildFile("Recovery.kantus");
        const bool saved = controller.saveProjectBundle(project);
        safety.setProjectFile(project);
        safety.markClean();

        const auto projectEditFile = project.getChildFile("project.tracktionedit");
        const auto autosaveFile = safety.getAutosaveFile();
        const auto autosaveStateFile = SessionSafety::getAutosaveStateFile(autosaveFile);

        auto* probe = controller.addAudioTrack("Recovery Probe");
        const bool wrote = safety.runAutosave(juce::Time::currentTimeMillis() + 61000);

        const auto baseTime = juce::Time::getCurrentTime();
        autosaveStateFile.setLastModificationTime(baseTime);
        projectEditFile.setLastModificationTime(baseTime - juce::RelativeTime::minutes(5));

        const auto newer = SessionSafety::findRecovery(project);
        const bool newerDetected = newer.isValid()
                                   && newer.autosaveFile == autosaveFile
                                   && newer.autosaveStateFile == autosaveStateFile;

        projectEditFile.setLastModificationTime(baseTime + juce::RelativeTime::minutes(5));
        const auto older = SessionSafety::findRecovery(project);
        const bool olderRejected = !older.isValid();

        projectEditFile.setLastModificationTime(baseTime - juce::RelativeTime::minutes(5));
        if (autosaveFile.isDirectory())
            autosaveFile.deleteRecursively();
        else
            autosaveFile.deleteFile();

        const auto deleted = SessionSafety::findRecovery(project);
        const bool missingRejected = !deleted.isValid();

        // A manual save removes the copy, so a stale recovery is never offered.
        auto* probe2 = controller.addAudioTrack("Recovery Probe 2");
        const bool wroteAgain = safety.runAutosave(juce::Time::currentTimeMillis() + 180000);
        const bool copyBeforeSave = SessionSafety::findRecovery(project).isValid();
        safety.markSaved();
        const bool clearedBySave = !SessionSafety::findRecovery(project).isValid();

        check("Session safety: recovery is offered only for a newer autosave",
              saved && probe != nullptr && wrote && newerDetected && olderRejected
                  && missingRejected && probe2 != nullptr && wroteAgain && copyBeforeSave
                  && clearedBySave);
    }

    //==============================================================================
    // 6. Undo history depth is a hard 100 action cap.
    {
        um.clearUndoHistory();
        SessionSafety::applyUndoHistoryLimit(edit, SessionSafety::kUndoHistoryDepth);

        juce::ValueTree scratch("SCRATCH");
        for (int i = 0; i < 105; ++i) {
            um.beginNewTransaction("Step " + juce::String(i + 1));
            scratch.setProperty("value", i, &um);
        }

        const auto descriptions = um.getUndoDescriptions();
        const bool cappedAtHundred = descriptions.size() == 100;
        const bool oldestDropped = !descriptions.contains("Step 1")
                                   && !descriptions.contains("Step 5")
                                   && descriptions.contains("Step 105");

        int undoCount = 0;
        while (um.canUndo()) {
            um.undo();
            ++undoCount;
        }

        check("Session safety: undo history depth is capped at 100 actions",
              cappedAtHundred && oldestDropped && undoCount == 100);

        um.clearUndoHistory();
        safety.markClean();
    }

    //==============================================================================
    // 7. Redo after undo.
    {
        um.clearUndoHistory();
        const int beforeAdd = te::getAudioTracks(edit).size();
        auto* added = controller.addAudioTrack("Redo Source");
        const int afterAdd = te::getAudioTracks(edit).size();

        const bool undone = controller.canUndo() && controller.undo()
                            && te::getAudioTracks(edit).size() == afterAdd - 1;
        const bool canRedo = controller.canRedo();
        const bool redone = controller.redo() && te::getAudioTracks(edit).size() == afterAdd;

        check("Session safety: redo restores an undone edit",
              added != nullptr && afterAdd == beforeAdd + 1 && undone && canRedo && redone);
    }

    //==============================================================================
    // 8. A new edit clears the redo history.
    {
        um.clearUndoHistory();
        auto* first = controller.addAudioTrack("Branch A");
        const bool undone = controller.undo();
        const bool hadRedo = controller.canRedo();

        auto* second = controller.addAudioTrack("Branch B");
        const bool redoCleared = !controller.canRedo();

        check("Session safety: a new edit clears the redo history",
              first != nullptr && undone && hadRedo && second != nullptr && redoCleared);
    }

    //==============================================================================
    // 9. Dirty state, document title and undo back to the clean point.
    {
        safety.setProjectFile({});
        um.clearUndoHistory();
        safety.markClean();

        const bool cleanAtStart = !safety.isDirty();
        const auto cleanTitle = safety.getDocumentTitle();

        auto* probe = controller.addAudioTrack("Dirty Probe");
        const bool dirtyAfterEdit = safety.isDirty();
        const auto dirtyTitle = safety.getDocumentTitle();

        const bool undoOk = controller.undo();
        const bool cleanAfterUndo = !safety.isDirty();

        check("Session safety: dirty marker follows edits and undo",
              probe != nullptr && cleanAtStart && dirtyAfterEdit && undoOk && cleanAfterUndo
                  && cleanTitle == "Kantus - Untitled"
                  && dirtyTitle == "Kantus - Untitled *");
    }

    // Audit32 2.3: saving at the cap, one edit and one undo must be clean again. The cap trims
    // the oldest step on the edit, which used to leave the signature at a different depth.
    {
        um.clearUndoHistory();
        safety.setUndoHistoryDepth(100);
        std::vector<te::AudioTrack*> capTracks;

        for (int i = 0; i < 100; ++i)
            capTracks.push_back(controller.addAudioTrack("Cap Save " + juce::String(i)));

        safety.markClean();
        auto* extra = controller.addAudioTrack("Cap Save Extra");
        const bool dirty = safety.isDirty();
        const bool undone = controller.undo();

        check("Audit32 2.3 save at the cap, one edit and one undo is clean",
              capTracks.size() == 100 && extra != nullptr && dirty && undone && !safety.isDirty());

        for (auto* track : capTracks)
            if (track != nullptr && te::getAllTracks(edit).contains(track))
                controller.deleteTrack(*track);

        um.clearUndoHistory();
    }

    //==============================================================================
    // 10. Mute is undoable with a readable label (audit fix).
    {
        um.clearUndoHistory();
        auto* track = te::getAudioTracks(edit).getFirst();
        if (track != nullptr) {
            const bool before = track->isMuted(false);
            session.setTrackMuted(0, !before);
            const bool changed = track->isMuted(false) == !before;
            const auto label = um.getUndoDescription();
            const bool undone = controller.undo();
            const bool restored = track->isMuted(false) == before;

            check("Session safety: mute goes through undo with a label",
                  changed && label.isNotEmpty() && undone && restored);
        } else {
            check("Session safety: mute goes through undo with a label", false);
        }
    }

    //==============================================================================
    // 11. One fader gesture is one undo step.
    {
        um.clearUndoHistory();
        auto* track = te::getAudioTracks(edit).getFirst();
        if (track != nullptr) {
            const float original = session.getTrackVolumeNormalized(0);
            const int depthBefore = SessionSafety::getUndoTransactionCount(edit);

            um.beginNewTransaction("Adjust Volume");
            session.setTrackVolumeNormalized(0, 0.30f);
            session.setTrackVolumeNormalized(0, 0.40f);
            session.setTrackVolumeNormalized(0, 0.50f);
            um.beginNewTransaction();

            const int depthAfter = SessionSafety::getUndoTransactionCount(edit);
            const bool singleTransaction = depthAfter == depthBefore + 1;
            const bool changedValue = std::abs(session.getTrackVolumeNormalized(0) - 0.50f) < 1.0e-4f;

            controller.undo();
            const bool restoredInOneStep = std::abs(session.getTrackVolumeNormalized(0) - original) < 1.0e-4f;

            check("Session safety: a fader gesture coalesces into one undo step",
                  singleTransaction && changedValue && restoredInOneStep);

            um.clearUndoHistory();
        } else {
            check("Session safety: a fader gesture coalesces into one undo step", false);
        }
        safety.markClean();
    }

    //==============================================================================
    // 12. Command catalog and JSON state (agent ready infrastructure).
    {
        const auto commands = SessionSafety::getCommandCatalog();
        juce::StringArray ids;
        bool unique = true;
        for (const auto& command : commands) {
            if (ids.contains(command.id))
                unique = false;
            ids.add(command.id);
        }

        const bool hasCoreCommands = commands.size() >= 10
                                     && ids.contains(SessionCommandIds::saveProject)
                                     && ids.contains(SessionCommandIds::undo)
                                     && ids.contains(SessionCommandIds::autosaveProject);

        const auto json = safety.toJson();
        const auto* obj = json.getDynamicObject();
        const bool jsonOk = obj != nullptr
                            && obj->hasProperty("dirty")
                            && obj->hasProperty("autosaveFile")
                            && obj->hasProperty("autosaveIntervalSeconds")
                            && obj->hasProperty("undoHistoryDepth")
                            && obj->hasProperty("commands");

        check("Session safety: command catalog and JSON state are complete",
              unique && hasCoreCommands && jsonOk);
    }

    //==============================================================================
    // 13. SessionStateSerializer exposes the new session state.
    {
        const auto stateJson = SessionStateSerializer::toJsonString(
            SessionStateSerializer::serializeSessionState(session), false);

        const bool serializerOk = stateJson.contains("\"session\"")
                                  && stateJson.contains("\"dirty\"")
                                  && stateJson.contains("\"autosaveIntervalSeconds\"")
                                  && stateJson.contains("\"undoHistoryDepth\"")
                                  && stateJson.contains("\"commands\"")
                                  && stateJson.contains("\"redoHistorySize\"");

        check("Session safety: serializer publishes the session safety state", serializerOk);
    }

    //==============================================================================
    // H-01 (R21 P05): autosave pauses while the transport plays and runs once after stop.
    {
        const auto projectFile = testRoot.getChildFile("H01Paused.tracktionedit");
        const bool saved = controller.writeEditFile(projectFile, true);
        safety.setProjectFile(projectFile);
        safety.markClean();
        safety.setAutosaveIntervalSeconds(60.0);

        auto* probe = controller.addAudioTrack("H01 Paused Probe");
        const auto autosaveStateFile = SessionSafety::getAutosaveStateFile(safety.getAutosaveFile());
        autosaveStateFile.deleteFile();

        const auto now = juce::Time::currentTimeMillis();

        edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
        edit.getTransport().play(false);
        const bool playing = edit.getTransport().isPlaying();

        const bool wroteWhilePlaying = safety.runAutosave(now + 61000);
        const bool copyWhilePlaying = autosaveStateFile.existsAsFile();

        edit.getTransport().stop(false, false);
        const bool stopped = ! edit.getTransport().isPlaying();

        // The pending save runs on the first tick after the stop even though the interval
        // has not elapsed again since the last copy.
        const bool wroteAfterStop = safety.runAutosave(now + 2000);
        const bool copyAfterStop = autosaveStateFile.existsAsFile();
        const bool secondTickSkipped = ! safety.runAutosave(now + 3000)
                                       && ! safety.autosaveDue(now + 70000);

        check("H-01 autosave does not write while the transport plays"
                  + (playing && ! wroteWhilePlaying && ! copyWhilePlaying
                         ? juce::String()
                         : juce::String(" playing=") + juce::String(static_cast<int>(playing))
                               + " wrote=" + juce::String(static_cast<int>(wroteWhilePlaying))
                               + " copy=" + juce::String(static_cast<int>(copyWhilePlaying))),
              saved && probe != nullptr && playing && ! wroteWhilePlaying && ! copyWhilePlaying);

        check("H-01 the pending autosave runs once after the stop"
                  + (stopped && wroteAfterStop && copyAfterStop && secondTickSkipped
                         ? juce::String()
                         : juce::String(" stopped=") + juce::String(static_cast<int>(stopped))
                               + " wrote=" + juce::String(static_cast<int>(wroteAfterStop))
                               + " copy=" + juce::String(static_cast<int>(copyAfterStop))
                               + " skipped=" + juce::String(static_cast<int>(secondTickSkipped))),
              stopped && wroteAfterStop && copyAfterStop && secondTickSkipped);
    }

    //==============================================================================
    // H-01 (Owner Q6 b): with Low Latency Mode on, the autosave records the enabled flags
    // a manual save writes without changing the live graph, and the bytes match it.
    {
        session.getEngine().getPluginManager().createBuiltInType<H01LatencyProbePlugin>();

        auto& host = session.getPluginHostManager();
        auto* track = controller.addAudioTrack("H01 Low Latency Track");
        auto pluginPtr = (track != nullptr)
                             ? host.insertBuiltInOnTrack(*track, H01LatencyProbePlugin::xmlTypeName)
                             : te::Plugin::Ptr{};
        auto* latencyPlugin = dynamic_cast<H01LatencyProbePlugin*>(pluginPtr.get());

        const auto projectFile = testRoot.getChildFile("H01LowLatency.tracktionedit");
        const bool saved = controller.writeEditFile(projectFile, true);
        safety.setProjectFile(projectFile);
        safety.markClean();
        safety.setAutosaveIntervalSeconds(60.0);

        session.toggleLowLatencyMode();
        const bool lowLatencyOn = session.isLowLatencyEnabled();
        const bool bypassedNow = latencyPlugin != nullptr && ! latencyPlugin->isEnabled();

        auto* probe = controller.addAudioTrack("H01 Bytes Probe");

        // The reference is what a manual save of this state writes today: it suspends the
        // runtime bypass, serialises the live edit and restores the bypass.
        const auto referenceFile = testRoot.getChildFile("H01Reference.tracktionedit");
        const bool wroteReference = controller.writeEditFile(referenceFile, false);

        host.resetLowLatencyBypassStatsForTest();
        const auto now = juce::Time::currentTimeMillis();
        const bool wrote = safety.runAutosave(now + 61000);

        const auto autosaveStateFile = SessionSafety::getAutosaveStateFile(safety.getAutosaveFile());
        const bool copyExists = autosaveStateFile.existsAsFile();
        const bool sameBytes = wroteReference && copyExists && referenceFile.existsAsFile()
                               && autosaveStateFile.loadFileAsString()
                                      == referenceFile.loadFileAsString();
        const bool noLiveToggle = host.getLowLatencyBypassStateWriteCountForTest() == 0;
        const bool stillBypassed = latencyPlugin != nullptr && ! latencyPlugin->isEnabled();

        session.toggleLowLatencyMode();
        const bool lowLatencyOff = ! session.isLowLatencyEnabled();

        check("H-01 an autosave never toggles the live Low Latency bypass"
                  + (lowLatencyOn && bypassedNow && noLiveToggle && stillBypassed
                         ? juce::String()
                         : juce::String(" on=") + juce::String(static_cast<int>(lowLatencyOn))
                               + " bypassed=" + juce::String(static_cast<int>(bypassedNow))
                               + " writes=" + juce::String(host.getLowLatencyBypassStateWriteCountForTest())
                               + " still=" + juce::String(static_cast<int>(stillBypassed))),
              saved && probe != nullptr && lowLatencyOn && bypassedNow && noLiveToggle
                  && stillBypassed && lowLatencyOff);

        check("H-01 the autosave bytes match the manual save in Low Latency Mode"
                  + (sameBytes ? juce::String()
                               : juce::String(" wrote=") + juce::String(static_cast<int>(wrote))
                                     + " copy=" + juce::String(static_cast<int>(copyExists))
                                     + " ref=" + juce::String(static_cast<int>(wroteReference))),
              wrote && sameBytes);
    }

    //==============================================================================
    // H-01: the background writer keeps one write in flight and the newest request wins.
    {
        AutosaveWriter writer;
        const auto target = testRoot.getChildFile("H01Writer.txt");

        juce::XmlElement first("KANTUS_TEST");
        first.setAttribute("value", "first");
        const bool queuedFirst = writer.requestSave(target, std::make_unique<juce::XmlElement>(first));

        juce::XmlElement second("KANTUS_TEST");
        second.setAttribute("value", "second");
        const bool queuedSecond = writer.requestSave(target, std::make_unique<juce::XmlElement>(second));

        const bool drained = writer.waitForIdle(5000);
        const auto text = readFileText(target);
        const bool newestWins = text.contains("second") && ! text.contains("first");
        const int writes = writer.getCompletedWriteCount();

        check("H-01 the autosave writer coalesces requests and the newest state wins"
                  + (queuedFirst && queuedSecond && drained && newestWins && writes >= 1 && writes <= 2
                         ? juce::String()
                         : juce::String(" q1=") + juce::String(static_cast<int>(queuedFirst))
                               + " q2=" + juce::String(static_cast<int>(queuedSecond))
                               + " idle=" + juce::String(static_cast<int>(drained))
                               + " writes=" + juce::String(writes)
                               + " text=" + text),
              queuedFirst && queuedSecond && drained && newestWins && writes >= 1 && writes <= 2);
    }

    //==============================================================================
    // H-01: requestAutosave queues the copy on the writer and the next tick is skipped.
    {
        const auto projectFile = testRoot.getChildFile("H01Queued.tracktionedit");
        const bool saved = controller.writeEditFile(projectFile, true);
        safety.setProjectFile(projectFile);
        safety.markClean();
        safety.setAutosaveIntervalSeconds(60.0);

        auto* probe = controller.addAudioTrack("H01 Queued Probe");
        const auto stateFile = SessionSafety::getAutosaveStateFile(safety.getAutosaveFile());
        stateFile.deleteFile();

        const auto now = juce::Time::currentTimeMillis();
        const bool queued = safety.requestAutosave(now + 61000);
        const bool drained = safety.waitForAutosaveWrite(5000);
        const bool copyExists = stateFile.existsAsFile();
        const bool skippedAfter = ! safety.autosaveDue(now + 70000);

        check("H-01 a queued autosave lands on the writer and is not repeated"
                  + (saved && probe != nullptr && queued && drained && copyExists && skippedAfter
                         ? juce::String()
                         : juce::String(" queued=") + juce::String(static_cast<int>(queued))
                               + " drained=" + juce::String(static_cast<int>(drained))
                               + " copy=" + juce::String(static_cast<int>(copyExists))
                               + " skipped=" + juce::String(static_cast<int>(skippedAfter))),
              saved && probe != nullptr && queued && drained && copyExists && skippedAfter);
    }

    //==============================================================================
    // H-02 (R21 P26): sealing an undo transaction must not wait for the wall clock.
    {
        um.clearUndoHistory();
        safety.setUndoHistoryDepth(1000);

        juce::ValueTree scratch("H02_SCRATCH");
        const auto started = juce::Time::getMillisecondCounterHiRes();

        for (int i = 0; i < 100; ++i) {
            um.beginNewTransaction("H02 Seal Step " + juce::String(i + 1));
            scratch.setProperty("value", i, &um);
            undo::sealOpenTransaction(edit);
        }

        const auto elapsedMs = juce::Time::getMillisecondCounterHiRes() - started;
        const int sealedSteps = SessionSafety::getUndoTransactionCount(edit);

        check("H-02 a hundred sealed transactions stay under 10 ms (measured "
                  + juce::String(elapsedMs, 2) + " ms)",
              sealedSteps == 100 && elapsedMs < 10.0);

        // Sealing must not rename or merge the steps that are already in the history.
        um.clearUndoHistory();
        um.beginNewTransaction("H02 Label");
        scratch.setProperty("value", 7, &um);
        undo::sealOpenTransaction(edit);
        um.beginNewTransaction("H02 Next");
        scratch.setProperty("value", 8, &um);

        const auto descriptions = um.getUndoDescriptions();
        const bool labelsKept = descriptions.size() == 2
                                && descriptions.contains("H02 Label")
                                && descriptions.contains("H02 Next");

        check("H-02 sealing keeps the undo labels unchanged"
                  + (labelsKept ? juce::String()
                                : juce::String(" size=") + juce::String(descriptions.size())),
              labelsKept);

        um.clearUndoHistory();
        safety.setUndoHistoryDepth(SessionSafety::kUndoHistoryDepth);
        safety.markClean();
    }

    //==============================================================================
    // H-03 (R21 P21): the audio thread count is a setting, and the default keeps every CPU.
    {
        auto& engine = session.getEngine();
        const int allCpus = juce::jmax(1, juce::SystemStats::getNumCpus());
        const bool defaultAll = engine.getEngineBehaviour().getNumberOfCPUsToUseForAudio() == allCpus
                                && session.getAudioThreadCountSetting() == 0
                                && session.getAudioThreadCount() == allCpus;

        session.setAudioThreadCount(4);
        const bool honoured = engine.getEngineBehaviour().getNumberOfCPUsToUseForAudio() == 4
                              && session.getAudioThreadCount() == 4;

        session.setAudioThreadCount(0);
        const bool restored = engine.getEngineBehaviour().getNumberOfCPUsToUseForAudio() == allCpus
                              && session.getAudioThreadCountSetting() == 0;

        // The setting is also a headless command, so an agent and the Owner run the same path.
        CommandService service(session);
        juce::var args(new juce::DynamicObject());
        args.getDynamicObject()->setProperty("count", 3);
        const auto result = service.execute("session.setAudioThreads", args);
        const auto readback = result.readback;
        const bool commandApplied = result.status == "applied"
                                    && static_cast<int>(readback.getProperty("effectiveAudioThreads", 0)) == 3
                                    && engine.getEngineBehaviour().getNumberOfCPUsToUseForAudio() == 3;
        session.setAudioThreadCount(0);

        check("H-03 the audio thread count setting reaches the engine behaviour"
                  + (defaultAll && honoured && restored && commandApplied
                         ? juce::String()
                         : juce::String(" cpus=") + juce::String(allCpus)
                               + " default=" + juce::String(static_cast<int>(defaultAll))
                               + " honoured=" + juce::String(static_cast<int>(honoured))
                               + " restored=" + juce::String(static_cast<int>(restored))
                               + " command=" + juce::String(static_cast<int>(commandApplied))),
              defaultAll && honoured && restored && commandApplied);
    }

    // 2H-B04: the history-position signature keeps the newest transactions, so it is the
    // same before an edit and after undoing that edit at the history cap; the audio
    // session signature also names an open transaction.
    {
        um.clearUndoHistory();
        safety.setUndoHistoryDepth(100);

        juce::ValueTree scratch("B04SCRATCH");
        for (int i = 0; i < 105; ++i) {
            um.beginNewTransaction("B04 Step " + juce::String(i + 1));
            scratch.setProperty("value", i, &um);
        }

        const int retained = um.getUndoDescriptions().size();

        safety.markClean();
        um.beginNewTransaction("B04 Extra");
        scratch.setProperty("value", 105, &um);
        const bool dirtyAfterEdit = safety.isDirty();
        const bool undone = um.canUndo() && um.undo();
        const bool cleanAfterUndo = ! safety.isDirty();

        // An open transaction is part of the position, so a command that leaves one open
        // is a document change even when the label and time match the saved step.
        um.clearUndoHistory();
        safety.markClean();
        um.beginNewTransaction("B04 Open");
        scratch.setProperty("open", 1, &um);
        const auto openSignature = session.getUndoSignatureForTest();
        undo::sealOpenTransaction(edit);
        const auto sealedSignature = session.getUndoSignatureForTest();
        const bool openMarked = openSignature.endsWith("|open")
                                && ! sealedSignature.contains("|open")
                                && openSignature != sealedSignature;

        um.clearUndoHistory();
        safety.markClean();

        check("2H-B04 the save signature survives the history cap and marks an open transaction"
                  " retained=" + juce::String(retained)
                  + " dirtyAfterEdit=" + juce::String(static_cast<int>(dirtyAfterEdit))
                  + " undone=" + juce::String(static_cast<int>(undone))
                  + " cleanAfterUndo=" + juce::String(static_cast<int>(cleanAfterUndo))
                  + " openMarked=" + juce::String(static_cast<int>(openMarked)),
              retained == 100 && dirtyAfterEdit && undone && cleanAfterUndo && openMarked);
    }

    // 2H-B05: deleting an autosave waits for a queued write, and the writer shuts down
    // without waiting out an idle poll.
    {
        const auto projectFile = testRoot.getChildFile("B05Plain.tracktionedit");
        const bool saved = controller.writeEditFile(projectFile, true);
        safety.setProjectFile(projectFile);
        safety.markClean();

        auto* probe = controller.addAudioTrack("B05 Probe");
        const bool queued = safety.requestAutosave(juce::Time::currentTimeMillis() + 61000);
        safety.deleteAutosave();
        juce::Thread::sleep(300);
        const auto stateFile = SessionSafety::getAutosaveStateFile(safety.getAutosaveFile());
        const bool stayedDeleted = ! stateFile.existsAsFile();

        double shutdownMs = 1000.0;
        {
            auto writer = std::make_unique<AutosaveWriter>();
            const auto target = testRoot.getChildFile("B05Writer.txt");
            target.deleteFile();
            auto snapshot = std::make_unique<juce::XmlElement>("KANTUS_SETTINGS");
            snapshot->setAttribute("value", 1);
            if (writer->requestSave(target, std::move(snapshot))) {
                const double start = juce::Time::getMillisecondCounterHiRes();
                writer.reset();
                shutdownMs = juce::Time::getMillisecondCounterHiRes() - start;
            } else {
                writer.reset();
            }
            target.deleteFile();
        }

        if (probe != nullptr && te::getAllTracks(edit).contains(probe))
            controller.deleteTrack(*probe);

        safety.markClean();

        check("2H-B05 a deleted autosave stays deleted and the writer shuts down in under 100 ms"
                  " queued=" + juce::String(static_cast<int>(queued))
                  + " stayedDeleted=" + juce::String(static_cast<int>(stayedDeleted))
                  + " shutdownMs=" + juce::String(shutdownMs, 1),
              saved && queued && stayedDeleted && shutdownMs < 100.0);
    }

    // 2H-B11: audioThreads persist in the settings store and reload in a fresh session, and
    // a live playback context is rebuilt when the count changes.
    {
        const auto settingsFile = UserSettingsStore::getDefaultFile();
        const auto backupText = settingsFile.existsAsFile() ? settingsFile.loadFileAsString()
                                                             : juce::String();

        struct SettingsRestore {
            juce::File file;
            juce::String text;
            ~SettingsRestore()
            {
                if (text.isEmpty())
                    file.deleteFile();
                else
                    file.replaceWithText(text);
            }
        } restore { settingsFile, backupText };

        const int original = session.getAudioThreadCountSetting();
        session.setAudioThreadCount(4);

        auto audioChild = UserSettingsStore::readChildCopy(settingsFile, "AUDIO");
        const bool persisted = audioChild != nullptr
                               && audioChild->getIntAttribute("audioThreads", -1) == 4;

        int reloaded = -1;
        {
            AudioSession fresh(false);
            reloaded = fresh.getAudioThreadCountSetting();
        }
        session.getEngine().getTemporaryFileManager().getTempDirectory().createDirectory();

        // A headless edit only allocates a playback context when shouldPlay() is true, which
        // playInStopEnabled provides without a device.
        const bool previousPlayInStop = edit.playInStopEnabled;
        edit.playInStopEnabled = true;
        edit.getTransport().ensureContextAllocated();
        auto* beforeContext = edit.getTransport().getCurrentPlaybackContext();
        const int rebuildsBefore = session.getPlaybackContextRebuildCountForTest();
        session.setAudioThreadCount(3);
        auto* afterContext = edit.getTransport().getCurrentPlaybackContext();
        const int rebuildsAfter = session.getPlaybackContextRebuildCountForTest();
        const bool rebuilt = beforeContext != nullptr && afterContext != nullptr
                             && rebuildsAfter == rebuildsBefore + 1;
        edit.getTransport().stop(false, false);
        edit.playInStopEnabled = previousPlayInStop;

        session.setAudioThreadCount(original);

        check("2H-B11 audioThreads persist, reload and rebuild a live playback context"
                  " persisted=" + juce::String(static_cast<int>(persisted))
                  + " reloaded=" + juce::String(reloaded)
                  + " context=" + juce::String(beforeContext != nullptr ? 1 : 0)
                  + " rebuilds=" + juce::String(rebuildsAfter - rebuildsBefore)
                  + " rebuilt=" + juce::String(static_cast<int>(rebuilt)),
              persisted && reloaded == 4 && rebuilt);
    }

    testTracksGoWhileTheyAreHeard(check);
    testSavingIsNothingToUndo(check);
    testClosing(check);
}

} // namespace kantus::tests
