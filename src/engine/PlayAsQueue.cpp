#include "engine/PlayAsQueue.h"

#include "engine/AurisRequests.h"
#include "engine/KomitesEngineService.h"
#include "engine/LandingGate.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <utility>

namespace kantus {

struct PlayAsQueue::Job {
    juce::String trackId, name, as;
    std::vector<std::unique_ptr<AudioImitation>> regions;
    std::size_t at = 0; ///< the region whose turn it is
    bool started = false;
    bool toldHeld = false;
    AudioImitation::Settings settings;
    double startBeat = 0.0, endBeat = 0.0;
    int aurisRequest = 0;
};

namespace {

constexpr std::size_t kMostHeard = 12;

/** Hits keep their timing and accents, everything else its notes too. The words say which is meant. */
AudioImitation::Source sourceFor(te::Clip& region, const juce::String& as)
{
    using Source = AudioImitation::Source;
    if (auto* notes = dynamic_cast<te::MidiClip*>(&region); notes != nullptr && AudioImitation::suggestFor(*notes).source == Source::beatbox)
        return Source::beatbox;

    for (const auto* pitched : { "steel drum", "hang drum", "tongue drum" })
        if (as.containsIgnoreCase(pitched))
            return Source::melody;

    for (const auto* word : { "drum", "percussion", "beat", "kit", "snare", "cymbal", "hi-hat", "conga", "bongo", "tabla", "cajon", "djembe", "clap", "shaker", "tambourine" })
        if (as.containsIgnoreCase(word))
            return Source::beatbox;

    return Source::melody;
}

} // namespace

PlayAsQueue::PlayAsQueue(AudioSession& sessionToUse) : session(sessionToUse) { session.addBackgroundWork(this); }

PlayAsQueue::~PlayAsQueue()
{
    cancelAndWaitForEditWork();
    session.removeBackgroundWork(this);
}

juce::Array<te::Clip*> PlayAsQueue::regionsOf(te::AudioTrack& track)
{
    juce::Array<te::Clip*> sounding, muted;
    for (auto* clip : track.getClips()) {
        const auto* notes = dynamic_cast<te::MidiClip*>(clip);
        if (notes != nullptr ? notes->getSequence().getNumNotes() > 0 : dynamic_cast<te::WaveAudioClip*>(clip) != nullptr)
            (clip->isMuted() ? muted : sounding).add(clip);
    }
    return sounding.isEmpty() ? muted : sounding;
}

bool PlayAsQueue::add(te::AudioTrack& track, const juce::Array<te::Clip*>& regions, const juce::String& as, float closeness, bool keepOriginal,
                      juce::String& error)
{
    const auto trackId = track.itemID.toString();

    if (as.trim().isEmpty())
        error = "Say which instrument it should be.";
    else if (regions.isEmpty())
        error = "There is nothing to play on " + track.getName() + " yet.";
    else if (session.getKomitesService() == nullptr)
        error = "Magenta is not available.";
    else if (std::any_of(jobs.begin(), jobs.end(), [&](const auto& job) { return job->trackId == trackId; }))
        error = "Magenta is playing " + track.getName() + " already.";

    if (error.isNotEmpty())
        return false;

    auto job = std::make_shared<Job>();
    job->trackId = trackId;
    job->name = track.getName();
    job->as = AudioImitation::nameFor(as);
    job->settings.prompt = as.trim();
    job->settings.closeness = juce::jlimit(0.0f, 1.0f, closeness);
    job->settings.muteRecording = ! keepOriginal;
    job->settings.source = sourceFor(*regions.getFirst(), as);
    job->startBeat = regions.getFirst()->getStartBeat().inBeats();
    job->aurisRequest = session.getAurisRequests().changing();
    const auto title = regions.size() > 1 && job->aurisRequest == 0
                           ? undo::makeRunTitle(session.getEdit().getUndoManager(), "Play " + job->name + " as " + job->as)
                           : juce::String();

    const LandingGate asked(session.getEdit());
    for (auto* region : regions) {
        job->startBeat = juce::jmin(job->startBeat, region->getStartBeat().inBeats());
        job->endBeat = juce::jmax(job->endBeat, region->getEndBeat().inBeats());
        const auto before = std::find_if(heard.begin(), heard.end(), [region](const auto& one) { return one->getClipId() == region->itemID; });
        std::unique_ptr<AudioImitation> part;
        if (before != heard.end()) {
            part = std::move(*before);
            heard.erase(before);
            part->useTrack({}); // another instrument, another track
        } else {
            part = std::make_unique<AudioImitation>(session, region->itemID);
        }
        part->setUndoTitle(title);
        part->setAsked(asked);
        part->setAurisRequest(job->aurisRequest);
        part->onFinished = [this](const juce::String& problem) { landed(problem); };
        job->regions.push_back(std::move(part));
    }

    failed.erase(trackId);
    jobs.push_back(std::move(job));
    startTimer(100);
    return true;
}

bool PlayAsQueue::mustWait(const Job& job) const
{
    const auto& transport = session.getEdit().getTransport();
    if (transport.isRecording() || (session.getKomitesService() != nullptr && session.getKomitesService()->isJam()))
        return true;
    // Notes have to be played for Magenta to hear them, and that would stop the song.
    return transport.isPlaying() && dynamic_cast<te::MidiClip*>(te::findClipForID(session.getEdit(), job.regions[job.at]->getClipId())) != nullptr;
}

void PlayAsQueue::timerCallback()
{
    if (jobs.empty()) {
        stopTimer();
        return;
    }

    const auto job = jobs.front();
    if (! job->started) {
        if (mustWait(*job))
            return;
        job->started = true;
        juce::String error;
        if (! job->regions[job->at]->start(job->settings, error))
            landed(error);
        return;
    }

    if (const bool held = job->regions[job->at]->isHeld(); std::exchange(job->toldHeld, held) != held && held && onHeld)
        onHeld(partOf(*job));
}

void PlayAsQueue::landed(const juce::String& error)
{
    if (jobs.empty())
        return;

    const auto job = jobs.front();
    auto& region = *job->regions[job->at];
    const auto newTrackId = region.getTrackId(), folderId = region.getFolderId();
    job->started = false;

    if (error.isEmpty() && job->at + 1 < job->regions.size()) {
        ++job->at;
        job->regions[job->at]->useTrack(newTrackId); // a part in several regions stays one part
        return;
    }

    const Finished done { job->trackId, job->name, job->as, newTrackId, folderId, error };
    if (error.isNotEmpty())
        failed[job->trackId] = done;

    for (auto& played : job->regions)
        heard.push_back(std::move(played));
    if (heard.size() > kMostHeard)
        heard.erase(heard.begin(), heard.end() - static_cast<std::ptrdiff_t>(kMostHeard));
    jobs.erase(jobs.begin());

    if (onFinished)
        onFinished(done);
}

void PlayAsQueue::cancel(const juce::String& trackId)
{
    std::erase_if(jobs, [&](const auto& job) { return job->trackId == trackId; });
}

void PlayAsQueue::land(const juce::String& trackId)
{
    for (const auto& job : std::vector(jobs))
        if (job->trackId == trackId && job->started)
            job->regions[job->at]->land();
}

void PlayAsQueue::cancelAndWaitForEditWork()
{
    stopTimer();
    jobs.clear(); // each waits for its worker
    heard.clear();
    failed.clear();
}

//==============================================================================
PlayAsQueue::Part PlayAsQueue::partOf(const Job& job) const
{
    const auto& region = *job.regions[job.at];
    Part part { job.trackId, job.name, job.as, job.startBeat, job.endBeat };
    part.state = ! job.started ? State::waiting : region.isHeld() ? State::held : State::playing;
    part.waitsForStop = ! job.started && jobs.front().get() == &job && session.getEdit().getTransport().isPlaying() && mustWait(job);
    part.progress = (static_cast<double>(job.at) + juce::jlimit(0.0, 1.0, region.getProgress())) / static_cast<double>(job.regions.size());
    return part;
}

std::vector<PlayAsQueue::Part> PlayAsQueue::getParts() const
{
    std::vector<Part> parts;
    for (const auto& job : jobs)
        parts.push_back(partOf(*job));
    return parts;
}

juce::String PlayAsQueue::describe(const Part& part)
{
    return part.waitsForStop            ? juce::String("Starts when you stop")
         : part.state == State::waiting ? juce::String("Waiting")
         : part.state == State::held    ? juce::String("Ready")
         : part.progress <= 0.0         ? juce::String("Getting ready") // Magenta has to hear it first
                                        : "Playing " + juce::String(juce::roundToInt(part.progress * 100.0)) + " %";
}

juce::StringArray PlayAsQueue::partsFor(int aurisRequest) const
{
    juce::StringArray parts;
    for (const auto& job : jobs)
        if (aurisRequest != 0 && job->aurisRequest == aurisRequest)
            parts.add(job->name + " as " + job->as);
    return parts;
}

juce::var PlayAsQueue::getStatus() const
{
    juce::Array<juce::var> all;
    const auto put = [&all](const auto& part, const char* state) {
        auto* object = new juce::DynamicObject();
        object->setProperty("trackId", part.trackId);
        object->setProperty("name", part.name);
        object->setProperty("as", part.as);
        object->setProperty("state", state);
        all.add(juce::var(object));
        return object;
    };

    for (const auto& part : getParts()) {
        auto* object = put(part, part.state == State::waiting ? "waiting" : part.state == State::held ? "held" : "playing");
        object->setProperty("progress", part.progress);
        if (part.waitsForStop)
            object->setProperty("waitsFor", "the song to stop");
    }
    for (const auto& [id, part] : failed)
        put(part, "failed")->setProperty("error", part.error);
    return all;
}

juce::var PlayAsQueue::applyCommand(AudioSession& session, const juce::var& args)
{
    auto* object = new juce::DynamicObject();
    const juce::var result(object);
    const auto refuse = [&](const char* code, const juce::String& message) {
        object->setProperty("ok", false);
        object->setProperty("error", code);
        object->setProperty("message", message);
        return result;
    };

    auto& edit = session.getEdit();
    auto& queue = session.getPlayAsQueue();
    const auto clipId = args["clipId"].toString().trim(), trackId = args["trackId"].toString().trim();
    auto* clip = clipId.isNotEmpty() ? te::findClipForID(edit, te::EditItemID::fromString(clipId)) : nullptr;
    auto* track = clip != nullptr ? dynamic_cast<te::AudioTrack*>(clip->getTrack()) : te::findAudioTrackForID(edit, te::EditItemID::fromString(trackId));

    if (clipId.isNotEmpty() && clip == nullptr)
        return refuse("not_found", "No region matches clipId '" + clipId + "'.");
    if (track == nullptr)
        return refuse("unknown_track", "No track matches trackId '" + trackId + "'.");

    if (static_cast<bool>(args["cancel"])) {
        queue.cancel(track->itemID.toString());
        object->setProperty("ok", true);
        return result;
    }

    const auto regions = clip != nullptr ? juce::Array<te::Clip*>(clip) : regionsOf(*track);
    const auto closeness = args.hasProperty("closeness") ? static_cast<float>(args["closeness"]) : AudioImitation::Settings().closeness;
    const auto as = args["as"].toString();
    juce::String error;
    if (! queue.add(*track, regions, as, closeness, static_cast<bool>(args["keepOriginal"]), error))
        return refuse("cannot_play", error);

    double seconds = 0.0;
    for (const auto* region : regions)
        seconds += region->getPosition().getLength().inSeconds();
    object->setProperty("ok", true);
    object->setProperty("name", track->getName());
    object->setProperty("as", AudioImitation::nameFor(as));
    object->setProperty("regions", regions.size());
    object->setProperty("seconds", seconds);
    return result;
}

} // namespace kantus
