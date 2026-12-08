#pragma once

#include <juce_events/juce_events.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {

/** P0: names the message-thread task in progress, so the stall watch can say what held the
    thread. One relaxed store on entry and one on exit; the name must be a string literal. */
class ScopedMessageTask final {
public:
    explicit ScopedMessageTask(const char* name) noexcept;
    ~ScopedMessageTask();

    ScopedMessageTask(const ScopedMessageTask&) = delete;
    ScopedMessageTask& operator=(const ScopedMessageTask&) = delete;

    /** The innermost named task on the message thread, or null. Safe from any thread. */
    static const char* current() noexcept;

private:
    const char* previous = nullptr;
};

/** P0: finds message-thread stalls. A watcher thread posts a ping to the message thread every
    few milliseconds and times its delivery. A ping that waits longer than the threshold is a
    stall, logged with the ScopedMessageTask that was running while it waited. */
class MessageStallWatch final : private juce::Thread {
public:
    struct Stall {
        juce::String task;     // "unnamed" when no ScopedMessageTask was running
        double ms = 0.0;       // how long the ping waited
        double atSeconds = 0.0; // since start()
    };

    explicit MessageStallWatch(double thresholdMs = 16.0);
    ~MessageStallWatch() override;

    void start();
    void stop();

    /** The stalls so far, oldest first. Clears the list. */
    std::vector<Stall> takeStalls();

    /** The stalls as text, one per line, longest first, with a total per task. */
    static juce::String describe(const std::vector<Stall>& stalls);

private:
    struct Ping {
        std::atomic<double> deliveredAt { -1.0 };
    };

    void run() override;
    void record(double waitedMs, const char* task, double sentAt);

    const double thresholdMs;
    double startedAt = 0.0;
    std::mutex lock;
    std::vector<Stall> stalls;
};

} // namespace kantus
