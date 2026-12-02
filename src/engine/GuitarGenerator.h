#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Komites Guitar Player region.

    Uses a stateless bounded 4-bar 6-string fretboard DP solver (E1-A1-D2-G2-B2-E3 under
    Kantus C3 = 60, max 5-fret hand span), directional down/up strum physics, percussive
    backbeat chucks, palm-mute gates, fingerstyle arpeggios, and all 179+ Exempla Guitar cards.
*/
struct GuitarRequest
{
    juce::String style = "acousticStrum";
    int bars = 4;
    double complexity = 0.5;
    double intensity = 0.5;
    double dynamics = 0.5;
    double fills = 0.35;
    double strumSpeed = 0.55;     // 0 slow lush strum (36 ms) .. 1 fast crisp strum (12 ms)
    double palmMute = 0.25;       // 0 open .. 1 heavy palm-muted chug
    int capo = 0;                 // 0..7 semitone capo shift
    bool followChords = true;
    double feel = 0.0;
    double humanize = 0.4;
    juce::uint32 seed = 1;
    int channel = 1;
};

/** Pure, deterministic Komites Guitar Player. */
class GuitarGenerator
{
public:
    static std::vector<PlayerEvent> generate(const GuitarRequest& request,
                                             const BandContext& context);

    static juce::StringArray styleIds();
    static juce::String styleDisplayName(const juce::String& styleId);
    static juce::String styleDescription(const juce::String& styleId);
    static int gmProgramForStyle(const juce::String& styleId);

    static juce::var requestToVar(const GuitarRequest& request);
    static GuitarRequest requestFromVar(const juce::var& value);
    static GuitarRequest defaultsForStyle(const juce::String& styleId);
    static GuitarRequest normalised(const GuitarRequest& request);

    /** 6-string open tuning MIDI notes under Kantus C3 = 60: E1, A1, D2, G2, B2, E3. */
    static std::vector<int> fretboardVoicingFor(const ChordSpan& chord, int capo = 0, bool powerChordOnly = false);
};

} // namespace kantus
