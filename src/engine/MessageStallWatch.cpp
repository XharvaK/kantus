#include "engine/MessageStallWatch.h"

#include <algorithm>
#include <map>

namespace kantus {

namespace {

std::atomic<const char*> gCurrentTask { nullptr };

double nowMs() noexcept
{
    return juce::Time::getMillisecondCounterHiRes();
}

} // namespace

//==============================================================================
ScopedMessageTask::ScopedMessageTask(const char* name) noexcept
    : previous(gCurrentTask.exchange(name, std::memory_order_relaxed))
{
}

ScopedMessageTask::~ScopedMessageTask()
{
    gCurrentTask.store(previous, std::memory_order_relaxed);
}

const char* ScopedMessageTask::current() noexcept
{
    return gCurrentTask.load(std::memory_order_relaxed);
}

//==============================================================================
MessageStallWatch::MessageStallWatch(double threshold)
    : juce::Thread("Kantus stall watch"), thresholdMs(juce::jmax(1.0, threshold))
{
}

MessageStallWatch::~MessageStallWatch()
{
    stop();
}

void MessageStallWatch::start()
{
    if (isThreadRunning())
        return;

    startedAt = nowMs();
    startThread(juce::Thread::Priority::high);
}

void MessageStallWatch::stop()
{
    signalThreadShouldExit();
    notify();
    stopThread(2000);
}

std::vector<MessageStallWatch::Stall> MessageStallWatch::takeStalls()
{
    std::lock_guard<std::mutex> guard(lock);
    return std::exchange(stalls, {});
}

void MessageStallWatch::record(double waitedMs, const char* task, double sentAt)
{
    Stall stall;
    stall.task = task != nullptr ? juce::String(task) : juce::String("unnamed");
    stall.ms = waitedMs;
    stall.atSeconds = (sentAt - startedAt) / 1000.0;

    std::lock_guard<std::mutex> guard(lock);
    stalls.push_back(stall);
}

void MessageStallWatch::run()
{
    constexpr int kPingIntervalMs = 4;

    while (! threadShouldExit()) {
        // The ping is shared with the posted lambda, because a stalled message thread can
        // deliver it after this loop has given up on it (or after stop()).
        auto ping = std::make_shared<Ping>();
        const double sentAt = nowMs();

        if (! juce::MessageManager::callAsync([ping] { ping->deliveredAt.store(nowMs(), std::memory_order_release); })) {
            wait(50);
            continue;
        }

        // While the ping waits, remember the first named task seen past the threshold: that is
        // the task holding the thread, not one that started after it was released.
        const char* blamed = nullptr;

        for (;;) {
            const double delivered = ping->deliveredAt.load(std::memory_order_acquire);
            if (delivered >= 0.0) {
                const double waited = delivered - sentAt;
                if (waited > thresholdMs)
                    record(waited, blamed, sentAt);
                break;
            }

            if (threadShouldExit())
                return;

            if (blamed == nullptr && nowMs() - sentAt > thresholdMs)
                blamed = ScopedMessageTask::current();

            wait(1);
        }

        wait(kPingIntervalMs);
    }
}

juce::String MessageStallWatch::describe(const std::vector<Stall>& list)
{
    if (list.empty())
        return "No message-thread stalls.\n";

    std::map<juce::String, std::pair<int, double>> perTask;
    for (const auto& s : list) {
        auto& entry = perTask[s.task];
        ++entry.first;
        entry.second += s.ms;
    }

    auto sorted = list;
    std::sort(sorted.begin(), sorted.end(), [](const Stall& a, const Stall& b) { return a.ms > b.ms; });

    juce::String text;
    text << "Message-thread stalls: " << (int) list.size() << "\n";
    for (const auto& [task, entry] : perTask)
        text << "  " << task << ": " << entry.first << " stalls, " << juce::String(entry.second, 1) << " ms in all\n";

    text << "Longest first:\n";
    const auto shown = std::min<std::size_t>(sorted.size(), 40);
    for (std::size_t i = 0; i < shown; ++i)
        text << "  " << juce::String(sorted[i].ms, 1) << " ms  " << sorted[i].task << "  at "
             << juce::String(sorted[i].atSeconds, 2) << " s\n";

    return text;
}

} // namespace kantus
