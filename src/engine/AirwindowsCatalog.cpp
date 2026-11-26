#include "engine/AirwindowsCatalog.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {
namespace {

namespace te = tracktion;

/**
    The thirty effects proposed in plan 22 section 5.1, in that order. Every id is the
    Tracktion plugin type, so the row can create its plugin and the picker can insert it.
    approved is false for every row until the Owner approves the list; the picker and the
    capability export show approved rows only.
*/
const std::vector<AirwindowsEffectInfo> kAirwindowsCatalog {
    { te::AirWindowsAir::xmlTypeName,              "Air",               "EQ",         false, "High air shelf" },
    { te::AirWindowsEQ::xmlTypeName,               "EQ",                "EQ",         false, "Simple musical EQ" },
    { te::AirWindowsHighpass2::xmlTypeName,        "Highpass 2",        "EQ",         false, "Character high-pass" },
    { te::AirWindowsLowpass2::xmlTypeName,         "Lowpass 2",         "EQ",         false, "Character low-pass" },
    { te::AirWindowsToneSlant::xmlTypeName,        "Tone Slant",        "EQ",         false, "One-knob tilt EQ" },
    { te::AirWindowsButterComp2::xmlTypeName,      "Butter Comp 2",     "Dynamics",   false, "Smooth bus compressor" },
    { te::AirWindowsPressure4::xmlTypeName,        "Pressure 4",        "Dynamics",   false, "Fast general compressor" },
    { te::AirWindowsVariMu::xmlTypeName,           "Vari Mu",           "Dynamics",   false, "Vari-mu style glue" },
    { te::AirWindowsPop::xmlTypeName,              "Pop",               "Dynamics",   false, "Punchy drum compressor" },
    { te::AirWindowsDrumSlam::xmlTypeName,         "Drum Slam",         "Dynamics",   false, "Drum bus slam" },
    { te::AirWindowsSoftGate::xmlTypeName,         "Soft Gate",         "Dynamics",   false, "Gentle gate" },
    { te::AirWindowsGatelope::xmlTypeName,         "Gatelope",          "Dynamics",   false, "Spectral gate and envelope" },
    { te::AirWindowsADClip7::xmlTypeName,          "ADClip 7",          "Dynamics",   false, "Mastering clipper" },
    { te::AirWindowsDeEss::xmlTypeName,            "De Ess",            "Dynamics",   false, "Second de-esser flavour; the native De-Esser stays the default" },
    { te::AirWindowsDensity::xmlTypeName,          "Density",           "Saturation", false, "Saturation and thickness" },
    { te::AirWindowsIronOxide5::xmlTypeName,       "Iron Oxide 5",      "Saturation", false, "Tape saturation" },
    { te::AirWindowsToTape5::xmlTypeName,          "To Tape 5",         "Saturation", false, "Tape emulation" },
    { te::AirWindowsTubeDesk::xmlTypeName,         "Tube Desk",         "Saturation", false, "Tube console colour" },
    { te::AirWindowsCoils::xmlTypeName,            "Coils",             "Saturation", false, "Transformer colour" },
    { te::AirWindowsConsole5Channel::xmlTypeName,  "Console 5 Channel", "Console",    false, "Console summing, channel side" },
    { te::AirWindowsConsole5Buss::xmlTypeName,     "Console 5 Buss",    "Console",    false, "Console summing, bus side; use it with Console 5 Channel" },
    { te::AirWindowsChorusEnsemble::xmlTypeName,   "Chorus Ensemble",   "Modulation", false, "Lush chorus" },
    { te::AirWindowsTremolo::xmlTypeName,          "Tremolo",           "Modulation", false, "Tremolo" },
    { te::AirWindowsVibrato::xmlTypeName,          "Vibrato",           "Modulation", false, "Pitch vibrato" },
    { te::AirWindowsWider::xmlTypeName,            "Wider",             "Imaging",    false, "Stereo width" },
    { te::AirWindowsMidSide::xmlTypeName,          "Mid Side",          "Imaging",    false, "M/S encode and gain" },
    { te::AirWindowsPocketVerbs::xmlTypeName,      "Pocket Verbs",      "Space",      false, "Small reverb types, an extra beside Studio Reverb" },
    { te::AirWindowsPurestEcho::xmlTypeName,       "Purest Echo",       "Space",      false, "Clean echo, an extra beside Tape Delay" },
    { te::AirWindowsDeRez2::xmlTypeName,           "De Rez 2",          "Lo-fi",      false, "Bit and rate reduction" },
    { te::AirWindowsToVinyl4::xmlTypeName,         "To Vinyl 4",        "Lo-fi",      false, "Vinyl-style mastering colour" }
};

} // namespace

const std::vector<AirwindowsEffectInfo>& airwindowsCatalog()
{
    return kAirwindowsCatalog;
}

const AirwindowsEffectInfo* findAirwindowsEffect(const juce::String& id)
{
    for (const auto& effect : kAirwindowsCatalog)
        if (effect.id == id)
            return &effect;

    return nullptr;
}

std::vector<BuiltInEffectInfo> approvedAirwindowsEffects()
{
    std::vector<BuiltInEffectInfo> approved;

    for (const auto& effect : kAirwindowsCatalog)
    {
        if (! effect.approved)
            continue;

        approved.push_back({ effect.displayName, effect.id, effect.category, effect.shortHint });
    }

    return approved;
}

} // namespace kantus
