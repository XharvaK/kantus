#include "engine/AudioImitation.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/AurisRequests.h"
#include "engine/EditWorker.h"
#include "engine/GeneralMidi.h"
#include "engine/KomitesEngineService.h"
#include "engine/LandingGate.h"
#include "engine/ProjectController.h"
#include "engine/SongChanges.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <utility>
#include <vector>

namespace kantus {

namespace {

constexpr float kPeakCeiling = 0.891f; // -1 dBFS

juce::File temporaryWav (const char* kind)
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("kantus-imitate-" + juce::Uuid().toString() + "-" + kind + ".wav");
}

using Hits = std::vector<komites::KomitesEngineService::Imitation::Hit>;

/** The notes of a region as hits, in seconds from its start. */
Hits hitsOf (te::MidiClip& notes)
{
    Hits hits;
    const auto& tempo = notes.edit.tempoSequence;
    const auto start = notes.getStartBeat(), end = notes.getEndBeat();
    const auto offset = notes.isLooping() ? te::BeatDuration() : notes.getOffsetInBeats();

    for (const auto* note : notes.getSequenceLooped().getNotes())
    {
        const auto at = start + (note->getStartBeat() - te::BeatPosition()) - offset;

        if (! note->isMute() && at >= start - te::BeatDuration::fromBeats (0.001) && at < end)
            hits.push_back ({ juce::jmax (0.0, (tempo.toTime (at) - tempo.toTime (start)).inSeconds()),
                              note->getNoteNumber(), note->getVelocity() });
    }

    std::stable_sort (hits.begin(), hits.end(), [] (const auto& a, const auto& b) { return a.seconds < b.seconds; });
    return hits;
}

/** Changes with everything that changes how a region sounds, and not when it is muted. */
juce::int64 soundStamp (te::Clip& clip)
{
    auto state = clip.state.createCopy();
    state.removeProperty (te::IDs::mute, nullptr);
    const auto range = clip.getEditTimeRange();
    auto words = state.toXmlString() + juce::String (range.getLength().inSeconds(), 6);

    if (auto* track = dynamic_cast<te::AudioTrack*> (clip.getTrack()); track != nullptr && dynamic_cast<te::MidiClip*> (&clip) != nullptr)
        for (auto* plugin : track->pluginList)
            words << plugin->state.toXmlString();

    return words.hashCode64();
}

} // namespace

/** What Magenta hears: the region as a file, and its hits. Kept for the next take, because by then the
    region itself is usually muted. */
struct AudioImitation::Input
{
    juce::int64 stamp = 0;
    Source source = Source::beatbox;
    juce::File recording = temporaryWav ("in");
    float rms = 0.0f;
    Hits hits;

    ~Input() { recording.deleteFile(); }
};

struct AudioImitation::Job
{
    Settings settings;
    int seed = 1;
    bool bass = false;
    std::shared_ptr<Input> input;
    juce::File rendered = temporaryWav ("out");
    juce::File take;
    juce::String error;
    double progress = -1.0;
    bool ready = false; ///< made, and waiting to be placed
    int renderId = 0;
    LandingGate gate;

    explicit Job (te::Edit& edit) : gate (edit) {}

    ~Job() { rendered.deleteFile(); }
};

AudioImitation::AudioImitation (AudioSession& s, te::EditItemID clip) : session (s), clipId (clip) {}

AudioImitation::~AudioImitation() { cancel(); }

bool AudioImitation::isRunning() const noexcept { return current != nullptr; }

double AudioImitation::getProgress() const noexcept
{
    return current != nullptr ? current->progress : -1.0;
}

AudioImitation::Suggestion AudioImitation::suggestFor (te::MidiClip& notes)
{
    Suggestion suggestion;
    auto* track = dynamic_cast<te::AudioTrack*> (notes.getTrack());
    auto sound = track != nullptr ? GeneralMidi::of (*track) : GeneralMidi::Sound();
    suggestion.chords = SongPicture::playsChords (notes.getSequence());

    if (track != nullptr && ! sound.drums && sound.program < 0) // another maker's plugin: the track's name says it
    {
        const auto name = track->getName().toLowerCase();
        sound.drums = name.contains ("drum") || name.contains ("kit") || name.contains ("beat") || name.contains ("percussion");
        sound.program = name.contains ("bass") ? 33 : -1;
    }

    if (sound.drums)
    {
        suggestion.source = Source::beatbox;
        suggestion.prompt = defaultPrompt (Source::beatbox);
        return suggestion;
    }

    suggestion.bass = sound.program >= 32 && sound.program <= 39;
    suggestion.prompt = GeneralMidi::wordsForMagenta (sound.program, suggestion.chords);
    return suggestion;
}

juce::String AudioImitation::defaultPrompt (Source source)
{
    return source == Source::beatbox ? "tight acoustic drum kit, dry room" : "tenor saxophone, solo melody";
}

juce::String AudioImitation::nameFor (const juce::String& prompt)
{
    const auto name = prompt.upToFirstOccurrenceOf (",", false, false).trim();
    const auto cut = name.length() > 32 ? name.substring (0, 32).trim() : name;
    return cut.substring (0, 1).toUpperCase() + cut.substring (1);
}

juce::Array<float> AudioImitation::pullFor (Source source, float closeness)
{
    // Measured on the real engine (report 98) at the slider's two ends and its middle. The first
    // codec level carries timing, energy and pitch; each further one adds more of the guide's
    // own sound.
    using Levels = std::array<float, 4>;
    static constexpr std::array<Levels, 3> drums { Levels { 2, 0, 0, 0 }, Levels { 4, 1, 0, 0 }, Levels { 8, 6, 4, 0 } };
    static constexpr std::array<Levels, 3> melody { Levels { 3, 3, 0, 0 }, Levels { 6, 5, 3, 0 }, Levels { 12, 10, 8, 4 } };
    const auto& table = source == Source::beatbox ? drums : melody;

    const auto at = 2.0f * juce::jlimit (0.0f, 1.0f, closeness);
    const auto lower = juce::jmin (1, (int) at);
    juce::Array<float> pull;

    for (std::size_t level = 0; level < 4; ++level)
    {
        const auto a = table[(std::size_t) lower][level], b = table[(std::size_t) lower + 1][level];
        pull.add (a + (b - a) * (at - (float) lower));
    }

    return pull;
}

AudioImitation::Source AudioImitation::suggestSource (const juce::AudioBuffer<float>& audio, double sampleRate)
{
    if (audio.getNumSamples() == 0 || audio.getNumChannels() == 0 || sampleRate <= 0.0)
        return Source::melody;

    // About 8 kHz mono, box-averaged: enough for pitches up to about 800 Hz.
    const int step = juce::jmax (1, juce::roundToInt (sampleRate / 8000.0));
    const double rate = sampleRate / step;
    const auto* in = audio.getReadPointer (0);
    // Half a minute says enough, and this runs while the window opens.
    const auto wanted = juce::jmin (audio.getNumSamples(), juce::roundToInt (30.0 * sampleRate));
    std::vector<float> x ((std::size_t) (wanted / step));

    for (std::size_t i = 0; i < x.size(); ++i)
    {
        float sum = 0.0f;

        for (int k = 0; k < step; ++k)
            sum += in[i * (std::size_t) step + (std::size_t) k];

        x[i] = sum / (float) step;
    }

    const int frame = (int) (0.040 * rate);
    const int shortest = juce::jmax (2, (int) (rate / 800.0)), longest = (int) (rate / 70.0);
    std::vector<double> energy;

    for (int at = 0; at + frame + longest < (int) x.size(); at += frame)
    {
        double e = 0.0;

        for (int i = 0; i < frame; ++i)
            e += (double) x[(std::size_t) (at + i)] * x[(std::size_t) (at + i)];

        energy.push_back (e);
    }

    if (energy.empty())
        return Source::melody;

    const double loudest = *std::max_element (energy.begin(), energy.end());
    int loud = 0, pitched = 0;

    for (std::size_t f = 0; f < energy.size(); ++f)
    {
        if (energy[f] < loudest * 0.01 || energy[f] <= 0.0)
            continue;

        ++loud;
        const auto at = f * (std::size_t) frame;
        double best = 0.0;

        for (int lag = shortest; lag <= longest; ++lag)
        {
            double cross = 0.0, other = 0.0;

            for (int i = 0; i < frame; ++i)
            {
                const double a = x[at + (std::size_t) i], b = x[at + (std::size_t) (i + lag)];
                cross += a * b;
                other += b * b;
            }

            best = std::max (best, cross / std::sqrt (energy[f] * other + 1.0e-12));
        }

        if (best > 0.85)
            ++pitched;
    }

    // A held line is loud most of the time and pitched while it is; hits are neither.
    const bool sustained = loud * 2 > (int) energy.size();
    return sustained && pitched * 2 > loud ? Source::melody : Source::beatbox;
}

bool AudioImitation::start (const Settings& settings, juce::String& error)
{
    cancel();

    auto* service = session.getKomitesService();
    auto* clip = te::findClipForID (session.getEdit(), clipId);
    auto* recorded = dynamic_cast<te::WaveAudioClip*> (clip);
    auto* notes = dynamic_cast<te::MidiClip*> (clip);

    if (settings.prompt.trim().isEmpty())
        error = "Say what it should sound like first.";
    else if (recorded == nullptr && notes == nullptr)
        error = "The region is no longer in the song.";
    else if (service == nullptr)
        error = "Magenta is not available.";

    if (error.isNotEmpty())
        return false;

    auto job = std::make_shared<Job> (session.getEdit());
    if (asked.has_value())
        job->gate = *asked;
    job->settings = settings;
    job->seed = takeCount + 1;
    job->bass = notes != nullptr && suggestFor (*notes).bass;
    current = job;
    startedAt = juce::Time::getMillisecondCounter();

    juce::WeakReference<AudioImitation> weak (this);
    const auto stamp = soundStamp (*clip);

    if (input != nullptr && input->stamp == stamp && input->source == settings.source)
    {
        job->input = input;
        juce::MessageManager::callAsync ([job, weak]
        {
            if (auto* self = weak.get(); self != nullptr && self->current == job)
                self->recordingReady (job);
        });
        return true;
    }

    job->input = std::make_shared<Input>();
    job->input->stamp = stamp;
    job->input->source = settings.source;

    if (notes != nullptr && settings.source == Source::beatbox)
        job->input->hits = hitsOf (*notes);

    // Reading the clip can mean rendering it, so it stays off the message thread.
    auto* edit = &session.getEdit();

    worker = std::make_unique<EditWorker> ("Imitation input", [job, weak, edit, region = AudioToMidiWorkflow::describe (*clip),
                                                               isRecording = recorded != nullptr]
    {
        juce::AudioBuffer<float> audio;
        double rate = 0.0;

        if (AudioToMidiWorkflow::read (*edit, region, audio, rate, job->error, [] { return juce::Thread::currentThreadShouldExit(); }))
        {
            job->input->rms = rmsOf (audio);

            if (job->input->rms < 1.0e-5f)
                job->error = isRecording ? "This recording is silent." : "This part is silent. Unmute it and try again.";
            else if (! writeFloatWav (job->input->recording, audio, std::round (rate)))
                job->error = "Could not write the temporary copy of the recording.";
            else if (isRecording && job->settings.source == Source::beatbox)
            {
                // The hits, written down: Magenta stays close to these on a plain kit, so the
                // result keeps the pattern without the sound of a mouth.
                AudioToMidiOptions options;
                options.mode = AudioToMidiMode::drumsPercussion;
                options.inferChords = false;
                const auto written = AudioToMidiEngine::transcribeBuffer (
                    audio, rate, options, nullptr, [] { return juce::Thread::currentThreadShouldExit(); });

                if (written.ok)
                    for (const auto& note : written.notes)
                        job->input->hits.push_back ({ note.startSeconds, note.pitch, note.velocity });
            }
        }

        juce::MessageManager::callAsync ([job, weak]
        {
            if (auto* self = weak.get(); self != nullptr && self->current == job)
                self->recordingReady (job);
        });
    });

    return true;
}

void AudioImitation::recordingReady (std::shared_ptr<Job> job)
{
    worker.reset(); // it has read the clip

    if (job->error.isNotEmpty())
    {
        finish (job->error);
        return;
    }

    input = job->input;
    komites::KomitesEngineService::Imitation imitation;
    imitation.recording = input->recording;
    imitation.result = job->rendered;
    imitation.prompt = job->settings.prompt.trim();
    imitation.role = job->settings.source == Source::beatbox ? "drums" : job->bass ? "bass" : "other";
    imitation.hits = input->hits;
    imitation.pull = pullFor (job->settings.source, job->settings.closeness);
    imitation.styleAmount = 3.0f;
    imitation.seed = job->seed;

    juce::WeakReference<AudioImitation> weak (this);
    job->renderId = session.getKomitesService()->startImitation (
        imitation,
        [job] (double progress) { job->progress = progress; },
        [job, weak] (juce::String error)
        {
            auto* self = weak.get();

            if (self == nullptr || self->current != job)
                return;

            if (error.isNotEmpty())
                self->finish (error);
            else
                self->renderReady (job);
        });
}

void AudioImitation::renderReady (std::shared_ptr<Job> job)
{
    auto* clip = te::findClipForID (session.getEdit(), clipId);
    auto* track = clip != nullptr ? dynamic_cast<te::AudioTrack*> (clip->getTrack()) : nullptr;

    if (track == nullptr)
    {
        finish ("The region is no longer in the song.");
        return;
    }

    job->take = session.getEdit().engine.getEngineBehaviour().getFileForNewAudioRecording (*track, ".wav");
    juce::WeakReference<AudioImitation> weak (this);

    worker = std::make_unique<EditWorker> ("Imitation result", [job, weak]
    {
        juce::AudioBuffer<float> audio;
        double rate = 0.0;

        if (! readWav (job->rendered, audio, rate))
            job->error = "Magenta's recording could not be read.";
        else
        {
            if (rmsOf (audio) < 1.0e-5f)
                job->error = "Magenta stayed silent. Try again, or move it to Closer.";
            else
            {
                matchLevel (audio, job->input->rms, rate);

                if (! writeFloatWav (job->take, audio, rate))
                    job->error = "The new audio could not be put in the song.";
            }
        }

        juce::MessageManager::callAsync ([job, weak]
        {
            if (auto* self = weak.get(); self != nullptr && self->current == job)
            {
                job->ready = true;
                self->startTimer (100);
                self->timerCallback();
            }
            else
                job->take.deleteFile();
        });
    });
}

void AudioImitation::timerCallback()
{
    if (current == nullptr || ! current->ready)
        stopTimer();
    else if (current->gate.check (session.getEdit()) == LandingGate::Verdict::land)
    {
        stopTimer();
        place (current);
    }
}

bool AudioImitation::isHeld() const
{
    return current != nullptr && current->ready
           && current->gate.check (session.getEdit()) == LandingGate::Verdict::held;
}

bool AudioImitation::isReady() const noexcept { return current != nullptr && current->ready; }

juce::String AudioImitation::describe (const juce::String& thing) const
{
    using Service = komites::KomitesEngineService;
    const auto* service = session.getKomitesService();
    const auto status = service != nullptr ? service->getStatus() : Service::Status{};
    const auto progress = getProgress();

    if (isHeld())
        return "It's ready. If you add it, you can't redo what you undid.";
    if (status.state == Service::State::starting || status.state == Service::State::restarting)
        return "Magenta is loading: " + juce::String (juce::roundToInt (status.progress * 100.0f))
               + "%. The first time takes a few minutes.";
    if (progress < 0.0)
        return "Getting " + thing + " ready.";
    if (progress > 0.0)
        return "Magenta is playing " + thing + ": " + juce::String (juce::roundToInt (progress * 100.0)) + "%.";

    // Usually seconds. The first time ever, the engine prepares itself for this kind of work.
    return juce::Time::getMillisecondCounter() - startedAt < 20000
               ? "Magenta is listening to " + thing + "."
               : juce::String ("Magenta is getting ready. The first time on this PC takes a few minutes.");
}

void AudioImitation::land()
{
    if (current == nullptr || ! current->ready)
        return;

    current->gate.allow();
    timerCallback();
}

void AudioImitation::matchLevel (juce::AudioBuffer<float>& audio, float targetRms, double sampleRate)
{
    const int count = audio.getNumSamples();
    const auto rms = rmsOf (audio);

    if (rms <= 0.0f || count == 0)
        return;

    audio.applyGain (targetRms / rms);
    holdPeaks (audio, sampleRate);
}

void AudioImitation::holdPeaks (juce::AudioBuffer<float>& audio, double sampleRate)
{
    const int count = audio.getNumSamples();

    if (count == 0 || audio.getMagnitude (0, count) <= kPeakCeiling)
        return;

    // The gain each sample needs, held from 1.5 ms before it, let go over 60 ms, then averaged
    // over those 1.5 ms: smooth, and never above what any sample needs.
    const int ahead = juce::jmax (1, (int) (0.0015 * sampleRate));
    const auto release = (float) std::exp (-1.0 / (0.06 * sampleRate));
    std::vector<float> need ((std::size_t) (count + ahead), 1.0f), gain ((std::size_t) count);

    for (int i = 0; i < count; ++i)
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            need[(std::size_t) i] = juce::jmin (need[(std::size_t) i],
                                                kPeakCeiling / juce::jmax (kPeakCeiling, std::abs (audio.getSample (channel, i))));

    std::deque<int> lowest; // the indices of a window's falling minima
    float held = 1.0f;

    for (int i = 0, next = 0; i < count; ++i)
    {
        for (; next <= i + ahead && next < (int) need.size(); ++next)
        {
            while (! lowest.empty() && need[(std::size_t) lowest.back()] >= need[(std::size_t) next])
                lowest.pop_back();

            lowest.push_back (next);
        }

        while (lowest.front() < i)
            lowest.pop_front();

        held = juce::jmin (need[(std::size_t) lowest.front()], 1.0f - (1.0f - held) * release);
        gain[(std::size_t) i] = held;
    }

    double sum = (double) ahead;

    for (int i = 0; i < count; ++i)
    {
        sum += (double) gain[(std::size_t) i] - (i >= ahead ? (double) gain[(std::size_t) (i - ahead)] : 1.0);

        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            audio.setSample (channel, i, juce::jlimit (-kPeakCeiling, kPeakCeiling,
                                                       audio.getSample (channel, i) * (float) (sum / ahead)));
    }
}

void AudioImitation::place (std::shared_ptr<Job> job)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto* clip = te::findClipForID (edit, clipId);
    auto* source = clip != nullptr ? dynamic_cast<te::AudioTrack*> (clip->getTrack()) : nullptr;

    if (job->error.isEmpty() && source == nullptr)
        job->error = "The region is no longer in the song.";

    if (job->error.isNotEmpty())
    {
        job->take.deleteFile();
        finish (job->error);
        return;
    }

    te::AudioTrack* target = nullptr;

    for (auto* track : te::getAudioTracks (edit))
        if (track->itemID.toString() == trackId)
            target = track;

    {
        const AurisRequests::Step step (session.getAurisRequests(), aurisRequest);
        std::optional<undo::RequestScope> together;
        if (undoTitle.isNotEmpty())
            together.emplace (undoTitle);
        undo::beginTransaction (edit, "Play It on Another Instrument");
        undo::BatchScope scope;

        if (target == nullptr)
        {
            folderId.clear();
            auto created = edit.insertNewAudioTrack (te::TrackInsertPoint (source->getParentFolderTrack(), source),
                                                     nullptr, true);

            if (created != nullptr)
            {
                target = created.get();
                target->setName (nameFor (job->settings.prompt));
                target->state.setProperty (juce::Identifier ("kantusTrackKind"), "audio", &edit.getUndoManager());
                ProjectController::setMadeByMagenta (*target);
                trackId = target->itemID.toString();
            }
        }
        else if (! project.getTakeFolder (*target, folderId).has_value())
        {
            folderId.clear(); // the earlier takes were deleted
        }

        if (target != nullptr)
        {
            const auto range = clip->getEditTimeRange();
            ProjectController::TakeInfo info;
            info.name = job->settings.prompt.trim();
            info.audioFile = job->take;
            info.startBeat = edit.tempoSequence.toBeats (range.getStart()).inBeats();
            info.lengthBeats = juce::jmax (1.0e-6, edit.tempoSequence.toBeats (range.getEnd()).inBeats()
                                                       - info.startBeat);
            folderId = project.addTakeToRegionFolder (*target, folderId, info,
                                                      ProjectController::TakeFolderKind::audio, false, true);

            if (job->settings.muteRecording)
                clip->setMuted (true);
        }
    }

    undo::sealOpenTransaction (edit);

    if (target == nullptr || folderId.isEmpty())
    {
        finish ("Could not add the new track.");
        return;
    }

    ++takeCount;
    finish ({});
}

int AudioImitation::countTakesInSong() const
{
    if (folderId.isEmpty())
        return 0;

    for (auto* track : te::getAudioTracks (session.getEdit()))
        if (track->itemID.toString() == trackId)
            if (const auto folder = session.getProjectController().getTakeFolder (*track, folderId))
                return static_cast<int> (folder->takes.size());

    return 0;
}

void AudioImitation::finish (const juce::String& error)
{
    current.reset();

    if (onFinished)
        onFinished (error);
}

void AudioImitation::cancel()
{
    if (current == nullptr)
        return;

    const auto job = std::exchange (current, nullptr);
    const auto renderId = job->renderId;
    stopTimer();
    worker.reset(); // the project may be replaced as soon as this returns

    if (job->ready)
        job->take.deleteFile();

    if (auto* service = session.getKomitesService())
        service->cancelRender (renderId);
}

} // namespace kantus
