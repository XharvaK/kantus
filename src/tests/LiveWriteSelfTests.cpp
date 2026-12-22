#include "tests/LiveWriteSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AurisRequests.h"
#include "engine/BandBuilder.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/LandingGate.h"
#include "engine/MarkerController.h"
#include "engine/PartFit.h"
#include "engine/PartWriter.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/KomitesPlayerEditorView.h"
#include "ui/views/SectionBandView.h"

#include <cmath>
#include <functional>
#include <memory>

namespace kantus::tests {

namespace {

using namespace kantus::komites;
namespace te = tracktion;
using Service = KomitesEngineService;

constexpr double kRate = 48000.0;

struct TempFolder
{
    TempFolder()
        : dir (juce::File::getSpecialLocation (juce::File::tempDirectory)
                   .getChildFile ("KantusLiveWrite_" + juce::Uuid().toString()))
    {
        dir.createDirectory();
    }

    ~TempFolder() { dir.deleteRecursively(); }

    juce::File dir;
};

juce::Array<int> tokensOf (int value)
{
    juce::Array<int> tokens;
    tokens.insertMultiple (0, value, 12);
    return tokens;
}

/** Noise bursts every half beat (a band), or one held tone (a pad). */
juce::AudioBuffer<float> makeTrack (bool hits, double seconds)
{
    juce::AudioBuffer<float> audio (2, (int) (seconds * kRate));
    juce::Random random (11);

    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const double t = i / kRate;
        const auto value = hits ? (random.nextFloat() * 2.0f - 1.0f) * (float) std::exp (-std::fmod (t, 0.25) * 30.0)
                                : (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * t);
        audio.setSample (0, i, 0.4f * value);
        audio.setSample (1, i, 0.4f * value);
    }

    return audio;
}

/** A 16 second backing track at 120 BPM, a Verse on beats 8-16, a Chorus on 16-24, two players. */
struct Rig
{
    explicit Rig (bool hits = true, FakeKomitesEngine::Options options = {})
        : service (*session.getKomitesService()), controller (*session.getKomitesController()),
          writer (*session.getPartWriter()), project (session.getProjectController())
    {
        juce::String error;
        ready = service.startWithChannelsOnlyForTesting (error) && service.getClient() != nullptr
                && fake.start (service.getClient()->getMappingName(), service.getClient()->getEventName(),
                               service.getClient()->getPipeName(), options, error)
                && waitFor ([this] { return service.getStatus().state == Service::State::ready; });

        auto& edit = session.getEdit();
        edit.tempoSequence.getTempo (0)->setBpm (120.0);
        source = makeTrack (hits, 16.0);
        const auto wav = folder.dir.getChildFile ("backing.wav");
        backing = project.addAudioTrack ("Backing");
        ready = ready && backing != nullptr && writeFloatWav (wav, source, kRate)
                && project.importAudioFile (*backing, wav, 0.0) != nullptr;
        verse = MarkerController::add (edit, "Verse", 8.0, 8.0).markerId;
        chorus = MarkerController::add (edit, "Chorus", 16.0, 8.0).markerId;
        bass = addPlayer ("Bass", 5);
        keys = addPlayer ("Keys", 9);
        writer.onFinished = [this] (const PartWriter::Finished& done) { finished.push_back (done); };
        ready = ready && bass != nullptr && keys != nullptr && verse != 0 && chorus != 0;
    }

    ~Rig()
    {
        writer.onFinished = nullptr;
        writer.cancelAll();
        service.stopEngine();
        fake.stop();
    }

    te::AudioTrack* addPlayer (const juce::String& name, int token)
    {
        auto* track = controller.createPlayer ("bass_slap", name);

        if (track == nullptr)
            return nullptr;

        change (*track, [this, token] (KomitesController::PlayerState& state)
        {
            state.styleText = "style " + juce::String (token);
            state.styleTokens = tokensOf (token);
            state.lowTokens.clear();
            state.highTokens.clear();
            state.followChords = false;
            state.listensTo = { backing->itemID.toString() }; // a new project has a demo track
            state.variation = 1.0f;
            state.seed = 100;
        });
        return track;
    }

    void change (te::AudioTrack& track, const std::function<void (KomitesController::PlayerState&)>& edit)
    {
        // Straight onto the track: setState would ask the engine for tokens of its own.
        auto state = controller.getState (track).value_or (KomitesController::PlayerState {});
        edit (state);
        const auto tree = state.toValueTree();
        track.state.removeChild (track.state.getChildWithName (tree.getType()), nullptr);
        track.state.addChild (tree, -1, nullptr);
    }

    void section (te::AudioTrack& track, int markerId, int token, bool tacet, int energy)
    {
        change (track, [=] (KomitesController::PlayerState& state)
        {
            KomitesController::SectionStyle style;
            style.markerId = markerId;
            style.tacet = tacet;
            style.energy = energy;

            if (token > 0)
            {
                style.styleText = "style " + juce::String (token);
                style.styleTokens = tokensOf (token);
            }

            state.sections.add (style);
        });
    }

    PartWriter::Place place (const juce::String& name)
    {
        for (const auto& candidate : PartWriter::placesFor (session.getEdit()))
            if (candidate.name == name)
                return candidate;

        return {};
    }

    /** Runs the service and the message loop until it is true. */
    bool waitFor (const std::function<bool()>& predicate, int timeoutMs = 10000)
    {
        const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

        while (! predicate())
        {
            if (juce::Time::getMillisecondCounter() >= deadline)
                return false;

            service.tickForTesting();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (2);
        }

        return true;
    }

    void settle (int ms)
    {
        const auto until = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
        waitFor ([until] { return juce::Time::getMillisecondCounter() >= until; });
    }

    bool waitForParts (int count) { return waitFor ([this, count] { return (int) finished.size() >= count; }); }

    std::vector<ProjectController::TakeFolderInfo> folders (te::AudioTrack& track) { return project.getTakeFolders (track); }

    /** How many clips of the track sound at a beat. */
    int clipsAt (te::AudioTrack& track, double beat)
    {
        const auto time = session.getEdit().tempoSequence.toTime (te::BeatPosition::fromBeats (beat));
        int count = 0;

        for (auto* clip : track.getClips())
            count += clip->getEditTimeRange().contains (time) ? 1 : 0;

        return count;
    }

    TempFolder folder;
    AudioSession session { false };
    Service& service;
    KomitesController& controller;
    PartWriter& writer;
    ProjectController& project;
    FakeKomitesEngine fake;
    juce::AudioBuffer<float> source;
    te::AudioTrack* backing = nullptr;
    te::AudioTrack* bass = nullptr;
    te::AudioTrack* keys = nullptr;
    int verse = 0, chorus = 0;
    std::vector<PartWriter::Finished> finished;
    bool ready = false;
};

/** 1 when `part` is `source` from that sample on, whatever the level. */
double likeness (const juce::AudioBuffer<float>& part, const juce::AudioBuffer<float>& source, int from)
{
    double both = 0.0, a = 0.0, b = 0.0;

    for (int i = 480; i < part.getNumSamples() - 480; ++i)
    {
        if (from + i < 0 || from + i >= source.getNumSamples())
            continue;

        const double x = part.getSample (0, i), y = source.getSample (0, from + i);
        both += x * y;
        a += x * x;
        b += y * y;
    }

    return both / std::sqrt (std::max (1.0e-12, a * b));
}

/** What `part` holds besides `source`: the loudest sample in the 10 ms after a beat (quietest beat
    and loudest beat) and between the beats, from 0.5 s up to `seconds`, at 120 BPM. */
struct Ticks
{
    float quietest = 1.0f, loudest = 0.0f, between = 0.0f;
};

Ticks findTicks (const juce::AudioBuffer<float>& part, const juce::AudioBuffer<float>& source, double seconds)
{
    const int end = juce::jmin ((int) (seconds * kRate), part.getNumSamples(), source.getNumSamples());
    double both = 0.0, own = 0.0;

    for (int i = 480; i < end; ++i)
    {
        both += (double) part.getSample (0, i) * source.getSample (0, i);
        own += (double) source.getSample (0, i) * source.getSample (0, i);
    }

    const auto gain = (float) (both / std::max (1.0e-12, own));
    Ticks ticks;

    for (int beat = 24000; beat + 24000 <= end; beat += 24000)
    {
        const auto peak = [&] (int from, int to)
        {
            float top = 0.0f;
            for (int i = from; i < to; ++i)
                top = juce::jmax (top, std::abs (part.getSample (0, i) - gain * source.getSample (0, i)));
            return top;
        };

        const float tick = peak (beat, beat + 480);
        ticks.quietest = juce::jmin (ticks.quietest, tick);
        ticks.loudest = juce::jmax (ticks.loudest, tick);
        ticks.between = juce::jmax (ticks.between, peak (beat + 8640, beat + 23520)); // the guide's kick lasts 0.18 s
    }

    return ticks;
}

int firstToken (const juce::var& fields)
{
    const auto* tokens = fields["style"]["tokens"].getArray();
    return tokens != nullptr && tokens->size() == 12 ? (int) (*tokens)[0] : -1;
}

void runPartChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-write part: the rig is ready", false);
        return;
    }

    rig.section (*rig.bass, rig.verse, 21, false, 1);
    rig.section (*rig.bass, rig.chorus, 31, false, 2);
    auto& edit = rig.session.getEdit();

    juce::StringArray names;
    for (const auto& place : PartWriter::placesFor (edit))
        names.add (place.name);
    check ("live-write part: the places are the sections and the whole song",
           names.contains ("Verse") && names.contains ("Chorus") && names[names.size() - 1] == "Whole Song");

    edit.getTransport().looping = false;
    edit.getTransport().setPosition (te::TimePosition::fromSeconds (9.0)); // beat 18
    const auto current = PartWriter::currentPlace (edit);
    check ("live-write part: without a cycle it writes the section under the playhead",
           current.has_value() && current->name == "Chorus");

    juce::String error;
    const bool started = rig.writer.write (*rig.bass, rig.place ("Verse"), error);
    const bool busy = rig.writer.getStatus (rig.bass->itemID.toString()).has_value();
    juce::String again;
    const bool twice = rig.writer.write (*rig.bass, rig.place ("Verse"), again);
    const bool done = rig.waitForParts (1);
    const auto folders = rig.folders (*rig.bass);
    const auto message = rig.fake.rendersSeen().isEmpty() ? juce::var() : rig.fake.rendersSeen()[0];

    check ("live-write part: it is written once, without an error",
           started && busy && done && rig.finished[0].error.isEmpty() && rig.writer.getNumParts() == 0);
    check ("live-write part: a second press on the same place says so", ! twice && again.isNotEmpty());
    check ("live-write part: the engine gets the section's style, no first-bars silence and the seed",
           message["op"].toString() == "write" && firstToken (message["set"]) == 21
               && (int) message["set"]["listenFirstFrames"] == 0 && (int) message["set"]["seed"] == 100
               && ! (bool) message["set"]["tacet"] && std::abs ((double) message["set"]["temperature"] - 1.0) < 1.0e-3
               && message["changes"].size() == 0);

    if (folders.size() != 1 || folders[0].takes.size() != 1)
    {
        check ("live-write part: one take on the player's track", false);
        return;
    }

    const auto take = folders[0].takes[0];
    juce::AudioBuffer<float> part;
    double rate = 0.0;
    const bool read = readWav (take.audioFile, part, rate);
    check ("live-write part: the take covers the section exactly",
           read && rate == kRate && part.getNumSamples() == (int) (4.0 * kRate)
               && std::abs (take.startBeat - 8.0) < 1.0e-6 && std::abs (take.lengthBeats - 8.0) < 1.0e-6
               && rig.clipsAt (*rig.bass, 12.0) == 1 && rig.clipsAt (*rig.bass, 6.0) == 0);
    const int at = (int) (4.0 * kRate);
    check ("live-write part: the lead-in is cut to the sample",
           likeness (part, rig.source, at) > 0.999 && likeness (part, rig.source, at + 1) < 0.9);
    const auto metadata = juce::JSON::parse (take.metadataJson);
    check ("live-write part: the take remembers how it was made",
           metadata["written"].toString() == "Verse" && (int) metadata["seed"] == 100 && ! metadata.hasProperty ("lap"));

    // Another idea: the same folder, the newest take plays, a seed of its own.
    rig.writer.write (*rig.bass, rig.place ("Verse"), error);
    rig.waitForParts (2);
    const auto second = rig.folders (*rig.bass);
    const auto seen = rig.fake.rendersSeen();
    check ("live-write part: writing again adds a take in the same folder, and only the new one sounds",
           second.size() == 1 && second[0].takes.size() == 2 && second[0].activeTakeIndex == 1
               && rig.finished[1].takeIndex == 1 && rig.clipsAt (*rig.bass, 12.0) == 1);
    check ("live-write part: each part has its own seed",
           seen.size() == 2 && (int) seen[1]["set"]["seed"] == 101);

    edit.getUndoManager().undo();
    const auto undone = rig.folders (*rig.bass);
    check ("live-write part: one undo takes the part back and the first plays again",
           undone.size() == 1 && undone[0].takes.size() == 1 && undone[0].activeTakeIndex == 0
               && rig.clipsAt (*rig.bass, 12.0) == 1);

    // The whole song: the style follows the sections.
    rig.writer.write (*rig.bass, rig.place ("Whole Song"), error);
    rig.waitForParts (3);
    const auto song = rig.fake.rendersSeen().getLast();
    const auto changes = song["changes"];
    const bool shape = changes.size() == 3;
    check ("live-write part: across sections the style changes where they start",
           shape && firstToken (song["set"]) == 5 && firstToken (changes[0]) == 21 && firstToken (changes[1]) == 31
               && firstToken (changes[2]) == 5);
    check ("live-write part: on their first sample, after the 240 ms an answer needs",
           shape && std::abs ((double) changes[0]["from"] - 4.24) < 1.0e-6
               && std::abs ((double) changes[1]["from"] - 8.24) < 1.0e-6);
    check ("live-write part: a High section varies a little more",
           shape && std::abs ((double) changes[1]["temperature"] - 1.08) < 1.0e-3);
    check ("live-write part: a part over an older one leaves one clip sounding everywhere",
           rig.clipsAt (*rig.bass, 4.0) == 1 && rig.clipsAt (*rig.bass, 12.0) == 1 && rig.clipsAt (*rig.bass, 20.0) == 1);

    // Writing one section into a whole-song take keeps the rest of the song.
    rig.writer.write (*rig.bass, rig.place ("Chorus"), error);
    rig.waitForParts (4);
    check ("live-write part: a new Chorus leaves the rest of the song in place",
           rig.folders (*rig.bass).size() == 1 && rig.clipsAt (*rig.bass, 4.0) == 1
               && rig.clipsAt (*rig.bass, 20.0) == 1 && rig.clipsAt (*rig.bass, 28.0) == 1);
}

/** A part Auris asked for lands long after the answer, with the owner's work in between. */
void runRequestChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-write request: the rig is ready", false);
        return;
    }

    auto& edit = rig.session.getEdit();
    auto& requests = rig.session.getAurisRequests();
    undo::clearHistory (edit);
    juce::String error;
    const int id = requests.begin ("write the chorus");
    {
        const AurisRequests::Step step (requests, id);
        rig.writer.write (*rig.bass, rig.place ("Chorus"), error);
    }
    requests.end();
    const auto waiting = requests.resultOf (id);
    check ("live-write request: until it lands the request says which part is on its way",
           waiting.has_value() && waiting->state == AurisRequests::State::unchanged
               && waiting->stillWriting.joinIntoString ("|") == "Bass, Chorus");

    rig.project.renameTrack (*rig.backing, "Guitar");
    rig.writer.write (*rig.keys, rig.place ("Chorus"), error);
    rig.waitForParts (2);
    const auto result = requests.resultOf (id);
    const auto marks = requests.regionMarks (id);
    check ("live-write request: the part joins its request, the owner's own part does not",
           result.has_value() && result->state == AurisRequests::State::done && result->stillWriting.isEmpty()
               && result->changes.size() == 1 && result->changes[0].text == "New part for Bass"
               && result->changes[0].kind == SongChange::Kind::magenta && result->laterSteps == 1 && marks.size() == 1
               && marks.begin()->second == RegionMark::isNew);
    check ("live-write request: taking it back takes the owner's later part along, not the earlier rename",
           requests.takeBack (id) && rig.folders (*rig.bass).empty() && rig.folders (*rig.keys).empty()
               && rig.backing->getName() == "Guitar" && requests.regionMarks (id).empty());
    check ("live-write request: both come back", requests.bringBack (id) && rig.folders (*rig.bass).size() == 1
                                                     && rig.folders (*rig.keys).size() == 1);
}

void runQueueChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-write queue: the rig is ready", false);
        return;
    }

    juce::String error;
    rig.section (*rig.keys, rig.verse, 0, true, -1);
    check ("live-write queue: a player that is silent there says so instead of writing silence",
           ! rig.writer.write (*rig.keys, rig.place ("Verse"), error) && error.contains ("stay silent")
               && rig.writer.getNumParts() == 0);
    check ("live-write queue: only a Komites player can write",
           ! rig.writer.write (*rig.backing, rig.place ("Verse"), error) && error.isNotEmpty());

    // Several at once, in order; one taken back.
    rig.writer.write (*rig.bass, rig.place ("Verse"), error);
    rig.writer.write (*rig.keys, rig.place ("Chorus"), error);
    rig.writer.write (*rig.bass, rig.place ("Chorus"), error);
    rig.writer.cancel (rig.bass->itemID.toString(), rig.place ("Chorus"));
    const bool two = rig.waitForParts (2);
    rig.settle (150);
    check ("live-write queue: parts are written in order, a cancelled one is not",
           two && rig.finished.size() == 2 && rig.finished[0].playerName == "Bass" && rig.finished[1].playerName == "Keys"
               && rig.finished[0].error.isEmpty() && rig.finished[1].error.isEmpty()
               && rig.folders (*rig.bass).size() == 1 && rig.folders (*rig.keys).size() == 1);

    // A jam is never interrupted: the part waits and then goes on.
    rig.service.setJam (true);
    const auto before = rig.fake.rendersSeen().size();
    rig.writer.write (*rig.keys, rig.place ("Chorus"), error);
    rig.settle (250);
    const auto status = rig.writer.getStatus (rig.keys->itemID.toString());
    const bool waited = status.has_value() && status->waiting && rig.fake.rendersSeen().size() == before;
    rig.service.setJam (false);
    check ("live-write queue: a part waits for a jam to end, then goes on",
           waited && rig.waitForParts (3) && rig.finished[2].error.isEmpty());

    // The command.
    auto* args = new juce::DynamicObject();
    args->setProperty ("trackId", rig.bass->itemID.toString());
    args->setProperty ("section", "chorus");
    const auto reply = PartWriter::applyCommand (rig.session, juce::var (args));
    const auto live = rig.controller.applyCommand ("live.status", {});
    bool told = false;
    for (int i = 0; i < live["players"].size(); ++i)
        told = told || live["players"][i]["writing"]["place"].toString() == "Chorus";
    check ("live-write queue: live.write starts a part and live.status follows it",
           (bool) reply["ok"] && reply["place"].toString() == "Chorus" && told && rig.waitForParts (4));
    auto* wrong = new juce::DynamicObject();
    wrong->setProperty ("trackId", rig.bass->itemID.toString());
    wrong->setProperty ("section", "Bridge");
    check ("live-write queue: live.write names a section it cannot find",
           PartWriter::applyCommand (rig.session, juce::var (wrong))["error"].toString() == "no_such_section");

    // Two versions to compare, asked for in one go.
    const auto takesBefore = rig.folders (*rig.bass);
    const auto countTakes = [] (const std::vector<ProjectController::TakeFolderInfo>& folders)
    {
        std::size_t takes = 0;
        for (const auto& folder : folders)
            takes += folder.takes.size();
        return takes;
    };
    const auto writeIn = [&rig] (const char* style)
    {
        auto* wanted = new juce::DynamicObject();
        wanted->setProperty ("trackId", rig.bass->itemID.toString());
        wanted->setProperty ("section", "Chorus");
        if (style != nullptr)
            wanted->setProperty ("style", style);
        return PartWriter::applyCommand (rig.session, juce::var (wanted));
    };
    const bool asked = (bool) writeIn ("long soft notes")["ok"] && (bool) writeIn ("busy and driving")["ok"];
    const auto again = writeIn (nullptr);
    const auto during = rig.controller.applyCommand ("live.status", {});
    const bool bothWritten = rig.waitForParts (6);
    juce::String written;
    for (const auto& folder : rig.folders (*rig.bass))
        for (const auto& take : folder.takes)
            written << take.metadataJson;
    const auto own = rig.controller.getState (*rig.bass);
    check ("live-write queue: two takes in two styles can be asked for at once",
           asked && bothWritten && countTakes (rig.folders (*rig.bass)) == countTakes (takesBefore) + 2
               && written.contains ("long soft notes") && written.contains ("busy and driving"));
    check ("live-write queue: the player keeps its own style",
           own.has_value() && own->styleText == "style 5" && own->styleTokens == tokensOf (5));
    check ("live-write queue: without a style the same part is not asked for twice",
           again["error"].toString() == "cannot_write" && (int) during["partsBeingWritten"] == 2);
}

void runButtonChecks (const CheckFn& check)
{
    FakeKomitesEngine::Options options;
    options.rendersHang = true;
    Rig rig (true, options);

    if (! rig.ready)
    {
        check ("live-write buttons: the rig is ready", false);
        return;
    }

    rig.section (*rig.keys, rig.chorus, 0, true, -1);
    NormaLookAndFeel laf;
    SectionBandView view (rig.session, laf);
    view.setSize (1400, 600);
    view.setSelectedSection (rig.verse);
    juce::String notice;
    view.onNotice = [&notice] (const juce::String& text) { notice = text; };

    const bool idle = view.getWriteButtonTextsForTesting() == juce::StringArray { "Write", "Write" }
                      && view.getWriteAllTextForTesting() == "Write every part";
    view.clickWriteForTesting (0);
    const bool one = rig.writer.getNumParts() == 1 && view.getWriteButtonTextsForTesting()[0] != "Write"
                     && view.getWriteButtonTextsForTesting()[1] == "Write";
    view.clickWriteForTesting (0);
    check ("live-write buttons: Write starts a player's part and a second click stops it",
           idle && one && rig.writer.getNumParts() == 0 && view.getWriteButtonTextsForTesting()[0] == "Write");

    view.clickWriteAllForTesting();
    const bool both = rig.writer.getNumParts() == 2 && view.getWriteAllTextForTesting() == "Stop writing";
    const bool rendering = rig.waitFor ([&]
    {
        const auto status = rig.writer.getStatus (rig.bass->itemID.toString());
        return status.has_value() && status->rendering;
    });
    view.refreshForTesting();
    const auto texts = view.getWriteButtonTextsForTesting();
    view.clickWriteAllForTesting();
    check ("live-write buttons: Write All Parts asks every player, and stops them all ("
               + texts.joinIntoString (", ") + ")",
           both && rendering && texts[0].startsWith ("Writing ") && texts[0].endsWith (" %") && texts[1] == "Waiting"
               && rig.writer.getNumParts() == 0 && notice.isEmpty());

    view.setSelectedSection (rig.chorus);
    const bool tacetRests = view.isWriteEnabledForTesting (0) && ! view.isWriteEnabledForTesting (1);
    view.clickWriteAllForTesting();
    check ("live-write buttons: a player that is Tacet in the section is left out",
           tacetRests && rig.writer.getNumParts() == 1
               && rig.writer.getStatus (rig.bass->itemID.toString()).has_value());
    rig.writer.cancelAll();

    // The player's own tab.
    KomitesPlayerEditorView tab (rig.session, *rig.bass, laf);
    tab.setSize (1400, 340);
    auto& edit = rig.session.getEdit();
    edit.getTransport().setPosition (edit.tempoSequence.toTime (te::BeatPosition::fromBeats (9.0)));
    tab.refreshForTesting();
    const bool named = tab.getWriteButtonTextForTesting() == "Write the Verse";
    tab.clickWriteForTesting();
    const bool started = rig.writer.getStatus (rig.bass->itemID.toString(), rig.place ("Verse")).has_value()
                         && tab.getWriteButtonTextForTesting().contains ("Verse")
                         && tab.getWriteButtonTextForTesting() != "Write the Verse";
    tab.clickWriteForTesting();
    check ("live-write buttons: the player's tab writes the section at the playhead, and stops",
           named && started && rig.writer.getNumParts() == 0 && tab.getWriteButtonTextForTesting() == "Write the Verse");

    // "Writing 100 %" fits its button.
    const auto width = juce::GlyphArrangement::getStringWidth (laf.makeFont (norma::core::text::label), "Writing 100 %");
    check ("live-write buttons: the longest text fits (" + juce::String (width, 1) + " px)",
           width <= norma::core::space::s48 * 2.0f - 2.0f * norma::core::space::s4);
}

void runInterruptionChecks (const CheckFn& check)
{
    // The quiet beat guide, only where nothing rhythmic plays.
    for (const bool hits : { true, false })
    {
        FakeKomitesEngine::Options options;
        options.rendersHang = true;
        Rig rig (hits, options);

        if (! rig.ready)
        {
            check ("live-write heard: the rig is ready", false);
            return;
        }

        juce::String error;
        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        const bool sent = rig.waitFor ([&] { return rig.fake.rendersSeen().size() == 1; });
        juce::AudioBuffer<float> heard;
        double rate = 0.0;
        const juce::File file (sent ? rig.fake.rendersSeen()[0]["in"].toString() : rig.folder.dir.getFullPathName());
        const bool read = readWav (file, heard, rate);
        const double same = read ? likeness (heard, rig.source, 0) : 0.0;

        if (hits)
            check ("live-write heard: a band is heard as it is, without the beat guide", read && same > 0.999);
        else
        {
            const auto ticks = findTicks (heard, rig.source, 7.9);
            check ("live-write heard: over a held chord the beat guide keeps the tempo (beats "
                       + juce::String (ticks.quietest, 3) + " to " + juce::String (ticks.loudest, 3)
                       + ", between " + juce::String (ticks.between, 4) + ")",
                   read && ticks.quietest > 0.04f && ticks.loudest > 0.2f && ticks.loudest < 0.5f
                       && ticks.between < 0.005f);
        }

        if (! hits)
            continue;

        // Another project: the part goes with the old one, and the engine is told.
        const auto render = rig.writer.getStatus (rig.bass->itemID.toString());
        rig.session.replaceEdit (te::Edit::createSingleTrackEdit (rig.session.getEngine()));
        const bool told = rig.waitFor ([&] { return rig.fake.cancelledRendersSeen().size() == 1; });
        rig.settle (100);
        check ("live-write heard: opening another project stops the part",
               render.has_value() && told && rig.writer.getNumParts() == 0 && rig.finished.empty());
        check ("live-write heard: and leaves no temporary file", ! file.existsAsFile());
    }

    // The engine going away ends the part with a reason.
    {
        FakeKomitesEngine::Options options;
        options.rendersHang = true;
        Rig rig (true, options);
        juce::String error;

        if (! rig.ready)
            return;

        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        rig.waitFor ([&] { return rig.fake.rendersSeen().size() == 1; });
        rig.service.stopEngine();
        rig.waitForParts (1);
        check ("live-write heard: a part that fails says why and adds nothing",
               rig.finished.size() == 1 && rig.finished[0].error.isNotEmpty() && rig.folders (*rig.bass).empty()
                   && rig.writer.getLastError (rig.bass->itemID.toString()).isNotEmpty());
    }
}

/** Only the rig's own tracks: a new project brings a demo track along. */
void keepOnlyTheBand (Rig& rig)
{
    for (auto* track : te::getAudioTracks (rig.session.getEdit()))
        if (track != rig.backing && track != rig.bass && track != rig.keys)
            rig.project.deleteTrack (*track);
}

double takeSeconds (Rig& rig, te::AudioTrack& track)
{
    const auto folders = rig.folders (track);
    juce::AudioBuffer<float> audio;
    double rate = 0.0;
    return folders.size() == 1 && ! folders[0].takes.empty() && readWav (folders[0].takes.back().audioFile, audio, rate)
               ? audio.getNumSamples() / rate : 0.0;
}

float takeLevel (Rig& rig, te::AudioTrack& track)
{
    const auto folders = rig.folders (track);
    juce::AudioBuffer<float> audio;
    double rate = 0.0;
    return folders.size() == 1 && ! folders[0].takes.empty() && readWav (folders[0].takes.back().audioFile, audio, rate)
               ? rmsOf (audio) : 0.0f;
}

/** Write All Parts: each player hears what the ones before it have just written. */
void runBandChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-write band: the rig is ready", false);
        return;
    }

    keepOnlyTheBand (rig);
    rig.change (*rig.keys, [] (KomitesController::PlayerState& state) { state.listensTo.clear(); }); // Everything else
    juce::String error;
    rig.writer.write (*rig.bass, rig.place ("Verse"), error);
    rig.writer.write (*rig.keys, rig.place ("Verse"), error);
    int bassTakes = -1;
    rig.waitFor ([&]
    {
        if (rig.fake.rendersSeen().size() >= 2 && bassTakes < 0)
            bassTakes = rig.folders (*rig.bass).empty() ? 0 : (int) rig.folders (*rig.bass)[0].takes.size();
        return rig.finished.size() >= 2;
    });
    check ("live-write band: the next player starts once the part before it has landed", bassTakes == 1);

    // The fake engine plays back what it heard: the keys hear the backing, and the bass playing it too.
    const auto bassLevel = takeLevel (rig, *rig.bass), keysLevel = takeLevel (rig, *rig.keys);
    check ("live-write band: and hears that part (" + juce::String (keysLevel / juce::jmax (1.0e-6f, bassLevel), 2) + "x)",
           keysLevel > 1.3f * bassLevel);

    // Everyone again, now with the bass listening to everything: the old keys part is on its way out.
    rig.change (*rig.bass, [] (KomitesController::PlayerState& state) { state.listensTo.clear(); });
    rig.writer.write (*rig.bass, rig.place ("Verse"), error);
    rig.writer.write (*rig.keys, rig.place ("Verse"), error);
    const bool again = rig.waitForParts (4);
    check ("live-write band: a part about to be rewritten is not heard",
           again && std::abs (takeLevel (rig, *rig.bass) - bassLevel) < 0.1f * bassLevel);
    rig.writer.write (*rig.bass, rig.place ("Verse"), error);
    check ("live-write band: alone, a player hears the parts the others have",
           rig.waitForParts (5) && takeLevel (rig, *rig.bass) > 1.3f * bassLevel);
}

/** A band that writes itself: drums, then bass, then the rest, told as one. */
void runSelfWritingChecks (const CheckFn& check)
{
    const auto withDrums = [&check] (Rig& rig) -> te::AudioTrack*
    {
        if (! rig.ready)
        {
            check ("live-write by itself: the rig is ready", false);
            return nullptr;
        }

        keepOnlyTheBand (rig);
        auto* drums = rig.addPlayer ("Drums", 3);

        for (auto* track : { drums, rig.bass, rig.keys })
            rig.change (*track, [&] (KomitesController::PlayerState& state)
            {
                state.listensTo.clear(); // Everything else
                state.role = track == drums ? "drums" : track == rig.bass ? "bass" : "keys";
            });
        return drums;
    };
    const auto idsOf = [] (std::initializer_list<te::AudioTrack*> tracks)
    {
        juce::StringArray ids;
        for (auto* track : tracks)
            ids.add (track->itemID.toString());
        return ids;
    };

    {
        Rig rig;
        auto* drums = withDrums (rig);
        if (drums == nullptr)
            return;

        int told = 0;
        rig.writer.onBandStarted = [&told] (const PartWriter::Band& band) { told += (int) band.names.size(); };
        const auto band = rig.writer.writeBand (idsOf ({ rig.keys, rig.bass, drums }), rig.place ("Verse"));
        rig.writer.onBandStarted = nullptr;
        check ("live-write by itself: drums first, then bass, then the others",
               band.error.isEmpty() && band.names == juce::StringArray { "Drums", "Bass", "Keys" } && told == 3
                   && rig.writer.getAllParts().size() == 3 && rig.writer.getAllParts()[0].trackId == drums->itemID.toString());
        const bool done = rig.waitForParts (3);
        const auto first = takeLevel (rig, *drums), second = takeLevel (rig, *rig.bass), third = takeLevel (rig, *rig.keys);
        check ("live-write by itself: each hears the ones before it (" + juce::String (second / juce::jmax (1.0e-6f, first), 2) + "x, "
                   + juce::String (third / juce::jmax (1.0e-6f, second), 2) + "x)",
               done && second > 1.3f * first && third > 1.3f * second);
        check ("live-write by itself: the last part brings the news of everyone",
               done && rig.finished[0].stillToCome == 2 && rig.finished[1].stillToCome == 1 && rig.finished[2].stillToCome == 0
                   && rig.finished[2].everyoneWho == juce::StringArray { "Drums", "Bass", "Keys" });

        // What they wrote fits, until the song changes; only what changed is written again.
        auto& edit = rig.session.getEdit();
        const bool fits = PartFit::find (edit, rig.project).empty();
        rig.section (*rig.keys, rig.verse, 44, false, -1);
        const auto misfits = PartFit::find (edit, rig.project);
        const bool one = misfits.size() == 1 && misfits[0].trackId == rig.keys->itemID.toString() && misfits[0].why == "Style changed";
        std::vector<std::pair<juce::String, PartWriter::Place>> again;
        for (const auto& misfit : misfits)
            again.push_back ({ misfit.trackId, PartWriter::placeBetween (edit, misfit.startBeat, misfit.endBeat) });
        const auto update = rig.writer.writeTogether (again);
        check ("live-write by itself: a part that no longer fits is written again, and fits",
               fits && one && update.place.name == "Verse" && rig.waitForParts (4)
                   && firstToken (rig.fake.rendersSeen().getLast()["set"]) == 44 && PartFit::find (edit, rig.project).empty());

        // Auris asks for the same with one word.
        rig.section (*rig.keys, rig.verse, 45, false, -1);
        auto* args = new juce::DynamicObject();
        args->setProperty ("changed", true);
        const juce::var changed (args);
        const auto reply = PartWriter::applyCommand (rig.session, changed);
        const bool rewritten = rig.waitForParts (5) && PartFit::find (edit, rig.project).empty();
        const auto nothingLeft = PartWriter::applyCommand (rig.session, changed);
        check ("live-write by itself: live.write with changed writes what no longer fits",
               (bool) reply["ok"] && (int) reply["writing"] == 1 && (int) reply["silenced"] == 0 && rewritten
                   && (bool) nothingLeft["ok"] && (int) nothingLeft["writing"] == 0);
    }

    {
        Rig rig;
        auto* drums = withDrums (rig);
        if (drums == nullptr)
            return;

        rig.writer.writeBand (idsOf ({ drums, rig.bass, rig.keys }), rig.place ("Verse"));
        rig.project.deleteTrack (*rig.bass);
        rig.section (*rig.keys, rig.verse, 44, false, -1);
        const bool done = rig.waitForParts (2);
        rig.settle (150);
        check ("live-write by itself: a player that is gone is left out without a word",
               done && rig.finished.size() == 2 && rig.finished[0].error.isEmpty() && rig.finished[1].error.isEmpty()
                   && rig.finished[1].everyoneWho == juce::StringArray { "Drums", "Keys" });
        check ("live-write by itself: a style set after the band was asked still counts",
               firstToken (rig.fake.rendersSeen().getLast()["set"]) == 44);
        juce::String error;
        rig.writer.write (*rig.keys, rig.place ("Verse"), error);
        rig.change (*rig.keys, [] (KomitesController::PlayerState& state)
                    { state.sections.getReference (0).styleTokens = tokensOf (45); });
        const bool alone = rig.waitForParts (3);
        const int played = firstToken (rig.fake.rendersSeen().getLast()["set"]);
        check ("live-write by itself: a part asked for alone is played as its player was then (" + juce::String (played) + ")",
               alone && played == 44);
    }

    {
        Rig rig;
        auto* drums = withDrums (rig);
        if (drums == nullptr)
            return;

        auto& edit = rig.session.getEdit();
        edit.getTransport().looping = false;
        const auto song = PartWriter::placeForBand (edit);
        const bool whole = song.name == "Whole Song" && ! edit.getTransport().looping;
        MarkerController::remove (edit, rig.verse);
        MarkerController::remove (edit, rig.chorus);
        rig.project.deleteTrack (*rig.backing);
        const auto empty = PartWriter::placeForBand (edit);
        const auto cycle = edit.getTransport().getLoopRange();
        check ("live-write by itself: a band writes the whole song, and eight bars that go round in an empty one",
               whole && juce::exactlyEqual (empty.startBeat, 0.0) && std::abs (empty.endBeat - 32.0) < 1.0e-6
                   && edit.getTransport().looping && std::abs (cycle.getEnd().inSeconds() - 16.0) < 1.0e-3);
        edit.getTransport().looping = false;
        ChordController::addChord (edit, "C", 0.0, 4.0);
        ChordController::addChord (edit, "F", 4.0, 3.0);
        check ("live-write by itself: or the bars that have chords", std::abs (PartWriter::placeForBand (edit).endBeat - 8.0) < 1.0e-6);
    }

    // Asked for in words: "live" is a choice, a written part is what you get without it.
    {
        Rig rig;
        if (! rig.ready)
            return;

        const auto ask = [&rig] (bool live)
        {
            auto* args = new juce::DynamicObject();
            args->setProperty ("mode", "add");
            if (live)
                args->setProperty ("live", true);
            return BandBuilder::applyLiveBand (rig.session, juce::var (args));
        };
        const auto written = ask (false);
        const auto parts = rig.writer.getAllParts();
        const auto says = juce::JSON::toString (written, true);
        rig.writer.cancelAll();
        const auto live = ask (true);
        check ("live-write by itself: a band asked for in words writes, unless you say live (" + juce::String (parts.size()) + ")",
               parts.size() == 2 && says.contains ("write the whole song now") && says.contains ("\"writing\"")
                   && rig.writer.getNumParts() == 0 && ! juce::JSON::toString (live, true).contains ("\"writing\""));
    }
}

/** What you do to the project while a part is on its way. */
void runMeanwhileChecks (const CheckFn& check)
{
    const auto startRig = [&check] (Rig& rig)
    {
        if (rig.ready)
            keepOnlyTheBand (rig);
        else
            check ("live-write meanwhile: the rig is ready", false);
        return rig.ready;
    };

    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        rig.session.getEdit().tempoSequence.getTempo (0)->setBpm (90.0);
        const bool done = rig.waitForParts (1) && rig.finished[0].error.isEmpty();
        const auto seconds = takeSeconds (rig, *rig.bass);
        check ("live-write meanwhile: after a tempo change the part is in the new tempo (" + juce::String (seconds, 2) + " s)",
               done && std::abs (seconds - 8.0 * 60.0 / 90.0) < 0.01);
    }

    // The same with the part already played, and only waiting to be placed.
    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        bool dragging = false;
        LandingGate::isDraggingForTest = [&dragging] { return dragging; };
        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        rig.waitFor ([&] { return rig.fake.rendersSeen().size() == 1; });
        dragging = true;
        const bool ready = rig.waitFor ([&]
        {
            const auto status = rig.writer.getStatus (rig.bass->itemID.toString());
            return status.has_value() && status->waiting;
        });
        rig.session.getEdit().tempoSequence.getTempo (0)->setBpm (90.0);
        dragging = false;
        const bool done = rig.waitForParts (1) && rig.finished[0].error.isEmpty();
        LandingGate::isDraggingForTest = nullptr;
        const auto seconds = takeSeconds (rig, *rig.bass);
        check ("live-write meanwhile: a tempo change after the part was played has it played again ("
                   + juce::String ((int) rig.fake.rendersSeen().size()) + " renders, " + juce::String (seconds, 2) + " s)",
               ready && done && rig.fake.rendersSeen().size() == 2 && std::abs (seconds - 8.0 * 60.0 / 90.0) < 0.01);
    }

    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        const bool moved = ArrangementController::moveSection (rig.session.getEdit(), rig.project, rig.chorus, rig.verse).ok;
        const bool done = rig.waitForParts (1) && rig.finished[0].error.isEmpty();
        const auto folders = rig.folders (*rig.bass);
        check ("live-write meanwhile: a part follows its section when it moves",
               moved && done && folders.size() == 1 && std::abs (folders[0].startBeat - 16.0) < 1.0e-6);
    }

    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        auto& edit = rig.session.getEdit();
        rig.settle (100); // what building the project left to do
        undo::clearHistory (edit);
        undo::beginTransaction (edit, "Rename");
        rig.backing->setName ("Renamed");
        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        edit.getUndoManager().undo();
        int held = 0;
        rig.writer.onHeld = [&held] (const PartWriter::Finished&) { ++held; };
        rig.waitFor ([&] { return rig.fake.rendersSeen().size() == 1; });
        rig.settle (600);
        check ("live-write meanwhile: a part never takes your Redo away",
               edit.getUndoManager().canRedo() && rig.finished.empty());
        const auto status = rig.writer.getStatus (rig.bass->itemID.toString());
        const bool offered = held == 1 && status.has_value() && status->held && PartWriter::describe (*status) == "Add the part";
        rig.writer.land (rig.bass->itemID.toString(), rig.place ("Verse"));
        check ("live-write meanwhile: it is offered once, and added when you say so",
               offered && rig.waitForParts (1) && rig.finished[0].error.isEmpty() && rig.folders (*rig.bass).size() == 1);

        // Undo from before you asked is yours to lose: you asked for the part after it.
        edit.getUndoManager().undo();
        rig.writer.write (*rig.keys, rig.place ("Verse"), error);
        check ("live-write meanwhile: a Redo from before the request does not hold it up",
               rig.waitForParts (2) && rig.finished[1].error.isEmpty() && held == 1);
        rig.writer.onHeld = nullptr;
    }

    // A clip dragged while a part arrives stays one undo step.
    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        auto& edit = rig.session.getEdit();
        auto* clip = rig.backing->getClips().getFirst();
        const auto start = clip->getPosition().getStart();
        bool dragging = false;
        LandingGate::isDraggingForTest = [&dragging] { return dragging; };
        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        rig.waitFor ([&] { return rig.fake.rendersSeen().size() == 1; });
        dragging = true;
        undo::beginTransaction (edit, "Move");
        clip->setStart (start + te::TimeDuration::fromSeconds (1.0), false, true);
        // Short: without a real mouse button down Tracktion ends an undo step after 350 ms.
        const auto isWaiting = [&]
        {
            const auto status = rig.writer.getStatus (rig.bass->itemID.toString());
            return status.has_value() && status->waiting;
        };
        rig.waitFor (isWaiting, 300);
        rig.settle (30);
        const bool waited = rig.finished.empty() && isWaiting();
        clip->setStart (start + te::TimeDuration::fromSeconds (2.0), false, true);
        dragging = false;
        const bool landed = rig.waitForParts (1) && rig.finished[0].error.isEmpty();
        LandingGate::isDraggingForTest = nullptr;
        edit.getUndoManager().undo(); // the part
        const bool partGone = rig.folders (*rig.bass).empty();
        edit.getUndoManager().undo(); // the whole drag
        check ("live-write meanwhile: a part waits for a drag to end, and the drag stays one step",
               waited && landed && partGone && std::abs ((clip->getPosition().getStart() - start).inSeconds()) < 1.0e-6);
    }

    // A section that goes takes its part along; a Stop during the mixing stays a stop.
    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        MarkerController::remove (rig.session.getEdit(), rig.verse);
        check ("live-write meanwhile: a part for a section that is gone says so",
               rig.waitForParts (1) && rig.finished[0].error == "The section was removed." && rig.folders (*rig.bass).empty());

        auto& transport = rig.session.getEdit().getTransport();
        rig.session.togglePlay();
        rig.writer.write (*rig.bass, rig.place ("Chorus"), error);
        rig.waitFor ([&] { return rig.writer.hasPausedPlayback() && ! transport.isPlaying(); }, 3000);
        rig.session.stop();
        rig.waitForParts (2);
        rig.settle (300);
        check ("live-write meanwhile: Stop while a part is mixed stays a stop", ! transport.isPlaying());
    }

    {
        Rig rig;
        juce::String error;
        if (! startRig (rig))
            return;

        auto& transport = rig.session.getEdit().getTransport();
        transport.setPosition (te::TimePosition::fromSeconds (1.0));
        rig.session.togglePlay();
        const bool played = transport.isPlaying();
        rig.writer.write (*rig.bass, rig.place ("Verse"), error);
        const bool paused = rig.waitFor ([&] { return ! transport.isPlaying(); }, 3000);
        transport.setPosition (te::TimePosition::fromSeconds (12.0));
        const bool carriedOn = rig.waitFor ([&] { return transport.isPlaying(); }, 5000);
        check ("live-write meanwhile: playback carries on from where you put the playhead ("
                   + juce::String (transport.getPosition().inSeconds(), 1) + " s)",
               played && paused && carriedOn && transport.getPosition().inSeconds() > 11.9);
        transport.stop (false, false);
    }
}

/** Takes kept over bars that already hold takes: one clip sounds, nothing is lost. */
void runSharedBarsChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-write bars: the rig is ready", false);
        return;
    }

    auto& edit = rig.session.getEdit();
    const auto kind = ProjectController::TakeFolderKind::audio;
    const auto add = [&] (double start, double length)
    {
        ProjectController::TakeInfo info;
        info.name = "Take";
        info.audioFile = rig.folder.dir.getChildFile ("backing.wav");
        info.startBeat = start;
        info.lengthBeats = length;
        undo::beginTransaction (edit, "Take");
        const auto id = rig.project.addTakeInPlace (*rig.bass, info, kind);
        undo::sealOpenTransaction (edit);
        return id;
    };

    const auto first = add (0.0, 4.0);
    const auto second = add (8.0, 4.0);
    const auto across = add (2.0, 8.0);
    const auto folders = rig.folders (*rig.bass);
    std::size_t takes = 0;

    for (const auto& folder : folders)
        takes += folder.takes.size();

    check ("live-write bars: a pass over two folders joins the first and loses no take",
           first != second && across == first && folders.size() == 2 && takes == 3);
    check ("live-write bars: one clip sounds on every beat",
           rig.clipsAt (*rig.bass, 1.0) == 1 && rig.clipsAt (*rig.bass, 3.0) == 1 && rig.clipsAt (*rig.bass, 6.0) == 1
               && rig.clipsAt (*rig.bass, 9.0) == 1 && rig.clipsAt (*rig.bass, 11.0) == 1);

    add (8.0, 4.0);
    check ("live-write bars: a folder that is covered completely goes quiet",
           rig.clipsAt (*rig.bass, 9.0) == 1 && rig.clipsAt (*rig.bass, 11.0) == 1);

    for (int i = 0; i < 2; ++i)
        edit.getUndoManager().undo();

    check ("live-write bars: undo gives both folders their bars back",
           rig.clipsAt (*rig.bass, 3.0) == 1 && rig.clipsAt (*rig.bass, 6.0) == 0 && rig.clipsAt (*rig.bass, 9.0) == 1);
}

} // namespace

void runLiveWriteSelfTests (const CheckFn& check)
{
    runPartChecks (check);
    runRequestChecks (check);
    runQueueChecks (check);
    runButtonChecks (check);
    runInterruptionChecks (check);
    runBandChecks (check);
    runSelfWritingChecks (check);
    runMeanwhileChecks (check);
    runSharedBarsChecks (check);
}

} // namespace kantus::tests
