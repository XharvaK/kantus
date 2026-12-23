#include "engine/commands/CommandModules.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/SongKey.h"
#include "engine/UndoScope.h"
#include "engine/VolumeShape.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"

#include <algorithm>
#include <array>
#include <optional>

/** How a track sounds and how loud it is, in the words people use: louder in the chorus, fading out,
    warmer, less reverb, making room for the kick. Each sets ordinary faders, curves and effects. */
namespace kantus {

namespace {

using namespace commands;
using Eq = ChannelEqPlugin;

te::AudioTrack* trackOf(CommandService& service, const juce::var& args, const char* name = "trackId")
{
    return te::findAudioTrackForID(service.getSession().getEdit(), te::EditItemID::fromString(argValue(args, name).toString()));
}

CommandResult noTrack() { return rejectedResult("rejected.not_found", "No track with that id."); }

CommandResult done(const juce::var& readback)
{
    CommandResult result;
    result.status = "applied_verified";
    result.readback = readback;
    return result;
}

double numberArg(const juce::var& args, const char* name, double otherwise)
{
    return hasArg(args, name) ? static_cast<double>(argValue(args, name)) : otherwise;
}

//==============================================================================
struct Stretch {
    double startBeat = 0.0;
    double endBeat = 0.0;
};

/** A section by its markerId, or two beats. */
std::optional<Stretch> stretchOf(const te::Edit& edit, const juce::var& args)
{
    if (! hasArg(args, "markerId"))
        return Stretch { numberArg(args, "startBeat", 0.0), numberArg(args, "endBeat", 0.0) };
    for (const auto& section : ArrangementController::getSections(edit))
        if (section.markerId == static_cast<int>(argValue(args, "markerId")))
            return Stretch { section.startBeat, section.endBeat };
    return {};
}

template <typename Change>
CommandResult shapeVolume(CommandService& service, const juce::var& args, Change&& change)
{
    auto& edit = service.getSession().getEdit();
    auto* track = trackOf(service, args);
    if (track == nullptr && hasArg(args, "trackId"))
        return noTrack();
    const auto where = stretchOf(edit, args);
    if (! where.has_value())
        return rejectedResult("rejected.not_found", "No section with that markerId.");
    const auto result = change(edit, track, where->startBeat, where->endBeat);
    if (! result.ok)
        return rejectedResult("rejected.no_op", result.message);

    auto readback = makeObject();
    setProp(readback, "trackId", track != nullptr ? track->itemID.toString() : juce::String());
    setProp(readback, "startBeat", where->startBeat);
    setProp(readback, "endBeat", where->endBeat);
    return done(readback);
}

CommandResult handleLevelChange(CommandService& service, const juce::var& args)
{
    const double by = numberArg(args, "byDb", 0.0);
    return shapeVolume(service, args, [by](te::Edit& edit, te::AudioTrack* track, double from, double to) {
        return VolumeShape::change(edit, track, from, to, by);
    });
}

CommandResult handleLevelFade(CommandService& service, const juce::var& args)
{
    const bool in = argValue(args, "direction").toString() == "in";
    return shapeVolume(service, args, [in](te::Edit& edit, te::AudioTrack* track, double from, double to) {
        return VolumeShape::fade(edit, track, from, to, in);
    });
}

CommandResult handleLevelFlat(CommandService& service, const juce::var& args)
{
    auto* track = trackOf(service, args);
    if (track == nullptr && hasArg(args, "trackId"))
        return noTrack();
    const auto result = VolumeShape::flatten(service.getSession().getEdit(), track);
    if (! result.ok)
        return rejectedResult("rejected.no_op", result.message);
    auto readback = makeObject();
    setProp(readback, "trackId", track != nullptr ? track->itemID.toString() : juce::String());
    return done(readback);
}

//==============================================================================
template <typename PluginType>
PluginType* lastOn(te::AudioTrack& track)
{
    PluginType* found = nullptr;
    for (auto* plugin : track.pluginList)
        if (auto* one = dynamic_cast<PluginType*>(plugin))
            found = one;
    return found;
}

struct BandChange {
    int band;
    float perDb; ///< of the amount asked for
};

/** Which bands of the channel EQ a word means: 1 is the low shelf at 100 Hz, then 250, 600, 1500 and
    3500 Hz, and 6 the high shelf at 8 kHz. */
struct ToneWord {
    const char* word;
    std::array<BandChange, 2> changes;
};

constexpr ToneWord kToneWords[] {
    { "brighter", { BandChange { 6, 1.0f }, BandChange { -1, 0.0f } } },
    { "darker", { BandChange { 6, -1.0f }, BandChange { -1, 0.0f } } },
    { "warmer", { BandChange { 2, 0.6f }, BandChange { 6, -0.5f } } },
    { "fuller", { BandChange { 1, 1.0f }, BandChange { -1, 0.0f } } },
    { "thinner", { BandChange { 1, -1.0f }, BandChange { 2, -0.5f } } },
    { "clearer", { BandChange { 5, 0.7f }, BandChange { 2, -0.5f } } },
    { "less_muddy", { BandChange { 2, -1.0f }, BandChange { -1, 0.0f } } },
    { "less_boomy", { BandChange { 1, -1.0f }, BandChange { -1, 0.0f } } },
    { "less_boxy", { BandChange { 3, -1.0f }, BandChange { -1, 0.0f } } },
    { "less_harsh", { BandChange { 5, -1.0f }, BandChange { -1, 0.0f } } },
};

constexpr float kMostGainDb = 12.0f;

CommandResult handleToneChange(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* track = trackOf(service, args);
    if (track == nullptr)
        return noTrack();

    const auto word = argValue(args, "to").toString();
    const auto amount = static_cast<float>(numberArg(args, "amountDb", 3.0));
    undo::beginTransaction(edit, "Change Tone");
    undo::BatchScope batch;

    auto* eq = lastOn<Eq>(*track);
    const bool added = eq == nullptr;
    if (added)
        eq = dynamic_cast<Eq*>(session.getPluginHostManager().insertBuiltInOnTrack(*track, Eq::xmlTypeName).get());
    if (eq == nullptr)
        return rejectedResult("rejected.no_op", "This track can't have an EQ.");
    const bool wasOff = ! eq->isEnabled();
    if (wasOff)
        eq->setEnabled(true);

    auto bands = makeArray();
    const auto tell = [&bands](const Eq::Band& band) {
        auto one = makeObject();
        setProp(one, "freqHz", band.freqHz);
        setProp(one, "gainDb", band.gainDb);
        addToArray(bands, one);
    };
    bool changed = wasOff;

    if (word == "cut_lows") {
        // What a drum kit or a bass is made of stays; for everything else it is only rumble.
        const bool low = SongKey::hasNoKey(*track) || track->getName().containsIgnoreCase("bass");
        auto band = eq->getBand(0);
        const float usual = low ? 35.0f : 100.0f, highest = low ? 80.0f : 300.0f;
        const bool cutting = band.enabled && band.type == Eq::LowCut;
        const float now = band.freqHz;
        // A cut that someone set higher by hand stays where it is.
        band = { true, Eq::LowCut, cutting ? std::max(now, std::min(now * 1.3f, highest)) : usual, 0.0f, 0.7071f };
        changed = changed || ! cutting || std::abs(band.freqHz - now) > 0.5f;
        eq->setBand(0, band);
        tell(band);
    }

    for (const auto& tone : kToneWords) {
        if (word != tone.word)
            continue;
        for (const auto& [index, perDb] : tone.changes) {
            if (index < 0)
                continue;
            auto band = eq->getBand(index);
            // A band that does nothing yet starts from where it usually is.
            if (! band.enabled || std::abs(band.gainDb) < 0.01f)
                band = Eq::makeDefaultBand(index);
            const float gain = juce::jlimit(-kMostGainDb, kMostGainDb, band.gainDb + amount * perDb);
            changed = changed || std::abs(gain - band.gainDb) > 0.01f;
            band.gainDb = gain;
            band.enabled = true;
            eq->setBand(index, band);
            tell(band);
        }
    }

    if (! changed)
        return rejectedResult("rejected.no_op", "The EQ is as far as it goes already.");

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "pluginId", eq->itemID.toString());
    setProp(readback, "addedEq", added);
    setProp(readback, "bands", bands);
    return done(readback);
}

//==============================================================================
/** The knob that says how much of an effect there is. */
struct EffectWord {
    const char* word;
    const char* type;
    const char* parameter;
};

const EffectWord kEffectWords[] {
    { "reverb", StudioReverbPlugin::xmlTypeName, "wetPct" },
    { "echo", TapeDelayPlugin::xmlTypeName, "mix" },
    { "chorus", StudioModulationPlugin::xmlTypeName, "mix" },
    { "drive", StudioDrivePlugin::xmlTypeName, "drive" },
    { "compression", ChannelDynamicsPlugin::xmlTypeName, "thresholdDb" },
};

CommandResult handleEffectAmount(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* track = trackOf(service, args);
    if (track == nullptr)
        return noTrack();

    const auto word = argValue(args, "effect").toString(), amount = argValue(args, "amount").toString();
    const auto* effect = std::find_if(std::begin(kEffectWords), std::end(kEffectWords), [&word](const EffectWord& one) { return word == one.word; });
    if (effect == std::end(kEffectWords))
        return badArgsResult("unknown effect", "effect");

    std::vector<te::Plugin::Ptr> there;
    for (auto* plugin : track->pluginList)
        if (plugin != nullptr && plugin->getPluginType() == effect->type)
            there.push_back(plugin);

    undo::beginTransaction(edit, "Change Effect");
    undo::BatchScope batch;
    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());

    if (amount == "none") {
        for (const auto& plugin : there) {
            PluginHostManager::cleanupSidechainForDeletedPlugin(edit, *plugin);
            plugin->deleteFromParent();
        }
        if (there.empty())
            return rejectedResult("rejected.no_op", "This track has no " + word + ".");
        setProp(readback, "removed", static_cast<int>(there.size()));
        return done(readback);
    }

    if (there.empty()) {
        if (amount == "less")
            return rejectedResult("rejected.no_op", "This track has no " + word + ".");
        const auto added = session.getPluginHostManager().insertBuiltInOnTrack(*track, effect->type);
        if (added == nullptr)
            return rejectedResult("rejected.no_op", "This track can't have an effect.");
        setProp(readback, "pluginId", added->itemID.toString());
        setProp(readback, "added", true);
        return done(readback);
    }

    auto& plugin = *there.back();
    const auto parameter = plugin.getAutomatableParameterByID(effect->parameter);
    if (parameter == nullptr)
        return rejectedResult("rejected.no_op", "This effect has no such knob.");
    const bool more = amount == "more";
    const float now = parameter->getCurrentValue();
    // A compressor works harder with a lower threshold; the others have more of it further up.
    const float wanted = word == "compression" ? now + (more ? -6.0f : 6.0f)
                         : more                ? now + std::max(6.0f, now * 0.4f)
                                               : (now < 4.0f ? 0.0f : now * 0.6f);
    const float value = juce::jlimit(parameter->valueRange.start, parameter->valueRange.end, wanted);
    if (std::abs(value - now) < 0.01f && plugin.isEnabled())
        return rejectedResult("rejected.no_op", more ? "There can't be more of it." : "There can't be less of it.");
    if (! plugin.isEnabled())
        plugin.setEnabled(true);

    auto change = makeObject();
    setProp(change, "id", parameter->paramID);
    setProp(change, "value", value);
    auto changes = makeArray();
    addToArray(changes, change);
    auto set = makeObject();
    setProp(set, "pluginId", plugin.itemID.toString());
    setProp(set, "params", changes);
    if (const auto result = service.execute("plugin.setParams", set); result.status == "rejected")
        return result;

    setProp(readback, "pluginId", plugin.itemID.toString());
    setProp(readback, "value", value);
    return done(readback);
}

//==============================================================================
/** A compressor that listens to another track: the bass makes room for the kick. */
CommandResult handleDuck(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* track = trackOf(service, args);
    auto* by = trackOf(service, args, "byTrackId");
    if (track == nullptr || by == nullptr)
        return noTrack();
    if (track == by)
        return badArgsResult("a track can't make room for itself", "byTrackId");

    for (auto* plugin : track->pluginList)
        if (plugin != nullptr && PluginHostManager::getPluginSidechainSourceId(*plugin) == by->itemID.toString())
            return rejectedResult("rejected.no_op", track->getName() + " makes room for " + by->getName() + " already.");
    if (! PluginHostManager::canListenTo(edit, *track, *by))
        return rejectedResult("rejected.sidechain", by->getName() + " makes room for " + track->getName() + " already, and it can't go both ways.");

    undo::beginTransaction(edit, "Make Room");
    undo::BatchScope batch;
    auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(
        session.getPluginHostManager().insertBuiltInOnTrack(*track, ChannelDynamicsPlugin::xmlTypeName).get());
    if (dynamics == nullptr)
        return rejectedResult("rejected.no_op", "This track can't have an effect.");

    // Quick to duck and quick to come back, so it breathes with the beat.
    dynamics->setThresholdDb(-30.0f);
    dynamics->setRatio(4.0f);
    dynamics->setAttackMs(3.0f);
    dynamics->setReleaseMs(140.0f);

    juce::String error;
    if (! PluginHostManager::setPluginSidechainSource(edit, *dynamics, by->itemID.toString(), false, &error))
        return rejectedResult("rejected.sidechain", error);

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "pluginId", dynamics->itemID.toString());
    setProp(readback, "sourceTrackId", by->itemID.toString());
    return done(readback);
}

//==============================================================================
CommandResult handleSongTranspose(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto* only = trackOf(service, args);
    if (only == nullptr && hasArg(args, "trackId"))
        return noTrack();

    const auto moved = SongKey::transpose(session.getEdit(), session.getProjectController(), only, static_cast<int>(argValue(args, "semitones")));
    if (! moved.ok)
        return rejectedResult("rejected.no_op", moved.message);

    auto stays = makeArray();
    for (const auto& name : moved.stays)
        addToArray(stays, name);
    auto readback = makeObject();
    setProp(readback, "regions", moved.regions);
    setProp(readback, "chords", moved.chords);
    setProp(readback, "tracksWithTakesThatStay", stays);
    if (const auto key = SongKey::heardIn(session.getEdit()); key.has_value() && only == nullptr)
        setProp(readback, "key", key->getName());
    return done(readback);
}

CommandResult handleTrackDuplicate(CommandService& service, const juce::var& args)
{
    auto* track = trackOf(service, args);
    if (track == nullptr)
        return noTrack();
    const bool music = ! hasArg(args, "withMusic") || static_cast<bool>(argValue(args, "withMusic"));
    auto* copy = service.getSession().getProjectController().duplicateTrack(*track, music);
    if (copy == nullptr)
        return rejectedResult("rejected.no_op", "This track can't be copied.");

    auto readback = makeObject();
    setProp(readback, "trackId", copy->itemID.toString());
    setProp(readback, "name", copy->getName());
    return done(readback);
}

CommandResult handleTrackQuantize(CommandService& service, const juce::var& args)
{
    auto* track = trackOf(service, args);
    if (track == nullptr)
        return noTrack();

    std::vector<te::Clip*> regions;
    for (auto* clip : track->getClips())
        if (dynamic_cast<te::MidiClip*>(clip) != nullptr && ! ProjectController::isTakeCompClip(*clip))
            regions.push_back(clip);
    if (regions.empty())
        return rejectedResult("rejected.no_op", "There are no notes on " + track->getName() + " that could move to the grid.");

    const auto result = RegionController::setMidiParams(regions, argValue(args, "grid").toString(), std::nullopt, std::nullopt, std::nullopt);
    if (! result.ok)
        return badArgsResult(result.message, "grid");
    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "regions", static_cast<int>(regions.size()));
    return done(readback);
}

juce::var whereSchema(std::initializer_list<std::pair<const char*, juce::var>> more, const char* needed)
{
    auto schema = objectSchema(more, { needed });
    auto properties = argValue(schema, "properties");
    setProp(properties, "trackId", stringSchema(1));
    setProp(properties, "markerId", integerSchema(1));
    setProp(properties, "startBeat", numberSchema(0.0));
    setProp(properties, "endBeat", numberSchema(0.0));
    return withAnyOf(schema, { requiredBranch({ "markerId" }), requiredBranch({ "startBeat", "endBeat" }) });
}

} // namespace

void appendSoundSpecs(std::vector<CommandSpec>& list)
{
    list.push_back({ "level.change", "Change Volume in a Section", "reversible", "document",
                     whereSchema({ { "byDb", numberSchema(-40.0, 24.0) } }, "byDb"), handleLevelChange });
    list.push_back({ "level.fade", "Fade In or Out", "reversible", "document",
                     whereSchema({ { "direction", enumSchema("string", { "in", "out" }) } }, "direction"), handleLevelFade });
    list.push_back({ "level.flat", "Remove Volume Curve", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) } }, {}), handleLevelFlat });
    list.push_back({ "tone.change", "Change Tone", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "to", enumSchema("string", { "brighter", "darker", "warmer", "fuller", "thinner", "clearer", "less_muddy",
                                                                   "less_boomy", "less_boxy", "less_harsh", "cut_lows" }) },
                                    { "amountDb", numberSchema(0.5, 12.0) } },
                                  { "trackId", "to" }),
                     handleToneChange });
    list.push_back({ "effect.amount", "More or Less of an Effect", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "effect", enumSchema("string", { "reverb", "echo", "chorus", "drive", "compression" }) },
                                    { "amount", enumSchema("string", { "more", "less", "none" }) } },
                                  { "trackId", "effect", "amount" }),
                     handleEffectAmount });
    list.push_back({ "mix.duck", "Make Room for Another Track", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) }, { "byTrackId", stringSchema(1) } }, { "trackId", "byTrackId" }), handleDuck });
    list.push_back({ "song.transpose", "Transpose", "reversible", "document",
                     objectSchema({ { "semitones", integerSchema(-24, 24) }, { "trackId", stringSchema(1) } }, { "semitones" }), handleSongTranspose });
    list.push_back({ "track.duplicate", "Duplicate Track", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) }, { "withMusic", booleanSchema() } }, { "trackId" }), handleTrackDuplicate });
    list.push_back({ "track.quantize", "Quantize Track", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "grid", enumSchema("string", { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }) } },
                                  { "trackId", "grid" }),
                     handleTrackQuantize });
}

} // namespace kantus
