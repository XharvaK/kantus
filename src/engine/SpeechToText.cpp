#include "engine/SpeechToText.h"

#include <chrono>

namespace kantus {

namespace {

constexpr std::chrono::milliseconds kLookEvery { 20 };
// The longest request is most of a minute, and a busy processor needs longer than that to read it.
constexpr double kGiveUpAfterMs = 180000.0;

constexpr const char* kNoWords = "No words came through. Try again, a little closer to the microphone.";
constexpr const char* kNoModel = "Hex couldn't write that down. Open Hex once, so it can download its speech model.";
constexpr const char* kFailed = "Hex couldn't write that down. Try again.";

HexSpeechToText::Setup installedHex()
{
    const auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("hex");
    HexSpeechToText::Setup setup;
    setup.program = folder.getChildFile("bin").getChildFile("hex.com");
    setup.settings = folder.getChildFile("settings.json");
    return setup;
}

/** Hex would download a missing model by itself, and that is for the user to start. */
bool hasModel(const juce::String& list, const juce::String& id)
{
    const auto models = juce::JSON::parse(list);

    if (const auto* all = models.getArray())
        for (const auto& model : *all)
            if (model["id"].toString() == id)
                return static_cast<bool>(model["installed"]) && static_cast<bool>(model["verified"]);

    return false;
}

} // namespace

HexSpeechToText::HexSpeechToText() : HexSpeechToText(installedHex()) {}

HexSpeechToText::HexSpeechToText(Setup setupToUse) : juce::Thread("Kantus Hex"), setup(std::move(setupToUse)) {}

HexSpeechToText::~HexSpeechToText()
{
    // Everything that waits for Hex looks at this every few milliseconds.
    stopThread(5000);
}

SpeechToText::Result HexSpeechToText::resultFor(const HexService::Answer& answer)
{
    if (answer.status == 409)
        return { {}, kNoModel };

    if (answer.status != 200)
        return { {}, kFailed };

    const auto body = juce::JSON::parse(answer.body);
    if (! body.hasProperty("transcript"))
        return { {}, kFailed };

    auto pieces = juce::StringArray::fromTokens(body["transcript"].toString(), " \r\n\t", {});
    pieces.removeEmptyStrings();

    if (pieces.isEmpty())
        return { {}, kNoWords };

    return { pieces.joinIntoString(" "), {} };
}

HexSpeechToText::Choice HexSpeechToText::readChoice() const
{
    Choice choice;
    const auto chosen = juce::JSON::parse(setup.settings)["transcription"];

    if (const auto model = chosen["model"].toString(); model.isNotEmpty())
        choice.model = model;

    if (const auto language = chosen["language"].toString(); language.isNotEmpty())
        choice.language = language;

    return choice;
}

void HexSpeechToText::stopService()
{
    ready = false;
    service.stop();
}

juce::String HexSpeechToText::makeReady(const Choice& choice, const HexService::ShouldStop& shouldStop)
{
    if (ready && loaded == choice && service.isRunning())
        return {};

    ready = false;

    if (! service.isRunning() && ! service.start(setup.program, setup.arguments, shouldStop))
        return "Hex didn't start.";

    if (! hasModel(service.ask("GET", "/models", {}, shouldStop).body, choice.model))
        return kNoModel;

    const auto answer = service.ask("POST",
                                    "/models/" + juce::URL::addEscapeChars(choice.model, true) + "/prepare?language="
                                        + juce::URL::addEscapeChars(choice.language, true),
                                    {}, shouldStop);
    if (! answer.body.contains("\"type\":\"ok\""))
        return kFailed;

    loaded = choice;
    ready = true;
    return {};
}

void HexSpeechToText::prepare()
{
    if (! isInstalled())
        return;

    wanted = true;

    if (isThreadRunning())
        notify();
    else
        startThread();
}

void HexSpeechToText::run()
{
    while (! threadShouldExit()) {
        if (wanted.exchange(false)) {
            const std::lock_guard busy(lock);

            if (makeReady(readChoice(), [this] { return threadShouldExit(); }).isNotEmpty())
                stopService();

            lastUsed = juce::Time::getMillisecondCounter();
        }

        const auto idleMs = static_cast<int>(juce::Time::getMillisecondCounter() - lastUsed);

        if (idleMs < setup.keepMs) {
            wait(setup.keepMs - idleMs);
            continue;
        }

        if (const std::unique_lock isFree(lock, std::try_to_lock); isFree)
            stopService();

        if (! wanted)
            wait(-1);
    }
}

SpeechToText::Result HexSpeechToText::transcribe(const juce::File& recording, const std::function<bool()>& shouldStop)
{
    if (! isInstalled())
        return { {}, "Hex isn't installed." };

    juce::MemoryBlock wav;
    if (! recording.loadFileAsData(wav) || wav.isEmpty())
        return { {}, kFailed };

    const double started = juce::Time::getMillisecondCounterHiRes();
    const auto isLate = [started] { return juce::Time::getMillisecondCounterHiRes() - started > kGiveUpAfterMs; };
    const HexService::ShouldStop mustStop = [&] { return shouldStop() || isLate(); };
    const auto stopped = [&] { return Result { {}, shouldStop() ? juce::String() : juce::String("Hex took too long, so Kantus stopped it.") }; };

    std::unique_lock busy(lock, std::defer_lock);
    while (! busy.try_lock_for(kLookEvery))
        if (mustStop())
            return stopped();

    const auto choice = readChoice();
    Result result;
    result.problem = makeReady(choice, mustStop);

    if (result.problem.isEmpty())
        result = resultFor(service.ask("POST",
                                       "/transcriptions?model=" + juce::URL::addEscapeChars(choice.model, true) + "&language="
                                           + juce::URL::addEscapeChars(choice.language, true),
                                       wav, mustStop));

    if (mustStop() && result.words.isEmpty()) {
        // Only its end makes it stop working on words that nobody wants.
        stopService();
        return stopped();
    }

    if (result.words.isEmpty() && result.problem != kNoWords)
        stopService();

    lastUsed = juce::Time::getMillisecondCounter();
    // Kept until some time after now, also when prepare() didn't start it.
    if (isThreadRunning())
        notify();
    else
        startThread();

    return result;
}

} // namespace kantus
