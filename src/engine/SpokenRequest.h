#pragma once

#include "engine/SpeechToText.h"

#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <memory>

namespace kantus {

class AudioSession;

/** Hold a key, say what you want, let go. The session always remembers the last minute of the
    inputs, so the words come from there and nothing has to be armed. What was said is marked in
    that memory, so Shift+R never puts it in the song. Message thread. */
class SpokenRequest final : private juce::Timer {
public:
    enum class State {
        idle,
        pressed,   ///< the key is down, maybe only for a moment
        listening,
        writing    ///< the words are being written down
    };

    /** A shorter press only calls the ask line. */
    static constexpr double holdMs = 300.0;
    /** The memory holds a minute, so a longer request would lose its start. */
    static constexpr double longestMs = 55000.0;

    SpokenRequest(AudioSession& session, std::unique_ptr<SpeechToText> speechToText);
    ~SpokenRequest() override;

    bool isInstalled() const { return writer != nullptr && writer->isInstalled(); }
    State getState() const noexcept { return state; }
    /** How loud the voice is, 0 to 1. */
    float getLevel() const noexcept { return level; }

    /** The key went down. It repeats while it is held, which changes nothing. */
    void press();
    /** Forgets what was said. */
    void cancel();

    std::function<bool()> isKeyDown;
    std::function<void()> onChange;
    std::function<void(const juce::String& words)> onWords;
    std::function<void(const juce::String& problem)> onProblem;

    /** One look at the key, the level and the writer. The timer does this. */
    void tick();
    void setClockForTest(std::function<double()> clock) { nowMs = std::move(clock); }

private:
    class Job;

    void timerCallback() override { tick(); }
    void setState(State newState);
    void finish();
    void fail(const juce::String& problem);

    AudioSession& session;
    std::unique_ptr<SpeechToText> writer;
    std::unique_ptr<Job> job;
    std::function<double()> nowMs;
    State state = State::idle;
    double pressedAt = 0.0;
    std::int64_t firstSample = 0;
    float level = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpokenRequest)
};

} // namespace kantus
