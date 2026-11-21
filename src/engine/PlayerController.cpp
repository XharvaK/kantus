#include "engine/PlayerController.h"

#include "engine/DrumMap.h"
#include "engine/MarkerController.h"

#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kPlayerNode("PLAYER");
const juce::Identifier kTypeProp("type");
const juce::Identifier kStyleProp("style");
const juce::Identifier kBarsProp("bars");
const juce::Identifier kComplexityProp("complexity");
const juce::Identifier kIntensityProp("intensity");
const juce::Identifier kGhostProp("ghostAmount");
const juce::Identifier kDynamicsProp("dynamics");
const juce::Identifier kFeelProp("feel");
const juce::Identifier kHumanizeProp("humanize");
const juce::Identifier kSwingProp("swing");
const juce::Identifier kSwing16Prop("swingSixteenths");
const juce::Identifier kFillsProp("fills");
const juce::Identifier kFillComplexityProp("fillComplexity");
const juce::Identifier kSeedProp("seed");
const juce::Identifier kHalfTimeProp("halfTime");
const juce::Identifier kDoubleTimeProp("doubleTime");
const juce::Identifier kFillLockProp("fillLock");
const juce::Identifier kSwingLockProp("swingLock");
const juce::Identifier kDrumMapProp("drumMap");
const juce::Identifier kVersionProp("generatorVersion");

constexpr int kGeneratorVersion = 1;

juce::ValueTree findPlayerNode(const te::MidiClip& clip)
{
    return clip.state.getChildWithName(kPlayerNode);
}

int beatsPerBarAt(const te::Edit& edit, double beat)
{
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(
        juce::jmax(0.0, beat)));
    return juce::jmax(1, static_cast<int>(signature.numerator.get()));
}

double beatUnitAt(const te::Edit& edit, double beat)
{
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(
        juce::jmax(0.0, beat)));
    return 4.0 / juce::jmax(1, static_cast<int>(signature.denominator.get()));
}

double clipStartBeat(const te::MidiClip& clip)
{
    return clip.edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

} // namespace

bool PlayerController::isPlayerRegion(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    return node.isValid() && node.getProperty(kTypeProp).toString() == "drummer";
}

juce::String PlayerController::playerType(const te::MidiClip& clip)
{
    const auto node = findPlayerNode(clip);
    return node.isValid() ? node.getProperty(kTypeProp).toString() : juce::String();
}

PlayerController::Settings PlayerController::getSettings(const te::MidiClip& clip)
{
    Settings settings;
    const auto node = findPlayerNode(clip);
    if (!node.isValid())
        return settings;

    settings.request.style = node.getProperty(kStyleProp, "rock").toString();
    settings.bars = juce::jmax(1, static_cast<int>(node.getProperty(kBarsProp, 4)));
    settings.request.bars = settings.bars;
    settings.request.complexity = static_cast<double>(node.getProperty(kComplexityProp, 0.5));
    settings.request.intensity = static_cast<double>(node.getProperty(kIntensityProp, 0.5));
    settings.request.ghostAmount = static_cast<double>(node.getProperty(kGhostProp, 0.3));
    settings.request.dynamics = static_cast<double>(node.getProperty(kDynamicsProp, 0.5));
    settings.request.feel = static_cast<double>(node.getProperty(kFeelProp, 0.0));
    settings.request.humanize = static_cast<double>(node.getProperty(kHumanizeProp, 0.25));
    settings.request.swing = static_cast<double>(node.getProperty(kSwingProp, 0.0));
    settings.request.swingSixteenths = static_cast<bool>(node.getProperty(kSwing16Prop, false));
    settings.request.fills = static_cast<double>(node.getProperty(kFillsProp, 0.0));
    settings.request.fillComplexity = static_cast<double>(node.getProperty(kFillComplexityProp, 0.5));
    settings.request.seed = static_cast<juce::uint32>(static_cast<juce::int64>(
        node.getProperty(kSeedProp, 1)));
    settings.request.halfTime = static_cast<bool>(node.getProperty(kHalfTimeProp, false));
    settings.request.doubleTime = static_cast<bool>(node.getProperty(kDoubleTimeProp, false));
    settings.fillLock = static_cast<bool>(node.getProperty(kFillLockProp, false));
    settings.swingLock = static_cast<bool>(node.getProperty(kSwingLockProp, false));
    settings.name = clip.getName();
    settings.drumMap = node.getProperty(kDrumMapProp, "gm").toString();
    return settings;
}

juce::var PlayerController::settingsToVar(const Settings& settings)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("type", "drummer");
    object->setProperty("style", settings.request.style);
    object->setProperty("bars", settings.bars);
    object->setProperty("complexity", settings.request.complexity);
    object->setProperty("intensity", settings.request.intensity);
    object->setProperty("ghostAmount", settings.request.ghostAmount);
    object->setProperty("dynamics", settings.request.dynamics);
    object->setProperty("feel", settings.request.feel);
    object->setProperty("humanize", settings.request.humanize);
    object->setProperty("swing", settings.request.swing);
    object->setProperty("swingSixteenths", settings.request.swingSixteenths);
    object->setProperty("fills", settings.request.fills);
    object->setProperty("fillComplexity", settings.request.fillComplexity);
    object->setProperty("seed", static_cast<juce::int64>(settings.request.seed));
    object->setProperty("halfTime", settings.request.halfTime);
    object->setProperty("doubleTime", settings.request.doubleTime);
    object->setProperty("fillLock", settings.fillLock);
    object->setProperty("swingLock", settings.swingLock);
    object->setProperty("drumMap", settings.drumMap);
    object->setProperty("generatorVersion", kGeneratorVersion);
    return juce::var(object);
}

PlayerController::Settings PlayerController::settingsFromVar(const juce::var& value)
{
    Settings settings;
    auto* object = value.getDynamicObject();
    if (object == nullptr)
        return settings;

    settings.request.style = object->getProperty("style").toString();
    settings.bars = juce::jmax(1, static_cast<int>(object->getProperty("bars")));
    settings.request.bars = settings.bars;
    settings.request.complexity = static_cast<double>(object->getProperty("complexity"));
    settings.request.intensity = static_cast<double>(object->getProperty("intensity"));
    settings.request.ghostAmount = static_cast<double>(object->getProperty("ghostAmount"));
    settings.request.dynamics = static_cast<double>(object->getProperty("dynamics"));
    settings.request.feel = static_cast<double>(object->getProperty("feel"));
    settings.request.humanize = static_cast<double>(object->getProperty("humanize"));
    settings.request.swing = static_cast<double>(object->getProperty("swing"));
    settings.request.swingSixteenths = static_cast<bool>(object->getProperty("swingSixteenths"));
    settings.request.fills = static_cast<double>(object->getProperty("fills"));
    settings.request.fillComplexity = static_cast<double>(object->getProperty("fillComplexity"));
    settings.request.seed = static_cast<juce::uint32>(static_cast<juce::int64>(
        object->getProperty("seed")));
    settings.request.halfTime = static_cast<bool>(object->getProperty("halfTime"));
    settings.request.doubleTime = static_cast<bool>(object->getProperty("doubleTime"));
    settings.fillLock = static_cast<bool>(object->getProperty("fillLock"));
    settings.swingLock = static_cast<bool>(object->getProperty("swingLock"));
    settings.drumMap = object->getProperty("drumMap").toString();
    return settings;
}

te::MidiClip* PlayerController::insertDrummerRegion(te::AudioTrack& track,
                                                     double startBeat,
                                                     int bars,
                                                     const Settings& settingsIn)
{
    auto& edit = track.edit;
    auto& um = edit.getUndoManager();
    um.beginNewTransaction("Insert Drummer Region");

    Settings settings = settingsIn;
    settings.bars = juce::jmax(1, bars);
    settings.request.bars = settings.bars;
    if (settings.drumMap.isEmpty())
        settings.drumMap = settings.request.style.equalsIgnoreCase("electronic") ? "808" : "avl";
    settings.request.beatsPerBar = beatsPerBarAt(edit, startBeat);
    settings.request.bpm = edit.tempoSequence.getTempoAt(
        te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat))).getBpm();

    const double clampedStart = juce::jmax(0.0, startBeat);
    const double lengthBeats = static_cast<double>(settings.bars)
                               * static_cast<double>(settings.request.beatsPerBar);
    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(clampedStart));
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(clampedStart + lengthBeats));

    auto clip = track.insertMIDIClip(settings.name, te::TimeRange(startTime, endTime), nullptr);
    if (clip == nullptr)
        return nullptr;

    auto node = juce::ValueTree(kPlayerNode);
    node.setProperty(kTypeProp, "drummer", nullptr);
    node.setProperty(kStyleProp, settings.request.style, nullptr);
    node.setProperty(kBarsProp, settings.bars, nullptr);
    node.setProperty(kComplexityProp, settings.request.complexity, nullptr);
    node.setProperty(kIntensityProp, settings.request.intensity, nullptr);
    node.setProperty(kGhostProp, settings.request.ghostAmount, nullptr);
    node.setProperty(kDynamicsProp, settings.request.dynamics, nullptr);
    node.setProperty(kFeelProp, settings.request.feel, nullptr);
    node.setProperty(kHumanizeProp, settings.request.humanize, nullptr);
    node.setProperty(kSwingProp, settings.request.swing, nullptr);
    node.setProperty(kSwing16Prop, settings.request.swingSixteenths, nullptr);
    node.setProperty(kFillsProp, settings.request.fills, nullptr);
    node.setProperty(kFillComplexityProp, settings.request.fillComplexity, nullptr);
    node.setProperty(kSeedProp, static_cast<juce::int64>(settings.request.seed), nullptr);
    node.setProperty(kHalfTimeProp, settings.request.halfTime, nullptr);
    node.setProperty(kDoubleTimeProp, settings.request.doubleTime, nullptr);
    node.setProperty(kFillLockProp, settings.fillLock, nullptr);
    node.setProperty(kSwingLockProp, settings.swingLock, nullptr);
    node.setProperty(kDrumMapProp, settings.drumMap.isNotEmpty() ? settings.drumMap : juce::String("gm"), nullptr);
    node.setProperty(kVersionProp, kGeneratorVersion, nullptr);
    clip->state.appendChild(node, nullptr);

    regenerate(*clip, "Insert Drummer Region", false);
    return clip.get();
}

int PlayerController::insertDrummerRegionsPerMarker(te::Edit& edit,
                                                    te::AudioTrack& track,
                                                    const Settings& settings)
{
    const auto markers = MarkerController::getMarkers(edit);
    if (markers.empty())
        return 0;

    int created = 0;
    for (std::size_t i = 0; i < markers.size(); ++i) {
        const auto& marker = markers[i];
        const double start = marker.startBeat;
        double length = marker.lengthBeats;
        if (length <= 0.0) {
            length = i + 1 < markers.size()
                         ? markers[i + 1].startBeat - marker.startBeat
                         : static_cast<double>(settings.bars) * 4.0;
        }
        const int bars = juce::jmax(1, static_cast<int>(std::round(length / 4.0)));
        auto region = settings;
        region.name = marker.name.isNotEmpty() ? marker.name : "Drummer";
        if (insertDrummerRegion(track, start, bars, region) != nullptr)
            ++created;
    }
    return created;
}

bool PlayerController::regenerate(te::MidiClip& clip, const juce::String& label, bool beginTransaction)
{
    if (!isPlayerRegion(clip))
        return false;

    auto& edit = clip.edit;
    auto& um = edit.getUndoManager();

    if (beginTransaction)
        um.beginNewTransaction(label);

    auto settings = getSettings(clip);
    settings.request.bars = settings.bars;
    const double start = clipStartBeat(clip);
    settings.request.bpm = edit.tempoSequence.getTempoAt(
        te::BeatPosition::fromBeats(start)).getBpm();
    settings.request.beatsPerBar = beatsPerBarAt(edit, start);

    const auto notes = DrummerGenerator::generate(settings.request);
    auto& sequence = clip.getSequence();
    sequence.removeAllNotes(&um);
    sequence.removeAllControllers(&um);

    const auto sourceMap = DrumMap::generalMidi();
    DrumMap targetMap = DrumMap::generalMidi();
    if (settings.drumMap.equalsIgnoreCase("avl"))
        targetMap = DrumMap::avlDrumkits();
    else if (settings.drumMap.equalsIgnoreCase("808"))
        targetMap = DrumMap::tr808();
    else if (settings.drumMap.equalsIgnoreCase("mtpower"))
        targetMap = DrumMap::mtPowerDrumKit();

    for (const auto& note : notes) {
        if (note.articulation == "cc4") {
            sequence.addControllerEvent(
                te::BeatPosition::fromBeats(juce::jmax(0.0, note.startBeats)),
                4,
                juce::jlimit(0, 127, note.velocity),
                &um);
            continue;
        }

        int pitch = note.pitch;
        const auto piece = sourceMap.pieceFor(note.pitch);
        if (piece != DrumPiece::other) {
            if (!targetMap.hasPiece(piece))
                continue;
            pitch = targetMap.noteFor(piece, note.pitch);
        }

        sequence.addNote(pitch,
                         te::BeatPosition::fromBeats(juce::jmax(0.0, note.startBeats)),
                         te::BeatDuration::fromBeats(juce::jmax(0.01, note.lengthBeats)),
                         juce::jlimit(1, 127, note.velocity),
                         0,
                         &um);
    }

    // Keep the region length in step with the bar count.
    const double lengthBeats = static_cast<double>(settings.bars)
                               * static_cast<double>(settings.request.beatsPerBar);
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(start + lengthBeats));
    clip.setEnd(endTime, false);

    return true;
}

bool PlayerController::setParameter(te::MidiClip& clip,
                                    const juce::String& name,
                                    const juce::var& value)
{
    auto node = findPlayerNode(clip);
    if (!node.isValid())
        return false;

    auto& um = clip.edit.getUndoManager();
    um.beginNewTransaction("Adjust Drummer");

    if (name == "style") {
        node.setProperty(kStyleProp, value.toString(), &um);
    } else if (name == "complexity") {
        node.setProperty(kComplexityProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "intensity") {
        node.setProperty(kIntensityProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "ghostAmount") {
        node.setProperty(kGhostProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "dynamics") {
        node.setProperty(kDynamicsProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "feel") {
        node.setProperty(kFeelProp, juce::jlimit(-1.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "humanize") {
        node.setProperty(kHumanizeProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "swing") {
        node.setProperty(kSwingProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "fills") {
        node.setProperty(kFillsProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "fillComplexity") {
        node.setProperty(kFillComplexityProp, juce::jlimit(0.0, 1.0, static_cast<double>(value)), &um);
    } else if (name == "seed") {
        node.setProperty(kSeedProp, static_cast<juce::int64>(value), &um);
    } else if (name == "halfTime") {
        node.setProperty(kHalfTimeProp, static_cast<bool>(value), &um);
    } else if (name == "doubleTime") {
        node.setProperty(kDoubleTimeProp, static_cast<bool>(value), &um);
    } else if (name == "fillLock") {
        node.setProperty(kFillLockProp, static_cast<bool>(value), &um);
    } else if (name == "swingLock") {
        node.setProperty(kSwingLockProp, static_cast<bool>(value), &um);
    } else if (name == "drumMap") {
        node.setProperty(kDrumMapProp, value.toString(), &um);
    } else {
        return false;
    }

    return regenerate(clip, "Adjust Drummer", false);
}

bool PlayerController::convertToMidi(te::MidiClip& clip)
{
    auto node = findPlayerNode(clip);
    if (!node.isValid())
        return false;

    clip.edit.getUndoManager().beginNewTransaction("Convert Drummer to MIDI");
    clip.state.removeChild(node, &clip.edit.getUndoManager());
    return true;
}

juce::var PlayerController::describeCommands()
{
    juce::Array<juce::var> commands;

    auto add = [&commands](const juce::String& id, const juce::String& label,
                           const juce::String& args) {
        auto* object = new juce::DynamicObject();
        object->setProperty("id", id);
        object->setProperty("label", label);
        object->setProperty("arguments", args);
        object->setProperty("safety", "reversible");
        commands.add(juce::var(object));
    };

    add("kantus.player.insertDrummer",
        "Insert a Drummer region at the playhead",
        "style, bars, complexity, intensity, ghostAmount, dynamics, feel, humanize, swing, fills, fillComplexity, seed");
    add("kantus.player.regenerate", "Regenerate with the current settings", "clipId, seed");
    add("kantus.player.setParameter", "Change one Drummer parameter", "clipId, name, value");
    add("kantus.player.convertToMidi", "Remove the PLAYER block and keep the notes", "clipId");
    add("kantus.player.insertPerMarker", "Create one region per arrangement marker", "style, bars");

    return juce::var(commands);
}

juce::var PlayerController::toJson(const te::MidiClip& clip)
{
    auto settings = getSettings(clip);
    auto* object = new juce::DynamicObject();
    object->setProperty("clipId", clip.itemID.toString());
    object->setProperty("name", clip.getName());
    object->setProperty("isPlayer", isPlayerRegion(clip));
    object->setProperty("settings", settingsToVar(settings));
    object->setProperty("noteCount", clip.getSequence().getNumNotes());
    object->setProperty("startBeat", clipStartBeat(clip));
    object->setProperty("lengthBeats", clip.getLengthInBeats().inBeats());
    return juce::var(object);
}

} // namespace kantus
