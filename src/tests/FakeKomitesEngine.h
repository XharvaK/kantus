#pragma once

#include "engine/KomitesShm.h"

#include <juce_core/juce_core.h>

#include <memory>

/** In-process stand-in for engine/komites_live/server.py, speaking protocol v1
    (docs/komites-live-protocol.md) through the real mapping, event and pipe, so the live-protocol
    suite tests KomitesEngineClient without Python or a GPU.

    It opens the three names the client created, says loading then ready, and answers each input
    frame with an echo: output audio = that frame's input audio, header fields echoed as the
    protocol says, engineMs = Options::frameDelayMs. */
namespace kantus::tests {

class FakeKomitesEngine final {
public:
    /** What an answer frame carries. */
    enum class Answer {
        echo,   ///< the input frame's audio (the default)
        marker, ///< every sample of both channels = Options::markerValue (proves the answer replaced the input)
    };

    struct Options {
        float frameDelayMs = 1.0f; ///< sleep per frame, to act like compute time
        int crashAfterFrames = -1; ///< >= 0: after this many frames (all voices), stop dead without "quit"
        bool sendReady = true;     ///< false: stay in loading

        // L1 (live-timing, live-capture)
        Answer answer = Answer::echo;
        float markerValue = 0.25f;
        /** Every answer is held until this many further input frames of its voice have arrived
            (answers stay in order). 0 = answer at once. */
        int extraAnswerDelayFrames = 0;
        /** >= 0: the answer to this stream frame (every voice) is never written. */
        std::int64_t skipAnswerOfFrame = -1;
        /** >= 0: the answer to this stream frame is held until lateByFrames further input frames
            have arrived, then written (after later answers: out of order on purpose). */
        std::int64_t lateAnswerOfFrame = -1;
        int lateByFrames = 0;

        bool rendersHang = false; ///< an "imitate" or "write" reports progress and never finishes
    };

    FakeKomitesEngine();
    ~FakeKomitesEngine(); ///< stop()

    /** Opens the mapping, event and pipe and starts its threads. */
    bool start (const juce::String& mappingName, const juce::String& eventName,
                const juce::String& pipeName, const Options& options, juce::String& error);

    /** Stops its threads and closes its handles (as if it exited). */
    void stop();

    int framesProcessed (int voice) const;
    int resetsSeen (int voice) const;
    /** Every "set" it applied, in order, each with "appliedBeforeFrame" (the input frame it was
        applied before) added. */
    juce::Array<juce::var> controlsApplied (int voice) const;
    /** Timed sets whose epoch the voice had already left. */
    int droppedTimedSets (int voice) const;
    bool sawQuit() const;
    /** Every "imitate" and "write" message, in order, and the ids of the cancelled ones. */
    juce::Array<juce::var> rendersSeen() const;
    juce::StringArray cancelledRendersSeen() const;

    /** Test seam: true when it stopped through crashAfterFrames instead of "quit". */
    bool crashedForTesting() const;
    /** Test seam: "set" lines received from the pipe and queued, applied or not. */
    int controlsReceivedForTesting (int voice) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::tests
