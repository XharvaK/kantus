#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Komites Strings Player region.

    Uses a deterministic 4-bar bounded 4-part SATB divisi Viterbi solver (penalizing parallel
    fifths/octaves and forbidding voice crossing), CC1/CC11 bow-swell curves across held tones,
    pizzicato vs. legato/sustain articulation modes, and all 112+ Exempla Strings cards.
*/
struct StringsRequest
{
    juce::String style = "popStringPad";
    int bars = 4;
    double complexity = 0.5;
    double intensity = 0.5;
    double dynamics = 0.55;
    double swell = 0.65;        // 0 flat .. 1 dramatic CC11/CC1 bow swell
    double pizzicato = 0.0;     // 0 sustained bow .. 1 pizzicato pluck
    bool followChords = true;
    double feel = 0.0;
    double humanize = 0.4;
    juce::uint32 seed = 1;
    int channel = 1;
};

/** Pure, deterministic Komites Strings Player. */
class StringsGenerator
{
public:
    static std::vector<PlayerEvent> generate(const StringsRequest& request,
                                             const BandContext& context);

    static juce::StringArray styleIds();
    static juce::String styleDisplayName(const juce::String& styleId);
    static juce::String styleDescription(const juce::String& styleId);
    static int gmProgramForStyle(const juce::String& styleId);

    static juce::var requestToVar(const StringsRequest& request);
    static StringsRequest requestFromVar(const juce::var& value);
    static StringsRequest defaultsForStyle(const juce::String& styleId);
    static StringsRequest normalised(const StringsRequest& request);

    /** Returns an ordered 4-voice SATB voicing [Cello, Viola, V2, V1] under Kantus C3 = 60. */
    static std::vector<int> satbVoicingFor(const ChordSpan& chord, int lowFloor = 48);
};

} // namespace kantus
