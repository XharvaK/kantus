#include "engine/commands/CommandModules.h"

#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace kantus {

namespace {

namespace te = tracktion;

te::MidiClip* findPlayerClip(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (clip->itemID == wanted)
                return dynamic_cast<te::MidiClip*>(clip);

    return nullptr;
}

te::AudioTrack* findAudioTrack(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    for (auto* track : te::getAudioTracks(edit))
        if (track->itemID == wanted)
            return track;

    return nullptr;
}

double clipStartBeatOf(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

/** U-01: any write handler prefixes its undo label when the caller is Auris. */
bool isAurisCall(const juce::var& args)
{
    return commands::argValue(args, "actor").toString() == "auris";
}

juce::String labelFor(const juce::var& args, const juce::String& base)
{
    return isAurisCall(args) ? "Auris: " + base : base;
}

juce::var receiptFor(te::MidiClip& clip)
{
    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip.itemID.toString());
    commands::setProp(readback, "noteCount", clip.getSequence().getNumNotes());
    commands::setProp(readback, "recipe", PlayerController::getRecipe(clip));
    commands::setProp(readback, "digest", PlayerController::inspect(clip));
    return readback;
}

CommandResult readResult(juce::var readback)
{
    CommandResult result;
    result.status = "applied";
    result.readback = std::move(readback);
    return result;
}

CommandResult writeResult(const char* op, juce::var readback)
{
    auto entry = commands::makeObject();
    commands::setProp(entry, "op", op);
    if (auto* object = readback.getDynamicObject())
        if (object->hasProperty("clipId"))
            commands::setProp(entry, "clipId", object->getProperty("clipId"));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = std::move(readback);
    return result;
}

CommandResult handlePlayerUpgradeAll(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const bool dryRun = service.isDryRunCall();

    juce::StringArray upgradedIds;
    const int count = PlayerController::upgradeAll(edit, dryRun, &upgradedIds);

    auto readback = commands::makeObject();
    commands::setProp(readback, "count", count);
    commands::setProp(readback, "dryRun", dryRun);

    auto regions = commands::makeArray();
    for (const auto& id : upgradedIds)
        commands::addToArray(regions, id);
    commands::setProp(readback, "regions", regions);
    commands::setProp(readback, "summary",
                      dryRun ? juce::String("The upgrade would run; nothing was written.")
                             : juce::String("Session Players updated (") + juce::String(count) + " regions)");

    auto entry = commands::makeObject();
    commands::setProp(entry, "op", "player.upgradeAll");
    commands::setProp(entry, "count", count);

    CommandResult result;
    result.status = dryRun ? "applied" : "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePlayerSetParams(CommandService& service, const juce::var& args)
{    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    const auto params = commands::argValue(args, "params");
    const bool dryRun = service.isDryRunCall() || static_cast<bool>(commands::argValue(args, "dryRun"));

    if (dryRun) {
        juce::String error;
        const auto preview = PlayerController::previewParams(*clip, params, &error);

        if (preview.isVoid())
            return commands::badArgsResult(error, "params");

        auto readback = commands::makeObject();
        commands::setProp(readback, "clipId", clip->itemID.toString());
        commands::setProp(readback, "dryRun", true);
        commands::setProp(readback, "preview", preview);
        return readResult(readback);
    }

    juce::String error;
    if (! PlayerController::setParams(*clip, params, &error,
                                     labelFor(args, "Adjust Session Player")))
        return commands::badArgsResult(error, "params");

    return writeResult("player.setParams", receiptFor(*clip));
}

CommandResult handlePlayerNewTake(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    juce::String error;
    if (! PlayerController::newTake(*clip, &error, labelFor(args, "New Take")))
        return commands::badArgsResult(error, "clipId");

    auto readback = receiptFor(*clip);
    const auto takeList = PlayerController::listTakes(*clip);
    for (const auto* key : { "active", "activeIndex", "takeCount", "maxTakes", "takes" })
        commands::setProp(readback, key, commands::argValue(takeList, key));
    return writeResult("player.newTake", readback);
}

CommandResult handlePlayerTakesList(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());

    auto takes = PlayerController::listTakes(*clip);
    for (const auto* key : { "active", "activeIndex", "takeCount", "maxTakes", "takes" })
        commands::setProp(readback, key, commands::argValue(takes, key));

    return readResult(readback);
}

CommandResult handlePlayerTakesPin(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    std::optional<bool> pinned;
    if (commands::hasArg(args, "pinned"))
        pinned = static_cast<bool>(commands::argValue(args, "pinned"));

    juce::String error;
    if (! PlayerController::pinTake(*clip, static_cast<int>(commands::argValue(args, "seed")), &error, pinned,
                                    labelFor(args, "Pin Take")))
        return commands::badArgsResult(error, "seed");

    auto readback = receiptFor(*clip);
    const auto takeList = PlayerController::listTakes(*clip);
    for (const auto* key : { "active", "activeIndex", "takeCount", "maxTakes", "takes" })
        commands::setProp(readback, key, commands::argValue(takeList, key));
    return writeResult("player.takes.pin", readback);
}

CommandResult handlePlayerSetPattern(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    juce::String error;
    if (! PlayerController::setPattern(*clip, commands::argValue(args, "patterns"), &error,
                                       labelFor(args, "Set Drummer Pattern")))
        return commands::badArgsResult(error, "patterns");

    return writeResult("player.setPattern", receiptFor(*clip));
}

CommandResult handlePlayerPresetSave(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    juce::String error;
    if (! PlayerController::saveUserPreset(*clip, commands::argValue(args, "name").toString(),
                                           commands::argValue(args, "note").toString(), &error))
        return commands::badArgsResult(error, "name");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());
    commands::setProp(readback, "name", commands::argValue(args, "name").toString().trim());
    commands::setProp(readback, "type", PlayerController::playerType(*clip));
    commands::setProp(readback, "presets", PlayerController::describeUserPresets(PlayerController::playerType(*clip)));
    return writeResult("player.preset.save", readback);
}

CommandResult handlePlayerPresetList(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service);
    const auto type = commands::argValue(args, "type").toString();
    auto readback = commands::makeObject();
    commands::setProp(readback, "type", type);
    commands::setProp(readback, "presets", PlayerController::describePresets(type));
    return readResult(readback);
}

CommandResult handlePlayerPresetApply(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    juce::String error;
    if (! PlayerController::applyPreset(*clip, commands::argValue(args, "name").toString(), &error,
                                        labelFor(args, "Apply Session Player Preset")))
        return commands::badArgsResult(error, "name");

    return writeResult("player.preset.apply", receiptFor(*clip));
}

CommandResult handlePlayerConvertToMidi(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    const bool confirmed = service.wasConfirmedCall()
                           || static_cast<bool>(commands::argValue(args, "confirm"));

    if (! confirmed) {
        auto readback = commands::makeObject();
        commands::setProp(readback, "clipId", clip->itemID.toString());
        commands::setProp(readback, "requiresConfirmation", true);

        CommandResult result;
        result.status = "needs_confirmation";
        result.errorCode = "needs_confirmation";
        result.errorMessage = "Confirmation required: converting removes regeneration";
        result.readback = readback;
        return result;
    }

    const auto undoLabel = labelFor(args, "Convert "
                                        + SessionPlayerPatch::displayName(PlayerController::playerType(*clip))
                                        + " to MIDI");
    if (! PlayerController::convertToMidi(*clip, undoLabel))
        return commands::badArgsResult("the region is not a Session Player region", "clipId");

    auto readback = commands::makeObject();
    commands::setProp(readback, "clipId", clip->itemID.toString());
    commands::setProp(readback, "isPlayerRegion", PlayerController::isPlayerRegion(*clip));
    commands::setProp(readback, "noteCount", clip->getSequence().getNumNotes());
    return writeResult("player.convertToMidi", readback);
}

// W0-3: copies the region's baked notes and controllers to a plain MIDI clip on a new track directly
// below the region's track. The new track keeps the instrument and effects of the source. The region
// stays live. One undo step.
CommandResult handlePlayerCopyToNewMidiTrack(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    auto* sourceTrack = dynamic_cast<te::AudioTrack*>(clip->getTrack());

    if (sourceTrack == nullptr)
        return commands::rejectedResult("rejected.no_op", "The region is not on a track that can take a copy.");

    const auto label = labelFor(args, "Copy "
                                      + SessionPlayerPatch::displayName(PlayerController::playerType(*clip))
                                      + " to New MIDI Track");
    auto* copyTrack = session.getProjectController().duplicateTrack(*sourceTrack, false, label);

    if (copyTrack == nullptr)
        return commands::rejectedResult("rejected.no_op", "Could not create the new MIDI track.");

    // Same undo step as the track: the clip is written inside the transaction duplicateTrack opened.
    auto created = copyTrack->insertMIDIClip(clip->getName(), clip->getPosition().time, nullptr);
    auto* copyClip = created.get();

    if (copyClip == nullptr)
        return commands::rejectedResult("rejected.no_op", "Could not create the MIDI clip.");

    copyClip->getSequence().copyFrom(clip->getSequence(), &edit.getUndoManager());
    session.notifySessionMutated();

    auto readback = commands::makeObject();
    commands::setProp(readback, "trackId", copyTrack->itemID.toString());
    commands::setProp(readback, "clipId", copyClip->itemID.toString());
    commands::setProp(readback, "sourceClipId", clip->itemID.toString());
    commands::setProp(readback, "noteCount", copyClip->getSequence().getNumNotes());
    return writeResult("player.copyToNewMidiTrack", readback);
}

CommandResult handlePlayerExplain(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findPlayerClip(edit, commands::argValue(args, "clipId").toString());

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return commands::rejectedResult("rejected.not_found", "No Session Player region with that id.");

    return readResult(PlayerController::explain(*clip));
}

CommandResult handleBandInspect(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const bool ranged = commands::hasArg(args, "startBeat") || commands::hasArg(args, "bars");

    double startBeat = 0.0;
    int bars = 4;

    if (! ranged && commands::hasArg(args, "trackId")) {
        auto* track = findAudioTrack(edit, commands::argValue(args, "trackId").toString());
        te::MidiClip* region = nullptr;

        if (track != nullptr)
            for (auto* clip : track->getClips())
                if (auto* midi = dynamic_cast<te::MidiClip*>(clip); midi != nullptr
                    && PlayerController::isPlayerRegion(*midi)) {
                    region = midi;
                    break;
                }

        if (region == nullptr)
            return commands::rejectedResult("rejected.not_found",
                                            "No Session Player region on that track.");

        startBeat = clipStartBeatOf(edit, *region);
        const auto recipe = PlayerController::getRecipe(*region);
        bars = static_cast<int>(std::lround(static_cast<double>(commands::argValue(recipe, "bars"))));
    } else {
        startBeat = static_cast<double>(commands::argValue(args, "startBeat"));
        if (commands::hasArg(args, "bars"))
            bars = static_cast<int>(commands::argValue(args, "bars"));
    }

    if (bars < 1 || bars > kMaxPlayerBars)
        return commands::badArgsResult("bars must be between 1 and " + juce::String(kMaxPlayerBars), "bars");

    return readResult(PlayerController::inspectBand(edit, startBeat, bars));
}

void replaceSpec(std::vector<CommandSpec>& list, CommandSpec spec)
{
    for (auto& existing : list)
        if (existing.id == spec.id) {
            existing = std::move(spec);
            return;
        }

    list.push_back(std::move(spec));
}

} // namespace

// Player commands beyond the core insert/regenerate set: upgrades, inspection and
// the player-owned extras added by the Session Player streams.
void appendPlayerExtraSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "player.upgradeAll", "Upgrade Session Player Regions", "reversible", "document",
                     objectSchema({ { "dryRun", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerUpgradeAll(service, args);
                     },
                     true });

    // U-01 (R20 12.1): player.setParams gains an in memory preview, an args dryRun and an
    // actor label. It stays one spec with the core id.
    replaceSpec(list, { "player.setParams", "Set Session Player Parameters", "reversible", "document",
                        objectSchema({ { "clipId", stringSchema(1) },
                                       { "params", typeSchema("object") },
                                       { "dryRun", booleanSchema() },
                                       { "actor", stringSchema() } },
                                     { "clipId", "params" }),
                        [](CommandService& service, const juce::var& args)
                        {
                            return handlePlayerSetParams(service, args);
                        },
                        true });

    replaceSpec(list, { "player.convertToMidi", "Convert Session Player to MIDI", "reversible", "document",
                        objectSchema({ { "clipId", stringSchema(1) },
                                       { "confirm", booleanSchema() },
                                       { "actor", stringSchema() } },
                                     { "clipId" }),
                        [](CommandService& service, const juce::var& args)
                        {
                            return handlePlayerConvertToMidi(service, args);
                        } });

    list.push_back({ "player.copyToNewMidiTrack", "Copy Session Player to New MIDI Track", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) }, { "actor", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerCopyToNewMidiTrack(service, args);
                     } });

    list.push_back({ "player.newTake", "New Session Player Take", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) }, { "actor", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerNewTake(service, args);
                     } });

    list.push_back({ "player.takes.list", "List Session Player Takes", "read", "document",
                     objectSchema({ { "clipId", stringSchema(1) } }, { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerTakesList(service, args);
                     } });

    list.push_back({ "player.takes.pin", "Pin Session Player Take", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "seed", integerSchema(0) },
                                    { "pinned", booleanSchema() },
                                    { "actor", stringSchema() } },
                                  { "clipId", "seed" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerTakesPin(service, args);
                     } });

    list.push_back({ "player.setPattern", "Set Drummer Pattern", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "patterns", objectSchema({ { "kickSnare", stringSchema() },
                                                                 { "hats", stringSchema() },
                                                                 { "cymbals", stringSchema() },
                                                                 { "toms", stringSchema() },
                                                                 { "percussion", stringSchema() } }) },
                                    { "actor", stringSchema() } },
                                  { "clipId", "patterns" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerSetPattern(service, args);
                     } });

    list.push_back({ "player.preset.save", "Save Session Player Preset", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "name", stringSchema(1) },
                                    { "note", stringSchema() } },
                                  { "clipId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerPresetSave(service, args);
                     } });

    list.push_back({ "player.preset.list", "List Session Player Presets", "read", "document",
                     objectSchema({ { "type", enumSchema("string", { "drummer", "bass", "keys", "synth" }) } },
                                  { "type" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerPresetList(service, args);
                     } });

    list.push_back({ "player.preset.apply", "Apply Session Player Preset", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "name", stringSchema(1) },
                                    { "actor", stringSchema() } },
                                  { "clipId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerPresetApply(service, args);
                     } });

    list.push_back({ "band.inspect", "Inspect Band Context", "read", "document",
                     objectSchema({ { "startBeat", numberSchema(0.0) },
                                    { "bars", integerSchema(1, kMaxPlayerBars) },
                                    { "trackId", stringSchema(1) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleBandInspect(service, args);
                     } });

    list.push_back({ "player.explain", "Explain Session Player", "read", "document",
                     objectSchema({ { "clipId", stringSchema(1) } }, { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerExplain(service, args);
                     } });
}

} // namespace kantus
