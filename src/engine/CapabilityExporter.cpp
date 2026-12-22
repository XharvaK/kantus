#include "engine/CapabilityExporter.h"

#include "engine/CommandSheets.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AppPaths.h"
#include "engine/BuiltInEffects.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/LibraryCatalog.h"
#include "engine/PatchLibrary.h"
#include "engine/LoopbackServer.h"

#include <cstdlib>
#include <optional>
#include <utility>

namespace kantus {

namespace {

constexpr const char* kParametersFile = "PARAMETERS.md";
constexpr const char* kParametersFullFile = "PARAMETERS_FULL.md";
constexpr const char* kPresetsIndexFile = "PRESETS_INDEX.md";
constexpr const char* kCapabilityEventName = "capabilities.updated";
constexpr float kAnchorPositions[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var getProp(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

juce::var stringsToVar(const juce::StringArray& strings)
{
    juce::Array<juce::var> items;
    for (const auto& string : strings)
        items.add(string);

    return juce::var(items);
}

juce::StringArray varToStrings(const juce::var& value)
{
    juce::StringArray strings;

    if (const auto* items = value.getArray())
        for (const auto& item : *items)
            strings.add(item.toString());

    return strings;
}

bool isArrowCodePoint(juce::juce_wchar c) noexcept
{
    return (c >= 0x2190 && c <= 0x21FF) || (c >= 0x27F0 && c <= 0x27FF) || (c >= 0x2900 && c <= 0x297F);
}

// The ASCII arrow tokens are written as escapes so this file holds no arrow text.
// "\x2d>" is hyphen and greater-than, "\x3c-" is less-than and hyphen, "=\x3e" is equals and greater-than.
juce::String sanitizeText(const juce::String& text, bool escapePipes)
{
    juce::String out;
    auto pointer = text.getCharPointer();

    for (auto c = pointer.getAndAdvance(); c != 0; c = pointer.getAndAdvance()) {
        if (c == 0x2014 || c == 0x2013)
            out << "-";
        else if (isArrowCodePoint(c))
            out << " to ";
        else if (c == '\t' || c == '\r' || c == '\n')
            out << " ";
        else if (c < 32 || c == 127)
            continue;
        else
            out << juce::String::charToString(c);
    }

    out = out.replace("\x2d>", " to ")
             .replace("\x3c-", " to ")
             .replace("=\x3e", " to ");

    while (out.contains("  "))
        out = out.replace("  ", " ");

    if (escapePipes)
        out = out.replace("|", "\\|");

    return out.trim();
}

// A table cell or paragraph: escaped for Markdown tables.
juce::String cell(const juce::String& text)
{
    return sanitizeText(text, true);
}

// One name part of a "<Vendor>/<Plugin>" key: no separators, never empty.
juce::String keyPart(const juce::String& raw, const char* fallback)
{
    auto part = sanitizeText(raw, false).replaceCharacters("/\\", "--").trim();
    return part.isEmpty() ? juce::String(fallback) : part;
}

juce::String folderNameFor(const juce::String& keyPartText)
{
    // A plugin supplies this name, so it must never climb out of the VST3 folder. Windows also
    // drops trailing dots and spaces from a folder name, so drop them here and INDEX.md names the
    // folder that exists on disk.
    const auto legal = juce::File::createLegalFileName(keyPartText)
                           .trim()
                           .trimCharactersAtEnd(" .");

    if (legal.isEmpty())
        return "Unnamed";

    return legal;
}

juce::File folderForKey(const juce::File& vst3Root, const juce::String& key)
{
    const auto vendor = key.upToFirstOccurrenceOf("/", false, false);
    const auto name = key.fromFirstOccurrenceOf("/", false, false);
    return vst3Root.getChildFile(folderNameFor(vendor)).getChildFile(folderNameFor(name));
}

juce::String relativeFolderFor(const juce::String& key)
{
    const auto vendor = key.upToFirstOccurrenceOf("/", false, false);
    const auto name = key.fromFirstOccurrenceOf("/", false, false);
    return "VST3/" + folderNameFor(vendor) + "/" + folderNameFor(name) + "/";
}

void writeText(const juce::File& file, const juce::String& text)
{
    // A launch with unchanged content must not touch the file: the write churns its mtime
    // and invalidates every mtime based cache that reads the capabilities folder.
    if (file.existsAsFile() && file.loadFileAsString() == text)
        return;

    file.replaceWithText(text, false, false, "\n");
}

void deleteGenerated(const juce::File& file)
{
    if (file.existsAsFile())
        file.deleteFile();
}

juce::String yesNo(bool value)
{
    return value ? juce::String("yes") : juce::String("no");
}

juce::String pluginHeader(const PluginCapability& capability, bool fullLayout)
{
    juce::String text;
    text << "# " << sanitizeText(capability.name.isEmpty() ? juce::String("Unnamed Plugin") : capability.name, false)
         << "\n\n";
    text << "- Vendor: " << cell(capability.vendor) << "\n";
    text << "- Version: " << cell(capability.version) << "\n";
    text << "- Category: " << cell(capability.category) << "\n";
    text << "- Kind: " << (capability.isInstrument ? "instrument" : "effect") << "\n";
    text << "- Buses: " << juce::String(capability.numInputBuses) << " input, "
         << juce::String(capability.numOutputBuses) << " output\n";
    text << "- Channels: " << juce::String(capability.numInputChannels) << " in, "
         << juce::String(capability.numOutputChannels) << " out\n";
    text << "- Sidechain: " << yesNo(capability.hasSidechain) << "\n";
    text << "- Latency: " << juce::String(capability.latencySamples) << " samples\n";
    text << "- Programs: " << juce::String(capability.programCount) << "\n";
    text << "- Parameters: " << juce::String(static_cast<int>(capability.parameters.size())) << "\n";

    if (capability.harvestError.isNotEmpty())
        text << "- Harvest: incomplete, " << cell(capability.harvestError) << "\n";

    text << "\n";

    if (fullLayout)
        text << "Full parameter table. Plugins with " << juce::String(CapabilityExporter::compactParameterLimit)
             << " or fewer parameters get PARAMETERS.md instead.\n\n";

    return text;
}

juce::String parameterTable(const std::vector<ParameterCapability>& parameters)
{
    juce::String text;
    text << "| paramId | name | label | default | steps | 0 | 0.25 | 0.5 | 0.75 | 1 |\n";
    text << "| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |\n";

    for (const auto& parameter : parameters) {
        const auto defaultCell = juce::String(static_cast<double>(parameter.defaultValue), 4)
                                 + (parameter.defaultText.isEmpty() ? juce::String() : " (" + cell(parameter.defaultText) + ")");
        const auto steps = parameter.isDiscrete ? juce::String(parameter.numSteps) : juce::String("continuous");

        text << "| " << cell(parameter.paramId)
             << " | " << cell(parameter.name)
             << " | " << cell(parameter.label)
             << " | " << defaultCell
             << " | " << steps;

        for (int i = 0; i < 5; ++i)
            text << " | " << cell(i < parameter.anchors.size() ? parameter.anchors[i] : juce::String());

        text << " |\n";
    }

    return text;
}

juce::String programList(const PluginCapability& capability)
{
    juce::String text;

    for (const auto& name : capability.programNames)
        text << "- " << cell(name) << "\n";

    return text;
}

void writePluginDocs(const juce::File& folder, const PluginCapability& capability)
{
    const bool split = static_cast<int>(capability.parameters.size()) > CapabilityExporter::compactParameterLimit;

    if (! split) {
        juce::String text = pluginHeader(capability, false);
        text << parameterTable(capability.parameters) << "\n";

        if (capability.programNames.size() > 0)
            text << "## Programs\n\n" << programList(capability);

        writeText(folder.getChildFile(kParametersFile), text);
        deleteGenerated(folder.getChildFile(kParametersFullFile));
        deleteGenerated(folder.getChildFile(kPresetsIndexFile));
        return;
    }

    juce::String full = pluginHeader(capability, true);
    full << parameterTable(capability.parameters);
    writeText(folder.getChildFile(kParametersFullFile), full);

    juce::String presets = "# " + cell(capability.name) + " programs\n\n";
    presets << "- Programs: " << juce::String(capability.programCount) << "\n";
    presets << "- Listed: " << juce::String(capability.programNames.size()) << "\n\n";

    if (capability.programNames.isEmpty())
        presets << "No programs reported.\n";
    else
        presets << programList(capability);

    writeText(folder.getChildFile(kPresetsIndexFile), presets);
    deleteGenerated(folder.getChildFile(kParametersFile));
}

juce::String builtInParameterCell(float value)
{
    return juce::String(static_cast<double>(value), 4);
}

struct BuiltInSpec {
    juce::String displayName;
    juce::String xmlTypeName;
    juce::String category;
    bool isInstrument = false;
};

juce::String builtInDocument(const BuiltInSpec& spec, te::Plugin& plugin)
{
    juce::String text;
    text << "# " << sanitizeText(spec.displayName, false) << "\n\n";
    text << "- Type: " << cell(spec.xmlTypeName) << "\n";
    text << "- Category: " << cell(spec.category) << "\n";
    text << "- Kind: " << (spec.isInstrument ? "instrument" : "effect") << "\n";

    const auto parameters = plugin.getAutomatableParameters();
    text << "- Parameters: " << juce::String(parameters.size()) << "\n\n";

    text << "## Parameters\n\n";
    text << "| paramId | name | minimum | maximum | default | label |\n";
    text << "| --- | --- | --- | --- | --- | --- |\n";

    for (auto* parameter : parameters) {
        if (parameter == nullptr)
            continue;

        const auto range = parameter->getValueRange();
        const auto defaultValue = parameter->getDefaultValue();
        const auto defaultText = defaultValue.has_value() ? builtInParameterCell(*defaultValue) : juce::String("n/a");

        text << "| " << cell(parameter->paramID)
             << " | " << cell(parameter->getParameterName())
             << " | " << builtInParameterCell(range.getStart())
             << " | " << builtInParameterCell(range.getEnd())
             << " | " << defaultText
             << " | " << cell(parameter->getLabel()) << " |\n";
    }

    text << "\n## Presets\n\n";

    const auto presets = BuiltInPluginPresets::listPresetMeta(spec.xmlTypeName);

    if (presets.empty()) {
        text << "No built-in presets.\n";
        return text;
    }

    text << "| name | category |\n";
    text << "| --- | --- |\n";

    for (const auto& preset : presets)
        text << "| " << cell(preset.name) << " | " << cell(preset.category) << " |\n";

    return text;
}

} // namespace

//==============================================================================
juce::String FileFingerprint::key() const
{
    return juce::String(mtimeMs) + ":" + juce::String(byteSize);
}

bool FileFingerprint::operator==(const FileFingerprint& other) const
{
    return path == other.path && mtimeMs == other.mtimeMs && byteSize == other.byteSize;
}

juce::var FileFingerprint::toVar() const
{
    auto object = makeObject();
    setProp(object, "path", path);
    setProp(object, "mtimeMs", juce::var(mtimeMs));
    setProp(object, "byteSize", juce::var(byteSize));
    return object;
}

FileFingerprint FileFingerprint::fromVar(const juce::var& value)
{
    FileFingerprint fingerprint;
    fingerprint.path = getProp(value, "path").toString();
    fingerprint.mtimeMs = static_cast<juce::int64>(getProp(value, "mtimeMs"));
    fingerprint.byteSize = static_cast<juce::int64>(getProp(value, "byteSize"));
    return fingerprint;
}

//==============================================================================
juce::var ParameterCapability::toVar() const
{
    auto object = makeObject();
    setProp(object, "paramId", paramId);
    setProp(object, "nativeId", nativeId);
    setProp(object, "index", index);
    setProp(object, "name", name);
    setProp(object, "label", label);
    setProp(object, "defaultValue", static_cast<double>(defaultValue));
    setProp(object, "defaultText", defaultText);
    setProp(object, "numSteps", numSteps);
    setProp(object, "isDiscrete", isDiscrete);
    setProp(object, "isAutomatable", isAutomatable);
    setProp(object, "anchors", stringsToVar(anchors));
    return object;
}

ParameterCapability ParameterCapability::fromVar(const juce::var& value)
{
    ParameterCapability parameter;
    parameter.paramId = getProp(value, "paramId").toString();
    parameter.nativeId = getProp(value, "nativeId").toString();
    parameter.index = static_cast<int>(getProp(value, "index"));
    parameter.name = getProp(value, "name").toString();
    parameter.label = getProp(value, "label").toString();
    parameter.defaultValue = static_cast<float>(static_cast<double>(getProp(value, "defaultValue")));
    parameter.defaultText = getProp(value, "defaultText").toString();
    parameter.numSteps = static_cast<int>(getProp(value, "numSteps"));
    parameter.isDiscrete = static_cast<bool>(getProp(value, "isDiscrete"));
    parameter.isAutomatable = static_cast<bool>(getProp(value, "isAutomatable"));
    parameter.anchors = varToStrings(getProp(value, "anchors"));
    return parameter;
}

juce::var PluginCapability::toVar() const
{
    auto object = makeObject();
    setProp(object, "name", name);
    setProp(object, "vendor", vendor);
    setProp(object, "version", version);
    setProp(object, "category", category);
    setProp(object, "fileOrIdentifier", fileOrIdentifier);
    setProp(object, "uid", uid);
    setProp(object, "fingerprint", fingerprint);
    setProp(object, "isInstrument", isInstrument);
    setProp(object, "numInputBuses", numInputBuses);
    setProp(object, "numOutputBuses", numOutputBuses);
    setProp(object, "numInputChannels", numInputChannels);
    setProp(object, "numOutputChannels", numOutputChannels);
    setProp(object, "hasSidechain", hasSidechain);
    setProp(object, "latencySamples", latencySamples);
    setProp(object, "programCount", programCount);
    setProp(object, "programNames", stringsToVar(programNames));

    juce::Array<juce::var> items;
    for (const auto& parameter : parameters)
        items.add(parameter.toVar());

    setProp(object, "parameters", juce::var(items));
    setProp(object, "harvestError", harvestError);
    return object;
}

PluginCapability PluginCapability::fromVar(const juce::var& value)
{
    PluginCapability capability;
    capability.name = getProp(value, "name").toString();
    capability.vendor = getProp(value, "vendor").toString();
    capability.version = getProp(value, "version").toString();
    capability.category = getProp(value, "category").toString();
    capability.fileOrIdentifier = getProp(value, "fileOrIdentifier").toString();
    capability.uid = getProp(value, "uid").toString();
    capability.fingerprint = getProp(value, "fingerprint").toString();
    capability.isInstrument = static_cast<bool>(getProp(value, "isInstrument"));
    capability.numInputBuses = static_cast<int>(getProp(value, "numInputBuses"));
    capability.numOutputBuses = static_cast<int>(getProp(value, "numOutputBuses"));
    capability.numInputChannels = static_cast<int>(getProp(value, "numInputChannels"));
    capability.numOutputChannels = static_cast<int>(getProp(value, "numOutputChannels"));
    capability.hasSidechain = static_cast<bool>(getProp(value, "hasSidechain"));
    capability.latencySamples = static_cast<int>(getProp(value, "latencySamples"));
    capability.programCount = static_cast<int>(getProp(value, "programCount"));
    capability.programNames = varToStrings(getProp(value, "programNames"));
    capability.harvestError = getProp(value, "harvestError").toString();

    if (const auto* items = getProp(value, "parameters").getArray())
        for (const auto& item : *items)
            capability.parameters.push_back(ParameterCapability::fromVar(item));

    return capability;
}

//==============================================================================
std::vector<ParameterCapability> CapabilityExporter::harvestParameters(juce::AudioProcessor& processor,
                                                                       const juce::PluginDescription* description)
{
    // Mirrors tracktion::ExternalPlugin::buildParameterList (plugins/external/tracktion_ExternalPlugin.cpp).
    // getText() only formats a value, so the anchors leave every parameter as it was.
    std::vector<ParameterCapability> result;
    const auto& parameters = processor.getParameters();
    const bool isCmajor = description != nullptr && te::isCmajorPatchPluginFormat(*description);
    std::map<juce::String, int> usedNames;

    for (int i = 0; i < parameters.size(); ++i) {
        auto* parameter = parameters.getUnchecked(i);

        if (parameter == nullptr || ! parameter->isAutomatable())
            continue;

       #if JUCE_WINDOWS
        // tracktion::isParameterBlacklisted: a VST2 Trigger_2.dll exposes unsafe parameters from 117 on.
        if (description != nullptr && description->pluginFormatName == "VST"
            && description->fileOrIdentifier.endsWith("Trigger_2.dll")
            && parameter->getParameterIndex() >= 117)
            continue;
       #endif

        ParameterCapability capability;
        capability.index = i;
        capability.paramId = juce::String(i);

        auto* hosted = dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter);
        if (hosted != nullptr)
            capability.nativeId = hosted->getParameterID();

        if (isCmajor) {
            if (hosted != nullptr)
                capability.paramId = hosted->getParameterID();
        } else if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter)) {
            capability.paramId = withId->paramID;
        }

        auto name = parameter->getName(1024);
        const bool emptyName = name.isEmpty();

        if (emptyName)
            name = "Unnamed";

        // Duplicate names get " (2)", " (3)" in the same order tracktion uses.
        if (auto found = usedNames.find(name); found != usedNames.end()) {
            const int count = found->second + 1;
            found->second = count;
            name << " (" << count << ")";
        } else {
            usedNames[name] = 1;
        }

        capability.name = name;
        capability.label = parameter->getLabel();
        capability.defaultValue = parameter->getDefaultValue();
        capability.defaultText = parameter->getText(capability.defaultValue, 128);
        capability.numSteps = parameter->getNumSteps();
        capability.isDiscrete = parameter->isDiscrete();
        capability.isAutomatable = true;

        for (const float position : kAnchorPositions)
            capability.anchors.add(parameter->getText(position, 128));

        result.push_back(std::move(capability));
    }

    return result;
}

PluginCapability CapabilityExporter::harvestPlugin(juce::AudioPluginInstance& instance,
                                                   const juce::PluginDescription& description)
{
    auto capability = describeOnly(description, {}, {});
    capability.isInstrument = description.isInstrument;
    capability.numInputBuses = instance.getBusCount(true);
    capability.numOutputBuses = instance.getBusCount(false);
    capability.numInputChannels = instance.getTotalNumInputChannels();
    capability.numOutputChannels = instance.getTotalNumOutputChannels();
    capability.hasSidechain = capability.numInputBuses > 1;
    capability.latencySamples = instance.getLatencySamples();

    capability.programCount = instance.getNumPrograms();
    const int namesToKeep = juce::jmin(capability.programCount, maxProgramNames);

    for (int i = 0; i < namesToKeep; ++i)
        capability.programNames.add(instance.getProgramName(i));

    capability.parameters = harvestParameters(instance, &description);
    return capability;
}

PluginCapability CapabilityExporter::describeOnly(const juce::PluginDescription& description,
                                                  const juce::String& fingerprint,
                                                  const juce::String& harvestError)
{
    PluginCapability capability;
    capability.name = description.name;
    capability.vendor = description.manufacturerName;
    capability.version = description.version;
    capability.category = description.category;
    capability.fileOrIdentifier = description.fileOrIdentifier;
    capability.uid = uidFor(description);
    capability.fingerprint = fingerprint;
    capability.isInstrument = description.isInstrument;
    capability.numInputChannels = description.numInputChannels;
    capability.numOutputChannels = description.numOutputChannels;
    capability.harvestError = harvestError;
    return capability;
}

juce::String CapabilityExporter::uidFor(const juce::PluginDescription& description)
{
    return juce::String::toHexString(description.uniqueId);
}

juce::String CapabilityExporter::keyFor(const PluginCapability& capability)
{
    return keyPart(capability.vendor, "Unknown Vendor") + "/" + keyPart(capability.name, "Unnamed Plugin");
}

std::map<juce::String, PluginCapability> CapabilityExporter::byKey(const std::vector<PluginCapability>& capabilities)
{
    std::map<juce::String, PluginCapability> map;

    for (const auto& capability : capabilities)
        map[keyFor(capability)] = capability;

    return map;
}

CapabilityDiff CapabilityExporter::computeCapabilityDiff(const std::map<juce::String, PluginCapability>& before,
                                                         const std::map<juce::String, PluginCapability>& after)
{
    CapabilityDiff diff;

    for (const auto& entry : after) {
        const auto previous = before.find(entry.first);

        if (previous == before.end()) {
            diff.added.add(entry.first);
            continue;
        }

        const bool sameContent = previous->second.fingerprint == entry.second.fingerprint
                                 && juce::JSON::toString(previous->second.toVar())
                                        == juce::JSON::toString(entry.second.toVar());

        if (! sameContent)
            diff.updated.add(entry.first);
    }

    for (const auto& entry : before)
        if (after.find(entry.first) == after.end())
            diff.removed.add(entry.first);

    return diff;
}

CapabilityCache CapabilityExporter::loadCache(const juce::File& cacheFile)
{
    CapabilityCache cache;

    if (! cacheFile.existsAsFile())
        return cache;

    juce::var parsed;
    if (juce::JSON::parse(cacheFile.loadFileAsString(), parsed).failed())
        return cache;

    const auto* entries = getProp(parsed, "entries").getArray();
    if (entries == nullptr)
        return cache;

    for (const auto& item : *entries) {
        CapabilityCacheEntry entry;
        entry.fingerprint = FileFingerprint::fromVar(getProp(item, "fingerprint"));

        if (const auto* capabilities = getProp(item, "capabilities").getArray())
            for (const auto& capability : *capabilities)
                entry.capabilities.push_back(PluginCapability::fromVar(capability));

        if (entry.fingerprint.path.isNotEmpty())
            cache[entry.fingerprint.path] = std::move(entry);
    }

    return cache;
}

bool CapabilityExporter::saveCache(const juce::File& cacheFile, const CapabilityCache& cache)
{
    juce::Array<juce::var> entries;

    for (const auto& item : cache) {
        juce::Array<juce::var> capabilities;
        for (const auto& capability : item.second.capabilities)
            capabilities.add(capability.toVar());

        auto object = makeObject();
        setProp(object, "fingerprint", item.second.fingerprint.toVar());
        setProp(object, "capabilities", juce::var(capabilities));
        entries.add(object);
    }

    auto root = makeObject();
    setProp(root, "version", 1);
    setProp(root, "entries", juce::var(entries));

    if (! cacheFile.getParentDirectory().createDirectory().wasOk())
        return false;

    return cacheFile.replaceWithText(juce::JSON::toString(root, true), false, false, "\n");
}

std::vector<PluginCapability> CapabilityExporter::flatten(const CapabilityCache& cache)
{
    std::vector<PluginCapability> all;

    for (const auto& item : cache)
        all.insert(all.end(), item.second.capabilities.begin(), item.second.capabilities.end());

    return all;
}

juce::File CapabilityExporter::defaultRoot()
{
    return AppPaths::localDir().getChildFile("Capabilities");
}

juce::String CapabilityExporter::sanitizeMarkdown(const juce::String& text)
{
    return sanitizeText(text, true);
}

//==============================================================================
void CapabilityExporter::exportVst3(const juce::File& root,
                                    const std::vector<PluginCapability>& all,
                                    const juce::StringArray& removedKeys)
{
    const auto vst3Root = root.getChildFile("VST3");

    for (const auto& capability : all) {
        const auto folder = folderForKey(vst3Root, keyFor(capability));

        if (! folder.createDirectory().wasOk())
            continue;

        writePluginDocs(folder, capability);
    }

    // A removed plugin loses only the files this exporter generates. Overview.md, Playbooks/ and
    // Craft/ are never touched, so the folder itself stays unless nothing is left in it.
    for (const auto& key : removedKeys) {
        const auto folder = folderForKey(vst3Root, key);

        deleteGenerated(folder.getChildFile(kParametersFile));
        deleteGenerated(folder.getChildFile(kParametersFullFile));
        deleteGenerated(folder.getChildFile(kPresetsIndexFile));

        if (folder.isDirectory() && folder.getNumberOfChildFiles(juce::File::findFilesAndDirectories) == 0)
            folder.deleteFile();
    }
}

std::vector<CapabilityExporter::BuiltInDocument> CapabilityExporter::collectBuiltInDocuments(te::Engine& engine)
{
    // Zero-duplication Logic-style built-in suite plus Quick Sampler.
    std::vector<BuiltInSpec> specs;

    for (const auto& effect : effectPickerCatalog())
        specs.push_back({ effect.displayName, effect.xmlTypeName, effect.category, false });

    specs.push_back({ "Quick Sampler", QuickSamplerPlugin::xmlTypeName, "Kantus", true });

    std::vector<BuiltInDocument> documents;

    // One temporary Edit serves every built-in, so the session's Edit is never touched and the
    // message thread is not held up building an Edit per plugin.
    auto edit = te::Edit::createSingleTrackEdit(engine);
    if (edit == nullptr)
        return documents;

    auto* track = te::getAudioTracks(*edit).getFirst();
    if (track == nullptr)
        return documents;

    for (const auto& spec : specs) {
        const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, spec.xmlTypeName);
        auto created = edit->getPluginCache().createNewPlugin(state);
        if (created == nullptr)
            continue;

        created->initialiseFully();

        auto inserted = track->pluginList.insertPlugin(created->state, 0);
        if (inserted == nullptr)
            continue;

        documents.push_back({
            sanitizeText(spec.xmlTypeName, false).replaceCharacters("/\\", "--") + ".md",
            builtInDocument(spec, *inserted)
        });
        inserted->deleteFromParent();
    }

    return documents;
}

void CapabilityExporter::writeBuiltInDocuments(const juce::File& root,
                                               const std::vector<BuiltInDocument>& documents)
{
    const auto folder = root.getChildFile("BuiltIn");
    if (! folder.createDirectory().wasOk())
        return;

    for (const auto& document : documents)
        writeText(folder.getChildFile(document.fileName), document.text);
}

void CapabilityExporter::exportBuiltIns(te::Engine& engine, const juce::File& root)
{
    writeBuiltInDocuments(root, collectBuiltInDocuments(engine));
}

juce::File CapabilityExporter::resourcesFolder()
{
    if (const char* env = std::getenv("KANTUS_RESOURCES")) {
        const juce::File candidate(juce::String::fromUTF8(env));
        if (candidate.isDirectory())
            return candidate;
    }

    auto folder = juce::File::getCurrentWorkingDirectory();

    for (int depth = 0; depth < 6 && folder != juce::File(); ++depth) {
        const auto candidate = folder.getChildFile("resources");
        if (candidate.isDirectory())
            return candidate;

        folder = folder.getParentDirectory();
    }

    folder = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();

    for (int depth = 0; depth < 6 && folder != juce::File(); ++depth) {
        const auto candidate = folder.getChildFile("resources");
        if (candidate.isDirectory())
            return candidate;

        folder = folder.getParentDirectory();
    }

    return {};
}

namespace {

/** Names one text, whatever its line endings. */
juce::String fingerprint(const juce::String& text)
{
    const auto plain = text.removeCharacters("\r");
    return juce::String::toHexString(plain.hashCode64()) + "-" + juce::String(plain.length());
}

/** "<fingerprint> <path>" lines: sheets that came with Kantus. */
void addShipped(std::map<juce::String, juce::StringArray>& shipped, const juce::File& list)
{
    for (const auto& line : juce::StringArray::fromLines(list.loadFileAsString()))
        if (const auto path = line.fromFirstOccurrenceOf(" ", false, false).trim(); path.isNotEmpty())
            shipped[path].addIfNotAlreadyThere(line.upToFirstOccurrenceOf(" ", false, false));
}

} // namespace

void CapabilityExporter::seedAuthoredSheets(const juce::File& root, const juce::File& sheetsFolder)
{
    const auto source = sheetsFolder != juce::File{} ? sheetsFolder : resourcesFolder().getChildFile("capabilities");
    if (! source.isDirectory() || ! root.createDirectory().wasOk())
        return;

    // A copy still as Kantus wrote it follows Kantus; one a person has edited stays as it is.
    // Copies from before the list was kept are known by the texts Kantus has shipped until then.
    const auto seededList = root.getChildFile(".seeded");
    std::map<juce::String, juce::StringArray> shipped;
    addShipped(shipped, source.getChildFile("earlier_sheets.txt"));
    addShipped(shipped, seededList);
    std::map<juce::String, juce::String> seeded;

    for (const auto* folderName : { "Craft", "Playbooks", "World" }) {
        const auto sourceFolder = source.getChildFile(folderName);
        if (! sourceFolder.isDirectory())
            continue;

        for (const auto& entry : juce::RangedDirectoryIterator(sourceFolder, true, "*.md",
                                                               juce::File::findFiles)) {
            const auto file = entry.getFile();
            const auto destination = root.getChildFile(folderName)
                                         .getChildFile(file.getRelativePathFrom(sourceFolder));

            const auto path = destination.getRelativePathFrom(root).replaceCharacter('\\', '/');
            const auto text = file.loadFileAsString().removeCharacters("\r");
            const auto print = fingerprint(text);

            if (destination.existsAsFile()) {
                const auto copy = fingerprint(destination.loadFileAsString());

                if (copy != print && ! shipped[path].contains(copy))
                    continue;

                seeded[path] = print;

                if (copy == print)
                    continue;
            }

            destination.getParentDirectory().createDirectory();
            if (destination.replaceWithText(text, false, false, "\n"))
                seeded[path] = print;
        }
    }

    // Sheets Kantus no longer has.
    for (const auto& [path, prints] : shipped) {
        const auto copy = root.getChildFile(path);
        if (copy.isAChildOf(root) && ! source.getChildFile(path).existsAsFile() && copy.existsAsFile()
            && prints.contains(fingerprint(copy.loadFileAsString())))
            copy.deleteFile();
    }

    juce::String list;
    for (const auto& [path, print] : seeded)
        list << print << " " << path << "\n";

    writeText(seededList, list);
}

void CapabilityExporter::exportContent(const juce::File& root)
{
    const auto folder = root.getChildFile("Content");
    if (! folder.createDirectory().wasOk())
        return;

    const auto& catalog = getLibraryPatchCatalog();
    static juce::CriticalSection contentLibraryLock;
    const juce::ScopedLock contentLibraryGuard(contentLibraryLock);

    // Both look at every sheet and touch only those that changed.
    seedAuthoredSheets(root);
    CommandSheets::write(root);

    // The plug-in scan writes this from its own thread while the window reads the shared library.
    PatchLibrary own;
    PatchLibrary& library = PatchLibrary::forThisThread(own);
    library.refresh();

    juce::int64 stamp = static_cast<juce::int64>(catalog.size()) * 1315423911ll;
    stamp ^= static_cast<juce::int64>(library.allPatches().size()) * 2654435761ll;
    if (const auto res = resourcesFolder(); res != juce::File{}) {
        const auto capDir = res.getChildFile("capabilities");
        if (capDir.isDirectory())
            stamp ^= capDir.getLastModificationTime().toMilliseconds();
    }
    for (const auto& patch : library.allPatches()) {
        stamp = (stamp * 1099511628211ll) ^ static_cast<juce::int64>(patch.id.hashCode64());
        stamp = (stamp * 1099511628211ll) ^ static_cast<juce::int64>(patch.sourceFile.getLastModificationTime().toMilliseconds());
    }

    const auto stampFile = folder.getChildFile(".stamp");
    const auto indexFile = folder.getChildFile("INDEX.md");
    const auto stampText = juce::String(stamp);
    if (indexFile.existsAsFile() && stampFile.existsAsFile() && stampFile.loadFileAsString() == stampText)
        return;

    juce::String text = "# Content index\n\n";
    text << "Library patch catalog, " << juce::String(static_cast<int>(catalog.size())) << " entries.\n\n";
    text << "| name | kind |\n";
    text << "| --- | --- |\n";

    for (const auto& entry : catalog)
        text << "| " << cell(juce::String(entry.name)) << " | "
             << (entry.isInstrument ? "instrument" : "patch") << " |\n";

    const auto patchCategories = library.categories();

    if (! patchCategories.empty()) {
        text << "\n## Channel strip patches\n\n";
        text << "| category | patches |\n| --- | --- |\n";

        for (const auto& category : patchCategories)
            text << "| " << cell(category.first) << " | " << category.second << " |\n";

        text << "\n| patch | category | track type | engine |\n| --- | --- | --- | --- |\n";

        for (const auto& patch : library.allPatches())
            text << "| " << cell(patch.name) << " | " << cell(patch.category) << " | "
                 << cell(patch.trackType) << " | "
                 << cell(patch.preferredKind.isNotEmpty() ? patch.preferredKind : juce::String("native"))
                 << " |\n";
    }

    writeText(indexFile, text);
    writeText(stampFile, stampText);
}

void CapabilityExporter::rebuildIndex(const juce::File& root, const std::vector<PluginCapability>& all)
{
    if (! root.createDirectory().wasOk())
        return;

    const auto vst3Root = root.getChildFile("VST3");
    const auto sorted = byKey(all);

    juce::String text = "# Kantus capability index\n\n";
    text << "## What Kantus can do\n\n";
    text << "- [Commands](Commands/INDEX.md): every command and its fields. Start here.\n";
    text << "- World/Skills/: how to go about the usual jobs.\n\n";
    text << "## VST3 plugins\n\n";

    for (const auto& entry : sorted) {
        // Built from the folder plus the capability cache: a plugin without a folder is not listed.
        if (! folderForKey(vst3Root, entry.first).isDirectory())
            continue;

        const auto& capability = entry.second;
        text << "- " << cell(entry.first.replace("/", " / ")) << ": "
             << (capability.isInstrument ? "instrument" : "effect") << ", "
             << juce::String(static_cast<int>(capability.parameters.size())) << " parameters, "
             << juce::String(capability.programCount) << " programs, folder "
             << relativeFolderFor(entry.first) << "\n";
    }

    text << "\n## Built-in effects\n\n";

    juce::StringArray builtInNames;
    for (const auto& file : root.getChildFile("BuiltIn").findChildFiles(juce::File::findFiles, false, "*.md"))
        builtInNames.add(file.getFileName());

    builtInNames.sort(true);

    for (const auto& name : builtInNames)
        text << "- BuiltIn/" << name << "\n";

    if (builtInNames.isEmpty())
        text << "Not written yet. The app writes them after its first plugin scan, and --export-capabilities writes them at once.\n";

    text << "\n## Content\n\n";
    text << "- [Content index](Content/INDEX.md)\n";

    writeText(root.getChildFile("INDEX.md"), text);
}

bool CapabilityExporter::publishDiff(const CapabilityDiff& diff)
{
    if (diff.isEmpty())
        return false;

    auto payload = makeObject();
    setProp(payload, "added", stringsToVar(diff.added));
    setProp(payload, "updated", stringsToVar(diff.updated));
    setProp(payload, "removed", stringsToVar(diff.removed));

    LoopbackServer::queueEvent(kCapabilityEventName, payload);
    return true;
}

int CapabilityExporter::runExportCommand(te::Engine& engine,
                                         const juce::File& directory,
                                         const juce::File& cacheFile,
                                         const std::function<void(const juce::String&)>& print)
{
    if (directory == juce::File{} || ! directory.createDirectory().wasOk()) {
        print("Export folder could not be created: " + directory.getFullPathName());
        return 2;
    }

    const auto probe = directory.getChildFile(".kantus-export-write-test");
    if (! probe.replaceWithText("ok")) {
        print("Export folder is not writable: " + directory.getFullPathName());
        return 2;
    }

    probe.deleteFile();

    const auto cache = loadCache(cacheFile);
    const auto all = flatten(cache);

    exportVst3(directory, all, {});
    exportBuiltIns(engine, directory);
    exportContent(directory);
    rebuildIndex(directory, all);

    const int builtIns = directory.getChildFile("BuiltIn").getNumberOfChildFiles(juce::File::findFiles, "*.md");
    print("Capabilities exported: " + juce::String(static_cast<int>(byKey(all).size())) + " plugins, "
          + juce::String(builtIns) + " built-in files, " + directory.getFullPathName());
    return 0;
}

} // namespace kantus
