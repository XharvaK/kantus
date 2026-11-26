#include "engine/commands/CommandModules.h"

#include "engine/PatchLibrary.h"
#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

using namespace commands;

/** The content health scan as a read-only result: one row per patch with a content engine. */
CommandResult handleLibraryHealth(CommandService&, const juce::var&)
{
    const auto report = PatchLibrary::scanContentHealth();

    auto rows = makeArray();

    for (const auto& row : report.rows)
    {
        auto entry = makeObject();
        setProp(entry, "patchId", row.patchId);
        setProp(entry, "name", row.patchName);
        setProp(entry, "category", row.category);
        setProp(entry, "engine", row.engine);
        setProp(entry, "status", row.status);
        setProp(entry, "path", row.relativePath);
        setProp(entry, "detail", row.detail);
        addToArray(rows, entry);
    }

    auto readback = makeObject();
    setProp(readback, "contentRoot", PatchLibrary::contentRoot().getFullPathName());
    setProp(readback, "ready", report.readyCount);
    setProp(readback, "fallback", report.fallbackCount);
    setProp(readback, "total", static_cast<int>(report.rows.size()));
    setProp(readback, "rootStamp", report.rootStamp);
    setProp(readback, "generatedAtMs", report.generatedAtMs);
    setProp(readback, "rows", rows);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

} // namespace

// library, content and essentials commands.
void appendLibrarySpecs(std::vector<CommandSpec>& list)
{
    list.push_back({ "library.health", "Library Health", "read", "document", objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLibraryHealth(service, args);
                     } });

    // The agent-facing name from plan 22. Both ids run the same read-only scan.
    list.push_back({ "kantus.library.health", "Library Health (agent name)", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLibraryHealth(service, args);
                     } });
}

} // namespace kantus
