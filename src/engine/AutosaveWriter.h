#pragma once

#include <juce_core/juce_core.h>

#include <deque>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/**
    Writes autosave copies on a background thread.

    The message thread builds a finished XML snapshot (plugin state already flushed)
    and hands it over; the worker serialises it and writes it through
    SessionSafety::writeXmlAtomically, so the message thread never waits for the disk.

    One write runs at a time. A request that arrives while a write is running waits in
    a single slot, and a newer request replaces the waiting one, so the newest state
    wins and the queue never grows. The worker touches only its own job and files: it
    never reads the Edit, the plugin host or the message manager.
*/
class AutosaveWriter final : private juce::Thread {
public:
    static constexpr int kDefaultWaitTimeoutMs = 5000;

    struct AssetCopy {
        juce::File source;
        juce::File destination;
        bool skipIfSameSizeAndNewer = true;
    };

    struct SaveJob {
        juce::File stateFile;
        juce::File ensureAudioDir;
        std::unique_ptr<juce::XmlElement> snapshot;
        std::vector<AssetCopy> assets;
        std::function<void()> postWriteWorkerTask;
        std::function<void(bool)> completionCallback;
        bool isManual = false;
    };

    struct Result {
        juce::File file;
        bool ok = false;
    };

    AutosaveWriter();
    ~AutosaveWriter() override;

    /** Queues an autosave snapshot for targetFile (coalesced in a single slot). */
    bool requestSave(const juce::File& targetFile, std::unique_ptr<juce::XmlElement> snapshot);

    /** Queues a structured save job (autosave coalesced, or manual FIFO) including off-thread
        directory creation, asset copies, atomic XML flush, and optional post-write tasks. */
    bool requestJob(SaveJob job);

    /** True while a write runs or a request waits. */
    bool isBusy() const;

    /** Waits until nothing is queued or running. True when the writer is idle. */
    bool waitForIdle(int timeoutMs = kDefaultWaitTimeoutMs);

    int getCompletedWriteCount() const;
    int getCoalescedRequestCount() const;

    /** The newest finished write, taken once. */
    bool hasFinishedResult() const;
    Result takeFinishedResult();

private:
    void run() override;

    struct Job {
        juce::File file;
        juce::File ensureAudioDir;
        std::unique_ptr<juce::XmlElement> snapshot;
        std::vector<AssetCopy> assets;
        std::function<void()> postWriteWorkerTask;
        std::function<void(bool)> completionCallback;
        bool isManual = false;
        bool hasJob = false;
    };

    mutable juce::CriticalSection queueLock;
    std::deque<Job> manualQueue;
    Job waiting;
    bool writing = false;
    bool stopping = false;
    int completedWrites = 0;
    int coalescedRequests = 0;
    Result finished;
    bool hasFinished = false;
    juce::WaitableEvent workReady { true };
    juce::WaitableEvent idle { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutosaveWriter)
};

} // namespace kantus
