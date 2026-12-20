#include "tests/LastTakeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/LastTake.h"
#include "engine/ProjectController.h"
#include "engine/WavFiles.h"

#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

double now()
{
    return juce::Time::getMillisecondCounterHiRes() / 1000.0;
}

te::TimeRange seconds (double from, double to)
{
    return { te::TimePosition::fromSeconds (from), te::TimePosition::fromSeconds (to) };
}

/** An empty song at 120 bpm: a beat is half a second. */
struct Fixture
{
    Fixture() : session (false), project (session.getProjectController())
    {
        project.resetToEmptyProject (session.getPluginHostManager());
        session.getEdit().tempoSequence.getTempo (0)->setBpm (120.0);
        audio = project.addAudioTrack ("Guitar");
        keys = project.addMidiTrack ("Keys");
        session.clearRetrospectiveCapture();
    }

    void play (int pitch, double secondsAgo, double length = 0.25)
    {
        session.pushRetrospectiveMidiForTest (pitch, 100, true, secondsAgo);
        session.pushRetrospectiveMidiForTest (pitch, 0, false, secondsAgo - length);
    }

    /** Playback that ended `endedAgo` seconds ago at `position`, `length` seconds after `start`. */
    void roll (double endedAgo, double length, double start, double position,
               std::optional<te::TimeRange> cycle = {}, bool recorded = false)
    {
        PlaybackRoll r;
        r.endedAt = now() - endedAgo;
        r.startedAt = r.endedAt - length;
        r.startPosition = start;
        r.position = position;
        r.cycle = cycle;
        r.recorded = recorded;
        session.setRollForTest (r);
    }

    /** Song seconds of every note on the keys track's newest clip, in order. */
    std::vector<double> noteTimes()
    {
        std::vector<double> times;
        auto& edit = session.getEdit();

        if (auto* clip = keys->getClips().isEmpty() ? nullptr : dynamic_cast<te::MidiClip*> (keys->getClips().getLast()))
            for (auto* note : clip->getSequence().getNotes())
                times.push_back (edit.tempoSequence.toTime (te::BeatPosition::fromBeats (
                                     edit.tempoSequence.toBeats (clip->getPosition().getStart()).inBeats()
                                     + note->getStartBeat().inBeats())).inSeconds());

        return times;
    }

    juce::String capture (te::AudioTrack* track = nullptr)
    {
        auto args = juce::var (new juce::DynamicObject());

        if (track != nullptr)
            args.getDynamicObject()->setProperty ("trackId", track->itemID.toString());

        const auto result = CommandService (session).execute ("record.captureLastTake", args);
        return result.status == "rejected" ? juce::String ("rejected") : result.readback["kind"].toString();
    }

    AudioSession session;
    ProjectController& project;
    te::AudioTrack* audio = nullptr;
    te::AudioTrack* keys = nullptr;
};

bool near (const std::vector<double>& got, const std::vector<double>& wanted, double tolerance = 0.02)
{
    if (got.size() != wanted.size())
        return false;

    for (std::size_t i = 0; i < got.size(); ++i)
        if (std::abs (got[i] - wanted[i]) > tolerance)
            return false;

    return true;
}

juce::String text (const std::vector<double>& times)
{
    juce::StringArray parts;

    for (const auto time : times)
        parts.add (juce::String (time, 2));

    return " (" + parts.joinIntoString (", ") + " s)";
}

} // namespace

void runLastTakeSelfTests (const std::function<void (const juce::String&, bool)>& check)
{
    {
        Fixture f;
        f.project.setTrackArmed (*f.keys, true);
        f.play (60, 8.0);
        f.play (64, 7.0);
        f.roll (3.0, 7.0, 8.0, 15.0); // from 10 s ago at 8 s in the song, to 3 s ago at 15 s
        const auto kind = f.capture();
        const auto times = f.noteTimes();
        check ("last-take notes: pressed three seconds after Stop, they land where they were heard" + text (times),
               kind == "midi" && near (times, { 10.0, 11.0 }));
    }

    {
        Fixture f;
        f.project.setTrackArmed (*f.keys, true);
        f.play (60, 20.0); // before Play
        f.play (62, 8.0);
        f.play (64, 1.0); // after Stop
        f.roll (3.0, 7.0, 8.0, 15.0);
        f.capture();
        check ("last-take notes: only what was played since Play" + text (f.noteTimes()), near (f.noteTimes(), { 10.0 }));
    }

    {
        Fixture f;
        f.project.setTrackArmed (*f.keys, true);
        f.play (60, 8.0); // two laps ago
        f.play (62, 4.5); // the end of the lap before
        f.play (64, 2.0); // this lap
        f.roll (1.0, 10.0, 4.0, 6.0, seconds (4.0, 8.0));
        f.capture();
        check ("last-take notes: in a cycle, the last lap's worth, inside the cycle" + text (f.noteTimes()),
               near (f.noteTimes(), { 5.0, 6.5 }));
    }

    {
        Fixture f;
        f.project.setTrackArmed (*f.keys, true);
        f.play (60, 5.0);
        f.play (62, 4.0);
        f.play (64, 2.0);
        f.capture();
        check ("last-take notes: played without playback, they start at the playhead and keep their spacing"
                   + text (f.noteTimes()),
               near (f.noteTimes(), { 0.0, 1.0, 3.0 }));
    }

    {
        Fixture f;
        auto* player = f.session.getKomitesController() != nullptr
                           ? f.session.getKomitesController()->createPlayer ("bass_slap", "Bass") : nullptr;

        if (player != nullptr)
            f.project.setTrackArmed (*player, true);

        f.project.setTrackArmed (*f.audio, true);
        f.play (60, 2.0);
        const bool nothingForKeys = LastTake::trackForNotes (f.session) == nullptr
                                    && LastTake::trackForAudio (f.session, player) == f.audio;
        f.project.setTrackArmed (*f.keys, true);
        check ("last-take track: notes go to the MIDI track, audio to the audio track, nothing to a player",
               player != nullptr && nothingForKeys && LastTake::trackForNotes (f.session, f.audio) == f.keys
                   && f.capture() == "midi" && f.keys->getClips().size() == 1 && f.audio->getClips().isEmpty());
    }

    {
        Fixture f;
        f.play (60, 4.0);
        const bool withoutPlay = LastTake::hasNewNotes (f.session);
        f.roll (3.0, 7.0, 8.0, 15.0);
        const bool fresh = LastTake::hasNewNotes (f.session);
        LastTake::keepNotes (f.session, *f.keys);
        const bool kept = LastTake::hasNewNotes (f.session);
        f.session.getEdit().getUndoManager().undo();
        const bool again = LastTake::hasNewNotes (f.session);
        f.roll (3.0, 7.0, 8.0, 15.0, {}, true);
        check ("last-take new: kept once, offered again after Undo, and never what a recording took",
               ! withoutPlay && fresh && ! kept && again && ! LastTake::hasNewNotes (f.session));
    }

    {
        Fixture f;
        f.session.pushRetrospectiveAudioForTest (96000, 0.2f);
        f.session.pushRetrospectiveAudioForTest (48000, 0.0f);
        f.roll (1.0, 6.0, 4.0, 10.0); // the sound is from 3 s ago to 1 s ago
        const auto kind = f.capture (f.audio);
        auto* clip = f.audio->getClips().isEmpty() ? nullptr : f.audio->getClips().getLast();
        const double start = clip != nullptr ? clip->getPosition().getStart().inSeconds() : -1.0;
        check ("last-take audio: pressed after Stop, it lands where it was heard (" + juce::String (start, 2) + " s)",
               kind == "audio" && std::abs (start - 8.0) < 0.02
                   && std::abs (clip->getPosition().getLength().inSeconds() - 2.0) < 0.02);
    }

    {
        Fixture f;
        f.session.pushRetrospectiveAudioForTest (96000, 0.4f); // two laps ago
        f.session.pushRetrospectiveAudioForTest (96000, 0.1f); // the second half of the lap before
        f.session.pushRetrospectiveAudioForTest (96000, 0.3f); // the first half of this lap
        f.roll (0.0, 6.0, 4.0, 6.0, seconds (4.0, 8.0));
        f.capture (f.audio);
        auto* clip = f.audio->getClips().isEmpty() ? nullptr
                                                   : dynamic_cast<te::WaveAudioClip*> (f.audio->getClips().getLast());
        juce::AudioBuffer<float> audio;
        double rate = 0.0;
        const bool read = clip != nullptr && readWav (clip->getOriginalFile(), audio, rate)
                          && audio.getNumSamples() == 192000;
        check ("last-take audio: in a cycle, one lap: this one up to the playhead, then the one before",
               read && std::abs (clip->getPosition().getStart().inSeconds() - 4.0) < 1.0e-6
                   && std::abs (audio.getSample (0, 48000) - 0.3f) < 1.0e-4f
                   && std::abs (audio.getSample (0, 144000) - 0.1f) < 1.0e-4f);

        if (clip != nullptr)
            clip->getOriginalFile().deleteFile();
    }

    {
        Fixture f;
        auto& transport = f.session.getEdit().getTransport();
        const bool none = ! f.session.getLastRoll().has_value();
        transport.setPosition (te::TimePosition::fromSeconds (2.0));
        transport.play (false);
        const auto first = f.session.getLastRoll();
        transport.setPosition (te::TimePosition::fromSeconds (20.0));
        const auto jumped = f.session.getLastRoll();
        transport.stop (false, false);
        const auto stopped = f.session.getLastRoll();
        check ("last-take roll: Play starts one, a jump starts another, Stop leaves the last",
               none && first.has_value() && first->playing && std::abs (first->startPosition - 2.0) < 0.1
                   && jumped.has_value() && std::abs (jumped->startPosition - 20.0) < 0.1
                   && stopped.has_value() && ! stopped->playing && stopped->startedAt >= jumped->startedAt - 1.0e-9);
        transport.freePlaybackContext();
    }
}

} // namespace kantus::tests
