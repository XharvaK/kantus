#pragma once

#include <optional>
#include <vector>

namespace kantus {

struct BeatGridAnalysis;
struct TranscribedNote;

/** The beat of one sung or played line, worked out from its notes alone.

    Beat trackers listen for drums and chords, so a lone voice often gives them the wrong tempo and
    nearly always the wrong bar lines. The notes carry the beat themselves: most of them last a
    half, one or two beats, long ones start bars, and rhythms come back after whole bars. */
struct SungRhythm
{
    double beatSeconds = 0.5;
    int beatsPerBar = 4;
    double firstBarSeconds = 0.0;     // the first bar line at or after the first note
    std::vector<double> beatTimes;    // every beat from the start to the last note, following the singer
};

/** Empty for fewer than five notes, or when the notes don't settle on a beat. A bpmHint above 20
    keeps the tempo near it. */
std::optional<SungRhythm> findSungRhythm(const std::vector<TranscribedNote>& notes, double bpmHint = 0.0);

/** Puts the rhythm in place of what a beat tracker found. */
void useSungRhythm(const SungRhythm& rhythm, double durationSeconds, BeatGridAnalysis& grid);

/** How well notes fall on sixteenths when a beat lasts this long, from 0 to 1. */
double onSixteenths(const std::vector<TranscribedNote>& notes, double beat);

/** The beat and the bars of one line alone, from what a beat tracker found and from the notes. Tight
    beats are a machine's or a good player's and keep their tempo; then the notes only say where the
    bars begin. Otherwise the notes tell all of it. */
void settleLineRhythm(const std::vector<TranscribedNote>& notes, double bpmHint, double durationSeconds, BeatGridAnalysis& grid);

} // namespace kantus
