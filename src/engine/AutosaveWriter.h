#pragma once

#include <juce_core/juce_core.h>

#include <memory>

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

    struct Result {
        juce::File file;
        bool ok = false;
    };

    AutosaveWriter();
    ~AutosaveWriter() override;

    /** Queues a snapshot for targetFile. Returns false for an empty target or a null
        snapshot, and once the writer is shutting down. */
    bool requestSave(const juce::File& targetFile, std::unique_ptr<juce::XmlElement> snapshot);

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
        std::unique_ptr<juce::XmlElement> snapshot;
        bool hasJob = false;
    };

    mutable juce::CriticalSection queueLock;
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
