#pragma once

#include "engine/HeardTempo.h"

#include <atomic>
#include <memory>

namespace kantus {

/** Listens to the only recording in a song for its beat, in the background, so the song can take it
    over. Message thread. */
class RecordingTempo final {
public:
    RecordingTempo();
    ~RecordingTempo();

    /** What the button says: "Set the song to its tempo, 96". Empty while Kantus still listens, when
        there is no steady beat, and when it was played at the song's own tempo. The first call for a
        recording starts the listening. */
    juce::String labelFor(te::Edit& edit, const juce::String& recordingId);

    /** Does what the button says. */
    bool apply(te::Edit& edit, const juce::String& recordingId);

    /** Another song. */
    void forget();

private:
    struct Job {
        std::atomic<bool> stop { false }, done { false };
        std::optional<HeardTempo> tempo; ///< read once done
    };

    juce::String listeningTo; ///< the recording and the part of it that plays
    std::shared_ptr<Job> job;
    juce::ThreadPool worker;
};

} // namespace kantus
