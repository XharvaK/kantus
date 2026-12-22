#pragma once

#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <map>
#include <memory>
#include <optional>

/** Komites Live L1: one per Kantus session (owned by AudioSession). Starts and restarts the
    engine, owns the listen hub and every player's core, hands out voice slots, forwards each
    player's controls, keeps the taps in place, and reports one status for the UI.

    Threads: everything here runs on the message thread except where a comment says otherwise.

    Settings
    --------
    UserSettingsStore section <KomitesLive pythonExe=".." serverScript=".." portDir=".."
    modelDir=".." musicCocaDir=".." cacheDir=".." logFile=".." voices="1" rows="1"
    startAtLaunch="1" hardwareMonitoring="1" evenOutLevel="0"/>. Paths come only from here:
    the repo is public. startAtLaunch defaults on (Doc, 2026-12-12: "if I open Kantus, I'm 90%
    going to use players"); hardwareMonitoring defaults on (the owner hears himself on his
    interface) and evenOutLevel defaults off (players hear his natural level). The app's normal
    launch calls ensureStarted(), never a self-test or screenshot session.
    serverScript defaults to the first engine/komites_live/server.py found walking up from the
    executable's folder (the dev build sits inside the repo). A missing or wrong path gives the
    state notSetUp, with the missing item named in the status message. No licence wording.

    Starting
    --------
    ensureStarted() starts the engine when it is not running: when a project with a Komites
    player opens, when the first player is created, at launch if startAtLaunch, or on Retry. It
    creates one KomitesEngineClient (voices from settings) and calls start() with the settings'
    paths, rows and log file. After a crash (process gone, or engineState failed, or 2 s without a
    heartbeat bump) it waits 2 s, then 10 s, then 30 s between restarts; after the third failure
    it stays `stopped` until retry(). Every core is detached from the client before the client
    stops (KomitesPlayerCore::setClient(nullptr, -1) waits for the audio thread).

    Voice slots
    -----------
    `voices` slots (default 1; two live voices don't fit this card, report 85 section 5). A
    player that wants to be live (I on, or R armed) gets a free slot; with none free it is
    `waiting` and plays its takes. A slot frees when its player stops wanting it or is removed;
    the longest-waiting player gets it. Changes send {"op":"voice","voice":n,"active":bool}, and
    on a grant the player's full control set is sent with at -1 before the core goes live.

    Controls
    --------
    Each player's controls (KomitesController::PlayerState) go to the engine as one "set" with
    at -1 when they change (L4 adds scheduled `at`). Style text is embedded through
    requestEmbedText when edited; the 12 tokens come back through onMessage and are cached on the
    track (so a reopened project needs no embedding) and sent as {"tokens": [...]}. Until the
    tokens arrive the "set" carries {"text": ...}, which the engine also accepts.

    Taps and the clock
    ------------------
    While the edit holds at least one Komites player: every other audio track carries a
    KomitesTapPlugin last in its plugin list, added and moved with no undo step (plugin state
    added with a null UndoManager), and re-pinned last whenever a plugin list changes. The taps go
    again (no undo step) when the last player goes. A timer (about 50 ms) copies the transport's
    loop range into the hub (device samples), marks taps on tracks monitoring a live input as
    live, sets each core's rt (the device's input plus output latency, in samples), and updates
    which players want to be live from ProjectController's arm and monitor state.

    Status
    ------
    getStatus() for the Control Bar pill and the header (L2): state, progress, frame ms, p95,
    late frames (all players), VRAM, message, seconds until the next retry. */
namespace kantus {
class ProjectController;
}

namespace kantus::komites {

namespace te = tracktion;

/** The level each section's energy gives a player (Low a little down, High a little up), as
    timeline samples at `rate`. Empty when every section is Med. */
SectionTrimTimeline buildSectionTrimTimeline (const te::Edit& edit, const KomitesController::PlayerState& state,
                                              const std::vector<MarkerController::MarkerInfo>& markers, double rate);

class KomitesEngineService final : private juce::Timer {
public:
    struct Settings {
        juce::File pythonExe;
        juce::File serverScript;
        juce::File portDir;
        juce::File modelDir;
        juce::File musicCocaDir;
        juce::File cacheDir;
        juce::File logFile;       ///< optional: the engine writes its log here (--log)
        int voices = 2;           ///< 1..kMaxVoices; two since L6 (a batched pair fits)
        int rows = 1;             ///< 1 or 2 conditioning rows at start (Tighter style's start value)
        bool startAtLaunch = true;
        bool hardwareMonitoring = true; ///< user hears armed tracks on the interface, not in Kantus
        bool evenOutLevel = false;      ///< auto-leveller on the player's summed listen feed

        static constexpr const char* kTag = "KomitesLive";

        /** Reads the section; missing attributes keep the defaults above, and an empty
            serverScript falls back to findDefaultServerScript(). */
        static Settings load (const juce::File& settingsFile);
        bool save (const juce::File& settingsFile) const;

        /** True when every required path exists. Otherwise false, with `missing` naming the
            first one in plain words ("the Python program", "the engine script", "the model
            folder", ...). logFile is optional. */
        bool isComplete (juce::String& missing) const;

        /** engine/komites_live/server.py in the nearest parent of `startDir` that has one. */
        static juce::File findDefaultServerScript (const juce::File& startDir);

        KomitesEngineClient::Paths toPaths() const;
    };

    enum class State {
        notSetUp,   ///< a path is missing; the pill says "Not set up" with a Settings button
        stopped,    ///< not running (never started, quit, or gave up after three failures)
        starting,   ///< launched, loading or compiling (progress 0..1)
        ready,      ///< processing frames
        restarting, ///< crashed; waiting before the next attempt
    };

    struct Status {
        State state = State::stopped;
        float progress = 0.0f;
        float frameMs = 0.0f;
        float p95FrameMs = 0.0f;
        std::uint64_t lateFrames = 0;
        std::uint64_t vramBytes = 0;
        double retryInSeconds = 0.0;
        int restartsUsed = 0;
        juce::String message;
    };

    /** Per-player live state, for the header word (L2) and the tests. */
    enum class PlayerLiveState {
        off,     ///< I and R off: plays takes
        waiting, ///< wants to be live, no free slot or engine not ready: plays takes
        live,    ///< has a slot and the engine is ready
    };

    KomitesEngineService (te::Engine& engine, juce::File settingsFile);
    ~KomitesEngineService() override; ///< stops the engine, detaches every core

    KomitesEngineService (const KomitesEngineService&) = delete;
    KomitesEngineService& operator= (const KomitesEngineService&) = delete;

    /** The service of a Tracktion engine, for the plugins (message thread), or null. */
    static KomitesEngineService* forEngine (te::Engine& engine);

    /** The edit and project the service watches. Called at start-up and on every edit swap. */
    void setEdit (te::Edit& edit, ProjectController& project);

    /** The device rate and block size; prepares the hub and every core. */
    void setDeviceFormat (double sampleRate, int maxBlockSize);

    //==============================================================================================
    // Engine

    const Settings& getSettings() const noexcept;
    /** Saves to the settings file and, when a path changed while running, restarts. */
    void setSettings (const Settings& settings);

    /** True when a listened track should feed its raw wave input to the players: hardware
        monitoring is on, the track is armed, Kantus does not monitor it, and it has a wave input. */
    static bool shouldFeedRawInput (bool hardwareMonitoring, bool armed, bool kantusMonitors,
                                    bool hasWaveInput) noexcept;

    void ensureStarted();
    /** True when work that nobody pressed a button for may use the engine: it runs already, or this
        is the real app and it can be started. */
    bool canStart() const;
    void retry();
    void stopEngine();

    /** Jam: with the transport stopped, a live player (I on, a voice) plays along with the
        monitored inputs on a free-running clock. Voice grants are not changed. Starting the
        transport turns Jam off. Message thread. */
    void setJam (bool on);
    bool isJam() const;

    /** The app's normal launch calls this once; self-tests and screenshots never do, so they
        never start Python. It starts the engine now if startAtLaunch, and from then on starts
        it once per project when a Komites player is there (opened or created). stopEngine()
        holds that off until another project opens. */
    void allowAutoStart();
    Status getStatus() const;

    /** Null while not started. */
    KomitesEngineClient* getClient() noexcept;
    std::shared_ptr<KomitesListenHub> getHub() const;

    //==============================================================================================
    // Players

    /** The core for a player track, created on first ask (prepared at the current format).
        KomitesPlayerPlugin calls it from initialise(). */
    std::shared_ptr<KomitesPlayerCore> coreForTrack (const juce::String& trackId);
    /** A tap's source id in the hub for a track, registered on first ask. */
    KomitesListenHub::SourceId sourceForTrack (const juce::String& trackId);

    /** Whether the player wants a voice (I on or R armed). Normally the timer derives it from
        ProjectController; tests call it directly. */
    void setWantsLive (const juce::String& trackId, bool wants);
    PlayerLiveState getLiveState (const juce::String& trackId) const;
    int getVoiceOf (const juce::String& trackId) const; ///< -1 when none

    /** Sends the player's whole control set (KomitesController::buildSetMessage) when it holds a
        voice. Returns false when it holds none or the pipe is down. */
    bool sendControls (const juce::String& trackId, const juce::var& setMessage);

    /** "Fresh start" for one live player: its next playing block starts a new engine epoch, as
        stop and play would. Returns false when the player is not live. */
    bool freshStart (const juce::String& trackId);

    /** Screenshots run no engine: these make getStatus() and getLiveState() report what a
        scenario needs. Never used by the app itself. */
    void setStatusOverrideForScreenshot (std::optional<Status> status);
    void setLiveStateOverrideForScreenshot (const juce::String& trackId, PlayerLiveState state);

    /** Embeds `text` for a player; `onTokens` runs on the message thread with the 12 tokens (or
        an empty array on error). */
    void embedText (const juce::String& text, std::function<void (juce::Array<int>)> onTokens);

    /** Embeds a style from words and a clip together: clipWeight 0 is words only, 1 the clip
        only. Sends {"op":"embed","text":...,"wav":<full path>,"clipWeight":...}. */
    void embedStyle (const juce::String& text, const juce::File& clip, float clipWeight,
                     std::function<void (juce::Array<int>)> onTokens);

    /** A recording to play again as another instrument (engine/komites_live/imitate.py). */
    struct Imitation {
        struct Hit { double seconds = 0.0; int note = 36; int velocity = 100; };

        juce::File recording;     ///< wave file, any rate
        juce::File result;        ///< written by the engine at 48 kHz, same length and timing
        juce::String prompt;      ///< the instrument and its sound
        juce::String role;        ///< "bass", "drums" or "other"
        juce::Array<float> pull;  ///< how hard each codec level is held to the recording
        std::vector<Hit> hits;    ///< drums, optional: stay close to these on a plain kit instead
        float styleAmount = 1.4f;
        int seed = 1;
    };

    /** A part to write for a player, faster than real time (engine/komites_live/write.py). */
    struct Writing {
        juce::File heard;    ///< what the player hears, lead-in included; a wave file at any rate
        juce::File result;   ///< written by the engine at 48 kHz, same length and timing
        juce::var controls;  ///< KomitesController::buildSetMessage
        /** Further "set" objects, each with "from": the second of the file it is heard from. */
        juce::Array<juce::var> changes;
    };

    using RenderProgress = std::function<void (double progress)>;
    using RenderDone = std::function<void (juce::String error)>;

    /** Both start the engine if it is off and queue an offline render, one at a time in the
        order asked for. Live players wait while one runs (their badge says so) and get their
        voices back after; a pass being recorded and a jam go first. The callbacks run on the
        message thread; onDone runs once, with an empty error when the result file is there, and
        not at all after cancelRender(). Return the id cancelRender() takes. */
    int startImitation (const Imitation& imitation, RenderProgress onProgress, RenderDone onDone);
    int startWriting (const Writing& writing, RenderProgress onProgress, RenderDone onDone);
    void cancelRender (int id);
    bool isRendering() const;
    /** True while the next render waits for a recording or a jam to end. */
    bool isRenderWaitingForPlayers() const;

    /** Adds or removes taps and player plugins so the edit matches the rules above. Run by the
        timer; public for tests and for KomitesController right after it creates a player. */
    void syncEditPlugins();

    /** Test seam: start against an engine started by other means (the fake engine) through
        KomitesEngineClient::openChannelsOnly. */
    bool startWithChannelsOnlyForTesting (juce::String& error);
    /** Test seam: run one timer tick now. */
    void tickForTesting();

    /** Test seam: how the next child process is launched (null: the client's Win32 launcher). */
    void setLauncherFactoryForTesting (std::function<std::unique_ptr<KomitesEngineClient::Launcher>()> factory);
    /** Test seam: the delays before the first, second and third restart. */
    void setRestartDelaysForTesting (int firstMs, int secondMs, int thirdMs);
    /** Test seam: how long the engine must stay ready without a crash before the restart
        count is cleared (30 s in the app). */
    void setReadyStableDelayForTesting (int ms);
    /** Test seam: the section-schedule fingerprint for an edit and player state. */
    static juce::String sectionsFingerprintForTesting (const te::Edit& edit,
                                                       const KomitesController::PlayerState& state);
    /** Test seam: how many segments the published Chord Guide timeline holds. */
    int chordGuideSegmentCountForTesting() const;
    /** Test seam: the last control message the service wrote to the pipe. */
    juce::var lastSentControlForTesting() const;
    /** Test seam: the embed requests made, in order ({"op":"embed", ...} messages). */
    juce::Array<juce::var> getEmbedRequestsForTesting() const;
    /** How many embed requests were sent in all (the list above keeps only the last 32). */
    int getEmbedRequestCountForTesting() const;
    /** The source ids last sent to this player's core (its listensTo resolved). */
    std::vector<KomitesListenHub::SourceId> selectedSourcesForTesting (const juce::String& trackId) const;

private:
    void timerCallback() override;

    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
