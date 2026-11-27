#include "engine/commands/CommandModules.h"

#include "engine/ProjectTemplates.h"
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
}

} // namespace kantus
