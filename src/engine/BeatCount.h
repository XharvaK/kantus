#pragma once

#include <optional>
#include <vector>

namespace kantus {

/** The steady count behind the beats a listener heard.

    A beat model misses beats, hears some twice, and now and then counts the off-beats for a while.
    The count is the longest run of heard beats that lie whole beats apart. It follows a player who
    speeds up or slows down, and leaves out what falls between. */
struct BeatCount
{
    double period = 0.5;         // seconds per beat
    std::vector<double> seconds; // every beat of the count, those that nobody heard included
    double share = 0.0;          // how much of what was heard and what was expected agree, 0 to 1
    double wobble = 0.0;         // how far the beats lie from even time over some eight beats, in seconds
};

/** Empty when no two of them are a beat apart. Between two tempos that explain the beats as well,
    the one closer to usualBpm wins. */
std::optional<BeatCount> countBeats(const std::vector<double>& heard, double usualBpm = 105.0);

/** How far beats lie from even time, in seconds: three quarters of all eight beats in a row lie closer. */
double beatWobble(const std::vector<double>& beats, double period);

/** The beats with the looseness of the playing taken out, but not its slowing down and speeding up. */
std::vector<double> smoothBeats(const std::vector<double>& beats);

/** Each beat's number, counted by its time so that a missed one still counts. */
std::vector<int> numberBeats(const std::vector<double>& beats, double period);

/** The beat closest to a time. There has to be one. */
std::size_t nearestBeat(const std::vector<double>& beats, double seconds);

/** Adds the beats before the first one that was heard, back to where the sound begins: a beat model
    needs a moment before it hears any. */
void startAtSound(std::vector<double>& beats, double period, double firstSound);

} // namespace kantus
