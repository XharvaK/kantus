#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

namespace kantus {

/** Scans one VST3 file per separate Kantus process.

    A plugin that crashes while its description is being read must never take the
    session with it, so scanFile() launches

        "<exe>" --vst3-scan-worker "<plugin file>" "<result xml>"

    waits at most timeoutMs, kills the child when it hangs, and reads back the
    PluginDescriptions the child wrote. The current process never loads the plugin.

    scanFile() is const and safe to call from any thread. Concurrent calls are
    serialised so two threads cannot share one plugin's result file.

    All paths in Result and Blacklist are absolute.
*/
class PluginScanWorker final {
public:
    /** The command line flag that puts Kantus into single-file scan worker mode. */
    static constexpr const char* workerFlag = "--vst3-scan-worker";

    struct Result {
        juce::String file;                                 /**< Absolute path of the scanned file. */
        bool ok = false;                                   /**< The child exited 0 and wrote a readable plugin list. */
        bool crashed = false;                              /**< The child died without a usable result. */
        bool timedOut = false;                             /**< The child was killed at timeoutMs. */
        juce::Array<juce::PluginDescription> descriptions; /**< Types the child reported; may be empty. */
        juce::String error;                                /**< Reason when ok is false. */
    };

    /** The observable outcome of one child process launch.

        Public so the self-test can prove the timeout and kill path with a harmless
        helper command instead of a deliberately hanging VST3.
    */
    struct ChildProcessOutcome {
        bool started = false;  /**< CreateProcess succeeded. */
        bool finished = false; /**< The child exited before the timeout. */
        bool killed = false;   /**< The child was still running at the timeout and was killed. */
        int exitCode = 0;      /**< Exit code when finished; meaningless when killed. */
    };

    explicit PluginScanWorker(juce::File executablePath, int timeoutMs = 15000);

    /** Scans one VST3 file in a child process. Never loads the plugin in this process. */
    Result scanFile(const juce::File& vst3File) const;

    /** Returns the stable result XML path for this plugin under tempDir.

        The name depends only on the plugin's absolute path, so a rescan reuses the
        same file and two different plugins (or two folders that share a filename)
        never collide.
    */
    static juce::File resultFileFor(const juce::File& vst3File, const juce::File& tempDir);

    /** Launches an explicit command line and waits at most timeoutMs, then kills it.

        waitForProcessToFinish polls with a short sleep, so this never busy spins.
    */
    static ChildProcessOutcome runCommandLineWithTimeout(const juce::String& commandLine, int timeoutMs);

    /** Files that crashed or hung while being scanned.

        The caller persists this in UserSettingsStore; this type only converts to
        and from a juce::var. Paths compare with juce::File::operator==, which is
        case-insensitive on Windows.
    */
    struct Blacklist {
        juce::StringArray files;

        bool contains(const juce::File& file) const;
        void add(const juce::File& file);
        void remove(const juce::File& file);
        juce::var toVar() const;
        static Blacklist fromVar(const juce::var& value);
    };

private:
    juce::File executable;
    int timeoutMilliseconds;
};

} // namespace kantus
