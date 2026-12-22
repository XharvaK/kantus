#include "tests/NightA2mSelfTests.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/ProjectController.h"
#include "engine/SmartTempo.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/HumToBandDialog.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

const juce::Array<juce::var>* arrayProperty(const juce::var& source, const char* name)
{
    return property(source, name).getArray();
}

struct ScopedTestDir
{
    explicit ScopedTestDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusNightA2m_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())
                                + "_" + juce::String(juce::Random::getSystemRandom().nextInt(10000))))
    {
        dir.createDirectory();
    }

    ~ScopedTestDir() { dir.deleteRecursively(); }

    ScopedTestDir(const ScopedTestDir&) = delete;
    ScopedTestDir& operator=(const ScopedTestDir&) = delete;

    juce::File dir;
};

double nowMs()
{
    return juce::Time::getMillisecondCounterHiRes();
}

bool writeWavFile(const juce::File& file, const juce::AudioBuffer<float>& buffer, double sampleRate)
{
    file.deleteFile();
    auto output = file.createOutputStream();

    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(buffer.getNumChannels())
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

juce::AudioBuffer<float> makeToneBuffer(double seconds, double hz, double sampleRate, bool stereo = false)
{
    const int numSamples = std::max(1, static_cast<int>(std::llround(seconds * sampleRate)));
    juce::AudioBuffer<float> buffer(stereo ? 2 : 1, numSamples);
    buffer.clear();

    float* left = buffer.getWritePointer(0);
    for (int i = 0; i < numSamples; ++i)
        left[i] = 0.25f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * hz * static_cast<double>(i) / sampleRate));

    if (stereo)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    return buffer;
}

juce::AudioBuffer<float> makeSilenceBuffer(double seconds, double sampleRate)
{
    const int numSamples = std::max(1, static_cast<int>(std::llround(seconds * sampleRate)));
    juce::AudioBuffer<float> buffer(1, numSamples);
    buffer.clear();
    return buffer;
}

juce::AudioBuffer<float> makeClickBuffer(double bpm, int beats, double sampleRate)
{
    const double spacing = 60.0 / bpm;
    const int numSamples = static_cast<int>(std::llround((spacing * static_cast<double>(beats) + 0.4) * sampleRate));
    juce::AudioBuffer<float> buffer(1, numSamples);
    buffer.clear();
    float* dst = buffer.getWritePointer(0);
    const int burstSamples = static_cast<int>(0.010 * sampleRate);

    for (int beat = 0; beat < beats; ++beat) {
        const int start = static_cast<int>(std::llround(static_cast<double>(beat) * spacing * sampleRate));
        for (int k = 0; k < burstSamples && start + k < numSamples; ++k) {
            dst[start + k] = 0.8f * static_cast<float>(std::sin(
                juce::MathConstants<double>::twoPi * 1000.0 * static_cast<double>(k) / sampleRate));
        }
    }

    return buffer;
}

struct ChordSpan
{
    double seconds = 1.0;
    std::vector<int> midiNotes;
};

juce::AudioBuffer<float> makeChordBuffer(const std::vector<ChordSpan>& spans, double sampleRate)
{
    double totalSeconds = 0.0;
    for (const auto& span : spans)
        totalSeconds += span.seconds;

    const int numSamples = static_cast<int>(std::llround(totalSeconds * sampleRate));
    juce::AudioBuffer<float> buffer(1, numSamples);
    buffer.clear();
    float* dst = buffer.getWritePointer(0);

    for (int i = 0; i < numSamples; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        double elapsed = 0.0;
        const ChordSpan* active = &spans.back();
        double localTime = 0.0;

        for (const auto& span : spans) {
            if (t < elapsed + span.seconds) {
                active = &span;
                localTime = t - elapsed;
                break;
            }
            elapsed += span.seconds;
            localTime = t - elapsed;
        }

        juce::ignoreUnused(localTime);
        double sum = 0.0;
        for (int midi : active->midiNotes) {
            const double hz = 440.0 * std::pow(2.0, (static_cast<double>(midi) - 69.0) / 12.0);
            sum += std::sin(juce::MathConstants<double>::twoPi * hz * t);
        }
        dst[i] = static_cast<float>(sum * 0.12);
    }

    return buffer;
}

bool waitForJob(CommandService& service,
                const juce::String& jobId,
                juce::var& readbackOut,
                int timeoutMs = 60000)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const double deadline = nowMs() + static_cast<double>(timeoutMs);

    while (nowMs() < deadline) {
        auto statusArgs = makeObject();
        setProp(statusArgs, "jobId", jobId);
        const auto status = service.execute("render.status", statusArgs);

        if (status.status == "runtime") {
            const auto state = property(status.readback, "state").toString();
            if (state != "running") {
                readbackOut = status.readback;
                if (messageManager != nullptr)
                    messageManager->runDispatchLoopUntil(1);
                return true;
            }
        }

        if (messageManager != nullptr)
            messageManager->runDispatchLoopUntil(15);
        else
            juce::Thread::sleep(5);
    }

    return false;
}

double measureFrequencyHz(const juce::AudioBuffer<float>& buffer, double sampleRate)
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples < 2 || buffer.getNumChannels() <= 0)
        return 0.0;

    const float* samples = buffer.getReadPointer(0);
    int crossings = 0;
    for (int i = 1; i < numSamples; ++i)
        if ((samples[i - 1] < 0.0f) != (samples[i] < 0.0f))
            ++crossings;

    return (static_cast<double>(crossings) * 0.5 / static_cast<double>(numSamples)) * sampleRate;
}

juce::var makeChordArgs(const juce::String& clipId,
                        const char* source,
                        double startBeat,
                        double endBeat,
                        bool async)
{
    auto args = makeObject();
    setProp(args, "clipId", clipId);
    setProp(args, "source", source);
    auto range = makeObject();
    setProp(range, "startBeat", startBeat);
    setProp(range, "endBeat", endBeat);
    setProp(args, "range", range);
    setProp(args, "write", false);
    if (async)
        setProp(args, "async", true);
    return args;
}

juce::var makeAudioToMidiArgs(const char* key, const juce::String& path, bool async)
{
    auto args = makeObject();
    setProp(args, key, path);
    setProp(args, "mode", "drums");
    setProp(args, "preferOnnx", false);
    setProp(args, "dryRun", true);
    if (async)
        setProp(args, "async", true);
    return args;
}

te::WaveAudioClip* makeTestHumClip(AudioSession& local, const juce::File& dir, te::AudioTrack*& humTrackOut)
{
    humTrackOut = local.getProjectController().addAudioTrack("Hum");

    if (humTrackOut == nullptr)
        return nullptr;

    const auto wav = dir.getChildFile("hum.wav");

    if (! writeWavFile(wav, makeToneBuffer(0.6, 220.0, 48000.0), 48000.0))
        return nullptr;

    return dynamic_cast<te::WaveAudioClip*>(
        local.getProjectController().importAudioFile(*humTrackOut, wav, 0.0));
}

AudioToMidiResult makeSimpleHumResult()
{
    AudioToMidiResult result;
    result.ok = true;
    result.audioDurationSeconds = 0.1;
    result.beatGrid.ok = true;
    result.beatGrid.bpm = 120.0;
    result.beatGrid.numerator = 4;
    result.beatGrid.denominator = 4;
    return result;
}

juce::StringArray bandPickIds(const juce::StringArray& instruments)
{
    juce::StringArray ids;

    for (const auto& pick : bandPicksForInstruments(instruments))
        ids.add(pick.id);

    return ids;
}

} // namespace

void runNightA2mSelfTests(AudioSession& session,
                          const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session);

    ScopedTestDir tempDir("a2m");

    // A6-01: takes longer than 30 seconds refuse the synchronous form and run as a tracked job
    // with async: true.
    {
        const auto fortyFile = tempDir.dir.getChildFile("forty-seconds.wav");
        const bool wroteFile = writeWavFile(fortyFile, makeSilenceBuffer(40.0, 48000.0), 48000.0);
        AudioSession testSession(false);
        CommandService service(testSession);

        bool refusalOk = wroteFile;
        bool asyncOk = wroteFile;
        juce::String detail;

        for (const char* op : { "audio.toMidi", "audio.extractTempoAndChords", "audio.humToBand" }) {
            const auto syncArgs = makeAudioToMidiArgs("filePath", fortyFile.getFullPathName(), false);
            const auto refused = service.execute(op, syncArgs);

            if (refused.status != "rejected"
                || refused.errorCode != "rejected.bad_args"
                || refused.errorMessage != "Pass async: true for takes longer than 30 seconds.") {
                refusalOk = false;
                detail << " " << op << " refused=" << refused.status << "/"
                       << refused.errorCode << "/" << refused.errorMessage;
            }

            const auto asyncArgs = makeAudioToMidiArgs("filePath", fortyFile.getFullPathName(), true);
            const double started = nowMs();
            const auto startedJob = service.execute(op, asyncArgs);
            const double executeMs = nowMs() - started;
            const auto jobId = property(startedJob.readback, "jobId").toString();

            if (startedJob.status != "applied" || jobId.isEmpty() || executeMs > 2000.0) {
                asyncOk = false;
                detail << " " << op << " start=" << startedJob.status << " job=" << jobId
                       << " executeMs=" << juce::String(executeMs, 1);
                continue;
            }

            juce::var finalReadback;
            const bool finished = waitForJob(service, jobId, finalReadback);
            const bool succeeded = finished
                                   && property(finalReadback, "state").toString() == "succeeded"
                                   && static_cast<bool>(property(finalReadback, "success"))
                                   && static_cast<bool>(property(property(finalReadback, "result"), "ok"));

            if (! succeeded) {
                asyncOk = false;
                detail << " " << op << " finished=" << juce::String(finished ? 1 : 0)
                       << " state=" << property(finalReadback, "state").toString()
                       << " error=" << property(finalReadback, "error").toString();
            }
        }

        check("A6-01 a 40 s take needs async and completes as a tracked job" + detail,
              refusalOk && asyncOk);
    }

    // A6-03: the command-side offline render fallback runs on the worker when async is set;
    // the command returns its job id before the render happens.
    {
        const auto toneFile = tempDir.dir.getChildFile("loop-source.wav");
        const bool wroteFile = writeWavFile(toneFile, makeToneBuffer(0.5, 440.0, 48000.0), 48000.0);
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addAudioTrack("Loop Clip");
        auto clipHolder = track != nullptr && wroteFile
                              ? track->insertWaveClip("Loop Clip", toneFile,
                                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                                           te::TimePosition::fromSeconds(2.0) }, {} },
                                                      false)
                              : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        auto* clip = clipHolder.get();

        if (clip != nullptr) {
            clip->setLoopRange({ te::TimePosition::fromSeconds(0.0), te::TimeDuration::fromSeconds(0.5) });
            clip->setLength(te::TimeDuration::fromSeconds(2.0), true);
        }

        bool returnedFast = false;
        bool completedOk = false;

        if (clip != nullptr && clip->isLooping()) {
            CommandService service(testSession);
            const auto args = makeAudioToMidiArgs("clipId", clip->itemID.toString(), true);
            const double started = nowMs();
            const auto startedJob = service.execute("audio.toMidi", args);
            const double executeMs = nowMs() - started;
            const auto jobId = property(startedJob.readback, "jobId").toString();
            returnedFast = startedJob.status == "applied" && jobId.isNotEmpty() && executeMs < 1000.0;

            if (returnedFast) {
                juce::var finalReadback;
                const bool finished = waitForJob(service, jobId, finalReadback, 30000);
                completedOk = finished
                              && property(finalReadback, "state").toString() == "succeeded"
                              && static_cast<bool>(property(finalReadback, "success"));
            }
        }

        check("A6-03 async audio.toMidi runs clip extraction renders off the message thread",
              wroteFile && clip != nullptr && returnedFast && completedOk);
    }

    // A6-05: a 2x speed clip of a 10 s timeline region reads its 20 s source at double rate,
    // so the extracted audio lasts 10 s and sounds an octave up.
    {
        ScopedTestDir localDir("speed");
        const auto sourceFile = localDir.dir.getChildFile("sine-440.wav");
        const bool wroteFile = writeWavFile(sourceFile, makeToneBuffer(20.0, 440.0, 48000.0), 48000.0);
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addAudioTrack("Speed Clip");
        auto clipHolder = track != nullptr && wroteFile
                              ? track->insertWaveClip("Speed Clip", sourceFile,
                                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                                           te::TimePosition::fromSeconds(10.0) }, {} },
                                                      false)
                              : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        auto* clip = clipHolder.get();
        bool extracted = false;
        double duration = 0.0;
        double frequency = 0.0;
        juce::String error;

        if (clip != nullptr) {
            clip->setSpeedRatio(2.0);
            juce::AudioBuffer<float> audio;
            double sampleRate = 0.0;
            extracted = AudioToMidiWorkflow::extractClipAudio(edit, *clip, audio, sampleRate, error);
            if (extracted && sampleRate > 0.0) {
                duration = static_cast<double>(audio.getNumSamples()) / sampleRate;
                frequency = measureFrequencyHz(audio, sampleRate);
            }
        }

        check("A6-05 a 2x clip of a 10 s region yields 10 s of audio at the shifted pitch"
                  + (extracted
                         ? juce::String(" (duration ") + juce::String(duration, 2)
                               + " s, " + juce::String(frequency, 1) + " Hz)"
                         : juce::String(" ") + error),
              extracted && std::abs(duration - 10.0) < 0.1
                  && std::abs(frequency - 880.0) < 8.0);
    }

    // A6-06: cancellation is noticed inside the long pitch loop, not only between stages.
    {
        const auto audio = makeToneBuffer(60.0, 220.0, 48000.0);
        AudioToMidiOptions opts;
        opts.mode = AudioToMidiMode::melodyMonophonic;
        opts.preferOnnx = false;
        opts.inferChords = false;
        std::atomic<bool> cancelFlag { false };

        std::thread canceller([&cancelFlag] {
            juce::Thread::sleep(100);
            cancelFlag.store(true, std::memory_order_release);
        });

        const double started = nowMs();
        const auto res = AudioToMidiEngine::transcribeBuffer(audio, 48000.0, opts, &cancelFlag);
        const double elapsed = nowMs() - started;
        canceller.join();

        check("A6-06 cancelling 100 ms into a long transcription returns within 500 ms"
                  + juce::String(" (returned after ") + juce::String(elapsed, 1) + " ms)",
              ! res.ok && res.error == "Cancelled" && elapsed < 500.0);
    }

    // A6-07: cancelling an in-memory render on a worker still lets the node player go back to the
    // message thread while the edit stays valid.
    {
        const auto toneFile = tempDir.dir.getChildFile("render-cancel.wav");
        const bool wroteFile = writeWavFile(toneFile, makeToneBuffer(1.0, 440.0, 48000.0), 48000.0);
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addAudioTrack("Render Cancel");
        const bool clipOk = track != nullptr && wroteFile
                            && testSession.getProjectController().importAudioFile(*track, toneFile, 0.0) != nullptr;

        std::atomic<bool> cancelFlag { false };
        std::atomic<bool> finished { false };
        std::atomic<bool> renderResult { true };
        std::atomic<int> blocks { 0 };

        if (clipOk) {
            std::thread worker([&] {
                juce::Array<te::Track*> tracks;
                tracks.add(track);
                const bool ok = analysis::renderRangeToCallback(
                    edit, tracks, false,
                    te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(4.0)),
                    [&](const juce::AudioBuffer<float>&, int) {
                        if (blocks.fetch_add(1, std::memory_order_acq_rel) == 0)
                            cancelFlag.store(true, std::memory_order_release);
                    },
                    48000.0, 512, &cancelFlag);
                renderResult.store(ok, std::memory_order_release);
                finished.store(true, std::memory_order_release);
            });

            const double deadline = nowMs() + 10000.0;
            while (! finished.load(std::memory_order_acquire) && nowMs() < deadline)
                juce::MessageManager::getInstance()->runDispatchLoopUntil(10);

            if (! finished.load(std::memory_order_acquire)) {
                cancelFlag.store(true, std::memory_order_release);
                worker.detach();
            } else {
                worker.join();
            }
        }

        check("A6-07 a cancelled in-memory render returns and leaves the edit usable",
              clipOk && finished.load(std::memory_order_acquire)
                  && ! renderResult.load(std::memory_order_acquire)
                  && ! edit.isRendering());
    }

    // A6-08: SmartTempo reads the source span a speed clip actually uses and returns the tempo
    // heard on the timeline.
    {
        ScopedTestDir localDir("tempo-speed");
        const auto clickFile = localDir.dir.getChildFile("click-60.wav");
        const bool wroteFile = writeWavFile(clickFile, makeClickBuffer(60.0, 8, 48000.0), 48000.0);
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addAudioTrack("Speed Click");
        auto clipHolder = track != nullptr && wroteFile
                              ? track->insertWaveClip("Speed Click", clickFile,
                                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                                           te::TimePosition::fromSeconds(4.0) }, {} },
                                                      false)
                              : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        auto* clip = clipHolder.get();
        double bpm = 0.0;
        bool analysed = false;

        if (clip != nullptr) {
            clip->setSpeedRatio(2.0);
            if (const auto analysis = SmartTempo::analyseClip(*clip, 4); analysis.has_value()) {
                analysed = true;
                bpm = analysis->bpm;
            }
        }

        check("A6-08 a 2x click clip is analysed at the timeline tempo"
                  + juce::String(" (bpm ") + juce::String(bpm, 2) + ")",
              wroteFile && clip != nullptr && analysed && std::abs(bpm - 120.0) < 2.0);
    }

    // A6-12: a looped MIDI clip repeats its notes outside the source loop range, and muted notes
    // are ignored.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        CommandService service(testSession);
        auto* track = testSession.getProjectController().addMidiTrack("Loop Chords");
        auto clipHolder = track != nullptr
                              ? track->insertMIDIClip("Loop Chords",
                                                      te::TimeRange(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                                                    edit.tempoSequence.toTime(te::BeatPosition::fromBeats(12.0))),
                                                      nullptr)
                              : juce::ReferenceCountedObjectPtr<te::MidiClip>();
        auto* clip = clipHolder.get();

        if (clip != nullptr) {
            clip->setLoopRangeBeats({ te::BeatPosition::fromBeats(0.0), te::BeatPosition::fromBeats(4.0) });
            for (int pitch : { 36, 48, 52, 55, 60 })
                clip->getSequence().addNote(pitch, te::BeatPosition::fromBeats(0.0),
                                            te::BeatDuration::fromBeats(4.0), 100, 1, nullptr);
        }

        auto* mutedTrack = testSession.getProjectController().addMidiTrack("Muted Chords");
        auto mutedHolder = mutedTrack != nullptr
                               ? mutedTrack->insertMIDIClip("Muted Chords",
                                                            te::TimeRange(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0)),
                                                                          edit.tempoSequence.toTime(te::BeatPosition::fromBeats(20.0))),
                                                            nullptr)
                               : juce::ReferenceCountedObjectPtr<te::MidiClip>();
        auto* mutedClip = mutedHolder.get();

        if (mutedClip != nullptr) {
            for (int pitch : { 43, 55, 59, 62 })
                if (auto* note = mutedClip->getSequence().addNote(pitch, te::BeatPosition::fromBeats(0.0),
                                                                  te::BeatDuration::fromBeats(4.0), 100, 1, nullptr))
                    note->setMute(true, nullptr);
        }

        bool loopOk = false;
        bool mutedOk = false;

        if (clip != nullptr) {
            const auto result = service.execute("kantus.chord.detect",
                                                makeChordArgs(clip->itemID.toString(), "midi", 8.0, 12.0, false));
            const auto* chords = arrayProperty(result.readback, "chords");
            loopOk = result.status == "applied"
                     && static_cast<int>(property(result.readback, "count")) == 1
                     && chords != nullptr && chords->size() == 1
                     && property((*chords)[0], "name").toString() == "C"
                     && std::abs(static_cast<double>(property((*chords)[0], "startBeat")) - 8.0) < 0.01;
        }

        if (mutedClip != nullptr) {
            const auto result = service.execute("kantus.chord.detect",
                                                makeChordArgs(mutedClip->itemID.toString(), "midi", 16.15, 19.85, false));
            mutedOk = result.status == "rejected" && result.errorCode == "rejected.not_found";
        }

        check("A6-12 a one-bar looped MIDI clip detects chords in bar 3 and skips muted notes",
              clip != nullptr && mutedClip != nullptr && loopOk && mutedOk);
    }

    // A6-13: a tempo change inside the range maps every chord segment through the tempo map.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        CommandService service(testSession);
        TempoMapController tempoMap(edit);
        tempoMap.setTempoAtBeat(0.0, 60.0);
        tempoMap.setTempoAtBeat(2.0, 120.0);

        const auto progressionFile = tempDir.dir.getChildFile("tempo-change-chords.wav");
        const std::vector<ChordSpan> spans {
            { 2.0, { 48, 60, 64, 67 } },  // C major, beats 0-2 at 60 bpm
            { 1.0, { 43, 55, 59, 62 } },  // G major, beats 2-4 at 120 bpm
            { 1.0, { 45, 57, 60, 64 } },  // A minor, beats 4-6
            { 1.0, { 41, 53, 57, 60 } }   // F major, beats 6-8
        };
        const bool wroteFile = writeWavFile(progressionFile, makeChordBuffer(spans, 48000.0), 48000.0);
        auto* track = testSession.getProjectController().addAudioTrack("Tempo Change Chords");
        const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
        auto clipHolder = track != nullptr && wroteFile
                              ? track->insertWaveClip("Tempo Change Chords", progressionFile,
                                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0), endTime }, {} },
                                                      false)
                              : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        auto* clip = clipHolder.get();

        bool ok = false;
        juce::String names;
        juce::String positions;

        if (clip != nullptr) {
            const auto result = service.execute("kantus.chord.detect",
                                                makeChordArgs(clip->itemID.toString(), "audio", 0.0, 8.0, false));
            const auto* chords = arrayProperty(result.readback, "chords");
            const std::vector<juce::String> expectedNames { "C", "G", "Am", "F" };
            const std::vector<double> expectedStarts { 0.0, 2.0, 4.0, 6.0 };

            ok = result.status == "applied"
                 && static_cast<int>(property(result.readback, "count")) == 4
                 && chords != nullptr && chords->size() == 4;

            if (ok) {
                for (std::size_t i = 0; i < 4; ++i) {
                    const auto name = property((*chords)[static_cast<int>(i)], "name").toString();
                    const double startBeat = static_cast<double>(property((*chords)[static_cast<int>(i)], "startBeat"));
                    names << name << " ";
                    positions << juce::String(startBeat, 1) << " ";
                    ok = ok && name == expectedNames[i]
                         && std::abs(startBeat - expectedStarts[i]) < 0.05;
                }
            }
        }

        juce::String label = "A6-13 chord detection follows the tempo map across a tempo change";
        if (! ok)
            label << " names=[" << names.trim() << "] starts=[" << positions.trim() << "]";

        check(label, wroteFile && clip != nullptr && ok);
    }

    // A6-04: audio chord detection over 30 seconds needs async and completes as a tracked job.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        CommandService service(testSession);
        const auto chordFile = tempDir.dir.getChildFile("forty-seconds-chord.wav");
        const bool wroteFile = writeWavFile(chordFile,
                                            makeChordBuffer({ { 40.0, { 48, 52, 55 } } }, 48000.0),
                                            48000.0);
        auto* track = testSession.getProjectController().addAudioTrack("Long Chord Clip");
        auto clipHolder = track != nullptr && wroteFile
                              ? track->insertWaveClip("Long Chord Clip", chordFile,
                                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                                           te::TimePosition::fromSeconds(40.0) }, {} },
                                                      false)
                              : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        auto* clip = clipHolder.get();

        bool refusedOk = false;
        bool asyncOk = false;
        juce::String detail;

        if (clip != nullptr) {
            const auto syncResult = service.execute("kantus.chord.detect",
                                                    makeChordArgs(clip->itemID.toString(), "audio", 0.0, 80.0, false));
            refusedOk = syncResult.status == "rejected"
                        && syncResult.errorCode == "rejected.bad_args"
                        && syncResult.errorMessage == "Pass async: true for ranges longer than 30 seconds.";

            const double started = nowMs();
            const auto startedJob = service.execute("kantus.chord.detect",
                                                    makeChordArgs(clip->itemID.toString(), "audio", 0.0, 80.0, true));
            const double executeMs = nowMs() - started;
            const auto jobId = property(startedJob.readback, "jobId").toString();

            if (startedJob.status == "applied" && jobId.isNotEmpty() && executeMs < 1000.0) {
                juce::var finalReadback;
                const bool finished = waitForJob(service, jobId, finalReadback, 60000);
                const auto result = property(finalReadback, "result");
                const auto* chords = arrayProperty(result, "chords");
                asyncOk = finished
                          && property(finalReadback, "state").toString() == "succeeded"
                          && static_cast<bool>(property(finalReadback, "success"))
                          && static_cast<int>(property(result, "count")) >= 1
                          && chords != nullptr && ! chords->isEmpty()
                          && property((*chords)[0], "name").toString() == "C";
                if (! asyncOk)
                    detail << " state=" << property(finalReadback, "state").toString()
                           << " error=" << property(finalReadback, "error").toString()
                           << " count=" << property(result, "count").toString();
            } else {
                detail << " start=" << startedJob.status << " job=" << jobId
                       << " executeMs=" << juce::String(executeMs, 1);
            }
        }

        check("A6-04 a 40 s audio chord range needs async and completes as a tracked job" + detail,
              wroteFile && clip != nullptr && refusedOk && asyncOk);
    }

    // A6-14: a take whose first downbeat is one beat into the take puts bar 1 on that downbeat.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        const auto toneFile = tempDir.dir.getChildFile("pickup-take.wav");
        const bool wroteFile = writeWavFile(toneFile, makeToneBuffer(2.0, 330.0, 48000.0), 48000.0);
        auto* track = testSession.getProjectController().addAudioTrack("Pickup Take");
        auto clipHolder = track != nullptr && wroteFile
                              ? track->insertWaveClip("Pickup Take", toneFile,
                                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                                           te::TimePosition::fromSeconds(2.0) }, {} },
                                                      false)
                              : juce::ReferenceCountedObjectPtr<te::WaveAudioClip>();
        auto* clip = clipHolder.get();

        const double takeBpm = 90.0;
        const double pickupSeconds = 60.0 / takeBpm;
        AudioToMidiResult result;
        result.ok = true;
        result.resolvedMode = AudioToMidiMode::melodyMonophonic;
        result.audioDurationSeconds = 2.0;
        result.beatGrid.ok = true;
        result.beatGrid.bpm = takeBpm;
        result.beatGrid.numerator = 4;
        result.beatGrid.denominator = 4;
        result.beatGrid.firstDownbeatSeconds = pickupSeconds;

        TranscribedNote downbeatNote;
        downbeatNote.startSeconds = pickupSeconds;
        downbeatNote.durationSeconds = 0.4;
        downbeatNote.pitch = 60;
        downbeatNote.velocity = 100;
        result.notes.push_back(downbeatNote);

        AudioToMidiApplyOptions applyOpts;
        applyOpts.writeMidi = true;
        applyOpts.writePitchBends = false;
        applyOpts.applyTempo = true;
        applyOpts.applyChords = false;
        applyOpts.asyncInstrumentLoad = false;
        applyOpts.undoLabel = "Pickup Take";

        bool ok = false;
        juce::String detail;

        if (clip != nullptr) {
            const auto receipt = AudioToMidiWorkflow::applyToEdit(testSession, clip, result, applyOpts);
            undo::sealOpenTransaction(edit);
            testSession.flushPendingDocumentChanges();

            const auto clipId = te::EditItemID::fromString(receipt.midiClipId);
            auto* midiClip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, clipId));
            double noteStart = -1.0;
            if (midiClip != nullptr && midiClip->getSequence().getNumNotes() > 0)
                noteStart = midiClip->getSequence().getNotes()[0]->getStartBeat().inBeats();

            const auto offsetAfter = clip->getPosition().getOffset().inSeconds();
            TempoMapController tempoMap(edit);
            const double tempoAtBarOne = tempoMap.getBpmAtBeat(0.0);
            const double barStart = tempoMap.getBarStartBeatForBeat(0.0);

            ok = receipt.ok
                 && std::abs(noteStart) < 0.05
                 && std::abs(offsetAfter - pickupSeconds) < 0.05
                 && std::abs(tempoAtBarOne - takeBpm) < 0.1
                 && std::abs(barStart) < 1.0e-6;

            if (! ok)
                detail << " noteStart=" << juce::String(noteStart, 3)
                       << " offset=" << juce::String(offsetAfter, 3)
                       << " bpm=" << juce::String(tempoAtBarOne, 2);
        }

        check("A6-14 a one-beat pickup puts bar 1 at the first downbeat" + detail,
              wroteFile && clip != nullptr && ok);
    }

    // GAP-10: a clip whose source file was deleted fails extraction quickly with the plain error
    // both synchronously and in an async job, without entering a render loop.
    {
        ScopedTestDir localDir("missing");
        const auto missingFile = localDir.dir.getChildFile("deleted-source.wav");
        const bool wroteFile = writeWavFile(missingFile, makeToneBuffer(1.0, 440.0, 48000.0), 48000.0);
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addAudioTrack("Deleted Source");
        auto* clip = track != nullptr && wroteFile
                         ? dynamic_cast<te::WaveAudioClip*>(
                               testSession.getProjectController().importAudioFile(*track, missingFile, 0.0))
                         : nullptr;
        const bool deleted = clip != nullptr && missingFile.deleteFile();

        bool directOk = false;
        bool syncOk = false;
        bool asyncOk = false;
        juce::String detail;

        if (deleted) {
            const double directStarted = nowMs();
            juce::AudioBuffer<float> buffer;
            double sampleRate = 0.0;
            juce::String extractError;
            const bool extracted = AudioToMidiWorkflow::extractClipAudio(edit, *clip, buffer, sampleRate, extractError);
            const double directMs = nowMs() - directStarted;
            directOk = ! extracted && extractError == "The clip's audio file is missing." && directMs < 2000.0;

            CommandService service(testSession);
            const double syncStarted = nowMs();
            const auto syncArgs = makeAudioToMidiArgs("clipId", clip->itemID.toString(), false);
            const auto syncResult = service.execute("audio.toMidi", syncArgs);
            const double syncMs = nowMs() - syncStarted;
            syncOk = syncResult.status == "rejected"
                     && syncResult.errorMessage == "The clip's audio file is missing."
                     && syncMs < 2000.0;

            const double asyncStarted = nowMs();
            const auto asyncArgs = makeAudioToMidiArgs("clipId", clip->itemID.toString(), true);
            const auto startedJob = service.execute("audio.toMidi", asyncArgs);
            const auto jobId = property(startedJob.readback, "jobId").toString();
            bool asyncFinished = false;
            juce::String asyncError;

            if (startedJob.status == "applied" && jobId.isNotEmpty()) {
                juce::var finalReadback;
                asyncFinished = waitForJob(service, jobId, finalReadback, 4000);
                asyncError = property(finalReadback, "error").toString();
                asyncOk = asyncFinished
                          && property(finalReadback, "state").toString() == "failed"
                          && ! static_cast<bool>(property(finalReadback, "success"))
                          && asyncError == "The clip's audio file is missing.";
            }

            const double asyncMs = nowMs() - asyncStarted;
            asyncOk = asyncOk && asyncMs < 2000.0;

            if (! (directOk && syncOk && asyncOk))
                detail << " direct=" << juce::String(directOk ? 1 : 0)
                       << "(" << extractError << ", " << juce::String(directMs, 0) << "ms)"
                       << " sync=" << juce::String(syncOk ? 1 : 0)
                       << "(" << syncResult.errorMessage << ", " << juce::String(syncMs, 0) << "ms)"
                       << " async=" << juce::String(asyncOk ? 1 : 0)
                       << "(" << asyncError << ", " << juce::String(asyncMs, 0) << "ms)";
        }

        check("GAP-10 a missing clip source file fails extraction within 2 s, sync and async" + detail,
              wroteFile && clip != nullptr && deleted && directOk && syncOk && asyncOk);
    }

    //==========================================================================
    // Phase 0 E-band: plain presets, band picks, two live voices, and the dialog.
    //==========================================================================
    {
        const auto* drums = komites::KomitesPresets::firstForRole("drums");
        const auto* bass = komites::KomitesPresets::firstForRole("bass");
        const auto* guitar = komites::KomitesPresets::firstForFamily("Guitar");
        const auto* keys = komites::KomitesPresets::firstForFamily("Keys");

        const juce::StringArray existingIds {
            "bass_slap", "bass_electric", "bass_upright", "bass_synth",
            "drums_funk", "drums_boombap", "drums_machine",
            "perc_latin", "perc_darbuka", "perc_tabla",
            "keys_rhodes", "keys_clav", "gtr_funk", "gtr_jazz",
            "orch_brass", "horn_sax", "wind_flute", "syn_lead", "keys_pad",
            "mal_vibes", "world_oud", "world_saz", "world_kanun", "world_ney",
            "world_accordion", "world_clarinet", "world_sitar", "world_kora",
        };

        bool existingFound = true;

        for (const auto& id : existingIds)
            existingFound = existingFound && komites::KomitesPresets::find(id) != nullptr;

        const bool presetsOk = drums != nullptr && juce::String(drums->label) == "Acoustic Kit"
                               && bass != nullptr && juce::String(bass->label) == "Electric Bass"
                               && guitar != nullptr && juce::String(guitar->label) == "Clean Guitar"
                               && keys != nullptr && juce::String(keys->label) == "Rhodes";

        check("P0-E1 the plain presets come first", presetsOk && existingFound);
    }

    {
        const auto mixed = bandPickIds({ "Drum", "bass", "Piano", "guitar", "bass" });
        const auto combined = bandPickIds({ "Drum", "bass", "Piano", "guitar", "bass", "bass+drums" });
        const auto empty = bandPickIds({});

        check("P0-E2 band entries map to picks",
              mixed == juce::StringArray { "drums", "bass", "keys", "guitar" }
                  && combined == juce::StringArray { "drums+bass", "keys", "guitar" }
                  && empty == juce::StringArray { "drums", "bass" });
    }

    {
        ScopedTestDir localDir("p0-e2-combined");
        AudioSession local(false);
        te::AudioTrack* humTrack = nullptr;
        auto* humClip = makeTestHumClip(local, localDir.dir, humTrack);

        AudioToMidiApplyOptions options;
        options.writeMidi = false;
        options.writePitchBends = false;
        options.applyTempo = false;
        options.applyChords = false;
        options.buildBackingBand = true;
        options.bandInstruments = { "drums+bass" };
        options.asyncInstrumentLoad = false;
        options.undoLabel = "Hum to Band";

        const auto receipt = humClip != nullptr
                                 ? AudioToMidiWorkflow::applyToEdit(local, humClip,
                                                                    makeSimpleHumResult(), options)
                                 : AudioToMidiApplyReceipt();
        undo::sealOpenTransaction(local.getEdit());

        auto* controller = local.getKomitesController();
        const auto players = controller != nullptr ? controller->getPlayerTracks()
                                                   : juce::Array<te::AudioTrack*>();
        std::optional<komites::KomitesController::PlayerState> state;

        if (controller != nullptr && players.size() == 1)
            state = controller->getState(*players.getFirst());

        check("P0-E2 a drums-and-bass pick makes one player with the combined role",
              humClip != nullptr && receipt.ok && receipt.bandTrackIds.size() == 1
                  && players.size() == 1
                  && players.getFirst()->getName() == "Drums and Bass"
                  && state.has_value() && state->role == "bass+drums");
    }

    {
        ScopedTestDir localDir("p0-e3-third");
        AudioSession local(false);
        te::AudioTrack* humTrack = nullptr;
        auto* humClip = makeTestHumClip(local, localDir.dir, humTrack);

        AudioToMidiApplyOptions options;
        options.writeMidi = false;
        options.writePitchBends = false;
        options.applyTempo = false;
        options.applyChords = false;
        options.buildBackingBand = true;
        options.bandInstruments = { "drums", "bass", "keys" };
        options.asyncInstrumentLoad = false;
        options.undoLabel = "Hum to Band";

        const auto receipt = humClip != nullptr
                                 ? AudioToMidiWorkflow::applyToEdit(local, humClip,
                                                                    makeSimpleHumResult(), options)
                                 : AudioToMidiApplyReceipt();
        undo::sealOpenTransaction(local.getEdit());

        auto* controller = local.getKomitesController();
        auto& project = local.getProjectController();
        const auto players = controller != nullptr ? controller->getPlayerTracks()
                                                   : juce::Array<te::AudioTrack*>();
        te::AudioTrack* drumsTrack = nullptr;
        te::AudioTrack* bassTrack = nullptr;
        te::AudioTrack* keysTrack = nullptr;

        for (auto* player : players) {
            if (player == nullptr)
                continue;

            const auto name = player->getName();

            if (name == "Acoustic Kit")
                drumsTrack = player;
            else if (name == "Electric Bass")
                bassTrack = player;
            else if (name == "Rhodes")
                keysTrack = player;
        }

        const bool liveOk = drumsTrack != nullptr && bassTrack != nullptr
                            && (project.isTrackArmed(*drumsTrack) || project.isTrackMonitoring(*drumsTrack))
                            && (project.isTrackArmed(*bassTrack) || project.isTrackMonitoring(*bassTrack));
        const bool keysStagedOk = keysTrack != nullptr
                                  && ! project.isTrackArmed(*keysTrack)
                                  && ! project.isTrackMonitoring(*keysTrack)
                                  && receipt.stagedTrackIds.contains(keysTrack->itemID.toString());

        check("P0-E3 the third pick is created but waits",
              humClip != nullptr && receipt.ok && players.size() == 3
                  && receipt.bandTrackIds.size() == 3 && liveOk && keysStagedOk
                  && receipt.summary.contains("wait: two players can play at once."));
    }

    {
        ScopedTestDir localDir("p0-e3-live");
        AudioSession local(false);
        te::AudioTrack* humTrack = nullptr;
        auto* humClip = makeTestHumClip(local, localDir.dir, humTrack);
        auto* controller = local.getKomitesController();
        auto& project = local.getProjectController();
        auto* existingA = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;
        auto* existingB = controller != nullptr ? controller->createPlayer("drums_funk") : nullptr;

        if (existingA != nullptr)
            project.setTrackMonitoring(*existingA, true);
        if (existingB != nullptr)
            project.setTrackArmed(*existingB, true);

        undo::sealOpenTransaction(local.getEdit());

        AudioToMidiApplyOptions options;
        options.writeMidi = false;
        options.writePitchBends = false;
        options.applyTempo = false;
        options.applyChords = false;
        options.buildBackingBand = true;
        options.bandInstruments = { "drums" };
        options.asyncInstrumentLoad = false;
        options.undoLabel = "Hum to Band";

        const auto receipt = humClip != nullptr
                                 ? AudioToMidiWorkflow::applyToEdit(local, humClip,
                                                                    makeSimpleHumResult(), options)
                                 : AudioToMidiApplyReceipt();
        undo::sealOpenTransaction(local.getEdit());

        const auto players = controller != nullptr ? controller->getPlayerTracks()
                                                   : juce::Array<te::AudioTrack*>();
        te::AudioTrack* newDrums = nullptr;

        for (auto* player : players)
            if (player != nullptr && player != existingA && player != existingB)
                newDrums = player;

        const bool stagedOk = newDrums != nullptr
                              && ! project.isTrackArmed(*newDrums)
                              && ! project.isTrackMonitoring(*newDrums)
                              && receipt.stagedTrackIds.size() == 1
                              && receipt.stagedTrackIds.contains(newDrums->itemID.toString());

        check("P0-E3 players already live use up the voices",
              humClip != nullptr && receipt.ok && existingA != nullptr && existingB != nullptr
                  && newDrums != nullptr && stagedOk);
    }

    {
        ScopedTestDir localDir("p0-e4-dialog");
        AudioSession local(false);
        te::AudioTrack* humTrack = nullptr;
        auto* humClip = makeTestHumClip(local, localDir.dir, humTrack);
        NormaLookAndFeel laf;
        bool ok = humClip != nullptr;

        if (ok) {
            HumToBandDialog dialog(local, humClip->itemID, AudioToMidiMode::melodyMonophonic, laf);
            dialog.waitForAnalysis();

            const auto defaults = dialog.buildApplyOptionsForTests(true, true);
            const bool defaultOk = defaults.bandInstruments == juce::StringArray { "drums", "bass" }
                                   && dialog.getBandNoteTextForTests().isEmpty();

            dialog.setBandTogglesForTests(true, true, true, false, false);
            const auto combined = dialog.buildApplyOptionsForTests(true, true);
            const bool combinedOk = combined.bandInstruments == juce::StringArray { "drums+bass" }
                                    && dialog.getBandNoteTextForTests().isEmpty();

            // One player for both only means something when both are chosen.
            dialog.setBandTogglesForTests(true, false, true, false, false);
            const bool aloneOk = dialog.buildApplyOptionsForTests(true, true).bandInstruments
                                 == juce::StringArray { "drums" };

            dialog.setBandTogglesForTests(true, true, true, true, true);
            const bool noteOk = dialog.buildApplyOptionsForTests(true, true).bandInstruments
                                    == juce::StringArray { "drums+bass", "keys", "guitar" }
                                && dialog.getBandNoteTextForTests()
                                       == "Two players can play live at once. The others wait.";

            ok = defaultOk && combinedOk && aloneOk && noteOk;
        }

        check("P0-E4 the dialog sends drums and bass by default, and one combined pick when asked", ok);
    }

    // A2M-S3: a transcription makes a sound. Melody, bass, chords and beatbox each land on a new
    // track that can be heard as it is.
    for (const auto mode : { AudioToMidiMode::melodyMonophonic, AudioToMidiMode::bassMonophonic,
                             AudioToMidiMode::polyphonic, AudioToMidiMode::drumsPercussion }) {
        ScopedTestDir localDir("a2m-s3-sound");
        AudioSession local(false);
        te::AudioTrack* humTrack = nullptr;
        auto* humClip = makeTestHumClip(local, localDir.dir, humTrack);

        auto result = makeSimpleHumResult();
        result.audioDurationSeconds = 2.0;
        result.resolvedMode = mode;
        const int pitch = mode == AudioToMidiMode::drumsPercussion ? 36
                          : mode == AudioToMidiMode::bassMonophonic ? 40 : 60;

        for (int i = 0; i < 4; ++i) {
            TranscribedNote note;
            note.pitch = pitch;
            note.velocity = 100;
            note.startSeconds = 0.5 * i;
            note.durationSeconds = 0.4;
            result.notes.push_back(note);
        }

        AudioToMidiApplyOptions options;
        options.writeMidi = true;
        options.writePitchBends = false;
        options.applyTempo = false;
        options.applyChords = false;
        options.asyncInstrumentLoad = false;

        const auto receipt = humClip != nullptr
                                 ? AudioToMidiWorkflow::applyToEdit(local, humClip, result, options)
                                 : AudioToMidiApplyReceipt();
        undo::sealOpenTransaction(local.getEdit());

        float peak = 0.0f;
        auto* midiTrack = te::findAudioTrackForID(local.getEdit(),
                                                  te::EditItemID::fromString(receipt.midiTrackId));

        if (midiTrack != nullptr) {
            const auto wav = localDir.dir.getChildFile("rendered.wav");
            juce::Array<te::Track*> tracks;
            tracks.add(midiTrack);

            if (analysis::renderRangeToWav(local.getEdit(), tracks, false,
                                           te::TimeRange(te::TimePosition(),
                                                         te::TimePosition::fromSeconds(2.0)),
                                           wav)) {
                juce::AudioFormatManager formats;
                formats.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(wav));

                if (reader != nullptr) {
                    juce::AudioBuffer<float> audio(static_cast<int>(reader->numChannels),
                                                   static_cast<int>(reader->lengthInSamples));
                    reader->read(&audio, 0, audio.getNumSamples(), 0, true, true);
                    peak = audio.getMagnitude(0, audio.getNumSamples());
                }
            }
        }

        check("A2M-S3 " + AudioToMidiEngine::modeLabel(mode) + " notes can be heard (peak "
                  + juce::String(peak, 3) + ")",
              receipt.ok && receipt.noteCount == 4 && midiTrack != nullptr
                  && ProjectController::isMidiTrack(*midiTrack) && peak > 0.01f);
    }
}

} // namespace kantus::tests
