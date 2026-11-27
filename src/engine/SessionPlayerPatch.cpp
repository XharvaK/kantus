#include "engine/SessionPlayerPatch.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/BassGenerator.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumMap.h"
#include "engine/GrooveStats.h"
#include "engine/KeysGenerator.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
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

/** The order the sound choice tries, from the spec of the Session Players.
    The canonical layout is SFZ/<Category>/<Library>/<Library>.sfz. The old fetcher layout
    (Pianos/..., Drums/...) is still tried so an existing Owner install keeps working. */
std::vector<Candidate> candidatesFor(const juce::String& type, const juce::String& style,
                                     const juce::File& root, int gmProgram)
{
    std::vector<Candidate> list;
    const auto sfzRoot = root.getChildFile("SFZ");
    const auto drums = sfzRoot.getChildFile("Drums");
    const auto legacyDrums = root.getChildFile("Drums");
    const auto soundFont = firstFile(root.getChildFile("GM"), "GeneralUser-GS.sf2",
                                     [](const juce::File&) { return true; });

    if (type == "drummer") {
        // A3-05: the electronic styles all take the analog drum machine kit first.
        if (DrummerGenerator::isElectronicStyle (style) || style == "electronic" || style == "hiphop") {
            list.push_back(sfzCandidate(firstExistingFile({
                                            drums.getChildFile("TR808_Fischer").getChildFile("TR808.sfz"),
                                            drums.getChildFile("TR808").getChildFile("TR808.sfz"),
                                            legacyDrums.getChildFile("TR808_Fischer").getChildFile("sfz-tr808-fischer").getChildFile("TR808.sfz")
                                        }),
                                        "808"));
        } else {
            const bool redZeppelin = style == "rock" || style == "punk";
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
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        list.push_back(builtInCandidate(4, ""));
        return list;
    }

    if (type == "synth") {
        list.push_back(sf2Candidate(soundFont, 0, gmProgram, ""));
        // Program 38 is the Sub Synth Bass, 89 the Analog Synth Pad, everything else a lead.
        const int preset = gmProgram == 38 ? 10 : (gmProgram == 89 ? 2 : 8);
        list.push_back(builtInCandidate(preset, ""));
        return list;
    }

    // keys
    if (gmProgram == 0) {
        const auto pianos = sfzRoot.getChildFile("AcousticPianos");
        const auto legacyPianos = root.getChildFile("Pianos");
        const auto anySfz = [](const juce::File&) { return true; };
        list.push_back(sfzCandidate(firstExistingFile({
                                        pianos.getChildFile("SalamanderGrandPiano").getChildFile("SalamanderGrandPiano-V3.sfz"),
                                        firstFile(legacyPianos.getChildFile("SalamanderGrandPiano"), "*.sfz", anySfz)
                                    }),
                                    ""));
        list.push_back(sfzCandidate(firstExistingFile({
                                        pianos.getChildFile("SplendidGrandPiano").getChildFile("SplendidGrandPiano.sfz"),
                                        firstFile(legacyPianos.getChildFile("SplendidGrandPiano"), "*.sfz", anySfz)
                                    }),
                                    ""));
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

juce::StringArray styleIdsOf(const juce::String& type)
{
    juce::StringArray ids;
    const auto described = PlayerController::describeStyles(type);
    const auto styleRows = prop(described, "styles");
    if (auto* list = styleRows.getArray())
        for (const auto& entry : *list)
            ids.add(prop(entry, "id").toString());
    return ids;
}

struct GenreSpec
{
    const char* name;
    const char* drummer;
    const char* bass;
    const char* keys;
    double swing;            // negative leaves swing to the style default
    bool swingSixteenths;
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
        { "turkishpop", "turkishpop", "turkishPop",    "turkishPop",   -1.0, false },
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

    return type;
}

juce::String SessionPlayerPatch::displayName(const juce::String& type)
{
    if (type == "bass") return "Bass Player";
    if (type == "keys") return "Keyboard Player";
    if (type == "synth") return "Synth Player";
    return "Drummer";
}

juce::String SessionPlayerPatch::shortName(const juce::String& type)
{
    if (type == "bass") return "Bass";
    if (type == "keys") return "Keys";
    if (type == "synth") return "Synth";
    return "Drummer";
}

juce::String SessionPlayerPatch::defaultStyle(const juce::String& type)
{
    if (type == "bass") return "rockFinger";
    if (type == "keys") return "blockChords";
    if (type == "synth") return "arpUp";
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

    // The style's own notes, with every layer on, checked against the kit's map after the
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
    const auto kit = DrumMap::byId (spec->drumMap);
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
        return "unknown player type '" + rawType + "'; types: drummer, bass, keys, synth";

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

        if (! styles.contains(style))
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

PlayerPatchResult SessionPlayerPatch::apply(AudioSession& /*session*/, te::AudioTrack& track,
                                            const juce::String& rawType, const juce::String& rawStyle,
                                            bool async)
{
    const auto type = normaliseType(rawType);
    const auto style = rawStyle.isNotEmpty() ? rawStyle : defaultStyle(type);
    PlayerPatchResult result;

    auto* starter = track.pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();

    if (starter == nullptr) {
        for (auto* plugin : track.pluginList) {
            if (plugin != nullptr && plugin->isSynth()) {
                result.kind = "kept";
                result.name = plugin->getName();
                return result;
            }
        }

        starter = dynamic_cast<StarterInstrumentPlugin*>(insertStarterSilently(track).get());

        if (starter == nullptr) {
            result.kind = "none";
            return result;
        }
    }

    const int gmProgram = type == "bass" ? BassGenerator::gmProgramForStyle(style)
                          : type == "keys" ? KeysGenerator::gmProgramForStyle(style)
                          : type == "synth" ? SynthPlayerGenerator::gmProgramForStyle(style)
                                           : -1;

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
        error = "unknown player type '" + request.type + "'; types: drummer, bass, keys, synth";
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

        if (type == "drummer" && out.patch.drumMap.isNotEmpty() && ! hasProp(params, "drumMap"))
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
        names.add(genre.name);

    return names;
}

juce::var SessionPlayerJam::describeGenres()
{
    juce::Array<juce::var> genres;

    for (const auto& genre : genreTable()) {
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

    const std::vector<juce::String> allowedJamOrder { "drummer", "bass", "keys", "synth" };
    juce::StringArray ordered;

    for (const auto& type : allowedJamOrder)
        if (requested.contains(type))
            ordered.add(type);

    // Length and place.
    const int bars = hasProp(request, "bars") ? static_cast<int>(prop(request, "bars")) : 8;

    if (bars < 1 || bars > 64)
        return fail("bars must be from 1 to 64");

    const double startBeat = hasProp(request, "startBeat") ? static_cast<double>(prop(request, "startBeat")) : 0.0;

    if (startBeat < 0.0)
        return fail("startBeat must be zero or greater");

    // Existing tracks named by player type.
    auto& edit = session.getEdit();

    // K-03: aksak selects the 9/8 2+2+2+3 Turkish pop feel. The Edit owns the meter, so the
    // request must already sit on a 9/8 region; a 4/4 edit fails with a clear message rather
    // than playing a rock feel.
    const bool aksak = hasProp(request, "aksak")
                           ? static_cast<bool>(prop(request, "aksak"))
                           : prop(request, "meter").toString().trim() == "9/8";

    if (aksak) {
        if (genreRaw != "turkishpop")
            return fail("aksak requires genre turkishpop; genres: " + genreNames().joinIntoString(", "));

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
}

std::vector<SessionPlayerPatch::KitLayer> SessionPlayerPatch::parseSfzLayers (const juce::File& sfzFile)
{
    std::vector<KitLayer> layers;

    if (! sfzFile.existsAsFile())
        return layers;

    // A state machine over the sections, because opcodes may run over several lines and a
    // region inherits <global> and <group>. Only the local file is read; includes are left
    // alone, and keys without layers fall back to the DrumMap curve.
    enum class Section { none, global, group, region, other };

    const auto lines = juce::StringArray::fromLines (sfzFile.loadFileAsString());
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

        VelocityCurveProfile curve;
        curve.points = { { 1, low }, { q10, low }, { q50, mid }, { q90, top }, { 127, top } };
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

SessionPlayerPatch::KitCalibrationGuard::KitCalibrationGuard (const juce::String& drumMapId)
    : id (drumMapId)
{
    const auto found = kitCalibrations().find (id);

    if (found != kitCalibrations().end())
    {
        saved = found->second;
        existed = true;
    }
}

SessionPlayerPatch::KitCalibrationGuard::~KitCalibrationGuard()
{
    if (existed)
        kitCalibrations()[id] = saved;
    else
        kitCalibrations().erase (id);
}

} // namespace kantus

