#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

/** Komites Live L1: the message-thread side of Komites players. Creates players, holds their
    state on the track, answers the live.* commands, and turns captured passes into takes.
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
        temporary WAV of the current pass (the device rate, 32-bit float, stereo) in the
        project's recording folder (the file name from
        edit.engine.getEngineBehaviour().getFileForNewAudioRecording(track, ".wav"), the same
        rule as ordinary recordings), with each block's timeline position, lap and epoch.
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

    Commands (CommandService specs in src/engine/commands/KomitesLiveCommands.cpp, and the
    MCP tool "kantus.live", for tests and Auris)
    ---------------------------------------------
      live.create   {preset | role, style?, name?, sections? [{section, style?, tacet?}]}
                                                                  -> {trackId}
      live.set      {trackId, role?, style?, styleLevels?, follow?, styleAmount?, variation?,
                     roleStrength?, range?, seed?, tacet?, tighterStyle?, mirror?,
                     mirrorMode?, coarseStyle?, fineStyle?, styleLink?, cutoff?, memory?,
                     nudge? [3], wander?, listenFirstFrames?, listensTo? [trackIds],
                     lapStyles? [0..4 styles], live?}
      live.sectionStyle {trackId, section, style?, tacet?, clear?}
                                                                  -> {section, style, tacet}
      live.write    {trackId, section? | startBeat?, endBeat?, style?, cancel?}
                                                                  -> {place, startBeat, endBeat}
                    {changed: true, trackId?}                     -> {writing, silenced}
      live.playAs   {trackId | clipId, as, closeness?, keepOriginal?, cancel?}
                                                                  -> {name, as, regions, seconds}
      live.keepLast {trackId}                             -> {folderId, takeIndex}
      live.toMidi   {trackId, clipId?}                    -> {midiTrackId, noteCount, mode}
      live.freeze   {trackId, on}                         -> {ok, frozen}
      live.jam      {on}                                  -> {jam}
      live.jamKeep  {trackId?, seconds?}                  -> {ok, seconds}
      live.status   {}                                    -> engine status, jam and players

    Every write is one undo step. Players and Auris only ever add takes; nothing overwrites. */
namespace kantus {
class AudioSession;
class ProjectController;
struct HeardTempo;
}

namespace kantus::komites {

namespace te = tracktion;

class KomitesEngineService;

class KomitesController final : private juce::Timer {
public:
    static const juce::Identifier kPlayerProp; ///< "kantusKomitesPlayer" on the track state
    static const juce::Identifier kStateNode;  ///< "KOMITES_PLAYER" child of the track state

    /** Words appended to a player's style for Low and High energy. */
    static constexpr const char* kLowEnergySuffix = ", sparse, minimal, soft, quiet";
    static constexpr const char* kHighEnergySuffix = ", driving, full, energetic, busy";

    /** A style (or silence or energy) inside one arrangement section (a marker). */
    struct SectionStyle {
        int markerId = 0;
        juce::String styleText;
        juce::Array<int> styleTokens;
        bool tacet = false;
        int energy = -1; ///< -1 Auto, 0 Low, 1 Med, 2 High
    };

    /** A style for every k-th lap while cycling; lap k plays lapStyles[k % size]. */
    struct LapStyle {
        juce::String styleText;
        juce::Array<int> styleTokens;
    };

    /** What a player plays and how. Saved on the track; sent to the engine as one "set". */
    struct PlayerState {
        juce::String presetId;
        juce::String role = "bass";      ///< a ROLE_NAMES value, or empty for Auto (role null)
        juce::String styleText;
        juce::Array<int> styleTokens;    ///< 12 MusicCoCa tokens once embedded; empty before
        juce::String energyBaseText;     ///< the style text the energy tokens were embedded from
        juce::Array<int> lowTokens;      ///< the style embedded with energy Low's words
        juce::Array<int> highTokens;     ///< the style embedded with energy High's words
        juce::String styleClip;          ///< an audio clip's path (project-relative inside the folder); empty = words only
        float clipWeight = 0.5f;         ///< 0 = words only, 1 = clip only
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

        // HelloA2A-derived controls (docs/komites-live-protocol.md, "L1 control fields").
        float mirror = 0.0f;             ///< -1..1; 0 = the preset alone. Guided mode turns two rows on
        juce::String mirrorMode = "guided"; ///< "guided" or "classic"
        bool mirrorObeysRole = false;
        float coarseStyle = -0.7f;       ///< Tightness, -1..1 (with Tighter style on)
        float fineStyle = -0.7f;         ///< -1..1; equals coarseStyle while styleLink is on
        bool styleLink = false;
        int cutoff = 3;                  ///< 0..12, the RVQ level where coarse becomes fine
        float memory = 1.0f;             ///< 0.5..1.0 (dad_alpha)
        int nudge[3] { 0, 0, 0 };        ///< Nudge style broad, medium, fine; 0..1023 each
        float wanderSeconds = 0.0f;      ///< 0 = off; HelloA2A's auto-increment interval
        int listenFirstFrames = 0;       ///< frames of forced silence after a reset (2 bars at the tempo)
        int timingOffsetMs = 0;          ///< Details -> Timing, -60..60, added to the placement
        bool followChords = true;        ///< hear the Chord Guide pad in the player's input
        float interact = 0.6f;           ///< 0..1, how much a live input ducks this player
        juce::Array<SectionStyle> sections; ///< per arrangement section; empty = the player's own style
        juce::Array<LapStyle> lapStyles;    ///< 0..4; while cycling, lap k plays lapStyles[k % size]

        juce::ValueTree toValueTree() const;
        static PlayerState fromValueTree (const juce::ValueTree&);
        static PlayerState fromPreset (const KomitesPreset&);

        /** Another sound for the same player: its part, words and tokens. What it hears and how it
            plays stay, unless the sound was saved with its own amounts. */
        void useSound (const KomitesPreset&);
        /** Other words. The words of its own sound bring that sound back; any others are read. */
        void useWords (const juce::String& words);
        /** This player's sound as one to save. */
        KomitesPreset toSound (const juce::String& name) const;
        bool needsWordsRead() const { return styleText.isNotEmpty() && styleTokens.size() != 12; }
        bool needsEnergyWordsRead() const
        {
            return styleText.isNotEmpty()
                   && (energyBaseText != styleText || lowTokens.size() != 12 || highTokens.size() != 12);
        }
    };

    /** What a player should play at one point: a lap style, a section's style or its own.
        A section with tacet and no style is the player's style, silent. */
    struct EffectiveStyle {
        juce::Array<int> tokens;
        bool tacet = false;
        enum class From { player, section, lap };
        From from = From::player;
        int markerId = 0;
        int lapIndex = -1;
        int energy = 1; ///< 0 Low, 1 Med, 2 High
    };

    /** The energy a section name gives when the section has no explicit energy (case-insensitive). */
    static int autoEnergyForSectionName (const juce::String& name);
    /** The section's own energy when set, else the energy its name gives. */
    static int energyAt (const PlayerState& state, const MarkerController::MarkerInfo& section);

    static EffectiveStyle effectiveStyleAt (const PlayerState& state,
                                            const std::vector<MarkerController::MarkerInfo>& sections,
                                            double beat, bool cycling, std::uint32_t lap);

    /** The variation a section's energy gives: a little less when Low, a little more when High. */
    static float variationForEnergy (float variation, int energy);

    /** True for "Everything else": no track is named, so what else plays is heard too. */
    static bool hearsEverythingElse (const te::AudioTrack& player);
    /** The tracks a player hears, from its saved listensTo: empty = every track that is not a
        player and not an aux bus (a bus would double what its tracks already carry); "none" =
        nothing; else exactly the listed tracks. */
    static juce::Array<te::AudioTrack*> tracksHeardBy (const te::AudioTrack& player,
                                                       const juce::Array<te::AudioTrack*>& tracks);

    /** What a take remembers about how it was made (TakeInfo::metadataJson). */
    static juce::DynamicObject::Ptr takeMetadata (const PlayerState& state);

    KomitesController (AudioSession& session, KomitesEngineService& service);
    ~KomitesController() override;

    KomitesController (const KomitesController&) = delete;
    KomitesController& operator= (const KomitesController&) = delete;

    /** Rebinds to a new edit (AudioSession calls it on every edit swap). */
    void setEdit (te::Edit& edit, ProjectController& project);

    //==============================================================================================
    // Players

    /** Adds a player track (named after the preset unless `name` is set) with the plugin first
        and the state from the preset, one undo step "New Magenta Player", and syncs the taps.
        It never starts the engine itself: the service does, once a player is in the project and
        only in the real app (KomitesEngineService::allowAutoStart). Returns null on failure. */
    /** Whether the track still has the name its sound gave it. */
    static bool isNamedAfterItsSound (const te::AudioTrack& track, const PlayerState& state);

    te::AudioTrack* createPlayer (const juce::String& presetId, const juce::String& name = {},
                                   const std::function<void (PlayerState&)>& prepareState = {});

    static bool isPlayerTrack (const te::Track& track);
    /** Makes the other track the same player: its sound, words and sections. Part of the caller's undo step. */
    static void copyPlayer (const te::Track& from, te::Track& to, juce::UndoManager* undoManager);
    juce::Array<te::AudioTrack*> getPlayerTracks() const;

    std::optional<PlayerState> getState (const te::AudioTrack& track) const;

    /** How a setState call joins the undo history. A slider drag or a knob turn is one undo
        step: gestureStart on its first change, gestureContinue for the rest, gestureEnd (or
        endGesture()) when it is over. Anything else is a newStep. */
    enum class Undo { newStep, gestureStart, gestureContinue, gestureEnd };

    /** Writes the state ("Change Magenta Player"), re-embeds the style when its text changed,
        and sends the controls when the player holds a voice. */
    bool setState (te::AudioTrack& track, const PlayerState& state, Undo undo = Undo::newStep,
                    const juce::String& transactionName = "Change Magenta Player");

    /** Closes a gesture's undo step (for gestures that end without a last change). */
    void endGesture();

    /** The pass being recorded on a player (R on, the transport recording, the player live),
        for the arrange view: from its start (the current lap's, when cycling) to the newest
        captured sample, and the number the take will get in its folder. */
    struct CapturingPass {
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        int takeNumber = 1;
    };
    std::optional<CapturingPass> getCapturingPass (const te::AudioTrack& track) const;

    /** The "set" message for a voice: {"op":"set","voice":n,"at":-1, role (null when empty =
        Auto), style {tokens} or {text}, styleLevels, cfgStyle, cfgAudio, cfgRole, temperature,
        topK, seed (only when non-zero), tacet, tighterStyle, mirror, mirrorMode,
        mirrorObeysRole, coarseStyle, fineStyle, styleLink, cutoff, memory, styleNudge [3],
        wander (seconds, only when > 0), listenFirstFrames}. timingOffsetMs is Kantus-side
        only (the core adds it to the placement) and is never sent. */
    static juce::var buildSetMessage (const PlayerState& state, int voice);

    //==============================================================================================
    // Takes

    /** The Audio to MIDI mode a player's role transcribes with: bass is monophonic bass, a role
        with drums or percussion is drums (the kit map), and keys, guitar, strings, pads, brass,
        other and mixed pitched roles are polyphonic. Melody, lead, vocal-like roles and Auto
        (empty) are monophonic melody. */
    static AudioToMidiMode modeForRole (const juce::String& role);

    /** Turns a player's take into a MIDI track right below it, named "{player name} MIDI".
        `clip` is the take's playable clip; null picks the take the comp plays at the playhead,
        else the player's newest take. Runs the audio.toMidi perception and apply path with the
        mode modeForRole gives the player's role, keeps the played timing (no quantising), turns
        pitch bends on for monophonic modes, and leaves the tempo and chords untouched. One undo
        step "Take into Notes". Errors: "not_a_player", "no_takes". */
    bool takeToMidi (te::AudioTrack& player, te::WaveAudioClip* clip, juce::String& error,
                     juce::String* midiTrackIdOut = nullptr);

    /** Takes a player off live before it is frozen: no voice, monitoring and arm off. A frozen
        player stays off live (the service refuses it a voice). live.freeze calls this, and so
        does the main window before its background freeze. */
    void takeOffLiveForFreeze (te::AudioTrack& player);

    /** Makes a take of the last 2 minutes of the newest pass. When the pass cycled, the take is
        its newest complete lap (90 % of the cycle), else its newest lap with at least a second
        of playing, over the cycle range. Returns false (with `error`) when nothing was played.
        One undo step "Keep Last Pass". */
    bool keepLast (te::AudioTrack& track, juce::String& error, juce::String* folderIdOut = nullptr,
                   int* takeIndexOut = nullptr);

    /** True when keepLast has a pass to turn into a take (still playing or kept from the last
        pass). */
    bool hasPassToKeep (const te::AudioTrack& track) const;

    /** How long the pass keepLast would keep played, in seconds; 0 without one, and for a pass
        that stayed silent. The main window offers Keep by it when the transport stops. */
    double getPassSeconds (const te::AudioTrack& track) const;
    /** When that pass last played (juce::Time::getMillisecondCounterHiRes() seconds), 0 without one. */
    double getPassEndedAt (const te::AudioTrack& track) const;

    /** Keeps the last `seconds` of one player's jam: what the player heard and what it answered,
        as two WAVs in the project's audio folder. Both regions start at the playhead and have
        the same length; where they go is described at the band's keepJam below.
        Errors: "nothing_played" when no jam was captured, "too_short" when less than `seconds`
        is held (nothing is added then). */
    bool keepJam (te::AudioTrack& player, double seconds, juce::String& error);

    /** The jam history at a glance, for the Jam tab: the peak (largest absolute sample of either
        channel) of each side in `bins` equal slices of the last 120 s, oldest first, both sides
        ending at the same stream position (where keepJam cuts them). Slices with no history are
        0. `seconds` is how much history there is (the shorter side). Message thread only; reads
        per-10-ms peaks kept as the audio arrives, so it is cheap at 15 Hz. */
    struct JamOverview
    {
        std::vector<float> input, output;
        double seconds = 0.0;
    };

    JamOverview getJamOverview (const te::AudioTrack& player, int bins) const;

    /** The tracks you play on in a jam: the ones the players hear live. */
    juce::Array<te::AudioTrack*> getJamInputTracks() const;

    /** The players that jam now: live, or waiting for the engine. In track order. */
    juce::Array<te::AudioTrack*> getJamPlayers() const;

    /** The same overview for a band. All lanes end at the same moment; a player that joined late
        has an empty start. `players` holds one lane per player asked for, in the same order. */
    struct JamBand
    {
        std::vector<float> input;
        std::vector<std::vector<float>> players;
        double seconds = 0.0; ///< how far back the longest-playing player goes
    };

    JamBand getJamBand (const juce::Array<te::AudioTrack*>& players, int bins) const;

    /** What a kept jam left on disk, and where it belongs. */
    struct JamFiles
    {
        double seconds = 0.0;
        double startBeat = 0.0;                                      ///< the playhead when it was kept
        juce::File input;                                            ///< empty when you were silent
        std::vector<std::pair<te::EditItemID, juce::File>> outputs;  ///< the players who were heard
        te::EditItemID ownTrack;                                     ///< where your part goes; invalid: a new track
        te::EditItemID firstPlayer;
    };

    /** Keeps the last `seconds` of a jam with several players, in one undo step "Keep Jam". What
        you played goes on your own track when nothing stands there yet and nothing coloured it
        on its way to the players; otherwise on a track "Jam input" above the first player. Each
        player gets a take. Whoever stayed silent gets nothing. Errors as keepJam's. */
    struct KeptJam
    {
        te::WaveAudioClip* input = nullptr; ///< what you played, null when you were silent
        int takes = 0;
        std::shared_ptr<JamFiles> files;
    };

    bool keepJam (const juce::Array<te::AudioTrack*>& players, double seconds, juce::String& error,
                  KeptJam* kept = nullptr);

    /** Listens for the beat of a jam just kept, away from the message thread. Then the song gets its
        tempo (and, when there was nothing else in it, its beats in a bar) and the jam's first bar
        goes on a bar line, still in the one step "Keep Jam". `done` gets the tempo and the beats in a
        bar, or 0 when the beat isn't steady or the song was changed since. Keeping another jam
        drops the earlier wait without calling it. */
    void giveSongTempoOf (const KeptJam& kept, std::function<void (double bpm, int beatsPerBar)> done);
    bool isListeningForJamTempo() const;

    /** Replaces the player's jam history with these buffers (mono is used for both sides),
        starting at stream 0. For tests and the komites-jam screenshot. */
    void injectJamHistoryForTesting (const te::AudioTrack& player, const juce::AudioBuffer<float>& input,
                                     const juce::AudioBuffer<float>& output, double sampleRate);

    /** Drains the capture rings now, and finalises takes if the transport has stopped. The timer
        runs it; public for tests. */
    void pumpCapture();

    /** Test seam: overrides what the controller reads from the transport. Passing `false, false`
        acts as a transport that has stopped, which closes the current pass. */
    void setTransportForTesting (bool playing, bool recording);
    void forgetTestOverridesForTesting();

    /** Test seam: the base length of a pass segment in seconds (600 s in the app: a pass that
        is not recorded rolls into files of that length, keeping the previous and the current
        one). While the transport loops the length is at least twice the cycle. 0 restores the
        rule. */
    void setPassSegmentSecondsForTesting (double seconds);

    /** Test seam: the temporary pass files the controller still holds (existing or not). */
    juce::StringArray getTemporaryFilePathsForTesting() const;

    //==============================================================================================
    // Commands

    /** Runs one live.* command (the CommandService handlers call it). The result is an object
        with "ok" and the command's readback fields, or "ok": false with "error" (a short code)
        and "message". */
    juce::var applyCommand (const juce::String& commandId, const juce::var& args);

private:
    static bool changeSectionStyle (PlayerState& state, int markerId, bool clear,
                                    const std::optional<juce::String>& style,
                                    std::optional<bool> tacet,
                                    std::optional<int> energy = std::nullopt);

    void timerCallback() override;

    /** Puts a kept jam into the song in one step, at the song's tempo or at its own. */
    bool placeJam (JamFiles& files, const HeardTempo* tempo, KeptJam& result);
    /** Nothing was changed since it was kept. */
    bool isJamUntouched (const JamFiles& files) const;
    void finishJamTempo (std::shared_ptr<JamFiles> files, std::shared_ptr<std::atomic<bool>> listening,
                         std::shared_ptr<HeardTempo> tempo, std::function<void (double, int)> done);

    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
