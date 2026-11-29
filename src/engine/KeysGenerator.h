#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/**
    The recipe for one Keyboard Player region. Ranges are clamped, never asserted.

    Two hands like Logic's Keyboard Player: the left hand plays the bass of the
    chord (or nothing when a Bass Player is in the band and the style is rootless),
    the right hand plays voicings that move as little as possible from chord to
    chord. Positions are MIDI note centres for each hand.
*/
struct KeysRequest
{
    juce::String style = "blockChords";
    int bars = 4;
    double complexity = 0.5;       // rhythm density and syncopation
    double intensity = 0.5;        // velocity, register lift and voicing size
    double dynamics = 0.5;         // accent spread
    double fills = 0.3;            // pushes, runs and approach chords at phrase ends
    double fillComplexity = 0.5;
    bool leftHand = true;
    bool rightHand = true;
    juce::String leftVoicing = "auto";  // auto, root, rootOctave, rootFifth, shell, steady8ths, off
    int rightVoices = 0;           // 0 auto (style), else 2..5 notes
    int leftPosition = 45;         // centre of the left hand, MIDI 36..57
    int rightPosition = 64;        // centre of the right hand, MIDI 55..79
    int registerTop = 0;           // N6: the planned top of the right hand (the pack sets it from its highNote), 0 none
    double extensions = 0.5;       // 0 triads, 0.5 sevenths, 1 ninths and thirteenths
    double strum = 0.0;            // -1 high to low .. +1 low to high roll, 0 none
    int sustainPedal = -1;         // -1 auto by style, 0 off, 1 on
    bool followChords = true;
    double feel = 0.0;             // -1..1, added to the band feel
    double humanize = 0.5;
    juce::uint32 seed = 1;
    int channel = 1;

    /** C3-02 R20 K9: the synth pad and rhythmic chord LFO. The style supplies the defaults;
        auto, 0 or -1 means use the style. The controller defaults to CC74. These fields are read
        from a recipe when present but not written by requestToVar, because the recipe schema
        lives in PlayerController::describeParams (outside this generator's file). */
    bool synthLfo = true;
    juce::String lfoShape = "auto";   // auto, sine, triangle, saw, square, random
    juce::String lfoSync = "auto";    // auto, region, chord, beats, free, random
    double lfoRate = 0.0;             // cycles: 0 uses the style rate
    int lfoDepth = -1;                // CC peak deviation: -1 uses the style depth
    int lfoController = 74;
    double lfoVelocity = -1.0;        // velocity target depth: -1 uses the style target
    double lfoLength = -1.0;          // note length target depth: -1 uses the style target

    /** C2-07 R20 K6: the left hand style recipe key (Z8 already validates these values).
        "auto" keeps the style's own left hand cells. */
    juce::String lhStyle = "auto";   // auto, followRightHand, sustainOnly, rootFifthOctave, broken, stride

    /** C2-01 R20 K1: the right hand mode recipe key (Z8 already validates these values). */
    juce::String rhMode = "commonTone";  // commonTone, fixedInversion
};

/**
    Pure, deterministic Keyboard Player.

    What makes it sound played rather than programmed:
    - Voice leading: every right hand voicing is the candidate (inversion, drop 2,
      spread) closest to the previous one, common tones held, the top voice moving
      by small steps, no muddy close intervals below E3.
    - Phrase form like the Bass Player: A A A turn, B B B turn over eight bars.
    - Pushes: a hit within half a beat before a chord change that rings into it
      is voiced as the next chord, the way pianists anticipate.
    - Touch: the top voice speaks a little louder and a few milliseconds earlier
      than the inner voices (melody lead), chords roll by Strum, left hand softer.
    - Pedal: legato pedalling, lifted 10 ms before the new harmony sounds (the chord
      change, or the first push that already voices it) and pressed again 60 to
      100 ms after it, so harmonies never smear. Staccato styles get no pedal.
    - Room: with a Bass Player in the band, rootless styles drop the left hand
      and the root, and no style doubles the bass busily.
*/
class KeysGenerator
{
public:
    static std::vector<PlayerEvent> generate (const KeysRequest& request, const BandContext& context);

    /** Style ids in display order. Hidden styles (W0-9) are left out unless includeHidden is set. */
    static juce::StringArray styleIds (bool includeHidden = false);
    static juce::String styleDisplayName (const juce::String& styleId);
    static juce::String styleDescription (const juce::String& styleId);
    static KeysRequest defaultsForStyle (const juce::String& styleId);

    /** General MIDI program (0 based) that suits a style: 0 piano, 4 electric piano,
        7 clavinet, 16 organ, 89 warm pad. */
    static int gmProgramForStyle (const juce::String& styleId);

    static juce::var requestToVar (const KeysRequest& request);
    static KeysRequest requestFromVar (const juce::var& value);
    static KeysRequest normalised (const KeysRequest& request);

    /** 2H-A08 test hook: every voicing candidate for one chord under a style's policy, as
        sorted MIDI notes. Nothing in the engine calls it. */
    static std::vector<std::vector<int>> voicingCandidatesForTest (const ChordSpan& chord,
                                                                   const juce::String& style,
                                                                   double extensions, int voices);
};

} // namespace kantus
