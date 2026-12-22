#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

/** Turns a recording of speech into text, on this computer. */
class SpeechToText {
public:
    struct Result {
        juce::String words;
        /** Why there are no words, for the user to read. */
        juce::String problem;
    };

    virtual ~SpeechToText() = default;

    virtual bool isInstalled() const = 0;
    /** Takes seconds, so not on the message thread. Gives up soon after `shouldStop` says so. */
    virtual Result transcribe(const juce::File& recording, const std::function<bool()>& shouldStop) = 0;
};

/** Hex, a program of its own that the user installs. Kantus runs it on one file at a time. */
class HexSpeechToText final : public SpeechToText {
public:
    static constexpr const char* downloadPage = "https://github.com/anomalyco/hex/releases/latest";

    /** Looks where Hex's installer puts it. */
    HexSpeechToText();
    explicit HexSpeechToText(juce::File programToRun);

    bool isInstalled() const override { return program.existsAsFile(); }
    Result transcribe(const juce::File& recording, const std::function<bool()>& shouldStop) override;

    /** What Hex's exit code and its output mean. */
    static Result resultFor(std::uint32_t exitCode, const juce::String& output);

private:
    juce::File program;
};

} // namespace kantus
