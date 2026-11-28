#include "engine/PlayerBeatMap.h"

// Red stage stub: identity, which is the behaviour before the fix (quarter beats were used as
// engine beats). The Green commit replaces these with the time signature walk.

namespace kantus::playerbeats {

double engineToQuarter (const te::TempoSequence&, double engineBeat)
{
    return engineBeat;
}

double quarterToEngine (const te::TempoSequence&, double quarterBeat)
{
    return quarterBeat;
}

double engineSpanToQuarters (const te::TempoSequence&, double, double engineLength)
{
    return engineLength;
}

double quarterSpanToEngine (const te::TempoSequence&, double, double quarterLength)
{
    return quarterLength;
}

} // namespace kantus::playerbeats
