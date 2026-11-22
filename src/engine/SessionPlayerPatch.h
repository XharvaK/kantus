#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

class AudioSession;

namespace te = tracktion;

/** What SessionPlayerPatch loaded onto a track, for the receipt of an insert. */
struct PlayerPatchResult
{
    juce::String kind;      // "sfz", "sf2", "builtIn", "kept", "none"
    juce::String name;      // preset or file display name
    juce::String path;      // file path for sfz and sf2
    int bank = -1;
    int program = -1;
    int builtInPreset = -1;
    juce::String drumMap;   // for drummers: the DrumMap id matching what was loaded ("gm", "avl", "808", "salamander")
    bool loading = false;   // an async load is still running

    juce::var toVar() const;
};

/**
    Picks the sound for a Session Player on a track: a Starter Instrument with an SFZ kit,
    piano or SF2 preset found under the content root, else one of its built-in presets.
    Every step falls through to the next when its file is missing, so the built-in
    presets always work, with or without content.
*/
class SessionPlayerPatch final
{
public:
    /** Finds or inserts a Starter Instrument on the track and loads a sound that fits the player
        and style. A track whose instrument is another plugin is kept as is (kind "kept"). */
    static PlayerPatchResult apply (AudioSession& session, te::AudioTrack& track,
                                    const juce::String& type, const juce::String& style, bool async);

    /** The Content folder: Documents\Kantus\Content when it exists, else %USERPROFILE%\Documents\Kantus\Content. */
    static juce::File contentRoot();

    static juce::String normaliseType (const juce::String& raw);
    static juce::String displayName (const juce::String& type);   // Drummer, Bass Player, Keyboard Player
    static juce::String shortName (const juce::String& type);     // Drummer, Bass, Keys (new track names)
    static juce::String defaultStyle (const juce::String& type);

    /** Checks a params object before anything changes: keys, style, drumMap, chordSource and engine.
        Returns an empty string when the params are fine. */
    static juce::String validateParams (const juce::String& type, const juce::var& params);

    struct InsertRequest
    {
        juce::String type = "drummer";
        te::AudioTrack* track = nullptr;   // nullptr creates a new MIDI track named after the player
        double startBeat = 0.0;
        int bars = 4;
        juce::var params;                  // recipe keys; empty means the style defaults
        juce::String name;                 // region name, defaults to the player's display name
        juce::String instrument = "auto";  // "auto" patches the track, "keep" leaves its instrument alone
        bool asyncPatch = true;
    };

    struct InsertResult
    {
        te::AudioTrack* track = nullptr;
        te::MidiClip* clip = nullptr;
        PlayerPatchResult patch;
        bool patched = false;
    };

    /** Places one region, creating and patching the track when asked. Opens no undo transaction:
        the caller opens one (and rolls it back on failure). Returns nullptr and sets error on failure. */
    static te::MidiClip* insertPlayer (AudioSession& session, const InsertRequest& request,
                                       InsertResult& out, juce::String& error);
};

/**
    Jam: a drummer, bass and keyboard player for one genre, placed in band order so the
    followers see the drummer. One undo step.
*/
class SessionPlayerJam final
{
public:
    static juce::StringArray genreNames();

    /** One entry per genre: name, drummer, bass and keys style ids and any swing it sets. */
    static juce::var describeGenres();

    /** Request keys: genre (required), players, startBeat, bars (default 8), trackIds, params
        (per player object), intensity, complexity, seed. Returns { genre, startBeat, bars,
        players: [ { type, trackId, clipId, patched, instrument } ] }, or a void var with error set. */
    static juce::var run (AudioSession& session, const juce::var& request, juce::String* error);
};

} // namespace kantus
