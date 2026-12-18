#include "engine/commands/CommandModules.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

using namespace commands;

juce::var sectionListReadback(const te::Edit& edit)
{
    auto rows = makeArray();
    const auto sections = ArrangementController::getSections(edit);

    for (const auto& section : sections) {
        auto row = makeObject();
        setProp(row, "markerId", section.markerId);
        setProp(row, "name", section.name);
        setProp(row, "startBeat", section.startBeat);
        setProp(row, "endBeat", section.endBeat);
        addToArray(rows, row);
    }

    auto readback = makeObject();
    setProp(readback, "sections", rows);
    setProp(readback, "count", static_cast<int>(sections.size()));
    return readback;
}

CommandResult mutationResult(const te::Edit& edit, const ArrangementController::Result& result)
{
    if (! result.ok) {
        const auto code = result.errorCode == "noSuchSection"
                              ? juce::String("rejected.not_found")
                              : juce::String("rejected.bad_args");
        return rejectedResult(code, result.message);
    }

    auto readback = sectionListReadback(edit);
    setProp(readback, "markerId", result.markerId);
    setProp(readback, "cleared", result.cleared);
    setProp(readback, "removed", result.removed);

    CommandResult out;
    out.status = "applied_verified";
    out.readback = readback;
    return out;
}

int intArg(const juce::var& args, const char* name, int defaultValue = 0)
{
    return hasArg(args, name) ? static_cast<int>(argValue(args, name)) : defaultValue;
}

double numberArg(const juce::var& args, const char* name, double defaultValue = 0.0)
{
    return hasArg(args, name) ? static_cast<double>(argValue(args, name)) : defaultValue;
}

CommandResult handleSectionList(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(args);
    const auto& edit = service.getSession().getEdit();

    CommandResult result;
    result.status = "applied";
    result.readback = sectionListReadback(edit);
    return result;
}

CommandResult handleSectionMove(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::moveSection(edit,
                                                           session.getProjectController(),
                                                           intArg(args, "markerId"),
                                                           intArg(args, "beforeMarkerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionCopy(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::copySection(edit,
                                                           session.getProjectController(),
                                                           intArg(args, "markerId"),
                                                           intArg(args, "beforeMarkerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionDelete(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::deleteSection(edit,
                                                             session.getProjectController(),
                                                             intArg(args, "markerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionInsert(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::insertSection(edit,
                                                             session.getProjectController(),
                                                             intArg(args, "beforeMarkerId"),
                                                             numberArg(args, "lengthBeats"));
    return mutationResult(edit, result);
}

CommandResult handleSectionDouble(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::doubleSection(edit,
                                                             session.getProjectController(),
                                                             intArg(args, "markerId"));
    return mutationResult(edit, result);
}

CommandResult handleSectionSplit(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = ArrangementController::splitSection(edit,
                                                            session.getProjectController(),
                                                            intArg(args, "markerId"),
                                                            numberArg(args, "atBeat"));
    return mutationResult(edit, result);
}

} // namespace

// Arrangement section commands.
void appendArrangementSpecs(std::vector<CommandSpec>& list)
{
    list.push_back({ "section.list", "List Sections", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionList(service, args);
                     } });

    list.push_back({ "section.move", "Move Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "beforeMarkerId", integerSchema(0) } },
                                  { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionMove(service, args);
                     } });

    list.push_back({ "section.copy", "Copy Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "beforeMarkerId", integerSchema(0) } },
                                  { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionCopy(service, args);
                     } });

    list.push_back({ "section.delete", "Delete Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) } }, { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionDelete(service, args);
                     } });

    list.push_back({ "section.insert", "Insert Section", "reversible", "document",
                     objectSchema({ { "beforeMarkerId", integerSchema(0) },
                                    { "lengthBeats", numberSchema(0.0) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionInsert(service, args);
                     } });

    list.push_back({ "section.double", "Double Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) } }, { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionDouble(service, args);
                     } });

    list.push_back({ "section.split", "Split Section", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) },
                                    { "atBeat", numberSchema(0.0) } },
                                  { "markerId", "atBeat" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSectionSplit(service, args);
                     } });
}

} // namespace kantus
