#pragma once

#include "engine/AudioImitation.h"
#include "engine/AudioSession.h"

#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace kantus {

/** Magenta plays parts of the song again as other instruments, in the background: what Auris asks
    for with live.playAs. One region after the other, and each lands on a new track under its own.
    A request of Auris's is one Undo with everything else it did. Message thread only. */
class PlayAsQueue final : public AudioSession::BackgroundWork, private juce::Timer {
public:
    enum class State {
        waiting, ///< for another part, a recording, a jam or the song to stop
        playing,
        held     ///< ready, but adding it would take the user's Redo: see land()
    };

    struct Part {
        juce::String trackId, name; ///< whose regions Magenta plays
        juce::String as;            ///< "Violin": what the new track is called
        double startBeat = 0.0;
        double endBeat = 0.0;
        double progress = 0.0; ///< 0..1 of all its regions
        State state = State::waiting;
        bool waitsForStop = false; ///< it is next, and the song has to stop first
    };

    struct Finished {
        juce::String trackId, name, as;
        juce::String newTrackId, folderId;
        juce::String error; ///< in plain words; empty: the part is on the new track
    };

    explicit PlayAsQueue(AudioSession& session);
    ~PlayAsQueue() override;

    /** The regions of a track that sound, notes and recordings. When none does, the muted ones: they
        fell silent when Magenta played them before. */
    static juce::Array<te::Clip*> regionsOf(te::AudioTrack& track);

    /** False, with `error` in plain words, when these can't be played. */
    bool add(te::AudioTrack& track, const juce::Array<te::Clip*>& regions, const juce::String& as, float closeness, bool keepOriginal,
             juce::String& error);
    void cancel(const juce::String& trackId);
    /** Adds what is held now; Redo goes. */
    void land(const juce::String& trackId);

    std::vector<Part> getParts() const;
    /** "Playing 42 %", "Getting ready", "Waiting", "Starts when you stop" or "Ready", for the lane. */
    static juce::String describe(const Part& part);
    /** What Auris asked for in this request and Magenta still plays: "Piano as Violin". */
    juce::StringArray partsFor(int aurisRequest) const;

    /** live.playAs {trackId | clipId, as, closeness?, keepOriginal?} -> {ok, name, as, regions, seconds}
        or {trackId, cancel: true}. The part arrives later; live.status follows it. */
    static juce::var applyCommand(AudioSession& session, const juce::var& args);
    /** For live.status: every part on its way, and those that failed since the last request. */
    juce::var getStatus() const;

    std::function<void(const Finished&)> onFinished;
    std::function<void(const Part&)> onHeld;

    void cancelAndWaitForEditWork() override;

private:
    struct Job;

    void timerCallback() override;
    bool mustWait(const Job& job) const;
    void landed(const juce::String& error);
    Part partOf(const Job& job) const;

    AudioSession& session;
    std::vector<std::shared_ptr<Job>> jobs; ///< the first one is being played
    /** What was played last, newest last. A muted MIDI region can't be heard again, but they still know it. */
    std::vector<std::unique_ptr<AudioImitation>> heard;
    std::map<juce::String, Finished> failed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlayAsQueue)
};

} // namespace kantus
