#pragma once

#include "engine/BandContext.h"
#include "engine/DrumMap.h"
#include "engine/DrummerGenerator.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Region backed Session Players: Drummer, Bass and Keys.

    Notes are baked into an ordinary MIDI clip, so the piano roll, undo, copy and
    agents all see real notes. A PLAYER child of the clip state stores the recipe
    (a flat property bag: the player's request plus the common band keys below),
    so the region regenerates after a parameter, chord or drummer change.

    Common recipe keys (every type):
        type             drummer, bass or keys
        generatorVersion 3 for regions written by this version
        generatorRevision  the generator revision, bumped once per phase after a rebaseline
        bars, seed, feel, humanize
        swing, swingSixteenths   the region's swing; followers inherit the followed Drummer's swing
        swingLock        keep this region's own swing even when following
        fillLock         keep the fill settings when the style changes
        followTrackId    "" no follow track, "auto" the first Drummer track, or a track id
        followChords     follow the Chord track (or the region chords)
        chordSource      global (Chord track) or region (REGION_CHORDS child of PLAYER)
        ignoreTrackChords  play the style default even when a Chord track exists
        presetId         the preset the settings came from, informational

    Beat units (see PlayerBeatMap.h). A position the caller passes in, such as startBeat,
    endBeat, a clip position or a marker, is an EDIT beat (an engine beat, the unit of the
    ruler and of clip positions). Inside the region code, starts, lengths (lengthBeats, the
    chord spans of a region) and generator beats are QUARTER beats from the edit start, and so
    are the JSON readouts (startBeat, lengthBeats, inspect and the receipts). In 4/4 the two units
    are the same. In an x/8 meter an engine beat is an eighth, so a 6/8 bar is 6 engine beats and
    3 quarter beats.

    Every write runs inside one undo transaction through undo::beginTransaction,
    so batch.apply can fold it into the batch's single step.
*/
class PlayerController final {
public:
    //==============================================================================
    // Legacy Drummer API, kept for the Drummer editor, the menu commands and old projects.
    struct Settings {
        DrummerRequest request;
        int bars = 4;
        juce::String name = "Drummer";
        juce::String drumMap = "gm";
        bool fillLock = false;
        bool swingLock = false;
    };

    PlayerController() = delete;

    static Settings getSettings(const te::MidiClip& clip);
    static juce::var settingsToVar(const Settings&);
    static Settings settingsFromVar(const juce::var&);

    static te::MidiClip* insertDrummerRegion(te::AudioTrack& track,
                                             double startBeat,
                                             int bars,
                                             const Settings& settings);

    static int insertDrummerRegionsPerMarker(te::Edit& edit,
                                             te::AudioTrack& track,
                                             const Settings& settings);

    /** Sets one recipe key on any player type and regenerates (one undo step). */
    static bool setParameter(te::MidiClip& clip, const juce::String& name, const juce::var& value);

    //==============================================================================
    // Generic Session Player API.

    /** True for any Session Player region (drummer, bass, keys). */
    static bool isPlayerRegion(const te::MidiClip& clip);
    static bool isDrummerRegion(const te::MidiClip& clip);
    static juce::String playerType(const te::MidiClip& clip);
    static juce::StringArray playerTypes();
    static bool isKnownType(const juce::String& type);

    /** The whole recipe as a var object: the player's request keys plus the common keys. */
    static juce::var getRecipe(const te::MidiClip& clip);

    /** Every key setParams accepts for a type, with its kind, range and default. */
    static juce::var describeParams(const juce::String& type);
    static juce::var describeStyles(const juce::String& type);

    /** Every style id a type accepts, including any hidden internal styles. Validation and old
        projects use this; menus and listings use describeStyles, which leaves hidden styles out. */
    static juce::StringArray knownStyleIds(const juce::String& type);

    /** Checks the value of every recipe key that has a documented range or set of values.
        Returns an empty string when fine. Key names are checked by validateParams. */
    static juce::String validateParamValues(const juce::String& type, const juce::var& params);

    /** Curated style/feel presets for drummer, bass or keys. Built in presets carry
        source "builtin"; user presets (R20 E10) are merged in with source "user". */
    static juce::var describePresets(const juce::String& type);
    static bool applyPreset(te::MidiClip& clip, const juce::String& presetId,
                            juce::String* error = nullptr,
                            const juce::String& label = {});

    //==============================================================================
    // Phase 4 (U-01, U-05, U-06, U-10): the Auris command surface, takes and fill seeds.

    /** Merges params into a copy of the recipe, normalises it and generates the notes the
        write would bake, in memory. Nothing on the clip, its undo history or its revision
        changes. The receipt carries noteCount, notesPerBar, pitchRange, ghostCount,
        meanVelocity, source and an inspect shaped digest. */
    static juce::var previewParams(const te::MidiClip& clip, const juce::var& params,
                                   juce::String* error = nullptr);

    /** Writes one per group Drummer pattern (R20 DR12). Groups: kickSnare, hats, cymbals,
        toms, percussion. Each string is one bar of 16 cells: '.' off, '1' probable, '2'
        main. An empty string clears the group. One undo step. */
    static bool setPattern(te::MidiClip& clip, const juce::var& patterns,
                           juce::String* error = nullptr, const juce::String& label = {});

    /**
        Takes (R20 E5). The recipe keys are:
            takeSeeds   comma separated seeds, at most 8, oldest first
            takePins    comma separated seeds that survive every newTake
            takeActive  index of the active seed in takeSeeds, -1 when the seed is outside
        newTake appends a fresh deterministic seed, makes it active and evicts the oldest
        unpinned take when full. Each write is one undo step and regenerates the region.
    */
    static juce::var listTakes(const te::MidiClip& clip);
    static bool newTake(te::MidiClip& clip, juce::String* error = nullptr,
                        const juce::String& label = {});
    static bool pinTake(te::MidiClip& clip, int seed, juce::String* error = nullptr,
                        std::optional<bool> pinned = std::nullopt,
                        const juce::String& label = {});
    static bool setActiveTake(te::MidiClip& clip, int seed, juce::String* error = nullptr,
                              const juce::String& label = {});

    /** U-06 (R20 DR5): writes a fill seed and regenerates only the bars the previous
        receipt called fills, so notes outside them stay exactly as they were. */
    static bool newFill(te::MidiClip& clip, int fillSeed, juce::String* error = nullptr,
                        const juce::String& label = {});

    /** R20 E8: the one line "why" text and the structured reasons behind it. */
    static juce::var explain(const te::MidiClip& clip);
    /** E3-05: reuses an already-computed inspect() digest to avoid double inspection. */
    static juce::var explain(const te::MidiClip& clip, const juce::var& inspectedDigest);

    /** U-01 (R20 12.1): section map, per bar energy curve and the shared band decisions
        for a range, read only. */
    /** startBeat is an edit beat. The readout's startBeat and the band context are quarter beats. */
    static juce::var inspectBand(te::Edit& edit, double startBeat, int bars);

    //==============================================================================
    // User presets (R20 E10): one JSON file, %APPDATA%/Kantus/presets.json, written on the
    // message thread. The guard points the store at a test folder for its lifetime.
    class PresetRootGuard final {
    public:
        explicit PresetRootGuard(const juce::File& root);
        ~PresetRootGuard();
        PresetRootGuard(const PresetRootGuard&) = delete;
        PresetRootGuard& operator=(const PresetRootGuard&) = delete;
    };

    static juce::File userPresetRoot();
    static juce::var describeUserPresets(const juce::String& type);
    static bool saveUserPreset(const te::MidiClip& clip, const juce::String& name,
                               const juce::String& note = {}, juce::String* error = nullptr);
    static bool applyUserPreset(te::MidiClip& clip, const juce::String& name,
                                juce::String* error = nullptr,
                                const juce::String& label = {});

    struct InsertOptions {
        juce::String type = "drummer";
        double startBeat = 0.0;      // an edit beat (engine beats), not a quarter beat
        int bars = 4;
        juce::var params;            // any recipe keys; missing keys come from the style defaults
        juce::String name;           // clip name, defaults to the player's display name
        juce::String label;          // undo label, defaults to "Insert <Player> Region"
        bool beginTransaction = true;
        bool deferRegenerate = false; // E3-03: batch callers can defer cascade regen to a final band pass
    };

    /** The track a player of this type writes to when `selected` is chosen. A drum machine kit
        folder or any of its pads resolves to the kit's conductor for the Drummer; Bass and Keys
        refuse a kit. Any other audio track resolves to itself. nullptr (with error) otherwise. */
    static te::AudioTrack* resolveTargetTrack(te::Track& selected, const juce::String& type,
                                              juce::String* error = nullptr);

    /** The drum machine kit a region plays, or nullptr when its track is not inside a kit. */
    static te::FolderTrack* drumKitFor(const te::MidiClip& clip);

    /** The map a Drummer region writes with: its kit's pads when it sits on a kit conductor,
        otherwise the recipe's drumMap. */
    static DrumMap drumMapFor(const te::MidiClip& clip);

    /** Creates a region on a MIDI track and fills it. A Drummer on a drum kit folder or pad goes to
        the kit's conductor. Unknown keys fail before anything changes. */
    static te::MidiClip* insertRegion(te::AudioTrack& track, const InsertOptions& options,
                                      juce::String* error = nullptr);

    /** One region per arrangement marker, sized to the marker in bars of the meter at its start. */
    static int insertRegionsPerMarker(te::Edit& edit, te::AudioTrack& track, const juce::String& type,
                                      const juce::var& params, juce::Array<te::MidiClip*>* created = nullptr,
                                      juce::String* error = nullptr);

    /** Merges keys into the recipe and regenerates the region and the regions that follow it.
        A style change resets the style dependent keys to the new style's defaults unless the
        params carry keepSettingsOnStyleChange true. A style change keeps the loaded instrument
        chain (and a Drummer's drum map) unless the same params carry changePatch true; a Drummer
        whose new style needs a piece the kept map cannot play still gets the new kit. Unknown keys
        fail before anything changes. */
    static bool setParams(te::MidiClip& clip, const juce::var& params, juce::String* error = nullptr,
                          const juce::String& label = {}, bool beginTransaction = true);

    static bool regenerate(te::MidiClip& clip,
                           const juce::String& label = "Regenerate Session Player",
                           bool beginTransaction = true);
    static bool regenerateWithPrebuilt(te::MidiClip& clip,
                                       const juce::String& label,
                                       bool beginTransaction,
                                       const BandContext* prebuiltContext,
                                       const juce::String* prebuiltInputsHash);

    /** Updates start/bars/lengthBeats after a clip resize, trim, or split and regenerates
        (newStartBeat is an edit beat, newLengthBeats a length in quarter beats)
        both this region and any followers cleanly inside the caller's undo step. */
    static bool resizeRegion(te::MidiClip& clip, double newStartBeat, double newLengthBeats,
                             bool beginTransaction = false);
    static bool syncAfterClipGeometryChange(te::MidiClip& clip, bool beginTransaction = false);

    /** Edit beats. Regenerates the player regions that follow `changedTrack` and overlap [startBeat, endBeat),
        then the regions that follow those, in band order (drummer, bass, keys). No transaction of
        its own: call it inside the caller's. Returns how many regions changed. */
    static int regenerateFollowers(te::Edit& edit, const te::Track& changedTrack,
                                   double startBeat, double endBeat);

    /** After a Chord track or marker edit: regenerates every chord following region (and its
        followers) overlapping [startBeat, endBeat), in edit beats. Opens its own transaction when asked. */
    static int regenerateChordFollowers(te::Edit& edit, double startBeat, double endBeat,
                                        const juce::String& label = {}, bool beginTransaction = false);

    /** Regenerates every Session Player region in the Edit in band order. Explicit commands and the
        project upgrade use it; tempo, meter and marker edits use regenerateRange (W0-4). */
    static int regenerateAll(te::Edit& edit, bool beginTransaction = false);

    /** W0-4 (edit beats): marks the Session Player regions whose span touches [startBeat, endBeat] for
        regeneration, and schedules one coalesced regeneration about 250 ms after the last request
        on the message thread. When it runs, a region is regenerated only if its generation inputs
        (its recipe and the band context it reads) changed since its last generate. Off the message
        thread the regeneration runs at once. Open the edit's undo step with
        beginScheduledEditTransaction first, so the regeneration joins the step that caused it. */
    static void regenerateRange(te::Edit& edit, double startBeat, double endBeat);

    /** W0-4: opens the undo step of a tempo, meter or marker edit that schedules a regeneration. A
        burst of the same edit (same label) inside the debounce window joins the step that is open, so
        one undo reverts the burst and the notes it regenerated. A different edit starts its own step. */
    static void beginScheduledEditTransaction(te::Edit& edit, const juce::String& label);

    /** W0-4: runs the regeneration that a tempo, meter or marker edit scheduled, now, instead of
        after the debounce. Tests call it in place of waiting, and saving calls it first. Returns the
        regions regenerated. */
    static int flushPendingRegeneration(te::Edit& edit);

    /** W0-4 test hooks: how many times regenerate() wrote a region, per clip item id, and in total.
        Message thread only. */
    static int regenerationCountForTests(const te::MidiClip& clip);
    static int totalRegenerationCountForTests();
    static void resetRegenerationCountsForTests();

    /** Region chords: an array of { symbol, startBeat, lengthBeats } in quarter beats, with starts relative to the
        region. A non empty array also sets chordSource to region; an empty one clears them and
        sets chordSource to global. Regenerates. */
    static bool setRegionChords(te::MidiClip& clip, const juce::var& chords, juce::String* error = nullptr);
    static juce::var getRegionChords(const te::MidiClip& clip);

    /** W5b, Copy to Chord Track: writes the chords the player plays now (its style default when
        there is no Chord track, or the region chords) into the Chord track, creating it if
        needed, and sets the region to chordSource global. One undo step. Fails for drummers and
        percussion, and when the chords already come from the Chord track. */
    static bool copyChordsToChordTrack(te::MidiClip& clip, juce::String* error = nullptr);

    /** W5b, Reset Style Defaults: puts every knob of the region back to its style's defaults. The
        length, seed, follow track, chord source, drum kit, preset and locks stay. One undo step. */
    static bool resetStyleDefaults(te::MidiClip& clip, juce::String* error = nullptr);

    /** Removes the PLAYER block and keeps every baked note. */
    static bool convertToMidi(te::MidiClip& clip, const juce::String& label = {});

    /** Splits one 0-based bar of a Session Player region out as plain MIDI and keeps the pieces
        before and after live, corrected to their own bars. One undo step. */
    static bool convertBarToMidi(te::MidiClip& clip, int barIndexInClip, juce::String* error = nullptr,
                                 const juce::String& label = {});

    /** W0-3: notes in a Session Player region are generated, so hand edits are refused. Every
        note-mutating midi command and the piano roll ask this one question. False for a region. */
    static bool isNoteEditable(const te::MidiClip& clip);

    /** W0-3: the message a refused note edit returns. It names the two ways out. */
    static juce::String handEditRefusal();

    /** W0-3: a hash of the clip's own notes and controllers, stored as lastClipHash at every write.
        A mismatch on load means the notes were edited outside the guard. */
    static juce::String clipContentHash(const te::MidiClip& clip);

    /** W0-3: converts every region whose notes no longer match its stored lastClipHash to plain MIDI,
        keeping the notes exactly. Runs on project load before upgradeAll, so an edited region is not
        regenerated over its edits. Regions without a stored hash (written before W0-3) are left alone.
        One undo step. Returns the number converted and, when given, their clip ids. */
    static int convertHandEditedRegions(te::Edit& edit, juce::StringArray* convertedIds = nullptr);

    /** The band context the region was (or would be) generated against. */
    static BandContext contextFor(const te::MidiClip& clip);

    /** W1-4: the notes a region bakes, as PlayerEvents in quarter beats from the region start, before
        the write. Runs the generator and the drummer post passes regenerate runs; nothing on the clip
        changes. Empty for a region that is not a Session Player. */
    static std::vector<PlayerEvent> generatedEventsFor(const te::MidiClip& clip);

    /** The track id the region follows after resolving "auto", or an invalid id. */
    static te::EditItemID resolvedFollowTrack(const te::MidiClip& clip);

    /** A compact musical digest of the baked region for agents: counts, ranges, follow
        alignment, chord tone share, ghosts, slides, pedal and the band context summary.
        W1-2 adds the metric readouts from PlayerMetrics: ghostVelocityGap, physicalSpeedViolations,
        groupAccentRatio, swingRatio8, swingRatio16 and microtimingSdMs (JSON null when the metric does
        not apply to the region) and arcMetrics (an empty object until the song-arc metrics land).
        followAlignment, chordToneShare and lowIntervalViolations keep their earlier computation. */
    static juce::var inspect(const te::MidiClip& clip);

    /** 2H-A09 test hook: the fill span receipt JSON for one event list at a bar length. */
    static juce::var fillSpansOfForTest(const std::vector<PlayerEvent>& events, double beatsPerBar);

    /** The default swing for a style at a tempo: jazz family styles swing harder at slow
        tempos and flatten towards even eighths at fast ones (Friberg and Sundstrom 2002). */
    static double defaultSwingFor(const juce::String& type, const juce::String& style, double bpm);

    /**
        A3-07 (R20 DR10): the MPC style swing percentage a band swing value stands for,
        50 straight to about 66.7 at a full triplet. UNVERIFIED mapping; MPC hardware
        percentages are not measured here.
    */
    static double mpcSwingPercent(double swing);

    /** A2-06 (R20 DR11): the tempo mode in effect, "half", "normal" or "double". An explicit
        halfTime or doubleTime flag on the recipe wins; otherwise tempoMode auto compares the
        song tempo to the style family's measured median (half above 1.6x, double under 0.62x). */
    static juce::String resolvedTempoMode(const juce::var& recipe, const juce::String& style,
                                          double bpm, bool halfTimeFlag, bool doubleTimeFlag);

    /** "Auto (Half)" and so on, for the editor's tempo buttons. */
    static juce::String tempoModeLabel(const juce::var& recipe, const juce::String& style,
                                       double bpm, bool halfTimeFlag, bool doubleTimeFlag);

    static juce::var describeCommands();
    static juce::var toJson(const te::MidiClip& clip);

    /** True when the region was written by an older generator version or revision. */
    static bool needsUpgrade(const te::MidiClip& clip);

    /** Regenerates every out of date PLAYER region with its stored recipe and seed, in one
        undo transaction labelled "Upgrade Session Players". With dryRun nothing changes.
        Returns the number of regions that were (or would be) upgraded and, when upgradedIds
        is given, their clip ids. Regions converted to MIDI carry no PLAYER node and are skipped. */
    static int upgradeAll(te::Edit& edit, bool dryRun = false,
                          juce::StringArray* upgradedIds = nullptr);

    static const juce::Identifier& playerNode();
    static constexpr int generatorVersion = 3;
    // The orchestrator increments this once per phase, in the merge step, after the players
    // streams of that phase have rebaselined. Streams never touch it.
    static constexpr int kGeneratorRevision = 6;
};

} // namespace kantus
