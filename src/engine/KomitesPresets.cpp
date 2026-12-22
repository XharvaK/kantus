#include "engine/KomitesPresets.h"

#include "engine/AppPaths.h"

#include <algorithm>
#include <memory>

namespace kantus::komites {

namespace {

struct Row {
    const char *id, *family, *label, *role, *prompt;
    int tokens[12] {};
};

// Ours. id, family, label, role, prompt
constexpr Row kOurs[] = {
    { "bass_electric",   "Bass",       "Electric Bass",       "bass",  "electric bass guitar, fingerstyle" },
    { "bass_slap",       "Bass",       "Slap Bass",           "bass",  "slap bass guitar, funky" },
    { "bass_upright",    "Bass",       "Upright Bass",        "bass",  "jazz upright double bass, walking" },
    { "bass_synth",      "Bass",       "Synth Bass",          "bass",  "analog synth bass" },
    { "drums_acoustic",  "Drums",      "Acoustic Kit",        "drums", "natural acoustic drum kit" },
    { "drums_funk",      "Drums",      "Funk Kit",            "drums", "tight funk drum kit" },
    { "drums_boombap",   "Drums",      "Boom Bap",            "drums", "boom bap hip hop drums" },
    { "drums_machine",   "Drums",      "Drum Machine",        "drums", "electronic drum machine, house" },
    { "perc_latin",      "Percussion", "Congas and Bongos",   "drums", "latin percussion, congas and bongos" },
    { "perc_darbuka",    "Percussion", "Darbuka",             "drums", "darbuka, middle eastern percussion" },
    { "perc_tabla",      "Percussion", "Tabla",               "drums", "tabla, indian percussion" },
    { "keys_rhodes",     "Keys",       "Rhodes",              "other", "rhodes electric piano" },
    { "keys_clav",       "Keys",       "Clavinet",            "other", "funky clavinet" },
    { "gtr_clean",       "Guitar",     "Clean Guitar",        "other", "clean electric guitar" },
    { "gtr_funk",        "Guitar",     "Funk Guitar",         "other", "clean funk electric guitar" },
    { "gtr_jazz",        "Guitar",     "Jazz Guitar",         "other", "jazz hollow body guitar" },
    { "orch_brass",      "Horns",      "Brass Section",       "other", "brass section" },
    { "horn_sax",        "Horns",      "Tenor Sax",           "other", "tenor saxophone" },
    { "wind_flute",      "Horns",      "Flute",               "other", "flute" },
    { "syn_lead",        "Synth",      "Synth Lead",          "other", "synth lead" },
    { "keys_pad",        "Synth",      "Synth Pad",           "other", "warm synth pad" },
    { "mal_vibes",       "Mallets",    "Vibraphone",          "other", "vibraphone" },
    { "world_oud",       "World",      "Oud",                 "other", "oud" },
    { "world_saz",       "World",      "Baglama Saz",         "other", "baglama saz, turkish folk" },
    { "world_kanun",     "World",      "Kanun",               "other", "kanun zither" },
    { "world_ney",       "World",      "Ney",                 "other", "ney flute" },
    { "world_accordion", "World",      "Balkan Accordion",    "other", "balkan accordion" },
    { "world_clarinet",  "World",      "Balkan Clarinet",     "other", "balkan clarinet" },
    { "world_sitar",     "World",      "Sitar",               "other", "sitar" },
    { "world_kora",      "World",      "Kora",                "other", "kora" },
};

// Magenta's own: names, parts and tokens from examples/hello_a2a/presets/presets.json of
// github.com/magenta/magenta-realtime, Copyright 2026 Google LLC, Apache License 2.0. The words are ours.
constexpr Row kMagentas[] = {
    { "bass_tumbao", "Bass", "Plucked Upright", "bass", "plucked upright bass, son cubano",
      { 710, 258, 106, 365, 910, 697, 504, 984, 935, 508, 952, 588 } },
    { "bass_fretless", "Bass", "Fretless Fusion Bass", "bass", "singing fretless bass, fusion",
      { 745, 427, 4, 698, 584, 418, 923, 230, 41, 298, 253, 752 } },
    { "bass_acid", "Bass", "303 Acid Bass", "bass", "squelchy 303 acid bass",
      { 824, 110, 284, 30, 240, 305, 981, 936, 504, 365, 487, 502 } },
    { "bass_analog", "Bass", "Pulsing Analog Bass", "bass", "pulsing analog bass, melodic techno",
      { 92, 110, 50, 880, 291, 672, 513, 936, 5, 511, 240, 481 } },
    { "bass_picked", "Bass", "Picked Post-Punk Bass", "bass", "picked bass guitar, post-punk",
      { 978, 610, 132, 502, 910, 418, 127, 517, 801, 969, 117, 27 } },
    { "bass_numetal", "Bass", "Nu Metal Slap Bass", "bass", "hard slap bass, nu metal",
      { 935, 295, 5, 326, 910, 886, 373, 910, 279, 925, 330, 459 } },
    { "drums_rock", "Drums", "Basic Rock Kit", "drums", "plain rock drum kit",
      { 532, 157, 462, 376, 107, 947, 356, 916, 425, 223, 478, 770 } },
    { "drums_tightfunk", "Drums", "Tight Funk Kit", "drums", "tight dry funk drum kit",
      { 1023, 799, 649, 376, 870, 947, 503, 429, 425, 985, 685, 416 } },
    { "drums_gated", "Drums", "Gated 80s Drum Machine", "drums", "80s drum machine, gated snare",
      { 77, 430, 109, 1001, 954, 646, 196, 175, 857, 676, 685, 736 } },
    { "perc_djembe", "Percussion", "Djembe and Dunun", "drums", "djembe and dunun, west african",
      { 8, 45, 266, 815, 28, 390, 649, 141, 180, 667, 150, 154 } },
    { "perc_cajon", "Percussion", "Cajon", "drums", "cajon, peruvian lando",
      { 194, 144, 991, 863, 816, 847, 776, 176, 364, 705, 798, 720 } },
    { "rhythm_funk", "Bass and drums", "70s Funk", "bass+drums", "70s funk bass and drums",
      { 646, 985, 132, 124, 52, 557, 547, 429, 43, 708, 685, 7 } },
    { "rhythm_synthwave", "Bass and drums", "Outrun Synthwave Pulse", "bass+drums", "synthwave bass and drum machine",
      { 77, 541, 888, 526, 370, 89, 305, 623, 857, 774, 637, 736 } },
    { "rhythm_la", "Bass and drums", "Los Angeles", "bass+drums", "west coast beat, bass and drums",
      { 579, 752, 284, 324, 669, 180, 227, 123, 416, 796, 49, 416 } },
    { "rhythm_lucky", "Bass and drums", "Lucky Groove", "bass+drums", "easy groove, bass and drums",
      { 629, 398, 511, 315, 370, 180, 396, 279, 622, 187, 506, 416 } },
    { "rhythm_zouk", "Bass and drums", "Zouk Bass and Kit", "bass+drums", "zouk and kompa bass and drums",
      { 637, 421, 330, 942, 436, 585, 252, 715, 699, 502, 423, 246 } },
    { "rhythm_swing", "Bass and drums", "Swinging Rhythm Section", "bass+drums", "swinging upright bass and drums",
      { 818, 748, 714, 320, 875, 391, 397, 448, 33, 516, 644, 194 } },
    { "rhythm_blues", "Bass and drums", "Half-Time Blues Pocket", "bass+drums", "half-time blues bass and drums",
      { 114, 22, 618, 365, 755, 885, 373, 429, 61, 499, 493, 13 } },
    { "rhythm_neon", "Bass and drums", "Neon Monsoon", "bass+drums", "electronic bass and drums, rainy neon",
      { 249, 197, 328, 448, 884, 89, 495, 688, 447, 293, 728, 210 } },
    { "gtr_folk", "Guitar", "Folksy Acoustic Guitar", "other", "folk acoustic guitar",
      { 722, 270, 219, 3, 507, 614, 784, 45, 788, 744, 253, 695 } },
    { "gtr_rock", "Guitar", "Rock Guitars", "other", "electric rock guitars",
      { 650, 420, 525, 839, 74, 974, 876, 759, 923, 93, 736, 170 } },
    { "band_powerchords", "Guitar", "Crunchy Power Chords", "drums+other", "crunchy power chords with drums",
      { 541, 442, 582, 464, 609, 804, 444, 444, 274, 350, 77, 791 } },
    { "band_lofi_gtr", "Guitar", "Hazy Lo-Fi Guitar", "drums+other", "hazy lo-fi guitar with drums",
      { 62, 367, 918, 983, 390, 694, 894, 671, 887, 537, 486, 946 } },
    { "orch_overture", "Horns", "Grand Overture", "bass+other", "epic orchestra",
      { 780, 89, 558, 648, 100, 536, 674, 592, 586, 799, 804, 263 } },
    { "orch_violin", "Horns", "Melancholic Violin and Bass", "bass+other", "sad violin with bass",
      { 657, 496, 656, 3, 965, 603, 781, 8, 210, 936, 281, 310 } },
    { "mal_musicbox", "Mallets", "Dreamy Music Box", "other", "dreamy music box",
      { 581, 175, 853, 86, 863, 42, 275, 392, 803, 716, 988, 412 } },
    { "band_jig", "World", "Jig Fiddle and Drum", "drums+other", "irish fiddle and bodhran, a jig",
      { 664, 413, 222, 469, 924, 506, 842, 716, 396, 23, 903, 278 } },
    { "band_indiedisco", "Whole band", "Indie Disco Guitar", "bass+drums+other", "indie disco band, choppy guitar",
      { 660, 903, 231, 1018, 1020, 342, 95, 610, 253, 774, 56, 818 } },
    { "band_chillhop", "Whole band", "Rainy Day Chillhop", "bass+drums+other", "chillhop, rainy day",
      { 377, 469, 918, 587, 1009, 109, 731, 488, 436, 88, 850, 946 } },
    { "band_bossa", "Whole band", "Mellow Bossa Lounge", "bass+drums+other", "mellow bossa nova lounge",
      { 178, 735, 330, 725, 451, 483, 645, 712, 715, 874, 519, 337 } },
    { "band_techno", "Whole band", "Progressive Techno", "bass+drums+other", "progressive techno",
      { 339, 431, 746, 929, 381, 30, 962, 340, 298, 238, 955, 970 } },
    { "band_soul", "Whole band", "Midnight Wurlitzer Soul", "bass+drums+other", "late soul band, wurlitzer",
      { 968, 367, 918, 468, 390, 572, 527, 671, 436, 88, 486, 946 } },
    { "band_deephouse", "Whole band", "Late-Night Deep House", "bass+drums+other", "deep house, late night",
      { 881, 198, 195, 191, 240, 708, 227, 223, 548, 855, 506, 296 } },
    { "band_citypop", "Whole band", "Pastel City Pop", "bass+drums+other", "japanese city pop",
      { 951, 699, 806, 315, 954, 751, 920, 844, 319, 668, 162, 630 } },
    { "bass_dawning", "Textures", "Dawning", "bass", "slow deep swells, like a sunrise",
      { 287, 928, 168, 529, 292, 466, 298, 408, 120, 706, 176, 281 } },
    { "tex_rain", "Textures", "Gentle Rain", "other", "soft falling notes, like rain",
      { 449, 609, 645, 915, 863, 266, 217, 957, 68, 181, 276, 360 } },
    { "tex_bow", "Textures", "Resonant Bow", "bass+other", "bowed strings, long and resonant",
      { 99, 758, 610, 566, 209, 782, 67, 604, 378, 135, 695, 799 } },
    { "tex_hypernormal", "Textures", "Hypernormal", "", "strange shifting texture",
      { 733, 369, 99, 569, 445, 745, 321, 165, 353, 307, 314, 822 } },
    { "tex_gliding", "Textures", "Strung Out", "other", "gliding strings",
      { 828, 713, 169, 389, 186, 466, 188, 795, 342, 887, 647, 377 } },
    { "tex_pipes", "Textures", "Pipes", "bass+other", "airy pipes",
      { 966, 563, 358, 290, 862, 803, 160, 589, 700, 800, 12, 732 } },
    { "tex_radio", "Textures", "Radiophonic", "other", "old radio lab electronics",
      { 49, 1004, 531, 961, 34, 414, 127, 643, 713, 800, 921, 949 } },
    { "tex_rom", "Textures", "ROM", "bass+drums+other", "early digital synth sounds",
      { 223, 838, 440, 984, 735, 532, 652, 48, 88, 781, 848, 949 } },
    { "tex_transcend", "Textures", "Transcendence", "other", "slow glowing chords",
      { 988, 1004, 463, 786, 89, 601, 448, 667, 13, 495, 491, 502 } },
    { "tex_angelus", "Textures", "Angelus", "other", "choir-like glow",
      { 744, 686, 538, 855, 298, 242, 148, 816, 316, 712, 653, 62 } },
};

/** The plugin plays its sounds with all 12 levels of the style. */
constexpr int kMagentasLevels = 12;

const std::vector<KomitesPreset>& builtIn()
{
    static const auto presets = []
    {
        std::vector<KomitesPreset> made;

        for (const auto& row : kOurs)
            made.push_back ({ row.id, row.family, row.label, row.role, row.prompt });

        for (const auto& row : kMagentas)
        {
            KomitesPreset preset { row.id, row.family, row.label, row.role, row.prompt };
            preset.styleLevels = kMagentasLevels;
            preset.tokens = juce::Array<int> (row.tokens, 12);
            made.push_back (std::move (preset));
        }

        return made;
    }();

    return presets;
}

//==================================================================================================
juce::File ownFile() { return AppPaths::roamingDir().getChildFile ("Magenta sounds.json"); }

/** Each stays where it is in memory while others come and go. */
struct OwnSounds {
    std::vector<std::unique_ptr<KomitesPreset>> sounds;
    bool read = false;

    void load()
    {
        if (std::exchange (read, true))
            return;

        sounds.clear();
        const auto file = juce::JSON::parse (ownFile());

        if (const auto* list = file.getProperty ("sounds", {}).getArray())
        {
            for (const auto& item : *list)
            {
                auto sound = std::make_unique<KomitesPreset>();
                sound->id = item.getProperty ("id", {}).toString();
                sound->family = "Mine";
                sound->label = item.getProperty ("name", {}).toString();
                sound->role = item.getProperty ("part", {}).toString();
                sound->prompt = item.getProperty ("words", {}).toString();
                sound->styleLevels = juce::jlimit (1, 12, (int) item.getProperty ("levels", 6));
                sound->follow = juce::jlimit (0.0f, 3.0f, (float) item.getProperty ("follow", 0.6));
                sound->styleAmount = juce::jlimit (0.0f, 4.0f, (float) item.getProperty ("style", 1.4));
                sound->variation = juce::jlimit (0.6f, 1.4f, (float) item.getProperty ("variation", 1.0));
                sound->own = true;

                if (const auto* tokens = item.getProperty ("tokens", {}).getArray(); tokens != nullptr && tokens->size() == 12)
                    for (const auto& token : *tokens)
                        sound->tokens.add (juce::jlimit (0, 1023, (int) token));

                if (sound->id.isNotEmpty() && sound->label.isNotEmpty())
                    sounds.push_back (std::move (sound));
            }
        }
    }

    bool store() const
    {
        juce::Array<juce::var> list;

        for (const auto& sound : sounds)
        {
            juce::DynamicObject::Ptr item = new juce::DynamicObject();
            item->setProperty ("id", sound->id);
            item->setProperty ("name", sound->label);
            item->setProperty ("part", sound->role);
            item->setProperty ("words", sound->prompt);
            item->setProperty ("levels", sound->styleLevels);
            item->setProperty ("follow", sound->follow);
            item->setProperty ("style", sound->styleAmount);
            item->setProperty ("variation", sound->variation);

            if (! sound->tokens.isEmpty())
            {
                juce::Array<juce::var> tokens;

                for (const auto token : sound->tokens)
                    tokens.add (token);

                item->setProperty ("tokens", tokens);
            }

            list.add (item.get());
        }

        juce::DynamicObject::Ptr file = new juce::DynamicObject();
        file->setProperty ("version", 1);
        file->setProperty ("sounds", list);
        return ownFile().getParentDirectory().createDirectory().wasOk()
               && ownFile().replaceWithText (juce::JSON::toString (file.get()));
    }

    auto at (const juce::String& id)
    {
        return std::find_if (sounds.begin(), sounds.end(), [&id] (const auto& sound) { return sound->id == id; });
    }
};

OwnSounds& ownSounds()
{
    static OwnSounds sounds;
    sounds.load();
    return sounds;
}

} // namespace

const KomitesPreset* KomitesPresets::all() noexcept { return builtIn().data(); }

int KomitesPresets::count() noexcept { return (int) builtIn().size(); }

const KomitesPreset* KomitesPresets::find (const juce::String& id) noexcept
{
    if (id.isEmpty())
        return nullptr;

    for (const auto& p : builtIn())
        if (id == p.id)
            return &p;

    auto& mine = ownSounds();
    const auto found = mine.at (id);
    return found != mine.sounds.end() ? found->get() : nullptr;
}

const KomitesPreset* KomitesPresets::firstForRole (const juce::String& role) noexcept
{
    for (const auto& p : builtIn())
        if (role == p.role)
            return &p;

    return nullptr;
}

const KomitesPreset* KomitesPresets::firstForFamily (const juce::String& family) noexcept
{
    for (const auto& p : builtIn())
        if (family == p.family)
            return &p;

    return nullptr;
}

juce::StringArray KomitesPresets::families()
{
    juce::StringArray out;

    for (const auto& p : builtIn())
        out.addIfNotAlreadyThere (p.family);

    return out;
}

/** A name as it is compared: small letters, no signs, one space around every word. */
static juce::String plain (const juce::String& text)
{
    auto words = juce::StringArray::fromTokens (text.toLowerCase().replaceCharacters ("-,.", "   "), true);
    words.removeEmptyStrings();
    return " " + words.joinIntoString (" ") + " ";
}

const KomitesPreset* KomitesPresets::byIdOrName (const juce::String& idOrName)
{
    if (const auto* preset = find (idOrName))
        return preset;

    const auto* preset = named (idOrName);
    return preset != nullptr && plain (preset->label) == plain (idOrName) ? preset : nullptr;
}

const KomitesPreset* KomitesPresets::named (const juce::String& words)
{
    const auto said = plain (words);
    const KomitesPreset* best = nullptr;
    const auto look = [&] (const KomitesPreset& preset)
    {
        // The longest name wins, and a saved one over a built-in one of the same length.
        if (said.contains (plain (preset.label))
            && (best == nullptr || preset.label.length() > best->label.length()))
            best = &preset;
    };

    for (const auto* preset : own())
        look (*preset);

    for (const auto& preset : builtIn())
        look (preset);

    return best;
}

//==================================================================================================
std::vector<const KomitesPreset*> KomitesPresets::own()
{
    std::vector<const KomitesPreset*> list;

    for (const auto& sound : ownSounds().sounds)
        list.push_back (sound.get());

    return list;
}

juce::String KomitesPresets::save (KomitesPreset sound)
{
    sound.id = "own_" + juce::Uuid().toString();
    sound.family = "Mine";
    sound.own = true;

    auto& mine = ownSounds();
    mine.sounds.insert (mine.sounds.begin(), std::make_unique<KomitesPreset> (sound));

    if (mine.store())
        return sound.id;

    mine.sounds.erase (mine.sounds.begin());
    return {};
}

bool KomitesPresets::rename (const juce::String& id, const juce::String& name)
{
    auto& mine = ownSounds();
    const auto found = mine.at (id);

    if (found == mine.sounds.end() || name.trim().isEmpty())
        return false;

    const auto before = std::exchange ((*found)->label, name.trim());

    if (mine.store())
        return true;

    (*found)->label = before;
    return false;
}

bool KomitesPresets::remove (const juce::String& id)
{
    auto& mine = ownSounds();
    const auto found = mine.at (id);

    if (found == mine.sounds.end())
        return false;

    const auto place = found - mine.sounds.begin();
    auto taken = std::move (*found);
    mine.sounds.erase (found);

    if (mine.store())
        return true;

    mine.sounds.insert (mine.sounds.begin() + place, std::move (taken));
    return false;
}

void KomitesPresets::reloadOwn()
{
    ownSounds().read = false;
}

} // namespace kantus::komites
