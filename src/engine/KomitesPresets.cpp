#include "engine/KomitesPresets.h"

namespace kantus::komites {

namespace {

// id, family, label, role, prompt, styleLevels, follow, styleAmount, variation
constexpr KomitesPreset kPresets[] = {
    { "bass_electric",   "Bass",       "Electric Bass",       "bass",  "electric bass guitar, fingerstyle",     6, 0.6f, 1.4f, 1.0f },
    { "bass_slap",       "Bass",       "Slap Bass",           "bass",  "slap bass guitar, funky",               6, 0.6f, 1.4f, 1.0f },
    { "bass_upright",    "Bass",       "Upright Bass",        "bass",  "jazz upright double bass, walking",     6, 0.6f, 1.4f, 1.0f },
    { "bass_synth",      "Bass",       "Synth Bass",          "bass",  "analog synth bass",                     6, 0.6f, 1.4f, 1.0f },

    { "drums_acoustic",  "Drums",      "Acoustic Kit",        "drums", "natural acoustic drum kit",             6, 0.6f, 1.4f, 1.0f },
    { "drums_funk",      "Drums",      "Funk Kit",            "drums", "tight funk drum kit",                   6, 0.6f, 1.4f, 1.0f },
    { "drums_boombap",   "Drums",      "Boom Bap",            "drums", "boom bap hip hop drums",                6, 0.6f, 1.4f, 1.0f },
    { "drums_machine",   "Drums",      "Drum Machine",        "drums", "electronic drum machine, house",        6, 0.6f, 1.4f, 1.0f },

    { "perc_latin",      "Percussion", "Congas and Bongos",   "drums", "latin percussion, congas and bongos",   6, 0.6f, 1.4f, 1.0f },
    { "perc_darbuka",    "Percussion", "Darbuka",             "drums", "darbuka, middle eastern percussion",    6, 0.6f, 1.4f, 1.0f },
    { "perc_tabla",      "Percussion", "Tabla",               "drums", "tabla, indian percussion",              6, 0.6f, 1.4f, 1.0f },

    { "keys_rhodes",     "Keys",       "Rhodes",              "other", "rhodes electric piano",                 6, 0.6f, 1.4f, 1.0f },
    { "keys_clav",       "Keys",       "Clavinet",            "other", "funky clavinet",                        6, 0.6f, 1.4f, 1.0f },

    { "gtr_clean",       "Guitar",     "Clean Guitar",        "other", "clean electric guitar",                 6, 0.6f, 1.4f, 1.0f },
    { "gtr_funk",        "Guitar",     "Funk Guitar",         "other", "clean funk electric guitar",            6, 0.6f, 1.4f, 1.0f },
    { "gtr_jazz",        "Guitar",     "Jazz Guitar",         "other", "jazz hollow body guitar",               6, 0.6f, 1.4f, 1.0f },

    { "orch_brass",      "Horns",      "Brass Section",       "other", "brass section",                         6, 0.6f, 1.4f, 1.0f },
    { "horn_sax",        "Horns",      "Tenor Sax",           "other", "tenor saxophone",                       6, 0.6f, 1.4f, 1.0f },
    { "wind_flute",      "Horns",      "Flute",               "other", "flute",                                 6, 0.6f, 1.4f, 1.0f },

    { "syn_lead",        "Synth",      "Synth Lead",          "other", "synth lead",                            6, 0.6f, 1.4f, 1.0f },
    { "keys_pad",        "Synth",      "Synth Pad",           "other", "warm synth pad",                        6, 0.6f, 1.4f, 1.0f },

    { "mal_vibes",       "Mallets",    "Vibraphone",          "other", "vibraphone",                            6, 0.6f, 1.4f, 1.0f },

    { "world_oud",       "World",      "Oud",                 "other", "oud",                                   6, 0.6f, 1.4f, 1.0f },
    { "world_saz",       "World",      "Baglama Saz",         "other", "baglama saz, turkish folk",             6, 0.6f, 1.4f, 1.0f },
    { "world_kanun",     "World",      "Kanun",               "other", "kanun zither",                          6, 0.6f, 1.4f, 1.0f },
    { "world_ney",       "World",      "Ney",                 "other", "ney flute",                             6, 0.6f, 1.4f, 1.0f },
    { "world_accordion", "World",      "Balkan Accordion",    "other", "balkan accordion",                      6, 0.6f, 1.4f, 1.0f },
    { "world_clarinet",  "World",      "Balkan Clarinet",     "other", "balkan clarinet",                       6, 0.6f, 1.4f, 1.0f },
    { "world_sitar",     "World",      "Sitar",               "other", "sitar",                                 6, 0.6f, 1.4f, 1.0f },
    { "world_kora",      "World",      "Kora",                "other", "kora",                                  6, 0.6f, 1.4f, 1.0f },
};

} // namespace

const KomitesPreset* KomitesPresets::all() noexcept { return kPresets; }

int KomitesPresets::count() noexcept { return (int) (sizeof (kPresets) / sizeof (kPresets[0])); }

const KomitesPreset* KomitesPresets::find (const juce::String& id) noexcept
{
    for (const auto& p : kPresets)
        if (id == p.id)
            return &p;

    return nullptr;
}

const KomitesPreset* KomitesPresets::firstForRole (const juce::String& role) noexcept
{
    for (const auto& p : kPresets)
        if (role == p.role)
            return &p;

    return nullptr;
}

const KomitesPreset* KomitesPresets::firstForFamily (const juce::String& family) noexcept
{
    for (const auto& p : kPresets)
        if (family == p.family)
            return &p;

    return nullptr;
}

juce::StringArray KomitesPresets::families()
{
    juce::StringArray out;

    for (const auto& p : kPresets)
        out.addIfNotAlreadyThere (p.family);

    return out;
}

} // namespace kantus::komites
