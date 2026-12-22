#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <map>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Identifies one plugin file by its path plus the size and modification time of the file that
    holds the plugin code. An unchanged fingerprint means the bundle need not be scanned again. */
struct FileFingerprint {
    juce::String path;
    juce::int64 mtimeMs = 0;
    juce::int64 byteSize = 0;

    /** Compact text form, "<mtimeMs>:<byteSize>", stored in PluginCapability::fingerprint. */
    juce::String key() const;

    bool operator==(const FileFingerprint& other) const;
    bool operator!=(const FileFingerprint& other) const { return !(*this == other); }

    juce::var toVar() const;
    static FileFingerprint fromVar(const juce::var& value);
};

/** One parameter as Kantus addresses it through plugin.listParams and plugin.setParams. */
struct ParameterCapability {
    juce::String paramId;    /**< The id Kantus uses. Mirrors the rule in tracktion::ExternalPlugin::buildParameterList. */
    juce::String nativeId;   /**< HostedAudioProcessorParameter::getParameterID() when available, else "". */
    int index = -1;          /**< Position in AudioProcessor::getParameters(). */
    juce::String name, label;
    float defaultValue = 0.0f;   /**< Normalised, 0 to 1. */
    juce::String defaultText;    /**< getText() at defaultValue. */
    int numSteps = 0;
    bool isDiscrete = false, isAutomatable = true;
    juce::StringArray anchors;   /**< getText() at normalised 0, 0.25, 0.5, 0.75 and 1 (five entries). */

    juce::var toVar() const;
    static ParameterCapability fromVar(const juce::var& value);
};

/** What one plugin type reports: its description, buses, latency, programs and parameters. */
struct PluginCapability {
    juce::String name, vendor, version, category, fileOrIdentifier, uid;
    juce::String fingerprint;   /**< FileFingerprint::key() of the file this was harvested from. */
    bool isInstrument = false;
    int numInputBuses = 0, numOutputBuses = 0, numInputChannels = 0, numOutputChannels = 0;
    bool hasSidechain = false;
    int latencySamples = 0;
    int programCount = 0;
    juce::StringArray programNames;   /**< At most 512 names. */
    std::vector<ParameterCapability> parameters;
    juce::String harvestError;        /**< Set when stage 2 failed; the description fields are still valid. */

    juce::var toVar() const;
    static PluginCapability fromVar(const juce::var& value);
};

/** Changes between two capability sets. Entries are "<Vendor>/<Plugin>" keys. */
struct CapabilityDiff {
    juce::StringArray added, updated, removed;

    bool isEmpty() const noexcept { return added.isEmpty() && updated.isEmpty() && removed.isEmpty(); }
};

/** The cached capabilities of one plugin file, kept with the fingerprint they were harvested under. */
struct CapabilityCacheEntry {
    FileFingerprint fingerprint;
    std::vector<PluginCapability> capabilities;
};

/** Keyed by the absolute plugin path. */
using CapabilityCache = std::map<juce::String, CapabilityCacheEntry>;

/** Harvests plugin capabilities and writes them as Markdown under a capabilities root folder.

    Layout under root:
      INDEX.md                       one line per plugin and built-in, linking Content/INDEX.md
      VST3/<Vendor>/<Plugin>/        PARAMETERS.md, or PARAMETERS_FULL.md and PRESETS_INDEX.md
      BuiltIn/<xmlTypeName>.md       Tracktion and Kantus built-in effects and their presets
      Content/INDEX.md               the Library patch catalog

      Commands/INDEX.md, <Group>.md  what Kantus can do, from its own command list (CommandSheets)

    Overview.md, Playbooks/, Craft/ and World/ are authored by people. seedAuthoredSheets copies the
    last three from resources/capabilities and keeps the copies up to date, but leaves a copy
    alone once somebody has edited it.
*/
class CapabilityExporter final {
public:
    /** Parameters beyond this count move to PARAMETERS_FULL.md and PRESETS_INDEX.md. */
    static constexpr int compactParameterLimit = 35;

    /** Bumped whenever the generated Markdown changes shape, so a scan rewrites docs from older builds. */
    static constexpr int documentFormatVersion = 1;

    /** Programs kept per plugin. */
    static constexpr int maxProgramNames = 512;

    /** Harvests every automatable parameter of a processor, mirroring the parameter list that
        tracktion::ExternalPlugin builds: non-automatable parameters are skipped, paramId is the
        decimal index unless the parameter carries its own id (AudioProcessorParameterWithID, or
        any Cmajor patch parameter that exposes a HostedAudioProcessorParameter id), and duplicate
        names get " (n)" suffixes. Anchors use getText(), which does not change a parameter, so the
        values are left as they were. Pass the description to apply the description-specific
        blacklist of tracktion::ExternalPlugin; pass nullptr for a bare processor. */
    static std::vector<ParameterCapability> harvestParameters(juce::AudioProcessor& processor,
                                                              const juce::PluginDescription* description = nullptr);

    /** Harvests one instance. The caller must have called prepareToPlay first so that latency and
        channel counts are valid. */
    static PluginCapability harvestPlugin(juce::AudioPluginInstance& instance,
                                          const juce::PluginDescription& description);

    /** A capability built from the description alone (stage 1), with no parameters. */
    static PluginCapability describeOnly(const juce::PluginDescription& description,
                                         const juce::String& fingerprint,
                                         const juce::String& harvestError);

    /** The identifier that matches a stage 2 result with its description. */
    static juce::String uidFor(const juce::PluginDescription& description);

    /** "<Vendor>/<Plugin>" built from sanitised names. Used as the diff key and the folder path. */
    static juce::String keyFor(const PluginCapability& capability);

    /** Maps each capability by keyFor. A later capability with the same key replaces an earlier one. */
    static std::map<juce::String, PluginCapability> byKey(const std::vector<PluginCapability>& capabilities);

    /** Compares two capability sets. updated means the same key with a different fingerprint or content. */
    static CapabilityDiff computeCapabilityDiff(const std::map<juce::String, PluginCapability>& before,
                                                const std::map<juce::String, PluginCapability>& after);

    /** Reads the capability cache. A missing or unreadable file gives an empty cache. */
    static CapabilityCache loadCache(const juce::File& cacheFile);

    /** Writes the capability cache. Returns false when the file cannot be written. */
    static bool saveCache(const juce::File& cacheFile, const CapabilityCache& cache);

    /** Every capability in a cache, in path order. */
    static std::vector<PluginCapability> flatten(const CapabilityCache& cache);

    /** The default capabilities root, %LOCALAPPDATA%/Kantus/Capabilities on Windows. */
    static juce::File defaultRoot();

    /** Makes text safe for Markdown: em and en dashes become "-", arrows and the ASCII tokens for
        arrows become " to ", "|" is escaped for tables, and control characters are removed. */
    static juce::String sanitizeMarkdown(const juce::String& text);

    /** Writes VST3/<Vendor>/<Plugin>/ for each capability, then deletes the generated files of each
        removed key. A removed folder is deleted only when it is then empty. */
    static void exportVst3(const juce::File& root,
                           const std::vector<PluginCapability>& all,
                           const juce::StringArray& removedKeys);

    /** One generated built-in Markdown file, named relative to BuiltIn/. */
    struct BuiltInDocument {
        juce::String fileName;
        juce::String text;
    };

    /** Builds the built-in Markdown documents in memory on the message thread (the temporary
        Edit and plugin creation stay there). The returned documents can be written on any thread. */
    static std::vector<BuiltInDocument> collectBuiltInDocuments(te::Engine& engine);

    /** Writes the collected built-in documents under root/BuiltIn on any thread. */
    static void writeBuiltInDocuments(const juce::File& root,
                                      const std::vector<BuiltInDocument>& documents);

    /** Writes BuiltIn/<xmlTypeName>.md for each built-in in the plugin.listCatalog list, except the
        Starter Instrument. One temporary Edit hosts each plugin in turn. Message thread only. */
    static void exportBuiltIns(te::Engine& engine, const juce::File& root);

    /** Writes Content/INDEX.md from the Library patch catalog. */
    static void exportContent(const juce::File& root);

    /** Finds resources/ beside the executable or by walking up; honours KANTUS_RESOURCES. */
    static juce::File resourcesFolder();

    /** Copies authored World/, Craft/ and Playbooks/ sheets from resources/capabilities into root.
        A copy that is still as Kantus wrote it is brought up to date, or removed with its sheet;
        one a person has edited is never touched. */
    static void seedAuthoredSheets(const juce::File& root) { seedAuthoredSheets(root, {}); }
    /** The same from another folder than resources/capabilities, for the tests. */
    static void seedAuthoredSheets(const juce::File& root, const juce::File& sheetsFolder);

    /** Writes INDEX.md. A plugin is listed only when its folder exists under VST3/. */
    static void rebuildIndex(const juce::File& root, const std::vector<PluginCapability>& all);

    /** Queues one capabilities.updated event when the diff is not empty. Returns whether it queued. */
    static bool publishDiff(const CapabilityDiff& diff);

    /** The --export-capabilities command. Returns 0 on success, 2 for a missing or unwritable folder
        and 1 for any other failure. Print receives one summary line. */
    static int runExportCommand(te::Engine& engine,
                                const juce::File& directory,
                                const juce::File& cacheFile,
                                const std::function<void(const juce::String&)>& print);

    CapabilityExporter() = delete;
};

} // namespace kantus
