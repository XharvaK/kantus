#pragma once

#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstdint>
#include <optional>

/** Komites Live L2: every word, glyph, percentage and mapping a Komites view shows, as pure
    functions. The views (KomitesPlayerEditorView, the arrange header, the Control Bar pill, the
    New Tracks tile, the Settings page) only paint what these return, so the live-ui suite checks
    the UI's logic without a window.

    Tones map to Norma tokens in the views, never to literal colours:
      neutral   -> text_secondary          live    -> status_done
      recording -> record              waiting -> status_working
      warning   -> status_blocked          failed  -> status_failed
    Komites players draw in the player amber (track_player); a capturing pass draws with a
    record edge.

    Glyphs are the mockup's: ● live, ◐ waiting/starting, ▲ late, ✕ stopped, ○ off, ✓ comped,
    ▶ plays takes, ◇ listening to nothing, ★ in the comp. */

namespace kantus::komites::ui {

enum class Tone { neutral, live, recording, waiting, warning, failed };

struct Badge {
    juce::String glyph;
    juce::String text;
    Tone tone = Tone::neutral;
    juce::String tooltip;

    juce::String full() const { return glyph.isEmpty() ? text : glyph + " " + text; }
};

//==================================================================================================
// Control Bar pill ("Komites · 29 ms"), beside the agent pill.

enum class PillAction {
    none,
    start,        ///< off: click starts the engine
    retry,        ///< stopped after failures: click retries
    openSettings, ///< not set up: click opens Settings on the Komites Live page
    showStatus,   ///< starting, ready, late: click shows the status popover
};

struct Pill {
    Badge badge;                        ///< the Control Bar's short form
    PillAction action = PillAction::none;
    juce::String words;                 ///< the same status in full words, for Settings
};

/** The pill for a service status. `recentLateFrames` is the late-frame count of the last
    10 seconds (the view keeps the window); above 0 it replaces "ready".
      notSetUp                 ○ "Komites · not set up"     neutral  openSettings
      stopped, no message      ○ "Komites · off"            neutral  start
      stopped, with message    ✕ "Komites · stopped"        failed   retry
      starting                 ◐ "Komites · starting 40%"   waiting  showStatus
      restarting               ◐ "Komites · retry in 10 s"  waiting  showStatus
      ready                    ● "Komites · 29 ms"          live     showStatus
      ready, late in window    ▲ "Komites · 3 late frames"  warning  showStatus
    "ms" is the engine's p95 frame time rounded to a whole ms (frameMs when p95 is 0).
    "1 late frame" is singular. Every text fits the pill's Control Bar slot (live-ui main
    checks it with the real font).
    `words` is the full form the Settings page shows: "Komites Live · ready · 29 ms",
    "Komites Live · stopped · GPU memory", "Komites Live · starting · 40%", "Komites Live ·
    restarting in 10 s". The tooltip is the service's message when there is one, else `words`. */
Pill pillFor (const KomitesEngineService::Status& status, std::uint64_t recentLateFrames);

/** A short reason for the stopped status: "GPU memory" when the message mentions out of memory
    (any case), "after 3 tries" when it says the engine stopped three times, else "engine error". */
juce::String shortReason (const juce::String& message);


//==================================================================================================
// Track state word (arrange header and the dock header)

struct TrackFacts {
    KomitesEngineService::PlayerLiveState live = KomitesEngineService::PlayerLiveState::off;
    bool capturing = false;          ///< armed and the transport is recording
    int capturingTake = 0;           ///< the take number being captured (1-based), 0 = none
    int takeCount = 0;               ///< takes in the track's folders
    bool comped = false;             ///< a folder with more than one take has a comp
    bool fallingBehind = false;      ///< late frames rose in the last 2 s while live
    bool listensToNothing = false;   ///< the player's selection is empty of sources
    bool frozen = false;             ///< frozen: it plays its render and is never live
    bool takeHeard = false;          ///< live, but the playhead is in a recorded part, which is heard
};

/** The state word, first match wins:
      frozen                        ■ "Frozen"               neutral   "Unfreeze to play live"
      waiting                       ◐ "Waiting"              waiting   "Plays its takes until the engine is free"
      live, fallingBehind           ▲ "Falling behind"       warning   "Another app may be using the GPU"
      live, capturing               ● "Live · take 4"        live      "R on: every pass is a take"
      live, takeHeard               ▶ "Plays its take"       neutral   "Live again after the take. Press R and Record to play over it"
      live, listensToNothing        ◇ "Listening to nothing" neutral   "Plays from the style alone"
      live                          ● "Live"                 live      "I on: you hear it play now"
      off, comped                   ✓ "Comped · 3 takes"     neutral
      off, takeCount > 0            ▶ "Plays takes"          neutral   "I off: plays what you kept"
      off                           ○ "No takes yet"         neutral   "Turn on I to hear it play"
    "take N" uses capturingTake, or takeCount + 1 when that is 0. "1 take" is singular. */
Badge trackStateFor (const TrackFacts& facts);

//==================================================================================================
// Roles

/** Glyphs for a role: "bass" -> {"B"}, "drums" -> {"D"}, "other" -> {"O"}, a mix -> one glyph
    per part in bass, drums, other order ("bass+other" -> {"B","O"}), "" (Auto) -> {"A"}. */
juce::StringArray roleGlyphs (const juce::String& role);

enum class RoleToggle { bass, drums, other, autoRole };

/** The role after pressing one segment of Bass | Drums | Other | Auto. Auto clears to "".
    A part toggles in or out of the set; an empty set becomes "" (Auto). From Auto, a part
    selects just that part. The result is canonical (bass, drums, other order joined by "+"),
    so it is always a ROLE_NAMES value or "". */
juce::String toggleRole (const juce::String& role, RoleToggle which);

bool roleHas (const juce::String& role, RoleToggle which); ///< Auto: true only for autoRole

/** "Komites · Slap Bass" from the preset's label, or "Komites · <style text>" when the text no
    longer equals the preset's prompt; "Komites player" with neither. */
juce::String styleLine (const KomitesController::PlayerState& state);

//==================================================================================================
// Feel and Details controls

enum class Control {
    follow,       ///< cfgAudio 0..3, default 0.6
    style,        ///< cfgStyle 0..4, default 1.4
    variation,    ///< temperature 0.6..1.4, default 1.0
    mirror,       ///< -1..1, default 0
    roleStrength, ///< cfgRole 0..6, default 3.6
    range,        ///< topK 5..100, default 30
    tightness,    ///< coarseStyle -1..1, default -0.7
    memory,       ///< 0.5..1.0, default 1.0
    styleDetail,  ///< styleLevels 1..12, default 6
    interact,     ///< 0..1, default 0.6: how much a live input ducks this player
};

struct ControlSpec {
    Control control;
    juce::String id;          ///< "follow", "style", ... (stable; tests and knob maps use it)
    juce::String label;       ///< "Follow"
    juce::String description; ///< the one plain line under the slider
    float minValue, maxValue, defaultValue;
};

/** Labels and lines:
      Follow        "How closely it plays off what it hears"
      Style         "How firmly it keeps to the style"
      Variation     "How far each pass strays"
      Mirror        "Leans toward the style it hears, or away from it"
      Role strength "How strictly it keeps to its part"
      Range         "How many choices it weighs for each note"
      Tightness     "How hard Tighter style pulls toward the preset"
      Memory        "How much it leans on its own recent playing"
      Style detail  "Loose to exact: how much of the style it uses"
      Interact      "How much the player makes room for you. It turns down a little while your live
                     input plays." */
const ControlSpec& specFor (Control control);
const std::array<ControlSpec, 10>& allControls();

/** Slider position 0..100 for a value. Follow, Style, Role strength and Range are two straight
    segments with the default at 50 (min..default -> 0..50, default..max -> 50..100), so the
    middle of each slider is the preset's own setting. Variation, Tightness, Memory and Style
    detail are one straight segment over their range. Mirror maps -1..1 to 0..100 (50 = off).
    Values outside the range clamp. */
float toPercent (Control control, float value);
float fromPercent (Control control, float percent); ///< the inverse; Range and Style detail round

/** The number beside the slider: "62%" for the percent controls; Mirror reads "Off",
    "Away 40%" (below 0) or "Toward 40%" (above 0); Style detail reads "6 of 12";
    Range reads the topK ("30"). */
juce::String formatValue (Control control, float value);

float getValue (const KomitesController::PlayerState& state, Control control);
void setValue (KomitesController::PlayerState& state, Control control, float value); ///< clamps;
///< tightness sets coarseStyle, and fineStyle too while styleLink is on

/** Energy choices: -1 Auto, 0 Low, 1 Med, 2 High. The menu wording is
    "Auto (from the section name)", "Low", "Med", "High". */
juce::String energyChoiceLabel (int energy);

/** The energy button on a section row or the Sections tab: "Energy: Low" when set, or
    "Energy: Auto (Low)" / "Energy: Auto (Med)" / "Energy: Auto (High)" when Auto (the part in
    brackets is the energy the section name gives). */
juce::String energyButtonText (int energy, const juce::String& sectionName);

/** Wander: Off, Slow, Fast -> 0, 4, 1 seconds between fine nudges (HelloA2A uses 1 s). */
enum class Wander { off, slow, fast };
float wanderSeconds (Wander wander);
Wander wanderFor (float seconds); ///< 0 -> off, >= 2.5 -> slow, else fast

/** Listen first: Off, 1 bar, 2 bars, 4 bars -> frames of forced silence at 25 frames/s for
    bars * beatsPerBar beats at bpm, rounded to the nearest frame. */
int listenFirstFrames (int bars, double bpm, int beatsPerBar);
int listenFirstBars (int frames, double bpm, int beatsPerBar); ///< nearest of 0, 1, 2, 4

/** Nudge style's dice: three new values in 0..1023 from the generator. */
std::array<int, 3> rollNudge (juce::Random& random);

/** The 12-cell style strip: each MusicCoCa level with its token (-1 when not embedded yet) and
    whether it is in use (level index < styleLevels). */
struct StripCell { int token = -1; bool active = false; };
std::array<StripCell, 12> styleStrip (const juce::Array<int>& tokens, int styleLevels);

/** "160 ms ahead of the beat · 0 late frames": 240 ms of lead minus the engine's p95 frame
    time, one audio block and the live round trip (0 when no live source is heard), rounded down
    to 10 ms and never below 0. "1 late frame" is singular. */
juce::String headroomLine (float p95FrameMs, double blockMs, double liveRoundTripMs,
                           std::uint64_t lateFrames);

/** Style suggestion chips for the role's first part ("" = Auto uses bass's):
      bass   Motown, Synth bass, Upright jazz, 808, Reggae
      drums  Funk kit, Boom bap, Brushes, Afrobeat, Breakbeat
      other  Rhodes, Clav, Funk guitar, Synth pad, Oud (none of the roster sounds Doc found weak)
    Each chip's prompt is a full MusicCoCa style ("motown bass guitar, round, melodic"). */
struct StyleChip { juce::String label; juce::String prompt; };
juce::Array<StyleChip> styleChips (const juce::String& role);

//==================================================================================================
// Listens to

inline const juce::String kListenNothing { "none" }; ///< listensTo == { kListenNothing }

struct ListenSource {
    juce::String trackId;
    juce::String name;
    bool isPlayer = false; ///< another Komites player (unticked under "Everything else")
    bool isLive = false;   ///< monitoring a live input
};

struct ListenRow {
    juce::String trackId;
    juce::String name;
    juce::String note;     ///< "live mic", "player", or "" for a recorded or instrument track
    bool on = false;
};

/** One row per source in track order (the player itself never appears). Under "Everything
    else" (listensTo empty) every non-player source is on; with a list, exactly those ids; with
    { kListenNothing }, none. */
juce::Array<ListenRow> listenRows (const juce::Array<ListenSource>& sources,
                                   const juce::StringArray& listensTo);

/** listensTo after ticking or unticking one row. Collapses back to {} when the result equals
    every non-player source, and to { kListenNothing } when nothing is left. */
juce::StringArray toggleListen (const juce::Array<ListenSource>& sources,
                                const juce::StringArray& listensTo, const juce::String& trackId);

enum class ListenPreset { everythingElse, recordedOnly, liveOnly, nothing };
juce::StringArray listensToFor (ListenPreset preset, const juce::Array<ListenSource>& sources);
juce::String listenPresetLabel (const juce::Array<ListenSource>& sources,
                                const juce::StringArray& listensTo); ///< "Everything else",
///< "Recorded tracks", "Live inputs", "Nothing" or "Custom"

/** "Live mic round trip 11 ms, compensated. Level into the model is set for you." when a live
    source is on and evenOutLevel is on, else "Level into the model is set for you." with
    evenOutLevel on, or "Players hear your level as it is." with it off. */
juce::String listenFootnote (bool liveSourceOn, double roundTripMs, bool evenOutLevel);

//==================================================================================================
// Takes

struct TakeFacts {
    int number = 0;          ///< 1-based in its folder
    bool capturing = false;
    bool inComp = false;
    juce::String sectionName; ///< the arrangement section the take sits in, if any
};

struct TakeRow {
    juce::String glyph;  ///< ● capturing, ★ in the comp, ○ otherwise
    juce::String title;  ///< "Take 4"
    juce::String note;   ///< "capturing", "in the comp", "kept, verse" (section lower-case), ""
    Tone tone = Tone::neutral; ///< recording for capturing
};

juce::Array<TakeRow> takeRows (const juce::Array<TakeFacts>& takes); ///< newest first

/** "Takes · chorus cycle, bars 17–25" in a cycle over a named section, "Takes · cycle, bars
    17–25" in an unnamed cycle, else "Takes". Bars are 1-based, the end bar inclusive. */
juce::String takesTitle (bool cycling, const juce::String& sectionName, int firstBar, int lastBar);

//==================================================================================================
// Presets (New Tracks picker)

struct PresetGroup {
    juce::String family;                  ///< "Bass", "Drums", ...
    juce::Array<const KomitesPreset*> presets;
};

/** Families in the order Bass, Drums, Percussion, Keys, Guitar, Horns, Synth, Mallets,
    World, each with its presets in KomitesPresets order; a family with none is left out. Every
    preset appears exactly once. */
juce::Array<PresetGroup> presetGroups();

/** The audition line under the picker: "<label> · <prompt>". */
juce::String auditionLine (const KomitesPreset& preset);

/** The preview file for a preset: <previewDir>/<id>.wav, or none when it does not exist. */
std::optional<juce::File> previewFile (const juce::File& previewDir, const KomitesPreset& preset);

//==================================================================================================
// Launchkey knobs and keys

/** The Launchkey Mini's eight knobs (CC 21..28 on any channel) on the selected player:
    Follow, Style, Variation, Role strength, Mirror, Blend, Volume, Send. */
enum class Knob { follow, style, variation, roleStrength, mirror, blend, volume, send };

std::optional<Knob> knobForController (int controllerNumber); ///< 21..28, else none

/** Applies a knob's CC value (0..127) to the player state. Follow, Style, Variation, Role
    strength and Mirror go through fromPercent (value / 127 * 100); returns true. Blend, Volume
    and Send are not player-state fields: returns false and the caller applies them (Blend waits
    for L4's clip styles; Volume is the track fader; Send is the first send's level). */
bool applyKnob (KomitesController::PlayerState& state, Knob knob, int controllerValue);

/** Shift+R (no Ctrl, Alt or Cmd): Keep last pass on the selected player. */
bool isKeepLastPassKey (const juce::KeyPress& key);

//==================================================================================================
// Settings page

struct SettingsField {
    juce::String id;      ///< "pythonExe", "serverScript", "portDir", "modelDir", "musicCocaDir", "cacheDir"
    juce::String label;   ///< "Python program", "Engine script", "Magenta RealTime folder",
                          ///< "Model folder", "MusicCoCa folder", "Cache folder"
    juce::String value;   ///< the path, or "" when unset
    bool ok = false;      ///< the file or folder exists
    bool isFolder = true; ///< pythonExe and serverScript pick files
};

std::array<SettingsField, 6> settingsFields (const KomitesEngineService::Settings& settings);

/** The Check button's result line: "Started in 31.2 s · 28 ms a frame · 2.9 GB" on success,
    or "Could not start: <message>". */
juce::String checkResultLine (bool ok, double startSeconds, float frameMs, std::uint64_t vramBytes,
                              const juce::String& message);

} // namespace kantus::komites::ui
