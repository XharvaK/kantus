#include "engine/SpeechToText.h"

namespace kantus {

namespace {

constexpr std::uint32_t kExitNoSpeech = 4;
constexpr int kLookEveryMs = 20;
// The first request after a start also loads the speech model.
constexpr double kGiveUpAfterMs = 90000.0;

constexpr const char* kNoWords = "No words came through. Try again, a little closer to the microphone.";

} // namespace

HexSpeechToText::HexSpeechToText()
    : HexSpeechToText(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                          .getChildFile("hex").getChildFile("bin").getChildFile("hex.com"))
{
}

HexSpeechToText::HexSpeechToText(juce::File programToRun) : program(std::move(programToRun)) {}

SpeechToText::Result HexSpeechToText::resultFor(std::uint32_t exitCode, const juce::String& output)
{
    auto pieces = juce::StringArray::fromTokens(output, " \r\n\t", {});
    pieces.removeEmptyStrings();
    const auto words = pieces.joinIntoString(" ");

    if (exitCode == kExitNoSpeech || (exitCode == 0 && words.isEmpty()))
        return { {}, kNoWords };

    if (exitCode != 0)
        return { {}, "Hex couldn't write that down. Open Hex once, so it can download its speech model." };

    return { words, {} };
}

SpeechToText::Result HexSpeechToText::transcribe(const juce::File& recording, const std::function<bool()>& shouldStop)
{
    if (! isInstalled())
        return { {}, "Hex isn't installed." };

    // JUCE starts it without a console window.
    juce::ChildProcess process;
    if (! process.start(juce::StringArray { program.getFullPathName(), "transcribe", recording.getFullPathName() },
                        juce::ChildProcess::wantStdOut))
        return { {}, "Hex didn't start." };

    const double started = juce::Time::getMillisecondCounterHiRes();

    while (process.isRunning()) {
        const bool late = juce::Time::getMillisecondCounterHiRes() - started > kGiveUpAfterMs;

        if (late || shouldStop()) {
            process.kill();
            return { {}, late ? juce::String("Hex took too long, so Kantus stopped it.") : juce::String() };
        }

        juce::Thread::sleep(kLookEveryMs);
    }

    const auto output = process.readAllProcessOutput();
    return resultFor(process.getExitCode(), output);
}

} // namespace kantus
