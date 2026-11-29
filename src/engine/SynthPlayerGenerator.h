#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Synth Player region, the fourth Session Player type (R19 Q12).

    The generator is a pure, deterministic, chord driven pattern player: arpeggios,
    a sequenced bass, house pumps and pad pulses. Every draw is keyed by musical
    coordinates (region bar, step, tag), never by how many notes came before, so a
    change in one bar never moves a note in another bar.
*/
struct SynthPlayerRequest
{
    juce::String style = "arpUp";   // arpUp, arpDown, arpUpDown, arpRandom, sequencedBass, pump, padPulses
    int bars = 4;
    int rate = 4;                   // steps per beat: 1, 2, 4 or 8
    double gate = 0.5;              // note length as a fraction of one step, 0.05 to 1.5
    int octaveRange = 2;            // arpeggio span in octaves, 1 to 4
    juce::String accentPattern = "x...x...x...x...";   // 16 steps, x or 0..9 accent strength
    int phraseLength = 2;           // bars per phrase, 1 to 8
    double rhythmVariation = 0.0;   // 0..1 chance a step is displaced to the off sixteenth
    double octaveVariation = 0.0;   // 0..1 chance a note jumps an octave
    double melodyVariation = 0.0;   // 0..1 chance a note takes a neighbouring scale tone
    double slideTime = 0.0;         // pitch bend ramp in beats, 0 off
    bool legato = false;            // notes fill the whole step
    bool synthLfo = true;           // the style's PlayerLfo curve and targets
    juce::String lfoShape = "auto";
    juce::String lfoSync = "auto";
    double lfoRate = 0.0;
    int lfoDepth = -1;
    int lfoController = 74;
    double lfoVelocity = -1.0;
    double lfoLength = -1.0;
    double complexity = 0.5;
    double intensity = 0.5;
    double humanize = 0.3;
    juce::uint32 seed = 1;
    int channel = 1;
};

/**
    Pure, deterministic Synth Player.

    Styles:
    - arpUp, arpDown, arpUpDown, arpRandom: chord tone arpeggios over octaveRange.
    - sequencedBass: a root, fifth and octave sequence in the bass register.
    - pump: octave eighth note stabs.
    - padPulses: sustained chord pulses on the beat.

    Every style reads BandDecisions: it rests through the followed drummer's fillSpans
    and lands the chord at the fill end, pushes into a section flagged in
    pushIntoSection, follows drumBarVelocity within plus or minus 8, never rests (N1: the
    band layout lets the synth play through intros and breakdowns) and simplifies to half bar
    anchors when another player owns the bar.
*/
class SynthPlayerGenerator
{
public:
    static std::vector<PlayerEvent> generate (const SynthPlayerRequest& request, const BandContext& context);

    static juce::StringArray styleIds();
    static juce::String styleDisplayName (const juce::String& styleId);
    static juce::String styleDescription (const juce::String& styleId);
    static SynthPlayerRequest defaultsForStyle (const juce::String& styleId);

    /** General MIDI program (0 based) that suits a style: 0 piano, 38 synth bass, 81 lead, 89 pad. */
    static int gmProgramForStyle (const juce::String& styleId);

    static juce::var requestToVar (const SynthPlayerRequest& request);
    static SynthPlayerRequest requestFromVar (const juce::var& value);
    static SynthPlayerRequest normalised (const SynthPlayerRequest& request);
};

} // namespace kantus
