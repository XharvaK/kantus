#include "tests/LiveImitateSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioImitation.h"
#include "engine/AudioSession.h"
#include "engine/AurisRequests.h"
#include "engine/GeneralMidi.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/LandingGate.h"
#include "engine/PlayAsQueue.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/HumToBandDialog.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/PlayPartsWindow.h"
#include "ui/TimeLeft.h"
#include "ui/RecordingDialog.h"
#include "ui/TrackColours.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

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
                   .getChildFile ("KantusLiveImitate_" + juce::Uuid().toString()))
    {
        dir.createDirectory();
    }

    ~TempFolder() { dir.deleteRecursively(); }

    juce::File dir;
};

/** Runs the service and the message loop until it is true. */
bool waitFor (Service& service, const std::function<bool()>& predicate, int timeoutMs = 5000)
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

/** A held tone (a hum) or short decaying noise bursts (a beatbox). */
juce::AudioBuffer<float> makeRecording (bool hits, double seconds)
{
    juce::AudioBuffer<float> audio (1, (int) (seconds * kRate));
    juce::Random random (7);

    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const double t = i / kRate;
        const double sinceHit = std::fmod (t, 0.25);
        const auto value = hits ? (random.nextFloat() * 2.0f - 1.0f) * (float) std::exp (-sinceHit * 60.0)
                                : (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * t);
        audio.setSample (0, i, 0.4f * value);
    }

    return audio;
}

bool writeWav (const juce::File& file, const juce::AudioBuffer<float>& audio)
{
    std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                   .withSampleRate (kRate)
                                                   .withNumChannels (audio.getNumChannels())
                                                   .withBitsPerSample (24));
    return writer != nullptr && writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
}

float rmsOfFile (const juce::File& file)
{
    juce::WavAudioFormat wav;
    auto stream = file.createInputStream();

    if (stream == nullptr)
        return 0.0f;

    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (stream.release(), true));

    if (reader == nullptr)
        return 0.0f;

    juce::AudioBuffer<float> audio (1, (int) reader->lengthInSamples);
    reader->read (&audio, 0, audio.getNumSamples(), 0, true, false);
    return audio.getRMSLevel (0, 0, audio.getNumSamples());
}

/** A session whose service talks to a fake engine, with one recording at one second. */
struct Rig
{
    explicit Rig (bool hits = false, FakeKomitesEngine::Options options = {})
        : service (*session.getKomitesService())
    {
        juce::String error;
        ready = service.startWithChannelsOnlyForTesting (error) && service.getClient() != nullptr
                && fake.start (service.getClient()->getMappingName(), service.getClient()->getEventName(),
                               service.getClient()->getPipeName(), options, error)
                && waitFor (service, [this] { return service.getStatus().state == Service::State::ready; });

        const auto wav = folder.dir.getChildFile ("recording.wav");
        track = session.getProjectController().addAudioTrack ("Idea");

        if (track != nullptr && writeWav (wav, makeRecording (hits, 2.0)))
            clip = dynamic_cast<te::WaveAudioClip*> (session.getProjectController().importAudioFile (*track, wav, 2.0));

        ready = ready && clip != nullptr;
    }

    ~Rig()
    {
        service.stopEngine();
        fake.stop();
    }

    te::AudioTrack* trackAfterSource() const
    {
        const auto tracks = te::getAudioTracks (session.getEdit());
        const int index = tracks.indexOf (track);
        return index >= 0 ? tracks[index + 1] : nullptr;
    }

    int numTracks() const { return te::getAudioTracks (session.getEdit()).size(); }

    TempFolder folder;
    mutable AudioSession session { false };
    Service& service;
    FakeKomitesEngine fake;
    te::AudioTrack* track = nullptr;
    te::WaveAudioClip* clip = nullptr;
    bool ready = false;
};

Service::Imitation makeJob (const Rig& rig)
{
    Service::Imitation job;
    job.recording = rig.folder.dir.getChildFile ("recording.wav");
    job.result = rig.folder.dir.getChildFile ("result.wav");
    job.prompt = "tight funk drum kit";
    job.role = "drums";
    job.pull = { 6.0f, 2.0f };
    job.styleAmount = 3.0f;
    job.seed = 4;
    return job;
}

void runServiceChecks (const CheckFn& check)
{
    // The message, the progress and the answer.
    {
        Rig rig;
        check ("live-imitate service: the rig is ready", rig.ready);

        if (! rig.ready)
            return;

        double progress = -1.0;
        int answers = 0;
        juce::String error = "unset";
        const auto job = makeJob (rig);
        rig.service.startImitation (job, [&] (double p) { progress = p; },
                                    [&] (juce::String e) { ++answers; error = e; });
        const bool busy = rig.service.isRendering();
        const bool done = waitFor (rig.service, [&] { return answers > 0; });
        const auto seen = rig.fake.rendersSeen();
        const auto message = seen.isEmpty() ? juce::var() : seen[0];
        const auto* pull = message["pull"].getArray();

        check ("live-imitate service: one job answers once, without an error",
               busy && done && answers == 1 && error.isEmpty() && ! rig.service.isRendering());
        check ("live-imitate service: progress arrives", std::abs (progress - 0.5) < 1.0e-9);
        check ("live-imitate service: the engine gets the files, words, role, pull and seed",
               seen.size() == 1 && message["in"].toString() == job.recording.getFullPathName()
                   && message["out"].toString() == job.result.getFullPathName()
                   && message["text"].toString() == job.prompt && message["role"].toString() == "drums"
                   && pull != nullptr && pull->size() == 2 && (double) (*pull)[0] == 6.0 && (int) message["seed"] == 4
                   && ! message.hasProperty ("hits"));
        check ("live-imitate service: the result file is there", job.result.existsAsFile());
    }

    // Live players wait for the job and come back; cancelling tells the engine and answers nothing.
    {
        FakeKomitesEngine::Options options;
        options.rendersHang = true;
        Rig rig (false, options);
        auto* player = rig.session.getProjectController().addAudioTrack ("Player");

        if (! rig.ready || player == nullptr)
        {
            check ("live-imitate service: the waiting rig is ready", false);
            return;
        }

        player->state.setProperty (KomitesController::kPlayerProp, 1, nullptr);
        rig.service.syncEditPlugins();
        const auto id = player->itemID.toString();
        rig.session.getProjectController().setTrackMonitoring (*player, true); // the I button
        const bool liveBefore = waitFor (rig.service, [&]
        {
            return rig.service.getLiveState (id) == Service::PlayerLiveState::live;
        });

        int answers = 0;
        const auto render = rig.service.startImitation (makeJob (rig), {}, [&] (juce::String) { ++answers; });
        const bool sent = waitFor (rig.service, [&] { return rig.fake.rendersSeen().size() == 1; });
        check ("live-imitate service: a live player waits while the engine imitates",
               liveBefore && sent && rig.service.getLiveState (id) == Service::PlayerLiveState::waiting);

        rig.service.cancelRender (render);
        const bool told = waitFor (rig.service, [&] { return rig.fake.cancelledRendersSeen().size() == 1; });
        check ("live-imitate service: cancelling tells the engine and gives the voice back",
               told && answers == 0 && ! rig.service.isRendering()
                   && rig.service.getLiveState (id) == Service::PlayerLiveState::live);

        // The engine going away ends a job it had, with an error.
        juce::String error;
        rig.service.startImitation (makeJob (rig), {}, [&] (juce::String e) { ++answers; error = e; });
        waitFor (rig.service, [&] { return rig.fake.rendersSeen().size() == 2; });
        rig.service.stopEngine();
        check ("live-imitate service: a job dies with its engine and says so",
               answers == 1 && error.isNotEmpty() && ! rig.service.isRendering());
    }
}

void runWorkflowChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-imitate workflow: the rig is ready", false);
        return;
    }

    auto& project = rig.session.getProjectController();
    auto& edit = rig.session.getEdit();
    AudioImitation imitation (rig.session, rig.clip->itemID);
    AudioImitation::Settings settings;
    settings.source = AudioImitation::Source::melody;
    juce::String startError, error = "unset";
    int answers = 0;
    imitation.onFinished = [&] (juce::String e) { ++answers; error = e; };

    check ("live-imitate workflow: it asks for words before it starts",
           ! imitation.start (settings, startError) && startError.isNotEmpty() && ! imitation.isRunning());

    settings.prompt = "warm tenor saxophone, slow vibrato";
    startError.clear();
    const int before = rig.numTracks();
    const auto range = rig.clip->getEditTimeRange();
    const bool started = imitation.start (settings, startError);
    const bool finished = waitFor (rig.service, [&] { return answers == 1; });
    auto* made = rig.trackAfterSource();
    const auto folders = made != nullptr ? project.getTakeFolders (*made)
                                         : std::vector<ProjectController::TakeFolderInfo>();

    check ("live-imitate workflow: the take lands on a new track right under the recording",
           started && finished && error.isEmpty() && rig.numTracks() == before + 1 && made != nullptr
               && made->getName() == "Warm tenor saxophone" && folders.size() == 1 && folders[0].takes.size() == 1);

    if (folders.empty() || folders[0].takes.empty())
        return;

    const auto take = folders[0].takes[0];
    auto* placed = made->getClips().isEmpty() ? nullptr : made->getClips().getFirst();
    check ("live-imitate workflow: it sits exactly where the recording is",
           placed != nullptr
               && std::abs ((placed->getEditTimeRange().getStart() - range.getStart()).inSeconds()) < 1.0e-3
               && std::abs ((placed->getEditTimeRange().getEnd() - range.getEnd()).inSeconds()) < 1.0e-3);
    check ("live-imitate workflow: it is as loud as the recording",
           std::abs (rmsOfFile (take.audioFile) - rmsOfFile (rig.folder.dir.getChildFile ("recording.wav"))) < 0.005f);
    check ("live-imitate workflow: the recording is muted", rig.clip->isMuted());

    edit.getUndoManager().undo();
    check ("live-imitate workflow: one undo takes it all back",
           rig.numTracks() == before && ! rig.clip->isMuted());
    edit.getUndoManager().redo();
    check ("live-imitate workflow: redo brings it back", rig.numTracks() == before + 1 && rig.clip->isMuted());

    imitation.start (settings, startError);
    waitFor (rig.service, [&] { return answers == 2; });
    made = rig.trackAfterSource();
    const auto again = made != nullptr ? project.getTakeFolders (*made)
                                       : std::vector<ProjectController::TakeFolderInfo>();
    const auto seen = rig.fake.rendersSeen();
    check ("live-imitate workflow: trying again adds a take to the same track",
           error.isEmpty() && rig.numTracks() == before + 1 && again.size() == 1 && again[0].takes.size() == 2
               && imitation.getTakeCount() == 2);
    check ("live-imitate workflow: each try has its own seed",
           seen.size() == 2 && (int) seen[0]["seed"] != (int) seen[1]["seed"]);

    // It waits for a drag, and is held where it would take a Redo.
    for (int i = 0; i < 20; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    undo::clearHistory (edit);
    undo::beginTransaction (edit, "Rename");
    rig.track->setName ("Renamed");
    bool dragging = true;
    LandingGate::isDraggingForTest = [&dragging] { return dragging; };
    imitation.start (settings, startError);
    const bool rendered = waitFor (rig.service, [&] { return rig.fake.rendersSeen().size() == 3 && ! rig.service.isRendering(); });
    const auto settle = [&] (int ms)
    {
        const auto until = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
        waitFor (rig.service, [until] { return juce::Time::getMillisecondCounter() >= until; });
    };
    settle (400);
    const bool waited = answers == 2 && imitation.isRunning() && ! imitation.isHeld();
    edit.getUndoManager().undo();
    dragging = false;
    settle (400);
    check ("live-imitate workflow: it waits for a drag, then for your Redo",
           rendered && waited && answers == 2 && imitation.isHeld() && edit.getUndoManager().canRedo());
    imitation.land();
    made = rig.trackAfterSource();
    check ("live-imitate workflow: and lands when you say so",
           answers == 3 && error.isEmpty() && made != nullptr && project.getTakeFolders (*made)[0].takes.size() == 3);
    LandingGate::isDraggingForTest = nullptr;

    // Stopping at any point leaves the project alone.
    imitation.start (settings, startError);
    imitation.cancel();
    imitation.start (settings, startError);
    waitFor (rig.service, [&] { return rig.service.isRendering(); });
    imitation.cancel();
    for (int i = 0; i < 20; ++i)
    {
        rig.service.tickForTesting();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    }
    made = rig.trackAfterSource();
    check ("live-imitate workflow: a stopped one adds nothing",
           answers == 3 && ! imitation.isRunning() && made != nullptr
               && project.getTakeFolders (*made)[0].takes.size() == 3);

    // Deleted while it is being read: no crash, and it says so.
    {
        auto* second = project.importAudioFile (*rig.track, rig.folder.dir.getChildFile ("recording.wav"), 20.0);
        check ("live-imitate workflow: a second recording is there", second != nullptr);
        AudioImitation reading (rig.session, second->itemID);
        juce::String said;
        reading.onFinished = [&said] (juce::String e) { said = e; };
        reading.start (settings, startError);
        second->removeFromParent();
        waitFor (rig.service, [&] { return said.isNotEmpty(); });
        check ("live-imitate workflow: a recording deleted while it is read ends it with a reason", said.isNotEmpty());
    }

    // Gone clip.
    const auto clipId = rig.clip->itemID;
    rig.clip->removeFromParent();
    AudioImitation orphan (rig.session, clipId);
    startError.clear();
    check ("live-imitate workflow: a deleted recording is refused",
           ! orphan.start (settings, startError) && startError.isNotEmpty());
}

/** A generated kit is a few spikes over quiet hits: the spikes must not hold its level down. */
void runLevelChecks (const CheckFn& check)
{
    juce::AudioBuffer<float> kit (2, (int) (4.0 * kRate));
    juce::Random random (5);
    kit.clear();

    for (int hit = 0; hit < 16; ++hit)
        for (int i = 0; i < 4800; ++i)
        {
            const float body = 0.06f * (random.nextFloat() * 2.0f - 1.0f) * (float) std::exp (-i / 1500.0);
            const float spike = i < 12 ? (hit % 4 == 0 ? 0.9f : 0.45f) : 0.0f;
            for (int channel = 0; channel < 2; ++channel)
                kit.setSample (channel, hit * 12000 + i, spike + body);
        }

    auto soft = kit;
    const float target = 4.0f * rmsOf (kit); // 12 dB up: the spikes alone would reach 3.6
    AudioImitation::matchLevel (kit, target, kRate);
    float bodyBefore = 0.0f, bodyAfter = 0.0f;

    for (int i = 11000; i < 12000; ++i) // just before a hit: not yet held
    {
        bodyBefore += std::abs (soft.getSample (0, 24000 + 4000 + i - 11000));
        bodyAfter += std::abs (kit.getSample (0, 24000 + 4000 + i - 11000));
    }

    check ("live-imitate level: a spiky kit gets its level, its peaks stay under -1 dBFS ("
               + juce::String (bodyAfter / juce::jmax (1.0e-9f, bodyBefore), 2) + "x)",
           kit.getMagnitude (0, kit.getNumSamples()) <= 0.8911f && bodyAfter > 2.6f * bodyBefore);

    juce::AudioBuffer<float> tone (2, 48000);
    for (int i = 0; i < 48000; ++i)
        for (int channel = 0; channel < 2; ++channel)
            tone.setSample (channel, i, 0.5f * (float) std::sin (0.05 * i));
    const auto before = tone;
    AudioImitation::matchLevel (tone, 0.5f * rmsOf (before), kRate);
    float apart = 0.0f;
    for (int i = 0; i < 48000; ++i)
        apart = juce::jmax (apart, std::abs (tone.getSample (0, i) - 0.5f * before.getSample (0, i)));
    check ("live-imitate level: with room to spare it is plain gain", apart < 1.0e-5f);
}

void runChoiceChecks (const CheckFn& check)
{
    using Source = AudioImitation::Source;
    check ("live-imitate choice: a held tone is a melody",
           AudioImitation::suggestSource (makeRecording (false, 3.0), kRate) == Source::melody);
    check ("live-imitate choice: short bursts are a beatbox",
           AudioImitation::suggestSource (makeRecording (true, 3.0), kRate) == Source::beatbox);

    bool rises = true;

    for (const auto source : { Source::beatbox, Source::melody })
    {
        const auto loose = AudioImitation::pullFor (source, 0.0f), close = AudioImitation::pullFor (source, 1.0f);
        rises = rises && loose.size() == close.size() && loose[0] > 0.0f && close[0] > loose[0];
    }

    check ("live-imitate choice: closer pulls harder, and looser still follows", rises);

    const auto middle = AudioImitation::pullFor (Source::melody, 0.5f);
    const auto between = AudioImitation::pullFor (Source::melody, 0.75f);
    check ("live-imitate choice: the middle is the measured setting, and it blends from there",
           middle == juce::Array<float> { 6.0f, 5.0f, 3.0f, 0.0f } && std::abs (between[0] - 9.0f) < 1.0e-4f);
}

void runWindowChecks (const CheckFn& check)
{
    using Section = RecordingDialog::Section;
    Rig rig (true);

    if (! rig.ready)
    {
        check ("live-imitate window: the rig is ready", false);
        return;
    }

    MainComponent view (rig.session);
    view.setHeadlessDialogMode (true);
    view.setSize (1600, 1000);

    view.openRecordingWindow (rig.clip, false);
    auto* dialog = view.getRecordingDialogForTest();
    check ("live-imitate window: it opens on Generated Audio, with the MIDI section not built yet",
           dialog != nullptr && dialog->getSection() == Section::generatedAudio && dialog->getMidiPanel() == nullptr);

    if (dialog == nullptr)
        return;

    auto& panel = dialog->getGeneratedPanel();
    check ("live-imitate window: hits preselect the beatbox with a drum sound",
           panel.getSettings().source == AudioImitation::Source::beatbox
               && panel.getSettings().prompt == AudioImitation::defaultPrompt (AudioImitation::Source::beatbox)
               && panel.getSettings().muteRecording);

    panel.setSourceForTest (AudioImitation::Source::melody);
    const bool swapped = panel.getSettings().prompt == AudioImitation::defaultPrompt (AudioImitation::Source::melody);
    panel.setPrompt ("a choir of angry kazoos");
    panel.setSourceForTest (AudioImitation::Source::beatbox);
    check ("live-imitate window: changing the kind swaps a suggestion but keeps your own words",
           swapped && panel.getSettings().prompt == "a choir of angry kazoos");

    const int before = rig.numTracks();
    panel.pressGenerateForTest();
    const bool ran = panel.getImitation().isRunning();
    waitFor (rig.service, [&] { return ! panel.getImitation().isRunning(); });
    const auto sent = rig.fake.rendersSeen();
    const auto* hits = sent.isEmpty() ? nullptr : sent[0]["hits"].getArray();
    check ("live-imitate window: a beatbox goes to the engine with its hits written down",
           hits != nullptr && hits->size() >= 6 && hits->size() <= 10 && (*hits)[0].size() == 3
               && sent[0]["role"].toString() == "drums");
    check ("live-imitate window: Generate makes the track and the button becomes Try Again",
           ran && rig.numTracks() == before + 1 && panel.getGenerateTextForTest() == "Try again"
               && panel.getStatusTextForTest().startsWith ("Done"));

    auto* made = rig.trackAfterSource();
    const NormaLookAndFeel laf;
    const auto& daw = laf.daw();
    check ("live-imitate window: the new track and its take are selected, in Magenta's colour",
           made != nullptr && view.getArrangeViewForTest() != nullptr
               && view.getArrangeViewForTest()->getSelectedTakeFolderTrackId() == made->itemID
               && view.getArrangeViewForTest()->hasSelectedTakeFolder()
               && ! view.getArrangeViewForTest()->hasSelectedClips()
               && trackAccentColour (*made, daw) == daw.track_player
               && trackAccentColour (*rig.track, daw) == daw.track_audio);

    dialog->showSection (Section::midi);
    auto* midi = dialog->getMidiPanel();
    check ("live-imitate window: the second section is Audio to MIDI alone",
           midi != nullptr && midi->isVisible() && ! midi->isSketchMode() && midi->isFineTuneOpen() && ! panel.isVisible());
    dialog->showSection (Section::generatedAudio);
    check ("live-imitate window: switching back keeps the MIDI section's work",
           panel.isVisible() && dialog->getMidiPanel() == midi && ! midi->isVisible());

    view.openRecordingWindow (rig.clip, true, AudioToMidiMode::bassMonophonic);
    dialog = view.getRecordingDialogForTest();
    check ("live-imitate window: the MIDI menu opens it on the MIDI section",
           dialog != nullptr && dialog->getSection() == Section::midi && dialog->getMidiPanel() != nullptr);

    view.openSongSketchWindow (rig.clip);
    auto* sketch = view.getHumToBandDialogForTest();
    check ("live-imitate window: a band from a recording is Song Sketch, in a window of its own",
           sketch != nullptr && view.getRecordingDialogForTest() == nullptr
               && sketch->isSketchMode() && sketch->getCreateButtonTextForTest() == "Make the song");
}

/** Notes on a track, one step a beat, played by the built-in synth. Without a track they get a new one. */
te::MidiClip* addPart (Rig& rig, const juce::String& name, int preset, const std::vector<std::vector<int>>& steps,
                       double startBeat = 4.0, te::AudioTrack* track = nullptr)
{
    auto& edit = rig.session.getEdit();
    const bool isNew = track == nullptr;
    if (isNew)
        track = rig.session.getProjectController().addMidiTrack (name);
    const auto beats = [&] (double beat) { return edit.tempoSequence.toTime (te::BeatPosition::fromBeats (beat)); };
    auto clip = track->insertMIDIClip (name, { beats (startBeat), beats (startBeat + (double) steps.size()) }, nullptr);

    for (std::size_t step = 0; step < steps.size(); ++step)
        for (const int pitch : steps[step])
            clip->getSequence().addNote (pitch, te::BeatPosition::fromBeats ((double) step), te::BeatDuration::fromBeats (0.5),
                                         60 + 10 * (int) (step % 4), 0, nullptr);

    if (isNew)
    {
        auto plugin = edit.getPluginCache().createNewPlugin (StarterInstrumentPlugin::create());
        track->pluginList.insertPlugin (plugin, 0, nullptr);
        if (auto* synth = dynamic_cast<StarterInstrumentPlugin*> (plugin.get()))
            synth->setPreset (preset);
    }

    return clip.get();
}

int presetNamed (const juce::String& word)
{
    const auto names = StarterInstrumentPlugin::getPresetNames();
    for (int i = 0; i < names.size(); ++i)
        if (names[i].containsIgnoreCase (word))
            return i;
    return -1;
}

/** A whole MIDI file becomes a band: every part on a new track, and one Undo for all of it. */
void runPartsChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-imitate parts: the rig is ready", false);
        return;
    }

    auto& project = rig.session.getProjectController();
    auto& edit = rig.session.getEdit();
    for (auto* track : te::getAudioTracks (edit)) // the starter song has notes of its own
        if (track != rig.track)
            edit.deleteTrack (track);

    auto* bass = addPart (rig, "Low End", presetNamed ("bass"), { { 36 }, { 36 }, { 43 }, { 41 } });
    auto* more = addPart (rig, "Low End 2", 0, { { 36 }, { 38 }, { 40 }, { 41 } }, 12.0, dynamic_cast<te::AudioTrack*> (bass->getTrack()));
    auto* beat = addPart (rig, "Beat", presetNamed ("drum"), { { 36, 42 }, { 42 }, { 38, 42 }, { 42 } });
    auto* keys = addPart (rig, "Keys", 0, { { 60, 64, 67 }, { 60, 64, 67 }, { 65, 69, 72 }, { 60, 64, 67 } });
    auto* quiet = addPart (rig, "Not Used", 0, { { 72 }, { 74 } });
    quiet->getTrack()->setMute (true);
    juce::ignoreUnused (more);

    MainComponent view (rig.session);
    view.setHeadlessDialogMode (true);
    view.setSize (1600, 1000);
    view.getCommandRegistry().invoke ("kantus.komites.playParts");
    auto* window = view.getPlayPartsWindowForTest();
    juce::StringArray listed;
    for (int part = 0; window != nullptr && part < window->getNumParts(); ++part)
        listed.add (window->getTickForTest (part).getButtonText() + (window->getTickForTest (part).getToggleState() ? "" : " (not)"));
    check ("live-imitate parts: the window lists every MIDI part, and leaves a muted track out: " + listed.joinIntoString (", "),
           window != nullptr && window->getNumParts() == 4 && window->getTickForTest (0).getToggleState()
               && window->getTickForTest (0).getButtonText() == "Low End" && ! window->getTickForTest (3).getToggleState());

    if (window == nullptr || window->getNumParts() != 4)
        return;

    check ("live-imitate parts: each says what it could be: " + window->getWordsForTest (0).getText() + " | "
               + window->getWordsForTest (1).getText() + " | " + window->getWordsForTest (2).getText(),
           window->getWordsForTest (0).getText().containsIgnoreCase ("bass")
               && window->getWordsForTest (1).getText() == AudioImitation::defaultPrompt (AudioImitation::Source::beatbox)
               && window->getWordsForTest (2).getText().isNotEmpty());

    const auto type = [&] (const juce::String& words) // a field tells of new words a moment later
    {
        window->getWordsForTest (2).setText (words, true);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
    };
    type ({});
    check ("live-imitate parts: a part without words can't be played: " + window->getStatusForTest(), ! window->getPlayButtonForTest().isEnabled());
    type ("grand piano");

    const int before = rig.numTracks();
    const auto done = [&] { return ! window->isRunning(); };
    window->play();
    check ("live-imitate parts: it runs, and the others wait", window->isRunning() && window->getStateForTest (2) == "Waiting");
    waitFor (rig.service, done, 20000);
    const auto sent = rig.fake.rendersSeen();
    check ("live-imitate parts: Magenta heard them one by one, each as its kind: " + window->getStatusForTest(),
           sent.size() == 4 && sent[0]["role"].toString() == "bass" && sent[1]["role"].toString() == "bass"
               && sent[2]["role"].toString() == "drums" && sent[2].hasProperty ("hits") && sent[3]["text"].toString() == "grand piano");
    const auto newTrackUnder = [&] (te::Clip* clip) -> te::AudioTrack*
    {
        const auto tracks = te::getAudioTracks (edit);
        const int index = tracks.indexOf (dynamic_cast<te::AudioTrack*> (clip->getTrack()));
        return index >= 0 ? tracks[index + 1] : nullptr;
    };
    auto* newBass = newTrackUnder (bass);
    check ("live-imitate parts: a part in two regions is one new track",
           rig.numTracks() == before + 3 && newBass != nullptr && project.getTakeFolders (*newBass).size() == 2);
    check ("live-imitate parts: the notes are silent now, and what was not ticked is as it was",
           bass->isMuted() && more->isMuted() && beat->isMuted() && keys->isMuted() && ! quiet->isMuted()
               && window->getStateForTest (0) == "Done" && window->getStateForTest (3).isEmpty() && window->getStatusForTest().startsWith ("Done"));

    view.getCommandRegistry().invoke ("kantus.edit.undo");
    check ("live-imitate parts: one Undo takes all of it back", rig.numTracks() == before && ! bass->isMuted() && ! beat->isMuted() && ! keys->isMuted());
    const auto says = [&] (const juce::String& state, const juce::String& button)
    {
        return [=] { return window->getStateForTest (0) == state && window->getPlayButtonForTest().getButtonText() == button; };
    };
    waitFor (rig.service, says ({}, "Play them"), 2000);
    check ("live-imitate parts: then the window no longer says Done: " + window->getStatusForTest(),
           says ({}, "Play them")() && window->getStatusForTest() == "Nothing has changed yet.");
    view.getCommandRegistry().invoke ("kantus.edit.redo");
    check ("live-imitate parts: and one Redo brings all of it back", rig.numTracks() == before + 3 && bass->isMuted() && keys->isMuted());
    waitFor (rig.service, says ("Done", "Try again"), 2000);
    check ("live-imitate parts: and the window says so: " + window->getStatusForTest(), says ("Done", "Try again")());

    // Again, only one of them.
    window->getTickForTest (0).setToggleState (false, juce::sendNotificationSync);
    window->getTickForTest (1).setToggleState (false, juce::sendNotificationSync);
    window->play();
    waitFor (rig.service, done, 20000);
    auto* piano = newTrackUnder (keys);
    check ("live-imitate parts: trying again adds a take to the one that is ticked: " + window->getStateForTest (2),
           rig.numTracks() == before + 3 && rig.fake.rendersSeen().size() == 5 && window->getStateForTest (2) == "Take 2"
               && piano != nullptr && project.getTakeFolders (*piano).size() == 1 && project.getTakeFolders (*piano)[0].takes.size() == 2);

    // One that can't be played says why, and the others go on.
    keys->removeFromParent();
    window->getTickForTest (1).setToggleState (true, juce::sendNotificationSync);
    window->play();
    waitFor (rig.service, done, 20000);
    check ("live-imitate parts: one that is gone is named, and the others go on: " + window->getStatusForTest(),
           window->getStateForTest (2) == "Not played" && window->getStateForTest (1) == "Take 2" && window->getStatusForTest().startsWith ("Keys: "));

    window->play();
    window->stop();
    check ("live-imitate parts: stopping stops: " + window->getStatusForTest(), ! window->isRunning() && window->getStatusForTest().startsWith ("Stopped"));

    // Closed in the middle, and another song.
    window->play();
    view.closeRecordingWindow();
    check ("live-imitate parts: closing it in the middle ends it", view.getPlayPartsWindowForTest() == nullptr);
    waitFor (rig.service, [&] { return ! rig.service.isRendering(); });
}

/** What Auris and the ask line do: "play the piano on a violin", in the background. */
void runPlayAsChecks (const CheckFn& check)
{
    const auto ask = [] (Rig& rig, te::Track* track, const juce::String& as, bool keepOriginal = false)
    {
        auto* args = new juce::DynamicObject();
        args->setProperty ("trackId", track->itemID.toString());
        args->setProperty ("as", as);
        args->setProperty ("keepOriginal", keepOriginal);
        return PlayAsQueue::applyCommand (rig.session, juce::var (args));
    };

    {
        Rig rig;

        if (! rig.ready)
        {
            check ("live-imitate play as: the rig is ready", false);
            return;
        }

        auto& queue = rig.session.getPlayAsQueue();
        auto& requests = rig.session.getAurisRequests();
        const auto idle = [&] { return queue.getParts().empty(); };
        undo::clearHistory (rig.session.getEdit());

        const int before = rig.numTracks(), id = requests.begin ("make my hum a saxophone");
        juce::var reply;
        {
            const AurisRequests::Step step (requests, id);
            reply = ask (rig, rig.track, "tenor saxophone, breathy");
        }
        requests.end();
        const auto waiting = requests.resultOf (id);
        check ("live-imitate play as: the answer comes at once and says how long the part is: " + juce::JSON::toString (reply, true),
               (bool) reply["ok"] && reply["as"].toString() == "Tenor saxophone" && std::abs ((double) reply["seconds"] - 2.0) < 0.1);
        check ("live-imitate play as: the request says what is on its way",
               waiting.has_value() && waiting->stillWriting.joinIntoString ("|") == "Idea as Tenor saxophone");
        const auto again = ask (rig, rig.track, "flute");
        check ("live-imitate play as: one at a time for a track: " + again["message"].toString(), ! (bool) again["ok"] && again["message"].toString().isNotEmpty());

        waitFor (rig.service, idle, 20000);
        auto* made = rig.trackAfterSource();
        const auto sent = rig.fake.rendersSeen();
        check ("live-imitate play as: the part lands on a new track under it, named after the instrument",
               rig.numTracks() == before + 1 && made != nullptr && made->getName() == "Tenor saxophone" && rig.clip->isMuted()
                   && sent.size() == 1 && sent[0]["role"].toString() == "other" && ! sent[0].hasProperty ("hits"));
        const auto result = requests.resultOf (id);
        check ("live-imitate play as: it belongs to the request, and one step takes it back",
               result.has_value() && result->state == AurisRequests::State::done && result->stillWriting.isEmpty() && requests.takeBack (id)
                   && rig.numTracks() == before && ! rig.clip->isMuted());

        ask (rig, rig.track, "tight drum kit", true);
        waitFor (rig.service, idle, 20000);
        check ("live-imitate play as: drums keep the hits, and the original can stay",
               rig.fake.rendersSeen().size() == 2 && rig.fake.rendersSeen()[1]["role"].toString() == "drums" && ! rig.clip->isMuted()
                   && rig.numTracks() == before + 1);

        ask (rig, rig.track, "flute");
        waitFor (rig.service, [&] { return ! queue.getParts().empty() && queue.getParts()[0].state == PlayAsQueue::State::playing; });
        queue.cancel (rig.track->itemID.toString());
        waitFor (rig.service, [&] { return ! rig.service.isRendering(); });
        check ("live-imitate play as: stopped, nothing is added", idle() && rig.numTracks() == before + 1);

        auto* empty = rig.session.getProjectController().addAudioTrack ("Empty");
        const auto nothing = ask (rig, empty, "flute");
        check ("live-imitate play as: an empty track has nothing to play: " + nothing["message"].toString(),
               ! (bool) nothing["ok"] && nothing["message"].toString() == "There is nothing to play on Empty yet.");
    }

    Rig rig;

    if (! rig.ready)
        return;

    auto& edit = rig.session.getEdit();
    auto& queue = rig.session.getPlayAsQueue();
    const auto idle = [&] { return queue.getParts().empty(); };
    auto* keys = addPart (rig, "Keys", 0, { { 60, 64, 67 }, { 60, 64, 67 }, { 65, 69, 72 }, { 60, 64, 67 } });
    auto* more = addPart (rig, "Keys 2", 0, { { 60 }, { 62 }, { 64 }, { 65 } }, 12.0, dynamic_cast<te::AudioTrack*> (keys->getTrack()));

    MainComponent view (rig.session);
    view.setHeadlessDialogMode (true);
    view.setSize (1600, 1000);
    undo::clearHistory (edit);
    const int before = rig.numTracks();
    edit.getTransport().play (false);
    ask (rig, keys->getTrack(), "violin");
    juce::MessageManager::getInstance()->runDispatchLoopUntil (250);
    check ("live-imitate play as: notes wait until the song stops, and the lane says so: " + (idle() ? juce::String ("nothing") : queue.describe (queue.getParts()[0])),
           ! idle() && queue.describe (queue.getParts()[0]) == "Starts when you stop" && queue.getStatus()[0]["waitsFor"].toString().isNotEmpty());
    edit.getTransport().stop (false, false);
    waitFor (rig.service, idle, 20000);
    const auto under = [&] (int places) -> te::AudioTrack*
    {
        const auto tracks = te::getAudioTracks (edit);
        return tracks[tracks.indexOf (dynamic_cast<te::AudioTrack*> (keys->getTrack())) + places];
    };
    check ("live-imitate play as: a part in two regions is one new track", rig.numTracks() == before + 1 && under (1)->getName() == "Violin"
                                                                               && rig.session.getProjectController().getTakeFolders (*under (1)).size() == 2
                                                                               && keys->isMuted() && more->isMuted());
    ask (rig, keys->getTrack(), "cello");
    waitFor (rig.service, idle, 20000);
    check ("live-imitate play as: a part that is silent now can be played on a second instrument: " + juce::JSON::toString (queue.getStatus(), true),
           rig.numTracks() == before + 2 && under (1)->getName() == "Cello" && under (2)->getName() == "Violin");
    view.getCommandRegistry().invoke ("kantus.edit.undo");
    check ("live-imitate play as: one Undo for each", rig.numTracks() == before + 1 && keys->isMuted() && under (1)->getName() == "Violin");
    view.getCommandRegistry().invoke ("kantus.edit.undo");
    check ("live-imitate play as: and the notes sound again", rig.numTracks() == before && ! keys->isMuted() && ! more->isMuted());

    // A held part: the user has stepped back since, and may want that again.
    ask (rig, keys->getTrack(), "flute");
    rig.session.getProjectController().renameTrack (*rig.track, "Other");
    undo::sealOpenTransaction (edit);
    rig.session.getProjectController().undo();
    const auto held = [&] { return ! idle() && queue.getParts()[0].state == PlayAsQueue::State::held; };
    waitFor (rig.service, held, 20000);
    check ("live-imitate play as: it waits rather than take Redo away", held() && rig.numTracks() == before && edit.getUndoManager().canRedo());
    queue.land (keys->getTrack()->itemID.toString());
    waitFor (rig.service, held, 1000);
    check ("live-imitate play as: added when asked to", rig.numTracks() == before + 1);
    queue.cancel (keys->getTrack()->itemID.toString());
}

/** A muted take is still muted when its folder makes the region anew. */
void runMutedTakeChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
        return;

    auto& project = rig.session.getProjectController();
    ProjectController::TakeInfo info;
    info.name = "One";
    info.audioFile = rig.folder.dir.getChildFile ("recording.wav");
    info.startBeat = 16.0;
    info.lengthBeats = 4.0;
    const auto folder = project.addTakeInPlace (*rig.track, info, ProjectController::TakeFolderKind::audio);
    const auto region = [&]() -> te::Clip*
    {
        for (auto* clip : rig.track->getClips())
            if (std::abs (clip->getStartBeat().inBeats() - 16.0) < 0.01)
                return clip;
        return nullptr;
    };
    region()->setMuted (true);
    project.applyQuickSwipeComp (*rig.track, folder, 0, 16.0, 20.0, true);
    check ("live-imitate takes: a muted take stays muted", region() != nullptr && region()->isMuted());
    info.name = "Two";
    project.addTakeInPlace (*rig.track, info, ProjectController::TakeFolderKind::audio);
    check ("live-imitate takes: and a new one sounds", region() != nullptr && ! region()->isMuted());
}

void runTimeLeftChecks (const CheckFn& check)
{
    TimeLeft left;
    const bool quiet = left.after (0.0, 1000.0).isEmpty() && left.after (0.01, 5000.0).isEmpty() && left.after (0.02, 7000.0).isEmpty();
    // A hundredth each second, so 100 seconds in all.
    juce::StringArray said;
    for (int second = 11; second <= 104; ++second)
        said.addIfNotAlreadyThere (left.after (0.01 * (second - 4), second * 1000.0));
    check ("live-imitate time left: it waits until it knows, then counts down: " + said.joinIntoString ("|"),
           quiet && said.joinIntoString ("|") == " About 2 minutes left.| About a minute left.| Less than a minute left.|");
    left.restart();
    check ("live-imitate time left: a new job starts without words", left.after (0.5, 200000.0).isEmpty());
}

/** Notes on a track of their own, from beat 4: Magenta plays them, by what they sound like now. */
void runNotesChecks (const CheckFn& check)
{
    Rig rig;

    if (! rig.ready)
    {
        check ("live-imitate notes: the rig is ready", false);
        return;
    }

    auto& edit = rig.session.getEdit();

    const int bassPreset = presetNamed ("bass"), drumPreset = presetNamed ("drum");
    check ("live-imitate notes: the built-in synth has a bass and a drum sound", bassPreset >= 0 && drumPreset >= 0);

    auto* bass = addPart (rig, "Low End", bassPreset, { { 36 }, { 36 }, { 43 }, { 41 } });
    auto* beat = addPart (rig, "Beat", drumPreset, { { 36, 42 }, { 42 }, { 38, 42 }, { 42 } });
    auto* keys = addPart (rig, "Keys", 0, { { 60, 64, 67 }, { 60, 64, 67 }, { 65, 69, 72 }, { 60, 64, 67 } });
    using Source = AudioImitation::Source;
    const auto low = AudioImitation::suggestFor (*bass), kit = AudioImitation::suggestFor (*beat), chords = AudioImitation::suggestFor (*keys);
    check ("live-imitate notes: a bass part asks for a bass", low.source == Source::melody && low.bass && ! low.chords
                                                                  && low.prompt.containsIgnoreCase ("bass"));
    check ("live-imitate notes: a drum part asks for a kit", kit.source == Source::beatbox && kit.prompt == AudioImitation::defaultPrompt (Source::beatbox));
    check ("live-imitate notes: chords ask for something that can play them", chords.chords && ! chords.bass && chords.prompt.isNotEmpty()
                                                                                  && ! chords.prompt.contains ("saxophone"));
    check ("live-imitate notes: one voice never gets chords",
           ! GeneralMidi::wordsForMagenta (56, true).contains ("trumpet") && GeneralMidi::wordsForMagenta (56, false).contains ("trumpet"));

    MainComponent view (rig.session);
    view.setHeadlessDialogMode (true);
    view.setSize (1600, 1000);
    view.openRecordingWindow (beat, true);
    auto* dialog = view.getRecordingDialogForTest();
    check ("live-imitate notes: the window has no notes section for notes, and starts on the drums",
           dialog != nullptr && dialog->getGeneratedPanel().isForNotes() && dialog->getMidiPanel() == nullptr
               && dialog->getSection() == RecordingDialog::Section::generatedAudio
               && dialog->getGeneratedPanel().getSettings().source == Source::beatbox);

    if (dialog == nullptr)
        return;

    auto& panel = dialog->getGeneratedPanel();
    const int before = rig.numTracks();
    panel.pressGenerateForTest();
    waitFor (rig.service, [&] { return ! panel.getImitation().isRunning(); });
    auto sent = rig.fake.rendersSeen();
    const auto* hits = sent.isEmpty() ? nullptr : sent[0]["hits"].getArray();
    const double secondsPerBeat = 60.0 / edit.tempoSequence.getTempo (0)->getBpm();
    check ("live-imitate notes: every note is a hit, at its own time",
           hits != nullptr && hits->size() == 6 && sent[0]["role"].toString() == "drums"
               && std::abs ((double) (*hits)[0][0]) < 1.0e-6 && std::abs ((double) (*hits)[2][0] - secondsPerBeat) < 1.0e-3
               && std::abs ((double) (*hits)[5][0] - 3.0 * secondsPerBeat) < 1.0e-3);
    check ("live-imitate notes: the take lands on a new track and the notes are silenced: " + panel.getStatusTextForTest(),
           rig.numTracks() == before + 1 && beat->isMuted() && panel.getStatusTextForTest().startsWith ("Done"));

    // The region is silent by now, and Magenta still knows what it sounded like.
    panel.pressGenerateForTest();
    waitFor (rig.service, [&] { return ! panel.getImitation().isRunning(); });
    sent = rig.fake.rendersSeen();
    check ("live-imitate notes: trying again hears the same part: " + panel.getStatusTextForTest(),
           sent.size() == 2 && sent[1]["in"].toString() == sent[0]["in"].toString() && panel.getImitation().getTakeCount() == 2
               && sent[1]["hits"].getArray() != nullptr && sent[1]["hits"].getArray()->size() == 6);

    beat->getSequence().addNote (46, te::BeatPosition::fromBeats (3.5), te::BeatDuration::fromBeats (0.25), 90, 0, nullptr);
    beat->setMuted (false);
    panel.pressGenerateForTest();
    waitFor (rig.service, [&] { return ! panel.getImitation().isRunning(); });
    sent = rig.fake.rendersSeen();
    check ("live-imitate notes: and a changed part anew",
           sent.size() == 3 && sent[2]["hits"].getArray() != nullptr && sent[2]["hits"].getArray()->size() == 7);

    view.openRecordingWindow (bass, false);
    dialog = view.getRecordingDialogForTest();
    if (dialog != nullptr)
    {
        auto& second = dialog->getGeneratedPanel();
        second.pressGenerateForTest();
        waitFor (rig.service, [&] { return ! second.getImitation().isRunning(); });
        sent = rig.fake.rendersSeen();
        check ("live-imitate notes: a bass is played as a bass, without hits",
               sent.size() == 4 && sent[3]["role"].toString() == "bass" && ! sent[3].hasProperty ("hits")
                   && sent[3]["text"].toString() == low.prompt);
    }
}

} // namespace

void runLiveImitateSelfTests (const CheckFn& check)
{
    runNotesChecks (check);
    runPartsChecks (check);
    runPlayAsChecks (check);
    runMutedTakeChecks (check);
    runServiceChecks (check);
    runWorkflowChecks (check);
    runLevelChecks (check);
    runTimeLeftChecks (check);
    runChoiceChecks (check);
    runWindowChecks (check);
}

} // namespace kantus::tests
