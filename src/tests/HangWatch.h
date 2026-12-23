#pragma once

#include <juce_events/juce_events.h>

#include <atomic>

namespace kantus::tests {

/** Says where the message thread is when it hasn't come round for a while: three looks at its stack,
    so that an endless loop shows by what stays the same. For walks, where a hang has no crash file. */
class HangWatch final : private juce::Thread, private juce::Timer {
public:
    explicit HangWatch(int seconds);
    ~HangWatch() override;

private:
    void run() override;
    void timerCallback() override { lastSeen.store(juce::Time::getMillisecondCounter()); }

    const int limitMs;
    const unsigned long watched;
    std::atomic<juce::uint32> lastSeen;
};

} // namespace kantus::tests
