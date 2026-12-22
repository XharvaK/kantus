#pragma once

#include <juce_core/juce_core.h>

#include <vector>

/** The sounds a Magenta player can have (New Track, a player's Sound button, kantus.live.create).

    Three kinds. Ours start from words, and are the ones Doc's ear kept. Magenta's own come from the
    a2a plugin of its makers: 12 style tokens each, taken from recordings, so they need no words to be
    read. And the ones saved here, from any player ("Save as my sound"). */
namespace kantus::komites {

struct KomitesPreset {
    juce::String id;     ///< stable id, saved in projects
    juce::String family; ///< "Bass", "Drums", "Keys", ..., "Mine" for a saved one
    juce::String label;  ///< what the picker shows
    juce::String role;   ///< "bass", "drums", "other", or some of them with + between
    juce::String prompt; ///< the style text MusicCoCa embeds; with tokens, only the words to show
    int styleLevels = 6; ///< 6 unless Doc's ear says otherwise
    float follow = 0.6f;       ///< cfgAudio
    float styleAmount = 1.4f;  ///< cfgStyle
    float variation = 1.0f;    ///< temperature
    juce::Array<int> tokens;   ///< 12 of them, or none: then the words make the sound
    bool own = false;          ///< saved by the user; it brings its three amounts along

    bool isMagentas() const noexcept { return ! own && ! tokens.isEmpty(); }
};

struct KomitesPresets final {
    KomitesPresets() = delete;

    /** Every built-in one, ours first. */
    static const KomitesPreset* all() noexcept;
    static int count() noexcept;
    /** Built in or saved. Null when no sound has that id. Message thread. */
    static const KomitesPreset* find (const juce::String& id) noexcept;
    /** The first preset of a role, for kantus.live.create {role} without a preset. */
    static const KomitesPreset* firstForRole (const juce::String& role) noexcept;
    /** The first preset of a family ("Bass", "Drums", "Keys", "Guitar", ...). */
    static const KomitesPreset* firstForFamily (const juce::String& family) noexcept;
    static juce::StringArray families();
    /** The sound whose name is said in the words, or null: "a dreamy music box" is Dreamy Music Box. */
    static const KomitesPreset* named (const juce::String& words);
    /** The sound with that id or exactly that name, however it is written, or null. */
    static const KomitesPreset* byIdOrName (const juce::String& idOrName);

    //==============================================================================================
    // Saved ones, newest first. They live in one file beside the other settings. Message thread.
    static std::vector<const KomitesPreset*> own();
    /** Saves it under a new id, which it returns; empty when the file could not be written. */
    static juce::String save (KomitesPreset sound);
    static bool rename (const juce::String& id, const juce::String& name);
    static bool remove (const juce::String& id);
    /** Reads the file again; tests move the settings folder. */
    static void reloadOwn();
};

} // namespace kantus::komites
