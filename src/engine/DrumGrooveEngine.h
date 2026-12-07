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
};

} // namespace kantus
