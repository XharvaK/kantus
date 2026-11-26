#pragma once

#include "engine/GrooveLibrary.h"

#include <juce_core/juce_core.h>

#include <array>
#include <vector>

namespace kantus {

/**
    Measured corpus statistics (R20 S1, W0 row 2), built once from the loaded GrooveLibrary.

    Every table is keyed by family, which is one corpus style name (rock, funk, jazz and so
    on). A Kantus style maps to a family through DrumGrooveEngine::familiesForStyle. The
    slot is the 16th position inside a bar, 0 to 15, taken from the event tick divided by
    120 ticks and wrapped to the bar. The lean offset is measured against that straight
    grid in milliseconds at the performance's own tempo.

    Tables:
      velQ[family][piece][slot][k]      velocity quantiles at k = 5, 10, 25, 40, 50, 60, 75, 90, 95
      meanVel[family][piece]            mean velocity of the piece pooled over the slots
      hitP[family][piece][slot][band]   share of phrases in a busy band with that piece at the slot
      ghostP[family][slot]              share of snare hits at the slot that are ghosts (under 50)
      ghostVelQ[family][k]              velocity quantiles of ghost snares
      ghostCountQ[family][k]            quantiles of the ghost snare count of a playable phrase
      lean[family][piece]               mean, SD and lag one autocorrelation of the timing offsets
      leanAtQ[family][piece][q]         detrended mean offset at position q = 0..3 inside the beat
      coupling[family][piece]           correlation of the piece's offsets with the kick at one slot
      tempoMedian[family]               median performance bpm

    Busy bands are the low, mid and high third of phrase busyness (density plus syncopation)
    inside a family. Fill phrases are left out: they are fills, not grooves.

    Build runs on the message thread only. shared() builds lazily, once, thread safe, in the
    same pattern as GrooveLibrary::shared().
*/
struct GrooveLeanStats
{
    double meanMs = 0.0;
    double sdMs = 0.0;
    double lagOne = 0.0;
    int count = 0;
};

struct GrooveFamilyStats
{
    juce::String name;

    std::array<std::array<std::array<double, 9>, 14>, 16> velQ {};
    std::array<std::array<std::array<double, 3>, 14>, 16> hitP {};
    std::array<std::array<int, 14>, 16> hitCount {};
    std::array<double, 16> ghostP {};
    std::array<double, 9> ghostVelQ {};
    std::array<double, 9> ghostCountQ {};
    std::array<GrooveLeanStats, 14> lean {};
    std::array<std::array<double, 4>, 14> leanAtQ {};
    std::array<double, 14> meanVel {};
    std::array<double, 14> coupling {};
    std::array<int, 3> phraseBandCount {};

    double tempoMedian = 120.0;
    int performanceCount = 0;
    int phraseCount = 0;
    int snareHits = 0;
    int snareGhosts = 0;
    double snareAccentVelocityMean = 0.0;   // mean of the family's snare hits at 50 and above
    double snareGhostVelocityMean = 0.0;    // mean of the family's snare hits under 50
};

class GrooveStats
{
public:
    static constexpr int slotCount = 16;
    static constexpr int pieceCount = 14;
    static constexpr int quantileCount = 9;
    static constexpr int bandCount = 3;

    /** The quantile knots, as fractions: 5, 10, 25, 40, 50, 60, 75, 90 and 95 percent. */
    static constexpr double quantileKnots[quantileCount] = { 0.05, 0.10, 0.25, 0.40, 0.50,
                                                             0.60, 0.75, 0.90, 0.95 };

    /** Builds every table from a loaded library. Empty families are kept. */
    static GrooveStats build (const GrooveLibrary& library);

    /** The tables shared by the app, built once on first call. Message thread only. */
    static const GrooveStats& shared();

    bool isBuilt() const noexcept { return built; }

    /** Wall time of the build that made these tables, milliseconds. */
    double buildMillis() const noexcept { return buildTimeMs; }

    int numFamilies() const noexcept { return static_cast<int> (families.size()); }

    /** The library style index of a family name, or -1 when the corpus has no such style. */
    int familyIndex (const juce::String& familyName) const noexcept;

    juce::String familyName (int family) const;

    double quantile (int family, GroovePiece piece, int slot, double q) const noexcept;

    /** The velocity at the median knot, for the corpus sanity tests. */
    double medianVelocity (int family, GroovePiece piece, int slot) const noexcept;

    double hitProbability (int family, GroovePiece piece, int slot, int band) const noexcept;

    int pieceHitCount (int family, GroovePiece piece, int slot) const noexcept;

    /** Share of the family's snare hits that are ghosts (velocity under 50). */
    double ghostShare (int family) const noexcept;

    double ghostProbability (int family, int slot) const noexcept;

    double ghostVelocityQuantile (int family, double q) const noexcept;

    /** Quantiles of how many ghost snares one playable phrase of the family holds (A2-01). */
    double ghostCountQuantile (int family, double q) const noexcept;

    /** Mean velocity of a piece over the whole family, pooled over the slots (A2-02). */
    double meanVelocity (int family, GroovePiece piece) const noexcept;

    /** Detrended mean offset in ms at position q = 0..3 inside the beat (A2-02, R20 S3). */
    double leanMsAtQ (int family, GroovePiece piece, int q) const noexcept;

    /** Mean velocity of the family's snare hits at 50 and above, 0 without data. */
    double snareAccentMean (int family) const noexcept;

    /** Mean velocity of the family's ghost snares, 0 without data. */
    double snareGhostMean (int family) const noexcept;

    double meanOffsetMs (int family, GroovePiece piece) const noexcept;
    double offsetSdMs (int family, GroovePiece piece) const noexcept;
    double offsetLagOne (int family, GroovePiece piece) const noexcept;

    /** Timing correlation of a piece with the kick at the same slot, -1..1, 0 without data. */
    double kickCoupling (int family, GroovePiece piece) const noexcept;

    double tempoMedian (int family) const noexcept;

    /**
        One velocity for a piece at a slot, R20 S1:
          u1 = clamp(u + 0.35 * (intensityBar - 0.5), 0.02, 0.98)
          u2 = 0.5 + (u1 - 0.5) * (0.6 + 0.8 * dynamics)
          v  = interpolateQuantile(velQ[family][piece][slot], u2)
        The rules generator still applies enforceVelocityFamilies after sampling.
    */
    double sampleVelocity (int family, GroovePiece piece, int slot, double u,
                           double intensityBar, double dynamics) const noexcept;

    /**
        A2-01 (R20 DR3): the ghost count one two-bar phrase should hold for Ghost Amount g.
        g0 is the phrase's own count and g90 the family's 90th percentile:
          target(g) = g0 * 2g                            for g up to 0.5
          target(g) = g0 + (2g - 1) * max(0, g90 - g0)   above 0.5
        0.5 leaves the phrase as recorded; 0 removes every ghost; 1 reaches the family's
        busy end. Both engines call this, so the amount means the same thing in each.
    */
    static double ghostTarget (double g0, double g90, double g) noexcept;

private:
    std::vector<GrooveFamilyStats> families;
    bool built = false;
    double buildTimeMs = 0.0;
};

} // namespace kantus
