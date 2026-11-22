#pragma once

#include "engine/CapabilityExporter.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include <vector>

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

    /** The command line flag that puts Kantus into single-file capability harvest mode (stage 2). */
    static constexpr const char* harvestFlag = "--vst3-harvest-worker";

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

    /** The outcome of stage 2 for one file. capabilities holds one entry per type the child could
        instantiate; a type that failed carries its own harvestError. */
    struct HarvestResult {
        juce::String file;                          /**< Absolute path of the harvested file. */
        bool ok = false;                            /**< The child exited 0 and wrote a readable list. */
        bool crashed = false;                       /**< The child died without a usable result. */
        bool timedOut = false;                      /**< The child was killed at the harvest timeout. */
        std::vector<PluginCapability> capabilities; /**< Parsed child output. */
        juce::String error;                         /**< Reason when ok is false. */
    };

    /** Scans one VST3 file in a child process. Never loads the plugin in this process. */
    Result scanFile(const juce::File& vst3File) const;

    /** Stage 2: runs "<exe>" --vst3-harvest-worker "<plugin file>" "<json>" with a 30 second timeout
        and parses the capabilities the child wrote. A failure here never blacklists the file. */
    HarvestResult harvestFile(const juce::File& vst3File) const;

    /** The fingerprint of a plugin file. For a bundle folder this is the module binary under
        Contents/x86_64-win when it exists, else the newest file inside the bundle (the walk is
        capped), else the folder itself. A single file is fingerprinted directly. */
    static FileFingerprint fingerprintFor(const juce::File& vst3);

    /** Returns the stable result XML path for this plugin under tempDir.

        The name depends only on the plugin's absolute path, so a rescan reuses the
        same file and two different plugins (or two folders that share a filename)
        never collide.
    */
    static juce::File resultFileFor(const juce::File& vst3File, const juce::File& tempDir);

    /** Launches an explicit command line and waits at most timeoutMs, then kills it.

        The wait runs in 50 ms slices and checks threadShouldExit(), so a cancelled scan
        kills its child and returns instead of blocking workerLock() forever.
    */
    static ChildProcessOutcome runCommandLineWithTimeout(const juce::String& commandLine, int timeoutMs);

    /** Test seam: the same runner under the same worker lock the scans take. */
    static ChildProcessOutcome runCommandLineWithTimeoutForTest(const juce::String& commandLine,
                                                               int timeoutMs);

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
