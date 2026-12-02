#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Komites Percussion Player region (Latin, MENA, Balkan, African, Celtic, Asian).

    Coordinate-keyed deterministic across bars: uses qualitative usul/clave/timeline stroke tables,
    Exempla 177-card library patterns, PhaseWarp non-isochronous timing, and Drummer conflict ducking.
*/
struct PercussionRequest
{
    juce::String style = "latinConga";
    int bars = 4;
    double complexity = 0.5;
    double density = 0.55;
    double intensity = 0.5;
    double dynamics = 0.5;
    double fills = 0.35;
    bool usul = true;
    bool duckDrums = true;
    double feel = 0.0;
    double humanize = 0.4;
    juce::uint32 seed = 1;
    int channel = 10;
};

/** Pure, deterministic Komites Percussion Player. */
class PercussionGenerator
{
public:
    static std::vector<PlayerEvent> generate(const PercussionRequest& request,
                                             const BandContext& context);

    static juce::StringArray styleIds();
    static juce::String styleDisplayName(const juce::String& styleId);
    static juce::String styleDescription(const juce::String& styleId);
    static int gmProgramForStyle(const juce::String& styleId);

    static juce::var requestToVar(const PercussionRequest& request);
    static PercussionRequest requestFromVar(const juce::var& value);
    static PercussionRequest defaultsForStyle(const juce::String& styleId);
    static PercussionRequest normalised(const PercussionRequest& request);
};

} // namespace kantus
