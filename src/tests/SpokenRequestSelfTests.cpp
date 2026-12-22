#include "tests/SpokenRequestSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/LastTake.h"
#include "engine/ProjectController.h"
#include "engine/SpokenRequest.h"
#include "ui/AskLineComponent.h"
#include "ui/CommandRegistry.h"

#include <atomic>
#include <cmath>
#include <mutex>
#include <string>
#include <vector>

namespace te = tracktion;

namespace kantus::tests {

namespace {

constexpr int kBlock = 480;

/** Answers with given words, and remembers the recording it was handed. */
class FakeSpeechToText final : public SpeechToText {
public:
    bool isInstalled() const override { return installed; }
    void prepare() override { ++timesPrepared; }

    Result transcribe(const juce::File& recording, const std::function<bool()>& shouldStop) override
    {
        file = recording;
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();

        if (const std::unique_ptr<juce::AudioFormatReader> reader { formats.createReaderFor(recording) }) {
            channels = static_cast<int>(reader->numChannels);
            heard.setSize(channels, static_cast<int>(reader->lengthInSamples));
            reader->read(&heard, 0, heard.getNumSamples(), 0, true, true);
        }

        while (busy.load() && ! shouldStop())
            juce::Thread::sleep(2);

        stoppedEarly = shouldStop();
        return answer;
    }

    bool installed = true;
    std::atomic<bool> busy { false };
    std::atomic<bool> stoppedEarly { false };
    Result answer { "make the bass busier", {} };
    juce::File file;
    juce::AudioBuffer<float> heard;
    int channels = 0;
    int timesPrepared = 0;
};

#if JUCE_WINDOWS
/** Answers like Hex's speech service, inside this program. */
class FakeHexServer final : private juce::Thread {
public:
    FakeHexServer() : juce::Thread("Fake Hex")
    {
        listener.createListener(0, "127.0.0.1");
        startThread();
    }

    ~FakeHexServer() override
    {
        signalThreadShouldExit();
        listener.close();
        stopThread(5000);
    }

    int port() const { return listener.getBoundPort(); }

    juce::StringArray getAsked() const
    {
        const std::lock_guard sl(lock);
        return asked;
    }

    std::atomic<bool> hasModel { true };
    std::atomic<bool> busy { false };
    std::atomic<int> bodyBytes { 0 };
    std::atomic<int> status { 200 };

private:
    void run() override
    {
        while (! threadShouldExit())
            if (const std::unique_ptr<juce::StreamingSocket> caller { listener.waitForNextConnection() })
                answer(*caller);
    }

    void answer(juce::StreamingSocket& caller)
    {
        std::string request;
        std::size_t headEnd = std::string::npos;
        std::size_t wanted = 0;
        juce::String head;

        while (headEnd == std::string::npos || request.size() < headEnd + 4 + wanted) {
            char piece[4096];
            if (caller.waitUntilReady(true, 2000) != 1)
                return;
            const int got = caller.read(piece, sizeof(piece), false);
            if (got <= 0)
                return;
            request.append(piece, static_cast<std::size_t>(got));

            if (headEnd == std::string::npos && (headEnd = request.find("\r\n\r\n")) != std::string::npos) {
                head = juce::String(request.substr(0, headEnd));
                wanted = static_cast<std::size_t>(head.fromFirstOccurrenceOf("Content-Length: ", false, true).getIntValue());
            }
        }

        const auto line = head.upToFirstOccurrenceOf(" HTTP", false, false);
        {
            const std::lock_guard sl(lock);
            asked.add(line);
        }

        // The stand-in's token ends with Hex's own switch for the graphics card.
        if (! head.contains("Authorization: Bearer key1\r\n"))
            return send(caller, 401, {});

        if (line == "GET /models")
            return send(caller, 200, juce::String(R"([{"id":"other","installed":true,"verified":true},{"id":"tiny_en","installed":MODEL,"verified":MODEL}])")
                                         .replace("MODEL", hasModel ? "true" : "false"));

        if (line.startsWith("POST /models/tiny_en/prepare"))
            return send(caller, 200, "data: {\"type\":\"loading\"}\n\n: keep-alive\n\ndata: {\"type\":\"ok\"}\n\n");

        while (busy && ! threadShouldExit())
            juce::Thread::sleep(2);

        bodyBytes = static_cast<int>(wanted);
        send(caller, status, R"({"durationMs":900,"transcript":"Make the bass\r\nbusier. "})");
    }

    static void send(juce::StreamingSocket& caller, int code, const juce::String& body)
    {
        const auto text = "HTTP/1.1 " + juce::String(code) + " X\r\nConnection: close\r\n\r\n" + body;
        caller.write(text.toRawUTF8(), static_cast<int>(text.getNumBytesAsUTF8()));
    }

    juce::StreamingSocket listener;
    mutable std::mutex lock;
    juce::StringArray asked;
};

/** Windows' own command line as the program: it prints the line that Hex prints and then waits, as Hex
    does, until its input is closed. */
HexSpeechToText::Setup standInFor(const FakeHexServer& server, const juce::File& settings)
{
    HexSpeechToText::Setup setup;
    setup.program = juce::File::getSpecialLocation(juce::File::windowsSystemDirectory).getChildFile("cmd.exe");
    setup.arguments = juce::String(R"(/d /s /c "echo {"type":"ready","url":"http://127.0.0.1:PORT","token":"key%GGML_DISABLE_VULKAN%"}& findstr x")")
                          .replace("PORT", juce::String(server.port()));
    setup.settings = settings;
    return setup;
}

bool waitFor(const std::function<bool()>& condition)
{
    for (int i = 0; i < 1000 && ! condition(); ++i)
        juce::Thread::sleep(5);

    return condition();
}
#endif

/** A session of its own, with a key and a clock the test moves by hand. */
struct Bench {
    Bench() : session(false), project(session.getProjectController())
    {
        project.resetToEmptyProject(session.getPluginHostManager());
        guitar = project.addAudioTrack("Guitar");
        session.clearRetrospectiveCapture();
        auto owned = std::make_unique<FakeSpeechToText>();
        writer = owned.get();
        request = std::make_unique<SpokenRequest>(session, std::move(owned));
        request->isKeyDown = [this] { return keyDown; };
        request->setClockForTest([this] { return clock; });
        request->onWords = [this](const juce::String& text) { words.add(text); };
        request->onProblem = [this](const juce::String& text) { problems.add(text); };
    }

    /** `left` and `right` are the two inputs. */
    void sound(float left, float right, int blocks)
    {
        std::vector<float> a(kBlock), b(kBlock);
        for (int i = 0; i < kBlock; ++i) {
            const float sign = (i / 24) % 2 == 0 ? 1.0f : -1.0f;
            a[static_cast<std::size_t>(i)] = left * sign;
            b[static_cast<std::size_t>(i)] = right * sign;
        }
        const float* inputs[] = { a.data(), b.data() };
        for (int i = 0; i < blocks; ++i)
            session.appendRetrospectiveAudioBlock(inputs, 2, kBlock);
    }

    void pressAndHold()
    {
        keyDown = true;
        request->press();
        clock += SpokenRequest::holdMs + 1.0;
        request->tick();
    }

    void letGo()
    {
        keyDown = false;
        request->tick();
    }

    void waitForWriter()
    {
        for (int i = 0; i < 1000 && request->getState() == SpokenRequest::State::writing; ++i) {
            request->tick();
            juce::Thread::sleep(2);
        }
    }

    AudioSession session;
    ProjectController& project;
    te::AudioTrack* guitar = nullptr;
    FakeSpeechToText* writer = nullptr;
    std::unique_ptr<SpokenRequest> request;
    bool keyDown = false;
    double clock = 1000.0;
    juce::StringArray words, problems;
};

using State = SpokenRequest::State;

} // namespace

int runSpokenRequestSelfTests(AudioSession& shared, const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    const auto report = [&](const juce::String& what, bool ok) {
        failures += ok ? 0 : 1;
        check("Hold to talk: " + what, ok);
    };

    {
        const auto fine = HexSpeechToText::resultFor({ 200, R"({"transcript":" Make the bass\r\nbusier. "})" });
        report("what Hex heard becomes one line of words", fine.words == "Make the bass busier." && fine.problem.isEmpty());
        const auto silent = HexSpeechToText::resultFor({ 200, R"({"durationMs":1000,"transcript":""})" });
        report("Hex hearing no speech is said in plain words", silent.words.isEmpty() && silent.problem.contains("No words"));
        const auto missing = HexSpeechToText::resultFor({ 409, R"({"code":"model-not-ready"})" });
        report("a Hex without its speech model says what to do, not its own error",
               missing.words.isEmpty() && missing.problem.contains("Open Hex once") && ! missing.problem.contains("model-not"));
        const auto broken = HexSpeechToText::resultFor({ 200, R"({"durationMs":10)" });
        const auto gone = HexSpeechToText::resultFor({});
        report("half an answer or none is a problem, not silence",
               broken.problem.contains("Try again") && ! broken.problem.contains("No words") && gone.problem == broken.problem);

        juce::String token;
        report("the line that says Hex is ready gives its port and key",
               HexService::readyPort(R"({"type":"ready","url":"http://127.0.0.1:4711","token":"k"})", token) == 4711 && token == "k");
        report("nothing but this computer is ever called",
               HexService::readyPort(R"({"type":"ready","url":"http://10.0.0.7:4711","token":"k"})", token) == 0
                   && HexService::readyPort("hello", token) == 0);

        HexSpeechToText::Setup nowhere;
        nowhere.program = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("no-hex-here.exe");
        HexSpeechToText absent { nowhere };
        absent.prepare();
        report("Hex that isn't there is not run",
               ! absent.isInstalled() && ! absent.isReady() && absent.transcribe({}, [] { return false; }).problem.isNotEmpty());
    }

   #if JUCE_WINDOWS
    {
        const auto never = [] { return false; };
        const juce::TemporaryFile spoken(".wav"), settings(".json");
        spoken.getFile().replaceWithText(juce::String::repeatedString("voice", 20000));
        settings.getFile().replaceWithText(R"({"transcription":{"model":"tiny_en","language":"en"}})");
        FakeHexServer server;

        {
            HexSpeechToText hex { standInFor(server, settings.getFile()) };
            hex.prepare();
            report("Hex loads its model while the user still talks",
                   waitFor([&] { return hex.isReady(); }) && server.getAsked().size() == 2);
            const auto first = hex.transcribe(spoken.getFile(), never);
            const auto second = hex.transcribe(spoken.getFile(), never);
            report("the recording is sent whole and its words come back",
                   first.words == "Make the bass busier." && first.problem.isEmpty() && server.bodyBytes == 100000);
            const juce::StringArray expected { "GET /models", "POST /models/tiny_en/prepare?language=en",
                                               "POST /transcriptions?model=tiny_en&language=en",
                                               "POST /transcriptions?model=tiny_en&language=en" };
            report("the model is loaded once, on the processor, for all that is said", second.words == first.words && server.getAsked() == expected);

            server.busy = true;
            const double asked = juce::Time::getMillisecondCounterHiRes();
            const auto dropped = hex.transcribe(spoken.getFile(), [asked] { return juce::Time::getMillisecondCounterHiRes() - asked > 100.0; });
            server.busy = false;
            report("Escape ends Hex's work at once",
                   dropped.words.isEmpty() && dropped.problem.isEmpty() && ! hex.isReady()
                       && juce::Time::getMillisecondCounterHiRes() - asked < 2000.0);
            report("and the next words start it again", hex.transcribe(spoken.getFile(), never).words == first.words && hex.isReady());

            server.status = 500;
            report("a failure of Hex is a problem, not words", hex.transcribe(spoken.getFile(), never).problem.contains("Try again") && ! hex.isReady());
            server.status = 200;
        }

        {
            server.hasModel = false;
            HexSpeechToText hex { standInFor(server, settings.getFile()) };
            const int before = server.getAsked().size();
            const auto result = hex.transcribe(spoken.getFile(), never);
            report("a missing speech model is never downloaded without asking",
                   result.problem.contains("Open Hex once") && server.getAsked().size() == before + 1);
            server.hasModel = true;
        }

        {
            auto setup = standInFor(server, settings.getFile());
            setup.keepMs = 200;
            HexSpeechToText hex { setup };
            hex.prepare();
            report("after a while without words Hex is ended", waitFor([&] { return hex.isReady(); }) && waitFor([&] { return ! hex.isReady(); }));
        }
    }

    // For a look at the real thing by hand: the path of a recording, and Hex installed.
    if (const juce::File recording(juce::SystemStats::getEnvironmentVariable("KANTUS_HEX_RECORDING", {})); recording.existsAsFile()) {
        const auto now = [] { return juce::Time::getMillisecondCounterHiRes(); };
        HexSpeechToText hex;
        double started = now();
        hex.prepare();
        while (! hex.isReady() && now() - started < 60000.0)
            juce::Thread::sleep(20);
        check("Hex ready after " + juce::String((now() - started) / 1000.0, 1) + " s", hex.isReady());

        for (int i = 0; i < 2; ++i) {
            started = now();
            const auto result = hex.transcribe(recording, [] { return false; });
            check("Hex took " + juce::String((now() - started) / 1000.0, 1) + " s: " + result.words + result.problem, result.words.isNotEmpty());
        }
    }
   #endif

    {
        Bench bench;
        bench.request->press();
        report("choosing the command without holding a key does nothing", bench.request->getState() == State::idle);

        bench.keyDown = true;
        bench.request->press();
        bench.clock += 100.0;
        bench.request->tick();
        bench.letGo();
        report("a short press only calls the line",
               bench.request->getState() == State::idle && bench.words.isEmpty() && bench.problems.isEmpty()
                   && bench.writer->timesPrepared == 0);
    }

    {
        Bench bench;
        bench.sound(0.4f, 0.0f, 50);
        bench.pressAndHold();
        report("holding the key listens", bench.request->getState() == State::listening);
        bench.request->press();
        report("the key repeating changes nothing", bench.request->getState() == State::listening);
        report("the writer gets ready while the user talks", bench.writer->timesPrepared == 1);

        bench.sound(0.02f, 0.2f, 100);
        bench.request->tick();
        report("the level follows the voice", bench.request->getLevel() > 0.4f && bench.request->getLevel() < 0.95f);

        bench.letGo();
        report("letting go writes it down", bench.request->getState() == State::writing);
        bench.waitForWriter();
        report("the words arrive once", bench.words == juce::StringArray("make the bass busier") && bench.problems.isEmpty()
                                            && bench.request->getState() == State::idle);
        report("only what was said since the key went down is written down",
               bench.writer->heard.getNumSamples() == 100 * kBlock);
        report("the louder input is the microphone",
               bench.writer->channels == 1 && std::abs(bench.writer->heard.getMagnitude(0, kBlock) - 0.2f) < 0.01f);
        report("the recording of the voice is deleted", bench.writer->file != juce::File() && ! bench.writer->file.exists());
    }

    {
        Bench bench;
        bench.pressAndHold();
        bench.sound(0.0f, 0.2f, 100);
        bench.letGo();
        bench.waitForWriter();
        report("what was said to Auris is nothing to keep", ! LastTake::hasNewAudio(bench.session, nullptr));
        const auto nothing = LastTake::keepAudio(bench.session, *bench.guitar);
        report("Shift+R doesn't put it in the song", ! nothing.ok && bench.guitar->getClips().isEmpty());

        bench.sound(0.3f, 0.3f, 100);
        const auto kept = LastTake::keepAudio(bench.session, *bench.guitar);
        const auto* clip = bench.guitar->getClips().isEmpty() ? nullptr : bench.guitar->getClips().getFirst();
        const double seconds = 100.0 * kBlock / bench.session.getInputSampleRate();
        report("what is played after it is kept, without the words",
               kept.ok && clip != nullptr && std::abs(clip->getPosition().getLength().inSeconds() - seconds) < 0.05);
    }

    {
        Bench bench;
        bench.writer->busy = true;
        bench.pressAndHold();
        bench.sound(0.0f, 0.2f, 20);
        bench.letGo();
        bench.request->cancel();
        report("Escape while it is written down forgets it",
               bench.request->getState() == State::idle && bench.writer->stoppedEarly && bench.words.isEmpty()
                   && bench.problems.isEmpty());
    }

    {
        Bench bench;
        bench.pressAndHold();
        bench.sound(0.0f, 0.2f, 20);
        bench.clock += SpokenRequest::longestMs;
        bench.request->tick();
        report("after nearly a minute it stops listening by itself", bench.request->getState() == State::writing);
        bench.waitForWriter();
    }

    {
        Bench bench;
        bench.pressAndHold();
        bench.letGo();
        report("no input says where to choose a microphone",
               bench.problems.size() == 1 && bench.problems[0].contains("Audio and MIDI Settings"));

        bench.pressAndHold();
        bench.sound(0.0f, 0.0f, 20);
        bench.letGo();
        report("a silent microphone is named", bench.problems.size() == 2 && bench.problems[1].contains("silent"));

        bench.writer->answer = { {}, "No words came through." };
        bench.pressAndHold();
        bench.sound(0.0f, 0.2f, 20);
        bench.letGo();
        bench.waitForWriter();
        report("a problem of the writer reaches the user", bench.problems.size() == 3 && bench.words.isEmpty());

        bench.writer->installed = false;
        bench.pressAndHold();
        report("without Hex it says what to get",
               bench.request->getState() == State::idle && bench.problems.size() == 4 && bench.problems[3].contains("Hex"));
    }

    {
        commands::CommandRegistry registry;
        NormaLookAndFeel laf;
        AskLineComponent line(shared, registry, laf);
        line.setBounds(0, 0, 1200, AskLineComponent::preferredHeight());
        juce::StringArray asked;
        line.onAsk = [&asked](const juce::String& words) { asked.add(words); };

        AurisState here;
        here.connected = true;
        line.setAurisState(here);
        line.setTalk(AskLineComponent::Talk::listening, 0.5f);
        report("the line says that it listens and how to send", line.getPromptText() == "Listening. Let go to send.");
        line.setTalk(AskLineComponent::Talk::writing);
        report("then that the words are being written down", line.getPromptText() == "Writing down what you said");

        int forgotten = 0;
        line.onForgetSpoken = [&forgotten] { ++forgotten; };
        line.pressKeyForTest(juce::KeyPress(juce::KeyPress::escapeKey));
        report("Escape forgets them", forgotten == 1);

        line.setTalk(AskLineComponent::Talk::ready);
        line.takeSpokenWords("make the bass busier");
        report("spoken words go to Auris at once", asked == juce::StringArray("make the bass busier") && line.getText().isEmpty());

        line.setTextForTest("in the chorus");
        line.takeSpokenWords("add strings");
        report("after typed words they wait in the line", asked.size() == 1 && line.getText() == "in the chorus add strings");
        line.pressKeyForTest(juce::KeyPress(juce::KeyPress::escapeKey));

        here.working = true;
        line.setAurisState(here);
        line.takeSpokenWords("and louder");
        report("while Auris works they wait in the line", asked.size() == 1 && line.getText() == "and louder");
    }

    return failures;
}

} // namespace kantus::tests
