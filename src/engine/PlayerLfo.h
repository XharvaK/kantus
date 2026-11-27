#pragma once

#include "engine/BandContext.h"

#include <cstdint>
#include <vector>

namespace kantus {

/** Where a PlayerLfo takes its cycle length from. */
enum class PlayerLfoSync
{
    region,  // one cycle per region, times rate
    chord,   // one cycle per chord span, times rate
    beats,   // one cycle per bar, times rate
    free,    // rate is cycles per second
    random   // one cycle per region, with a seed keyed phase offset
};

/** The curve written by a PlayerLfo. */
enum class PlayerLfoShape
{
    sine,
    triangle,
    saw,
    square,
    random
};

/** One CC LFO, shared by the synth bass and synth keys (BA9, K9).

    rate is cycles per region (region, random), cycles per chord (chord), cycles per bar
    (beats) or hertz (free). depth is the peak deviation in controller units, so centre 64
    with depth 63 spans 1 to 127. seed keys the random shape and the random sync offset:
    the same song and coordinates always give the same curve.

    The controller must be 0..127. A rate of 0 or less falls back to 1.
*/
struct PlayerLfoSpec
{
    PlayerLfoShape shape = PlayerLfoShape::sine;
    PlayerLfoSync sync = PlayerLfoSync::beats;
    int controller = 74;
    int channel = 1;
    int centre = 64;
    int depth = 63;
    double rate = 1.0;
    std::uint32_t seed = 1;
};

/** CC events at 1/32 note resolution over [startBeat, endBeat).

    The first point is always written. Later points are thinned to the ones that move the
    controller by at least 1, because a MIDI CC holds its value until the next point.
    Pure: reads only the context and the spec, never an Edit.
*/
std::vector<PlayerEvent> playerLfoEvents(const BandContext& context,
                                         const PlayerLfoSpec& spec,
                                         double startBeat,
                                         double endBeat);

} // namespace kantus
