#pragma once

#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include "engine/LandingGate.h"

#include <functional>
#include <memory>
#include <optional>

namespace kantus {

class AudioSession;
class EditWorker;
namespace te = tracktion;

/** Audio to generated audio: Magenta plays a recording again as a real instrument. A beatbox
    becomes a drum kit, a hum becomes a saxophone, in the recording's own timing (and pitch), with
    the sound described in words. A MIDI region works the same way: Magenta hears it as its
    instrument plays it, and drums go by their notes.

    start() copies the clip's audio to a temporary file, has the live engine render it
    (KomitesEngineService::startImitation), matches the level to the recording and places the
    result on a new track under it, in one undo step. Starting again from the same object adds
    another take to that track, so versions can be compared. The result lands when the LandingGate
    lets it: never inside a drag or a recording, and never over a Redo. Message thread only. */
class AudioImitation final : private juce::Timer
{
public:
    enum class Source
    {
        beatbox, ///< hits: the result keeps their timing and accents
        melody   ///< a hummed or sung line: the result keeps its notes and timing
    };

    struct Settings
    {
        Source source = Source::beatbox;
        juce::String prompt;
        /** 0 leaves Magenta the most room, 1 holds it closest to the recording. */
        float closeness = 0.5f;
        bool muteRecording = true;
    };

    AudioImitation (AudioSession& session, te::EditItemID clipId);
    te::EditItemID getClipId() const noexcept { return clipId; }
    ~AudioImitation() override; ///< cancel()

    AudioImitation (const AudioImitation&) = delete;
    AudioImitation& operator= (const AudioImitation&) = delete;

    /** Returns false with `error` set when it cannot start. Otherwise onFinished runs once. */
    bool start (const Settings& settings, juce::String& error);
    void cancel();
    bool isRunning() const noexcept;
    /** The result is ready, but adding it would take the user's Redo: land() adds it anyway. */
    bool isHeld() const;
    void land();
    /** The result is ready and waits for its moment: another one can start. */
    bool isReady() const noexcept;
    /** What happens now, for a line below: "Magenta is playing Bass: 42%." where `thing` is "Bass". */
    juce::String describe (const juce::String& thing) const;

    /** For several regions of one part: the takes go to this track too. */
    void useTrack (const juce::String& id) { trackId = id; }
    /** Steps with one title, from undo::makeRunTitle, are one Undo. Empty for a step of its own. */
    void setUndoTitle (const juce::String& title) { undoTitle = title; }
    /** The takes belong to what Auris was asked, see AurisRequests. */
    void setAurisRequest (int id) noexcept { aurisRequest = id; }
    /** When it was asked for, if start() comes later: what is undone in between is the user's to keep. */
    void setAsked (const LandingGate& gate) { asked = gate; }

    /** 0..1 of the render; negative while the engine is still loading or the file is prepared. */
    double getProgress() const noexcept;
    int getTakeCount() const noexcept { return takeCount; }
    /** The takes that are in the song now: fewer than were played once the user undoes one. */
    int countTakesInSong() const;
    /** The track the takes are on, and their take folder; empty before the first one. */
    const juce::String& getTrackId() const noexcept { return trackId; }
    const juce::String& getFolderId() const noexcept { return folderId; }

    /** Runs on the message thread when a take was placed (empty) or with what went wrong. */
    std::function<void (juce::String error)> onFinished;

    /** The codec pull per level for a closeness (the engine's "pull"). */
    static juce::Array<float> pullFor (Source source, float closeness);
    /** What the notes of a MIDI region are, and the words for the instrument they play on. */
    struct Suggestion
    {
        Source source = Source::melody;
        juce::String prompt;
        bool bass = false;
        bool chords = false;
    };
    static Suggestion suggestFor (te::MidiClip& notes);
    /** What a clip looks like: mostly hits or mostly a held pitch. A suggestion only. */
    static Source suggestSource (const juce::AudioBuffer<float>& audio, double sampleRate);
    static juce::String defaultPrompt (Source source);
    /** What a track that plays this is called: the words before the first comma. */
    static juce::String nameFor (const juce::String& prompt);
    /** Brings the audio to this RMS level, its peaks held as holdPeaks does. */
    static void matchLevel (juce::AudioBuffer<float>& audio, float targetRms, double sampleRate);
    /** Where a few peaks pass -1 dBFS, as a generated kit's do, a look-ahead limiter holds just those. */
    static void holdPeaks (juce::AudioBuffer<float>& audio, double sampleRate);

private:
    struct Job;
    struct Input;

    void recordingReady (std::shared_ptr<Job> job);
    void renderReady (std::shared_ptr<Job> job);
    void timerCallback() override; ///< waits with a finished result for the gate
    void place (std::shared_ptr<Job> job);
    void finish (const juce::String& error);

    AudioSession& session;
    te::EditItemID clipId;
    std::shared_ptr<Job> current;
    std::shared_ptr<Input> input; ///< what Magenta heard for the last take, for the next one
    std::unique_ptr<EditWorker> worker; ///< reads the clip, later levels the result; never detached
    juce::String trackId;
    juce::String folderId;
    juce::String undoTitle;
    int aurisRequest = 0;
    std::optional<LandingGate> asked;
    int takeCount = 0;
    juce::uint32 startedAt = 0; ///< when the render was asked for

    JUCE_DECLARE_WEAK_REFERENCEABLE (AudioImitation)
};

} // namespace kantus
