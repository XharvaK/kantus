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

juce::var appliedEntry(const char* op)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    return entry;
}

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

juce::StringArray readTags(const juce::var& args)
{
    juce::StringArray tags;
    const auto value = argValue(args, "tags");

    if (const auto* array = value.getArray())
    {
        for (const auto& item : *array)
        {
            const auto tag = item.toString().trim();

            if (tag.isNotEmpty())
                tags.add(tag);
        }
    }
    else
    {
        tags.addTokens(value.toString(), ",", {});
    }

    tags.trim();
    tags.removeEmptyStrings();
    return tags;
}

/** Saves the track as a user .kpatch under Patches/User. channelStrip leaves the instrument
    out, so the patch carries only the FX chain. */
CommandResult handleLibrarySavePatch(CommandService& service, const juce::var& args,
                                     bool channelStrip)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    SavePatchOptions options;
    options.name = argValue(args, "name").toString().trim();
    options.category = argValue(args, "category").toString().trim();
    options.tags = readTags(args);
    options.includeInstrument = ! channelStrip;

    if (! channelStrip && hasArg(args, "includeInstrument"))
        options.includeInstrument = static_cast<bool>(argValue(args, "includeInstrument"));

    juce::String error;
    PatchLibrary library;
    const auto saved = library.savePatchFromTrack(edit, *track, options, &error);

    if (! saved.file.existsAsFile())
        return rejectedResult("rejected.bad_args",
                              error.isNotEmpty() ? error : juce::String("The patch could not be saved."));

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "patchId", saved.patchId);
    setProp(readback, "name", saved.name);
    setProp(readback, "path", saved.file.getFullPathName());
    setProp(readback, "channelStrip", channelStrip);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry(channelStrip ? "kantus.library.saveChannelStrip"
                                                 : "kantus.library.savePatch"));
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

    list.push_back({ "kantus.library.savePatch", "Save Track as Patch", "reversible", "session",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "name", stringSchema(1) },
                                    { "category", stringSchema() },
                                    { "tags", arraySchema(stringSchema()) },
                                    { "includeInstrument", booleanSchema() } },
                                  { "trackId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLibrarySavePatch(service, args, false);
                     },
                     false, false });

    list.push_back({ "kantus.library.saveChannelStrip", "Save Channel Strip", "reversible",
                     "session",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "name", stringSchema(1) },
                                    { "category", stringSchema() },
                                    { "tags", arraySchema(stringSchema()) } },
                                  { "trackId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLibrarySavePatch(service, args, true);
                     },
                     false, false });
}

} // namespace kantus
