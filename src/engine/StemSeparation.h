#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Runs the Demucs stem separation sidecar and imports the result into an Edit.

    The sidecar speaks one JSON object per line over stdout and reads commands
    from a control file (`--control`, because juce::ChildProcess cannot write to
    a child's stdin on Windows). The wire format is the one documented in
    sidecar/stem-engine/README.md.

    GPU lifecycle (binding M4c rule): panelOpened() keeps the model resident,
    panelClosed() starts the 300 second idle countdown, and reopening or reusing
    the sidecar cancels it. When it fires the client sends `unload` and `quit`
    and terminates the process, which is the guaranteed way to free VRAM.

    One job at a time. All callbacks are delivered on the message thread.
*/
class StemSeparationClient final : private juce::Timer {
public:
    enum class Preset {
        twoStems,
        fourStems,
        sixStems
    };

    struct Result {
        bool success = false;
        juce::String error;
        juce::StringArray stems;
        std::vector<juce::File> files;
        bool usedGpu = false;
    };

    /** One decoded sidecar line. Public so tests can exercise parseMessage(). */
    struct Message {
        enum class Kind {
            none,
            progress,
            loaded,
            done,
            error,
            status
        };

        Kind kind = Kind::none;
        bool ok = false;
        float progress = 0.0f;
        juce::StringArray stems;
        juce::StringArray files;
        juce::String error;
        juce::String message;
        juce::String model;
        juce::String device;
        bool gpu = false;
        bool hasGpu = false;
    };

    /** Test seam for the process link; the real one wraps juce::ChildProcess. */
    class SidecarTransport {
    public:
        virtual ~SidecarTransport() = default;

        /** Starts the child. `arguments` is the full command line. */
        virtual bool begin (const juce::StringArray& arguments, juce::String* error) = 0;
        /** Appends one already-terminated JSON line. */
        virtual bool writeText (const juce::String& text) = 0;
        /** Reads up to maxBytes of stdout. Returns >0, 0 at EOF, or -1 when nothing is ready. */
        virtual int readBytes (char* destination, int maxBytes) = 0;
        /** Reads up to maxBytes of stderr. Returns >0, 0 at EOF, or -1 when nothing is ready. */
        virtual int readErrorBytes (char* destination, int maxBytes)
        {
            juce::ignoreUnused (destination, maxBytes);
            return 0;
        }
        virtual bool isProcessAlive() const = 0;
        /** Stops the link. forceKill terminates the process. */
        virtual void stop (bool forceKill) = 0;
    };

    explicit StemSeparationClient (te::Edit& editToUse);
    ~StemSeparationClient() override;

    StemSeparationClient (const StemSeparationClient&) = delete;
    StemSeparationClient& operator= (const StemSeparationClient&) = delete;

    //==========================================================================
    // Protocol helpers (static, no instance needed)

    static juce::String presetName (Preset);
    static bool presetFromName (const juce::String& name, Preset& presetOut);
    static int stemCount (Preset);
    /** Stem names in Demucs output order. */
    static juce::StringArray presetStemNames (Preset);
    /** htdemucs / htdemucs_ft, or htdemucs_6s for the 6-stem preset. */
    static juce::String modelForPreset (Preset, const juce::String& requestedModel);

    /** Decodes one JSON line. Unknown events are `status`; bad JSON is !ok. */
    static Message parseMessage (const juce::String& line);

    //==========================================================================
    // Job control

    /** Starts one separation asynchronously. The source range is the requested
        range, else the cycle range, else the whole edit. Returns false when the
        arguments are unusable or a job is already running. */
    bool start (const juce::File& pythonExe,
                const juce::File& script,
                Preset preset,
                const juce::File& outputDir,
                juce::String* error = nullptr);

    /** Cancels, waits for the worker, kills the sidecar and removes every file
        and clip the job created. Safe to call when idle. */
    void cancel();

    bool isRunning() const noexcept { return running.load (std::memory_order_acquire); }
    float getProgress() const noexcept { return progress.load (std::memory_order_acquire); }

    /** True while the sidecar process holds a loaded model. */
    bool isModelLoaded() const noexcept { return modelLoaded.load (std::memory_order_acquire); }

    void onFinished (std::function<void (Result)> callback);

    /** Optional model request; "htdemucs" by default, "htdemucs_ft" allowed. */
    void setModel (const juce::String& modelName);
    juce::String getModel() const;

    /** Restricts the job to a range (a clip or a selection). */
    void setSourceRange (std::optional<te::TimeRange> range);
    te::TimeRange resolveSourceRange() const;

    /** Rough pre-flight disk estimate for the stems plus the source render. */
    static juce::int64 estimateDiskBytes (te::TimeRange, Preset, double sampleRate = 48000.0);

    //==========================================================================
    // GPU lifecycle

    void panelOpened();
    void panelClosed();

    /** Default is 300 seconds. Clamped to >= 0. */
    void setIdleTimeoutSeconds (double seconds);
    double getIdleTimeoutSeconds() const noexcept { return idleTimeoutSeconds; }

    /** Number of times the idle rule has unloaded the sidecar. */
    int getIdleUnloadCount() const noexcept { return idleUnloadCount; }

    /** Last device / fallback note from the sidecar ("CUDA is not available..."). */
    juce::String getLastStatusMessage() const;

    /** Runs one idle-timer tick synchronously. For tests only. */
    void pumpIdleForTests();
    bool isIdleTimerRunningForTest() const noexcept { return isTimerRunning(); }

    //==========================================================================
    // Import

    /**
        Copies the stem files under `<project>/Stems/<clipId>/` (or a temp folder
        when the edit has no project path), adds one audio track per stem at the
        source position, and records the manifest. One undo step: "Split Stems".
        Returns the imported files, or an empty list on failure.
    */
    static std::vector<juce::File> importStems (te::Edit& edit,
                                                const juce::StringArray& files,
                                                te::TimeRange sourceRange,
                                                juce::String* error = nullptr);

    //==========================================================================
    // Test seams

    void setTransportForTests (std::unique_ptr<SidecarTransport> transportToUse);
    void setModelLoadedForTests (bool loaded);

private:
    struct JobOptions {
        juce::File pythonExe;
        juce::File script;
        juce::File outputBase;
        juce::File jobDir;
        juce::File controlFile;
        juce::File sourceWav;
        Preset preset = Preset::fourStems;
        juce::String model;
        bool testTransport = false;
    };

    void workerMain (JobOptions options, te::TimeRange range, std::uint64_t jobGeneration);
    bool ensureTransport (const JobOptions& options, bool& needsLoad, juce::String& error);
    void deliverAsync (std::uint64_t jobGeneration,
                       Result result,
                       std::vector<juce::File> producedFiles,
                       te::TimeRange range);
    void cleanupJobArtifacts();
    void finishIdleTimerIfNeeded (bool afterJob = false);

    void timerCallback() override;
    void idleTick();
    void performIdleUnload();
    void startIdleCountdown();
    bool sendCommandLine (const juce::String& line);

    static bool renderSourceToWav (te::Edit& edit,
                                   te::TimeRange range,
                                   const juce::File& destination,
                                   const std::atomic<bool>* cancelFlag,
                                   const std::function<void (float)>& onProgress,
                                   juce::String* error);
    static std::unique_ptr<SidecarTransport> createProcessTransport (const juce::File& controlFile);

    te::Edit& edit;
    std::function<void (Result)> finishedCallback;

    std::atomic<bool> running { false };
    std::atomic<bool> cancelRequested { false };
    std::atomic<bool> modelLoaded { false };
    std::atomic<bool> shuttingDown { false };
    std::atomic<bool> finishSent { false };
    std::atomic<bool> usedGpu { false };
    std::atomic<float> progress { 0.0f };
    std::atomic<std::uint64_t> generation { 0 };

    std::thread worker;
    std::optional<te::ScopedThreadExitStatusEnabler> workerExitStatus;
    std::unique_ptr<SidecarTransport> transport;
    juce::CriticalSection transportLock;

    std::optional<te::TimeRange> requestedRange;
    juce::String modelRequest = "htdemucs";

    juce::File activeJobDir;
    juce::File activeOutputBase;
    juce::File sessionControlFile;
    bool activeOutputBaseCreated = false;
    bool testTransportInjected = false;

    bool panelOpen = false;
    bool idleCountdownRunsWhileOpen = false;
    double idleTimeoutSeconds = 300.0;
    double idleDeadlineMs = 0.0;
    int idleUnloadCount = 0;

    juce::String lastStatusMessage;
    mutable juce::CriticalSection statusLock;

    std::shared_ptr<std::atomic<bool>> aliveToken = std::make_shared<std::atomic<bool>> (true);

    JUCE_LEAK_DETECTOR (StemSeparationClient)
};

} // namespace kantus
