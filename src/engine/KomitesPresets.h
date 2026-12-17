#pragma once

#include <juce_core/juce_core.h>

/** Komites Live presets: the players Doc picks from (New Tracks tile in L2, kantus.live.create).

    The starting list is the roster's rank-1 rows (report 84; MusicCoCa heard the instrument it
    was asked for), minus the ones Doc's ear found weak (organ, Wurlitzer, piano, acoustic
    guitar, crunch guitar, arp, steel pan, strings, choir). His ear decides the final list. */
namespace kantus::komites {

struct KomitesPreset {
    const char* id;     ///< stable id, saved in projects
    const char* family; ///< "Bass", "Drums", "Percussion", "Keys", "Guitar", "Horns", "Synth", "Mallets", "World"
    const char* label;  ///< what the picker shows
    const char* role;   ///< "bass", "drums" or "other"
    const char* prompt; ///< the style text MusicCoCa embeds
    int styleLevels;    ///< 6 unless Doc's ear says otherwise
    float follow;       ///< cfgAudio
    float styleAmount;  ///< cfgStyle
    float variation;    ///< temperature
};

struct KomitesPresets final {
    KomitesPresets() = delete;

    static const KomitesPreset* all() noexcept;
    static int count() noexcept;
    /** Null when no preset has that id. */
    static const KomitesPreset* find (const juce::String& id) noexcept;
    /** The first preset of a role, for kantus.live.create {role} without a preset. */
    static const KomitesPreset* firstForRole (const juce::String& role) noexcept;
    /** The first preset of a family ("Bass", "Drums", "Keys", "Guitar", ...). */
    static const KomitesPreset* firstForFamily (const juce::String& family) noexcept;
    static juce::StringArray families();
};

} // namespace kantus::komites
