#pragma once

#include "engine/BandContext.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::strongbeats {

/** K1.5: a followed onset's kick weight must exceed this, times followKickGate's Lock factor, before it can
    carry a kick. The builder's weights run from 0 (no kick) to 1; 0 is the only value that means no kick. */
inline constexpr float kFollowKickThreshold = 0.3f;

/** K1.5: from this Lock up, a followed bass note on any sixteenth may add a kick. Below it, kicks land only on
    strong beats and pushes. */
inline constexpr double kSixteenthBassLock = 0.75;

/** K1.5: a sixteenth either side of a snare hit is inside its window (quarter note beats). */
inline constexpr double kSnareWindowBeats = 0.25;

/** Tolerances for the on-beat tests, in quarter note beats. The grids are sixteenths, so these are loose. */
inline constexpr double kStrongTolerance = 0.06;
inline constexpr double kBackbeatTolerance = 0.1;

/** One bar's meter as the strong-beat rules read it. Positions are quarter note beats relative to the bar. */
struct Bar
{
    double beats = 4.0;          // the bar length the caller's positions use
    int numerator = 4;           // the signature's numerator
    bool compound = false;       // x/8 with a regular grouping: 6/8, 12/8
    bool odd = false;            // asymmetric meter: its group starts are its strong beats
    std::vector<double> groups;  // odd meters only: the bar's group starts
};

/** Reads one bar's meter from a context. `beats` is the bar length the caller's positions use, which the
    rules drummer takes from its groove bar. Only an odd meter reads group starts: a regular meter's stored
    even grouping (4/4 stores four quarter pulses) must not make every beat strong. */
inline Bar barOf (const BandContext& frame, int bar, double beats)
{
    Bar result;
    result.beats = juce::jmax (0.25, beats);
    result.numerator = juce::jmax (1, frame.pocket.beatsPerBar);
    result.odd = frame.isOddMeter();
    result.compound = frame.meterDenominator() == 8 && ! result.odd;

    if (result.odd)
        result.groups = frame.groupStartsRelative (bar);

    return result;
}

/** The position inside its bar of a beat, the same rounding the builder always used. */
inline double inBarOf (double beat, double barBeats) noexcept
{
    const double bars = std::floor (beat / barBeats + 1.0e-9);
    return beat - bars * barBeats;
}

/** True for a regular meter with a strong half bar: 4/4, 6/4, 6/8 (second dotted quarter), 12/8 (the half bar). */
inline bool hasHalfBarStrong (const Bar& bar) noexcept
{
    if (bar.compound)
        return bar.numerator % 6 == 0;

    return bar.numerator % 2 == 0 && bar.numerator >= 4;
}

/** A strong beat: the downbeat; the group starts of an odd meter; in 4/4 also the half bar (beat 3); in compound
    meters the group starts, which are 0 and 1.5 quarter beats in 6/8 and 0 and 3 in 12/8. A downbeat counts from
    slightly before the bar too. */
inline bool isStrong (double inBar, const Bar& bar) noexcept
{
    if (inBar < kStrongTolerance)
        return true;

    if (bar.odd)
    {
        for (const double group : bar.groups)
            if (std::abs (inBar - group) < kStrongTolerance)
                return true;

        return false;
    }

    return hasHalfBarStrong (bar) && std::abs (inBar - bar.beats * 0.5) < kStrongTolerance;
}

/** A backbeat: beats 2 and 4 in 4/4, and the odd beats of any other even meter of four or more. Compound and
    odd meters and meters below four beats have none, which is how the builder always read them. */
inline bool isBackbeat (double inBar, const Bar& bar) noexcept
{
    if (bar.compound || bar.odd || bar.numerator < 4)
        return false;

    const double position = std::fmod (std::max (0.0, inBar), bar.beats);
    const double nearest = std::round (position);
    return std::abs (position - nearest) < kBackbeatTolerance && static_cast<int> (nearest) % 2 == 1;
}

/** A push: an eighth or a sixteenth before the next strong beat, the next bar's downbeat included. */
inline bool isPush (double inBar, const Bar& bar) noexcept
{
    double next = bar.beats;
    const auto consider = [&next, inBar] (double strong)
    {
        if (strong > inBar + kStrongTolerance && strong < next)
            next = strong;
    };

    if (bar.odd)
    {
        for (const double group : bar.groups)
            consider (group);
    }
    else if (hasHalfBarStrong (bar))
    {
        consider (bar.beats * 0.5);
    }

    const double gap = next - inBar;
    return std::abs (gap - 0.5) < kStrongTolerance || std::abs (gap - 0.25) < kStrongTolerance;
}

/** The Lock factor of the kick gate: the threshold itself at Lock 0 and half of it at Lock 1. A higher Lock
    lets lighter followed weights through. Only strong beats and pushes can carry a Follow kick, so the gate
    mainly drops the lightest weights. */
inline float followKickGate (double lock) noexcept
{
    const double clamped = juce::jlimit (0.0, 1.0, lock);
    return kFollowKickThreshold * static_cast<float> (1.0 - 0.5 * clamped);
}

/** Where a followed onset may carry a Follow kick. */
enum class KickSlot
{
    none,            // no kick here
    strongOrPush,    // a strong beat or a push, at any Lock with a weight that passes the gate
    sixteenthBass    // a bass note on a sixteenth, at Lock 0.75 and up, off the backbeat and clear of a snare
};

/** Decides one followed onset. `inBar` is its in-bar position, `weight` its kick weight, `lock` the Lock amount,
    `bassRole` whether the followed track was read as a bass line, and `nearSnare` whether a snare hit sits
    within kSnareWindowBeats of it. */
inline KickSlot followKickSlot (double inBar, float weight, double lock, const Bar& bar, bool bassRole,
                                bool nearSnare) noexcept
{
    if (weight <= followKickGate (lock))
        return KickSlot::none;

    if (isStrong (inBar, bar) || isPush (inBar, bar))
        return KickSlot::strongOrPush;

    if (bassRole && lock >= kSixteenthBassLock && ! isBackbeat (inBar, bar) && ! nearSnare)
        return KickSlot::sixteenthBass;

    return KickSlot::none;
}

} // namespace kantus::strongbeats
