#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;
class AudioSession;

/**
    The Rehearsal Loop engine.

    Starts an ordinary cycle recording over a section with the live Komites players,
    counts laps from the playhead, and on Keep selects the chosen lap's take as the
    active take on the input and player tracks, restores their arm and monitoring
    state, and plays the kept lap back. Mark records a lap to keep on a plain stop
    while the rehearsal keeps rolling.
*/
class RehearsalController final {
public:
    enum class State { idle, starting, rehearsing, finishing };

    struct SpanRequest {
        int markerId = 0;                           // a section by marker id (the UI)
        juce::String section;                       // or by name (case-insensitive) or 1-based number (agents)
        std::optional<double> startBeat, endBeat;   // or an explicit span
        juce::StringArray trackIds;                 // the owner's input tracks; empty: see start
        int preferredTrackIndex = -1;               // the UI's selected track index
    };

    struct Result {
        bool ok = false;
        juce::String error, message;
    };

    struct LastResult {
        juce::String reason;
        int keptLap = 0;
        int laps = 0;
        int tracksSelected = 0;
    };

    struct Status {
        State state = State::idle;
        double startBeat = 0.0;
        double endBeat = 0.0;
        int lap = 0;
        double fraction = 0.0;
        bool pendingKeep = false;
        int markedLap = 0;
        juce::StringArray inputTrackIds, playerTrackIds;
        juce::String playsOnTrackId; // see playsOn
        std::optional<LastResult> last;
    };

    struct Hooks {
        std::function<bool(int)> startRecording;
        std::function<void()> stop, play;
        std::function<bool()> isRecording, isPlaying;
        std::function<double()> positionBeats;
    };

    explicit RehearsalController(AudioSession&);

    Result start(const SpanRequest&);
    Result keep(bool keepRolling, int* lapOut = nullptr, bool* pendingOut = nullptr);
    void tick();
    Status getStatus() const;
    bool isActive() const;   // state != idle
    /** True for a track that was only selected, not armed, and already has a part here. Its part
        is heard while the band rehearses, and a lap in which you play nothing leaves it no take. */
    bool playsOn(const te::AudioTrack&) const;
    void setHooksForTest(Hooks);  // replaces the defaults

private:
    struct TrackPlan {
        juce::String trackId;
        int baselineTakes = 0;
        bool isPlayer = false;
    };

    struct TrackSnapshot {
        juce::String trackId;
        bool armed = false;
        bool monitoring = false;
    };

    void installDefaultHooks();
    bool anyPlayerCapturing() const;
    void restoreSnapshot();
    void finalise();

    AudioSession& session;
    Hooks hooks;
    State state = State::idle;
    double spanStart = 0.0;
    double spanEnd = 0.0;
    int lap = 0;
    double fraction = 0.0;
    bool pendingKeep = false;
    int markedLap = 0;
    double lastPos = 0.0;
    int startingSilentTicks = 0;
    int finishingTicks = 0;
    juce::String finishReason;
    int keptLap = 0;
    std::optional<LastResult> last;
    juce::String playsOnTrackId;
    std::vector<TrackPlan> inputPlans;
    std::vector<TrackPlan> playerPlans;
    std::vector<TrackSnapshot> snapshot;
};

} // namespace kantus
