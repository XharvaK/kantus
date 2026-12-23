#include "tests/LiveConvertSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/CommandService.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/McpToolCatalog.h"
#include "engine/ProjectController.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/MainComponent.h"
#include "ui/KomitesUiModel.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/KomitesPlayerEditorView.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

namespace te = tracktion;

constexpr double kSampleRate = 48000.0;
constexpr double kBpm = 120.0;

double midiToHz (double midi)
{
    return 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
}

bool writeWav (const juce::File& file, const juce::AudioBuffer<float>& buffer)
{
    file.deleteFile();

    auto fileStream = file.createOutputStream();

    if (fileStream == nullptr || ! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream (std::move (fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor (stream,
                                       juce::AudioFormatWriterOptions()
                                           .withSampleRate (kSampleRate)
                                           .withNumChannels (buffer.getNumChannels())
                                           .withBitsPerSample (32));

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

juce::AudioBuffer<float> makeBassLine()
{
    constexpr double lead = 0.2;
    const int pitches[] { 33, 36, 40, 43 }; // A1 C2 E2 G2
    const int samples = static_cast<int> (kSampleRate * 2.2);
    juce::AudioBuffer<float> buffer (2, samples);
    buffer.clear();

    for (int n = 0; n < 4; ++n)
    {
        const int start = static_cast<int> (kSampleRate * (lead + 0.5 * static_cast<double> (n)));
        const int length = static_cast<int> (kSampleRate * 0.46);
        const double hz = midiToHz (pitches[n]);
        double phase = 0.0;

        for (int k = 0; k < length && start + k < samples; ++k)
        {
            const double t = static_cast<double> (k) / kSampleRate;
            const double env = std::min (1.0, t / 0.003)
                               * std::min (1.0, (0.46 - t) / 0.05);
            phase += juce::MathConstants<double>::twoPi * hz / kSampleRate;
            const auto sample = static_cast<float> (0.3 * env
                                                    * (std::sin (phase)
                                                       + 0.4 * std::sin (2.0 * phase)
                                                       + 0.15 * std::sin (3.0 * phase)));
            buffer.setSample (0, start + k, sample);
            buffer.setSample (1, start + k, sample);
        }
    }

    return buffer;
}

juce::AudioBuffer<float> makeDrumHits()
{
    constexpr double lead = 0.15;
    const int samples = static_cast<int> (kSampleRate * 2.15);
    juce::AudioBuffer<float> buffer (2, samples);
    buffer.clear();
    juce::Random random (42);

    for (int n = 0; n < 4; ++n)
    {
        const int start = static_cast<int> (kSampleRate * (lead + 0.5 * static_cast<double> (n)));
        const bool kick = n % 2 == 0;
        const int length = static_cast<int> (kSampleRate * (kick ? 0.22 : 0.16));
        double phase = 0.0;

        for (int k = 0; k < length && start + k < samples; ++k)
        {
            const double t = static_cast<double> (k) / kSampleRate;
            float sample = 0.0f;

            if (kick)
            {
                const double hz = 45.0 + 110.0 * std::exp (-t * 22.0);
                phase += juce::MathConstants<double>::twoPi * hz / kSampleRate;
                sample = static_cast<float> (0.9 * std::exp (-t * 13.0) * std::sin (phase));
            }
            else
            {
                const double noise = static_cast<double> (random.nextFloat() * 2.0f - 1.0f);
                const double tone = std::sin (juce::MathConstants<double>::twoPi * 190.0 * t);
                sample = static_cast<float> (0.25 * std::exp (-t * 24.0) * (0.8 * noise + 0.5 * tone));
            }

            buffer.setSample (0, start + k, sample);
            buffer.setSample (1, start + k, sample);
        }
    }

    return buffer;
}

juce::File makeTempWav (const juce::String& name, const juce::AudioBuffer<float>& buffer)
{
    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("KantusLiveConvert_" + name + "_"
                                         + juce::String (juce::Time::currentTimeMillis())
                                         + ".wav");
    return writeWav (file, buffer) ? file : juce::File();
}

bool addTake (ProjectController& project, te::AudioTrack& track, const juce::File& file,
              double startBeat, double lengthBeats)
{
    ProjectController::TakeInfo info;
    info.name = "Take 1";
    info.audioFile = file;
    info.startBeat = startBeat;
    info.lengthBeats = lengthBeats;

    return project.addTakeToRegionFolder (track, {}, info,
                                          ProjectController::TakeFolderKind::audio,
                                          true, true)
        .isNotEmpty();
}

te::AudioTrack* findTrack (te::Edit& edit, const juce::String& id)
{
    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && track->itemID.toString() == id)
            return track;

    return nullptr;
}

std::vector<std::pair<double, int>> readMidiNotes (te::AudioTrack& track, double bpm)
{
    std::vector<std::pair<double, int>> notes;

    for (auto* clip : track.getClips())
        if (auto* midi = dynamic_cast<te::MidiClip*> (clip))
            for (auto* note : midi->getSequence().getNotes())
                notes.push_back ({ note->getStartBeat().inBeats() * 60.0 / bpm,
                                   note->getNoteNumber() });

    std::sort (notes.begin(), notes.end());
    return notes;
}

int trackIndex (te::Edit& edit, const te::AudioTrack& track)
{
    const auto tracks = te::getAudioTracks (edit);

    for (int i = 0; i < tracks.size(); ++i)
        if (tracks[i] == &track)
            return i;

    return -1;
}

bool waitFor (const std::function<bool()>& predicate, int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

    for (;;)
    {
        if (predicate())
            return true;

        if (juce::Time::getMillisecondCounter() >= deadline)
            return false;

        juce::Thread::sleep (2);
    }
}

} // namespace

void runLiveConvertSelfTests (AudioSession& session, const CheckFn& check)
{
    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();

    check ("live-convert setup: the session has a service and a controller",
           service != nullptr && controller != nullptr);

    if (service == nullptr || controller == nullptr)
        return;

    const double oldBpm = edit.tempoSequence.getTempo (0)->getBpm();
    session.setBpm (kBpm);

    // 1. modeForRole for every role and Auto.
    {
        const auto expect = [] (const juce::String& role, AudioToMidiMode mode, const CheckFn& check)
        {
            check ("live-convert role: '" + role + "' -> " + AudioToMidiEngine::modeLabel (mode),
                   KomitesController::modeForRole (role) == mode);
        };

        expect ("bass", AudioToMidiMode::bassMonophonic, check);
        expect ("drums", AudioToMidiMode::drumsPercussion, check);
        expect ("percussion", AudioToMidiMode::drumsPercussion, check);
        expect ("other", AudioToMidiMode::polyphonic, check);
        expect ("bass+drums", AudioToMidiMode::drumsPercussion, check);
        expect ("bass+other", AudioToMidiMode::polyphonic, check);
        expect ("drums+other", AudioToMidiMode::drumsPercussion, check);
        expect ("bass+drums+other", AudioToMidiMode::drumsPercussion, check);
        expect ("", AudioToMidiMode::melodyMonophonic, check);
        expect ("keys", AudioToMidiMode::polyphonic, check);
        expect ("guitar", AudioToMidiMode::polyphonic, check);
        expect ("strings", AudioToMidiMode::polyphonic, check);
        expect ("pads", AudioToMidiMode::polyphonic, check);
        expect ("brass", AudioToMidiMode::polyphonic, check);
        expect ("melody", AudioToMidiMode::melodyMonophonic, check);
        expect ("lead", AudioToMidiMode::melodyMonophonic, check);
        expect ("vocal", AudioToMidiMode::melodyMonophonic, check);
    }

    // 2. A bass take becomes a MIDI track right below the player.
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-convert bass: the player exists", player != nullptr);

        if (player != nullptr)
        {
            const auto wav = makeTempWav ("bass", makeBassLine());
            const bool took = wav.existsAsFile() && addTake (project, *player, wav, 0.0, 4.4);
            check ("live-convert bass: the take is added", took);

            undoManager.clearUndoHistory();

            juce::String error;
            juce::String midiTrackId;
            const bool converted = controller->takeToMidi (*player, nullptr, error, &midiTrackId);

            check ("live-convert bass: takeToMidi makes a MIDI track (" + error + ")",
                   converted && midiTrackId.isNotEmpty());

            auto* midiTrack = findTrack (edit, midiTrackId);

            check ("live-convert bass: the MIDI track is named after the player",
                   midiTrack != nullptr && midiTrack->getName() == player->getName() + " MIDI");

            check ("live-convert bass: the MIDI track sits right below the player",
                   midiTrack != nullptr && trackIndex (edit, *midiTrack) == trackIndex (edit, *player) + 1);

            if (midiTrack != nullptr)
            {
                const auto notes = readMidiNotes (*midiTrack, kBpm);
                const int expected[] { 33, 36, 40, 43 };
                bool pitchesOk = notes.size() == 4;
                bool timesOk = notes.size() == 4;

                for (int i = 0; pitchesOk && i < 4; ++i)
                    pitchesOk = notes[static_cast<std::size_t> (i)].second == expected[i];

                for (int i = 0; timesOk && i < 4; ++i)
                    timesOk = std::abs (notes[static_cast<std::size_t> (i)].first - (0.2 + 0.5 * i)) <= 0.02;

                check ("live-convert bass: four notes A1 C2 E2 G2 with the played timing ("
                           + juce::String (notes.size()) + " notes:"
                           + [&notes]
                             {
                                 juce::StringArray parts;
                                 for (const auto& [time, pitch] : notes)
                                     parts.add (juce::String (pitch) + "@" + juce::String (time, 3));
                                 return parts.joinIntoString (" ");
                             }()
                           + ")",
                       pitchesOk && timesOk);

                const bool undone = undoManager.undo();
                check ("live-convert bass: one undo step removes the MIDI track",
                       undone && findTrack (edit, midiTrackId) == nullptr
                           && findTrack (edit, player->itemID.toString()) != nullptr);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 3. Kick and snare land on the kit map's keys at the hit times.
    {
        auto* player = controller->createPlayer ("drums_funk");
        check ("live-convert drums: the player exists", player != nullptr);

        if (player != nullptr)
        {
            const auto wav = makeTempWav ("drums", makeDrumHits());
            const bool took = wav.existsAsFile() && addTake (project, *player, wav, 0.0, 4.3);
            check ("live-convert drums: the take is added", took);

            juce::String error;
            juce::String midiTrackId;
            const bool converted = controller->takeToMidi (*player, nullptr, error, &midiTrackId);
            check ("live-convert drums: takeToMidi makes a MIDI track (" + error + ")",
                   converted && midiTrackId.isNotEmpty());

            if (auto* midiTrack = findTrack (edit, midiTrackId))
            {
                const auto notes = readMidiNotes (*midiTrack, kBpm);
                const int expectedPitch[] { 36, 38, 36, 38 };

                bool ok = notes.size() >= 4;
                juce::StringArray heard;

                for (const auto& [time, pitch] : notes)
                    heard.add (juce::String (pitch) + "@" + juce::String (time, 3));

                for (int hit = 0; ok && hit < 4; ++hit)
                {
                    const double expectedTime = 0.15 + 0.5 * hit;
                    bool found = false;

                    for (const auto& [time, pitch] : notes)
                        if (pitch == expectedPitch[hit] && std::abs (time - expectedTime) <= 0.02)
                            found = true;

                    ok = found;
                }

                check ("live-convert drums: kick and snare at 36 and 38 on the hit times ("
                           + heard.joinIntoString (" ") + ")",
                       ok);
            }
            else
            {
                check ("live-convert drums: kick and snare at 36 and 38 on the hit times", false);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 4. The two error codes.
    {
        auto* player = controller->createPlayer ("bass_slap");
        juce::String error;
        const bool noTakes = player != nullptr
                             && ! controller->takeToMidi (*player, nullptr, error);
        check ("live-convert errors: a player without takes says no_takes",
               noTakes && error == "no_takes");

        auto* plain = project.addAudioTrack ("LC Plain");
        error.clear();
        const bool notPlayer = plain != nullptr
                               && ! controller->takeToMidi (*plain, nullptr, error);
        check ("live-convert errors: an audio track says not_a_player",
               notPlayer && error == "not_a_player");

        if (player != nullptr)
            project.deleteTrack (*player);

        if (plain != nullptr)
            project.deleteTrack (*plain);
    }

    // 5. Freeze takes a live player off live; it cannot go live frozen; undo unfreezes.
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-convert freeze: the player exists", player != nullptr);

        if (player != nullptr)
        {
            const auto wav = makeTempWav ("freeze", makeBassLine());
            const bool took = wav.existsAsFile() && addTake (project, *player, wav, 0.0, 4.0);
            check ("live-convert freeze: the take is added", took);

            const auto trackId = player->itemID.toString();
            juce::String openError;
            const bool channels = service->startWithChannelsOnlyForTesting (openError);

            FakeKomitesEngine fake;
            bool ready = false;

            if (channels)
            {
                if (auto* client = service->getClient())
                {
                    juce::String fakeError;
                    FakeKomitesEngine::Options options;
                    const bool started = fake.start (client->getMappingName(), client->getEventName(),
                                                     client->getPipeName(), options, fakeError);

                    if (started)
                        ready = waitFor ([service]
                        {
                            service->tickForTesting();
                            return service->getStatus().state == KomitesEngineService::State::ready;
                        }, 3000);
                }
            }

            service->setDeviceFormat (kSampleRate, 512);
            project.setTrackMonitoring (*player, true);
            service->setWantsLive (trackId, true);

            const bool wentLive = waitFor ([service, trackId]
            {
                service->tickForTesting();
                return service->getLiveState (trackId) == KomitesEngineService::PlayerLiveState::live;
            }, 2000);

            const auto before = service->getLiveState (trackId);
            check ("live-convert freeze: the player is live before freezing (channels="
                       + juce::String (channels ? 1 : 0) + ", ready=" + juce::String (ready ? 1 : 0)
                       + ", wentLive=" + juce::String (wentLive ? 1 : 0)
                       + ", state=" + juce::String (static_cast<int> (before)) + ")",
                   ready && wentLive && before == KomitesEngineService::PlayerLiveState::live);

            auto freezeArgs = juce::var (new juce::DynamicObject());
            freezeArgs.getDynamicObject()->setProperty ("trackId", trackId);
            freezeArgs.getDynamicObject()->setProperty ("on", true);
            auto reply = controller->applyCommand ("live.freeze", freezeArgs);
            auto* replyObject = reply.getDynamicObject();

            check ("live-convert freeze: live.freeze freezes the player",
                   replyObject != nullptr && (bool) replyObject->getProperty ("ok")
                       && FreezeController::isFrozen (*player));

            service->tickForTesting();
            check ("live-convert freeze: the live player goes off live first",
                   service->getLiveState (trackId) != KomitesEngineService::PlayerLiveState::live);

            auto liveArgs = juce::var (new juce::DynamicObject());
            liveArgs.getDynamicObject()->setProperty ("trackId", trackId);
            liveArgs.getDynamicObject()->setProperty ("live", true);
            auto liveReply = controller->applyCommand ("live.set", liveArgs);
            auto* liveObject = liveReply.getDynamicObject();

            check ("live-convert freeze: live.set live:true fails with frozen",
                   liveObject != nullptr && ! (bool) liveObject->getProperty ("ok")
                       && liveObject->getProperty ("error").toString() == "frozen");

            const bool undone = undoManager.undo();
            check ("live-convert freeze: undo unfreezes the player",
                   undone && ! FreezeController::isFrozen (*player));

            reply = controller->applyCommand ("live.freeze", freezeArgs);
            service->setWantsLive (trackId, true);
            service->tickForTesting();

            auto status = controller->applyCommand ("live.status", juce::var());
            auto* statusObject = status.getDynamicObject();
            auto* players = statusObject != nullptr ? statusObject->getProperty ("players").getArray()
                                                    : nullptr;
            bool frozenReported = false;

            if (players != nullptr)
                for (const auto& entry : *players)
                    if (auto* playerObject = entry.getDynamicObject())
                        if (playerObject->getProperty ("trackId").toString() == trackId)
                            frozenReported = (bool) playerObject->getProperty ("frozen");

            check ("live-convert freeze: live.status reports frozen",
                   frozenReported && FreezeController::isFrozen (*player));

            undoManager.undo();
            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 6. The dock: Convert and Freeze.
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-convert dock: the player exists", player != nullptr);

        if (player != nullptr)
        {
            NormaLookAndFeel laf;
            KomitesPlayerEditorView view (session, *player, laf);
            view.setSize (1400, 340);
            view.refreshForTesting();

            check ("live-convert dock: Convert is disabled without takes",
                   ! view.isConvertEnabledForTesting()
                       && view.getConvertTooltipForTesting() == "Let it write a part, or keep a take, first");

            const auto wav = makeTempWav ("dock", makeBassLine());
            const bool took = wav.existsAsFile() && addTake (project, *player, wav, 0.0, 4.0);
            view.refreshForTesting();

            check ("live-convert dock: Convert is enabled after a take",
                   took && view.isConvertEnabledForTesting());

            juce::StringArray notices;
            view.onNotice = [&notices] (const juce::String& message) { notices.add (message); };

            juce::String error;
            const bool converted = view.clickConvertForTesting (error);
            check ("live-convert dock: Convert runs takeToMidi and shows the notice",
                   converted && error.isEmpty() && ! notices.isEmpty()
                       && notices[0].startsWith ("Made ")
                       && notices[0].contains (" notes from take 1:")
                       && notices[0].endsWith (" notes"));

            view.refreshForTesting();
            const auto setFrozen = [controller, player] (bool on)
            {
                auto* args = new juce::DynamicObject();
                args->setProperty ("trackId", player->itemID.toString());
                args->setProperty ("on", on);
                controller->applyCommand ("live.freeze", juce::var (args));
            };
            setFrozen (true);
            view.refreshForTesting();

            check ("live-convert dock: a frozen player cannot write",
                   FreezeController::isFrozen (*player) && ! view.isWriteEnabledForTesting());

            komites::ui::TrackFacts frozenFacts;
            frozenFacts.frozen = true;
            const auto frozenBadge = komites::ui::trackStateFor (frozenFacts);

            check ("live-convert dock: Freeze disables Live with its tooltip",
                   ! view.isLiveEnabledForTesting()
                       && view.getLiveTooltipForTesting() == "Frozen. Unfreeze it to play live"
                       && view.getHeaderStateTextForTesting() == frozenBadge.full()
                       && frozenBadge.text == "Frozen");

            setFrozen (false);
            view.refreshForTesting();

            check ("live-convert dock: unfreezing enables Live again",
                   view.isLiveEnabledForTesting()
                       && view.getHeaderStateTextForTesting() != "Frozen");

            undoManager.undo();
            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 7. live.toMidi and live.freeze through CommandService, and the tool lists them.
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-convert commands: the player exists", player != nullptr);

        if (player != nullptr)
        {
            const auto wav = makeTempWav ("commands", makeBassLine());
            const bool took = wav.existsAsFile() && addTake (project, *player, wav, 0.0, 4.0);
            check ("live-convert commands: the take is added", took);

            CommandService commands (session);
            auto args = juce::var (new juce::DynamicObject());
            args.getDynamicObject()->setProperty ("trackId", player->itemID.toString());

            auto converted = commands.execute ("live.toMidi", args);
            auto* convertedObject = converted.readback.getDynamicObject();

            check ("live-convert commands: live.toMidi returns the track, notes and mode",
                   converted.status == "applied" && convertedObject != nullptr
                       && convertedObject->getProperty ("midiTrackId").toString().isNotEmpty()
                       && (int) convertedObject->getProperty ("noteCount") == 4
                       && convertedObject->getProperty ("mode").toString() == "bass");

            auto freezeOn = juce::var (new juce::DynamicObject());
            freezeOn.getDynamicObject()->setProperty ("trackId", player->itemID.toString());
            freezeOn.getDynamicObject()->setProperty ("on", true);
            auto frozen = commands.execute ("live.freeze", freezeOn);

            check ("live-convert commands: live.freeze on freezes the player",
                   frozen.status == "applied" && FreezeController::isFrozen (*player));

            auto freezeOff = juce::var (new juce::DynamicObject());
            freezeOff.getDynamicObject()->setProperty ("trackId", player->itemID.toString());
            freezeOff.getDynamicObject()->setProperty ("on", false);
            auto unfrozen = commands.execute ("live.freeze", freezeOff);

            check ("live-convert commands: live.freeze off unfreezes the player",
                   unfrozen.status == "applied" && ! FreezeController::isFrozen (*player));

            const auto* tool = mcp::findTool ("kantus.live");
            check ("live-convert commands: the kantus.live tool lists live.toMidi and live.freeze",
                   tool != nullptr && tool->ops.contains ("live.toMidi")
                       && tool->ops.contains ("live.freeze"));

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 8. In the main window the tab's Freeze renders in the background: the click returns at
    //    once with the player off live, and the freeze lands later with a notice.
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-convert background freeze: the player exists", player != nullptr);

        if (player != nullptr)
        {
            const auto wav = makeTempWav ("freeze-bg", makeBassLine());
            const bool took = wav.existsAsFile() && addTake (project, *player, wav, 0.0, 4.0);
            project.setTrackMonitoring (*player, true);

            MainComponent mainView (session);
            mainView.setHeadlessDialogMode (true);
            mainView.setSize (1600, 1000);
            auto* arrange = mainView.getArrangeViewForTest(); // the track menu's Freeze Track
            if (arrange != nullptr && arrange->onFreezeRequested)
                arrange->onFreezeRequested (*player, true);
            const bool changedAtOnce = FreezeController::isFrozen (*player);
            const bool offLive = ! project.isTrackMonitoring (*player);

            const bool frozen = waitFor ([player]
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
                return FreezeController::isFrozen (*player);
            }, 10000);

            check ("live-convert background freeze: the click returns before the render, off live"
                   " (took=" + juce::String (took ? 1 : 0) + ")",
                   took && arrange != nullptr && ! changedAtOnce && offLive);
            check ("live-convert background freeze: the freeze lands and says so",
                   frozen && mainView.getLastNoticeForTest() == player->getName() + " is frozen now.");

            FreezeController (edit).unfreezeTrack (*player);
            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    session.setBpm (oldBpm);
    session.flushPendingDocumentChanges();
}

} // namespace kantus::tests
