#include "tests/RtSafetySelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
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

} // namespace

void runRtSafetySelfTests(AudioSession& session, const CheckFn& check)
{
    testQuickPunchRingPreallocatedZeroAlloc(session, check);
    testRetrospectiveZeroAllocAndWrap(session, check);
    testConcurrentReaderDoesNotBlockAudioCallback(session, check);
    testRetrospectiveCapturesAudioWhileStopped(session, check);
    testCallbacksEmitNoLogsOrStrings(session, check);
}

} // namespace kantus::tests
