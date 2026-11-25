#include "engine/GrooveStats.h"

namespace kantus {

// Red for A-01: the tables are not built yet. build() and shared() return an empty
// statistics object, so every accessor answers 0 and the corpus checks fail.

GrooveStats GrooveStats::build (const GrooveLibrary& library)
{
    GrooveStats result;
    juce::ignoreUnused (library);
    return result;
}

const GrooveStats& GrooveStats::shared()
{
    static const GrooveStats statistics;
    return statistics;
}

int GrooveStats::familyIndex (const juce::String&) const noexcept
{
    return -1;
}

double GrooveStats::medianVelocity (int, GroovePiece, int) const noexcept
{
    return 0.0;
}

double GrooveStats::ghostShare (int) const noexcept
{
    return 0.0;
}

} // namespace kantus
