#include "engine/commands/CommandModules.h"

#include "engine/SmartControls.h"
#include "engine/UndoScope.h"
#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

using namespace commands;

te::Track* findTrack(CommandService& service, const juce::var& args, juce::String& trackId)
{
    trackId = argValue(args, "trackId").toString();
    return SmartControls::findTrackById(service.getSession().getEdit(), trackId);
}

juce::var appliedEntry(const char* op, const juce::String& trackId, int macro)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    setProp(entry, "trackId", trackId);
    setProp(entry, "macro", macro);
    return entry;
}

CommandResult handleSmartList(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto trackId = argValue(args, "trackId").toString();
    auto rows = makeArray();
    int count = 0;

    if (trackId.isNotEmpty()) {
        auto* track = SmartControls::findTrackById(edit, trackId);

        if (track == nullptr)
            return rejectedResult("rejected.not_found", "No track with id " + trackId);

        addToArray(rows, SmartControls::toJson(*track));
        count = 1;
    } else {
        for (auto* track : te::getAllTracks(edit))
            if (track != nullptr) {
                addToArray(rows, SmartControls::toJson(*track));
                ++count;
            }
    }

    auto readback = makeObject();
    setProp(readback, "tracks", rows);
    setProp(readback, "count", count);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleSmartMap(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    juce::String trackId;
    auto* track = findTrack(service, args, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    const int macro = static_cast<int>(argValue(args, "macro"));

    SmartControlMapping mapping;
    mapping.parameterId = argValue(args, "parameterId").toString().trim();
    mapping.pluginId = argValue(args, "pluginId").toString().trim();

    if (hasArg(args, "min"))
        mapping.minNormalised = static_cast<float>(static_cast<double>(argValue(args, "min")));

    if (hasArg(args, "max"))
        mapping.maxNormalised = static_cast<float>(static_cast<double>(argValue(args, "max")));

    if (hasArg(args, "curve"))
        mapping.curve = static_cast<float>(static_cast<double>(argValue(args, "curve")));

    if (! hasArg(args, "min"))
        mapping.minNormalised = 0.0f;

    if (! hasArg(args, "max"))
        mapping.maxNormalised = 1.0f;

    if (mapping.parameterId.isEmpty())
        return badArgsResult("The parameterId is required.", "parameterId");

    if (! SmartControls::mapParameter(edit, *track, macro, mapping))
        return rejectedResult("rejected.bad_args",
                              "The parameter '" + mapping.parameterId
                                  + "' could not be mapped to macro " + juce::String(macro)
                                  + ". Check the id and the track.");

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("kantus.smart.map", track->itemID.toString(), macro));
    result.readback = SmartControls::toJson(*track);
    return result;
}

CommandResult handleSmartSet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    juce::String trackId;
    auto* track = findTrack(service, args, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    const int macro = static_cast<int>(argValue(args, "macro"));
    const float value = static_cast<float>(static_cast<double>(argValue(args, "value")));
    const auto name = argValue(args, "name").toString().trim();

    undo::beginTransaction(edit, "Set Smart Control " + juce::String(macro));

    if (name.isNotEmpty())
        SmartControls::setMacroName(edit, *track, macro, name, false);

    const bool applied = SmartControls::setMacroValue(edit, *track, macro, value);
    undo::sealOpenTransaction(edit);

    if (! applied)
        return rejectedResult("rejected.bad_args",
                              "Macro " + juce::String(macro) + " is not one of the eight macros.");

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("kantus.smart.set", track->itemID.toString(), macro));
    result.readback = SmartControls::toJson(*track);
    return result;
}

} // namespace

// Smart Control and key command mappings.
void appendSmartControlSpecs(std::vector<CommandSpec>& list)
{
    list.push_back({ "kantus.smart.list", "List Smart Controls", "read", "document",
                     objectSchema({ { "trackId", stringSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSmartList(service, args);
                     } });

    list.push_back({ "kantus.smart.map", "Map Smart Control", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "macro", integerSchema(1, SmartControls::kMacroCount) },
                                    { "parameterId", stringSchema(1) },
                                    { "pluginId", stringSchema() },
                                    { "min", numberSchema(0.0, 1.0) },
                                    { "max", numberSchema(0.0, 1.0) },
                                    { "curve", numberSchema(0.0, 1.0) } },
                                  { "trackId", "macro", "parameterId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSmartMap(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.smart.set", "Set Smart Control", "reversible", "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "macro", integerSchema(1, SmartControls::kMacroCount) },
                                    { "value", numberSchema(0.0, 1.0) },
                                    { "name", stringSchema() } },
                                  { "trackId", "macro", "value" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSmartSet(service, args);
                     },
                     false, false });
}

} // namespace kantus
