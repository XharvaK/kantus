#include "tests/NightSessionSelfTests.h"

#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/FreezeController.h"
#include "engine/KomitesEngineService.h"
#include "engine/LoopbackServer.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/RecordController.h"
#include "engine/SessionSafety.h"
#include "engine/UserSettingsStore.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

using CheckCallback = std::function<void(const juce::String&, bool)>;

constexpr double kTestSampleRate = 48000.0;
constexpr int kQuickBlockSamples = 4800;
constexpr int kQuickPreBlocks = 20;
constexpr int kQuickPostBlocks = 4;
constexpr double kQuickPunchBeat = 4.0;

float rampValue(std::int64_t index)
{
    return static_cast<float>(std::fmod(static_cast<double>(index) * 1.0e-6, 0.9));
}

juce::String withReason(const juce::String& base, bool ok, const juce::String& reason)
{
    return ok || reason.isEmpty() ? base : base + " (" + reason + ")";
}

template <typename Predicate>
bool pumpUntil(Predicate&& predicate, int timeoutMs)
{
    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();
    const auto deadline = juce::Time::getMillisecondCounterHiRes() + static_cast<double>(timeoutMs);

    while (juce::Time::getMillisecondCounterHiRes() < deadline) {
        if (messageManager != nullptr && messageManager->isThisTheMessageThread())
            messageManager->runDispatchLoopUntil(5);
        else
            juce::Thread::sleep(5);

        if (predicate())
            return true;
    }

    return predicate();
}

bool writeSineWav(const juce::File& file, double freqHz, double seconds)
{
    const int numSamples = static_cast<int>(kTestSampleRate * seconds);
    if (numSamples <= 0)
        return false;

    juce::AudioBuffer<float> buffer(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(
            std::sin(twoPi * freqHz * static_cast<double>(i) / kTestSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);
    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(kTestSampleRate)
                                          .withNumChannels(buffer.getNumChannels())
                                          .withBitsPerSample(24));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

bool writeMonoWavConstant(const juce::File& file, double sampleRate, int totalSamples, float value)
{
    if (totalSamples <= 0)
        return false;

    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);
    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(sampleRate)
                                          .withNumChannels(1)
                                          .withBitsPerSample(24));
    if (writer == nullptr)
        return false;

    const int chunkSamples = juce::jmin(totalSamples, 48000);
    juce::AudioBuffer<float> chunk(1, chunkSamples);
    for (int i = 0; i < chunkSamples; ++i)
        chunk.setSample(0, i, value);

    for (int written = 0; written < totalSamples;) {
        const int count = juce::jmin(chunkSamples, totalSamples - written);
        if (! writer->writeFromAudioSampleBuffer(chunk, 0, count))
            return false;
        written += count;
    }

    return true;
}

bool writeRampMonoWav(const juce::File& file, double sampleRate, std::int64_t startIndex, int count)
{
    if (count <= 0)
        return false;

    juce::AudioBuffer<float> buffer(1, count);
    auto* samples = buffer.getWritePointer(0);
    for (int i = 0; i < count; ++i)
        samples[i] = rampValue(startIndex + i);

    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);
    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(sampleRate)
                                          .withNumChannels(1)
                                          .withBitsPerSample(24));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, count);
}

bool readFirstChannel(const juce::File& file, std::vector<float>& samples)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int count = static_cast<int>(reader->lengthInSamples);
    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), count);

    if (! reader->read(&buffer, 0, count, 0, true, true))
        return false;

    samples.assign(buffer.getReadPointer(0), buffer.getReadPointer(0) + count);
    return true;
}

te::WaveAudioClip* lastWaveClip(te::AudioTrack& track)
{
    return track.getClips().isEmpty() ? nullptr
                                      : dynamic_cast<te::WaveAudioClip*>(track.getClips().getLast());
}

void startQuickPunch(AudioSession& session, te::AudioTrack& track)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    controller.setTrackArmed(track, true);
    // A new track's Input 1 binding can need the device layout it requests, which arrives on
    // a later message-loop turn; in the app that turn always comes before a take.
    if (! controller.isTrackArmed(track))
        pumpUntil([&controller, &track] {
            controller.setTrackArmed(track, true);
            return controller.isTrackArmed(track);
        }, 2000);
    PunchController::setAllowQuickPunchIn(edit, nullptr, true);
    session.resetQuickPunchCapture();
    edit.getTransport().stop(false, false);
    edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
    edit.getTransport().play(false);
    // The ring records only while its armed flag is set, which the session refreshes on a
    // mutation or its timer. Refresh it now, so the blocks pushed next are not dropped
    // depending on whether some async update happened to run first.
    session.notifySessionMutated();
}

void stopQuickPunch(AudioSession& session, te::AudioTrack& track)
{
    auto& edit = session.getEdit();
    session.getProjectController().setTrackArmed(track, false);
    PunchController::setAllowQuickPunchIn(edit, nullptr, false);
    edit.getTransport().stop(false, false);
    session.resetQuickPunchCapture();
    session.getProjectController().deleteTrack(track);
}

void pushRampBlocks(AudioSession& session, std::int64_t& next, int blocks)
{
    for (int block = 0; block < blocks; ++block) {
        std::vector<float> left(static_cast<std::size_t>(kQuickBlockSamples));
        std::vector<float> right(static_cast<std::size_t>(kQuickBlockSamples));

        for (int i = 0; i < kQuickBlockSamples; ++i) {
            left[static_cast<std::size_t>(i)] = rampValue(next + i);
            right[static_cast<std::size_t>(i)] = left[static_cast<std::size_t>(i)];
        }

        const float* pointers[2] { left.data(), right.data() };
        session.appendQuickPunchInputBlock(pointers, 2, kQuickBlockSamples);
        next += kQuickBlockSamples;
    }
}

void testFreezeCancelRestoresBypass(AudioSession& session, const juce::File& tempDir,
                                    const CheckCallback& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    const auto wav = tempDir.getChildFile("f4_freeze_source.wav");
    auto* track = controller.addAudioTrack("F4 Freeze Cancel");
    const int busNumber = controller.allocateNextAuxBusNumber();
    auto* bus = controller.addAuxBusTrack("F4 Freeze Bus", busNumber);

    bool ok = false;
    juce::String reason;

    if (track == nullptr || bus == nullptr) {
        reason = "track or bus could not be created";
    } else if (! writeSineWav(wav, 220.0, 0.5)) {
        reason = "source wav could not be written";
    } else {
        const bool imported = controller.importAudioFile(*track, wav, 0.0) != nullptr;
        auto sendPtr = edit.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
        auto* send = dynamic_cast<te::AuxSendPlugin*>(sendPtr.get());
        if (send != nullptr) {
            send->busNumber = busNumber;
            send->setGainDb(-6.0f);
            track->pluginList.insertPlugin(sendPtr, track->pluginList.size(), nullptr);
        }

        auto* volume = track->getVolumePlugin();
        if (volume != nullptr)
            volume->setVolumeDb(-6.0f);

        if (! imported || volume == nullptr || send == nullptr) {
            reason = "source import or plugins failed";
        } else {
            FreezeController freeze(edit);
            const bool started = freeze.freezeAsync(*track, true, false);
            bool bypassSet = false;
            bool restored = false;

            if (started) {
                bypassSet = ! volume->isEnabled() && ! send->isEnabled();
                freeze.cancelFreeze();
                restored = pumpUntil([volume, send] {
                    return volume->isEnabled() && send->isEnabled();
                }, 3000);
            }

            ok = started && bypassSet && restored;
            if (! ok)
                reason = "started=" + juce::String(started ? 1 : 0)
                         + " bypassSet=" + juce::String(bypassSet ? 1 : 0)
                         + " restored=" + juce::String(restored ? 1 : 0);
        }
    }

    if (track != nullptr && te::getAllTracks(edit).contains(track))
        controller.deleteTrack(*track);
    if (bus != nullptr && te::getAllTracks(edit).contains(bus))
        controller.deleteTrack(*bus);
    wav.deleteFile();

    check(withReason("A1-01 cancelling a freeze restores the fader and post-fader send", ok, reason), ok);
}

void testHostedAudioFormat(AudioSession& session, const CheckCallback& check)
{
    auto* service = session.getKomitesService();
    auto* hub = service != nullptr ? service->getHub().get() : nullptr;
    bool ok = false;
    juce::String reason;

    if (hub == nullptr) {
        reason = "no Komites hub";
    } else {
        const double previousRate = hub->getSampleRate();
        if (session.isHostedAudioRunning())
            session.stopHostedAudio();

        juce::String error;
        const bool started = session.startHostedAudio(96000.0, 256, &error);
        const double rate = hub->getSampleRate();
        const bool running = session.isHostedAudioRunning();
        if (session.isHostedAudioRunning())
            session.stopHostedAudio();
        if (service != nullptr)
            service->setDeviceFormat(previousRate > 8000.0 ? previousRate : 48000.0, 512);

        ok = started && running && std::abs(rate - 96000.0) < 0.5;
        if (! ok)
            reason = "started=" + juce::String(started ? 1 : 0)
                     + " running=" + juce::String(running ? 1 : 0)
                     + " rate=" + juce::String(rate, 1)
                     + (error.isNotEmpty() ? " error=" + error : juce::String());
    }

    check(withReason("A1-03 starting hosted audio at 96 kHz gives the Komites service 96 kHz",
                     ok, reason),
          ok);
}

void testHostedAudioRunningFlag(AudioSession& session, const CheckCallback& check)
{
    bool ok = false;
    juce::String reason;

    if (session.isHostedAudioRunning()) {
        reason = "hosted audio was already running";
    } else {
        juce::String error;
        const bool started = session.startHostedAudio(48000.0, 256, &error);
        bool running = false;
        bool finite = false;

        if (started) {
            running = session.isHostedAudioRunning();
            juce::AudioBuffer<float> buffer(2, 256);
            for (int i = 0; i < 256; ++i) {
                const float sample = 0.1f * static_cast<float>(
                    std::sin(juce::MathConstants<double>::twoPi * 220.0 * i / 48000.0));
                buffer.setSample(0, i, sample);
                buffer.setSample(1, i, sample);
            }

            juce::MidiBuffer midi;
            session.processHostedBlock(buffer, midi);
            finite = std::isfinite(buffer.getMagnitude(0, 256))
                     && std::isfinite(buffer.getMagnitude(1, 256));
            session.stopHostedAudio();
        }

        if (session.isHostedAudioRunning())
            session.stopHostedAudio();

        ok = started && running && finite && ! session.isHostedAudioRunning();
        if (! ok)
            reason = "started=" + juce::String(started ? 1 : 0)
                     + " running=" + juce::String(running ? 1 : 0)
                     + " finite=" + juce::String(finite ? 1 : 0)
                     + (error.isNotEmpty() ? " error=" + error : juce::String());
    }

    check(withReason("A1-10 the hosted audio running flag follows the hosted device cleanly",
                     ok, reason),
          ok);
}

void testQuickPunchAsync(AudioSession& session, const juce::File& tempDir,
                         const CheckCallback& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    // A headless session has live inputs only while hosted audio runs; without it each take
    // depends on a playback context some earlier check happened to leave allocated.
    juce::String hostedError;
    const bool hostedStarted = session.startHostedAudio(kTestSampleRate, 512, &hostedError);
    struct HostedStop {
        AudioSession& target;
        bool active;
        ~HostedStop() { if (active) target.stopHostedAudio(); }
    } hostedStop { session, hostedStarted };

    // A short take: the async merge must produce the same ramp samples as the old synchronous merge.
    {
        auto* track = controller.addAudioTrack("F4 QuickPunch Short");
        bool ok = false;
        juce::String reason;

        if (track == nullptr) {
            reason = "track could not be created";
        } else {
            startQuickPunch(session, *track);
            std::int64_t feederNext = 0;
            pushRampBlocks(session, feederNext, kQuickPreBlocks);
            session.beginQuickPunchCapture(kQuickPunchBeat);
            const auto expected = feederNext;
            const auto retained = session.getQuickPunchCaptureInfo().retainedSeconds;
            pushRampBlocks(session, feederNext, kQuickPostBlocks);
            session.endQuickPunchCapture();

            const auto takeFile = tempDir.getChildFile("f4_qp_short_take.wav");
            const std::int64_t takeStart = expected + 2 * kQuickBlockSamples;
            const int takeSamples = 24000;
            const bool wrote = writeRampMonoWav(takeFile, kTestSampleRate, takeStart, takeSamples);
            const auto punchTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kQuickPunchBeat));
            auto clip = wrote
                            ? track->insertWaveClip(
                                  "F4 QP Take", takeFile,
                                  te::ClipPosition { { punchTime,
                                                       punchTime + te::TimeDuration::fromSeconds(1.0) },
                                                     {} },
                                  false)
                            : te::WaveAudioClip::Ptr {};

            if (clip == nullptr) {
                reason = "take could not be written or inserted";
            } else {
                session.addQuickPunchPassClipForTest(*clip);
                const bool scheduled = session.applyQuickPunchPreRollAsync();
                const bool finished = pumpUntil([&session] {
                    return ! session.isAsyncSessionWorkPendingForTest();
                }, 5000);
                auto* mergedClip = lastWaveClip(*track);
                std::vector<float> samples;

                if (! scheduled) {
                    reason = "async merge did not start";
                } else if (! finished) {
                    reason = "async merge did not finish";
                } else if (mergedClip == nullptr || mergedClip->getOriginalFile() == takeFile) {
                    reason = "take was not replaced";
                } else if (! readFirstChannel(mergedClip->getOriginalFile(), samples)) {
                    reason = "merged file could not be read";
                } else {
                    const auto retainedSamples = static_cast<std::int64_t>(
                        std::llround(retained * kTestSampleRate));
                    const auto expectedLength = static_cast<std::size_t>(retainedSamples + takeSamples);
                    const std::int64_t base = takeStart - retainedSamples;
                    double worst = 0.0;

                    for (std::size_t k = 0; k < juce::jmin(samples.size(), expectedLength); ++k) {
                        const double deviation = std::abs(
                            static_cast<double>(samples[k])
                            - rampValue(base + static_cast<std::int64_t>(k)));
                        worst = std::max(worst, deviation);
                    }

                    const bool lengthOk = samples.size() == expectedLength;
                    const bool samplesOk = worst <= 3.0e-7;
                    const bool offsetOk = std::abs(mergedClip->getPosition().getOffset().inSeconds()
                                                   - retained) < 0.02;
                    ok = lengthOk && samplesOk && offsetOk;
                    if (! ok)
                        reason = "length=" + juce::String(static_cast<int>(samples.size()))
                                 + "/" + juce::String(static_cast<int>(expectedLength))
                                 + " worst=" + juce::String(worst, 9)
                                 + " offsetOk=" + juce::String(offsetOk ? 1 : 0);
                }
            }

            stopQuickPunch(session, *track);
        }

        check(withReason("A1-04 the async Quick Punch merge keeps the pre-roll samples", ok, reason),
              ok);
    }

    // A two-minute take: the message-thread part of the merge stays short while the file work runs
    // on the worker.
    {
        auto* track = controller.addAudioTrack("F4 QuickPunch Long");
        bool ok = false;
        juce::String reason;

        if (track == nullptr) {
            reason = "track could not be created";
        } else {
            startQuickPunch(session, *track);
            for (int block = 0; block < kQuickPreBlocks; ++block)
                session.pushQuickPunchBlockForTest(kQuickBlockSamples, 0.25f);
            session.beginQuickPunchCapture(kQuickPunchBeat);
            for (int block = 0; block < kQuickPostBlocks; ++block)
                session.pushQuickPunchBlockForTest(kQuickBlockSamples, 0.5f);
            session.endQuickPunchCapture();

            const auto takeFile = tempDir.getChildFile("f4_qp_long_take.wav");
            const int longSamples = static_cast<int>(kTestSampleRate * 120.0);
            const bool wrote = writeMonoWavConstant(takeFile, kTestSampleRate, longSamples, 0.5f);
            const auto punchTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kQuickPunchBeat));
            auto clip = wrote
                            ? track->insertWaveClip(
                                  "F4 QP Long Take", takeFile,
                                  te::ClipPosition { { punchTime,
                                                       punchTime + te::TimeDuration::fromSeconds(120.0) },
                                                     {} },
                                  false)
                            : te::WaveAudioClip::Ptr {};

            if (clip == nullptr) {
                reason = "long take could not be written or inserted";
            } else if (! controller.isTrackArmed(*track)) {
                reason = "the track could not be armed (no Input 1 binding)";
            } else {
                session.addQuickPunchPassClipForTest(*clip);
                const auto startedAt = juce::Time::getMillisecondCounterHiRes();
                const bool scheduled = session.applyQuickPunchPreRollAsync();
                const double messageThreadMs = juce::Time::getMillisecondCounterHiRes() - startedAt;
                const bool finished = pumpUntil([&session] {
                    return ! session.isAsyncSessionWorkPendingForTest();
                }, 15000);
                auto* mergedClip = lastWaveClip(*track);
                const bool replaced = mergedClip != nullptr
                                      && mergedClip->getOriginalFile() != takeFile;
                ok = scheduled && messageThreadMs < 20.0 && finished && replaced;
                if (! ok)
                    reason = "scheduled=" + juce::String(scheduled ? 1 : 0)
                             + " ms=" + juce::String(messageThreadMs, 2)
                             + " finished=" + juce::String(finished ? 1 : 0)
                             + " replaced=" + juce::String(replaced ? 1 : 0);
            }

            stopQuickPunch(session, *track);
        }

        check(withReason("A1-04 the message-thread part of a 2-minute Quick Punch merge is under 20 ms",
                         ok, reason),
              ok);
    }
}

void testTakeLevelOffMessageThread(AudioSession& session, const juce::File& tempDir,
                                   const CheckCallback& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto* track = controller.addAudioTrack("F4 Take Level");
    const auto takeFile = tempDir.getChildFile("f4_quiet_take.wav");
    bool ok = false;
    juce::String reason;

    session.consumeAudioNotice();

    if (track == nullptr) {
        reason = "track could not be created";
    } else if (! writeMonoWavConstant(takeFile, kTestSampleRate, 48000, 0.02f)) {
        reason = "quiet take could not be written";
    } else {
        const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
        auto clip = track->insertWaveClip(
            "F4 Quiet Take", takeFile,
            te::ClipPosition { { start, start + te::TimeDuration::fromSeconds(1.0) }, {} },
            false);

        if (clip == nullptr) {
            reason = "clip could not be inserted";
        } else {
            juce::ReferenceCountedArray<te::Clip> recorded;
            recorded.add(clip.get());
            session.simulateRecordingFinishedForTest(track->itemID, recorded);

            const bool immediateEmpty = session.consumeAudioNotice().isEmpty();
            juce::String notice;
            const bool arrived = pumpUntil([&session, &notice] {
                notice = session.consumeAudioNotice();
                return notice.isNotEmpty();
            }, 5000);
            const bool finished = pumpUntil([&session] {
                return ! session.isAsyncSessionWorkPendingForTest();
            }, 5000);

            ok = immediateEmpty && arrived && finished && notice.containsIgnoreCase("quiet");
            if (! ok)
                reason = "immediateEmpty=" + juce::String(immediateEmpty ? 1 : 0)
                         + " arrived=" + juce::String(arrived ? 1 : 0)
                         + " finished=" + juce::String(finished ? 1 : 0)
                         + " notice='" + notice + "'";
        }
    }

    pumpUntil([&session] { return ! session.isAsyncSessionWorkPendingForTest(); }, 5000);
    if (track != nullptr && te::getAllTracks(edit).contains(track))
        controller.deleteTrack(*track);
    takeFile.deleteFile();

    check(withReason("A1-05 recordingFinished returns before the take peak is measured and posts the notice later",
                     ok, reason),
          ok);
}

void testCapabilityExport(AudioSession& session, const juce::File& tempDir,
                          const CheckCallback& check)
{
    auto& transport = session.getEdit().getTransport();
    const auto capRoot = tempDir.getChildFile("f4_capabilities");
    capRoot.createDirectory();
    const auto cacheFile = capRoot.getChildFile("vst3-cache.xml");
    const auto settingsFile = capRoot.getChildFile("settings.xml");
    bool ok = false;
    juce::String reason;

    {
        PluginHostManager host(session.getEngine(), cacheFile, settingsFile);
        host.setCapabilityExportDelaysForTest(15, 40);

        transport.stop(false, false);
        transport.setPosition(te::TimePosition::fromSeconds(0.0));
        transport.play(false);
        const bool playing = transport.isPlaying();
        host.startBuiltInCapabilityExportForTest();

        const auto until = juce::Time::getMillisecondCounterHiRes() + 250.0;
        while (juce::Time::getMillisecondCounterHiRes() < until)
            juce::MessageManager::getInstance()->runDispatchLoopUntil(5);

        const auto capabilityRoot = capRoot.getChildFile("Capabilities");
        const bool skippedWhilePlaying = ! capabilityRoot.getChildFile("INDEX.md").existsAsFile()
                                         && ! capabilityRoot.getChildFile("BuiltIn").isDirectory();

        transport.stop(false, false);

        const bool exported = pumpUntil([&host, &capabilityRoot] {
            return ! host.isCapabilityExportRunningForTest()
                   && capabilityRoot.getChildFile("INDEX.md").existsAsFile()
                   && capabilityRoot.getChildFile("Content").getChildFile("INDEX.md").existsAsFile()
                   && capabilityRoot.getChildFile("BuiltIn")
                          .getNumberOfChildFiles(juce::File::findFiles, "*.md") > 0;
        }, 10000);

        ok = playing && skippedWhilePlaying && exported;
        if (! ok)
            reason = "playing=" + juce::String(playing ? 1 : 0)
                     + " skipped=" + juce::String(skippedWhilePlaying ? 1 : 0)
                     + " exported=" + juce::String(exported ? 1 : 0);
    }

    transport.stop(false, false);
    check(withReason("A1-11 the capability export waits while the transport plays, then completes",
                     ok, reason),
          ok);
}

void testFreshSessionUndo(const CheckCallback& check)
{
    bool ok = false;
    juce::String reason;

    {
        AudioSession fresh(false);
        auto& undoManager = fresh.getEdit().getUndoManager();
        // Tracktion sorts the starter tracks on an async update; let it and the other
        // deferred work run, since that is where a stray first undo step came from.
        pumpUntil([] { return false; }, 1500);
        const bool canUndo = undoManager.canUndo();
        const bool dirty = fresh.getSessionSafety().isDirty();
        ok = ! canUndo && ! dirty;

        if (! ok)
            reason = "canUndo=" + juce::String(canUndo ? 1 : 0)
                     + " dirty=" + juce::String(dirty ? 1 : 0)
                     + " history=" + undoManager.getUndoDescriptions().joinIntoString(",");
    }

    check(withReason("GAP-6 a fresh session has nothing to undo and starts clean after its async updates", ok, reason), ok);
}

void testAppDataSandboxIsolation(AudioSession& session, const CheckCallback& check)
{
    const auto roaming = AppPaths::roamingDir();
    const auto local = AppPaths::localDir();
    const auto realRoaming = AppPaths::realRoamingDir();
    const auto realLocal = AppPaths::realLocalDir();
    const auto prefsFolder = session.getEngine().getPropertyStorage().getAppPrefsFolder();
    const auto settingsFile = UserSettingsStore::getDefaultFile();
    const auto komitesChild = UserSettingsStore::readChildCopy(settingsFile, "KomitesLive");

    const bool sandboxedOk = AppPaths::isSandboxed()
                             && roaming != realRoaming
                             && local != realLocal
                             && ! realRoaming.isAChildOf(roaming)
                             && (prefsFolder == roaming || prefsFolder.isAChildOf(roaming))
                             && ! prefsFolder.isAChildOf(realRoaming)
                             && UserSettingsStore::getDefaultFile().isAChildOf(roaming)
                             && LoopbackServer::getDefaultRunDir().isAChildOf(local)
                             && komitesChild != nullptr
                             && komitesChild->getIntAttribute("startAtLaunch", -1) == 0;

    check("Step1.2 test harness redirects app-data, local-data, and Tracktion Settings into sandbox",
          sandboxedOk);
}


} // namespace

void runNightSessionSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusNightSession_"
                                                 + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    testFreezeCancelRestoresBypass(session, tempDir, check);
    testHostedAudioFormat(session, check);
    testHostedAudioRunningFlag(session, check);
    testQuickPunchAsync(session, tempDir, check);
    testTakeLevelOffMessageThread(session, tempDir, check);
    testCapabilityExport(session, tempDir, check);
    testFreshSessionUndo(check);
    testAppDataSandboxIsolation(session, check);

    tempDir.deleteRecursively();
}


} // namespace kantus::tests
