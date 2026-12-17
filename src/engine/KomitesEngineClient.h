#pragma once

#include "engine/KomitesShm.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <functional>
#include <memory>

/** Kantus's side of a Komites Live engine (protocol v1, docs/komites-live-protocol.md).

    Owns the shared-memory block, the input event and the duplex control pipe, and starts the
    engine process headless (no window) inside a Win32 job object that kills it when Kantus goes.

    Threads:
      - pushInput, signalInput, popOutput: the audio thread. Wait-free: no locks, no allocation,
        no system calls except SetEvent in signalInput.
      - start, stop, sendControl, requestEmbed*: any non-audio thread.
      - onMessage: called on the JUCE message thread for every JSON line the engine sends. */
namespace kantus::komites {

class KomitesEngineClient final {
public:
    /** Where the engine lives. All of it comes from settings, never from code: the repo is public. */
    struct Paths {
        juce::File pythonExe;    ///< the venv's python.exe (not pythonw.exe: we pass CREATE_NO_WINDOW)
        juce::File serverScript; ///< engine/komites_live/server.py in the Kantus repo
        juce::File portDir;      ///< the magenta-realtime-torch checkout
        juce::File modelDir;     ///< folder with mrt3_base.safetensors and spectrostream.safetensors
        juce::File musicCocaDir; ///< folder with MusicCoCa's TFLite files
        juce::File cacheDir;     ///< compile caches (short path)
        int rows = 1;            ///< conditioning rows per voice at start (1 or 2)
        juce::File logFile;      ///< optional: the engine appends its log here (--log)
    };

    struct Status {
        EngineState state = kStateStarting;
        float progress = 0.0f; ///< 0..1 while loading
        float frameMs = 0.0f;
        float p95FrameMs = 0.0f;
        std::uint64_t vramBytes = 0;
        juce::String message;  ///< last status or error text from the engine
        bool processAlive = false;
    };

    /** Test seam for starting the child process. The real one is a Win32 launcher. */
    class Launcher {
    public:
        virtual ~Launcher() = default;
        /** Starts the child with `commandLine` (already quoted). */
        virtual bool launch (const juce::String& commandLine, juce::String& error) = 0;
        virtual bool isRunning() const = 0;
        /** Hard stop. */
        virtual void terminate() = 0;
        /** Test seam: the OS process id of the child, 0 when there is none. */
        virtual unsigned long processIdForTesting() const { return 0; }
    };

    /** The real launcher: CreateProcessW with CREATE_NO_WINDOW | CREATE_SUSPENDED, assigned to a
        job object with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE, HIGH_PRIORITY_CLASS, then resumed. */
    static std::unique_ptr<Launcher> createWin32Launcher();

    explicit KomitesEngineClient (int voices = 1);
    ~KomitesEngineClient(); ///< stop()

    KomitesEngineClient (const KomitesEngineClient&) = delete;
    KomitesEngineClient& operator= (const KomitesEngineClient&) = delete;

    /** Creates the mapping, event and pipe (unique names per instance), then launches
        `"<python>" -u "<server>" --shm <name> --event <name> --pipe <name> --voices <n>
        --port-dir ... --model-dir ... --musiccoca-dir ... --cache-dir ...` through `launcher`
        (createWin32Launcher() when null). Returns false with `error` set on any failure. */
    bool start (const Paths& paths, juce::String& error, std::unique_ptr<Launcher> launcher = nullptr);

    /** Creates the mapping, event and pipe without launching anything, for an engine started by
        other means (the fake engine in tests). */
    bool openChannelsOnly (juce::String& error);

    /** Requests stop without blocking the caller: terminates the process/job at once, queues
        quit, and closes the pipe, event and mapping on a background thread. Safe to call twice. */
    void stop();

    /** Joins any pending asynchronous stop cleanup threads while JUCE statics are still alive. */
    static void drainCleanupForShutdown();

    //==============================================================================================
    // Audio thread

    /** Copies one frame (kFrameSamples interleaved stereo floats) and its header into voice's input
        ring. Returns false and counts VoiceStats::inDropped when the ring is full. */
    bool pushInput (int voice, const float* interleavedStereo, const FrameHeader& header) noexcept;

    /** Wakes the engine (SetEvent). Call once after the pushes of one audio block. */
    void signalInput() noexcept;

    /** Takes the oldest output frame of `voice`. Returns false when none is waiting. */
    bool popOutput (int voice, float* interleavedStereoOut, FrameHeader& header) noexcept;

    /** Output frames waiting for `voice`. */
    int availableOutput (int voice) const noexcept;

    /** Empties both rings of `voice` (on a voice release or grant). Never called while the
        audio thread is using the voice. */
    void flushVoice (int voice) noexcept;

    //==============================================================================================
    // Control

    /** Queues `message` as one JSON line for the writer thread. Never blocks; a full queue
        drops its oldest set/stats line and never a voice/quit line. Returns false if the pipe
        is not connected. Never called from the audio thread. */
    bool sendControl (const juce::var& message);

    /** {"op":"embed","id":id,"text":text}; the answer arrives through onMessage as
        {"op":"embedded","id":id,"tokens":[12 ints]}. */
    bool requestEmbedText (const juce::String& id, const juce::String& text);

    /** {"op":"embed","id":id,"wav":path}: a style from an audio file. */
    bool requestEmbedAudio (const juce::String& id, const juce::File& wav);

    /** Every JSON line from the engine, parsed, on the message thread. */
    std::function<void (const juce::var&)> onMessage;

    Status getStatus() const;
    bool isPipeConnected() const noexcept;

    juce::String getMappingName() const;
    juce::String getEventName() const;
    juce::String getPipeName() const;
    int getVoices() const noexcept;

    /** The mapped block, for tests. Null before start/openChannelsOnly. */
    SharedBlock* getSharedBlockForTesting() noexcept;

    /** Test seam: the last JSON line received with this op, or void when none arrived yet. */
    juce::var lastMessageForTesting (const juce::String& op) const;

private:
    struct Impl;
    std::shared_ptr<Impl> impl;
};

} // namespace kantus::komites
