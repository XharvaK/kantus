#pragma once

#include "engine/ExemplaLibrary.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

/** Qualitative percussive stroke role for non-Western usul and timeline cycles. */
enum class UsulStroke
{
    none,
    dum,
    tek,
    ka,
    slap,
    bell
};

/** One qualitative accent/velocity step inside an usul or timeline cycle. */
struct UsulStep
{
    int step = 0;
    UsulStroke stroke = UsulStroke::none;
    int velMean = 90;
    int velStd = 6;
    double ghostProb = 0.0;
};

/** Tempo-conditioned continuous phase-warp and pocket/jitter bounds for Komites players. */
struct PhaseWarpProfile
{
    std::vector<double> srcAnchors;
    std::vector<double> lowBpmAnchors;
    std::vector<double> highBpmAnchors;
    double lowTempoBpm = 100.0;
    double highTempoBpm = 200.0;
    double swingStraightenSlope = 0.0;
    double pocketLowMs = 0.0;
    double pocketMidMs = 0.0;
    double pocketHighMs = 0.0;
    double maxSnareJitterMs = 10.0;
    bool isSubdivisionWarp = false;
    double pulseBeats = 1.0;
};

/** Deterministic non-isochronous meter warping, usul stroke tables, and pocket clamping. */
class PhaseWarp
{
public:
    static PhaseWarpProfile fromExemplaV2(const ExemplaV2Meta& v2);
    static PhaseWarpProfile norwegianSpringar();
    static PhaseWarpProfile swedishPolska();
    static PhaseWarpProfile turkishAksak98();
    static PhaseWarpProfile malianJembe128();
    static PhaseWarpProfile jazzSwingStraightening();
    static PhaseWarpProfile quantizedTight();

    /** Maps a uniform beat coordinate through a tempo-conditioned continuous warp curve. */
    static double warpBeat(double straightBeat,
                           double barLengthBeats,
                           double bpm,
                           const PhaseWarpProfile& profile) noexcept;

    /** Scales jazz swing ratio down linearly above 120 BPM using swingStraightenSlope. */
    static double adjustedSwing(double baseSwing,
                                double bpm,
                                const PhaseWarpProfile& profile) noexcept;

    /** Clamps snare timing residuals to [-maxSnareJitterMs, +maxSnareJitterMs]. */
    static double clampSnareResidualMs(double residualMs,
                                       const PhaseWarpProfile& profile) noexcept;

    /** Returns qualitative stroke cycle table for usul/clave names, or empty if unknown. */
    static std::vector<UsulStep> usulTableFor(const juce::String& usulName);
};

} // namespace kantus
