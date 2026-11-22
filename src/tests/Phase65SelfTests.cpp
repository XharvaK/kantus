#include "tests/Phase65SelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PluginHostManager.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <limits>
#include <optional>
#include <set>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

int counter = 0;

juce::String uniqueName(const juce::String& prefix)
{
    return prefix + " " + juce::String(juce::Time::currentTimeMillis() % 100000)
           + juce::String(++counter);
}

juce::String createTrack(CommandService& service, const juce::String& name)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "kind", "audio");
    return property(service.execute("track.create", args).readback, "trackId").toString();
}

juce::String insertBuiltIn(CommandService& service, const juce::String& trackId, const char* xmlTypeName)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "type", "builtin");
    setProp(args, "xmlTypeName", xmlTypeName);
    return property(service.execute("plugin.insert", args).readback, "pluginId").toString();
}

void deleteTrack(CommandService& service, const juce::String& trackId)
{
    if (trackId.isEmpty())
        return;

    auto args = makeObject();
    setProp(args, "trackId", trackId);
    service.execute("track.delete", args, {}, std::nullopt, false, true);
}

// Current value of one parameter as plugin.listParams reports it, or NaN when it is missing.
double parameterValue(CommandService& service, const juce::String& pluginId, const juce::String& paramId)
{
    auto args = makeObject();
    setProp(args, "pluginId", pluginId);
    const auto listing = service.execute("plugin.listParams", args);
    const auto* parameters = property(listing.readback, "parameters").getArray();

    if (parameters != nullptr)
        for (const auto& parameter : *parameters)
            if (property(parameter, "id").toString() == paramId)
                return static_cast<double>(property(parameter, "value"));

    return std::numeric_limits<double>::quiet_NaN();
}

juce::var listPresetsArgs(const juce::String& pluginId, int limit, int offset)
{
    auto args = makeObject();
    setProp(args, "pluginId", pluginId);
    setProp(args, "limit", limit);
    setProp(args, "offset", offset);
    return args;
}

std::set<juce::String> presetIdsOf(const juce::var& readback)
{
    std::set<juce::String> ids;

    if (const auto* presets = property(readback, "presets").getArray())
        for (const auto& preset : *presets)
            ids.insert(property(preset, "presetId").toString());

    return ids;
}

bool makeEmptyFile(const juce::File& file)
{
    return file.create().wasOk();
}

void testListPresetsPaginatesAndFilters(CommandService& service, const CheckFn& check)
{
    const auto trackId = createTrack(service, uniqueName("Phase65 List"));
    const auto pluginId = insertBuiltIn(service, trackId, te::ReverbPlugin::xmlTypeName);

    const auto firstPage = service.execute("plugin.listPresets", listPresetsArgs(pluginId, 2, 0));
    const auto secondPage = service.execute("plugin.listPresets", listPresetsArgs(pluginId, 2, 2));
    const auto* firstArray = property(firstPage.readback, "presets").getArray();
    const auto* secondArray = property(secondPage.readback, "presets").getArray();
    const int firstTotal = static_cast<int>(property(firstPage.readback, "totalCount"));
    const int secondTotal = static_cast<int>(property(secondPage.readback, "totalCount"));

    const auto firstIds = presetIdsOf(firstPage.readback);
    const auto secondIds = presetIdsOf(secondPage.readback);
    std::set<juce::String> overlap;

    for (const auto& id : firstIds)
        if (secondIds.count(id) > 0)
            overlap.insert(id);

    check("Phase65_PluginListPresetsPaginatesAndFilters: limit 2 returns two built-in reverb presets",
          firstPage.status == "applied" && firstArray != nullptr && firstArray->size() == 2);

    check("Phase65_PluginListPresetsPaginatesAndFilters: offset 2 returns two more presets without overlap",
          secondArray != nullptr && secondArray->size() == 2 && overlap.empty());

    check("Phase65_PluginListPresetsPaginatesAndFilters: totalCount is the same on every page and covers four presets",
          firstTotal == secondTotal && firstTotal >= 4);

    const auto queried = service.execute("plugin.listPresets", [&]
    {
        auto args = listPresetsArgs(pluginId, 50, 0);
        setProp(args, "query", "plate");
        return args;
    }());
    const auto* queriedArray = property(queried.readback, "presets").getArray();

    check("Phase65_PluginListPresetsPaginatesAndFilters: query 'plate' narrows the list to the Plate preset",
          queried.status == "applied" && queriedArray != nullptr && queriedArray->size() == 1
              && property((*queriedArray)[0], "name").toString() == "Plate");

    const auto categorised = service.execute("plugin.listPresets", [&]
    {
        auto args = listPresetsArgs(pluginId, 50, 0);
        setProp(args, "category", "hall");
        return args;
    }());
    const auto* categoryArray = property(categorised.readback, "presets").getArray();

    check("Phase65_PluginListPresetsPaginatesAndFilters: category 'hall' matches case-insensitively",
          categorised.status == "applied" && categoryArray != nullptr && categoryArray->size() == 1
              && property((*categoryArray)[0], "name").toString() == "Large Hall");

    const auto badLimit = service.execute("plugin.listPresets", listPresetsArgs(pluginId, 0, 0));

    check("Phase65_PluginListPresetsPaginatesAndFilters: limit 0 is refused as bad_args",
          badLimit.status == "rejected" && badLimit.errorCode == "rejected.bad_args");

    // A folder of three empty .vstpreset files and one text file, with one subfolder.
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("Kantus-Phase65-" + juce::String(juce::Time::currentTimeMillis())
                                        + "-" + juce::String(++counter));
    const auto pads = root.getChildFile("Pads");
    const bool created = pads.createDirectory().wasOk()
                         && makeEmptyFile(root.getChildFile("A.vstpreset"))
                         && makeEmptyFile(pads.getChildFile("B.vstpreset"))
                         && makeEmptyFile(pads.getChildFile("C.vstpreset"))
                         && makeEmptyFile(root.getChildFile("notes.txt"));

    const auto scanned = PluginHostManager::scanVst3PresetFolder(root);
    const bool scanOk = created
                        && scanned.size() == 3
                        && scanned[0].category.isEmpty()
                        && scanned[1].category == "Pads"
                        && scanned[2].category == "Pads"
                        && scanned[0].source == "vst3preset"
                        && scanned[0].presetId == "file:" + root.getChildFile("A.vstpreset").getFullPathName();

    root.deleteRecursively();

    check("Phase65_PluginListPresetsPaginatesAndFilters: scanVst3PresetFolder finds three presets with categories \"\", Pads, Pads",
          scanOk);

    deleteTrack(service, trackId);
}

void testLoadPresetRestoresStateAndUndoes(AudioSession& session, CommandService& service, const CheckFn& check)
{
    auto& edit = session.getEdit();
    const auto trackId = createTrack(service, uniqueName("Phase65 Load"));
    const auto pluginId = insertBuiltIn(service, trackId, te::ReverbPlugin::xmlTypeName);

    const double roomBefore = parameterValue(service, pluginId, "room size");
    const auto depthBefore = edit.getUndoManager().getUndoDescriptions().size();

    auto loadArgs = makeObject();
    setProp(loadArgs, "pluginId", pluginId);
    setProp(loadArgs, "presetId", "builtin:Large Hall");
    const auto loaded = service.execute("plugin.loadPreset", loadArgs);
    const double roomLoaded = parameterValue(service, pluginId, "room size");

    check("Phase65_PluginLoadPresetRestoresStateAndUndoes: loading Large Hall sets room size to 0.9",
          loaded.status == "applied_verified" && std::abs(roomLoaded - 0.9) < 0.001);

    check("Phase65_PluginLoadPresetRestoresStateAndUndoes: the load is one undo step named Load Preset Large Hall",
          edit.getUndoManager().getUndoDescriptions().size() == depthBefore + 1
              && edit.getUndoManager().getUndoDescription() == "Load Preset Large Hall");

    const auto undone = service.execute("history.undo", juce::var());
    const double roomUndone = parameterValue(service, pluginId, "room size");

    check("Phase65_PluginLoadPresetRestoresStateAndUndoes: one undo restores the previous room size",
          undone.status == "applied" && std::abs(roomUndone - roomBefore) < 0.001);

    const auto redone = service.execute("history.redo", juce::var());
    const double roomRedone = parameterValue(service, pluginId, "room size");

    check("Phase65_PluginLoadPresetRestoresStateAndUndoes: redo applies the preset again",
          redone.status == "applied" && std::abs(roomRedone - 0.9) < 0.001);

    const auto depthAfterLoad = edit.getUndoManager().getUndoDescriptions().size();

    auto unknownArgs = makeObject();
    setProp(unknownArgs, "pluginId", pluginId);
    setProp(unknownArgs, "presetId", "builtin:No Such Preset");
    const auto unknown = service.execute("plugin.loadPreset", unknownArgs);
    const double roomAfterUnknown = parameterValue(service, pluginId, "room size");

    check("Phase65_PluginLoadPresetRestoresStateAndUndoes: an unknown presetId is rejected as not_found",
          unknown.status == "rejected" && unknown.errorCode == "rejected.not_found");

    check("Phase65_PluginLoadPresetRestoresStateAndUndoes: an unknown presetId changes nothing",
          std::abs(roomAfterUnknown - 0.9) < 0.001
              && edit.getUndoManager().getUndoDescriptions().size() == depthAfterLoad);

    deleteTrack(service, trackId);
}

} // namespace

void runPhase65SelfTests(AudioSession& session, const CheckFn& check)
{
    CommandService service(session);

    // 36. Phase 6.5A: plugin presets. Discovery pages and filters, VST3 preset folder scanning,
    // and loading a built-in preset as one undoable step.
    testListPresetsPaginatesAndFilters(service, check);
    testLoadPresetRestoresStateAndUndoes(session, service, check);
}

} // namespace kantus::tests
