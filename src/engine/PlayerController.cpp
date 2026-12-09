#include "engine/PlayerController.h"
#include "engine/MessageStallWatch.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/Profiling.h"
#include "engine/BandContextBuilder.h"
#include "engine/BassGenerator.h"
#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumMap.h"
#include "engine/ExemplaLibrary.h"
#include "engine/GrooveLibrary.h"
#include "engine/GrooveStats.h"
#include "engine/GuitarGenerator.h"
#include "engine/HornsGenerator.h"
#include "engine/KeysGenerator.h"
#include "engine/MarkerController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/TempoGrid.h"
#include "engine/PercussionGenerator.h"
#include "engine/PhraseBank.h"
#include "engine/PhrasePlayer.h"
#include "engine/PlayerBeatMap.h"
#include "engine/PlayerMetrics.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/SongEnding.h"
#include "engine/StringsGenerator.h"
#include "engine/SynthPlayerGenerator.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <tuple>

namespace kantus {
namespace {

const juce::Identifier kPlayerNode("PLAYER");
const juce::Identifier kTypeProp("type");
const juce::Identifier kVersionProp("generatorVersion");
const juce::Identifier kRevisionProp("generatorRevision");
const juce::Identifier kChordNode("CHORD");

// DrummerRequest fields that come from the Edit or are GM constants, never from the recipe.
const juce::StringArray kDerivedDrummerKeys { "bpm", "beatsPerBar", "crashNote", "rideNote",
                                              "openHatNote", "closedHatNote", "pedalHatNote",
                                              "sweepNote" };

// Keys that steer one write and are never stored.
const juce::StringArray kControlKeys { "keepSettingsOnStyleChange", "changePatch" };

// Keys a style change keeps from the current recipe.
const juce::StringArray kKeptOnStyleChange { "bars", "seed", "followChords", "followTrackId", "chordSource",
                                             "swingLock", "fillLock", "presetId", "drumMap", "engine",
                                             "drummer", "pieceMask", "channel", "lowestNote", "highestNote",
                                             "emitKeyswitches", "leftHand", "rightHand", "leftPosition",
                                             "rightPosition", "ignoreTrackChords" };

const juce::StringArray kDrummerStyles { "rock", "pop", "funk", "jazz", "ballad", "punk", "electronic",
                                         "soul", "hiphop", "latin", "reggae", "afrobeat", "disco",
                                         "country", "gospel", "blues", "shuffle", "halftimerock",
                                         "motown", "neosoul", "bossa", "samba", "turkishpop",
                                         // A3-05: the electronic kit mapping styles. A3-07 gives them
                                         // their own rules profiles.
                                         "house", "techno", "trap", "boombap", "ukgarage",
                                         "drumandbass", "electro", "lofi", "minimal",
                                         // Pivot Wave 2: Exempla data-driven headline profiles.
                                         "balkan", "doomMetal", "deathMetal", "triphop", "idm",
                                         "celtic", "nordic", "germanic" };

juce::ValueTree findPlayerNode(const te::MidiClip& clip)
{
    return clip.state.getChildWithName(kPlayerNode);
}

// Beat units (see PlayerBeatMap.h). Edit positions are engine beats: clip positions, markers, chords,
// the ruler and every caller-facing startBeat. Player positions, lengths and generator beats are
// quarter beats from the edit start. Convert once, where the two meet.

/** The engine beat (edit timeline) where a clip starts, or ends. */
double clipStartEngineBeat(const te::Clip& clip)
{
    return clip.edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

double clipEndEngineBeat(const te::Clip& clip)
{
    return clip.edit.tempoSequence.toBeats(clip.getPosition().getEnd()).inBeats();
}

/** Quarter beats from the edit start where a clip starts, or ends. */
double clipStartBeat(const te::Clip& clip)
{
    return playerbeats::engineToQuarter(clip.edit.tempoSequence, clipStartEngineBeat(clip));
}

double clipEndBeat(const te::Clip& clip)
{
    return playerbeats::engineToQuarter(clip.edit.tempoSequence, clipEndEngineBeat(clip));
}

double toQuarter(const te::Edit& edit, double engineBeat)
{
    return playerbeats::engineToQuarter(edit.tempoSequence, engineBeat);
}

double toEngine(const te::Edit& edit, double quarterBeat)
{
    return playerbeats::quarterToEngine(edit.tempoSequence, quarterBeat);
}

// 2H-A03: the bar length in quarter note beats, the same measure BandContext::beatsPerBar()
// reports, so a 6/8 bar is three beats and a 12/8 bar is six. Takes an ENGINE beat.
double beatsPerBarAt(const te::Edit& edit, double engineBeat)
{
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(juce::jmax(0.0, engineBeat)));
    const int numerator = juce::jmax(1, static_cast<int>(signature.numerator.get()));
    const int denominator = juce::jmax(1, static_cast<int>(signature.denominator.get()));
    return static_cast<double>(numerator) * 4.0 / static_cast<double>(denominator);
}

/** Takes an ENGINE beat. */
double bpmAt(const te::Edit& edit, double engineBeat)
{
    return edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(juce::jmax(0.0, engineBeat))).getBpm();
}

/** The same two lookups for a QUARTER beat from the edit start, which is what player code holds. */
double beatsPerBarAtQuarter(const te::Edit& edit, double quarterBeat)
{
    return beatsPerBarAt(edit, toEngine(edit, quarterBeat));
}

double bpmAtQuarter(const te::Edit& edit, double quarterBeat)
{
    return bpmAt(edit, toEngine(edit, quarterBeat));
}

/** A note's start and length in quarter beats from the region start. A note stores engine beats from
    its content start, so its absolute engine position is converted and the region start taken away. */
double noteStartQuarter(const te::MidiClip& clip, const te::MidiNote& note)
{
    // The note's engine offset from the clip start, converted as a span so an x/4 edit returns the stored
    // value exactly (no subtraction of two large beat positions).
    const auto& sequence = clip.edit.tempoSequence;
    const double clipStartEngine = clipStartEngineBeat(clip);
    const double engineFromClipStart = note.getStartBeat().inBeats() + (clip.getContentStartBeat().inBeats() - clipStartEngine);
    return playerbeats::engineSpanToQuarters(sequence, clipStartEngine, engineFromClipStart);
}

double noteLengthQuarter(const te::MidiClip& clip, const te::MidiNote& note)
{
    const double absolute = clip.getContentStartBeat().inBeats() + note.getStartBeat().inBeats();
    return playerbeats::engineSpanToQuarters(clip.edit.tempoSequence, absolute, note.getLengthBeats().inBeats());
}

/** Quarter beat body of regenerateFollowers, defined with the scheduler below. */
int regenerateFollowersInQuarters(te::Edit& edit, const te::Track& changedTrack, double startBeat, double endBeat);

juce::String normaliseType(const juce::String& raw)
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

int typeRank(const juce::String& type)
{
    if (type == "drummer") return 0;
    if (type == "percussion") return 1;
    if (type == "bass") return 2;
    if (type == "keys") return 3;
    if (type == "guitar") return 4;
    if (type == "synth") return 5;
    if (type == "strings") return 6;
    if (type == "horns") return 7;
    return 8;
}

/** Style keys ignore case, spaces and hyphens, so "Boom Bap" and "boombap" agree. */
juce::String styleKeyOf(const juce::String& style)
{
    auto key = style.trim().toLowerCase();
    key.retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789");
    return key;
}

juce::String displayName(const juce::String& type)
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

juce::String defaultStyle(const juce::String& type)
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

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

juce::var copyObject(const juce::var& source)
{
    auto result = makeObject();
    if (auto* from = source.getDynamicObject())
        for (const auto& p : from->getProperties())
            result.getDynamicObject()->setProperty(p.name, p.value);
    return result;
}

void setKey(juce::var& object, const juce::String& key, const juce::var& value)
{
    if (auto* o = object.getDynamicObject())
        o->setProperty(juce::Identifier(key), value);
}

juce::var getKey(const juce::var& object, const juce::String& key, const juce::var& fallback = {})
{
    if (auto* o = object.getDynamicObject())
        if (o->hasProperty(juce::Identifier(key)))
            return o->getProperty(juce::Identifier(key));
    return fallback;
}

bool hasKey(const juce::var& object, const juce::String& key)
{
    auto* o = object.getDynamicObject();
    return o != nullptr && o->hasProperty(juce::Identifier(key));
}

juce::var nodeToVar(const juce::ValueTree& node)
{
    auto result = makeObject();
    for (int i = 0; i < node.getNumProperties(); ++i) {
        const auto name = node.getPropertyName(i);
        result.getDynamicObject()->setProperty(name, node.getProperty(name));
    }
    return result;
}

/** A metric that does not apply reads as JSON null, never as 0. */
juce::var metricOrNull(const std::optional<double>& value)
{
    return value.has_value() ? juce::var(*value) : juce::var();
}

double number(const juce::var& value, double fallback)
{
    if (value.isInt() || value.isInt64() || value.isDouble() || value.isBool())
        return static_cast<double>(value);
    if (value.isString() && value.toString().containsOnly("0123456789.-+eE") && value.toString().isNotEmpty())
        return value.toString().getDoubleValue();
    return fallback;
}

//==============================================================================
// Optional list of drummer style ids omitted from menus while still accepted by validation.
const juce::StringArray kHiddenDrummerStyles {};

juce::StringArray styleListFor(const juce::String& type, bool includeHidden)
{
    if (type == "percussion") return PercussionGenerator::styleIds();
    if (type == "bass") return BassGenerator::styleIds(includeHidden);
    if (type == "keys") return KeysGenerator::styleIds(includeHidden);
    if (type == "guitar") return GuitarGenerator::styleIds();
    if (type == "synth") return SynthPlayerGenerator::styleIds();
    if (type == "strings") return StringsGenerator::styleIds();
    if (type == "horns") return HornsGenerator::styleIds();

    auto ids = kDrummerStyles;
    if (! includeHidden)
        for (const auto& hidden : kHiddenDrummerStyles)
            ids.removeString(hidden);
    return ids;
}

// The styles offered in lists, menus and listing commands.
juce::StringArray stylesFor(const juce::String& type)
{
    return styleListFor(type, false);
}

juce::var drummerRequestVar(const DrummerRequest& request)
{
    auto v = DrummerGenerator::presetToVar(request);
    if (auto* o = v.getDynamicObject())
        for (const auto& key : kDerivedDrummerKeys)
            o->removeProperty(juce::Identifier(key));
    setKey(v, "pieceMask", static_cast<juce::int64>(request.pieceMask));
    return v;
}

DrummerRequest drummerRequestFrom(const juce::var& recipe)
{
    auto request = DrummerGenerator::presetFromVar(recipe);
    if (hasKey(recipe, "pieceMask"))
        request.pieceMask = static_cast<juce::uint32>(static_cast<juce::int64>(getKey(recipe, "pieceMask")));
    return request;
}

/** The player's own request keys with the style's defaults. */
juce::var styleDefaults(const juce::String& type, const juce::String& style)
{
    // A-03 (Owner R20 Q2 b): a new region starts at Humanize 0.35 for every player.
    constexpr double kDefaultHumanize = 0.35;

    if (type == "bass") {
        auto v = BassGenerator::requestToVar(BassGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    if (type == "keys") {
        auto v = KeysGenerator::requestToVar(KeysGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    if (type == "synth") {
        auto v = SynthPlayerGenerator::requestToVar(SynthPlayerGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    if (type == "percussion") {
        auto v = PercussionGenerator::requestToVar(PercussionGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    if (type == "guitar") {
        auto v = GuitarGenerator::requestToVar(GuitarGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    if (type == "strings") {
        auto v = StringsGenerator::requestToVar(StringsGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    if (type == "horns") {
        auto v = HornsGenerator::requestToVar(HornsGenerator::defaultsForStyle(style));
        setKey(v, "humanize", kDefaultHumanize);
        return v;
    }

    DrummerRequest request;
    request.style = style;
    // A3-07: the electronic rules profiles ship at Humanize 0.1; every other player at 0.35.
    request.humanize = DrummerGenerator::isElectronicStyle(style) ? 0.1 : kDefaultHumanize;
    request.fills = 0.35;
    auto v = drummerRequestVar(request);
    setKey(v, "drumMap", "gm");
    setKey(v, "engine", "auto");   // auto plays real drummers' phrases when the corpus covers the style, else the rules
    setKey(v, "drummer", 0);       // 0 lets the engine pick a persona, 1..10 pins one
    return v;
}

/** The band keys every player carries. */
juce::var commonDefaults(const juce::String& type, const juce::String& style, double bpm)
{
    auto v = makeObject();
    setKey(v, "type", type);
    setKey(v, "generatorVersion", PlayerController::generatorVersion);
    setKey(v, "generatorRevision", PlayerController::kGeneratorRevision);
    setKey(v, "swing", PlayerController::defaultSwingFor(type, style, bpm));
    // A3-07: boom bap and UK garage expose their swing on the 16th grid.
    const auto drummerStyle = styleKeyOf(style);
    setKey(v, "swingSixteenths", type == "drummer"
                                 && (drummerStyle == "boombap" || drummerStyle == "ukgarage"));
    setKey(v, "swingLock", false);
    setKey(v, "fillLock", false);
    setKey(v, "followTrackId", type == "drummer" ? juce::String() : juce::String("auto"));
    setKey(v, "followChords", true);
    setKey(v, "chordSource", "global");
    // W5b: play the style default even when a Chord track exists. Kept across style changes.
    setKey(v, "ignoreTrackChords", false);
    // W0-6: a control key, never stored. Only an explicit changePatch true in a style change call
    // loads the style's patch; the default leaves the loaded chain and the drum map alone.
    setKey(v, "changePatch", false);
    setKey(v, "presetId", juce::String());
    setKey(v, "lengthBeats", 0.0);              // 0 lets bars * beatsPerBar decide the region length

    // Plan 22 Z8: every recipe key the later waves use, with the defaults that reproduce
    // today's behaviour. Nothing reads them yet, except the validator and describeParams.
    // A2-03 (R20 DR4, Owner Q7 a): Phrase Variation ships at 0.3 for a new Drummer region.
    // Existing regions keep the value stored in their recipe.
    setKey(v, "variation", type == "drummer" ? 0.3 : 0.0);
    setKey(v, "hatOpenness", 0.5);
    setKey(v, "percussion", "off");
    setKey(v, "tempoMode", "auto");
    setKey(v, "kickComplexity", -1);             // -1 follows the global Complexity
    setKey(v, "snareComplexity", -1);
    setKey(v, "hatComplexity", -1);
    setKey(v, "percComplexity", -1);
    setKey(v, "pattern.kickSnare", juce::String());
    setKey(v, "pattern.hats", juce::String());
    setKey(v, "pattern.cymbals", juce::String());
    setKey(v, "pattern.toms", juce::String());
    setKey(v, "pattern.percussion", juce::String());
    setKey(v, "slideMode", "pitchBend");
    setKey(v, "slideRange", 2);
    setKey(v, "pickupHits", false);
    setKey(v, "lockMode", "auto");
    setKey(v, "lhStyle", "auto");
    setKey(v, "rhMode", "commonTone");
    setKey(v, "movement", 0.5);
    setKey(v, "lfo.sync", "region");
    setKey(v, "lfo.shape", "sine");
    setKey(v, "lfo.depth", 0.0);
    setKey(v, "lfo.rate", 1.0);                  // UNVERIFIED units, cycles per beat when synced
    setKey(v, "lfo.cc", 74);
    setKey(v, "lfo.targets", "cc");
    setKey(v, "pump.amount", 0.0);
    setKey(v, "pump.shape", 2.0);                // UNVERIFIED exponent range
    setKey(v, "fillSeed", -1);                   // -1 follows the region seed
    setKey(v, "takeSeeds", juce::String());
    setKey(v, "takePins", juce::String());       // seeds pinned through every newTake
    setKey(v, "takeActive", -1);                 // index of the active seed in takeSeeds
    setKey(v, "brushMode", "off");
    setKey(v, "snareMode", "auto");              // auto, center, rimshot, sideStick (U-03)
    setKey(v, "tomsMode", "on");                 // on, fillsOnly, off (U-03)
    return v;
}

juce::StringArray allowedKeys(const juce::String& type)
{
    juce::StringArray keys;
    for (const auto& source : { styleDefaults(type, defaultStyle(type)), commonDefaults(type, defaultStyle(type), 120.0) })
        if (auto* o = source.getDynamicObject())
            for (const auto& p : o->getProperties())
                keys.addIfNotAlreadyThere(p.name.toString());
    keys.removeString("type");
    keys.removeString("generatorVersion");
    keys.removeString("generatorRevision");
    return keys;
}

/** Clamps every value through the player's own normaliser and the common ranges. */
juce::var normaliseRecipe(const juce::String& type, const juce::var& recipe)
{
    auto result = copyObject(recipe);
    juce::var clamped;
    if (type == "bass")
        clamped = BassGenerator::requestToVar(BassGenerator::normalised(BassGenerator::requestFromVar(recipe)));
    else if (type == "keys")
        clamped = KeysGenerator::requestToVar(KeysGenerator::normalised(KeysGenerator::requestFromVar(recipe)));
    else if (type == "synth")
        clamped = SynthPlayerGenerator::requestToVar(
            SynthPlayerGenerator::normalised(SynthPlayerGenerator::requestFromVar(recipe)));
    else if (type == "percussion")
        clamped = PercussionGenerator::requestToVar(
            PercussionGenerator::normalised(PercussionGenerator::requestFromVar(recipe)));
    else if (type == "guitar")
        clamped = GuitarGenerator::requestToVar(
            GuitarGenerator::normalised(GuitarGenerator::requestFromVar(recipe)));
    else if (type == "strings")
        clamped = StringsGenerator::requestToVar(
            StringsGenerator::normalised(StringsGenerator::requestFromVar(recipe)));
    else if (type == "horns")
        clamped = HornsGenerator::requestToVar(
            HornsGenerator::normalised(HornsGenerator::requestFromVar(recipe)));
    else
        clamped = drummerRequestVar(drummerRequestFrom(recipe));

    if (auto* o = clamped.getDynamicObject())
        for (const auto& p : o->getProperties())
            result.getDynamicObject()->setProperty(p.name, p.value);

    // K3a: the generators' own normalisers know only their built-in styles and turn anything else
    // into their default, which would turn a played (phrase bank) style back into a rule style.
    {
        const auto given = getKey(recipe, "style").toString();
        juce::String playedPart, playedGenre;
        if (PhraseBank::parseStyleId(given, playedPart, playedGenre))
            setKey(result, "style", given);
    }

    setKey(result, "bars", juce::jlimit(1, kMaxPlayerBars,
                                        static_cast<int>(std::lround(number(getKey(result, "bars"), 4.0)))));
    setKey(result, "lengthBeats", juce::jlimit(0.0, 1024.0, number(getKey(result, "lengthBeats"), 0.0)));
    setKey(result, "swing", juce::jlimit(0.0, 1.0, number(getKey(result, "swing"), 0.0)));
    setKey(result, "feel", juce::jlimit(-1.0, 1.0, number(getKey(result, "feel"), 0.0)));
    setKey(result, "humanize", juce::jlimit(0.0, 1.0, number(getKey(result, "humanize"), 0.5)));
    setKey(result, "type", type);
    setKey(result, "generatorVersion", PlayerController::generatorVersion);
    setKey(result, "generatorRevision", PlayerController::kGeneratorRevision);
    return result;
}

/** Checks keys and values before anything changes. Returns an empty string when fine. */
juce::String validateParams(const juce::String& type, const juce::var& params, const te::Edit& edit,
                            const te::Track* ownTrack)
{
    if (params.isVoid() || params.isUndefined())
        return {};

    auto* object = params.getDynamicObject();
    if (object == nullptr)
        return "params must be an object";

    const auto allowed = allowedKeys(type);

    for (const auto& p : object->getProperties()) {
        const auto key = p.name.toString();
        if (kControlKeys.contains(key))
            continue;
        if (!allowed.contains(key))
            return "unknown key '" + key + "' for a " + type + " region; allowed: " + allowed.joinIntoString(", ");
    }

    if (hasKey(params, "style")) {
        const auto style = getKey(params, "style").toString();
        const bool knownBuiltin = styleListFor(type, true).contains(style);
        const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(type);
        const bool knownExempla = exemplaInst.isNotEmpty() && ExemplaLibrary::shared().hasStyle(exemplaInst, style);
        // K3a: a played style names a bank genre, and the bank may simply not exist yet, so any
        // well formed played id is accepted and the dispatch falls back when the bank lacks it.
        juce::String playedPart, playedGenre;
        const bool knownPlayed = PhraseBank::parseStyleId(style, playedPart, playedGenre);
        // Validation accepts hidden styles too, so saved projects still load.
        if (! knownBuiltin && ! knownExempla && ! knownPlayed)
            return "unknown " + type + " style '" + style + "'; styles: " + stylesFor(type).joinIntoString(", ");
    }

    if (hasKey(params, "chordSource")) {
        const auto source = getKey(params, "chordSource").toString();
        if (source != "global" && source != "region")
            return "chordSource must be global or region";
    }

    if (hasKey(params, "drumMap") && !DrumMap::ids().contains(getKey(params, "drumMap").toString()))
        return "unknown drumMap; maps: " + DrumMap::ids().joinIntoString(", ");

    if (hasKey(params, "engine")) {
        const auto engine = getKey(params, "engine").toString();
        if (engine != "auto" && engine != "groove" && engine != "rules")
            return "engine must be auto, groove or rules";
    }

    if (hasKey(params, "followTrackId")) {
        const auto id = getKey(params, "followTrackId").toString();
        if (id.isNotEmpty() && id != "auto") {
            auto* track = te::findTrackForID(edit, te::EditItemID::fromString(id));
            if (track == nullptr)
                return "followTrackId names no track";
            if (track == ownTrack)
                return "a region cannot follow its own track";

            // Reject indirect follow cycles (A follows B follows A)
            if (ownTrack != nullptr) {
                std::set<juce::String> seen;
                seen.insert(ownTrack->itemID.toString());
                juce::String cursor = track->itemID.toString();
                for (int hops = 0; hops < 32 && cursor.isNotEmpty(); ++hops) {
                    if (!seen.insert(cursor).second)
                        return "followTrackId would create a follow cycle";

                    juce::String nextFollow;
                    if (auto* t = dynamic_cast<te::ClipTrack*>(te::findTrackForID(edit, te::EditItemID::fromString(cursor)))) {
                        for (auto* c : t->getClips()) {
                            if (auto* mc = dynamic_cast<te::MidiClip*>(c)) {
                                if (PlayerController::isPlayerRegion(*mc)) {
                                    const auto resolved = PlayerController::resolvedFollowTrack(*mc);
                                    if (resolved.isValid()) {
                                        nextFollow = resolved.toString();
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    cursor = nextFollow;
                }
            }
        }
    }

    if (const auto problem = PlayerController::validateParamValues(type, params); problem.isNotEmpty())
        return problem;

    return {};
}

void writeRecipe(juce::ValueTree& node, const juce::var& recipe, juce::UndoManager* um)
{
    if (auto* o = recipe.getDynamicObject())
        for (const auto& p : o->getProperties()) {
            if (kControlKeys.contains(p.name.toString()))
                continue;
            if (!node.hasProperty(p.name) || node.getProperty(p.name) != p.value)
                node.setProperty(p.name, p.value, um);
        }
}

//==============================================================================
struct Generated {
    std::vector<PlayerEvent> events;
    juce::String source;   // rules, groove or the generator name
    juce::var choice;      // groove engine choice readback
    juce::var figures;     // N4b: {"bass": {...}} or {"drums": {...}}, the figures this region stated (void when none)
};

/** N4b: a region's stated figures under the kind of its generator, the shape the cross-region memory reads. */
juce::var figureMemoryOf(const char* kind, const juce::var& figures)
{
    if (! figures.isObject())
        return {};

    auto* object = new juce::DynamicObject();
    object->setProperty(juce::Identifier(kind), figures);
    return juce::var(object);
}

PlayerEvent fromDrumNote(const DrumNote& note)
{
    PlayerEvent e;
    if (note.articulation == "cc4") {
        e.kind = PlayerEvent::Kind::controller;
        e.pitch = 4;
        e.value = juce::jlimit(0, 127, note.velocity);
        e.lengthBeats = 0.0;
    } else {
        e.kind = PlayerEvent::Kind::note;
        e.pitch = note.pitch;
        e.velocity = note.velocity;
        e.lengthBeats = note.lengthBeats;
    }
    e.startBeats = note.startBeats;
    e.channel = note.channel;
    e.articulation = note.articulation;
    return e;
}

/** Bars that hold a fill note, as a comma separated list for the PLAYER node receipt. */
juce::String fillBarsText(const std::vector<PlayerEvent>& events, double beatsPerBar)
{
    juce::StringArray bars;

    for (const auto& event : events) {
        if (event.kind != PlayerEvent::Kind::note || ! event.articulation.startsWith("fill"))
            continue;
        const int bar = static_cast<int>(std::floor(event.startBeats / juce::jmax(1.0, beatsPerBar) + 1.0e-9));
        bars.addIfNotAlreadyThere(juce::String(bar));
    }

    return bars.joinIntoString(",");
}

/** A2-04 (R20 I2) and 2H-A09: the spans that actually carry fill notes, as JSON for the
    PLAYER node. One entry per bar that holds fill notes: { bar, startBeats, lengthBeats }.
    A single pass over the events groups them by bar. */
juce::var fillSpansOf(const std::vector<PlayerEvent>& events, double beatsPerBar)
{
    const double barLength = juce::jmax(1.0, beatsPerBar);
    struct Span {
        double start = 0.0;
        double end = 0.0;
    };
    std::map<int, Span> byBar;

    for (const auto& event : events) {
        if (event.kind != PlayerEvent::Kind::note || !event.articulation.startsWith("fill"))
            continue;

        const int bar = static_cast<int>(std::floor(event.startBeats / barLength + 1.0e-9));
        const double end = event.startBeats + juce::jmax(0.01, event.lengthBeats);
        const auto found = byBar.find(bar);

        if (found == byBar.end()) {
            byBar.emplace(bar, Span { event.startBeats, end });
        } else {
            found->second.start = juce::jmin(found->second.start, event.startBeats);
            found->second.end = juce::jmax(found->second.end, end);
        }
    }

    juce::Array<juce::var> spans;

    for (const auto& [bar, span] : byBar) {
        auto* object = new juce::DynamicObject();
        object->setProperty("bar", bar);
        object->setProperty("startBeats", span.start);
        object->setProperty("lengthBeats", span.end - span.start);
        spans.add(juce::var(object));
    }

    return juce::var(spans);
}

/** A-07: the mean position of the off-eighth onsets inside their beat, as a fraction of
    the beat. 0.5 is even eighths, two thirds a triplet. Used as the drummer's measuredSwing
    receipt, which its followers read. */
double measuredSwingOfEvents (const std::vector<PlayerEvent>& events)
{
    double sum = 0.0;
    int count = 0;

    for (const auto& event : events) {
        if (event.kind != PlayerEvent::Kind::note)
            continue;

        const double frac = event.startBeats - std::floor (event.startBeats + 1.0e-9);

        // 2H-A04 / PL-C2: off-eighth band (0.52, 0.72) keeps swung jazz eighths from being
        // diluted by straight 0.50 eighths while excluding straight 16th 0.75 subdivisions.
        if (frac > 0.52 && frac < 0.72) {
            sum += frac;
            ++count;
        }
    }

    return count > 0 ? sum / static_cast<double>(count) : 0.5;
}

/** N1: the drums' own rests and heartbeat, applied after either drum engine. A rest bar has no drum
    note that starts in it, so a pickup or push the engine placed there is dropped. A breakdown from
    its third bar on is a heartbeat: whatever the engine wrote there is dropped, and the drums play a
    kick on the bar's first beat and on its middle beat, with no fill, no percussion and no other
    piece. Both drum engines pass through here, so the rule holds for each. */
void applyDrumRestsAndHeartbeat(std::vector<DrumNote>& notes, const BandContext& context, int bars)
{
    const auto& heartbeat = context.decisions.drumHeartbeat;
    const auto& rests = context.decisions.layOut;
    if (heartbeat.empty() && rests.empty())
        return;

    const double barLength = juce::jmax(1.0, context.beatsPerBar());
    const auto flaggedIn = [](const std::vector<bool>& flags, int bar) {
        return bar >= 0 && static_cast<std::size_t>(bar) < flags.size() && flags[static_cast<std::size_t>(bar)];
    };
    const auto isHeartbeatBar = [&](int bar) { return flaggedIn(heartbeat, bar); };

    notes.erase(std::remove_if(notes.begin(), notes.end(),
                               [&](const DrumNote& note) {
                                   const int bar = static_cast<int>(std::floor(juce::jmax(0.0, note.startBeats) / barLength + 1.0e-9));
                                   return flaggedIn(rests, bar) || isHeartbeatBar(bar);
                               }),
                notes.end());

    for (int bar = 0; bar < bars; ++bar) {
        if (! isHeartbeatBar(bar))
            continue;

        const double barStart = static_cast<double>(bar) * barLength;
        std::vector<double> kickBeats { barStart };
        if (barLength >= 2.0)
            kickBeats.push_back(barStart + 0.5 * barLength);

        for (const double beat : kickBeats) {
            DrumNote kick;
            kick.pitch = 36;
            kick.startBeats = beat;
            kick.lengthBeats = 0.25;
            kick.velocity = 92;
            kick.channel = 10;
            kick.articulation = "breakdown.heartbeat";
            notes.push_back(kick);
        }
    }
}

Generated generateEvents(const juce::String& type, const juce::var& recipe, const BandContext& context, int bars){
    Generated out;

    // K3a: a played style replays a real phrase from the local bank when the bank has its genre.
    const bool playedRole = type == "bass" || type == "keys" || type == "guitar";
    juce::String playedPart, playedGenre;

    if (playedRole && PhraseBank::parseStyleId(getKey(recipe, "style").toString(), playedPart, playedGenre)
        && PhraseBank::shared().has(playedGenre, type)) {
        auto request = PhrasePlayer::requestFromVar(type, recipe, context);
        request.bars = bars;
        out.events = PhrasePlayer::generate(request, context);
        out.source = "phrase-bank";
        return out;
    }

    if (type == "bass") {
        auto request = BassGenerator::requestFromVar(recipe);
        request.bars = bars;
        juce::var bassFigures;
        out.events = BassGenerator::generate(request, context, &bassFigures);
        out.figures = figureMemoryOf("bass", bassFigures);
        out.source = "bass";
        return out;
    }

    if (type == "keys") {
        auto request = KeysGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = KeysGenerator::generate(request, context);
        out.source = "keys";
        return out;
    }

    if (type == "synth") {
        auto request = SynthPlayerGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = SynthPlayerGenerator::generate(request, context);
        out.source = "synth";
        return out;
    }

    if (type == "percussion") {
        auto request = PercussionGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = PercussionGenerator::generate(request, context);
        out.source = "percussion";
        return out;
    }

    if (type == "guitar") {
        auto request = GuitarGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = GuitarGenerator::generate(request, context);
        out.source = "guitar";
        return out;
    }

    if (type == "strings") {
        auto request = StringsGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = StringsGenerator::generate(request, context);
        out.source = "strings";
        return out;
    }

    if (type == "horns") {
        auto request = HornsGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = HornsGenerator::generate(request, context);
        out.source = "horns";
        return out;
    }

    auto request = drummerRequestFrom(recipe);
    request.bars = bars;
    request.beatsPerBar = juce::jmax(1, static_cast<int>(std::lround(context.beatsPerBar())));
    request.bpm = context.pocket.bpm;

    // U-01 (R20 DR12): the per group pattern is applied after the generator renders, by
    // applyPatternToEvents, so the generator's own pattern pass stays out of the controller
    // path and one rule owns the result.
    for (int group = 0; group < DrumPattern::groupCount; ++group)
        request.pattern.cellStrings[group].clear();
    request.pattern.bars = 1;

    // A2-06 (R20 DR11): tempoMode auto resolves half or double time from the measured family
    // median. The old halfTime and doubleTime flags of an existing region still win.
    {
        const auto mode = PlayerController::resolvedTempoMode(recipe, request.style, context.pocket.bpm,
                                                              request.halfTime, request.doubleTime);
        request.halfTime = mode == "half";
        request.doubleTime = mode == "double";
    }

    const auto engine = getKey(recipe, "engine", "rules").toString();
    std::vector<DrumNote> notes;

    // K3a: a played drum style replaces the region with a bank phrase and its fills.
    {
        juce::String drumPart, drumGenre;

        if (PhraseBank::parseStyleId(getKey(recipe, "style").toString(), drumPart, drumGenre)
            && PhraseBank::shared().has(drumGenre, "drums")) {
            auto phraseRequest = PhrasePlayer::requestFromVar("drums", recipe, context);
            phraseRequest.bars = bars;
            notes = PhrasePlayer::generateDrums(phraseRequest, context);
            out.source = "phrase-bank";
            applyDrumRestsAndHeartbeat(notes, context, bars);

            for (const auto& note : notes)
                if (!note.muted)
                    out.events.push_back(fromDrumNote(note));

            return out;
        }
    }

    // R20 DR9: the corpus renderer brings its own hats and snare, so a requested brush layer
    // plays through the rules profile; percussion layers on top of either engine.
    const bool layeredRules = request.brushMode != "off";

    // A-05 (R20 DR2): no auto to rules switch. Auto tries the corpus first for every style
    // the library covers, following or not, and only the explicit "rules" engine skips it.
    if (engine != "rules" && ! layeredRules) {
        const auto& library = GrooveLibrary::shared();
        juce::String reason;
        if (library.isLoaded() && DrumGrooveEngine::canServe(request, context, library, &reason)) {
            DrumGrooveOptions options;
            options.drummer = juce::jlimit(0, 10, static_cast<int>(number(getKey(recipe, "drummer"), 0.0)));
            DrumGrooveChoice choice;
            notes = DrumGrooveEngine::generate(request, context, library, options, &choice);
            out.source = "groove";
            out.choice = choice.toVar();
            out.figures = figureMemoryOf("drums", choice.figures);

            if (request.percussion != "off") {
                const double barLength = juce::jmax(1.0, context.beatsPerBar());
                const double limitBeats = context.regionLengthBeats > 0.0 ? context.regionLengthBeats
                                                                          : static_cast<double>(bars) * barLength;
                const auto intensityShift = static_cast<int>(std::lround((request.intensity - 0.5) * 20.0));
                std::set<int> fillBars;
                for (const auto& n : notes)
                    if (n.articulation.startsWith("fill"))
                        fillBars.insert(static_cast<int>(std::floor(juce::jmax(0.0, n.startBeats) / barLength + 1.0e-9)));

                const auto isMasked = [&](DrumPiece p) {
                    const auto bit = static_cast<unsigned int>(p);
                    return bit < 32u && ((request.pieceMask >> bit) & 1u) == 0u;
                };

                for (int bar = 0; bar < bars; ++bar) {
                    if (static_cast<std::size_t>(bar) < context.decisions.layOut.size()
                        && context.decisions.layOut[static_cast<std::size_t>(bar)])
                        continue;
                    if (fillBars.count(bar) > 0)
                        continue;

                    const double barStart = static_cast<double>(bar) * barLength;
                    juce::String mode = request.percussion;
                    if (mode == "auto") {
                        const double energy = juce::jlimit(0.0, 1.0, context.energyAt(barStart + 0.5 * barLength));
                        mode = energy >= 0.78 ? "claps" : (energy >= 0.60 ? "tambourine" : "off");
                    }

                    if (mode == "shaker" && !isMasked(DrumPiece::shaker)) {
                        const double cx = request.percComplexity >= 0.0 ? request.percComplexity : request.complexity;
                        const double step = request.percComplexity < 0.0 ? 0.25 : (cx >= 0.66 ? 0.25 : (cx >= 0.33 ? 0.5 : 1.0));
                        for (double pos = 0.0; pos < barLength - 1.0e-6; pos += step) {
                            const double beat = barStart + pos;
                            if (beat >= limitBeats - 0.01)
                                break;
                            DrumNote pn;
                            pn.pitch = 70;
                            pn.startBeats = beat;
                            pn.lengthBeats = 0.1;
                            pn.velocity = juce::jlimit(25, 118, 62 + intensityShift);
                            pn.channel = 10;
                            pn.articulation = "percussion.shaker";
                            notes.push_back(pn);
                        }
                    } else if (mode == "tambourine" && !isMasked(DrumPiece::tambourine)) {
                        const auto* sec = context.sectionAt(barStart);
                        const bool chorus = sec != nullptr && sec->role == SectionRole::chorus;
                        const double step = chorus ? 0.5 : 1.0;
                        for (double pos = chorus ? 0.0 : 1.0; pos < barLength - 1.0e-6; pos += step) {
                            if (!chorus && std::abs(pos - 1.0) > 1.0e-4 && std::abs(pos - (barLength - 1.0)) > 1.0e-4)
                                continue;
                            const double beat = barStart + pos;
                            if (beat >= limitBeats - 0.01)
                                break;
                            DrumNote pn;
                            pn.pitch = 54;
                            pn.startBeats = beat;
                            pn.lengthBeats = 0.12;
                            pn.velocity = juce::jlimit(28, 122, 86 + intensityShift);
                            pn.channel = 10;
                            pn.articulation = "percussion.tambourine";
                            notes.push_back(pn);
                        }
                    } else if (mode == "claps" && !isMasked(DrumPiece::clap)) {
                        for (double pos : { 1.0, barLength >= 4.0 ? 3.0 : barLength - 1.0 }) {
                            if (pos >= barLength - 1.0e-6)
                                continue;
                            const double beat = barStart + pos;
                            if (beat >= limitBeats - 0.01)
                                break;
                            DrumNote pn;
                            pn.pitch = 39;
                            pn.startBeats = beat;
                            pn.lengthBeats = 0.15;
                            pn.velocity = juce::jlimit(32, 124, 96 + intensityShift);
                            pn.channel = 10;
                            pn.articulation = "percussion.clap";
                            notes.push_back(pn);
                        }
                    }
                }
            }
        } else {
            auto why = makeObject();
            setKey(why, "served", false);
            setKey(why, "reason", library.isLoaded() ? reason : juce::String("groove library not found"));
            out.choice = why;
        }
    }

    if (out.source.isEmpty()) {
        notes = DrummerGenerator::generate(request, context);
        out.source = "rules";

        // A-04: the why text names the rules profile, its own or the rock fall back.
        if (out.choice.getDynamicObject() == nullptr)
            out.choice = makeObject();

        const auto genInfo = DrummerGenerator::lastGenerationInfo();
        const bool exemplaUsed = genInfo.rulesProfile.startsWith("exempla:");
        const bool dedicated = exemplaUsed || DrummerGenerator::hasDedicatedProfile(request.style) || context.isOddMeter();
        setKey(out.choice, "served", false);
        setKey(out.choice, "rulesProfile", exemplaUsed ? genInfo.rulesProfile
                                                       : (dedicated ? (DrummerGenerator::hasDedicatedProfile(request.style)
                                                                           ? request.style.trim().toLowerCase()
                                                                           : juce::String("oddMeter"))
                                                                    : juce::String("rock")));

        auto reason = getKey(out.choice, "reason").toString();
        if (reason.isEmpty())
            reason = layeredRules ? "the brush layer only plays on the rules profile"
                                  : "the corpus cannot serve " + request.style;
        reason += exemplaUsed ? ("; the Exempla profile " + genInfo.rulesProfile + " plays it")
                              : (dedicated ? (context.isOddMeter() && ! DrummerGenerator::hasDedicatedProfile(request.style)
                                                  ? juce::String("; the odd-meter rules layer plays it")
                                                  : "; the rules profile for " + request.style + " plays it")
                                           : "; the rock rules profile plays it");
        setKey(out.choice, "reason", reason);
    }

    applyDrumRestsAndHeartbeat(notes, context, bars);

    for (const auto& note : notes)
        if (!note.muted)
            out.events.push_back(fromDrumNote(note));

    return out;
}

/** A kit without a piece plays the closest piece it has, else the hit is dropped. */
int kitNoteFor(const DrumMap& kit, DrumPiece piece, int gmPitch)
{
    static const std::vector<std::pair<DrumPiece, std::vector<DrumPiece>>> fallbacks {
        { DrumPiece::snareGhost, { DrumPiece::snare } },
        { DrumPiece::snareRim, { DrumPiece::snare } },
        { DrumPiece::rim, { DrumPiece::sideStick, DrumPiece::snare } },
        { DrumPiece::sideStick, { DrumPiece::rim, DrumPiece::snare } },
        { DrumPiece::clap, { DrumPiece::snare } },
        { DrumPiece::rideBell, { DrumPiece::ride, DrumPiece::crash } },
        { DrumPiece::ride, { DrumPiece::hatClosed } },
        { DrumPiece::china, { DrumPiece::crash } },
        { DrumPiece::hatPedal, { DrumPiece::hatClosed } },
        { DrumPiece::hatOpen, { DrumPiece::hatClosed } },
        { DrumPiece::tomHigh, { DrumPiece::tomMid, DrumPiece::tomLow } },
        { DrumPiece::tomMid, { DrumPiece::tomHigh, DrumPiece::tomLow } },
        { DrumPiece::tomLow, { DrumPiece::tomMid, DrumPiece::tomHigh } },
    };

    if (piece == DrumPiece::other)
        return gmPitch;
    if (kit.hasPiece(piece))
        return kit.noteFor(piece, gmPitch);

    for (const auto& [from, options] : fallbacks)
        if (from == piece)
            for (auto option : options)
                if (kit.hasPiece(option))
                    return kit.noteFor(option, gmPitch);

    return -1;
}

struct WriteStats {
    int notes = 0;
    int controllers = 0;
    int pitchBends = 0;
    int droppedForKit = 0;
    int octaveFolds = 0;       // N6d: notes moved by whole octaves onto a key the SFZ bank sounds
    int droppedOutOfRange = 0; // K1: chord notes left out because the instrument has no key for them
    bool batched = false;      // A3-10: the sequence was rebuilt offline and swapped in one step
};

/** The sounding keys of the SFZ bank a pitched player's track plays, and the offset that maps
    a written note to its key (N6d). Inactive when the track has no starter with a known SFZ. */
struct SfzKeyFit {
    bool active = false;
    int offset = 0;
    StarterInstrumentPlugin::SfzKeyLayout layout;
};

SfzKeyFit sfzKeyFitFor(te::MidiClip& clip)
{
    SfzKeyFit fit;
    auto* track = dynamic_cast<te::AudioTrack*>(clip.getTrack());
    auto* starter = track != nullptr ? track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() : nullptr;

    if (starter == nullptr)
        return fit;

    const juce::File file(starter->getSfzPath());

    if (! file.existsAsFile() || ! file.hasFileExtension(".sfz"))
        return fit;

    fit.layout = StarterInstrumentPlugin::sfzFileKeyLayout(file);

    if (! fit.layout.valid)
        return fit;

    fit.offset = fit.layout.noteOffset + starter->getSfzNoteOffset();
    fit.active = true;
    return fit;
}

/** The written pitch closest in octaves to `pitch` whose sounding key the bank plays. Notes the bank
    already sounds, and notes with no playable octave, come back unchanged. */
int foldIntoSoundingKeys(int pitch, const SfzKeyFit& fit)
{
    if (fit.layout.soundsAt(pitch + fit.offset))
        return pitch;

    for (int octave = 1; octave <= 10; ++octave)
        for (const int direction : { 1, -1 }) {
            const int candidate = pitch + direction * 12 * octave;

            if (candidate >= 0 && candidate <= 127 && fit.layout.soundsAt(candidate + fit.offset))
                return candidate;
        }

    return pitch;
}

WriteStats writeEvents(te::MidiClip& clip, const juce::String& type,
                       const std::vector<PlayerEvent>& events, double regionLengthBeats,
                       double bpm, juce::UndoManager* um)
{
    KANTUS_ZONE("Player writeEvents");
    WriteStats stats;
    const bool drums = type == "drummer";
    const auto gm = DrumMap::generalMidi();
    // A2-05 and 2H-A01: a region outside a kit still reads its map through drumMapFor, so the
    // SFZ kit calibration applies to the velocities written into the clip.
    const auto kit = PlayerController::drumMapFor(clip);
    const double limitBeats = juce::jmax(0.25, regionLengthBeats);
    const double minNoteGapBeats = players::msToBeats(8.0, juce::jmax(20.0, bpm));

    // A note must not ring into the next note of the same pitch: a sustained Keys or external
    // VST3 voice cuts early when it does. Keep keyswitches separate from notes so they do not
    // cancel real pitched notes, and preserve corpus snare flams wider than 8 ms while
    // trimming lengths strictly inside [0, limitBeats].
    std::vector<double> noteLengths(events.size(), 0.01);
    std::vector<bool> droppedSamePitch(events.size(), false);
    std::vector<bool> eventDropped(events.size(), false);
    // N6d: a pitched player writes only keys its SFZ bank sounds. Folded pitches are fixed here, before
    // the same pitch rule, so that rule sees the notes that are written.
    const auto keyFit = drums ? SfzKeyFit {} : sfzKeyFitFor(clip);
    std::vector<int> foldedPitch(events.size(), -1);
    // K1: percussion is never octave-folded. A conga folded an octave lands on a ride or a
    // cymbal key and plays over the drummer. Each hit goes through the kit's drum map by
    // role (no cross-piece fallbacks: a clap must not become a snare), and a hit the kit
    // has no key for is dropped and counted.
    // W5b: hand percussion (congas, bongos, claves...) is not a role, so it never passes through
    // as its GM number: the kit must declare it, else it is dropped. A kit's hand percussion
    // table is read first, so a GM maracas can be the kit's maracas rather than its shaker.
    const bool percussion = type == "percussion";
    std::vector<int> percussionPitch(events.size(), -1);
    const auto percussionKeyFor = [&](int gmPitch) {
        int pitch = kit.handKeyFor(gmPitch);
        if (pitch < 0) {
            const auto piece = gm.pieceFor(gmPitch);
            if (piece == DrumPiece::other)
                return -1;
            pitch = kit.hasPiece(piece) ? kit.noteFor(piece, gmPitch) : -1;
        }
        if (pitch < 0 || pitch > 127)
            return -1;
        if (keyFit.active && ! keyFit.layout.soundsAt(pitch + keyFit.offset))
            return -1;
        return pitch;
    };

    // K1 (report 58 Q7): chords are re-voiced whole, never note by note. Folding each note on
    // its own moved a cello voice up an octave above the violas and left 80 of 144 string
    // chords with their voices out of order. First the whole part moves by the octave shift
    // that lets the most notes sound, so the voice leading between chords survives; then a
    // chord note that still has no key is dropped when two or more of its chord sound, and
    // only single notes (lines) fold on their own as before.
    std::vector<bool> revoiced(events.size(), false);
    if (keyFit.active && ! percussion) {
        std::vector<std::size_t> noteIdx;
        for (std::size_t i = 0; i < events.size(); ++i)
            if (events[i].kind == PlayerEvent::Kind::note && juce::jmax(0.0, events[i].startBeats) < limitBeats - 0.01)
                noteIdx.push_back(i);
        std::stable_sort(noteIdx.begin(), noteIdx.end(), [&events](std::size_t a, std::size_t b) {
            return events[a].startBeats < events[b].startBeats;
        });

        std::vector<std::vector<std::size_t>> groups;
        for (const auto i : noteIdx) {
            if (! groups.empty() && events[i].startBeats - events[groups.back().front()].startBeats <= 0.02)
                groups.back().push_back(i);
            else
                groups.push_back({ i });
        }
        const bool hasChords = std::any_of(groups.begin(), groups.end(), [](const auto& g) { return g.size() >= 2; });

        if (hasChords) {
            const auto sounds = [&keyFit](int p) { return p >= 0 && p <= 127 && keyFit.layout.soundsAt(p + keyFit.offset); };
            int bestShift = 0, bestCount = -1;
            for (const int shift : { 0, 12, -12, 24, -24 }) {
                int count = 0;
                for (const auto i : noteIdx)
                    count += sounds(events[i].pitch + shift) ? 1 : 0;
                if (count > bestCount) {
                    bestCount = count;
                    bestShift = shift;
                }
            }

            for (const auto& group : groups) {
                int playable = 0;
                for (const auto i : group)
                    playable += sounds(events[i].pitch + bestShift) ? 1 : 0;
                for (const auto i : group) {
                    const int shifted = events[i].pitch + bestShift;
                    revoiced[i] = true;
                    if (sounds(shifted)) {
                        foldedPitch[i] = shifted;
                    } else if (group.size() >= 2 && playable >= 2) {
                        eventDropped[i] = true;
                        ++stats.droppedOutOfRange;
                    } else {
                        foldedPitch[i] = foldIntoSoundingKeys(juce::jlimit(0, 127, shifted), keyFit);
                    }
                }
            }
        }
    }
    {
        struct SamePitchNote {
            std::size_t index;
            bool isKeyswitch;
            int pitch;
            double start;
            double length;
            int velocity;
        };

        std::vector<SamePitchNote> samePitch;

        for (std::size_t i = 0; i < events.size(); ++i) {
            const auto& e = events[i];
            if (e.kind != PlayerEvent::Kind::note && e.kind != PlayerEvent::Kind::keyswitch)
                continue;
            if (eventDropped[i])
                continue; // K1: a chord note the instrument cannot play

            const double start = juce::jmax(0.0, e.startBeats);
            if (start >= limitBeats - 0.01) {
                eventDropped[i] = true;
                continue;
            }

            int pitch = e.pitch;
            if (drums && e.kind == PlayerEvent::Kind::note) {
                pitch = kitNoteFor(kit, gm.pieceFor(e.pitch), e.pitch);
                if (pitch < 0)
                    continue;
            }

            if (percussion && e.kind == PlayerEvent::Kind::note) {
                pitch = percussionKeyFor(e.pitch);
                if (pitch < 0) {
                    eventDropped[i] = true;
                    ++stats.droppedForKit;
                    continue;
                }
                percussionPitch[i] = pitch;
            } else if (revoiced[i]) {
                pitch = foldedPitch[i];
            } else if (keyFit.active && e.kind == PlayerEvent::Kind::note) {
                pitch = foldIntoSoundingKeys(pitch, keyFit);
                foldedPitch[i] = pitch;
            }

            const double maxAvail = juce::jmax(0.01, limitBeats - start);
            const auto length = juce::jmin(maxAvail, juce::jmax(0.01, e.lengthBeats));
            noteLengths[i] = length;
            samePitch.push_back({ i, e.kind == PlayerEvent::Kind::keyswitch,
                                  juce::jlimit(0, 127, pitch), start, length, e.velocity });
        }

        std::stable_sort(samePitch.begin(), samePitch.end(),
                         [](const SamePitchNote& a, const SamePitchNote& b) {
                             if (a.isKeyswitch != b.isKeyswitch)
                                 return !a.isKeyswitch && b.isKeyswitch;
                             if (a.pitch != b.pitch)
                                 return a.pitch < b.pitch;
                             return a.start < b.start;
                         });

        for (std::size_t i = 0; i + 1 < samePitch.size(); ++i) {
            auto& note = samePitch[i];
            const auto& nextNote = samePitch[i + 1];
            if (note.isKeyswitch != nextNote.isKeyswitch || note.pitch != nextNote.pitch)
                continue;

            const double gap = nextNote.start - note.start;

            if (gap < minNoteGapBeats) {
                // Keep the louder hit (or the later one on equal velocity).
                if (note.velocity > nextNote.velocity) {
                    droppedSamePitch[nextNote.index] = true;
                } else {
                    droppedSamePitch[note.index] = true;
                }
                continue;
            }

            const double maxEnd = nextNote.start - 0.01;
            noteLengths[note.index] = juce::jmax(0.01, juce::jmin(note.start + note.length, maxEnd) - note.start);
        }
    }

    // A3-10 (R21 P13): build the whole event list first, then either swap a fresh SEQUENCE
    // in one undoable step or write it incrementally. The offline build also keeps the clip
    // from firing a listener per added note.
    struct PendingEvent {
        bool note = true;
        int pitch = 0;
        int controller = 0;
        int value = 0;
        double start = 0.0;
        double length = 0.0;
        int velocity = 0;
    };

    std::vector<PendingEvent> pending;
    pending.reserve(events.size());
    int pendingNotes = 0;
    int pendingControllers = 0;

    for (std::size_t eventIndex = 0; eventIndex < events.size(); ++eventIndex) {
        if (eventDropped[eventIndex] || droppedSamePitch[eventIndex])
            continue;

        const auto& e = events[eventIndex];
        const double ksPreBeats = (e.kind == PlayerEvent::Kind::keyswitch)
                                      ? players::msToBeats(5.0, juce::jmax(20.0, bpm))
                                      : 0.0;
        const auto start = juce::jmin(juce::jmax(0.0, limitBeats - 0.005),
                                      juce::jmax(0.0, e.startBeats - ksPreBeats));

        switch (e.kind) {
        case PlayerEvent::Kind::note:
        case PlayerEvent::Kind::keyswitch: {
            int pitch = e.pitch;
            int velocity = e.velocity;
            if (drums && e.kind == PlayerEvent::Kind::note) {
                pitch = kitNoteFor(kit, gm.pieceFor(e.pitch), e.pitch);
                if (pitch < 0) {
                    ++stats.droppedForKit;
                    continue;
                }
                velocity = kit.mapVelocity(gm.pieceFor(e.pitch), velocity);
            } else if (percussionPitch[eventIndex] >= 0) {
                pitch = percussionPitch[eventIndex];
                if (const auto piece = gm.pieceFor(e.pitch); piece != DrumPiece::other)
                    velocity = kit.mapVelocity(piece, velocity);
            }

            if (foldedPitch[eventIndex] >= 0) {
                if (foldedPitch[eventIndex] != pitch)
                    ++stats.octaveFolds;
                pitch = foldedPitch[eventIndex];
            }

            PendingEvent write;
            write.note = true;
            write.pitch = juce::jlimit(0, 127, pitch);
            write.start = start;
            write.length = juce::jmin(juce::jmax(0.01, limitBeats - start), noteLengths[eventIndex]);
            write.velocity = juce::jlimit(1, 127, velocity);
            pending.push_back(write);
            ++pendingNotes;
            ++stats.notes;
            break;
        }
        case PlayerEvent::Kind::controller: {
            const int controller = juce::jlimit(0, 127, e.pitch);
            int value = juce::jlimit(0, 127, e.value);
            if (drums && controller == 4 && !kit.getCc4ClosedIsHigh())
                value = 127 - value;

            PendingEvent write;
            write.note = false;
            write.start = start;
            write.controller = controller;
            // Tracktion stores controller values as 14 bit numbers.
            write.value = value << 7;
            pending.push_back(write);
            ++pendingControllers;
            ++stats.controllers;
            break;
        }
        case PlayerEvent::Kind::pitchBend: {
            PendingEvent write;
            write.note = false;
            write.start = start;
            write.controller = te::MidiControllerEvent::pitchWheelType;
            write.value = juce::jlimit(0, 16383, e.value);
            pending.push_back(write);
            ++pendingControllers;
            ++stats.pitchBends;
            break;
        }
        }
    }

    if (regionLengthBeats > 0.02) {
        const double resetBeat = juce::jmax(0.0, regionLengthBeats - 0.005);
        int lastCc11 = -1;
        int lastCc74 = -1;
        int lastCc1 = -1;
        int lastPb = -1;
        bool sawNonDefaultRpnRange = false;

        for (const auto& pw : pending) {
            if (pw.note)
                continue;
            const int v7 = pw.value >> 7;
            if (pw.controller == 11) lastCc11 = v7;
            else if (pw.controller == 74) lastCc74 = v7;
            else if (pw.controller == 1) lastCc1 = v7;
            else if (pw.controller == te::MidiControllerEvent::pitchWheelType) lastPb = pw.value;
            else if (pw.controller == 6 && v7 != 2) sawNonDefaultRpnRange = true;
        }

        auto appendCcReset = [&](int cc, int val14) {
            PendingEvent reset;
            reset.note = false;
            reset.start = resetBeat;
            reset.controller = cc;
            reset.value = val14;
            pending.push_back(reset);
            ++pendingControllers;
            ++stats.controllers;
        };

        if (lastCc11 >= 0 && lastCc11 != 127)
            appendCcReset(11, 127 << 7);
        if (lastCc74 >= 0 && lastCc74 != 64)
            appendCcReset(74, 64 << 7);
        if (lastCc1 >= 0 && lastCc1 != 0)
            appendCcReset(1, 0);
        if (lastPb >= 0 && std::abs(lastPb - 8192) > 16) {
            appendCcReset(te::MidiControllerEvent::pitchWheelType, 8192);
            ++stats.pitchBends;
        }
        if (sawNonDefaultRpnRange) {
            appendCcReset(101, 0);
            appendCcReset(100, 0);
            appendCcReset(6, 2 << 7);
            appendCcReset(38, 0);
            appendCcReset(101, 127 << 7);
            appendCcReset(100, 127 << 7);
        }
    }

    // The pending starts and lengths are quarter beats from the region start. The clip stores engine
    // beats from its content start, so each one converts through its absolute quarter position, and a
    // meter change inside the region lands where the bar map puts it.
    // Spans are converted, not positions, so an x/4 edit writes the pending values exactly as before.
    const auto& tempoSequence = clip.edit.tempoSequence;
    const double regionStartQuarter = clipStartBeat(clip);
    const double contentOffsetEngine = clip.getContentStartBeat().inBeats() - clipStartEngineBeat(clip);

    std::vector<MidiBatchNote> batchNotes;
    std::vector<MidiBatchController> batchControllers;
    batchNotes.reserve(static_cast<std::size_t>(pendingNotes));
    batchControllers.reserve(static_cast<std::size_t>(pendingControllers));

    for (const auto& write : pending) {
        const double offset = juce::jmax(0.0, write.start);
        const double startEngine = playerbeats::quarterSpanToEngine(tempoSequence, regionStartQuarter, offset)
                                   - contentOffsetEngine;
        const double startBeat = juce::jmax(0.0, startEngine);

        if (write.note) {
            MidiBatchNote bn;
            bn.pitch = write.pitch;
            bn.startBeat = startBeat;
            bn.lengthBeats = playerbeats::quarterSpanToEngine(tempoSequence,
                                                              regionStartQuarter + offset,
                                                              write.length);
            bn.velocity = write.velocity;
            bn.colour = 0;
            batchNotes.push_back(bn);
        } else {
            MidiBatchController bc;
            bc.beat = startBeat;
            bc.type = write.controller;
            bc.value = write.value;
            batchControllers.push_back(bc);
        }
    }

    if (clip.getSequence().getSysexEvents().isEmpty()) {
        MidiBatchWriteOptions opts;
        opts.replaceNotes = true;
        opts.replaceControllers = true;
        opts.keepSysex = true;
        stats.batched = writeMidiBatchToClip(clip, batchNotes, batchControllers, opts, um).batched;
    }

    if (!stats.batched) {
        auto& sequence = clip.getSequence();
        sequence.removeAllNotes(um);
        sequence.removeAllControllers(um);
        for (const auto& bn : batchNotes) {
            sequence.addNote(bn.pitch, te::BeatPosition::fromBeats(bn.startBeat),
                             te::BeatDuration::fromBeats(bn.lengthBeats), bn.velocity, bn.colour, um);
        }
        for (const auto& bc : batchControllers) {
            sequence.addControllerEvent(te::BeatPosition::fromBeats(bc.beat), bc.type, bc.value, um);
        }
    }

    return stats;
}

//==============================================================================
// Phase 4 (U-01, U-05, U-06) helpers: seed lists, the merged recipe, the per group
// pattern rule, preview statistics and the inspect extensions.

std::vector<int> seedsFromText(const juce::var& value)
{
    std::vector<int> seeds;
    for (const auto& token : juce::StringArray::fromTokens(value.toString(), ",", "")) {
        const auto trimmed = token.trim();
        if (trimmed.isNotEmpty() && trimmed.containsOnly("0123456789"))
            seeds.push_back(trimmed.getIntValue());
    }
    return seeds;
}

juce::String seedsToText(const std::vector<int>& seeds)
{
    juce::StringArray tokens;
    for (int seed : seeds)
        tokens.add(juce::String(seed));
    return tokens.joinIntoString(",");
}

bool seedListContains(const std::vector<int>& seeds, int seed)
{
    return std::find(seeds.begin(), seeds.end(), seed) != seeds.end();
}

/** The recipe after params, exactly as setParams merges it: a style change resets the
    style keys first, then the given keys land, then everything is clamped. */
juce::var recipeWithParams(const juce::String& type, const juce::var& current,
                           const juce::var& params, const te::Edit& edit, double start)
{
    auto next = copyObject(current);

    const auto newStyle = getKey(params, "style", getKey(current, "style")).toString();
    const bool styleChanged = hasKey(params, "style") && newStyle != getKey(current, "style").toString();

    if (styleChanged && ! static_cast<bool>(getKey(params, "keepSettingsOnStyleChange", false))) {
        const auto defaults = styleDefaults(type, newStyle);
        const bool fillLock = static_cast<bool>(getKey(current, "fillLock", false));
        if (auto* o = defaults.getDynamicObject())
            for (const auto& p : o->getProperties()) {
                const auto key = p.name.toString();
                if (kKeptOnStyleChange.contains(key))
                    continue;
                if (fillLock && (key == "fills" || key == "fillComplexity"))
                    continue;
                setKey(next, key, p.value);
            }
        if (! static_cast<bool>(getKey(current, "swingLock", false)) && ! hasKey(params, "swing"))
            setKey(next, "swing", PlayerController::defaultSwingFor(type, newStyle, bpmAtQuarter(edit, start)));
    }

    if (auto* given = params.getDynamicObject()) {
        for (const auto& p : given->getProperties())
            if (! kControlKeys.contains(p.name.toString()) && p.name.toString() != "actor")
                setKey(next, p.name.toString(), p.value);

        auto mirrorLfoAndPump = [&](const char* dotted, const char* camel) {
            if (hasKey(params, dotted) && ! hasKey(params, camel))
                setKey(next, camel, getKey(params, dotted));
            else if (hasKey(params, camel) && ! hasKey(params, dotted))
                setKey(next, dotted, getKey(params, camel));
        };
        mirrorLfoAndPump("lfo.shape", "lfoShape");
        mirrorLfoAndPump("lfo.sync", "lfoSync");
        mirrorLfoAndPump("lfo.rate", "lfoRate");
        mirrorLfoAndPump("lfo.cc", "lfoController");
        mirrorLfoAndPump("pump.amount", "pumpAmount");
        mirrorLfoAndPump("pump.shape", "pumpShape");

        if (hasKey(params, "lfo.depth") && ! hasKey(params, "lfoDepth")) {
            const double depth01 = juce::jlimit(0.0, 1.0, number(getKey(params, "lfo.depth"), 0.0));
            setKey(next, "lfoDepth", static_cast<int>(std::lround(depth01 * 63.0)));
            if (! hasKey(params, "lfoEnabled"))
                setKey(next, "lfoEnabled", depth01 > 0.0);
        } else if (hasKey(params, "lfoDepth") && ! hasKey(params, "lfo.depth")) {
            const double depth01 = juce::jlimit(0.0, 1.0, number(getKey(params, "lfoDepth"), 0.0) / 63.0);
            setKey(next, "lfo.depth", depth01);
            if (! hasKey(params, "lfoEnabled"))
                setKey(next, "lfoEnabled", depth01 > 0.0);
        } else if (hasKey(params, "lfoEnabled") && ! static_cast<bool>(getKey(params, "lfoEnabled", true))
                   && ! hasKey(params, "lfo.depth")) {
            setKey(next, "lfo.depth", 0.0);
        }
    }

    return normaliseRecipe(type, next);
}

// R20 DR12: one pattern string per piece group, `.` off, `1` probable and `2` main.
constexpr int kPatternCellCount = 16;
constexpr int kPatternGroupCount = 5;

const char* const kPatternRecipeKeys[kPatternGroupCount] {
    "pattern.kickSnare", "pattern.hats", "pattern.cymbals", "pattern.toms", "pattern.percussion"
};

/** Group of a drum role for a pattern row. Ride and china count as cymbals. */
int patternGroupForPiece(DrumPiece piece) noexcept
{
    switch (piece) {
        case DrumPiece::kick:
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::snareRim:
        case DrumPiece::sideStick:
        case DrumPiece::rim:
            return 0;
        case DrumPiece::hatClosed:
        case DrumPiece::hatPedal:
        case DrumPiece::hatOpen:
            return 1;
        case DrumPiece::ride:
        case DrumPiece::rideBell:
        case DrumPiece::crash:
        case DrumPiece::china:
            return 2;
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:
            return 3;
        case DrumPiece::shaker:
        case DrumPiece::tambourine:
        case DrumPiece::clap:
            return 4;
        default:
            return -1;
    }
}

/** The piece a forced main cell plays when the generator wrote nothing in its group. */
DrumPiece defaultPatternPiece(int group, int cell, int bar) noexcept
{
    if (group == 0)
        return (cell == 4 || cell == 12) ? DrumPiece::snare : DrumPiece::kick;
    if (group == 1)
        return DrumPiece::hatClosed;
    if (group == 2)
        return cell == 0 ? DrumPiece::crash : DrumPiece::ride;
    if (group == 3) {
        const int rotation = ((bar % 3) + 3) % 3;
        return rotation == 0 ? DrumPiece::tomHigh : (rotation == 1 ? DrumPiece::tomMid : DrumPiece::tomLow);
    }
    return DrumPiece::shaker;
}

/** UNVERIFIED accent velocity for a main pattern cell the generator left silent; the table
    velocities of R20 DR12 are not measured here. */
constexpr int kPatternAccentVelocity = 112;

/** Applies the recipe's per group pattern to generated events, after the generator renders
    and before the clip is written (R20 DR12). Mains are forced, off cells are removed and
    probable cells keep with probability max(0, 2 * (complexity - 0.5)), drawn from the
    region seed so the same region always bakes the same notes. */
void applyPatternToEvents(const juce::String& type, const juce::var& recipe,
                          const std::vector<PlayerEvent>& events, std::vector<PlayerEvent>& out,
                          int bars, double beatsPerBar)
{
    out = events;

    if (type != "drummer" || bars <= 0)
        return;

    std::array<juce::String, kPatternGroupCount> patterns;
    bool anyPattern = false;

    for (int group = 0; group < kPatternGroupCount; ++group) {
        patterns[static_cast<std::size_t>(group)] = getKey(recipe, kPatternRecipeKeys[group]).toString();
        anyPattern = anyPattern || patterns[static_cast<std::size_t>(group)].isNotEmpty();
    }

    if (! anyPattern)
        return;

    const double barLength = juce::jmax(1.0, beatsPerBar);
    const double complexity = juce::jlimit(0.0, 1.0, number(getKey(recipe, "complexity"), 0.5));
    const double probableChance = juce::jmax(0.0, 2.0 * (complexity - 0.5));
    const auto seed = static_cast<std::uint32_t>(number(getKey(recipe, "seed"), 1.0));
    const auto gm = DrumMap::generalMidi();

    auto symbolAt = [&patterns](int group, int bar, int cell) -> char {
        const auto& text = patterns[static_cast<std::size_t>(group)];
        if (text.isEmpty())
            return '\0'; // no pattern for this group: leave it alone
        const int len = text.length();
        const int patBars = juce::jmax(1, (len + kPatternCellCount - 1) / kPatternCellCount);
        const int idx = ((bar % patBars) * kPatternCellCount + cell) % len;
        return text[idx];
    };

    auto drawPasses = [seed, probableChance](int group, int bar, int cell) {
        if (probableChance <= 0.0)
            return false;
        return players::unit(seed, static_cast<std::uint32_t>(bar + 1),
                             static_cast<std::uint32_t>(group * kPatternCellCount + cell),
                             players::tag("patternPost")) < probableChance;
    };

    std::set<std::tuple<int, int, int>> present;
    std::vector<bool> removed(out.size(), false);

    for (std::size_t i = 0; i < out.size(); ++i) {
        const auto& event = out[i];
        if (event.kind != PlayerEvent::Kind::note)
            continue;

        const int group = patternGroupForPiece(gm.pieceFor(event.pitch));
        if (group < 0)
            continue;

        const int bar = static_cast<int>(std::floor(juce::jmax(0.0, event.startBeats) / barLength + 1.0e-9));
        if (bar < 0 || bar >= bars)
            continue;

        const double inBar = event.startBeats - static_cast<double>(bar) * barLength;
        const int cell = juce::jlimit(0, kPatternCellCount - 1,
                                      static_cast<int>(std::llround(inBar * kPatternCellCount / barLength)));
        const char symbol = symbolAt(group, bar, cell);

        if (symbol == '\0')
            continue;

        if (symbol == '.') {
            removed[i] = true;
        } else if (symbol == '1') {
            if (! drawPasses(group, bar, cell))
                removed[i] = true;
            else
                present.insert({ bar, group, cell });
        } else {
            present.insert({ bar, group, cell });
        }
    }

    std::vector<PlayerEvent> kept;
    kept.reserve(out.size());

    for (std::size_t i = 0; i < out.size(); ++i)
        if (! removed[i])
            kept.push_back(out[i]);

    for (int bar = 0; bar < bars; ++bar) {
        for (int group = 0; group < kPatternGroupCount; ++group) {
            if (patterns[static_cast<std::size_t>(group)].isEmpty())
                continue;

            for (int cell = 0; cell < kPatternCellCount; ++cell) {
                const char sym = symbolAt(group, bar, cell);
                if (sym != '2' && !(sym == '1' && drawPasses(group, bar, cell)))
                    continue;
                if (present.count({ bar, group, cell }) > 0)
                    continue;

                const auto piece = defaultPatternPiece(group, cell, bar);
                const int pitch = gm.noteFor(piece, -1);
                if (pitch < 0)
                    continue;

                PlayerEvent event;
                event.kind = PlayerEvent::Kind::note;
                event.pitch = pitch;
                event.startBeats = juce::jlimit(0.0, static_cast<double>(bars) * barLength - 0.01,
                                                static_cast<double>(bar) * barLength
                                                    + static_cast<double>(cell) * barLength / kPatternCellCount);
                event.lengthBeats = group == 1 ? 0.12 : 0.25;
                event.velocity = kPatternAccentVelocity;
                event.articulation = sym == '2' ? "pattern.main" : "pattern.probable";
                kept.push_back(event);
            }
        }
    }

    std::stable_sort(kept.begin(), kept.end(), [](const PlayerEvent& a, const PlayerEvent& b) {
        if (std::abs(a.startBeats - b.startBeats) > 1.0e-9)
            return a.startBeats < b.startBeats;
        return a.pitch < b.pitch;
    });

    out = std::move(kept);
}

/** The bars whose generated events carry fill notes, for a stable fill splice. */
std::vector<int> fillBarsOfEvents(const std::vector<PlayerEvent>& events, double beatsPerBar)
{
    std::set<int> bars;
    const double barLength = juce::jmax(1.0, beatsPerBar);

    for (const auto& event : events)
        if (event.kind == PlayerEvent::Kind::note && event.articulation.startsWith("fill"))
            bars.insert(static_cast<int>(std::floor(juce::jmax(0.0, event.startBeats) / barLength + 1.0e-9)));

    return std::vector<int>(bars.begin(), bars.end());
}

/** U-06 / PL-H3: replaces the fill portion of previous fill bars with a candidate rendered
    from the fill seed, preserving pre-fill groove beats and keeping base fills if the candidate
    did not emit a fill in that bar. Everything outside fill bars is untouched. */
std::vector<PlayerEvent> spliceFillEvents(const std::vector<PlayerEvent>& base,
                                          const std::vector<PlayerEvent>& candidate,
                                          const std::vector<int>& fillBars, double beatsPerBar)
{
    const double barLength = juce::jmax(1.0, beatsPerBar);
    auto barOf = [barLength](const PlayerEvent& event) {
        return static_cast<int>(std::floor(juce::jmax(0.0, event.startBeats) / barLength + 1.0e-9));
    };

    std::map<int, double> barCutBeat;
    for (int bar : fillBars) {
        bool candidateHasFill = false;
        double earliestFill = static_cast<double>(bar + 1) * barLength;

        for (const auto& e : candidate) {
            if (e.kind == PlayerEvent::Kind::note && barOf(e) == bar && e.articulation.startsWith("fill")) {
                candidateHasFill = true;
                earliestFill = juce::jmin(earliestFill, e.startBeats);
            }
        }
        if (! candidateHasFill)
            continue;

        for (const auto& e : base) {
            if (e.kind == PlayerEvent::Kind::note && barOf(e) == bar && e.articulation.startsWith("fill"))
                earliestFill = juce::jmin(earliestFill, e.startBeats);
        }
        barCutBeat[bar] = juce::jmax(static_cast<double>(bar) * barLength, earliestFill - 1.0e-4);
    }

    std::vector<PlayerEvent> result;
    result.reserve(base.size());

    for (const auto& event : base) {
        const auto it = barCutBeat.find(barOf(event));
        if (it == barCutBeat.end() || event.startBeats < it->second)
            result.push_back(event);
    }

    for (const auto& event : candidate) {
        const auto it = barCutBeat.find(barOf(event));
        if (it != barCutBeat.end() && event.startBeats >= it->second)
            result.push_back(event);
    }

    std::stable_sort(result.begin(), result.end(), [](const PlayerEvent& a, const PlayerEvent& b) {
        if (std::abs(a.startBeats - b.startBeats) > 1.0e-9)
            return a.startBeats < b.startBeats;
        return a.pitch < b.pitch;
    });

    return result;
}

/** U-03: snare articulation and toms mode, applied to the generated events. Defaults
    ("auto" and "on") leave the generator's own notes exactly as they were. */
void applyKitModeRules(const juce::String& type, const juce::var& recipe,
                       const std::vector<PlayerEvent>& events, std::vector<PlayerEvent>& out,
                       double beatsPerBar)
{
    out = events;

    if (type != "drummer")
        return;

    const auto snareMode = getKey(recipe, "snareMode", "auto").toString();
    const auto tomsMode = getKey(recipe, "tomsMode", "on").toString();

    if (snareMode == "auto" && tomsMode == "on")
        return;

    const auto gm = DrumMap::generalMidi();
    const int sideStickPitch = gm.noteFor(DrumPiece::sideStick, 37);
    const int rimshotPitch = gm.noteFor(DrumPiece::snareRim, 40);

    std::set<int> fillBars;
    const double barLength = juce::jmax(1.0, beatsPerBar);

    for (const auto& event : events)
        if (event.kind == PlayerEvent::Kind::note && event.articulation.startsWith("fill"))
            fillBars.insert(static_cast<int>(std::floor(juce::jmax(0.0, event.startBeats) / barLength + 1.0e-9)));

    std::vector<PlayerEvent> kept;
    kept.reserve(events.size());

    for (auto event : events) {
        if (event.kind != PlayerEvent::Kind::note) {
            kept.push_back(event);
            continue;
        }

        const auto piece = gm.pieceFor(event.pitch);

        if (tomsMode != "on"
            && (piece == DrumPiece::tomLow || piece == DrumPiece::tomMid || piece == DrumPiece::tomHigh)) {
            if (tomsMode == "off")
                continue;

            const int bar = static_cast<int>(std::floor(juce::jmax(0.0, event.startBeats) / barLength + 1.0e-9));
            if (fillBars.count(bar) == 0)
                continue;
        }

        if (snareMode != "auto" && event.articulation != "ghost" && event.velocity > 45) {
            if (snareMode == "center" && (piece == DrumPiece::snareRim || piece == DrumPiece::sideStick))
                event.pitch = gm.noteFor(DrumPiece::snare, 38);
            else if (snareMode == "sideStick" && (piece == DrumPiece::snare || piece == DrumPiece::snareRim))
                event.pitch = sideStickPitch;
            else if (snareMode == "rimshot" && (piece == DrumPiece::snare || piece == DrumPiece::sideStick))
                event.pitch = rimshotPitch;
        }

        kept.push_back(event);
    }

    out = std::move(kept);
}

struct PreviewStats {
    int notes = 0;
    int ghosts = 0;
    int dropped = 0;
    double velocitySum = 0.0;
    int lowest = 128;
    int highest = -1;
    std::vector<int> notesPerBar;
};

/** The same pitch mapping and same pitch flam rule writeEvents applies, so a preview count
    matches the notes a real write would bake. */
PreviewStats previewStatsFor(const te::MidiClip& clip, const juce::String& type,
                             const std::vector<PlayerEvent>& events, int bars, double beatsPerBar)
{
    PreviewStats stats;
    stats.notesPerBar.assign(static_cast<std::size_t>(juce::jmax(1, bars)), 0);
    const bool drums = type == "drummer";
    const auto gm = DrumMap::generalMidi();
    const auto kit = drums ? PlayerController::drumMapFor(clip) : DrumMap::generalMidi();

    struct Mapped {
        int pitch = 0;
        double start = 0.0;
        int velocity = 0;
        double barLength = 4.0;
    };

    std::vector<Mapped> mapped;
    const double barLength = juce::jmax(1.0, beatsPerBar);

    for (const auto& event : events) {
        if (event.kind != PlayerEvent::Kind::note)
            continue;

        int pitch = event.pitch;
        if (drums) {
            pitch = kitNoteFor(kit, gm.pieceFor(event.pitch), event.pitch);
            if (pitch < 0) {
                ++stats.dropped;
                continue;
            }
        }
        mapped.push_back({ juce::jlimit(0, 127, pitch), juce::jmax(0.0, event.startBeats),
                           juce::jlimit(1, 127, event.velocity), barLength });
    }

    std::stable_sort(mapped.begin(), mapped.end(), [](const Mapped& a, const Mapped& b) {
        if (a.pitch != b.pitch)
            return a.pitch < b.pitch;
        return a.start < b.start;
    });

    std::vector<bool> dropped(mapped.size(), false);
    for (std::size_t i = 0; i + 1 < mapped.size(); ++i)
        if (mapped[i].pitch == mapped[i + 1].pitch && mapped[i + 1].start - mapped[i].start < 0.03)
            dropped[i] = true;

    for (std::size_t i = 0; i < mapped.size(); ++i) {
        if (dropped[i])
            continue;
        const auto& note = mapped[i];
        ++stats.notes;
        stats.velocitySum += note.velocity;
        stats.lowest = juce::jmin(stats.lowest, note.pitch);
        stats.highest = juce::jmax(stats.highest, note.pitch);
        if (note.velocity < 50)
            ++stats.ghosts;
        const int bar = juce::jlimit(0, bars - 1,
                                     static_cast<int>(std::floor(note.start / barLength + 1.0e-9)));
        ++stats.notesPerBar[static_cast<std::size_t>(bar)];
    }

    return stats;
}

/** R20 K4: a family name for one left hand voicing, read from its interval content. */
juce::String voicingFamilyName(const std::vector<int>& pitches)
{
    if (pitches.empty())
        return "none";
    if (pitches.size() == 1)
        return "single";

    const int low = pitches.front();
    std::set<int> intervals;
    for (int pitch : pitches)
        intervals.insert(pitch - low);

    if (pitches.size() == 2 && intervals.count(12) > 0)
        return "rootOctave";
    if (pitches.size() == 2 && intervals.count(7) > 0)
        return "rootFifth";
    if (pitches.size() >= 3 && pitches.size() <= 5
        && (intervals.count(3) > 0 || intervals.count(4) > 0)
        && (intervals.count(10) > 0 || intervals.count(11) > 0))
        return "shell";
    return "closed";
}

/** R20 K2, UNVERIFIED published table: the lowest lower note allowed for an adjacent pair,
    by interval in semitones. Sources differ, so this is the report's starting point. */
int lowIntervalLimitFor(int semitones) noexcept
{
    switch (semitones) {
        case 1: return 52;
        case 2: return 51;
        case 3: return 48;
        case 4: return 46;
        case 5: return 46;
        case 6: return 47;
        case 7: return 34;
        case 8: return 43;
        case 9: return 41;
        case 10: return 41;
        case 11: return 41;
        default: return -1;
    }
}

/** R20 K3, UNVERIFIED conventions: natural 11 on a major or dominant chord, flat 13 on a
    minor seventh, and a minor ninth between two voices outside a dominant b9. */
bool isAvoidNote(int pitchClass, const ChordSpan& chord) noexcept
{
    const int relative = ((pitchClass - chord.rootPc) % 12 + 12) % 12;
    const bool sus = chord.third() < 0;
    const bool dominant = chord.third() == 4 && chord.seventh() == 10;

    if (relative == 5 && ! sus && (chord.third() == 4 || dominant))
        return true;
    if (relative == 8 && chord.third() == 3 && chord.seventh() == 10)
        return true;
    return false;
}

std::vector<te::MidiClip*> playerRegions(te::Edit& edit)
{
    std::vector<te::MidiClip*> result;
    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                if (PlayerController::isPlayerRegion(*midi))
                    result.push_back(midi);
    return result;
}

/** The 64-bit FNV-1a of a text, as 16 hex digits. */
juce::String fnv1aHexOf(const juce::String& text)
{
    static constexpr char digits[] = "0123456789abcdef";
    const auto* bytes = reinterpret_cast<const unsigned char*>(text.toRawUTF8());
    const auto numBytes = text.getNumBytesAsUTF8();
    std::uint64_t h = 14695981039346656037ULL;

    for (std::size_t i = 0; i < numBytes; ++i) {
        h ^= static_cast<std::uint64_t>(bytes[i]);
        h *= 1099511628211ULL;
    }

    juce::String hex;

    for (int shift = 60; shift >= 0; shift -= 4)
        hex += juce::String::charToString(static_cast<juce::juce_wchar>(digits[(h >> shift) & 0xfu]));

    return hex;
}

/** W0-3: a hash of the clip's own notes and controllers. lastEventsHash cannot serve here, because it
    hashes the player events, which carry fields a MIDI note cannot hold. Beats are rounded to a
    millionth so a save and load round trip compares equal. */
juce::String clipContentHashOf(const te::MidiClip& clip)
{
    const auto micro = [](double beats) {
        return juce::String(static_cast<juce::int64>(std::llround(beats * 1.0e6)));
    };

    juce::String text;

    for (const auto* note : clip.getSequence().getNotes())
        if (note != nullptr)
            text << "n" << juce::String(note->getNoteNumber()) << "|" << micro(note->getStartBeat().inBeats())
                 << "|" << micro(note->getLengthBeats().inBeats()) << "|" << juce::String(note->getVelocity())
                 << (note->isMute() ? "m" : "-") << "\n";

    for (const auto* event : clip.getSequence().getControllerEvents())
        if (event != nullptr)
            text << "c" << juce::String(event->getType()) << "|" << micro(event->getBeatPosition().inBeats())
                 << "|" << juce::String(event->getControllerValue()) << "\n";

    // The same 64-bit FNV-1a the player events hash uses, written as 16 hex digits.
    return fnv1aHexOf(text);
}

void sortBandOrder(std::vector<te::MidiClip*>& clips)
{
    std::stable_sort(clips.begin(), clips.end(), [](te::MidiClip* a, te::MidiClip* b) {
        const int ra = typeRank(PlayerController::playerType(*a));
        const int rb = typeRank(PlayerController::playerType(*b));
        if (ra != rb)
            return ra < rb;
        return clipStartBeat(*a) < clipStartBeat(*b);
    });
}


/** The bars and length a region is generated and clipped to. regenerate and the inputs hash both use
    it, so they cannot disagree. */
struct RegionTiming
{
    int bars = 4;
    double lengthBeats = 16.0;
};

/** The longest region at a meter: kMaxPlayerBars bars, or the 1024 beat lengthBeats limit when that is shorter. */
double longestRegionBeats(double beatsPerBar)
{
    return juce::jmin(1024.0, static_cast<double>(kMaxPlayerBars) * beatsPerBar);
}

/** W0-5: an explicit lengthBeats sets the bar count, bars = ceil(lengthBeats / beatsPerBar), and both
    are capped at kMaxPlayerBars. Regions of 64 bars or less are timed exactly as before. */
RegionTiming regionTimingOf(const juce::var& recipe, double beatsPerBar)
{
    const double explicitLength = number(getKey(recipe, "lengthBeats"), 0.0);
    RegionTiming timing;
    if (explicitLength >= 0.25) {
        timing.lengthBeats = juce::jmin(explicitLength, longestRegionBeats(beatsPerBar));
        timing.bars = juce::jlimit(1, kMaxPlayerBars,
                                   static_cast<int>(std::ceil(timing.lengthBeats / beatsPerBar - 1.0e-6)));
    } else {
        timing.bars = juce::jlimit(1, kMaxPlayerBars,
                                   static_cast<int>(std::lround(number(getKey(recipe, "bars"), 4.0))));
        timing.lengthBeats = static_cast<double>(timing.bars) * beatsPerBar;
    }
    return timing;
}

/** W0-4: everything a region's generation reads, as text: the type, the recipe without the keys a
    generate writes back (every key starting with "last", and measuredSwing), the region's start and
    length, and the band context. Two equal texts generate the same notes. */
juce::String generationInputsSignature(const juce::String& type, const juce::var& recipe, double startBeat,
                                       const RegionTiming& timing, const BandContext& context)
{
    juce::String text;
    text << type << "\n" << juce::String(startBeat, 12) << "|" << juce::String(timing.lengthBeats, 12) << "|"
         << juce::String(timing.bars) << "\n";

    if (const auto* object = recipe.getDynamicObject()) {
        juce::StringArray keys;

        for (const auto& property : object->getProperties()) {
            const auto name = property.name.toString();
            if (!name.startsWith("last") && name != "measuredSwing"
                && name != "takeSeeds" && name != "takePins" && name != "takeActive")
                keys.add(name);
        }

        keys.sort(false);

        for (const auto& key : keys)
            text << key << "=" << juce::JSON::toString(object->getProperty(juce::Identifier(key)), true) << "\n";
    }

    text << context.inputsSignature();
    return text;
}

/** W0-4: the inputs hash of a region as it stands, stored as lastInputsHash by every generate. */
juce::String regenerationInputsHashOf(const te::MidiClip& clip)
{
    const auto recipe = nodeToVar(findPlayerNode(clip));
    const double start = clipStartBeat(clip);
    const auto timing = regionTimingOf(recipe, beatsPerBarAtQuarter(clip.edit, start));
    const auto context = PlayerController::contextFor(clip);
    return fnv1aHexOf(generationInputsSignature(PlayerController::playerType(clip), recipe, start, timing, context));
}

/** W0-4: a span of beats, both ends inclusive for the overlap test. */
struct BeatRange
{
    double low = 0.0;
    double high = 0.0;
};

constexpr double kToEndOfEdit = 1.0e9;
constexpr double kTouchEpsilon = 1.0e-6;

/** The regions whose span touches one of the ranges, in band order. A region that only touches an
    edge is checked too: its inputs decide whether it changes. */
std::vector<te::MidiClip*> regionsTouching(te::Edit& edit, const std::vector<BeatRange>& ranges)
{
    std::vector<te::MidiClip*> result;

    for (auto* clip : playerRegions(edit)) {
        const double start = clipStartBeat(*clip);
        const double end = clipEndBeat(*clip);

        for (const auto& range : ranges)
            if (start <= range.high + kTouchEpsilon && end >= range.low - kTouchEpsilon) {
                result.push_back(clip);
                break;
            }
    }

    sortBandOrder(result);
    return result;
}

/** W0-4: regenerates the touched regions whose inputs changed, in band order, and skips the rest.
    A region whose notes changed can change the inputs of its neighbours (fills, followed rhythm),
    so the pass repeats over the spans of the changed regions until nothing changes. The first
    write opens a named step only when no step is open, so the regeneration joins the step of the
    edit that caused it. Returns the regions regenerated. */
int regenerateTouchedRegions(te::Edit& edit, std::vector<BeatRange> ranges)
{
    constexpr int kMaxPasses = 8;
    auto& undoManager = edit.getUndoManager();
    int count = 0;

    for (int pass = 0; pass < kMaxPasses; ++pass) {
        bool outputChanged = false;

        for (auto* clip : regionsTouching(edit, ranges)) {
            const auto stored = findPlayerNode(*clip).getProperty("lastInputsHash").toString();

            const auto recipe = nodeToVar(findPlayerNode(*clip));
            const double start = clipStartBeat(*clip);
            const auto timing = regionTimingOf(recipe, beatsPerBarAtQuarter(clip->edit, start));
            const auto context = PlayerController::contextFor(*clip);
            const auto inputsHash = fnv1aHexOf(generationInputsSignature(
                PlayerController::playerType(*clip), recipe, start, timing, context));

            if (stored.isNotEmpty() && stored == inputsHash)
                continue;

            if (!undo::hasOpenTransaction(undoManager))
                undo::beginTransaction(edit, "Update Komites");

            const auto before = findPlayerNode(*clip).getProperty("lastEventsHash").toString();
            if (!PlayerController::regenerateWithPrebuilt(*clip, {}, false, &context, &inputsHash))
                continue;

            ++count;

            if (findPlayerNode(*clip).getProperty("lastEventsHash").toString() != before) {
                ranges.push_back({ clipStartBeat(*clip), clipEndBeat(*clip) });
                outputChanged = true;
            }
        }

        if (!outputChanged)
            break;
    }

    return count;
}

int regenerateFollowersInQuarters(te::Edit& edit, const te::Track& changedTrack, double startBeat, double endBeat)
{
    std::set<juce::String> visited { changedTrack.itemID.toString() };
    std::vector<juce::String> frontier { changedTrack.itemID.toString() };
    double minBeat = startBeat;
    double maxBeat = endBeat;
    int count = 0;
    const int maxDepth = juce::jmax(8, te::getAudioTracks(edit).size() + 2);

    for (int depth = 0; depth < maxDepth && !frontier.empty(); ++depth) {
        std::vector<te::MidiClip*> candidates;

        for (auto* clip : playerRegions(edit)) {
            const auto* track = clip->getTrack();
            if (track == nullptr || visited.count(track->itemID.toString()) > 0)
                continue;
            if (clipEndBeat(*clip) <= minBeat || clipStartBeat(*clip) >= maxBeat)
                continue;
            const auto follow = PlayerController::resolvedFollowTrack(*clip);
            if (follow.isValid()
                && std::find(frontier.begin(), frontier.end(), follow.toString()) != frontier.end())
                candidates.push_back(clip);
        }

        sortBandOrder(candidates);
        std::vector<juce::String> next;

        for (auto* clip : candidates) {
            minBeat = juce::jmin(minBeat, clipStartBeat(*clip));
            maxBeat = juce::jmax(maxBeat, clipEndBeat(*clip));
            if (PlayerController::regenerate(*clip, {}, false))
                ++count;
            const auto id = clip->getTrack()->itemID.toString();
            if (visited.insert(id).second)
                next.push_back(id);
        }

        frontier = next;
    }

    return count;
}

/** W0-4: the debounced regeneration. Pending ranges are kept per Edit through a SafeSelectable, so an
    Edit destroyed before the timer fires is dropped instead of touched. Message thread only. The
    instance is never destroyed, so a juce::Timer is not torn down during static destruction. */
class RegenerationScheduler final : private juce::Timer
{
public:
    static RegenerationScheduler& instance()
    {
        static auto* scheduler = new RegenerationScheduler();
        return *scheduler;
    }

    void request(te::Edit& edit, BeatRange range)
    {
        prune();

        auto* entry = find(edit);
        if (entry == nullptr) {
            pending.push_back({ te::SafeSelectable<te::Edit>(edit), {} });
            entry = &pending.back();
        }

        entry->ranges.push_back(range);
        startTimer(kDebounceMs);
    }

    bool hasPending(const te::Edit& edit) const
    {
        for (const auto& entry : pending)
            if (static_cast<const te::Edit*>(entry.edit.get()) == &edit)
                return true;

        return false;
    }

    int flush(te::Edit& edit)
    {
        for (auto it = pending.begin(); it != pending.end(); ++it)
            if (it->edit.get() == &edit) {
                auto ranges = std::move(it->ranges);
                pending.erase(it);

                if (pending.empty())
                    stopTimer();

                // The entry is gone before the work runs, so a step opened by the work finds nothing
                // pending and does not come back here.
                return regenerateTouchedRegions(edit, std::move(ranges));
            }

        return 0;
    }

private:
    static constexpr int kDebounceMs = 250;

    struct Pending
    {
        te::SafeSelectable<te::Edit> edit;
        std::vector<BeatRange> ranges;
    };

    std::vector<Pending> pending;

    Pending* find(const te::Edit& edit)
    {
        for (auto& entry : pending)
            if (static_cast<const te::Edit*>(entry.edit.get()) == &edit)
                return &entry;

        return nullptr;
    }

    void prune()
    {
        pending.erase(std::remove_if(pending.begin(), pending.end(),
                                     [](const Pending& entry) { return entry.edit.get() == nullptr; }),
                      pending.end());
    }

    void timerCallback() override
    {
        stopTimer();

        std::vector<Pending> due;
        due.swap(pending);

        for (auto& entry : due)
            if (auto* edit = entry.edit.get())
                regenerateTouchedRegions(*edit, std::move(entry.ranges));
    }
};

/** The drummer's post passes in the order regenerate runs them: the per group pattern, the kit mode
    rules, then the fill seed candidate that replaces only the bars the events call fills. Other
    types pass through unchanged. */
std::vector<PlayerEvent> drummerPostPasses(const juce::String& type, const juce::var& recipe,
                                           const BandContext& context, int bars, double bpb,
                                           std::vector<PlayerEvent> events)
{
    if (type != "drummer")
        return events;

    std::vector<PlayerEvent> patterned;
    applyPatternToEvents(type, recipe, events, patterned, bars, bpb);
    std::vector<PlayerEvent> moded;
    applyKitModeRules(type, recipe, patterned, moded, bpb);
    events = std::move(moded);

    // U-06: a fill seed renders a second candidate and replaces only the bars the previous
    // receipt called fills, so every note outside them stays exactly as it was.
    const int fillSeed = static_cast<int>(std::lround(number(getKey(recipe, "fillSeed"), -1.0)));
    if (fillSeed >= 0) {
        const auto fillBars = fillBarsOfEvents(events, bpb);
        if (! fillBars.empty()) {
            auto fillRecipe = copyObject(recipe);
            setKey(fillRecipe, "seed", fillSeed);
            setKey(fillRecipe, "fillSeed", -1);
            auto candidate = generateEvents(type, fillRecipe, context, bars);
            std::vector<PlayerEvent> candidatePatterned;
            applyPatternToEvents(type, fillRecipe, candidate.events, candidatePatterned, bars, bpb);
            std::vector<PlayerEvent> candidateModed;
            applyKitModeRules(type, fillRecipe, candidatePatterned, candidateModed, bpb);
            events = spliceFillEvents(events, candidateModed, fillBars, bpb);
        }
    }

    return events;
}

} // namespace

//==============================================================================
const juce::Identifier& PlayerController::playerNode()
{
    return kPlayerNode;
}

juce::var PlayerController::fillSpansOfForTest(const std::vector<PlayerEvent>& events, double beatsPerBar)
{
    return fillSpansOf(events, beatsPerBar);
}

bool PlayerController::isPlayerRegion(const te::MidiClip& clip)
{
    return isKnownType(playerType(clip));
}

bool PlayerController::isDrummerRegion(const te::MidiClip& clip)
{
    return playerType(clip) == "drummer";
}

juce::String PlayerController::playerType(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    return node.isValid() ? normaliseType(node.getProperty(kTypeProp).toString()) : juce::String();
}

juce::StringArray PlayerController::playerTypes()
{
    return { "drummer", "percussion", "bass", "keys", "guitar", "synth", "strings", "horns" };
}

bool PlayerController::isKnownType(const juce::String& type)
{
    return playerTypes().contains(normaliseType(type));
}

juce::var PlayerController::getRecipe(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    if (!node.isValid())
        return {};
    auto recipe = nodeToVar(node);
    setKey(recipe, "type", normaliseType(getKey(recipe, "type").toString()));
    return recipe;
}

double PlayerController::defaultSwingFor(const juce::String& type, const juce::String& style, double bpm)
{
    // A3-07: the 16th swing the electronic pockets ship with. UNVERIFIED MPC style
    // percentages: 0.30 reads about 55 percent and 0.50 about 58 percent on the MPC scale.
    const auto drummerStyle = styleKeyOf(style);

    if (type == "drummer" && drummerStyle == "boombap")
        return 0.30;

    if (type == "drummer" && drummerStyle == "ukgarage")
        return 0.50;

    // R20 Sec 10: a shuffle reads as a lilt even before the user touches the Swing knob.
    if (type == "drummer" && drummerStyle == "shuffle")
        return 0.62;   // UNVERIFIED: the swing a shuffle ships with at a medium tempo

    const bool jazz = (type == "drummer" && style == "jazz") || (type == "bass" && style == "uprightJazz")
                      || (type == "keys" && style == "jazzComp");
    if (!jazz)
        return 0.0;

    // Swing 1.0 is a triplet (2:1) long short pair. Friberg and Sundstrom (2002) measured the
    // ratio falling with tempo towards even eighths, so flatten linearly from 100 to 300 BPM.
    const double t = juce::jlimit(0.0, 1.0, (bpm - 100.0) / 200.0);
    return juce::jlimit(0.15, 1.0, 1.0 - 0.85 * t);
}

//==============================================================================
double PlayerController::mpcSwingPercent (double swing)
{
    // BandContext::swungBeat delays the off position by swing * grid / 3. On the 16th
    // grid a full swing (1.0) is a 1/12 beat delay, the triplet, which an MPC calls
    // 66.7 percent. UNVERIFIED mapping: no MPC hardware was measured.
    return juce::jlimit (50.0, 75.0, 50.0 + juce::jlimit (0.0, 1.0, swing) / 0.06);
}

juce::var PlayerController::describeParams(const juce::String& rawType)
{
    const auto type = normaliseType(rawType);
    auto result = makeObject();
    if (!isKnownType(type))
        return result;

    const auto defaults = copyObject(styleDefaults(type, defaultStyle(type)));
    const auto commonVar = commonDefaults(type, defaultStyle(type), 120.0);
    if (auto* common = commonVar.getDynamicObject())
        for (const auto& p : common->getProperties())
            defaults.getDynamicObject()->setProperty(p.name, p.value);

    juce::Array<juce::var> params;
    for (const auto& key : allowedKeys(type)) {
        auto entry = makeObject();
        const auto value = getKey(defaults, key);
        setKey(entry, "name", key);
        setKey(entry, "default", value);
        setKey(entry, "kind", value.isBool() ? "bool" : value.isString() ? "string" : (value.isInt() || value.isInt64()) ? "integer" : "number");

        if (key == "feel" || key == "strum")
            setKey(entry, "range", juce::Array<juce::var> { -1.0, 1.0 });
        else if (key == "kickComplexity" || key == "snareComplexity"
                 || key == "hatComplexity" || key == "percComplexity")
            setKey(entry, "range", juce::Array<juce::var> { -1.0, 1.0 });
        else if (key == "slideRange")
            setKey(entry, "range", juce::Array<juce::var> { 0, 24 });
        else if (key == "lfo.cc")
            setKey(entry, "range", juce::Array<juce::var> { 0, 127 });
        else if (key == "fillSeed")
            setKey(entry, "range", juce::Array<juce::var> { -1, 2147483647 });
        else if (key == "pump.shape")
            setKey(entry, "range", juce::Array<juce::var> { 0.25, 8.0 });
        else if (key == "lfo.rate")
            setKey(entry, "range", juce::Array<juce::var> { 0.0, 20.0 });
        else if (key == "bars")
            setKey(entry, "range", juce::Array<juce::var> { 1, kMaxPlayerBars });
        else if (key == "lengthBeats")
            setKey(entry, "range", juce::Array<juce::var> { 0.0, 1024.0 });
        else if (key == "rate")
            setKey(entry, "range", juce::Array<juce::var> { 1, 8 });
        else if (key == "gate")
            setKey(entry, "range", juce::Array<juce::var> { 0.05, 1.5 });
        else if (key == "octaveRange")
            setKey(entry, "range", juce::Array<juce::var> { 1, 4 });
        else if (key == "phraseLength")
            setKey(entry, "range", juce::Array<juce::var> { 1, 8 });
        else if (key == "slideTime")
            setKey(entry, "range", juce::Array<juce::var> { 0.0, 1.0 });
        else if (key == "capo")
            setKey(entry, "range", juce::Array<juce::var> { 0, 7 });
        else if (value.isDouble() && key != "seed")
            setKey(entry, "range", juce::Array<juce::var> { 0.0, 1.0 });

        if (key == "style")
            setKey(entry, "values", stylesFor(type));
        else if (key == "chordSource")
            setKey(entry, "values", juce::StringArray { "global", "region" });
        else if (key == "followTrackId")
            setKey(entry, "values", juce::StringArray { "", "auto", "<trackId>" });
        else if (key == "drumMap")
            setKey(entry, "values", DrumMap::ids());
        else if (key == "engine")
            setKey(entry, "values", juce::StringArray { "auto", "groove", "rules" });
        else if (key == "percussion")
            setKey(entry, "values", juce::StringArray { "off", "tambourine", "shaker", "claps", "auto" });
        else if (key == "tempoMode")
            setKey(entry, "values", juce::StringArray { "auto", "normal", "half", "double" });
        else if (key == "slideMode")
            setKey(entry, "values", juce::StringArray { "pitchBend", "studioBass", "overlap" });
        else if (key == "lockMode")
            setKey(entry, "values", juce::StringArray { "auto", "kickOnly", "snareSpace", "off" });
        else if (key == "lhStyle")
            setKey(entry, "values", juce::StringArray { "auto", "followRightHand", "sustainOnly",
                                                        "rootFifthOctave", "broken", "stride" });
        else if (key == "rhMode")
            setKey(entry, "values", juce::StringArray { "commonTone", "fixedInversion" });
        else if (key == "lfo.sync")
            setKey(entry, "values", juce::StringArray { "region", "chord", "beats", "free", "random" });
        else if (key == "lfo.shape")
            setKey(entry, "values", juce::StringArray { "sine", "triangle", "saw", "square", "random" });
        else if (key == "lfo.targets")
            setKey(entry, "values", juce::StringArray { "cc", "velocity", "length", "cc+velocity",
                                                        "cc+length", "velocity+length", "all" });
        else if (key == "brushMode")
            setKey(entry, "values", juce::StringArray { "off", "taps", "sweep", "auto" });
        else if (key == "snareMode")
            setKey(entry, "values", juce::StringArray { "auto", "center", "rimshot", "sideStick" });
        else if (key == "tomsMode")
            setKey(entry, "values", juce::StringArray { "on", "fillsOnly", "off" });

        params.add(entry);
    }

    setKey(result, "type", type);
    setKey(result, "displayName", displayName(type));
    setKey(result, "params", params);
    setKey(result, "controlKeys", kControlKeys);
    return result;
}

juce::String PlayerController::validateParamValues(const juce::String& type, const juce::var& params)
{
    juce::ignoreUnused(type);

    auto* object = params.getDynamicObject();
    if (object == nullptr)
        return {};

    auto valueOf = [object](const char* name) {
        return object->getProperty(juce::Identifier(name));
    };
    auto hasValue = [&valueOf](const char* name) {
        return !valueOf(name).isVoid();
    };
    auto asNumber = [](const juce::var& value, double& out) {
        if (value.isInt() || value.isInt64() || value.isDouble()) {
            out = static_cast<double>(value);
            return true;
        }
        if (value.isString()) {
            const auto text = value.toString();
            if (text.isNotEmpty() && text.containsOnly("0123456789.-+eE")) {
                out = text.getDoubleValue();
                return true;
            }
        }
        return false;
    };
    auto inRange = [&asNumber](const juce::var& value, double low, double high) {
        double number = 0.0;
        return asNumber(value, number) && number >= low && number <= high;
    };
    auto integerInRange = [&asNumber](const juce::var& value, int low, int high) {
        double number = 0.0;
        if (!asNumber(value, number) || std::floor(number) != number)
            return false;
        return number >= static_cast<double>(low) && number <= static_cast<double>(high);
    };
    auto oneOf = [](const juce::var& value, std::initializer_list<const char*> options) {
        if (!value.isString())
            return false;
        for (const auto* option : options)
            if (value.toString() == option)
                return true;
        return false;
    };
    auto namesOf = [](std::initializer_list<const char*> options) {
        juce::StringArray names;
        for (const auto* option : options)
            names.add(option);
        return names.joinIntoString(", ");
    };
    auto rangeError = [&](const char* key, double low, double high) -> juce::String {
        if (!hasValue(key) || inRange(valueOf(key), low, high))
            return {};
        return juce::String(key) + " must be between " + juce::String(low) + " and " + juce::String(high);
    };
    auto integerError = [&](const char* key, int low, int high) -> juce::String {
        if (!hasValue(key) || integerInRange(valueOf(key), low, high))
            return {};
        return juce::String(key) + " must be a whole number between "
               + juce::String(low) + " and " + juce::String(high);
    };
    auto enumError = [&](const char* key, std::initializer_list<const char*> options) -> juce::String {
        if (!hasValue(key) || oneOf(valueOf(key), options))
            return {};
        return juce::String(key) + " must be one of " + namesOf(options);
    };

    if (const auto problem = rangeError("variation", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("hatOpenness", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("movement", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("pump.amount", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("pump.shape", 0.25, 8.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("lfo.depth", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("lfo.rate", 0.0, 20.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("pumpAmount", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("pumpShape", 0.25, 8.0); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("lfoDepth", 0, 127); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("lfoRate", 0.0, 64.0); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("lfoController", 0, 127); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("lfoCentre", 0, 127); problem.isNotEmpty()) return problem;
    if (const auto problem = enumError("lfoShape", { "auto", "sine", "triangle", "saw", "square", "random" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("lfoSync", { "auto", "region", "chord", "beats", "free", "random" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = rangeError("kickComplexity", -1.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("snareComplexity", -1.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("hatComplexity", -1.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("percComplexity", -1.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("slideRange", 0, 24); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("lfo.cc", 0, 127); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("fillSeed", -1, 2147483647); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("rate", 1, 8); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("gate", 0.05, 1.5); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("octaveRange", 1, 4); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("phraseLength", 1, 8); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("slideTime", 0.0, 8.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("rhythmVariation", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("octaveVariation", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("melodyVariation", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("complexity", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("density", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("strumSpeed", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("palmMute", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("capo", 0, 7); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("swell", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("pizzicato", 0.0, 1.0); problem.isNotEmpty()) return problem;
    if (const auto problem = integerError("bars", 1, kMaxPlayerBars); problem.isNotEmpty()) return problem;
    if (const auto problem = rangeError("lengthBeats", 0.0, 1024.0); problem.isNotEmpty()) return problem;

    if (hasValue("hatRollWindow")) {
        double window = 0.0;
        if (!asNumber(valueOf("hatRollWindow"), window)
            || (window != 0.0 && window != 0.25 && window != 0.5))
            return "hatRollWindow must be 0, 0.25 or 0.5";
    }

    if (hasValue("hatRollRate")) {
        double rate = 0.0;
        if (!asNumber(valueOf("hatRollRate"), rate)
            || (rate != 0.0 && rate != 24.0 && rate != 32.0))
            return "hatRollRate must be 0, 24 or 32";
    }

    if (const auto problem = enumError("percussion", { "off", "tambourine", "shaker", "claps", "auto" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("tempoMode", { "auto", "normal", "half", "double" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("slideMode", { "pitchBend", "studioBass", "overlap" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("lockMode", { "auto", "kickOnly", "snareSpace", "off" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("lhStyle", { "auto", "followRightHand", "sustainOnly",
                                                    "rootFifthOctave", "broken", "stride" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("rhMode", { "commonTone", "fixedInversion" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("lfo.sync", { "region", "chord", "beats", "free", "random" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("lfo.shape", { "sine", "triangle", "saw", "square", "random" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("brushMode", { "off", "taps", "sweep", "auto" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("snareMode", { "auto", "center", "rimshot", "sideStick" });
        problem.isNotEmpty())
        return problem;
    if (const auto problem = enumError("tomsMode", { "on", "fillsOnly", "off" });
        problem.isNotEmpty())
        return problem;

    for (const auto* key : { "pattern.kickSnare", "pattern.hats", "pattern.cymbals",
                             "pattern.toms", "pattern.percussion" }) {
        if (!hasValue(key))
            continue;
        const auto value = valueOf(key);
        if (!value.isString())
            return juce::String(key) + " must be a pattern string";
        const auto text = value.toString();
        if (text.length() > 64 || !text.containsOnly(".12"))
            return juce::String(key) + " must use only . 1 and 2, up to 64 steps";
    }

    if (hasValue("lfo.targets")) {
        const auto value = valueOf("lfo.targets");
        bool valid = value.isString();
        if (valid) {
            const auto text = value.toString().trim();
            if (text == "all") {
                valid = true;
            } else {
                const auto tokens = juce::StringArray::fromTokens(text, "+", "");
                valid = !tokens.isEmpty() && tokens.size() <= 3;
                juce::StringArray seen;
                for (const auto& token : tokens) {
                    const auto trimmed = token.trim();
                    if (trimmed != "cc" && trimmed != "velocity" && trimmed != "length") {
                        valid = false;
                        break;
                    }
                    if (seen.contains(trimmed)) {
                        valid = false;
                        break;
                    }
                    seen.add(trimmed);
                }
            }
        }
        if (!valid)
            return "lfo.targets must name cc, velocity or length, combined with +, or all";
    }

    if (hasValue("takeSeeds")) {
        const auto value = valueOf("takeSeeds");
        if (!value.isString())
            return "takeSeeds must be a comma separated list of seeds";
        const auto text = value.toString().trim();
        if (text.isNotEmpty()) {
            const auto tokens = juce::StringArray::fromTokens(text, ",", "");
            if (tokens.size() > 8)
                return "takeSeeds keeps at most 8 seeds";
            for (const auto& token : tokens) {
                const auto trimmed = token.trim();
                if (trimmed.isEmpty() || !trimmed.containsOnly("0123456789"))
                    return "takeSeeds must be comma separated whole seeds";
            }
        }
    }

    if (const auto problem = integerError("takeActive", -1, 7); problem.isNotEmpty()) return problem;

    if (hasValue("takePins")) {
        const auto value = valueOf("takePins");
        if (!value.isString())
            return "takePins must be a comma separated list of seeds";
        const auto text = value.toString().trim();
        if (text.isNotEmpty()) {
            const auto tokens = juce::StringArray::fromTokens(text, ",", "");
            if (tokens.size() > 8)
                return "takePins keeps at most 8 seeds";
            for (const auto& token : tokens) {
                const auto trimmed = token.trim();
                if (trimmed.isEmpty() || !trimmed.containsOnly("0123456789"))
                    return "takePins must be comma separated whole seeds";
            }
        }
    }

    return {};
}

juce::StringArray PlayerController::knownStyleIds(const juce::String& rawType)
{
    return styleListFor(normaliseType(rawType), true);
}

juce::var PlayerController::describeStyles(const juce::String& rawType)
{
    const auto type = normaliseType(rawType);
    juce::Array<juce::var> styles;

    for (const auto& id : stylesFor(type)) {
        auto entry = makeObject();
        setKey(entry, "id", id);
        if (type == "bass") {
            setKey(entry, "name", BassGenerator::styleDisplayName(id));
            setKey(entry, "description", BassGenerator::styleDescription(id));
            setKey(entry, "gmProgram", BassGenerator::gmProgramForStyle(id));
        } else if (type == "keys") {
            setKey(entry, "name", KeysGenerator::styleDisplayName(id));
            setKey(entry, "description", KeysGenerator::styleDescription(id));
            setKey(entry, "gmProgram", KeysGenerator::gmProgramForStyle(id));
        } else if (type == "synth") {
            setKey(entry, "name", SynthPlayerGenerator::styleDisplayName(id));
            setKey(entry, "description", SynthPlayerGenerator::styleDescription(id));
            setKey(entry, "gmProgram", SynthPlayerGenerator::gmProgramForStyle(id));
        } else if (type == "percussion") {
            setKey(entry, "name", PercussionGenerator::styleDisplayName(id));
            setKey(entry, "description", PercussionGenerator::styleDescription(id));
            setKey(entry, "gmProgram", PercussionGenerator::gmProgramForStyle(id));
        } else if (type == "guitar") {
            setKey(entry, "name", GuitarGenerator::styleDisplayName(id));
            setKey(entry, "description", GuitarGenerator::styleDescription(id));
            setKey(entry, "gmProgram", GuitarGenerator::gmProgramForStyle(id));
        } else if (type == "strings") {
            setKey(entry, "name", StringsGenerator::styleDisplayName(id));
            setKey(entry, "description", StringsGenerator::styleDescription(id));
            setKey(entry, "gmProgram", StringsGenerator::gmProgramForStyle(id));
        } else if (type == "horns") {
            setKey(entry, "name", HornsGenerator::styleDisplayName(id));
            setKey(entry, "description", HornsGenerator::styleDescription(id));
            setKey(entry, "gmProgram", HornsGenerator::gmProgramForStyle(id));
        } else {
            const bool halfTime = id == "halftimerock";
            const bool neoSoul = id == "neosoul";
            setKey(entry, "name", halfTime ? juce::String("Half Time Rock")
                                    : neoSoul ? juce::String("Neo Soul")
                                    : id == "boombap" ? juce::String("Boom Bap")
                                    : id == "ukgarage" ? juce::String("UK Garage")
                                    : id == "drumandbass" ? juce::String("Drum and Bass")
                                    : id == "lofi" ? juce::String("Lo-Fi")
                                    : id == "doomMetal" ? juce::String("Doom Metal")
                                    : id == "deathMetal" ? juce::String("Death Metal")
                                    : id == "triphop" ? juce::String("Trip-Hop")
                                    : id == "idm" ? juce::String("IDM")
                                              : id.substring(0, 1).toUpperCase() + id.substring(1));
            setKey(entry, "grooveFamilies", DrumGrooveEngine::familiesForStyle(id));
        }
        styles.add(entry);
    }

    auto result = makeObject();
    setKey(result, "type", type);
    setKey(result, "styles", styles);
    if (const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(type); exemplaInst.isNotEmpty())
        setKey(result, "exempla", ExemplaLibrary::shared().describeCatalog(exemplaInst));
    if (type == "drummer" || type == "bass" || type == "keys" || type == "guitar")
        setKey(result, "played", PhraseBank::shared().describeCatalog(type == "drummer" ? "drums" : type));
    if (type == "drummer" && GrooveLibrary::shared().isLoaded()) {
        // U-11: neutral persona names and traits, computed only from the measured pocket and
        // busyness. The thresholds are taste, not measured, so they are UNVERIFIED.
        constexpr double kBusyBusyness = 0.62;    // UNVERIFIED
        constexpr double kDynamicBusyness = 0.45; // UNVERIFIED
        constexpr double kPocketMs = 7.0;         // UNVERIFIED, either side of the grid

        auto personas = DrumGrooveEngine::describePersonas(GrooveLibrary::shared());

        if (auto* list = personas.getArray())
            for (auto& persona : *list) {
                const double pocket = number(getKey(persona, "pocketMs"), 0.0);
                const double busy = number(getKey(persona, "busyness"), 0.0);
                const int drummer = static_cast<int>(std::lround(number(getKey(persona, "drummer"), 0.0)));

                const juce::String trait = busy >= kBusyBusyness ? juce::String("busy")
                                           : pocket >= kPocketMs ? juce::String("laid back")
                                           : pocket <= -kPocketMs ? juce::String("tight")
                                           : busy >= kDynamicBusyness ? juce::String("dynamic")
                                                                      : juce::String("steady");

                setKey(persona, "trait", trait);
                setKey(persona, "name", "Drummer " + juce::String(drummer) + ", " + trait);
            }

        setKey(result, "personas", personas);
    }
    return result;
}

//==============================================================================
te::EditItemID PlayerController::resolvedFollowTrack(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    if (!node.isValid())
        return {};

    const auto id = node.getProperty("followTrackId").toString();
    const auto* ownTrack = clip.getTrack();

    if (id.isEmpty())
        return {};

    if (id == "auto")
        return playerType(clip) == "drummer" ? te::EditItemID() : BandContextBuilder::firstDrummerTrack(clip.edit, ownTrack);

    const auto itemId = te::EditItemID::fromString(id);
    auto* track = te::findTrackForID(clip.edit, itemId);
    if (track == nullptr || track == ownTrack)
        return {};
    return itemId;
}

/** N4b: the figures the earlier regions of this clip's track stated, merged so the earliest stated figure of a key
    wins. Read from each earlier clip's last generation (lastFigureMemory), so a region that starts inside a section
    repeats the figure the section's first region stated, whatever its own start. */
juce::var carriedFiguresFor(const te::MidiClip& clip)
{
    const auto* clipTrack = dynamic_cast<const te::ClipTrack*>(clip.getTrack());

    if (clipTrack == nullptr)
        return {};

    const double ownStart = clip.getPosition().getStart().inSeconds();
    std::vector<std::pair<double, const te::MidiClip*>> earlier;

    for (const auto* other : clipTrack->getClips())
        if (const auto* midi = dynamic_cast<const te::MidiClip*>(other); midi != nullptr && midi != &clip) {
            const double start = midi->getPosition().getStart().inSeconds();
            if (start < ownStart - 1.0e-9)
                earlier.push_back({ start, midi });
        }

    std::stable_sort(earlier.begin(), earlier.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    auto* merged = new juce::DynamicObject();

    for (const auto& [start, midi] : earlier) {
        const auto saved = juce::JSON::parse(findPlayerNode(*midi).getProperty("lastFigureMemory").toString());

        for (const char* kind : { "bass", "drums" }) {
            const auto* stored = saved.getDynamicObject() != nullptr
                                     ? saved.getDynamicObject()->getProperty(juce::Identifier(kind)).getDynamicObject()
                                     : nullptr;
            if (stored == nullptr)
                continue;

            auto* into = merged->getProperty(juce::Identifier(kind)).getDynamicObject();
            if (into == nullptr) {
                merged->setProperty(juce::Identifier(kind), juce::var(new juce::DynamicObject()));
                into = merged->getProperty(juce::Identifier(kind)).getDynamicObject();
            }

            for (const auto& property : stored->getProperties())
                if (! into->hasProperty(property.name))
                    into->setProperty(property.name, property.value);
        }
    }

    return merged->getProperties().size() > 0 ? juce::var(merged) : juce::var();
}

BandContext PlayerController::contextFor(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    const auto recipe = nodeToVar(node);
    const double start = clipStartBeat(clip);
    const auto timing = regionTimingOf(recipe, beatsPerBarAtQuarter(clip.edit, start));
    const int bars = timing.bars;
    const double lengthBeats = timing.lengthBeats;

    BandContextBuilder::Options options;
    options.playerType = playerType(clip);
    options.followChords = static_cast<bool>(getKey(recipe, "followChords", true));
    options.chordSource = getKey(recipe, "chordSource", "global").toString();
    options.ignoreChordTrack = static_cast<bool>(getKey(recipe, "ignoreTrackChords", false));
    options.regionChords = node.getChildWithName(BandContextBuilder::regionChordsNode());
    options.followTrackId = resolvedFollowTrack(clip);
    options.swing = number(getKey(recipe, "swing"), 0.0);
    options.swingSixteenths = static_cast<bool>(getKey(recipe, "swingSixteenths", false));
    options.swingLock = static_cast<bool>(getKey(recipe, "swingLock", false));
    options.feel = number(getKey(recipe, "feel"), 0.0);
    options.humanize = number(getKey(recipe, "humanize"), 0.5);
    options.self = &clip;
    options.style = getKey(recipe, "style").toString();

    auto context = BandContextBuilder::build(clip.edit, start, lengthBeats, options);
    context.carriedFigures = carriedFiguresFor(clip);
    return context;
}

namespace {
// W0-4 test hooks: regenerate() counts every region it writes.
std::map<juce::String, int> gRegenerationCounts;
int gRegenerationTotal = 0;
} // namespace

int PlayerController::regenerationCountForTests(const te::MidiClip& clip)
{
    const auto found = gRegenerationCounts.find(clip.itemID.toString());
    return found == gRegenerationCounts.end() ? 0 : found->second;
}

int PlayerController::totalRegenerationCountForTests()
{
    return gRegenerationTotal;
}

void PlayerController::resetRegenerationCountsForTests()
{
    gRegenerationCounts.clear();
    gRegenerationTotal = 0;
}

void PlayerController::regenerateRange(te::Edit& edit, double startBeat, double endBeat)
{
    // The arguments are edit (engine) beats. The scheduler keeps quarter ranges, like the regions.
    const bool finite = std::isfinite(startBeat) && std::isfinite(endBeat);
    const double fromQuarter = finite ? toQuarter(edit, startBeat) : 0.0;
    const double toQuarterEnd = finite ? toQuarter(edit, endBeat) : kToEndOfEdit;
    const BeatRange range = finite
                                ? BeatRange { juce::jmin(fromQuarter, toQuarterEnd), juce::jmax(fromQuarter, toQuarterEnd) }
                                : BeatRange { 0.0, kToEndOfEdit };

    // Off the message thread the timer cannot run, so the work is done now, as regenerateAll did.
    if (!juce::MessageManager::existsAndIsCurrentThread()) {
        regenerateTouchedRegions(edit, { range });
        return;
    }

    RegenerationScheduler::instance().request(edit, range);
}

void PlayerController::beginScheduledEditTransaction(te::Edit& edit, const juce::String& label)
{
    // A burst of the same edit inside the debounce window (the same label, still open, regeneration
    // pending) joins its step, so the regeneration lands in that step and one undo reverts the burst
    // and the notes it changed. A different edit always starts its own step: the pending regeneration
    // is written into the previous step first (undo::beginTransaction flushes it).
    auto& undoManager = edit.getUndoManager();

    if (RegenerationScheduler::instance().hasPending(edit) && undo::hasOpenTransaction(undoManager)
        && undoManager.getUndoDescription() == label)
        return;

    undo::beginTransaction(edit, label);
}

int PlayerController::flushPendingRegeneration(te::Edit& edit)
{
    return RegenerationScheduler::instance().flush(edit);
}

bool PlayerController::regenerate(te::MidiClip& clip, const juce::String& label, bool beginTransaction)
{
    return regenerateWithPrebuilt(clip, label, beginTransaction, nullptr, nullptr);
}

bool PlayerController::regenerateWithPrebuilt(te::MidiClip& clip,
                                              const juce::String& label,
                                              bool beginTransaction,
                                              const BandContext* prebuiltContext,
                                              const juce::String* prebuiltInputsHash)
{
    if (!isPlayerRegion(clip))
        return false;

    auto& edit = clip.edit;
    if (beginTransaction)
        undo::beginTransaction(edit, label);

    auto* um = &edit.getUndoManager();
    auto node = findPlayerNode(clip);
    const auto type = playerType(clip);

    // Regions written before version 3 keep their keys; they gain the band keys on first regenerate.
    // A revision bump only refreshes the stamp, because the recipe already has every key.
    const int storedVersion = static_cast<int>(node.getProperty(kVersionProp, 1));
    const int storedRevision = static_cast<int>(node.getProperty(kRevisionProp, 0));
    const bool upgradedVersion = storedVersion < generatorVersion;

    if (upgradedVersion) {
        const auto common = commonDefaults(type, node.getProperty("style").toString(), bpmAtQuarter(edit, clipStartBeat(clip)));
        if (auto* o = common.getDynamicObject())
            for (const auto& p : o->getProperties())
                if (!node.hasProperty(p.name) && p.name != kVersionProp && p.name != kRevisionProp)
                    node.setProperty(p.name, p.value, um);
        if (type == "drummer" && !node.hasProperty("engine"))
            node.setProperty("engine", "rules", um); // keeps old regions on the rules player
        node.setProperty(kVersionProp, generatorVersion, um);
        node.setProperty(kTypeProp, type, um);
    }

    const bool updatedStamp = upgradedVersion || storedRevision < kGeneratorRevision;
    if (updatedStamp)
        node.setProperty(kRevisionProp, kGeneratorRevision, um);

    const auto recipe = nodeToVar(node);
    const double start = clipStartBeat(clip);
    const double bpb = beatsPerBarAtQuarter(edit, start);
    const auto timing = regionTimingOf(recipe, bpb);
    const int bars = timing.bars;
    const double lengthBeats = timing.lengthBeats;
    const auto ownedContext = (prebuiltContext == nullptr) ? std::optional<BandContext>(contextFor(clip))
                                                           : std::nullopt;
    const auto& context = (prebuiltContext != nullptr) ? *prebuiltContext : *ownedContext;
    const auto inputsHash = (!updatedStamp && prebuiltInputsHash != nullptr)
                                ? *prebuiltInputsHash
                                : fnv1aHexOf(generationInputsSignature(type, recipe, start, timing, context));
    auto generated = generateEvents(type, recipe, context, bars);
    generated.events = drummerPostPasses(type, recipe, context, bars, bpb, std::move(generated.events));
    generated.events = songending::apply(type, getKey(recipe, "style").toString(), context, std::move(generated.events));

    // Baked notes are relative to the content start, so a trimmed start must not shift them.
    if (clip.getPosition().getOffset() > te::TimeDuration())
        clip.setOffset(te::TimeDuration());

    const auto stats = writeEvents(clip, type, generated.events, lengthBeats, context.pocket.bpm, um);

    // K1: what writing had to change to fit the instrument, for inspect and the audit.
    node.setProperty("lastOctaveFolds", stats.octaveFolds, um);
    node.setProperty("lastDroppedOutOfRange", stats.droppedOutOfRange, um);
    if (type == "percussion")
        node.setProperty("lastDroppedForKit", stats.droppedForKit, um);

    // Hits the kit has no pad for (after fallbacks) are dropped; the receipt says how many.
    if (type == "drummer") {
        node.setProperty("lastDroppedForKit", stats.droppedForKit, um);
        node.setProperty("lastFillBars", fillBarsText(generated.events, bpb), um);
        node.setProperty("lastFillSpans",
                         juce::JSON::toString(fillSpansOf(generated.events, bpb), true), um);
        node.setProperty("measuredSwing", measuredSwingOfEvents(generated.events), um);
        // A3-07: the exposed 16th swing value, as an MPC style percentage (UNVERIFIED).
        node.setProperty("lastSwingPercent",
                         mpcSwingPercent(number(getKey(recipe, "swing"), 0.0)), um);
    }

    if (clip.isLooping()) {
        clip.setLoopRangeBeats({ te::BeatPosition::fromBeats(0.0),
                                 te::BeatPosition::fromBeats(playerbeats::quarterSpanToEngine(edit.tempoSequence, start, lengthBeats)) });
    } else {
        clip.setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(toEngine(edit, start + lengthBeats))), false);
    }

    node.setProperty("lastSource", generated.source, um);
    // K1: where the pitched players' chords came from, so the editor can say "no Chord track yet".
    if (type != "drummer" && type != "percussion") {
        node.setProperty("lastChordsSource", context.chordsSource, um);
        node.setProperty("lastChordsDefault", context.chordsDefaultProgression, um);
    }

    // N4b: this region's stated figures, read by the regions that start after it on the same track.
    if (generated.figures.isObject())
        node.setProperty("lastFigureMemory", juce::JSON::toString(generated.figures, true), um);
    else if (node.hasProperty("lastFigureMemory"))
        node.removeProperty("lastFigureMemory", um);
    node.setProperty("lastWriteMode", stats.batched ? "batched" : "incremental", um);
    node.setProperty("lastEventsHash", playerEventsHash(generated.events), um);
    node.setProperty("lastClipHash", clipContentHashOf(clip), um);
    node.setProperty("lastInputsHash", inputsHash, um);
    if (generated.choice.isObject())
        node.setProperty("lastGrooveChoice", juce::JSON::toString(generated.choice, true), um);
    else if (node.hasProperty("lastGrooveChoice"))
        node.removeProperty("lastGrooveChoice", um);
    ++gRegenerationCounts[clip.itemID.toString()];
    ++gRegenerationTotal;
    return true;
}

std::vector<PlayerEvent> PlayerController::generatedEventsFor(const te::MidiClip& clip)
{
    if (!isPlayerRegion(clip))
        return {};

    const auto type = playerType(clip);
    const auto recipe = nodeToVar(findPlayerNode(clip));
    // Quarter start, as regenerate reads it (W1-X8 beat units).
    const double start = clipStartBeat(clip);
    const double bpb = beatsPerBarAtQuarter(clip.edit, start);
    const auto timing = regionTimingOf(recipe, bpb);
    const auto context = contextFor(clip);
    auto generated = generateEvents(type, recipe, context, timing.bars);
    auto events = drummerPostPasses(type, recipe, context, timing.bars, bpb, std::move(generated.events));
    return songending::apply(type, getKey(recipe, "style").toString(), context, std::move(events));
}

bool PlayerController::resizeRegion(te::MidiClip& clip, double newStartBeat, double newLengthBeats,
                                    bool beginTransaction)
{
    if (!isPlayerRegion(clip))
        return false;

    auto& edit = clip.edit;
    if (beginTransaction)
        undo::beginTransaction(edit, "Resize Komites");

    auto* um = &edit.getUndoManager();
    auto node = findPlayerNode(clip);
    const double clampedStart = juce::jmax(0.0, newStartBeat);
    const double bpb = beatsPerBarAt(edit, clampedStart);
    const double clampedLen = juce::jlimit(0.25, longestRegionBeats(bpb), newLengthBeats);
    const double oldStart = clipStartBeat(clip);
    const double oldEnd = clipEndBeat(clip);
    const int bars = juce::jlimit(1, kMaxPlayerBars, static_cast<int>(std::ceil(clampedLen / bpb - 1.0e-6)));

    clip.setStart(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(clampedStart)), false, true);
    clip.setOffset(te::TimeDuration());
    node.setProperty("bars", bars, um);
    node.setProperty("lengthBeats", clampedLen, um);
    regenerate(clip, {}, false);

    if (auto* track = clip.getTrack()) {
        const double clampedStartQuarter = toQuarter(edit, clampedStart);
        const double unionStart = juce::jmin(oldStart, clampedStartQuarter);
        const double unionEnd = juce::jmax(oldEnd, clampedStartQuarter + clampedLen);
        regenerateFollowersInQuarters(edit, *track, unionStart, unionEnd);
    }
    return true;
}

bool PlayerController::syncAfterClipGeometryChange(te::MidiClip& clip, bool beginTransaction)
{
    if (!isPlayerRegion(clip))
        return false;

    auto& edit = clip.edit;
    if (beginTransaction)
        undo::beginTransaction(edit, "Update Komites Region");

    auto* um = &edit.getUndoManager();
    auto node = findPlayerNode(clip);
    const double start = clipStartBeat(clip);
    const double bpb = beatsPerBarAtQuarter(edit, start);
    const double totalLen = juce::jlimit(0.25, longestRegionBeats(bpb), clipEndBeat(clip) - start);

    // Preserve self-follow suppression if the clip was moved onto its own follow target.
    if (const auto follow = resolvedFollowTrack(clip);
        follow.isValid() && clip.getTrack() != nullptr && clip.getTrack()->itemID == follow)
        node.setProperty("followTrackId", "", um);

    if (clip.isLooping()) {
        // Keep the source loop length and followers in sync without collapsing the loop tail.
        regenerate(clip, {}, false);
    } else {
        const int bars = juce::jlimit(1, kMaxPlayerBars, static_cast<int>(std::ceil(totalLen / bpb - 1.0e-6)));
        clip.setOffset(te::TimeDuration());
        node.setProperty("bars", bars, um);
        node.setProperty("lengthBeats", totalLen, um);
        regenerate(clip, {}, false);
    }

    if (auto* track = clip.getTrack())
        regenerateFollowersInQuarters(edit, *track, start, start + totalLen);
    return true;
}

int PlayerController::regenerateAll(te::Edit& edit, bool beginTransaction)
{
    const ScopedMessageTask task("regenerate all players");
    auto regions = playerRegions(edit);
    if (regions.empty())
        return 0;

    if (beginTransaction)
        undo::beginTransaction(edit, "Regenerate Komites");

    sortBandOrder(regions);
    int count = 0;
    for (auto* clip : regions)
        if (regenerate(*clip, {}, false))
            ++count;
    return count;
}

/** Public entry point: edit beats in, quarter beats for the region work. */
int PlayerController::regenerateFollowers(te::Edit& edit, const te::Track& changedTrack,
                                          double startBeat, double endBeat)
{
    return regenerateFollowersInQuarters(edit, changedTrack, toQuarter(edit, startBeat), toQuarter(edit, endBeat));
}

int PlayerController::regenerateChordFollowers(te::Edit& edit, double startBeat, double endBeat,
                                               const juce::String& label, bool beginTransaction)
{
    // Edit beats in; the region tests below compare quarter beats.
    startBeat = toQuarter(edit, startBeat);
    endBeat = toQuarter(edit, endBeat);

    std::vector<te::MidiClip*> targets;
    for (auto* clip : playerRegions(edit)) {
        const auto node = findPlayerNode(*clip);
        if (playerType(*clip) == "drummer" || !static_cast<bool>(node.getProperty("followChords", true)))
            continue;
        if (node.getProperty("chordSource", "global").toString() == "region")
            continue;
        // Include immediately preceding regions because their nextChord lookahead depends on [startBeat, endBeat].
        if (clipEndBeat(*clip) < startBeat - 1.0e-4 || clipStartBeat(*clip) >= endBeat + 1.0e-4)
            continue;
        targets.push_back(clip);
    }

    if (targets.empty())
        return 0;

    if (beginTransaction)
        undo::beginTransaction(edit, label.isNotEmpty() ? label : juce::String("Follow Chords"));

    sortBandOrder(targets);
    int count = 0;
    for (auto* clip : targets) {
        if (regenerate(*clip, {}, false)) {
            ++count;
            if (auto* track = clip->getTrack())
                regenerateFollowersInQuarters(edit, *track, clipStartBeat(*clip), clipEndBeat(*clip));
        }
    }
    return count;
}

//==============================================================================
te::AudioTrack* PlayerController::resolveTargetTrack(te::Track& selected, const juce::String& type,
                                                     juce::String* error)
{
    auto fail = [error](const juce::String& message) -> te::AudioTrack* {
        if (error != nullptr)
            *error = message;
        return nullptr;
    };

    if (DrumMachineKitController::findKitForTrack(selected) != nullptr) {
        if (normaliseType(type) != "drummer")
            return fail("a drum machine kit plays only the Drummer; put the " + displayName(normaliseType(type))
                        + " on its own track");

        if (auto* conductor = DrumMachineKitController::resolveDrummerTarget(selected))
            return conductor;

        return fail("the drum machine kit has no conductor track");
    }

    if (auto* audio = dynamic_cast<te::AudioTrack*>(&selected))
        return audio;

    return fail("Komites needs a MIDI track or a drum machine kit");
}

te::FolderTrack* PlayerController::drumKitFor(const te::MidiClip& clip)
{
    if (auto* track = clip.getTrack())
        return DrumMachineKitController::findKitForTrack(*track);

    return nullptr;
}

DrumMap PlayerController::drumMapFor(const te::MidiClip& clip)
{
    if (auto* kit = drumKitFor(clip))
        return DrumMachineKitController::buildKitDrumMap(*kit);

    const auto player = clip.state.getChildWithName(kPlayerNode);
    const auto id = player.getProperty("drumMap", "gm").toString();
    auto map = DrumMap::byId(id);

    // A2-05 (R20 DR7): the kit's SFZ velocity layers, parsed once at patch load, become a
    // per piece curve on the map. A kit without a calibration keeps the map's own curve.
    const auto& curves = SessionPlayerPatch::pieceCurvesFor(id);

    for (std::size_t i = 0; i < curves.size(); ++i)
        if (! curves[i].points.empty())
            map.setPieceCurve(static_cast<DrumPiece>(i), curves[i]);

    return map;
}

//==============================================================================
te::MidiClip* PlayerController::insertRegion(te::AudioTrack& selected, const InsertOptions& options, juce::String* error)
{
    auto fail = [error](const juce::String& message) -> te::MidiClip* {
        if (error != nullptr)
            *error = message;
        return nullptr;
    };

    const auto type = normaliseType(options.type);
    if (!isKnownType(type))
        return fail("unknown player type '" + options.type + "'; types: drummer, bass, keys");

    juce::String targetError;
    auto* target = resolveTargetTrack(selected, type, &targetError);
    if (target == nullptr)
        return fail(targetError);
    auto& track = *target;

    auto& edit = track.edit;
    if (const auto problem = validateParams(type, options.params, edit, &track); problem.isNotEmpty())
        return fail(problem);

    const double start = juce::jmax(0.0, options.startBeat);
    const double bpm = bpmAt(edit, start);
    const auto style = hasKey(options.params, "style") ? getKey(options.params, "style").toString() : defaultStyle(type);

    auto recipe = copyObject(styleDefaults(type, style));
    const auto commonVar = commonDefaults(type, style, bpm);
    if (auto* common = commonVar.getDynamicObject())
        for (const auto& p : common->getProperties())
            recipe.getDynamicObject()->setProperty(p.name, p.value);
    if (auto* given = options.params.getDynamicObject())
        for (const auto& p : given->getProperties())
            if (!kControlKeys.contains(p.name.toString()))
                recipe.getDynamicObject()->setProperty(p.name, p.value);

    setKey(recipe, "bars", juce::jlimit(1, kMaxPlayerBars, hasKey(options.params, "bars")
                                                              ? static_cast<int>(number(getKey(options.params, "bars"), 4.0))
                                                              : options.bars));
    if (!hasKey(options.params, "seed"))
        setKey(recipe, "seed", static_cast<juce::int64>(juce::Random().nextInt(0x7ffffffe) + 1));
    recipe = normaliseRecipe(type, recipe);

    if (options.beginTransaction)
        undo::beginTransaction(edit, options.label.isNotEmpty() ? options.label
                                                                : "Insert " + displayName(type) + " Region");
    auto* um = &edit.getUndoManager();
    BandContextBuilder::bandBrain(edit, true, um);

    // N2: the song end and the region before the new one depend on this region, so the regions that
    // ended at the song end before it, and the one on this track that ends where it starts, regenerate.
    double previousSongEnd = -1.0;
    for (auto* other : playerRegions(edit))
        previousSongEnd = juce::jmax(previousSongEnd, clipEndBeat(*other));

    const auto timing = regionTimingOf(recipe, beatsPerBarAt(edit, start));
    setKey(recipe, "bars", timing.bars);
    const double lengthBeats = timing.lengthBeats;
    const double startQuarter = toQuarter(edit, start);
    const auto range = te::TimeRange(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start)),
                                     edit.tempoSequence.toTime(te::BeatPosition::fromBeats(toEngine(edit, startQuarter + lengthBeats))));
    const auto name = options.name.isNotEmpty() ? options.name : displayName(type);

    auto clip = track.insertMIDIClip(name, range, nullptr);
    if (clip == nullptr)
        return fail("the engine could not create the region");

    if (type == "drummer")
        clip->setMidiChannel(te::MidiChannel(10));

    juce::ValueTree node(kPlayerNode);
    writeRecipe(node, recipe, nullptr);
    clip->state.appendChild(node, um);

    if (!options.deferRegenerate) {
        regenerate(*clip, {}, false);
        for (auto* other : playerRegions(edit)) {
            if (other == clip.get())
                continue;
            const double otherEnd = clipEndBeat(*other);
            const bool predecessor = other->getTrack() == &track && std::abs(otherEnd - startQuarter) < 0.02;
            const bool endedSong = previousSongEnd > 0.0 && std::abs(otherEnd - previousSongEnd) < 0.02;
            if (predecessor || endedSong)
                regenerate(*other, {}, false);
        }
        regenerateFollowersInQuarters(edit, track, startQuarter, startQuarter + lengthBeats);
    }
    return clip.get();
}

int PlayerController::insertRegionsPerMarker(te::Edit& edit, te::AudioTrack& selected, const juce::String& type,
                                             const juce::var& params, juce::Array<te::MidiClip*>* created,
                                             juce::String* error)
{
    auto markers = MarkerController::getMarkers(edit);
    // K1 (report 58 Q8): with no markers, "per marker" makes one 8-bar region at the song
    // start instead of an empty track and no message.
    if (markers.empty()) {
        MarkerController::MarkerInfo whole;
        whole.startBeat = 0.0;
        whole.lengthBeats = 8.0 * beatsPerBarAt(edit, 0.0);
        markers.push_back(whole);
    }

    auto* target = resolveTargetTrack(selected, normaliseType(type), error);
    if (target == nullptr)
        return 0;
    auto& track = *target;

    if (const auto problem = validateParams(normaliseType(type), params, edit, &track); problem.isNotEmpty()) {
        if (error != nullptr)
            *error = problem;
        return 0;
    }

    undo::beginTransaction(edit, "Insert " + displayName(normaliseType(type)) + " Regions per Marker");

    // Snapshot song end before inserting new marker regions so regions that previously ended the
    // song still get their ending updated once after the batch insert (E3-03).
    double previousSongEnd = -1.0;
    for (auto* existing : playerRegions(edit))
        previousSongEnd = juce::jmax(previousSongEnd, clipEndBeat(*existing));

    // One seed for the whole run keeps the player recognisable from section to section.
    auto shared = copyObject(params);
    if (!hasKey(shared, "seed"))
        setKey(shared, "seed", static_cast<juce::int64>(juce::Random().nextInt(0x7ffffffe) + 1));

    std::vector<te::MidiClip*> insertedClips;
    insertedClips.reserve(markers.size());

    int count = 0;
    for (std::size_t i = 0; i < markers.size(); ++i) {
        const auto& marker = markers[i];
        double length = marker.lengthBeats;
        if (length <= 0.0)
            length = i + 1 < markers.size() ? markers[i + 1].startBeat - marker.startBeat : 0.0;

        const double bpb = beatsPerBarAt(edit, marker.startBeat);
        const double lengthQuarters = length > 0.0 ? playerbeats::engineSpanToQuarters(edit.tempoSequence, marker.startBeat, length) : 0.0;
        const int bars = length > 0.0 ? juce::jmax(1, static_cast<int>(std::lround(lengthQuarters / bpb)))
                                      : juce::jmax(1, static_cast<int>(number(getKey(shared, "bars"), 4.0)));

        InsertOptions options;
        options.type = type;
        options.startBeat = marker.startBeat;
        options.bars = bars;
        options.params = copyObject(shared);
        if (auto* o = options.params.getDynamicObject())
            o->removeProperty("bars");
        options.name = marker.name.isNotEmpty() ? marker.name : displayName(normaliseType(type));
        options.beginTransaction = false;
        options.deferRegenerate = true;

        if (auto* clip = insertRegion(track, options, error)) {
            ++count;
            insertedClips.push_back(clip);
            if (created != nullptr)
                created->add(clip);
        }
    }

    if (!insertedClips.empty()) {
        std::vector<te::MidiClip*> toRegen = insertedClips;
        double minStart = std::numeric_limits<double>::max();
        double maxEnd = -std::numeric_limits<double>::max();

        for (auto* clip : insertedClips) {
            minStart = std::min(minStart, clipStartBeat(*clip));
            maxEnd = std::max(maxEnd, clipEndBeat(*clip));
        }

        for (auto* other : playerRegions(edit)) {
            if (std::find(insertedClips.begin(), insertedClips.end(), other) != insertedClips.end())
                continue;
            const double otherEnd = clipEndBeat(*other);
            const bool endedSong = previousSongEnd > 0.0 && std::abs(otherEnd - previousSongEnd) < 0.02;
            bool isPredecessor = false;
            if (other->getTrack() == &track) {
                for (auto* clip : insertedClips) {
                    if (std::abs(otherEnd - clipStartBeat(*clip)) < 0.02) {
                        isPredecessor = true;
                        break;
                    }
                }
            }
            if (isPredecessor || endedSong) {
                toRegen.push_back(other);
                minStart = std::min(minStart, clipStartBeat(*other));
                maxEnd = std::max(maxEnd, clipEndBeat(*other));
            }
        }

        sortBandOrder(toRegen);
        for (auto* clip : toRegen)
            regenerate(*clip, {}, false);

        regenerateFollowersInQuarters(edit, track, minStart, maxEnd);
    }

    return count;
}

bool PlayerController::setParams(te::MidiClip& clip, const juce::var& params, juce::String* error,
                                 const juce::String& label, bool beginTransaction)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    auto node = findPlayerNode(clip);
    if (!node.isValid() || !isPlayerRegion(clip))
        return fail("not a Komites region");

    const auto type = playerType(clip);
    if (params.getDynamicObject() == nullptr)
        return fail("params must be an object");
    if (const auto problem = validateParams(type, params, clip.edit, clip.getTrack()); problem.isNotEmpty())
        return fail(problem);

    const auto current = nodeToVar(node);
    const double start = clipStartBeat(clip);
    auto next = recipeWithParams(type, current, params, clip.edit, start);
    if (hasKey(params, "bars") && !hasKey(params, "lengthBeats"))
        setKey(next, "lengthBeats", 0.0);
    setKey(next, "bars", regionTimingOf(next, beatsPerBarAtQuarter(clip.edit, start)).bars);

    const bool styleChanged = getKey(next, "style").toString() != getKey(current, "style").toString();

    // W0-6: a patch loads on insert, or on a style change only when the caller passes changePatch
    // in this same call. A stored or defaulted value never reloads the chain, so a user's tweak to
    // the loaded instrument or its managed FX survives. A Drummer style change that keeps the kit
    // also keeps its drum map, unless the new style plays a piece that map cannot: then the patch
    // swap runs as it always did.
    const bool explicitChangePatch = hasKey(params, "changePatch");
    bool loadPatch = styleChanged && explicitChangePatch && static_cast<bool>(getKey(params, "changePatch"));

    if (styleChanged && ! explicitChangePatch && type == "drummer" && ! hasKey(params, "drumMap")) {
        const auto keptMap = getKey(next, "drumMap", "gm").toString();
        const auto missing = SessionPlayerPatch::drummerMissingPiecesOnMap(getKey(next, "style").toString(), keptMap);
        loadPatch = ! missing.isEmpty();
    }

    if (beginTransaction)
        undo::beginTransaction(clip.edit, label.isNotEmpty() ? label : "Adjust " + displayName(type));

    if (loadPatch) {
        if (auto* track = dynamic_cast<te::AudioTrack*>(clip.getTrack())) {
            if (track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr) {
                const auto patch = SessionPlayerPatch::apply(*track, type, getKey(next, "style").toString(), true);
                // W5b: a percussion patch brings its own hand percussion map, as a Drummer's kit does.
                if ((type == "drummer" || type == "percussion") && !hasKey(params, "drumMap") && patch.drumMap.isNotEmpty())
                    setKey(next, "drumMap", patch.drumMap);
            }
        }
    }

    writeRecipe(node, next, &clip.edit.getUndoManager());

    // E3-04 + E3-02: if no generation input changed (for example pinTake metadata edits) and
    // no patch/version upgrade occurred, skip regenerating both this region and its followers.
    // Hash `nodeToVar(node)` (not `next`) so stripped control keys like `changePatch` or
    // `keepSettings` cannot make `lastInputsHash` disagree with `regenerateTouchedRegions`.
    const int storedVersion = static_cast<int>(node.getProperty(kVersionProp, 1));
    const int storedRevision = static_cast<int>(node.getProperty(kRevisionProp, 0));
    const auto storedInputsHash = node.getProperty("lastInputsHash").toString();
    const auto storedRecipe = nodeToVar(node);
    const auto nextContext = contextFor(clip);
    const auto nextTiming = regionTimingOf(storedRecipe, beatsPerBarAtQuarter(clip.edit, start));
    const auto nextInputsHash = fnv1aHexOf(generationInputsSignature(type, storedRecipe, start, nextTiming, nextContext));

    if (!loadPatch && storedVersion >= generatorVersion && storedRevision >= kGeneratorRevision
        && storedInputsHash.isNotEmpty() && storedInputsHash == nextInputsHash)
        return true;

    regenerateWithPrebuilt(clip, {}, false, &nextContext, &nextInputsHash);
    if (auto* track = clip.getTrack())
        regenerateFollowersInQuarters(clip.edit, *track, start, clipEndBeat(clip));
    return true;
}

bool PlayerController::setRegionChords(te::MidiClip& clip, const juce::var& chords, juce::String* error)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    auto node = findPlayerNode(clip);
    if (!node.isValid() || !isPlayerRegion(clip))
        return fail("not a Komites region");

    const auto* list = chords.getArray();
    if (list == nullptr)
        return fail("chords must be an array of { symbol, startBeat, lengthBeats }");

    juce::ValueTree fresh(BandContextBuilder::regionChordsNode());
    const double regionLength = clipEndBeat(clip) - clipStartBeat(clip);

    for (const auto& chord : *list) {
        const auto symbol = getKey(chord, "symbol").toString().trim();
        const double startBeat = number(getKey(chord, "startBeat"), -1.0);
        const double lengthBeats = number(getKey(chord, "lengthBeats"), 0.0);

        if (symbol.isEmpty() || !ComposeEngine::parseChordSymbol(symbol).has_value())
            return fail("cannot read chord symbol '" + symbol + "'");
        if (startBeat < 0.0 || lengthBeats <= 0.0)
            return fail("every chord needs startBeat >= 0 and lengthBeats > 0");
        if (startBeat >= regionLength)
            return fail("chord '" + symbol + "' starts after the region ends");

        juce::ValueTree entry(kChordNode);
        entry.setProperty("symbol", symbol, nullptr);
        entry.setProperty("startBeat", startBeat, nullptr);
        entry.setProperty("lengthBeats", lengthBeats, nullptr);
        fresh.appendChild(entry, nullptr);
    }

    auto& edit = clip.edit;
    auto* um = &edit.getUndoManager();
    undo::beginTransaction(edit, "Set Region Chords");

    auto existing = node.getChildWithName(BandContextBuilder::regionChordsNode());
    if (existing.isValid())
        node.removeChild(existing, um);

    if (fresh.getNumChildren() > 0) {
        node.appendChild(fresh, um);
        node.setProperty("chordSource", "region", um);
    } else {
        node.setProperty("chordSource", "global", um);
    }

    regenerate(clip, {}, false);
    regenerateFollowersInQuarters(edit, *clip.getTrack(), clipStartBeat(clip), clipEndBeat(clip));
    return true;
}

juce::var PlayerController::getRegionChords(const te::MidiClip& clip)
{
    juce::Array<juce::var> result;
    const auto node = findPlayerNode(clip).getChildWithName(BandContextBuilder::regionChordsNode());
    for (const auto& chord : node) {
        auto entry = makeObject();
        setKey(entry, "symbol", chord.getProperty("symbol"));
        setKey(entry, "startBeat", chord.getProperty("startBeat"));
        setKey(entry, "lengthBeats", chord.getProperty("lengthBeats"));
        result.add(entry);
    }
    return result;
}

bool PlayerController::isNoteEditable(const te::MidiClip& clip)
{
    return !isPlayerRegion(clip);
}

juce::String PlayerController::handEditRefusal()
{
    return "Komites notes are generated and cannot be edited by hand. "
           "Use player.convertToMidi to keep the notes as an editable MIDI region, "
           "or player.copyToNewMidiTrack to copy them to a new MIDI track and keep the region live.";
}

juce::String PlayerController::clipContentHash(const te::MidiClip& clip)
{
    return clipContentHashOf(clip);
}

int PlayerController::convertHandEditedRegions(te::Edit& edit, juce::StringArray* convertedIds)
{
    std::vector<te::MidiClip*> edited;

    for (auto* clip : playerRegions(edit)) {
        const auto stored = findPlayerNode(*clip).getProperty("lastClipHash").toString();

        // No stored hash means the region was written before W0-3, so there is nothing to compare.
        if (stored.isNotEmpty() && stored != clipContentHashOf(*clip))
            edited.push_back(clip);
    }

    if (edited.empty())
        return 0;

    undo::beginTransaction(edit, "Convert Edited Komites to MIDI");
    auto* um = &edit.getUndoManager();

    for (auto* clip : edited) {
        clip->state.removeChild(findPlayerNode(*clip), um);

        if (convertedIds != nullptr)
            convertedIds->add(clip->itemID.toString());
    }

    undo::sealOpenTransaction(edit);
    return static_cast<int>(edited.size());
}

bool PlayerController::copyChordsToChordTrack(te::MidiClip& clip, juce::String* error)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Session Player region");

    const auto type = playerType(clip);

    if (type == "drummer" || type == "percussion")
        return fail("only a pitched player has chords to copy");

    auto& edit = clip.edit;
    const auto context = contextFor(clip);

    if (context.chordsSource == "Chord track")
        return fail("the chords already come from the Chord track");

    if (context.chords.empty())
        return fail("this player has no chords to copy");

    // The progression the player plays now, in region relative quarter beats. The Chord track
    // holds engine beats, so each span converts once, here.
    const double regionStart = clipStartBeat(clip);
    std::vector<ChordController::ChordInfo> chords;

    for (const auto& span : context.chords) {
        ChordController::ChordInfo info;
        const double quarterStart = regionStart + span.startBeat;
        info.startBeat = playerbeats::quarterToEngine(edit.tempoSequence, quarterStart);
        info.lengthBeats = playerbeats::quarterSpanToEngine(edit.tempoSequence, quarterStart,
                                                             span.endBeat - span.startBeat);
        info.name = span.symbol;
        chords.push_back(info);
    }

    // One undo step for the chords, the chord source and the regeneration. The batch scope keeps
    // the transactions that the chord and recipe writes open from splitting it.
    undo::beginTransaction(edit, "Copy to Chord Track");
    undo::BatchScope batch;

    const double rangeStart = playerbeats::quarterToEngine(edit.tempoSequence, regionStart);
    const double rangeEnd = playerbeats::quarterToEngine(edit.tempoSequence,
                                                         regionStart + context.regionLengthBeats);

    if (! ChordController::replaceChordsInRange(edit, chords, rangeStart, rangeEnd, "Copy to Chord Track"))
        return fail("the chords could not be written to the Chord track");

    auto params = makeObject();
    setKey(params, "chordSource", "global");
    return setParams(clip, params, error, "Copy to Chord Track", false);
}

bool PlayerController::resetStyleDefaults(te::MidiClip& clip, juce::String* error)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Session Player region");

    const auto recipe = getRecipe(clip);
    const auto type = playerType(clip);
    const auto style = getKey(recipe, "style").toString();
    const bool swingLock = static_cast<bool>(getKey(recipe, "swingLock", false));

    // The region keeps its structure: its length and seed, the track it follows, its chord
    // source, drum kit, preset and locks. Every other knob returns to the style's default.
    static const juce::StringArray kept { "type", "generatorVersion", "generatorRevision", "style", "bars",
                                          "seed", "followTrackId", "chordSource", "channel", "drumMap",
                                          "presetId", "lengthBeats", "swingLock", "fillLock", "changePatch" };
    const double bpm = bpmAtQuarter(clip.edit, clipStartBeat(clip));
    auto params = makeObject();

    for (const auto& defaults : { styleDefaults(type, style), commonDefaults(type, style, bpm) }) {
        if (auto* o = defaults.getDynamicObject())
            for (const auto& p : o->getProperties()) {
                const auto key = p.name.toString();

                if (kept.contains(key) || (swingLock && (key == "swing" || key == "swingSixteenths")))
                    continue;

                setKey(params, key, p.value);
            }
    }

    return setParams(clip, params, error, "Reset Style Defaults");
}

bool PlayerController::convertToMidi(te::MidiClip& clip, const juce::String& label)
{
    auto node = findPlayerNode(clip);
    if (!node.isValid())
        return false;

    const auto txLabel = label.isNotEmpty() ? label
                                            : ("Convert " + displayName(playerType(clip)) + " to MIDI");
    const auto* track = clip.getTrack();
    const double s = clipStartBeat(clip);
    const double e = clipEndBeat(clip);
    undo::beginTransaction(clip.edit, txLabel);
    clip.state.removeChild(node, &clip.edit.getUndoManager());
    if (track != nullptr)
        regenerateFollowersInQuarters(clip.edit, *track, s, e);
    return true;
}

bool PlayerController::convertBarToMidi(te::MidiClip& clip, int barIndexInClip, juce::String* error,
                                        const juce::String& label)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Session Player region");

    auto& edit = clip.edit;
    auto* clipTrack = clip.getClipTrack();

    if (clipTrack == nullptr)
        return fail("the region is not on a clip track that can be split");

    const double originalStart = clipStartBeat(clip);
    const double originalEnd = clipEndBeat(clip);
    const int firstBar = tempoGrid::barNumberForBeat(edit.tempoSequence, clipStartEngineBeat(clip));
    int bars = 0;

    while (bars < 4096
           && tempoGrid::beatForBarNumber(edit.tempoSequence, firstBar + bars) < clipEndEngineBeat(clip) - 1.0e-6)
        ++bars;

    bars = juce::jmax(1, bars);

    if (barIndexInClip < 0 || barIndexInClip >= bars)
        return fail("bar " + juce::String(barIndexInClip) + " is outside the region, which has "
                    + juce::String(bars) + (bars == 1 ? " bar" : " bars"));

    const auto txLabel = label.isNotEmpty() ? label
                                            : ("Convert " + displayName(playerType(clip)) + " Bar to MIDI");
    undo::beginTransaction(edit, txLabel);
    auto* um = &edit.getUndoManager();

    if (bars == 1) {
        if (auto node = findPlayerNode(clip); node.isValid())
            clip.state.removeChild(node, um);

        if (auto* track = clip.getTrack())
            regenerateFollowersInQuarters(edit, *track, originalStart, originalEnd);

        return true;
    }

    const auto timeForEngineBeat = [&edit](double beat) {
        return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
    };

    const bool hasLeft = barIndexInClip > 0;
    const bool hasRight = barIndexInClip < bars - 1;
    const double barStartEngine = tempoGrid::beatForBarNumber(edit.tempoSequence, firstBar + barIndexInClip);
    const double barEndEngine = tempoGrid::beatForBarNumber(edit.tempoSequence, firstBar + barIndexInClip + 1);

    te::MidiClip* before = nullptr;
    te::MidiClip* target = nullptr;
    te::MidiClip* after = nullptr;

    if (! hasLeft) {
        target = &clip;
        after = dynamic_cast<te::MidiClip*>(clipTrack->splitClip(clip, timeForEngineBeat(barEndEngine)));
    } else if (! hasRight) {
        before = &clip;
        target = dynamic_cast<te::MidiClip*>(clipTrack->splitClip(clip, timeForEngineBeat(barStartEngine)));
    } else {
        before = &clip;
        auto* remainder = dynamic_cast<te::MidiClip*>(clipTrack->splitClip(clip, timeForEngineBeat(barStartEngine)));
        target = remainder;

        if (remainder != nullptr)
            after = dynamic_cast<te::MidiClip*>(clipTrack->splitClip(*remainder, timeForEngineBeat(barEndEngine)));
    }

    if (target == nullptr)
        return fail("the engine could not split the region");

    // Keeps only the notes that begin inside the piece, in piece-relative beats. A note that crosses
    // a split boundary stays in the piece it started in, so no new note appears at the boundary.
    auto trimPiece = [&edit, um](te::MidiClip& piece) {
        auto& sequence = piece.getSequence();
        auto& sequenceMap = edit.tempoSequence;
        const double contentStart = sequenceMap.toBeats(piece.getPosition().getStartOfSource()).inBeats();
        const double startEngine = sequenceMap.toBeats(piece.getPosition().getStart()).inBeats();
        const double endEngine = sequenceMap.toBeats(piece.getPosition().getEnd()).inBeats();
        const double shift = startEngine - contentStart;
        const double spanBeats = endEngine - startEngine;
        juce::Array<juce::ValueTree> toRemove;

        // Remove in absolute beats, before the shift: Tracktion clamps a negative note start
        // to zero, which would turn every earlier note into a duplicate at the boundary.
        for (auto* note : sequence.getNotes()) {
            const double absolute = contentStart + note->getStartBeat().inBeats();

            if (absolute < startEngine - 1.0e-4 || absolute >= endEngine - 1.0e-4)
                toRemove.add(note->state);
        }

        for (auto* event : sequence.getControllerEvents()) {
            const double absolute = contentStart + event->getBeatPosition().inBeats();

            if (absolute < startEngine - 1.0e-4 || absolute >= endEngine - 1.0e-4)
                toRemove.add(event->state);
        }

        for (auto* event : sequence.getSysexEvents()) {
            const double absolute = contentStart + event->getBeatPosition().inBeats();

            if (absolute < startEngine - 1.0e-4 || absolute >= endEngine - 1.0e-4)
                toRemove.add(event->state);
        }

        for (auto& state : toRemove)
            sequence.state.removeChild(state, um);

        if (shift > 1.0e-9) {
            sequence.moveAllBeatPositions(te::BeatDuration::fromBeats(-shift), um);
            piece.setOffset(te::TimeDuration());
        }

        sequence.trimOutside(te::BeatPosition::fromBeats(0.0),
                             te::BeatPosition::fromBeats(spanBeats), um);
    };

    auto correctLivePiece = [&edit, um, &trimPiece](te::MidiClip& piece) {
        auto node = findPlayerNode(piece);
        if (! node.isValid())
            return;

        trimPiece(piece);

        const double length = clipEndBeat(piece) - clipStartBeat(piece);
        const double bpb = beatsPerBarAtQuarter(edit, clipStartBeat(piece));
        const int pieceBars = juce::jlimit(1, kMaxPlayerBars,
                                           static_cast<int>(std::ceil(length / bpb - 1.0e-6)));
        node.setProperty("bars", pieceBars, um);
        node.setProperty("lengthBeats", length, um);
        node.setProperty("lastClipHash", clipContentHashOf(piece), um);
        // The piece keeps its notes: store its own inputs hash, so a later edit that touches it
        // regenerates it only when its inputs really change (W0-4).
        node.setProperty("lastInputsHash", regenerationInputsHashOf(piece), um);
    };

    if (auto node = findPlayerNode(*target); node.isValid())
        target->state.removeChild(node, um);
    trimPiece(*target);

    if (before != nullptr)
        correctLivePiece(*before);
    if (after != nullptr)
        correctLivePiece(*after);

    if (auto* track = clip.getTrack())
        regenerateFollowersInQuarters(edit, *track, originalStart, originalEnd);

    return true;
}

//==============================================================================
// Legacy Drummer API.

PlayerController::Settings PlayerController::getSettings(const te::MidiClip& clip)
{
    Settings settings;
    const auto node = findPlayerNode(clip);
    if (!node.isValid())
        return settings;

    const auto recipe = nodeToVar(node);
    settings.request = drummerRequestFrom(recipe);
    settings.bars = juce::jmax(1, static_cast<int>(node.getProperty("bars", 4)));
    settings.request.bars = settings.bars;
    settings.fillLock = static_cast<bool>(node.getProperty("fillLock", false));
    settings.swingLock = static_cast<bool>(node.getProperty("swingLock", false));
    settings.name = clip.getName();
    settings.drumMap = node.getProperty("drumMap", "gm").toString();
    return settings;
}

juce::var PlayerController::settingsToVar(const Settings& settings)
{
    auto v = drummerRequestVar(settings.request);
    setKey(v, "type", "drummer");
    setKey(v, "bars", settings.bars);
    setKey(v, "fillLock", settings.fillLock);
    setKey(v, "swingLock", settings.swingLock);
    setKey(v, "drumMap", settings.drumMap);
    setKey(v, "generatorVersion", generatorVersion);
    return v;
}

PlayerController::Settings PlayerController::settingsFromVar(const juce::var& value)
{
    Settings settings;
    if (value.getDynamicObject() == nullptr)
        return settings;

    settings.request = drummerRequestFrom(value);
    settings.bars = juce::jmax(1, static_cast<int>(number(getKey(value, "bars"), 4.0)));
    settings.request.bars = settings.bars;
    settings.fillLock = static_cast<bool>(getKey(value, "fillLock", false));
    settings.swingLock = static_cast<bool>(getKey(value, "swingLock", false));
    settings.drumMap = getKey(value, "drumMap", "gm").toString();
    return settings;
}

te::MidiClip* PlayerController::insertDrummerRegion(te::AudioTrack& track, double startBeat, int bars,
                                                    const Settings& settingsIn)
{
    auto params = settingsToVar(settingsIn);
    if (auto* o = params.getDynamicObject()) {
        o->removeProperty("type");
        o->removeProperty("generatorVersion");
    }
    // Legacy callers expect the kit map to follow the style when none is named.
    if (settingsIn.drumMap.isEmpty())
        setKey(params, "drumMap", (DrummerGenerator::isElectronicStyle (settingsIn.request.style) || settingsIn.request.style.equalsIgnoreCase ("electronic")) ? "808" : "avl");
    setKey(params, "bars", juce::jmax(1, bars));
    // K1: every entry point plays real drummer takes when the corpus covers the style; "auto"
    // falls back to the rules player for styles it does not cover.
    setKey(params, "engine", "auto");

    InsertOptions options;
    options.type = "drummer";
    options.startBeat = startBeat;
    options.bars = juce::jmax(1, bars);
    options.params = params;
    options.name = settingsIn.name;
    options.label = "Insert Drummer Region";
    return insertRegion(track, options);
}

int PlayerController::insertDrummerRegionsPerMarker(te::Edit& edit, te::AudioTrack& track, const Settings& settings)
{
    auto params = settingsToVar(settings);
    if (auto* o = params.getDynamicObject()) {
        o->removeProperty("type");
        o->removeProperty("generatorVersion");
    }
    if (settings.drumMap.isEmpty())
        setKey(params, "drumMap", (DrummerGenerator::isElectronicStyle (settings.request.style) || settings.request.style.equalsIgnoreCase ("electronic")) ? "808" : "avl");
    setKey(params, "engine", "auto"); // K1, as insertDrummerRegion
    return insertRegionsPerMarker(edit, track, "drummer", params);
}

bool PlayerController::setParameter(te::MidiClip& clip, const juce::String& name, const juce::var& value)
{
    auto params = makeObject();
    setKey(params, name, value);
    // A single knob turn keeps the rest of the settings, as it always did.
    setKey(params, "keepSettingsOnStyleChange", true);
    return setParams(clip, params);
}

//==============================================================================
juce::var PlayerController::inspect(const te::MidiClip& clip)
{
    auto result = makeObject();
    if (!isPlayerRegion(clip))
        return result;

    const auto type = playerType(clip);
    const auto recipe = getRecipe(clip);
    const auto context = contextFor(clip);
    const auto& sequence = clip.getSequence();

    int notes = 0, ghosts = 0, lowest = 128, highest = -1, onChordTones = 0, pitched = 0;
    double velocitySum = 0.0;
    struct InspectNote {
        double start = 0.0;
        int pitch = 0;
        int velocity = 0;
    };
    const auto& rawNotes = sequence.getNotes();
    std::vector<InspectNote> inspectNotes;
    inspectNotes.reserve(static_cast<std::size_t>(rawNotes.size()));
    std::vector<double> starts;
    starts.reserve(static_cast<std::size_t>(rawNotes.size()));

    for (auto* note : rawNotes) {
        ++notes;
        const int pitch = note->getNoteNumber();
        const int velocity = note->getVelocity();
        velocitySum += velocity;
        lowest = juce::jmin(lowest, pitch);
        highest = juce::jmax(highest, pitch);
        if (velocity < 50)
            ++ghosts;
        const double s = noteStartQuarter(clip, *note);
        starts.push_back(s);
        inspectNotes.push_back({ s, pitch, velocity });

        if (type != "drummer") {
            ++pitched;
            const auto& chord = context.chordAt(s + 0.01);
            const int pc = ((pitch % 12) + 12) % 12;
            for (const int pcChord : chord.pitchClasses())
                if (pcChord == pc) {
                    ++onChordTones;
                    break;
                }
        }
    }

    std::sort(inspectNotes.begin(), inspectNotes.end(),
              [](const InspectNote& a, const InspectNote& b) { return a.start < b.start; });

    int sustainEvents = 0, pitchBends = 0, hatPedalEvents = 0;
    for (auto* event : sequence.getControllerEvents()) {
        const int controller = event->getType();
        if (controller == 64) ++sustainEvents;
        else if (controller == 4) ++hatPedalEvents;
        else if (controller == te::MidiControllerEvent::pitchWheelType) ++pitchBends;
    }

    // Follow alignment: share of this region's onsets within 30 ms of a followed onset.
    int aligned = 0;
    const double bpm = juce::jmax(20.0, context.pocket.bpm);
    if (!context.followRhythm.empty()) {
        std::vector<double> followBeats;
        followBeats.reserve(context.followRhythm.size());
        for (const auto& onset : context.followRhythm)
            followBeats.push_back(onset.beat);
        std::sort(followBeats.begin(), followBeats.end());

        for (double s : starts) {
            auto it = std::lower_bound(followBeats.begin(), followBeats.end(), s);
            bool hit = false;
            if (it != followBeats.end() && std::abs(players::beatsToMs(s - *it, bpm)) <= 30.0)
                hit = true;
            if (!hit && it != followBeats.begin() && std::abs(players::beatsToMs(s - *std::prev(it), bpm)) <= 30.0)
                hit = true;
            if (hit)
                ++aligned;
        }
    }

    setKey(result, "clipId", clip.itemID.toString());
    setKey(result, "type", type);
    setKey(result, "style", getKey(recipe, "style"));
    setKey(result, "bars", getKey(recipe, "bars"));
    setKey(result, "source", getKey(recipe, "lastSource", "rules"));
    if (hasKey(recipe, "lastGrooveChoice"))
        setKey(result, "grooveChoice", juce::JSON::parse(getKey(recipe, "lastGrooveChoice").toString()));
    setKey(result, "noteCount", notes);
    setKey(result, "notesPerBar", notes / juce::jmax(1.0, number(getKey(recipe, "bars"), 4.0)));
    setKey(result, "meanVelocity", notes > 0 ? velocitySum / notes : 0.0);
    setKey(result, "ghostNotes", ghosts);
    if (notes > 0) {
        setKey(result, "lowestNote", lowest);
        setKey(result, "highestNote", highest);
    }
    if (pitched > 0)
        setKey(result, "chordToneShare", static_cast<double>(onChordTones) / pitched);
    setKey(result, "sustainPedalEvents", sustainEvents);
    setKey(result, "pitchBendEvents", pitchBends);
    setKey(result, "hatPedalEvents", hatPedalEvents);
    setKey(result, "followTrackId", resolvedFollowTrack(clip).toString());
    // K1: what the followed track was read as, for the plain-words status line.
    setKey(result, "followRole", juce::String(followRoleName(context.followRole)));
    if (!context.followRhythm.empty() && !starts.empty())
        setKey(result, "followAlignment", static_cast<double>(aligned) / static_cast<double>(starts.size()));
    setKey(result, "eventsHash", getKey(recipe, "lastEventsHash"));

    // N3: the phrase plan of the region, one role name per bar. Every player reads the same plan.
    {
        juce::Array<juce::var> phraseRoles;
        for (const auto& bar : context.phrasePlan())
            phraseRoles.add(BandContext::phraseRoleId(bar.role));
        setKey(result, "phraseRoles", juce::var(phraseRoles));
    }

    setKey(result, "octaveFolds", getKey(recipe, "lastOctaveFolds", 0));
    setKey(result, "droppedOutOfRange", getKey(recipe, "lastDroppedOutOfRange", 0));
    if (type == "percussion")
        setKey(result, "droppedForKit", getKey(recipe, "lastDroppedForKit", 0));

    if (type == "drummer") {
        setKey(result, "droppedForKit", getKey(recipe, "lastDroppedForKit", 0));

        // R20 DR9: the DrumMap has no brush sweep role, so the sweep falls back to the
        // snare and inspect says so. A mapped pad note arrives through the generator.
        const auto brushMode = getKey(recipe, "brushMode", "off").toString();
        if (brushMode == "sweep" || brushMode == "auto") {
            setKey(result, "brushSweepSource", "snare fallback");
            setKey(result, "brushSweepNote", 38);
        }

        // On a drum machine kit the pads decide the notes, whatever the recipe's drumMap says.
        if (auto* kit = drumKitFor(clip)) {
            auto kitInfo = makeObject();
            setKey(kitInfo, "folderTrackId", kit->itemID.toString());
            setKey(kitInfo, "name", kit->getName());
            juce::Array<juce::var> pads;
            for (auto* pad : DrumMachineKitController::findPadTracks(*kit)) {
                auto entry = makeObject();
                setKey(entry, "trackId", pad->itemID.toString());
                setKey(entry, "name", pad->getName());
                setKey(entry, "note", DrumMachineKitController::getPadNote(*pad));
                pads.add(entry);
            }
            setKey(kitInfo, "pads", juce::var(pads));
            setKey(result, "drumKit", kitInfo);
            setKey(result, "drumMap", "kit");
        } else {
            setKey(result, "drumMap", getKey(recipe, "drumMap", "gm"));
        }
    }

    // A-02 (R20 W0 row 4): measured digests for the follow quality, the why line and the tests.
    {
        const int bars = juce::jmax(1, static_cast<int>(std::round(number(getKey(recipe, "bars"), 4.0))));
        const double beatsPerBar = juce::jmax(1.0, context.beatsPerBar());
        const double bpm = juce::jmax(20.0, context.pocket.bpm);
        const DrumMap map = type == "drummer" ? drumMapFor(clip) : DrumMap::generalMidi();

        struct PieceDigest {
            juce::String id;
            std::array<int, 4> bins {};
            int count = 0;
            double offsetSum = 0.0;
            int offsetCount = 0;
        };

        std::vector<PieceDigest> digests;

        auto digestFor = [&digests](const juce::String& id) -> PieceDigest& {
            for (auto& digest : digests)
                if (digest.id == id)
                    return digest;
            digests.push_back({});
            digests.back().id = id;
            return digests.back();
        };

        std::vector<int> ghostsPerBar(static_cast<std::size_t>(bars), 0);
        std::vector<int> notesPerBar(static_cast<std::size_t>(bars), 0);
        std::vector<double> offEighths;

        for (const auto& note : inspectNotes) {
            const double start = note.start;
            const int velocity = note.velocity;
            const int bar = juce::jlimit(0, bars - 1, static_cast<int>(std::floor(start / beatsPerBar + 1.0e-9)));
            ++notesPerBar[static_cast<std::size_t>(bar)];

            const auto pieceId = type == "drummer" ? drumPieceId(map.pieceFor(note.pitch))
                                                   : juce::String(note.pitch);
            auto& digest = digestFor(pieceId);
            ++digest.count;
            digest.bins[velocity < 32 ? 0 : (velocity < 64 ? 1 : (velocity < 96 ? 2 : 3))]++;
            const double grid = std::round(start * 4.0) / 4.0;
            digest.offsetSum += (start - grid) * 60000.0 / bpm;
            ++digest.offsetCount;

            if (type == "drummer" && velocity < 50
                && (pieceId == "snare" || pieceId == "snareRim" || pieceId == "sideStick"))
                ++ghostsPerBar[static_cast<std::size_t>(bar)];

            const double frac = start - std::floor(start + 1.0e-9);
            if (frac >= 0.45 && frac < 0.72)
                offEighths.push_back(frac);
        }

        juce::Array<juce::var> ghostRows;
        for (int bar = 0; bar < bars; ++bar) {
            auto entry = makeObject();
            setKey(entry, "bar", bar);
            setKey(entry, "ghosts", ghostsPerBar[static_cast<std::size_t>(bar)]);
            setKey(entry, "notes", notesPerBar[static_cast<std::size_t>(bar)]);
            ghostRows.add(entry);
        }
        setKey(result, "ghostDensityPerBar", juce::var(ghostRows));

        juce::Array<juce::var> histogram;
        juce::Array<juce::var> timings;
        for (const auto& digest : digests) {
            auto entry = makeObject();
            setKey(entry, "piece", digest.id);
            setKey(entry, "count", digest.count);
            juce::Array<juce::var> bins;
            for (int bin : digest.bins)
                bins.add(bin);
            setKey(entry, "bins", juce::var(bins));
            histogram.add(entry);

            auto timing = makeObject();
            setKey(timing, "piece", digest.id);
            setKey(timing, "count", digest.offsetCount);
            setKey(timing, "meanMs", digest.offsetCount > 0 ? digest.offsetSum / digest.offsetCount : 0.0);
            timings.add(timing);
        }
        setKey(result, "velocityHistogram", juce::var(histogram));
        setKey(result, "meanTimingPerPiece", juce::var(timings));

        juce::Array<juce::var> fills;
        const auto fillBarsText = getKey(recipe, "lastFillBars").toString();
        for (const auto& token : juce::StringArray::fromTokens(fillBarsText, ",", ""))
            if (token.trim().isNotEmpty())
                fills.add(token.trim().getIntValue());
        setKey(result, "fillBars", juce::var(fills));

        double swingSum = 0.0;
        for (double value : offEighths)
            swingSum += value;
        setKey(result, "measuredSwing", offEighths.empty() ? 0.5 : swingSum / static_cast<double>(offEighths.size()));

        juce::Array<juce::var> warnings;
        if (type == "drummer") {
            const auto style = getKey(recipe, "style").toString();
            const auto lastSource = getKey(recipe, "lastSource", "rules").toString();
            const bool corpusStyle = ! DrumGrooveEngine::familiesForStyle(style).isEmpty();

            if (! GrooveLibrary::shared().isLoaded())
                warnings.add("groove library not found, the rules player plays every style");
            else if (lastSource == "rules" && corpusStyle)
                warnings.add("rules player used although the corpus serves " + style);
            else if (lastSource == "rules" && ! corpusStyle)
                warnings.add("style " + style + " is programmed, the rules player owns it");

            if (! DrummerGenerator::hasDedicatedProfile(style) && ! context.isOddMeter())
                warnings.add("style " + style + " falls back to the rock rules profile");

            if (hasKey(recipe, "engine") && getKey(recipe, "engine").toString() == "rules" && corpusStyle)
                warnings.add("engine is pinned to rules, the corpus take is muted");
        }
        setKey(result, "styleFallbackWarnings", juce::var(warnings));
    }

    // U-01 (R20 12.1): voicing families, top line range, low interval and avoid note
    // violations, and lock alignment statistics.
    {
        const double blockBpm = juce::jmax(20.0, context.pocket.bpm);

        if (type == "keys") {
            const int leftPos = static_cast<int>(std::lround(number(getKey(recipe, "leftPosition"), 45.0)));
            const int rightPos = static_cast<int>(std::lround(number(getKey(recipe, "rightPosition"), 64.0)));
            const int split = (leftPos + rightPos) / 2;
            std::map<juce::String, int> familyCounts;

            for (const auto& chord : context.chords) {
                std::vector<int> left;
                auto it = std::lower_bound(inspectNotes.begin(), inspectNotes.end(), chord.startBeat - 1.0e-6,
                                           [](const InspectNote& n, double t) { return n.start < t; });
                for (; it != inspectNotes.end() && it->start < chord.endBeat - 1.0e-6; ++it) {
                    if (it->pitch < split)
                        left.push_back(it->pitch);
                }
                std::sort(left.begin(), left.end());
                ++familyCounts[voicingFamilyName(left)];
            }

            auto families = makeObject();
            juce::String dominant = "none";
            int best = -1;
            for (const auto& [name, count] : familyCounts) {
                setKey(families, name, count);
                if (count > best) {
                    best = count;
                    dominant = name;
                }
            }
            setKey(result, "voicingFamilies", families);
            setKey(result, "voicingFamily", dominant);

            int lowViolations = 0;
            int avoidViolations = 0;
            std::map<long long, std::vector<int>> byStart;
            for (const auto& note : inspectNotes)
                byStart[std::llround(note.start * 1000.0)].push_back(note.pitch);

            for (auto& [key, pitches] : byStart) {
                std::sort(pitches.begin(), pitches.end());
                const auto& chord = context.chordAt(static_cast<double>(key) / 1000.0 + 0.01);

                for (std::size_t i = 0; i + 1 < pitches.size(); ++i) {
                    const int interval = pitches[i + 1] - pitches[i];
                    if (interval >= 1 && interval <= 11) {
                        const int limit = lowIntervalLimitFor(interval);
                        if (limit > 0 && pitches[i] < limit)
                            ++lowViolations;
                    }
                    if (interval == 13) {
                        const int upperPc = ((pitches[i + 1] % 12) + 12) % 12;
                        const int upperRelative = ((upperPc - chord.rootPc) % 12 + 12) % 12;
                        const bool dominantFlatNine = chord.third() == 4 && chord.seventh() == 10
                                                      && upperRelative == 1;
                        if (! dominantFlatNine)
                            ++avoidViolations;
                    }
                }

                for (int pitch : pitches)
                    if (isAvoidNote(((pitch % 12) + 12) % 12, chord))
                        ++avoidViolations;
            }

            setKey(result, "lowIntervalViolations", lowViolations);
            setKey(result, "avoidNoteViolations", avoidViolations);
        }

        if (type != "drummer") {
            int topLow = 128, topHigh = -1, tops = 0;
            double topSum = 0.0;

            for (const auto& chord : context.chords) {
                int top = -1;
                auto it = std::lower_bound(inspectNotes.begin(), inspectNotes.end(), chord.startBeat - 1.0e-6,
                                           [](const InspectNote& n, double t) { return n.start < t; });
                for (; it != inspectNotes.end() && it->start < chord.endBeat - 1.0e-6; ++it)
                    top = juce::jmax(top, it->pitch);
                if (top >= 0) {
                    topLow = juce::jmin(topLow, top);
                    topHigh = juce::jmax(topHigh, top);
                    topSum += top;
                    ++tops;
                }
            }

            auto range = makeObject();
            setKey(range, "chords", tops);
            if (tops > 0) {
                setKey(range, "lowNote", topLow);
                setKey(range, "highNote", topHigh);
                setKey(range, "meanNote", topSum / tops);
            }
            setKey(result, "topLineRange", range);
        }

        if (type == "bass" && !context.followRhythm.empty()) {
            std::vector<double> kickBeats;
            for (const auto& onset : context.followRhythm)
                if (onset.kick > 0.5f)
                    kickBeats.push_back(onset.beat);
            std::sort(kickBeats.begin(), kickBeats.end());

            int matched = 0, onsets = 0;
            double offsetSum = 0.0;

            if (!kickBeats.empty()) {
                for (double start : starts) {
                    ++onsets;
                    auto it = std::lower_bound(kickBeats.begin(), kickBeats.end(), start);
                    double bestDelta = 1.0e9;
                    if (it != kickBeats.end())
                        bestDelta = players::beatsToMs(start - *it, blockBpm);
                    if (it != kickBeats.begin()) {
                        const double prevDelta = players::beatsToMs(start - *std::prev(it), blockBpm);
                        if (std::abs(prevDelta) < std::abs(bestDelta))
                            bestDelta = prevDelta;
                    }
                    if (std::abs(bestDelta) <= 30.0) {
                        ++matched;
                        offsetSum += bestDelta;
                    }
                }
            } else {
                onsets = static_cast<int>(starts.size());
            }

            auto lock = makeObject();
            setKey(lock, "share", onsets > 0 ? static_cast<double>(matched) / onsets : 0.0);
            setKey(lock, "meanOffsetMs", matched > 0 ? offsetSum / matched : 0.0);
            setKey(lock, "onsets", onsets);
            setKey(lock, "kicks", static_cast<int>(kickBeats.size()));
            setKey(result, "lockAlignment", lock);
        }
    }

    // W1-2: the metric readouts of the W1-1 library (PlayerMetrics.h), read from this region's notes
    // in quarter beats from the region start, its band context and its last fill spans. Nothing is
    // regenerated. A metric that does not apply is JSON null, never 0.
    {
        const bool drums = type == "drummer";
        const DrumMap gmMap = DrumMap::generalMidi();
        const DrumMap regionMap = drums ? drumMapFor(clip) : gmMap;

        PlayerMetricsInput metricInput;
        metricInput.type = metricPlayerTypeFor(type);

        for (auto* note : sequence.getNotes()) {
            MetricNote metric;
            metric.startBeats = noteStartQuarter(clip, *note);
            metric.lengthBeats = noteLengthQuarter(clip, *note);
            metric.pitch = note->getNoteNumber();
            metric.velocity = note->getVelocity();

            // A drum note takes the GM pitch of its piece on the region's map, so the piece classes
            // and the hi-hat pedal (GM 44) read the same on any kit.
            if (drums) {
                const auto piece = regionMap.pieceFor(metric.pitch);
                const int gmPitch = piece == DrumPiece::other ? -1 : gmMap.noteFor(piece, -1);
                if (gmPitch >= 0) {
                    metric.pitch = gmPitch;
                    metric.piece = metricPieceForPitch(gmPitch);
                } else {
                    metric.piece = MetricPiece::perc;
                }
            }

            metricInput.notes.push_back(metric);
        }

        applyBandContextToMetrics(metricInput, context);

        // The recipe stores each fill span in region beats; the metric wants the offset inside its bar.
        if (hasKey(recipe, "lastFillSpans")) {
            metricInput.fillSpansProvided = true;
            const double barLength = juce::jmax(1.0, context.beatsPerBar());
            const auto parsed = juce::JSON::parse(getKey(recipe, "lastFillSpans").toString());

            if (const auto* list = parsed.getArray()) {
                for (const auto& entry : *list) {
                    MetricFillSpan span;
                    span.bar = static_cast<int>(number(getKey(entry, "bar"), 0.0));
                    span.startBeats = number(getKey(entry, "startBeats"), 0.0) - span.bar * barLength;
                    span.lengthBeats = number(getKey(entry, "lengthBeats"), 0.0);
                    metricInput.fillSpans.push_back(span);
                }
            }
        }

        setKey(result, "ghostVelocityGap", metricOrNull(playerMetrics::ghostVelocityGap(metricInput)));
        setKey(result, "physicalSpeedViolations", metricOrNull(playerMetrics::physicalSpeedViolations(metricInput)));
        setKey(result, "groupAccentRatio", metricOrNull(playerMetrics::groupAccentRatio(metricInput)));
        setKey(result, "swingRatio8", metricOrNull(playerMetrics::swingRatio8(metricInput)));
        setKey(result, "swingRatio16", metricOrNull(playerMetrics::swingRatio16(metricInput)));
        setKey(result, "microtimingSdMs", metricOrNull(playerMetrics::microtimingSdMs(metricInput)));
        // Reserved for the song-arc metrics (card W2-10). Empty until then.
        setKey(result, "arcMetrics", makeObject());
    }

    setKey(result, "band", context.toVar());
    return result;
}

bool PlayerController::needsUpgrade(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);

    if (!node.isValid())
        return false;

    const int storedVersion = static_cast<int>(node.getProperty(kVersionProp, 1));
    const int storedRevision = static_cast<int>(node.getProperty(kRevisionProp, 0));
    return storedVersion < generatorVersion || storedRevision < kGeneratorRevision;
}

int PlayerController::upgradeAll(te::Edit& edit, bool dryRun, juce::StringArray* upgradedIds)
{
    std::vector<te::MidiClip*> regions;

    for (auto* clip : playerRegions(edit))
        if (needsUpgrade(*clip))
            regions.push_back(clip);

    if (regions.empty())
        return 0;

    // Band order: the drummer upgrades before the players that read its notes.
    sortBandOrder(regions);

    if (!dryRun) {
        undo::beginTransaction(edit, "Upgrade Komites");
        auto* um = &edit.getUndoManager();

        for (auto* clip : regions) {
            auto node = findPlayerNode(*clip);
            const int storedVersion = static_cast<int>(node.getProperty(kVersionProp, 1));
            const int storedRevision = static_cast<int>(node.getProperty(kRevisionProp, 0));

            // The receipt says what the region was written by, for inspect and the why line.
            node.setProperty("upgradedFrom", storedVersion, um);
            if (storedVersion >= generatorVersion)
                node.setProperty("upgradedFromRevision", storedRevision, um);

            node.setProperty(kRevisionProp, kGeneratorRevision, um);
            regenerate(*clip, {}, false);
        }

        undo::sealOpenTransaction(edit);
    }

    if (upgradedIds != nullptr)
        for (auto* clip : regions)
            upgradedIds->add(clip->itemID.toString());

    return static_cast<int>(regions.size());
}

juce::String PlayerController::resolvedTempoMode(const juce::var& recipe, const juce::String& style,
                                                double bpm, bool halfTimeFlag, bool doubleTimeFlag)
{
    // A2-06 (R20 DR11): the thresholds are UNVERIFIED numbers from report 20; the family median
    // is measured from the corpus. An explicit flag on the region wins over the mode.
    constexpr double kHalfAbove = 1.6;
    constexpr double kDoubleBelow = 0.62;

    const auto mode = getKey(recipe, "tempoMode", "auto").toString().trim().toLowerCase();

    if (mode == "half")
        return "half";

    if (mode == "double")
        return "double";

    if (mode == "normal")
        return "normal";

    if (halfTimeFlag)
        return "half";

    if (doubleTimeFlag)
        return "double";

    // A3-07: drum and bass is written at 170, so its own breakbeat stays at 1x and is not
    // halved against the hiphop and funk source medians. UNVERIFIED range, Owner A/B.
    const double bpmValue = bpm;

    if (styleKeyOf(style) == "drumandbass" && bpmValue >= 150.0 && bpmValue <= 190.0)
        return "normal";

    const auto& stats = GrooveStats::shared();

    for (const auto& family : DrumGrooveEngine::familiesForStyle(style)) {
        const int index = stats.familyIndex(family);

        if (index < 0)
            continue;

        const double median = stats.tempoMedian(index);

        if (median <= 20.0)
            continue;

        const double ratio = bpm / median;

        if (ratio > kHalfAbove)
            return "half";

        if (ratio < kDoubleBelow)
            return "double";

        return "normal";
    }

    return "normal";
}

juce::String PlayerController::tempoModeLabel(const juce::var& recipe, const juce::String& style,
                                              double bpm, bool halfTimeFlag, bool doubleTimeFlag)
{
    const auto mode = resolvedTempoMode(recipe, style, bpm, halfTimeFlag, doubleTimeFlag);
    const auto explicitMode = getKey(recipe, "tempoMode", "auto").toString().trim().toLowerCase();

    // 2H-A11: the middle button names the 1x position, so a manual Half or Double keeps its
    // own label on the Half or Double button and the middle stays 1x Normal.
    if (explicitMode != "auto" && explicitMode.isNotEmpty())
        return "1x Normal";

    return mode == "half" ? "Auto (Half)" : (mode == "double" ? "Auto (Double)" : "Auto (1x)");
}

juce::var PlayerController::describeCommands()
{
    juce::Array<juce::var> commands;

    auto add = [&commands](const juce::String& id, const juce::String& label, const juce::String& args) {
        auto* object = new juce::DynamicObject();
        object->setProperty("id", id);
        object->setProperty("label", label);
        object->setProperty("arguments", args);
        object->setProperty("safety", "reversible");
        commands.add(juce::var(object));
    };

    add("kantus.player.insertDrummer", "Insert a Drummer region at the playhead", "style, bars and any Drummer key");
    add("kantus.player.insertBass", "Insert a Bass Player region at the playhead", "style, bars and any Bass key");
    add("kantus.player.insertKeys", "Insert a Keyboard Player region at the playhead", "style, bars and any Keys key");
    add("kantus.player.insertSynth", "Insert a Synth Player region at the playhead", "style, bars and any Synth key");
    add("kantus.player.regenerate", "Regenerate with a new seed", "clipId, seed");
    add("kantus.player.setParameter", "Change one Komites key", "clipId, name, value");
    add("kantus.player.convertToMidi", "Remove the PLAYER block and keep the notes", "clipId");
    add("kantus.player.convertBarToMidi", "Convert one bar to plain MIDI and keep the rest live",
        "clipId, bar (0 based)");
    add("kantus.player.copyToNewMidiTrack", "Copy the notes to a new MIDI track and keep the region live", "clipId");
    add("kantus.player.insertPerMarker", "Create one region per arrangement marker", "type, style");
    add("kantus.player.upgradeAll", "Upgrade out of date Komites regions", "dryRun");

    return juce::var(commands);
}

juce::var PlayerController::toJson(const te::MidiClip& clip)
{
    auto object = makeObject();
    setKey(object, "clipId", clip.itemID.toString());
    setKey(object, "name", clip.getName());
    setKey(object, "isPlayer", isPlayerRegion(clip));
    setKey(object, "type", playerType(clip));
    setKey(object, "settings", getRecipe(clip));
    setKey(object, "regionChords", getRegionChords(clip));
    setKey(object, "noteCount", clip.getSequence().getNumNotes());
    // W1-X8: startBeat is a timeline position in edit beats (what the commands take); lengthBeats is
    // the musical length in quarter beats, the unit of the recipe's lengthBeats.
    setKey(object, "startBeat", clipStartEngineBeat(clip));
    setKey(object, "lengthBeats", clipEndBeat(clip) - clipStartBeat(clip));
    return object;
}

juce::var PlayerController::describePresets(const juce::String& rawType)
{
    const auto type = normaliseType(rawType);
    juce::Array<juce::var> list;
    auto addPreset = [&](const char* id, const char* name, std::initializer_list<std::pair<const char*, double>> numParams,
                         std::initializer_list<std::pair<const char*, const char*>> strParams = {}) {
        auto obj = makeObject();
        setKey(obj, "id", id);
        setKey(obj, "name", name);
        setKey(obj, "source", "builtin");
        auto p = makeObject();
        for (const auto& kv : numParams)
            setKey(p, kv.first, kv.second);
        for (const auto& kv : strParams)
            setKey(p, kv.first, kv.second);
        setKey(obj, "params", p);
        list.add(obj);
    };

    if (type == "drummer") {
        addPreset("tight_pocket", "Tight Pocket",
                  { { "complexity", 0.40 }, { "intensity", 0.55 }, { "ghostAmount", 0.25 }, { "dynamics", 0.65 }, { "fills", 0.15 }, { "humanize", 0.20 } });
        addPreset("driving_rock", "Driving Beat",
                  { { "complexity", 0.62 }, { "intensity", 0.80 }, { "ghostAmount", 0.35 }, { "dynamics", 0.50 }, { "fills", 0.45 }, { "fillComplexity", 0.60 } });
        addPreset("lazy_groove", "Laid-Back Pocket",
                  { { "complexity", 0.50 }, { "intensity", 0.42 }, { "ghostAmount", 0.55 }, { "dynamics", 0.72 }, { "feel", -0.35 }, { "swing", 0.25 } });
        addPreset("fill_showcase", "Busy & Fills",
                  { { "complexity", 0.85 }, { "intensity", 0.78 }, { "ghostAmount", 0.68 }, { "fills", 0.75 }, { "fillComplexity", 0.82 } });
        addPreset("pocket_groove", "Pocket Groove",
                  { { "complexity", 0.45 }, { "intensity", 0.60 }, { "ghostAmount", 0.40 }, { "dynamics", 0.55 }, { "fills", 0.20 }, { "variation", 0.25 } });
        addPreset("hard_rock", "Hard Rock Drive",
                  { { "complexity", 0.70 }, { "intensity", 0.90 }, { "dynamics", 0.40 }, { "fills", 0.60 }, { "fillComplexity", 0.70 }, { "feel", 0.10 } });
        addPreset("shuffle_swing", "Shuffle Swing",
                  { { "complexity", 0.45 }, { "intensity", 0.50 }, { "swing", 0.62 }, { "ghostAmount", 0.30 }, { "variation", 0.20 } });
        addPreset("brush_ballad", "Brush Ballad",
                  { { "complexity", 0.35 }, { "intensity", 0.35 }, { "humanize", 0.50 }, { "dynamics", 0.65 }, { "ghostAmount", 0.45 } },
                  { { "brushMode", "taps" } });
        addPreset("electro_kit", "Electro Kit",
                  { { "complexity", 0.55 }, { "intensity", 0.75 }, { "ghostAmount", 0.15 }, { "hatOpenness", 0.30 }, { "humanize", 0.10 } });
        addPreset("percussion_layer", "Percussion Layer",
                  { { "complexity", 0.60 }, { "intensity", 0.65 }, { "ghostAmount", 0.35 }, { "fills", 0.30 } },
                  { { "percussion", "shaker" } });
    } else if (type == "bass") {
        addPreset("root_lock", "Locked Foundation",
                  { { "complexity", 0.32 }, { "intensity", 0.65 }, { "followStrength", 0.88 }, { "melody", 0.15 }, { "octaves", 0.10 }, { "phrasing", 0.25 } });
        addPreset("walking_octaves", "Disco / Pop Octaves",
                  { { "complexity", 0.65 }, { "intensity", 0.72 }, { "followStrength", 0.65 }, { "melody", 0.35 }, { "octaves", 0.75 }, { "slides", 0.35 } });
        addPreset("melodic_sync", "Melodic Fill Player",
                  { { "complexity", 0.76 }, { "intensity", 0.60 }, { "followStrength", 0.45 }, { "melody", 0.72 }, { "phrasing", 0.68 }, { "fills", 0.45 } });
        addPreset("deep_sub", "Deep Anchor",
                  { { "complexity", 0.22 }, { "intensity", 0.55 }, { "followStrength", 0.80 }, { "lowestNote", 23.0 }, { "highestNote", 43.0 }, { "dynamics", 0.35 } });
        addPreset("funk_slap", "Funk Slap",
                  { { "complexity", 0.72 }, { "intensity", 0.85 }, { "melody", 0.60 }, { "ghostsAndMutes", 0.50 }, { "octaves", 0.30 }, { "slides", 0.20 }, { "pickupHits", 1.0 } });
        addPreset("motown_lock", "Motown Lock",
                  { { "complexity", 0.40 }, { "intensity", 0.60 }, { "followStrength", 0.90 }, { "melody", 0.30 }, { "feel", -0.15 } });
        addPreset("synth_sub", "Synth Sub",
                  { { "complexity", 0.30 }, { "intensity", 0.70 }, { "melody", 0.20 }, { "octaves", 0.10 }, { "lowestNote", 23.0 }, { "highestNote", 43.0 }, { "dynamics", 0.30 } });
        addPreset("walking_jazz", "Walking Jazz",
                  { { "complexity", 0.70 }, { "melody", 0.55 }, { "phrasing", 0.50 }, { "fills", 0.50 }, { "fillComplexity", 0.60 }, { "swing", 0.55 } });
        addPreset("pop_octaves", "Pop Octaves",
                  { { "complexity", 0.55 }, { "octaves", 0.65 }, { "melody", 0.40 }, { "slides", 0.25 }, { "pickupHits", 1.0 } });
        addPreset("ballad_legato", "Ballad Legato",
                  { { "complexity", 0.30 }, { "intensity", 0.45 }, { "phrasing", 0.85 }, { "dynamics", 0.60 }, { "feel", -0.20 } });
    } else if (type == "keys") {
        addPreset("gospel_spread", "Rich Gospel Spread",
                  { { "complexity", 0.60 }, { "intensity", 0.65 }, { "extensions", 0.75 }, { "rightVoices", 4.0 }, { "strum", 0.22 }, { "sustainPedal", 1.0 } },
                  { { "leftVoicing", "rootOctave" } });
        addPreset("neosoul_shells", "Neo-Soul Shells",
                  { { "complexity", 0.70 }, { "intensity", 0.50 }, { "extensions", 0.85 }, { "rightVoices", 4.0 }, { "swing", 0.32 }, { "strum", 0.30 } },
                  { { "leftVoicing", "shell" } });
        addPreset("rhythmic_chop", "Tight Comp Chop",
                  { { "complexity", 0.55 }, { "intensity", 0.72 }, { "extensions", 0.35 }, { "rightVoices", 3.0 }, { "strum", 0.0 }, { "sustainPedal", 0.0 } },
                  { { "leftVoicing", "steady8ths" } });
        addPreset("warm_pad_comp", "Open Ballad Sustains",
                  { { "complexity", 0.30 }, { "intensity", 0.42 }, { "extensions", 0.50 }, { "rightVoices", 3.0 }, { "strum", 0.35 }, { "sustainPedal", 1.0 } },
                  { { "leftVoicing", "rootFifth" } });
        addPreset("jazz_comp", "Jazz Comp",
                  { { "complexity", 0.65 }, { "extensions", 0.80 }, { "rightVoices", 4.0 }, { "strum", 0.15 }, { "sustainPedal", 1.0 }, { "movement", 0.50 } },
                  { { "lhStyle", "sustainOnly" } });
        addPreset("gospel_rh", "Gospel Right Hand",
                  { { "complexity", 0.60 }, { "extensions", 0.90 }, { "rightVoices", 5.0 }, { "movement", 0.50 }, { "intensity", 0.70 } },
                  { { "rhMode", "fixedInversion" } });
        addPreset("pop_pad", "Pop Pad",
                  { { "complexity", 0.30 }, { "intensity", 0.40 }, { "extensions", 0.60 }, { "rightVoices", 4.0 }, { "strum", 0.30 }, { "sustainPedal", 1.0 } });
        addPreset("clav_funk", "Clav Funk",
                  { { "complexity", 0.75 }, { "intensity", 0.80 }, { "extensions", 0.20 }, { "rightVoices", 3.0 }, { "strum", 0.0 }, { "sustainPedal", 0.0 } });
        addPreset("ballad_broken", "Ballad Broken",
                  { { "complexity", 0.35 }, { "intensity", 0.35 }, { "extensions", 0.50 }, { "rightVoices", 3.0 }, { "movement", 0.30 } },
                  { { "lhStyle", "broken" } });
        addPreset("quartal_modern", "Quartal Modern",
                  { { "complexity", 0.50 }, { "extensions", 0.70 }, { "rightVoices", 4.0 }, { "strum", 0.10 }, { "movement", 0.40 } },
                  { { "lhStyle", "rootFifthOctave" } });
    } else if (type == "synth") {
        addPreset("arp_up_16", "Arp Up Sixteenths",
                  { { "rate", 4 }, { "gate", 0.50 }, { "octaveRange", 2 }, { "phraseLength", 2 }, { "rhythmVariation", 0.10 } },
                  { { "style", "arpUp" } });
        addPreset("arp_down_8", "Arp Down Eighths",
                  { { "rate", 2 }, { "gate", 0.70 }, { "octaveRange", 2 } },
                  { { "style", "arpDown" } });
        addPreset("arp_updown_16", "Arp Up Down",
                  { { "rate", 4 }, { "gate", 0.45 }, { "octaveRange", 3 } },
                  { { "style", "arpUpDown" } });
        addPreset("random_sparkle", "Random Sparkle",
                  { { "rate", 4 }, { "octaveRange", 3 }, { "octaveVariation", 0.30 }, { "melodyVariation", 0.20 } },
                  { { "style", "arpRandom" } });
        addPreset("seq_bass_8", "Sequenced Bass Eighths",
                  { { "rate", 2 }, { "gate", 0.55 }, { "octaveRange", 1 } },
                  { { "style", "sequencedBass" } });
        addPreset("seq_bass_16", "Sequenced Bass Sixteenths",
                  { { "rate", 4 }, { "gate", 0.40 }, { "octaveRange", 2 }, { "phraseLength", 4 } },
                  { { "style", "sequencedBass" } });
        addPreset("pump_stabs", "Pump Stabs",
                  { { "rate", 2 }, { "gate", 0.60 }, { "octaveRange", 1 }, { "intensity", 0.70 } },
                  { { "style", "pump" } });
        addPreset("pad_tide", "Pad Tide",
                  { { "rate", 1 }, { "gate", 0.90 }, { "octaveRange", 2 }, { "legato", 1.0 }, { "lfoRate", 0.50 } },
                  { { "style", "padPulses" }, { "lfoShape", "sine" }, { "lfoSync", "region" } });
        addPreset("legato_lead", "Legato Lead",
                  { { "rate", 2 }, { "gate", 0.95 }, { "legato", 1.0 }, { "slideTime", 0.25 }, { "octaveRange", 2 } },
                  { { "style", "arpUp" } });
        addPreset("bright_pluck", "Bright Pluck",
                  { { "rate", 8 }, { "gate", 0.30 }, { "octaveRange", 2 } },
                  { { "style", "arpUpDown" } });
        addPreset("lfo_wobble", "LFO Wobble",
                  { { "rate", 2 }, { "gate", 0.80 }, { "lfoEnabled", 1.0 }, { "lfoRate", 2.0 }, { "lfoDepth", 40 }, { "lfoController", 74 } },
                  { { "style", "padPulses" }, { "lfoShape", "sine" }, { "lfoSync", "region" } });
    } else if (type == "percussion") {
        addPreset("studio_shaker", "Studio Shaker", { { "complexity", 0.50 }, { "intensity", 0.55 }, { "density", 0.55 } }, { { "style", "shakerTambourine" } });
        addPreset("subtle_pocket", "Subtle Pocket", { { "complexity", 0.35 }, { "intensity", 0.42 }, { "density", 0.40 } }, { { "style", "shakerTambourine" } });
        addPreset("latin_congas", "Latin Congas", { { "complexity", 0.65 }, { "intensity", 0.68 }, { "density", 0.65 } }, { { "style", "latinConga" } });
        addPreset("celtic_bodhran", "Celtic Bodhran", { { "complexity", 0.55 }, { "intensity", 0.50 }, { "density", 0.50 } }, { { "style", "celticBodhran" } });
        addPreset("balkan_tapan", "Balkan Tapan", { { "complexity", 0.58 }, { "intensity", 0.70 }, { "density", 0.60 } }, { { "style", "balkanTapan" } });
        addPreset("afro_talking", "Afrobeat Aux", { { "complexity", 0.72 }, { "intensity", 0.70 }, { "density", 0.75 } }, { { "style", "africanTimeline" } });
        addPreset("darbuka_9_8", "Darbuka Aksak", { { "complexity", 0.68 }, { "intensity", 0.72 }, { "density", 0.65 }, { "usul", true } }, { { "style", "worldDarbuka" } });
        addPreset("hand_drum_folk", "Folk Hand Drum", { { "complexity", 0.45 }, { "intensity", 0.52 }, { "density", 0.45 } }, { { "style", "worldDarbuka" } });
        addPreset("tambourine_push", "Chorus Tambourine", { { "complexity", 0.58 }, { "intensity", 0.78 }, { "density", 0.70 } }, { { "style", "shakerTambourine" } });
        addPreset("minimal_pulse", "Minimal Pulse", { { "complexity", 0.25 }, { "intensity", 0.35 }, { "density", 0.25 } }, { { "style", "latinConga" } });
    } else if (type == "guitar") {
        addPreset("campfire_strum", "Campfire Strum", { { "complexity", 0.45 }, { "intensity", 0.58 }, { "strumSpeed", 0.45 }, { "palmMute", 0.10 } }, { { "style", "acousticStrum" } });
        addPreset("intimate_fingerpick", "Intimate Fingerpick", { { "complexity", 0.55 }, { "intensity", 0.45 }, { "strumSpeed", 0.50 }, { "palmMute", 0.05 } }, { { "style", "fingerpick" } });
        addPreset("nylon_bossa", "Nylon Bossa", { { "complexity", 0.50 }, { "intensity", 0.48 }, { "palmMute", 0.05 } }, { { "style", "nylonBossa" } });
        addPreset("clean_funk_chank", "Clean Funk Chank", { { "complexity", 0.72 }, { "intensity", 0.76 }, { "strumSpeed", 0.85 }, { "palmMute", 0.32 } }, { { "style", "cleanFunk" } });
        addPreset("jazz_freddie", "Jazz Archtop", { { "complexity", 0.58 }, { "intensity", 0.52 }, { "strumSpeed", 0.65 }, { "palmMute", 0.25 } }, { { "style", "jazzArchtop" } });
        addPreset("rock_drive", "Rock Power Chords", { { "complexity", 0.52 }, { "intensity", 0.82 }, { "strumSpeed", 0.80 }, { "palmMute", 0.55 } }, { { "style", "rockPower" } });
        addPreset("tight_metal_chug", "Metal Palm-Mute", { { "complexity", 0.65 }, { "intensity", 0.90 }, { "strumSpeed", 0.92 }, { "palmMute", 0.90 } }, { { "style", "metalPalmMute" } });
        addPreset("indie_chiming", "Indie Clean Arp", { { "complexity", 0.60 }, { "intensity", 0.56 }, { "palmMute", 0.12 } }, { { "style", "indieArp" } });
        addPreset("capo_bright", "Capo 3 Bright", { { "complexity", 0.50 }, { "intensity", 0.60 }, { "capo", 3 }, { "strumSpeed", 0.60 } }, { { "style", "acousticStrum" } });
        addPreset("palm_muted_verse", "Muted Verse Bed", { { "complexity", 0.35 }, { "intensity", 0.44 }, { "palmMute", 0.72 } }, { { "style", "acousticStrum" } });
    } else if (type == "strings") {
        addPreset("warm_pop_pad", "Pop Ensemble Pad", { { "complexity", 0.40 }, { "intensity", 0.50 }, { "swell", 0.65 }, { "pizzicato", 0.0 } }, { { "style", "popStringPad" } });
        addPreset("chamber_quartet", "Chamber Quartet", { { "complexity", 0.55 }, { "intensity", 0.48 }, { "swell", 0.55 }, { "pizzicato", 0.0 } }, { { "style", "chamberQuartet" } });
        addPreset("cinematic_arch", "Cinematic Swell", { { "complexity", 0.60 }, { "intensity", 0.72 }, { "swell", 0.92 }, { "pizzicato", 0.0 } }, { { "style", "cinematicSwell" } });
        addPreset("pizz_pulse", "Pizzicato Pulse", { { "complexity", 0.55 }, { "intensity", 0.58 }, { "swell", 0.15 }, { "pizzicato", 0.95 } }, { { "style", "pizzicatoBed" } });
        addPreset("solo_cello_bed", "Solo Cello Bed", { { "complexity", 0.45 }, { "intensity", 0.52 }, { "swell", 0.75 }, { "pizzicato", 0.0 } }, { { "style", "celloSolo" } });
        addPreset("delicate_verse", "Delicate Verse", { { "complexity", 0.25 }, { "intensity", 0.34 }, { "swell", 0.45 }, { "pizzicato", 0.0 } }, { { "style", "popStringPad" } });
        addPreset("chorus_lift", "Chorus Lift", { { "complexity", 0.65 }, { "intensity", 0.80 }, { "swell", 0.85 }, { "pizzicato", 0.0 } }, { { "style", "cinematicSwell" } });
        addPreset("short_spiccato", "Short Plucked Grid", { { "complexity", 0.70 }, { "intensity", 0.68 }, { "swell", 0.10 }, { "pizzicato", 0.88 } }, { { "style", "pizzicatoBed" } });
        addPreset("intimate_duo", "Intimate Chamber", { { "complexity", 0.38 }, { "intensity", 0.42 }, { "swell", 0.50 } }, { { "style", "chamberQuartet" } });
        addPreset("epic_octave", "Epic Sustain", { { "complexity", 0.50 }, { "intensity", 0.88 }, { "swell", 0.95 } }, { { "style", "cinematicSwell" } });
    } else if (type == "horns") {
        addPreset("memphis_soul", "Memphis Soul Section", { { "complexity", 0.52 }, { "intensity", 0.68 }, { "drop2", true }, { "breathGaps", true }, { "brassFalls", true } }, { { "style", "soulSection" } });
        addPreset("tower_funk", "Tight Funk Stabs", { { "complexity", 0.72 }, { "intensity", 0.80 }, { "drop2", false }, { "breathGaps", true } }, { { "style", "funkStabs" } });
        addPreset("big_band_shout", "Big Band Shout", { { "complexity", 0.68 }, { "intensity", 0.78 }, { "drop2", true }, { "brassFalls", true } }, { { "style", "jazzBigBand" } });
        addPreset("salsa_montuno", "Latin Montuno Brass", { { "complexity", 0.70 }, { "intensity", 0.74 }, { "drop2", false } }, { { "style", "latinBrass" } });
        addPreset("balkan_fanfare", "Balkan Brass", { { "complexity", 0.75 }, { "intensity", 0.82 }, { "drop2", true } }, { { "style", "balkanBrass" } });
        addPreset("close_stabs", "Close Cluster Stabs", { { "complexity", 0.55 }, { "intensity", 0.70 }, { "drop2", false } }, { { "style", "funkStabs" } });
        addPreset("wide_swells", "Wide Section Swells", { { "complexity", 0.40 }, { "intensity", 0.55 }, { "drop2", true }, { "brassFalls", true } }, { { "style", "soulSection" } });
        addPreset("accent_punches", "Minimal Accent Hits", { { "complexity", 0.30 }, { "intensity", 0.62 }, { "fills", 0.25 } }, { { "style", "soulSection" } });
        addPreset("turnaround_falls", "Turnaround Falls", { { "complexity", 0.60 }, { "intensity", 0.72 }, { "brassFalls", true }, { "fills", 0.80 } }, { { "style", "jazzBigBand" } });
        addPreset("dry_studio_horns", "Dry Studio Brass", { { "complexity", 0.48 }, { "intensity", 0.66 }, { "breathGaps", true } }, { { "style", "funkStabs" } });
    }

    // R20 E10: user presets merge into the same list and say where they came from.
    const auto userPresets = describeUserPresets(type);
    if (auto* user = userPresets.getArray())
        for (const auto& preset : *user)
            list.add(preset);

    return juce::var(list);
}

bool PlayerController::applyPreset(te::MidiClip& clip, const juce::String& presetId, juce::String* error,
                                   const juce::String& label)
{
    const auto type = playerType(clip);
    const auto listVar = describePresets(type);
    const auto* arr = listVar.getArray();

    if (arr != nullptr)
        for (const auto& entry : *arr) {
            if (getKey(entry, "source").toString() == "user")
                continue;

            if (getKey(entry, "id").toString() == presetId || getKey(entry, "name").toString() == presetId) {
                auto p = copyObject(getKey(entry, "params"));
                setKey(p, "presetId", presetId);
                setKey(p, "keepSettingsOnStyleChange", true);
                return setParams(clip, p, error,
                                 label.isNotEmpty() ? label : juce::String("Apply Komites Preset"));
            }
        }

    if (applyUserPreset(clip, presetId, nullptr, label))
        return true;

    if (error != nullptr)
        *error = "Unknown preset '" + presetId + "' for " + type;
    return false;
}

//==============================================================================
// U-01 and U-05: preview, patterns, takes and fill seeds.

juce::var PlayerController::previewParams(const te::MidiClip& clip, const juce::var& params,
                                          juce::String* error)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return juce::var();
    };

    if (! isPlayerRegion(clip))
        return fail("not a Komites region");
    if (params.getDynamicObject() == nullptr)
        return fail("params must be an object");

    const auto type = playerType(clip);
    if (const auto problem = validateParams(type, params, clip.edit, clip.getTrack()); problem.isNotEmpty())
        return fail(problem);

    const auto node = findPlayerNode(clip);
    const auto recipe = recipeWithParams(type, nodeToVar(node), params, clip.edit, clipStartBeat(clip));
    const int bars = regionTimingOf(recipe, beatsPerBarAtQuarter(clip.edit, clipStartBeat(clip))).bars;

    BandContextBuilder::Options ctxOpts;
    ctxOpts.playerType = type;
    ctxOpts.followChords = static_cast<bool>(getKey(recipe, "followChords", true));
    ctxOpts.chordSource = getKey(recipe, "chordSource", "global").toString();
    ctxOpts.ignoreChordTrack = static_cast<bool>(getKey(recipe, "ignoreTrackChords", false));
    ctxOpts.regionChords = node.getChildWithName(BandContextBuilder::regionChordsNode());
    const auto followIdStr = getKey(recipe, "followTrackId").toString();
    if (followIdStr == "auto") {
        ctxOpts.followTrackId = (type == "drummer")
                                    ? te::EditItemID()
                                    : BandContextBuilder::firstDrummerTrack(clip.edit, clip.getTrack());
    } else if (followIdStr.isNotEmpty()) {
        const auto parsed = te::EditItemID::fromString(followIdStr);
        auto* ft = te::findTrackForID(clip.edit, parsed);
        if (ft != nullptr && ft != clip.getTrack())
            ctxOpts.followTrackId = parsed;
    }
    ctxOpts.swing = number(getKey(recipe, "swing"), 0.0);
    ctxOpts.swingSixteenths = static_cast<bool>(getKey(recipe, "swingSixteenths", false));
    ctxOpts.swingLock = static_cast<bool>(getKey(recipe, "swingLock", false));
    ctxOpts.feel = number(getKey(recipe, "feel"), 0.0);
    ctxOpts.humanize = number(getKey(recipe, "humanize"), 0.5);
    ctxOpts.self = &clip;

    const double beatsPerBar = beatsPerBarAtQuarter(clip.edit, clipStartBeat(clip));
    auto context = BandContextBuilder::build(clip.edit, clipStartBeat(clip),
                                             static_cast<double>(bars) * beatsPerBar, ctxOpts);
    context.carriedFigures = carriedFiguresFor(clip);

    auto generated = generateEvents(type, recipe, context, bars);

    if (type == "drummer") {
        std::vector<PlayerEvent> patterned;
        applyPatternToEvents(type, recipe, generated.events, patterned, bars, beatsPerBar);
        std::vector<PlayerEvent> moded;
        applyKitModeRules(type, recipe, patterned, moded, beatsPerBar);
        generated.events = std::move(moded);

        const int fillSeed = static_cast<int>(std::lround(number(getKey(recipe, "fillSeed"), -1.0)));
        const auto fillBars = fillBarsOfEvents(generated.events, beatsPerBar);

        if (fillSeed >= 0 && ! fillBars.empty()) {
            auto fillRecipe = copyObject(recipe);
            setKey(fillRecipe, "seed", fillSeed);
            setKey(fillRecipe, "fillSeed", -1);
            auto candidate = generateEvents(type, fillRecipe, context, bars);
            std::vector<PlayerEvent> candidatePatterned;
            applyPatternToEvents(type, fillRecipe, candidate.events, candidatePatterned, bars, beatsPerBar);
            std::vector<PlayerEvent> candidateModed;
            applyKitModeRules(type, fillRecipe, candidatePatterned, candidateModed, beatsPerBar);
            generated.events = spliceFillEvents(generated.events, candidateModed, fillBars, beatsPerBar);
        }
    }

    generated.events = songending::apply(type, getKey(recipe, "style").toString(), context,
                                         std::move(generated.events));
    const auto stats = previewStatsFor(clip, type, generated.events, bars, beatsPerBar);

    auto preview = makeObject();
    setKey(preview, "clipId", clip.itemID.toString());
    setKey(preview, "type", type);
    setKey(preview, "style", getKey(recipe, "style"));
    setKey(preview, "bars", bars);
    setKey(preview, "source", generated.source);
    setKey(preview, "noteCount", stats.notes);
    setKey(preview, "notesPerBar", static_cast<double>(stats.notes) / juce::jmax(1, bars));
    setKey(preview, "ghostCount", stats.ghosts);
    setKey(preview, "meanVelocity", stats.notes > 0 ? stats.velocitySum / stats.notes : 0.0);
    setKey(preview, "droppedForKit", stats.dropped);

    auto range = makeObject();
    if (stats.notes > 0) {
        setKey(range, "lowest", stats.lowest);
        setKey(range, "highest", stats.highest);
    }
    setKey(range, "notes", stats.notes);
    setKey(preview, "pitchRange", range);

    juce::Array<juce::var> perBar;
    for (int bar = 0; bar < bars; ++bar)
        perBar.add(stats.notesPerBar[static_cast<std::size_t>(bar)]);
    setKey(preview, "notesPerBarCounts", juce::var(perBar));

    juce::Array<juce::var> fillRows;
    for (int bar : fillBarsOfEvents(generated.events, beatsPerBar))
        fillRows.add(bar);
    setKey(preview, "fillBars", juce::var(fillRows));

    auto digest = makeObject();
    setKey(digest, "clipId", clip.itemID.toString());
    setKey(digest, "type", type);
    setKey(digest, "style", getKey(recipe, "style"));
    setKey(digest, "bars", bars);
    setKey(digest, "source", generated.source);
    setKey(digest, "noteCount", stats.notes);
    setKey(digest, "notesPerBar", static_cast<double>(stats.notes) / juce::jmax(1, bars));
    setKey(digest, "meanVelocity", stats.notes > 0 ? stats.velocitySum / stats.notes : 0.0);
    setKey(digest, "ghostNotes", stats.ghosts);
    if (stats.notes > 0) {
        setKey(digest, "lowestNote", stats.lowest);
        setKey(digest, "highestNote", stats.highest);
    }
    setKey(digest, "fillBars", juce::var(fillRows));
    setKey(digest, "band", context.toVar());
    setKey(preview, "inspect", digest);

    return preview;
}

bool PlayerController::setPattern(te::MidiClip& clip, const juce::var& patterns,
                                  juce::String* error, const juce::String& label)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip) || playerType(clip) != "drummer")
        return fail("not a Drummer region");

    auto* object = patterns.getDynamicObject();
    if (object == nullptr)
        return fail("patterns must be an object");

    auto params = makeObject();
    for (int group = 0; group < kPatternGroupCount; ++group) {
        const auto key = juce::String(kPatternRecipeKeys[group]).fromFirstOccurrenceOf(".", false, false);
        const auto value = getKey(patterns, key);

        if (value.isVoid())
            continue;

        const auto text = value.toString();
        if (! value.isString())
            return fail(key + " must be a pattern string");
        if (! text.isEmpty()
            && (text.length() > 64 || ! text.containsOnly(".12")))
            return fail(key + " must use only . 1 and 2, up to 64 steps");

        setKey(params, kPatternRecipeKeys[group], text);
    }

    if (params.getDynamicObject()->getProperties().isEmpty())
        return fail("give at least one of kickSnare, hats, cymbals, toms or percussion");

    setKey(params, "keepSettingsOnStyleChange", true);
    return setParams(clip, params, error,
                     label.isNotEmpty() ? label : juce::String("Set Drummer Pattern"));
}

namespace {

/** A candidate render of one seed, with the pattern rule applied, used by takes.list. */
juce::var takeDigest(const te::MidiClip& clip, const juce::String& type, const juce::var& recipe,
                     const BandContext& context, int seed, int bars, double beatsPerBar)
{
    auto candidate = copyObject(recipe);
    setKey(candidate, "seed", seed);

    auto generated = generateEvents(type, candidate, context, bars);

    if (type == "drummer") {
        std::vector<PlayerEvent> patterned;
        applyPatternToEvents(type, candidate, generated.events, patterned, bars, beatsPerBar);
        std::vector<PlayerEvent> moded;
        applyKitModeRules(type, candidate, patterned, moded, beatsPerBar);
        generated.events = std::move(moded);
    }

    generated.events = songending::apply(type, getKey(candidate, "style").toString(), context,
                                         std::move(generated.events));
    const auto stats = previewStatsFor(clip, type, generated.events, bars, beatsPerBar);
    auto entry = makeObject();
    setKey(entry, "seed", seed);
    setKey(entry, "noteCount", stats.notes);
    setKey(entry, "digest", playerEventsHash(generated.events).substring(0, 8));
    return entry;
}

} // namespace

juce::var PlayerController::listTakes(const te::MidiClip& clip)
{
    auto result = makeObject();
    if (! isPlayerRegion(clip))
        return result;

    const auto type = playerType(clip);
    const auto recipe = getRecipe(clip);
    const auto seeds = seedsFromText(getKey(recipe, "takeSeeds"));
    const auto pins = seedsFromText(getKey(recipe, "takePins"));
    const int activeSeed = static_cast<int>(std::lround(number(getKey(recipe, "seed"), 1.0)));
    const int bars = regionTimingOf(recipe, beatsPerBarAtQuarter(clip.edit, clipStartBeat(clip))).bars;
    const auto context = contextFor(clip);
    const double beatsPerBar = beatsPerBarAtQuarter(clip.edit, clipStartBeat(clip));

    juce::Array<juce::var> takes;
    int activeIndex = -1;

    for (std::size_t i = 0; i < seeds.size(); ++i) {
        auto entry = takeDigest(clip, type, recipe, context, seeds[i], bars, beatsPerBar);
        setKey(entry, "active", seeds[i] == activeSeed);
        setKey(entry, "pinned", seedListContains(pins, seeds[i]));
        if (seeds[i] == activeSeed)
            activeIndex = static_cast<int>(i);
        takes.add(entry);
    }

    setKey(result, "active", activeSeed);
    setKey(result, "activeIndex", activeIndex);
    setKey(result, "takeCount", static_cast<int>(seeds.size()));
    setKey(result, "maxTakes", 8);
    setKey(result, "takes", juce::var(takes));
    return result;
}

bool PlayerController::newTake(te::MidiClip& clip, juce::String* error, const juce::String& label)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Komites region");

    const auto recipe = getRecipe(clip);
    auto seeds = seedsFromText(getKey(recipe, "takeSeeds"));
    const auto pins = seedsFromText(getKey(recipe, "takePins"));
    const int currentSeed = juce::jmax(1, static_cast<int>(number(getKey(recipe, "seed"), 1.0)));

    if (seeds.empty())
        seeds.push_back(currentSeed);

    if (seeds.size() >= 8) {
        auto victim = seeds.end();
        for (auto it = seeds.begin(); it != seeds.end(); ++it)
            if (! seedListContains(pins, *it)) {
                victim = it;
                break;
            }
        if (victim == seeds.end())
            return fail("all 8 takes are pinned; unpin one first");
        seeds.erase(victim);
    }

    const auto regionSeed = static_cast<std::uint32_t>(number(getKey(recipe, "seed"), 1.0));
    auto candidate = 1 + static_cast<int>(players::hash(regionSeed,
                                                        static_cast<std::uint32_t>(seeds.size() + 1),
                                                        players::tag("take")) % 0x7ffffffeu);
    while (seedListContains(seeds, candidate))
        candidate = 1 + candidate % 0x7ffffffe;

    seeds.push_back(candidate);

    auto params = makeObject();
    setKey(params, "takeSeeds", seedsToText(seeds));
    setKey(params, "seed", candidate);
    setKey(params, "takeActive", static_cast<int>(seeds.size()) - 1);
    return setParams(clip, params, error, label.isNotEmpty() ? label : juce::String("New Take"));
}

bool PlayerController::pinTake(te::MidiClip& clip, int seed, juce::String* error,
                               std::optional<bool> pinned, const juce::String& label)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Komites region");

    const auto recipe = getRecipe(clip);
    auto seeds = seedsFromText(getKey(recipe, "takeSeeds"));
    auto pins = seedsFromText(getKey(recipe, "takePins"));

    if (! seedListContains(seeds, seed))
        return fail("that seed is not one of this region's takes");

    const bool shouldPin = pinned.value_or(! seedListContains(pins, seed));

    if (shouldPin) {
        if (! seedListContains(pins, seed))
            pins.push_back(seed);
    } else {
        pins.erase(std::remove(pins.begin(), pins.end(), seed), pins.end());
    }

    auto params = makeObject();
    setKey(params, "takePins", seedsToText(pins));
    return setParams(clip, params, error, label.isNotEmpty() ? label : juce::String("Pin Take"));
}

bool PlayerController::setActiveTake(te::MidiClip& clip, int seed, juce::String* error,
                                     const juce::String& label)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Komites region");

    const auto seeds = seedsFromText(getKey(getRecipe(clip), "takeSeeds"));
    const auto found = std::find(seeds.begin(), seeds.end(), seed);

    if (found == seeds.end())
        return fail("that seed is not one of this region's takes");

    auto params = makeObject();
    setKey(params, "seed", seed);
    setKey(params, "takeActive", static_cast<int>(std::distance(seeds.begin(), found)));
    return setParams(clip, params, error, label.isNotEmpty() ? label : juce::String("Switch Take"));
}

bool PlayerController::newFill(te::MidiClip& clip, int fillSeed, juce::String* error,
                               const juce::String& label)
{
    if (! isPlayerRegion(clip) || playerType(clip) != "drummer") {
        if (error != nullptr)
            *error = "not a Drummer region";
        return false;
    }

    auto params = makeObject();
    setKey(params, "fillSeed", fillSeed);
    return setParams(clip, params, error, label.isNotEmpty() ? label : juce::String("New Fill"));
}

namespace {

juce::String reasonTextForSource(const te::MidiClip& clip)
{
    const auto recipe = PlayerController::getRecipe(clip);
    const auto type = PlayerController::playerType(clip);
    const auto style = getKey(recipe, "style").toString();
    const auto source = getKey(recipe, "lastSource", "rules").toString();

    if (type == "drummer") {
        const auto choice = juce::JSON::parse(getKey(recipe, "lastGrooveChoice").toString());

        if (source == "groove") {
            const int drummer = static_cast<int>(number(getKey(choice, "drummer"), 0.0));
            const auto family = getKey(choice, "family").toString();
            const double bpm = number(getKey(choice, "sourceBpm"), 0.0);
            // UX: plain words (report 57 named "Corpus take" as jargon).
            juce::String text = "Recorded groove";
            if (drummer > 0)
                text += ": drummer " + juce::String(drummer);
            if (family.isNotEmpty())
                text += ", " + family;
            if (bpm > 0.0)
                text += " at " + juce::String(juce::roundToInt(bpm)) + " BPM";
            return text;
        }

        const auto profile = getKey(choice, "rulesProfile", style).toString();
        return "Pattern from rules: " + profile;
    }

    return displayName(type) + ": " + style;
}

} // namespace

juce::var PlayerController::explain(const te::MidiClip& clip)
{
    return explain(clip, inspect(clip));
}

juce::var PlayerController::explain(const te::MidiClip& clip, const juce::var& digest)
{
    auto result = makeObject();
    if (! isPlayerRegion(clip))
        return result;

    const auto recipe = getRecipe(clip);
    const auto type = playerType(clip);
    juce::Array<juce::var> reasons;
    juce::StringArray parts;

    auto addReason = [&reasons, &parts](const juce::String& kind, const juce::String& text) {
        if (text.isEmpty())
            return;
        auto reason = makeObject();
        setKey(reason, "kind", kind);
        setKey(reason, "text", text);
        reasons.add(reason);
        parts.add(text);
    };

    addReason("source", reasonTextForSource(clip));

    // K1: a visible "no chords" state. A pitched player says whose chords it plays, and says so
    // plainly when it falls back to the style's default progression.
    if (type != "drummer" && type != "percussion") {
        const auto chordsSource = getKey(recipe, "lastChordsSource").toString();
        const bool ignoringTrack = static_cast<bool>(getKey(recipe, "ignoreTrackChords", false));
        if (static_cast<bool>(getKey(recipe, "lastChordsDefault", false)))
            addReason("chords", (ignoringTrack ? juce::String("Track chords ignored: playing ")
                                               : juce::String("No Chord track yet: playing "))
                                    + chordsSource.fromFirstOccurrenceOf("default ", false, false)
                                    + " by default");
        else if (chordsSource.isNotEmpty())
            addReason("chords", "Chords from " + chordsSource);
    }

    juce::StringArray fillBars;
    if (auto* fills = getKey(digest, "fillBars").getArray())
        for (const auto& bar : *fills)
            fillBars.add(bar.toString());
    if (! fillBars.isEmpty())
        addReason("fills", "Fill bars: " + fillBars.joinIntoString(", "));

    if (type == "keys") {
        const auto family = getKey(digest, "voicingFamily").toString();
        if (family.isNotEmpty())
            addReason("voicing", "Voicing: " + family);
    }

    if (auto* warnings = getKey(digest, "styleFallbackWarnings").getArray())
        for (const auto& warning : *warnings)
            addReason("warning", warning.toString());

    const int dropped = static_cast<int>(std::lround(number(getKey(recipe, "lastDroppedForKit"), 0.0)));
    if (dropped > 0)
        addReason("warning", juce::String(dropped) + " notes dropped for the kit");

    setKey(result, "clipId", clip.itemID.toString());
    setKey(result, "type", type);
    setKey(result, "text", parts.joinIntoString("; "));
    setKey(result, "reasons", juce::var(reasons));
    return result;
}

juce::var PlayerController::inspectBand(te::Edit& edit, double startBeat, int bars)
{
    bars = juce::jlimit(1, kMaxPlayerBars, bars);
    startBeat = juce::jmax(0.0, startBeat);
    const double beatsPerBar = beatsPerBarAt(edit, startBeat);

    BandContextBuilder::Options options;
    options.playerType = "keys";
    options.followChords = true;
    options.followTrackId = BandContextBuilder::firstDrummerTrack(edit);
    options.humanize = 0.5;

    const double startQuarter = toQuarter(edit, startBeat);
    const auto context = BandContextBuilder::build(edit, startQuarter,
                                                   static_cast<double>(bars) * beatsPerBar, options);

    // W1-X8: startBeat and section start and end are edit beats, like the startBeat argument;
    // beatsPerBar is quarter beats.
    auto result = makeObject();
    setKey(result, "startBeat", startBeat);
    setKey(result, "bars", bars);
    setKey(result, "beatsPerBar", beatsPerBar);
    setKey(result, "bpm", context.pocket.bpm);

    juce::Array<juce::var> sections;
    for (const auto& section : context.sections) {
        auto entry = makeObject();
        setKey(entry, "name", section.name);
        setKey(entry, "role", BandContext::roleId(section.role));
        setKey(entry, "start", toEngine(edit, startQuarter + section.startBeat));
        setKey(entry, "end", toEngine(edit, startQuarter + section.endBeat));
        setKey(entry, "energy", section.energy);
        sections.add(entry);
    }
    setKey(result, "sections", juce::var(sections));

    juce::Array<juce::var> energy;
    for (int bar = 0; bar < bars; ++bar)
        energy.add(context.energyAt(static_cast<double>(bar) * beatsPerBar));
    setKey(result, "energyCurve", juce::var(energy));

    // N3: the phrase plan of the band, one role name per bar (see BandContext::phrasePlan).
    {
        juce::Array<juce::var> phraseRoles;
        for (const auto& bar : context.phrasePlan())
            phraseRoles.add(BandContext::phraseRoleId(bar.role));
        setKey(result, "phraseRoles", juce::var(phraseRoles));
    }

    auto decisions = makeObject();

    juce::Array<juce::var> pushList;
    for (bool push : context.decisions.pushIntoSection)
        pushList.add(push);
    setKey(decisions, "pushIntoSection", juce::var(pushList));

    auto ownerId = [](FillOwner owner) {
        switch (owner) {
            case FillOwner::drums: return juce::String("drums");
            case FillOwner::bass: return juce::String("bass");
            case FillOwner::keys: return juce::String("keys");
            default: return juce::String("none");
        }
    };

    juce::Array<juce::var> owners;
    for (auto owner : context.decisions.fillOwner)
        owners.add(ownerId(owner));
    setKey(decisions, "fillOwner", juce::var(owners));

    // layOut is the drums' rests; layOutBass the bass rests. The heartbeat and the bass hold
    // mark the breakdown bars the drums and the bass play on (N1).
    const auto boolArray = [](const std::vector<bool>& values) {
        juce::Array<juce::var> list;
        for (bool value : values)
            list.add(value);
        return juce::var(list);
    };
    setKey(decisions, "layOut", boolArray(context.decisions.layOut));
    setKey(decisions, "layOutBass", boolArray(context.decisions.layOutBass));
    setKey(decisions, "drumHeartbeat", boolArray(context.decisions.drumHeartbeat));
    setKey(decisions, "bassHoldRoot", boolArray(context.decisions.bassHoldRoot));

    juce::Array<juce::var> fillSpans;
    for (const auto& span : context.decisions.fillSpans) {
        auto entry = makeObject();
        setKey(entry, "startBeat", span.startBeat);
        setKey(entry, "endBeat", span.endBeat);
        fillSpans.add(entry);
    }
    setKey(decisions, "fillSpans", juce::var(fillSpans));

    juce::Array<juce::var> accents;
    for (int accent : context.decisions.accentMap)
        accents.add(accent);
    setKey(decisions, "accentMap", juce::var(accents));

    juce::Array<juce::var> velocities;
    for (double velocity : context.decisions.drumBarVelocity)
        velocities.add(velocity);
    setKey(decisions, "drumBarVelocity", juce::var(velocities));

    setKey(result, "decisions", decisions);
    return result;
}

//==============================================================================
// U-01 (R20 E10): user presets in app data.

namespace {

juce::File& presetRootOverride()
{
    static juce::File root;
    return root;
}

juce::File presetFile()
{
    return PlayerController::userPresetRoot().getChildFile("presets.json");
}

juce::var loadPresetsFile()
{
    auto empty = makeObject();
    const auto file = presetFile();

    if (! file.existsAsFile())
        return empty;

    juce::var parsed;
    const auto parseResult = juce::JSON::parse(file.loadFileAsString(), parsed);

    if (parseResult.failed() || ! parsed.isObject())
        return empty; // a corrupt file degrades to the built-in presets

    return parsed;
}

bool storePresetsFile(const juce::var& root)
{
    const auto file = presetFile();
    file.getParentDirectory().createDirectory();

    if (! file.getParentDirectory().isDirectory())
        return false;

    return file.replaceWithText(juce::JSON::toString(root, true));
}

juce::Array<juce::var> userPresetArray(const juce::String& type)
{
    juce::Array<juce::var> result;
    const auto root = loadPresetsFile();

    if (auto* presets = getKey(root, "presets").getArray())
        for (const auto& preset : *presets)
            if (getKey(preset, "type").toString().equalsIgnoreCase(type))
                result.add(preset);

    return result;
}

bool storeUserPresetArray(const juce::String& type, const juce::Array<juce::var>& typePresets)
{
    auto root = loadPresetsFile();
    juce::Array<juce::var> all;

    if (auto* presets = getKey(root, "presets").getArray())
        for (const auto& preset : *presets)
            if (! getKey(preset, "type").toString().equalsIgnoreCase(type))
                all.add(preset);

    for (const auto& preset : typePresets)
        all.add(preset);

    setKey(root, "presets", juce::var(all));
    return storePresetsFile(root);
}

} // namespace

juce::File PlayerController::userPresetRoot()
{
    const auto& override = presetRootOverride();

    if (override != juce::File())
        return override;

    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus");
}

PlayerController::PresetRootGuard::PresetRootGuard(const juce::File& root)
{
    presetRootOverride() = root;
}

PlayerController::PresetRootGuard::~PresetRootGuard()
{
    presetRootOverride() = juce::File();
}

juce::var PlayerController::describeUserPresets(const juce::String& rawType)
{
    const auto type = normaliseType(rawType);
    juce::Array<juce::var> result;

    for (const auto& preset : userPresetArray(type)) {
        auto entry = makeObject();
        setKey(entry, "id", "user:" + getKey(preset, "name").toString());
        setKey(entry, "name", getKey(preset, "name"));
        setKey(entry, "params", getKey(preset, "params"));
        setKey(entry, "source", "user");
        setKey(entry, "created", getKey(preset, "created"));
        if (hasKey(preset, "note"))
            setKey(entry, "note", getKey(preset, "note"));
        result.add(entry);
    }

    return juce::var(result);
}

bool PlayerController::saveUserPreset(const te::MidiClip& clip, const juce::String& name,
                                      const juce::String& note, juce::String* error)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isPlayerRegion(clip))
        return fail("not a Komites region");

    const auto trimmed = name.trim();
    if (trimmed.isEmpty())
        return fail("a preset needs a name");

    const auto type = playerType(clip);
    const auto recipe = getRecipe(clip);
    const auto allowed = allowedKeys(type);

    auto isPortablePresetKey = [](const juce::String& key) {
        return key != "followTrackId" && key != "bars" && key != "seed"
            && key != "takeSeeds" && key != "takePins" && key != "takeActive"
            && key != "fillSeed";
    };

    auto params = makeObject();
    if (auto* object = recipe.getDynamicObject())
        for (const auto& p : object->getProperties()) {
            const auto key = p.name.toString();
            if (allowed.contains(key) && isPortablePresetKey(key))
                setKey(params, key, p.value);
        }

    auto entry = makeObject();
    setKey(entry, "type", type);
    setKey(entry, "name", trimmed);
    setKey(entry, "params", params);
    setKey(entry, "created", juce::Time::getCurrentTime().toISO8601(true));
    if (note.isNotEmpty())
        setKey(entry, "note", note);

    auto presets = userPresetArray(type);
    bool replaced = false;

    for (int i = 0; i < presets.size(); ++i)
        if (getKey(presets[i], "name").toString().equalsIgnoreCase(trimmed)) {
            presets.set(i, entry);
            replaced = true;
            break;
        }

    if (! replaced)
        presets.add(entry);

    if (! storeUserPresetArray(type, presets))
        return fail("could not save preset file");

    return true;
}

bool PlayerController::applyUserPreset(te::MidiClip& clip, const juce::String& name,
                                       juce::String* error, const juce::String& label)
{
    const auto type = playerType(clip);
    const auto wanted = name.startsWith("user:") ? name.fromFirstOccurrenceOf(":", false, false)
                                                  : name;

    for (const auto& preset : userPresetArray(type))
        if (getKey(preset, "name").toString().equalsIgnoreCase(wanted)) {
            auto params = copyObject(getKey(preset, "params"));
            setKey(params, "presetId", getKey(preset, "name").toString());
            setKey(params, "keepSettingsOnStyleChange", true);
            return setParams(clip, params, error,
                             label.isNotEmpty() ? label : juce::String("Apply User Preset"));
        }

    if (error != nullptr)
        *error = "Unknown user preset '" + name + "' for " + type;
    return false;
}

} // namespace kantus

