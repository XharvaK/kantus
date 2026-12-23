#include "engine/GeneralMidi.h"

#include "dsp/SoundFontLoader.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/DrumMachineKitController.h"
#include "engine/PatchLibrary.h"

#include <array>
#include <map>

namespace kantus {
namespace {

/** The sounds of General MIDI, and the patch of Kantus's own that plays each. With a "~" the patch
    is only a relative, used where the General MIDI bank isn't installed. */
struct GmSound {
    const char* name;
    const char* patch;
};

const std::array<GmSound, 128>& gmSounds()
{
    static const std::array<GmSound, 128> all { {
        { "Grand Piano", "ap.studio_grand" }, { "Bright Piano", "ap.bright_pop_piano" }, { "Electric Grand", "~ap.bright_pop_piano" }, { "Honky-Tonk Piano", "ap.upright_tack_piano" },
        { "Electric Piano", "ep.classic_suitcase_rhodes" }, { "FM Electric Piano", "ep.fm_crystal_ep" }, { "Harpsichord", "~org.funky_clavinet" }, { "Clavinet", "org.funky_clavinet" },
        { "Celesta", "~syn.fm_bell_lead" }, { "Glockenspiel", "~syn.fm_bell_lead" }, { "Music Box", "~syn.fm_bell_lead" }, { "Vibraphone", "~syn.fm_bell_lead" },
        { "Marimba", "~syn.arp_glass_pluck" }, { "Xylophone", "~syn.arp_glass_pluck" }, { "Tubular Bells", "~syn.fm_bell_lead" }, { "Dulcimer", "~gtr.acoustic_steel_fingerpick" },
        { "Organ", "org.gospel_b3_tonewheel" }, { "Percussive Organ", "org.jazz_percussive_organ" }, { "Rock Organ", "org.phased_soul_organ" }, { "Church Organ", "org.warm_cathedral_organ" },
        { "Reed Organ", "~org.indie_combo_organ" }, { "Accordion", "~org.indie_combo_organ" }, { "Harmonica", "~org.indie_combo_organ" }, { "Bandoneon", "~org.indie_combo_organ" },
        { "Nylon Guitar", "gtr.intimate_nylon_guitar" }, { "Steel Guitar", "gtr.acoustic_steel_fingerpick" }, { "Jazz Guitar", "gtr.warm_jazz_archtop" }, { "Clean Guitar", "gtr.clean_chorus_twin" },
        { "Muted Guitar", "~gtr.indie_jangle_rhythm" }, { "Overdriven Guitar", "gtr.edge_of_breakup_crunch" }, { "Distorted Guitar", "gtr.lead_sustain_stack" }, { "Guitar Harmonics", "~gtr.dotted_eighth_ambient_clean" },
        { "Upright Bass", "bass.warm_upright_acoustic" }, { "Fingered Bass", "bass.fingered_studio_p_bass" }, { "Picked Bass", "bass.picked_indie_rock_bass" }, { "Fretless Bass", "bass.fretless_chorus_bass" },
        { "Slap Bass", "~bass.fingered_studio_p_bass" }, { "Slap Bass", "~bass.fingered_studio_p_bass" }, { "Synth Bass", "bass.funky_synth_boogie_bass" }, { "Round Synth Bass", "syn.sub_round_bass" },
        { "Violin", "~str.intimate_chamber_strings" }, { "Viola", "~str.intimate_chamber_strings" }, { "Cello", "str.warm_cello_section" }, { "Double Bass", "~str.warm_cello_section" },
        { "Tremolo Strings", "~str.studio_string_ensemble" }, { "Pizzicato Strings", "str.pizzicato_plucks" }, { "Harp", "~gtr.intimate_nylon_guitar" }, { "Timpani", "~str.pizzicato_plucks" },
        { "Strings", "str.studio_string_ensemble" }, { "Slow Strings", "str.cinematic_swell_strings" }, { "Synth Strings", "str.hybrid_synth_strings" }, { "Synth Strings", "str.hybrid_synth_strings" },
        { "Choir", "~syn.glass_pad" }, { "Voices", "~syn.glass_pad" }, { "Synth Voice", "~syn.glass_pad" }, { "Orchestra Hit", "~brass.eighties_synth_brass" },
        { "Trumpet", "~brass.warm_flugelhorn" }, { "Trombone", "~brass.orchestral_french_horns" }, { "Tuba", "~brass.orchestral_french_horns" }, { "Muted Trumpet", "~brass.warm_flugelhorn" },
        { "French Horns", "brass.orchestral_french_horns" }, { "Brass", "brass.soul_section_horns" }, { "Synth Brass", "brass.eighties_synth_brass" }, { "Synth Brass", "brass.eighties_synth_brass" },
        { "Soprano Sax", "~brass.tenor_saxophone" }, { "Alto Sax", "~brass.tenor_saxophone" }, { "Tenor Sax", "brass.tenor_saxophone" }, { "Baritone Sax", "~brass.tenor_saxophone" },
        { "Oboe", "~brass.mellow_concert_flute" }, { "English Horn", "~brass.mellow_concert_flute" }, { "Bassoon", "~brass.tenor_saxophone" }, { "Clarinet", "~brass.mellow_concert_flute" },
        { "Piccolo", "~brass.mellow_concert_flute" }, { "Flute", "brass.mellow_concert_flute" }, { "Recorder", "~brass.mellow_concert_flute" }, { "Pan Flute", "~brass.mellow_concert_flute" },
        { "Blown Bottle", "~brass.mellow_concert_flute" }, { "Shakuhachi", "~brass.mellow_concert_flute" }, { "Whistle", "~brass.mellow_concert_flute" }, { "Ocarina", "~brass.mellow_concert_flute" },
        { "Synth Lead", "syn.mono_lead" }, { "Synth Lead", "syn.mono_lead" }, { "Soft Lead", "syn.soft_solo_lead" }, { "Soft Lead", "syn.soft_solo_lead" },
        { "Synth Lead", "syn.retro_sync_lead" }, { "Voice Lead", "~syn.soft_solo_lead" }, { "Synth Lead", "syn.retro_sync_lead" }, { "Bass and Lead", "syn.mono_lead" },
        { "Glass Pad", "syn.glass_pad" }, { "Warm Pad", "syn.analog_warm_pad" }, { "Synth Pad", "syn.juno_chorus_pad" }, { "Choir Pad", "~syn.glass_pad" },
        { "Bowed Pad", "~syn.glass_pad" }, { "Metallic Pad", "~syn.glass_pad" }, { "Halo Pad", "~syn.cinematic_swell_pad" }, { "Sweeping Pad", "syn.cinematic_swell_pad" },
        { "Rain", "~syn.glass_pad" }, { "Soundtrack", "~syn.cinematic_swell_pad" }, { "Crystal", "~syn.fm_bell_lead" }, { "Atmosphere", "~syn.glass_pad" },
        { "Brightness", "~syn.glass_pad" }, { "Goblins", "~syn.cinematic_swell_pad" }, { "Echoes", "~syn.glass_pad" }, { "Sci-Fi", "~syn.cinematic_swell_pad" },
        { "Sitar", "~gtr.acoustic_steel_fingerpick" }, { "Banjo", "~gtr.acoustic_steel_fingerpick" }, { "Shamisen", "~gtr.intimate_nylon_guitar" }, { "Koto", "~gtr.intimate_nylon_guitar" },
        { "Kalimba", "~syn.arp_glass_pluck" }, { "Bagpipe", "~org.indie_combo_organ" }, { "Fiddle", "~str.intimate_chamber_strings" }, { "Shanai", "~brass.tenor_saxophone" },
        { "Bells", "~syn.fm_bell_lead" }, { "Agogo", "~syn.arp_glass_pluck" }, { "Steel Drums", "~syn.arp_glass_pluck" }, { "Woodblock", "~syn.arp_glass_pluck" },
        { "Taiko", "~str.pizzicato_plucks" }, { "Toms", "~str.pizzicato_plucks" }, { "Synth Drum", "~str.pizzicato_plucks" }, { "Reversed Cymbal", "~syn.cinematic_swell_pad" },
        { "Fret Noise", "~gtr.acoustic_steel_fingerpick" }, { "Breath", "~brass.mellow_concert_flute" }, { "Seashore", "~syn.cinematic_swell_pad" }, { "Birds", "~brass.mellow_concert_flute" },
        { "Telephone", "~syn.fm_bell_lead" }, { "Helicopter", "~syn.cinematic_swell_pad" }, { "Applause", "~syn.cinematic_swell_pad" }, { "Gunshot", "~str.pizzicato_plucks" },
    } };
    return all;
}

/** The built-in presets of the starter instrument, in their order. The fourth is a drum kit. */
constexpr std::array<int, 14> kPresetPrograms { 4, 0, 89, 0, 33, 4, 16, 7, 90, 62, 38, 24, 48, 61 };
constexpr int kDrumPreset = 3;

/** Patches no program asks for by itself. */
const std::map<juce::String, int>& otherPatches()
{
    static const std::map<juce::String, int> all {
        { "ap.ambient_shimmer_piano", 0 }, { "ap.intimate_felt_piano", 0 }, { "ap.warm_ballad_grand", 0 },
        { "bass.808_sub_glide", 39 }, { "bass.muted_soul_p_bass", 33 }, { "bass.reese_sub_bass", 39 },
        { "brass.warm_flugelhorn", 56 },
        { "ep.chorus_dyno_rhodes", 4 }, { "ep.driven_blues_wurli", 4 }, { "ep.lo_fi_tape_keys", 4 },
        { "ep.neo_soul_9th_chord_keys", 4 }, { "ep.neo_soul_tremolo_keys", 4 }, { "ep.warm_wurlitzer_200a", 4 },
        { "gtr.dotted_eighth_ambient_clean", 27 }, { "gtr.indie_jangle_rhythm", 27 },
        { "org.indie_combo_organ", 18 },
        { "str.intimate_chamber_strings", 48 },
        { "syn.arp_glass_pluck", 98 }, { "syn.arp_neo_soul", 81 }, { "syn.arp_night_drive", 81 }, { "syn.arp_octave_pulse", 81 },
        { "syn.boogie_synth_bass", 38 }, { "syn.fm_bass", 38 }, { "syn.fm_bell_lead", 98 }, { "syn.reese_bass", 39 },
        { "drum.brush_ballad_kit", 40 }, { "drum.ethan_brushed_snare", 40 }, { "drum.swirly_brush_kit", 40 },
        { "drum.heavy_rock_kit_red_zeppelin", 16 }, { "edrum.classic_analog_808", 25 },
    };
    return all;
}

struct Words {
    int upTo; ///< the last program these are for
    const char* words;
};

/** Up to 7 the pianos, up to 15 the mallets, and so on. Pianos, organs, strings and choirs are what
    Magenta plays worst, so they get a neighbour. */
constexpr Words kWords[] {
    { 6, "rhodes electric piano" }, { 7, "funky clavinet" }, { 15, "vibraphone" }, { 20, "rhodes electric piano" }, { 23, "balkan accordion" },
    { 25, "folk acoustic guitar" }, { 26, "jazz hollow body guitar" }, { 28, "clean electric guitar" }, { 31, "electric rock guitars" },
    { 32, "jazz upright double bass" }, { 33, "electric bass guitar, fingerstyle" }, { 34, "picked bass guitar, post-punk" },
    { 35, "singing fretless bass, fusion" }, { 37, "slap bass guitar, funky" }, { 39, "analog synth bass" }, { 41, "solo violin, expressive" },
    { 43, "bowed strings, long and resonant" }, { 47, "rhodes electric piano" }, { 55, "warm synth pad" }, { 59, "muted jazz trumpet, solo" },
    { 63, "brass section" }, { 67, "tenor saxophone, solo melody" }, { 71, "balkan clarinet" }, { 79, "flute" }, { 87, "synth lead" },
    { 103, "warm synth pad" }, { 104, "sitar" }, { 106, "folk acoustic guitar" }, { 107, "kanun zither" }, { 109, "clean electric guitar" },
    { 110, "solo violin, expressive" }, { 111, "balkan clarinet" }, { 114, "vibraphone" },
};

} // namespace

juce::String GeneralMidi::wordsForMagenta(int program, bool chords)
{
    // One voice can't play a chord.
    const auto isOneVoice = [](int number) { return number == 40 || number == 41 || (number >= 56 && number <= 59) || (number >= 64 && number <= 79) || number >= 110; };
    if (juce::isPositiveAndBelow(program, 128) && ! (chords && isOneVoice(program)))
        for (const auto& words : kWords)
            if (program <= words.upTo)
                return words.words;
    return chords ? "rhodes electric piano" : "tenor saxophone, solo melody";
}

juce::String GeneralMidi::nameOf(int program)
{
    return juce::isPositiveAndBelow(program, 128) ? juce::String(gmSounds()[static_cast<std::size_t>(program)].name) : juce::String("Instrument");
}

GeneralMidi::Patch GeneralMidi::patchFor(int program)
{
    if (! juce::isPositiveAndBelow(program, 128))
        return {};
    const juce::String patch = gmSounds()[static_cast<std::size_t>(program)].patch;
    return { patch.trimCharactersAtStart("~"), ! patch.startsWith("~") };
}

GeneralMidi::Sound GeneralMidi::of(const PatchInfo& patch)
{
    Sound sound;
    sound.drums = patch.category.contains("Drum Kit") || patch.subcategory.contains("Drum Kit");

    if (const auto other = otherPatches().find(patch.id); other != otherPatches().end())
        sound.program = other->second;
    else if (sound.drums)
        sound.program = patch.category.startsWith("Electronic") ? 24 : 0;
    else
        for (int program = 0; program < 128 && sound.program < 0; ++program)
            if (patch.id == gmSounds()[static_cast<std::size_t>(program)].patch)
                sound.program = program;

    // One the user saved says no more than its group, which is under "User".
    static const std::map<juce::String, int> groups {
        { "Acoustic Pianos", 0 }, { "Electric Pianos", 4 }, { "Organs and Clavinets", 16 }, { "Guitars", 27 }, { "Bass", 33 },
        { "Strings and Orchestral", 48 }, { "Brass and Winds", 61 }, { "Synthesizer", 81 },
    };
    if (sound.program < 0)
        if (const auto group = groups.find(patch.category == "User" ? patch.subcategory : patch.category); group != groups.end())
            sound.program = group->second;
    return sound;
}

GeneralMidi::Sound GeneralMidi::of(te::AudioTrack& track)
{
    if (DrumMachineKitController::findKitForTrack(track) != nullptr)
        return { true, -1 };

    const auto* starter = track.pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
    if (starter != nullptr)
        if (const auto [file, index] = starter->getChosenSf2Preset(); index >= 0)
            for (const auto& preset : soundfont::readPresetInfo(file))
                if (preset.index == index)
                    return { preset.bank == 128, juce::jlimit(0, 127, preset.program) };

    if (const auto* patch = PatchLibrary::shared().findPatch(PatchLibrary::soundOnTrack(track)))
        return of(*patch);

    if (starter != nullptr && ! starter->isSfzLoaded() && ! starter->isBankLoading())
        if (const int preset = starter->getPreset(); juce::isPositiveAndBelow(preset, static_cast<int>(kPresetPrograms.size())))
            return { preset == kDrumPreset, kPresetPrograms[static_cast<std::size_t>(preset)] };
    return {};
}

} // namespace kantus
