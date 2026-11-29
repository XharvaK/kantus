#pragma once

#include "engine/DrumMap.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <vector>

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
    static PlayerPatchResult apply (te::AudioTrack& track,
                                    const juce::String& type, const juce::String& style, bool async);
    static juce::String curatedPatchIdFor (const juce::String& type, const juce::String& style);

    /** The Content folder: Documents\Kantus\Content when it exists, else %USERPROFILE%\Documents\Kantus\Content. */
    static juce::File contentRoot();

    static juce::String normaliseType (const juce::String& raw);
    static juce::String displayName (const juce::String& type);   // Drummer, Bass Player, Keyboard Player
    static juce::String shortName (const juce::String& type);     // Drummer, Bass, Keys (new track names)
    static juce::String defaultStyle (const juce::String& type);

    /** One velocity layer of one key, from an SFZ region's lovel and hivel. */
    struct KitLayer
    {
        int key = 38;
        int lovel = 1;
        int hivel = 127;
    };

    /** A2-05 (R20 DR7, Owner Q13 a): the velocity layers of an SFZ kit, one entry per region
        that names a key. Runs on the message thread only, at patch load; never per block. */
    static std::vector<KitLayer> parseSfzLayers (const juce::File& sfzFile);

    /**
        A2-05: builds the per piece calibration for a kit map id from its SFZ, sending the
        corpus q10, q50 and q90 of each piece to the middle of the lowest, middle and top
        layer of that key. Called once at patch load, on the message thread. A kit without a
        usable SFZ keeps the DrumMap curve (VST3 kits, unreadable files, keys without layers).
    */
    static void calibrateKitFromSfz (const juce::String& drumMapId, const juce::File& sfzFile);

    /** The calibration registered for a kit map id: one curve per DrumPiece, empty when the
        kit has none. Message thread only. */
    static const std::array<VelocityCurveProfile, 20>& pieceCurvesFor (const juce::String& drumMapId);

    /** A narrow test hook for the calibration singleton: snapshots one kit's curves on
        construction and puts them back on destruction, so a test never leaks a calibrated
        map into the rest of the session. With clearFirst the map starts empty for the scope,
        so a test reads the bare map whatever earlier suites registered (W1-PC1). Message thread
        only. */
    class KitCalibrationGuard final
    {
    public:
        explicit KitCalibrationGuard (const juce::String& drumMapId, bool clearFirst = false);
        ~KitCalibrationGuard();

        KitCalibrationGuard (const KitCalibrationGuard&) = delete;
        KitCalibrationGuard& operator= (const KitCalibrationGuard&) = delete;

    private:
        juce::String id;
        std::array<VelocityCurveProfile, 20> saved;
        bool existed = false;
    };

    /**
        A3-05 (R20 section 10): the electronic kit patch a mapped Drummer style plays on,
        for example "edrum.classic_analog_808" for trap. Empty for an acoustic style.
        The style key ignores case, spaces and hyphens, so "boom bap" and "UK Garage" match.
    */
    static juce::String drummerKitPatchForStyle (const juce::String& style);

    /** A3-05: the DrumMap id of that kit patch's pad map, or empty for an acoustic style. */
    static juce::String drummerKitMapForStyle (const juce::String& style);

    /**
        A3-05: the pieces a mapped style writes that its kit's pad map cannot play after the
        documented DrumMap fallbacks. Empty when every piece resolves; the writer then drops
        nothing for the kit.
    */
    static juce::StringArray drummerKitMissingPieces (const juce::String& style);

    /** W0-6: the pieces a Drummer style writes that the given DrumMap cannot play, with every layer
        on, after the documented fallbacks. Empty when the map plays the whole style. A style change
        that keeps the kit uses this to decide whether the kept map still fits the new style. */
    static juce::StringArray drummerMissingPiecesOnMap (const juce::String& style, const juce::String& drumMapId);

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
        (per player object), intensity, complexity, seed, and aksak (true) or meter ("9/8").
        aksak requires the Edit to be 9/8 at startBeat and genre turkishpop. Returns
        { genre, startBeat, bars, players: [ { type, trackId, clipId, patched, instrument } ] },
        or a void var with error set. */
    static juce::var run (AudioSession& session, const juce::var& request, juce::String* error);

    /** Empty when the signature supports the aksak 9/8 2+2+2+3 feel, else the clear reason. */
    static juce::String aksakProblem (int numerator, int denominator);
};

} // namespace kantus
