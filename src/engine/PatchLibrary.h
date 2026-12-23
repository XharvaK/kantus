#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <map>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    One aux send in a channel strip patch.

    busRole is "room", "plate" or "delay". The host maps them to Bus 1, Bus 2 and Bus 3,
    which are Tracktion aux bus numbers 0, 1 and 2. A send whose bus has no Aux Bus track
    is skipped, because the library never creates tracks.

    levelDb is the send gain in dB, already gain staged for the patch.
*/
struct PatchSend {
    juce::String busRole;
    double levelDb = 0.0;
};

/**
    One plugin in a patch chain.

    xmlType is a Tracktion plugin type name. "channelEq" is accepted as an alias for the
    stock four band EQ, whose real type name is "4bandEq".

    preset names an entry that BuiltInPluginPresets holds for that xmlType, or is empty.
    A preset name that the table does not know is skipped, so a patch still loads when an
    optional engine is missing.

    params are values in the parameter's own units, keyed by paramID, and applied after the
    preset so they act as overrides. A key that ends in "Db" and has no exact paramID match
    is applied to the parameter named without the suffix, converted from dB to linear gain
    (for example "thresholdDb" to "threshold"). Parameters that the plugin does not expose
    are skipped.
*/
struct PatchFx {
    juce::String xmlType;
    juce::String preset;
    /** Sibling file that holds a hosted plugin's full state, relative to the .kpatch. */
    juce::String stateFile;
    std::vector<std::pair<juce::String, double>> params;
};

/**
    The capabilities block of an SFZ patch, written by scripts/patch_capabilities.py (K1.5).

    range and sweetSpot are the MIDI keys a track writes, that is the sounding key less every
    offset the loader adds, so a written note lands on a key the bank plays. articulations holds
    one entry per keyswitch. percussionMap is set for drum kits only: key to pad name, where
    "unmapped" means no padMap entry matches that key. attackOffsetMs is empty when no sample
    could be decoded.
*/
struct PatchCapabilities {
    struct Span {
        int low = 0;
        int high = 127;
    };

    struct Articulation {
        juce::String name;
        int keyswitch = 0;
    };

    juce::String derivedFrom;
    Span range;
    Span sweetSpot;
    std::vector<Articulation> articulations;
    bool hasPercussionMap = false;
    std::map<int, juce::String> percussionMap;
    std::optional<double> attackOffsetMs;
};

/**
    One parsed .kpatch file.

    trackType is "instrument", "audio", "bus", "master" or "drummer".
    instrument is described by preferredKind/preferredRelPath (the optional engine) and
    fallbackKind/fallbackSynthPreset (the always available starter preset). Bus, master and
    audio patches leave those four strings empty.
*/
struct PatchInfo {
    juce::String id, name, category, subcategory, trackType;
    juce::StringArray tags;
    juce::File sourceFile;
    juce::String preferredKind, preferredRelPath;
    juce::String preferredNoneReason;
    /** Semitones added to every note of the preferred SFZ (N6d, instrument.preferred.noteOffset). Zero
        when the patch sets none. A saved user patch keeps it on its instrument as noteOffset. */
    int preferredNoteOffset = 0;
    /** The patch level of the preferred SFZ or SF2 in dB (kpatch `instrument.preferred.gainDb`). The factory
        SFZ patches carry -2.85: removing the old x0.72 output stage made SFZ 2.85 dB louder, and the
        re-baseline (report 71) keeps their loudness here, in the patch, where it can be tuned. */
    float preferredGainDb = 0.0f;
    juce::String fallbackKind, fallbackSynthPreset;
    /** Optional drum/pad kit map metadata parsed from electronic/brush drum kits. */
    juce::String drumMap;
    std::map<juce::String, int> padMap;
    /** The capabilities block of an SFZ patch. Empty when the patch has none, or the block is malformed. */
    std::optional<PatchCapabilities> capabilities;
    /** A saved instrument device (built-in or hosted). Empty xmlType means the patch has
        no instrument section, as every factory audio/bus patch does. */
    PatchFx instrumentFx;
    std::vector<PatchFx> midiFx, audioFx;
    std::vector<PatchSend> sends;
    /** The saved SMARTCONTROLS document, or void when the track had none. */
    juce::var smartControls;
};

/** A category's short name on a button or in a list: "Organs and Clavinets" is "Organs". */
juce::String soundGroupName(const juce::String& category);

/** Options for saving a track as a user patch. */
struct SavePatchOptions {
    juce::String name;
    /** Subcategory folder under Patches/User. The library category is always "User". */
    juce::String category;
    juce::StringArray tags;
    /** False saves the FX chain only (Save Channel Strip). */
    bool includeInstrument = true;
};

/** The file and id written by a save. */
struct SavedPatch {
    juce::File file;
    juce::String patchId;
    juce::String name;
};

/**
    One row of the content alias table: the canonical layout path a .kpatch asks for,
    the old fetcher layout paths that existing installs still have, and whether the
    current fetcher writes the canonical path.

    The table lives in resources/content-aliases.json. Every .kpatch preferred SFZ
    relPath must have a row, so a new library cannot be added without saying where it
    comes from.
*/
struct ContentAlias {
    juce::String canonical;
    juce::StringArray legacy;
    bool fetched = false;
    juce::String note;
};

/**
    One row of the content health scan: whether the engine a .kpatch prefers is present, or
    the built-in fallback is in use and why.
*/
struct ContentHealthRow {
    juce::String patchId;
    juce::String patchName;
    juce::String category;
    juce::String engine;       // "sfz" or "none"
    juce::String status;       // "ready" or "fallback"
    juce::String relativePath;
    juce::String detail;       // the resolution note, or the none reason
};

/** The content health scan. Rows follow the patch library order. */
struct ContentHealthReport {
    std::vector<ContentHealthRow> rows;
    int readyCount = 0;
    int fallbackCount = 0;
    juce::int64 rootStamp = 0;  // content root, alias table and patch root mtimes
    juce::int64 generatedAtMs = 0;
};

/**
    Channel strip patch library.

    Patch files live in resources/patches/<category folder>/<slug>.kpatch and hold a small
    UTF-8 JSON document:

    {
      "id": "ep.classic_suitcase_rhodes",
      "name": "Classic Suitcase Rhodes",
      "category": "Electric Pianos",
      "subcategory": "Vintage Tines",
      "trackType": "instrument",
      "tags": ["rhodes", "ep", "warm"],
      "midiFx": [],
      "instrument": {
        "preferred": { "kind": "sfz", "relPath": "SFZ/ElectricPianos/jRhodes3d/jRhodes3d-st.sfz" },
        "fallback": { "kind": "builtInPatch", "synthPreset": "warm_tines_ep" }
      },
      "audioFx": [
        { "xmlType": "kantusModulation", "preset": "Suitcase Rhodes Pan Tremolo", "params": { "mix": 35.0 } }
      ],
      "sends": [ { "busRole": "room", "levelDb": -14.0 } ]
    }

    Fallback presets are the fourteen StarterInstrumentPlugin presets:
      warm_tines_ep  -> "Warm Electric Piano"   (index 0)
      acoustic_keys  -> "Acoustic Keys"         (index 1)
      analog_pad     -> "Analog Synth Pad"      (index 2)
      studio_drums   -> "Studio Drum Kit"       (index 3)
      studio_bass    -> "Studio Electric Bass"  (index 4)
      wurli_reed_ep, drawbar_organ, funky_clav, poly_saw_pad, juno_brass,
      sub_synth_bass, plucked_nylon, ensemble_strings and brass_section follow.

    The instrument's preferred engine is optional. An SFZ relPath is resolved under
    Documents/Kantus/Content and loaded when it exists; a VST3 display name is kept as a
    browsing hint only, because creating external plugins belongs to PluginHostManager.
    Either way the starter fallback is in place first, so a patch always sounds.

    One instance belongs to one thread, and the shared() one to the message thread. allPatches()
    returns a reference to the cache, so do not hold it across a reload().
*/
class PatchLibrary final {
public:
    /** resources/patches: KANTUS_RESOURCES env var, then next to the executable,
        then walking up from the executable's folder. */
    static juce::File locatePatchesRoot();
    static juce::File resourcesRoot();

    /** Loads every *.kpatch under the root (recursive). Cached; call reload() to rescan. */
    const std::vector<PatchInfo>& allPatches();
    void reload();

    /** Rescans only when a factory or user patches folder changed since the last load.
        Cheap enough to call before a list, a load or an editor build. */
    void refresh();

    /** The message thread's library (`E3-08`). Another thread reads patches from an instance of its own,
        because a reload here takes away the list somebody else is reading: see forThisThread(). */
    static PatchLibrary& shared();

    /** The shared library on the message thread, else the given one. */
    static PatchLibrary& forThisThread (PatchLibrary& own);

    std::vector<const PatchInfo*> listPatches (const juce::String& category,
                                               const juce::String& query,
                                               const juce::String& trackType) const;
    const PatchInfo* findPatch (const juce::String& id) const;

    /** Categories in display order with their patch counts. */
    std::vector<std::pair<juce::String, int>> categories() const;

    /** Applies instrument + MIDI FX + audio FX + sends to a track inside ONE undo
        transaction. Never touches clips. Returns false and fills error on failure.
        Clears the track's own plugin chain first (keeps VolumeAndPan, LevelMeter, Trim,
        an aux bus return, and an existing instrument when the patch has none). */
    bool loadPatchInto (te::Edit& edit, te::AudioTrack& track, const PatchInfo& patch,
                        juce::String* error, bool asyncInstrument = true,
                        bool beginTransaction = true);

    //==============================================================================
    // Saving a track as a user patch

    /** Documents/Kantus/Patches/User, or the test override. */
    static juce::File userPatchesRoot();

    /** Test hook. An empty or non-existent folder clears the override. */
    static void setUserPatchesRootForTests (const juce::File& root);

    /** Serializes the track's instrument, MIDI FX, audio FX, plugin state and sends into
        Patches/User/<category>/<slug>.kpatch. A hosted plugin's state is written as a
        sibling .plugin<N>.xml file. Never touches clips or the undo history. */
    SavedPatch savePatchFromTrack (te::Edit& edit, te::AudioTrack& track,
                                   const SavePatchOptions& options, juce::String* error);

    static bool parsePatch (const juce::String& jsonText, const juce::File& source, PatchInfo& out,
                            juce::String* error);

    //==============================================================================
    // Content layout and legacy aliases

    /** Recursive content root: Documents/Kantus/Content, or the test override. */
    static juce::File contentRoot();

    /** Test hook. An empty or non-existent folder clears the override. */
    static void setContentRootForTests (const juce::File& root);

    /** The alias table from resources/content-aliases.json, cached after the first read. */
    static const std::vector<ContentAlias>& contentAliases();

    /** The row whose canonical path is relPath, or nullptr. */
    static const ContentAlias* findContentAlias (const juce::String& relPath);

    /** Resolves a .kpatch relPath under the content root: canonical first, then each legacy
        path in order. Fills note with the path that matched, or with the paths tried. */
    static juce::File resolveContentFile (const juce::String& relPath, juce::String* note = nullptr);

    /** The preferred engine file of a patch, resolved through the alias table. Fills note
        with "missing file <canonical>" when nothing was found. */
    static juce::File resolvePreferredInstrument (const PatchInfo& patch, juce::String* note = nullptr);

    /** The id of the sound a track got from here, or empty when it got another since. */
    static juce::String soundOnTrack(te::AudioTrack& track);
    /** Its name, while the track plays the samples that belong to it; else empty. Several sounds can
        share one set of samples, so the file doesn't tell. */
    static juce::String soundNameOnTrack(te::AudioTrack& track, const juce::File& samples);
    /** A copy of a track plays the same sound, so it has the same name. */
    static void copySoundOnTrack(te::AudioTrack& from, te::AudioTrack& to);
    /** Something else was loaded on the track, so the list stops marking the old sound. */
    static void forgetSoundOnTrack(te::AudioTrack& track);

    /** The last instrument resolution note recorded for a patch id by loadPatchInto
        ("loaded <path>" or "missing file <path>"), or empty before the first load. */
    juce::String instrumentNoteFor (const juce::String& patchId) const;

    //==============================================================================
    // Content health (plan 22, F-03)

    /** Scans every patch with a content engine (sfz or none). It runs file IO only and never
        touches an Edit, so it is safe on a background thread. */
    static ContentHealthReport scanContentHealth();

    /** A stamp that changes when the content root, the alias table or the patch root changes.
        A cached report is stale when its stamp differs. */
    static juce::int64 contentHealthStamp();

private:
    void ensureLoaded() const;

    mutable juce::CriticalSection cacheLock;
    mutable std::vector<PatchInfo> patches;
    mutable bool hasLoaded = false;
    mutable juce::int64 loadedStamp = -1;
    mutable std::map<juce::String, juce::String> instrumentNotes;
};

} // namespace kantus
