#include "engine/LastTake.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace kantus {

namespace {

constexpr double kRememberedSeconds = 60.0;
constexpr double kEarlySeconds = 0.1; ///< a first note a touch before Play still belongs to it
constexpr double kTailSeconds = 1.0;  ///< a last chord rings on after Stop; talking does not count
constexpr double kSameStop = 0.1;     ///< a take that reaches this close to Stop took the whole roll
constexpr float kSilence = 1.0e-5f;
constexpr float kSound = RecordController::soundPeak;
constexpr float kPlaying = 0.03f;     ///< -30 dB: someone clearly plays or sings

double nowSeconds()
{
    return juce::Time::getMillisecondCounterHiRes() / 1000.0;
}

struct PlayedNote
{
    double start = 0.0, end = 0.0;
    int pitch = 60, velocity = 100;
};

/** The remembered notes, oldest first. One still held lasts until `heldUntil`. */
std::vector<PlayedNote> playedNotes (AudioSession& session, double heldUntil)
{
    std::map<int, PlayedNote> held;
    std::vector<PlayedNote> notes;

    for (const auto& event : session.captureRetrospectiveMidi (kRememberedSeconds))
    {
        if (event.noteOn)
        {
            held[event.pitch] = { event.seconds, event.seconds, event.pitch, event.velocity };
            continue;
        }

        if (const auto found = held.find (event.pitch); found != held.end())
        {
            auto note = found->second;
            note.end = std::max (note.start + 0.05, event.seconds);
            notes.push_back (note);
            held.erase (found);
        }
    }

    for (const auto& entry : held)
    {
        auto note = entry.second;
        note.end = std::max (note.start + 0.25, heldUntil);
        notes.push_back (note);
    }

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const PlayedNote& a, const PlayedNote& b) { return a.start < b.start; });
    return notes;
}

/** The notes of the roll, when it has any. */
std::vector<PlayedNote> notesIn (const PlaybackRoll& roll, std::vector<PlayedNote> notes)
{
    const double from = roll.firstPlaceableTime() - (roll.hasWrapped() ? 0.0 : kEarlySeconds);

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [&] (const PlayedNote& note) { return note.start < from || note.start > roll.endedAt; }),
                 notes.end());
    return notes;
}

struct WaitingNotes
{
    std::vector<PlayedNote> notes;
    bool inRoll = false; ///< played with the music, so they belong where they were heard
};

/** What Shift+R keeps next: the last roll's notes, else what you played on your own. Never what
    is in the song already. */
WaitingNotes waitingNotes (AudioSession& session)
{
    const auto roll = session.getLastRoll();
    auto notes = playedNotes (session, roll.has_value() && roll->playing ? roll->endedAt : nowSeconds());
    const double inSongUntil = session.getNotesInSongUntil();

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [&] (const PlayedNote& note) { return note.start <= inSongUntil; }),
                 notes.end());

    if (roll.has_value())
        if (auto rolled = notesIn (*roll, notes); ! rolled.empty())
            return { std::move (rolled), true };

    return { std::move (notes), false };
}

struct WaitingAudio
{
    juce::AudioBuffer<float> heard; ///< the last minute on the track's own input
    double rate = 48000.0;
    double now = 0.0;               ///< when the newest sample was heard
    int first = 0, last = 0;        ///< what to keep of it
    std::int64_t earliest = 0;      ///< in a cycle, the oldest sample that is of this roll and not in the song
    std::int64_t doneUntil = 0;     ///< the input sample a Keep of it reaches
    std::optional<PlaybackRoll> roll;
    bool inRoll = false;
    juce::String problem;           ///< why there is nothing to keep

    double timeOf (int sample) const { return now - (double) (heard.getNumSamples() - sample) / rate; }

    /** Where `time` lies in `heard`, also before its start or after its end. */
    std::int64_t positionOf (double time) const
    {
        return heard.getNumSamples() - std::llround ((now - time) * rate);
    }

    int sampleAt (double time) const
    {
        return (int) juce::jlimit<std::int64_t> (0, heard.getNumSamples(), positionOf (time));
    }

    float peak() const { return last > first ? heard.getMagnitude (first, last - first) : 0.0f; }
};

/** How long after its place in the song an input sample came in, played to what was heard. */
double lateness (const AudioSession& session, const std::optional<PlaybackRoll>& roll)
{
    return session.getRoundTripSeconds() + (roll.has_value() ? roll->effectsDelay : 0.0);
}

/** Leaves only the inputs `track` records from: one for a mono track, else both. */
void keepTracksInput (AudioSession& session, const te::AudioTrack* track, juce::AudioBuffer<float>& heard)
{
    if (track == nullptr)
        return;

    const auto input = session.getProjectController().getTrackInput (*track);

    if (input.isNone() || input.stereo)
        return;

    if (const int channel = session.getRetrospectiveChannel (input.channel); channel >= 0)
    {
        if (channel != 0)
            heard.copyFrom (0, 0, heard, channel, 0, heard.getNumSamples());

        heard.setSize (1, heard.getNumSamples(), true, false, true);
    }
}

WaitingAudio waitingAudio (AudioSession& session, const te::AudioTrack* track)
{
    WaitingAudio out;
    out.roll = session.getLastRoll();
    const auto& roll = out.roll;
    std::int64_t firstHeard = 0;

    if (! session.captureRetrospectiveAudio (out.heard, out.rate, &firstHeard) || out.heard.getNumSamples() <= 0)
    {
        out.problem = "The input has recorded nothing yet.";
        return out;
    }

    out.now = session.getInputTime (firstHeard + out.heard.getNumSamples()).value_or (nowSeconds());
    session.muteSpoken (out.heard, firstHeard);
    keepTracksInput (session, track, out.heard);

    const int size = out.heard.getNumSamples();
    const auto silentAt = [&out] (int sample)
    {
        for (int channel = 0; channel < out.heard.getNumChannels(); ++channel)
            if (std::abs (out.heard.getSample (channel, sample)) > kSilence)
                return false;

        return true;
    };
    const auto trim = [&out, &silentAt] (std::int64_t from, std::int64_t to)
    {
        out.first = (int) juce::jlimit<std::int64_t> (0, out.heard.getNumSamples(), from);
        out.last = (int) juce::jlimit<std::int64_t> (out.first, out.heard.getNumSamples(), to);

        while (out.first < out.last && silentAt (out.first))
            ++out.first;

        while (out.last > out.first && silentAt (out.last - 1))
            --out.last;

        return out.last > out.first;
    };

    // The newest sample is from now. What was played along to the music entered late by the time
    // the music took to come out and the playing took to come in.
    const double late = lateness (session, roll);
    const auto inSongUntil = session.getAudioInSongUntil() - firstHeard;
    const bool reached = roll.has_value() && out.sampleAt (roll->endedAt + late) > 0;
    // An open mic never falls silent, so what follows a kept part counts only when something sounds.
    const auto worthKeeping = [&] (std::int64_t from) { return from > inSongUntil || inSongUntil <= 0 || out.peak() >= kSound; };

    if (reached)
    {
        // After Stop its last chord may ring on. While it plays, or once it went round, it ends now.
        const auto end = out.positionOf (roll->endedAt + late + (roll->playing || roll->hasWrapped() ? 0.0 : kTailSeconds));
        const auto start = std::max (inSongUntil, out.positionOf (roll->firstPlaceableTime() + late));
        // A recording that ran to Stop took the roll. What rings on after it is no take of its own.
        const bool taken = inSongUntil >= out.positionOf (roll->endedAt - kSameStop);

        if (! taken && trim (start, end) && worthKeeping (start))
        {
            out.inRoll = true;
            out.earliest = std::max<std::int64_t> ({ 0, inSongUntil, out.positionOf (roll->startedAt + late) });
            out.doneUntil = firstHeard + (roll->playing ? (std::int64_t) out.last : end);
            return out;
        }

        // Nothing new with the music, so what you played after it.
        if (trim (std::max (inSongUntil, end), size) && out.peak() >= kSound)
        {
            out.doneUntil = firstHeard + out.last;
            return out;
        }
    }
    else if (trim (inSongUntil, size) && worthKeeping (inSongUntil))
    {
        out.doneUntil = firstHeard + out.last;
        return out;
    }

    out.first = out.last = 0;
    out.problem = inSongUntil > 0 ? LastTake::alreadyInSong : "The input was silent.";
    return out;
}

bool isOwnTrack (const te::AudioTrack* track)
{
    return track != nullptr && ! ProjectController::isAuxBusTrack (*track)
           && ! komites::KomitesController::isPlayerTrack (*track);
}

te::AudioTrack* chooseTrack (AudioSession& session, te::AudioTrack* preferred, bool forNotes)
{
    const auto takes = [forNotes] (te::AudioTrack* track)
    {
        return isOwnTrack (track) && ProjectController::isMidiTrack (*track) == forNotes;
    };

    if (takes (preferred))
        return preferred;

    for (auto* track : te::getAudioTracks (session.getEdit()))
        if (takes (track) && session.getProjectController().isTrackArmed (*track))
            return track;

    return nullptr;
}

} // namespace

//==============================================================================
bool PlaybackRoll::hasWrapped() const noexcept
{
    return cycle.has_value() && startPosition < cycle->getEnd().inSeconds()
           && startPosition + (endedAt - startedAt) >= cycle->getEnd().inSeconds();
}

double PlaybackRoll::firstPlaceableTime() const noexcept
{
    return hasWrapped() ? std::max (startedAt, endedAt - cycle->getLength().inSeconds()) : startedAt;
}

double PlaybackRoll::positionAt (double time) const noexcept
{
    const double at = position + (time - endedAt);

    if (! cycle.has_value())
        return at;

    if (hasWrapped() && at < cycle->getStart().inSeconds())
        return at + cycle->getLength().inSeconds();

    if (position < cycle->getEnd().inSeconds() && at >= cycle->getEnd().inSeconds())
        return at - cycle->getLength().inSeconds();

    return at;
}

//==============================================================================
bool LastTake::hasNewNotes (AudioSession& session)
{
    return waitingNotes (session).inRoll;
}

bool LastTake::canKeepNotes (AudioSession& session)
{
    return ! waitingNotes (session).notes.empty();
}

bool LastTake::hasNewAudio (AudioSession& session, const te::AudioTrack* track)
{
    const auto audio = waitingAudio (session, track);
    return audio.inRoll && audio.peak() >= kPlaying;
}

te::AudioTrack* LastTake::trackForNotes (AudioSession& session, te::AudioTrack* preferred)
{
    return chooseTrack (session, preferred, true);
}

te::AudioTrack* LastTake::trackForAudio (AudioSession& session, te::AudioTrack* preferred)
{
    return chooseTrack (session, preferred, false);
}

LastTake::Result LastTake::keepNotes (AudioSession& session, te::AudioTrack& track)
{
    auto& edit = session.getEdit();
    auto& tempo = edit.tempoSequence;
    const auto beatAt = [&tempo] (double seconds)
    {
        return tempo.toBeats (te::TimePosition::fromSeconds (seconds)).inBeats();
    };

    const auto [notes, inRoll] = waitingNotes (session);
    const auto roll = session.getLastRoll();

    if (notes.empty())
        return { false, playedNotes (session, nowSeconds()).empty() ? "No notes were played in the last minute."
                                                                    : alreadyInSong };

    // Played with the music it belongs where it was heard; played on its own, at the playhead.
    const double shift = edit.getTransport().getPosition().inSeconds() - notes.front().start;
    const double cycleEnd = inRoll && roll->cycle.has_value() ? roll->cycle->getEnd().inSeconds() : 0.0;
    std::vector<MidiBatchNote> placed;
    double startBeat = std::numeric_limits<double>::max(), endBeat = 0.0;

    for (const auto& note : notes)
    {
        const double at = std::max (0.0, inRoll ? roll->positionAt (note.start) : note.start + shift);
        double until = at + (std::max (note.end, note.start + 0.05) - note.start);

        if (at < cycleEnd && roll->hasWrapped())
            until = std::min (until, cycleEnd);

        MidiBatchNote out;
        out.pitch = juce::jlimit (0, 127, note.pitch);
        out.velocity = juce::jlimit (1, 127, note.velocity);
        out.colour = 1;
        out.startBeat = beatAt (at);
        out.lengthBeats = std::max (0.05, beatAt (until) - out.startBeat);
        startBeat = std::min (startBeat, out.startBeat);
        endBeat = std::max (endBeat, out.startBeat + out.lengthBeats);
        placed.push_back (out);
    }

    // The clip starts and ends on a beat, so it lines up with the grid.
    startBeat = std::max (0.0, std::floor (startBeat + 1.0e-6));
    endBeat = std::max (startBeat + 1.0, std::ceil (endBeat - 1.0e-6));

    for (auto& note : placed)
        note.startBeat -= startBeat;

    undo::beginTransaction (edit, "Keep What I Played");
    auto clip = track.insertMIDIClip ("Captured Take",
                                      { tempo.toTime (te::BeatPosition::fromBeats (startBeat)),
                                        tempo.toTime (te::BeatPosition::fromBeats (endBeat)) },
                                      nullptr);

    if (clip == nullptr)
        return { false, "Could not create the MIDI clip." };

    MidiBatchWriteOptions options;
    options.replaceNotes = true;
    options.replaceControllers = false;
    options.keepSysex = true;
    writeMidiBatchToClip (*clip, placed, {}, options, &edit.getUndoManager());
    session.setKeptNotes (clip->itemID, notes.back().start);

    return { true, {}, clip->itemID, (int) placed.size(), startBeat, endBeat - startBeat };
}

LastTake::Result LastTake::keepAudio (AudioSession& session, te::AudioTrack& track)
{
    auto& edit = session.getEdit();
    const auto audio = waitingAudio (session, &track);
    const auto& roll = audio.roll;
    const auto& heard = audio.heard;
    const double rate = audio.rate;
    const double late = lateness (session, roll);
    const bool inRoll = audio.inRoll;
    int first = audio.first;
    const int last = audio.last;

    if (first >= last)
        return { false, audio.problem };

    juce::AudioBuffer<float> take;
    double start = 0.0;

    if (inRoll && roll->hasWrapped())
    {
        // The last lap: its newest part up to the playhead, the rest from the lap before. While it
        // plays, what was played to the last moments has not come in yet: the lap before has them.
        const double cycleStart = roll->cycle->getStart().inSeconds();
        const int length = (int) std::lround (roll->cycle->getLength().inSeconds() * rate);
        const int fade = juce::jmin (length, (int) (0.005 * rate));
        const int newest = juce::jlimit (0, length, (int) std::lround ((roll->position - cycleStart) * rate));
        const auto end = audio.positionOf (roll->endedAt + late);
        const auto arrived = std::min<std::int64_t> (end, heard.getNumSamples());
        const auto lapStart = end - newest;
        const int seam = (int) (((arrived - lapStart) % length + length) % length);
        take.setSize (heard.getNumChannels(), length);
        take.clear();

        for (int channel = 0; channel < take.getNumChannels(); ++channel)
        {
            for (int i = 0; i < length; ++i)
            {
                auto from = lapStart + i;

                while (from >= arrived)
                    from -= length;

                if (from >= audio.earliest)
                    take.setSample (channel, i, heard.getSample (channel, (int) from));
            }

            if (seam > fade && seam < length - fade)
            {
                take.applyGainRamp (channel, seam - fade, fade, 1.0f, 0.0f);
                take.applyGainRamp (channel, seam, fade, 0.0f, 1.0f);
            }
        }

        start = cycleStart;
    }
    else
    {
        start = inRoll ? roll->position + (audio.timeOf (first) - late - roll->endedAt)
                       : edit.getTransport().getPosition().inSeconds();

        if (start < 0.0) // heard before the song began
        {
            first = juce::jmin (last - 1, first + (int) std::lround (-start * rate));
            start = 0.0;
        }

        take.setSize (heard.getNumChannels(), last - first);

        for (int channel = 0; channel < take.getNumChannels(); ++channel)
            take.copyFrom (channel, 0, heard, channel, first, last - first);

        // Cut out of running sound, it would click.
        const int fade = juce::jmin (take.getNumSamples() / 2, (int) (0.005 * rate));

        if (first > 0)
            take.applyGainRamp (0, fade, 0.0f, 1.0f);

        if (last < heard.getNumSamples())
            take.applyGainRamp (take.getNumSamples() - fade, fade, 1.0f, 0.0f);
    }

    const auto file = edit.engine.getEngineBehaviour().getFileForNewAudioRecording (track, ".wav");

    if (! writeFloatWav (file, take, rate))
        return { false, "Could not write the recording." };

    const auto range = te::TimeRange (te::TimePosition::fromSeconds (start),
                                      te::TimeDuration::fromSeconds (take.getNumSamples() / rate));
    undo::beginTransaction (edit, "Keep What I Played");
    auto clip = track.insertWaveClip ("Captured Take", file, te::ClipPosition { range, {} }, false);

    if (clip == nullptr)
        return { false, "Could not create the audio clip." };

    session.setKeptAudio (clip->itemID, audio.doneUntil);
    const double startBeat = edit.tempoSequence.toBeats (range.getStart()).inBeats();
    return { true, {}, clip->itemID, 0, startBeat,
             edit.tempoSequence.toBeats (range.getEnd()).inBeats() - startBeat };
}

} // namespace kantus
