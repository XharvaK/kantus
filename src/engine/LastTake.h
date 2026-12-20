#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <optional>

namespace kantus {

class AudioSession;
namespace te = tracktion;

/** One stretch of playback: when it ran, and which point of the song was heard when. A jump of the
    playhead starts a new one. Seconds are juce::Time::getMillisecondCounterHiRes() seconds, as on
    the notes the session remembers. */
struct PlaybackRoll
{
    double startedAt = 0.0;
    double endedAt = 0.0;       ///< the last look, while it still plays
    double startPosition = 0.0; ///< seconds into the song at startedAt
    double position = 0.0;      ///< seconds into the song at endedAt
    std::optional<te::TimeRange> cycle;
    bool playing = false;
    bool recorded = false; ///< a recording ran, so what was played is already in the song

    /** True once the cycle has gone round at least once. */
    bool hasWrapped() const noexcept;
    /** From here on every moment has a place of its own: the start, or one lap before the end. */
    double firstPlaceableTime() const noexcept;
    /** Where in the song `time` was heard. */
    double positionAt (double time) const noexcept;
};

/** Shift+R for your own playing. The session always remembers the last minute; this puts what was
    played since Play was last pressed on a track, where it was heard. Played without playback, it
    goes to the playhead. Message thread. */
class LastTake
{
public:
    struct Result
    {
        bool ok = false;
        juce::String message;
        te::EditItemID clipId;
        int noteCount = 0;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
    };

    /** True when you played notes since Play was last pressed that no recording and no earlier
        Keep put in the song. */
    static bool hasNewNotes (AudioSession& session);
    /** True when the last minute holds notes at all. */
    static bool hasNotes (AudioSession& session);

    /** The track your notes go to: `preferred` when it takes notes, else the first armed one.
        Never a Komites player's. */
    static te::AudioTrack* trackForNotes (AudioSession& session, te::AudioTrack* preferred = nullptr);
    static te::AudioTrack* trackForAudio (AudioSession& session, te::AudioTrack* preferred = nullptr);

    /** Each adds one clip in one undo step, or joins the batch that is open. */
    static Result keepNotes (AudioSession& session, te::AudioTrack& track);
    static Result keepAudio (AudioSession& session, te::AudioTrack& track);
};

} // namespace kantus
