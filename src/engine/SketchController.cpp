#include "engine/SketchController.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/KomitesController.h"
#include "engine/ProjectController.h"
#include "engine/RehearsalController.h"
#include "engine/SongSketch.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

bool sameCountIn(const RecordController::CountInMode& a, const RecordController::CountInMode& b)
{
    return a.kind == b.kind && a.bars == b.bars && a.beats == b.beats;
}

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& trackId)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID.toString() == trackId)
            return track;

    return nullptr;
}

bool isRecordableAudioTrack(const te::AudioTrack& track)
{
    if (ProjectController::isMidiTrack(track))
        return false;
    if (ProjectController::isAuxBusTrack(track))
        return false;
    if (komites::KomitesController::isPlayerTrack(track))
        return false;
    if (track.isFolderTrack())
        return false;
    return true;
}

te::AudioTrack* pickSketchTrack(te::Edit& edit, ProjectController& project, int preferredTrackIndex)
{
    const auto audioTracks = te::getAudioTracks(edit);
    if (preferredTrackIndex >= 0 && preferredTrackIndex < audioTracks.size())
    {
        auto* preferred = audioTracks.getUnchecked(preferredTrackIndex);
        if (preferred != nullptr && isRecordableAudioTrack(*preferred))
            return preferred;
    }

    for (auto* track : audioTracks)
        if (track != nullptr && isRecordableAudioTrack(*track)
            && track->getName().equalsIgnoreCase("Vocals"))
            return track;

    return project.addAudioTrack("Vocals");
}

} // namespace

SketchController::SketchController(AudioSession& sessionIn)
    : session(sessionIn)
{
    installDefaultHooks();
}

void SketchController::installDefaultHooks()
{
    hooks.startRecording = [this](int preferredTrackIndex) {
        session.toggleRecord(preferredTrackIndex);
        return session.isRecording();
    };
    hooks.isRecording = [this] { return session.isRecording(); };
    hooks.stop = [this] { session.stop(false); };
}

void SketchController::setHooksForTest(Hooks newHooks)
{
    hooks = std::move(newHooks);
}

bool SketchController::isActive() const
{
    return active;
}

SketchController::Status SketchController::getStatus() const
{
    Status status;
    status.recording = active && hooks.isRecording && hooks.isRecording();
    status.trackIndex = trackIndex;
    status.lastCode = lastCode;
    status.lastMessage = lastMessage;
    return status;
}

SketchController::Result SketchController::start(int preferredTrackIndex)
{
    auto refuse = [this](const char* code, const char* message) {
        lastCode = code;
        lastMessage = message;
        return Result { false, juce::String(code), juce::String(message) };
    };

    if (hooks.isRecording && hooks.isRecording())
        return refuse("recording", "Stop recording first.");

    if (auto* rehearsal = session.getRehearsalController();
        rehearsal != nullptr && rehearsal->isActive())
        return refuse("busy", "Finish the rehearsal first.");

    if (active)
        return refuse("busy", "A sketch capture is already running.");

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    undo::beginTransaction(edit, "Hum a Song");
    {
        undo::BatchScope batch;

        if (SongSketch::isBlankForSketch(edit))
        {
            juce::Array<te::Clip*> demoClips;
            for (auto* clipTrack : te::getClipTracks(edit))
            {
                if (clipTrack == nullptr)
                    continue;
                for (auto* clip : clipTrack->getClips())
                    if (clip != nullptr && static_cast<bool>(clip->state.getProperty("kantusStarterDemo", false)))
                        demoClips.add(clip);
            }
            for (auto* clip : demoClips)
                clip->removeFromParent();
            session.setPositionBeats(0.0);
        }

        te::AudioTrack* track = pickSketchTrack(edit, project, preferredTrackIndex);
        if (track == nullptr)
        {
            active = false;
            return refuse("could_not_start", "Recording could not start.");
        }

        trackId = track->itemID.toString();
        trackIndex = te::getAudioTracks(edit).indexOf(track);

        snapshotClick = session.isMetronomeEnabled();
        snapshotCountIn = session.getCountInMode();
        snapshotCycle = session.isCycleEnabled();
        snapshotArmed = project.isTrackArmed(*track);
        snapshotMonitoring = project.isTrackMonitoring(*track);

        if (session.isMetronomeEnabled())
            session.toggleMetronome();
        if (! session.getCountInMode().isOff())
            session.setCountInMode(RecordController::CountInMode::off());
        if (session.isCycleEnabled())
            session.setCycleEnabled(false);

        if (! project.isTrackArmed(*track))
        {
            if (trackIndex >= 0)
                session.setTrackArmed(trackIndex, true);
            else
                project.setTrackArmed(*track, true);
        }

        waveClipIdsBefore.clear();
        for (auto* clip : track->getClips())
            if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip))
                waveClipIdsBefore.push_back(wave->itemID);
    }

    sawRecording = false;
    missedTicks = 0;
    waitingTicks = 0;
    active = true;

    const bool started = hooks.startRecording ? hooks.startRecording(trackIndex) : false;
    if (! started)
    {
        restoreSnapshot();
        active = false;
        sawRecording = false;
        missedTicks = 0;
        waitingTicks = 0;
        return refuse("could_not_start", "Recording could not start.");
    }

    session.startSketchTicking();
    lastCode = "recording";
    lastMessage = "Recording started.";
    return Result { true, {}, "Recording started." };
}

void SketchController::tick()
{
    if (! active)
        return;

    auto& edit = session.getEdit();
    if (findTrackById(edit, trackId) == nullptr)
    {
        active = false;
        sawRecording = false;
        missedTicks = 0;
        waitingTicks = 0;
        return;
    }

    const bool recording = hooks.isRecording && hooks.isRecording();
    if (! sawRecording)
    {
        if (recording)
        {
            sawRecording = true;
            waitingTicks = 0;
            missedTicks = 0;
            return;
        }

        ++waitingTicks;
        if (waitingTicks >= 90)
        {
            restoreSnapshot();
            active = false;
            waitingTicks = 0;
            missedTicks = 0;
            lastCode = "could_not_start";
            lastMessage = "Recording did not start.";
        }
        return;
    }

    if (recording)
    {
        missedTicks = 0;
        return;
    }

    ++missedTicks;
    if (missedTicks >= 3)
        finish();
}

void SketchController::stopTake()
{
    if (! active)
        return;
    if (hooks.stop)
        hooks.stop();
}

void SketchController::cancel()
{
    if (! active)
        return;

    auto& edit = session.getEdit();
    if (findTrackById(edit, trackId) != nullptr)
        restoreSnapshot();

    active = false;
    sawRecording = false;
    missedTicks = 0;
    waitingTicks = 0;
    lastCode = "cancelled";
    lastMessage = "Sketch capture cancelled.";
}

void SketchController::restoreSnapshot()
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    if (session.isMetronomeEnabled() != snapshotClick)
        session.toggleMetronome();
    if (! sameCountIn(session.getCountInMode(), snapshotCountIn))
        session.setCountInMode(snapshotCountIn);
    if (session.isCycleEnabled() != snapshotCycle)
        session.setCycleEnabled(snapshotCycle);

    auto* track = findTrackById(edit, trackId);
    if (track == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(edit);
    const int index = audioTracks.indexOf(track);

    if (project.isTrackArmed(*track) != snapshotArmed)
    {
        if (index >= 0)
            session.setTrackArmed(index, snapshotArmed);
        else
            project.setTrackArmed(*track, snapshotArmed);
    }

    if (project.isTrackMonitoring(*track) != snapshotMonitoring)
    {
        if (index >= 0)
            session.setTrackMonitoring(index, snapshotMonitoring);
        else
            project.setTrackMonitoring(*track, snapshotMonitoring);
    }
}

void SketchController::finish()
{
    auto& edit = session.getEdit();
    auto* track = findTrackById(edit, trackId);
    if (track == nullptr)
    {
        active = false;
        sawRecording = false;
        missedTicks = 0;
        waitingTicks = 0;
        return;
    }

    bool ready = false;
    te::EditItemID readyClipId;

    undo::beginTransaction(edit, "Finish Humming");
    {
        undo::BatchScope batch;
        restoreSnapshot();

        te::WaveAudioClip* chosen = nullptr;
        double bestLength = -1.0;
        for (auto* clip : track->getClips())
        {
            auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
            if (wave == nullptr)
                continue;
            if (std::find(waveClipIdsBefore.begin(), waveClipIdsBefore.end(), wave->itemID)
                != waveClipIdsBefore.end())
                continue;
            const double lengthSeconds = wave->getPosition().getLength().inSeconds();
            if (lengthSeconds > bestLength)
            {
                bestLength = lengthSeconds;
                chosen = wave;
            }
        }

        if (chosen == nullptr)
        {
            lastCode = "no_take";
            lastMessage = "Nothing was recorded.";
        }
        else
        {
            juce::AudioBuffer<float> audio;
            double rate = 0.0;
            juce::String error;
            const bool read = AudioToMidiWorkflow::extractClipAudio(edit, *chosen, audio, rate, error);
            const auto range = read ? SongSketch::findSoundRange(audio, rate) : juce::Range<double>(0.0, 0.0);

            if (range.getLength() <= 1.0e-9)
            {
                lastCode = "silent";
                lastMessage = "The sketch is silent.";
            }
            else if (range.getLength() < 1.0)
            {
                lastCode = "too_short";
                lastMessage = "The sketch is too short to analyse.";
            }
            else
            {
                SongSketch::trimClipToSound(*chosen, range);
                readyClipId = chosen->itemID;
                lastCode = "ready";
                lastMessage = "The sketch is ready.";
                ready = true;
            }
        }
    }

    active = false;
    sawRecording = false;
    missedTicks = 0;
    waitingTicks = 0;

    if (ready && onSketchReady)
        onSketchReady(readyClipId);
}

} // namespace kantus
