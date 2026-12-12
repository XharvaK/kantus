#pragma once

#include "engine/KomitesPresets.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>
#include <optional>

/** Komites Live L1: the message-thread side of Komites players. Creates players, holds their
    state on the track, answers the kantus.live.* commands, and turns captured passes into takes.
    Owned by AudioSession beside KomitesEngineService.

    The player track
    ----------------
    A Komites player is a normal audio track with kantusKomitesPlayer="1" and a child
    <KOMITES_PLAYER .../> holding PlayerState (below). KomitesPlayerPlugin sits first in its
    plugin list. Its clips are its kept takes, in take folders, like any recorded audio track.

    Capture and takes
    -----------------
    Every live pass is captured, R or not (Keep last pass needs it):
      - A message-thread timer (about 100 ms) drains each core's KomitesCaptureRing into a
        temporary WAV of the current pass (48 kHz or the device rate, 32-bit float, stereo) in
        the project's recording folder, with each block's timeline position, lap and epoch.
        A pass ends at a new epoch (stop, seek) or when the player stops being live.
      - If the track was armed and the transport recording, then on stop the pass becomes takes
        through ProjectController::addTakeToRegionFolder in one undo transaction: one take per
        cycle lap, each covering the loop range, all in one folder; or one take for the pass
        without cycle, covering the timeline range it played. Each take's audio is the output
        the player played at each timeline position.
      - The last 2 minutes of the newest pass are kept even without R. keepLast(track) turns
        them into a take (one undo step, "Keep Last Pass").
      - Each take's metadata (TakeInfo::metadataJson) holds role, style text, style tokens,
        style levels, the guidance values and seed, for reference only.
      - Temporary pass files that never became takes are deleted when the project closes.

    Commands (the catalogue, for tests and Auris)
    ---------------------------------------------
      kantus.live.create   {preset | role, style?, name?}       -> {trackId}
      kantus.live.set      {trackId, role?, style?, styleLevels?, follow?, styleAmount?,
                            variation?, roleStrength?, range?, seed?, tacet?, tighterStyle?}
      kantus.live.keepLast {trackId}                             -> {folderId, takeIndex}
      kantus.live.status   {}                                    -> engine status and players

    Every write is one undo step. Players and Auris only ever add takes; nothing overwrites. */
namespace kantus {
class AudioSession;
class ProjectController;
}

namespace kantus::komites {

namespace te = tracktion;

class KomitesEngineService;

class KomitesController final : private juce::Timer {
public:
    static const juce::Identifier kPlayerProp; ///< "kantusKomitesPlayer" on the track state
    static const juce::Identifier kStateNode;  ///< "KOMITES_PLAYER" child of the track state

    /** What a player plays and how. Saved on the track; sent to the engine as one "set". */
    struct PlayerState {
        juce::String presetId;
        juce::String role = "bass";      ///< a ROLE_NAMES value, or empty for Auto (role null)
        juce::String styleText;
        juce::Array<int> styleTokens;    ///< 12 MusicCoCa tokens once embedded; empty before
        int styleLevels = 6;             ///< 1..12
        float follow = 0.6f;             ///< cfgAudio 0..3
        float styleAmount = 1.4f;        ///< cfgStyle 0..4
        float roleStrength = 3.6f;       ///< cfgRole 0..6
        float variation = 1.0f;          ///< temperature 0.6..1.4
        int range = 30;                  ///< topK 5..100
        int seed = 0;                    ///< 0 = let the engine pick
        bool tacet = false;
        bool tighterStyle = false;       ///< two conditioning rows (Doc's default: off)
        juce::StringArray listensTo;     ///< track ids; empty = every non-Komites track

        juce::ValueTree toValueTree() const;
        static PlayerState fromValueTree (const juce::ValueTree&);
        static PlayerState fromPreset (const KomitesPreset&);
    };

    KomitesController (AudioSession& session, KomitesEngineService& service);
    ~KomitesController() override;

    KomitesController (const KomitesController&) = delete;
    KomitesController& operator= (const KomitesController&) = delete;

    /** Rebinds to a new edit (AudioSession calls it on every edit swap). */
    void setEdit (te::Edit& edit, ProjectController& project);

    //==============================================================================================
    // Players

    /** Adds a player track (named after the preset unless `name` is set) with the plugin first
        and the state from the preset, one undo step "New Komites Player". Starts the engine
        (KomitesEngineService::ensureStarted) and syncs the taps. Returns null on failure. */
    te::AudioTrack* createPlayer (const juce::String& presetId, const juce::String& name = {});

    static bool isPlayerTrack (const te::Track& track);
    juce::Array<te::AudioTrack*> getPlayerTracks() const;

    std::optional<PlayerState> getState (const te::AudioTrack& track) const;
    /** Writes the state (one undo step "Change Komites Player"), re-embeds the style when its
        text changed, and sends the controls when the player holds a voice. */
    bool setState (te::AudioTrack& track, const PlayerState& state);

    /** The "set" message for a voice: {"op":"set","voice":n,"at":-1, role, style, styleLevels,
        cfgStyle, cfgAudio, cfgRole, temperature, topK, seed, tacet, tighterStyle}. */
    static juce::var buildSetMessage (const PlayerState& state, int voice);

    //==============================================================================================
    // Takes

    /** Makes a take of the last 2 minutes of the newest pass. Returns false (with `error`) when
        nothing was played. One undo step "Keep Last Pass". */
    bool keepLast (te::AudioTrack& track, juce::String& error, juce::String* folderIdOut = nullptr,
                   int* takeIndexOut = nullptr);

    /** Drains the capture rings now, and finalises takes if the transport has stopped. The timer
        runs it; public for tests. */
    void pumpCapture();

    //==============================================================================================
    // Commands

    static juce::StringArray getCommandIds();
    static juce::var describeCommands();
    /** Runs one kantus.live.* command. The result is an object with "ok" and, on failure,
        "error" and "message". */
    juce::var applyCommand (const juce::String& commandId, const juce::var& args);

private:
    void timerCallback() override;

    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
