#include "engine/LastTake.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/ProjectController.h"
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
constexpr float kSilence = 1.0e-5f;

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
bool LastTake::hasNotes (AudioSession& session)
{
    return ! playedNotes (session, nowSeconds()).empty();
}

bool LastTake::hasNewNotes (AudioSession& session)
{
    const auto roll = session.getLastRoll();

    if (! roll.has_value() || roll->recorded)
        return false;

    const auto notes = notesIn (*roll, playedNotes (session, roll->endedAt));
    return ! notes.empty() && notes.back().start > session.getKeptNotesUntil();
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

    const auto roll = session.getLastRoll();
    const auto all = playedNotes (session, roll.has_value() && roll->playing ? roll->endedAt : nowSeconds());
    auto notes = roll.has_value() ? notesIn (*roll, all) : all;
    const bool inRoll = roll.has_value() && ! notes.empty();

    if (! inRoll)
        notes = all;

    if (notes.empty())
        return { false, "No notes were played in the last minute." };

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

    undo::beginTransaction (edit, "Capture Last Take");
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
    const auto roll = session.getLastRoll();
    juce::AudioBuffer<float> heard;
    double rate = 48000.0;

    if (! session.captureRetrospectiveAudio (heard, rate) || heard.getNumSamples() <= 0)
        return { false, "The input has recorded nothing yet." };

    // The newest sample is from now. What was played along to the music entered late by the time
    // the music took to come out and the playing took to come in.
    const double now = nowSeconds();
    const double late = session.getRoundTripSeconds();
    const auto timeOf = [&] (int sample) { return now - (double) (heard.getNumSamples() - sample) / rate; };
    const auto sampleAt = [&] (double time)
    {
        return juce::jlimit (0, heard.getNumSamples(), heard.getNumSamples() - (int) std::lround ((now - time) * rate));
    };

    // A roll the last minute still reaches. Its tape runs on after Stop, unless it went round.
    const bool inRoll = roll.has_value() && sampleAt (roll->endedAt + late) > 0;
    int first = inRoll ? sampleAt (roll->firstPlaceableTime() + late) : 0;
    int last = inRoll && roll->hasWrapped() ? sampleAt (roll->endedAt + late) : heard.getNumSamples();
    const auto silentAt = [&heard] (int sample)
    {
        for (int channel = 0; channel < heard.getNumChannels(); ++channel)
            if (std::abs (heard.getSample (channel, sample)) > kSilence)
                return false;

        return true;
    };

    while (first < last && silentAt (first))
        ++first;

    while (last > first && silentAt (last - 1))
        --last;

    if (first >= last)
        return { false, "The input was silent." };

    juce::AudioBuffer<float> take;
    double start = 0.0;

    if (inRoll && roll->hasWrapped())
    {
        // The last lap: its newest part up to the playhead, the rest from the lap before.
        const double cycleStart = roll->cycle->getStart().inSeconds();
        const int length = (int) std::lround (roll->cycle->getLength().inSeconds() * rate);
        const int fade = juce::jmin (length, (int) (0.005 * rate));
        const int newest = juce::jlimit (0, length, (int) std::lround ((roll->position - cycleStart) * rate));
        const int end = sampleAt (roll->endedAt + late);
        take.setSize (heard.getNumChannels(), length);
        take.clear();

        for (int channel = 0; channel < take.getNumChannels(); ++channel)
        {
            for (int i = 0; i < length; ++i)
                if (const int from = end - newest + i - (i < newest ? 0 : length); from >= first && from < last)
                    take.setSample (channel, i, heard.getSample (channel, from));

            if (newest > fade && newest < length - fade)
            {
                take.applyGainRamp (channel, newest - fade, fade, 1.0f, 0.0f);
                take.applyGainRamp (channel, newest, fade, 0.0f, 1.0f);
            }
        }

        start = cycleStart;
    }
    else
    {
        start = inRoll ? roll->position + (timeOf (first) - late - roll->endedAt)
                       : edit.getTransport().getPosition().inSeconds();

        if (start < 0.0) // heard before the song began
        {
            first = juce::jmin (last - 1, first + (int) std::lround (-start * rate));
            start = 0.0;
        }

        take.setSize (heard.getNumChannels(), last - first);

        for (int channel = 0; channel < take.getNumChannels(); ++channel)
            take.copyFrom (channel, 0, heard, channel, first, last - first);
    }

    const auto file = edit.engine.getEngineBehaviour().getFileForNewAudioRecording (track, ".wav");

    if (! writeFloatWav (file, take, rate))
        return { false, "Could not write the recording." };

    const auto range = te::TimeRange (te::TimePosition::fromSeconds (start),
                                      te::TimeDuration::fromSeconds (take.getNumSamples() / rate));
    undo::beginTransaction (edit, "Capture Last Take");
    auto clip = track.insertWaveClip ("Captured Take", file, te::ClipPosition { range, {} }, false);

    if (clip == nullptr)
        return { false, "Could not create the audio clip." };

    const double startBeat = edit.tempoSequence.toBeats (range.getStart()).inBeats();
    return { true, {}, clip->itemID, 0, startBeat,
             edit.tempoSequence.toBeats (range.getEnd()).inBeats() - startBeat };
}

} // namespace kantus
