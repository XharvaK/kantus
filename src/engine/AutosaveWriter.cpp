#include "engine/AutosaveWriter.h"

#include "engine/SessionSafety.h"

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
    if (targetFile == juce::File{} || snapshot == nullptr)
        return false;

    const juce::ScopedLock lock(queueLock);

    if (stopping)
        return false;

    if (waiting.hasJob)
        ++coalescedRequests;

    waiting.file = targetFile;
    waiting.snapshot = std::move(snapshot);
    waiting.hasJob = true;

    idle.reset();
    workReady.signal();
    return true;
}

bool AutosaveWriter::isBusy() const
{
    const juce::ScopedLock lock(queueLock);
    return writing || waiting.hasJob;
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

            if (waiting.hasJob) {
                job.file = waiting.file;
                job.snapshot = std::move(waiting.snapshot);
                job.hasJob = true;
                waiting.hasJob = false;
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

        const bool ok = SessionSafety::writeXmlAtomically(job.file, *job.snapshot);

        const juce::ScopedLock lock(queueLock);
        writing = false;
        finished.file = job.file;
        finished.ok = ok;
        hasFinished = true;
        ++completedWrites;

        if (! waiting.hasJob)
            idle.signal();
    }
}

} // namespace kantus
