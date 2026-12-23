#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>

namespace kantus {

/** Says in words how long a slow job still takes, from how fast it has gone so far. */
class TimeLeft {
public:
    void restart() noexcept { *this = {}; }

    /** `done` is 0..1 of the whole job and `now` is in milliseconds. " About 2 minutes left.", or
        nothing while it is too early to say, or for the last seconds. */
    juce::String after(double done, double now)
    {
        if (done <= 0.0)
            return said;

        if (startedAt < 0.0) {
            startedAt = now;
            startedWith = done;
        }

        // Not on every look, so the words don't flicker between two minutes.
        if (now - startedAt < kTooEarlyMs || done - startedWith < kTooLittle || now - saidAt < kStaysMs)
            return said;

        saidAt = now;
        const double seconds = (1.0 - std::min(1.0, done)) * (now - startedAt) / (done - startedWith) / 1000.0;
        const int minutes = juce::roundToInt(seconds / 60.0);
        said = seconds < 15.0 ? juce::String()
             : seconds < 45.0 ? juce::String(" Less than a minute left.")
             : minutes <= 1   ? juce::String(" About a minute left.")
                              : " About " + juce::String(minutes) + " minutes left.";
        return said;
    }

private:
    static constexpr double kTooEarlyMs = 6000.0, kTooLittle = 0.02, kStaysMs = 4000.0;

    double startedAt = -1.0, startedWith = 0.0, saidAt = -kStaysMs;
    juce::String said;
};

} // namespace kantus
