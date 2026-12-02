#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Komites Horns Player region.

    Uses a bounded 4-bar 3-to-4-voice Close/Drop-2 brass-section voicing solver (Trombone,
    Tenor/Alto Sax, Trumpet across MIDI 46..76 under Kantus C3 = 60), syncopated stabs aligned
    to BandDecisions::accentMap, mandatory phrase breath gaps (>= 0.15 beats), cadence pitch-bend
    falls on turnaround sustains, CC11 expression swells, and all 121+ Exempla Horns cards.
*/
struct HornsRequest
{
    juce::String style = "soulSection";
    int bars = 4;
    double complexity = 0.5;
    double intensity = 0.55;
    double dynamics = 0.6;
    double fills = 0.4;
    bool drop2 = true;          // true Drop-2 wide section; false tight close cluster
    bool breathGaps = true;     // enforce >= 0.15 beat rests between horn phrases
    bool brassFalls = true;     // pitch-bend cadence falls on turnaround sustained hits
    bool followChords = true;
    double feel = 0.0;
    double humanize = 0.4;
    juce::uint32 seed = 1;
    int channel = 1;
};

/** Pure, deterministic Komites Horns Player. */
class HornsGenerator
{
public:
    static std::vector<PlayerEvent> generate(const HornsRequest& request,
                                             const BandContext& context);

    static juce::StringArray styleIds();
    static juce::String styleDisplayName(const juce::String& styleId);
    static juce::String styleDescription(const juce::String& styleId);
    static int gmProgramForStyle(const juce::String& styleId);

    static juce::var requestToVar(const HornsRequest& request);
    static HornsRequest requestFromVar(const juce::var& value);
    static HornsRequest defaultsForStyle(const juce::String& styleId);
    static HornsRequest normalised(const HornsRequest& request);

    /** Close or Drop-2 3/4-voice horn section voicing inside Trombone..Trumpet (46..76). */
    static std::vector<int> hornVoicingFor(const ChordSpan& chord, bool drop2 = true);
};

} // namespace kantus
