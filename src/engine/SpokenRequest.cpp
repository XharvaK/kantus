#include "engine/SpokenRequest.h"

#include "engine/AudioSession.h"

namespace kantus {

namespace {

constexpr int kTicksPerSecond = 30;
constexpr double kLevelSeconds = 0.05;
constexpr float kLevelFloorDb = -50.0f;
constexpr float kNothingHeard = 0.001f; // -60 dB

/** The input that was louder: the microphone the user spoke into. */
int loudestChannel(const juce::AudioBuffer<float>& heard)
{
    int loudest = 0;

    for (int channel = 1; channel < heard.getNumChannels(); ++channel)
        if (heard.getRMSLevel(channel, 0, heard.getNumSamples()) > heard.getRMSLevel(loudest, 0, heard.getNumSamples()))
            loudest = channel;

    return loudest;
}

bool writeWav(const juce::File& file, const juce::AudioBuffer<float>& mono, double sampleRate)
{
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (stream == nullptr)
        return false;

    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions {}.withSampleRate(sampleRate)
                                                     .withNumChannels(1)
                                                     .withBitsPerSample(16));
    return writer != nullptr && writer->writeFromAudioSampleBuffer(mono, 0, mono.getNumSamples());
}

} // namespace

/** Writes the recording to a file of its own, has it read, and deletes it again. */
class SpokenRequest::Job final : private juce::Thread {
public:
    Job(SpeechToText& speechToText, juce::AudioBuffer<float> speech, double rate)
        : juce::Thread("Kantus speech to text"), writer(speechToText), mono(std::move(speech)), sampleRate(rate)
    {
        startThread(juce::Thread::Priority::normal);
    }

    ~Job() override
    {
        // The writer looks at this every few milliseconds.
        stopThread(5000);
    }

    bool isDone() const noexcept { return done.load(std::memory_order_acquire); }
    /** Only after isDone(). */
    const SpeechToText::Result& getResult() const noexcept { return result; }

private:
    void run() override
    {
        {
            const juce::TemporaryFile file(".wav");
            result = writeWav(file.getFile(), mono, sampleRate)
                         ? writer.transcribe(file.getFile(), [this] { return threadShouldExit(); })
                         : SpeechToText::Result { {}, "Kantus couldn't save what you said to a file." };
        }

        done.store(true, std::memory_order_release);
    }

    SpeechToText& writer;
    const juce::AudioBuffer<float> mono;
    const double sampleRate;
    SpeechToText::Result result;
    std::atomic<bool> done { false };
};

//==============================================================================
SpokenRequest::SpokenRequest(AudioSession& sessionToUse, std::unique_ptr<SpeechToText> speechToText)
    : session(sessionToUse), writer(std::move(speechToText)),
      nowMs([] { return juce::Time::getMillisecondCounterHiRes(); })
{
}

SpokenRequest::~SpokenRequest()
{
    stopTimer();
    job.reset();
}

void SpokenRequest::setState(State newState)
{
    if (state == newState)
        return;

    state = newState;
    level = 0.0f;

    if (state == State::idle)
        stopTimer();
    else if (! isTimerRunning())
        startTimerHz(kTicksPerSecond);

    if (onChange)
        onChange();
}

void SpokenRequest::fail(const juce::String& problem)
{
    setState(State::idle);

    if (onProblem && problem.isNotEmpty())
        onProblem(problem);
}

void SpokenRequest::press()
{
    if (state != State::idle || isKeyDown == nullptr || ! isKeyDown())
        return;

    pressedAt = nowMs();
    firstSample = session.getInputSampleCount();
    setState(State::pressed);
}

void SpokenRequest::cancel()
{
    if (state == State::listening)
        session.markSpoken(-1, firstSample, session.getInputSampleCount());

    job.reset();
    setState(State::idle);
}

void SpokenRequest::tick()
{
    switch (state) {
        case State::idle:
            break;

        case State::pressed:
            if (! isKeyDown()) {
                setState(State::idle);
            } else if (nowMs() - pressedAt >= holdMs) {
                if (! isInstalled())
                    fail("Talking to Auris needs Hex, a free program that writes down what you say.");
                else if (session.isRecording())
                    fail("Auris can't listen while you record.");
                else {
                    writer->prepare();
                    setState(State::listening);
                }
            }
            break;

        case State::listening: {
            if (session.isRecording()) {
                cancel();
                break;
            }

            if (! isKeyDown() || nowMs() - pressedAt >= longestMs) {
                finish();
                break;
            }

            const auto recent = static_cast<std::int64_t>(kLevelSeconds * session.getInputSampleRate());
            juce::AudioBuffer<float> heard;
            double rate = 0.0;
            float peak = 0.0f;

            if (session.captureRetrospectiveAudio(heard, rate, nullptr, juce::jmax(firstSample, session.getInputSampleCount() - recent)))
                peak = heard.getMagnitude(0, heard.getNumSamples());

            level = juce::jlimit(0.0f, 1.0f, 1.0f - juce::Decibels::gainToDecibels(peak, kLevelFloorDb) / kLevelFloorDb);

            if (onChange)
                onChange();
            break;
        }

        case State::writing: {
            if (job == nullptr || ! job->isDone())
                break;

            const auto result = job->getResult();
            job.reset();

            if (result.words.isEmpty()) {
                fail(result.problem);
                break;
            }

            setState(State::idle);

            if (onWords)
                onWords(result.words);
            break;
        }
    }
}

void SpokenRequest::finish()
{
    juce::AudioBuffer<float> heard;
    double rate = 0.0;
    std::int64_t from = 0;

    if (! session.captureRetrospectiveAudio(heard, rate, &from, firstSample)) {
        fail("No sound came in. Choose your microphone in Audio and MIDI Settings.");
        return;
    }

    const int channel = loudestChannel(heard);
    session.markSpoken(channel, from, from + heard.getNumSamples());

    if (heard.getMagnitude(channel, 0, heard.getNumSamples()) < kNothingHeard) {
        fail("The microphone was silent.");
        return;
    }

    juce::AudioBuffer<float> mono(1, heard.getNumSamples());
    mono.copyFrom(0, 0, heard, channel, 0, heard.getNumSamples());
    job = std::make_unique<Job>(*writer, std::move(mono), rate);
    setState(State::writing);
}

} // namespace kantus
