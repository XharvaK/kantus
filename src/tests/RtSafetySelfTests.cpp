#include "tests/RtSafetySelfTests.h"

#include "dsp/KitPadSourcePlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr int kBlockSamples = 4800;
constexpr int kQuickPunchBlocksPerRing = 220;   // 22 s of audio, twice the 10 s ring
constexpr int kMidiWrapEvents = 16384 + 100;    // past the fixed MIDI ring capacity
constexpr double kConcurrentWriteBoundMs = 10.0;

// Counts log lines so the test can prove the callbacks never reach the logger.
class CountingLogger final : public juce::Logger {
public:
    int getLineCount() const noexcept { return lines.load(); }

protected:
    void logMessage(const juce::String&) override { lines.fetch_add(1); }

private:
    std::atomic<int> lines { 0 };
};

// Adds a fresh armed audio track, enables Quick Punch-In, starts playback and
// refreshes the rolling flags that the audio callback reads.
te::AudioTrack* startQuickPunchRolling(AudioSession& session)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto* track = controller.addAudioTrack("RT-01 Quick Punch");

    PunchController::setAllowQuickPunchIn(edit, nullptr, true);

    if (track != nullptr)
        controller.setTrackArmed(*track, true);

    edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
    edit.getTransport().play(false);
    session.notifySessionMutated();
    return track;
}

void stopQuickPunchRolling(AudioSession& session, te::AudioTrack* track)
{
    auto& edit = session.getEdit();
    edit.getTransport().stop(false, false);
    session.resetQuickPunchCapture();
    PunchController::setAllowQuickPunchIn(edit, nullptr, false);

    if (track != nullptr)
        session.getProjectController().setTrackArmed(*track, false);

    session.notifySessionMutated();
}

bool nearly(float actual, float expected)
{
    return std::abs(actual - expected) < 1.0e-6f;
}

void testQuickPunchRingPreallocatedZeroAlloc(AudioSession& session, const CheckFn& check)
{
    auto* track = startQuickPunchRolling(session);
    const auto before = session.getQuickPunchRingStorageForTest();

    std::vector<float> leftIn(kBlockSamples, 0.25f);
    std::vector<float> rightIn(kBlockSamples, 0.25f);
    std::vector<float> leftOut(kBlockSamples);
    std::vector<float> rightOut(kBlockSamples);
    const std::array<const float*, 2> inputs { leftIn.data(), rightIn.data() };
    std::array<float*, 2> outputs { leftOut.data(), rightOut.data() };

    std::uint64_t allocations = 0;
    {
        ScopedAllocationCounter counter;

        for (int block = 0; block < kQuickPunchBlocksPerRing; ++block)
            session.simulateAudioCallbackForTest(inputs.data(), 2, outputs.data(), 2, kBlockSamples);

        allocations = counter.getCount();
    }

    const auto after = session.getQuickPunchRingStorageForTest();

    // Starting a capture after the run reads the ring fill, which must be the full ring.
    session.beginQuickPunchCapture(0.0);
    const double retained = session.getQuickPunchCaptureInfo().retainedSeconds;
    session.endQuickPunchCapture();

    const bool sameStorage = after.channel == before.channel && after.capacity == before.capacity;

    check("Rt_QuickPunchRingPreallocatedZeroAlloc",
          allocations == 0 && sameStorage && before.capacity > 0
              && retained >= 9.99 && retained <= 10.01);

    stopQuickPunchRolling(session, track);
}

void testRetrospectiveZeroAllocAndWrap(AudioSession& session, const CheckFn& check)
{
    session.clearRetrospectiveCapture();

    std::vector<juce::MidiMessage> messages;
    messages.reserve(kMidiWrapEvents);

    for (int i = 0; i < kMidiWrapEvents; ++i)
        messages.push_back(juce::MidiMessage::noteOn(1, 36 + (i % 48), static_cast<juce::uint8>(100)));

    std::vector<float> leftIn(256, 0.1f);
    std::vector<float> rightIn(256, 0.1f);
    std::vector<float> leftOut(256);
    std::vector<float> rightOut(256);
    const std::array<const float*, 2> inputs { leftIn.data(), rightIn.data() };
    std::array<float*, 2> outputs { leftOut.data(), rightOut.data() };

    std::uint64_t allocations = 0;
    {
        ScopedAllocationCounter counter;

        for (int i = 0; i < kMidiWrapEvents; ++i) {
            session.simulateMidiMessageForTest(messages[static_cast<std::size_t>(i)]);

            if (i % 64 == 0)
                session.simulateAudioCallbackForTest(inputs.data(), 2, outputs.data(), 2, 256);
        }

        allocations = counter.getCount();
    }

    const auto events = session.captureRetrospectiveMidi(60.0);
    const bool inTimeOrder = std::is_sorted(events.begin(), events.end(),
                                            [](const AudioSession::RetrospectiveMidiEvent& a,
                                               const AudioSession::RetrospectiveMidiEvent& b) {
                                                return a.seconds < b.seconds;
                                            });
    const int newestPitch = 36 + ((kMidiWrapEvents - 1) % 48);
    const bool newestKept = ! events.empty() && events.back().pitch == newestPitch;

    juce::AudioBuffer<float> audio;
    double sampleRate = 0.0;
    const bool audioOk = session.captureRetrospectiveAudio(audio, sampleRate) && audio.getNumSamples() > 0;

    check("Rt_RetrospectiveAudioAndMidiZeroAlloc",
          allocations == 0 && events.size() == 16384 && inTimeOrder && newestKept && audioOk);
}

void testConcurrentReaderDoesNotBlockAudioCallback(AudioSession& session, const CheckFn& check)
{
    session.clearRetrospectiveCapture();

    std::vector<juce::MidiMessage> messages;

    for (int i = 0; i < 64; ++i)
        messages.push_back(juce::MidiMessage::noteOn(1, 48 + i % 12, static_cast<juce::uint8>(90)));

    std::atomic<bool> writerDone { false };
    std::uint64_t writerCalls = 0;
    std::uint64_t readerCalls = 0;
    double worstWriteMs = 0.0;

    std::thread writer([&] {
        std::vector<float> leftIn(kBlockSamples, 0.1f);
        std::vector<float> rightIn(kBlockSamples, 0.1f);
        std::vector<float> leftOut(kBlockSamples);
        std::vector<float> rightOut(kBlockSamples);
        const std::array<const float*, 2> inputs { leftIn.data(), rightIn.data() };
        std::array<float*, 2> outputs { leftOut.data(), rightOut.data() };

        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(400);

        while (std::chrono::steady_clock::now() < deadline) {
            const auto start = std::chrono::steady_clock::now();
            session.simulateAudioCallbackForTest(inputs.data(), 2, outputs.data(), 2, kBlockSamples);
            const auto elapsedMs = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - start).count();
            worstWriteMs = std::max(worstWriteMs, elapsedMs);
            ++writerCalls;

            session.simulateMidiMessageForTest(messages[writerCalls % messages.size()]);
        }

        writerDone.store(true);
    });

    std::thread reader([&] {
        while (! writerDone.load()) {
            juce::AudioBuffer<float> audio;
            double sampleRate = 0.0;
            session.captureRetrospectiveAudio(audio, sampleRate);
            session.captureRetrospectiveMidi(60.0);
            session.getQuickPunchCaptureInfo();

            if (++readerCalls % 16 == 0)
                session.clearRetrospectiveCapture();
        }
    });

    writer.join();
    reader.join();

    check("Rt_ConcurrentReaderDoesNotBlockAudioCallback",
          writerCalls > 0 && readerCalls > 0 && worstWriteMs < kConcurrentWriteBoundMs);
}

void testRetrospectiveCapturesAudioWhileStopped(AudioSession& session, const CheckFn& check)
{
    auto& transport = session.getEdit().getTransport();
    transport.stop(false, false);
    session.clearRetrospectiveCapture();

    std::vector<float> firstLeft(4800, 0.2f);
    std::vector<float> firstRight(4800, 0.2f);
    std::vector<float> secondLeft(2400, -0.4f);
    std::vector<float> secondRight(2400, -0.4f);
    std::vector<float> outLeft(4800);
    std::vector<float> outRight(4800);
    const std::array<const float*, 2> firstInputs { firstLeft.data(), firstRight.data() };
    const std::array<const float*, 2> secondInputs { secondLeft.data(), secondRight.data() };
    std::array<float*, 2> outputs { outLeft.data(), outRight.data() };

    session.simulateAudioCallbackForTest(firstInputs.data(), 2, outputs.data(), 2, 4800);
    session.simulateAudioCallbackForTest(secondInputs.data(), 2, outputs.data(), 2, 2400);

    juce::AudioBuffer<float> audio;
    double sampleRate = 0.0;
    const bool captured = session.captureRetrospectiveAudio(audio, sampleRate);

    const bool valuesOk = audio.getNumSamples() == 7200
                          && nearly(audio.getSample(0, 0), 0.2f)
                          && nearly(audio.getSample(1, 4799), 0.2f)
                          && nearly(audio.getSample(0, 4800), -0.4f)
                          && nearly(audio.getSample(1, 7199), -0.4f);

    check("Rt_RetrospectiveCapturesAudioWhileStopped",
          captured && ! transport.isPlaying() && sampleRate >= 8000.0 && valuesOk);
}

void testCallbacksEmitNoLogsOrStrings(AudioSession& session, const CheckFn& check)
{
    auto* track = startQuickPunchRolling(session);

    std::vector<float> leftIn(kBlockSamples, 0.25f);
    std::vector<float> rightIn(kBlockSamples, 0.25f);
    std::vector<float> leftOut(kBlockSamples);
    std::vector<float> rightOut(kBlockSamples);
    const std::array<const float*, 2> inputs { leftIn.data(), rightIn.data() };
    std::array<float*, 2> outputs { leftOut.data(), rightOut.data() };
    const auto noteOn = juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100));

    CountingLogger logger;
    auto* previousLogger = juce::Logger::getCurrentLogger();
    juce::Logger::setCurrentLogger(&logger);

    std::uint64_t allocations = 0;
    {
        ScopedAllocationCounter counter;

        for (int block = 0; block < 64; ++block) {
            session.simulateAudioCallbackForTest(inputs.data(), 2, outputs.data(), 2, kBlockSamples);
            session.simulateMidiMessageForTest(noteOn);
        }

        allocations = counter.getCount();
    }

    juce::Logger::setCurrentLogger(previousLogger);

    check("Rt_AudioAndMidiCallbacksEmitNoLogsOrStrings",
          logger.getLineCount() == 0 && allocations == 0);

    stopQuickPunchRolling(session, track);
}

// D-07 (P25 KitPad part): KitPadSourcePlugin builds its whole block of pad
// notes from an immutable snapshot. The probe proves the render path adds no
// heap allocation; if it fires, the fix is a capacity reservation.
// Result: the first run measured zero allocations over 48 blocks, so no
// capacity reservation was needed and the probe stays as the regression test.
void testKitPadSourceProcessAllocatesNothing(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    auto* conductor = controller.addAudioTrack("Rt Kit Conductor");
    auto* pad = controller.addAudioTrack("Rt Kit Pad");
    bool built = conductor != nullptr && pad != nullptr;

    if (built) {
        auto clip = conductor->insertMIDIClip(
            "Kit Notes",
            te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(2.0)),
            nullptr);
        built = clip != nullptr;

        if (clip != nullptr) {
            auto& undo = edit.getUndoManager();
            const auto& tempo = edit.tempoSequence;

            for (int i = 0; i < 64; ++i) {
                const double start = 0.01 * static_cast<double>(i);
                const double startBeat = tempo.toBeats(te::TimePosition::fromSeconds(start)).inBeats();
                const double endBeat = tempo.toBeats(te::TimePosition::fromSeconds(start + 0.05)).inBeats();
                clip->getSequence().addNote(36,
                                            te::BeatPosition::fromBeats(startBeat),
                                            te::BeatDuration::fromBeats(endBeat - startBeat),
                                            100,
                                            0,
                                            &undo);
            }
        }
    }

    te::Plugin::Ptr plugin;
    KitPadSourcePlugin* kitPad = nullptr;

    if (built) {
        plugin = edit.getPluginCache().createNewPlugin(
            KitPadSourcePlugin::create(conductor->itemID, 36, {}));
        kitPad = dynamic_cast<KitPadSourcePlugin*>(plugin.get());
        built = kitPad != nullptr;

        if (kitPad != nullptr)
            pad->pluginList.insertPlugin(plugin, 0, nullptr);
    }

    if (built) {
        // Build the immutable snapshot on the message thread before probing.
        for (int i = 0; i < 4; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    }

    std::uint64_t allocations = 0;
    int emittedEvents = 0;

    if (built) {
        kitPad->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 512 });

        te::MidiMessageArray midi;
        midi.reserve(256);
        juce::AudioBuffer<float> buffer(2, 512);
        buffer.clear();

        {
            ScopedAllocationCounter counter;

            for (int block = 0; block < 48; ++block) {
                midi.clear();
                const double start = static_cast<double>(block * 512) / 48000.0;
                const te::TimeRange range(
                    te::TimePosition::fromSeconds(start),
                    te::TimePosition::fromSeconds(start + 512.0 / 48000.0));
                te::PluginRenderContext context(&buffer, 0, 512, &midi, 0.0, range,
                                                true, false, false, false);
                kitPad->applyToBuffer(context);
                emittedEvents += midi.size();
            }

            allocations = counter.getCount();
        }

        kitPad->baseClassDeinitialise();
    }

    check("Rt_KitPadSource_ProcessAllocatesNothing",
          built && emittedEvents > 0 && allocations == 0);

    std::cout << "Rt: KitPad source emitted " << emittedEvents
              << " events over 48 blocks with " << allocations
              << " heap allocations (limit 0)\n";
    std::cout.flush();

    if (plugin != nullptr)
        plugin->deleteFromParent();
    if (pad != nullptr)
        controller.deleteTrack(*pad);
    if (conductor != nullptr)
        controller.deleteTrack(*conductor);
}

// P1 X1-12 + D-27: live hosted PluginNode graph with dense KitPadSource + StarterInstrument
// allocates zero times without any manual midi.reserve() in the test.
void testPluginNodeMidiReserveZeroAlloc(const CheckFn& check)
{
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    for (auto* t : te::getAudioTracks(edit))
        if (t != nullptr)
            t->setMute(true);

    auto* conductor = controller.addAudioTrack("Rt P1 Conductor");
    auto* pad = controller.addMidiTrack("Rt P1 Pad");
    bool built = conductor != nullptr && pad != nullptr;

    if (built) {
        auto clip = conductor->insertMIDIClip(
            "Dense Kit Notes",
            te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(2.0)),
            nullptr);
        built = clip != nullptr;
        if (clip != nullptr) {
            const auto& tempo = edit.tempoSequence;
            for (int i = 0; i < 64; ++i) {
                const double start = 0.004 * static_cast<double>(i);
                const double startBeat = tempo.toBeats(te::TimePosition::fromSeconds(start)).inBeats();
                const double endBeat = tempo.toBeats(te::TimePosition::fromSeconds(start + 0.02)).inBeats();
                clip->getSequence().addNote(36,
                                            te::BeatPosition::fromBeats(startBeat),
                                            te::BeatDuration::fromBeats(endBeat - startBeat),
                                            100, 0, nullptr);
            }
        }
    }

    if (built) {
        auto kitPtr = edit.getPluginCache().createNewPlugin(
            KitPadSourcePlugin::create(conductor->itemID, 36, {}));
        if (kitPtr != nullptr)
            pad->pluginList.insertPlugin(kitPtr, 0, nullptr);
        auto synthPtr = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(synthPtr.get()))
            starter->setPreset(3); // Drum kit
        if (synthPtr != nullptr)
            pad->pluginList.insertPlugin(synthPtr, 1, nullptr); // Must sit after KitPadSourcePlugin
    }

    for (int i = 0; i < 4; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    edit.dispatchPendingUpdatesSynchronously();

    std::uint64_t allocations = 0;
    float peak = 0.0f;
    if (built && session.startHostedAudio(48000.0, 128)) {
        edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
        edit.getTransport().play(false);
        juce::AudioBuffer<float> buf(2, 128);
        juce::MidiBuffer midi;
        // Warm up 2 blocks for initial graph prep, then measure 48 steady blocks.
        for (int b = 0; b < 2; ++b) {
            buf.clear();
            midi.clear();
            session.processHostedBlock(buf, midi);
        }

        {
            ScopedAllocationCounter counter;
            for (int b = 0; b < 48; ++b) {
                buf.clear();
                midi.clear();
                session.processHostedBlock(buf, midi);
                peak = std::max(peak, buf.getMagnitude(0, 0, 128));
            }
            allocations = counter.getCount();
        }
        session.stopHostedAudio();
    } else {
        built = false;
    }

    check("P1 X1-12/D-27 live PluginNode dense MIDI allocates nothing (peak="
              + juce::String(peak, 4) + ", allocs=" + juce::String(allocations) + ")",
          built && peak > 1.0e-4f && allocations == 0);
}

// P1 X1-05: lock-free LevelMeasurer allocates nothing on the audio thread and stays safe
// while clients are concurrently added, drained, and removed.
void testLevelMeasurerLockFreeZeroAllocAndConcurrency(const CheckFn& check)
{
    te::LevelMeasurer measurer;
    te::LevelMeasurer::Client c1;
    te::LevelMeasurer::Client c2;
    measurer.addClient(c1);
    measurer.addClient(c2);

    juce::AudioBuffer<float> buf(2, 128);
    for (int i = 0; i < 128; ++i) {
        const float s = 0.5f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / 48000.0));
        buf.setSample(0, i, s);
        buf.setSample(1, i, s);
    }

    // Warm up client channel capacity once before measuring RT path.
    measurer.processBuffer(buf, 0, 128);
    (void) c1.getAndClearAudioLevel(0);
    (void) c2.getAndClearAudioLevel(0);

    std::uint64_t allocations = 0;
    {
        ScopedAllocationCounter counter;
        for (int b = 0; b < 256; ++b)
            measurer.processBuffer(buf, 0, 128);
        allocations = counter.getCount();
    }

    const float db1 = c1.getAndClearAudioLevel(0).dB;
    const float db2 = c2.getAndClearAudioLevel(0).dB;
    const bool levelsOk = std::isfinite(db1) && std::isfinite(db2)
                          && db1 > -7.0f && db1 < -5.0f
                          && db2 > -7.0f && db2 < -5.0f;

    std::atomic<bool> done { false };
    bool allFinite = true;
    std::thread reader([&] {
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(150);
        int iter = 0;
        while (std::chrono::steady_clock::now() < until) {
            te::LevelMeasurer::Client transient;
            measurer.addClient(transient);
            const auto l1 = c1.getAndClearAudioLevel(0);
            const auto lt = transient.getAndClearAudioLevel(0);
            if (! std::isfinite(l1.dB) || ! std::isfinite(lt.dB))
                allFinite = false;
            measurer.removeClient(transient);
            if (++iter % 16 == 0)
                std::this_thread::yield();
        }
        done.store(true, std::memory_order_release);
    });

    while (! done.load(std::memory_order_acquire))
        measurer.processBuffer(buf, 0, 128);
    reader.join();

    measurer.removeClient(c2);
    measurer.removeClient(c1);

    check("P1 X1-05 LevelMeasurer lock-free processBuffer zero-alloc & concurrent add/remove",
          allocations == 0 && levelsOk && allFinite);
}

// P1 X1-07: steady-state 128-sample recording path allocates zero times on the audio thread.
void testWaveInputRecordBlockQueueZeroAlloc(const CheckFn& check)
{
    AudioSession session(false);
    auto& edit = session.getEdit();

    bool ok = session.startHostedAudio(48000.0, 128);
    if (ok) {
        if (auto* track = te::getAudioTracks(edit)[0])
            session.getProjectController().setTrackArmed(*track, true);
        session.toggleRecord(0);
        for (int i = 0; i < 4; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil(10);

        juce::AudioBuffer<float> buf(2, 128);
        juce::MidiBuffer midi;
        auto fillInput = [&](double phaseStart) {
            const double inc = juce::MathConstants<double>::twoPi * 220.0 / 48000.0;
            for (int ch = 0; ch < 2; ++ch) {
                auto* ptr = buf.getWritePointer(ch);
                double p = phaseStart;
                for (int n = 0; n < 128; ++n, p += inc)
                    ptr[n] = static_cast<float>(0.15 * std::sin(p));
            }
        };

        // Warm up 4 blocks after recording starts.
        for (int b = 0; b < 4; ++b) {
            fillInput(0.0);
            midi.clear();
            session.processHostedBlock(buf, midi);
        }

        const bool recordingActive = session.isRecording();
        std::uint64_t allocations = 0;
        {
            ScopedAllocationCounter counter;
            for (int b = 0; b < 32; ++b) {
                fillInput(0.0);
                midi.clear();
                session.processHostedBlock(buf, midi);
            }
            allocations = counter.getCount();
        }

        session.stop(true);
        session.stopHostedAudio();
        ok = recordingActive && allocations == 0;
        check("P1 X1-07 128-sample recording audio callback zero-alloc (recording="
                  + juce::String(recordingActive ? "yes" : "no") + ", allocs="
                  + juce::String(allocations) + ")",
              ok);
        return;
    }

    check("P1 X1-07 128-sample recording audio callback zero-alloc", false);
}

} // namespace

void runRtSafetySelfTests(AudioSession& session, const CheckFn& check)
{
    testQuickPunchRingPreallocatedZeroAlloc(session, check);
    testRetrospectiveZeroAllocAndWrap(session, check);
    testConcurrentReaderDoesNotBlockAudioCallback(session, check);
    testRetrospectiveCapturesAudioWhileStopped(session, check);
    testCallbacksEmitNoLogsOrStrings(session, check);
    testKitPadSourceProcessAllocatesNothing(session, check);
    testPluginNodeMidiReserveZeroAlloc(check);
    testLevelMeasurerLockFreeZeroAllocAndConcurrency(check);
    testWaveInputRecordBlockQueueZeroAlloc(check);
}

} // namespace kantus::tests
