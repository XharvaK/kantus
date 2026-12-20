#include "tests/LiveWriteSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/MarkerController.h"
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
        ticks.between = juce::jmax (ticks.between, peak (beat + 4800, beat + 23520));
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
    check ("live-write queue: a player that is Tacet there says so instead of writing silence",
           ! rig.writer.write (*rig.keys, rig.place ("Verse"), error) && error.contains ("Tacet")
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
                      && view.getWriteAllTextForTesting() == "Write All Parts";
    view.clickWriteForTesting (0);
    const bool one = rig.writer.getNumParts() == 1 && view.getWriteButtonTextsForTesting()[0] != "Write"
                     && view.getWriteButtonTextsForTesting()[1] == "Write";
    view.clickWriteForTesting (0);
    check ("live-write buttons: Write starts a player's part and a second click stops it",
           idle && one && rig.writer.getNumParts() == 0 && view.getWriteButtonTextsForTesting()[0] == "Write");

    view.clickWriteAllForTesting();
    const bool both = rig.writer.getNumParts() == 2 && view.getWriteAllTextForTesting() == "Stop Writing";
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
    const bool named = tab.getWriteButtonTextForTesting() == "Write Verse";
    tab.clickWriteForTesting();
    const bool started = rig.writer.getStatus (rig.bass->itemID.toString(), rig.place ("Verse")).has_value()
                         && tab.getWriteButtonTextForTesting().contains ("Verse")
                         && tab.getWriteButtonTextForTesting() != "Write Verse";
    tab.clickWriteForTesting();
    check ("live-write buttons: the player's tab writes the section at the playhead, and stops",
           named && started && rig.writer.getNumParts() == 0 && tab.getWriteButtonTextForTesting() == "Write Verse");

    // "Writing 100 %" fits its button.
    const auto width = juce::GlyphArrangement::getStringWidth (laf.makeFont (norma::core::text::label), "Writing 100 %");
    check ("live-write buttons: the longest text fits (" + juce::String (width, 1) + " px)",
           width <= norma::core::space::s48 * 2.0f - 2.0f * norma::core::space::s4);
}

void runInterruptionChecks (const CheckFn& check)
{
    // A quiet click only where nothing rhythmic plays.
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
            check ("live-write heard: a band is heard as it is, without a click", read && same > 0.999);
        else
        {
            const auto ticks = findTicks (heard, rig.source, 7.9);
            check ("live-write heard: over a held chord a quiet click keeps the tempo (beats "
                       + juce::String (ticks.quietest, 3) + " to " + juce::String (ticks.loudest, 3)
                       + ", between " + juce::String (ticks.between, 4) + ")",
                   read && ticks.quietest > 0.04f && ticks.loudest > 0.08f && ticks.loudest < 0.2f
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
    runQueueChecks (check);
    runButtonChecks (check);
    runInterruptionChecks (check);
    runSharedBarsChecks (check);
}

} // namespace kantus::tests
