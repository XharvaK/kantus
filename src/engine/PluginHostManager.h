#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include "engine/PluginScanWorker.h"

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** One preset that a plugin can list and load. source is "program", "vst3preset", "builtin" or "file";
    format is "program", "vstpreset", "kantus", "fxp", "vital" or "syx". Entries with loadable == false
    (native files of Surge XT, Vital and Dexed) open only in the plugin's own browser. */
struct PresetEntry {
    juce::String presetId, name, category, bank, source, format;
    bool loadable = true;
};

/** One page of preset entries. totalCount is the number of matches before paging. */
struct PresetListing {
    std::vector<PresetEntry> entries;
    int totalCount = 0;
};

/** Manages Kantus built-in DSP registration, async VST3 scanning + XML cache, plugin insertion, and Low Latency Mode. */
class PluginHostManager final {
public:
    explicit PluginHostManager(te::Engine& eng);
    PluginHostManager(te::Engine& eng, juce::File cacheFileOverride, juce::File settingsFileOverride);
    ~PluginHostManager();

    PluginHostManager(const PluginHostManager&) = delete;
    PluginHostManager& operator=(const PluginHostManager&) = delete;

    /** Registers ChannelEqPlugin, ChannelDynamicsPlugin, and UtilityTunerPlugin with Tracktion Engine. */
    static void registerBuiltInPluginTypes(te::Engine& eng);

    /** Test hook: how many times registerBuiltInPluginTypes ran for one engine. */
    static int getBuiltInRegistrationCountForTest(const te::Engine& eng);

    /** Returns the persistent VST3 XML cache location (userAppData/Kantus/vst3-cache.xml). */
    static juce::File getCacheFile();

    /** Returns the user-writable VST3 folder (%LOCALAPPDATA%/Kantus/Plugins/VST3). */
    static juce::File getUserVst3Directory();

    /** Returns all VST3 scan roots, ensuring the user-writable VST3 folder exists and is included. */
    static juce::FileSearchPath getVst3SearchPaths();

    /** Returns the stage 2 capability cache, vst3-capabilities.json beside getCacheFile(). */
    static juce::File getCapabilityCacheFile();

    /** Cancels the deferred built-in capability export. AudioSession calls this before it shuts the engine down. */
    void stopDeferredCapabilityWork();

    /** Starts an asynchronous background VST3 scan. Callback receives (numFound, isComplete) on the message thread. */
    void startAsyncScan(std::function<void(int, bool)> onProgressOrComplete = {});

    /** Cancels any active background VST3 scan and waits briefly for thread exit. */
    void cancelScan();

    /** Returns true while the background VST3 scanner thread is running. */
    bool isScanning() const noexcept { return scanning.load(std::memory_order_acquire); }

    /** Thread-safe list of cached/scanned VST3 audio effect descriptions. */
    juce::Array<juce::PluginDescription> getAvailableEffects() const;

    /** Thread-safe list of cached/scanned VST3 instrument descriptions. */
    juce::Array<juce::PluginDescription> getAvailableInstruments() const;

    /** One row for the plugin manager: a scanned VST3 type or a blacklisted file.

        latencySamples is kLatencyNotMeasured when the capability cache has no value for
        the plugin; callers show "Not measured" rather than inventing zero. disabledReason
        is filled only when enabled is false, from the scan blacklist.
    */
    struct ManagedPlugin {
        juce::String id;              /**< Description identifier, or "file:<path>" for a blacklist-only file. */
        juce::String name;
        juce::String vendor;
        juce::String category;
        juce::String fileOrIdentifier;
        juce::String format;          /**< "VST3". */
        bool isInstrument = false;
        bool enabled = true;
        bool hidden = false;
        juce::String disabledReason;
        int latencySamples = -1;
    };

    static constexpr int kLatencyNotMeasured = -1;

    /** The scanned VST3 list for the plugin manager. Message thread only. */
    std::vector<ManagedPlugin> getManagedPlugins(bool includeHidden) const;

    /** Clears a plugin's blacklist entry, failure reason and hidden flag, so a scan can
        bring it back. Does not rescan; the caller decides whether to. */
    bool setManagedPluginEnabled(const juce::String& filePath, juce::String* error);

    /** Hides or shows a plugin in the browser lists. Hidden plugins stay available to
        commands that insert by id. */
    bool setManagedPluginHidden(const juce::String& filePath, bool hidden);

    /** Rescans one plugin file on the calling thread. Returns the number of types found,
        or -1 with a reason in error. A successful scan clears a blacklist entry; a crash
        or timeout blacklists the file with the captured reason. */
    int rescanManagedPlugin(const juce::String& filePath, juce::String* error);

    /** Inserts a VST3 plugin on the track. insertIndex == -1 places instruments at slot 0 and FX pre-fader. */
    te::Plugin::Ptr insertVst3OnTrack(te::AudioTrack& track,
                                      const juce::PluginDescription& description,
                                      int insertIndex = -1);

    /** Inserts a registered built-in plugin by xmlTypeName. insertIndex == -1 places it pre-fader. */
    te::Plugin::Ptr insertBuiltInOnTrack(te::AudioTrack& track,
                                         const juce::String& xmlTypeName,
                                         int insertIndex = -1);

    /** Inserts several effects as one undo transaction, in order. Returns false if any insert fails. */
    bool insertEffectsOnTrack(te::AudioTrack& track,
                              const std::vector<juce::String>& xmlTypeNames,
                              const juce::String& transactionName,
                              int insertIndex = -1);

    /** Inserts a registered built-in plugin on the master bus. insertIndex < 0 inserts before the master safety limiter. */
    te::Plugin::Ptr insertBuiltInOnMaster(te::Edit& edit,
                                          const juce::String& xmlTypeName,
                                          int insertIndex = -1,
                                          bool beginTransaction = true);

    /** Lists programs, VST3 preset files, built-in presets and known native preset files for a plugin.
        Filters by query (case-insensitive substring of name or category) and category (exact,
        case-insensitive), sorts by source, category and name, then returns one page. */
    PresetListing listPresetsForPlugin(const te::Plugin& plugin,
                                       const juce::String& query,
                                       const juce::String& category,
                                       int limit,
                                       int offset) const;

    /** Finds one preset by presetId among the presets listPresetsForPlugin would return. */
    std::optional<PresetEntry> findPresetForPlugin(const te::Plugin& plugin,
                                                   const juce::String& presetId) const;

    /** Loads a preset on the plugin as one undo step labelled "Load Preset <name>". Message thread only.
        Returns false with a message in error when the id is unknown or the preset is not loadable here. */
    bool loadPresetOnPlugin(te::Plugin& plugin, const juce::String& presetId, juce::String* error);

    /** Lists the .vstpreset files under one plugin preset folder (Vendor/Plugin), recursively.
        The category is the first subfolder below the plugin folder, or "" at its top. */
    static std::vector<PresetEntry> scanVst3PresetFolder(const juce::File& pluginPresetFolder);

    /** Inserts a VST3 plugin on the master bus. insertIndex < 0 inserts before the master safety limiter. */
    te::Plugin::Ptr insertVst3OnMaster(te::Edit& edit,
                                       const juce::PluginDescription& description,
                                       int insertIndex = -1);

    /** Explicit marker used by resolveMasterInsertIndex so extra Channel Dynamics
        plugins on the master can never move the pre-limiter insert point. */
    static const juce::Identifier& getRoleProperty();
    static juce::String getSafetyLimiterRole();
    static bool isSafetyLimiter(const te::Plugin& plugin);
    static void tagSafetyLimiter(te::Plugin& plugin, juce::UndoManager* um = nullptr);
    /** Tags the last legacy Channel Dynamics safety limiter on the master. Returns the number tagged. */
    static int tagLegacySafetyLimiter(te::Edit& edit);

    /** Enables or disables Low Latency Mode, temporarily bypassing plugins whose latency exceeds maxLatencySeconds.
        The bypass is runtime-only: the plugin state property is written with a null UndoManager and the
        project is never marked dirty by the mode. Writes, renders, exports and freezes must call
        suspendLowLatencyBypass first and resumeLowLatencyBypass afterwards, on the message thread. */
    void setLowLatencyMode(te::Edit& edit, bool enabled, double maxLatencySeconds = 0.005);

    /** Temporarily re-enables every plugin bypassed by Low Latency Mode before a save or render.
        Calls nest: the outermost suspend writes the plugin state and only the matching outer
        resume re-applies it, so a render guard inside a suspended export cannot end it early. */
    void suspendLowLatencyBypass(te::Edit& edit);

    /** Re-applies the runtime bypass after a save or render. Pairs with one suspend call. */
    void resumeLowLatencyBypass();

    bool isLowLatencyBypassSuspended() const noexcept { return bypassSuspended.load(std::memory_order_relaxed); }

    bool isLowLatencyModeEnabled() const noexcept { return lowLatencyModeEnabled.load(std::memory_order_relaxed); }
    int getBypassedPluginCount() const noexcept { return bypassedPluginCount.load(std::memory_order_relaxed); }

    /** Test hooks: how deep the bypass suspension is nested, and how many times the guard
        actually wrote plugin state (a nested suspend or resume must not write again). */
    int getLowLatencyBypassSuspendDepthForTest() const noexcept
    {
        return bypassSuspendDepth.load(std::memory_order_relaxed);
    }

    int getLowLatencyBypassStateWriteCountForTest() const noexcept
    {
        return bypassStateWriteCount.load(std::memory_order_relaxed);
    }

    bool didLastLowLatencyBypassStateWriteRunOnMessageThreadForTest() const noexcept
    {
        return lastBypassStateWriteOnMessageThread.load(std::memory_order_relaxed);
    }

    void resetLowLatencyBypassStatsForTest() noexcept
    {
        bypassStateWriteCount.store(0, std::memory_order_relaxed);
        lastBypassStateWriteOnMessageThread.store(true, std::memory_order_relaxed);
    }

    bool isFileBlacklisted(const juce::File& file) const;
    void blacklistPluginFile(const juce::File& file);

    /** Blacklists a file and records why, for the plugin manager. */
    void blacklistPluginFile(const juce::File& file, const juce::String& reason);

private:
    class ScannerThread;

    struct BypassedPluginEntry {
        te::EditItemID pluginId;
        te::SafeSelectable<te::Edit> editRef;
        te::SafeSelectable<te::Plugin> pluginRef;
    };

    juce::File activeCacheFile() const;
    juce::File activeSettingsFile() const;
    juce::File activeCapabilityCacheFile() const;
    juce::File activeCapabilityRoot() const;
    void writeBuiltInCapabilityDocsOnce();
    void scheduleBuiltInCapabilityDocs(int attempt);
    PluginScanWorker::Blacklist loadBlacklistFromDisk() const;
    void saveBlacklistToDisk(const PluginScanWorker::Blacklist& blacklist) const;
    void loadBlacklistReasonsFromDisk();
    void loadHiddenFilesFromDisk();
    void saveBlacklistReasonsToDisk() const;
    void saveHiddenFilesToDisk() const;
    void recordBlacklistReason(const juce::File& file, const juce::String& reason);
    bool isDescriptionBlacklistedLocked(const juce::PluginDescription& description) const;
    bool isDescriptionHiddenLocked(const juce::PluginDescription& description) const;
    juce::String blacklistReasonForFileLocked(const juce::File& file) const;
    void purgeBlacklistedEntriesLocked();
    void loadCacheFromDisk();
    void saveCacheToDisk(const juce::KnownPluginList& listToSave) const;
    void syncDescriptionsToEngine(const juce::Array<juce::PluginDescription>& descriptions);
    int resolveInsertIndex(te::AudioTrack& track, int requestedIndex, bool isInstrument) const;
    int resolveMasterInsertIndex(const te::Edit& edit, int requestedIndex) const;
    void restoreLowLatencyBypassedPlugins(te::Edit& edit);
    static void setPluginEnabledWithoutUndo(te::Plugin& plugin, bool enabled);

    te::Engine& engine;
    juce::File cacheFileOverridePath;
    juce::File settingsFileOverridePath;

    mutable juce::CriticalSection listLock;
    juce::KnownPluginList cachedPluginList;
    PluginScanWorker::Blacklist activeBlacklist;
    std::map<juce::String, juce::String> blacklistReasons;
    juce::StringArray hiddenPluginFiles;

    std::atomic<bool> scanning { false };
    std::atomic<bool> builtInCapabilityDocsWritten { false };
    std::atomic<bool> deferredCapabilityWorkStopped { false };
    std::shared_ptr<std::atomic<bool>> aliveToken { std::make_shared<std::atomic<bool>>(true) };
    std::unique_ptr<ScannerThread> scannerThread;

    std::atomic<bool> lowLatencyModeEnabled { false };
    std::atomic<bool> bypassSuspended { false };
    std::atomic<int> bypassedPluginCount { 0 };
    std::atomic<int> bypassSuspendDepth { 0 };
    std::atomic<int> bypassStateWriteCount { 0 };
    std::atomic<bool> lastBypassStateWriteOnMessageThread { true };
    std::vector<BypassedPluginEntry> llmBypassedPlugins;
};

} // namespace kantus
