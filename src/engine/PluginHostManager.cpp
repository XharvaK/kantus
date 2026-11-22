#include "engine/PluginHostManager.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/TrimProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/PluginScanWorker.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"

#include <algorithm>

namespace kantus {

namespace {

juce::File getAppDataKantusDir()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus");
}

} // namespace

//==============================================================================
class PluginHostManager::ScannerThread final : public juce::Thread {
public:
    ScannerThread(PluginHostManager& ownerManager,
                  juce::Array<juce::PluginDescription> initialKnown,
                  std::function<void(int, bool)> callback)
        : juce::Thread("Kantus VST3 Scanner"),
          owner(ownerManager),
          seedDescriptions(std::move(initialKnown)),
          progressCallback(std::move(callback)),
          alive(ownerManager.aliveToken)
    {
    }

    void run() override
    {
        juce::KnownPluginList workingList;
        for (const auto& desc : seedDescriptions)
            workingList.addType(desc);

        // Out-of-process scan: one short-lived Kantus child per plugin file. A
        // crash or a hang can never take this process down, and the blacklist
        // survives in settings.xml.
        auto blacklist = owner.loadBlacklistFromDisk();
        for (const auto& existing : workingList.getTypes()) {
            if (existing.fileOrIdentifier.isNotEmpty()
                && blacklist.contains(juce::File(existing.fileOrIdentifier))) {
                workingList.removeType(existing);
            }
        }

       #if JUCE_PLUGINHOST_VST3
        juce::VST3PluginFormat vst3Format;

        // Drop cached entries whose backing plugin files were uninstalled.
        for (const auto& existing : workingList.getTypes()) {
            if (threadShouldExit())
                break;
            if (existing.pluginFormatName == vst3Format.getName()
                && !vst3Format.doesPluginStillExist(existing)) {
                workingList.removeType(existing);
            }
        }

        const auto searchPaths = vst3Format.getDefaultLocationsToSearch();
        const auto executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        PluginScanWorker worker(executable, 15000);
        const auto files = vst3Format.searchPathsForPlugins(searchPaths, true, false);

        int lastReportedCount = -1;
        bool blacklistChanged = false;
        for (const auto& path : files) {
            if (threadShouldExit())
                break;

            const juce::File file(path);
            if (blacklist.contains(file))
                continue;

            const auto result = worker.scanFile(file);
            if (result.ok) {
                for (const auto& description : result.descriptions)
                    workingList.addType(description);
            } else if (result.crashed || result.timedOut) {
                blacklist.add(file);
                blacklistChanged = true;
            }

            const int count = workingList.getNumTypes();
            if (count != lastReportedCount) {
                lastReportedCount = count;
                publishWorkingList(workingList, false);
            }
        }

        if (blacklistChanged) {
            owner.saveBlacklistToDisk(blacklist);
            const juce::ScopedLock sl(owner.listLock);
            owner.activeBlacklist = blacklist;
        }
       #endif

        if (!threadShouldExit()) {
            workingList.sort(juce::KnownPluginList::sortAlphabetically, true);
            owner.saveCacheToDisk(workingList);
            publishWorkingList(workingList, true);
        } else {
            owner.scanning.store(false, std::memory_order_release);
        }
    }

private:
    void publishWorkingList(const juce::KnownPluginList& workingList, bool finished)
    {
        const auto snapshot = workingList.getTypes();
        const int count = snapshot.size();

        {
            const juce::ScopedLock sl(owner.listLock);
            owner.cachedPluginList.clear();
            for (const auto& desc : snapshot)
                owner.cachedPluginList.addType(desc);
        }

        if (finished)
            owner.scanning.store(false, std::memory_order_release);

        auto cb = progressCallback;
        auto token = alive;
        PluginHostManager* managerPtr = &owner;

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([token = std::move(token),
                                             managerPtr,
                                             snapshot,
                                             count,
                                             finished,
                                             cb = std::move(cb)]() {
                if (!token->load(std::memory_order_acquire))
                    return;

                if (finished)
                    managerPtr->syncDescriptionsToEngine(snapshot);

                if (cb != nullptr)
                    cb(count, finished);
            });
        } else {
            if (finished)
                managerPtr->syncDescriptionsToEngine(snapshot);

            if (cb != nullptr)
                cb(count, finished);
        }
    }

    PluginHostManager& owner;
    juce::Array<juce::PluginDescription> seedDescriptions;
    std::function<void(int, bool)> progressCallback;
    std::shared_ptr<std::atomic<bool>> alive;
};

//==============================================================================
PluginHostManager::PluginHostManager(te::Engine& eng)
    : PluginHostManager(eng, {}, {})
{
}

PluginHostManager::PluginHostManager(te::Engine& eng,
                                     juce::File cacheFileOverride,
                                     juce::File settingsFileOverride)
    : engine(eng),
      cacheFileOverridePath(std::move(cacheFileOverride)),
      settingsFileOverridePath(std::move(settingsFileOverride))
{
    registerBuiltInPluginTypes(engine);
    {
        auto initialBlacklist = loadBlacklistFromDisk();
        const juce::ScopedLock sl(listLock);
        activeBlacklist = std::move(initialBlacklist);
    }
    loadCacheFromDisk();
}

PluginHostManager::~PluginHostManager()
{
    aliveToken->store(false, std::memory_order_release);
    cancelScan();
}

void PluginHostManager::registerBuiltInPluginTypes(te::Engine& eng)
{
    auto& pm = eng.getPluginManager();
    pm.createBuiltInType<ChannelEqPlugin>();
    pm.createBuiltInType<ChannelDynamicsPlugin>();
    pm.createBuiltInType<MasterLimiterPlugin>();
    pm.createBuiltInType<UtilityTunerPlugin>();
    pm.createBuiltInType<QuickSamplerPlugin>();
    pm.createBuiltInType<TrimPlugin>();

    // Tracktion registers most of its effects itself, but these two are not in
    // PluginManager::createBuiltInTypes, so a project that contains one would fail
    // to load without registering the type here.
    pm.createBuiltInType<te::ImpulseResponsePlugin>();
    pm.createBuiltInType<te::ToneGeneratorPlugin>();

   #if TRACKTION_AIR_WINDOWS
    // The curated Airwindows effects are compiled into the engine but never
    // registered by the engine itself; this call is the missing step.
    pm.initialiseAirWindows();
   #endif
}

juce::File PluginHostManager::getCacheFile()
{
    return getAppDataKantusDir().getChildFile("vst3-cache.xml");
}

void PluginHostManager::startAsyncScan(std::function<void(int, bool)> onProgressOrComplete)
{
    bool expected = false;
    if (!scanning.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
        return;

    if (scannerThread != nullptr) {
        scannerThread->stopThread(2000);
        scannerThread.reset();
    }

    juce::Array<juce::PluginDescription> seed;
    {
        const juce::ScopedLock sl(listLock);
        seed = cachedPluginList.getTypes();
    }

    scannerThread = std::make_unique<ScannerThread>(*this, std::move(seed), std::move(onProgressOrComplete));
    if (!scannerThread->startThread(juce::Thread::Priority::low)) {
        scanning.store(false, std::memory_order_release);
        scannerThread.reset();
    }
}

void PluginHostManager::cancelScan()
{
    if (scannerThread != nullptr) {
        scannerThread->signalThreadShouldExit();
        scannerThread->stopThread(3000);
        scannerThread.reset();
    }
    scanning.store(false, std::memory_order_release);
}

juce::Array<juce::PluginDescription> PluginHostManager::getAvailableEffects() const
{
    juce::Array<juce::PluginDescription> effects;
    {
        const juce::ScopedLock sl(listLock);
        for (const auto& desc : cachedPluginList.getTypes()) {
            if (!desc.isInstrument && !isDescriptionBlacklistedLocked(desc))
                effects.add(desc);
        }
    }

    std::sort(effects.begin(), effects.end(), [](const juce::PluginDescription& a, const juce::PluginDescription& b) {
        return a.name.compareIgnoreCase(b.name) < 0;
    });
    return effects;
}

juce::Array<juce::PluginDescription> PluginHostManager::getAvailableInstruments() const
{
    juce::Array<juce::PluginDescription> instruments;
    {
        const juce::ScopedLock sl(listLock);
        for (const auto& desc : cachedPluginList.getTypes()) {
            if (desc.isInstrument && !isDescriptionBlacklistedLocked(desc))
                instruments.add(desc);
        }
    }

    std::sort(instruments.begin(), instruments.end(), [](const juce::PluginDescription& a, const juce::PluginDescription& b) {
        return a.name.compareIgnoreCase(b.name) < 0;
    });
    return instruments;
}

te::Plugin::Ptr PluginHostManager::insertVst3OnTrack(te::AudioTrack& track,
                                                     const juce::PluginDescription& description,
                                                     int insertIndex)
{
    if (description.fileOrIdentifier.isNotEmpty()
        && isFileBlacklisted(juce::File(description.fileOrIdentifier)))
        return {};

    const auto state = te::ExternalPlugin::create(engine, description);
    if (!state.isValid())
        return {};

    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    const int resolvedIndex = resolveInsertIndex(track, insertIndex, description.isInstrument);
    // PluginList::insertPlugin(ValueTree) records into &track.edit.getUndoManager() via getUndoManager().
    undo::beginTransaction(track.edit, "Insert " + plugin->getName());
    auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

te::Plugin::Ptr PluginHostManager::insertBuiltInOnTrack(te::AudioTrack& track,
                                                        const juce::String& xmlTypeName,
                                                        int insertIndex)
{
    if (xmlTypeName.isEmpty())
        return {};

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    const int resolvedIndex = resolveInsertIndex(track, insertIndex, plugin->isSynth());
    undo::beginTransaction(track.edit, "Insert " + plugin->getName());
    auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

bool PluginHostManager::insertEffectsOnTrack(te::AudioTrack& track,
                                             const std::vector<juce::String>& xmlTypeNames,
                                             const juce::String& transactionName,
                                             int insertIndex)
{
    if (xmlTypeNames.empty())
        return false;

    undo::beginTransaction(track.edit, transactionName);

    int nextIndex = insertIndex;
    bool allInserted = true;

    for (const auto& xmlTypeName : xmlTypeNames) {
        const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
        auto plugin = track.edit.getPluginCache().createNewPlugin(state);
        if (plugin == nullptr) {
            allInserted = false;
            continue;
        }

        plugin->initialiseFully();
        const int resolvedIndex = resolveInsertIndex(track, nextIndex, plugin->isSynth());
        auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
        if (inserted == nullptr || !track.pluginList.contains(inserted.get())) {
            allInserted = false;
            continue;
        }

        if (nextIndex >= 0)
            nextIndex = resolvedIndex + 1;
    }

    return allInserted;
}

te::Plugin::Ptr PluginHostManager::insertBuiltInOnMaster(te::Edit& edit,
                                                         const juce::String& xmlTypeName,
                                                         int insertIndex,
                                                         bool beginTransaction)
{
    if (xmlTypeName.isEmpty())
        return {};

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
    auto plugin = edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    auto& masterList = edit.getMasterPluginList();
    const int resolvedIndex = resolveMasterInsertIndex(edit, insertIndex);
    if (beginTransaction)
        undo::beginTransaction(edit, "Insert " + plugin->getName());
    auto inserted = masterList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !masterList.contains(inserted.get()))
        return {};

    return inserted;
}

te::Plugin::Ptr PluginHostManager::insertVst3OnMaster(te::Edit& edit,
                                                      const juce::PluginDescription& description,
                                                      int insertIndex)
{
    if (description.isInstrument)
        return {};
    if (description.fileOrIdentifier.isNotEmpty()
        && isFileBlacklisted(juce::File(description.fileOrIdentifier)))
        return {};

    const auto state = te::ExternalPlugin::create(engine, description);
    if (!state.isValid())
        return {};

    auto plugin = edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    auto& masterList = edit.getMasterPluginList();
    const int resolvedIndex = resolveMasterInsertIndex(edit, insertIndex);
    undo::beginTransaction(edit, "Insert " + plugin->getName());
    auto inserted = masterList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !masterList.contains(inserted.get()))
        return {};

    return inserted;
}

const juce::Identifier& PluginHostManager::getRoleProperty()
{
    static const juce::Identifier property("kantusRole");
    return property;
}

juce::String PluginHostManager::getSafetyLimiterRole()
{
    return "safetyLimiter";
}

bool PluginHostManager::isSafetyLimiter(const te::Plugin& plugin)
{
    return plugin.state.getProperty(getRoleProperty()).toString() == getSafetyLimiterRole();
}

void PluginHostManager::tagSafetyLimiter(te::Plugin& plugin, juce::UndoManager* um)
{
    // Exactly one plugin owns the safety limiter role.
    for (auto* other : plugin.edit.getMasterPluginList().getPlugins()) {
        if (other != nullptr && other != &plugin && isSafetyLimiter(*other))
            other->state.removeProperty(getRoleProperty(), nullptr);
    }

    plugin.state.setProperty(getRoleProperty(), getSafetyLimiterRole(), um);
}

int PluginHostManager::tagLegacySafetyLimiter(te::Edit& edit)
{
    auto& masterList = edit.getMasterPluginList();
    for (auto* plugin : masterList.getPlugins())
        if (plugin != nullptr && isSafetyLimiter(*plugin))
            return 0;

    for (int i = masterList.size() - 1; i >= 0; --i) {
        if (auto* plugin = masterList[i]) {
            if (dynamic_cast<ChannelDynamicsPlugin*>(plugin) != nullptr) {
                tagSafetyLimiter(*plugin, nullptr);
                return 1;
            }
        }
    }

    return 0;
}

void PluginHostManager::setPluginEnabledWithoutUndo(te::Plugin& plugin, bool enabled)
{
    // Low Latency Mode is transport state, never document state. Writing the
    // property directly keeps it out of the edit UndoManager and out of the
    // dirty signature. Saves always suspend the bypass first.
    plugin.state.setProperty(te::IDs::enabled, enabled || !plugin.canBeDisabled(), nullptr);
}

void PluginHostManager::setLowLatencyMode(te::Edit& edit, bool enabled, double maxLatencySeconds)
{
    if (!enabled) {
        restoreLowLatencyBypassedPlugins(edit);
        bypassSuspended.store(false, std::memory_order_relaxed);
        lowLatencyModeEnabled.store(false, std::memory_order_relaxed);
        bypassedPluginCount.store(0, std::memory_order_relaxed);
        return;
    }

    // Re-applying LLM starts from a clean restored baseline so threshold changes or new plugins are handled accurately.
    if (lowLatencyModeEnabled.load(std::memory_order_relaxed)
        || !llmBypassedPlugins.empty())
        restoreLowLatencyBypassedPlugins(edit);

    const double thresholdSeconds = std::max(0.0, maxLatencySeconds);
    llmBypassedPlugins.clear();

    const auto allPlugins = te::getAllPlugins(edit, false);
    for (auto* plugin : allPlugins) {
        if (plugin == nullptr || !plugin->canBeDisabled())
            continue;

        if (plugin->isEnabled() && plugin->getLatencySeconds() > thresholdSeconds) {
            llmBypassedPlugins.push_back({
                plugin->itemID,
                te::SafeSelectable<te::Edit>(&edit),
                te::SafeSelectable<te::Plugin>(plugin)
            });
            setPluginEnabledWithoutUndo(*plugin, false);
        }
    }

    bypassSuspended.store(false, std::memory_order_relaxed);
    lowLatencyModeEnabled.store(true, std::memory_order_relaxed);
    bypassedPluginCount.store(static_cast<int>(llmBypassedPlugins.size()), std::memory_order_relaxed);
}

void PluginHostManager::suspendLowLatencyBypass(te::Edit& edit)
{
    if (!lowLatencyModeEnabled.load(std::memory_order_relaxed)
        || bypassSuspended.load(std::memory_order_relaxed))
        return;

    for (auto& entry : llmBypassedPlugins) {
        te::Plugin* plugin = entry.pluginRef.get();
        if (plugin == nullptr && entry.editRef.get() == &edit && entry.pluginId.isValid()) {
            if (auto found = te::findPluginForID(edit, entry.pluginId))
                plugin = found.get();
        }

        if (plugin != nullptr && &plugin->edit == &edit)
            setPluginEnabledWithoutUndo(*plugin, true);
    }

    bypassSuspended.store(true, std::memory_order_relaxed);
}

void PluginHostManager::resumeLowLatencyBypass()
{
    if (!bypassSuspended.load(std::memory_order_relaxed))
        return;

    for (auto& entry : llmBypassedPlugins) {
        if (auto* plugin = entry.pluginRef.get())
            setPluginEnabledWithoutUndo(*plugin, false);
    }

    bypassSuspended.store(false, std::memory_order_relaxed);
}

juce::File PluginHostManager::activeCacheFile() const
{
    return cacheFileOverridePath != juce::File{} ? cacheFileOverridePath : getCacheFile();
}

juce::File PluginHostManager::activeSettingsFile() const
{
    return settingsFileOverridePath != juce::File{} ? settingsFileOverridePath
                                                    : UserSettingsStore::getDefaultFile();
}

PluginScanWorker::Blacklist PluginHostManager::loadBlacklistFromDisk() const
{
    const auto file = activeSettingsFile();
    auto child = UserSettingsStore::readChildCopy(file, "vst3ScanBlacklist");
    if (child == nullptr)
        return {};

    return PluginScanWorker::Blacklist::fromVar(juce::JSON::parse(child->getStringAttribute("json")));
}

void PluginHostManager::saveBlacklistToDisk(const PluginScanWorker::Blacklist& blacklist) const
{
    UserSettingsStore::updateChild(
        activeSettingsFile(),
        "vst3ScanBlacklist",
        [&blacklist](juce::XmlElement& child) {
            child.setAttribute("json", juce::JSON::toString(blacklist.toVar(), true));
        });
}

bool PluginHostManager::isDescriptionBlacklistedLocked(const juce::PluginDescription& description) const
{
    return description.fileOrIdentifier.isNotEmpty()
           && activeBlacklist.contains(juce::File(description.fileOrIdentifier));
}

void PluginHostManager::purgeBlacklistedEntriesLocked()
{
    for (const auto& desc : cachedPluginList.getTypes()) {
        if (isDescriptionBlacklistedLocked(desc))
            cachedPluginList.removeType(desc);
    }
}

bool PluginHostManager::isFileBlacklisted(const juce::File& file) const
{
    if (file == juce::File{})
        return false;

    const juce::ScopedLock sl(listLock);
    return activeBlacklist.contains(file);
}

void PluginHostManager::blacklistPluginFile(const juce::File& file)
{
    if (file == juce::File{})
        return;

    PluginScanWorker::Blacklist copy;
    {
        const juce::ScopedLock sl(listLock);
        activeBlacklist.add(file);
        purgeBlacklistedEntriesLocked();
        copy = activeBlacklist;
    }
    saveBlacklistToDisk(copy);

    auto& engineList = engine.getPluginManager().knownPluginList;
    for (const auto& desc : engineList.getTypes()) {
        if (desc.fileOrIdentifier.isNotEmpty() && juce::File(desc.fileOrIdentifier) == file)
            engineList.removeType(desc);
    }
}

void PluginHostManager::loadCacheFromDisk()
{
    const auto cacheFile = activeCacheFile();
    if (!cacheFile.existsAsFile())
        return;

    auto xml = juce::XmlDocument::parse(cacheFile);
    if (xml == nullptr)
        return;

    juce::Array<juce::PluginDescription> loaded;
    {
        const juce::ScopedLock sl(listLock);
        cachedPluginList.recreateFromXml(*xml);
        purgeBlacklistedEntriesLocked();
        loaded = cachedPluginList.getTypes();
    }

    syncDescriptionsToEngine(loaded);
}

void PluginHostManager::saveCacheToDisk(const juce::KnownPluginList& listToSave) const
{
    const auto cacheFile = activeCacheFile();
    cacheFile.getParentDirectory().createDirectory();

    if (auto xml = listToSave.createXml())
        xml->writeTo(cacheFile);
}

void PluginHostManager::syncDescriptionsToEngine(const juce::Array<juce::PluginDescription>& descriptions)
{
    auto& engineList = engine.getPluginManager().knownPluginList;
    for (const auto& desc : descriptions)
        engineList.addType(desc);
}

int PluginHostManager::resolveInsertIndex(te::AudioTrack& track, int requestedIndex, bool isInstrument) const
{
    const int count = track.pluginList.size();
    if (requestedIndex >= 0)
        return std::clamp(requestedIndex, 0, count);

    if (isInstrument)
        return 0;

    // Default FX insertion slot: immediately before VolumeAndPanPlugin or LevelMeterPlugin.
    for (int i = 0; i < count; ++i) {
        if (auto* p = track.pluginList[i]) {
            if (dynamic_cast<te::VolumeAndPanPlugin*>(p) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(p) != nullptr) {
                return i;
            }
        }
    }

    return count;
}

int PluginHostManager::resolveMasterInsertIndex(const te::Edit& edit, int requestedIndex) const
{
    const auto& masterList = edit.getMasterPluginList();
    const int count = masterList.size();
    if (requestedIndex >= 0)
        return std::clamp(requestedIndex, 0, count);

    // Explicit role first: extra Channel Dynamics plugins on the master must never
    // move the insert point away from the real safety limiter.
    for (int i = count - 1; i >= 0; --i) {
        if (auto* plugin = masterList[i]) {
            if (isSafetyLimiter(*plugin))
                return i;
        }
    }

    // Legacy projects: the last Channel Dynamics was the safety limiter.
    for (int i = count - 1; i >= 0; --i) {
        if (dynamic_cast<ChannelDynamicsPlugin*>(masterList[i]) != nullptr)
            return i;
    }

    return count;
}

void PluginHostManager::restoreLowLatencyBypassedPlugins(te::Edit& edit)
{
    for (auto& entry : llmBypassedPlugins) {
        te::Plugin* plugin = entry.pluginRef.get();
        if (plugin == nullptr && entry.editRef.get() == &edit && entry.pluginId.isValid()) {
            if (auto found = te::findPluginForID(edit, entry.pluginId))
                plugin = found.get();
        }

        if (plugin != nullptr && &plugin->edit == &edit)
            setPluginEnabledWithoutUndo(*plugin, true);
    }

    llmBypassedPlugins.clear();
}

std::vector<PresetEntry> PluginHostManager::scanVst3PresetFolder(const juce::File& pluginPresetFolder)
{
    juce::ignoreUnused(pluginPresetFolder);
    return {};
}

} // namespace kantus
