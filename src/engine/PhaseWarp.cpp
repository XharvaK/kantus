#include "engine/PhaseWarp.h"

namespace kantus {

PhaseWarpProfile PhaseWarp::fromExemplaV2(const ExemplaV2Meta&) { return {}; }
PhaseWarpProfile PhaseWarp::norwegianSpringar() { return {}; }
PhaseWarpProfile PhaseWarp::swedishPolska() { return {}; }
PhaseWarpProfile PhaseWarp::turkishAksak98() { return {}; }
PhaseWarpProfile PhaseWarp::malianJembe128() { return {}; }
PhaseWarpProfile PhaseWarp::jazzSwingStraightening() { return {}; }
PhaseWarpProfile PhaseWarp::quantizedTight() { return {}; }

double PhaseWarp::warpBeat(double straightBeat, double, double, const PhaseWarpProfile&) noexcept
{
    return straightBeat;
}

double PhaseWarp::adjustedSwing(double baseSwing, double, const PhaseWarpProfile&) noexcept
{
    return baseSwing;
}

double PhaseWarp::clampSnareResidualMs(double residualMs, const PhaseWarpProfile&) noexcept
{
    return residualMs;
}

std::vector<UsulStep> PhaseWarp::usulTableFor(const juce::String&)
{
    return {};
}

} // namespace kantus
