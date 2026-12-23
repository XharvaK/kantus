#include "engine/AutosaveWriter.h"

#include "engine/SessionSafety.h"

#include <juce_events/juce_events.h>

namespace kantus {

AutosaveWriter::AutosaveWriter()
    : juce::Thread("Kantus Autosave")
{
    // The writer starts idle: waitForIdle returns at once until a request arrives.
    idle.signal();

    // One low priority worker waits for snapshots for the life of the session. Nothing
    // is written on it until the message thread queues a finished snapshot.
    startThread(juce::Thread::Priority::low);
}

AutosaveWriter::~AutosaveWriter()
{
    // Ask the worker to exit before signalling, so a thread that is about to wait sees the
    // flag and a thread already waiting wakes for the signal (plan 22 item 2H-B05).
    signalThreadShouldExit();

    {
        const juce::ScopedLock lock(queueLock);
        stopping = true;
    }

    workReady.signal();
    stopThread(10000);
}

bool AutosaveWriter::requestSave(const juce::File& targetFile,
                                 std::unique_ptr<juce::XmlElement> snapshot)
{
    SaveJob job;
    job.stateFile = targetFile;
    job.snapshot = std::move(snapshot);
    job.isManual = false;
    return requestJob(std::move(job));
}

bool AutosaveWriter::requestJob(SaveJob saveJob)
{
    if (saveJob.stateFile == juce::File{} || saveJob.snapshot == nullptr)
        return false;

    const juce::ScopedLock lock(queueLock);

    if (stopping)
        return false;

    if (saveJob.isManual) {
        Job j;
        j.file = std::move(saveJob.stateFile);
        j.ensureAudioDir = std::move(saveJob.ensureAudioDir);
        j.snapshot = std::move(saveJob.snapshot);
        j.assets = std::move(saveJob.assets);
        j.postWriteWorkerTask = std::move(saveJob.postWriteWorkerTask);
        j.completionCallback = std::move(saveJob.completionCallback);
        j.isManual = true;
        j.hasJob = true;
        manualQueue.push_back(std::move(j));
    } else {
        if (waiting.hasJob)
            ++coalescedRequests;

        waiting.file = std::move(saveJob.stateFile);
        waiting.ensureAudioDir = std::move(saveJob.ensureAudioDir);
        waiting.snapshot = std::move(saveJob.snapshot);
        waiting.assets = std::move(saveJob.assets);
        waiting.postWriteWorkerTask = std::move(saveJob.postWriteWorkerTask);
        waiting.completionCallback = std::move(saveJob.completionCallback);
        waiting.isManual = false;
        waiting.hasJob = true;
    }

    idle.reset();
    workReady.signal();
    return true;
}

bool AutosaveWriter::isBusy() const
{
    const juce::ScopedLock lock(queueLock);
    return writing || waiting.hasJob || !manualQueue.empty();
}

bool AutosaveWriter::waitForIdle(int timeoutMs)
{
    if (! isBusy())
        return true;

    idle.wait(timeoutMs);
    return ! isBusy();
}

int AutosaveWriter::getCompletedWriteCount() const
{
    const juce::ScopedLock lock(queueLock);
    return completedWrites;
}

int AutosaveWriter::getCoalescedRequestCount() const
{
    const juce::ScopedLock lock(queueLock);
    return coalescedRequests;
}

bool AutosaveWriter::hasFinishedResult() const
{
    const juce::ScopedLock lock(queueLock);
    return hasFinished;
}

AutosaveWriter::Result AutosaveWriter::takeFinishedResult()
{
    const juce::ScopedLock lock(queueLock);
    hasFinished = false;
    const auto result = finished;
    finished = {};
    return result;
}

void AutosaveWriter::run()
{
    for (;;)
    {
        Job job;

        {
            const juce::ScopedLock lock(queueLock);

            if (!manualQueue.empty()) {
                job = std::move(manualQueue.front());
                manualQueue.pop_front();
                job.hasJob = true;
                writing = true;
            } else if (waiting.hasJob) {
                job = std::move(waiting);
                waiting = Job {};
                job.hasJob = true;
                writing = true;
            } else {
                writing = false;
                idle.signal();
            }
        }

        if (! job.hasJob) {
            // A stop request drains a waiting job first, so a queued autosave still lands.
            if (threadShouldExit())
                return;

            // A short poll keeps shutdown under the 100 ms test budget even when the exit
            // signal lands just before the wait.
            workReady.wait(50);
            workReady.reset();
            continue;
        }

        // Someone waits for a save they asked for; a busy computer lets a low priority wait for long.
        setPriority(job.isManual ? Priority::normal : Priority::low);

        bool ok = true;
        const auto parentDir = job.file.getParentDirectory();
        if (parentDir != juce::File{} && !parentDir.exists() && !parentDir.createDirectory().wasOk())
            ok = false;

        if (ok && job.ensureAudioDir != juce::File{} && !job.ensureAudioDir.exists()
            && !job.ensureAudioDir.createDirectory().wasOk())
            ok = false;

        // The state file is never pre-created: writeXmlAtomically publishes it last, after
        // every asset copy succeeded, through its own sibling temp file.
        for (const auto& asset : job.assets) {
            if (!ok)
                break;
            if (!asset.source.existsAsFile())
                continue;
            if (asset.skipIfSameSizeAndNewer
                && asset.destination.existsAsFile()
                && asset.destination.getSize() == asset.source.getSize()
                && asset.destination.getLastModificationTime() >= asset.source.getLastModificationTime())
                continue;
            if (!SessionSafety::copyFileAtomically(asset.source, asset.destination))
                ok = false;
        }

        if (ok)
            ok = SessionSafety::writeXmlAtomically(job.file, *job.snapshot);

        if (ok && job.postWriteWorkerTask)
            job.postWriteWorkerTask();

        if (job.completionCallback) {
            auto cb = std::move(job.completionCallback);
            if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
                juce::MessageManager::callAsync([cb = std::move(cb), ok]() mutable { cb(ok); });
        }

        const juce::ScopedLock lock(queueLock);
        writing = false;
        if (job.isManual) {
            // A manual save owns the project and its autosave cleanup: drop any autosave
            // that was waiting so it cannot recreate a stale copy after the cleanup.
            if (waiting.hasJob)
                waiting = Job {};
        } else {
            finished.file = job.file;
            finished.ok = ok;
            hasFinished = true;
            ++completedWrites;
        }

        if (! waiting.hasJob && manualQueue.empty())
            idle.signal();
    }
}

} // namespace kantus
