#include "engine/PlayerController.h"

#include "engine/Profiling.h"
#include "engine/BandContextBuilder.h"
#include "engine/BassGenerator.h"
#include "engine/ComposeEngine.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumMap.h"
#include "engine/GrooveLibrary.h"
#include "engine/GrooveStats.h"
#include "engine/KeysGenerator.h"
#include "engine/MarkerController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/SynthPlayerGenerator.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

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
                                             "rightPosition" };

const juce::StringArray kDrummerStyles { "rock", "pop", "funk", "jazz", "ballad", "punk", "electronic",
                                         "soul", "hiphop", "latin", "reggae", "afrobeat", "disco",
                                         "country", "gospel", "blues", "shuffle", "halftimerock",
                                         "motown", "neosoul", "bossa", "samba",
                                         // A3-05: the electronic kit mapping styles. A3-07 gives them
                                         // their own rules profiles.
                                         "house", "techno", "trap", "boombap", "ukgarage",
                                         "drumandbass", "electro", "lofi", "minimal" };

juce::ValueTree findPlayerNode(const te::MidiClip& clip)
{
    return clip.state.getChildWithName(kPlayerNode);
}

double clipStartBeat(const te::Clip& clip)
{
    return clip.edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

double clipEndBeat(const te::Clip& clip)
{
    return clip.edit.tempoSequence.toBeats(clip.getPosition().getEnd()).inBeats();
}

// 2H-A03: the bar length in quarter note beats, the same measure BandContext::beatsPerBar()
// reports, so a 6/8 bar is three beats and a 12/8 bar is six.
double beatsPerBarAt(const te::Edit& edit, double beat)
{
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(juce::jmax(0.0, beat)));
    const int numerator = juce::jmax(1, static_cast<int>(signature.numerator.get()));
    const int denominator = juce::jmax(1, static_cast<int>(signature.denominator.get()));
    return static_cast<double>(numerator) * 4.0 / static_cast<double>(denominator);
}

double bpmAt(const te::Edit& edit, double beat)
{
    return edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(juce::jmax(0.0, beat))).getBpm();
}

juce::String normaliseType(const juce::String& raw)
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

int typeRank(const juce::String& type)
{
    if (type == "drummer") return 0;
    if (type == "bass") return 1;
    if (type == "keys") return 2;
    return 3;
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
    if (type == "bass") return "Bass Player";
    if (type == "keys") return "Keyboard Player";
    if (type == "synth") return "Synth Player";
    return "Drummer";
}

juce::String defaultStyle(const juce::String& type)
{
    if (type == "bass") return "rockFinger";
    if (type == "keys") return "blockChords";
    if (type == "synth") return "arpUp";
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

double number(const juce::var& value, double fallback)
{
    if (value.isInt() || value.isInt64() || value.isDouble() || value.isBool())
        return static_cast<double>(value);
    if (value.isString() && value.toString().containsOnly("0123456789.-+eE") && value.toString().isNotEmpty())
        return value.toString().getDoubleValue();
    return fallback;
}

//==============================================================================
juce::StringArray stylesFor(const juce::String& type)
{
    if (type == "bass") return BassGenerator::styleIds();
    if (type == "keys") return KeysGenerator::styleIds();
    if (type == "synth") return SynthPlayerGenerator::styleIds();
    return kDrummerStyles;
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
    setKey(v, "presetId", juce::String());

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
    setKey(v, "brushMode", "off");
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
    else
        clamped = drummerRequestVar(drummerRequestFrom(recipe));

    if (auto* o = clamped.getDynamicObject())
        for (const auto& p : o->getProperties())
            result.getDynamicObject()->setProperty(p.name, p.value);

    setKey(result, "bars", juce::jlimit(1, 64, static_cast<int>(std::lround(number(getKey(result, "bars"), 4.0)))));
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
        if (!stylesFor(type).contains(style))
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
};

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

        // 2H-A04: the off eighth band, from just after the eighth to the triplet sixteenth.
        // A straight take (0.5) measures 0.5, a swung take about 0.667, and the old
        // [0.45, 0.72) window mixed the beat's own notes into the mean.
        if (frac > 0.52 && frac < 0.90) {
            sum += frac;
            ++count;
        }
    }

    return count > 0 ? sum / static_cast<double>(count) : 0.5;
}

Generated generateEvents(const juce::String& type, const juce::var& recipe, const BandContext& context, int bars){
    Generated out;

    if (type == "bass") {
        auto request = BassGenerator::requestFromVar(recipe);
        request.bars = bars;
        out.events = BassGenerator::generate(request, context);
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

    auto request = drummerRequestFrom(recipe);
    request.bars = bars;
    request.beatsPerBar = juce::jmax(1, static_cast<int>(std::lround(context.beatsPerBar())));
    request.bpm = context.pocket.bpm;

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

    // R20 DR8 and DR9: the corpus renderer brings its own hats and snare, so a requested
    // percussion or brush layer plays through the rules profile instead of being dropped.
    const bool layeredRules = request.percussion != "off" || request.brushMode != "off";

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

        const bool dedicated = DrummerGenerator::hasDedicatedProfile(request.style);
        setKey(out.choice, "served", false);
        setKey(out.choice, "rulesProfile", dedicated ? request.style.trim().toLowerCase() : juce::String("rock"));

        auto reason = getKey(out.choice, "reason").toString();
        if (reason.isEmpty())
            reason = layeredRules ? "the percussion or brush layer only plays on the rules profile"
                                  : "the corpus cannot serve " + request.style;
        reason += dedicated ? "; the rules profile for " + request.style + " plays it"
                            : "; the rock rules profile plays it";
        setKey(out.choice, "reason", reason);
    }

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
    bool batched = false;      // A3-10: the sequence was rebuilt offline and swapped in one step
};

WriteStats writeEvents(te::MidiClip& clip, const juce::String& type,
                       const std::vector<PlayerEvent>& events, juce::UndoManager* um)
{
    KANTUS_ZONE("Player writeEvents");
    WriteStats stats;
    const bool drums = type == "drummer";
    const auto gm = DrumMap::generalMidi();
    // A2-05 and 2H-A01: a region outside a kit still reads its map through drumMapFor, so the
    // SFZ kit calibration applies to the velocities written into the clip.
    const auto kit = PlayerController::drumMapFor(clip);

    // A note must not ring into the next note of the same pitch: a sustained Keys or external
    // VST3 voice cuts early when it does. This runs where the notes are built, on the message
    // thread, and trims each note just before the next same-pitch start. 2H-A09: a hit that
    // starts within 30 ms of the next same-pitch hit is a flam, so the earlier one is dropped
    // instead of being stretched past the next start.
    std::vector<double> noteLengths(events.size(), 0.01);
    std::vector<bool> droppedSamePitch(events.size(), false);
    {
        struct SamePitchNote {
            std::size_t index;
            int pitch;
            double start;
            double length;
        };

        std::vector<SamePitchNote> samePitch;

        for (std::size_t i = 0; i < events.size(); ++i) {
            const auto& e = events[i];
            if (e.kind != PlayerEvent::Kind::note && e.kind != PlayerEvent::Kind::keyswitch)
                continue;

            int pitch = e.pitch;
            if (drums && e.kind == PlayerEvent::Kind::note) {
                pitch = kitNoteFor(kit, gm.pieceFor(e.pitch), e.pitch);
                if (pitch < 0)
                    continue;
            }

            const auto length = juce::jmax(0.01, e.lengthBeats);
            noteLengths[i] = length;
            samePitch.push_back({ i, juce::jlimit(0, 127, pitch),
                                  juce::jmax(0.0, e.startBeats), length });
        }

        std::stable_sort(samePitch.begin(), samePitch.end(),
                         [](const SamePitchNote& a, const SamePitchNote& b) {
                             if (a.pitch != b.pitch)
                                 return a.pitch < b.pitch;
                             return a.start < b.start;
                         });

        for (std::size_t i = 0; i + 1 < samePitch.size(); ++i) {
            auto& note = samePitch[i];
            if (note.pitch != samePitch[i + 1].pitch)
                continue;

            const double gap = samePitch[i + 1].start - note.start;

            if (gap < 0.03) {
                droppedSamePitch[note.index] = true;
                continue;
            }

            const double maxEnd = samePitch[i + 1].start - 0.01;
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
        if (droppedSamePitch[eventIndex])
            continue;

        const auto& e = events[eventIndex];
        const auto start = juce::jmax(0.0, e.startBeats);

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
            }

            PendingEvent write;
            write.note = true;
            write.pitch = juce::jlimit(0, 127, pitch);
            write.start = start;
            write.length = noteLengths[eventIndex];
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

    auto writePending = [] (te::MidiList& list, const std::vector<PendingEvent>& writes, juce::UndoManager* manager) {
        for (const auto& write : writes) {
            const auto start = te::BeatPosition::fromBeats (juce::jmax (0.0, write.start));

            if (write.note)
                list.addNote (write.pitch, start, te::BeatDuration::fromBeats (write.length),
                              write.velocity, 0, manager);
            else
                list.addControllerEvent (start, write.controller, write.value, manager);
        }
    };

    const bool canSwap = ! clip.hasAnyTakes()
                         && ! clip.state.getChildWithName (te::IDs::TAKES).isValid()
                         && clip.getSequence().getSysexEvents().isEmpty()
                         && clip.getSequence().state.getParent() == clip.state;

    if (canSwap) {
        auto freshState = te::MidiList::createMidiList();
        freshState.copyPropertiesFrom (clip.getSequence().state, nullptr);
        te::MidiList fresh (freshState, nullptr);
        writePending (fresh, pending, nullptr);

        // Tracktion invariant: the offline list holds every pending note and controller
        // before it touches the clip.
        if (fresh.getNumNotes() == pendingNotes && fresh.getNumControllerEvents() == pendingControllers) {
            const auto oldSequence = clip.state.getChildWithName (te::IDs::SEQUENCE);

            // Add first, then remove, so MidiClip always has a sequence to return.
            clip.state.appendChild (freshState, um);
            clip.state.removeChild (oldSequence, um);

            stats.batched = clip.getSequence().getNumNotes() == pendingNotes
                            && clip.getSequence().getNumControllerEvents() == pendingControllers;
            jassert (stats.batched);
        }
    }

    if (! stats.batched) {
        auto& sequence = clip.getSequence();
        sequence.removeAllNotes (um);
        sequence.removeAllControllers (um);
        writePending (sequence, pending, um);
    }

    return stats;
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
    return { "drummer", "bass", "keys", "synth" };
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
        else if (key == "rate")
            setKey(entry, "range", juce::Array<juce::var> { 1, 8 });
        else if (key == "gate")
            setKey(entry, "range", juce::Array<juce::var> { 0.05, 1.5 });
        else if (key == "octaveRange")
            setKey(entry, "range", juce::Array<juce::var> { 1, 4 });
        else if (key == "phraseLength")
            setKey(entry, "range", juce::Array<juce::var> { 1, 8 });
        else if (key == "slideTime")
            setKey(entry, "range", juce::Array<juce::var> { 0.0, 8.0 });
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
                                                        "rootFifthOctave", "broken" });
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
                                                    "rootFifthOctave", "broken" });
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

    return {};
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
        } else {
            const bool halfTime = id == "halftimerock";
            const bool neoSoul = id == "neosoul";
            setKey(entry, "name", halfTime ? juce::String("Half Time Rock")
                                    : neoSoul ? juce::String("Neo Soul")
                                    : id == "boombap" ? juce::String("Boom Bap")
                                    : id == "ukgarage" ? juce::String("UK Garage")
                                    : id == "drumandbass" ? juce::String("Drum and Bass")
                                    : id == "lofi" ? juce::String("Lo-Fi")
                                              : id.substring(0, 1).toUpperCase() + id.substring(1));
            setKey(entry, "grooveFamilies", DrumGrooveEngine::familiesForStyle(id));
        }
        styles.add(entry);
    }

    auto result = makeObject();
    setKey(result, "type", type);
    setKey(result, "styles", styles);
    if (type == "drummer" && GrooveLibrary::shared().isLoaded())
        setKey(result, "personas", DrumGrooveEngine::describePersonas(GrooveLibrary::shared()));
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

BandContext PlayerController::contextFor(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    const auto recipe = nodeToVar(node);
    const double start = clipStartBeat(clip);
    const int bars = juce::jlimit(1, 64, static_cast<int>(std::lround(number(getKey(recipe, "bars"), 4.0))));

    BandContextBuilder::Options options;
    options.playerType = playerType(clip);
    options.followChords = static_cast<bool>(getKey(recipe, "followChords", true));
    options.chordSource = getKey(recipe, "chordSource", "global").toString();
    options.regionChords = node.getChildWithName(BandContextBuilder::regionChordsNode());
    options.followTrackId = resolvedFollowTrack(clip);
    options.swing = number(getKey(recipe, "swing"), 0.0);
    options.swingSixteenths = static_cast<bool>(getKey(recipe, "swingSixteenths", false));
    options.swingLock = static_cast<bool>(getKey(recipe, "swingLock", false));
    options.feel = number(getKey(recipe, "feel"), 0.0);
    options.humanize = number(getKey(recipe, "humanize"), 0.5);
    options.self = &clip;

    return BandContextBuilder::build(clip.edit, start, bars * beatsPerBarAt(clip.edit, start), options);
}

bool PlayerController::regenerate(te::MidiClip& clip, const juce::String& label, bool beginTransaction)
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

    if (storedVersion < generatorVersion) {
        const auto common = commonDefaults(type, node.getProperty("style").toString(), bpmAt(edit, clipStartBeat(clip)));
        if (auto* o = common.getDynamicObject())
            for (const auto& p : o->getProperties())
                if (!node.hasProperty(p.name) && p.name != kVersionProp && p.name != kRevisionProp)
                    node.setProperty(p.name, p.value, um);
        if (type == "drummer" && !node.hasProperty("engine"))
            node.setProperty("engine", "rules", um); // keeps old regions on the rules player
        node.setProperty(kVersionProp, generatorVersion, um);
        node.setProperty(kTypeProp, type, um);
    }

    if (storedVersion < generatorVersion || storedRevision < kGeneratorRevision)
        node.setProperty(kRevisionProp, kGeneratorRevision, um);

    const auto recipe = nodeToVar(node);
    const double start = clipStartBeat(clip);
    const int bars = juce::jlimit(1, 64, static_cast<int>(std::lround(number(getKey(recipe, "bars"), 4.0))));
    const auto context = contextFor(clip);
    const auto generated = generateEvents(type, recipe, context, bars);

    // Baked notes are relative to the content start, so a trimmed start must not shift them.
    if (clip.getPosition().getOffset() > te::TimeDuration())
        clip.setOffset(te::TimeDuration());

    const auto stats = writeEvents(clip, type, generated.events, um);

    // Hits the kit has no pad for (after fallbacks) are dropped; the receipt says how many.
    if (type == "drummer") {
        node.setProperty("lastDroppedForKit", stats.droppedForKit, um);
        node.setProperty("lastFillBars", fillBarsText(generated.events, beatsPerBarAt(edit, start)), um);
        node.setProperty("lastFillSpans",
                         juce::JSON::toString(fillSpansOf(generated.events, beatsPerBarAt(edit, start)), true), um);
        node.setProperty("measuredSwing", measuredSwingOfEvents(generated.events), um);
        // A3-07: the exposed 16th swing value, as an MPC style percentage (UNVERIFIED).
        node.setProperty("lastSwingPercent",
                         mpcSwingPercent(number(getKey(recipe, "swing"), 0.0)), um);
    }

    const double lengthBeats = static_cast<double>(bars) * beatsPerBarAt(edit, start);
    clip.setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start + lengthBeats)), false);

    node.setProperty("lastSource", generated.source, um);
    node.setProperty("lastWriteMode", stats.batched ? "batched" : "incremental", um);
    node.setProperty("lastEventsHash", playerEventsHash(generated.events), um);
    if (generated.choice.isObject())
        node.setProperty("lastGrooveChoice", juce::JSON::toString(generated.choice, true), um);
    else if (node.hasProperty("lastGrooveChoice"))
        node.removeProperty("lastGrooveChoice", um);
    return true;
}

int PlayerController::regenerateFollowers(te::Edit& edit, const te::Track& changedTrack,
                                          double startBeat, double endBeat)
{
    std::set<juce::String> visited { changedTrack.itemID.toString() };
    std::vector<juce::String> frontier { changedTrack.itemID.toString() };
    int count = 0;

    for (int depth = 0; depth < 3 && !frontier.empty(); ++depth) {
        std::vector<te::MidiClip*> candidates;

        for (auto* clip : playerRegions(edit)) {
            const auto* track = clip->getTrack();
            if (track == nullptr || visited.count(track->itemID.toString()) > 0)
                continue;
            if (clipEndBeat(*clip) <= startBeat || clipStartBeat(*clip) >= endBeat)
                continue;
            const auto follow = resolvedFollowTrack(*clip);
            if (follow.isValid()
                && std::find(frontier.begin(), frontier.end(), follow.toString()) != frontier.end())
                candidates.push_back(clip);
        }

        sortBandOrder(candidates);
        std::vector<juce::String> next;

        for (auto* clip : candidates) {
            if (regenerate(*clip, {}, false))
                ++count;
            const auto id = clip->getTrack()->itemID.toString();
            if (visited.insert(id).second)
                next.push_back(id);
        }

        frontier = next;
    }

    return count;
}

int PlayerController::regenerateChordFollowers(te::Edit& edit, double startBeat, double endBeat,
                                               const juce::String& label, bool beginTransaction)
{
    std::vector<te::MidiClip*> targets;
    for (auto* clip : playerRegions(edit)) {
        const auto node = findPlayerNode(*clip);
        if (playerType(*clip) == "drummer" || !static_cast<bool>(node.getProperty("followChords", true)))
            continue;
        if (node.getProperty("chordSource", "global").toString() == "region")
            continue;
        if (clipEndBeat(*clip) <= startBeat || clipStartBeat(*clip) >= endBeat)
            continue;
        targets.push_back(clip);
    }

    if (targets.empty())
        return 0;

    if (beginTransaction)
        undo::beginTransaction(edit, label.isNotEmpty() ? label : juce::String("Follow Chords"));

    sortBandOrder(targets);
    int count = 0;
    for (auto* clip : targets)
        if (regenerate(*clip, {}, false))
            ++count;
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

    return fail("a Session Player needs a MIDI track or a drum machine kit");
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

    setKey(recipe, "bars", juce::jlimit(1, 64, hasKey(options.params, "bars")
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

    const int bars = static_cast<int>(getKey(recipe, "bars"));
    const double lengthBeats = static_cast<double>(bars) * beatsPerBarAt(edit, start);
    const auto range = te::TimeRange(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start)),
                                     edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start + lengthBeats)));
    const auto name = options.name.isNotEmpty() ? options.name : displayName(type);

    auto clip = track.insertMIDIClip(name, range, nullptr);
    if (clip == nullptr)
        return fail("the engine could not create the region");

    if (type == "drummer")
        clip->setMidiChannel(te::MidiChannel(10));

    juce::ValueTree node(kPlayerNode);
    writeRecipe(node, recipe, nullptr);
    clip->state.appendChild(node, nullptr);

    regenerate(*clip, {}, false);
    regenerateFollowers(edit, track, start, start + lengthBeats);
    return clip.get();
}

int PlayerController::insertRegionsPerMarker(te::Edit& edit, te::AudioTrack& selected, const juce::String& type,
                                             const juce::var& params, juce::Array<te::MidiClip*>* created,
                                             juce::String* error)
{
    const auto markers = MarkerController::getMarkers(edit);
    if (markers.empty()) {
        if (error != nullptr)
            *error = "the project has no arrangement markers";
        return 0;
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

    // One seed for the whole run keeps the player recognisable from section to section.
    auto shared = copyObject(params);
    if (!hasKey(shared, "seed"))
        setKey(shared, "seed", static_cast<juce::int64>(juce::Random().nextInt(0x7ffffffe) + 1));

    int count = 0;
    for (std::size_t i = 0; i < markers.size(); ++i) {
        const auto& marker = markers[i];
        double length = marker.lengthBeats;
        if (length <= 0.0)
            length = i + 1 < markers.size() ? markers[i + 1].startBeat - marker.startBeat : 0.0;

        const double bpb = beatsPerBarAt(edit, marker.startBeat);
        const int bars = length > 0.0 ? juce::jmax(1, static_cast<int>(std::lround(length / bpb)))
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

        if (auto* clip = insertRegion(track, options, error)) {
            ++count;
            if (created != nullptr)
                created->add(clip);
        }
    }
    return count;
}

bool PlayerController::setParams(te::MidiClip& clip, const juce::var& params, juce::String* error,
                                 const juce::String& label)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    auto node = findPlayerNode(clip);
    if (!node.isValid() || !isPlayerRegion(clip))
        return fail("not a Session Player region");

    const auto type = playerType(clip);
    if (params.getDynamicObject() == nullptr)
        return fail("params must be an object");
    if (const auto problem = validateParams(type, params, clip.edit, clip.getTrack()); problem.isNotEmpty())
        return fail(problem);

    const auto current = nodeToVar(node);
    auto next = copyObject(current);
    const double start = clipStartBeat(clip);

    const auto newStyle = getKey(params, "style", getKey(current, "style")).toString();
    const bool styleChanged = hasKey(params, "style") && newStyle != getKey(current, "style").toString();

    if (styleChanged && !static_cast<bool>(getKey(params, "keepSettingsOnStyleChange", false))) {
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
        if (!static_cast<bool>(getKey(current, "swingLock", false)) && !hasKey(params, "swing"))
            setKey(next, "swing", defaultSwingFor(type, newStyle, bpmAt(clip.edit, start)));
    }

    if (auto* given = params.getDynamicObject())
        for (const auto& p : given->getProperties())
            if (!kControlKeys.contains(p.name.toString()))
                setKey(next, p.name.toString(), p.value);

    next = normaliseRecipe(type, next);

    undo::beginTransaction(clip.edit, label.isNotEmpty() ? label : "Adjust " + displayName(type));
    writeRecipe(node, next, &clip.edit.getUndoManager());
    regenerate(clip, {}, false);
    regenerateFollowers(clip.edit, *clip.getTrack(), start, clipEndBeat(clip));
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
        return fail("not a Session Player region");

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
    regenerateFollowers(edit, *clip.getTrack(), clipStartBeat(clip), clipEndBeat(clip));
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

bool PlayerController::convertToMidi(te::MidiClip& clip)
{
    auto node = findPlayerNode(clip);
    if (!node.isValid())
        return false;

    undo::beginTransaction(clip.edit, "Convert " + displayName(playerType(clip)) + " to MIDI");
    clip.state.removeChild(node, &clip.edit.getUndoManager());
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
    setKey(params, "engine", "rules");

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
    setKey(params, "engine", "rules");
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
    std::vector<double> starts;

    for (auto* note : sequence.getNotes()) {
        ++notes;
        const int pitch = note->getNoteNumber();
        const int velocity = note->getVelocity();
        velocitySum += velocity;
        lowest = juce::jmin(lowest, pitch);
        highest = juce::jmax(highest, pitch);
        if (velocity < 50)
            ++ghosts;
        starts.push_back(note->getStartBeat().inBeats());

        if (type != "drummer") {
            ++pitched;
            const auto& chord = context.chordAt(note->getStartBeat().inBeats() + 0.01);
            const int pc = ((pitch % 12) + 12) % 12;
            for (const int pcChord : chord.pitchClasses())
                if (pcChord == pc) {
                    ++onChordTones;
                    break;
                }
        }
    }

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
        for (double s : starts)
            for (const auto& onset : context.followRhythm)
                if (std::abs(players::beatsToMs(s - onset.beat, bpm)) <= 30.0) {
                    ++aligned;
                    break;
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
    if (!context.followRhythm.empty() && !starts.empty())
        setKey(result, "followAlignment", static_cast<double>(aligned) / static_cast<double>(starts.size()));
    setKey(result, "eventsHash", getKey(recipe, "lastEventsHash"));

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
        const double beatsPerBar = juce::jmax(1.0, static_cast<double>(context.pocket.beatsPerBar));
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

        for (auto* note : sequence.getNotes()) {
            const double start = note->getStartBeat().inBeats();
            const int velocity = note->getVelocity();
            const int bar = juce::jlimit(0, bars - 1, static_cast<int>(std::floor(start / beatsPerBar + 1.0e-9)));
            ++notesPerBar[static_cast<std::size_t>(bar)];

            const auto pieceId = type == "drummer" ? drumPieceId(map.pieceFor(note->getNoteNumber()))
                                                   : juce::String(note->getNoteNumber());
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

            if (! DrummerGenerator::hasDedicatedProfile(style))
                warnings.add("style " + style + " falls back to the rock rules profile");

            if (hasKey(recipe, "engine") && getKey(recipe, "engine").toString() == "rules" && corpusStyle)
                warnings.add("engine is pinned to rules, the corpus take is muted");
        }
        setKey(result, "styleFallbackWarnings", juce::var(warnings));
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
        undo::beginTransaction(edit, "Upgrade Session Players");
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
    add("kantus.player.setParameter", "Change one Session Player key", "clipId, name, value");
    add("kantus.player.convertToMidi", "Remove the PLAYER block and keep the notes", "clipId");
    add("kantus.player.insertPerMarker", "Create one region per arrangement marker", "type, style");
    add("kantus.player.upgradeAll", "Upgrade out of date Session Player regions", "dryRun");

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
    setKey(object, "startBeat", clipStartBeat(clip));
    setKey(object, "lengthBeats", clip.getLengthInBeats().inBeats());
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
    } else if (type == "bass") {
        addPreset("root_lock", "Locked Foundation",
                  { { "complexity", 0.32 }, { "intensity", 0.65 }, { "followStrength", 0.88 }, { "melody", 0.15 }, { "octaves", 0.10 }, { "phrasing", 0.25 } });
        addPreset("walking_octaves", "Disco / Pop Octaves",
                  { { "complexity", 0.65 }, { "intensity", 0.72 }, { "followStrength", 0.65 }, { "melody", 0.35 }, { "octaves", 0.75 }, { "slides", 0.35 } });
        addPreset("melodic_sync", "Melodic Fill Player",
                  { { "complexity", 0.76 }, { "intensity", 0.60 }, { "followStrength", 0.45 }, { "melody", 0.72 }, { "phrasing", 0.68 }, { "fills", 0.45 } });
        addPreset("deep_sub", "Deep Anchor",
                  { { "complexity", 0.22 }, { "intensity", 0.55 }, { "followStrength", 0.80 }, { "lowestNote", 23.0 }, { "highestNote", 43.0 }, { "dynamics", 0.35 } });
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
    }
    return juce::var(list);
}

bool PlayerController::applyPreset(te::MidiClip& clip, const juce::String& presetId, juce::String* error)
{
    const auto type = playerType(clip);
    const auto listVar = describePresets(type);
    const auto* arr = listVar.getArray();
    if (arr == nullptr)
        return false;
    for (const auto& entry : *arr) {
        if (getKey(entry, "id").toString() == presetId || getKey(entry, "name").toString() == presetId) {
            auto p = copyObject(getKey(entry, "params"));
            setKey(p, "presetId", presetId);
            setKey(p, "keepSettingsOnStyleChange", true);
            return setParams(clip, p, error, "Apply Session Player Preset");
        }
    }
    if (error != nullptr)
        *error = "Unknown preset '" + presetId + "' for " + type;
    return false;
}

} // namespace kantus
