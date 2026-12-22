#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <memory>

namespace kantus {

/** Hex's speech service. Kantus starts it without a window and ends it again; it only answers this
    computer. It works on the processor, because the graphics card belongs to Magenta. Takes time,
    so not on the message thread, and only one thread may use it at a time. */
class HexService final {
public:
    using ShouldStop = std::function<bool()>;

    struct Answer {
        /** The HTTP status, 0 when no answer came. */
        int status = 0;
        juce::String body;
    };

    HexService();
    ~HexService(); ///< stop()

    /** `arguments` as they would be typed. False when it didn't start or `shouldStop` said so. */
    bool start(const juce::File& program, const juce::String& arguments, const ShouldStop& shouldStop);
    /** Ends it at once, with everything it started. */
    void stop();
    bool isRunning() const;

    /** Waits for the whole answer, or until `shouldStop` says so. */
    Answer ask(const juce::String& method, const juce::String& path, const juce::MemoryBlock& wav,
               const ShouldStop& shouldStop) const;

    /** The port in the line that the service prints when it is ready, 0 when the line is no such line. */
    static int readyPort(const juce::String& line, juce::String& token);

private:
    struct Process;

    std::unique_ptr<Process> process;
    int port = 0;
    juce::String token;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HexService)
};

} // namespace kantus
