#pragma once

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/LandingGate.h"

#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace kantus {
class EditWorker;
}

namespace kantus::komites {

/** Write This Part: a Komites player writes its part for a section (or the cycle, or the whole
    song) in the background, without a real-time pass, and the part lands as a take on its track.

    The player hears what it would hear live: the tracks it listens to, the chords when it follows
    them, and the section's own style, energy and Tacet. A player that listens to everything else
    also hears the parts the other players already have there, which live it does not: that is how
    the bass follows the drums when a whole band is written at once. It also hears the few seconds
    before the part, so the part opens in the groove, and a quiet click where nothing rhythmic
    plays, so a part over plain chords, or over nothing at all, still keeps the project's tempo.

    Writing again adds another take in the same folder, and the newest one plays. Several parts
    can be asked for at once; they are written in order, and a part that should hear an earlier
    one waits for it to land. Each is one undo step, "Write Part". A part asked for alone is
    played as its player played then; a band (writeBand) keeps up with changes to its players
    until it is done, so what is set up right after the band is made still counts.

    Meanwhile the project stays the user's: a part follows its section when that moves, starts
    over when the tempo or the sections under it change, and lands only when the LandingGate lets
    it (never inside a drag, and never over a Redo the user still has).

    How a part is made
      1. The tracks are mixed offline (EditWorker). That needs the playback engine for a moment, so
         playback pauses and carries on; a recording and a jam are never interrupted, the part
         waits for them.
      2. The engine renders (KomitesEngineService::startWriting), about twice as fast as real time.
      3. The lead-in is cut off, the section levels and the player's Timing are applied as they
         are live, and the take is placed.

    Message thread only. */
class PartWriter final : public AudioSession::BackgroundWork,
                         private juce::Timer {
public:
    struct Place {
        juce::String name; ///< "Chorus", "Cycle", "Whole Song"
        double startBeat = 0.0;
        double endBeat = 0.0;
        int markerId = 0;  ///< the section, else 0

        /** The same section, wherever it is now, or the same range. */
        bool operator== (const Place& other) const
        {
            return markerId == other.markerId
                   && (markerId != 0 || (name == other.name && juce::exactlyEqual (startBeat, other.startBeat)
                                         && juce::exactlyEqual (endBeat, other.endBeat)));
        }
    };

    /** A part on its way. */
    struct Status {
        juce::String trackId;
        Place place;
        double progress = 0.0; ///< 0..1 of the render
        bool rendering = false;
        bool waiting = false;  ///< for a recording or a jam to end, or for another part
        bool held = false;     ///< ready, but adding it would take the user's Redo: see land()
    };

    struct Finished {
        juce::String trackId, playerName, error; ///< an empty error: the take is there
        Place place;
        juce::String folderId;
        int takeIndex = -1;
        /** Parts asked for together with this one that are still on their way. */
        int stillToCome = 0;
        /** With the last of them: everyone who wrote a part, this one included. */
        juce::StringArray everyoneWho;
    };

    /** Players that were asked to write together. */
    struct Band {
        Place place;                       ///< the first of them, when each has its own
        bool onePlace = true;
        juce::StringArray trackIds, names; ///< who writes, in that order
        juce::String error;                ///< why someone can't, in plain words
    };

    explicit PartWriter (AudioSession& session);
    ~PartWriter() override;

    /** The project's sections in order, then the cycle range when there is one, then the song. */
    static std::vector<Place> placesFor (te::Edit& edit);
    /** Where a part goes when nobody says: the cycle while it is on, else the section under the
        playhead, else the whole song. Empty when the song has no length yet. */
    static std::optional<Place> currentPlace (te::Edit& edit);

    /** Queues a part. False, with `error` in plain words, when it cannot be written.
        With a style, this one take is played in it and the player keeps its own; several such
        takes can be asked for at once, to compare. */
    bool write (te::AudioTrack& player, const Place& place, juce::String& error,
                const juce::String& style = {});
    /** Every player writes its part for one place: whoever keeps the time first, then the bass, then
        the rest, so each hears the ones before it. Without a place: placeForBand. */
    Band writeBand (const juce::StringArray& trackIds, std::optional<Place> place = std::nullopt);
    /** The same, each player in places of its own. */
    Band writeTogether (const std::vector<std::pair<juce::String, Place>>& parts);
    /** The section or the whole song when that is what lies between these beats, so the part follows
        it; else just the bars. */
    static Place placeBetween (te::Edit& edit, double startBeat, double endBeat);
    /** Where a new band writes: the cycle while it is on, else the whole song. A song with nothing
        in it yet gets the bars that have chords, else eight, and they become the cycle, so they
        play round and round. */
    static Place placeForBand (te::Edit& edit);
    /** False when Magenta is not set up, or not to be started (tests): a band then waits. */
    bool canWrite() const;
    /** Stops one part, or every part of the player when markerId is empty. */
    void cancel (const juce::String& trackId, std::optional<Place> place = std::nullopt);
    void cancelAll();

    /** Adds a held part now; Redo goes. */
    void land (const juce::String& trackId, const Place& place);

    /** "Writing", "Writing 42 %", "Waiting" or, when held, "Add Part", for a button; with the place,
        "Writing Chorus 42 %". */
    static juce::String describe (const Status& status, bool withPlace = false);
    std::optional<Status> getStatus (const juce::String& trackId) const; ///< the player's first part
    std::optional<Status> getStatus (const juce::String& trackId, const Place& place) const;
    int getNumParts() const noexcept { return (int) jobs.size(); }
    std::vector<Status> getAllParts() const; ///< in the order they are written
    /** The parts Auris asked for in this request that are still on their way: "Bass, Chorus". */
    juce::StringArray partsFor (int aurisRequest) const;

    /** The place inside a sentence: "the Chorus", "Verse 1", "the cycle" or "the whole song". */
    static juce::String phraseFor (const Place& place);
    /** True while mixing has stopped the playback that will carry on afterwards. */
    bool hasPausedPlayback() const noexcept { return resumeAt.has_value(); }
    /** The user pressed Play or Stop meanwhile: nothing carries on by itself. True when something
        would have. */
    bool forgetPlayback() noexcept;

    /** Why the player's last part failed, in plain words; empty when it went well. */
    juce::String getLastError (const juce::String& trackId) const;

    /** live.write {trackId, section? | startBeat?, endBeat?, style?, cancel?} -> {ok, place, startBeat,
        endBeat}. Without a place: currentPlace. The take arrives later; live.status follows it.
        {changed: true, trackId?} writes just the bars that no longer fit (PartFit), of one player
        or of all of them -> {ok, writing, silenced}. */
    static juce::var applyCommand (AudioSession& session, const juce::var& args);

    /** Runs for each part that was placed or failed; not for a cancelled one. */
    std::function<void (const Finished&)> onFinished;
    /** Runs when a band starts to write, however it was asked. */
    std::function<void (const Band&)> onBandStarted;
    /** Runs once for a part that is ready but held (see Status::held). */
    std::function<void (const Finished&)> onHeld;

    void cancelAndWaitForEditWork() override;

    /** Moves the parts along now (the timer runs it). */
    void pump();

private:
    struct Job;
    using JobPtr = std::shared_ptr<Job>;

    void timerCallback() override { pump(); }
    bool isCurrent (const JobPtr& job) const;
    bool editIsBusy() const;
    te::AudioTrack* playerOf (const Job& job) const;
    bool prepare (Job& job, const te::AudioTrack& player, juce::String& error) const;
    void dropPartsWithoutPlayer();
    void followProject();
    void tell (const JobPtr& job, Finished done);
    void tearDown (const JobPtr& job);
    juce::Array<te::AudioTrack*> tracksHeard (const Job& job, const te::AudioTrack& player) const;
    bool mustWaitForAnotherPart (const Job& job) const;
    void listen (const JobPtr& job);
    void render (const JobPtr& job);
    void resumePlayback();
    void finishAudio (const JobPtr& job);
    void place (const JobPtr& job);
    void finish (const JobPtr& job);
    Status statusOf (const Job& job) const;

    AudioSession& session;
    std::vector<JobPtr> jobs;
    std::map<juce::String, juce::String> lastErrors; ///< by track id
    std::map<int, juce::StringArray> bandsWho;       ///< by band: who has written so far
    int lastBand = 0;
    std::unique_ptr<EditWorker> worker; ///< mixes one part or finishes one; never detached
    JobPtr working;
    std::optional<te::TimePosition> resumeAt; ///< playback the mixing interrupted
    std::optional<te::TimePosition> restsAt;  ///< where it came to a stop

    JUCE_DECLARE_WEAK_REFERENCEABLE (PartWriter)
};

} // namespace kantus::komites
