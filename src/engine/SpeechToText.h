#pragma once

#include "engine/HexService.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <mutex>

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
    /** The user started talking, so a recording comes soon. Returns at once. */
    virtual void prepare() = 0;
    /** Takes seconds, so not on the message thread. Gives up soon after `shouldStop` says so. */
    virtual Result transcribe(const juce::File& recording, const std::function<bool()>& shouldStop) = 0;
};

/** Hex, a program of its own that the user installs. Loading its speech model takes seconds, so
    Kantus starts it when the user starts talking and keeps it for a while after the last words. */
class HexSpeechToText final : public SpeechToText, private juce::Thread {
public:
    static constexpr const char* downloadPage = "https://github.com/anomalyco/hex/releases/latest";

    struct Setup {
        juce::File program;
        /** As they would be typed. */
        juce::String arguments { "service --embedded" };
        /** Hex's own settings, for the speech model and the language that the user chose there. */
        juce::File settings;
        int keepMs = 5 * 60 * 1000;
    };

    /** Looks where Hex's installer puts it. */
    HexSpeechToText();
    explicit HexSpeechToText(Setup setupToUse);
    ~HexSpeechToText() override;

    bool isInstalled() const override { return setup.program.existsAsFile(); }
    void prepare() override;
    Result transcribe(const juce::File& recording, const std::function<bool()>& shouldStop) override;

    /** What the answer to a recording means. */
    static Result resultFor(const HexService::Answer& answer);
    /** Whether Hex runs with its speech model loaded. */
    bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

private:
    struct Choice {
        juce::String model { "parakeet_unified_en" };
        juce::String language { "en" };

        bool operator==(const Choice&) const = default;
    };

    void run() override;
    Choice readChoice() const;
    /** Starts Hex and loads the model, if that isn't done yet. Returns what went wrong. Needs `lock`. */
    juce::String makeReady(const Choice& choice, const HexService::ShouldStop& shouldStop);
    void stopService();

    const Setup setup;
    std::timed_mutex lock;
    HexService service;
    Choice loaded;
    std::atomic<bool> ready { false };
    std::atomic<bool> wanted { false };
    std::atomic<juce::uint32> lastUsed { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HexSpeechToText)
};

} // namespace kantus
