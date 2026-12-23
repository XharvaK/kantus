#include "tests/NightDataSelfTests.h"

#include "dsp/QuickSamplerPlugin.h"
#include "engine/AutosaveWriter.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CommentStore.h"
#include "engine/MixSnapshotController.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/SessionSafety.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

juce::String readText(const juce::File& file)
{
    return file.existsAsFile() ? file.loadFileAsString() : juce::String {};
}

bool writeToneWav(const juce::File& file, double seconds = 0.25)
{
    constexpr double sampleRate = 44100.0;

    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(sampleRate)
                                          .withNumChannels(1)
                                          .withBitsPerSample(16));
    if (writer == nullptr)
        return false;

    const int numSamples = static_cast<int>(seconds * sampleRate);
    juce::AudioBuffer<float> buffer(1, numSamples);
    for (int i = 0; i < numSamples; ++i) {
        const double phase = 2.0 * juce::MathConstants<double>::pi * 440.0
                             * static_cast<double>(i) / sampleRate;
        buffer.setSample(0, i, static_cast<float>(0.5 * std::sin(phase)));
    }

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

void pumpMessages(int milliseconds)
{
    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
        mm->runDispatchLoopUntil(milliseconds);
}

void waitForManualSave(SessionSafety& safety, bool& completed, bool& completedOk, int timeoutMs = 5000)
{
    juce::ignoreUnused(completedOk);
    const auto deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(timeoutMs);
    while (! completed && juce::Time::getMillisecondCounter() < deadline)
        pumpMessages(10);

    for (int i = 0; i < 100 && safety.hasPendingAutosaveWrite(); ++i)
        pumpMessages(5);
    pumpMessages(20);
}

juce::File makeTempRoot()
{
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusNightData_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    root.createDirectory();
    return root;
}

te::AudioTrack* firstAudioTrack(te::Edit& edit)
{
    auto tracks = te::getAudioTracks(edit);
    return tracks.isEmpty() ? nullptr : tracks.getFirst();
}

} // namespace

void runNightDataSelfTests(AudioSession& session,
                           const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session);
    const auto tempRoot = makeTempRoot();

    //==============================================================================
    // A3-01: async manual save completion keeps the snapshot baseline and ignores stale sessions.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& safety = s.getSessionSafety();

        const auto initial = tempRoot.getChildFile("A301Initial.kantus");
        controller.addAudioTrack("A301 Seed Track");
        const bool initialSaved = controller.saveProjectBundle(initial);
        safety.setProjectFile(initial);
        safety.markClean();
        safety.setAutosaveIntervalSeconds(1.0);
        controller.addAudioTrack("A301 Dirty Before Save");
        const bool dirtyBefore = safety.isDirty();

        const auto targetA = tempRoot.getChildFile("A301TargetA.kantus");
        bool completed = false;
        bool completedOk = false;
        const bool queued = safety.requestManualSave(targetA, false, true, {},
                                                     [&](bool ok) {
                                                         completed = true;
                                                         completedOk = ok;
                                                     });
        controller.addAudioTrack("A301 Edit During Save");
        waitForManualSave(safety, completed, completedOk);

        const bool targetWritten = targetA.getChildFile("project.tracktionedit").existsAsFile()
                                   && targetA.getChildFile("project.tracktionedit").getSize() > 0;
        const bool stillDirty = safety.isDirty();
        const bool titledDirty = safety.getDocumentTitle().endsWith(" *");
        const bool projectSwitched = safety.getProjectFile() == targetA;
        const auto now = juce::Time::currentTimeMillis();
        const bool autosaveEligible = safety.autosaveDue(now + 2000);
        const bool ok1 = initialSaved && dirtyBefore && queued && completed && completedOk
                         && targetWritten && stillDirty && titledDirty
                         && projectSwitched && autosaveEligible;
        check("A3-01 a save that completes after an edit leaves the project dirty"
                  + (ok1 ? juce::String()
                         : juce::String(" initial=") + juce::String(static_cast<int>(initialSaved))
                               + " queued=" + juce::String(static_cast<int>(queued))
                               + " completed=" + juce::String(static_cast<int>(completed))
                               + " ok=" + juce::String(static_cast<int>(completedOk))
                               + " dirtyBefore=" + juce::String(static_cast<int>(dirtyBefore))
                               + " written=" + juce::String(static_cast<int>(targetWritten))
                               + " dirty=" + juce::String(static_cast<int>(stillDirty))
                               + " title=" + juce::String(static_cast<int>(titledDirty))
                               + " switched=" + juce::String(static_cast<int>(projectSwitched))
                               + " due=" + juce::String(static_cast<int>(autosaveEligible))),
              ok1);

        // A new project replaces the session while the old save is still writing.
        controller.addAudioTrack("A301 Dirty Again");
        const auto staleTarget = tempRoot.getChildFile("A301StaleTarget.kantus");
        bool staleCompleted = false;
        bool staleOk = false;
        const bool staleQueued = safety.requestManualSave(staleTarget, false, true, {},
                                                          [&](bool ok) {
                                                              staleCompleted = true;
                                                              staleOk = ok;
                                                          });

        safety.bumpSessionGeneration();
        controller.resetToEmptyProject(s.getPluginHostManager());
        safety.discardUnsavedChanges();
        safety.setProjectFile({});
        safety.markClean();

        for (int i = 0; i < 400 && safety.isManualSaveInFlight(); ++i)
            pumpMessages(5);
        pumpMessages(30);

        const bool newSessionKept = safety.getProjectFile() == juce::File{};
        const bool newSessionClean = ! safety.isDirty();
        const bool staleFileWritten = staleTarget.getChildFile("project.tracktionedit").existsAsFile();
        const bool staleIgnored = ! staleCompleted;
        const bool ok2 = staleQueued && newSessionKept && newSessionClean && staleFileWritten && staleIgnored;
        check("A3-01 a save from an old session does not take over the new session's project file"
                  + (ok2 ? juce::String()
                         : juce::String(" queued=") + juce::String(static_cast<int>(staleQueued))
                               + " kept=" + juce::String(static_cast<int>(newSessionKept))
                               + " clean=" + juce::String(static_cast<int>(newSessionClean))
                               + " staleWritten=" + juce::String(static_cast<int>(staleFileWritten))
                               + " ignored=" + juce::String(static_cast<int>(staleIgnored))
                               + " staleOk=" + juce::String(static_cast<int>(staleOk))),
              ok2);
    }

    //==============================================================================
    // A3-02 + A3-03: failed Save As leaves the live Edit and its retriever untouched.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& edit = s.getEdit();
        auto& safety = s.getSessionSafety();

        const auto sourceWav = tempRoot.getChildFile("A302Clip.wav");
        const bool wavOk = writeToneWav(sourceWav);
        auto* track = controller.addAudioTrack("A302 Audio");
        auto* clip = track != nullptr ? controller.importAudioFile(*track, sourceWav, 0.0) : nullptr;
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        const bool ready = wavOk && wave != nullptr;
        const auto retrieverBefore = edit.editFileRetriever ? edit.editFileRetriever() : juce::File {};
        const auto clipPathBefore = wave != nullptr ? wave->getOriginalFile() : juce::File {};
        const auto storedBefore = wave != nullptr ? wave->getSourceFileReference().source.get() : juce::String {};

        const auto failedBundle = tempRoot.getChildFile("A302Failed.kantus");
        failedBundle.getChildFile("Audio").createDirectory();
        const auto obstacle = failedBundle.getChildFile("Audio").getChildFile(sourceWav.getFileName() + ".tmp");
        const bool obstacleCreated = obstacle.createDirectory().wasOk();

        const bool syncSaved = controller.writeProjectBundle(failedBundle, true);
        const auto retrieverAfterSync = edit.editFileRetriever ? edit.editFileRetriever() : juce::File {};
        const auto storedAfterSync = wave != nullptr ? wave->getSourceFileReference().source.get() : juce::String {};
        const bool noZeroState = ! failedBundle.getChildFile("project.tracktionedit").exists();
        const bool okSync = ready && obstacleCreated && ! syncSaved
                            && retrieverAfterSync == retrieverBefore
                            && storedAfterSync == storedBefore && noZeroState;
        check("A3-02 a failed synchronous Save As leaves clip paths and the edit retriever unchanged"
                  + (okSync ? juce::String()
                           : juce::String(" saved=") + juce::String(static_cast<int>(syncSaved))
                                 + " retr=" + retrieverAfterSync.getFullPathName()
                                 + " stored=" + storedAfterSync),
              okSync);

        bool completed = false;
        bool completedOk = true;
        const auto asyncBundle = tempRoot.getChildFile("A302FailedAsync.kantus");
        asyncBundle.getChildFile("Audio").createDirectory();
        const auto asyncObstacle = asyncBundle.getChildFile("Audio").getChildFile(sourceWav.getFileName() + ".tmp");
        const bool asyncObstacleCreated = asyncObstacle.createDirectory().wasOk();
        const bool queued = safety.requestManualSave(asyncBundle, false, true, {},
                                                     [&](bool ok) { completed = true; completedOk = ok; });
        waitForManualSave(safety, completed, completedOk);
        const auto retrieverAfterAsync = edit.editFileRetriever ? edit.editFileRetriever() : juce::File {};
        const auto storedAfterAsync = wave != nullptr ? wave->getSourceFileReference().source.get() : juce::String {};
        const bool asyncNoState = ! asyncBundle.getChildFile("project.tracktionedit").exists();
        const bool okAsync = ready && asyncObstacleCreated && queued && completed && ! completedOk
                             && retrieverAfterAsync == retrieverBefore
                             && storedAfterAsync == storedBefore && asyncNoState;
        check("A3-02 a failed asynchronous Save As leaves clip paths and the edit retriever unchanged"
                  + (okAsync ? juce::String()
                             : juce::String(" queued=") + juce::String(static_cast<int>(queued))
                                   + " completed=" + juce::String(static_cast<int>(completed))
                                   + " ok=" + juce::String(static_cast<int>(completedOk))
                                   + " retr=" + retrieverAfterAsync.getFullPathName()
                                   + " stored=" + storedAfterAsync),
              okAsync);

        const auto zeroBundle = tempRoot.getChildFile("A303Zero.kantus");
        zeroBundle.createDirectory();
        const auto zeroState = zeroBundle.getChildFile("project.tracktionedit");
        const bool zeroWritten = zeroState.replaceWithText("");
        auto loadedZero = controller.loadProjectBundle(zeroBundle);
        const bool zeroRejected = zeroWritten && loadedZero == nullptr;

        const auto plainZero = tempRoot.getChildFile("A303Zero.tracktionedit");
        const bool plainWritten = plainZero.replaceWithText("");
        auto loadedPlainZero = controller.loadProjectBundle(plainZero);
        const bool plainRejected = plainWritten && loadedPlainZero == nullptr;
        check("A3-03 a zero-byte project state file fails to open",
              zeroRejected && plainRejected);

        const auto recoveryProject = tempRoot.getChildFile("A303Recovery.kantus");
        const auto autosaveFile = SessionSafety::getAutosaveFileForProject(recoveryProject);
        const auto autosaveState = SessionSafety::getAutosaveStateFile(autosaveFile);
        autosaveState.getParentDirectory().createDirectory();
        const bool emptyAutosave = autosaveState.replaceWithText("");
        const auto recovery = SessionSafety::findRecovery(recoveryProject);
        SessionSafety::RecoveryInfo directInfo;
        directInfo.autosaveStateFile = autosaveState;
        const bool recoveryRejected = emptyAutosave && ! recovery.isValid() && ! directInfo.isValid();
        check("A3-03 a zero-byte autosave is not offered for recovery", recoveryRejected);
    }

    //==============================================================================
    // A3-04 (engine side): a failed open leaves the dirty state and autosave intact.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& safety = s.getSessionSafety();

        const auto project = tempRoot.getChildFile("A304Project.kantus");
        controller.saveProjectBundle(project);
        safety.setProjectFile(project);
        safety.markClean();
        controller.addAudioTrack("A304 Unsaved Work");
        safety.setAutosaveIntervalSeconds(1.0);
        const auto wrote = safety.runAutosave(juce::Time::currentTimeMillis() + 2000);
        const auto autosaveState = SessionSafety::getAutosaveStateFile(safety.getAutosaveFile());
        const auto missingTarget = tempRoot.getChildFile("A304Missing.kantus");
        auto loaded = controller.loadProjectBundle(missingTarget);
        const bool ok = wrote && autosaveState.existsAsFile() && loaded == nullptr
                        && safety.isDirty()
                        && safety.getDocumentTitle().endsWith(" *")
                        && autosaveState.existsAsFile();
        check("A3-04 a failed open leaves the current project dirty with its autosave",
              ok);
    }

    //==============================================================================
    // A3-06: a newer stored format version is warned about and never lowered by saving.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& edit = s.getEdit();

        const auto bundle = tempRoot.getChildFile("A306Newer.kantus");
        const bool firstSaved = controller.saveProjectBundle(bundle);
        const auto stateFile = bundle.getChildFile("project.tracktionedit");
        bool bumped = false;
        if (auto xml = juce::parseXML(stateFile)) {
            xml->setAttribute("kantusFormatVersion", 2);
            bumped = stateFile.replaceWithText(xml->toString());
        }

        auto loaded = controller.loadProjectBundle(bundle);
        const bool loadedOk = firstSaved && bumped && loaded != nullptr;
        if (loaded != nullptr)
            s.replaceEdit(std::move(loaded));

        const auto warning = controller.getLoadedFormatWarning();
        const bool warned = warning.isNotEmpty() && warning.containsIgnoreCase("newer");
        const int loadedVersion = controller.getLoadedFormatVersion();

        const auto saved = tempRoot.getChildFile("A306Saved.kantus");
        const bool savedOk = loadedOk && controller.saveProjectBundle(saved);
        int savedVersion = 0;
        if (auto xml = juce::parseXML(saved.getChildFile("project.tracktionedit")))
            savedVersion = xml->getIntAttribute("kantusFormatVersion", 0);

        const bool ok = loadedOk && warned && loadedVersion == 2 && savedOk
                        && savedVersion >= 2;
        check("A3-06 saving a newer project does not lower its stored format version"
                  + (ok ? juce::String()
                        : juce::String(" loaded=") + juce::String(static_cast<int>(loadedOk))
                              + " warned=" + juce::String(static_cast<int>(warned))
                              + " loadedVersion=" + juce::String(loadedVersion)
                              + " saved=" + juce::String(static_cast<int>(savedOk))
                              + " savedVersion=" + juce::String(savedVersion)
                              + " warning=" + warning),
              ok);

        // A file with values that no song can have opens all the same, and says so.
        const auto damaged = tempRoot.getChildFile("Damaged.kantus");
        const auto damagedFile = damaged.getChildFile("project.tracktionedit");
        auto* track = te::getAudioTracks(s.getEdit()).getFirst();
        const bool written = track != nullptr
                             && track->insertMIDIClip("Good", { te::TimePosition::fromSeconds(1.0), te::TimePosition::fromSeconds(3.0) }, nullptr) != nullptr
                             && track->insertMIDIClip("Bad", { te::TimePosition::fromSeconds(5.0), te::TimePosition::fromSeconds(7.0) }, nullptr) != nullptr
                             && controller.saveProjectBundle(damaged);
        auto healthy = written ? controller.loadProjectBundle(damaged) : nullptr;
        const bool opensHealthy = healthy != nullptr;
        if (opensHealthy)
            s.replaceEdit(std::move(healthy));
        const bool quiet = opensHealthy && ! controller.getLoadedFormatWarning().contains("damaged");
        if (auto xml = juce::parseXML(damagedFile)) {
            const std::function<void(juce::XmlElement&)> spoil = [&spoil](juce::XmlElement& element) {
                if (element.getStringAttribute("name") == "Bad" && element.hasTagName("MIDICLIP"))
                    element.setAttribute("length", "-1");
                if (element.hasTagName("TEMPO"))
                    element.setAttribute("bpm", "nan");
                for (auto* child : element.getChildIterator())
                    spoil(*child);
            };
            spoil(*xml);
            damagedFile.replaceWithText(xml->toString());
        }
        auto opened = controller.loadProjectBundle(damaged);
        double good = -1.0, bad = -1.0, bpm = 0.0;
        if (opened != nullptr) {
            bpm = opened->tempoSequence.getTempo(0)->getBpm();
            for (auto* t : te::getAudioTracks(*opened))
                for (auto* clip : t->getClips())
                    (clip->getName() == "Good" ? good : clip->getName() == "Bad" ? bad : bpm) = clip->getName() == "Good" || clip->getName() == "Bad"
                                                                                                     ? clip->getPosition().getLength().inSeconds()
                                                                                                     : bpm;
        }
        if (opened != nullptr)
            s.replaceEdit(std::move(opened));
        check("A song with impossible values in its file opens, and Kantus says that it is damaged (" + juce::String(good) + " " + juce::String(bad)
                  + " " + juce::String(bpm) + " " + controller.getLoadedFormatWarning() + ")",
              quiet && std::abs(good - 2.0) < 1.0e-6 && std::abs(bad - 1.0) < 1.0e-6 && std::abs(bpm - 120.0) < 1.0e-6
                  && controller.getLoadedFormatWarning().contains("damaged"));
        juce::ignoreUnused(edit);
    }

    //==============================================================================
    // A3-08 + A3-05: exports refuse during recording and failing exports leave targets intact.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& edit = s.getEdit();
        auto& transport = edit.getTransport();

        const auto target = tempRoot.getChildFile("A308Target.wav");
        const bool seeded = target.replaceWithText("existing target content");
        const auto original = readText(target);

        // A3-05: record, then try to export WAV.
        transport.stop(false, false);
        transport.record(false, true);
        const bool recordingStarted = transport.isRecording();
        ProjectController::ExportOptions options;
        const auto recResult = controller.exportWav(target, options);
        const bool stillRecording = transport.isRecording();
        const bool targetUntouchedDuringRecord = readText(target) == original;
        const bool recordRefused = recordingStarted && ! recResult.success && stillRecording
                                   && recResult.error == "Stop recording before you bounce."
                                   && targetUntouchedDuringRecord;
        transport.stop(false, false);
        transport.freePlaybackContext();

        check("A3-05 performExport refuses while recording and keeps the take and target intact"
                  + (recordRefused ? juce::String()
                                   : juce::String(" started=") + juce::String(static_cast<int>(recordingStarted))
                                         + " success=" + juce::String(static_cast<int>(recResult.success))
                                         + " recording=" + juce::String(static_cast<int>(stillRecording))
                                         + " error=" + recResult.error),
              recordRefused);

        // A3-08: an empty edit cannot render, so the existing target must survive.
        const bool targetRebumped = target.replaceWithText("existing target content");
        s.replaceEdit(te::createEmptyEdit(s.getEngine(), {}));
        auto emptyTracks = te::getAllTracks(s.getEdit());
        for (int i = emptyTracks.size() - 1; i >= 0; --i) {
            if (auto* tr = emptyTracks.getUnchecked(i); tr != nullptr && ! te::TrackList::isFixedTrack(tr->state))
                s.getEdit().deleteTrack(tr);
        }
        const auto emptyResult = s.getProjectController().exportWav(target, options);
        const bool targetStillOriginal = readText(target) == original;
        const bool ok08 = seeded && targetRebumped && ! emptyResult.success && targetStillOriginal;
        check("A3-08 a failing export leaves an existing target file untouched"
                  + (ok08 ? juce::String()
                          : juce::String(" seeded=") + juce::String(static_cast<int>(seeded))
                                + " success=" + juce::String(static_cast<int>(emptyResult.success))
                                + " error=" + emptyResult.error
                                + " text=" + readText(target)),
              ok08);
    }

    //==============================================================================
    // A3-09: asset copies are atomic, keep the previous destination on failure, and skip equal files.
    {
        const auto source = tempRoot.getChildFile("A309Source.txt");
        const auto destination = tempRoot.getChildFile("A309Dest.txt");
        const bool sourceWritten = source.replaceWithText("new content");
        const bool destWritten = destination.replaceWithText("old content");
        const auto obstacle = destination.getSiblingFile(destination.getFileName() + ".tmp");
        const bool obstacleCreated = obstacle.createDirectory().wasOk();
        const bool failedCopy = SessionSafety::copyFileAtomically(source, destination);
        const bool keptOld = readText(destination) == "old content";
        obstacle.deleteRecursively();
        const bool okCopy = SessionSafety::copyFileAtomically(source, destination);
        const bool replaced = readText(destination) == "new content";

        const auto jobState = tempRoot.getChildFile("A309Job.txt");
        jobState.deleteFile();
        const bool jobDestWritten = destination.replaceWithText("old content");
        const bool jobObstacle = obstacle.createDirectory().wasOk();
        AutosaveWriter writer;
        AutosaveWriter::SaveJob job;
        job.stateFile = jobState;
        job.snapshot = std::make_unique<juce::XmlElement>("KANTUS_TEST");
        job.snapshot->setAttribute("value", "state");
        AutosaveWriter::AssetCopy copy;
        copy.source = source;
        copy.destination = destination;
        copy.skipIfSameSizeAndNewer = false;
        job.assets.push_back(copy);
        const bool queued = writer.requestJob(std::move(job));
        writer.waitForIdle(5000);
        const bool jobKeptOld = readText(destination) == "old content";
        const bool stateNotWrittenOnAssetFailure = ! jobState.existsAsFile();
        obstacle.deleteRecursively();

        // Skip when destination has the same size and modification time.
        const auto skipState = tempRoot.getChildFile("A309SkipState.txt");
        skipState.deleteFile();
        const bool skipDestWritten = destination.replaceWithText("old content");
        const auto modTime = source.getLastModificationTime();
        destination.setLastModificationTime(modTime);
        source.setLastModificationTime(modTime);
        AutosaveWriter skipWriter;
        AutosaveWriter::SaveJob skipJob;
        skipJob.stateFile = skipState;
        skipJob.snapshot = std::make_unique<juce::XmlElement>("KANTUS_TEST");
        AutosaveWriter::AssetCopy skipCopy;
        skipCopy.source = source;
        skipCopy.destination = destination;
        skipCopy.skipIfSameSizeAndNewer = true;
        skipJob.assets.push_back(skipCopy);
        skipWriter.requestJob(std::move(skipJob));
        skipWriter.waitForIdle(5000);
        const bool skipped = readText(destination) == "old content" && skipState.existsAsFile();

        const bool ok = sourceWritten && destWritten && obstacleCreated && ! failedCopy && keptOld
                        && okCopy && replaced && jobDestWritten && jobObstacle && queued
                        && jobKeptOld && stateNotWrittenOnAssetFailure && skipDestWritten && skipped;
        check("A3-09 asset copies replace atomically and skip an unchanged destination"
                  + (ok ? juce::String()
                        : juce::String(" old=") + juce::String(static_cast<int>(keptOld))
                              + " replaced=" + juce::String(static_cast<int>(replaced))
                              + " jobOld=" + juce::String(static_cast<int>(jobKeptOld))
                              + " state=" + juce::String(static_cast<int>(stateNotWrittenOnAssetFailure))
                              + " skipped=" + juce::String(static_cast<int>(skipped))),
              ok);
    }

    //==============================================================================
    // A3-11: Save As carries the bundle comments into the new bundle.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        controller.addAudioTrack("A311 Comments Track");
        const auto bundleA = tempRoot.getChildFile("A311Song.kantus");
        const bool savedA = controller.saveProjectBundle(bundleA);
        const auto commentsA = CommentStore::pathForEdit(s.getEdit());
        const juce::String commentLine = "{\"id\":\"c1\",\"body\":\"keep me\"}\n";
        const bool wroteComments = commentsA.replaceWithText(commentLine);

        const auto bundleB = tempRoot.getChildFile("A311Copy.kantus");
        const bool savedB = controller.saveProjectBundle(bundleB);
        const auto commentsB = CommentStore::pathForEdit(s.getEdit());
        const auto contentB = readText(commentsB);
        const bool copied = contentB.trimEnd() == commentLine.trimEnd();
        const bool ok = savedA && wroteComments && savedB && copied
                        && commentsB.getFileName() == "comments.jsonl"
                        && commentsB.isAChildOf(bundleB);
        check("A3-11 Save As copies the project comments into the new bundle"
                  + (ok ? juce::String()
                        : juce::String(" savedA=") + juce::String(static_cast<int>(savedA))
                              + " wrote=" + juce::String(static_cast<int>(wroteComments))
                              + " commentsA=" + commentsA.getFullPathName()
                              + " savedB=" + juce::String(static_cast<int>(savedB))
                              + " commentsB=" + commentsB.getFullPathName()
                              + " content=" + contentB.replace("\n", "\\n").replace("\r", "\\r")
                              + " child=" + juce::String(static_cast<int>(commentsB.isAChildOf(bundleB)))),
              ok);
    }

    //==============================================================================
    // A3-12: autosave is suppressed during a manual save and a waiting autosave is dropped.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& safety = s.getSessionSafety();
        const auto bundleA = tempRoot.getChildFile("A312First.kantus");
        const auto bundleB = tempRoot.getChildFile("A312Second.kantus");
        controller.saveProjectBundle(bundleA);
        safety.setProjectFile(bundleA);
        safety.markClean();
        safety.setAutosaveIntervalSeconds(1.0);
        controller.addAudioTrack("A312 Dirty Track");
        const auto now = juce::Time::currentTimeMillis();
        const bool dueBefore = safety.autosaveDue(now + 2000);

        bool completed = false;
        bool completedOk = false;
        auto postTask = [bundleA, bundleB]() {
            SessionSafety::deleteAutosaveForProject({});
            SessionSafety::deleteAutosaveForProject(bundleA);
            SessionSafety::deleteAutosaveForProject(bundleB);
        };
        const bool queued = safety.requestManualSave(bundleB, false, true, postTask,
                                                     [&](bool ok) {
                                                         completed = true;
                                                         completedOk = ok;
                                                     });
        const bool dueWhileManual = safety.autosaveDue(now + 2000);
        const bool autosaveRefused = ! safety.requestAutosave(now + 2000);
        waitForManualSave(safety, completed, completedOk);
        const auto survivingAutosave = SessionSafety::getAutosaveStateFile(
            SessionSafety::getAutosaveFileForProject(bundleB));
        const auto ok = dueBefore && queued && ! dueWhileManual && autosaveRefused
                        && completed && completedOk && ! survivingAutosave.existsAsFile()
                        && bundleB.getChildFile("project.tracktionedit").existsAsFile();
        check("A3-12 no autosave copy survives a manual save that runs while autosave is due"
                  + (ok ? juce::String()
                        : juce::String(" due=") + juce::String(static_cast<int>(dueBefore))
                              + " queued=" + juce::String(static_cast<int>(queued))
                              + " dueDuring=" + juce::String(static_cast<int>(dueWhileManual))
                              + " refused=" + juce::String(static_cast<int>(autosaveRefused))
                              + " completed=" + juce::String(static_cast<int>(completed))
                              + " ok=" + juce::String(static_cast<int>(completedOk))
                              + " survives=" + juce::String(static_cast<int>(survivingAutosave.existsAsFile()))),
              ok);

        // Writer-level: an autosave queued while a manual job is finishing is dropped.
        AutosaveWriter writer;
        const auto manualFile = tempRoot.getChildFile("A312Manual.txt");
        const auto autosaveFile = tempRoot.getChildFile("A312Auto.txt");
        manualFile.deleteFile();
        autosaveFile.deleteFile();
        juce::WaitableEvent entered { false };
        juce::WaitableEvent release { false };
        AutosaveWriter::SaveJob manualJob;
        manualJob.stateFile = manualFile;
        manualJob.snapshot = std::make_unique<juce::XmlElement>("KANTUS_TEST");
        manualJob.isManual = true;
        manualJob.postWriteWorkerTask = [&entered, &release] {
            entered.signal();
            release.wait(5000);
        };
        const bool manualQueued = writer.requestJob(std::move(manualJob));
        const bool enteredPost = entered.wait(5000);
        AutosaveWriter::SaveJob autoJob;
        autoJob.stateFile = autosaveFile;
        autoJob.snapshot = std::make_unique<juce::XmlElement>("KANTUS_TEST");
        autoJob.isManual = false;
        const bool autoQueued = writer.requestJob(std::move(autoJob));
        release.signal();
        const bool drained = writer.waitForIdle(5000);
        const bool dropped = ! autosaveFile.existsAsFile() && manualFile.existsAsFile();
        check("A3-12 the writer drops a waiting autosave when a manual save completes"
                  + (dropped && manualQueued && enteredPost && autoQueued && drained
                         ? juce::String()
                         : juce::String(" manual=") + juce::String(static_cast<int>(manualQueued))
                               + " entered=" + juce::String(static_cast<int>(enteredPost))
                               + " auto=" + juce::String(static_cast<int>(autoQueued))
                               + " drained=" + juce::String(static_cast<int>(drained))
                               + " autoExists=" + juce::String(static_cast<int>(autosaveFile.existsAsFile()))),
              dropped && manualQueued && enteredPost && autoQueued && drained);
    }

    //==============================================================================
    // A3-14: overlap mode changes are undoable without disturbing the previous edit.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& edit = s.getEdit();
        auto& um = edit.getUndoManager();

        um.clearUndoHistory();
        auto* track = controller.addAudioTrack("A314 Keep Track");
        const int trackCount = te::getAudioTracks(edit).size();
        const auto audioBefore = controller.getOverlapAudioMode();
        const bool setAudio = controller.setOverlapAudioMode(ProjectController::OverlapRecordingMode::replace);
        const bool audioChanged = controller.getOverlapAudioMode() == ProjectController::OverlapRecordingMode::replace;
        const bool undoneAudio = um.undo();
        const bool audioRestored = controller.getOverlapAudioMode() == audioBefore;
        const bool trackKept = te::getAudioTracks(edit).size() == trackCount;

        um.clearUndoHistory();
        const auto midiBefore = controller.getOverlapMidiMode();
        const bool setMidi = controller.setOverlapMidiMode(ProjectController::OverlapRecordingMode::merge);
        const bool midiChanged = controller.getOverlapMidiMode() == ProjectController::OverlapRecordingMode::merge;
        const bool undoneMidi = um.undo();
        const bool midiRestored = controller.getOverlapMidiMode() == midiBefore;

        const bool ok = track != nullptr && setAudio && audioChanged && undoneAudio && audioRestored
                        && trackKept && setMidi && midiChanged && undoneMidi && midiRestored;
        check("A3-14 undoing an overlap mode change restores it and leaves the earlier edit alone",
              ok);
    }

    //==============================================================================
    // A3-17: missing clip media is listed and named in the notice.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        const auto sourceWav = tempRoot.getChildFile("A317Missing.wav");
        const bool wavOk = writeToneWav(sourceWav);
        const auto bundle = tempRoot.getChildFile("A317Bundle.kantus");
        if (auto* track = controller.addAudioTrack("A317 Audio"))
            controller.importAudioFile(*track, sourceWav, 0.0);
        const bool saved = wavOk && controller.saveProjectBundle(bundle);
        const auto bundledAudio = bundle.getChildFile("Audio").getChildFile(sourceWav.getFileName());
        const bool removed = saved && bundledAudio.deleteFile();

        auto loaded = controller.loadProjectBundle(bundle);
        juce::StringArray missing;
        if (loaded != nullptr)
            missing = ProjectController::collectMissingReferences(*loaded);
        const auto notice = ProjectController::formatMissingReferencesNotice(missing);
        // Only the clip is missing: the master fader is in no track's plugin list, but it is there.
        const bool namesMissing = missing == juce::StringArray(sourceWav.getFileName())
                                  && notice.contains(sourceWav.getFileName());
        const bool ok = wavOk && saved && removed && loaded != nullptr && namesMissing;

        juce::StringArray many;
        for (int i = 1; i <= 7; ++i)
            many.add("file" + juce::String(i) + ".wav");
        const auto manyNotice = ProjectController::formatMissingReferencesNotice(many);
        const bool capped = manyNotice.contains("and 2 more") && ! manyNotice.contains("file6.wav")
                            && ! manyNotice.contains("file7.wav");

        check("A3-17 missing clip media is listed and named in the load notice"
                  + (ok && capped ? juce::String()
                                  : juce::String(" saved=") + juce::String(static_cast<int>(saved))
                                        + " removed=" + juce::String(static_cast<int>(removed))
                                        + " loaded=" + juce::String(static_cast<int>(loaded != nullptr))
                                        + " missing=" + missing.joinIntoString("|")
                                        + " notice=" + notice
                                        + " capped=" + juce::String(static_cast<int>(capped))),
              ok && capped);
    }

    //==============================================================================
    // A new song starts with nothing of the one before it.
    {
        AudioSession s(false);
        auto& controller = s.getProjectController();
        auto& edit = s.getEdit();
        auto& safety = s.getSessionSafety();
        safety.setProjectFile({});

        ChordController::addChord(edit, "Am", 0.0, 4.0);
        PunchController::setRange(edit, nullptr, 4.0, 8.0);
        MixSnapshotController(edit).save("Loud");
        const auto commentsFile = CommentStore::pathForSession(s);
        CommentStore(edit, commentsFile).add("Too long", "Doc", {});
        const bool filled = ! ChordController::getChords(edit).empty() && commentsFile.existsAsFile()
                            && edit.state.getChildWithName("KANTUS_MIX_SNAPSHOTS").isValid()
                            && edit.state.getChildWithName("KANTUS_PUNCH_SETTINGS").isValid();

        controller.resetToEmptyProject(s.getPluginHostManager());
        safety.discardUnsavedChanges();
        CommentStore comments(edit, CommentStore::pathForSession(s));
        comments.load();
        check("a new song has no chords, mix snapshots, punch range or comments of the last one",
              filled && ChordController::getChords(edit).empty() && comments.getAll().empty()
                  && ! edit.state.getChildWithName("KANTUS_MIX_SNAPSHOTS").isValid()
                  && ! edit.state.getChildWithName("KANTUS_PUNCH_SETTINGS").isValid());
    }

    tempRoot.deleteRecursively();
}

} // namespace kantus::tests
