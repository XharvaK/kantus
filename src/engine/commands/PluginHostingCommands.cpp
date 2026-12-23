#include "engine/commands/CommandModules.h"

#include "engine/BuiltInEffects.h"
#include "engine/KomitesPlugins.h"
#include "engine/MultiOutRouting.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus {

namespace {

using namespace commands;

juce::var appliedEntry(const char* op)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    return entry;
}

CommandResult appliedResult(const char* op, const juce::var& readback)
{
    CommandResult result;
    result.status = "applied";
    result.applied.add(appliedEntry(op));
    result.readback = readback;
    return result;
}

CommandResult handlePluginManagerList(CommandService& service, const juce::var& args)
{
    auto& host = service.getSession().getPluginHostManager();
    const bool includeHidden = hasArg(args, "includeHidden")
                               && static_cast<bool>(argValue(args, "includeHidden"));

    const auto managed = host.getManagedPlugins(includeHidden);
    auto plugins = makeArray();
    int disabledCount = 0;
    int hiddenCount = 0;

    for (const auto& plugin : managed) {
        if (! plugin.enabled)
            ++disabledCount;
        if (plugin.hidden)
            ++hiddenCount;

        auto entry = makeObject();
        setProp(entry, "id", plugin.id);
        setProp(entry, "name", plugin.name);
        setProp(entry, "vendor", plugin.vendor);
        setProp(entry, "category", plugin.category);
        setProp(entry, "file", plugin.fileOrIdentifier);
        setProp(entry, "format", plugin.format);
        setProp(entry, "kind", plugin.isInstrument ? "instrument" : "effect");
        setProp(entry, "enabled", plugin.enabled);
        setProp(entry, "hidden", plugin.hidden);
        setProp(entry, "disabledReason", plugin.disabledReason);
        setProp(entry, "latencySamples", plugin.latencySamples);
        setProp(entry, "latencyMeasured", plugin.latencySamples >= 0);
        addToArray(plugins, entry);
    }

    auto readback = makeObject();
    setProp(readback, "plugins", plugins);
    setProp(readback, "count", static_cast<int>(managed.size()));
    setProp(readback, "disabledCount", disabledCount);
    setProp(readback, "hiddenCount", hiddenCount);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handlePluginManagerEnable(CommandService& service, const juce::var& args)
{
    auto& host = service.getSession().getPluginHostManager();
    const auto id = argValue(args, "id").toString();

    if (id.isEmpty())
        return badArgsResult("id is required", "id");

    const auto file = host.resolveManagedPluginFile(id);

    if (! file.exists())
        return rejectedResult("rejected.not_found", "No plugin file matches that id.");

    juce::String error;

    if (! host.setManagedPluginEnabled(file.getFullPathName(), &error))
        return rejectedResult("rejected.plugin_enable",
                              error.isNotEmpty() ? error : juce::String("The plugin could not be re-enabled."));

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "enabled", true);
    return appliedResult("plugin.enable", readback);
}

CommandResult handlePluginManagerRescan(CommandService& service, const juce::var& args)
{
    auto& host = service.getSession().getPluginHostManager();
    const auto id = argValue(args, "id").toString();

    if (id.isEmpty()) {
        if (host.isScanning()) {
            auto readback = makeObject();
            setProp(readback, "started", false);
            setProp(readback, "alreadyRunning", true);
            return appliedResult("plugin.rescan", readback);
        }

        host.startAsyncScan();
        auto readback = makeObject();
        setProp(readback, "started", host.isScanning());
        setProp(readback, "alreadyRunning", false);
        return appliedResult("plugin.rescan", readback);
    }

    const auto file = host.resolveManagedPluginFile(id);

    if (! file.exists())
        return rejectedResult("rejected.not_found", "No plugin file matches that id.");

    if (! host.startAsyncManagedPluginRescan(file))
        return rejectedResult("rejected.plugin_rescan", "A plugin rescan is already running.");

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "async", true);
    setProp(readback, "started", true);
    return appliedResult("plugin.rescan", readback);
}

CommandResult handlePluginManagerHide(CommandService& service, const juce::var& args)
{
    auto& host = service.getSession().getPluginHostManager();
    const auto id = argValue(args, "id").toString();

    if (id.isEmpty())
        return badArgsResult("id is required", "id");

    if (! hasArg(args, "hidden"))
        return badArgsResult("hidden is required", "hidden");

    const bool hidden = static_cast<bool>(argValue(args, "hidden"));
    const auto file = host.resolveManagedPluginFile(id);

    if (! file.exists())
        return rejectedResult("rejected.not_found", "No plugin file matches that id.");

    if (! host.setManagedPluginHidden(file.getFullPathName(), hidden))
        return rejectedResult("rejected.plugin_hide", "The plugin could not be hidden.");

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "hidden", hidden);
    return appliedResult("plugin.hide", readback);
}

te::Plugin* findHostedPluginById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* plugin : edit.getPluginCache().getPlugins())
        if (plugin != nullptr && plugin->itemID == wanted && ! komites::isListenerPlugin(plugin))
            return plugin;

    return nullptr;
}

te::Plugin* findPluginIncludingRacks(te::Edit& edit, const juce::String& id)
{
    if (auto* plugin = findHostedPluginById(edit, id))
        return plugin;

    return MultiOutRouting::findPlugin(edit, id);
}

juce::var multiOutReadback(te::Edit& edit, const te::Plugin& plugin)
{
    auto readback = makeObject();
    setProp(readback, "pluginId", plugin.itemID.toString());

    const auto buses = MultiOutRouting::outputBuses(plugin);
    setProp(readback, "busCount", static_cast<int>(buses.size()));

    auto outputs = makeArray();

    for (const auto& bus : buses) {
        auto entry = makeObject();
        setProp(entry, "bus", bus.index + 1);
        setProp(entry, "channels", bus.numChannels);
        addToArray(outputs, entry);
    }

    setProp(readback, "outputs", outputs);

    auto returns = makeArray();

    for (auto* track : MultiOutRouting::findReturnTracks(edit, plugin.itemID.toString())) {
        auto entry = makeObject();
        setProp(entry, "trackId", track->itemID.toString());
        setProp(entry, "bus", static_cast<int>(track->state.getProperty(MultiOutRouting::busProperty())));
        addToArray(returns, entry);
    }

    setProp(readback, "returnTracks", returns);
    return readback;
}

CommandResult handlePluginOutputsAdd(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findPluginIncludingRacks(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    juce::String error;

    if (! MultiOutRouting::addInstrumentOutputs(edit, *plugin, &error))
        return rejectedResult("rejected.plugin_outputs",
                              error.isNotEmpty() ? error
                                                 : juce::String("The instrument outputs could not be added."));

    auto result = appliedResult("plugin.outputs.add", multiOutReadback(edit, *plugin));
    result.status = "applied_verified";
    return result;
}

CommandResult handlePluginOutputsRemove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findPluginIncludingRacks(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    const auto pluginId = plugin->itemID.toString();
    juce::String error;

    if (! MultiOutRouting::removeInstrumentOutputs(edit, *plugin, &error))
        return rejectedResult("rejected.plugin_outputs",
                              error.isNotEmpty() ? error
                                                 : juce::String("The instrument outputs could not be removed."));

    auto readback = makeObject();
    setProp(readback, "pluginId", pluginId);

    if (auto* restored = findPluginIncludingRacks(edit, pluginId))
        setProp(readback, "outputs", static_cast<int>(MultiOutRouting::outputBuses(*restored).size()));

    setProp(readback, "returnTracks", makeArray());

    auto result = appliedResult("plugin.outputs.remove", readback);
    result.status = "applied_verified";
    return result;
}

CommandResult handlePluginIrLoad(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findHostedPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    const auto pathText = argValue(args, "filePath").toString().trim();

    if (pathText.isEmpty())
        return badArgsResult("filePath is required", "filePath");

    if (! hasAudioFileExtension(pathText))
        return badArgsResult("filePath must be an audio file (.wav, .aif, .aiff, .flac, .mp3, .ogg, .m4a).", "filePath");

    juce::File file(pathText);

    if (! juce::File::isAbsolutePath(pathText))
        file = PatchLibrary::contentRoot().getChildFile(pathText);

    juce::String error;

    if (! loadImpulseResponseFile(*plugin, file, &error))
        return rejectedResult("rejected.plugin_ir",
                              error.isNotEmpty()
                                  ? error
                                  : juce::String("The impulse response could not be loaded."));

    auto readback = makeObject();
    setProp(readback, "pluginId", plugin->itemID.toString());
    setProp(readback, "filePath", file.getFullPathName());
    setProp(readback, "name", plugin->state.getProperty(te::IDs::name).toString());

    auto result = appliedResult("plugin.ir.load", readback);
    result.status = "applied_verified";
    return result;
}

juce::var sidechainReadback(const te::Plugin& plugin)
{
    auto readback = makeObject();
    setProp(readback, "pluginId", plugin.itemID.toString());
    setProp(readback, "sourceTrackId", PluginHostManager::getPluginSidechainSourceId(plugin));
    setProp(readback, "source", PluginHostManager::getPluginSidechainSourceName(plugin));
    setProp(readback, "fader", PluginHostManager::isPluginSidechainPreFader(plugin) ? "pre" : "post");
    return readback;
}

CommandResult handlePluginSidechainSet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findHostedPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    const auto source = argValue(args, "source").toString();

    if (source.isEmpty())
        return badArgsResult("source is required", "source");

    if (source.equalsIgnoreCase("none"))
        return badArgsResult("use plugin.sidechain.clear to remove the key", "source");

    bool preFader = false;

    if (hasArg(args, "fader")) {
        const auto fader = argValue(args, "fader").toString();

        if (fader.equalsIgnoreCase("pre"))
            preFader = true;
        else if (! fader.equalsIgnoreCase("post"))
            return badArgsResult("fader must be pre or post", "fader");
    }

    juce::String error;

    if (! PluginHostManager::setPluginSidechainSource(edit, *plugin, source, preFader, &error))
        return rejectedResult("rejected.sidechain", error);

    auto result = appliedResult("plugin.sidechain.set", sidechainReadback(*plugin));
    result.status = "applied_verified";
    return result;
}

CommandResult handlePluginSidechainClear(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findHostedPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");
    if (PluginHostManager::getPluginSidechainSourceId(*plugin).isEmpty())
        return rejectedResult("rejected.no_op", "It listens to no other track.");

    PluginHostManager::clearPluginSidechainSource(edit, *plugin);

    auto result = appliedResult("plugin.sidechain.clear", sidechainReadback(*plugin));
    result.status = "applied_verified";
    return result;
}

} // namespace

// plugin hosting and plugin manager commands.
void appendPluginHostingSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "plugin.list", "List Scanned Plugins", "read", "session",
                     objectSchema({ { "includeHidden", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginManagerList(service, args);
                     } });

    list.push_back({ "plugin.enable", "Re-enable a Plugin", "reversible", "session",
                     objectSchema({ { "id", stringSchema(1) } }, { "id" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginManagerEnable(service, args);
                     },
                     false, false });

    list.push_back({ "plugin.rescan", "Rescan a Plugin", "expensive", "session",
                     objectSchema({ { "id", stringSchema() } }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginManagerRescan(service, args);
                     },
                     false, false });

    list.push_back({ "plugin.hide", "Hide or Show a Plugin", "reversible", "session",
                     objectSchema({ { "id", stringSchema(1) }, { "hidden", booleanSchema() } },
                                  { "id", "hidden" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginManagerHide(service, args);
                     },
                     false, false });

    list.push_back({ "plugin.outputs.add", "Add Instrument Outputs", "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginOutputsAdd(service, args);
                     } });

    list.push_back({ "kantus.plugin.outputs.add", "Add Instrument Outputs (agent name)",
                     "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginOutputsAdd(service, args);
                     } });

    list.push_back({ "plugin.outputs.remove", "Remove Instrument Outputs", "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginOutputsRemove(service, args);
                     } });

    list.push_back({ "kantus.plugin.outputs.remove", "Remove Instrument Outputs (agent name)",
                     "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginOutputsRemove(service, args);
                     } });

    list.push_back({ "plugin.ir.load", "Load Impulse Response", "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) }, { "filePath", stringSchema(1) } },
                                  { "pluginId", "filePath" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginIrLoad(service, args);
                     } });

    list.push_back({ "kantus.plugin.ir.load", "Load Impulse Response (agent name)",
                     "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) }, { "filePath", stringSchema(1) } },
                                  { "pluginId", "filePath" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginIrLoad(service, args);
                     } });

    list.push_back({ "plugin.sidechain.set", "Set Sidechain Source", "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) },
                                    { "source", stringSchema(1) },
                                    { "fader", enumSchema("string", { "pre", "post" }) } },
                                  { "pluginId", "source" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginSidechainSet(service, args);
                     } });

    list.push_back({ "plugin.sidechain.clear", "Clear Sidechain Source", "reversible", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePluginSidechainClear(service, args);
                     } });
}

} // namespace kantus
