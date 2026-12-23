#include "engine/PartWriter.h"

#include "engine/ArrangementController.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioImitation.h"
#include "engine/AurisRequests.h"
#include "engine/ChordController.h"
#include "engine/EditWorker.h"
#include "engine/FreezeController.h"
#include "engine/KomitesBeatGuide.h"
#include "engine/KomitesChordGuide.h"
#include "engine/KomitesEngineService.h"
#include "engine/PartFit.h"
#include "engine/ProjectController.h"
#include "engine/TickSoftener.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace kantus::komites {

namespace {

constexpr double kRate = 48000.0;
constexpr int kFrame = 1920;              // 40 ms, the engine's step
constexpr double kLeadInSeconds = 5.0;    // what the player hears before its part
constexpr double kTailSeconds = 0.1;      // room for a negative Timing
constexpr double kLongestSeconds = 900.0;
constexpr double kEdgeFadeSeconds = 0.005;

juce::File temporaryWav (const char* kind)
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("kantus-write-" + juce::Uuid().toString() + "-" + kind + ".wav");
}

bool isJamming (AudioSession& session)
{
    auto* service = session.getKomitesService();
    return service != nullptr && service->isJam();
}

double songEndBeat (te::Edit& edit)
{
    double end = 0.0;

    for (auto* track : te::getAudioTracks (edit))
        for (auto* clip : track->getClips())
            end = std::max (end, edit.tempoSequence.toBeats (clip->getEditTimeRange().getEnd()).inBeats());

    for (const auto& section : ArrangementController::getSections (edit))
        end = std::max (end, section.endBeat);

    return end;
}

/** What a part is made for: the seconds of each beat, and the sections, all from its start. While
    this stays the same the part fits, wherever its place has moved to. */
struct Shape
{
    std::vector<double> seconds;
    std::vector<std::tuple<int, double, double>> sections;

    bool operator== (const Shape& other) const
    {
        return sections == other.sections && seconds.size() == other.seconds.size()
               && std::equal (seconds.begin(), seconds.end(), other.seconds.begin(),
                              [] (double a, double b) { return std::abs (a - b) < 1.0e-3; });
    }
};

Shape shapeOf (te::Edit& edit, double startBeat, double endBeat)
{
    Shape shape;
    const auto at = [&edit] (double beat) { return edit.tempoSequence.toTime (te::BeatPosition::fromBeats (beat)).inSeconds(); };
    const auto from = at (startBeat);

    for (double beat = startBeat; beat < endBeat; beat += 1.0)
        shape.seconds.push_back (at (beat) - from);

    shape.seconds.push_back (at (endBeat) - from);

    for (const auto& section : ArrangementController::getSections (edit))
        if (section.endBeat > startBeat + 1.0e-3 && section.startBeat < endBeat - 1.0e-3)
            shape.sections.emplace_back (section.markerId, std::round ((section.startBeat - startBeat) * 1000.0),
                                         std::round ((section.endBeat - startBeat) * 1000.0));

    return shape;
}

/** The "set" fields a place in the song changes: its style, its silence and its variation. */
juce::DynamicObject::Ptr sectionFields (const KomitesController::PlayerState& state,
                                        const std::vector<MarkerController::MarkerInfo>& markers, double beat)
{
    const auto effective = KomitesController::effectiveStyleAt (state, markers, beat + 1.0e-6, false, 0);
    juce::DynamicObject::Ptr style = new juce::DynamicObject();

    if (effective.tokens.size() == 12)
    {
        juce::Array<juce::var> tokens;

        for (const auto token : effective.tokens)
            tokens.add (token);

        style->setProperty ("tokens", juce::var (tokens));
    }
    else
    {
        // Not embedded yet (the engine has been off): the engine reads the words itself.
        auto words = state.styleText;

        for (const auto& section : state.sections)
            if (section.markerId == effective.markerId && section.styleText.isNotEmpty())
                words = section.styleText;

        style->setProperty ("text", words);
    }

    juce::DynamicObject::Ptr fields = new juce::DynamicObject();
    fields->setProperty ("style", juce::var (style.get()));
    fields->setProperty ("tacet", effective.tacet);
    fields->setProperty ("temperature",
                         (double) KomitesController::variationForEnergy (state.variation, effective.energy));
    return fields;
}

/** One style for the whole part, in words alone. Where the player rests, and how much energy a
    section has, stay as they are. */
void playIn (KomitesController::PlayerState& state, const juce::String& style)
{
    state.useWords (style);
    state.styleClip = {};

    for (auto& section : state.sections)
    {
        section.styleText = {};
        section.styleTokens.clear();
    }
}

/** True when both play the same, whether or not Magenta has read their words yet. */
bool playAlike (KomitesController::PlayerState a, KomitesController::PlayerState b)
{
    for (auto* state : { &a, &b })
    {
        state->styleTokens.clear();
        state->lowTokens.clear();
        state->highTokens.clear();
        state->energyBaseText.clear();

        for (auto& section : state->sections)
            section.styleTokens.clear();

        for (auto& lap : state->lapStyles)
            lap.styleTokens.clear();
    }

    return a.toValueTree().isEquivalentTo (b.toValueTree());
}

/** Where sounds begin, in seconds: 10 ms steps that are suddenly four times as bright. */
std::vector<double> findOnsets (const juce::AudioBuffer<float>& audio)
{
    constexpr int hop = 480, history = 5, apart = 8;
    std::vector<double> energy ((std::size_t) (audio.getNumSamples() / hop), 0.0);
    float previous = 0.0f;

    for (std::size_t step = 0; step < energy.size(); ++step)
        for (int i = 0; i < hop; ++i)
        {
            const auto at = (int) step * hop + i;
            const auto value = 0.5f * (audio.getSample (0, at) + audio.getSample (1, at));
            energy[step] += (double) (value - previous) * (value - previous);
            previous = value;
        }

    std::vector<double> onsets;
    const double top = energy.empty() ? 0.0 : *std::max_element (energy.begin(), energy.end());
    int last = -apart;

    for (int step = 1; step < (int) energy.size(); ++step)
    {
        const int from = juce::jmax (0, step - history);
        double before = 0.0;

        for (int i = from; i < step; ++i)
            before += energy[(std::size_t) i] / (step - from);

        if (energy[(std::size_t) step] > 4.0 * before && energy[(std::size_t) step] > 1.0e-4 * top && step - last >= apart)
        {
            onsets.push_back (step * hop / kRate);
            last = step;
        }
    }

    return onsets;
}

/** The beat guide, on the beats with nothing rhythmic around them. Without it a drummer over plain
    pads loses the tempo; over a band it only gets in the way (both measured on the real engine,
    report 98). */
void addBeat (juce::AudioBuffer<float>& audio, const std::vector<std::pair<double, BeatGuideTimeline::Kind>>& beats)
{
    BeatGuideSounds sounds;
    sounds.prepare (kRate);
    const auto onsets = findOnsets (audio);

    for (const auto& [seconds, kind] : beats)
    {
        const auto near = std::lower_bound (onsets.begin(), onsets.end(), seconds + 1.2)
                          - std::lower_bound (onsets.begin(), onsets.end(), seconds - 1.2);

        if (near >= 3)
            continue;

        const auto at = (int) std::llround (seconds * kRate);
        const auto& sound = sounds.get (kind);
        const int skipped = juce::jmax (0, -at);
        const int length = juce::jmin ((int) sound.size(), audio.getNumSamples() - at) - skipped;

        if (length > 0)
            for (int channel = 0; channel < 2; ++channel)
                audio.addFrom (channel, at + skipped, sound.data() + skipped, length);
    }
}

} // namespace

struct PartWriter::Job
{
    enum class Stage
    {
        queued,
        listening,
        rendering,
        rendered,
        finishing,
        ready
    };

    juce::String trackId, playerName;
    Place place;
    int aurisRequest = 0; ///< the request it was asked in, else 0
    int band = 0;         ///< shared by the parts that were asked for together, else 0
    bool ownWords = false; ///< played in words that are not its player's
    juce::var madeFor;    ///< PartFit::madeFor
    KomitesController::PlayerState state;
    int seed = 1;
    Stage stage = Stage::queued;
    double progress = 0.0;
    int renderId = 0;
    juce::String error;
    LandingGate gate;
    bool toldHeld = false;

    // The part on the timeline, in samples at kRate.
    std::int64_t start = 0, length = 0;
    std::int64_t front = 0; ///< what comes before it in the files
    juce::var controls;
    juce::Array<juce::var> changes;
    ChordGuideTimeline guide;
    SectionTrimTimeline trim;
    std::vector<std::pair<double, BeatGuideTimeline::Kind>> beats; ///< seconds in the file
    Shape shape;

    juce::File heard = temporaryWav ("in");
    juce::File rendered = temporaryWav ("out");
    juce::File take;

    explicit Job (te::Edit& edit) : gate (edit) {}

    /** The same part, asked for again from the start. */
    explicit Job (const Job& other, int)
        : trackId (other.trackId), playerName (other.playerName), place (other.place),
          aurisRequest (other.aurisRequest), band (other.band), ownWords (other.ownWords), state (other.state),
          seed (other.seed), gate (other.gate)
    {
    }

    ~Job()
    {
        heard.deleteFile();
        rendered.deleteFile();
    }
};

PartWriter::PartWriter (AudioSession& s) : session (s) { session.addBackgroundWork (this); }

PartWriter::~PartWriter()
{
    cancelAll();
    session.removeBackgroundWork (this);
}

std::vector<PartWriter::Place> PartWriter::placesFor (te::Edit& edit)
{
    std::vector<Place> places;

    for (const auto& section : ArrangementController::getSections (edit))
        places.push_back ({ section.name, section.startBeat, section.endBeat, section.markerId });

    const auto loop = edit.getTransport().getLoopRange();
    const auto loopStart = edit.tempoSequence.toBeats (loop.getStart()).inBeats();
    const auto loopEnd = edit.tempoSequence.toBeats (loop.getEnd()).inBeats();

    if (loopEnd - loopStart > 0.25)
        places.push_back ({ "Cycle", loopStart, loopEnd, 0 });

    if (const auto end = songEndBeat (edit); end > 0.25)
        places.push_back ({ "Whole Song", 0.0, end, 0 });

    return places;
}

std::optional<PartWriter::Place> PartWriter::currentPlace (te::Edit& edit)
{
    const auto places = placesFor (edit);
    const auto named = [&places] (const char* name) -> std::optional<Place>
    {
        for (const auto& place : places)
            if (place.markerId == 0 && place.name == name)
                return place;

        return std::nullopt;
    };

    if (edit.getTransport().looping.get())
        if (const auto cycle = named ("Cycle"))
            return cycle;

    const auto playhead = edit.tempoSequence.toBeats (edit.getTransport().getPosition()).inBeats() + 1.0e-6;

    for (const auto& place : places)
        if (place.markerId != 0 && playhead >= place.startBeat && playhead < place.endBeat)
            return place;

    return named ("Whole Song");
}

PartWriter::Place PartWriter::placeForBand (te::Edit& edit)
{
    auto& transport = edit.getTransport();
    const auto places = placesFor (edit);

    for (const char* name : { "Cycle", "Whole Song" })
        for (const auto& place : places)
            if (place.markerId == 0 && place.name == name && (place.name != "Cycle" || transport.looping.get()))
                return place;

    const auto& signature = edit.tempoSequence.getTimeSigAt (te::BeatPosition());
    const double bar = signature.numerator.get() * 4.0 / juce::jmax (1, signature.denominator.get());
    double end = 0.0;

    for (const auto& chord : ChordController::getChords (edit))
        end = juce::jmax (end, chord.startBeat + chord.lengthBeats);

    end = end > 0.0 ? std::ceil (end / bar - 0.01) * bar : 8.0 * bar;
    transport.setLoopRange ({ edit.tempoSequence.toTime (te::BeatPosition()),
                              edit.tempoSequence.toTime (te::BeatPosition::fromBeats (end)) });
    transport.looping = true;
    return { "Cycle", 0.0, end, 0 };
}

bool PartWriter::canWrite() const
{
    auto* service = session.getKomitesService();
    return service != nullptr && service->canStart();
}

PartWriter::Place PartWriter::placeBetween (te::Edit& edit, double startBeat, double endBeat)
{
    for (const auto& place : placesFor (edit))
        if (place.name != "Cycle" && std::abs (place.startBeat - startBeat) < 0.01 && std::abs (place.endBeat - endBeat) < 0.01)
            return place;

    return { "Range", startBeat, endBeat, 0 };
}

PartWriter::Band PartWriter::writeBand (const juce::StringArray& trackIds, std::optional<Place> place)
{
    std::vector<std::pair<juce::String, Place>> parts;

    if (trackIds.isEmpty())
        return {};

    if (! place.has_value() && canWrite())
        place = placeForBand (session.getEdit());

    for (const auto& id : trackIds)
        parts.push_back ({ id, place.value_or (Place {}) });

    return writeTogether (parts);
}

PartWriter::Band PartWriter::writeTogether (const std::vector<std::pair<juce::String, Place>>& parts)
{
    struct Part
    {
        int order = 0;
        te::AudioTrack* track = nullptr;
        Place place;
    };

    Band band;
    std::vector<Part> players;

    for (const auto& [id, place] : parts)
        if (auto* track = te::findAudioTrackForID (session.getEdit(), te::EditItemID::fromString (id));
            track != nullptr && KomitesController::isPlayerTrack (*track))
        {
            const auto state = session.getKomitesController()->getState (*track);
            const auto role = state.has_value() ? state->role : juce::String();
            players.push_back ({ role.contains ("drums") ? 0 : role == "bass" ? 1 : 2, track, place });
        }

    if (players.empty())
        return band;

    if (! canWrite())
    {
        band.error = "Magenta is not running, so nothing is written yet.";
        return band;
    }

    std::stable_sort (players.begin(), players.end(), [] (const auto& a, const auto& b) { return a.order < b.order; });
    band.place = players.front().place;
    const auto id = ++lastBand;
    juce::StringArray problems;

    for (const auto& [order, track, place] : players)
    {
        juce::String error;

        if (write (*track, place, error))
        {
            jobs.back()->band = id;
            band.onePlace = band.onePlace && place == band.place;
            band.trackIds.addIfNotAlreadyThere (track->itemID.toString());
            band.names.addIfNotAlreadyThere (track->getName());
        }
        else
        {
            problems.addIfNotAlreadyThere (error);
        }
    }

    band.error = problems.joinIntoString (" ");

    if (! band.trackIds.isEmpty() && onBandStarted)
        onBandStarted (band);

    return band;
}

bool PartWriter::write (te::AudioTrack& player, const Place& place, juce::String& error, const juce::String& style)
{
    auto& edit = session.getEdit();
    auto* controller = session.getKomitesController();
    const auto state = controller != nullptr ? controller->getState (player) : std::nullopt;
    error.clear();

    if (! KomitesController::isPlayerTrack (player) || ! state.has_value() || session.getKomitesService() == nullptr)
    {
        error = "Only a Magenta player can write a part.";
        return false;
    }

    if (FreezeController::isFrozen (player))
    {
        error = player.getName() + " is frozen. Unfreeze it to write a part.";
        return false;
    }

    const auto trackId = player.itemID.toString();

    if (style.isEmpty() && getStatus (trackId, place).has_value())
    {
        error = player.getName() + " is already writing " + phraseFor (place) + ".";
        return false;
    }

    // How the player plays now: changing it later does not change a part already asked for.
    auto job = std::make_shared<Job> (edit);
    job->trackId = trackId;
    job->playerName = player.getName();
    job->place = place;
    job->aurisRequest = session.getAurisRequests().changing();
    job->state = *state;

    if (style.isNotEmpty())
        playIn (job->state, style);

    job->ownWords = style.isNotEmpty();

    // A fixed seed still gives a new idea each time: it moves on with every take.
    int takes = 0;

    if (const auto folder = session.getProjectController().getTakeFolder (
            player, session.getProjectController().findOverlappingTakeFolderId (player, place.startBeat, place.endBeat)))
        takes = (int) folder->takes.size();

    for (const auto& other : jobs)
        takes += other->trackId == trackId ? 1 : 0;

    job->seed = state->seed != 0 ? state->seed + takes
                                 : juce::Random::getSystemRandom().nextInt ({ 1, 1 << 30 });

    if (! prepare (*job, player, error))
        return false;

    lastErrors.erase (trackId);
    jobs.push_back (job);
    startTimer (10); // not at once: the whole band may be asked in one go
    return true;
}

/** Works out everything the engine needs from the project as it is now. */
bool PartWriter::prepare (Job& work, const te::AudioTrack& player, juce::String& error) const
{
    auto& edit = session.getEdit();
    auto* const job = &work;
    const auto& place = work.place;
    const auto* const state = &work.state;
    const auto startTime = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (place.startBeat));
    const auto endTime = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (place.endBeat));
    const auto seconds = (endTime - startTime).inSeconds();

    if (seconds < 0.5 || seconds > kLongestSeconds)
    {
        error = seconds < 0.5 ? "That range is too short to write a part for."
                              : "That range is too long. Write it section by section.";
        return false;
    }

    job->shape = shapeOf (edit, place.startBeat, place.endBeat);
    job->madeFor = PartFit::madeFor (edit, *state, place.startBeat, place.endBeat, job->ownWords);
    job->changes.clear();
    job->beats.clear();
    job->start = (std::int64_t) std::llround (startTime.inSeconds() * kRate);
    job->length = (std::int64_t) std::llround (endTime.inSeconds() * kRate) - job->start;

    // Whole engine frames, at least the 240 ms an answer needs.
    const auto leadSamples = std::min ((std::int64_t) std::llround (kLeadInSeconds * kRate), job->start);
    const auto frames = std::max<std::int64_t> (kOutputLeadFrames, (leadSamples + kFrame - 1) / kFrame);
    job->front = frames * kFrame;

    const auto markers = MarkerController::getSectionMarkers (edit);
    auto first = sectionFields (*state, markers, place.startBeat);
    bool plays = ! (bool) first->getProperty ("tacet");
    std::vector<double> boundaries;

    for (const auto& marker : markers)
        for (const auto beat : { marker.startBeat, marker.startBeat + marker.lengthBeats })
            if (marker.lengthBeats > 0.0 && beat > place.startBeat + 1.0e-3 && beat < place.endBeat - 1.0e-3)
                boundaries.push_back (beat);

    std::sort (boundaries.begin(), boundaries.end());
    auto before = juce::JSON::toString (juce::var (first.get()));

    for (const auto beat : boundaries)
    {
        auto fields = sectionFields (*state, markers, beat);
        const auto text = juce::JSON::toString (juce::var (fields.get()));

        if (text == before)
            continue;

        before = text;
        plays = plays || ! (bool) fields->getProperty ("tacet");
        const auto at = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (beat)).inSeconds();
        fields->setProperty ("from", (double) job->front / kRate + at - startTime.inSeconds());
        job->changes.add (juce::var (fields.get()));
    }

    if (! plays)
    {
        error = player.getName() + (place.markerId != 0 ? " is set to stay silent in " + phraseFor (place) + "."
                                                        : juce::String (" is set to stay silent."));
        return false;
    }

    auto* controls = new juce::DynamicObject();

    const auto settings = KomitesController::buildSetMessage (*state, 0);

    if (auto* all = settings.getDynamicObject())
        for (const auto& property : all->getProperties())
            controls->setProperty (property.name, property.value);

    for (const auto& property : first->getProperties())
        controls->setProperty (property.name, property.value);

    for (const char* notForAFile : { "op", "voice", "at" })
        controls->removeProperty (notForAFile);

    controls->setProperty ("listenFirstFrames", 0); // it has already been listening for the lead-in
    controls->setProperty ("seed", job->seed);
    job->controls = juce::var (controls);

    if (state->followChords)
    {
        job->guide = buildChordGuideTimeline (edit, kRate);
        job->guide.looping = false;
    }

    job->trim = buildSectionTrimTimeline (edit, *state, markers, kRate);

    const auto fileStart = startTime.inSeconds() - (double) job->front / kRate;
    const auto firstBeat = (int) std::ceil (edit.tempoSequence.toBeats (
        te::TimePosition::fromSeconds (std::max (0.0, fileStart))).inBeats() - 1.0e-6);

    for (int beat = firstBeat; beat < place.endBeat; ++beat)
    {
        const auto time = edit.tempoSequence.toTime (te::BeatPosition::fromBeats ((double) beat));
        const auto bars = edit.tempoSequence.toBarsAndBeats (time + te::TimeDuration::fromSeconds (1.0e-4));
        job->beats.push_back ({ time.inSeconds() - fileStart, beatGuideKind (bars.getWholeBeats(), bars.numerator) });
    }

    return true;
}

te::AudioTrack* PartWriter::playerOf (const Job& job) const
{
    for (auto* track : te::getAudioTracks (session.getEdit()))
        if (track->itemID.toString() == job.trackId)
            return track;

    return nullptr;
}

/** The tracks it listens to, and under "Everything else" the other players too: their recorded
    parts are music like any other here, while live they would be playing at the same moment. */
juce::Array<te::AudioTrack*> PartWriter::tracksHeard (const Job& job, const te::AudioTrack& player) const
{
    const auto tracks = te::getAudioTracks (session.getEdit());
    auto heard = KomitesController::tracksHeardBy (player, tracks);

    if (! job.state.listensTo.isEmpty())
        return heard;

    for (auto* track : tracks)
    {
        if (track == &player || ! KomitesController::isPlayerTrack (*track))
            continue;

        // A part that is about to be written again is on its way out: it isn't heard.
        bool later = false, rewritten = false;

        for (const auto& other : jobs)
        {
            later = later || other.get() == &job;
            rewritten = rewritten || (later && other->trackId == track->itemID.toString()
                                      && other->place.startBeat < job.place.endBeat
                                      && other->place.endBeat > job.place.startBeat);
        }

        if (! rewritten)
            heard.addIfNotAlreadyThere (track);
    }

    return heard;
}

/** True while a part asked for earlier, which this player should hear, has not landed. */
bool PartWriter::mustWaitForAnotherPart (const Job& job) const
{
    auto* player = playerOf (job);

    if (player == nullptr)
        return false;

    const auto heard = tracksHeard (job, *player);
    auto& tempo = session.getEdit().tempoSequence;
    const auto from = tempo.toBeats (te::TimePosition::fromSeconds (
                                         (double) std::max<std::int64_t> (0, job.start - job.front) / kRate)).inBeats();

    for (const auto& other : jobs)
    {
        if (other.get() == &job)
            return false;

        if (other->trackId != job.trackId && other->place.startBeat < job.place.endBeat && other->place.endBeat > from)
            for (auto* track : heard)
                if (track->itemID.toString() == other->trackId)
                    return true;
    }

    return false;
}

/** Undo took a player away, or the user did: nobody waits for its part. */
void PartWriter::dropPartsWithoutPlayer()
{
    for (const auto& job : std::vector<JobPtr> (jobs))
    {
        if (playerOf (*job) != nullptr)
            continue;

        std::erase (jobs, job);
        tearDown (job);
    }
}

/** The project moves on while a part is made. A part goes where its section goes, and starts
    over when the tempo or the sections under it are no longer what it was made for. */
void PartWriter::followProject()
{
    auto& edit = session.getEdit();
    const auto sections = ArrangementController::getSections (edit);

    for (const auto& job : std::vector<JobPtr> (jobs))
    {
        if (job->place.markerId != 0)
        {
            const auto section = std::find_if (sections.begin(), sections.end(),
                                               [&] (const auto& s) { return s.markerId == job->place.markerId; });

            if (section == sections.end())
            {
                tearDown (job);
                job->error = "The section was removed.";
                finish (job);
                continue;
            }

            job->place = { section->name, section->startBeat, section->endBeat, section->markerId };
        }

        // A band is still being set up while it writes: who plays how counts until the end.
        const auto plays = job->band != 0 ? session.getKomitesController()->getState (*playerOf (*job)) : std::nullopt;
        const bool changed = plays.has_value() && ! playAlike (*plays, job->state);

        if (job->stage == Job::Stage::queued)
        {
            if (plays.has_value())
                job->state = *plays;

            continue;
        }

        if (! changed && shapeOf (edit, job->place.startBeat, job->place.endBeat) == job->shape)
            continue;

        tearDown (job);
        const auto again = std::make_shared<Job> (*job, 0);

        if (changed)
            again->state = *plays;

        std::replace (jobs.begin(), jobs.end(), job, again);
    }
}

bool PartWriter::isCurrent (const JobPtr& job) const
{
    return std::find (jobs.begin(), jobs.end(), job) != jobs.end();
}

bool PartWriter::editIsBusy() const
{
    return session.getEdit().getTransport().isRecording() || isJamming (session);
}

void PartWriter::pump()
{
    dropPartsWithoutPlayer();

    if (jobs.empty())
    {
        stopTimer();
        return;
    }

    if (getTimerInterval() != 100)
        startTimer (100);

    // A drag may be halfway through a tempo or a section.
    if (! LandingGate::isDragging())
        followProject();

    if (working != nullptr)
        return;

    for (const auto& job : std::vector<JobPtr> (jobs))
    {
        if (job->stage == Job::Stage::ready)
        {
            const auto verdict = job->gate.check (session.getEdit());

            if (verdict == LandingGate::Verdict::land)
            {
                place (job);
                return;
            }

            if (verdict == LandingGate::Verdict::held && ! std::exchange (job->toldHeld, true) && onHeld)
                onHeld ({ job->trackId, job->playerName, {}, job->place, {}, -1 });
        }

        if (job->stage == Job::Stage::rendered)
        {
            finishAudio (job);
            return;
        }

        if (job->stage == Job::Stage::queued && ! editIsBusy() && ! LandingGate::isDragging()
            && ! mustWaitForAnotherPart (*job))
        {
            listen (job);
            return;
        }
    }
}

void PartWriter::listen (const JobPtr& job)
{
    auto& edit = session.getEdit();
    auto* player = playerOf (*job);

    if (player == nullptr) // pump() drops it
        return;

    if (! prepare (*job, *player, job->error))
    {
        finish (job);
        return;
    }

    const auto mixStart = std::max<std::int64_t> (0, job->start - job->front);
    const auto mixEnd = job->start + job->length + (std::int64_t) (kTailSeconds * kRate);
    const te::TimeRange range { te::TimePosition::fromSeconds ((double) mixStart / kRate),
                                te::TimePosition::fromSeconds ((double) mixEnd / kRate) };
    juce::Array<te::Track*> heard;

    // Only tracks with something to hear: a render of nothing would be taken for a failure.
    for (auto* track : tracksHeard (*job, *player))
        for (auto* clip : track->getClips())
            if (clip->getEditTimeRange().overlaps (range))
                heard.addIfNotAlreadyThere (track);

    auto& transport = edit.getTransport();

    // Mixing needs the playback engine. Stopped here, its resting place is known, and a playhead
    // that is somewhere else afterwards was moved by the user.
    if (! heard.isEmpty() && transport.isPlaying())
    {
        resumeAt = transport.getPosition();
        transport.stop (false, false);
        restsAt = transport.getPosition();
    }

    job->stage = Job::Stage::listening;
    working = job;
    juce::WeakReference<PartWriter> weak (this);

    worker = std::make_unique<EditWorker> ("Part input", [job, weak, &edit, heard = RenderTracks (heard), range, mixStart]
    {
        juce::AudioBuffer<float> audio (2, (int) (job->front + job->length + (std::int64_t) (kTailSeconds * kRate)));
        audio.clear();

        if (! heard.isEmpty())
        {
            const auto mixFile = temporaryWav ("mix");
            juce::AudioBuffer<float> mix;
            double rate = 0.0;

            if (analysis::renderRangeToWav (edit, heard, false, range, mixFile,
                                          [] { return juce::Thread::currentThreadShouldExit(); })
                && readWav (mixFile, mix, rate))
            {
                const auto at = (int) (mixStart - (job->start - job->front));

                for (int channel = 0; channel < 2; ++channel)
                    audio.copyFrom (channel, at, mix, channel, 0,
                                    juce::jmin (mix.getNumSamples(), audio.getNumSamples() - at));
            }
            else
            {
                job->error = "Could not play the other tracks to " + job->playerName + ". Is an audio file missing?";
            }

            mixFile.deleteFile();
        }

        if (job->error.isEmpty())
        {
            addBeat (audio, job->beats);
            renderChordGuide (job->guide, job->start - job->front, audio.getNumSamples(),
                              (std::int64_t) kOutputLeadFrames * kFrame, 1.0f,
                              audio.getWritePointer (0), audio.getWritePointer (1));

            if (! writeFloatWav (job->heard, audio, kRate))
                job->error = "Could not write a temporary file.";
        }

        juce::MessageManager::callAsync ([job, weak]
        {
            auto* self = weak.get();

            if (self == nullptr || self->working != job)
                return;

            self->working.reset();
            self->worker.reset();

            if (self->isCurrent (job))
                self->render (job);

            self->pump();
            self->resumePlayback();
        });
    });
}

bool PartWriter::forgetPlayback() noexcept
{
    restsAt.reset();
    return std::exchange (resumeAt, std::nullopt).has_value();
}

/** Carries on from where the mixing paused it, or from where the user has put the playhead since. */
void PartWriter::resumePlayback()
{
    if (working != nullptr || ! resumeAt.has_value())
        return;

    auto& transport = session.getEdit().getTransport();
    const auto position = *std::exchange (resumeAt, std::nullopt);
    const auto rested = std::exchange (restsAt, std::nullopt);

    if (! transport.isPlaying())
    {
        if (! rested.has_value() || std::abs ((transport.getPosition() - *rested).inSeconds()) < 0.02)
            transport.setPosition (position);

        session.togglePlay();
    }
}

void PartWriter::render (const JobPtr& job)
{
    if (job->error.isNotEmpty())
    {
        finish (job);
        return;
    }

    KomitesEngineService::Writing writing;
    writing.heard = job->heard;
    writing.result = job->rendered;
    writing.controls = job->controls;
    writing.changes = job->changes;

    job->stage = Job::Stage::rendering;
    juce::WeakReference<PartWriter> weak (this);
    job->renderId = session.getKomitesService()->startWriting (
        writing,
        [job] (double progress) { job->progress = progress; },
        [job, weak] (juce::String error)
        {
            auto* self = weak.get();

            if (self == nullptr || ! self->isCurrent (job))
                return;

            job->renderId = 0;

            if (error.isNotEmpty())
            {
                job->error = error;
                self->finish (job);
                return;
            }

            job->stage = Job::Stage::rendered;
            self->pump();
        });
}

void PartWriter::finishAudio (const JobPtr& job)
{
    auto* player = playerOf (*job);

    if (player == nullptr) // pump() drops it
        return;

    job->take = session.getEdit().engine.getEngineBehaviour().getFileForNewAudioRecording (*player, ".wav");
    job->stage = Job::Stage::finishing;
    working = job;
    juce::WeakReference<PartWriter> weak (this);

    worker = std::make_unique<EditWorker> ("Part result", [job, weak]
    {
        juce::AudioBuffer<float> rendered;
        double rate = 0.0;

        if (! readWav (job->rendered, rendered, rate))
        {
            job->error = "The written part could not be read.";
        }
        else
        {
            if (job->state.role != "drums")
            {
                std::vector<double> beats;

                for (const auto& [seconds, kind] : job->beats)
                    beats.push_back (seconds);

                softenTicks (rendered, rate, beats);
            }

            juce::AudioBuffer<float> part (2, (int) job->length);
            part.clear();
            const auto from = (int) (job->front - std::llround (job->state.timingOffsetMs * 0.001 * kRate));
            const auto count = juce::jmin (part.getNumSamples(), rendered.getNumSamples() - from);

            for (int channel = 0; channel < 2 && count > 0; ++channel)
                part.copyFrom (channel, 0, rendered, channel, from, count);

            if (job->trim.count > 0)
                for (int i = 0; i < part.getNumSamples(); ++i)
                    if (const auto db = sectionTrimGainDbAt (job->trim, job->start + i, (int) (0.05 * kRate)); db != 0.0f)
                        for (int channel = 0; channel < 2; ++channel)
                            part.getWritePointer (channel)[i] *= juce::Decibels::decibelsToGain (db);

            const auto fade = juce::jmin ((int) (kEdgeFadeSeconds * kRate), part.getNumSamples() / 2);
            part.applyGainRamp (0, fade, 0.0f, 1.0f);
            part.applyGainRamp (part.getNumSamples() - fade, fade, 1.0f, 0.0f);
            AudioImitation::holdPeaks (part, kRate);

            if (rmsOf (part) < 1.0e-5f)
                job->error = job->playerName + " stayed silent here. Try again.";
            else if (! writeFloatWav (job->take, part, kRate))
                job->error = "The part could not be put in the song.";
        }

        juce::MessageManager::callAsync ([job, weak]
        {
            auto* self = weak.get();

            if (self == nullptr || self->working != job)
                return;

            self->working.reset();
            self->worker.reset();

            if (self->isCurrent (job))
                job->stage = Job::Stage::ready;
            else
                job->take.deleteFile();

            self->pump();
        });
    });
}

void PartWriter::place (const JobPtr& job)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto* player = playerOf (*job);

    if (player == nullptr) // pump() drops it
        return;

    if (job->error.isEmpty() && FreezeController::isFrozen (*player))
        job->error = "It is frozen. Unfreeze it and write the part again.";

    Finished done;

    if (job->error.isEmpty())
    {
        auto state = job->state;
        state.seed = job->seed;
        const auto metadata = KomitesController::takeMetadata (state);
        metadata->setProperty ("written", job->place.name);
        metadata->setProperty ("madeFor", job->madeFor);

        ProjectController::TakeInfo info;
        info.audioFile = job->take;
        info.startBeat = job->place.startBeat;
        info.lengthBeats = job->place.endBeat - job->place.startBeat;
        info.metadataJson = juce::JSON::toString (juce::var (metadata.get()), true);

        const auto existing = project.getTakeFolder (
            *player, project.findOverlappingTakeFolderId (*player, job->place.startBeat, job->place.endBeat,
                                                          ProjectController::TakeFolderKind::audio));
        info.name = "Magenta Take " + juce::String (existing.has_value() ? (int) existing->takes.size() + 1 : 1);

        const AurisRequests::Step step (session.getAurisRequests(), job->aurisRequest);
        undo::beginTransaction (edit, "Write Part");
        {
            undo::BatchScope scope;
            done.folderId = project.addTakeInPlace (*player, info, ProjectController::TakeFolderKind::audio);
        }
        undo::sealOpenTransaction (edit);

        if (const auto folder = project.getTakeFolder (*player, done.folderId))
            done.takeIndex = (int) folder->takes.size() - 1;

        if (done.folderId.isEmpty())
            job->error = "Could not add the part to the track.";
    }

    if (job->error.isNotEmpty())
        job->take.deleteFile();

    std::erase (jobs, job);
    tell (job, std::move (done));
}

void PartWriter::finish (const JobPtr& job)
{
    std::erase (jobs, job);
    tell (job, {});
}

/** The part is over, in the song or not. */
void PartWriter::tell (const JobPtr& job, Finished done)
{
    done.trackId = job->trackId;
    done.playerName = job->playerName;
    done.place = job->place;
    done.error = job->error;

    if (done.error.isNotEmpty())
        lastErrors[done.trackId] = done.error;

    auto everyone = job->band != 0 ? bandsWho[job->band] : juce::StringArray();

    if (done.error.isEmpty())
        everyone.addIfNotAlreadyThere (done.playerName);

    if (job->band != 0)
    {
        for (const auto& other : jobs)
            done.stillToCome += other->band == job->band ? 1 : 0;

        if (done.stillToCome > 0)
            bandsWho[job->band] = everyone;
        else
            bandsWho.erase (job->band);
    }

    if (done.stillToCome == 0)
        done.everyoneWho = everyone;

    if (onFinished)
        onFinished (done);
}

void PartWriter::cancel (const juce::String& trackId, std::optional<Place> place)
{
    for (const auto& job : std::vector<JobPtr> (jobs))
    {
        if (job->trackId != trackId || (place.has_value() && ! (job->place == *place)))
            continue;

        std::erase (jobs, job);
        tearDown (job);
    }

    resumePlayback();
}

/** Stops whatever a part is in the middle of and deletes what it made. */
void PartWriter::tearDown (const JobPtr& job)
{
    if (job->renderId != 0)
        if (auto* service = session.getKomitesService())
            service->cancelRender (std::exchange (job->renderId, 0));

    if (working == job)
    {
        working.reset();
        worker.reset();
        job->take.deleteFile();
    }
    else if (job->stage == Job::Stage::ready)
    {
        job->take.deleteFile();
    }
}

void PartWriter::land (const juce::String& trackId, const Place& place)
{
    for (const auto& job : jobs)
        if (job->trackId == trackId && job->place == place)
            job->gate.allow();

    pump();
}

void PartWriter::cancelAll()
{
    forgetPlayback();

    for (const auto& job : std::vector<JobPtr> (jobs))
        cancel (job->trackId);

    stopTimer();
}

void PartWriter::cancelAndWaitForEditWork() { cancelAll(); }

juce::String PartWriter::getLastError (const juce::String& trackId) const
{
    const auto found = lastErrors.find (trackId);
    return found != lastErrors.end() ? found->second : juce::String();
}

juce::var PartWriter::applyCommand (AudioSession& session, const juce::var& args)
{
    const auto reply = [] (bool ok, const char* code, const juce::String& message)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("ok", ok);

        if (! ok)
        {
            object->setProperty ("error", code);
            object->setProperty ("message", message);
        }

        return juce::var (object);
    };

    auto* writer = session.getPartWriter();

    if (writer == nullptr)
        return reply (false, "not_ready", "The part writer is not available.");

    auto& edit = session.getEdit();
    const auto trackId = args["trackId"].toString().trim();
    auto* track = te::findAudioTrackForID (edit, te::EditItemID::fromString (trackId));

    if ((bool) args["changed"] && (track != nullptr || trackId.isEmpty()))
    {
        std::vector<PartFit::Misfit> silent;
        std::vector<std::pair<juce::String, Place>> parts;

        for (const auto& misfit : PartFit::find (edit, session.getProjectController()))
        {
            if (trackId.isNotEmpty() && misfit.trackId != trackId)
                continue;

            if (misfit.silentNow)
                silent.push_back (misfit);
            else
                parts.push_back ({ misfit.trackId, placeBetween (edit, misfit.startBeat, misfit.endBeat) });
        }

        if (! silent.empty())
            PartFit::silence (edit, session.getProjectController(), silent);

        const auto band = parts.empty() ? Band() : writer->writeTogether (parts);

        if (band.trackIds.isEmpty() && band.error.isNotEmpty())
            return reply (false, "cannot_write", band.error);

        auto result = reply (true, "", {});
        result.getDynamicObject()->setProperty ("writing", (int) parts.size());
        result.getDynamicObject()->setProperty ("silenced", (int) silent.size());
        return result;
    }

    if (track == nullptr)
        return reply (false, "unknown_track", "No track matches trackId '" + trackId + "'.");

    if ((bool) args["cancel"])
    {
        writer->cancel (trackId);
        return reply (true, "", {});
    }

    std::optional<Place> place;

    if (args.hasProperty ("section"))
    {
        const auto key = args["section"].toString().trim();
        const auto markers = MarkerController::getSectionMarkers (edit);
        int markerId = 0;

        for (int i = 0; i < (int) markers.size() && markerId == 0; ++i)
            if (markers[(std::size_t) i].name.equalsIgnoreCase (key)
                || (key.containsOnly ("0123456789") && key.getIntValue() == i + 1))
                markerId = markers[(std::size_t) i].markerId;

        for (const auto& candidate : placesFor (edit))
            if (markerId != 0 && candidate.markerId == markerId)
                place = candidate;

        if (! place.has_value())
            return reply (false, "no_such_section", "No section matches '" + key + "'.");
    }
    else if (args.hasProperty ("startBeat") && args.hasProperty ("endBeat"))
    {
        place = Place { "Range", juce::jmax (0.0, (double) args["startBeat"]), (double) args["endBeat"], 0 };
    }
    else
    {
        place = currentPlace (edit);
    }

    if (! place.has_value())
        return reply (false, "nothing_to_write", "There is no section, cycle or song length to write for yet.");

    juce::String error;

    if (! writer->write (*track, *place, error, args["style"].toString().trim()))
        return reply (false, "cannot_write", error);

    auto result = reply (true, "", {});
    result.getDynamicObject()->setProperty ("place", place->name);
    result.getDynamicObject()->setProperty ("startBeat", place->startBeat);
    result.getDynamicObject()->setProperty ("endBeat", place->endBeat);
    return result;
}

juce::String PartWriter::describe (const Status& status, bool withPlace)
{
    if (status.held)
        return withPlace ? "Add the part to " + phraseFor (status.place) : juce::String ("Add the part");

    if (status.waiting)
        return withPlace ? "Waiting to write " + phraseFor (status.place) : juce::String ("Waiting");

    return "Writing" + (withPlace ? " " + phraseFor (status.place) : juce::String())
           + (status.rendering ? " " + juce::String (juce::roundToInt (100.0 * status.progress)) + " %" : juce::String());
}

juce::StringArray PartWriter::partsFor (int aurisRequest) const
{
    juce::StringArray parts;

    for (const auto& job : jobs)
        if (aurisRequest != 0 && job->aurisRequest == aurisRequest)
            parts.add (job->playerName + ", " + job->place.name);

    return parts;
}

juce::String PartWriter::phraseFor (const Place& place)
{
    if (place.markerId == 0)
        return place.name == "Cycle" ? "the cycle" : place.name == "Whole Song" ? "the whole song" : "those bars";

    // "the Chorus", but "Verse 1" and "Doc's idea".
    static const juce::StringArray common { "intro", "verse", "pre-chorus", "chorus", "hook", "bridge", "solo", "break",
                                            "breakdown", "build", "drop", "interlude", "outro", "ending", "section" };
    return common.contains (place.name.trim(), true) ? "the " + place.name.trim() : place.name;
}

PartWriter::Status PartWriter::statusOf (const Job& job) const
{
    Status status;
    status.trackId = job.trackId;
    status.place = job.place;
    status.progress = job.progress;
    status.rendering = job.stage == Job::Stage::rendering && job.progress > 0.0;

    auto* service = session.getKomitesService();
    const bool anotherFirst = ! status.rendering && job.stage <= Job::Stage::rendering
                              && jobs.front().get() != &job && jobs.front()->stage <= Job::Stage::rendering;
    const auto verdict = job.stage == Job::Stage::ready ? job.gate.check (session.getEdit()) : LandingGate::Verdict::land;
    status.held = verdict == LandingGate::Verdict::held;
    status.waiting = anotherFirst
                     || (job.stage == Job::Stage::queued && (editIsBusy() || mustWaitForAnotherPart (job)))
                     || verdict == LandingGate::Verdict::wait
                     || (job.stage == Job::Stage::rendering && service != nullptr && service->isRenderWaitingForPlayers());
    return status;
}

std::vector<PartWriter::Status> PartWriter::getAllParts() const
{
    std::vector<Status> parts;

    for (const auto& job : jobs)
        parts.push_back (statusOf (*job));

    return parts;
}

std::optional<PartWriter::Status> PartWriter::getStatus (const juce::String& trackId) const
{
    for (const auto& job : jobs)
        if (job->trackId == trackId)
            return statusOf (*job);

    return std::nullopt;
}

std::optional<PartWriter::Status> PartWriter::getStatus (const juce::String& trackId, const Place& place) const
{
    for (const auto& job : jobs)
        if (job->trackId == trackId && job->place == place)
            return statusOf (*job);

    return std::nullopt;
}

} // namespace kantus::komites
