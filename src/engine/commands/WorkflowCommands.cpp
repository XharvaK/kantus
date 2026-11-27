#include "engine/commands/CommandModules.h"

#include "engine/PatternRegion.h"
#include "engine/ProjectTemplates.h"
#include "engine/TrackStacks.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace {

using namespace commands;

juce::var appliedEntry(const char* op)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    return entry;
}

CommandResult handleProjectNewFromTemplate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto pathText = argValue(args, "path").toString().trim();
    const auto templateId = argValue(args, "template").toString().trim();

    if (pathText.isEmpty() && templateId.isEmpty())
        return badArgsResult("template or path is required", "template");

    const auto projectTemplate = pathText.isNotEmpty()
                                     ? ProjectTemplates::loadFromFolder(juce::File(pathText))
                                     : ProjectTemplates::load(templateId);

    if (! projectTemplate.has_value())
        return rejectedResult("rejected.not_found",
                              pathText.isNotEmpty() ? "No readable template folder at " + pathText
                                                    : "No template with id " + templateId);

    juce::String error;

    if (! ProjectTemplates::applyToEdit(edit, session.getProjectController(),
                                        session.getPluginHostManager(), *projectTemplate, &error))
        return rejectedResult("rejected.template_failed",
                              error.isNotEmpty() ? error : juce::String("The template could not be opened."));

    juce::Array<juce::var> names;

    for (const auto& track : projectTemplate->tracks)
        names.add(track.name);

    auto foundEntry = appliedEntry("kantus.project.newFromTemplate");
    setProp(foundEntry, "id", projectTemplate->id);
    setProp(foundEntry, "trackCount", static_cast<int>(projectTemplate->tracks.size()));

    auto readback = makeObject();
    setProp(readback, "templateId", projectTemplate->id);
    setProp(readback, "name", projectTemplate->name);
    setProp(readback, "bpm", projectTemplate->bpm);
    setProp(readback, "trackCount", static_cast<int>(projectTemplate->tracks.size()));
    setProp(readback, "tracks", juce::var(names));
    setProp(readback, "source", projectTemplate->folder.getFullPathName());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(foundEntry);
    result.readback = readback;
    return result;
}

CommandResult handleProjectSaveAsTemplate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto name = argValue(args, "name").toString().trim();

    if (name.isEmpty())
        return badArgsResult("name is required", "name");

    auto parent = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                      .getChildFile("Kantus")
                      .getChildFile("Templates");

    if (hasArg(args, "path"))
        parent = juce::File(argValue(args, "path").toString().trim());

    juce::String error;

    if (! ProjectTemplates::saveFromEdit(edit, name, parent, &error))
        return rejectedResult("rejected.template_failed",
                              error.isNotEmpty() ? error : juce::String("The template could not be written."));

    const auto folder = parent.getChildFile(name + ".kantustemplate");
    const auto saved = ProjectTemplates::loadFromFolder(folder);

    auto foundEntry = appliedEntry("kantus.project.saveAsTemplate");
    setProp(foundEntry, "path", folder.getFullPathName());

    auto readback = makeObject();
    setProp(readback, "name", name);
    setProp(readback, "templateId", saved.has_value() ? saved->id : ProjectTemplates::slugify(name));
    setProp(readback, "path", folder.getFullPathName());
    setProp(readback, "trackCount", saved.has_value() ? static_cast<int>(saved->tracks.size()) : 0);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(foundEntry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackStackCreate(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    const auto* idArray = argValue(args, "trackIds").getArray();

    if (idArray == nullptr || idArray->isEmpty())
        return badArgsResult("trackIds must hold at least one track id", "trackIds");

    const auto kind = TrackStacks::kindFromString(argValue(args, "kind").toString());

    if (! kind.has_value())
        return badArgsResult("kind must be folder, audioSumming or midiSumming", "kind");

    juce::Array<te::Track*> tracks;

    for (const auto& idVar : *idArray) {
        auto* track = TrackStacks::findAnyTrackById(edit, idVar.toString());

        if (track == nullptr)
            return rejectedResult("rejected.not_found",
                                  "No track with id " + idVar.toString());

        tracks.add(track);
    }

    juce::String error;
    auto* stack = TrackStacks::createStack(edit, tracks, *kind,
                                           argValue(args, "name").toString(), &error);

    if (stack == nullptr)
        return rejectedResult("rejected.stack_create",
                              error.isNotEmpty() ? error : juce::String("The stack could not be created."));

    auto entry = appliedEntry("kantus.track.stack.create");
    setProp(entry, "stackId", stack->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "stackId", stack->itemID.toString());
    setProp(readback, "name", stack->getName());
    setProp(readback, "kind", TrackStacks::kindToString(*kind));
    setProp(readback, "trackCount", tracks.size());
    setProp(readback, "submix", stack->isSubmixFolder());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackStackFlatten(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    const auto stackId = argValue(args, "stackId").toString().trim();
    auto* track = TrackStacks::findAnyTrackById(edit, stackId);
    auto* stack = dynamic_cast<te::FolderTrack*>(track);

    if (stack == nullptr || ! TrackStacks::isStackFolder(stack))
        return rejectedResult("rejected.not_found", "No track stack with id " + stackId);

    const auto kind = TrackStacks::kindOf(stack);
    int released = 0;

    for (auto* child : stack->getAllSubTracks(false))
        if (child != nullptr && ! TrackStacks::isConductorTrack(child))
            ++released;

    const bool conductorRemoved = TrackStacks::findConductor(*stack) != nullptr;

    juce::String error;

    if (! TrackStacks::flattenStack(edit, *stack, &error))
        return rejectedResult("rejected.stack_flatten",
                              error.isNotEmpty() ? error : juce::String("The stack could not be flattened."));

    auto entry = appliedEntry("kantus.track.stack.flatten");
    setProp(entry, "stackId", stackId);

    auto readback = makeObject();
    setProp(readback, "stackId", stackId);
    setProp(readback, "kind", kind.has_value() ? TrackStacks::kindToString(*kind) : juce::String());
    setProp(readback, "releasedTracks", released);
    setProp(readback, "conductorRemoved", conductorRemoved);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePatternCreate(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service, args);
    return rejectedResult("rejected.not_implemented", "Pattern regions are not implemented yet.");
}

CommandResult handlePatternSetStep(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service, args);
    return rejectedResult("rejected.not_implemented", "Pattern regions are not implemented yet.");
}

CommandResult handlePatternSetRow(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service, args);
    return rejectedResult("rejected.not_implemented", "Pattern regions are not implemented yet.");
}

CommandResult handlePatternToMidi(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service, args);
    return rejectedResult("rejected.not_implemented", "Pattern regions are not implemented yet.");
}

} // namespace

// workflow commands such as templates, stacks and Smart Tempo.
void appendWorkflowSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "kantus.project.newFromTemplate", "New Project from Template", "reversible",
                     "document",
                     objectSchema({ { "template", stringSchema() }, { "path", stringSchema() } }),
                     [](CommandService& service, const juce::var& args) {
                         return handleProjectNewFromTemplate(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.project.saveAsTemplate", "Save Project as Template", "reversible",
                     "document",
                     objectSchema({ { "name", stringSchema(1) }, { "path", stringSchema() } },
                                  { "name" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleProjectSaveAsTemplate(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.track.stack.create", "Create Track Stack", "reversible", "document",
                     objectSchema({ { "trackIds", arraySchema(stringSchema(1), 1) },
                                    { "kind", enumSchema("string", { "folder", "audioSumming",
                                                                     "midiSumming" }) },
                                    { "name", stringSchema() } },
                                  { "trackIds", "kind" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleTrackStackCreate(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.track.stack.flatten", "Flatten Track Stack", "reversible",
                     "document",
                     objectSchema({ { "stackId", stringSchema(1) } }, { "stackId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleTrackStackFlatten(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.create", "Create Pattern Region", "reversible",
                     "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "startBeat", numberSchema(0.0) },
                                    { "lengthBeats", numberSchema(0.25) },
                                    { "name", stringSchema() } },
                                  { "trackId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternCreate(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.setStep", "Set Pattern Step", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "row", integerSchema(0, PatternRegion::kRowCount - 1) },
                                    { "step", integerSchema(0, PatternRegion::kStepCount - 1) },
                                    { "enabled", booleanSchema() },
                                    { "velocity", integerSchema(PatternRegion::kMinVelocity,
                                                                PatternRegion::kMaxVelocity) },
                                    { "gate", numberSchema(0.05, 2.0) },
                                    { "probability", integerSchema(0, 100) },
                                    { "ratchet", integerSchema(1, 8) },
                                    { "repeat", integerSchema(0, 8) } },
                                  { "clipId", "row", "step" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternSetStep(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.setRow", "Set Pattern Row", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "row", integerSchema(0, PatternRegion::kRowCount - 1) },
                                    { "length", integerSchema(1, PatternRegion::kStepCount) },
                                    { "rate", enumSchema("string", { "1/4", "1/8", "1/16",
                                                                     "1/32" }) } },
                                  { "clipId", "row" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternSetRow(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.toMidi", "Convert Pattern to MIDI Region", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "name", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternToMidi(service, args);
                     },
                     false, true });
}

} // namespace kantus
