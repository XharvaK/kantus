#include "tests/Phase65SelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/CapabilityExporter.h"
#include "engine/CommandService.h"
#include "engine/LoopbackServer.h"
#include "engine/PluginHostManager.h"
#include "engine/PluginScanWorker.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <limits>
#include <optional>
#include <set>
#include <utility>
#include <vector>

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

//==============================================================================
// Audit 32 card 6.2: compressor ratios are 1/R and every EQ preset sets all four band gains.

void testAudit32BuiltInPresetValues(CommandService& service, const CheckFn& check)
{
    const auto loadPreset = [&service](const juce::String& pluginId, const juce::String& name)
    {
        auto args = makeObject();
        setProp(args, "pluginId", pluginId);
        setProp(args, "presetId", "builtin:" + name);
        return service.execute("plugin.loadPreset", args);
    };

    const auto trackId = createTrack(service, uniqueName("Audit32 Presets"));
    const auto compressorId = insertBuiltIn(service, trackId, te::CompressorPlugin::xmlTypeName);
    const auto eqId = insertBuiltIn(service, trackId, te::EqualiserPlugin::xmlTypeName);

    const auto drumPunch = loadPreset(compressorId, "Drum Punch");
    const double drumRatio = parameterValue(service, compressorId, "ratio");
    const auto vocalLevel = loadPreset(compressorId, "Vocal Level");
    const double vocalRatio = parameterValue(service, compressorId, "ratio");
    const auto glue = loadPreset(compressorId, "Glue");
    const double glueRatio = parameterValue(service, compressorId, "ratio");

    // Tracktion stores the ratio as 1/R, so 0.25 is 4:1 and 0.333 is 3:1.
    check("Audit32 6.2 Drum Punch is 4:1 (ratio 0.25) and Vocal Level is 3:1 (ratio 0.333)",
          drumPunch.status == "applied_verified" && vocalLevel.status == "applied_verified"
              && std::abs(drumRatio - 0.25) < 0.001
              && std::abs(vocalRatio - 0.333) < 0.001);

    check("Audit32 6.2 Glue stays at 2:1 (ratio 0.5) and both punchier presets sit below it",
          glue.status == "applied_verified" && std::abs(glueRatio - 0.5) < 0.001
              && drumRatio < glueRatio && vocalRatio < glueRatio);

    const auto airLift = loadPreset(eqId, "Air Lift");
    const double airHighGain = parameterValue(service, eqId, "High-pass gain");
    const double airLowGain = parameterValue(service, eqId, "Low-pass gain");

    const auto warmLow = loadPreset(eqId, "Warm Low");
    const double warmHighGain = parameterValue(service, eqId, "High-pass gain");
    const double warmLowGain = parameterValue(service, eqId, "Low-pass gain");
    const double warmMidGain1 = parameterValue(service, eqId, "Mid gain 1");
    const double warmMidGain2 = parameterValue(service, eqId, "Mid gain 2");

    check("Audit32 6.2 Air Lift raises the high band to 3 dB and leaves the other bands flat",
          airLift.status == "applied_verified" && std::abs(airHighGain - 3.0) < 0.01
              && std::abs(airLowGain) < 0.01);

    check("Audit32 6.2 Warm Low after Air Lift clears the high band back to 0 dB",
          warmLow.status == "applied_verified" && std::abs(warmHighGain) < 0.01);

    check("Audit32 6.2 Warm Low keeps its own low band at 3 dB and the mids at 0 dB",
          std::abs(warmLowGain - 3.0) < 0.01
              && std::abs(warmMidGain1) < 0.01
              && std::abs(warmMidGain2) < 0.01);

    // The table itself: no EQ preset may leave a band unset, or switching presets keeps the old gain.
    const auto& eqPresets = BuiltInPluginPresets::getPresets(te::EqualiserPlugin::xmlTypeName);
    bool everyEqPresetSetsFourGains = ! eqPresets.empty();

    for (const auto& preset : eqPresets)
    {
        std::set<juce::String> ids;
        for (const auto& value : preset.values)
            ids.insert(value.paramID);

        everyEqPresetSetsFourGains = everyEqPresetSetsFourGains
                                     && ids.count("Low-pass gain") == 1
                                     && ids.count("Mid gain 1") == 1
                                     && ids.count("Mid gain 2") == 1
                                     && ids.count("High-pass gain") == 1;
    }

    check("Audit32 6.2 every EQ preset sets all four band gains", everyEqPresetSetsFourGains);

    deleteTrack(service, trackId);
}

//==============================================================================
// 6.5A-3: stage 2 harvest, fingerprints, capability export and the capabilities.updated event.

/** A processor with a float, a choice and a bool. Used only by the harvest test. */
class HarvestTestProcessor final : public juce::AudioProcessor {
public:
    HarvestTestProcessor()
    {
        addParameter(gain = new juce::AudioParameterFloat(juce::ParameterID { "gain", 1 }, "Gain",
                                                          juce::NormalisableRange<float>(-24.0f, 24.0f), 6.0f,
                                                          juce::AudioParameterFloatAttributes().withLabel("dB")));
        addParameter(mode = new juce::AudioParameterChoice(juce::ParameterID { "mode", 1 }, "Mode",
                                                           juce::StringArray { "Clean", "Warm", "Hot", "Wide" }, 2));
        addParameter(bypass = new juce::AudioParameterBool(juce::ParameterID { "bypass", 1 }, "Bypass", false));
    }

    const juce::String getName() const override { return "Phase65 Harvest Test"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    juce::AudioParameterFloat* gain = nullptr;
    juce::AudioParameterChoice* mode = nullptr;
    juce::AudioParameterBool* bypass = nullptr;
};

juce::File phase65TempFolder(const juce::String& label)
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("Kantus-Phase65-" + label + "-" + juce::String(juce::Time::currentTimeMillis())
                      + "-" + juce::String(++counter));
}

PluginCapability makeExportCapability(const juce::String& vendor,
                                      const juce::String& name,
                                      int parameterCount,
                                      const juce::StringArray& programs)
{
    PluginCapability capability;
    capability.vendor = vendor;
    capability.name = name;
    capability.category = "Fx";
    capability.version = "1.0";
    capability.numInputBuses = 1;
    capability.numOutputBuses = 1;
    capability.numInputChannels = 2;
    capability.numOutputChannels = 2;
    capability.latencySamples = 64;
    capability.programCount = programs.size();
    capability.programNames = programs;

    for (int i = 0; i < parameterCount; ++i) {
        ParameterCapability parameter;
        parameter.paramId = juce::String(i);
        parameter.index = i;
        parameter.name = "Param " + juce::String(i);
        parameter.label = "dB";
        parameter.defaultValue = 0.5f;
        parameter.defaultText = "0 dB";
        parameter.anchors = juce::StringArray { "-inf", "-12", "0", "6", "12" };
        capability.parameters.push_back(parameter);
    }

    return capability;
}

juce::String emDashText()
{
    return juce::String::fromUTF8("\xe2\x80\x94");
}

juce::String unicodeArrowText()
{
    return juce::String::fromUTF8("\xe2\x86\x92");
}

// True when text holds an em or en dash, a unicode arrow, or one of the ASCII arrow tokens.
bool hasForbiddenMarkdownText(const juce::String& text)
{
    if (text.contains(emDashText()) || text.contains(unicodeArrowText()))
        return true;

    if (text.contains(juce::String("\x2d>")) || text.contains(juce::String("\x3c-"))
        || text.contains(juce::String("=\x3e")))
        return true;

    auto pointer = text.getCharPointer();
    for (auto c = pointer.getAndAdvance(); c != 0; c = pointer.getAndAdvance()) {
        if (c == 0x2013 || c == 0x2014 || (c >= 0x2190 && c <= 0x21FF) || (c >= 0x27F0 && c <= 0x27FF)
            || (c >= 0x2900 && c <= 0x297F))
            return true;
    }

    return false;
}

void testHarvestAnchorsAndFingerprints(const CheckFn& check)
{
    HarvestTestProcessor processor;

    // Read through the base class, where getValue() is public.
    const auto valuesOf = [](const juce::AudioProcessor& target) {
        std::vector<float> values;
        for (const auto* parameter : target.getParameters())
            values.push_back(parameter->getValue());
        return values;
    };

    const auto valuesBefore = valuesOf(processor);
    const auto harvested = CapabilityExporter::harvestParameters(processor);
    const auto valuesAfter = valuesOf(processor);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: harvestParameters returns three automatable parameters",
          harvested.size() == 3);

    bool anchorsOk = harvested.size() == 3;
    for (const auto& parameter : harvested)
        anchorsOk = anchorsOk && parameter.anchors.size() == 5;

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: each parameter reports five anchors",
          anchorsOk);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: paramIds are gain, mode and bypass",
          harvested.size() == 3 && harvested[0].paramId == "gain" && harvested[1].paramId == "mode"
              && harvested[2].paramId == "bypass");

    const bool defaultsOk = harvested.size() == 3
                            && std::abs(harvested[0].defaultValue - 0.625f) < 0.001f
                            && std::abs(harvested[1].defaultValue - (2.0f / 3.0f)) < 0.001f
                            && std::abs(harvested[2].defaultValue) < 0.001f;

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: normalised defaults are 0.625, 2/3 and 0",
          defaultsOk);

    const bool shapeOk = harvested.size() == 3
                         && ! harvested[0].isDiscrete
                         && harvested[1].isDiscrete && harvested[1].numSteps == 4
                         && harvested[2].isDiscrete && harvested[2].numSteps == 2;

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: the float is continuous, the choice has 4 steps, the bool 2",
          shapeOk);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: labels are dB for the gain and empty for the others",
          harvested.size() == 3 && harvested[0].label == "dB" && harvested[1].label.isEmpty()
              && harvested[2].label.isEmpty());

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: choice anchors come from getText (Clean to Wide)",
          harvested.size() == 3 && harvested[1].anchors[0] == "Clean" && harvested[1].anchors[4] == "Wide");

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: the harvest leaves every parameter value unchanged",
          valuesBefore == valuesAfter);

    const auto root = phase65TempFolder("Harvest");
    const auto bundle = root.getChildFile("Fake.vst3");
    const bool wrote = root.createDirectory().wasOk() && bundle.replaceWithText("version one");

    const auto first = PluginScanWorker::fingerprintFor(bundle);
    const auto again = PluginScanWorker::fingerprintFor(bundle);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: fingerprintFor is stable for an unchanged file",
          wrote && first == again);

    bundle.setLastModificationTime(juce::Time(first.mtimeMs + 5000));
    const auto moved = PluginScanWorker::fingerprintFor(bundle);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: a new modification time changes the fingerprint",
          ! (moved == first));

    bundle.replaceWithText("version one, now larger");
    const auto resized = PluginScanWorker::fingerprintFor(bundle);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: a size change changes the fingerprint",
          resized.byteSize != moved.byteSize && ! (resized == moved));

    auto makeCapability = [](const char* name, const char* fingerprint) {
        PluginCapability capability;
        capability.name = name;
        capability.vendor = "Acme";
        capability.fingerprint = fingerprint;
        return capability;
    };

    const std::map<juce::String, PluginCapability> before {
        { "Acme/Alpha", makeCapability("Alpha", "1:1") },
        { "Acme/Beta", makeCapability("Beta", "1:1") },
        { "Acme/Delta", makeCapability("Delta", "1:1") }
    };
    const std::map<juce::String, PluginCapability> after {
        { "Acme/Beta", makeCapability("Beta", "2:1") },
        { "Acme/Delta", makeCapability("Delta", "1:1") },
        { "Acme/Gamma", makeCapability("Gamma", "1:1") }
    };

    const auto diff = CapabilityExporter::computeCapabilityDiff(before, after);

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: computeCapabilityDiff reports Gamma added",
          diff.added.size() == 1 && diff.added[0] == "Acme/Gamma");

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: computeCapabilityDiff reports Beta updated",
          diff.updated.size() == 1 && diff.updated[0] == "Acme/Beta");

    check("Phase65_ScanWorkerHarvestsAnchorsAndSkipsUnchangedMtime: computeCapabilityDiff reports Alpha removed and Delta in neither list",
          diff.removed.size() == 1 && diff.removed[0] == "Acme/Alpha");

    root.deleteRecursively();
}

void testCapabilityExporterWritesCompactVsSplitAndPreservesOverview(const CheckFn& check)
{
    const auto root = phase65TempFolder("Export");
    // Three parameters, so it takes the compact layout. Its names carry the characters that must not reach Markdown.
    const auto compactName = emDashText() + " Compact " + unicodeArrowText() + " Plug \x2d> Test";
    auto awkward = makeExportCapability("Acme", compactName, 3, {});
    awkward.parameters[0].name = "Level " + emDashText() + " out " + unicodeArrowText() + " main \x2d> gain";

    auto split = makeExportCapability("Acme", "Forty Params", 40, { "Init", "Lead" });
    const auto compactKey = CapabilityExporter::keyFor(awkward);
    const auto splitKey = CapabilityExporter::keyFor(split);

    const auto vst3 = root.getChildFile("VST3");
    const auto compactFolder = vst3.getChildFile(compactKey.upToFirstOccurrenceOf("/", false, false))
                                   .getChildFile(compactKey.fromFirstOccurrenceOf("/", false, false));
    const auto splitFolder = vst3.getChildFile(splitKey.upToFirstOccurrenceOf("/", false, false))
                                 .getChildFile(splitKey.fromFirstOccurrenceOf("/", false, false));

    CapabilityExporter::exportVst3(root, { awkward, split }, {});

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: three parameters write PARAMETERS.md only",
          compactFolder.getChildFile("PARAMETERS.md").existsAsFile()
              && ! compactFolder.getChildFile("PARAMETERS_FULL.md").exists()
              && ! compactFolder.getChildFile("PRESETS_INDEX.md").exists());

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: forty parameters write PARAMETERS_FULL.md and PRESETS_INDEX.md, not PARAMETERS.md",
          splitFolder.getChildFile("PARAMETERS_FULL.md").existsAsFile()
              && splitFolder.getChildFile("PRESETS_INDEX.md").existsAsFile()
              && ! splitFolder.getChildFile("PARAMETERS.md").exists());

    // No line break in the fixtures: replaceWithText would rewrite one to CRLF on the way out.
    const auto overviewText = juce::String("Overview written by a person.");
    const auto playbookText = juce::String("Playbook written by a person.");
    const bool authored = splitFolder.getChildFile("Playbooks").createDirectory().wasOk()
                          && splitFolder.getChildFile("Overview.md").replaceWithText(overviewText)
                          && splitFolder.getChildFile("Playbooks").getChildFile("x.md").replaceWithText(playbookText);

    CapabilityExporter::exportVst3(root, { awkward, split }, {});

    const bool keptAfterSecondExport = authored
                                       && splitFolder.getChildFile("Overview.md").loadFileAsString() == overviewText
                                       && splitFolder.getChildFile("Playbooks").getChildFile("x.md").loadFileAsString() == playbookText;

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: Overview.md and Playbooks/x.md are byte-identical after a second export",
          keptAfterSecondExport);

    CapabilityExporter::exportVst3(root, { awkward }, { splitKey });

    const bool keptAfterRemoval = splitFolder.getChildFile("Overview.md").loadFileAsString() == overviewText
                                  && splitFolder.getChildFile("Playbooks").getChildFile("x.md").loadFileAsString() == playbookText;

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: Overview.md and Playbooks/x.md are byte-identical after the forty-parameter plugin is removed",
          keptAfterRemoval);

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: removing a plugin deletes only its generated files and keeps its folder",
          ! splitFolder.getChildFile("PARAMETERS_FULL.md").exists()
              && ! splitFolder.getChildFile("PRESETS_INDEX.md").exists()
              && splitFolder.isDirectory());

    const auto compactDocument = compactFolder.getChildFile("PARAMETERS.md").loadFileAsString();

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: an em dash, a unicode arrow and an ASCII arrow leave folder names and PARAMETERS.md",
          ! hasForbiddenMarkdownText(compactFolder.getFullPathName().fromFirstOccurrenceOf(root.getFullPathName(), false, false))
              && ! hasForbiddenMarkdownText(compactDocument));

    CapabilityExporter::rebuildIndex(root, { awkward, split });
    const auto index = root.getChildFile("INDEX.md").loadFileAsString();

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: INDEX.md lists both plugins",
          index.contains(compactKey.replace("/", " / ")) && index.contains(splitKey.replace("/", " / ")));

    check("Phase65_CapabilityExporterWritesCompactVsSplitAndPreservesOverview: INDEX.md holds no em dash, arrow or ASCII arrow token",
          ! hasForbiddenMarkdownText(index));

    root.deleteRecursively();
}

//==============================================================================
// Audit 32 card 6.4: preset folder names stay legal and below their VST3 root.

void testAudit32PresetFolderNames(const CheckFn& check)
{
    const auto root = phase65TempFolder("Audit32Folders");

    // Trailing dots and spaces stay in the key but Windows drops them from the folder it creates.
    auto dotted = makeExportCapability("Acme.", "Synth.", 2, {});
    auto spaced = makeExportCapability("Bold", "Lead . ", 2, {});
    // Dot-only and empty names would resolve to the VST3 root itself or to its parent.
    auto dottedEscape = makeExportCapability(".", "..", 2, {});
    auto emptyEscape = makeExportCapability("\"#@", "***", 2, {});

    const std::vector<PluginCapability> capabilities { dotted, spaced, dottedEscape, emptyEscape };

    CapabilityExporter::exportVst3(root, capabilities, {});
    CapabilityExporter::rebuildIndex(root, capabilities);

    const auto vst3 = root.getChildFile("VST3");
    const auto index = root.getChildFile("INDEX.md").loadFileAsString();

    check("Audit32 6.4 trailing dots leave the folder VST3/Acme/Synth and INDEX.md names that folder",
          vst3.getChildFile("Acme").getChildFile("Synth").getChildFile("PARAMETERS.md").existsAsFile()
              && index.contains("folder VST3/Acme/Synth/")
              && ! index.contains("Acme./Synth."));

    check("Audit32 6.4 a trailing dot and space on a plugin name become VST3/Bold/Lead",
          vst3.getChildFile("Bold").getChildFile("Lead").getChildFile("PARAMETERS.md").existsAsFile()
              && index.contains("folder VST3/Bold/Lead/"));

    check("Audit32 6.4 dot-only and empty names land in VST3/Unnamed/Unnamed inside the root",
          vst3.getChildFile("Unnamed").getChildFile("Unnamed").getChildFile("PARAMETERS.md").existsAsFile()
              && vst3.getChildFile("Unnamed").getChildFile("Unnamed").isAChildOf(vst3)
              && index.contains("folder VST3/Unnamed/Unnamed/"));

    root.deleteRecursively();
}

void testCapabilityUpdateQueuesSseEvent(const CheckFn& check)
{
    LoopbackServer::takeQueuedEventsForTests();

    const bool emptyQueued = CapabilityExporter::publishDiff({});
    const auto noEvents = LoopbackServer::takeQueuedEventsForTests();

    check("Phase65_CapabilityUpdateQueuesSseEvent: an empty diff queues nothing and publishDiff returns false",
          ! emptyQueued && noEvents.empty());

    CapabilityDiff diff;
    diff.added.add("Acme/New Synth");
    diff.removed.add("Acme/Old Fx");

    const bool queued = CapabilityExporter::publishDiff(diff);
    const auto events = LoopbackServer::takeQueuedEventsForTests();

    check("Phase65_CapabilityUpdateQueuesSseEvent: one added and one removed queue exactly one capabilities.updated event",
          queued && events.size() == 1 && events[0].first == "capabilities.updated");

    const auto payload = events.size() == 1 ? events[0].second : juce::var();
    const auto* added = property(payload, "added").getArray();
    const auto* removed = property(payload, "removed").getArray();

    check("Phase65_CapabilityUpdateQueuesSseEvent: the event arrays hold Acme/New Synth added and Acme/Old Fx removed",
          added != nullptr && added->size() == 1 && (*added)[0].toString() == "Acme/New Synth"
              && removed != nullptr && removed->size() == 1 && (*removed)[0].toString() == "Acme/Old Fx");
}

} // namespace

// Audit 32 card 6.1: a built-in preset is written inside the transaction, so undo and redo
// restore every parameter without re-entering the UndoManager from a custom action.
void testAudit32BuiltInPresetUndoRedo(AudioSession& session, CommandService& service, const CheckFn& check)
{
    auto& edit = session.getEdit();
    const auto trackId = createTrack(service, uniqueName("Audit32 Preset Undo"));
    const auto pluginId = insertBuiltIn(service, trackId, te::ReverbPlugin::xmlTypeName);
    auto plugin = te::findPluginForID(edit, te::EditItemID::fromString(pluginId));

    using Snapshot = std::vector<std::pair<juce::String, float>>;

    const auto snapshot = [](te::Plugin& target) {
        Snapshot values;
        for (auto* parameter : target.getAutomatableParameters())
            if (parameter != nullptr)
                values.emplace_back(parameter->paramID, parameter->getCurrentNormalisedValue());
        return values;
    };

    const auto same = [](const Snapshot& a, const Snapshot& b) {
        if (a.size() != b.size())
            return false;

        for (std::size_t i = 0; i < a.size(); ++i)
            if (a[i].first != b[i].first || std::abs(a[i].second - b[i].second) > 1.0e-4f)
                return false;

        return true;
    };

    Snapshot before, loaded, afterUndo, afterRedo;
    CommandResult loadResult, undoResult, redoResult;
    bool changed = false;

    if (plugin != nullptr) {
        before = snapshot(*plugin);

        auto loadArgs = makeObject();
        setProp(loadArgs, "pluginId", pluginId);
        setProp(loadArgs, "presetId", "builtin:Large Hall");
        loadResult = service.execute("plugin.loadPreset", loadArgs);
        loaded = snapshot(*plugin);
        changed = ! same(before, loaded);

        undoResult = service.execute("history.undo", juce::var());
        afterUndo = snapshot(*plugin);

        redoResult = service.execute("history.redo", juce::var());
        afterRedo = snapshot(*plugin);
    }

    const bool ok = plugin != nullptr && changed
                    && loadResult.status == "applied_verified"
                    && undoResult.status == "applied" && same(before, afterUndo)
                    && redoResult.status == "applied" && same(loaded, afterRedo);

    check("Audit32 6.1 a built-in preset loads, undoes and redoes every parameter"
              + (ok ? juce::String()
                    : juce::String(" plugin=") + juce::String(static_cast<int>(plugin != nullptr))
                          + " changed=" + juce::String(static_cast<int>(changed))
                          + " undo=" + undoResult.status + " redo=" + redoResult.status
                          + " params=" + juce::String(static_cast<int>(before.size()))
                          + "/" + juce::String(static_cast<int>(loaded.size()))),
          ok);

    // The same split applies to plugin.setParams on a built-in plugin.
    if (plugin != nullptr) {
        const auto base = snapshot(*plugin);
        juce::String firstId;
        float firstNormalised = 0.0f;
        juce::String secondId;
        float secondNormalised = 0.0f;

        if (auto first = plugin->getAutomatableParameter(0)) {
            firstId = first->paramID;
            firstNormalised = first->getCurrentNormalisedValue() > 0.5f ? 0.2f : 0.8f;
        }
        if (auto second = plugin->getAutomatableParameter(1)) {
            secondId = second->paramID;
            secondNormalised = second->getCurrentNormalisedValue() > 0.5f ? 0.3f : 0.7f;
        }

        auto entries = juce::Array<juce::var>();
        auto firstEntry = makeObject();
        setProp(firstEntry, "id", firstId);
        setProp(firstEntry, "normalised", static_cast<double>(firstNormalised));
        entries.add(firstEntry);
        auto secondEntry = makeObject();
        setProp(secondEntry, "id", secondId);
        setProp(secondEntry, "normalised", static_cast<double>(secondNormalised));
        entries.add(secondEntry);

        auto setArgs = makeObject();
        setProp(setArgs, "pluginId", pluginId);
        setProp(setArgs, "params", entries);

        const auto setResult = service.execute("plugin.setParams", setArgs);
        const auto setValues = snapshot(*plugin);
        const auto undone = service.execute("history.undo", juce::var());
        const auto undoneValues = snapshot(*plugin);
        const auto redone = service.execute("history.redo", juce::var());
        const auto redoneValues = snapshot(*plugin);

        check("Audit32 6.1 plugin.setParams on a built-in plugin undoes and redoes cleanly"
                  + (setResult.status == "applied_verified" && ! same(base, setValues)
                             && undone.status == "applied" && same(base, undoneValues)
                             && redone.status == "applied" && same(setValues, redoneValues)
                         ? juce::String()
                         : juce::String(" set=") + setResult.status
                               + " undo=" + undone.status + " redo=" + redone.status),
              setResult.status == "applied_verified" && ! same(base, setValues)
                  && undone.status == "applied" && same(base, undoneValues)
                  && redone.status == "applied" && same(setValues, redoneValues));
    }

    deleteTrack(service, trackId);
}

void runPhase65SelfTests(AudioSession& session, const CheckFn& check)
{
    CommandService service(session);

    // 36. Phase 6.5A: plugin presets. Discovery pages and filters, VST3 preset folder scanning,
    // and loading a built-in preset as one undoable step.
    testListPresetsPaginatesAndFilters(service, check);
    testLoadPresetRestoresStateAndUndoes(session, service, check);
    testAudit32BuiltInPresetValues(service, check);
    testAudit32BuiltInPresetUndoRedo(session, service, check);

    // 6.5A-3: two-stage harvest, unchanged-bundle fingerprints, capability export and the update event.
    testHarvestAnchorsAndFingerprints(check);
    testCapabilityExporterWritesCompactVsSplitAndPreservesOverview(check);
    testAudit32PresetFolderNames(check);
    testCapabilityUpdateQueuesSseEvent(check);
}

} // namespace kantus::tests
