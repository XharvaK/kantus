#pragma once

#include "engine/ChordDetector.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

struct TranscribedNote;

struct KeyEstimate
{
    int tonicPc = 0;                 // 0..11 (C = 0)
    juce::String modeName = "Major"; // Major, Minor, Dorian, Phrygian, Mixolydian, Harmonic Minor, Hijaz
    juce::String displayName;        // "C Major"; empty when there was nothing to tell it from
    double confidence = 0.0;         // 0..1
};

struct HarmonizerOptions
{
    double beatsPerBar = 4.0;
    double chordsPerBar = 1.0; // 0.5, 1.0, or 2.0
    juce::String genre = "pop";
    double harmonicDensity = 0.5; // 0 = minimal changes, 1 = frequent functional substitutions
    double firstBarBeat = 0.0; // where a bar starts, so chords change on the bar lines
};

/**
    Deterministic key detector (the notes' likelihood in each key) and Viterbi HMM harmonizer
    for monophonic transcribed melodies and hummed lines. Supports standard 4/4, 3/4, 6/8 as well
    as non-isochronous / world modes (Hijaz, Phrygian, Dorian, 7/8, 9/8).
*/
class HumHarmonizer final
{
public:
    /** The key that makes these notes most likely; its confidence is how likely, 0 to 1. */
    static KeyEstimate detectKey(const std::vector<TranscribedNote>& notes);

    static std::vector<DetectedChord> harmonize(const std::vector<TranscribedNote>& notes,
                                                double totalBeats,
                                                const HarmonizerOptions& options = {},
                                                KeyEstimate* outKey = nullptr);
};

} // namespace kantus
