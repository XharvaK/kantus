#pragma once

#include "engine/BandContext.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/** What the groove engine did for one region, for receipts and the choice readback. */
struct DrumGrooveChoice
{
    bool served = false;
    juce::String reason;          // why not served, or empty
    juce::String family;          // corpus style family used
    int drummer = 0;              // 1..10, the persona
    int performanceIndex = -1;
    juce::String sourceId;        // e.g. drummer3/session1/12
    int sourceBpm = 0;
    std::vector<int> phraseIndices;
    std::vector<int> fillIndices;
    int inContextFillsUsed = 0;   // N8: fills harvested from the chosen performance's own bars
    double pocketCentreMs = 0.0;  // K1: the take's own pocket, removed so the groove sits on the grid
    double pocketSpreadMs = 0.0;  // K1.5: the interquartile range of the take's kick and snare offsets
    juce::var figures;            // N4b: the templates this region stated, for the cross-region memory (not in toVar)
    juce::var toVar() const;
};

struct DrumGrooveOptions
{
    int drummer = 0;              // 0 auto, 1..10 pins a persona
    bool centrePocket = true;     // K1: subtract the chosen take's median kick/snare offset
};

/**
    Plays real drummers' phrases from the groove library, shaped by the Session
    Player controls. Deterministic: every random draw is keyed by musical
    coordinates, so the same request and seed always give the same notes.
*/
class DrumGrooveEngine
{
public:
    static juce::StringArray familiesForStyle (const juce::String& kantusStyle);
    static bool canServe (const DrummerRequest&, const BandContext&, const GrooveLibrary&, juce::String* reason = nullptr);
    static std::vector<DrumNote> generate (const DrummerRequest&, const BandContext&, const GrooveLibrary&,
                                           const DrumGrooveOptions& options = {}, DrumGrooveChoice* choice = nullptr);
    /** One line per drummer persona: number, main families, tempo range, feel (ahead or behind), busyness. */
    static juce::var describePersonas (const GrooveLibrary&);

    /** K1.5: the pocket to centre a take on, from its kick and snare offsets in ms against the swung grid. The
        median, clamped to 25 ms, unless the interquartile range of the offsets is wider than 25 ms: then the
        take is loose, the median is no real pocket, and 0 comes back. `spreadMs`, when given, takes the
        interquartile range. Fewer than eight offsets give 0. */
    static double pocketCentreFor (std::vector<double> offsetsMs, double* spreadMs = nullptr);

    /** K1.5: the share of a chorus velocity boost a hit still gets: 1 at 64 and below, 0 at 127, linear between.
        A hit near the top of the range gains little, so the boost cannot push it into the knee. */
    static double chorusBoostShare (int velocity) noexcept;
};

} // namespace kantus
