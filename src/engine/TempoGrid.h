#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Musical time helpers derived from a live TempoSequence.

    Everything here reads the tempo and time signature map, so bar numbers, bar
    lengths, grid lines and snapping follow every tempo or meter change. The bar
    walk uses tracktion::tempo::Sequence::Position, the same iterator the engine
    uses for playback, so a truncated bar around a mid-bar meter change is reported
    exactly as the engine plays it.
*/
namespace tempoGrid {

/** One bar of the timeline. endBeat is the first beat after the bar. */
struct BarInfo {
    double startBeat = 0.0;
    double endBeat = 0.0;
    int barNumber = 1;
    int numerator = 4;
    int denominator = 4;
    /** True when the bar is cut short by a tempo or meter change. */
    bool truncated = false;
};

/** One grid line. */
struct GridTick {
    double beat = 0.0;
    bool isBarStart = false;
    int barNumber = 1;
    int beatInBar = 1;
};

/** Returns the bar containing the beat; the first beat of that bar is the result. */
double barStartBeatForBeat(const te::TempoSequence&, double beat);

/** Returns the 1-based bar number containing the beat. */
int barNumberForBeat(const te::TempoSequence&, double beat);

/** Returns the beat of the first beat of a 1-based bar number. */
double beatForBarNumber(const te::TempoSequence&, int barNumber);

/** Builds the bars touched by [fromBeat, toBeat). */
std::vector<BarInfo> buildBars(const te::TempoSequence&, double fromBeat, double toBeat, int maxBars = 8192);

/** One shaded bar, in beats. */
struct BarSpan {
    double startBeat = 0.0;
    double endBeat = 0.0;
    int barNumber = 1;
};

/**
    Returns the beat spans of the shaded bars in [fromBeat, toBeat).
    Shading follows bar number parity: bar 1 unshaded, bar 2 shaded, and so on,
    so every bar alternates with the next one whatever its width.
*/
std::vector<BarSpan> shadedBarSpans(const te::TempoSequence&, double fromBeat, double toBeat, int maxBars = 8192);

/** Snaps to the nearest bar line, following mixed meters. */
double snapToBar(const te::TempoSequence&, double beat);

/** Snaps to the nearest multiple of divisionBeats (relative to beat 0). */
double snapToDivision(double beat, double divisionBeats);

/**
    Builds grid ticks in [fromBeat, toBeat).
    divisionBeats >= 1 draws whole beats, below 1 draws subdivisions of a beat.
*/
std::vector<GridTick> buildTicks(const te::TempoSequence&,
                                 double fromBeat,
                                 double toBeat,
                                 double divisionBeats,
                                 int maxTicks = 16384);

/**
    Formats a beat position as "BBB b d TTT" (bar, beat, division, tick) using the
    exact bar map, so the readout never disagrees with the ruler at a bar line.
*/
juce::String formatBarsBeatsTicks(const te::TempoSequence&, double beat);

/** The place in words: "Bar 3", or "Bar 3, beat 2" off the bar line. */
juce::String describeBeat(const te::TempoSequence&, double beat);
/** A length in words: "1 beat", "2.5 beats". */
juce::String describeLength(double beats);

} // namespace tempoGrid
} // namespace kantus
