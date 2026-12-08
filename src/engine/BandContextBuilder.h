#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

/**
    Resolves a BandContext for one Session Player region from the Edit, on the
    message thread. This is the only place where the band brain reads Tracktion:
    tempo and meter, the Chord track or region chords, the key, arrangement
    markers, the followed track's hits, and the song level band settings stored
    in a KANTUS_BAND_BRAIN child of the Edit state.
*/
class BandContextBuilder final
{
public:
    struct Options
    {
        juce::String playerType;            // drummer, bass, keys
        bool followChords = true;
        juce::String chordSource = "global"; // global or region
        juce::ValueTree regionChords;       // REGION_CHORDS node, chord starts relative to the region
        te::EditItemID followTrackId;       // invalid id means no follow track
        double swing = 0.0;
        bool swingSixteenths = false;
        bool swingLock = false;             // true keeps this region's own swing even when following
        double feel = 0.0;
        double humanize = 0.5;
        const te::MidiClip* self = nullptr; // excluded from follow and band scans
        juce::String style;                 // K1: picks the default progression family
        bool ignoreChordTrack = false;      // K1.5: read no chord source; the default progression plays
    };

    BandContextBuilder() = delete;

    static BandContext build (const te::Edit& edit, double regionStartBeat, double regionLengthBeats,
                              const Options& options);

    /** Every beat here is a quarter beat from the edit start, the BandContext unit (see PlayerBeatMap.h).
        Hits of every MIDI clip on a track inside [startBeat, endBeat), region relative,
        classified by drum piece when the clip is a Drummer region or the notes look
        like drums, else by role (bass line, chord part or melody, K1). Offsets are measured
        from the swung grid. roleOut, when given, receives the role of the first clip read. */
    static std::vector<RhythmOnset> rhythmFromTrack (const te::Edit& edit, te::EditItemID trackId,
                                                     double startBeat, double endBeat,
                                                     const BandContext& frame, const te::MidiClip* exclude,
                                                     FollowRole* roleOut = nullptr);

    /** The KANTUS_BAND_BRAIN node, created (with a fresh band seed) when asked. */
    static juce::ValueTree bandBrain (te::Edit& edit, bool createIfMissing, juce::UndoManager* um);
    static juce::uint32 bandSeed (const te::Edit& edit);

    /** Pins the band seed, creating the band brain node when it is missing. A headless test
        uses it to compare two whole band builds without a random seed between them. */
    static void setBandSeed (te::Edit& edit, juce::uint32 seed, juce::UndoManager* um = nullptr);

    /** First track holding a Drummer region, or an invalid id. */
    static te::EditItemID firstDrummerTrack (const te::Edit& edit, const te::Track* excluding = nullptr);

    /** Fills the shared band decisions once per band build (R20 S4): the section pushes,
        the bar owners, the drummer's fills and the layout rests. Deterministic for one
        seed and one context; vectors stay empty when the context has nothing to decide,
        so every player keeps its neutral behaviour when the struct is empty. */
    static void populateDecisions (BandContext& context, juce::uint32 seed,
                                   const std::vector<FillSpan>& drummerFills);

    /** Readback for state.get and player receipts. */
    static juce::var bandBrainToVar (const te::Edit& edit);

    static const juce::Identifier& bandBrainNode();
    static const juce::Identifier& regionChordsNode();
};

} // namespace kantus
