#include "tests/SpokenRequestSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/LastTake.h"
#include "engine/ProjectController.h"
#include "engine/SpokenRequest.h"
#include "ui/AskLineComponent.h"
#include "ui/CommandRegistry.h"

#include <atomic>
#include <cmath>
#include <vector>

namespace te = tracktion;

namespace kantus::tests {

namespace {

constexpr int kBlock = 480;

/** Answers with given words, and remembers the recording it was handed. */
class FakeSpeechToText final : public SpeechToText {
public:
    bool isInstalled() const override { return installed; }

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
};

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
        const auto fine = HexSpeechToText::resultFor(0, "Make the bass\r\nbusier.\r\n");
        report("what Hex prints becomes one line of words", fine.words == "Make the bass busier." && fine.problem.isEmpty());
        const auto silent = HexSpeechToText::resultFor(4, {});
        report("Hex hearing no speech is said in plain words", silent.words.isEmpty() && silent.problem.contains("No words"));
        const auto missing = HexSpeechToText::resultFor(1, "model-unavailable");
        report("a Hex without its speech model says what to do, not its own error",
               missing.words.isEmpty() && missing.problem.contains("Open Hex once") && ! missing.problem.contains("model-un"));
       #if JUCE_WINDOWS
        // A stand-in from Windows that is called the same way: it prints the lines with that word.
        const juce::TemporaryFile spoken(".txt");
        spoken.getFile().replaceWithText("please transcribe\r\nand this\r\n");
        HexSpeechToText standIn { juce::File::getSpecialLocation(juce::File::windowsSystemDirectory).getChildFile("findstr.exe") };
        const auto printed = standIn.transcribe(spoken.getFile(), [] { return false; });
        report("a program is run on the recording and its answer is read",
               standIn.isInstalled() && printed.words == "please transcribe" && printed.problem.isEmpty());
        spoken.getFile().replaceWithText("nothing");
        report("a program that fails is a problem, not words",
               standIn.transcribe(spoken.getFile(), [] { return false; }).problem.isNotEmpty());
       #endif
        HexSpeechToText nowhere { juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("no-hex-here.exe") };
        report("Hex that isn't there is not run",
               ! nowhere.isInstalled() && nowhere.transcribe({}, [] { return false; }).problem.isNotEmpty());
    }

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
               bench.request->getState() == State::idle && bench.words.isEmpty() && bench.problems.isEmpty());
    }

    {
        Bench bench;
        bench.sound(0.4f, 0.0f, 50);
        bench.pressAndHold();
        report("holding the key listens", bench.request->getState() == State::listening);
        bench.request->press();
        report("the key repeating changes nothing", bench.request->getState() == State::listening);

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
