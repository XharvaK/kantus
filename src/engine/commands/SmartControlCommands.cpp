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

    const auto before = SmartControls::readMacro(*track, macro);
    if (before.unused)
        return rejectedResult("rejected.bad_args",
                              "Knob " + juce::String(macro) + " turns nothing on this track. Choose a parameter for it with kantus.smart.map.");

    undo::beginTransaction(edit, "Turn " + (name.isNotEmpty() ? name : before.name));

    if (name.isNotEmpty())
        SmartControls::setMacroName(edit, *track, macro, name, false);

    // Turning a knob whose effect isn't on the track brings the effect, as it does by hand.
    const bool applied = SmartControls::turn(edit, *track, macro, value);
    undo::sealOpenTransaction(edit);

    if (! applied)
        return rejectedResult("rejected.bad_args",
                              "The " + before.name + " knob needs an effect that this track couldn't take.");

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("kantus.smart.set", track->itemID.toString(), macro));
    result.readback = SmartControls::toJson(*track);
    return result;
}

CommandResult handleMidiLearnArm(CommandService& service, const juce::var& args)
{
    auto& learn = MidiLearnController::instance();
    MidiLearnController::install(service.getSession());

    const auto target = argValue(args, "target").toString();
    const auto trackId = argValue(args, "trackId").toString();
    const int macro = hasArg(args, "macro") ? static_cast<int>(argValue(args, "macro")) : 1;
    const int channel = hasArg(args, "channel") ? static_cast<int>(argValue(args, "channel")) : 0;

    juce::String error;
    if (! learn.arm(target, trackId, macro, channel, &error))
        return badArgsResult(error);

    auto readback = makeObject();
    setProp(readback, "armed", true);
    setProp(readback, "target", target);
    setProp(readback, "trackId", trackId);
    setProp(readback, "macro", macro);
    setProp(readback, "channel", channel);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleMidiLearnBind(CommandService& service, const juce::var& args)
{
    auto& learn = MidiLearnController::instance();
    MidiLearnController::install(service.getSession());

    MidiLearnBinding binding;
    binding.target = argValue(args, "target").toString();
    binding.trackId = argValue(args, "trackId").toString();
    binding.macro = hasArg(args, "macro") ? static_cast<int>(argValue(args, "macro")) : 1;
    binding.channel = hasArg(args, "channel") ? static_cast<int>(argValue(args, "channel")) : 0;
    binding.isNote = argValue(args, "kind").toString() == "note";
    binding.number = static_cast<int>(argValue(args, "number"));

    juce::String error;
    if (! learn.bind(binding, &error))
        return badArgsResult(error);

    const auto& stored = learn.getMap().bindings().back();

    auto readback = makeObject();
    setProp(readback, "id", stored.id);
    setProp(readback, "target", stored.target);
    setProp(readback, "trackId", stored.trackId);
    setProp(readback, "macro", stored.macro);
    setProp(readback, "channel", stored.channel);
    setProp(readback, "kind", stored.isNote ? "note" : "cc");
    setProp(readback, "number", stored.number);

    CommandResult result;
    result.status = "applied";
    result.applied.add(appliedEntry("kantus.midiLearn.bind", stored.trackId, stored.macro));
    result.readback = readback;
    return result;
}

CommandResult handleMidiLearnClear(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service);
    auto& learn = MidiLearnController::instance();
    const auto id = argValue(args, "id").toString();
    const auto before = learn.getMap().bindings().size();

    bool removed = false;

    if (id.isEmpty()) {
        learn.getMap().clear();
        removed = true;
    } else {
        removed = learn.getMap().remove(id);
    }

    if (! removed)
        return rejectedResult("rejected.not_found", "No MIDI Learn binding with id " + id);

    learn.save();

    auto readback = makeObject();
    setProp(readback, "removed", id.isEmpty() ? static_cast<int>(before) : 1);
    setProp(readback, "remaining", static_cast<int>(learn.getMap().bindings().size()));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleMidiLearnList(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service, args);
    auto& learn = MidiLearnController::instance();
    const auto mapJson = learn.getMap().toJson();

    auto readback = makeObject();
    setProp(readback, "armed", learn.isArmed());
    setProp(readback, "target", learn.getArmedTarget());
    setProp(readback, "macro", learn.getArmedMacro());

    if (auto* object = mapJson.getDynamicObject())
        setProp(readback, "bindings", object->getProperty("bindings"));
    else
        setProp(readback, "bindings", makeArray());

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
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

    const auto midiTargetSchema = enumSchema("string", { "smart", "fader", "mute", "solo",
                                                          "transport.play", "transport.stop",
                                                          "transport.record" });

    list.push_back({ "kantus.midiLearn.arm", "Arm MIDI Learn", "reversible", "session",
                     objectSchema({ { "target", midiTargetSchema },
                                    { "trackId", stringSchema() },
                                    { "macro", integerSchema(1, SmartControls::kMacroCount) },
                                    { "channel", integerSchema(0, 16) } },
                                  { "target" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiLearnArm(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.midiLearn.bind", "Bind MIDI Learn", "reversible", "session",
                     objectSchema({ { "target", midiTargetSchema },
                                    { "kind", enumSchema("string", { "cc", "note" }) },
                                    { "number", integerSchema(0, 127) },
                                    { "channel", integerSchema(0, 16) },
                                    { "trackId", stringSchema() },
                                    { "macro", integerSchema(1, SmartControls::kMacroCount) } },
                                  { "target", "kind", "number" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiLearnBind(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.midiLearn.clear", "Clear MIDI Learn", "reversible", "session",
                     objectSchema({ { "id", stringSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiLearnClear(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.midiLearn.list", "List MIDI Learn", "read", "session",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiLearnList(service, args);
                     },
                     false, false });
}

} // namespace kantus
