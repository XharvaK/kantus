#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>

namespace kantus {

namespace te = tracktion;

/**
    What the eight Smart Controls of a track turn when the owner hasn't chosen anything.

    The places are fixed, so a knob means the same on every track: the last one is always the reverb.
    An instrument starts with Brightness, Attack, Release and Low, and every other track with Drive,
    Movement, Low and Mid. High, Compress, Echo and Reverb follow on both.

    Nothing is stored. Each knob is read from the effect it turns, so it also shows what was changed in
    the effect's own window, and a song that never used Smart Controls stays as it is. A knob whose
    effect isn't on the track is off, and stands where the effect would change nothing; turning it
    brings the effect.
*/
namespace automatic_knobs {

constexpr int kCount = 8;

struct Knob {
    /** "Echo". Empty for a place this track has no use for, such as Attack on an unknown instrument. */
    juce::String name;
    /** What it turns, or nullptr while the track doesn't have the effect. */
    te::AutomatableParameter* parameter = nullptr;
    /** The effect that parameter belongs to. */
    te::Plugin* plugin = nullptr;
    /** The parameter's normalised value at the knob's two ends. The first can be the higher one. */
    float atZero = 0.0f;
    float atOne = 1.0f;
    /** The built-in effect that brings it. Empty when nothing can. */
    juce::String effectType;
    /** Where the knob changes nothing. A double-click goes there. */
    float neutral = 0.0f;
    /** True for a knob whose middle means "no change". */
    bool centred = false;
    /** True to show how far the knob is turned instead of the setting, which would say little. */
    bool showsTravel = false;

    bool isUsed() const { return name.isNotEmpty(); }
    /** Its effect isn't on the track, or is switched off. */
    bool isOff() const;
    /** Where the knob stands now, 0 to 1. */
    float position() const;
    /** "+3.5 dB", "35 %" or "Off". */
    juce::String text() const;
    /** What it turns, for a tooltip: "Studio Reverb, Wet". Empty while the effect isn't there. */
    juce::String target() const;
    /** Turns the parameter. False when there is none. */
    bool turnTo(float newPosition) const;
};

std::array<Knob, kCount> forTrack(te::Track& track);

/** Puts the knob's effect on the track, or switches it on, so it can be turned. Changes land in the
    open undo step. False when the track can't take another effect. */
bool bringEffect(te::Track& track, int number);

} // namespace automatic_knobs
} // namespace kantus
