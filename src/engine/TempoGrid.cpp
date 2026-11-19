#include "engine/TempoGrid.h"

#include <algorithm>
#include <cmath>

// RED stage stub: the musical grid helpers exist but return placeholder values,
// so the ruler, grid and snap tests in src/tests/TempoSelfTests.cpp fail.
// The GREEN commit replaces this file with the tempo map aware implementation.

namespace kantus::tempoGrid {

double barStartBeatForBeat(const te::TempoSequence&, double)
{
    return 0.0;
}

int barNumberForBeat(const te::TempoSequence&, double)
{
    return 0;
}

double beatForBarNumber(const te::TempoSequence&, int)
{
    return -1.0;
}

std::vector<BarInfo> buildBars(const te::TempoSequence&, double, double, int)
{
    return {};
}

double snapToBar(const te::TempoSequence&, double beat)
{
    return std::max(0.0, beat);
}

double snapToDivision(double beat, double divisionBeats)
{
    const double clamped = std::max(0.0, beat);
    if (divisionBeats <= 0.0)
        return clamped;

    return std::max(0.0, std::round(clamped / divisionBeats) * divisionBeats);
}

std::vector<GridTick> buildTicks(const te::TempoSequence&, double, double, double, int)
{
    return {};
}

} // namespace kantus::tempoGrid
