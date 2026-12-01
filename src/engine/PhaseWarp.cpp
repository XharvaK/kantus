#include "engine/PhaseWarp.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

double clamp01(double x) noexcept
{
    return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x);
}

} // namespace

PhaseWarpProfile PhaseWarp::fromExemplaV2(const ExemplaV2Meta& v2)
{
    PhaseWarpProfile p;
    p.lowBpmAnchors = v2.phaseWarpLowBpm;
    p.highBpmAnchors = v2.phaseWarpHighBpm;
    p.lowTempoBpm = v2.phaseWarpLowTempo;
    p.highTempoBpm = v2.phaseWarpHighTempo;
    p.swingStraightenSlope = v2.swingStraightenSlope;
    p.pocketLowMs = v2.pocketLowMs;
    p.pocketMidMs = v2.pocketMidMs;
    p.pocketHighMs = v2.pocketHighMs;
    p.maxSnareJitterMs = v2.maxSnareJitterMs;
    p.isSubdivisionWarp = v2.isSubdivisionWarp;
    p.pulseBeats = v2.pulseBeats;
    if (v2.usul.equalsIgnoreCase("aksak") && v2.phaseWarpLowBpm.size() == 4)
        p.srcAnchors = { 0.0, 2.0 / 9.0, 4.0 / 9.0, 6.0 / 9.0 };
    return p;
}

PhaseWarpProfile PhaseWarp::norwegianSpringar()
{
    PhaseWarpProfile p;
    p.lowBpmAnchors = { 0.0, 0.39, 0.72 };
    p.highBpmAnchors = { 0.0, 0.39, 0.72 };
    p.lowTempoBpm = 80.0;
    p.highTempoBpm = 160.0;
    p.maxSnareJitterMs = 8.5;
    return p;
}

PhaseWarpProfile PhaseWarp::swedishPolska()
{
    PhaseWarpProfile p;
    p.lowBpmAnchors = { 0.0, 0.28, 0.67 };
    p.highBpmAnchors = { 0.0, 0.28, 0.67 };
    p.lowTempoBpm = 80.0;
    p.highTempoBpm = 160.0;
    p.maxSnareJitterMs = 8.5;
    return p;
}

PhaseWarpProfile PhaseWarp::turkishAksak98()
{
    PhaseWarpProfile p;
    // Quarter-note BPM: 70 (~140 eighth BPM) -> nominal 2:2:2:3; 120 (~240 eighth BPM) -> L:S = 1.38.
    p.srcAnchors = { 0.0, 2.0 / 9.0, 4.0 / 9.0, 6.0 / 9.0 };
    p.lowBpmAnchors = { 0.0, 2.0 / 9.0, 4.0 / 9.0, 6.0 / 9.0 };
    p.highBpmAnchors = { 0.0, 0.2283, 0.4566, 0.6849 };
    p.lowTempoBpm = 70.0;
    p.highTempoBpm = 120.0;
    p.maxSnareJitterMs = 6.5;
    return p;
}

PhaseWarpProfile PhaseWarp::malianJembe128()
{
    PhaseWarpProfile p;
    p.lowBpmAnchors = { 0.0, 0.25, 0.58 };
    p.highBpmAnchors = { 0.0, 0.25, 0.58 };
    p.isSubdivisionWarp = true;
    p.pulseBeats = 1.5; // dotted-quarter beat in 12/8
    p.maxSnareJitterMs = 7.5;
    return p;
}

PhaseWarpProfile PhaseWarp::jazzSwingStraightening()
{
    PhaseWarpProfile p;
    p.swingStraightenSlope = 0.0035;
    p.maxSnareJitterMs = 8.5;
    return p;
}

PhaseWarpProfile PhaseWarp::quantizedTight()
{
    PhaseWarpProfile p;
    p.maxSnareJitterMs = 2.5;
    return p;
}

double PhaseWarp::warpBeat(double straightBeat,
                           double barLengthBeats,
                           double bpm,
                           const PhaseWarpProfile& profile) noexcept
{
    const auto& lo = profile.lowBpmAnchors;
    if (lo.size() < 2 || barLengthBeats <= 1.0e-6 || straightBeat < 0.0)
        return straightBeat;

    const double cycle = (profile.isSubdivisionWarp && profile.pulseBeats > 0.05)
                             ? profile.pulseBeats
                             : barLengthBeats;
    const double cycleIdx = std::floor((straightBeat + 1.0e-9) / cycle);
    const double inCycle = juce::jmax(0.0, straightBeat - cycleIdx * cycle);
    const double u = juce::jlimit(0.0, 1.0 - 1.0e-12, inCycle / cycle);

    const bool hasHi = profile.highBpmAnchors.size() == lo.size();
    const double t = clamp01((bpm - profile.lowTempoBpm)
                             / juce::jmax(1.0, profile.highTempoBpm - profile.lowTempoBpm));

    const int K = static_cast<int>(lo.size());
    const bool hasCustomSrc = static_cast<int>(profile.srcAnchors.size()) == K;
    auto srcAt = [&](int idx) noexcept {
        if (idx >= K)
            return 1.0;
        return hasCustomSrc ? profile.srcAnchors[static_cast<std::size_t>(idx)]
                            : static_cast<double>(idx) / static_cast<double>(K);
    };

    int bin = K - 1;
    for (int i = 0; i < K; ++i) {
        if (u < srcAt(i + 1)) {
            bin = i;
            break;
        }
    }
    const double s0 = srcAt(bin);
    const double s1 = srcAt(bin + 1);
    const double frac = juce::jlimit(0.0, 1.0, (u - s0) / juce::jmax(1.0e-9, s1 - s0));

    auto anchorAt = [&](int idx) noexcept {
        if (idx >= K)
            return 1.0;
        const double aLo = lo[static_cast<std::size_t>(idx)];
        if (! hasHi)
            return aLo;
        const double aHi = profile.highBpmAnchors[static_cast<std::size_t>(idx)];
        return aLo + t * (aHi - aLo);
    };

    const double a0 = anchorAt(bin);
    const double a1 = anchorAt(bin + 1);
    const double warpedU = a0 + frac * (a1 - a0);
    return cycleIdx * cycle + warpedU * cycle;
}

double PhaseWarp::adjustedSwing(double baseSwing,
                                double bpm,
                                const PhaseWarpProfile& profile) noexcept
{
    if (profile.swingStraightenSlope <= 0.0)
        return clamp01(baseSwing);
    const double reduction = juce::jmax(0.0, bpm - 120.0) * profile.swingStraightenSlope;
    return clamp01(baseSwing - reduction);
}

double PhaseWarp::clampSnareResidualMs(double residualMs,
                                       const PhaseWarpProfile& profile) noexcept
{
    const double cap = juce::jmax(0.5, profile.maxSnareJitterMs);
    return juce::jlimit(-cap, cap, residualMs);
}

std::vector<UsulStep> PhaseWarp::usulTableFor(const juce::String& usulName)
{
    const auto key = usulName.trim().toLowerCase().retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789");
    if (key == "aksak") {
        // 9/8 (2+2+2+3): Dum . Tek . Dum . Tek . Tek
        return {
            { 0, UsulStroke::dum, 114, 6, 0.00 },
            { 2, UsulStroke::tek,  92, 6, 0.15 },
            { 3, UsulStroke::ka,   64, 8, 0.35 },
            { 4, UsulStroke::dum, 108, 6, 0.00 },
            { 6, UsulStroke::tek,  98, 6, 0.05 },
            { 8, UsulStroke::tek,  86, 7, 0.25 }
        };
    }
    if (key == "duyek") {
        // 8/8: Dum Tek Tek Dum Tek
        return {
            { 0, UsulStroke::dum, 114, 6, 0.00 },
            { 1, UsulStroke::tek,  88, 6, 0.10 },
            { 3, UsulStroke::tek,  90, 6, 0.10 },
            { 4, UsulStroke::dum, 108, 6, 0.00 },
            { 6, UsulStroke::tek,  96, 6, 0.15 }
        };
    }
    if (key == "curcuna") {
        // 10/8 (3+2+2+3): Dum . . Tek Tek Dum . Tek . Ka
        return {
            { 0, UsulStroke::dum, 112, 6, 0.00 },
            { 3, UsulStroke::tek,  92, 6, 0.10 },
            { 4, UsulStroke::ka,   66, 8, 0.30 },
            { 5, UsulStroke::dum, 104, 6, 0.00 },
            { 7, UsulStroke::tek,  96, 6, 0.10 },
            { 9, UsulStroke::tek,  84, 7, 0.25 }
        };
    }
    if (key == "devrihindi" || key == "ruchenitsa") {
        // 7/8 (3+2+2 or 2+2+3): Dum . . Tek . Dum Tek
        return {
            { 0, UsulStroke::dum, 114, 6, 0.00 },
            { 2, UsulStroke::ka,   64, 8, 0.30 },
            { 3, UsulStroke::tek,  92, 6, 0.10 },
            { 5, UsulStroke::dum, 106, 6, 0.00 },
            { 6, UsulStroke::tek,  94, 7, 0.15 }
        };
    }
    if (key == "kopanitsa") {
        // 11/8 (2+2+3+2+2)
        return {
            { 0, UsulStroke::dum, 114, 6, 0.00 },
            { 2, UsulStroke::tek,  92, 6, 0.10 },
            { 4, UsulStroke::dum, 110, 6, 0.00 },
            { 7, UsulStroke::tek,  96, 6, 0.10 },
            { 9, UsulStroke::tek,  88, 7, 0.20 }
        };
    }
    if (key == "maqsum") {
        // 4/4 / 8-eighth: Dum Tek . Tek Dum . Tek .
        return {
            { 0, UsulStroke::dum, 114, 6, 0.00 },
            { 2, UsulStroke::tek,  94, 6, 0.10 },
            { 6, UsulStroke::tek,  92, 6, 0.15 },
            { 8, UsulStroke::dum, 108, 6, 0.00 },
            { 12, UsulStroke::tek, 96, 6, 0.10 },
            { 14, UsulStroke::ka,  62, 8, 0.35 }
        };
    }
    if (key == "baladi") {
        // 4/4 heavy double downbeat: Dum Dum . Tek Dum . Tek .
        return {
            { 0, UsulStroke::dum, 116, 6, 0.00 },
            { 4, UsulStroke::dum, 110, 6, 0.00 },
            { 6, UsulStroke::tek,  90, 6, 0.10 },
            { 8, UsulStroke::dum, 108, 6, 0.00 },
            { 12, UsulStroke::tek, 96, 6, 0.10 }
        };
    }
    if (key == "clave32") {
        // 3:2 Son clave over 16th grid mapped onto dum/bell + tek anchors
        return {
            { 0, UsulStroke::bell, 110, 5, 0.00 },
            { 3, UsulStroke::dum,  104, 6, 0.00 },
            { 6, UsulStroke::bell, 106, 5, 0.00 },
            { 10, UsulStroke::tek,  98, 6, 0.00 },
            { 12, UsulStroke::tek,  96, 6, 0.00 }
        };
    }
    return {};
}

} // namespace kantus
