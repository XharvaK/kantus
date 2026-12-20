#include "tests/LiveGpuCheck.h"

#include "engine/AudioImitation.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesChordGuide.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"
#include "engine/PartWriter.h"
#include "engine/ProjectController.h"
#include "engine/UserSettingsStore.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

namespace te = tracktion;

bool writeFloatWav (const juce::File& file, const juce::AudioBuffer<float>& buffer,
                    double sampleRate)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();

    auto fileStream = std::make_unique<juce::FileOutputStream> (file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);

    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions{}
                             .withSampleRate (sampleRate)
                             .withNumChannels (juce::jmax (1, buffer.getNumChannels()))
                             .withBitsPerSample (32)
                             .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);

    auto writer = wav.createWriterFor (stream, options);

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

bool readBacking (const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (manager.createReaderFor (file));

    if (reader == nullptr)
        return false;

    if (reader->lengthInSamples <= 0 || reader->lengthInSamples > 200000000)
        return false;

    sampleRate = reader->sampleRate;

    juce::AudioBuffer<float> source ((int) reader->numChannels, (int) reader->lengthInSamples);

    if (! reader->read (&source, 0, source.getNumSamples(), 0, true, true))
        return false;

    buffer.setSize (2, source.getNumSamples());

    for (int channel = 0; channel < 2; ++channel)
    {
        const int sourceChannel = juce::jmin (channel, source.getNumChannels() - 1);
        buffer.copyFrom (channel, 0, source, sourceChannel, 0, source.getNumSamples());
    }

    return true;
}

double percentile (std::vector<float> values, double fraction)
{
    if (values.empty())
        return 0.0;

    std::sort (values.begin(), values.end());
    const auto index = (std::size_t) std::llround (fraction * (double) (values.size() - 1));
    return values[juce::jmin (index, values.size() - 1)];
}

juce::String argAfter (const juce::StringArray& args, const juce::String& name)
{
    const int index = args.indexOf (name);

    if (index >= 0 && index + 1 < args.size())
        return args[index + 1];

    return {};
}

} // namespace

int runLiveGpuCheck (const juce::StringArray& args)
{
    const auto settingsFile = UserSettingsStore::getDefaultFile();
    const auto settings = KomitesEngineService::Settings::load (settingsFile);

    juce::String missing;
    if (! settings.isComplete (missing)) {
        std::cout << "Komites Live is not set up: " << missing << " is missing."
                  << " Fill in the KomitesLive settings first." << std::endl;
        return 1;
    }

    const auto inputPath = argAfter (args, "--input");
    if (inputPath.isEmpty()) {
        std::cout << "A backing is required: pass --input <backing.wav>." << std::endl;
        return 1;
    }

    const auto input = juce::File::getCurrentWorkingDirectory().getChildFile (inputPath);
    juce::AudioBuffer<float> backing;
    double sampleRate = 48000.0;

    if (! readBacking (input, backing, sampleRate)) {
        std::cout << "Could not read the backing: " << input.getFullPathName() << std::endl;
        return 1;
    }

    const auto presetId = argAfter (args, "--preset").isNotEmpty()
                              ? argAfter (args, "--preset")
                              : juce::String ("bass_slap");
    const auto* preset = KomitesPresets::find (presetId);

    if (preset == nullptr) {
        std::cout << "Unknown preset: " << presetId << std::endl;
        return 1;
    }

    // L6: a second player on voice 1 (both run as one batched step in the engine).
    const auto preset2Id = argAfter (args, "--preset2");
    const auto* preset2 = preset2Id.isNotEmpty() ? KomitesPresets::find (preset2Id) : nullptr;

    if (preset2Id.isNotEmpty() && preset2 == nullptr) {
        std::cout << "Unknown preset: " << preset2Id << std::endl;
        return 1;
    }

    const int numVoices = preset2 != nullptr ? 2 : 1;

    const auto seconds = argAfter (args, "--seconds").isNotEmpty()
                             ? argAfter (args, "--seconds").getDoubleValue()
                             : 20.0;

    // L4: --tacet-from/--tacet-to send the two timed Tacet sets a section would (at the
    // frame minus the control lead, with the engine epoch), and the check measures that the
    // real model's output is silent between them and plays around them.
    const auto tacetFrom = argAfter (args, "--tacet-from").getDoubleValue();
    const auto tacetTo = argAfter (args, "--tacet-to").getDoubleValue();
    const bool checkTacet = tacetTo > tacetFrom && tacetFrom > 1.0;
    const auto outFolder = argAfter (args, "--out").isNotEmpty()
                               ? juce::File::getCurrentWorkingDirectory().getChildFile (argAfter (args, "--out"))
                               : juce::File::getCurrentWorkingDirectory();
    outFolder.createDirectory();

    auto paths = settings.toPaths();
    paths.rows = 1;


    KomitesEngineClient client (numVoices);
    juce::String error;
    const auto launchedAt = juce::Time::getMillisecondCounterHiRes();

    if (! client.start (paths, error, KomitesEngineClient::createWin32Launcher())) {
        std::cout << "The engine did not start: " << error << std::endl;
        return 1;
    }

    std::cout << "Waiting for the engine (a cold compile can take a while)..." << std::endl;

    const auto readyDeadline = juce::Time::getMillisecondCounterHiRes() + 900000.0;
    bool ready = false;

    while (juce::Time::getMillisecondCounterHiRes() < readyDeadline) {
        const auto status = client.getStatus();

        if (status.state == kStateReady) {
            ready = true;
            break;
        }

        if (status.state == kStateFailed) {
            std::cout << "The engine failed: " << status.message << std::endl;
            client.stop();
            return 1;
        }

        juce::Thread::sleep (100);
    }

    if (! ready) {
        std::cout << "The engine did not become ready within 900 s." << std::endl;
        client.stop();
        return 1;
    }

    const auto startSeconds = (juce::Time::getMillisecondCounterHiRes() - launchedAt) / 1000.0;
    std::cout << "Ready after " << startSeconds << " s." << std::endl;

    for (int v = 0; v < numVoices; ++v) {
        auto* voice = new juce::DynamicObject();
        voice->setProperty ("op", "voice");
        voice->setProperty ("voice", v);
        voice->setProperty ("active", true);
        client.sendControl (juce::var (voice));

        auto state = KomitesController::PlayerState::fromPreset (v == 0 ? *preset : *preset2);
        state.styleTokens.clear();
        // Phase 1 chord-guide experiments: override how strongly the player follows the input.
        if (argAfter (args, "--follow").isNotEmpty())
            state.follow = argAfter (args, "--follow").getFloatValue();
        if (argAfter (args, "--variation").isNotEmpty())
            state.variation = argAfter (args, "--variation").getFloatValue();
        if (argAfter (args, "--style-suffix").isNotEmpty())
            state.styleText = state.styleText + ", " + argAfter (args, "--style-suffix");
        client.sendControl (KomitesController::buildSetMessage (state, v));
    }

    auto hub = std::make_shared<KomitesListenHub>();
    hub->setSampleRate (sampleRate);
    const auto source = hub->addSource ("backing", false);

    // Phase 1: --guide "C,Am,F,G" [--guide-bpm 100] [--guide-bars 2] plays the core's own Chord
    // Guide (the real input path) over the whole run, each chord for that many 4/4 bars.
    ChordGuideTimeline guide;

    if (argAfter (args, "--guide").isNotEmpty())
    {
        const auto names = juce::StringArray::fromTokens (argAfter (args, "--guide"), ",", "");
        const auto bpm = argAfter (args, "--guide-bpm").isNotEmpty() ? argAfter (args, "--guide-bpm").getDoubleValue() : 100.0;
        const auto bars = argAfter (args, "--guide-bars").isNotEmpty() ? argAfter (args, "--guide-bars").getDoubleValue() : 2.0;
        const auto chordSamples = (std::int64_t) std::llround (bars * 4.0 * 60.0 / bpm * sampleRate);
        const auto total = (std::int64_t) std::llround (seconds * sampleRate);
        std::vector<GuideChordSpan> spans;

        for (std::int64_t start = 0, i = 0; start < total && names.size() > 0; start += chordSamples, ++i)
            spans.push_back ({ start, start + chordSamples, names[(int) (i % names.size())].trim() });

        guide = buildChordGuideTimeline (spans, sampleRate);
        std::cout << "Chord Guide: " << guide.count << " chords." << std::endl;
    }

    constexpr int kBlock = 512;
    KomitesPlayerCore::Selection selection;
    selection.count = 1;
    selection.ids[0] = source;
    selection.gains[0] = 1.0f;

    std::vector<std::unique_ptr<KomitesPlayerCore>> cores;

    for (int v = 0; v < numVoices; ++v) {
        auto core = std::make_unique<KomitesPlayerCore> (*hub);
        core->prepare (sampleRate, kBlock);
        core->setClient (&client, v);
        core->setLive (true);
        core->setAutoLevel (! args.contains ("--no-auto-level"));
        if (! guide.segments.empty() && guide.count > 0)
        {
            core->setChordGuide (guide);
            core->setFollowChords (true);
        }
        core->setSources (selection);
        cores.push_back (std::move (core));
    }

    auto& core = *cores.front();

    const auto totalSamples = (std::int64_t) std::llround (seconds * sampleRate);
    juce::AudioBuffer<float> playerOutput (2, (int) totalSamples);
    juce::AudioBuffer<float> player2Output (numVoices > 1 ? 2 : 0, numVoices > 1 ? (int) totalSamples : 0);
    player2Output.clear();
    juce::AudioBuffer<float> mixOutput (2, (int) totalSamples);
    playerOutput.clear();
    mixOutput.clear();

    std::vector<float> sourceL ((std::size_t) kBlock, 0.0f);
    std::vector<float> sourceR ((std::size_t) kBlock, 0.0f);
    std::vector<float> playerL ((std::size_t) kBlock, 0.0f);
    std::vector<float> playerR ((std::size_t) kBlock, 0.0f);
    std::vector<float> player2L ((std::size_t) kBlock, 0.0f);
    std::vector<float> player2R ((std::size_t) kBlock, 0.0f);
    std::vector<float> frameTimes;

    const auto startedAt = juce::Time::getMillisecondCounterHiRes();
    bool tacetSent = false;
    std::int64_t position = 0;
    std::int64_t backingPosition = 0;

    while (position < totalSamples) {
        const auto dueMs = startedAt + 1000.0 * (double) position / sampleRate;
        const auto nowMs = juce::Time::getMillisecondCounterHiRes();

        if (nowMs < dueMs)
            juce::Thread::sleep ((int) std::ceil (dueMs - nowMs));

        const auto numSamples = (int) juce::jmin<std::int64_t> (kBlock, totalSamples - position);

        for (int i = 0; i < numSamples; ++i) {
            const auto index = (int) ((backingPosition + i) % backing.getNumSamples());
            sourceL[(std::size_t) i] = backing.getSample (0, index);
            sourceR[(std::size_t) i] = backing.getSample (1, index);
            playerL[(std::size_t) i] = 0.0f;
            playerR[(std::size_t) i] = 0.0f;
            player2L[(std::size_t) i] = 0.0f;
            player2R[(std::size_t) i] = 0.0f;
        }

        const auto stamp = hub->stamp (position, numSamples, true);
        float* sourceChannels[2] = { sourceL.data(), sourceR.data() };
        hub->write (source, stamp.stream, sourceChannels, 2, numSamples);

        float* playerChannels[2] = { playerL.data(), playerR.data() };
        core.process (playerChannels, 2,
                      KomitesPlayerCore::Block { position, numSamples, true, false });

        if (numVoices > 1) {
            float* player2Channels[2] = { player2L.data(), player2R.data() };
            cores[1]->process (player2Channels, 2,
                               KomitesPlayerCore::Block { position, numSamples, true, false });
        }

        for (int i = 0; i < numSamples; ++i) {
            playerOutput.setSample (0, (int) position + i, playerL[(std::size_t) i]);
            playerOutput.setSample (1, (int) position + i, playerR[(std::size_t) i]);
            if (numVoices > 1) {
                player2Output.setSample (0, (int) position + i, player2L[(std::size_t) i]);
                player2Output.setSample (1, (int) position + i, player2R[(std::size_t) i]);
            }

            mixOutput.setSample (0, (int) position + i,
                                 sourceL[(std::size_t) i] + playerL[(std::size_t) i]
                                     + player2L[(std::size_t) i]);
            mixOutput.setSample (1, (int) position + i,
                                 sourceR[(std::size_t) i] + playerR[(std::size_t) i]
                                     + player2R[(std::size_t) i]);
        }

        frameTimes.push_back (client.getStatus().frameMs);
        position += numSamples;
        backingPosition += numSamples;

        // Once the first block has set the epoch, schedule the section's two sets.
        if (checkTacet && ! tacetSent && position >= kBlock) {
            const auto clock = core.getFrameClock();
            const int frameRate = 25; // 40 ms frames
            auto sendTacet = [&] (double atSeconds, bool on) {
                auto* set = new juce::DynamicObject();
                set->setProperty ("op", "set");
                set->setProperty ("voice", 0);
                set->setProperty ("at", (int) std::llround (atSeconds * frameRate) - 7);
                set->setProperty ("epoch", (int) clock.epoch);
                set->setProperty ("tacet", on);
                client.sendControl (juce::var (set));
            };
            sendTacet (tacetFrom, true);
            sendTacet (tacetTo, false);
            tacetSent = true;
        }
    }

    const auto status = client.getStatus();
    const auto& counters = core.getCounters();
    std::uint64_t late2 = 0;

    if (numVoices > 1) {
        late2 = cores[1]->getCounters().lateFrames.load();
        writeFloatWav (outFolder.getChildFile ("player2.wav"), player2Output, sampleRate);
    }

    const auto playerFile = outFolder.getChildFile ("player.wav");
    const auto mixFile = outFolder.getChildFile ("mix.wav");
    writeFloatWav (playerFile, playerOutput, sampleRate);
    writeFloatWav (mixFile, mixOutput, sampleRate);

    auto* result = new juce::DynamicObject();
    result->setProperty ("startSeconds", startSeconds);
    result->setProperty ("frameMsP50", percentile (frameTimes, 0.50));
    result->setProperty ("frameMsP95", percentile (frameTimes, 0.95));
    result->setProperty ("frameMsP99", percentile (frameTimes, 0.99));
    result->setProperty ("voices", numVoices);
    result->setProperty ("lateFrames2", (double) late2);
    result->setProperty ("frameMsMax", frameTimes.empty()
                                            ? 0.0
                                            : (double) *std::max_element (frameTimes.begin(),
                                                                          frameTimes.end()));
    result->setProperty ("engineP95FrameMs", (double) status.p95FrameMs);
    result->setProperty ("lateFrames", (double) counters.lateFrames.load());
    result->setProperty ("staleDropped", (double) counters.staleDropped.load());
    result->setProperty ("pushRefused", (double) counters.pushRefused.load());
    result->setProperty ("vramMb", (double) status.vramBytes / (1024.0 * 1024.0));
    result->setProperty ("seconds", seconds);

    bool tacetOk = true;

    if (checkTacet) {
        // RMS (dBFS) of the player over [from, to) seconds, both channels.
        auto rmsDb = [&] (double from, double to) {
            const auto a0 = (int) juce::jlimit<std::int64_t> (0, totalSamples, (std::int64_t) (from * sampleRate));
            const auto a1 = (int) juce::jlimit<std::int64_t> (0, totalSamples, (std::int64_t) (to * sampleRate));
            double sum = 0.0;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = a0; i < a1; ++i)
                    sum += (double) playerOutput.getSample (ch, i) * playerOutput.getSample (ch, i);
            const auto n = std::max (1, 2 * (a1 - a0));
            return 10.0 * std::log10 (std::max (1.0e-12, sum / n));
        };

        // A 100 ms margin each side for the core's fades.
        const auto inside = rmsDb (tacetFrom + 0.1, tacetTo - 0.1);
        const auto before = rmsDb (tacetFrom - 2.0, tacetFrom - 0.1);
        const auto after = rmsDb (tacetTo + 0.5, std::min (seconds, tacetTo + 2.5));
        tacetOk = inside < -70.0 && before > -50.0 && after > -50.0;
        result->setProperty ("tacetRmsDb", inside);
        result->setProperty ("beforeTacetRmsDb", before);
        result->setProperty ("afterTacetRmsDb", after);
        result->setProperty ("tacetOk", tacetOk);
        std::cout << "tacet " << tacetFrom << "-" << tacetTo << " s: inside " << inside
                  << " dB, before " << before << " dB, after " << after << " dB: "
                  << (tacetOk ? "ok" : "FAILED") << std::endl;
    }

    const auto jsonFile = outFolder.getChildFile ("live-gpu-check.json");
    jsonFile.replaceWithText (juce::JSON::toString (juce::var (result), false));

    const auto frameP95 = percentile (frameTimes, 0.95);
    std::cout << "Wrote " << playerFile.getFullPathName() << ", "
              << mixFile.getFullPathName() << " and " << jsonFile.getFullPathName() << std::endl;
    std::cout << "frame ms p50 " << percentile (frameTimes, 0.50)
              << ", p95 " << frameP95
              << ", engine p95 " << status.p95FrameMs
              << ", p99 " << percentile (frameTimes, 0.99)
              << ", late " << counters.lateFrames.load() << " + " << late2
              << ", vram " << status.vramBytes / (1024.0 * 1024.0) << " MB" << std::endl;

    client.stop();

    // One voice must stay under 35 ms at p95; a pair ships only under 38 ms at p99 (L6).
    const bool fits = numVoices > 1 ? percentile (frameTimes, 0.99) < 38.0 : frameP95 < 35.0;
    return counters.lateFrames.load() == 0 && late2 == 0 && fits && tacetOk ? 0 : 1;
}

int runImitateCheck (const juce::StringArray& args)
{
    const auto folder = juce::File::getCurrentWorkingDirectory();
    const auto recording = folder.getChildFile (argAfter (args, "--imitate-check"));
    AudioSession session (false);
    auto& project = session.getProjectController();
    auto* track = project.addAudioTrack ("Recording");
    auto* clip = track != nullptr && recording.existsAsFile()
                     ? dynamic_cast<te::WaveAudioClip*> (project.importAudioFile (*track, recording, 0.0))
                     : nullptr;
    juce::AudioBuffer<float> audio;
    double rate = 0.0;
    juce::String error;

    if (clip == nullptr
        || ! AudioToMidiWorkflow::extractClipAudio (session.getEdit(), *clip, audio, rate, error, [] { return false; }))
    {
        std::cout << "Could not read " << recording.getFullPathName() << " " << error << std::endl;
        return 1;
    }

    AudioImitation::Settings settings;
    settings.source = AudioImitation::suggestSource (audio, rate);
    settings.prompt = argAfter (args, "--as").isNotEmpty() ? argAfter (args, "--as")
                                                           : AudioImitation::defaultPrompt (settings.source);

    if (argAfter (args, "--closeness").isNotEmpty())
        settings.closeness = argAfter (args, "--closeness").getFloatValue();

    AudioImitation imitation (session, clip->itemID);
    bool done = false;
    imitation.onFinished = [&] (juce::String e) { done = true; error = e; };
    const auto startedAt = juce::Time::getMillisecondCounterHiRes();

    if (! imitation.start (settings, error))
        done = true;

    while (! done && juce::Time::getMillisecondCounterHiRes() - startedAt < 900000.0)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    const auto tracks = te::getAudioTracks (session.getEdit());
    auto* made = tracks[tracks.indexOf (track) + 1];
    const auto folders = made != nullptr ? project.getTakeFolders (*made)
                                         : std::vector<ProjectController::TakeFolderInfo>();
    const bool placed = done && error.isEmpty() && ! folders.empty() && ! folders[0].takes.empty();
    std::cout << (settings.source == AudioImitation::Source::beatbox ? "beatbox" : "melody") << " as \""
              << settings.prompt << "\": " << (placed ? juce::String ("placed a take") : "FAILED " + error) << " after "
              << juce::roundToInt ((juce::Time::getMillisecondCounterHiRes() - startedAt) / 1000.0) << " s" << std::endl;

    if (placed)
    {
        const auto out = folder.getChildFile (argAfter (args, "--out").isNotEmpty() ? argAfter (args, "--out")
                                                                                   : juce::String ("imitation.wav"));
        out.deleteFile();
        folders[0].takes[0].audioFile.copyFileTo (out);
        folders[0].takes[0].audioFile.deleteFile(); // this project is thrown away
        std::cout << "Wrote " << out.getFullPathName() << std::endl;
    }

    if (auto* service = session.getKomitesService())
        service->stopEngine();

    return placed ? 0 : 1;
}

int runWriteCheck (const juce::StringArray& args)
{
    const auto folder = juce::File::getCurrentWorkingDirectory();
    const auto backing = folder.getChildFile (argAfter (args, "--write-check"));
    const auto out = folder.getChildFile (argAfter (args, "--out").isNotEmpty() ? argAfter (args, "--out") : juce::String ("."));
    const auto preset = argAfter (args, "--preset").isNotEmpty() ? argAfter (args, "--preset") : juce::String ("bass_slap");
    const double bpm = argAfter (args, "--bpm").isNotEmpty() ? argAfter (args, "--bpm").getDoubleValue() : 120.0;

    AudioSession session (false);
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();
    auto* controller = session.getKomitesController();
    auto* writer = session.getPartWriter();

    for (auto* track : te::getAudioTracks (edit))
        project.deleteTrack (*track);

    edit.tempoSequence.getTempo (0)->setBpm (bpm);
    auto* track = project.addAudioTrack ("Backing");
    auto* clip = track != nullptr && backing.existsAsFile() ? project.importAudioFile (*track, backing, 0.0) : nullptr;
    auto* player = controller != nullptr ? controller->createPlayer (preset, "Player") : nullptr;

    if (clip == nullptr || player == nullptr || writer == nullptr)
    {
        std::cout << "Could not read " << backing.getFullPathName() << std::endl;
        return 1;
    }

    const double half = std::floor (clip->getLengthInBeats().inBeats() / 8.0) * 4.0; // whole bars
    const auto verse = MarkerController::add (edit, "Verse", 0.0, half);
    const auto chorus = MarkerController::add (edit, "Chorus", half, half);

    const auto chords = juce::StringArray::fromTokens (argAfter (args, "--chords"), " ", {}); // one a bar

    for (int bar = 0; ! chords.isEmpty() && bar * 4.0 < 2.0 * half; ++bar)
        ChordController::addChord (edit, chords[bar % chords.size()], bar * 4.0, 4.0);

    if (auto state = controller->getState (*player))
    {
        if (argAfter (args, "--as").isNotEmpty())
            state->styleText = argAfter (args, "--as");

        KomitesController::SectionStyle high;
        high.markerId = chorus.markerId;
        high.energy = 2;
        state->sections.add (high);
        controller->setState (*player, *state, KomitesController::Undo::newStep);
    }

    std::vector<PartWriter::Finished> finished;
    writer->onFinished = [&finished] (const PartWriter::Finished& done) { finished.push_back (done); };
    const auto startedAt = juce::Time::getMillisecondCounterHiRes();
    const auto elapsed = [startedAt] { return (juce::Time::getMillisecondCounterHiRes() - startedAt) / 1000.0; };
    juce::String error;
    std::size_t asked = 0;

    for (const auto& place : PartWriter::placesFor (edit))
        if (place.markerId == verse.markerId || place.markerId == chorus.markerId)
            asked += writer->write (*player, place, error) ? 1 : 0;

    std::size_t told = 0;

    while (asked == 2 && told < asked && elapsed() < 600.0)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

        for (; told < finished.size(); ++told)
            std::cout << finished[told].place.name << ": "
                      << (finished[told].error.isEmpty() ? juce::String ("placed a take") : "FAILED " + finished[told].error)
                      << " after " << juce::roundToInt (elapsed()) << " s" << std::endl;
    }

    std::size_t written = 0;

    for (const auto& done : finished)
    {
        const auto takes = project.getTakeFolder (*player, done.folderId);

        if (done.error.isNotEmpty() || ! takes.has_value() || ! juce::isPositiveAndBelow (done.takeIndex, (int) takes->takes.size()))
            continue;

        const auto file = out.getChildFile (done.place.name.toLowerCase() + ".wav");
        const auto& take = takes->takes[(std::size_t) done.takeIndex].audioFile;
        file.deleteFile();
        written += take.copyFileTo (file) ? 1 : 0;
        take.deleteFile(); // this project is thrown away
    }

    writer->onFinished = nullptr;

    if (auto* service = session.getKomitesService())
        service->stopEngine();

    std::cout << "Wrote " << written << " of 2 to " << out.getFullPathName() << " " << error << std::endl;
    return written == 2 ? 0 : 1;
}

} // namespace kantus::tests
