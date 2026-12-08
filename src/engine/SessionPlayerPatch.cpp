#include "engine/SessionPlayerPatch.h"

#include "dsp/MidiFxPlugins.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/BassGenerator.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumMap.h"
#include "engine/ExemplaLibrary.h"
#include "engine/GrooveStats.h"
#include "engine/GuitarGenerator.h"
#include "engine/HornsGenerator.h"
#include "engine/KeysGenerator.h"
#include "engine/PatchLibrary.h"
#include "engine/PercussionGenerator.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/StringsGenerator.h"
#include "engine/SynthPlayerGenerator.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <tuple>
#include <vector>

namespace kantus {

namespace {

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(juce::Identifier(name), value);
}

juce::var prop(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(juce::Identifier(name));

    return {};
}

bool hasProp(const juce::var& object, const char* name)
{
    auto* dynamicObject = object.getDynamicObject();
    return dynamicObject != nullptr && dynamicObject->hasProperty(juce::Identifier(name));
}

/** A new object with the same properties, so callers never mutate their own request. */
juce::var objectCopy(const juce::var& source)
{
    auto result = makeObject();

    if (auto* from = source.getDynamicObject())
        for (const auto& p : from->getProperties())
            result.getDynamicObject()->setProperty(p.name, p.value);

    return result;
}

/** Files under a folder that match a wildcard, sorted by path so every run picks the same one. */
std::vector<juce::File> sortedFiles(const juce::File& directory, const juce::String& pattern)
{
    std::vector<juce::File> files;

    if (! directory.isDirectory())
        return files;

    for (const auto& file : directory.findChildFiles(juce::File::findFiles, true, pattern))
        files.push_back(file);

    std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) {
        return a.getFullPathName() < b.getFullPathName();
    });

    return files;
}

juce::File firstFile(const juce::File& directory, const juce::String& pattern,
                     const std::function<bool(const juce::File&)>& accept)
{
    for (const auto& file : sortedFiles(directory, pattern))
        if (accept(file))
            return file;

    return {};
}

struct Candidate
{
    enum class Kind { sfz, sf2, builtIn };

    Kind kind = Kind::builtIn;
    juce::File file;
    int bank = -1;
    int program = -1;
    int builtInPreset = -1;
    juce::String drumMap;
};

Candidate sfzCandidate(const juce::File& file, const juce::String& drumMap)
{
    Candidate c;
    c.kind = Candidate::Kind::sfz;
    c.file = file;
    c.drumMap = drumMap;
    return c;
}

Candidate sf2Candidate(const juce::File& file, int bank, int program, const juce::String& drumMap)
{
    Candidate c;
    c.kind = Candidate::Kind::sf2;
    c.file = file;
    c.bank = bank;
    c.program = program;
    c.drumMap = drumMap;
    return c;
}

Candidate builtInCandidate(int preset, const juce::String& drumMap)
{
    Candidate c;
    c.kind = Candidate::Kind::builtIn;
    c.builtInPreset = preset;
    c.drumMap = drumMap;
    return c;
}

/** The built-in keys preset for a General MIDI program: electric piano and organ, pads, else acoustic. */
int builtInKeysPresetFor(int program)
{
    if (program >= 4 && program <= 23)
        return 0;
    if (program >= 88 && program <= 95)
        return 2;
    return 1;
}

juce::File firstExistingFile (std::initializer_list<juce::File> files)
{
    for (const auto& file : files)
        if (file.existsAsFile())
            return file;

    return {};
}

/** Style key normalization matching DrummerGenerator: lower case alphanumerics only. */
juce::String styleKeyNormalised(const juce::String& style)
{
    auto key = style.trim().toLowerCase();
    key.retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789");
    return key;
}

/** N6 / K1: the default level of a player lane's track, in dB. Four lanes peaking near -4 dBFS each sum past 0 dBFS
    on a full chorus, so each lane starts this far down. */
constexpr float kPlayerLaneDefaultDb = -5.0f;

PatchLibrary& sharedPatchLibrary()
{
    static PatchLibrary instance;
    return instance;
}

bool isTrackUtilityPlugin(const te::Plugin& plugin)
{
    return dynamic_cast<const te::VolumeAndPanPlugin*>(&plugin) != nullptr
           || dynamic_cast<const te::LevelMeterPlugin*>(&plugin) != nullptr
           || dynamic_cast<const te::AuxSendPlugin*>(&plugin) != nullptr;
}

bool trackHasCustomUserFx(const te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList) {
        if (plugin == nullptr || isTrackUtilityPlugin(*plugin))
            continue;
        if (dynamic_cast<StarterInstrumentPlugin*>(plugin) != nullptr)
            continue;
        if (static_cast<bool>(plugin->state.getProperty("kantusSessionPatchFx", false)))
            continue;
        return true;
    }
    return false;
}

/** A session player writes every note itself, so a patch's note-making MIDI FX (the arpeggiator and
    the chord trigger) would re-arpeggiate or re-voice what the player wrote. They are left out by FX
    type, whatever the patch id (N6d). Other MIDI FX stay. */
PatchInfo withoutNoteMakingMidiFx(const PatchInfo& patch)
{
    PatchInfo copy = patch;
    auto& fx = copy.midiFx;

    fx.erase(std::remove_if(fx.begin(), fx.end(), [](const PatchFx& entry) {
                 return entry.xmlType.equalsIgnoreCase(KantusArpeggiatorPlugin::xmlTypeName)
                        || entry.xmlType.equalsIgnoreCase(KantusChordTriggerPlugin::xmlTypeName);
             }),
             fx.end());
    return copy;
}

void markSessionPatchPlugins(te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList) {
        if (plugin == nullptr)
            continue;
        if (dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) != nullptr
            || dynamic_cast<const te::LevelMeterPlugin*>(plugin) != nullptr)
            continue;
        plugin->state.setProperty("kantusSessionPatchFx", true, nullptr);
    }
}

juce::String drumMapForCuratedPatch(const juce::String& patchId, const juce::String& style)
{
    if (patchId.startsWith("edrum."))
        return "808";
    if (patchId == "drum.swirly_brush_kit")
        return "swirly";
    if (patchId == "drum.heavy_rock_kit_red_zeppelin"
        || patchId == "drum.studio_tight_kit_black_pearl"
        || patchId == "drum.indie_punched_kit")
        return "avl";
    if (patchId == "drum.open_room_kit_salamander")
        return "salamander";
    if (patchId == "drum.dry_vintage_soul_kit"
        || patchId == "drum.ethan_brushed_snare"
        || patchId == "drum.brush_ballad_kit")
        return "gm";
    return SessionPlayerPatch::drummerKitMapForStyle(style);
}

/** The order the sound choice tries, from the spec of the Session Players.
    The canonical layout is SFZ/<Category>/<Library>/<Library>.sfz. The old fetcher layout
    (Pianos/..., Drums/...) is still tried so an existing Owner install keeps working. */
std::vector<Candidate> candidatesFor(const juce::String& type, const juce::String& style,
                                     const juce::File& root, int gmProgram)
{
    std::vector<Candidate> list;
    const auto sfzRoot = root.getChildFile("SFZ");
    const auto sf2Root = root.getChildFile("SF2");
    const auto drums = sfzRoot.getChildFile("Drums");
    const auto bassDir = sfzRoot.getChildFile("Bass");
    const auto epDir = sfzRoot.getChildFile("ElectricPianos");
    const auto gmSfzDir = sfzRoot.getChildFile("GM").getChildFile("DiscordGM").getChildFile("Discord GM").getChildFile("Melodic");
    const auto legacyDrums = root.getChildFile("Drums");
    const auto soundFont = firstFile(root.getChildFile("GM"), "GeneralUser-GS.sf2",
                                     [](const juce::File&) { return true; });
    const auto styleKey = styleKeyNormalised(style);

    if (type == "drummer") {
        // A3-05: the electronic styles all take the analog drum machine kit first.
        if (DrummerGenerator::isElectronicStyle (style) || styleKey == "electronic" || styleKey == "hiphop") {
            list.push_back(sfzCandidate(firstExistingFile({
                                            drums.getChildFile("TR808_Fischer").getChildFile("TR808.sfz"),
                                            drums.getChildFile("TR808").getChildFile("TR808.sfz"),
                                            legacyDrums.getChildFile("TR808_Fischer").getChildFile("sfz-tr808-fischer").getChildFile("TR808.sfz")
                                        }),
                                        "808"));
        } else if (styleKey == "jazz") {
            list.push_back(sfzCandidate(drums.getChildFile("SwirlyDrums").getChildFile("Programs").getChildFile("Basic_kit.sfz"),
                                        "swirly"));
            list.push_back(sf2Candidate(sf2Root.getChildFile("Drums").getChildFile("EthanWinerBrushedSnare").getChildFile("snare_brushed.sf2"),
                                        0, 0, "gm"));
            list.push_back(sfzCandidate(firstExistingFile({
                                            drums.getChildFile("BlackPearl").getChildFile("BlackPearl.sfz"),
                                            legacyDrums.getChildFile("AVLDrumkits").getChildFile("BLACK_PEARL_2023_repack").getChildFile("Black_Pearl_2023_repack.sfz")
                                        }),
                                        "avl"));
        } else if (styleKey == "soul" || styleKey == "funk" || styleKey == "neosoul" || styleKey == "rnb" || styleKey == "motown") {
            list.push_back(sfzCandidate(drums.getChildFile("Virtuosity").getChildFile("Programs").getChildFile("01-basic-kit.sfz"),
                                        "gm"));
            list.push_back(sfzCandidate(firstExistingFile({
                                            drums.getChildFile("BlackPearl").getChildFile("BlackPearl.sfz"),
                                            legacyDrums.getChildFile("AVLDrumkits").getChildFile("BLACK_PEARL_2023_repack").getChildFile("Black_Pearl_2023_repack.sfz")
                                        }),
                                        "avl"));
        } else if (styleKey == "indie" || styleKey == "latin" || styleKey == "afrobeat" || styleKey == "disco" || styleKey == "reggae") {
            list.push_back(sfzCandidate(drums.getChildFile("NakedDrums").getChildFile("Wilkinson Audio")
                                            .getChildFile("Naked Drums").getChildFile("Stereo").getChildFile("Naked Drums.sfz"),
                                        "avl"));
            list.push_back(sfzCandidate(firstExistingFile({
                                            drums.getChildFile("BlackPearl").getChildFile("BlackPearl.sfz"),
                                            legacyDrums.getChildFile("AVLDrumkits").getChildFile("BLACK_PEARL_2023_repack").getChildFile("Black_Pearl_2023_repack.sfz")
                                        }),
                                        "avl"));
        } else {
            const bool redZeppelin = styleKey == "rock" || styleKey == "punk" || styleKey == "metal"
                                     || styleKey == "doommetal" || styleKey == "deathmetal"
                                     || styleKey == "blues" || styleKey == "shuffle";
            list.push_back(sfzCandidate(firstExistingFile({
                                            drums.getChildFile(redZeppelin ? "RedZeppelin" : "BlackPearl")
                                                 .getChildFile(redZeppelin ? "RedZeppelin.sfz" : "BlackPearl.sfz"),
                                            legacyDrums.getChildFile("AVLDrumkits")
                                                 .getChildFile(redZeppelin ? "RED_ZEPPELIN_2023_repack" : "BLACK_PEARL_2023_repack")
                                                 .getChildFile(redZeppelin ? "Red_Zeppelin_2023_repack.sfz" : "Black_Pearl_2023_repack.sfz")
                                        }),
                                        "avl"));
        }

        list.push_back(sfzCandidate(firstExistingFile({
                                        drums.getChildFile("SalamanderDrumKit").getChildFile("SalamanderDrumKit.sfz"),
                                        firstFile(legacyDrums.getChildFile("SalamanderDrumkit"), "*.sfz",
                                                  [](const juce::File&) { return true; })
                                    }),
                                    "salamander"));
        list.push_back(sf2Candidate(soundFont, 128, 0, "gm"));
        list.push_back(builtInCandidate(3, "gm"));
        return list;
    }

    if (type == "bass") {
        if (gmProgram == 32) {
            list.push_back(sfzCandidate(bassDir.getChildFile("DoubleBass").getChildFile("d_smolken_rubner_bass_pizz.sfz"), ""));
        } else if (gmProgram >= 33 && gmProgram <= 37) {
            list.push_back(sfzCandidate(firstExistingFile({
                                            bassDir.getChildFile("BlackAndBlueBasses").getChildFile("Programs").getChildFile("05-darkblack_pluck.sfz"),
                                            bassDir.getChildFile("BlackAndBlueBasses").getChildFile("Programs").getChildFile("01-darkblack_keysw.sfz")
                                        }),
                                        ""));
        }
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        const int fallbackPreset = (gmProgram == 38 || gmProgram == 39) ? 10 : 4;
        list.push_back(builtInCandidate(fallbackPreset, ""));
        return list;
    }

    if (type == "synth") {
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        // Program 38 is the Sub Synth Bass, 89 the Analog Synth Pad, everything else a lead.
        const int preset = gmProgram == 38 ? 10 : (gmProgram == 89 ? 2 : 8);
        list.push_back(builtInCandidate(preset, ""));
        return list;
    }

    if (type == "percussion") {
        list.push_back(sf2Candidate(soundFont, 128, 0, ""));
        list.push_back(builtInCandidate(3, ""));
        return list;
    }

    if (type == "guitar") {
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        list.push_back(builtInCandidate(1, ""));
        return list;
    }

    if (type == "strings") {
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        list.push_back(builtInCandidate(2, ""));
        return list;
    }

    if (type == "horns") {
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        list.push_back(builtInCandidate(5, ""));
        return list;
    }

    // keys
    if (gmProgram >= 0 && gmProgram <= 3) {
        const auto pianos = sfzRoot.getChildFile("AcousticPianos");
        const auto legacyPianos = root.getChildFile("Pianos");
        const auto anySfz = [](const juce::File&) { return true; };
        list.push_back(sfzCandidate(firstExistingFile({
                                        pianos.getChildFile("SalamanderGrandPiano").getChildFile("SalamanderGrandPiano-V3.sfz"),
                                        firstFile(legacyPianos.getChildFile("SalamanderGrandPiano"), "*.sfz", anySfz)
                                    }),
                                    ""));
        list.push_back(sfzCandidate(pianos.getChildFile("OsirisPiano").getChildFile("Programs").getChildFile("01-natural.sfz"), ""));
        list.push_back(sfzCandidate(firstExistingFile({
                                        pianos.getChildFile("SplendidGrandPiano").getChildFile("SplendidGrandPiano.sfz"),
                                        firstFile(legacyPianos.getChildFile("SplendidGrandPiano"), "*.sfz", anySfz)
                                    }),
                                    ""));
    } else if (gmProgram == 4 || gmProgram == 5) {
        list.push_back(sfzCandidate(epDir.getChildFile("jRhodes3d").getChildFile("jRhodes3d-st.sfz"), ""));
        list.push_back(sfzCandidate(epDir.getChildFile("GregSullivanEPianos").getChildFile("Wurlitzer EP200").getChildFile("Wurlitzer EP200.sfz"), ""));
    } else if (gmProgram == 7) {
        list.push_back(sfzCandidate(gmSfzDir.getChildFile("008-Clavinet.sfz"), ""));
    } else if (gmProgram >= 16 && gmProgram <= 20) {
        list.push_back(sfzCandidate(gmSfzDir.getChildFile("017-Drawbar Organ.sfz"), ""));
    }

    list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
    list.push_back(builtInCandidate(builtInKeysPresetFor(gmProgram), ""));
    return list;
}

/** Adds a Starter Instrument without an undo transaction of its own (PluginHostManager opens one),
    so the track, the instrument and the region share one undo step. */
te::Plugin::Ptr insertStarterSilently(te::AudioTrack& track)
{
    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, StarterInstrumentPlugin::xmlTypeName);
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);

    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();
    auto inserted = track.pluginList.insertPlugin(plugin->state, 0);

    if (inserted == nullptr || ! track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

const std::vector<juce::String>& playerTypeIds()
{
    static const std::vector<juce::String> ids { "drummer", "bass", "keys" };
    return ids;
}

juce::StringArray allowedParamKeys(const juce::String& type, juce::StringArray& controlKeys)
{
    juce::StringArray keys;
    const auto described = PlayerController::describeParams(type);

    if (auto* list = prop(described, "params").getArray())
        for (const auto& entry : *list)
            keys.add(prop(entry, "name").toString());

    if (auto* list = prop(described, "controlKeys").getArray())
        for (const auto& entry : *list)
            controlKeys.add(entry.toString());

    return keys;
}

// Validation accepts hidden styles too, so saved projects that name one still load.
juce::StringArray styleIdsOf(const juce::String& type)
{
    return PlayerController::knownStyleIds(type);
}

struct GenreSpec
{
    const char* name;
    const char* drummer;
    const char* bass;
    const char* keys;
    double swing;            // negative leaves swing to the style default
    bool swingSixteenths;
    bool hidden = false;     // left out of genre listings when true; findGenre still accepts it
};

const std::vector<GenreSpec>& genreTable()
{
    static const std::vector<GenreSpec> table {
        { "rock",       "rock",       "rockFinger",    "blockChords",  -1.0, false },
        { "pop",        "pop",        "popModern",     "popStabs",     -1.0, false },
        { "funk",       "funk",       "funkSlap",      "funkClav",     -1.0, false },
        { "soul",       "soul",       "motownSoul",    "rhodesGroove", -1.0, false },
        { "motown",     "soul",       "motownSoul",    "rhodesGroove", -1.0, false },
        { "gospel",     "gospel",     "motownSoul",    "gospelSoul",   -1.0, false },
        { "neosoul",    "soul",       "motownSoul",    "rhodesGroove",  0.35, true },
        { "hiphop",     "hiphop",     "synth808",      "rhodesGroove",  0.35, true },
        { "jazz",       "jazz",       "uprightJazz",   "jazzComp",     -1.0, false },
        { "ballad",     "ballad",     "balladSustain", "balladPiano",  -1.0, false },
        { "reggae",     "reggae",     "reggaeOneDrop", "reggaeSkank",  -1.0, false },
        { "latin",      "latin",      "latinTumbao",   "latinMontuno", -1.0, false },
        { "disco",      "disco",      "discoOctave",   "popStabs",     -1.0, false },
        { "country",    "country",    "countryTwoBeat","brokenChords", -1.0, false },
        { "indie",      "rock",       "indiePick",     "brokenChords", -1.0, false },
        { "electronic", "electronic", "synth808",      "synthPad",     -1.0, false },
        { "afrobeat",   "afrobeat",   "funkSlap",      "funkClav",     -1.0, false },
        { "punk",       "punk",       "indiePick",     "popStabs",     -1.0, false },
        { "turkishpop", "turkishpop", "turkishPop",    "turkishPop",   -1.0, false, false },
    };
    return table;
}

const GenreSpec* findGenre(const juce::String& name)
{
    for (const auto& genre : genreTable())
        if (name == genre.name)
            return &genre;

    return nullptr;
}

juce::String styleForGenre(const GenreSpec& genre, const juce::String& type)
{
    if (type == "drummer") return genre.drummer;
    if (type == "bass") return genre.bass;
    if (type == "percussion") {
        const juce::String gName(genre.name);
        if (gName == "latin" || gName == "reggae") return "latinConga";
        if (gName == "afrobeat") return "africanTimeline";
        if (gName == "turkishpop" || gName == "ballad") return "worldDarbuka";
        if (gName == "country") return "celticBodhran";
        return "shakerTambourine";
    }
    if (type == "guitar") {
        const juce::String gName(genre.name);
        if (gName == "funk" || gName == "disco" || gName == "afrobeat") return "cleanFunk";
        if (gName == "jazz") return "jazzArchtop";
        if (gName == "rock" || gName == "punk") return "rockPower";
        if (gName == "latin") return "nylonBossa";
        if (gName == "indie") return "indieArp";
        return "acousticStrum";
    }
    if (type == "strings") {
        const juce::String gName(genre.name);
        if (gName == "jazz" || gName == "ballad" || gName == "country") return "chamberQuartet";
        if (gName == "electronic" || gName == "disco") return "pizzicatoBed";
        return "popStringPad";
    }
    if (type == "horns") {
        const juce::String gName(genre.name);
        if (gName == "funk" || gName == "disco" || gName == "afrobeat") return "funkStabs";
        if (gName == "jazz") return "jazzBigBand";
        if (gName == "latin") return "latinBrass";
        return "soulSection";
    }
    if (type == "synth") {
        const juce::String gName(genre.name);
        if (gName == "electronic") return "padPulses";
        if (gName == "hiphop" || gName == "disco") return "pump";
        return "arpUp";
    }
    return genre.keys;
}

} // namespace

//==============================================================================
juce::var PlayerPatchResult::toVar() const
{
    auto object = makeObject();
    setProp(object, "kind", kind);
    setProp(object, "name", name);
    setProp(object, "path", path);
    setProp(object, "bank", bank);
    setProp(object, "program", program);
    setProp(object, "builtInPreset", builtInPreset);
    setProp(object, "drumMap", drumMap);
    setProp(object, "loading", loading);
    return object;
}

juce::File SessionPlayerPatch::contentRoot()
{
    const auto documents = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                               .getChildFile("Kantus")
                               .getChildFile("Content");

    if (documents.isDirectory())
        return documents;

    return juce::File::getSpecialLocation(juce::File::userHomeDirectory)
        .getChildFile("Documents")
        .getChildFile("Kantus")
        .getChildFile("Content");
}

juce::String SessionPlayerPatch::normaliseType(const juce::String& raw)
{
    const auto type = raw.trim().toLowerCase();

    if (type == "keyboard" || type == "piano")
        return "keys";
    if (type == "drums" || type == "drum")
        return "drummer";
    if (type == "synth" || type == "synth player" || type == "synthplayer" || type == "synth-player")
        return "synth";
    if (type == "perc" || type == "percussion" || type == "percussionist")
        return "percussion";
    if (type == "gtr" || type == "guitar" || type == "guitarist")
        return "guitar";
    if (type == "string" || type == "strings")
        return "strings";
    if (type == "horn" || type == "horns" || type == "brass")
        return "horns";

    return type;
}

juce::String SessionPlayerPatch::displayName(const juce::String& type)
{
    if (type == "percussion") return "Percussion Player";
    if (type == "bass") return "Bass Player";
    if (type == "keys") return "Keyboard Player";
    if (type == "guitar") return "Guitar Player";
    if (type == "synth") return "Synth Player";
    if (type == "strings") return "Strings Player";
    if (type == "horns") return "Horns Player";
    return "Drummer";
}

juce::String SessionPlayerPatch::shortName(const juce::String& type)
{
    if (type == "percussion") return "Percussion";
    if (type == "bass") return "Bass";
    if (type == "keys") return "Keys";
    if (type == "guitar") return "Guitar";
    if (type == "synth") return "Synth";
    if (type == "strings") return "Strings";
    if (type == "horns") return "Horns";
    return "Drummer";
}

juce::String SessionPlayerPatch::defaultStyle(const juce::String& type)
{
    if (type == "percussion") return "latinConga";
    if (type == "bass") return "rockFinger";
    if (type == "keys") return "blockChords";
    if (type == "guitar") return "acousticStrum";
    if (type == "synth") return "arpUp";
    if (type == "strings") return "popStringPad";
    if (type == "horns") return "soulSection";
    return "rock";
}

//==============================================================================
namespace {

struct DrummerKitSpec
{
    const char* style;
    const char* patchId;
    const char* drumMap;
};

// A3-05 (R20 section 10): the electronic kit patch each mapped style plays on. The kit
// patches are resources/patches/10_Electronic_Drum_Kit/<patchId>.kpatch, and their padMap
// must match the DrumMap named here (the A3-05 self-test checks every entry).
const DrummerKitSpec kDrummerKitSpecs[] = {
    { "trap",         "edrum.classic_analog_808", "808" },
    { "house",        "edrum.crisp_house_kit",    "808" },
    { "ukgarage",     "edrum.crisp_house_kit",    "808" },
    { "garage",       "edrum.crisp_house_kit",    "808" },
    { "techno",       "edrum.electro_crunch_kit", "808" },
    { "electro",      "edrum.electro_crunch_kit", "808" },
    { "lofi",         "edrum.lo_fi_dust_beat_kit","808" },
    { "minimal",      "edrum.minimal_deep_kit",   "808" },
    { "boombap",      "edrum.punchy_boom_bap_kit","808" },
    { "drumandbass",  "edrum.electro_crunch_kit", "808" },
    { "dnb",          "edrum.electro_crunch_kit", "808" },
};

/** Style keys ignore case, spaces and hyphens: "boom bap", "Boom-Bap" and "boombap". */
juce::String styleKeyOf (const juce::String& style)
{
    auto key = style.trim().toLowerCase();
    key.retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");
    return key;
}

const DrummerKitSpec* drummerKitSpecFor (const juce::String& style)
{
    const auto key = styleKeyOf (style);

    for (const auto& spec : kDrummerKitSpecs)
        if (key == spec.style)
            return &spec;

    return nullptr;
}

} // namespace

juce::String SessionPlayerPatch::drummerKitPatchForStyle (const juce::String& style)
{
    if (const auto* spec = drummerKitSpecFor (style))
        return spec->patchId;

    return {};
}

juce::String SessionPlayerPatch::drummerKitMapForStyle (const juce::String& style)
{
    if (const auto* spec = drummerKitSpecFor (style))
        return spec->drumMap;

    return {};
}

juce::StringArray SessionPlayerPatch::drummerKitMissingPieces (const juce::String& style)
{
    const auto* spec = drummerKitSpecFor (style);

    if (spec == nullptr)
        return {};

    return drummerMissingPiecesOnMap (style, spec->drumMap);
}

juce::StringArray SessionPlayerPatch::drummerMissingPiecesOnMap (const juce::String& style, const juce::String& drumMapId)
{
    // The style's own notes, with every layer on, checked against the map after the
    // documented DrumMap fallbacks. A piece that still cannot play is reported here, so the
    // writer's droppedForKit count has a name.
    DrummerRequest request;
    request.style = styleKeyOf (style);
    request.bars = 2;
    request.complexity = 0.75;
    request.intensity = 0.6;
    request.ghostAmount = 0.5;
    request.fills = 0.0;
    request.humanize = 0.0;
    request.seed = 99;

    const auto notes = DrummerGenerator::generate (request);
    const auto gm = DrumMap::generalMidi();
    const auto kit = DrumMap::byId (drumMapId);
    juce::StringArray missing;

    for (const auto& note : notes)
    {
        if (note.articulation == "cc4")
            continue;

        const auto piece = gm.pieceFor (note.pitch);

        if (piece != DrumPiece::other && ! kit.hasPiece (piece))
            missing.addIfNotAlreadyThere (drumPieceId (piece));
    }

    return missing;
}

//==============================================================================
juce::String SessionPlayerPatch::validateParams(const juce::String& rawType, const juce::var& params)
{
    const auto type = normaliseType(rawType);

    if (! PlayerController::isKnownType(type))
        return "unknown player type '" + rawType + "'; types: drummer, percussion, bass, keys, guitar, synth, strings, horns";

    if (params.isVoid() || params.isUndefined())
        return {};

    auto* object = params.getDynamicObject();

    if (object == nullptr)
        return "params must be an object";

    juce::StringArray controlKeys;
    const auto allowed = allowedParamKeys(type, controlKeys);

    for (const auto& p : object->getProperties()) {
        const auto key = p.name.toString();

        if (controlKeys.contains(key))
            continue;

        if (! allowed.contains(key))
            return "unknown key '" + key + "' for a " + type + " region; allowed: " + allowed.joinIntoString(", ");
    }

    if (hasProp(params, "style")) {
        const auto style = prop(params, "style").toString();
        const auto styles = styleIdsOf(type);
        const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(type);
        const bool knownExempla = exemplaInst.isNotEmpty() && ExemplaLibrary::shared().hasStyle(exemplaInst, style);

        if (! styles.contains(style) && ! knownExempla)
            return "unknown " + type + " style '" + style + "'; styles: " + styles.joinIntoString(", ");
    }

    if (hasProp(params, "chordSource")) {
        const auto source = prop(params, "chordSource").toString();

        if (source != "global" && source != "region")
            return "chordSource must be global or region";
    }

    if (hasProp(params, "drumMap") && ! DrumMap::ids().contains(prop(params, "drumMap").toString()))
        return "unknown drumMap; maps: " + DrumMap::ids().joinIntoString(", ");

    if (hasProp(params, "engine")) {
        const auto engine = prop(params, "engine").toString();

        if (engine != "auto" && engine != "groove" && engine != "rules")
            return "engine must be auto, groove or rules";
    }

    if (const auto valueProblem = PlayerController::validateParamValues(type, params); valueProblem.isNotEmpty())
        return valueProblem;

    return {};
}

namespace {

/** W1-SND: one row of the curated patch table. The style is a real style id that
    PlayerController::knownStyleIds lists, hidden ids included. */
struct CuratedPatchRow
{
    const char* type;
    const char* style;
    const char* patchId;
};

const CuratedPatchRow kCuratedPatchRows[] = {
    { "drummer", "rock", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "pop", "drum.studio_tight_kit_black_pearl" },
    { "drummer", "funk", "drum.dry_vintage_soul_kit" },
    { "drummer", "jazz", "drum.swirly_brush_kit" },
    { "drummer", "ballad", "drum.brush_ballad_kit" },
    { "drummer", "punk", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "electronic", "edrum.electro_crunch_kit" },
    { "drummer", "soul", "drum.dry_vintage_soul_kit" },
    { "drummer", "hiphop", "edrum.punchy_boom_bap_kit" },
    { "drummer", "latin", "drum.indie_punched_kit" },
    { "drummer", "reggae", "drum.indie_punched_kit" },
    { "drummer", "afrobeat", "drum.indie_punched_kit" },
    { "drummer", "disco", "drum.indie_punched_kit" },
    { "drummer", "country", "drum.studio_tight_kit_black_pearl" },
    { "drummer", "gospel", "drum.dry_vintage_soul_kit" },
    { "drummer", "blues", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "shuffle", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "halftimerock", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "motown", "drum.dry_vintage_soul_kit" },
    { "drummer", "neosoul", "drum.dry_vintage_soul_kit" },
    { "drummer", "bossa", "drum.swirly_brush_kit" },
    { "drummer", "samba", "drum.indie_punched_kit" },
    { "drummer", "turkishpop", "drum.studio_tight_kit_black_pearl" },
    { "drummer", "house", "edrum.crisp_house_kit" },
    { "drummer", "techno", "edrum.electro_crunch_kit" },
    { "drummer", "trap", "edrum.classic_analog_808" },
    { "drummer", "boombap", "edrum.punchy_boom_bap_kit" },
    { "drummer", "ukgarage", "edrum.crisp_house_kit" },
    { "drummer", "drumandbass", "edrum.electro_crunch_kit" },
    { "drummer", "electro", "edrum.electro_crunch_kit" },
    { "drummer", "lofi", "edrum.lo_fi_dust_beat_kit" },
    { "drummer", "minimal", "edrum.minimal_deep_kit" },
    { "drummer", "balkan", "drum.studio_tight_kit_black_pearl" },
    { "drummer", "doomMetal", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "deathMetal", "drum.heavy_rock_kit_red_zeppelin" },
    { "drummer", "triphop", "edrum.lo_fi_dust_beat_kit" },
    { "drummer", "idm", "edrum.electro_crunch_kit" },
    { "drummer", "celtic", "drum.studio_tight_kit_black_pearl" },
    { "drummer", "nordic", "drum.studio_tight_kit_black_pearl" },
    { "drummer", "germanic", "drum.studio_tight_kit_black_pearl" },
    { "bass", "rockFinger", "bass.fingered_studio_p_bass" },
    { "bass", "indiePick", "bass.picked_indie_rock_bass" },
    { "bass", "popModern", "bass.fingered_studio_p_bass" },
    { "bass", "funkSlap", "bass.muted_soul_p_bass" },
    { "bass", "motownSoul", "bass.muted_soul_p_bass" },
    { "bass", "uprightJazz", "bass.warm_upright_acoustic" },
    { "bass", "jazzTwoFeel", "bass.warm_upright_acoustic" },
    { "bass", "discoOctave", "bass.funky_synth_boogie_bass" },
    { "bass", "synth808", "bass.808_sub_glide" },
    { "bass", "pump", "bass.808_sub_glide" },
    { "bass", "sequenced", "bass.funky_synth_boogie_bass" },
    { "bass", "neoSoul", "bass.muted_soul_p_bass" },
    { "bass", "gospel", "bass.muted_soul_p_bass" },
    { "bass", "afrobeat", "bass.muted_soul_p_bass" },
    { "bass", "balladSustain", "bass.warm_upright_acoustic" },
    { "bass", "reggaeOneDrop", "bass.muted_soul_p_bass" },
    { "bass", "countryTwoBeat", "bass.warm_upright_acoustic" },
    { "bass", "latinTumbao", "bass.warm_upright_acoustic" },
    { "bass", "turkishPop", "bass.fingered_studio_p_bass" },
    { "keys", "blockChords", "ap.bright_pop_piano" },
    { "keys", "brokenChords", "ap.warm_ballad_grand" },
    { "keys", "balladPiano", "ap.warm_ballad_grand" },
    { "keys", "popStabs", "ep.chorus_dyno_rhodes" },
    { "keys", "rhodesGroove", "ep.classic_suitcase_rhodes" },
    { "keys", "gospelSoul", "org.gospel_b3_tonewheel" },
    { "keys", "jazzComp", "ap.studio_grand" },
    { "keys", "synthPad", "syn.juno_chorus_pad" },
    { "keys", "reggaeSkank", "org.phased_soul_organ" },
    { "keys", "funkClav", "org.funky_clavinet" },
    { "keys", "latinMontuno", "ap.bright_pop_piano" },
    { "keys", "simplePad", "syn.juno_chorus_pad" },
    { "keys", "modulatedPad", "syn.analog_warm_pad" },
    { "keys", "rhythmicChords", "ep.classic_suitcase_rhodes" },
    { "keys", "neoSoulExtended", "ep.neo_soul_9th_chord_keys" },
    { "keys", "houseStabs", "ep.fm_crystal_ep" },
    { "keys", "balladArpeggios", "ap.warm_ballad_grand" },
    { "keys", "turkishPop", "ap.studio_grand" },
    { "synth", "arpUp", "syn.arp_glass_pluck" },
    { "synth", "arpDown", "syn.arp_glass_pluck" },
    { "synth", "arpUpDown", "syn.arp_glass_pluck" },
    { "synth", "arpRandom", "syn.arp_glass_pluck" },
    { "synth", "sequencedBass", "syn.boogie_synth_bass" },
    { "synth", "pump", "syn.arp_octave_pulse" },
    { "synth", "padPulses", "syn.analog_warm_pad" },
    { "percussion", "latinConga", "perc.freepats_world_percussion" },
    { "percussion", "worldDarbuka", "perc.freepats_darbuka" },
    { "percussion", "africanTimeline", "perc.freepats_world_percussion" },
    { "percussion", "balkanTapan", "perc.freepats_darbuka" },
    { "percussion", "celticBodhran", "perc.freepats_darbuka" },
    { "percussion", "shakerTambourine", "perc.freepats_world_percussion" },
    { "guitar", "acousticStrum", "gtr.acoustic_steel_fingerpick" },
    { "guitar", "fingerpick", "gtr.acoustic_steel_fingerpick" },
    { "guitar", "cleanFunk", "gtr.clean_chorus_twin" },
    { "guitar", "jazzArchtop", "gtr.warm_jazz_archtop" },
    { "guitar", "rockPower", "gtr.edge_of_breakup_crunch" },
    { "guitar", "metalPalmMute", "gtr.lead_sustain_stack" },
    { "guitar", "nylonBossa", "gtr.intimate_nylon_guitar" },
    { "guitar", "indieArp", "gtr.indie_jangle_rhythm" },
    { "strings", "chamberQuartet", "str.intimate_chamber_strings" },
    { "strings", "popStringPad", "str.studio_string_ensemble" },
    { "strings", "cinematicSwell", "str.cinematic_swell_strings" },
    { "strings", "pizzicatoBed", "str.pizzicato_plucks" },
    { "strings", "celloSolo", "str.warm_cello_section" },
    { "horns", "soulSection", "brass.soul_section_horns" },
    { "horns", "funkStabs", "brass.soul_section_horns" },
    { "horns", "jazzBigBand", "brass.tenor_saxophone" },
    { "horns", "latinBrass", "brass.soul_section_horns" },
    { "horns", "balkanBrass", "brass.warm_flugelhorn" },
};

} // namespace

// W1-SND: the curated patch each style plays on, by type and style id. Every id that
// PlayerController::knownStyleIds accepts has a row in the table.
// A style with no row keeps its type's old default: drummer drum.studio_tight_kit_black_pearl,
// bass bass.fingered_studio_p_bass, keys ap.studio_grand, synth syn.arp_glass_pluck.
//
// Acoustic piano (ap.*) is kept for the piano styles: blockChords, brokenChords, balladPiano
// and balladArpeggios. Two others are justified: jazzComp (acoustic comping) and latinMontuno
// (the bright piano is the Latin piano voice). turkishPop takes the generic keys default.
// No guitar patches.
//
// Final table:
//   Drummer:
//     rock: drum.heavy_rock_kit_red_zeppelin
//     pop: drum.studio_tight_kit_black_pearl
//     funk: drum.dry_vintage_soul_kit
//     jazz: drum.swirly_brush_kit
//     ballad: drum.brush_ballad_kit
//     punk: drum.heavy_rock_kit_red_zeppelin
//     electronic: edrum.electro_crunch_kit
//     soul: drum.dry_vintage_soul_kit
//     hiphop: edrum.punchy_boom_bap_kit
//     latin: drum.indie_punched_kit
//     reggae: drum.indie_punched_kit
//     afrobeat: drum.indie_punched_kit
//     disco: drum.indie_punched_kit
//     country: drum.studio_tight_kit_black_pearl (a dry, tight kit; the rock kit is too heavy)
//     gospel: drum.dry_vintage_soul_kit
//     blues: drum.heavy_rock_kit_red_zeppelin
//     shuffle: drum.heavy_rock_kit_red_zeppelin
//     halftimerock: drum.heavy_rock_kit_red_zeppelin
//     motown: drum.dry_vintage_soul_kit
//     neosoul: drum.dry_vintage_soul_kit
//     bossa: drum.swirly_brush_kit
//     samba: drum.indie_punched_kit
//     turkishpop: drum.studio_tight_kit_black_pearl
//     house: edrum.crisp_house_kit
//     techno: edrum.electro_crunch_kit
//     trap: edrum.classic_analog_808
//     boombap: edrum.punchy_boom_bap_kit
//     ukgarage: edrum.crisp_house_kit
//     drumandbass: edrum.electro_crunch_kit
//     electro: edrum.electro_crunch_kit
//     lofi: edrum.lo_fi_dust_beat_kit
//     minimal: edrum.minimal_deep_kit
//   Bass:
//     rockFinger: bass.fingered_studio_p_bass
//     indiePick: bass.picked_indie_rock_bass
//     popModern: bass.fingered_studio_p_bass
//     funkSlap: bass.muted_soul_p_bass
//     motownSoul: bass.muted_soul_p_bass
//     uprightJazz: bass.warm_upright_acoustic
//     jazzTwoFeel: bass.warm_upright_acoustic
//     discoOctave: bass.funky_synth_boogie_bass
//     synth808: bass.808_sub_glide
//     pump: bass.808_sub_glide
//     sequenced: bass.funky_synth_boogie_bass
//     neoSoul: bass.muted_soul_p_bass
//     gospel: bass.muted_soul_p_bass
//     afrobeat: bass.muted_soul_p_bass
//     balladSustain: bass.warm_upright_acoustic
//     reggaeOneDrop: bass.muted_soul_p_bass
//     countryTwoBeat: bass.warm_upright_acoustic
//     latinTumbao: bass.warm_upright_acoustic
//     turkishPop: bass.fingered_studio_p_bass
//   Keys:
//     blockChords: ap.bright_pop_piano
//     brokenChords: ap.warm_ballad_grand
//     balladPiano: ap.warm_ballad_grand
//     popStabs: ep.chorus_dyno_rhodes
//     rhodesGroove: ep.classic_suitcase_rhodes
//     gospelSoul: org.gospel_b3_tonewheel
//     jazzComp: ap.studio_grand
//     synthPad: syn.juno_chorus_pad
//     reggaeSkank: org.phased_soul_organ
//     funkClav: org.funky_clavinet
//     latinMontuno: ap.bright_pop_piano
//     simplePad: syn.juno_chorus_pad
//     modulatedPad: syn.analog_warm_pad
//     rhythmicChords: ep.classic_suitcase_rhodes
//     neoSoulExtended: ep.neo_soul_9th_chord_keys
//     houseStabs: ep.fm_crystal_ep
//     balladArpeggios: ap.warm_ballad_grand
//     turkishPop: ap.studio_grand
//   Synth:
//     arpUp: syn.arp_glass_pluck
//     arpDown: syn.arp_glass_pluck
//     arpUpDown: syn.arp_glass_pluck
//     arpRandom: syn.arp_glass_pluck
//     sequencedBass: syn.boogie_synth_bass
//     pump: syn.arp_octave_pulse
//     padPulses: syn.analog_warm_pad
juce::String SessionPlayerPatch::curatedPatchIdFor(const juce::String& rawType, const juce::String& rawStyle)
{
    const auto type = normaliseType(rawType);
    const auto style = rawStyle.isNotEmpty() ? rawStyle : defaultStyle(type);
    const auto key = styleKeyNormalised(style);

    for (const auto& row : kCuratedPatchRows)
        if (type == row.type && key == styleKeyNormalised(row.style))
            return row.patchId;

    if (const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(type); exemplaInst.isNotEmpty()) {
        if (const auto* card = ExemplaLibrary::shared().findStyle(exemplaInst, style)) {
            const auto genre = card->genre.toLowerCase();
            const auto cardStyle = card->style.toLowerCase();

            if (type == "drummer") {
                if (genre.contains("electronic"))
                    return "edrum.electro_crunch_kit";
                if (genre.contains("hip-hop") || genre.contains("hiphop"))
                    return "edrum.punchy_boom_bap_kit";
                if (genre.contains("metal") || genre.contains("rock") || genre.contains("punk"))
                    return "drum.heavy_rock_kit_red_zeppelin";
                if (genre.contains("jazz"))
                    return "drum.swirly_brush_kit";
                if (genre.contains("soul") || genre.contains("funk"))
                    return "drum.dry_vintage_soul_kit";
            } else if (type == "bass") {
                if (genre.contains("electronic"))
                    return "bass.funky_synth_boogie_bass";
                if (genre.contains("metal") || genre.contains("rock") || genre.contains("punk"))
                    return "bass.picked_indie_rock_bass";
                if (genre.contains("jazz") || genre.contains("folk") || genre.contains("acoustic")
                    || genre.contains("country") || genre.contains("celtic"))
                    return "bass.warm_upright_acoustic";
                if (genre.contains("soul") || genre.contains("funk") || genre.contains("african"))
                    return "bass.muted_soul_p_bass";
            } else if (type == "keys") {
                if (genre.contains("electronic"))
                    return "ep.fm_crystal_ep";
                if (genre.contains("soul") || genre.contains("funk") || genre.contains("african"))
                    return "ep.classic_suitcase_rhodes";
                if (genre.contains("jazz"))
                    return "ap.studio_grand";
            } else if (type == "synth") {
                if (cardStyle.contains("synthwave"))
                    return "syn.arp_night_drive";
                if (card->appId == "padPulses")
                    return "syn.analog_warm_pad";
                if (card->appId == "sequencedBass")
                    return "syn.boogie_synth_bass";
            } else if (type == "percussion") {
                if (genre.contains("latin") || genre.contains("african") || genre.contains("brazilian")
                    || genre.contains("turkish") || genre.contains("balkan") || genre.contains("middle"))
                    return "drum.studio_tight_kit_black_pearl";
                return "drum.swirly_brush_kit";
            } else if (type == "guitar") {
                if (genre.contains("metal"))
                    return "gtr.lead_sustain_stack";
                if (genre.contains("rock") || genre.contains("punk"))
                    return "gtr.edge_of_breakup_crunch";
                if (genre.contains("jazz"))
                    return "gtr.warm_jazz_archtop";
                if (genre.contains("latin") || genre.contains("brazilian") || genre.contains("flamenco"))
                    return "gtr.intimate_nylon_guitar";
                if (genre.contains("funk") || genre.contains("soul") || genre.contains("reggae") || genre.contains("african"))
                    return "gtr.clean_chorus_twin";
                if (genre.contains("indie"))
                    return "gtr.indie_jangle_rhythm";
                return "gtr.acoustic_steel_fingerpick";
            } else if (type == "strings") {
                if (genre.contains("cinematic") || genre.contains("metal"))
                    return "str.cinematic_swell_strings";
                if (genre.contains("electronic"))
                    return "str.pizzicato_plucks";
                if (genre.contains("jazz") || genre.contains("folk") || genre.contains("classical") || genre.contains("celtic"))
                    return "str.intimate_chamber_strings";
                return "str.studio_string_ensemble";
            } else if (type == "horns") {
                if (genre.contains("jazz"))
                    return "brass.tenor_saxophone";
                if (genre.contains("balkan") || genre.contains("classical") || genre.contains("cinematic"))
                    return "brass.orchestral_french_horns";
                return "brass.soul_section_horns";
            }
        }
    }

    if (type == "drummer")
        return "drum.studio_tight_kit_black_pearl";
    if (type == "percussion")
        return "drum.swirly_brush_kit";
    if (type == "bass")
        return "bass.fingered_studio_p_bass";
    if (type == "keys")
        return "ap.studio_grand";
    if (type == "guitar")
        return "gtr.acoustic_steel_fingerpick";
    if (type == "synth")
        return "syn.arp_glass_pluck";
    if (type == "strings")
        return "str.studio_string_ensemble";
    if (type == "horns")
        return "brass.soul_section_horns";

    return {};
}

PlayerPatchResult SessionPlayerPatch::apply(AudioSession& /*session*/, te::AudioTrack& track,
                                            const juce::String& rawType, const juce::String& rawStyle,
                                            bool async)
{
    return apply(track, rawType, rawStyle, async);
}

PlayerPatchResult SessionPlayerPatch::apply(te::AudioTrack& track,
                                            const juce::String& rawType, const juce::String& rawStyle,
                                            bool async)
{
    const auto type = normaliseType(rawType);
    const auto style = rawStyle.isNotEmpty() ? rawStyle : defaultStyle(type);
    PlayerPatchResult result;

    // N6 / K1: gain staging. Each player lane starts at a default trim, so a full band of three or four lanes
    // that peak on the same beats keeps headroom (the summed chorus peaks sit under -1 dBFS) and never clips.
    // The trim is a default track level: the user can move the fader like on any track.
    if (auto* volume = track.getVolumePlugin())
        volume->setVolumeDb (kPlayerLaneDefaultDb);

    for (auto* plugin : track.pluginList) {
        if (plugin != nullptr && plugin->isSynth()
            && dynamic_cast<StarterInstrumentPlugin*>(plugin) == nullptr) {
            result.kind = "kept";
            result.name = plugin->getName();
            return result;
        }
    }

    const int gmProgram = type == "bass" ? BassGenerator::gmProgramForStyle(style)
                          : type == "keys" ? KeysGenerator::gmProgramForStyle(style)
                          : type == "guitar" ? GuitarGenerator::gmProgramForStyle(style)
                          : type == "synth" ? SynthPlayerGenerator::gmProgramForStyle(style)
                          : type == "strings" ? StringsGenerator::gmProgramForStyle(style)
                          : type == "horns" ? HornsGenerator::gmProgramForStyle(style)
                          : type == "percussion" ? PercussionGenerator::gmProgramForStyle(style)
                                                 : -1;

    StarterInstrumentPlugin* starter = track.pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
    const bool allowChainPatch = ! trackHasCustomUserFx(track);

    if (allowChainPatch) {
        auto& lib = sharedPatchLibrary();
        lib.refresh();
        const auto patchId = curatedPatchIdFor(type, style);
        if (const auto* patch = patchId.isNotEmpty() ? lib.findPatch(patchId) : nullptr) {
            // N6b: a curated SFZ with no sample file (a generator-only stub) is treated like a missing
            // file, so the candidates below are tried instead.
            const auto curatedFile = patch->preferredKind == "sfz" && patch->preferredRelPath.isNotEmpty()
                                         ? PatchLibrary::resolveContentFile(patch->preferredRelPath)
                                         : juce::File();
            const bool curatedIsStub = curatedFile.existsAsFile()
                                       && ! StarterInstrumentPlugin::sfzFileHasSampleRegions(curatedFile);

            const auto sessionPatch = withoutNoteMakingMidiFx(*patch);

            if (! curatedIsStub && lib.loadPatchInto(track.edit, track, sessionPatch, nullptr, async, false)) {
                markSessionPatchPlugins(track);
                starter = track.pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();

                if (starter != nullptr
                    && (patch->preferredKind == "sfz" || patch->preferredKind == "sf2")
                    && patch->preferredRelPath.isNotEmpty()) {
                    const auto resolved = PatchLibrary::resolveContentFile(patch->preferredRelPath);
                    if (resolved.existsAsFile()) {
                        result.kind = patch->preferredKind;
                        result.name = patch->name;
                        result.path = resolved.getFullPathName();
                        // A percussion player takes its kit patch's own map (the FreePats kits
                        // declare one), else the GM layout.
                        result.drumMap = type == "drummer"      ? drumMapForCuratedPatch(patch->id, style)
                                         : type == "percussion" ? (patch->drumMap.isNotEmpty() ? patch->drumMap
                                                                                               : juce::String("gm"))
                                                                : juce::String();
                        result.loading = async && starter->isSfzLoadInProgress();

                        if (type == "drummer" && patch->preferredKind == "sfz")
                            calibrateKitFromSfz(result.drumMap, resolved);
                        return result;
                    }
                }
            }
        }
    }

    if (starter == nullptr) {
        starter = dynamic_cast<StarterInstrumentPlugin*>(insertStarterSilently(track).get());

        if (starter == nullptr) {
            result.kind = "none";
            return result;
        }
    }

    // N6d: a kpatch note offset and level belong to their own SFZ. The curated patch did not play here
    // (missing content or a stub), so a reused starter must not carry them onto a candidate bank.
    starter->setSfzNoteOffset(0);
    starter->setSfzGainDb(0.0f);

    for (const auto& candidate : candidatesFor(type, style, contentRoot(), gmProgram)) {
        if (candidate.kind == Candidate::Kind::sfz) {
            if (! candidate.file.existsAsFile())
                continue;

            starter->clearSfz();
            const bool started = async ? starter->loadSfzFileAsync(candidate.file, {})
                                       : starter->loadSfzFile(candidate.file);

            if (! started)
                continue;

            result.kind = "sfz";
            result.name = candidate.file.getFileNameWithoutExtension();
            result.path = candidate.file.getFullPathName();
            result.drumMap = candidate.drumMap;
            result.loading = async && starter->isSfzLoadInProgress();

            // A2-05 (R20 DR7): the kit's own velocity layers are read here, once, on the
            // message thread, and become the per piece calibration of this kit map.
            if (type == "drummer")
                calibrateKitFromSfz (candidate.drumMap, candidate.file);
            return result;
        }

        if (candidate.kind == Candidate::Kind::sf2) {
            if (! candidate.file.existsAsFile())
                continue;

            const int preset = StarterInstrumentPlugin::findSf2Preset(candidate.file, candidate.bank, candidate.program);

            if (preset < 0)
                continue;

            const bool started = async ? starter->loadSf2FileAsync(candidate.file, preset, {})
                                       : starter->loadSf2File(candidate.file, preset);

            if (! started)
                continue;

            juce::String error;
            const auto names = StarterInstrumentPlugin::readSf2PresetNames(candidate.file, &error);

            result.kind = "sf2";
            result.name = preset < names.size() ? names[preset] : candidate.file.getFileNameWithoutExtension();
            result.path = candidate.file.getFullPathName();
            result.bank = candidate.bank;
            result.program = candidate.program;
            result.drumMap = candidate.drumMap;
            result.loading = async && starter->isSfzLoadInProgress();
            return result;
        }

        starter->clearSfz();
        starter->setPreset(candidate.builtInPreset);
        const auto presetNames = StarterInstrumentPlugin::getPresetNames();

        result.kind = "builtIn";
        result.name = candidate.builtInPreset < presetNames.size() ? presetNames[candidate.builtInPreset] : juce::String();
        result.builtInPreset = candidate.builtInPreset;
        result.drumMap = candidate.drumMap;
        return result;
    }

    result.kind = "none";
    return result;
}

te::MidiClip* SessionPlayerPatch::insertPlayer(AudioSession& session, const InsertRequest& request,
                                               InsertResult& out, juce::String& error)
{
    out = {};
    const auto type = normaliseType(request.type);

    if (! PlayerController::isKnownType(type)) {
        error = "unknown player type '" + request.type + "'; types: drummer, percussion, bass, keys, guitar, synth, strings, horns";
        return nullptr;
    }

    auto params = objectCopy(request.params);

    if (const auto problem = validateParams(type, params); problem.isNotEmpty()) {
        error = problem;
        return nullptr;
    }

    const auto style = hasProp(params, "style") ? prop(params, "style").toString() : defaultStyle(type);
    auto* track = request.track;

    if (track == nullptr) {
        track = session.getProjectController().addMidiTrack(shortName(type));

        if (track == nullptr) {
            error = "the engine could not create a MIDI track";
            return nullptr;
        }
    }

    out.track = track;

    if (request.instrument == "auto") {
        out.patch = apply(session, *track, type, style, request.asyncPatch);
        out.patched = true;

        if ((type == "drummer" || type == "percussion") && out.patch.drumMap.isNotEmpty()
            && ! hasProp(params, "drumMap"))
            setProp(params, "drumMap", out.patch.drumMap);
    }

    PlayerController::InsertOptions options;
    options.type = type;
    options.startBeat = request.startBeat;
    options.bars = request.bars;
    options.params = params;
    options.name = request.name;
    options.beginTransaction = false;

    out.clip = PlayerController::insertRegion(*track, options, &error);
    return out.clip;
}

//==============================================================================
juce::StringArray SessionPlayerJam::genreNames()
{
    juce::StringArray names;

    for (const auto& genre : genreTable())
        if (! genre.hidden)
            names.add(genre.name);

    return names;
}

juce::var SessionPlayerJam::describeGenres()
{
    juce::Array<juce::var> genres;

    for (const auto& genre : genreTable()) {
        if (genre.hidden)
            continue;

        auto entry = makeObject();
        setProp(entry, "name", juce::String(genre.name));
        setProp(entry, "drummer", juce::String(genre.drummer));
        setProp(entry, "bass", juce::String(genre.bass));
        setProp(entry, "keys", juce::String(genre.keys));

        if (genre.swing >= 0.0) {
            setProp(entry, "swing", genre.swing);
            setProp(entry, "swingSixteenths", genre.swingSixteenths);
        }

        genres.add(entry);
    }

    return juce::var(genres);
}

juce::String SessionPlayerJam::aksakProblem (int numerator, int denominator)
{
    if (numerator == 9 && denominator == 8)
        return {};

    return "aksak needs a 9/8 region; the Edit is "
           + juce::String (numerator) + "/" + juce::String (denominator)
           + " at the jam start";
}

juce::var SessionPlayerJam::run(AudioSession& session, const juce::var& request, juce::String* error)
{
    auto fail = [error](const juce::String& message) -> juce::var {
        if (error != nullptr)
            *error = message;
        return {};
    };

    if (request.getDynamicObject() == nullptr)
        return fail("the jam request must be an object");

    const auto genreRaw = prop(request, "genre").toString().trim().toLowerCase();
    const auto* genre = findGenre(genreRaw);

    if (genre == nullptr)
        return fail("unknown genre '" + genreRaw + "'; genres: " + genreNames().joinIntoString(", "));

    // Players, in band order.
    juce::StringArray requested;

    if (hasProp(request, "players")) {
        auto* list = prop(request, "players").getArray();

        if (list == nullptr)
            return fail("players must be an array of drummer, bass and keys");

        for (const auto& item : *list) {
            const auto type = SessionPlayerPatch::normaliseType(item.toString());

            if (! PlayerController::isKnownType(type))
                return fail("unknown player '" + item.toString() + "'; players: drummer, bass, keys");

            requested.addIfNotAlreadyThere(type);
        }
    } else {
        for (const auto& type : playerTypeIds())
            requested.add(type);
    }

    if (requested.isEmpty())
        return fail("players must name at least one player");

    const std::vector<juce::String> allowedJamOrder { "drummer", "percussion", "bass", "keys", "guitar", "synth", "strings", "horns" };
    juce::StringArray ordered;

    for (const auto& type : allowedJamOrder)
        if (requested.contains(type))
            ordered.add(type);

    // Length and place.
    const int bars = hasProp(request, "bars") ? static_cast<int>(prop(request, "bars")) : 8;

    if (bars < 1 || bars > kMaxPlayerBars)
        return fail("bars must be from 1 to " + juce::String(kMaxPlayerBars));

    const double startBeat = hasProp(request, "startBeat") ? static_cast<double>(prop(request, "startBeat")) : 0.0;

    if (startBeat < 0.0)
        return fail("startBeat must be zero or greater");

    // Existing tracks named by player type.
    auto& edit = session.getEdit();

    // K-03: aksak selects the 9/8 2+2+2+3 Turkish pop feel. The Edit owns the meter, so the
    // request must already sit on a 9/8 region; a 4/4 edit fails with a clear message rather
    // than playing a rock feel.
    // A bare "9/8" meter implies aksak only for the turkishpop genre, so a 9/8 jam
    // in any other genre (Balkan folk, for example) is not refused.
    const bool aksak = hasProp(request, "aksak")
                           ? static_cast<bool>(prop(request, "aksak"))
                           : genreRaw == "turkishpop" && prop(request, "meter").toString().trim() == "9/8";

    if (aksak) {
        if (genreRaw != "turkishpop")
            return fail("aksak is only available for the turkishpop genre");

        const auto& sig = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(startBeat));
        const auto problem = aksakProblem(sig.numerator.get(), sig.denominator.get());

        if (problem.isNotEmpty())
            return fail(problem);
    }

    std::map<juce::String, te::AudioTrack*> tracks;

    if (hasProp(request, "trackIds")) {
        auto* object = prop(request, "trackIds").getDynamicObject();

        if (object == nullptr)
            return fail("trackIds must be an object keyed by drummer, bass or keys");

        for (const auto& p : object->getProperties()) {
            const auto type = SessionPlayerPatch::normaliseType(p.name.toString());

            if (! ordered.contains(type))
                return fail("trackIds." + p.name.toString() + " names a player that is not in players");

            auto* selected = te::findTrackForID(edit, te::EditItemID::fromString(p.value.toString()));

            if (selected == nullptr)
                return fail("trackIds." + p.name.toString() + " names no track");

            // A drum machine kit folder or pad takes the Drummer on its conductor.
            const bool onKit = DrumMachineKitController::findKitForTrack(*selected) != nullptr;
            juce::String targetError;
            auto* track = PlayerController::resolveTargetTrack(*selected, type, &targetError);

            if (track == nullptr)
                return fail("trackIds." + p.name.toString() + ": " + targetError);

            if (! onKit && ! ProjectController::isMidiTrack(*track))
                return fail("trackIds." + p.name.toString() + " is not a MIDI track");

            tracks[type] = track;
        }
    }

    // Per player params, checked before anything changes.
    juce::var perPlayer;

    if (hasProp(request, "params")) {
        perPlayer = prop(request, "params");

        if (perPlayer.getDynamicObject() == nullptr)
            return fail("params must be an object with drummer, bass and keys objects");

        for (const auto& p : perPlayer.getDynamicObject()->getProperties()) {
            const auto type = SessionPlayerPatch::normaliseType(p.name.toString());

            if (! ordered.contains(type))
                return fail("params." + p.name.toString() + " is for a player that is not in players");

            if (const auto problem = SessionPlayerPatch::validateParams(type, p.value); problem.isNotEmpty())
                return fail(problem);
        }
    }

    // The genre gives each player its style, then the jam keys, then the player's own params.
    auto paramsFor = [&](const juce::String& type) {
        auto params = makeObject();
        setProp(params, "style", styleForGenre(*genre, type));

        if (genre->swing >= 0.0) {
            setProp(params, "swing", genre->swing);
            setProp(params, "swingSixteenths", genre->swingSixteenths);
        }

        juce::StringArray controlKeys;
        const auto allowed = allowedParamKeys(type, controlKeys);

        if (hasProp(request, "intensity") && allowed.contains("intensity"))
            setProp(params, "intensity", static_cast<double>(prop(request, "intensity")));

        if (hasProp(request, "complexity") && allowed.contains("complexity"))
            setProp(params, "complexity", static_cast<double>(prop(request, "complexity")));

        if (hasProp(request, "seed"))
            setProp(params, "seed", static_cast<juce::int64>(prop(request, "seed")));

        if (perPlayer.getDynamicObject() != nullptr)
            for (const auto& p : perPlayer.getDynamicObject()->getProperties())
                if (SessionPlayerPatch::normaliseType(p.name.toString()) == type)
                    if (auto* own = p.value.getDynamicObject())
                        for (const auto& key : own->getProperties())
                            setProp(params, key.name.toString().toRawUTF8(), key.value);

        return params;
    };

    // One undo step for every track, instrument and region. Inside a batch the batch owns the step.
    const bool ownTransaction = ! undo::isBatchActive();
    const juce::String baseLabel = juce::String("Jam: ") + genre->name;
    const juce::String undoLabel = prop(request, "actor").toString() == "auris"
                                       ? juce::String("Auris: ") + baseLabel
                                       : baseLabel;
    undo::beginTransaction(edit, undoLabel);
    undo::BatchScope scope;

    juce::Array<juce::var> placed;

    for (const auto& type : ordered) {
        SessionPlayerPatch::InsertRequest insert;
        insert.type = type;
        insert.startBeat = startBeat;
        insert.bars = bars;
        insert.params = paramsFor(type);
        insert.track = tracks.count(type) > 0 ? tracks[type] : nullptr;
        insert.instrument = insert.track != nullptr ? "keep" : "auto";
        insert.asyncPatch = true;

        SessionPlayerPatch::InsertResult out;
        juce::String insertError;

        if (SessionPlayerPatch::insertPlayer(session, insert, out, insertError) == nullptr) {
            if (ownTransaction)
                edit.getUndoManager().undoCurrentTransactionOnly();

            return fail(insertError);
        }

        auto entry = makeObject();
        setProp(entry, "type", type);
        setProp(entry, "trackId", out.track->itemID.toString());
        setProp(entry, "clipId", out.clip->itemID.toString());
        setProp(entry, "patched", out.patched);

        if (out.patched)
            setProp(entry, "instrument", out.patch.toVar());

        placed.add(entry);
    }

    auto result = makeObject();
    setProp(result, "genre", genre->name);
    // W1-X8: timeline positions stay in edit beats, the unit the request uses.
    setProp(result, "startBeat", startBeat);
    setProp(result, "bars", bars);
    setProp(result, "players", juce::var(placed));
    return result;
}

//==============================================================================
// A2-05 (R20 DR7, Owner Q13 a): kit aware velocity calibration from the kit's own SFZ.
// Everything here runs on the message thread, once, when a drum patch loads. Nothing below
// is called per block, and the audio thread never sees a file.

namespace
{
    std::map<juce::String, std::array<VelocityCurveProfile, 20>>& kitCalibrations()
    {
        static std::map<juce::String, std::array<VelocityCurveProfile, 20>> calibrations;
        return calibrations;
    }

    int layerMidpoint (int lovel, int hivel)
    {
        return juce::jlimit (1, 127, (juce::jlimit (1, 127, lovel) + juce::jlimit (1, 127, hivel)) / 2);
    }

    /** A4 MIDI note of a note name (C4 is 60), or -1 when the text is not a note name. */
    int noteNumberForName (const juce::String& text)
    {
        const auto trimmed = text.trim();

        if (trimmed.isEmpty())
            return -1;

        if (trimmed.containsOnly ("-0123456789"))
            return juce::jlimit (0, 127, trimmed.getIntValue());

        int pitchClass = 0;

        switch (juce::CharacterFunctions::toUpperCase (trimmed[0]))
        {
            case 'C': pitchClass = 0;  break;
            case 'D': pitchClass = 2;  break;
            case 'E': pitchClass = 4;  break;
            case 'F': pitchClass = 5;  break;
            case 'G': pitchClass = 7;  break;
            case 'A': pitchClass = 9;  break;
            case 'B': pitchClass = 11; break;
            default:  return -1;
        }

        int index = 1;

        if (trimmed.length() > 1 && trimmed[1] == '#')
        {
            ++pitchClass;
            index = 2;
        }
        else if (trimmed.length() > 1 && trimmed[1] == 'b')
        {
            --pitchClass;
            index = 2;
        }

        const auto octaveText = trimmed.substring (index);

        if (octaveText.isEmpty() || ! octaveText.containsOnly ("-0123456789"))
            return -1;

        return juce::jlimit (0, 127, (octaveText.getIntValue() + 1) * 12 + pitchClass);
    }

    /** One SFZ section's inherited opcodes. Global flows into group, group into region. */
    struct SfzValues
    {
        int key = -1;
        int lokey = -1;
        int hikey = -1;
        int lovel = 1;
        int hivel = 127;
    };

    void applySfzOpcodes (SfzValues& values, const juce::String& text)
    {
        for (auto token : juce::StringArray::fromTokens (text, " \t\r\n", {}))
        {
            token = token.trim();

            if (token.isEmpty() || token.startsWith ("//"))
                continue;

            const auto equals = token.indexOfChar ('=');

            if (equals <= 0)
                continue;

            const auto name = token.substring (0, equals).trim().toLowerCase();
            const auto value = token.substring (equals + 1).trim();

            if (name == "key")
            {
                const int note = noteNumberForName (value);

                if (note >= 0) {
                    values.key = note;
                    values.lokey = -1;
                    values.hikey = -1;
                }
            }
            else if (name == "pitch_keycenter")
            {
                const int note = noteNumberForName (value);

                if (note >= 0) {
                    values.key = note;
                    values.lokey = -1;
                    values.hikey = -1;
                }
            }
            else if (name == "lokey")
            {
                const int note = noteNumberForName (value);

                if (note >= 0)
                    values.lokey = note;
            }
            else if (name == "hikey")
            {
                const int note = noteNumberForName (value);

                if (note >= 0)
                    values.hikey = note;
            }
            else if (name == "lovel")
            {
                values.lovel = juce::jlimit (1, 127, value.getIntValue());
            }
            else if (name == "hivel")
            {
                values.hivel = juce::jlimit (1, 127, value.getIntValue());
            }
        }
    }

    /** One layer per key and velocity range. Round robin variants of the same key and
        range collapse into one layer, because the layers describe the kit, not the takes. */
    void collectSfzLayer (const SfzValues& values, std::vector<SessionPlayerPatch::KitLayer>& layers,
                          std::set<std::tuple<int, int, int>>& seen)
    {
        auto add = [&layers, &seen, &values] (int key)
        {
            SessionPlayerPatch::KitLayer layer;
            layer.key = juce::jlimit (0, 127, key);
            layer.lovel = juce::jmin (juce::jlimit (1, 127, values.lovel),
                                      juce::jlimit (1, 127, values.hivel));
            layer.hivel = juce::jmax (juce::jlimit (1, 127, values.lovel),
                                      juce::jlimit (1, 127, values.hivel));

            if (seen.insert ({ layer.key, layer.lovel, layer.hivel }).second)
                layers.push_back (layer);
        };

        if (values.lokey >= 0 && values.hikey >= values.lokey)
        {
            for (int key = values.lokey; key <= values.hikey; ++key)
                add (key);
        }
        else if (values.key >= 0)
        {
            add (values.key);
        }
    }
    juce::String preprocessSfzFileText (const juce::File& file,
                                        std::map<juce::String, juce::String>& defines,
                                        std::set<juce::String>& visited,
                                        int depth)
    {
        if (depth > 8 || ! file.existsAsFile())
            return {};

        const auto canonical = file.getFullPathName();
        if (! visited.insert (canonical).second)
            return {};

        juce::String out;
        const auto lines = juce::StringArray::fromLines (file.loadFileAsString());

        for (const auto& rawLine : lines)
        {
            auto line = rawLine.upToFirstOccurrenceOf ("//", false, false).trim();
            if (line.isEmpty())
                continue;

            if (line.startsWithIgnoreCase ("#define"))
            {
                auto rest = line.substring (7).trimStart();
                const int sep = rest.indexOfAnyOf (" \t");
                if (sep > 0)
                {
                    const auto key = rest.substring (0, sep).trim();
                    const auto val = rest.substring (sep + 1).trim();
                    if (key.isNotEmpty())
                        defines[key] = val;
                }
                continue;
            }

            if (line.startsWithIgnoreCase ("#include"))
            {
                auto rest = line.substring (8).trim();
                if ((rest.startsWithChar ('"') && rest.endsWithChar ('"'))
                    || (rest.startsWithChar ('\'') && rest.endsWithChar ('\'')))
                    rest = rest.substring (1, rest.length() - 1);

                const auto incFile = file.getParentDirectory().getChildFile (rest.replaceCharacter ('\\', '/'));
                out << preprocessSfzFileText (incFile, defines, visited, depth + 1) << "\n";
                continue;
            }

            for (const auto& kv : defines)
                if (line.contains (kv.first))
                    line = line.replace (kv.first, kv.second);

            out << line << "\n";
        }

        visited.erase (canonical);
        return out;
    }
}

std::vector<SessionPlayerPatch::KitLayer> SessionPlayerPatch::parseSfzLayers (const juce::File& sfzFile)
{
    std::vector<KitLayer> layers;

    if (! sfzFile.existsAsFile())
        return layers;

    // A state machine over the sections after flattening #include and #define directives,
    // because opcodes may run over several lines and a region inherits <global> and <group>.
    enum class Section { none, global, group, region, other };

    std::map<juce::String, juce::String> defines;
    std::set<juce::String> visited;
    const auto lines = juce::StringArray::fromLines (preprocessSfzFileText (sfzFile, defines, visited, 0));
    SfzValues globalValues;
    SfzValues groupValues;
    juce::String pending;
    Section section = Section::none;
    std::set<std::tuple<int, int, int>> seen;

    auto commit = [&] (Section target, const juce::String& text)
    {
        if (text.trim().isEmpty())
            return;

        if (target == Section::global)
        {
            applySfzOpcodes (globalValues, text);
            groupValues = globalValues;
        }
        else if (target == Section::group)
        {
            applySfzOpcodes (groupValues, text);
        }
        else if (target == Section::region)
        {
            auto values = groupValues;
            applySfzOpcodes (values, text);
            collectSfzLayer (values, layers, seen);
        }

        // <control>, <curve> and <effect> carry no key or layer opcodes we use.
    };

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.upToFirstOccurrenceOf ("//", false, false).trim();

        if (line.isEmpty() || line.startsWith ("#"))
            continue;

        if (line.startsWith ("<"))
        {
            commit (section, pending);
            pending.clear();

            const auto header = line.upToFirstOccurrenceOf (">", true, false).trim().toLowerCase();

            if (header == "<global>")
                section = Section::global;
            else if (header == "<group>")
            {
                groupValues = globalValues;
                section = Section::group;
            }
            else if (header == "<region>")
                section = Section::region;
            else
                section = Section::other;

            pending = line.fromFirstOccurrenceOf (">", false, false);
            continue;
        }

        if (section != Section::none)
            pending << " " << line;
    }

    commit (section, pending);

    return layers;
}

void SessionPlayerPatch::calibrateKitFromSfz (const juce::String& drumMapId, const juce::File& sfzFile)
{
    if (drumMapId.isEmpty())
        return;

    const auto layers = parseSfzLayers (sfzFile);

    if (layers.empty())
        return;

    const auto& stats = GrooveStats::shared();

    if (! stats.isBuilt())
        return;

    const auto map = DrumMap::byId (drumMapId);
    std::array<VelocityCurveProfile, 20> curves;

    for (const auto& entry : map.getEntries())
    {
        // Every mapped note of the kit, once.
        if (map.noteFor (entry.piece) != entry.midiNote)
            continue;

        std::vector<KitLayer> keyLayers;

        for (const auto& layer : layers)
            if (layer.key == entry.midiNote)
                keyLayers.push_back (layer);

        if (keyLayers.size() < 2)
            continue;

        std::sort (keyLayers.begin(), keyLayers.end(),
                   [] (const KitLayer& a, const KitLayer& b) { return a.lovel < b.lovel; });

        const auto low = layerMidpoint (keyLayers.front().lovel, keyLayers.front().hivel);
        const auto mid = layerMidpoint (keyLayers[static_cast<size_t> (keyLayers.size() / 2)].lovel,
                                        keyLayers[static_cast<size_t> (keyLayers.size() / 2)].hivel);
        const auto top = layerMidpoint (keyLayers.back().lovel, keyLayers.back().hivel);

        // The corpus quantiles of this piece: its softest tenth, its middle and its loud tenth.
        GroovePiece piece = GroovePiece::kick;

        switch (entry.piece)
        {
            case DrumPiece::kick:      piece = GroovePiece::kick; break;
            case DrumPiece::snare:
            case DrumPiece::snareGhost:
            case DrumPiece::snareRim:  piece = GroovePiece::snare; break;
            case DrumPiece::hatClosed:
            case DrumPiece::hatPedal:  piece = GroovePiece::hatClosed; break;
            case DrumPiece::hatOpen:   piece = GroovePiece::hatOpen; break;
            default:                   continue;
        }

        int family = -1;

        for (int f = 0; f < stats.numFamilies(); ++f)
            if (stats.pieceHitCount (f, piece, 0) + stats.pieceHitCount (f, piece, 4)
                + stats.pieceHitCount (f, piece, 8) + stats.pieceHitCount (f, piece, 12) > 0)
            {
                family = f;
                break;
            }

        if (family < 0)
            continue;

        // The corpus quantiles of this piece. The snare reads its backbeat from the two
        // backbeat slots (4 and 12) and its soft end from the ghost pool, because slot 0 is
        // almost never a snare hit. Every other piece pools over slot 0.
        int q10 = static_cast<int> (std::lround (stats.quantile (family, piece, 0, 0.10)));
        int q50 = static_cast<int> (std::lround (stats.quantile (family, piece, 0, 0.50)));
        int q90 = static_cast<int> (std::lround (stats.quantile (family, piece, 0, 0.90)));

        if (piece == GroovePiece::snare)
        {
            const int backQ50A = static_cast<int> (std::lround (stats.quantile (family, piece, 4, 0.50)));
            const int backQ50B = static_cast<int> (std::lround (stats.quantile (family, piece, 12, 0.50)));
            const int backQ90A = static_cast<int> (std::lround (stats.quantile (family, piece, 4, 0.90)));
            const int backQ90B = static_cast<int> (std::lround (stats.quantile (family, piece, 12, 0.90)));
            const int ghostQ10 = static_cast<int> (std::lround (stats.ghostVelocityQuantile (family, 0.10)));

            if (ghostQ10 > 0)
                q10 = ghostQ10;

            if (backQ50A > 0 && backQ50B > 0)
                q50 = (backQ50A + backQ50B) / 2;
            else if (backQ50A > 0 || backQ50B > 0)
                q50 = juce::jmax (backQ50A, backQ50B);

            if (backQ90A > 0 && backQ90B > 0)
                q90 = (backQ90A + backQ90B) / 2;
            else if (backQ90A > 0 || backQ90B > 0)
                q90 = juce::jmax (backQ90A, backQ90B);

            if (q50 <= q10)
                q50 = q10 + 1;
        }

        if (q10 <= 0 || q90 <= q10)
            continue;

        // Velocity 1 plays the softest layer's low edge and velocity 127 the loudest layer's high edge,
        // so the ends of the range stay apart. A point that would make the curve go down is dropped;
        // a point at the same velocity as the last one replaces its value when it is not lower.
        const std::array<std::pair<int, int>, 5> candidates {{
            { 1, keyLayers.front().lovel },
            { q10, low },
            { q50, mid },
            { q90, top },
            { 127, keyLayers.back().hivel },
        }};

        VelocityCurveProfile curve;

        for (const auto& [velocity, value] : candidates)
        {
            const auto point = std::make_pair (velocity, juce::jlimit (1, 127, value));

            if (! curve.points.empty())
            {
                auto& last = curve.points.back();

                if (point.second < last.second || point.first < last.first)
                    continue;

                if (point.first == last.first)
                {
                    last.second = point.second;
                    continue;
                }
            }

            curve.points.push_back (point);
        }

        curves[static_cast<size_t> (entry.piece)] = std::move (curve);
    }

    kitCalibrations()[drumMapId] = std::move (curves);
}

const std::array<VelocityCurveProfile, 20>& SessionPlayerPatch::pieceCurvesFor (const juce::String& drumMapId)
{
    static const std::array<VelocityCurveProfile, 20> none;
    const auto found = kitCalibrations().find (drumMapId);

    return found != kitCalibrations().end() ? found->second : none;
}

SessionPlayerPatch::KitCalibrationGuard::KitCalibrationGuard (const juce::String& drumMapId, bool clearFirst)
    : id (drumMapId)
{
    const auto found = kitCalibrations().find (id);

    if (found != kitCalibrations().end())
    {
        saved = found->second;
        existed = true;
    }

    if (clearFirst)
        kitCalibrations().erase (id);
}

SessionPlayerPatch::KitCalibrationGuard::~KitCalibrationGuard()
{
    if (existed)
        kitCalibrations()[id] = saved;
    else
        kitCalibrations().erase (id);
}

} // namespace kantus

